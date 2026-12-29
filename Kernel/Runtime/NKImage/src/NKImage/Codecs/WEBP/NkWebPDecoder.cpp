// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKImage/Codecs/WEBP/NkWebPDecoder.cpp
// -----------------------------------------------------------------------------
// Voir NkWebPDecoder.h. Trois parties, dans l'ordre du fichier :
//   1. le flux « sans perte » (codes préfixes, renvois, cache, transformations) ;
//   2. la transparence d'une image avec pertes ;
//   3. l'image avec pertes : du YUV à demi-couleur vers le RVB.
// =============================================================================
#include "NKImage/Codecs/WEBP/NkWebPDecoder.h"
#include "NKImage/Codecs/VP8/NkVp8Decoder.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace webp {
		namespace {

			// =================================================================
			//  1. LE FLUX SANS PERTE
			// =================================================================

			/// Au-delà, le fichier demande une image que personne n'a dessinée : on refuse
			/// plutôt que de réserver des gigaoctets sur la foi d'un en-tête.
			constexpr uint64 kPixelsMax = 268435456ull; // 16384 x 16384

			/// Lecteur de bits, poids faible d'abord.
			struct BitReader {
					const uint8 *data = nullptr;
					usize size = 0;
					usize position = 0;
					uint64 reserve = 0;
					int32 nbBits = 0;
					bool finished = false; // on a demandé plus de bits que le fichier n'en porte

					void Open(const uint8 *d, usize n) {
						data = d;
						size = n;
						position = 0;
						reserve = 0;
						nbBits = 0;
						finished = false;
					}

					inline void Fill() {
						while (nbBits <= 56 && position < size) {
							reserve |= (uint64)data[position++] << nbBits;
							nbBits += 8;
						}
					}

					inline void Discard(int32 n) {
						if (n > nbBits) {
							finished = true;
							reserve = 0;
							nbBits = 0;
							return;
						}
						reserve >>= n;
						nbBits -= n;
					}

					inline uint32 Read(int32 n) {
						if (n == 0)
							return 0;
						if (nbBits < n)
							Fill();
						const uint32 v = (uint32)(reserve & (((uint64)1 << n) - 1));
						Discard(n);
						return v;
					}
			};

			constexpr int32 kLengthMax = 15;
			constexpr int32 kBitsTable = 9;

			/// Un code préfixe. Les codes courts se lisent dans une table ; les autres, de
			/// la façon canonique, un bit à la fois.
			struct CodePrefix {
					NkVector<uint16> table;	  // (symbole << 4) | longueur ; 0 = code plus long
					NkVector<uint16> symbols; // rangés par longueur puis par valeur
					uint16 count[kLengthMax + 1] = {};
					int32 single = -1; // un seul symbole : il ne coûte aucun bit

					bool Build(const uint8 *lengths, int32 n) {
						for (int32 i = 0; i <= kLengthMax; ++i)
							count[i] = 0;
						single = -1;
						int32 presentCount = 0, last = -1;
						for (int32 i = 0; i < n; ++i) {
							if (lengths[i] > kLengthMax)
								return false;
							if (lengths[i]) {
								++count[lengths[i]];
								++presentCount;
								last = i;
							}
						}
						if (presentCount == 0)
							return false;
						if (presentCount == 1) {
							single = last;
							return true;
						}
						// Le code doit remplir exactement l'espace des mots : ni trou, ni
						// débordement. C'est ce contrôle qui arrête un fichier abîmé.
						int32 free = 1;
						for (int32 l = 1; l <= kLengthMax; ++l) {
							free = (free << 1) - (int32)count[l];
							if (free < 0)
								return false;
						}
						if (free != 0)
							return false;

						uint32 start[kLengthMax + 2] = {};
						for (int32 l = 1; l <= kLengthMax; ++l)
							start[l + 1] = start[l] + count[l];
						symbols.Resize((uint64)presentCount);
						for (int32 i = 0; i < n; ++i)
							if (lengths[i])
								symbols[start[lengths[i]]++] = (uint16)i;

						table.Resize((uint64)1 << kBitsTable);
						for (uint64 i = 0; i < table.Size(); ++i)
							table[i] = 0;
						uint32 code = 0;
						uint32 rank = 0;
						for (int32 l = 1; l <= kBitsTable; ++l) {
							for (uint32 k = 0; k < count[l]; ++k, ++code, ++rank) {
								uint32 flipped = 0;
								for (int32 b = 0; b < l; ++b)
									if (code & (1u << b))
										flipped |= 1u << (l - 1 - b);
								const uint16 value = (uint16)((symbols[rank] << 4) | (uint32)l);
								for (uint32 t = flipped; t < (1u << kBitsTable); t += (1u << l))
									table[t] = value;
							}
							code <<= 1;
						}
						return true;
					}

					inline int32 Read(BitReader &lb) const {
						if (single >= 0)
							return single;
						if (lb.nbBits < kLengthMax)
							lb.Fill();
						const uint16 e = table[(uint64)(lb.reserve & ((1u << kBitsTable) - 1))];
						if (e) {
							lb.Discard(e & 15);
							return e >> 4;
						}
						// Code plus long que la table : lecture canonique.
						int32 code = 0, first = 0, rank = 0;
						uint64 bits = lb.reserve;
						for (int32 l = 1; l <= kLengthMax; ++l) {
							code |= (int32)(bits & 1);
							bits >>= 1;
							const int32 n = (int32)count[l];
							if (code - first < n) {
								lb.Discard(l);
								return (int32)symbols[(uint64)(rank + (code - first))];
							}
							rank += n;
							first = (first + n) << 1;
							code <<= 1;
						}
						lb.finished = true;
						return 0;
					}
			};

			/// Les cinq codes d'un groupe : vert et longueurs, rouge, bleu, alpha, distance.
			struct Group {
					CodePrefix codes[5];
			};

			const uint8 kCodeLengthOrder[19] = {17, 18, 0, 1, 2, 3, 4, 5, 16, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

			/// Les 120 distances courtes, en (colonne, ligne) autour du pixel (RFC 9649, 5.2.2).
			const int8 kNeighbors[120][2] = {
				{0, 1},	 {1, 0},  {1, 1},  {-1, 1}, {0, 2},	 {2, 0},  {1, 2},  {-1, 2}, {2, 1},	 {-2, 1}, {2, 2},
				{-2, 2}, {0, 3},  {3, 0},  {1, 3},	{-1, 3}, {3, 1},  {-3, 1}, {2, 3},	{-2, 3}, {3, 2},  {-3, 2},
				{0, 4},	 {4, 0},  {1, 4},  {-1, 4}, {4, 1},	 {-4, 1}, {3, 3},  {-3, 3}, {2, 4},	 {-2, 4}, {4, 2},
				{-4, 2}, {0, 5},  {3, 4},  {-3, 4}, {4, 3},	 {-4, 3}, {5, 0},  {1, 5},	{-1, 5}, {5, 1},  {-5, 1},
				{2, 5},	 {-2, 5}, {5, 2},  {-5, 2}, {4, 4},	 {-4, 4}, {3, 5},  {-3, 5}, {5, 3},	 {-5, 3}, {0, 6},
				{6, 0},	 {1, 6},  {-1, 6}, {6, 1},	{-6, 1}, {2, 6},  {-2, 6}, {6, 2},	{-6, 2}, {4, 5},  {-4, 5},
				{5, 4},	 {-5, 4}, {3, 6},  {-3, 6}, {6, 3},	 {-6, 3}, {0, 7},  {7, 0},	{1, 7},	 {-1, 7}, {5, 5},
				{-5, 5}, {7, 1},  {-7, 1}, {4, 6},	{-4, 6}, {6, 4},  {-6, 4}, {2, 7},	{-2, 7}, {7, 2},  {-7, 2},
				{3, 7},	 {-3, 7}, {7, 3},  {-7, 3}, {5, 6},	 {-5, 6}, {6, 5},  {-6, 5}, {8, 0},	 {4, 7},  {-4, 7},
				{7, 4},	 {-7, 4}, {8, 1},  {8, 2},	{6, 6},	 {-6, 6}, {8, 3},  {5, 7},	{-5, 7}, {7, 5},  {-7, 5},
				{8, 4},	 {6, 7},  {-6, 7}, {7, 6},	{-7, 6}, {8, 5},  {7, 7},  {-7, 7}, {8, 6},	 {8, 7}};

			inline int32 PartsDe(int32 size, int32 bits) {
				return (size + (1 << bits) - 1) >> bits;
			}

			/// Longueur d'un renvoi, ou distance : un symbole puis des bits bruts.
			inline int32 ReadExtended(BitReader &lb, int32 symbol) {
				if (symbol < 4)
					return symbol + 1;
				const int32 extra = (symbol - 2) >> 1;
				const int32 base = (2 + (symbol & 1)) << extra;
				return base + (int32)lb.Read(extra) + 1;
			}

			inline int32 DistanceEnPixels(int32 code, int32 width) {
				if (code > 120)
					return code - 120;
				const int32 d = (int32)kNeighbors[code - 1][0] + (int32)kNeighbors[code - 1][1] * width;
				return d < 1 ? 1 : d;
			}

			bool ReadCode(BitReader &lb, int32 alphabet, CodePrefix &code) {
				NkVector<uint8> lengths;
				lengths.Resize((uint64)alphabet);
				for (int32 i = 0; i < alphabet; ++i)
					lengths[(uint64)i] = 0;

				if (lb.Read(1)) { // un ou deux symboles écrits en clair
					const int32 count = (int32)lb.Read(1) + 1;
					const int32 a = (int32)lb.Read(lb.Read(1) ? 8 : 1);
					if (a >= alphabet)
						return false;
					lengths[(uint64)a] = 1;
					if (count == 2) {
						const int32 b = (int32)lb.Read(8);
						if (b >= alphabet)
							return false;
						lengths[(uint64)b] = 1;
					}
				} else { // les longueurs sont elles-mêmes codées
					uint8 lg[19] = {};
					const int32 n = (int32)lb.Read(4) + 4;
					for (int32 i = 0; i < n; ++i)
						lg[kCodeLengthOrder[i]] = (uint8)lb.Read(3);
					CodePrefix cl;
					if (!cl.Build(lg, 19))
						return false;
					int32 remaining = alphabet;
					if (lb.Read(1)) {
						const int32 bits = 2 + 2 * (int32)lb.Read(3);
						remaining = 2 + (int32)lb.Read(bits);
						if (remaining > alphabet)
							return false;
					}
					int32 s = 0;
					uint8 before = 8;
					while (s < alphabet) {
						if (remaining-- == 0)
							break;
						const int32 c = cl.Read(lb);
						if (lb.finished)
							return false;
						if (c < 16) {
							lengths[(uint64)s++] = (uint8)c;
							if (c)
								before = (uint8)c;
							continue;
						}
						const int32 times = (c == 16)	? 3 + (int32)lb.Read(2)
											: (c == 17) ? 3 + (int32)lb.Read(3)
														: 11 + (int32)lb.Read(7);
						const uint8 v = (c == 16) ? before : (uint8)0;
						if (s + times > alphabet)
							return false;
						for (int32 i = 0; i < times; ++i)
							lengths[(uint64)s++] = v;
					}
				}
				return !lb.finished && code.Build(lengths.Data(), alphabet);
			}

			enum : int32 { kPredict = 0, kCrossColor = 1, kSubtractGreen = 2, kPalette = 3 };

			struct Transformation {
					int32 type = 0;
					int32 bits = 0;
					int32 width = 0; // celle de l'image AU MOMENT où la transformation est lue
					NkVector<uint32> data;
			};

			bool ReadImage(BitReader &lb, int32 w, int32 h, bool main, NkVector<uint32> &output);

			/// Les pixels, une fois les codes connus.
			bool ReadPixels(BitReader &lb, int32 w, int32 h, const NkVector<Group> &groups, const NkVector<uint32> &map,
							int32 mapBits, int32 bitsCache, NkVector<uint32> &output) {
				const int32 total = w * h;
				output.Resize((uint64)total);
				NkVector<uint32> cache;
				const int32 sizeCache = bitsCache > 0 ? (1 << bitsCache) : 0;
				cache.Resize((uint64)sizeCache);
				for (int32 i = 0; i < sizeCache; ++i)
					cache[(uint64)i] = 0;
				const int32 mapWidth = mapBits > 0 ? PartsDe(w, mapBits) : 0;
				uint32 *px = output.Data();
				uint32 *ca = cache.Data();

				int32 pos = 0, x = 0, y = 0;
				const Group *g = groups.Data();
				const int32 mask = mapBits > 0 ? (1 << mapBits) - 1 : ~0;
				while (pos < total) {
					if (mapBits > 0 && (x & mask) == 0)
						g = &groups[(uint64)map[(uint64)((y >> mapBits) * mapWidth + (x >> mapBits))]];
					const int32 s = g->codes[0].Read(lb);
					if (s < 256) {
						const uint32 r = (uint32)g->codes[1].Read(lb);
						const uint32 b = (uint32)g->codes[2].Read(lb);
						const uint32 a = (uint32)g->codes[3].Read(lb);
						const uint32 argb = (a << 24) | (r << 16) | ((uint32)s << 8) | b;
						px[pos++] = argb;
						if (sizeCache)
							ca[(0x1E35A7BDu * argb) >> (32 - bitsCache)] = argb;
						if (++x == w) {
							x = 0;
							++y;
						}
					} else if (s < 280) {
						const int32 length = ReadExtended(lb, s - 256);
						const int32 d = DistanceEnPixels(ReadExtended(lb, g->codes[4].Read(lb)), w);
						if (lb.finished || d > pos || length > total - pos)
							return false;
						for (int32 i = 0; i < length; ++i, ++pos) {
							const uint32 argb = px[pos - d];
							px[pos] = argb;
							if (sizeCache)
								ca[(0x1E35A7BDu * argb) >> (32 - bitsCache)] = argb;
						}
						x += length;
						while (x >= w) {
							x -= w;
							++y;
						}
						// Un renvoi peut finir au milieu d'un carreau de la carte des groupes.
						if (mapBits > 0 && pos < total)
							g = &groups[(uint64)map[(uint64)((y >> mapBits) * mapWidth + (x >> mapBits))]];
					} else {
						const int32 rank = s - 280;
						if (rank >= sizeCache)
							return false;
						px[pos++] = ca[rank];
						if (++x == w) {
							x = 0;
							++y;
						}
					}
					if (lb.finished)
						return false;
				}
				return true;
			}

			/// Le cache, les groupes de codes, puis les pixels d'une image ou d'une sous-image.
			bool ReadImage(BitReader &lb, int32 w, int32 h, bool main, NkVector<uint32> &output) {
				int32 bitsCache = 0;
				if (lb.Read(1)) {
					bitsCache = (int32)lb.Read(4);
					if (bitsCache < 1 || bitsCache > 11)
						return false;
				}
				NkVector<uint32> map;
				int32 mapBits = 0, nbGroups = 1;
				if (main && lb.Read(1)) {
					mapBits = (int32)lb.Read(3) + 2;
					if (!ReadImage(lb, PartsDe(w, mapBits), PartsDe(h, mapBits), false, map))
						return false;
					for (uint64 i = 0; i < map.Size(); ++i) {
						map[i] = (map[i] >> 8) & 0xFFFFu;
						if ((int32)map[i] + 1 > nbGroups)
							nbGroups = (int32)map[i] + 1;
					}
				}
				if (lb.finished)
					return false;
				const int32 alphabets[5] = {280 + (bitsCache > 0 ? (1 << bitsCache) : 0), 256, 256, 256, 40};
				NkVector<Group> groups;
				groups.Resize((uint64)nbGroups);
				for (int32 i = 0; i < nbGroups; ++i)
					for (int32 k = 0; k < 5; ++k)
						if (!ReadCode(lb, alphabets[k], groups[(uint64)i].codes[k]))
							return false;
				return ReadPixels(lb, w, h, groups, map, mapBits, bitsCache, output);
			}

			// ── Les quatre transformations, à l'envers ───────────────────────────

			inline uint32 Add(uint32 a, uint32 b) {
				const uint32 ag = (a & 0xFF00FF00u) + (b & 0xFF00FF00u);
				const uint32 rb = (a & 0x00FF00FFu) + (b & 0x00FF00FFu);
				return (ag & 0xFF00FF00u) | (rb & 0x00FF00FFu);
			}

			inline uint32 Average(uint32 a, uint32 b) {
				return (((a ^ b) & 0xFEFEFEFEu) >> 1) + (a & b);
			}

			inline int32 Clamp(int32 v) {
				return v < 0 ? 0 : (v > 255 ? 255 : v);
			}

			inline int32 Gap(int32 a, int32 b) {
				return a > b ? a - b : b - a;
			}

			/// Celui des deux voisins qui ressemble le plus à gauche + haut - diagonale.
			inline uint32 Choose(uint32 left, uint32 top, uint32 diag) {
				int32 toLeft = 0, toTop = 0;
				for (int32 d = 0; d < 32; d += 8) {
					const int32 g = (int32)((left >> d) & 255u);
					const int32 h = (int32)((top >> d) & 255u);
					const int32 c = (int32)((diag >> d) & 255u);
					toLeft += Gap(h, c);
					toTop += Gap(g, c);
				}
				return toLeft < toTop ? left : top;
			}

			inline uint32 ClampFull(uint32 left, uint32 top, uint32 diag) {
				uint32 r = 0;
				for (int32 d = 0; d < 32; d += 8)
					r |= (uint32)Clamp((int32)((left >> d) & 255u) + (int32)((top >> d) & 255u) -
									   (int32)((diag >> d) & 255u))
						 << d;
				return r;
			}

			inline uint32 ClampHalf(uint32 average, uint32 diag) {
				uint32 r = 0;
				for (int32 d = 0; d < 32; d += 8) {
					const int32 m = (int32)((average >> d) & 255u);
					const int32 c = (int32)((diag >> d) & 255u);
					r |= (uint32)Clamp(m + (m - c) / 2) << d;
				}
				return r;
			}

			void UndoPrediction(const Transformation &t, int32 h, NkVector<uint32> &image) {
				const int32 w = t.width;
				const int32 tiles = PartsDe(w, t.bits);
				uint32 *px = image.Data();
				for (int32 y = 0; y < h; ++y) {
					uint32 *line = px + (int64)y * w;
					const uint32 *modes = t.data.Data() + (int64)(y >> t.bits) * tiles;
					int32 x = 0;
					if (y == 0) {
						line[0] = Add(line[0], 0xFF000000u);
						for (x = 1; x < w; ++x)
							line[x] = Add(line[x], line[x - 1]);
						continue;
					}
					const uint32 *top = line - w;
					line[0] = Add(line[0], top[0]);
					for (x = 1; x < w; ++x) {
						const uint32 g = line[x - 1], s = top[x], sg = top[x - 1];
						// Au bout de la ligne, « haut droite » est le premier pixel de la ligne
						// en cours : c'est la mémoire qui suit, et c'est la règle.
						const uint32 sd = top[x + 1];
						uint32 p = 0xFF000000u;
						switch ((modes[x >> t.bits] >> 8) & 15u) {
							case 1:
								p = g;
								break;
							case 2:
								p = s;
								break;
							case 3:
								p = sd;
								break;
							case 4:
								p = sg;
								break;
							case 5:
								p = Average(Average(g, sd), s);
								break;
							case 6:
								p = Average(g, sg);
								break;
							case 7:
								p = Average(g, s);
								break;
							case 8:
								p = Average(sg, s);
								break;
							case 9:
								p = Average(s, sd);
								break;
							case 10:
								p = Average(Average(g, sg), Average(s, sd));
								break;
							case 11:
								p = Choose(g, s, sg);
								break;
							case 12:
								p = ClampFull(g, s, sg);
								break;
							case 13:
								p = ClampHalf(Average(g, s), sg);
								break;
							default:
								break;
						}
						line[x] = Add(line[x], p);
					}
				}
			}

			inline int32 Part(uint32 factor, uint32 color) {
				return ((int32)(int8)(uint8)factor * (int32)(int8)(uint8)color) >> 5;
			}

			void UndoCrossColor(const Transformation &t, int32 h, NkVector<uint32> &image) {
				const int32 w = t.width;
				const int32 tiles = PartsDe(w, t.bits);
				uint32 *px = image.Data();
				for (int32 y = 0; y < h; ++y) {
					const uint32 *factors = t.data.Data() + (int64)(y >> t.bits) * tiles;
					for (int32 x = 0; x < w; ++x, ++px) {
						const uint32 f = factors[x >> t.bits];
						const uint32 argb = *px;
						const uint32 green = (argb >> 8) & 255u;
						const uint32 red = (uint32)((int32)((argb >> 16) & 255u) + Part(f, green)) & 255u;
						const uint32 blue =
							(uint32)((int32)(argb & 255u) + Part(f >> 8, green) + Part(f >> 16, red)) & 255u;
						*px = (argb & 0xFF00FF00u) | (red << 16) | blue;
					}
				}
			}

			void UndoSubtractGreen(NkVector<uint32> &image) {
				for (uint64 i = 0; i < image.Size(); ++i) {
					const uint32 argb = image[i];
					const uint32 green = (argb >> 8) & 255u;
					const uint32 rb = ((argb & 0x00FF00FFu) + (green | (green << 16))) & 0x00FF00FFu;
					image[i] = (argb & 0xFF00FF00u) | rb;
				}
			}

			void UndoPalette(const Transformation &t, int32 h, NkVector<uint32> &image) {
				const int32 w = t.width;
				const int32 packedWidth = PartsDe(w, t.bits);
				const int32 bitsPerPixel = 8 >> t.bits;
				const uint32 mask = (1u << bitsPerPixel) - 1u;
				NkVector<uint32> large;
				large.Resize((uint64)w * (uint64)h);
				for (int32 y = 0; y < h; ++y) {
					const uint32 *src = image.Data() + (int64)y * packedWidth;
					uint32 *dst = large.Data() + (int64)y * w;
					for (int32 x = 0; x < w; ++x) {
						const uint32 v = (src[x >> t.bits] >> 8) & 255u;
						const uint32 rank = (v >> ((x & ((1 << t.bits) - 1)) * bitsPerPixel)) & mask;
						dst[x] = (uint64)rank < t.data.Size() ? t.data[(uint64)rank] : 0u;
					}
				}
				image = traits::NkMove(large);
			}

			/// Un flux sans perte complet, à partir de ses transformations (l'en-tête de
			/// cinq octets est déjà lu, ou n'existe pas pour la transparence).
			bool ReadStream(BitReader &lb, int32 w, int32 h, NkVector<uint32> &image) {
				NkVector<Transformation> transformations;
				uint32 views = 0;
				int32 width = w;
				while (lb.Read(1)) {
					const int32 type = (int32)lb.Read(2);
					if (views & (1u << type)) // chacune sert une fois au plus
						return false;
					views |= 1u << type;
					Transformation t;
					t.type = type;
					t.width = width;
					if (type == kPredict || type == kCrossColor) {
						t.bits = (int32)lb.Read(3) + 2;
						if (!ReadImage(lb, PartsDe(width, t.bits), PartsDe(h, t.bits), false, t.data))
							return false;
					} else if (type == kPalette) {
						const int32 n = (int32)lb.Read(8) + 1;
						t.bits = n > 16 ? 0 : (n > 4 ? 1 : (n > 2 ? 2 : 3));
						if (!ReadImage(lb, n, 1, false, t.data))
							return false;
						for (uint64 i = 1; i < t.data.Size(); ++i) // écrite en différences
							t.data[i] = Add(t.data[i], t.data[i - 1]);
						width = PartsDe(width, t.bits);
					}
					if (lb.finished)
						return false;
					transformations.PushBack(t);
				}
				if (!ReadImage(lb, width, h, true, image))
					return false;
				for (uint64 i = transformations.Size(); i > 0; --i) {
					const Transformation &t = transformations[i - 1];
					switch (t.type) {
						case kPredict:
							UndoPrediction(t, h, image);
							break;
						case kCrossColor:
							UndoCrossColor(t, h, image);
							break;
						case kSubtractGreen:
							UndoSubtractGreen(image);
							break;
						default:
							UndoPalette(t, h, image);
							break;
					}
				}
				return true;
			}

			NkImage ReadLossless(const uint8 *d, usize n) {
				if (n < 5 || d[0] != 0x2F)
					return NkImage();
				BitReader lb;
				lb.Open(d + 1, n - 1);
				const int32 w = (int32)lb.Read(14) + 1;
				const int32 h = (int32)lb.Read(14) + 1;
				const bool alpha = lb.Read(1) != 0;
				if (lb.Read(3) != 0 || (uint64)w * (uint64)h > kPixelsMax)
					return NkImage();
				NkVector<uint32> argb;
				if (!ReadStream(lb, w, h, argb))
					return NkImage();
				NkImage img = NkImage::Alloc(w, h,
											 alpha ? NkImagePixelFormat::NK_ImagePixelFormat_RGBA32
												   : NkImagePixelFormat::NK_ImagePixelFormat_RGB24);
				if (!img.IsValid())
					return NkImage();
				const uint32 *src = argb.Data();
				for (int32 y = 0; y < h; ++y) {
					uint8 *dst = img.RowPtr(y);
					for (int32 x = 0; x < w; ++x) {
						const uint32 p = *src++;
						*dst++ = (uint8)(p >> 16);
						*dst++ = (uint8)(p >> 8);
						*dst++ = (uint8)p;
						if (alpha)
							*dst++ = (uint8)(p >> 24);
					}
				}
				return img;
			}

			// =================================================================
			//  2. LA TRANSPARENCE D'UNE IMAGE AVEC PERTES
			// =================================================================

			bool ReadTransparency(const uint8 *d, usize n, int32 w, int32 h, NkVector<uint8> &plan) {
				if (n < 1)
					return false;
				const int32 method = d[0] & 3;
				const int32 filter = (d[0] >> 2) & 3;
				const uint64 total = (uint64)w * (uint64)h;
				if (method > 1)
					return false;
				plan.Resize(total);
				if (method == 0) {
					if ((uint64)(n - 1) < total)
						return false;
					for (uint64 i = 0; i < total; ++i)
						plan[i] = d[1 + i];
				} else {
					BitReader lb;
					lb.Open(d + 1, n - 1);
					NkVector<uint32> argb;
					if (!ReadStream(lb, w, h, argb))
						return false;
					for (uint64 i = 0; i < total; ++i)
						plan[i] = (uint8)(argb[i] >> 8); // la transparence voyage dans le vert
				}
				if (filter == 0)
					return true;
				uint8 *p = plan.Data();
				for (int32 y = 0; y < h; ++y, p += w) {
					const uint8 *top = y > 0 ? p - w : nullptr;
					if (!top || filter == 1) { // depuis la gauche
						uint8 before = top ? top[0] : (uint8)0;
						for (int32 x = 0; x < w; ++x)
							before = p[x] = (uint8)(p[x] + before);
					} else if (filter == 2) { // depuis le haut
						for (int32 x = 0; x < w; ++x)
							p[x] = (uint8)(p[x] + top[x]);
					} else { // gauche + haut - diagonale
						int32 left = top[0], diag = top[0];
						for (int32 x = 0; x < w; ++x) {
							const int32 s = top[x];
							p[x] = (uint8)(p[x] + Clamp(left + s - diag));
							left = p[x];
							diag = s;
						}
					}
				}
				return true;
			}

			// =================================================================
			//  3. L'IMAGE AVEC PERTES
			// =================================================================

			inline int32 Times(int32 v, int32 coef) {
				return (v * coef) >> 8;
			}

			inline uint8 To8(int32 v) {
				return (uint8)((v & ~16383) == 0 ? (v >> 6) : (v < 0 ? 0 : 255));
			}

			inline void WriteRgb(uint8 *dst, int32 y, int32 u, int32 v) {
				const int32 l = Times(y, 19077);
				dst[0] = To8(l + Times(v, 26149) - 14234);
				dst[1] = To8(l - Times(u, 6419) - Times(v, 13320) + 8708);
				dst[2] = To8(l + Times(u, 33050) - 17685);
			}

			/// Une ligne de l'image. `u0`, `v0` : la ligne de couleur la plus proche ;
			/// `u1`, `v1` : l'autre voisine. Chaque pixel mélange ses quatre voisins de
			/// couleur (9, 3, 3, 1 sur 16), avec les arrondis de la référence.
			void WriteLine(const uint8 *y, const uint8 *u0, const uint8 *v0, const uint8 *u1, const uint8 *v1, int32 w,
						   int32 channels, uint8 *dst) {
				int32 pu = u0[0], pv = v0[0], lu = u1[0], lv = v1[0];
				WriteRgb(dst, y[0], (3 * pu + lu + 2) >> 2, (3 * pv + lv + 2) >> 2);
				const int32 pairs = (w - 1) >> 1;
				for (int32 i = 1; i <= pairs; ++i) {
					const int32 pu2 = u0[i], pv2 = v0[i], lu2 = u1[i], lv2 = v1[i];
					const int32 su = pu + pu2 + lu + lu2 + 8, sv = pv + pv2 + lv + lv2 + 8;
					// `a` sert le pixel de gauche de la paire, `b` celui de droite.
					const int32 au = (su + 2 * (pu2 + lu)) >> 3, av = (sv + 2 * (pv2 + lv)) >> 3;
					const int32 bu = (su + 2 * (pu + lu2)) >> 3, bv = (sv + 2 * (pv + lv2)) >> 3;
					WriteRgb(dst + (2 * i - 1) * channels, y[2 * i - 1], (au + pu) >> 1, (av + pv) >> 1);
					WriteRgb(dst + 2 * i * channels, y[2 * i], (bu + pu2) >> 1, (bv + pv2) >> 1);
					pu = pu2;
					pv = pv2;
					lu = lu2;
					lv = lv2;
				}
				if ((w & 1) == 0)
					WriteRgb(dst + (w - 1) * channels, y[w - 1], (3 * pu + lu + 2) >> 2, (3 * pv + lv + 2) >> 2);
			}

			NkImage ReadLossy(const uint8 *d, usize n, const uint8 *alph, usize sizeAlph) {
				media::NkVp8FrameTag head;
				if (!media::NkVp8ParseFrameTag(d, n, head) || !head.keyFrame || head.width <= 0 || head.height <= 0 ||
					(uint64)head.width * (uint64)head.height > kPixelsMax)
					return NkImage();
				media::NkVp8Image yuv;
				if (!media::NkVp8DecodeStillImage(d, n, yuv))
					return NkImage();
				const int32 w = yuv.width, h = yuv.height;
				NkVector<uint8> plan;
				if (alph && !ReadTransparency(alph, sizeAlph, w, h, plan))
					return NkImage();
				const int32 channels = alph ? 4 : 3;
				NkImage img = NkImage::Alloc(w, h,
											 alph ? NkImagePixelFormat::NK_ImagePixelFormat_RGBA32
												  : NkImagePixelFormat::NK_ImagePixelFormat_RGB24);
				if (!img.IsValid())
					return NkImage();
				const int32 chromaRows = (h + 1) >> 1;
				for (int32 y = 0; y < h; ++y) {
					const int32 near = y >> 1;
					int32 other = (y & 1) ? near + 1 : near - 1;
					if (other < 0 || other >= chromaRows)
						other = near;
					const int64 a = (int64)near * yuv.uvStride, b = (int64)other * yuv.uvStride;
					uint8 *dst = img.RowPtr(y);
					WriteLine(yuv.Y() + (int64)y * yuv.yStride, yuv.U() + a, yuv.V() + a, yuv.U() + b, yuv.V() + b, w,
							  channels, dst);
					if (alph) {
						const uint8 *src = plan.Data() + (int64)y * w;
						for (int32 x = 0; x < w; ++x)
							dst[x * 4 + 3] = src[x];
					}
				}
				return img;
			}

			// =================================================================
			//  LES MORCEAUX DU FICHIER
			// =================================================================

			inline uint32 Read32(const uint8 *d) {
				return (uint32)d[0] | ((uint32)d[1] << 8) | ((uint32)d[2] << 16) | ((uint32)d[3] << 24);
			}

			inline bool IsTag(const uint8 *d, const char *name) {
				return d[0] == (uint8)name[0] && d[1] == (uint8)name[1] && d[2] == (uint8)name[2] &&
					   d[3] == (uint8)name[3];
			}

			/// Parcourt les morceaux dans l'ordre du fichier ; la première image trouvée
			/// gagne, avec la transparence lue juste avant elle.
			NkImage ReadChunks(const uint8 *d, usize n, int32 depth) {
				const uint8 *alph = nullptr;
				usize sizeAlph = 0;
				usize p = 0;
				while (p + 8 <= n) {
					const usize size = (usize)Read32(d + p + 4);
					const uint8 *body = d + p + 8;
					if (size > n - p - 8)
						return NkImage(); // morceau plus long que le fichier : abîmé
					if (IsTag(d + p, "VP8L"))
						return ReadLossless(body, size);
					if (IsTag(d + p, "VP8 "))
						return ReadLossy(body, size, alph, sizeAlph);
					if (IsTag(d + p, "ALPH")) {
						alph = body;
						sizeAlph = size;
					} else if (IsTag(d + p, "ANMF") && size > 16 && depth == 0) {
						return ReadChunks(body + 16, size - 16, 1);
					}
					p += 8 + size + (size & 1);
				}
				return NkImage();
			}

		} // namespace

		NkImage NkWebPRead(const uint8 *data, usize size) noexcept {
			if (!data || size < 20 || !IsTag(data, "RIFF") || !IsTag(data + 8, "WEBP"))
				return NkImage();
			return ReadChunks(data + 12, size - 12, 0);
		}

	} // namespace webp
} // namespace nkentseu
