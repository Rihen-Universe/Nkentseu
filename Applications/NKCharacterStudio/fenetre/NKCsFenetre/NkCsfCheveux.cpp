// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsfCheveux.cpp
 * @brief Les cheveux dans la fenetre du studio : voir NkCsfCheveux.h. (24/12/2026, sur l'en-tete ecrit
 *        plus tot.)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCsFenetre/NkCsfCheveux.h"
#include "NKCsCreateur/NkCsMaillage.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKGeometry/NkGeoText.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace studio {

		namespace {

			/// Les styles, dans l'ordre de l'interface : le nom du fichier .nkcoiffure, et son libelle.
			const char *const kNoms[NkCsfCheveux::kNbStyles] = {"aucun", "raide_longue", "ondulee", "bouclee",
																"crepue"};
			const char *const kLibelles[NkCsfCheveux::kNbStyles] = {"Aucun", "Raides et longs", "Ondulés", "Bouclés",
																	"Crépus"};
			constexpr const char *kDossier = "Applications/NKCharacterStudio/donnees/coiffures/";

			bool Egal(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// Vrai si la ligne commence par le mot « cheveux » suivi d'un blanc.
			bool LigneCheveux(const char *s) {
				const char *m = "cheveux";
				while (*m && *s == *m) {
					++s;
					++m;
				}
				return *m == 0 && (*s == ' ' || *s == '\t');
			}

		} // namespace

		const char *NkCsfCheveux::NomStyle(uint32 i) {
			return i < kNbStyles ? kNoms[i] : kNoms[0];
		}

		const char *NkCsfCheveux::LibelleStyle(uint32 i) {
			return i < kNbStyles ? kLibelles[i] : kLibelles[0];
		}

		bool NkCsfCheveux::Choisir(uint32 s, char *pq, uint32 cap) {
			if (s >= kNbStyles) {
				NkSnprintf(pq, cap, "style %u inconnu", s);
				return false;
			}
			if (s == 0u) {
				style = 0u;
				coiffure = NkCsCoiffure();
				meches = NkCsMechesCalculees();
				sale = false;
				++version;
				return true;
			}
			char chemin[260];
			NkSnprintf(chemin, sizeof(chemin), "%s%s.nkcoiffure", kDossier, kNoms[s]);
			NkCsCoiffure k;
			if (!NkCsLireCoiffure(chemin, k)) {
				NkSnprintf(pq, cap, "%s illisible", chemin);
				return false;
			}
			style = s;
			coiffure = k;
			sale = true;
			return true;
		}

		bool NkCsfCheveux::Pousser(const NkCsfMaillage &corps, char *pq, uint32 cap) {
			sale = false;
			if (style == 0u) {
				meches = NkCsMechesCalculees();
				++version;
				return true;
			}
			const float64 t0 = NkChrono::Now().ToMilliseconds();
			// le corps courant, recopie dans le maillage du createur (positions et triangles ; Finaliser fait le reste)
			NkCsMaillage m;
			const usize nv = corps.p.Size();
			m.p.Resize(nv);
			for (usize i = 0u; i < nv; ++i)
				m.p[i] = NkCsV3(corps.p[i].x, corps.p[i].y, corps.p[i].z);
			m.tri.Resize(corps.tri.Size());
			for (usize i = 0u; i < corps.tri.Size(); ++i)
				m.tri[i] = corps.tri[i];
			m.Finaliser();
			// la densite d'apercu : la fenetre redessine a chaque reglage ; le .nkcoiffure garde la sienne pour
			// l'export
			NkCsCoiffure k = coiffure;
			if (densiteApercu > 0.f && densiteApercu < k.densite)
				k.densite = densiteApercu;
			NkCsMechesCalculees r;
			if (!NkCsPushStrands(m, k, r, pq, cap)) {
				meches = NkCsMechesCalculees();
				++version;
				return false;
			}
			meches = r;
			++version;
			dureeMs = (float32)(NkChrono::Now().ToMilliseconds() - t0);
			return true;
		}

		void NkCsfCheveux::LireDepuis(const geometry::NkGeoCharacter &p, char *pq, uint32 cap) {
			style = 0u;
			coiffure = NkCsCoiffure();
			meches = NkCsMechesCalculees();
			sale = false;
			for (usize i = 0u; i < p.unknownLines.Size(); ++i) {
				const char *l = p.unknownLines[i].CStr();
				if (!l || !LigneCheveux(l))
					continue;
				geometry::text::NkLines L(l, p.unknownLines[i].Length());
				char j[geometry::text::kTokens][geometry::text::kTokenSize];
				uint32 nj = 0u;
				if (!L.Next(j, nj) || nj < 2u)
					break;
				uint32 s = 0u;
				for (uint32 k = 1u; k < kNbStyles; ++k)
					if (Egal(j[1], kNoms[k]))
						s = k;
				if (s == 0u || !Choisir(s, pq, cap))
					break;
				// les reglages par-dessus le style : « longueur <m> eumelanine <c> pheomelanine <c> » (paires cle
				// valeur)
				for (uint32 k = 2u; k + 1u < nj; k += 2u) {
					float64 x = 0.0;
					if (!geometry::text::Real(j[k + 1u], x))
						continue;
					if (Egal(j[k], "longueur"))
						coiffure.longueur = (float32)x;
					else if (Egal(j[k], "eumelanine"))
						coiffure.eumelanine = (float32)x;
					else if (Egal(j[k], "pheomelanine"))
						coiffure.pheomelanine = (float32)x;
				}
				break;
			}
			++version;
		}

		void NkCsfCheveux::EcrireDans(geometry::NkGeoCharacter &p) const {
			// la ligne d'avant est retiree (au plus une ligne « cheveux » dans le fichier)
			NkVector<NkString> gardees;
			for (usize i = 0u; i < p.unknownLines.Size(); ++i) {
				const char *l = p.unknownLines[i].CStr();
				if (l && LigneCheveux(l))
					continue;
				gardees.PushBack(p.unknownLines[i]);
			}
			if (style != 0u) {
				char l[200];
				NkSnprintf(l, sizeof(l), "cheveux %s longueur %.6g eumelanine %.6g pheomelanine %.6g", kNoms[style],
						   (float64)coiffure.longueur, (float64)coiffure.eumelanine, (float64)coiffure.pheomelanine);
				gardees.PushBack(NkString(l));
			}
			p.unknownLines = gardees;
		}

	} // namespace studio
} // namespace nkentseu
