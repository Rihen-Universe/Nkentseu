// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIRAPPELS_H__
#define __NKENTSEU_NKGUI_NKGUIRAPPELS_H__
// -----------------------------------------------------------------------------
// @File    NkGuiRappels.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiRappels.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La table des rappels : un nom donne un appelable, par-dessus le point d'entrée des `Callback`.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-rappels.md
 * @ingroup NKGui
 */


#include "NKContainers/Functional/NkFunction.h"
#include "NKGui/Doc/NkGuiInteraction.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @class NkGuiCallbacks
		 * @brief La table `nom -> appelable` que l'hôte pose devant l'évaluateur.
		 *
		 * ⚠️ ELLE APPARTIENT À L'HÔTE, ET L'ÉVALUATEUR N'EN GARDE QU'UN POINTEUR
		 *    (`callbackUser`). Elle doit donc vivre AUSSI LONGTEMPS que les images
		 *    qui l'appellent : une table locale à une fonction qui rend la main
		 *    est un défaut, pas une commodité. Même leçon que le registre des
		 *    jetons et que les tables d'actions et de zones.
		 *
		 * Emploi :
		 *
		 *     NkGuiCallbacks rappels;                        // membre de l'application
		 *     rappels.Brancher("sauver", [&](const NkGuiCallCallback &) { Sauver(); });
		 *     rappels.Brancher("ouvrir", NkGuiCallbacks::Rappel(this, &App::SurOuvrir));
		 *     rappels.ConnectTo(exe.eval);               // une ligne, pas deux
		 */
		class NkGuiCallbacks {
			public:
				/**
				 * @typedef Callback
				 * @brief La signature d'un rappel. L'appel porte son nom, le comportement
				 * d'où il part et jusqu'à quatre arguments déjà évalués.
				 */
				using Callback = NkFunction<void(const NkGuiCallCallback &)>;

				/// Capacité fixe : ce noyau est zero-STL, et une application
				/// d'édition déclare quelques dizaines d'actions, pas des milliers.
				/// Un dépassement se REFUSE et se compte — il ne s'écrase pas.
				static const uint32 kMax = 96u;

				// ── CE QUE LA TABLE A FAIT, ET CE QU'ELLE N'A PAS SU FAIRE ──────
				uint32 branches = 0u; ///< noms neufs acceptés
				uint32 replaced = 0u; ///< noms déjà présents, ré-branchés
				uint32 rejected = 0u; ///< la table était pleine
				uint32 served = 0u;	  ///< appels remis à un destinataire
				/// ⚠️ LE CHIFFRE QUI COMPTE VRAIMENT. Un `Callback` dont personne
				///    n'a pris la charge est le défaut que cette classe existe pour
				///    rendre visible.
				uint32 noRecipient = 0u;
				NkString lastWithoutRecipient;

				/**
				 * @fn Clear
				 * @brief Débranche tous les rappels.
				 */
				void Clear() noexcept {
					for (uint32 i = 0; i < mNb; ++i) {
						mNames[i] = NkString();
						mCallbacks[i] = nullptr;
					}
					mNb = 0u;
				}

				/**
				 * @fn Count
				 * @brief Nombre de noms branchés.
				 * @return Le nombre de branchements.
				 */
				uint32 Count() const noexcept {
					return mNb;
				}

				/**
				 * @fn ResetCallCounters
				 * @brief Remet à zéro les compteurs d'APPEL, sans toucher aux
				 * branchements. À appeler par image, comme
				 * `NkGuiExecution::ReinitialiserCompteurs`.
				 *
				 * ⚠️ ELLE NE TOUCHE PAS À `branches`/`remplaces`/`refuses` : ceux-là
				 *    décrivent la table, pas l'image. Les remettre à zéro chaque
				 *    image aurait effacé la trace d'un branchement REFUSÉ, qui est
				 *    justement ce qu'on veut pouvoir lire après coup.
				 */
				void ResetCallCounters() noexcept {
					served = 0u;
					noRecipient = 0u;
					lastWithoutRecipient = NkString();
				}

				/**
				 * @fn Connect
				 * @brief Branche `f` sur le nom `nom`. Rend faux si la table est pleine —
				 * et le compte, plutôt que d'écraser un voisin en silence.
				 * @param name Le nom du rappel ; un nom déjà branché est remplacé.
				 * @param f Le rappel, déplacé dans la table.
				 * @return Faux si la table est pleine (le refus est compté).
				 */
				bool Connect(NkStringView name, Callback f) noexcept {
					const int32 i = Index(name);
					if (i >= 0) {
						mCallbacks[(uint32)i] = traits::NkMove(f);
						++replaced;
						return true;
					}
					if (mNb >= kMax) {
						++rejected;
						return false;
					}
					mNames[mNb] = NkString(name);
					mCallbacks[mNb] = traits::NkMove(f);
					++mNb;
					++branches;
					return true;
				}

				/**
				 * @fn Disconnect
				 * @brief Retire le branchement de `nom`. Rend faux s'il n'y en avait pas —
				 * « rien à retirer » et « retiré » sont deux réponses distinctes.
				 * @param name Le nom du rappel.
				 * @return Faux s'il n'y avait pas de branchement pour ce nom.
				 */
				bool Disconnect(NkStringView name) noexcept {
					const int32 i = Index(name);
					if (i < 0)
						return false;
					const uint32 k = (uint32)i;
					const uint32 last = mNb - 1u;
					if (k != last) {
						mNames[k] = mNames[last];
						mCallbacks[k] = traits::NkMove(mCallbacks[last]);
					}
					mNames[last] = NkString();
					mCallbacks[last] = nullptr;
					--mNb;
					return true;
				}

				/**
				 * @fn IsConnected
				 * @brief Indique si un nom est branché.
				 * @param name Le nom du rappel.
				 * @return Vrai s'il est dans la table.
				 */
				bool IsConnected(NkStringView name) const noexcept {
					return Index(name) >= 0;
				}

				/**
				 * @fn Serve
				 * @brief Sert un appel. Rend faux quand personne n'a pris la charge — et
				 * l'a déjà COMPTÉ et NOMMÉ avant de rendre.
				 * @param a L'appel, avec le nom du rappel visé.
				 * @return Vrai si un rappel a pris l'appel ; faux sinon, déjà compté et nommé.
				 */
				bool Serve(const NkGuiCallCallback &a) noexcept {
					const int32 i = Index(NkStringView(a.name.CStr()));
					if (i < 0 || mCallbacks[(uint32)i] == nullptr) {
						++noRecipient;
						lastWithoutRecipient = a.name;
						return false;
					}
					mCallbacks[(uint32)i](a);
					++served;
					return true;
				}

				// ── LE PONT VERS LE MÉCANISME NU ────────────────────────────────
				/**
				 * @fn Bridge
				 * @brief ⚠️ C'EST ELLE QUI FAIT QU'IL N'Y A QU'UN SEUL MÉCANISME. La table
				 *    n'est pas un second chemin vers l'application : elle est un
				 *    `NkGuiCallbackFn` ordinaire, qui se reçoit lui-même dans le
				 *    `void *` que l'évaluateur transporte déjà.
				 * @param a L'appel venu de l'évaluateur.
				 * @param user La table NkGuiCallbacks, posée par NkGuiCallbacks::ConnectTo ; nulle : rien.
				 */
				static void Bridge(const NkGuiCallCallback &a, void *user) noexcept {
					NkGuiCallbacks *t = (NkGuiCallbacks *)user;
					if (t)
						(void)t->Serve(a);
				}

				/**
				 * @fn ConnectTo
				 * @brief Pose le pont et la table sur un évaluateur. Une ligne au lieu des
				 * deux que le banc écrivait six fois.
				 * @param eval L'évaluateur qui reçoit le pont et la table.
				 */
				void ConnectTo(NkGuiEvaluator &eval) noexcept {
					eval.callback = &NkGuiCallbacks::Bridge;
					eval.callbackUser = this;
				}

				/**
				 * @fn NameA
				 * @brief Le nom branché à l'indice `i` — pour un relevé, une sonde, un
				 * panneau qui liste les actions disponibles.
				 * @param i L'indice, de 0 à Nombre() - 1 (non vérifié).
				 * @return Le nom branché à cet indice.
				 */
				const NkString &NameA(uint32 i) const noexcept {
					return mNames[i];
				}

			private:
				int32 Index(NkStringView name) const noexcept {
					for (uint32 i = 0; i < mNb; ++i)
						if (SameName(NkStringView(mNames[i].CStr()), name))
							return (int32)i;
					return -1;
				}

				/// ⚠️ COMPARAISON D'OCTETS, PAS DE `strcmp`. Un `NkStringView` n'est
				///    pas terminé par zéro : le lire avec une fonction de la libc
				///    dépasserait la tranche. C'est la même comparaison que celle de
				///    la table des jetons, écrite pour la même raison.
				static bool SameName(NkStringView a, NkStringView b) noexcept {
					if (a.Size() != b.Size())
						return false;
					for (usize i = 0; i < a.Size(); ++i)
						if (a.Data()[i] != b.Data()[i])
							return false;
					return true;
				}

				NkString mNames[kMax];
				Callback mCallbacks[kMax];
				uint32 mNb = 0u;
		};

	} // namespace nkgui
} // namespace nkentseu


// =============================================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#endif // __NKENTSEU_NKGUI_NKGUIRAPPELS_H__
