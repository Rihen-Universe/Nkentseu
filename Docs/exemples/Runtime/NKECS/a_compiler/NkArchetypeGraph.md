<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkArchetypeGraph.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKECS/src/NKECS/Storage/NkArchetypeGraph.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage (certains noms ont changé
depuis). Les exemples compilés du module sont dans `Docs/exemples/Runtime/NKECS/`.

**Compilés le 26/12/2026** : `Docs/exemples/Runtime/NKECS/ecs_graphe_archetypes.cpp` (sortie dans
`ecs_graphe_archetypes.attendu`, zéro avertissement en `-Wall -Wextra`, trois courses identiques, avec contre-épreuves :
transition en cache sans création, archétype vide ignoré). Corrections de la page d'après le vrai code : l'en-tête
s'inclut par `NKECS/Storage/NkArchetypeGraph.h` ; `printf` devient `NkPrintln`, `assert` est remplacé par des tests
affichés ; **`ForEachMatching` ne liste JAMAIS un archétype vide** : l'exemple 3 de la page, où les deux archétypes sont
vides, ne listait rien (le programme y met une entité chacun) ; le graphe et `NkEntityIndex` sont gros, ils se
créent sur le tas.

## Lignes 458 à 630 de l'en-tête

```cpp
// =============================================================================
// EXEMPLES D'UTILISATION DE NKARCHETYPEGRAPH.H
// =============================================================================
//
// Le graphe d'archétypes est un composant interne de NkWorld. Il n'est
// généralement pas manipulé directement, mais ces exemples illustrent son
// fonctionnement pour les curieux ou pour l'extension du moteur.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Création manuelle d'un graphe et obtention d'archétypes
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkArchetypeGraph.h"
	#include "NkECS/Core/NkTypeRegistry.h"

	// Composants de test.
	struct Position { float x, y, z; };
	struct Velocity { float vx, vy, vz; };
	NK_COMPONENT(Position);
	NK_COMPONENT(Velocity);

	void ExampleBasicGraph() {
		using namespace nkentseu::ecs;

		// Création du graphe (l'archétype vide est automatiquement créé).
		NkArchetypeGraph graph;

		// Récupération de l'archétype vide.
		NkArchetypeId emptyId = graph.EmptyId();
		const NkArchetype* emptyArch = graph.Get(emptyId);
		printf("Empty archetype has %u entities\n", emptyArch->Count());

		// Construction d'un masque avec Position.
		NkComponentMask maskPos;
		maskPos.Set(NkIdOf<Position>());

		// Obtention de l'archétype correspondant (créé si nécessaire).
		NkArchetypeId posId = graph.GetOrCreate(maskPos);
		NkArchetype* posArch = graph.Get(posId);

		// Ajout d'une entité dans cet archétype.
		NkEntityId e = {0, 1};
		posArch->AddEntity(e);

		// Affichage du nombre total d'archétypes créés.
		printf("Graph contains %u archetypes\n", graph.Count());
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation des transitions avec cache
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkArchetypeGraph.h"

	void ExampleTransitions() {
		using namespace nkentseu::ecs;

		NkArchetypeGraph graph;

		// Création de l'archétype de base : Position seule.
		NkComponentMask maskPos;
		maskPos.Set(NkIdOf<Position>());
		NkArchetypeId posId = graph.GetOrCreate(maskPos);

		// Transition : ajout de Velocity.
		NkComponentId velId = NkIdOf<Velocity>();
		NkArchetypeId posVelId = graph.AddComponent(posId, velId);

		// La même transition appelée une seconde fois retourne immédiatement
		// le résultat depuis le cache (aucune création).
		NkArchetypeId cachedId = graph.AddComponent(posId, velId);
		assert(cachedId == posVelId);

		// Transition inverse : retrait de Velocity.
		NkArchetypeId backToPosId = graph.RemoveComponent(posVelId, velId);
		assert(backToPosId == posId);  // On retombe sur l'archétype original.

		// Vérification des signatures.
		const NkArchetype* archPosVel = graph.Get(posVelId);
		assert(archPosVel->Mask().Has(velId));
		assert(archPosVel->Mask().Has(NkIdOf<Position>()));
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Itération sur les archétypes correspondant à une requête
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkArchetypeGraph.h"

	void ExampleForEachMatching() {
		using namespace nkentseu::ecs;

		NkArchetypeGraph graph;

		// Création de plusieurs archétypes.
		NkComponentMask maskPos;
		maskPos.Set(NkIdOf<Position>());
		NkArchetypeId posId = graph.GetOrCreate(maskPos);

		NkComponentMask maskPosVel;
		maskPosVel.Set(NkIdOf<Position>());
		maskPosVel.Set(NkIdOf<Velocity>());
		NkArchetypeId posVelId = graph.GetOrCreate(maskPosVel);

		// Requête : tous les archétypes ayant Position, mais sans Velocity.
		NkComponentMask required;
		required.Set(NkIdOf<Position>());

		NkComponentMask excluded;
		excluded.Set(NkIdOf<Velocity>());

		// Parcours des archétypes correspondants.
		graph.ForEachMatching(required, excluded, [](NkArchetype* arch) {
			printf("Found archetype %u with %u entities\n", arch->Id(), arch->Count());
			// Ici, seul l'archétype posId sera listé (posVelId est exclu).
		});

		// Requête avec excluded vide : tous les archétypes ayant Position.
		NkComponentMask noExcluded;
		graph.ForEachMatching(required, noExcluded, [](NkArchetype* arch) {
			printf("Archetype %u matches (has Position)\n", arch->Id());
			// posId et posVelId seront listés.
		});
	}
*/

// -----------------------------------------------------------------------------
// Exemple 4 : Simulation de l'ajout/retrait de composant d'une entité
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkArchetypeGraph.h"
	#include "NkECS/Storage/NkArchetype.h"

	void SimulateEntityComponentChange() {
		using namespace nkentseu::ecs;

		// Initialisation : graphe et index d'entités (pour la position).
		NkArchetypeGraph graph;
		NkEntityIndex entityIndex;

		// Création d'une entité.
		NkEntityId entity = entityIndex.Allocate();

		// Ajout d'un composant Position.
		NkComponentId posId = NkIdOf<Position>();
		NkArchetypeId srcId = graph.EmptyId();  // l'entité est actuellement "vide"
		NkArchetypeId dstId = graph.AddComponent(srcId, posId);

		// Mise à jour de l'index.
		NkArchetype* dstArch = graph.Get(dstId);
		uint32 row = dstArch->AddEntity(entity);
		entityIndex.SetRecord(entity, dstId, row);

		// Plus tard, on ajoute Velocity.
		NkComponentId velId = NkIdOf<Velocity>();
		NkArchetypeId srcId2 = entityIndex.GetRecord(entity)->archetypeId;
		uint32 srcRow = entityIndex.GetRecord(entity)->row;
		NkArchetypeId dstId2 = graph.AddComponent(srcId2, velId);

		// Migration de l'entité.
		NkArchetype* srcArch = graph.Get(srcId2);
		NkArchetype* newArch = graph.Get(dstId2);
		uint32 newRow = newArch->MigrateFrom(*srcArch, srcRow, entity);
		srcArch->RemoveEntity(srcRow);
		entityIndex.SetRecord(entity, dstId2, newRow);

		// L'entité possède maintenant Position et Velocity.
		assert(newArch->Has(posId) && newArch->Has(velId));
	}
*/

// =============================================================================
```
