// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @File    Kernel/Runtime/NKGeometry/src/NKGeometry/NkGeoTexte.h
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// Description :
// (25/11/2026) Le decoupage des fichiers texte de NKGeometry (.nkparams, .nkchar) : des lignes, des jetons separes
// par des blancs, `#` commente. Interne a NKGeometry (les deux lecteurs le partagent : un seul site pour ce calcul).
// Sans la bibliotheque standard.
// -----------------------------------------------------------------------------
#pragma once

#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKContainers/String/NkStringView.h"
#include "NKCore/NkTypes.h"
#include "NKCore/Text/NkSnprintf.h"

namespace nkentseu {
	namespace geometry {
		namespace text {

			/** @brief Le nombre de jetons qu'une ligne peut avoir. */
			static constexpr uint32 kTokens = 8u;
			/** @brief La capacite d'un jeton, 0 final compris. */
			static constexpr uint32 kTokenSize = 260u;

			/**
			 * @brief Egalite de deux chaines terminees par 0 ; false si l'une est nulle.
			 * @param a La premiere chaine.
			 * @param b La seconde.
			 * @return true si les deux sont non nulles et identiques.
			 */
			inline bool Equal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/**
			 * @brief Copie au plus `n` caracteres de `src` dans `dst` (capacite `cap`, 0 final toujours ecrit) ;
			 * tronque sans erreur.
			 * @param dst La destination.
			 * @param cap Sa capacite, 0 final compris (1 au moins).
			 * @param src La chaine a copier ; nulle, `dst` devient vide.
			 * @param n Le nombre de caracteres au plus ; par defaut, toute la chaine.
			 */
			inline void Copy(char *dst, usize cap, const char *src, usize n = (usize)-1) {
				usize i = 0;
				while (src && src[i] && i < n && i + 1u < cap) {
					dst[i] = src[i];
					++i;
				}
				dst[i] = 0;
			}

			/**
			 * @brief Lit `s` comme un reel dans `out` ; false si `s` est vide ou illisible.
			 * @param s La chaine, terminee par 0 (non nulle).
			 * @param out Recoit le reel.
			 * @return true si la chaine est un reel lisible par string::NkParseDouble.
			 */
			inline bool Real(const char *s, float64 &out) {
				usize n = 0;
				while (s[n])
					++n;
				return n > 0u && string::NkParseDouble(NkStringView(s, n), out);
			}

			/**
			 * @brief Les lignes d'un texte, une a une, en jetons.
			 * @ingroup NKGeometry
			 */
			struct Lines {
					const char *c = nullptr, *end = nullptr;
					uint32 number = 0u; ///< le numero de la derniere ligne lue, a partir de 1

					/**
					 * @brief Se place au debut du texte.
					 * @param t Le texte.
					 * @param n Sa longueur, en octets.
					 */
					Lines(const char *t, usize n) : c(t), end(t + n) {
					}

					/**
					 * @brief Lit la ligne suivante et la coupe en jetons separes par des blancs ; `#` commence un
					 * commentaire.
					 * @param j Recoit les jetons, chacun tronque a kTokenSize - 1 caracteres.
					 * @param n Recoit le nombre de jetons (0 : ligne vide ou commentaire) ; une ligne de plus de
					 * kTokens jetons rend kTokens + 1 (l'appelant la refuse).
					 * @return false a la fin du texte ; true sinon.
					 */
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

		} // namespace text
	} // namespace geometry
} // namespace nkentseu
