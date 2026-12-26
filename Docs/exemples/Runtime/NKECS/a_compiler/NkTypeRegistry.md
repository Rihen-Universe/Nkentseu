<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkTypeRegistry.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKECS/src/NKECS/Core/NkTypeRegistry.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage (certains noms ont changé
depuis). Les exemples compilés du module sont dans `Docs/exemples/Runtime/NKECS/`.

**Compilés le 26/12/2026** : `Docs/exemples/Runtime/NKECS/ecs_registre_types.cpp` (sortie dans `ecs_registre_types.attendu`,
zéro avertissement en `-Wall -Wextra`, trois courses identiques, avec contre-épreuves : nom inconnu, masque sans
recouvrement, `Clear`). Corrections de la page d'après le vrai code : l'en-tête s'inclut par `NKECS/Core/NkTypeRegistry.h`
(et non `NkECS/…`) ; `float` devient `float32`, `printf` devient `NkPrintln` (`using nkentseu::NkPrintln;`) ;
`assert` et `std::string` (bibliothèque standard) sont remplacés par des comparaisons affichées ; la macro s'écrit
`NK_COMPONENT(Health)` sans point-virgule ; `NkComponentMask::Count()` existe et rend le nombre de bits actifs ;
`FindByName` retrouve un type par son nom (`kInvalidComponentId` sinon).

## Lignes 748 à 866 de l'en-tête

```cpp
// =============================================================================
// EXEMPLES D'UTILISATION DE NKTYPREGISTRY.H
// =============================================================================
//
// Le registre de types est au cœur du système de composants. Il permet
// d'enregistrer dynamiquement des types et d'obtenir leurs métadonnées.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Enregistrement manuel d'un composant (sans macro)
// -----------------------------------------------------------------------------
/*
	#include "NKECS/Core/NkTypeRegistry.h"

	struct Position {
		float x, y, z;
	};

	struct Velocity {
		float vx, vy, vz;
	};

	void ManualRegistration() {
		using namespace nkentseu::ecs;

		// Accès au singleton.
		NkTypeRegistry& reg = NkTypeRegistry::Global();

		// Enregistrement explicite (appelé une seule fois).
		NkComponentId posId = reg.Register<Position>();
		NkComponentId velId = reg.Register<Velocity>();

		// Attribution d'un nom lisible.
		reg.SetName(posId, "Position");
		reg.SetName(velId, "Velocity");

		// Récupération des métadonnées.
		const ComponentMeta* metaPos = reg.Get(posId);
		if (metaPos) {
			printf("Component '%s' : size=%u, align=%u\n", metaPos->name, metaPos->size, metaPos->align);
		}

		// Utilisation des helpers globaux.
		NkComponentId id1 = NkIdOf<Position>();  // enregistre si nécessaire
		NkComponentId id2 = NkIdOf<Velocity>();

		const ComponentMeta* metaVel = NkMetaOf<Velocity>();
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation de la macro NK_COMPONENT
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Core/NkTypeRegistry.h"

	// Définition du composant.
	struct Health {
		float current;
		float max;
	};
	NK_COMPONENT(Health);  // Enregistrement automatique avec nom "Health"

	struct Armor {
		float value;
	};
	NK_COMPONENT(Armor);

	void MacroUsage() {
		using namespace nkentseu::ecs;

		// Les composants sont déjà enregistrés grâce aux objets statiques.
		NkComponentId healthId = NkIdOf<Health>();   // retourne l'ID sans appel à Register()
		NkComponentId armorId  = NkIdOf<Armor>();

		// Vérification des métadonnées.
		const ComponentMeta* meta = NkMetaOf<Health>();
		assert(meta != nullptr);
		assert(std::string(meta->name) == "Health");
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Manipulation de NkComponentMask
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Core/NkTypeRegistry.h"

	void ExampleComponentMask() {
		using namespace nkentseu::ecs;

		// Supposons que Position et Velocity sont enregistrés.
		NkComponentId posId = NkIdOf<Position>();
		NkComponentId velId = NkIdOf<Velocity>();

		NkComponentMask mask;
		mask.Set(posId);
		mask.Set(velId);

		// Test d'appartenance.
		assert(mask.Has(posId));
		assert(mask.Has(velId));

		// Itération sur les bits actifs.
		mask.ForEach([](NkComponentId cid) {
			const ComponentMeta* meta = NkTypeRegistry::Global().Get(cid);
			printf("Mask contains: %s\n", meta->name);
		});

		// Comparaison de masques.
		NkComponentMask mask2;
		mask2.Set(posId);
		assert(mask.ContainsAll(mask2));  // mask est un sur-ensemble
		assert(mask.HasAny(mask2));       // ils partagent au moins un bit

		// Hachage pour utilisation dans une unordered_map.
		uint64 hash = mask.Hash();
	}
*/

// =============================================================================
```
