<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkECSDefines.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKECS/src/NKECS/NkECSDefines.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage (certains noms ont changé
depuis). Les exemples compilés du module sont dans `Docs/exemples/Runtime/NKECS/`.

**Compilés le 26/12/2026** : `Docs/exemples/Runtime/NKECS/ecs_definitions.cpp` (sortie dans `ecs_definitions.attendu`,
zéro avertissement en `-Wall -Wextra`, trois courses identiques, avec contre-épreuves : `Invalid()`, génération réservée,
vue vide). Corrections de la page d'après le vrai code : l'en-tête s'inclut par `NKECS/NkECSDefines.h` (et non
`NkECS/…`) ; `assert` vient de la bibliothèque standard, que le module ne prend pas (le programme n'en emploie aucun en-tête) ;
`NkSpan::size` est un membre, pas une fonction ; `NKECS_ASSERT` échoué n'arrête rien : il écrit une erreur dans le
journal (`AssertFail`) et le programme continue.

## Lignes 327 à 418 de l'en-tête

```cpp
// =============================================================================
// EXEMPLES D'UTILISATION DE NKECSDEFINES.H
// =============================================================================
//
// Ce fichier définit les briques de base de l'ECS. Il n'est généralement pas
// inclus directement (il l'est via NKECS.h), mais il est utile de comprendre
// comment manipuler ses types.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Manipulation de NkEntityId
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECSDefines.h"

	void ExampleEntityId() {
		using namespace nkentseu::ecs;

		// Création d'un identifiant valide (index 42, génération 1).
		NkEntityId id1{42, 1};

		// Test de validité.
		if (id1.IsValid()) {
			// Empaquetage dans un uint64 (pratique pour le réseau/sérialisation).
			uint64 packed = id1.Pack();

			// Reconstruction depuis la valeur empaquetée.
			NkEntityId id2 = NkEntityId::Unpack(packed);

			// Comparaison.
			assert(id1 == id2);
		}

		// Identifiant invalide.
		NkEntityId invalid = NkEntityId::Invalid();
		assert(!invalid.IsValid());
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation de NkSpan
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECSDefines.h"

	void ExampleSpan() {
		using namespace nkentseu::ecs;

		int arr[] = {1, 2, 3, 4, 5};

		// Construction d'un span sur un tableau C.
		NkSpan<int> span(arr);

		// Parcours avec une boucle for-range.
		for (int& value : span) {
			value *= 2;
		}

		// Accès par index.
		span[0] = 10;

		// Test de vacuité.
		assert(!span.empty());
		assert(span.size == 5);
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Assertions et macros
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECSDefines.h"

	void ExampleAssertions() {
		using namespace nkentseu::ecs;

		int* ptr = nullptr;

		// L'assertion échouera et loguera l'erreur via NkLogger.
		NKECS_ASSERT(ptr != nullptr);

		// Utilisation de NKECS_UNREACHABLE() après un switch exhaustif.
		enum Color { Red, Green, Blue };
		Color c = Red;
		switch (c) {
			case Red:   break;
			case Green: break;
			case Blue:  break;
			default:    NKECS_UNREACHABLE(); // Ne devrait jamais arriver
		}
	}
*/

// =============================================================================
```
