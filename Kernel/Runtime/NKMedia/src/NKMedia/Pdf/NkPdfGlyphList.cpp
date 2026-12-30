/**
 * @file NkPdfGlyphList.cpp
 * @brief nom de glyphe -> texte UTF-8, d'apres la Adobe Glyph
 *        List (AGL). C'est la cle qui rend LISIBLES les polices Type 1 des PDF
 *        dvips/LaTeX sans table /ToUnicode : leurs encodages (/Differences ou table
 *        en clair du programme) designent les caracteres par NOM (/space, /alpha...),
 *        et l'AGL publie ce que chaque nom represente.
 * @details DONNEE PUBLIEE, PRISE TELLE QUELLE : table generee par script depuis
 *          glyphlist.txt (Adobe Type Tools, licence BSD-3-Clause,
 *          github.com/adobe-type-tools/agl-aglfn), JAMAIS retapee a la main — une
 *          transcription manuelle a deja produit un decalage d'indexation ailleurs
 *          dans ce depot. Voir THIRD_PARTY_LICENSES.md.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMedia/Pdf/NkPdfGlyphList.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			namespace {
				struct GlyphEntry {
						const char *name;
						const char *utf8;
				};

				// Triee par nom (strcmp) : la recherche est dichotomique.
				static const GlyphEntry kGlyphList[] = {
#include "NKMedia/Pdf/NkPdfGlyphListTable1.inl" // noms « A » à « Z », puis « a » à « h » (ordre des octets)
#include "NKMedia/Pdf/NkPdfGlyphListTable2.inl" // noms « i » à « z »
				};
				static const int32 kGlyphCount = static_cast<int32>(sizeof(kGlyphList) / sizeof(kGlyphList[0]));

				static int32 CompareName(const char *a, const char *b, int32 lenB) {
					int32 i = 0;
					for (; a[i] && i < lenB; ++i) {
						const int32 d = static_cast<int32>(static_cast<unsigned char>(a[i])) -
										static_cast<int32>(static_cast<unsigned char>(b[i]));
						if (d != 0)
							return d;
					}
					if (a[i])
						return 1; // a plus long
					return (i < lenB) ? -1 : 0;
				}

				static void AppendUtf8(uint32 u, NkString &out) {
					if (u < 0x80u) {
						out += static_cast<char>(u);
					} else if (u < 0x800u) {
						out += static_cast<char>(0xC0u | (u >> 6));
						out += static_cast<char>(0x80u | (u & 0x3Fu));
					} else if (u < 0x10000u) {
						out += static_cast<char>(0xE0u | (u >> 12));
						out += static_cast<char>(0x80u | ((u >> 6) & 0x3Fu));
						out += static_cast<char>(0x80u | (u & 0x3Fu));
					} else {
						out += static_cast<char>(0xF0u | (u >> 18));
						out += static_cast<char>(0x80u | ((u >> 12) & 0x3Fu));
						out += static_cast<char>(0x80u | ((u >> 6) & 0x3Fu));
						out += static_cast<char>(0x80u | (u & 0x3Fu));
					}
				}

				static int32 HexVal(char c) {
					if (c >= '0' && c <= '9')
						return c - '0';
					if (c >= 'A' && c <= 'F')
						return c - 'A' + 10;
					if (c >= 'a' && c <= 'f')
						return c - 'a' + 10;
					return -1;
				}
			} // namespace

			NkString NkPdfGlyphNameToText(const char *name, int32 len) {
				NkString out;
				if (!name || len <= 0)
					return out;
				// Un suffixe de variante (« .sc », « .alt », « a.1 ») ne change pas
				// le caractere represente : on le retire avant de chercher.
				for (int32 i = 0; i < len; ++i)
					if (name[i] == '.') {
						len = i;
						break;
					}
				if (len <= 0)
					return out;

				// 1) La liste d'Adobe, dichotomique.
				int32 lo = 0, hi = kGlyphCount - 1;
				while (lo <= hi) {
					const int32 mid = lo + (hi - lo) / 2;
					const int32 c = CompareName(kGlyphList[mid].name, name, len);
					if (c == 0) {
						out.Append(kGlyphList[mid].utf8);
						return out;
					}
					if (c < 0)
						lo = mid + 1;
					else
						hi = mid - 1;
				}

				// 2) Noms algorithmiques de la convention AGL : uniXXXX (groupes de
				// 4) et uXXXX / uXXXXX / uXXXXXX.
				if (len >= 7 && name[0] == 'u' && name[1] == 'n' && name[2] == 'i' && ((len - 3) % 4) == 0) {
					NkString tmp;
					for (int32 g = 3; g + 4 <= len; g += 4) {
						uint32 u = 0;
						for (int32 k = 0; k < 4; ++k) {
							const int32 h = HexVal(name[g + k]);
							if (h < 0)
								return out;
							u = (u << 4) | static_cast<uint32>(h);
						}
						AppendUtf8(u, tmp);
					}
					return tmp;
				}
				if (len >= 5 && len <= 7 && name[0] == 'u') {
					uint32 u = 0;
					for (int32 k = 1; k < len; ++k) {
						const int32 h = HexVal(name[k]);
						if (h < 0)
							return out;
						u = (u << 4) | static_cast<uint32>(h);
					}
					if (u <= 0x10FFFFu)
						AppendUtf8(u, out);
					return out;
				}
				return out; // nom opaque (sous-ensemble « a35 »...) : on se tait
			}

		} // namespace pdf
	} // namespace media
} // namespace nkentseu
