<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NKECS.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKECS/src/NKECS/NKECS.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage (certains noms ont changé
depuis). Les exemples compilés du module sont dans `Docs/exemples/Runtime/NKECS/`.

## Lignes 191 à 260 de l'en-tête

```cpp
// =============================================================================
// EXEMPLES D'UTILISATION DE NKECS.H
// =============================================================================
//
// Ce fichier est le point d'entrée unique de la bibliothèque. Il suffit de
// l'inclure pour avoir accès à l'intégralité de l'ECS.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Création d'un monde et d'une entité simple
// -----------------------------------------------------------------------------
/*
	#include "NKECS/NKECS.h"

	int main() {
		// Création d'un monde ECS.
		nkentseu::NkWorld world;

		// Création d'une entité avec un composant Transform.
		nkentseu::NkEntityId entity = world.CreateEntity();
		world.AddComponent<nkentseu::NkTransform>(entity, {.position = {0,0,0}});

		// Ajout d'un tag.
		world.AddComponent<nkentseu::NkTag>(entity, {"Player"});

		// Exécution des systèmes.
		nkentseu::NkScheduler scheduler;
		scheduler.AddSystem([](nkentseu::NkWorld& w) {
			// Itération sur toutes les entités ayant Transform et Tag.
			w.ForEach<nkentseu::NkTransform, nkentseu::NkTag>(
				[](nkentseu::NkEntityId id, nkentseu::NkTransform& t, nkentseu::NkTag& tag) {
					// Logique de mise à jour...
				});
		});
		scheduler.Run(world);

		return 0;
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation des alias et de la fonction NkIdOf
// -----------------------------------------------------------------------------
/*
	#include "NKECS/NKECS.h"

	struct Health { float value; };
	struct Mana   { float value; };

	// Enregistrement manuel des composants (si on n'utilise pas NK_COMPONENT).
	namespace nkentseu::ecs {
		template<> NkComponentId NkIdOf<Health>() { return NkTypeRegistry::Global().IdOf<Health>(); }
		template<> NkComponentId NkIdOf<Mana>()   { return NkTypeRegistry::Global().IdOf<Mana>(); }
	}

	void ExampleAliases() {
		using namespace nkentseu; // grâce aux alias dans nkentseu::

		NkWorld world;
		NkEntityId e = world.CreateEntity();

		// Ajout de composants avec les types aliasés.
		world.AddComponent<Health>(e, {100.0f});
		world.AddComponent<Mana>(e,   {50.0f});

		// Récupération d'un ID de composant.
		NkComponentId healthId = NkIdOf<Health>();
		NkComponentId manaId   = NkIdOf<Mana>();
	}
*/

// =============================================================================
```
