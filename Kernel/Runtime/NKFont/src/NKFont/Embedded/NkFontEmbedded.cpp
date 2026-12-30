/**
 * @file NkFontEmbedded.cpp
 * @brief Gestion des polices embarquées — décompression et chargement.
 * @details Algorithme de décompression :
 *            On utilise une implémentation deflate minimale (tinfl) extraite de
 *            miniz (Rich Geldreich, public domain). Elle est <500 lignes et ne
 *            nécessite aucune dépendance externe.
 *
 *          Pour ajouter une police :
 *            1. Placez votre TTF dans Resources/Fonts/
 *            2. Exécutez : python3 Tools/EmbedFont.py Resources/Fonts/MaPolice.ttf
 *            3. Copiez le fichier _data.h généré dans NKFont/Embedded/
 *            4. Incluez-le ci-dessous et ajoutez l'entrée dans sRegistry[]
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

// ============================================================
// INCLUDES
// ============================================================

#include "NkFontEmbedded.h"
#include "NKFont/Core/NkFontDetect.h"
#include "NKLogger/NkLog.h"
#include "NKMemory/NkAllocator.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ============================================================
// TINFL — Décompresseur deflate minimal (public domain, miniz)
// Réduit à l'essentiel pour NKFont.
// ============================================================

namespace nkentseu {
    namespace tinfl {

        // Tables de longueur/distance Huffman (RFC 1951)
        static const nkft_uint8 sLenExtra[29]  = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
        static const nkft_uint32 sLenBase[29]  = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
        static const nkft_uint8 sDistExtra[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
        static const nkft_uint32 sDistBase[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};

        // Lecture de bits depuis un buffer
        struct BitReader {
            const nkft_uint8* ptr;
            const nkft_uint8* end;
            nkft_uint32       buf;
            nkft_int32        bits;

            void Init(const nkft_uint8* data, nkft_size size) {
                ptr=data; end=data+size; buf=0; bits=0;
            }

            void Fill() {
                while (bits<=24 && ptr<end) { buf|=(nkft_uint32)(*ptr++)<<bits; bits+=8; }
            }

            nkft_uint32 Peek(nkft_int32 n) { Fill(); return buf&((1u<<n)-1); }
            void Consume(nkft_int32 n) { buf>>=n; bits-=n; }
            nkft_uint32 Read(nkft_int32 n) { nkft_uint32 v=Peek(n); Consume(n); return v; }
            bool IsEnd() const { return ptr>=end && bits<=0; }
        };

        // Arbre Huffman simplifié (longueurs → codes)
        struct HuffTree {
            static constexpr int MAX_SYMS = 288;
            nkft_int16 lookup[512]; // index rapide pour codes <= 9 bits
            struct Sym { nkft_uint16 code; nkft_uint8 len; nkft_uint16 sym; } slow[MAX_SYMS];
            nkft_int32 slowCount;

            void Build(const nkft_uint8* lens, nkft_int32 n) {
                // Count codes par longueur
                nkft_int32 count[16]={}, nextCode[16]={};
                for (nkft_int32 i=0;i<n;++i) if (lens[i]) count[lens[i]]++;
                nkft_int32 code=0;
                for (nkft_int32 i=1;i<16;++i) { code=(code+count[i-1])<<1; nextCode[i]=code; }
                memset(lookup,-1,sizeof(lookup)); slowCount=0;
                for (nkft_int32 i=0;i<n;++i) {
                    nkft_int32 l=lens[i]; if (!l) continue;
                    nkft_uint32 c=(nkft_uint32)nextCode[l]++;
                    if (l<=9) {
                        // Rempli toutes les entrées pour ce code
                        nkft_uint32 rev=0; for (nkft_int32 b=0;b<l;++b) rev=(rev<<1)|(c>>b&1);
                        for (nkft_uint32 fill=rev;fill<512u;fill+=(1u<<l))
                            lookup[fill]=(nkft_int16)((l<<9)|i);
                    } else {
                        // Stocke dans la table lente
                        if (slowCount<MAX_SYMS) { slow[slowCount]={(nkft_uint16)c,(nkft_uint8)l,(nkft_uint16)i}; ++slowCount; }
                    }
                }
            }

            nkft_int32 Decode(BitReader& br) const {
                br.Fill();
                nkft_uint32 idx=br.buf&511;
                nkft_int16 v=lookup[idx];
                if (v>=0) { br.Consume(v>>9); return v&511; }

                // Table lente
                for (nkft_int32 i=0;i<slowCount;++i) {
                    nkft_uint32 rev=0,c=slow[i].code;
                    for (nkft_int32 b=0;b<slow[i].len;++b) rev=(rev<<1)|(c>>b&1);
                    if ((br.buf&((1u<<slow[i].len)-1))==rev) { br.Consume(slow[i].len); return slow[i].sym; }
                }

                return -1;
            }
        };

        /**
         * @brief Décompresse un buffer deflate (sans header zlib/gzip).
         * @return Taille des données décompressées, ou 0 si erreur.
         */
        static nkft_uint32 Inflate(const nkft_uint8* in, nkft_size inSize,
                                    nkft_uint8* out, nkft_size outSize)
        {
            BitReader br; br.Init(in, inSize);
            nkft_uint8* outPtr=out;
            nkft_uint8* outEnd=out+outSize;

            bool lastBlock=false;
            while (!lastBlock) {
                lastBlock = br.Read(1) != 0;
                nkft_int32 btype = (nkft_int32)br.Read(2);

                if (btype==0) {
                    // Non-compressé
                    br.Consume(br.bits&7); // align
                    nkft_uint32 len=br.Read(16); br.Read(16); // nlen ignored
                    while (len-- && br.ptr<br.end && outPtr<outEnd) *outPtr++=*br.ptr++;
                } else if (btype==1||btype==2) {
                    HuffTree lit, dist;
                    if (btype==1) {
                        // Fixed Huffman
                        nkft_uint8 ll[288]={}, dl[32]={};
                        for (nkft_int32 i=0;i<144;++i) ll[i]=8;
                        for (nkft_int32 i=144;i<256;++i) ll[i]=9;
                        for (nkft_int32 i=256;i<280;++i) ll[i]=7;
                        for (nkft_int32 i=280;i<288;++i) ll[i]=8;
                        for (nkft_int32 i=0;i<32;++i) dl[i]=5;
                        lit.Build(ll,288); dist.Build(dl,32);
                    } else {
                        // Dynamic Huffman
                        nkft_int32 hlit=(nkft_int32)br.Read(5)+257;
                        nkft_int32 hdist=(nkft_int32)br.Read(5)+1;
                        nkft_int32 hclen=(nkft_int32)br.Read(4)+4;
                        static const nkft_int32 order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
                        nkft_uint8 clens[19]={};
                        for (nkft_int32 i=0;i<hclen;++i) clens[order[i]]=(nkft_uint8)br.Read(3);
                        HuffTree ctree; ctree.Build(clens,19);
                        nkft_uint8 lens[288+32]={};
                        for (nkft_int32 i=0;i<hlit+hdist;) {
                            nkft_int32 s=ctree.Decode(br);
                            if (s<16) { lens[i++]=(nkft_uint8)s; }
                            else if (s==16) { nkft_uint8 prev=i?lens[i-1]:0; nkft_int32 rep=(nkft_int32)br.Read(2)+3; while(rep--&&i<hlit+hdist) lens[i++]=prev; }
                            else if (s==17) { nkft_int32 rep=(nkft_int32)br.Read(3)+3; while(rep--&&i<hlit+hdist) lens[i++]=0; }
                            else            { nkft_int32 rep=(nkft_int32)br.Read(7)+11; while(rep--&&i<hlit+hdist) lens[i++]=0; }
                        }

                        lit.Build(lens,hlit); dist.Build(lens+hlit,hdist);
                    }

                    // Décodage LZ77
                    while (true) {
                        nkft_int32 sym=lit.Decode(br);
                        if (sym<0) break;
                        if (sym<256) { if (outPtr<outEnd) *outPtr++=(nkft_uint8)sym; }
                        else if (sym==256) break;
                        else {
                            nkft_int32 li=sym-257;
                            if (li<0||li>=29) break;
                            nkft_uint32 len=sLenBase[li]+(nkft_uint32)br.Read(sLenExtra[li]);
                            nkft_int32 di=dist.Decode(br);
                            if (di<0||di>=30) break;
                            nkft_uint32 d=sDistBase[di]+(nkft_uint32)br.Read(sDistExtra[di]);
                            const nkft_uint8* src=outPtr-(nkft_int32)d;
                            while (len-- && outPtr<outEnd) *outPtr++=*src++;
                        }
                    }
                } else break; // type 3 = erreur
            }

            return (nkft_uint32)(outPtr-out);
        }

    } // namespace tinfl

    // ============================================================
    // Données des polices intégrées
    // ============================================================
    // Les données compressées sont dans des fichiers séparés.
    // Décommentez et incluez les fichiers générés par EmbedFont.py.
    //
    // #include "ProggyClean_data.h"   // ~9 Ko compressé
    // #include "DroidSans_data.h"     // ~50 Ko compressé
    // #include "Cousine_data.h"       // ~45 Ko compressé
    // #include "Karla_data.h"         // ~35 Ko compressé

    // ── Stub vide pour ProggyClean (remplacez par les vraies données) ─────────────
    // Pour générer : python3 Tools/EmbedFont.py Resources/Fonts/ProggyClean.ttf
