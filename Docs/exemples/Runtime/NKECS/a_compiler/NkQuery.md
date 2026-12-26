<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkQuery.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKECS/src/NKECS/Query/NkQuery.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage (certains noms ont changé
depuis). Les exemples compilés du module sont dans `Docs/exemples/Runtime/NKECS/`.

**Compilés le 26/12/2026** : `Docs/exemples/Runtime/NKECS/ecs_requetes.cpp` (sortie dans `ecs_requetes.attendu`, zéro
avertissement en `-Wall -Wextra`, trois courses identiques, avec contre-épreuves : `Without` qui exclut tout, `First`
d'une requête vide, `Any` avant et après création). Corrections de la page d'après le vrai code : `NkWorld::CreateEntity` et
`AddComponent` n'existent pas (on crée par `Create().With<T>(...).Build()`, on ajoute après coup par `Add<T>(entité, valeur)`) ;
l'en-tête s'inclut par `NKECS/NKECS.h` ; `printf` devient `NkPrintln` ; l'exemple SIMD (`xmmintrin.h`) est remplacé par un
traitement simple des tableaux contigus, `ForEachBatch` appelant `fn(nombre, entités, composants...)` UNE FOIS PAR
ARCHÉTYPE non vide ; `NkWorld` est gros, il se crée sur le tas.

## Lignes 245 à 420 de l'en-tête

```cpp
// =============================================================================
// EXEMPLES D'UTILISATION DE NKQUERY.H
// =============================================================================
//
// Les requêtes sont le moyen principal d'interagir avec les entités dans l'ECS.
// Elles sont généralement créées via `world.Query<T...>()`.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Requête simple avec deux composants
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECS.h"

	struct Position { float x, y, z; };
	struct Velocity { float vx, vy, vz; };
	NK_COMPONENT(Position);
	NK_COMPONENT(Velocity);

	void ExampleSimpleQuery() {
		nkentseu::NkWorld world;

		// Création de quelques entités.
		for (int i = 0; i < 100; ++i) {
			nkentseu::NkEntityId e = world.CreateEntity();
			world.AddComponent<Position>(e, { (float)i, 0.0f, 0.0f });
			if (i % 2 == 0) {
				world.AddComponent<Velocity>(e, { 1.0f, 0.0f, 0.0f });
			}
		}

		// Requête sur les entités ayant Position ET Velocity.
		world.Query<Position, Velocity>().ForEach(
			[](nkentseu::NkEntityId id, Position& pos, Velocity& vel) {
				// Mise à jour de la position en fonction de la vélocité.
				pos.x += vel.vx;
				pos.y += vel.vy;
				pos.z += vel.vz;
			});

		// Nombre d'entités traitées.
		uint32 count = world.Query<Position, Velocity>().Count();
		printf("Updated %u entities\n", count);
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation de With() et Without()
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECS.h"

	struct Health { float value; };
	struct Armor  { float value; };
	struct Dead   {}; // tag
	NK_COMPONENT(Health);
	NK_COMPONENT(Armor);
	NK_COMPONENT(Dead);

	void ExampleWithWithout() {
		nkentseu::NkWorld world;

		// Création d'entités avec différentes combinaisons...
		auto e1 = world.CreateEntity();
		world.AddComponent<Health>(e1, {100});
		world.AddComponent<Armor>(e1,  {50});

		auto e2 = world.CreateEntity();
		world.AddComponent<Health>(e2, {20});
		world.AddComponent<Dead>(e2);

		auto e3 = world.CreateEntity();
		world.AddComponent<Health>(e3, {80});
		world.AddComponent<Armor>(e3,  {30});
		world.AddComponent<Dead>(e3);

		// Requête : toutes les entités avec Health, mais SANS Dead,
		// et on ajoute Armor comme requis supplémentaire via With.
		world.Query<Health>()
			.With<Armor>()
			.Without<Dead>()
			.ForEach([](nkentseu::NkEntityId id, Health& health) {
				// Seule l'entité e1 sera traitée (Health + Armor, pas Dead).
				printf("Entity %u has %f health\n", id.index, health.value);
			});

		// On peut aussi enchaîner plusieurs With/Without.
		world.Query<Health>()
			.Without<Dead>()
			.Without<Armor>()
			.ForEach([](nkentseu::NkEntityId id, Health& health) {
				// Aucune entité ne correspond (e2 a Dead, e1 a Armor).
			});
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Accès en lecture seule (const)
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECS.h"

	struct Transform { float x, y, z; };
	NK_COMPONENT(Transform);

	void ExampleConstAccess() {
		nkentseu::NkWorld world;
		// ... remplissage ...

		// Requête avec des composants const : garantit qu'on ne modifie pas.
		world.Query<const Transform>().ForEach(
			[](nkentseu::NkEntityId id, const Transform& t) {
				// Lecture seule autorisée.
				printf("Entity %u at (%f, %f, %f)\n", id.index, t.x, t.y, t.z);
				// t.x = 10.0f; // Erreur de compilation.
			});
	}
*/

// -----------------------------------------------------------------------------
// Exemple 4 : ForEachBatch pour traitement vectorisé
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECS.h"
	#include <xmmintrin.h> // SSE intrinsics (exemple)

	struct Position { float x, y, z, w; }; // aligné pour SIMD
	NK_COMPONENT(Position);

	void ExampleBatchSIMD() {
		nkentseu::NkWorld world;
		// ... peuplement ...

		world.Query<Position>().ForEachBatch(
			[](uint32 count, const nkentseu::NkEntityId* ids, Position* pos) {
				// Traitement par blocs de 4 (SSE).
				uint32 i = 0;
				for (; i + 3 < count; i += 4) {
					__m128 x = _mm_loadu_ps(&pos[i].x);
					__m128 y = _mm_loadu_ps(&pos[i+1].x);
					__m128 z = _mm_loadu_ps(&pos[i+2].x);
					__m128 w = _mm_loadu_ps(&pos[i+3].x);
					// ... opérations SIMD ...
				}
				// Traitement du reste.
				for (; i < count; ++i) {
					pos[i].x += 1.0f;
				}
			});
	}
*/

// -----------------------------------------------------------------------------
// Exemple 5 : Utilisation de First() et Any()
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECS.h"

	struct Player {};
	NK_COMPONENT(Player);

	void ExampleFirstAny() {
		nkentseu::NkWorld world;
		// ... création d'entités ...

		// Vérifie s'il existe au moins un joueur.
		if (world.Query<Player>().Any()) {
			// Récupère l'identifiant du premier joueur trouvé.
			nkentseu::NkEntityId playerId = world.Query<Player>().First();
			if (playerId.IsValid()) {
				// Faire quelque chose avec le joueur.
				printf("Found player entity: %u\n", playerId.index);
			}
		}
	}
*/

// =============================================================================
```
