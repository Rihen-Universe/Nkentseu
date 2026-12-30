// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// Description :
// NkPocketPyMachine : la machine Python (PocketPy 2.2.0) commune (01/12/2026).
//
// Deux étages, comme Lua :
//   - les PLACES de machine, COMMUNES au processus. PocketPy a 16 machines (0 : celle par défaut, jamais prise ;
//     1 à 15 : une par hôte). La table vivait dans l'hôte Python de Noge (NkHotePocketPy.cpp, gHotes[16]) : deux
//     moteurs dans le même processus se seraient donné la même place. Elle est DÉPLACÉE ici ; Noge la prend par
//     NkPyTakeSlot, avec son genre (un hôte de Noge ne lit jamais une place de la machine commune) ;
//   - la MACHINE (NkScriptMachine) : un script importe le module des natives et dérive sa classe de `Script` :
//
//       class Porte(Unkeny.Script):
//           def WhenEnteringZone(self, other, selfIsZone):
//               if selfIsZone and Unkeny.NameIs(other, "Joueur"):
//                   porte = Unkeny.FindByName("Porte")
//                   p = Unkeny.GetPosition(porte)
//                   Unkeny.Teleport(porte, Unkeny.Vec2(p.x, p.y + 2))
//                   Unkeny.Print("La porte s'ouvre")
//
//     Le module est aussi posé dans les globales (`import Unkeny` marche, et n'est pas obligatoire). Une instance
//     est un objet de la classe (`self.compteur = 0` garde l'état) ; un vec2 est le vec2 de PocketPy (x, y en
//     float32) ; une entité un entier.
// Une native PocketPy n'a pas de donnée attachée : chaque native est une fonction distincte (un patron par
// indice), qui retrouve sa machine par la place courante.
// Notre code : aucun std::, zéro avertissement.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
/**
 * @file NkPocketPyMachine.h
 * @brief La machine Python (PocketPy) commune, et les places de PocketPy partagées avec les hôtes de Noge.
 * @ingroup NKScripting
 */

#pragma once

#include "NKScripting/NkScriptMachine.h"

namespace nkentseu {
	namespace scripting {

		/// Les genres de propriétaire d'une place : un hôte de Noge, ou la machine commune.
		/** @brief Le genre d'une place prise par un hôte de Noge. */
		constexpr uint32 kPyNogeKind = 1u;
		/** @brief Le genre d'une place prise par la machine commune (NkPocketPyMachine). */
		constexpr uint32 kPyMachineKind = 2u;
		/** @brief Les machines de PocketPy : 0 (celle par défaut) et 1 à 15, les places à prendre. */
		constexpr int kPySlots = 16;

		/**
		 * @fn NkPyTakeSlot
		 * @brief Prend une place libre de PocketPy pour `owner` ; initialise PocketPy au premier appel.
		 * @param owner Le propriétaire de la place (un hôte de Noge ou une machine).
		 * @param kind Son genre : kPyNogeKind ou kPyMachineKind.
		 * @return La place, de 1 à 15 ; 0 : plus de place.
		 * @ingroup NKScripting
		 */
		int NkPyTakeSlot(void *owner, uint32 kind) noexcept;
		/**
		 * @fn NkPyReleaseSlot
		 * @brief Rend la place (l'appelant a remis sa machine à zéro : py_resetvm).
		 * @param slot La place rendue par NkPyTakeSlot.
		 * @ingroup NKScripting
		 */
		void NkPyReleaseSlot(int slot) noexcept;
		/**
		 * @fn NkPyOwner
		 * @brief Le propriétaire de la place, s'il est de ce genre.
		 * @param slot La place.
		 * @param kind Le genre attendu : kPyNogeKind ou kPyMachineKind.
		 * @return Le propriétaire ; nul si la place est libre ou d'un autre genre.
		 * @ingroup NKScripting
		 */
		void *NkPyOwner(int slot, uint32 kind) noexcept;

		/**
		 * @fn NkCreatePocketPyMachine
		 * @brief Crée la machine Python (celle que rend NkCreateMachine(« py »)).
		 * @return La machine, à rendre par NkDestroyMachine.
		 * @ingroup NKScripting
		 */
		NkScriptMachine *NkCreatePocketPyMachine() noexcept;

		/**
		 * @fn NkPyStackHeight
		 * @brief (02/12/2026) La hauteur de la pile de PocketPy de `machine`, comptée depuis sa
		 * naissance (en valeurs). Après chaque Load, Create, Call, même en erreur, elle revient à 0 : un banc
		 * la lit avant et après une avalanche d'appels.
		 * @param machine une machine de NkCreateMachine(« py »).
		 * @return la hauteur ; -1 si `machine` est nulle, d'un autre langage, ou pas prête.
		 */
		int64 NkPyStackHeight(NkScriptMachine *machine) noexcept;

	} // namespace scripting
} // namespace nkentseu
