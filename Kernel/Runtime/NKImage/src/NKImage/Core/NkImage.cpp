/**
 * @file NkImage.cpp
 * @brief NkImage — le conteneur d'image CPU : cycle de vie, fabriques, détection du format, codecs,
 *        sauvegarde, encodage, conversions, copies et manipulation en place.
 *        Découpé le 30/12/2026 (aucun fichier au-delà de 3 000 lignes) ; les autres morceaux :
 *          - NkImageMemory.h     : les enveloppes mémoire internes (NkImageAlloc, NkImageFree...)
 *          - NkImageStream.cpp   : buffer de lecture/écriture binaire pour les codecs
 *          - NkDeflate.cpp       : inflate RFC 1951/1950 (adapté stb_image v2.16,
 *                                  public domain, Sean Barrett) + deflate stored-blocks
 *          - NkImageResample.cpp : BlitRegion, Crop, Resize, ReduceHalf
 * @note RÈGLE MÉMOIRE CRITIQUE
 *                Tout buffer alloué via les fabriques statiques (Alloc, Create, Copy, etc.)
 *                se detruit tout seul (type valeur : plus de Free()).
 *                Les buffers encodés (EncodePNG, EncodeJPEG, …) DOIVENT être libérés avec
 *                nkentseu::memory::NkFree(ptr).
 *                Ne JAMAIS utiliser std::free / delete[] : l'allocateur NKMemory n'est pas
 *                compatible avec le heap CRT standard (crash c0000374 sur Windows).
 *
 *       @inflate_correctness
 *        stb_image utilise inflate LSB-first (DEFLATE RFC 1951) :
 *        - fill_bits  : bits |= byte << nbits   (accumule le LSB en premier)
 *        - zreceive   : v = bits & mask; bits >>= n  (consomme depuis le LSB)
 *        - fast table : index = bits & FAST_MASK  (direct, pas bit-reversed)
 *        - slow path  : k = bitrev16(bits) pour comparer avec maxcode[] pré-shifté
 *        - zBuildH    : remplit la fast table avec l'index bit-reversed du code
 *
 *        FIX zlib header (critique PNG) :
 *        - FDICT = bit 5 de FLG (in[1]), PAS de CMF (in[0])
 *        - CMF=0x78 a toujours bit5=1 (CINFO=7) → ancienne version if(in[0]&0x20)
 *          rejetait TOUS les PNG standard (0x78 0x9C, 0x78 0xDA, 0x78 0x5E, etc.)
 *        - Corrigé : if(flg & 0x20) return false  où flg = in[1]
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

// ─────────────────────────────────────────────────────────────────────────────
//  Inclusions
// ─────────────────────────────────────────────────────────────────────────────
#include "NKImage/Core/NkImage.h"
#include "NKImage/Core/NkImageMemory.h" // §1 : les enveloppes mémoire internes (NkImageAlloc, NkImageFree...)

// Système de fichiers cross-platform (fallback AAssetManager sur Android)
#include "NKFileSystem/NkFile.h"

// Codecs image (un par format)
#include "NKImage/Codecs/PNG/NkPNGCodec.h"
#include "NKImage/Codecs/JPEG/NkJPEGCodec.h"
#include "NKImage/Codecs/BMP/NkBMPCodec.h"
#include "NKImage/Codecs/TGA/NkTGACodec.h"
#include "NKImage/Codecs/HDR/NkHDRCodec.h"
#include "NKImage/Codecs/EXR/NkEXRCodec.h"
#include "NKImage/Codecs/PPM/NkPPMCodec.h"
#include "NKImage/Codecs/QOI/NkQOICodec.h"
#include "NKImage/Codecs/WEBP/NkWebPCodec.h"
#include "NKImage/Codecs/GIF/NkGIFCodec.h"
#include "NKImage/Codecs/ICO/NkICOCodec.h"
#include "NKImage/Codecs/SVG/NkSVGCodec.h"

// Allocateur NKMemory (NkAlloc / NkFree / NkRealloc)
#include "NKCore/NkTraits.h" // traits::NkMove
#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkFunction.h"

// Flux NkStream (LoadFromStream / SaveToStream — NkIResource). Interface 100 %
// virtuelle pure : appels indirects, aucun symbole NKStream.lib requis ici.
#include "NKStream/NkStream.h"

// Pour placement new
#include <new>
#include <cstdio>

namespace nkentseu {
	using namespace nkentseu::memory;

	// §1 (les enveloppes mémoire) : NkImageMemory.h ; §3 (NkImageStream) : NkImageStream.cpp ;
	// §4 à §6 (NkDeflate) : NkDeflate.cpp ; §20 à §22 (BlitRegion, Crop, Resize, ReduceHalf) : NkImageResample.cpp.

	// =========================================================================
	//  §2  Helper luminance perceptuelle (déclaration forward)
	//      Défini plus bas dans §8 pour rester près de ConvertChannels.
	//      Utilisé aussi dans Create(fmt, color).
	// =========================================================================

	/**
	 * Calcule la luminance perceptuelle (ITU-R BT.601) d'un triplet RGB 8 bits.
	 * Formule : Y = (77*R + 150*G + 29*B) / 256   (entière, sans flottant).
	 */
	static uint8 NkImageLuma(uint8 r, uint8 g, uint8 b) noexcept {
		return uint8((uint32(r) * 77u + uint32(g) * 150u + uint32(b) * 29u) >> 8);
	}

	// =========================================================================
	//  §7  NkImage — fabriques bas niveau (Alloc, Wrap)
	// =========================================================================

	/**
	 * Alloue une image vide (pixels zeroed) de dimensions (w × h) et de format `fmt`.
	 *
	 * - Calcule le stride aligné sur 4 octets : stride = (w * bpp + 3) & ~3
	 *   (alignement standard attendu par la plupart des API graphiques).
	 * - Utilise placement new pour initialiser correctement les membres.
	 * - Le struct NkImage ET les pixels sont alloués via NkAlloc.
	 *
	 * @return Nouvelle image owning, ou nullptr si w/h/fmt invalides ou OOM.
	 */
	NkImage NkImage::Alloc(int32 w, int32 h, NkImagePixelFormat fmt) noexcept {
		NkImage img; // invalide tant qu'on ne lui a pas donne de pixels
		if (w <= 0 || h <= 0)
			return img;
		const int32 bpp = BytesPerPixelOf(fmt);
		if (!bpp)
			return img;

		// Stride aligne sur 4 octets
		const int32 stride = (w * bpp + 3) & ~3;
		uint8 *pixels = static_cast<uint8 *>(NkImageAllocZero(usize(stride) * h, 1));
		if (!pixels)
			return img; // OOM : image invalide, rien a defaire

		img.mPixels = pixels;
		img.mStride = stride;
		img.mWidth = w;
		img.mHeight = h;
		img.mFormat = fmt;
		img.mOwning = true;
		return img; // NRVO : ni copie ni move
	}

	/**
	 * Crée une vue non-owning sur un buffer pixel externe.
	 *
	 * L'image résultante n'est PAS owning : le destructeur ne libérera pas
	 * les pixels. L'appelant reste responsable de la durée de vie du buffer.
	 *
	 * Utile pour wrapper un buffer GPU, un fichier mappé en mémoire, etc.
	 *
	 * @param pixels  Pointeur vers les données pixel.
	 * @param w, h    Dimensions de l'image.
	 * @param fmt     Format pixel des données.
	 * @param stride  Stride en octets (0 = calculé automatiquement : w * bpp).
	 */
	NkImage NkImage::Wrap(uint8 *pixels, int32 w, int32 h, NkImagePixelFormat fmt, int32 stride) noexcept {
		NkImage img;
		img.mPixels = pixels;
		img.mWidth = w;
		img.mHeight = h;
		img.mFormat = fmt;
		img.mStride = (stride > 0) ? stride : w * BytesPerPixelOf(fmt);
		img.mOwning = false; // vue : ne possede pas les pixels
		return img;
	}

	/**
	 * Tone-mapping HDR → LDR.
	 * Délègue vers NkHDRCodec::ConvertToTexture.
	 *
	 * @see NkImage::ConvertToTexture dans NkImage.h pour la documentation complète.
	 */
	NkImage NkImage::ConvertToTexture(const NkImage &hdrImage, float exposure, float gamma) noexcept {
		return NkHDRCodec::ConvertToTexture(hdrImage, exposure, gamma);
	}

	// =========================================================================
	//  §8  NkImage — cycle de vie (destructeur, move, Free)
	// =========================================================================

	/**
	 * Destructeur.
	 * Si mOwning==true, libère uniquement le buffer pixel (pas le struct lui-même).
	 * Le struct est sur la stack (ou dans un autre objet) dans le cas de l'API
	 * instance ; il sera détruit normalement par le compilateur.
	 *
	 * Il n'y a plus d'instance du tas : toute NkImage est une valeur.
	 */
	NkImage::~NkImage() noexcept {
		if (mOwning && mPixels)
			NkImageFree(mPixels);
		// mPixels intentionnellement non remis à nullptr : le destructeur n'est
		// appelé qu'une seule fois et l'objet n'est plus accessible après.
	}

	/**
	 * Move constructor.
	 * Transfère la propriété du buffer sans copie ni allocation.
	 * Après le move, `other` est dans un état vide valide (IsValid()==false).
	 */
	NkImage::NkImage(NkImage &&other) noexcept
		: mPixels(other.mPixels), mWidth(other.mWidth), mHeight(other.mHeight), mStride(other.mStride),
		  mFormat(other.mFormat), mSrcFmt(other.mSrcFmt), mOwning(other.mOwning) {
		// Vide `other` pour éviter le double-free dans son destructeur
		other.mPixels = nullptr;
		other.mWidth = 0;
		other.mHeight = 0;
		other.mOwning = false;
	}

	/**
	 * Move assignment.
	 * Libère l'éventuel buffer existant dans *this, puis transfère depuis `other`.
	 * Self-assignment sécurisé (this == &other est testé).
	 */
	NkImage &NkImage::operator=(NkImage &&other) noexcept {
		if (this == &other)
			return *this;

		// Libère l'ancien buffer
		if (mOwning && mPixels)
			NkImageFree(mPixels);

		// Transfert
		mPixels = other.mPixels;
		mWidth = other.mWidth;
		mHeight = other.mHeight;
		mStride = other.mStride;
		mFormat = other.mFormat;
		mSrcFmt = other.mSrcFmt;
		mOwning = other.mOwning;

		// Vide `other`
		other.mPixels = nullptr;
		other.mWidth = 0;
		other.mHeight = 0;
		other.mOwning = false;
		return *this;
	}

	// -------------------------------------------------------------------------
	// [NkIResource] Unload — libère les pixels et remet *this à l'état vide,
	// SANS libérer le struct (contrairement à Free). Sûr sur pile comme heap.
	// -------------------------------------------------------------------------
	void NkImage::Unload() noexcept {
		if (mOwning && mPixels)
			NkImageFree(mPixels);
		mPixels = nullptr;
		mWidth = 0;
		mHeight = 0;
		mStride = 0;
		mFormat = NkImagePixelFormat::NK_ImagePixelFormat_Unknown;
		mSrcFmt = NkImageFormat::NK_ImageFormat_Unknown;
		mOwning = true;
	}

	// -------------------------------------------------------------------------
	// [NkIResource] LoadFromStream — lit l'intégralité du flux dans un buffer
	// temporaire puis décode via LoadFromMemory (détection auto du format).
	// -------------------------------------------------------------------------
	bool NkImage::LoadFromStream(NkStream &stream) {
		const usize size = stream.Size();
		if (size == 0)
			return false;

		uint8 *buf = static_cast<uint8 *>(NkImageAlloc(size));
		if (!buf)
			return false;

		stream.Seek(0);
		const usize read = stream.ReadRaw(buf, size);
		const bool ok = (read >= 4) && LoadFromMemory(buf, read, 0);

		NkImageFree(buf);
		return ok;
	}

	// -------------------------------------------------------------------------
	// [NkIResource] SaveToStream — encode en PNG (lossless universel) et écrit
	// le résultat dans le flux. Le buffer PNG (NkAlloc) est libéré via NkImageFree.
	// -------------------------------------------------------------------------
	bool NkImage::SaveToStream(NkStream &stream) const {
		if (!IsValid())
			return false;

		uint8 *png = nullptr;
		usize size = 0;
		if (!EncodePNG(png, size) || !png)
			return false;

		const usize written = stream.WriteRaw(png, size);
		NkImageFree(png); // EncodePNG alloue via NkAlloc → libération NKMemory
		return written == size;
	}

	// =========================================================================
	//  §9  NkImage — détection de format (magic bytes)
	// =========================================================================

	/**
	 * Détecte le format d'un fichier image depuis ses magic bytes.
	 *
	 * Chaque format image commence par une signature binaire unique :
	 *   PNG  : 89 50 4E 47  (‰PNG)
	 *   JPEG : FF D8 FF
	 *   BMP  : 42 4D       (BM)
	 *   QOI  : 71 6F 69 66  (qoif)
	 *   GIF  : 47 49 46 38  (GIF8)
	 *   ICO  : 00 00 01/02 00
	 *   HDR  : 23 3F         (#?)
	 *   EXR  : 76 2F 31 01   (little-endian 0x01312F76)
	 *   WebP : "RIFF", quatre octets de taille, "WEBP"
	 *   PPM/PGM/PBM : P1..P6
	 *   TGA  : détection heuristique (champ image type octet 2)
	 *   SVG  : balise <?xml ou <svg dans les 256 premiers octets
	 *
	 * @param data  Début du buffer image.
	 * @param size  Taille totale du buffer.
	 * @return Format détecté, ou NK_UNKNOWN si non reconnu.
	 */
	NkImageFormat NkImage::DetectFormat(const uint8 *data, usize size) noexcept {
		if (size < 4)
			return NkImageFormat::NK_ImageFormat_Unknown;

		// ── PNG : 89 50 4E 47 0D 0A 1A 0A ────────────────────────────────────
		if (size >= 8 && data[0] == 0x89 && data[1] == 'P' && data[2] == 'N' && data[3] == 'G')
			return NkImageFormat::NK_ImageFormat_PNG;

		// ── JPEG : commence par FF D8 FF ──────────────────────────────────────
		if (size >= 3 && data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF)
			return NkImageFormat::NK_ImageFormat_JPEG;

		// ── BMP : "BM" ────────────────────────────────────────────────────────
		if (size >= 2 && data[0] == 'B' && data[1] == 'M')
			return NkImageFormat::NK_ImageFormat_BMP;

		// ── QOI : "qoif" ──────────────────────────────────────────────────────
		if (size >= 4 && data[0] == 'q' && data[1] == 'o' && data[2] == 'i' && data[3] == 'f')
			return NkImageFormat::NK_ImageFormat_QOI;

		// ── GIF : "GIF8" (GIF87a ou GIF89a) ──────────────────────────────────
		if (size >= 4 && data[0] == 'G' && data[1] == 'I' && data[2] == 'F' && data[3] == '8')
			return NkImageFormat::NK_ImageFormat_GIF;

		// ── ICO/CUR : 00 00 01/02 00 ──────────────────────────────────────────
		if (size >= 4 && data[0] == 0 && data[1] == 0 && (data[2] == 1 || data[2] == 2) && data[3] == 0)
			return NkImageFormat::NK_ImageFormat_ICO;

		// ── HDR (Radiance RGBE) : commence par "#?" ───────────────────────────
		if (size >= 10 && data[0] == '#' && data[1] == '?')
			return NkImageFormat::NK_ImageFormat_HDR;

		// ── OpenEXR : magic 0x01312F76 (little-endian : 76 2F 31 01) ─────────
		if (size >= 4 && data[0] == 0x76 && data[1] == 0x2F && data[2] == 0x31 && data[3] == 0x01)
			return NkImageFormat::NK_ImageFormat_EXR;

		// ── WebP : "RIFF", la taille, puis "WEBP" ─────────────────────────────
		if (size >= 12 && data[0] == 'R' && data[1] == 'I' && data[2] == 'F' && data[3] == 'F' && data[8] == 'W' &&
			data[9] == 'E' && data[10] == 'B' && data[11] == 'P')
			return NkImageFormat::NK_ImageFormat_WebP;

		// ── PBM/PGM/PPM : commence par "P" suivi d'un chiffre 1..6 ────────────
		if (size >= 2 && data[0] == 'P' && data[1] >= '1' && data[1] <= '6') {
			if (data[1] == '1' || data[1] == '4')
				return NkImageFormat::NK_ImageFormat_PBM;
			if (data[1] == '2' || data[1] == '5')
				return NkImageFormat::NK_ImageFormat_PGM;
			return NkImageFormat::NK_ImageFormat_PPM; // P3 ou P6
		}

		// ── TGA : détection heuristique via le champ "image type" (octet 2) ───
		// Les valeurs valides connues : 0 (aucune image), 1 (colormap),
		// 2 (true-color), 3 (grayscale), 9/10/11 (variantes RLE).
		// Note : TGA n'a pas de magic bytes, cette détection peut avoir des
		// faux positifs, mais c'est la convention standard.
		if (size >= 18) {
			uint8 it = data[2];
			if (it == 0 || it == 1 || it == 2 || it == 3 || it == 9 || it == 10 || it == 11)
				return NkImageFormat::NK_ImageFormat_TGA;
		}

		// ── SVG : fichier XML contenant la balise <svg ─────────────────────────
		// Tolère un BOM UTF-8 (EF BB BF) et des espaces blancs avant la balise.
		// On cherche "<?xml" ou "<svg" dans les ~256 premiers octets.
		{
			usize off = 0;
			// Saute l'éventuel BOM UTF-8
			if (size >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF)
				off = 3;

			// Saute les espaces blancs
			while (off < size && (data[off] == ' ' || data[off] == '\t' || data[off] == '\n' || data[off] == '\r'))
				++off;

			// Limite la recherche aux 256 premiers octets utiles
			const usize end = (size < off + 256) ? size : (off + 256);

			// Helper lambda : comparaison insensible à la casse du littéral
			auto match = [&](const char *lit, usize litLen) -> bool {
				if (off + litLen > size)
					return false;
				for (usize k = 0; k < litLen; ++k)
					if (data[off + k] != (uint8)lit[k])
						return false;
				return true;
			};

			// Teste "<?xml" et "<svg" au début (après BOM/espaces)
			if (match("<?xml", 5) || match("<svg", 4))
				return NkImageFormat::NK_ImageFormat_SVG;

			// Scan plus large : l'en-tête XML peut contenir un DOCTYPE ou
			// des commentaires avant le tag <svg.
			for (usize i = off; i + 4 < end; ++i) {
				if (data[i] == '<' && data[i + 1] == 's' && data[i + 2] == 'v' && data[i + 3] == 'g' &&
					(data[i + 4] == ' ' || data[i + 4] == '\t' || data[i + 4] == '\n' || data[i + 4] == '>'))
					return NkImageFormat::NK_ImageFormat_SVG;
			}
		}

		return NkImageFormat::NK_ImageFormat_Unknown;
	}

	// =========================================================================
	//  §10  NkImage — dispatch vers les codecs
	// =========================================================================

	/**
	 * Dispatch vers le codec approprié selon le format détecté, puis conversion
	 * de canaux si `desired` > 0 et différent du format natif.
	 *
	 * @param data    Buffer encodé.
	 * @param size    Taille du buffer.
	 * @param desired Nombre de canaux souhaités (0 = natif).
	 * @param fmt     Format identifié par DetectFormat().
	 * @return Nouvelle image décodée (owning), ou nullptr en cas d'échec.
	 */
	NkImage NkImage::Dispatch(const uint8 *data, usize size, int32 desired, NkImageFormat fmt) noexcept {
		NkImage img;

		// Selectionne le codec selon le format de fichier
		switch (fmt) {
			case NkImageFormat::NK_ImageFormat_PNG:
				img = NkPNGCodec::Decode(data, size);
				break;
			case NkImageFormat::NK_ImageFormat_JPEG:
				img = NkJPEGCodec::Decode(data, size);
				break;
			case NkImageFormat::NK_ImageFormat_BMP:
				img = NkBMPCodec::Decode(data, size);
				break;
			case NkImageFormat::NK_ImageFormat_TGA:
				img = NkTGACodec::Decode(data, size);
				break;
			case NkImageFormat::NK_ImageFormat_HDR:
				img = NkHDRCodec::Decode(data, size);
				break;
			case NkImageFormat::NK_ImageFormat_EXR:
				img = NkEXRCodec::Decode(data, size);
				break;
			// PPM/PGM/PBM : meme codec (NetPBM)
			case NkImageFormat::NK_ImageFormat_PPM:
			case NkImageFormat::NK_ImageFormat_PGM:
			case NkImageFormat::NK_ImageFormat_PBM:
				img = NkPPMCodec::Decode(data, size);
				break;
			case NkImageFormat::NK_ImageFormat_QOI:
				img = NkQOICodec::Decode(data, size);
				break;
			case NkImageFormat::NK_ImageFormat_GIF:
				img = NkGIFCodec::Decode(data, size);
				break;
			case NkImageFormat::NK_ImageFormat_ICO:
				img = NkICOCodec::Decode(data, size);
				break;
			case NkImageFormat::NK_ImageFormat_SVG:
				img = NkSVGCodec::Decode(data, size);
				break;
			case NkImageFormat::NK_ImageFormat_WebP:
				img = NkWebPCodec::Decode(data, size);
				break;
			default:
				return img; // format inconnu : image invalide
		}

		if (!img.IsValid())
			return img;

		// Conversion de canaux si demandee et differente du decodage natif
		if (desired > 0 && desired != img.Channels()) {
			NkImagePixelFormat tgt = desired == 1	? NkImagePixelFormat::NK_ImagePixelFormat_Gray_8
									 : desired == 2 ? NkImagePixelFormat::NK_ImagePixelFormat_Gray_A16
									 : desired == 3 ? NkImagePixelFormat::NK_ImagePixelFormat_RGB24
													: NkImagePixelFormat::NK_ImagePixelFormat_RGBA32;
			// L'intermediaire se detruit tout seul en sortant de la portee
			return img.Convert(tgt);
		}
		return img;
	}

	// =========================================================================
	//  §12  NkImage — API INSTANCE : Create / Load
	//       Ces méthodes opèrent sur *this, libèrent l'ancien buffer si besoin,
	//       et retournent bool. Pensées pour une utilisation en valeur :
	//         NkImage img; img.Load("foo.png");
	// =========================================================================

	/**
	 * (API instance) Crée une image dans *this.
	 * Libère l'éventuel buffer précédent avant d'allouer le nouveau.
	 *
	 * Délègue vers la fabrique statique Create(width, height, desiredChannels, color)
	 * puis "vole" le buffer alloué (transfère l'ownership).
	 */
	bool NkImage::Create(uint32 width, uint32 height, math::NkColor color, int32 desiredChannels) noexcept {
		NkImage tmp = NkImage::Create(width, height, desiredChannels, color.ToUint32());
		if (!tmp.IsValid())
			return false; // *this est laissee INTACTE : rien n'a ete libere

		// move-assign : libere l'ancien buffer de *this et vole celui de tmp
		*this = traits::NkMove(tmp);
		return true;
	}

	/**
	 * (API instance) Charge une image depuis un fichier dans *this.
	 * Libère l'éventuel buffer précédent, délègue vers LoadFromMemoryImpl.
	 */
	bool NkImage::Load(const char *path, int32 desiredChannels) noexcept {
		if (!path)
			return false;

		NkFile file(path, NkFileMode::NK_FileMode_Read_Binary);
		if (!file.IsOpen())
			return false;

		const nk_int64 sz = file.GetSize();
		if (sz <= 0)
			return false;

		uint8 *buf = static_cast<uint8 *>(NkImageAlloc(usize(sz)));
		if (!buf)
			return false;

		const usize rd = file.Read(buf, usize(sz));
		bool ok = false;
		if (rd == usize(sz)) {
			ok = LoadFromMemoryImpl(buf, rd, desiredChannels);
		}
		NkImageFree(buf);
		return ok;
	}

	/**
	 * (API instance) Charge depuis un buffer void*.
	 * Surcharge pratique pour les APIs C (ex: fread produit des void*).
	 * Délègue vers la surcharge uint8* après un cast.
	 */
	bool NkImage::LoadFromMemory(const void *data, usize size, int32 desiredChannels) noexcept {
		if (!data)
			return false;
		return LoadFromMemory(static_cast<const uint8 *>(data), size, desiredChannels);
	}

	/**
	 * (API instance) Charge depuis un buffer uint8*.
	 * C'est l'implémentation réelle ; délègue vers LoadFromMemoryImpl.
	 */
	bool NkImage::LoadFromMemory(const uint8 *data, usize size, int32 desiredChannels) noexcept {
		if (!data || size < 4)
			return false;
		return LoadFromMemoryImpl(data, size, desiredChannels);
	}

	/**
	 * Helper interne partagé par Load() et LoadFromMemory() (API instance).
	 *
	 * Libère l'ancien buffer, détecte le format, décode, et transfère le résultat
	 * dans *this en volant le buffer de l'image temporaire.
	 */
	bool NkImage::LoadFromMemoryImpl(const uint8 *data, usize size, int32 desiredChannels) noexcept {
		// Detection et decodage via la voie fabrique
		NkImageFormat fmt = DetectFormat(data, size);
		if (fmt == NkImageFormat::NK_ImageFormat_Unknown)
			return false;

		NkImage tmp = Dispatch(data, size, desiredChannels, fmt);
		if (!tmp.IsValid())
			return false; // *this est laissee INTACTE

		// move-assign : libere l'ancien buffer de *this et vole celui de tmp
		*this = traits::NkMove(tmp);
		mSrcFmt = fmt; // fmt detecte localement, pas celui de tmp
		return true;
	}

	// =========================================================================
	//  §13  NkImage — fabriques statiques Create
	// =========================================================================

	/**
	 * Crée une image heap-allouée avec format pixel explicite.
	 * C'est le cœur de la logique : la surcharge par desiredChannels délègue ici.
	 *
	 * @param width, height  Dimensions (> 0).
	 * @param fmt            Format pixel cible.
	 * @param color          RGBA packed big-endian 0xRRGGBBAA (0 = transparent black).
	 */
	NkImage NkImage::Create(uint32 width, uint32 height, NkImagePixelFormat fmt, uint32 color) noexcept {
		NkImage img;
		if (width == 0 || height == 0)
			return img;
		if (fmt == NkImagePixelFormat::NK_ImagePixelFormat_Unknown)
			return img;

		img = Alloc(int32(width), int32(height), fmt);
		if (!img.IsValid())
			return img;

		// color == 0 (transparent black) → Alloc a déjà zerofill, pas de travail
		if (color == 0)
			return img;

		// Décompose la couleur RGBA packed big-endian (convention 0xRRGGBBAA)
		const uint8 cr = uint8((color >> 24) & 0xFF); // R
		const uint8 cg = uint8((color >> 16) & 0xFF); // G
		const uint8 cb = uint8((color >> 8) & 0xFF);  // B
		const uint8 ca = uint8(color & 0xFF);		  // A

		const int32 bpp = img.BytesPP();

		// Remplit chaque pixel selon le format
		for (int32 y = 0; y < img.mHeight; ++y) {
			uint8 *row = img.RowPtr(y);
			for (int32 x = 0; x < img.mWidth; ++x) {
				uint8 *p = row + x * bpp;
				switch (fmt) {
					case NkImagePixelFormat::NK_ImagePixelFormat_Gray_8:
						// Luminance perceptuelle (pas de canal alpha)
						p[0] = NkImageLuma(cr, cg, cb);
						break;

					case NkImagePixelFormat::NK_ImagePixelFormat_Gray_A16:
						p[0] = NkImageLuma(cr, cg, cb);
						p[1] = ca;
						break;

					case NkImagePixelFormat::NK_ImagePixelFormat_RGB24:
						p[0] = cr;
						p[1] = cg;
						p[2] = cb;
						break;

					case NkImagePixelFormat::NK_ImagePixelFormat_RGBA32:
						p[0] = cr;
						p[1] = cg;
						p[2] = cb;
						p[3] = ca;
						break;

					case NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F: {
						// Encode la couleur en flottant normalisé [0.0, 1.0]
						// L'alpha est ignoré (format sans canal alpha)
						float *fp = reinterpret_cast<float *>(p);
						fp[0] = cr / 255.0f;
						fp[1] = cg / 255.0f;
						fp[2] = cb / 255.0f;
						break;
					}
					case NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F: {
						float *fp = reinterpret_cast<float *>(p);
						fp[0] = cr / 255.0f;
						fp[1] = cg / 255.0f;
						fp[2] = cb / 255.0f;
						fp[3] = ca / 255.0f;
						break;
					}
					default:
						break;
				}
			}
		}
		return img;
	}

	/**
	 * Crée une image heap-allouée avec desiredChannels.
	 * Mappe le nombre de canaux vers un NkImagePixelFormat puis délègue
	 * vers Create(width, height, fmt, color).
	 */
	NkImage NkImage::Create(uint32 width, uint32 height, int32 desiredChannels, uint32 color) noexcept {
		NkImagePixelFormat fmt;
		switch (desiredChannels) {
			case 1:
				fmt = NkImagePixelFormat::NK_ImagePixelFormat_Gray_8;
				break;
			case 2:
				fmt = NkImagePixelFormat::NK_ImagePixelFormat_Gray_A16;
				break;
			case 3:
				fmt = NkImagePixelFormat::NK_ImagePixelFormat_RGB24;
				break;
			case 0: // 0 -> RGBA32 par defaut (comportement le plus sur)
			case 4:
				fmt = NkImagePixelFormat::NK_ImagePixelFormat_RGBA32;
				break;
			default:
				return NkImage(); // valeur invalide -> echec explicite
		}
		return Create(width, height, fmt, color);
	}

	// =========================================================================
	//  §14  NkImage — sauvegarde sur disque
	// =========================================================================

	/**
	 * Helper : écrit un buffer en mémoire dans un fichier binaire.
	 * Utilise fopen/fwrite/fclose standard (pas NkFile, pour éviter les
	 * dépendances circulaires dans les chemins de sauvegarde).
	 *
	 * @param path  Chemin du fichier destination.
	 * @param data  Buffer à écrire.
	 * @param size  Taille du buffer.
	 * @return true si tous les octets ont été écrits.
	 */
	static bool NkImageWriteFile(const char *path, const uint8 *data, usize size) noexcept {
		FILE *f = ::fopen(path, "wb");
		if (!f)
			return false;
		bool ok = (::fwrite(data, 1, size, f) == size);
		::fclose(f);
		return ok;
	}

	/**
	 * Extrait l'extension d'un chemin (sans le point).
	 * Retourne un pointeur vers le dernier "." dans le chemin,
	 * ou vers la fin de la chaîne si aucun "." n'est trouvé.
	 * Exemple : "photo.jpg" → "jpg"
	 */
	static const char *NkImageFileExtension(const char *path) noexcept {
		const char *ext = nullptr;
		for (const char *p = path; *p; ++p) {
			if (*p == '.')
				ext = p;
		}
		return ext ? ext + 1 : "";
	}

	/**
	 * Comparaison insensible à la casse de deux chaînes ASCII.
	 * Utilise (c | 32) pour normaliser les majuscules en minuscules.
	 */
	static bool NkImageEqualsNoCase(const char *a, const char *b) noexcept {
		while (*a && *b) {
			if (((*a) | 32) != ((*b) | 32))
				return false;
			++a;
			++b;
		}
		return *a == *b;
	}

	/**
	 * Sauvegarde dans le format déduit de l'extension du chemin.
	 * Extensions reconnues : png, jpg/jpeg, bmp, tga, ppm/pgm, hdr, qoi.
	 *
	 * @param quality  Qualité JPEG [1–100], ignoré pour les autres formats.
	 */
	bool NkImage::Save(const char *path, int32 quality) const noexcept {
		const char *ext = NkImageFileExtension(path);
		if (NkImageEqualsNoCase(ext, "png"))
			return SavePNG(path);
		if (NkImageEqualsNoCase(ext, "jpg") || NkImageEqualsNoCase(ext, "jpeg"))
			return SaveJPEG(path, quality);
		if (NkImageEqualsNoCase(ext, "bmp"))
			return SaveBMP(path);
		if (NkImageEqualsNoCase(ext, "tga"))
			return SaveTGA(path);
		if (NkImageEqualsNoCase(ext, "ppm") || NkImageEqualsNoCase(ext, "pgm"))
			return SavePPM(path);
		if (NkImageEqualsNoCase(ext, "hdr"))
			return SaveHDR(path);
		if (NkImageEqualsNoCase(ext, "exr"))
			return SaveEXR(path);
		if (NkImageEqualsNoCase(ext, "qoi"))
			return SaveQOI(path);
		if (NkImageEqualsNoCase(ext, "gif"))
			return SaveGIF(path);
		if (NkImageEqualsNoCase(ext, "webp"))
			return SaveWebP(path, true, quality);
		return false; // extension non reconnue
	}

	/** Encode en PNG et écrit sur disque. */
	bool NkImage::SavePNG(const char *path) const noexcept {
		uint8 *data = nullptr;
		usize size = 0;
		if (!EncodePNG(data, size))
			return false;
		bool ok = NkImageWriteFile(path, data, size);
		NkImageFree(data);
		return ok;
	}

	/** Encode en JPEG et écrit sur disque. */
	bool NkImage::SaveJPEG(const char *path, int32 quality) const noexcept {
		uint8 *data = nullptr;
		usize size = 0;
		if (!EncodeJPEG(data, size, quality))
			return false;
		bool ok = NkImageWriteFile(path, data, size);
		NkImageFree(data);
		return ok;
	}

	/** Encode en BMP et écrit sur disque. */
	bool NkImage::SaveBMP(const char *path) const noexcept {
		uint8 *data = nullptr;
		usize size = 0;
		if (!EncodeBMP(data, size))
			return false;
		bool ok = NkImageWriteFile(path, data, size);
		NkImageFree(data);
		return ok;
	}

	/** Encode en TGA et écrit sur disque. */
	bool NkImage::SaveTGA(const char *path) const noexcept {
		uint8 *data = nullptr;
		usize size = 0;
		if (!EncodeTGA(data, size))
			return false;
		bool ok = NkImageWriteFile(path, data, size);
		NkImageFree(data);
		return ok;
	}

	/** Délègue l'encodage PPM directement au codec (écriture en texte). */
	bool NkImage::SavePPM(const char *path) const noexcept {
		return NkPPMCodec::Encode(*this, path);
	}

	/** Délègue l'encodage HDR directement au codec. */
	bool NkImage::SaveHDR(const char *path) const noexcept {
		return NkHDRCodec::Encode(*this, path);
	}

	/** Encode en EXR (scanline FLOAT, NONE) et écrit sur disque. */
	bool NkImage::SaveEXR(const char *path) const noexcept {
		uint8 *data = nullptr;
		usize size = 0;
		if (!NkEXRCodec::Encode(*this, data, size))
			return false;
		bool ok = NkImageWriteFile(path, data, size);
		NkImageFree(data);
		return ok;
	}

	/** Encode en QOI et écrit sur disque. */
	bool NkImage::SaveQOI(const char *path) const noexcept {
		uint8 *data = nullptr;
		usize size = 0;
		if (!EncodeQOI(data, size))
			return false;
		bool ok = NkImageWriteFile(path, data, size);
		NkImageFree(data);
		return ok;
	}

	/** Encode en GIF (palette 256 via median-cut + LZW) et écrit sur disque. */
	bool NkImage::SaveGIF(const char *path) const noexcept {
		uint8 *data = nullptr;
		usize size = 0;
		if (!NkGIFCodec::Encode(*this, data, size))
			return false;
		bool ok = NkImageWriteFile(path, data, size);
		NkImageFree(data);
		return ok;
	}

	/**
	 * Encode en WebP et écrit sur disque. Toujours SANS PERTE : l'écriture avec pertes
	 * n'existe pas encore, `lossless` et `quality` sont gardés pour elle.
	 */
	bool NkImage::SaveWebP(const char *path, bool lossless, int32 quality) const noexcept {
		uint8 *data = nullptr;
		usize size = 0;
		if (!NkWebPCodec::Encode(*this, data, size, lossless, quality))
			return false;
		bool ok = NkImageWriteFile(path, data, size);
		NkImageFree(data);
		return ok;
	}

	/**
	 * SaveSVG — non implémenté.
	 * L'encodage raster → SVG (vectorisation) n'est pas dans le scope.
	 */
	bool NkImage::SaveSVG(const char *) const noexcept {
		return false;
	}

	// =========================================================================
	//  §15  NkImage — encodage en mémoire
	//       Les buffers produits par ces méthodes DOIVENT être libérés avec
	//       nkentseu::memory::NkFree(ptr). Ne pas utiliser std::free.
	// =========================================================================

	/** Encode l'image en PNG dans un buffer heap. */
	bool NkImage::EncodePNG(uint8 *&out, usize &size) const noexcept {
		return NkPNGCodec::Encode(*this, out, size);
	}

	/** Encode l'image en JPEG dans un buffer heap. */
	bool NkImage::EncodeJPEG(uint8 *&out, usize &size, int32 quality) const noexcept {
		return NkJPEGCodec::Encode(*this, out, size, quality);
	}

	/** Encode l'image en BMP dans un buffer heap. */
	bool NkImage::EncodeBMP(uint8 *&out, usize &size) const noexcept {
		return NkBMPCodec::Encode(*this, out, size);
	}

	/** Encode l'image en TGA dans un buffer heap. */
	bool NkImage::EncodeTGA(uint8 *&out, usize &size) const noexcept {
		return NkTGACodec::Encode(*this, out, size);
	}

	/** Encode l'image en QOI dans un buffer heap. */
	bool NkImage::EncodeQOI(uint8 *&out, usize &size) const noexcept {
		return NkQOICodec::Encode(*this, out, size);
	}

	// =========================================================================
	//  §16  NkImage — conversion de canaux (interne)
	// =========================================================================

	/**
	 * Conversion bas niveau de canaux pour des données pixel brutes 8 bits.
	 *
	 * Gère toutes les combinaisons via la luminance perceptuelle NkImageLuma() :
	 *   - 1→1 : identité
	 *   - 1→2 : Y + alpha=255
	 *   - 1→3 : Y,Y,Y (gris → RGB)
	 *   - 1→4 : Y,Y,Y,255
	 *   - 3→1 : Y = luma(R,G,B)
	 *   - 3→4 : R,G,B + alpha=255
	 *   - 4→1 : Y = luma(R,G,B) (alpha ignoré)
	 *   - 4→3 : R,G,B (alpha ignoré)
	 *   - etc.
	 *
	 * Le buffer de destination est aligné sur 4 octets par ligne :
	 *   dstStride = (w * dstChannels + 3) & ~3
	 *
	 * @param src       Buffer source (données pixel brutes).
	 * @param w, h      Dimensions de l'image.
	 * @param srcCh     Nombre de canaux sources.
	 * @param dstCh     Nombre de canaux cibles.
	 * @param srcStride Stride du buffer source en octets.
	 * @return Buffer destination alloué via NkImageAllocZero, ou nullptr si OOM.
	 *
	 * @note Uniquement pour les formats LDR 8 bits/canal.
	 *       Les conversions HDR sont gérées dans Convert().
	 */
	uint8 *NkImage::ConvertChannels(const uint8 *src, int32 w, int32 h, int32 srcCh, int32 dstCh,
									int32 srcStride) noexcept {
		const int32 dstStride = (w * dstCh + 3) & ~3;
		uint8 *dst = static_cast<uint8 *>(NkImageAllocZero(usize(dstStride) * h, 1));
		if (!dst)
			return nullptr;

		for (int32 y = 0; y < h; ++y) {
			const uint8 *srcRow = src + usize(y) * srcStride;
			uint8 *dstRow = dst + usize(y) * dstStride;

			for (int32 x = 0; x < w; ++x) {
				const uint8 *sp = srcRow + x * srcCh;
				uint8 *dp = dstRow + x * dstCh;

				// Extraction des composantes sources avec repli gracieux
				uint8 r = sp[0];
				// 25/12/2026 : une source grise à 2 canaux (Gray_A16) porte l'alpha en sp[1] ; avant, il était
				// lu comme le vert et l'alpha rendu opaque. Anciennes lignes :
				// uint8 g = (srcCh > 1) ? sp[1] : r; // grayscale → répète R
				// uint8 a = (srcCh > 3) ? sp[3] : 255; // alpha par défaut = opaque
				uint8 g = (srcCh > 2) ? sp[1] : r; // gris (1 ou 2 canaux) : répète la luminance
				uint8 b = (srcCh > 2) ? sp[2] : r;
				uint8 a = (srcCh == 2) ? sp[1] : (srcCh > 3) ? sp[3] : 255; // alpha par défaut = opaque

				// Remplissage destination
				switch (dstCh) {
					case 1:
						dp[0] = NkImageLuma(r, g, b);
						break;
					case 2:
						dp[0] = NkImageLuma(r, g, b);
						dp[1] = a;
						break;
					case 3:
						dp[0] = r;
						dp[1] = g;
						dp[2] = b;
						break;
					case 4:
						dp[0] = r;
						dp[1] = g;
						dp[2] = b;
						dp[3] = a;
						break;
					default:
						break;
				}
			}
		}
		return dst;
	}

	// =========================================================================
	//  §17  NkImage — conversion de format (Convert)
	// =========================================================================

	/**
	 * Convertit l'image vers un nouveau format pixel `nf`.
	 *
	 * Si nf == mFormat : clone pur (copie mémoire directe, pas de conversion).
	 *
	 * Conversions supportées :
	 *   - LDR ↔ LDR : via ConvertChannels (luminance perceptuelle).
	 *   - HDR → LDR  : chaque flottant borné à [0, 1] puis arrondi sur 0..255.
	 *   - LDR → HDR  : chaque octet divisé par 255 ; HDR → HDR : flottants recopiés.
	 *   25/12/2026 : avant, les trois passaient par ConvertChannels, qui lit un octet par canal : les flottants
	 *   étaient lus comme des octets, et vers un format flottant le pas de ligne annoncé (4 octets par canal)
	 *   dépassait le tampon alloué (1 octet par canal).
	 *
	 * Note : pour un tone-mapping HDR → LDR de qualité, utiliser
	 * ConvertToTexture() qui applique exposure et gamma correction.
	 *
	 * @return Nouvelle image owning au format `nf`, ou nullptr si échec.
	 */
	NkImage NkImage::Convert(NkImagePixelFormat nf) const noexcept {
		NkImage out;
		if (!IsValid())
			return out;

		// Meme format : clone direct sans passer par ConvertChannels
		if (nf == mFormat) {
			out = Alloc(mWidth, mHeight, mFormat);
			if (out.IsValid()) {
				NkImageCopyBytes(out.mPixels, mPixels, TotalBytes());
				out.mSrcFmt = mSrcFmt;
			}
			return out;
		}

		// Nombre de canaux destination
		const int32 dstCh = ChannelsOf(nf);
		if (!dstCh)
			return out;

		// 25/12/2026 : un format flottant d'un côté ou de l'autre se convertit ici, valeur par valeur, dans une
		// image allouée au pas de ligne de son format (ConvertChannels ne connaît que les octets).
		const bool srcF = IsHDR();
		const bool dstF = (nf == NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F ||
						   nf == NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F);
		if (srcF || dstF) {
			out = Alloc(mWidth, mHeight, nf);
			if (!out.IsValid())
				return out;
			const int32 sc = Channels();
			for (int32 y = 0; y < mHeight; ++y) {
				const uint8 *srcRow = RowPtr(y);
				uint8 *dstRow = out.RowPtr(y);
				for (int32 x = 0; x < mWidth; ++x) {
					float32 v[4];
					if (srcF) {
						const float32 *sp = reinterpret_cast<const float32 *>(srcRow) + usize(x) * usize(sc);
						v[0] = sp[0];
						v[1] = sp[1];
						v[2] = sp[2];
						v[3] = (sc > 3) ? sp[3] : 1.0f;
					} else {
						const uint8 *sp = srcRow + usize(x) * usize(sc);
						v[0] = float32(sp[0]) / 255.0f;
						v[1] = (sc > 2) ? float32(sp[1]) / 255.0f : v[0]; // gris : répète la luminance
						v[2] = (sc > 2) ? float32(sp[2]) / 255.0f : v[0];
						v[3] = (sc == 2) ? float32(sp[1]) / 255.0f : (sc > 3) ? float32(sp[3]) / 255.0f : 1.0f;
					}
					if (dstF) {
						float32 *dp = reinterpret_cast<float32 *>(dstRow) + usize(x) * usize(dstCh);
						for (int32 c = 0; c < dstCh; ++c)
							dp[c] = v[c];
					} else {
						uint8 o[4];
						for (int32 c = 0; c < 4; ++c) {
							const float32 b = v[c] < 0.0f ? 0.0f : (v[c] > 1.0f ? 1.0f : v[c]);
							o[c] = uint8(b * 255.0f + 0.5f);
						}
						uint8 *dp = dstRow + usize(x) * usize(dstCh);
						if (dstCh <= 2) {
							dp[0] = NkImageLuma(o[0], o[1], o[2]);
							if (dstCh == 2)
								dp[1] = o[3];
						} else {
							for (int32 c = 0; c < dstCh; ++c)
								dp[c] = o[c];
						}
					}
				}
			}
			out.mSrcFmt = mSrcFmt;
			return out;
		}

		// Conversion bas niveau des pixels (formats de 8 bits par canal des deux côtés)
		uint8 *pix = ConvertChannels(mPixels, mWidth, mHeight, Channels(), dstCh, mStride);
		if (!pix)
			return out;

		// Construit la nouvelle image autour du buffer converti
		out.mPixels = pix;
		out.mWidth = mWidth;
		out.mHeight = mHeight;
		out.mFormat = nf;
		out.mStride = (mWidth * BytesPerPixelOf(nf) + 3) & ~3;
		out.mOwning = true;
		out.mSrcFmt = mSrcFmt;
		return out;
	}

	// =========================================================================
	//  §18  NkImage — copies (Copy, CopyTo, CopyAs)
	// =========================================================================

	/**
	 * Clone profond (API statique).
	 * Retourne une nouvelle image heap-allouée avec les mêmes pixels et format.
	 * Copie ligne par ligne (respecte le stride).
	 *
	 * @return Nouvelle image owning, ou nullptr si *this invalide ou OOM.
	 */
	NkImage NkImage::Copy() const noexcept {
		NkImage dst;
		if (!IsValid())
			return dst;

		dst = Alloc(mWidth, mHeight, mFormat);
		if (!dst.IsValid())
			return dst;

		// Copie ligne par ligne : on copie mWidth*bpp octets utiles (pas le padding).
		const int32 rowBytes = mWidth * BytesPP();
		for (int32 y = 0; y < mHeight; ++y) {
			NkImageCopyBytes(dst.RowPtr(y), RowPtr(y), rowBytes);
		}
		dst.mSrcFmt = mSrcFmt;
		return dst;
	}

	/**
	 * Copie *this dans une image existante `dst` (API instance).
	 * Aucune allocation. Exige même format ET mêmes dimensions.
	 *
	 * @return false si les images sont incompatibles, sans modifier `dst`.
	 */
	bool NkImage::CopyTo(NkImage &dst) const noexcept {
		if (!IsValid() || !dst.IsValid())
			return false;
		if (mFormat != dst.mFormat)
			return false;
		if (mWidth != dst.mWidth || mHeight != dst.mHeight)
			return false;

		const int32 rowBytes = mWidth * BytesPP();
		for (int32 y = 0; y < mHeight; ++y) {
			NkImageCopyBytes(dst.RowPtr(y), RowPtr(y), rowBytes);
		}
		dst.mSrcFmt = mSrcFmt;
		return true;
	}

	/**
	 * Clone avec conversion de format (API statique).
	 * Si fmt == mFormat → Copy() direct (pas de conversion inutile).
	 * Sinon → Convert() gère les cas LDR↔LDR et HDR↔LDR.
	 *
	 * @return Nouvelle image owning au format `fmt`, ou nullptr si invalide/inconnu.
	 */
	NkImage NkImage::CopyAs(NkImagePixelFormat fmt) const noexcept {
		NkImage dst;
		if (!IsValid())
			return dst;
		if (fmt == NkImagePixelFormat::NK_ImagePixelFormat_Unknown)
			return dst;

		// Meme format -> clone direct, plus rapide que passer par Convert()
		if (fmt == mFormat)
			return Copy();

		// Format different -> Convert() gere toutes les conversions
		dst = Convert(fmt);
		if (dst.IsValid())
			dst.mSrcFmt = mSrcFmt;
		return dst;
	}

	/**
	 * Copie une région de `src` dans *this à (dstX, dstY) (API instance).
	 *
	 * Résolution de la région source :
	 *   - area (0,0,0,0) → image entière.
	 *   - area.width/height > 0 → sous-région de src.
	 *
	 * Modes de débordement :
	 *   - clip=true  : ajuste silencieusement les coordonnées pour rester
	 *                  dans les bornes (comportement défensif par défaut).
	 *   - clip=false : retourne false si quoi que ce soit dépasse les bornes.
	 *
	 * @param src   Image source (même format que *this).
	 * @param dstX  Colonne de destination dans *this.
	 * @param dstY  Ligne de destination dans *this.
	 * @param area  Région source à copier (left, top, width, height).
	 * @param clip  Mode de gestion des débordements.
	 */
	bool NkImage::Copy(const NkImage &src, int32 dstX, int32 dstY, const math::NkIntRect &area, bool clip) noexcept {
		if (!IsValid() || !src.IsValid())
			return false;
		if (mFormat != src.mFormat)
			return false;

		// Résolution de la région source (0,0,0,0 = image entière)
		int32 srcX = area.left;
		int32 srcY = area.top;
		int32 srcW = (area.width > 0) ? area.width : src.mWidth;
		int32 srcH = (area.height > 0) ? area.height : src.mHeight;

		if (!clip) {
			// Mode strict : tout doit être dans les bornes
			if (srcX < 0 || srcY < 0 || srcX + srcW > src.mWidth || srcY + srcH > src.mHeight)
				return false;
			if (dstX < 0 || dstY < 0 || dstX + srcW > mWidth || dstY + srcH > mHeight)
				return false;
		}

		// Clipping de la région source et destination
		// — bord gauche source
		if (srcX < 0) {
			dstX -= srcX;
			srcW += srcX;
			srcX = 0;
		}
		// — bord haut source
		if (srcY < 0) {
			dstY -= srcY;
			srcH += srcY;
			srcY = 0;
		}
		// — bord droit source
		if (srcX + srcW > src.mWidth)
			srcW = src.mWidth - srcX;
		// — bord bas source
		if (srcY + srcH > src.mHeight)
			srcH = src.mHeight - srcY;
		// — bord gauche destination
		if (dstX < 0) {
			srcX -= dstX;
			srcW += dstX;
			dstX = 0;
		}
		// — bord haut destination
		if (dstY < 0) {
			srcY -= dstY;
			srcH += dstY;
			dstY = 0;
		}
		// — bord droit destination
		if (dstX + srcW > mWidth)
			srcW = mWidth - dstX;
		// — bord bas destination
		if (dstY + srcH > mHeight)
			srcH = mHeight - dstY;

		// Après clipping il peut ne rien rester (pas une erreur)
		if (srcW <= 0 || srcH <= 0)
			return true;

		const int32 bpp = BytesPP();
		const int32 rowBytes = srcW * bpp;

		for (int32 row = 0; row < srcH; ++row) {
			const uint8 *srcPtr = src.RowPtr(srcY + row) + srcX * bpp;
			uint8 *dstPtr = RowPtr(dstY + row) + dstX * bpp;
			NkImageCopyBytes(dstPtr, srcPtr, rowBytes);
		}
		return true;
	}

	// =========================================================================
	//  §19  NkImage — manipulation in-place
	// =========================================================================

	/**
	 * Retourne l'image verticalement (flip autour de l'axe horizontal).
	 * La ligne 0 devient la dernière ligne, et vice-versa.
	 * Utile pour réconcilier les conventions Y-up (OpenGL) et Y-down (DIBs).
	 * Alloue temporairement un buffer d'une ligne (mStride octets).
	 */
	void NkImage::FlipVertical() noexcept {
		if (!IsValid())
			return;

		uint8 *tmp = static_cast<uint8 *>(NkImageAlloc(mStride));
		if (!tmp)
			return; // OOM : on ne peut pas flip sans buffer temporaire

		for (int32 y = 0; y < mHeight / 2; ++y) {
			// Échange la ligne y avec la ligne symétrique
			NkImageCopyBytes(tmp, RowPtr(y), mStride);
			NkImageCopyBytes(RowPtr(y), RowPtr(mHeight - 1 - y), mStride);
			NkImageCopyBytes(RowPtr(mHeight - 1 - y), tmp, mStride);
		}
		NkImageFree(tmp);
	}

	/**
	 * Retourne l'image horizontalement (flip autour de l'axe vertical).
	 * Le pixel (x, y) est échangé avec le pixel (width-1-x, y).
	 * Opère en place, sans allocation supplémentaire.
	 */
	void NkImage::FlipHorizontal() noexcept {
		if (!IsValid())
			return;
		const int32 bpp = BytesPP();

		for (int32 y = 0; y < mHeight; ++y) {
			uint8 *row = RowPtr(y);
			for (int32 x = 0; x < mWidth / 2; ++x) {
				uint8 *a = row + x * bpp;
				uint8 *b = row + (mWidth - 1 - x) * bpp;
				// Échange les bpp octets des deux pixels
				for (int32 i = 0; i < bpp; ++i) {
					uint8 t = a[i];
					a[i] = b[i];
					b[i] = t;
				}
			}
		}
	}

	/**
	 * Pré-multiplie les canaux RGB par l'alpha (RGBA32 uniquement).
	 *
	 * Pré-multiplication : R' = R*A/255, G' = G*A/255, B' = B*A/255
	 * Opération destructrice (l'original ne peut pas être reconstruit exactement).
	 *
	 * Utilité : certains pipelines GPU (Porter-Duff "over") nécessitent des
	 * textures pré-multipliées pour un blending correct.
	 *
	 * Formule entière avec arrondi à mi-chemin : (c * a + 127) / 255.
	 */
	void NkImage::PremultiplyAlpha() noexcept {
		if (!IsValid() || mFormat != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32)
			return;

		for (int32 y = 0; y < mHeight; ++y) {
			uint8 *p = RowPtr(y);
			for (int32 x = 0; x < mWidth; ++x, p += 4) {
				uint32 a = p[3];
				p[0] = uint8((p[0] * a + 127u) / 255u);
				p[1] = uint8((p[1] * a + 127u) / 255u);
				p[2] = uint8((p[2] * a + 127u) / 255u);
				// p[3] inchangé (l'alpha reste l'alpha original)
			}
		}
	}

	/**
	 * Copie (blit) l'image `src` entière dans *this à la position (dstX, dstY).
	 *
	 * Les deux images doivent avoir le même format pixel.
	 * Les débordements (pixels en dehors de *this) sont clippés silencieusement.
	 *
	 * @param src   Image source.
	 * @param dstX  Colonne de destination.
	 * @param dstY  Ligne de destination.
	 */
	void NkImage::Blit(const NkImage &src, int32 dstX, int32 dstY) noexcept {
		if (!IsValid() || !src.IsValid())
			return;
		if (mFormat != src.mFormat)
			return;

		// Coordonnées source (pour le clipping côté gauche/haut)
		int32 srcX = 0, srcY = 0;
		int32 w = src.mWidth, h = src.mHeight;

		// Clipping gauche/haut (dstX ou dstY négatifs)
		if (dstX < 0) {
			srcX -= dstX;
			w += dstX;
			dstX = 0;
		}
		if (dstY < 0) {
			srcY -= dstY;
			h += dstY;
			dstY = 0;
		}

		// Clipping droite/bas
		if (dstX + w > mWidth)
			w = mWidth - dstX;
		if (dstY + h > mHeight)
			h = mHeight - dstY;

		if (w <= 0 || h <= 0)
			return;

		const int32 bpp = BytesPP();
		const int32 rowBytes = w * bpp;

		for (int32 row = 0; row < h; ++row) {
			NkImageCopyBytes(RowPtr(dstY + row) + dstX * bpp, src.RowPtr(srcY + row) + srcX * bpp, rowBytes);
		}
	}


} // namespace nkentseu
