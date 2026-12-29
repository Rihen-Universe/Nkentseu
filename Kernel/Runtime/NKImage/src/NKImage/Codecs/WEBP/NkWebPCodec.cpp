// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @File    NkWebPCodec.cpp
 * @Brief   Codec WebP : la lecture (avec et sans pertes) et l'écriture sans perte.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 *
 * (12/12/2026) La LECTURE vit dans NkWebPDecoder.cpp. L'ancienne lisait un dialecte à
 * elle (le cache de couleurs après les codes, un alphabet vert de 256 au lieu de 280) :
 * elle ne relisait que nos propres fichiers, refusait ceux du monde, et refusait tout
 * WebP avec pertes. Elle est gardée à côté, hors construction :
 * Archives/NkWebPCodec_avant_12-12.txt.
 *
 * L'ÉCRITURE est restée la même, avec trois corrections qui la rendent lisible par tous :
 * voir « (12/12/2026) » plus bas.
 */
#include "NKImage/Codecs/WEBP/NkWebPCodec.h"
#include "NKImage/Codecs/WEBP/NkWebPDecoder.h"
#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkFunction.h"

namespace nkentseu {
	using namespace nkentseu::memory;

	NkImage NkWebPCodec::Decode(const uint8 *data, usize size) noexcept {
		return webp::NkWebPRead(data, size);
	}

	// ─────────────────────────────────────────────────────────────────────────────
	//  VP8L Bit Writer
	// ─────────────────────────────────────────────────────────────────────────────

	void NkWebPCodec::VP8LBitWriter::WriteBits(uint32 val, int32 n) noexcept {
		buf |= static_cast<uint64>(val) << bits;
		bits += n;
		while (bits >= 8) {
			s->WriteU8(static_cast<uint8>(buf & 0xFF));
			buf >>= 8;
			bits -= 8;
		}
	}

	void NkWebPCodec::VP8LBitWriter::Flush() noexcept {
		while (bits > 0) {
			s->WriteU8(static_cast<uint8>(buf & 0xFF));
			buf >>= 8;
			bits = bits > 8 ? bits - 8 : 0;
		}
		bits = 0;
		buf = 0;
	}

	// ─────────────────────────────────────────────────────────────────────────────
	//  BUG C CORRIGÉ : BuildCanonicalHuff — algorithme de Huffman standard
	//  Produit des longueurs de code garantissant un arbre complet (Kraft = 1)
	//  Longueurs bornées à `maxLength` : 15 pour les pixels, 7 pour le code des
	//  longueurs (elles s'écrivent sur trois bits).
	// ─────────────────────────────────────────────────────────────────────────────

