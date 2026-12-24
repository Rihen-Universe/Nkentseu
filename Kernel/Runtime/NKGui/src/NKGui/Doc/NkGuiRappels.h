#pragma once
// -----------------------------------------------------------------------------
// @File    NkGuiRappels.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiRappels.h
 * @brief La table des rappels : un nom donne un appelable, par-dessus le point d'entrée des `Callback`.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-rappels.md
 * @ingroup NKGui
 */

#ifndef NK_GUI_DOC_NKGUIRAPPELS_H
#define NK_GUI_DOC_NKGUIRAPPELS_H

#include "NKContainers/Functional/NkFunction.h"
#include "NKGui/Doc/NkGuiInteraction.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @brief La table `nom -> appelable` que l'hôte pose devant l'évaluateur.
		 *
		 * ⚠️ ELLE APPARTIENT À L'HÔTE, ET L'ÉVALUATEUR N'EN GARDE QU'UN POINTEUR
		 *    (`rappelUser`). Elle doit donc vivre AUSSI LONGTEMPS que les images
		 *    qui l'appellent : une table locale à une fonction qui rend la main
		 *    est un défaut, pas une commodité. Même leçon que le registre des
		 *    jetons et que les tables d'actions et de zones.
		 *
		 * Emploi :
		 *
		 *     NkGuiRappels rappels;                        // membre de l'application
		 *     rappels.Brancher("sauver", [&](const NkGuiAppelCallback &) { Sauver(); });
		 *     rappels.Brancher("ouvrir", NkGuiRappels::Rappel(this, &App::SurOuvrir));
		 *     rappels.BrancherSur(exe.eval);               // une ligne, pas deux
		 */
		class NkGuiRappels {
			public:
				/**
				 * @brief La signature d'un rappel. L'appel porte son nom, le comportement
				 * d'où il part et jusqu'à quatre arguments déjà évalués.
				 */
				using Rappel = NkFunction<void(const NkGuiAppelCallback &)>;

				/// Capacité fixe : ce noyau est zero-STL, et une application
				/// d'édition déclare quelques dizaines d'actions, pas des milliers.
				/// Un dépassement se REFUSE et se compte — il ne s'écrase pas.
				static const uint32 kMax = 96u;

				// ── CE QUE LA TABLE A FAIT, ET CE QU'ELLE N'A PAS SU FAIRE ──────
				uint32 branches = 0u;	///< noms neufs acceptés
				uint32 remplaces = 0u;	///< noms déjà présents, ré-branchés
				uint32 refuses = 0u;	///< la table était pleine
				uint32 servis = 0u;		///< appels remis à un destinataire
				/// ⚠️ LE CHIFFRE QUI COMPTE VRAIMENT. Un `Callback` dont personne
				///    n'a pris la charge est le défaut que cette classe existe pour
				///    rendre visible.
				uint32 sansDestinataire = 0u;
				NkString dernierSansDestinataire;

				/**
				 * @brief Débranche tous les rappels.
				 */
				void Vider() noexcept {
					for (uint32 i = 0; i < mNb; ++i) {
						mNoms[i] = NkString();
						mRappels[i] = nullptr;
					}
					mNb = 0u;
				}

				/**
				 * @brief Nombre de noms branchés.
				 * @return Le nombre de branchements.
				 */
				uint32 Nombre() const noexcept {
					return mNb;
				}

				/**
				 * @brief Remet à zéro les compteurs d'APPEL, sans toucher aux
				 * branchements. À appeler par image, comme
				 * `NkGuiExecution::ReinitialiserCompteurs`.
				 *
				 * ⚠️ ELLE NE TOUCHE PAS À `branches`/`remplaces`/`refuses` : ceux-là
				 *    décrivent la table, pas l'image. Les remettre à zéro chaque
				 *    image aurait effacé la trace d'un branchement REFUSÉ, qui est
				 *    justement ce qu'on veut pouvoir lire après coup.
				 */
				void ReinitialiserCompteursAppel() noexcept {
					servis = 0u;
					sansDestinataire = 0u;
					dernierSansDestinataire = NkString();
				}

				/**
				 * @brief Branche `f` sur le nom `nom`. Rend faux si la table est pleine —
				 * et le compte, plutôt que d'écraser un voisin en silence.
				 * @param nom Le nom du rappel ; un nom déjà branché est remplacé.
				 * @param f Le rappel, déplacé dans la table.
				 * @return Faux si la table est pleine (le refus est compté).
				 */
				bool Brancher(NkStringView nom, Rappel f) noexcept {
					const int32 i = Index(nom);
					if (i >= 0) {
						mRappels[(uint32)i] = traits::NkMove(f);
						++remplaces;
						return true;
					}
					if (mNb >= kMax) {
						++refuses;
						return false;
					}
					mNoms[mNb] = NkString(nom);
					mRappels[mNb] = traits::NkMove(f);
					++mNb;
					++branches;
					return true;
				}

				/**
				 * @brief Retire le branchement de `nom`. Rend faux s'il n'y en avait pas —
				 * « rien à retirer » et « retiré » sont deux réponses distinctes.
				 * @param nom Le nom du rappel.
				 * @return Faux s'il n'y avait pas de branchement pour ce nom.
				 */
				bool Debrancher(NkStringView nom) noexcept {
					const int32 i = Index(nom);
					if (i < 0)
						return false;
					const uint32 k = (uint32)i;
					const uint32 dernier = mNb - 1u;
					if (k != dernier) {
						mNoms[k] = mNoms[dernier];
						mRappels[k] = traits::NkMove(mRappels[dernier]);
					}
					mNoms[dernier] = NkString();
					mRappels[dernier] = nullptr;
					--mNb;
					return true;
				}

				/**
				 * @brief Indique si un nom est branché.
				 * @param nom Le nom du rappel.
				 * @return Vrai s'il est dans la table.
				 */
				bool EstBranche(NkStringView nom) const noexcept {
					return Index(nom) >= 0;
				}

				/**
				 * @brief Sert un appel. Rend faux quand personne n'a pris la charge — et
				 * l'a déjà COMPTÉ et NOMMÉ avant de rendre.
				 * @param a L'appel, avec le nom du rappel visé.
				 * @return Vrai si un rappel a pris l'appel ; faux sinon, déjà compté et nommé.
				 */
				bool Servir(const NkGuiAppelCallback &a) noexcept {
					const int32 i = Index(NkStringView(a.nom.CStr()));
					if (i < 0 || mRappels[(uint32)i] == nullptr) {
						++sansDestinataire;
						dernierSansDestinataire = a.nom;
						return false;
					}
					mRappels[(uint32)i](a);
					++servis;
					return true;
				}

				// ── LE PONT VERS LE MÉCANISME NU ────────────────────────────────
				/**
				 * @brief ⚠️ C'EST ELLE QUI FAIT QU'IL N'Y A QU'UN SEUL MÉCANISME. La table
				 *    n'est pas un second chemin vers l'application : elle est un
				 *    `NkGuiCallbackFn` ordinaire, qui se reçoit lui-même dans le
				 *    `void *` que l'évaluateur transporte déjà.
				 * @param a L'appel venu de l'évaluateur.
				 * @param user La table NkGuiRappels, posée par NkGuiRappels::BrancherSur ; nulle : rien.
				 */
				static void Pont(const NkGuiAppelCallback &a, void *user) noexcept {
					NkGuiRappels *t = (NkGuiRappels *)user;
					if (t)
						(void)t->Servir(a);
				}

				/**
				 * @brief Pose le pont et la table sur un évaluateur. Une ligne au lieu des
				 * deux que le banc écrivait six fois.
				 * @param eval L'évaluateur qui reçoit le pont et la table.
				 */
				void BrancherSur(NkGuiEvaluateur &eval) noexcept {
					eval.rappel = &NkGuiRappels::Pont;
					eval.rappelUser = this;
				}

				/**
				 * @brief Le nom branché à l'indice `i` — pour un relevé, une sonde, un
				 * panneau qui liste les actions disponibles.
				 * @param i L'indice, de 0 à Nombre() - 1 (non vérifié).
				 * @return Le nom branché à cet indice.
				 */
				const NkString &NomA(uint32 i) const noexcept {
					return mNoms[i];
				}

			private:
				int32 Index(NkStringView nom) const noexcept {
					for (uint32 i = 0; i < mNb; ++i)
						if (MemeNom(NkStringView(mNoms[i].CStr()), nom))
							return (int32)i;
					return -1;
				}

				/// ⚠️ COMPARAISON D'OCTETS, PAS DE `strcmp`. Un `NkStringView` n'est
				///    pas terminé par zéro : le lire avec une fonction de la libc
				///    dépasserait la tranche. C'est la même comparaison que celle de
				///    la table des jetons, écrite pour la même raison.
				static bool MemeNom(NkStringView a, NkStringView b) noexcept {
					if (a.Size() != b.Size())
						return false;
					for (usize i = 0; i < a.Size(); ++i)
						if (a.Data()[i] != b.Data()[i])
							return false;
					return true;
				}

				NkString mNoms[kMax];
				Rappel mRappels[kMax];
				uint32 mNb = 0u;
		};

	} // namespace nkgui
} // namespace nkentseu

#endif // NK_GUI_DOC_NKGUIRAPPELS_H

// =============================================================================
// Copyright (c) 2024-2026 Rihen. Tous droits reserves.
// =============================================================================