#include "NKFont/Embedded/ProggyClean_data.h"

#include "NKFont/Embedded/ProggyTiny_data.h"

#include "NKFont/Embedded/CousineRegular_data.h"

#include "NKFont/Embedded/DroidSans_data.h"

#include "NKFont/Embedded/KarlaRegular_data.h"

#include "NKFont/Embedded/RobotoRegular_data.h"

#include "NKFont/Embedded/SourceCodeProRegular_data.h"

#include "NKFont/Embedded/DroidSerif_data.h"

    // ============================================================
    // Registre des polices intégrées
    // ============================================================

#include "NKFont/Embedded/DejaVuSansMono_data.h"   // donnees DejaVu Sans Mono (monospace + Unicode large)
#include "NKFont/Embedded/Inter_data.h"             // donnees Inter (interface proportionnelle, OFL)

    static const NkEmbeddedFontData sRegistry[(nkft_uint32)NkEmbeddedFontId::NK_EmbeddedFontId_Count] = {
        // ProggyClean — bitmap 13px
        {
            "ProggyClean",
            sProggyCleanCompressedData,
            sProggyCleanCompressedSize,
            sProggyCleanOriginalSize,
            NkFontKind::NK_FontKind_Bitmap,
            13.f,
            "MIT License"
        },

        // ProggyTiny
        {
            "ProggyTiny",
            sProggyTinyCompressedData,
            sProggyTinyCompressedSize,
            sProggyTinyOriginalSize,
            NkFontKind::NK_FontKind_Bitmap,
            10.f,
            "MIT License"
        },

        // DroidSans
        {
            "DroidSans",
            sDroidSansCompressedData,
            sDroidSansCompressedSize,
            sDroidSansOriginalSize,
            NkFontKind::NK_FontKind_Vector,
            12.f,
            "Apache 2.0"
        },

        // Karla
        {
            "Karla",
            sKarlaRegularCompressedData,
            sKarlaRegularCompressedSize,
            sKarlaRegularOriginalSize,
            NkFontKind::NK_FontKind_Vector,
            12.f,
            "OFL 1.1"
        },

        // Roboto
        {
            "Roboto",
            sRobotoRegularCompressedData,
            sRobotoRegularCompressedSize,
            sRobotoRegularOriginalSize,
            NkFontKind::NK_FontKind_Vector,
            12.f,
            "Apache 2.0"
        },

        // Cousine
        {
            "Cousine",
            sCousineRegularCompressedData,
            sCousineRegularCompressedSize,
            sCousineRegularOriginalSize,
            NkFontKind::NK_FontKind_Vector,
            12.f,
            "Apache 2.0"
        },

        // SourceCodePro
        {
            "SourceCodePro",
            sSourceCodeProRegularCompressedData,
            sSourceCodeProRegularCompressedSize,
            sSourceCodeProRegularOriginalSize,
            NkFontKind::NK_FontKind_Vector,
            12.f,
            "OFL 1.1"
        },

        // DroidSerif
        {
            "DroidSerif",
            sDroidSerifCompressedData,
            sDroidSerifCompressedSize,
            sDroidSerifOriginalSize,
            NkFontKind::NK_FontKind_Vector,
            12.f,
            "Apache 2.0"
        },
        // DejaVuSansMono — monospace, large couverture Unicode (box-drawing, grec,
        // cyrillique...), licence libre (Bitstream Vera + domaine public).
        {
            "DejaVuSansMono",
            sDejaVuSansMonoCompressedData,
            sDejaVuSansMonoCompressedSize,
            sDejaVuSansMonoOriginalSize,
            NkFontKind::NK_FontKind_Vector,
            0.f,
            "Bitstream Vera / Public Domain"
        },
        // Inter — sans-serif d'interface moderne (proche Segoe UI), licence OFL.
        {
            "Inter",
            sInterCompressedData,
            sInterCompressedSize,
            sInterOriginalSize,
            NkFontKind::NK_FontKind_Vector,
            0.f,
            "SIL Open Font License 1.1"
        },
    };

    // ============================================================
    // NkFontEmbedded — implémentation
    // ============================================================

    bool NkFontEmbedded::IsAvailable(NkEmbeddedFontId id) {
        if (id >= NkEmbeddedFontId::NK_EmbeddedFontId_Count) return false;
        const auto& entry = sRegistry[(nkft_uint32)id];
        return entry.compressedData != nullptr
            && entry.compressedSize > 0
            && entry.originalSize   > 0;
    }

    const NkEmbeddedFontData* NkFontEmbedded::GetData(NkEmbeddedFontId id) {
        if (id >= NkEmbeddedFontId::NK_EmbeddedFontId_Count) return nullptr;
        const auto& entry = sRegistry[(nkft_uint32)id];
        if (!entry.compressedData || entry.compressedSize == 0) return nullptr;
        return &entry;
    }

    const char* NkFontEmbedded::GetName(NkEmbeddedFontId id) {
        if (id >= NkEmbeddedFontId::NK_EmbeddedFontId_Count) return "Unknown";
        return sRegistry[(nkft_uint32)id].name;
    }

    const NkEmbeddedFontData* NkFontEmbedded::GetAll(nkft_int32* outCount) {
        if (outCount) *outCount = (nkft_int32)NkEmbeddedFontId::NK_EmbeddedFontId_Count;
        return sRegistry;
    }

    nkft_uint8* NkFontEmbedded::Decompress(const NkEmbeddedFontData& data) {
        if (!data.compressedData || data.compressedSize == 0 || data.originalSize == 0)
            return nullptr;

        nkft_uint8* out = (nkft_uint8*)nkentseu::memory::NkAlloc((nk_size)(data.originalSize + 1));
        if (!out) return nullptr;

        // Les 2 premiers octets sont l'header zlib (CMF + FLG), on les saute
        const nkft_uint8* deflateData = data.compressedData;
        nkft_size deflateSize = data.compressedSize;
        if (deflateSize > 2 && deflateData[0] == 0x78) {
            deflateData  += 2;
            deflateSize  -= 2;
        }

        nkft_uint32 decompressed = tinfl::Inflate(deflateData, deflateSize,
                                                        out, data.originalSize);
        if (decompressed == 0 || decompressed != data.originalSize) {
            nkentseu::memory::NkFree(out);
            return nullptr;
        }

        return out;
    }

    void NkFontEmbedded::DecompressFree(nkft_uint8* ptr) {
        nkentseu::memory::NkFree(ptr);
    }

    NkFont* NkFontEmbedded::AddToAtlas(NkFontAtlas& atlas,
                                    NkEmbeddedFontId id,
                                    nkft_float32 sizePx,
                                    const NkFontConfig* baseCfg)
    {
        if (!IsAvailable(id)) {
            logger.Info("[NkFontEmbedded] Police '{0}' non disponible "
                        "(données non integrées — voir EmbedFont.py)\n",
                        GetName(id));
            return nullptr;
        }

        const NkEmbeddedFontData& data = sRegistry[(nkft_uint32)id];

        // Taille par défaut = taille native pour bitmap, 18px pour vectoriel
        if (sizePx <= 0.f)
            sizePx = (data.nativeSizePx > 0.f) ? data.nativeSizePx : 18.f;

        // Décompresse
        nkft_uint8* ttfData = Decompress(data);
        if (!ttfData) {
            logger.Info("[NkFontEmbedded] Decompression echec pour '{0}'\n", data.name);
            return nullptr;
        }

        // Config optimale selon le type de fonte
        NkFontConfig cfg;
        if (baseCfg) cfg = *baseCfg;

        // Détecte le profil depuis les données décompressées
        NkFontProfile profile = NkFontDetector::AnalyzeBuffer(ttfData, data.originalSize);
        NkFontDetector::ApplyOptimalConfig(profile, sizePx, &cfg);

        // (19/11/2026) une face demandee « sous le pixel » garde SON sur-echantillonnage (il fixe le pas de position)
        if (baseCfg && baseCfg->subpixelH && baseCfg->oversampleH > 1) cfg.oversampleH = baseCfg->oversampleH;

        // (27/11/2026, scripts-22) une face demandee NETTE garde un texel par pixel
        else if (baseCfg && baseCfg->sharp) cfg.oversampleH = 1;
        cfg.glyphRanges = cfg.glyphRanges ? cfg.glyphRanges : NkFontAtlas::GetGlyphRangesDefault();

        // Ajoute à l'atlas (l'atlas prend possession des données)
        NkFont* font = atlas.AddFontFromMemoryOwned(ttfData, (nkft_size)data.originalSize, sizePx, &cfg);
        if (!font) {
            DecompressFree(ttfData);
            logger.Info("[NkFontEmbedded] AddFontFromMemoryOwned echec\n");
            return nullptr;
        }

        logger.Info("[NkFontEmbedded] Police '{0}' chargee : {1}px\n", data.name, sizePx);
        return font;
    }

    NkFont* NkFontEmbedded::AddDefaultFont(NkFontAtlas& atlas, const NkFontConfig* cfg) {
        return AddToAtlas(atlas, NkEmbeddedFontId::NK_EmbeddedFontId_Default, 13.f, cfg);
    }

    // ============================================================
    // NkFontEmbedder — génération de fichiers _data.h
    // ============================================================

    nkft_uint8* NkFontEmbedder::Compress(const nkft_uint8* data, nkft_size size, nkft_uint32* outCompressedSize)
    {
        // Note : une vraie compression deflate nécessite zlib ou miniz.
        // Ce stub retourne les données non compressées pour compatibilité.
        // Pour la vraie compression, utilisez le script Python Tools/EmbedFont.py
        // qui utilise zlib.compress() de Python.
        (void)data; (void)size;
        if (outCompressedSize) *outCompressedSize = 0;
        logger.Info("[NkFontEmbedder] Utilisez Tools/EmbedFont.py pour generer les donnees\n");
        return nullptr;
    }

    bool NkFontEmbedder::GenerateHeader(const char* inputPath, const char* fontName, const char* outputPath)
    {
        // Lis le TTF
        FILE* f = fopen(inputPath, "rb");
        if (!f) { logger.Info("[NkFontEmbedder] Fichier introuvable : {0}\n", inputPath); return false; }
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        nkft_uint8* data = (nkft_uint8*)nkentseu::memory::NkAlloc((nk_size)sz);
        fread(data, 1, (nkft_size)sz, f);
        fclose(f);

        // Note : la compression réelle est dans Tools/EmbedFont.py
        // Ici on génère juste un stub avec les données brutes pour les petites polices
        FILE* out = fopen(outputPath, "w");
        if (!out) { nkentseu::memory::NkFree(data); return false; }

        fprintf(out, "// Auto-generated by NkFontEmbedder — DO NOT EDIT\n");
        fprintf(out, "// Source: %s\n", inputPath);
        fprintf(out, "// NOTE: Pour une vraie compression, utilisez Tools/EmbedFont.py\n\n");
        fprintf(out, "static const nkft_uint32 s%sOriginalSize = %ld;\n", fontName, sz);
        fprintf(out, "static const nkft_uint32 s%sCompressedSize = %ld; // non compressé\n", fontName, sz);
        fprintf(out, "static const nkft_uint8 s%sData[] = {\n", fontName);

        for (long i = 0; i < sz; ++i) {
            if (i % 16 == 0) fprintf(out, "    ");
            fprintf(out, "0x%02X,", data[i]);
            if (i % 16 == 15 || i == sz - 1) fprintf(out, "\n");
        }

        fprintf(out, "};\n");

        fclose(out);
        nkentseu::memory::NkFree(data);
        logger.Info("[NkFontEmbedder] Header genere : {0}\n", outputPath);
        return true;
    }

    nkft_uint8* NkFontEmbedded::DecompressData(const NkEmbeddedFontData& data, nkft_uint32* outSize) {
        nkft_uint8* out = Decompress(data);
        if (out && outSize) *outSize = data.originalSize;
        return out;
    }

    void NkFontEmbedded::FreeDecompressedData(nkft_uint8* ptr) {
        DecompressFree(ptr);
    }

} // namespace nkentseu
