// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkMachinePocketPy : la machine Python (PocketPy 2.2.0) commune (01/12/2026, scripts-communs-2).
//
// Deux étages, comme Lua :
//   - les PLACES de machine, COMMUNES au processus. PocketPy a 16 machines (0 : celle par défaut, jamais prise ;
//     1 à 15 : une par hôte). La table vivait dans l'hôte Python de Noge (NkHotePocketPy.cpp, gHotes[16]) : deux
//     moteurs dans le même processus se seraient donné la même place. Elle est DÉPLACÉE ici ; Noge la prend par
//     NkPyPrendrePlace, avec son genre (un hôte de Noge ne lit jamais une place de la machine commune) ;
//   - la MACHINE (NkMachineScript) : un script importe le module des natives et dérive sa classe de `Script` :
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
// =============================================================================
#pragma once

#include "NKScripting/NkMachineScript.h"

namespace nkentseu {
	namespace scripting {

		/// Les genres de propriétaire d'une place : un hôte de Noge, ou la machine commune.
		constexpr uint32 kPyGenreNoge = 1u;
		constexpr uint32 kPyGenreMachine = 2u;
		constexpr int kPyPlaces = 16;

		/// Une place libre (1 à 15) pour `proprietaire` ; initialise PocketPy au premier appel. 0 : plus de place.
		int NkPyPrendrePlace(void *proprietaire, uint32 genre) noexcept;
		/// Rend la place (l'appelant a remis sa machine à zéro : py_resetvm).
		void NkPyRendrePlace(int place) noexcept;
		/// Le propriétaire de la place s'il est de ce genre ; nul sinon.
		void *NkPyProprietaire(int place, uint32 genre) noexcept;

		/// La machine (NkCreerMachine(« py »)).
		NkMachineScript *NkCreerMachinePocketPy() noexcept;

		/// @brief (02/12/2026, scripts-communs-6) La hauteur de la pile de PocketPy de `machine`, comptée depuis sa
		/// naissance (en valeurs). Après chaque Charger, Creer, Appeler, même en erreur, elle revient à 0 : un banc
		/// la lit avant et après une avalanche d'appels.
		/// @param machine une machine de NkCreerMachine(« py »).
		/// @return la hauteur ; -1 si `machine` est nulle, d'un autre langage, ou pas prête.
		int64 NkPyHauteurPile(NkMachineScript *machine) noexcept;

	} // namespace scripting
} // namespace nkentseu
