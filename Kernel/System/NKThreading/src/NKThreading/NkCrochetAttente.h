// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkCrochetAttente.h
// =============================================================================
// Description :
//   Crochet appelé par NkThreadPool::Join pendant que le fil appelant attend.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
//
// (25/12/2026) UN GESTE PENDANT L'ATTENTE DU POOL. NkThreadPool::Join bloque le fil appelant jusqu'à la fin des
// tâches. Pendant le chargement d'une application Android, ce fil est celui qui sert les événements du système
// (touchers, cycle de vie) : bloqué plus de 5 s pendant un calcul (ciel, éclairage indirect), il fait déclarer
// l'application « ne répond pas ». Le crochet, s'il est posé, est appelé environ toutes les 25 ms PENDANT l'attente,
// verrou du pool rendu : la fenêtre (NKWindow, NkSystemPump.h) y pompe ses événements. Sans crochet (le défaut),
// Join attend comme avant. Le crochet doit être court et ne jamais rappeler Join.
#pragma once
#ifndef __NKENTSEU_THREADING_NKCROCHETATTENTE_H__
#define __NKENTSEU_THREADING_NKCROCHETATTENTE_H__

#include "NKCore/NkTypes.h"
#include "NKCore/NkAtomic.h"

namespace nkentseu {
	namespace threading {
		/// Le geste appelé pendant l'attente du pool (sur le fil qui attend).
		using NkCrochetAttente = void (*)();

		/// L'état partagé : l'adresse du crochet, 0 sans crochet (une seule instance dans le binaire).
		inline NkAtomic<nk_uintptr> &NkWaitHookState() noexcept {
			static NkAtomic<nk_uintptr> state(0u);
			return state;
		}

		/// Pose (ou retire, avec nullptr) le crochet ; lu par chaque Join.
		inline void NkSetWaitHook(NkCrochetAttente crochet) noexcept {
			NkWaitHookState().Store(reinterpret_cast<nk_uintptr>(crochet));
		}

		inline NkCrochetAttente NkGetWaitHook() noexcept {
			return reinterpret_cast<NkCrochetAttente>(NkWaitHookState().Load());
		}
	} // namespace threading
} // namespace nkentseu

#endif // __NKENTSEU_THREADING_NKCROCHETATTENTE_H__
