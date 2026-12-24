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
		namespace text {

			static constexpr uint32 kTokens = 8u;
			static constexpr uint32 kTokenSize = 260u;

			/// Egalite de deux chaines terminees par 0 ; false si l'une est nulle.
			inline bool Equal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// Copie au plus `n` caracteres de `src` dans `dst` (capacite `cap`, 0 final toujours ecrit) ; tronque sans erreur.
			inline void Copy(char *dst, usize cap, const char *src, usize n = (usize)-1) {
				usize i = 0;
				while (src && src[i] && i < n && i + 1u < cap) {
					dst[i] = src[i];
					++i;
				}
				dst[i] = 0;
			}

			/// Lit `s` comme un reel dans `out` ; false si `s` est vide ou illisible.
			inline bool Real(const char *s, float64 &out) {
				usize n = 0;
				while (s[n])
					++n;
				return n > 0u && string::NkParseDouble(NkStringView(s, n), out);
			}

			/// Les lignes d'un texte, une a une, en jetons.
			struct Lines {
					const char *c = nullptr, *end = nullptr;
					uint32 number = 0u;
					Lines(const char *t, usize n) : c(t), end(t + n) {}
					/// Faux a la fin du texte. `n` jetons (0 : ligne vide ou commentaire) ; une ligne de plus de kTokens
					/// jetons rend kTokens + 1 (l'appelant la refuse).
					bool Next(char j[kTokens][kTokenSize], uint32 &n) {
						if (c >= end)
							return false;
						const char *d = c;
						while (c < end && *c != '\n')
							++c;
						const char *e = c;
						if (c < end)
							++c;
						++number;
						n = 0u;
						while (d < e) {
							while (d < e && (*d == ' ' || *d == '\t' || *d == '\r'))
								++d;
							if (d >= e || *d == '#')
								break;
							const char *f = d;
							while (f < e && *f != ' ' && *f != '\t' && *f != '\r')
								++f;
							if (n == kTokens) {
								n = kTokens + 1u;
								break;
							}
							Copy(j[n], kTokenSize, d, (usize)(f - d));
							++n;
							d = f;
						}
						return true;
					}
			};

		} // namespace texte
	} // namespace geometry
} // namespace nkentseu
