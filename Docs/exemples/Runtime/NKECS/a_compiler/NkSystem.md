<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkSystem.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKECS/src/NKECS/System/NkSystem.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage (certains noms ont changé
depuis). Les exemples compilés du module sont dans `Docs/exemples/Runtime/NKECS/`.

**Compilés le 26/12/2026** : `Docs/exemples/Runtime/NKECS/ecs_systemes_ordre.cpp` (sortie dans `ecs_systemes_ordre.attendu`,
zéro avertissement dans l'exemple, trois courses identiques, avec contre-épreuves). Corrections de la page d'après le vrai
code : le groupe s'écrit `NkSystemGroup::NK_SystemGroup_Update` (et non `Update`) ; `NkScheduler::AddLambda` est une
méthode de l'ordonnanceur (le `scheduler` de l'exemple 3 n'était pas déclaré) ; `NkWorld` et `NkScheduler` se créent sur le
tas, l'ordonnanceur se prépare par `Init(monde)` et se ferme par `Shutdown(monde)` ; `Excludes<T>` n'est qu'une donnée
de la description : il ne filtre aucune requête, c'est `Without<T>` qui exclut (le programme le prouve : 1 entité vue avec
`Without`, 2 sans). **Défaut du code trouvé et CORRIGÉ le 26/12/2026** : l'exemple 2 (`After<InputSystem>`) ne marchait que si `InputSystem` était enregistré AVANT `MovementSystem` ; dans l'ordre inverse, l'ordre explicite et la règle des conflits d'accès (« le premier enregistré passe d'abord ») se contredisaient et l'ordonnanceur abandonnait le groupe SANS RIEN DIRE. Maintenant l'ordre explicite `After` l'emporte, quel que soit l'ordre d'enregistrement (le programme le montre), et un vrai cycle (A après B et B après A) écrit une erreur dans le journal et n'exécute pas les systèmes concernés (banc `tests/test_ordonnanceur_after.cpp`, cas 1 et 3 rouges avant, verts après).

## Lignes 367 à 511 de l'en-tête

```cpp
// =============================================================================
// EXEMPLES D'UTILISATION DE NKSYSTEM.H
// =============================================================================
//
// Les systèmes encapsulent la logique de votre jeu. Voici comment les définir
// et les utiliser avec le scheduler (présenté dans NkScheduler.h).
//
// -----------------------------------------------------------------------------
// Exemple 1 : Définition d'un système simple
// -----------------------------------------------------------------------------
/*
	#include "NkECS/System/NkSystem.h"
	#include "NkECS/World/NkWorld.h"

	// Composants utilisés.
	struct Transform { float x, y, z; };
	struct Velocity  { float vx, vy, vz; };
	NK_COMPONENT(Transform);
	NK_COMPONENT(Velocity);

	// Système de déplacement.
	class MovementSystem : public nkentseu::ecs::NkSystem {
	public:
		nkentseu::ecs::NkSystemDesc Describe() const override {
			return nkentseu::ecs::NkSystemDesc{}
				.Writes<Transform>()          // Écriture de Transform (t.x += ...) (et lecture implicite)
				.Reads<Velocity>()            // Lecture seule de Velocity
				.InGroup(nkentseu::ecs::NkSystemGroup::Update)
				.Named("MovementSystem");
			// (25/11/2026) Avant : Reads<Transform>() et Writes<Velocity>(), l'inverse de ce que fait
			// Execute. Un système qui lit Transform aurait tourné EN PARALLÈLE de celui-ci (aucun
			// conflit déclaré). Banc : Engine/Noge/tests/test_cycle_de_vie.cpp, c15.
		}

		void Execute(nkentseu::ecs::NkWorld& world, float32 dt) override {
			// Itération sur toutes les entités avec Transform et Velocity.
			world.Query<Transform, Velocity>().ForEach(
				[dt](nkentseu::ecs::NkEntityId, Transform& t, const Velocity& v) {
					t.x += v.vx * dt;
					t.y += v.vy * dt;
					t.z += v.vz * dt;
				});
		}
	};
	NK_SYSTEM(MovementSystem); // Optionnel
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Système avec dépendance explicite (After)
// -----------------------------------------------------------------------------
/*
	#include "NkECS/System/NkSystem.h"

	// Système de gestion des entrées (doit s'exécuter avant le mouvement).
	class InputSystem : public nkentseu::ecs::NkSystem {
	public:
		nkentseu::ecs::NkSystemDesc Describe() const override {
			return nkentseu::ecs::NkSystemDesc{}
				.Writes<Velocity>()            // Modifie la vélocité selon l'input
				.InGroup(nkentseu::ecs::NkSystemGroup::NK_SystemGroup_Pre_Update)
				.Named("InputSystem");
		}

		void Execute(nkentseu::ecs::NkWorld& world, float32 dt) override {
			// Lit les entrées clavier/souris et met à jour Velocity...
		}
	};

	// MovementSystem déclare qu'il doit s'exécuter après InputSystem.
	class MovementSystem : public nkentseu::ecs::NkSystem {
	public:
		nkentseu::ecs::NkSystemDesc Describe() const override {
			return nkentseu::ecs::NkSystemDesc{}
				.Writes<Transform>()           // (25/11/2026) comme l'exemple 1 : il écrit Transform
				.Reads<Velocity>()             // et lit Velocity (c'était inversé)
				.After<InputSystem>()          // Garantit l'ordre InputSystem → MovementSystem
				.InGroup(nkentseu::ecs::NkSystemGroup::Update)
				.Named("MovementSystem");
		}

		void Execute(nkentseu::ecs::NkWorld& world, float32 dt) override {
			// ...
		}
	};
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Utilisation de NkLambdaSystem pour prototyper
// -----------------------------------------------------------------------------
/*
	#include "NkECS/System/NkSystem.h"
	#include "NkECS/World/NkWorld.h"

	void ExampleLambdaSystem() {
		nkentseu::ecs::NkWorld world;

		// Création d'un système à la volée avec une lambda.
		auto desc = nkentseu::ecs::NkSystemDesc{}
			.Writes<Transform>()
			.InGroup(nkentseu::ecs::NkSystemGroup::Update)
			.Named("LambdaGravity");

		// (ecs-std) sans std::make_unique : l'ordonnanceur crée et possède le système (AddLambda).
		scheduler.AddLambda(
			desc,
			[](nkentseu::ecs::NkWorld& w, float32 dt) {
				w.Query<Transform>().ForEach([dt](nkentseu::ecs::NkEntityId, Transform& t) {
					t.y -= 9.81f * dt; // gravité simple
				});
			});

		// Ajout au scheduler (cf. NkScheduler.h)...
	}
*/

// -----------------------------------------------------------------------------
// Exemple 4 : Système avec exclusion (Without implicite)
// -----------------------------------------------------------------------------
/*
	#include "NkECS/System/NkSystem.h"

	struct Dead {}; // tag
	NK_COMPONENT(Dead);

	class HealthSystem : public nkentseu::ecs::NkSystem {
	public:
		nkentseu::ecs::NkSystemDesc Describe() const override {
			return nkentseu::ecs::NkSystemDesc{}
				.Writes<Health>()
				.Excludes<Dead>()              // Les entités mortes sont ignorées
				.Named("HealthSystem");
		}

		void Execute(nkentseu::ecs::NkWorld& world, float32 dt) override {
			world.Query<Health>()
				.Without<Dead>()               // Double sécurité
				.ForEach([](nkentseu::ecs::NkEntityId id, Health& h) {
					if (h.value <= 0) {
						// Marquer comme mort...
					}
				});
		}
	};
*/

// =============================================================================
```
