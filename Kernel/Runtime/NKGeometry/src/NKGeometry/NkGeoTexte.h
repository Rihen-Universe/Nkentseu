// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/Runtime/NKGeometry/src/NKGeometry/NkGeoTexte.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (25/11/2026) Le decoupage des fichiers texte de NKGeometry (.nkparams, .nkchar) : des lignes, des jetons separes
// par des blancs, `#` commente. Interne a NKGeometry (les deux lecteurs le partagent : un seul site pour ce calcul).
// Sans la bibliotheque standard.
// -----------------------------------------------------------------------------
#pragma once

#include "NKContainers/String/NkStringUtils.h"
#include "NKContainers/String/NkStringView.h"
#include "NKCore/NkTypes.h"
#include "NKCore/Text/NkSnprintf.h"

namespace nkentseu {
	namespace geometry {
		namespace texte {

			static constexpr uint32 kJetons = 8u;
			static constexpr uint32 kTailleJeton = 260u;

			inline bool Egal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			inline void Copier(char *dst, usize cap, const char *src, usize n = (usize)-1) {
				usize i = 0;
				while (src && src[i] && i < n && i + 1u < cap) {
					dst[i] = src[i];
					++i;
				}
				dst[i] = 0;
			}

			inline bool Reel(const char *s, float64 &out) {
				usize n = 0;
				while (s[n])
					++n;
				return n > 0u && string::NkParseDouble(NkStringView(s, n), out);
			}

			/// Les lignes d'un texte, une a une, en jetons.
			struct Lignes {
					const char *c = nullptr, *fin = nullptr;
					uint32 numero = 0u;
					Lignes(const char *t, usize n) : c(t), fin(t + n) {}
					/// Faux a la fin du texte. `n` jetons (0 : ligne vide ou commentaire) ; une ligne de plus de kJetons
					/// jetons rend kJetons + 1 (l'appelant la refuse).
					bool Suivante(char j[kJetons][kTailleJeton], uint32 &n) {
						if (c >= fin)
							return false;
						const char *d = c;
						while (c < fin && *c != '\n')
							++c;
						const char *e = c;
						if (c < fin)
							++c;
						++numero;
						n = 0u;
						while (d < e) {
							while (d < e && (*d == ' ' || *d == '\t' || *d == '\r'))
								++d;
							if (d >= e || *d == '#')
								break;
							const char *f = d;
							while (f < e && *f != ' ' && *f != '\t' && *f != '\r')
								++f;
							if (n == kJetons) {
								n = kJetons + 1u;
								break;
							}
							Copier(j[n], kTailleJeton, d, (usize)(f - d));
							++n;
							d = f;
						}
						return true;
					}
			};

		} // namespace texte
	} // namespace geometry
} // namespace nkentseu
