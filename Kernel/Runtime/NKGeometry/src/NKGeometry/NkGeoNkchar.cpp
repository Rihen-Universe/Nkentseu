// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @File    Kernel/Runtime/NKGeometry/src/NKGeometry/NkGeoNkchar.cpp
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// Description :
// Le format .nkchar (voir NkGeoNkchar.h).
// -----------------------------------------------------------------------------
#include "NKGeometry/NkGeoNkchar.h"
#include "NKGeometry/NkGeoTexte.h"

namespace nkentseu {
	namespace geometry {

		bool NkGeoReadNkchar(const char *text, usize n, NkGeoCharacter &p, char *reason, uint32 cap) {
			p = NkGeoCharacter();
			p.version = 0u;
			text::Lines L(text, n);
			char j[text::kTokens][text::kTokenSize];
			uint32 tokenCount = 0u;
			const char *lineStart = text;
			while (true) {
				const char *before = L.c;
				if (!L.Next(j, tokenCount))
					break;
				lineStart = before;
				if (tokenCount == 0u)
					continue;
				if (p.version == 0u) {
					float64 v = 0.0;
					if (!text::Equal(j[0], "nkchar") || tokenCount != 2u || !text::Real(j[1], v) || v < 1.0) {
						NkSnprintf(reason, cap, "ligne %u : le fichier doit commencer par « nkchar <version> »",
								   L.number);
						return false;
					}
					p.version = (uint32)v;
					continue;
				}
				if (text::Equal(j[0], "source") && tokenCount == 2u && j[1][1] == 0 && j[1][0] >= 'A' &&
					j[1][0] <= 'Z') {
					p.source = j[1][0];
				} else if (text::Equal(j[0], "definitions") && tokenCount == 2u) {
					text::Copy(p.definitions, sizeof(p.definitions), j[1]);
				} else if (text::Equal(j[0], "base") && tokenCount == 2u) {
					text::Copy(p.base, sizeof(p.base), j[1]);
				} else if (text::Equal(j[0], "zones") && tokenCount == 2u) {
					text::Copy(p.zones, sizeof(p.zones), j[1]);
				} else if (text::Equal(j[0], "style") && tokenCount == 2u) {
					text::Copy(p.style, sizeof(p.style), j[1]);
				} else if (text::Equal(j[0], "subdivision") && tokenCount == 2u) {
					float64 n = 0.0;
					if (!text::Real(j[1], n) || n < 0.0 || n > 4.0 || n != (float64)(uint32)n) {
						NkSnprintf(reason, cap, "ligne %u : subdivision illisible (%s ; un entier de 0 a 4)", L.number,
								   j[1]);
						return false;
					}
					p.subdivision = (uint32)n;
				} else if (text::Equal(j[0], "valeur") && tokenCount == 3u) {
					float64 v = 0.0;
					if (!text::Real(j[2], v)) {
						NkSnprintf(reason, cap, "ligne %u : valeur illisible (%s)", L.number, j[2]);
						return false;
					}
					for (usize k = 0; k < p.values.Size(); ++k)
						if (text::Equal(p.values[k].id, j[1])) {
							NkSnprintf(reason, cap, "ligne %u : %s donne deux fois", L.number, j[1]);
							return false;
						}
					NkGeoValue gv;
					text::Copy(gv.id, sizeof(gv.id), j[1]);
					gv.v = (float32)v;
					p.values.PushBack(gv);
				} else {
					// une ligne d'une version plus recente : gardee telle quelle (sans sa fin de ligne)
					const char *e = lineStart;
					while (e < L.end && *e != '\n' && *e != '\r')
						++e;
					p.unknownLines.PushBack(NkString(lineStart, (usize)(e - lineStart)));
				}
			}
			if (p.version == 0u) {
				NkSnprintf(reason, cap, "fichier vide (pas de « nkchar <version> »)");
				return false;
			}
			return true;
		}

		void NkGeoWriteNkchar(const NkGeoCharacter &p, NkString &out) {
			out = NkString();
			char l[400];
			NkSnprintf(l, sizeof(l), "nkchar %u\nsource %c\n", (unsigned)(p.version ? p.version : kNkGeoNkcharVersion),
					   p.source);
			out.Append(l);
			if (p.definitions[0]) {
				NkSnprintf(l, sizeof(l), "definitions %s\n", p.definitions);
				out.Append(l);
			}
			if (p.base[0]) {
				NkSnprintf(l, sizeof(l), "base %s\n", p.base);
				out.Append(l);
			}
			if (p.zones[0]) {
				NkSnprintf(l, sizeof(l), "zones %s\n", p.zones);
				out.Append(l);
			}
			if (p.style[0]) {
				NkSnprintf(l, sizeof(l), "style %s\n", p.style);
				out.Append(l);
			}
			if (p.subdivision) {
				NkSnprintf(l, sizeof(l), "subdivision %u\n", (unsigned)p.subdivision);
				out.Append(l);
			}
			for (usize i = 0; i < p.values.Size(); ++i) {
				NkSnprintf(l, sizeof(l), "valeur %s %.9g\n", p.values[i].id, (double)p.values[i].v);
				out.Append(l);
			}
			for (usize i = 0; i < p.unknownLines.Size(); ++i) {
				out.Append(p.unknownLines[i].CStr());
				out.Append("\n");
			}
		}

		float32 NkGeoValueOf(const NkGeoCharacter &p, const char *id, float32 fallback) {
			for (usize i = 0; i < p.values.Size(); ++i)
				if (text::Equal(p.values[i].id, id))
					return p.values[i].v;
			return fallback;
		}

	} // namespace geometry
} // namespace nkentseu