	void NkWebPCodec::BuildCanonicalHuff(const uint32 *freqs, int32 n, uint8 *lens, int32 maxLength) noexcept {
		NkSet(lens, 0, usize(n));
		if (n <= 0)
			return;

		// Collecte les symboles avec fréquence > 0
		struct Sym {
				int32 idx;
				uint32 freq;
		};

		Sym *syms = static_cast<Sym *>(NkAlloc(usize(n) * sizeof(Sym)));
		if (!syms)
			return;

		int32 nSym = 0;
		for (int32 i = 0; i < n; ++i)
			if (freqs[i] > 0)
				syms[nSym++] = {i, freqs[i]};

		if (nSym == 0) {
			NkFree(syms);
			return;
		}
		if (nSym == 1) {
			lens[syms[0].idx] = 1;
			NkFree(syms);
			return;
		}

		// Tri par fréquence croissante (tri à bulles : n <= 300 max)
		for (int32 i = 0; i < nSym - 1; ++i)
			for (int32 j = 0; j < nSym - 1 - i; ++j)
				if (syms[j].freq > syms[j + 1].freq) {
					const Sym t = syms[j];
					syms[j] = syms[j + 1];
					syms[j + 1] = t;
				}

		// Algorithme de Huffman avec tableau de noeuds
		// noeud i (0..nSym-1) = feuille du symbole i
		// noeud i (nSym..2*nSym-2) = noeud interne
		const int32 totalNodes = 2 * nSym - 1;
		uint32 *nodeFreq = static_cast<uint32 *>(NkAlloc(usize(totalNodes) * sizeof(uint32)));
		int32 *nodeParent = static_cast<int32 *>(NkAlloc(usize(totalNodes) * sizeof(int32)));
		uint8 *nodeSide = static_cast<uint8 *>(NkAlloc(usize(totalNodes)));
		if (!nodeFreq || !nodeParent || !nodeSide) {
			NkFree(syms);
			NkFree(nodeFreq);
			NkFree(nodeParent);
			NkFree(nodeSide);
			return;
		}

		for (int32 i = 0; i < nSym; ++i)
			nodeFreq[i] = syms[i].freq;
		for (int32 i = 0; i < totalNodes; ++i) {
			nodeParent[i] = -1;
			nodeSide[i] = 0;
		}

		// Fusion des deux noeuds de plus faible fréquence
		int32 nextNode = nSym;
		int32 left = 0, right = nSym; // curseurs dans les deux "files" triées

		for (int32 i = 0; i < nSym - 1; ++i) {
			// Choisit les deux plus petits parmi [left, nSym) et [nSym, nextNode)
			auto pickMin = [&](int32 &from) -> int32 {
				int32 bestL = -1, bestR = -1;
				if (left < nSym)
					bestL = left;
				if (right < nextNode)
					bestR = right;
				if (bestL < 0) {
					from = right;
					return right++;
				}
				if (bestR < 0) {
					from = left;
					return left++;
				}
				if (nodeFreq[bestL] <= nodeFreq[bestR]) {
					from = left;
					return left++;
				} else {
					from = right;
					return right++;
				}
			};
			int32 fromA, fromB;
			const int32 a = pickMin(fromA);
			const int32 b = pickMin(fromB);
			nodeFreq[nextNode] = nodeFreq[a] + nodeFreq[b];
			nodeParent[a] = nextNode;
			nodeSide[a] = 0;
			nodeParent[b] = nextNode;
			nodeSide[b] = 1;
			++nextNode;
		}

		// Longueurs BRUTES (profondeur dans l'arbre) → histogramme.
		const int32 root = totalNodes - 1;
		const int32 kMaxLen = maxLength;
		uint32 blCount[64] = {};
		int32 rawMax = 0;
		for (int32 i = 0; i < nSym; ++i) {
			int32 len = 0, node = i;
			while (nodeParent[node] != -1 && node != root) {
				++len;
				node = nodeParent[node];
			}
			if (len < 1)
				len = 1;
			if (len > 63)
				len = 63;
			++blCount[len];
			if (len > rawMax)
				rawMax = len;
		}

		// Limitation de longueur à 15 SANS casser la validité (méthode type zlib) :
		// on rabat le débordement sur la longueur 15, puis on réduit la sur-souscription
		// (Σ blCount[l]·2^(15-l) doit valoir 2^15) en rallongeant des codes courts.
		if (rawMax > kMaxLen) {
			for (int32 l = kMaxLen + 1; l <= rawMax; ++l) {
				blCount[kMaxLen] += blCount[l];
				blCount[l] = 0;
			}
			uint32 total = 0;
			for (int32 l = 1; l <= kMaxLen; ++l)
				total += blCount[l] << (kMaxLen - l);
			const uint32 target = 1u << kMaxLen;
			while (total > target) {
				// Un code de longueur `bits` (<15) devient deux de longueur bits+1,
				// et on retire une feuille de longueur 15 → total -= 1, nb de feuilles conservé.
				int32 bits = kMaxLen - 1;
				while (bits > 0 && blCount[bits] == 0)
					--bits;
				if (bits == 0)
					break;
				--blCount[bits];
				blCount[bits + 1] += 2;
				--blCount[kMaxLen];
				--total;
			}
		}

		// Réassigne les longueurs : les symboles les PLUS fréquents reçoivent les codes
		// les plus COURTS (syms trié par fréquence CROISSANTE → on part de la fin).
		int32 pos = nSym - 1;
		for (int32 l = 1; l <= kMaxLen && pos >= 0; ++l)
			for (uint32 c = 0; c < blCount[l] && pos >= 0; ++c, --pos)
				lens[syms[pos].idx] = static_cast<uint8>(l);

		NkFree(syms);
		NkFree(nodeFreq);
		NkFree(nodeParent);
		NkFree(nodeSide);
	}

