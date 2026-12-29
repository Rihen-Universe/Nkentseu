/**
 * @file NkWaitHook.h
 * @brief Crochet appelé par NkThreadPool::Join pendant que le fil appelant attend.
 * @details (25/12/2026) UN GESTE PENDANT L'ATTENTE DU POOL. NkThreadPool::Join bloque le fil appelant jusqu'à la fin des
 *          tâches. Pendant le chargement d'une application Android, ce fil est celui qui sert les événements du système
 *          (touchers, cycle de vie) : bloqué plus de 5 s pendant un calcul (ciel, éclairage indirect), il fait déclarer
 *          l'application « ne répond pas ». Le crochet, s'il est posé, est appelé environ toutes les 25 ms PENDANT l'attente,
 *          verrou du pool rendu : la fenêtre (NKWindow, NkSystemPump.h) y pompe ses événements. Sans crochet (le défaut),
 *          Join attend comme avant. Le crochet doit être court et ne jamais rappeler Join.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#ifndef __NKENTSEU_THREADING_NKCROCHETATTENTE_H__
#define __NKENTSEU_THREADING_NKCROCHETATTENTE_H__

#include "NKCore/NkTypes.h"
#include "NKCore/NkAtomic.h"

namespace nkentseu {
	namespace threading {
		/** @brief Le geste appelé pendant l'attente du pool (sur le fil qui attend). */
		using NkWaitHook = void (*)();

		/**
		 * @brief L'état partagé : l'adresse du crochet, 0 sans crochet (une seule instance dans le binaire).
		 * @return La variable atomique qui porte l'adresse.
		 * @note Sûr entre fils : la variable est atomique.
		 */
		inline NkAtomic<nk_uintptr> &NkWaitHookState() noexcept {
			static NkAtomic<nk_uintptr> state(0u);
			return state;
		}

		/**
		 * @brief Pose (ou retire, avec nullptr) le crochet.
		 * @param hook Fonction à appeler pendant l'attente, ou nullptr.
		 * @note Appelable depuis n'importe quel fil. Join lit le crochet à l'entrée de l'attente : un Join déjà en cours
		 *       ne voit pas le changement.
		 */
		inline void NkSetWaitHook(NkWaitHook hook) noexcept {
			NkWaitHookState().Store(reinterpret_cast<nk_uintptr>(hook));
		}

		/**
		 * @brief Lit le crochet posé.
		 * @return Le crochet, ou nullptr s'il n'y en a pas.
		 * @note Appelable depuis n'importe quel fil.
		 */
		inline NkWaitHook NkGetWaitHook() noexcept {
			return reinterpret_cast<NkWaitHook>(NkWaitHookState().Load());
		}
	} // namespace threading
} // namespace nkentseu

#endif // __NKENTSEU_THREADING_NKCROCHETATTENTE_H__
