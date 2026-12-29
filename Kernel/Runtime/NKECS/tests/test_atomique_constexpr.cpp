// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// test_atomique_constexpr : les compteurs d'identifiants de composants (NkTypeRegistry.h)
// sont des NkAtomic. Si leur constructeur n'est pas constexpr, leur initialisation peut
// devenir dynamique : un enregistrement fait pendant l'initialisation statique d'une autre
// unité pourrait incrémenter le compteur, que l'init dynamique remettrait ensuite à sa
// valeur de départ (identifiants en double).
//
// Preuve par la compilation : `constinit` (C++20) n'accepte qu'une initialisation
// constante. Contre-épreuve : sans `constexpr` sur les constructeurs de NkAtomic et
// NkAtomicFlag (NKCore/NkAtomic.h), ce fichier NE COMPILE PLUS.
// Le banc tourne en C++20 ; le module NKECS reste en C++17 (constinit y est inutilisable).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKCore/NkAtomic.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

constinit NkAtomic<uint32> gCompteur{1u};
constinit NkAtomic<ecs::NkComponentId> gIdentifiant{ecs::kInvalidComponentId};
constinit NkAtomicFlag gLock;

int main() {
	// L'initialisation constante vaut sa valeur de départ avant tout code dynamique.
	const bool ok = gCompteur.Load() == 1u && gIdentifiant.Load() == ecs::kInvalidComponentId;
	const uint32 before = gCompteur.FetchAdd(1u);
	const bool acquired = !gLock.TestAndSet();
	NkPrintln("compteur : depart {}, apres FetchAdd {}", before, gCompteur.Load());
	NkPrintln("init constante : {}, verrou pris : {}", ok ? "oui" : "non", acquired ? "oui" : "non");
	return (ok && acquired && before == 1u) ? 0 : 1;
}