	// ─────────────────────────────────────────────────────────────────────────────
	//  BUG D CORRIGÉ : WriteHuffmanCode — sérialisation conforme VP8L spec §7.2.2
	//
	//  Format VP8L pour un arbre Huffman :
	//    bit=1 → simple_code_or_count (1 ou 2 symboles)
	//    bit=0 → normal (méta-Huffman sur les code-length codes)
	//
	//  On utilise toujours le format "normal" pour la généralité.
	// ─────────────────────────────────────────────────────────────────────────────

	void NkWebPCodec::WriteHuffmanCode(VP8LBitWriter &bw, const uint8 *codeLens, int32 n) noexcept {
		// Compte les longueurs utilisées pour décider du format
		int32 numNonZero = 0;
		for (int32 i = 0; i < n; ++i)
			if (codeLens[i])
				++numNonZero;

		if (numNonZero <= 2) {
			// Format simple : bit=1 (simple_code_or_count)
			bw.WriteBits(1, 1);
			bw.WriteBits(static_cast<uint32>(numNonZero == 2 ? 1 : 0), 1); // num_symbols - 1
			bw.WriteBits(1, 1); // is_first_8bits = true (symboles sur 8 bits)
			int32 count = 0;
			for (int32 i = 0; i < n && count < 2; ++i) {
				if (codeLens[i]) {
					bw.WriteBits(static_cast<uint32>(i), 8);
					++count;
				}
			}
			return;
		}

		// Format normal : bit=0
		bw.WriteBits(0, 1);

		// Calcule les fréquences des code-length values (0..15 + 16,17,18)
		// On n'utilise que les longueurs 0..15 ici (pas de RLE pour simplicité)
		static const int32 kCLOrder[19] = {17, 18, 0, 1, 2, 3, 4, 5, 16, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

		// Construit un arbre Huffman pour les code-length values
		uint32 clFreq[19] = {};
		for (int32 i = 0; i < n; ++i)
			++clFreq[codeLens[i] < 19 ? codeLens[i] : 0];

		uint8 clLens[19] = {};
		BuildCanonicalHuff(clFreq, 19, clLens, 7);
		int32 nbLengths = 0;
		for (int32 i = 0; i < 19; ++i)
			nbLengths += clLens[i] ? 1 : 0;

		// Écrit le nombre de CL codes actifs (4..19)
		int32 numCL = 19;
		while (numCL > 4 && clLens[kCLOrder[numCL - 1]] == 0)
			--numCL;
		bw.WriteBits(static_cast<uint32>(numCL - 4), 4);
		for (int32 i = 0; i < numCL; ++i)
			bw.WriteBits(clLens[kCLOrder[i]], 3);

		// Calcule les codes CL (MSB-first puis bit-reversed pour LSB-first)
		uint32 clCodes[19] = {};
		{
			int32 counts2[17] = {}, nc = 0;
			for (int32 i = 0; i < 19; ++i)
				if (clLens[i])
					++counts2[clLens[i]];
			int32 nextC[17] = {};
			for (int32 l = 1; l <= 15; ++l) {
				nextC[l] = nc;
				nc = (nc + counts2[l]) << 1;
			}
			for (int32 i = 0; i < 19; ++i) {
				if (!clLens[i])
					continue;
				const int32 c = nextC[clLens[i]]++;
				int32 rev = 0;
				for (int32 b = 0; b < clLens[i]; ++b)
					rev = (rev << 1) | ((c >> b) & 1);
				clCodes[i] = static_cast<uint32>(rev);
			}
		}

		// Pas de limite de symboles (max_symbol = n implicite)
		bw.WriteBits(0, 1);

		// Sérialise les longueurs de l'arbre cible via les codes CL
		for (int32 i = 0; i < n; ++i) {
			const uint8 cl = codeLens[i];
			const int32 l = clLens[cl];
			// (12/12/2026) Un code à un seul symbole ne coûte AUCUN bit à la lecture.
			if (nbLengths > 1)
				bw.WriteBits(clCodes[cl], l);
		}
	}

	// ─────────────────────────────────────────────────────────────────────────────
	//  EncodeVP8L — Sub-green + Huffman littéral (conforme VP8L spec)
	// ─────────────────────────────────────────────────────────────────────────────

	bool NkWebPCodec::EncodeVP8L(const NkImage &img, NkImageStream &out) noexcept {
		const int32 w = img.Width(), h = img.Height();
		const int32 total = w * h;
		const bool hasAlpha = (img.Channels() == 4);

		// Convertit en ARGB
		uint32 *argb = static_cast<uint32 *>(NkAlloc(static_cast<usize>(total) * 4));
		if (!argb)
			return false;

		for (int32 y = 0; y < h; ++y) {
			const uint8 *row = img.RowPtr(y);
			for (int32 x = 0; x < w; ++x) {
				const uint8 *p = row + x * img.Channels();
				const uint8 r = p[0];
				const uint8 g = img.Channels() > 1 ? p[1] : p[0];
				const uint8 b = img.Channels() > 2 ? p[2] : p[0];
				const uint8 a = hasAlpha ? p[3] : 255;
				argb[y * w + x] = (static_cast<uint32>(a) << 24) | (static_cast<uint32>(r) << 16) |
								  (static_cast<uint32>(g) << 8) | static_cast<uint32>(b);
			}
		}

		// BUG E VÉRIFIÉ : subtract green → soustrait G de R et B (encodeur)
		for (int32 i = 0; i < total; ++i) {
			const uint32 p = argb[i];
			const uint8 a = p >> 24;
			const uint8 r = (p >> 16) & 0xFF;
			const uint8 g = (p >> 8) & 0xFF;
			const uint8 b = p & 0xFF;
			argb[i] = (static_cast<uint32>(a) << 24) | (static_cast<uint32>((r - g) & 0xFF) << 16) |
					  (static_cast<uint32>(g) << 8) | static_cast<uint32>((b - g) & 0xFF);
		}

		// Calcule les fréquences des 4 canaux (alphabets G, R, B, A = 256 symboles)
		uint32 fG[280] = {}, fR[256] = {}, fB[256] = {}, fA[256] = {}; // vert = 256 litt. + 24 longueurs
		for (int32 i = 0; i < total; ++i) {
			++fG[(argb[i] >> 8) & 0xFF];
			++fR[(argb[i] >> 16) & 0xFF];
			++fB[argb[i] & 0xFF];
			++fA[argb[i] >> 24];
		}

		// Construit les tables Huffman (BUG C CORRIGÉ : algorithme correct)
		uint8 lG[280] = {}, lR[256] = {}, lB[256] = {}, lA[256] = {};
		BuildCanonicalHuff(fG, 280, lG);
		BuildCanonicalHuff(fR, 256, lR);
		BuildCanonicalHuff(fB, 256, lB);
		BuildCanonicalHuff(fA, 256, lA);

		// Calcule les codes depuis les longueurs (LSB-first canonique)
		auto buildCodes = [](const uint8 *ls, int32 ns, uint32 *codes) {
			int32 cnt[17] = {}, nc = 0;
			for (int32 i = 0; i < ns; ++i)
				if (ls[i])
					++cnt[ls[i]];
			int32 next[17] = {};
			for (int32 l = 1; l <= 15; ++l) {
				next[l] = nc;
				nc = (nc + cnt[l]) << 1;
			}
			for (int32 i = 0; i < ns; ++i) {
				if (!ls[i]) {
					codes[i] = 0;
					continue;
				}
				const int32 c = next[ls[i]]++;
				int32 rev = 0;
				for (int32 b = 0; b < ls[i]; ++b)
					rev = (rev << 1) | ((c >> b) & 1);
				codes[i] = static_cast<uint32>(rev);
			}
		};
		uint32 cG[280], cR[256], cB[256], cA[256];
		buildCodes(lG, 280, cG);
		buildCodes(lR, 256, cR);
		buildCodes(lB, 256, cB);
		buildCodes(lA, 256, cA);

		VP8LBitWriter bw{&out};

		// Signature VP8L
		out.WriteU8(0x2F);

		// Dimensions et flags
		bw.WriteBits(static_cast<uint32>(w - 1), 14);
		bw.WriteBits(static_cast<uint32>(h - 1), 14);
		bw.WriteBits(hasAlpha ? 1u : 0u, 1);
		bw.WriteBits(0, 3); // version = 0

		// Transformation subtract-green (type=2)
		bw.WriteBits(1, 1); // has_transform = true
		bw.WriteBits(2, 2); // transform_type = subtract_green
		bw.WriteBits(0, 1); // has_transform = false (fin des transforms)

		// Ordre VP8L (spec) : color_cache PUIS use_meta_huffman AVANT les tables Huffman.
		bw.WriteBits(0, 1); // color_cache : pas de cache
		bw.WriteBits(0, 1); // use_meta_huffman : non (un seul groupe)
		// G = 280 (256 litt. + 24 codes de longueur), R/B/A = 256, Distance = 40.
		WriteHuffmanCode(bw, lG, 280);
		WriteHuffmanCode(bw, lR, 256);
		WriteHuffmanCode(bw, lB, 256);
		WriteHuffmanCode(bw, lA, 256);
		// (12/12/2026) Aucun renvoi n'est écrit : le code des distances porte un seul symbole.
		// Quarante longueurs de 6 bits, comme avant, laissaient des mots libres : les lecteurs
		// conformes (navigateurs, Pillow) refusaient tout le fichier.
		uint8 lD[40] = {1};
		WriteHuffmanCode(bw, lD, 40);

		// (12/12/2026) Un canal d'une seule valeur (l'alpha d'une image opaque) ne coûte aucun
		// bit : en écrire un par pixel décalait toute la suite.
		auto count = [](const uint8 *ls, int32 n) {
			int32 k = 0;
			for (int32 i = 0; i < n; ++i)
				k += ls[i] ? 1 : 0;
			return k;
		};
		const bool writeG = count(lG, 280) > 1, writeR = count(lR, 256) > 1;
		const bool writeB = count(lB, 256) > 1, writeA = count(lA, 256) > 1;

		// Encode les pixels (mode littéral uniquement)
		for (int32 i = 0; i < total; ++i) {
			const uint8 g = (argb[i] >> 8) & 0xFF;
			const uint8 r = (argb[i] >> 16) & 0xFF;
			const uint8 b = argb[i] & 0xFF;
			const uint8 a = argb[i] >> 24;
			if (writeG)
				bw.WriteBits(cG[g], int32(lG[g]));
			if (writeR)
				bw.WriteBits(cR[r], int32(lR[r]));
			if (writeB)
				bw.WriteBits(cB[b], int32(lB[b]));
			if (writeA)
				bw.WriteBits(cA[a], int32(lA[a]));
		}
		bw.Flush();

		NkFree(argb);
		return true;
	}

	// ─────────────────────────────────────────────────────────────────────────────
	//  Encode — point d'entrée public
	// ─────────────────────────────────────────────────────────────────────────────

	bool NkWebPCodec::Encode(const NkImage &img, uint8 *&out, usize &outSize, bool lossless, int32 quality) noexcept {
		if (!img.IsValid())
			return false;
		(void)quality; // lossy non implémenté

		// `conv` vit jusqu'à la fin de la fonction et libère ses pixels toute
		// seule ; `src` n'est qu'une vue non-possédante.
		const NkImage *src = &img;
		NkImage conv;
		if (img.Channels() != 3 && img.Channels() != 4) {
			conv = img.Convert(NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
			if (!conv.IsValid())
				return false;
			src = &conv;
		}

		NkImageStream vp8lStream;
		if (!EncodeVP8L(*src, vp8lStream))
			return false;

		uint8 *vp8lData = nullptr;
		usize vp8lSize = 0;
		if (!vp8lStream.TakeBuffer(vp8lData, vp8lSize))
			return false;

		// RIFF/WEBP container
		const uint32 chunkSize = static_cast<uint32>(vp8lSize);
		const uint32 riffSize = 4 + 8 + chunkSize + (chunkSize & 1);

		NkImageStream riff;
		riff.WriteU8('R');
		riff.WriteU8('I');
		riff.WriteU8('F');
		riff.WriteU8('F');
		riff.WriteU32LE(riffSize);
		riff.WriteU8('W');
		riff.WriteU8('E');
		riff.WriteU8('B');
		riff.WriteU8('P');
		riff.WriteU8('V');
		riff.WriteU8('P');
		riff.WriteU8('8');
		riff.WriteU8('L');
		riff.WriteU32LE(chunkSize);
		riff.WriteBytes(vp8lData, vp8lSize);
		if (chunkSize & 1)
			riff.WriteU8(0); // padding

		NkFree(vp8lData);
		// `conv` (si utilisée) se libère seule en sortie de portée.
		return riff.TakeBuffer(out, outSize);
	}

} // namespace nkentseu
