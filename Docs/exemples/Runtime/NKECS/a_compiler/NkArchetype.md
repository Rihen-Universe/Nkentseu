<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkArchetype.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKECS/src/NKECS/Storage/NkArchetype.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage (certains noms ont changé
depuis). Les exemples compilés du module sont dans `Docs/exemples/Runtime/NKECS/`.

**Compilés le 26/12/2026** : `Docs/exemples/Runtime/NKECS/ecs_archetype.cpp` (sortie dans `ecs_archetype.attendu`, zéro
avertissement en `-Wall -Wextra`, trois courses identiques, avec contre-épreuves : composant absent de l'archétype,
entité libérée, génération). Corrections de la page d'après le vrai code : l'en-tête s'inclut par
`NKECS/Storage/NkArchetype.h` ; `printf` devient `NkPrintln`, `assert` est remplacé par des tests affichés ; `ForEachRow`
rend `(ligne, NkEntityId)` ; `MigrateFrom` ne retire pas la ligne source (l'appelant fait `RemoveEntity`) ; les
composants d'une ligne neuve sont construits par défaut (à zéro) ; `NkSpan::size` est un membre ; `NkEntityIndex` est
gros, il se crée sur le tas.

## Lignes 840 à 1021 de l'en-tête

```cpp
// =============================================================================
// EXEMPLES D'UTILISATION DE NKARCHETYPE.H
// =============================================================================
//
// Les archétypes sont le fondement du stockage SoA. Ils ne sont généralement
// pas manipulés directement par l'utilisateur, mais par NkWorld et NkArchetypeGraph.
// Ces exemples illustrent leur fonctionnement interne.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Création manuelle d'un archétype et ajout d'entités
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkArchetype.h"
	#include "NkECS/Core/NkTypeRegistry.h"

	// Composants de test.
	struct Position { float x, y, z; };
	struct Velocity { float vx, vy, vz; };
	NK_COMPONENT(Position);
	NK_COMPONENT(Velocity);

	void ExampleManualArchetype() {
		using namespace nkentseu::ecs;

		// Construction d'un masque contenant Position et Velocity.
		NkComponentMask mask;
		mask.Set(NkIdOf<Position>());
		mask.Set(NkIdOf<Velocity>());

		// Création d'un archétype (en pratique géré par NkArchetypeGraph).
		NkArchetype archetype(0, mask);

		// Ajout de quelques entités.
		NkEntityId e1 = {0, 1};
		NkEntityId e2 = {1, 1};
		uint32 row1 = archetype.AddEntity(e1);
		uint32 row2 = archetype.AddEntity(e2);

		// Accès aux composants et modification.
		Position* p1 = archetype.GetComponent<Position>(row1);
		if (p1) {
			p1->x = 10.0f;
			p1->y = 20.0f;
		}

		Velocity* v2 = archetype.GetComponent<Velocity>(row2);
		if (v2) {
			v2->vx = 1.0f;
		}

		// Itération sur toutes les entités de l'archétype.
		archetype.ForEachRow([&](uint32 row, NkEntityId id) {
			Position* p = archetype.GetComponent<Position>(row);
			Velocity* v = archetype.GetComponent<Velocity>(row);
			if (p && v) {
				p->x += v->vx;  // mise à jour basique
			}
		});

		// Suppression d'une entité (swap‑remove).
		NkEntityId swapped = archetype.RemoveEntity(row1);
		// `swapped` est l'entité qui a été déplacée pour combler le trou.
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Migration d'une entité entre archétypes
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkArchetype.h"

	void ExampleMigration() {
		using namespace nkentseu::ecs;

		// Création de deux archétypes : l'un avec Position seul, l'autre avec Position+Velocity.
		NkComponentMask maskPos;
		maskPos.Set(NkIdOf<Position>());

		NkComponentMask maskPosVel;
		maskPosVel.Set(NkIdOf<Position>());
		maskPosVel.Set(NkIdOf<Velocity>());

		NkArchetype archPos(0, maskPos);
		NkArchetype archPosVel(1, maskPosVel);

		// Ajout d'une entité dans le premier archétype.
		NkEntityId e = {0, 1};
		uint32 srcRow = archPos.AddEntity(e);
		Position* p = archPos.GetComponent<Position>(srcRow);
		p->x = 5.0f;

		// Migration vers l'archétype contenant Velocity.
		uint32 dstRow = archPosVel.MigrateFrom(archPos, srcRow, e);

		// Suppression de l'entité de l'archétype source (nécessaire après migration).
		archPos.RemoveEntity(srcRow);

		// Maintenant l'entité a à la fois Position et Velocity.
		Position* p2 = archPosVel.GetComponent<Position>(dstRow);
		Velocity* v2 = archPosVel.GetComponent<Velocity>(dstRow);
		// p2->x vaut 5.0f (conservé), v2 est default-construit.
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Utilisation de NkEntityIndex pour le suivi des entités
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkArchetype.h"

	void ExampleEntityIndex() {
		using namespace nkentseu::ecs;

		NkEntityIndex index;

		// Allocation de deux entités.
		NkEntityId e1 = index.Allocate();
		NkEntityId e2 = index.Allocate();

		assert(index.IsAlive(e1));
		assert(index.IsAlive(e2));

		// Association d'une position.
		index.SetRecord(e1, 0, 10);  // archetypeId=0, row=10
		index.SetRecord(e2, 1, 5);

		// Récupération de l'enregistrement.
		const NkEntityRecord* rec = index.GetRecord(e1);
		if (rec) {
			printf("Entity is in archetype %u at row %u\n", rec->archetypeId, rec->row);
		}

		// Destruction de e1.
		index.Free(e1);
		assert(!index.IsAlive(e1));

		// Réallocation : l'ancien index peut être réutilisé, mais avec une génération incrémentée.
		NkEntityId e3 = index.Allocate();
		// e3.index peut être égal à e1.index, mais e3.gen > e1.gen.
		// Ainsi, e1 reste invalide car sa génération ne correspond plus.

		// Nombre d'entités vivantes.
		uint32 alive = index.AliveCount(); // = 2 (e2 et e3)
	}
*/

// -----------------------------------------------------------------------------
// Exemple 4 : Accès direct aux données pour itération rapide
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkArchetype.h"

	void ExampleDirectDataAccess() {
		using namespace nkentseu::ecs;

		// Supposons un archétype contenant Position.
		NkComponentMask mask;
		mask.Set(NkIdOf<Position>());
		NkArchetype arch(0, mask);

		// Ajout de nombreuses entités...
		for (int i = 0; i < 1000; ++i) {
			arch.AddEntity({static_cast<uint32>(i), 1});
		}

		// Récupération du pointeur vers le tableau brut des Positions.
		Position* positions = arch.ComponentData<Position>();
		uint32 count = arch.Count();

		// Itération ultra-rapide (compatible SIMD).
		for (uint32 i = 0; i < count; ++i) {
			positions[i].x += 1.0f;
		}

		// On peut aussi parcourir en même temps les EntityIds si besoin.
		NkSpan<const NkEntityId> entities = arch.Entities();
		for (uint32 i = 0; i < count; ++i) {
			printf("Entity %u : x=%f\n", entities[i].index, positions[i].x);
		}
	}
*/

// =============================================================================
```
