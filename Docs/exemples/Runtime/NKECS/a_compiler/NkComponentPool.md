<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkComponentPool.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKECS/src/NKECS/Storage/NkComponentPool.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage (certains noms ont changé
depuis). Les exemples compilés du module sont dans `Docs/exemples/Runtime/NKECS/`.

**Compilés le 26/12/2026** : `Docs/exemples/Runtime/NKECS/ecs_reserve_composants.cpp` (sortie dans
`ecs_reserve_composants.attendu`, zéro avertissement en `-Wall -Wextra`, trois courses identiques, avec contre-épreuves :
retrait de la dernière ligne, étiquette sans adresse, composant ordinaire avec adresse). Corrections de la page d'après le
vrai code : l'en-tête s'inclut par `NKECS/Storage/NkComponentPool.h` ; `printf` devient `NkPrintln`, `assert` est retiré ;
`SwapRemove` rend l'ANCIENNE ligne de la valeur déplacée (ou `kSwapRemoveNoSwap`), pas « l'élément déplacé » ;
`MoveFrom` ne retire pas la case source (l'exemple 2 le fait par `SwapRemove`). **Défaut du code trouvé et corrigé** : `PushCopy(h1)`
(exemple 1) copie une source située DANS la réserve ; si la réserve est pleine (l'exemple n'y arrive pas : capacité 8), `Reserve` déplace les
valeurs, détruit les anciennes et libère le tampon AVANT la lecture de `h1` (lecture de mémoire libérée). `PushCopy` et
`PushMove` retrouvent maintenant leur source après la réallocation (banc `tests/test_pool_copie_interne.cpp`, rouge avant,
vert après). Un composant non trivial doit aussi fournir `swap(a, b)` (appelé sans qualification par le registre).

## Lignes 440 à 595 de l'en-tête

```cpp
// =============================================================================
// EXEMPLES D'UTILISATION DE NKCOMPONENTPOOL.H
// =============================================================================
//
// `NkComponentPool` est une classe interne destinée à être utilisée par
// `NkArchetype` et `NkWorld`. Cependant, comprendre son fonctionnement est
// utile pour étendre le moteur ou déboguer des problèmes de performance.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Création manuelle d'une pool et manipulation d'éléments
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkComponentPool.h"
	#include "NkECS/Core/NkTypeRegistry.h"

	// Définition d'un composant simple.
	struct Health {
		float current;
		float max;
	};
	NK_COMPONENT(Health);

	void ExampleBasicPool() {
		using namespace nkentseu::ecs;

		// Récupération des métadonnées du composant Health.
		const ComponentMeta* meta = NkMetaOf<Health>();

		// Création d'une pool vide.
		NkComponentPool pool(meta);

		// Ajout d'éléments par défaut.
		uint32 idx1 = pool.PushDefault();
		uint32 idx2 = pool.PushDefault();
		uint32 idx3 = pool.PushDefault();

		// Accès aux éléments via AtTyped<T>().
		Health* h1 = pool.AtTyped<Health>(idx1);
		if (h1) {
			h1->current = 100.0f;
			h1->max     = 100.0f;
		}

		// Ajout d'une copie d'un élément existant.
		uint32 idx4 = pool.PushCopy(h1);

		// Suppression par swap‑remove.
		uint32 swappedIdx = pool.SwapRemove(idx1);
		// Après cela, l'élément qui était à `swappedIdx` a été déplacé à la place
		// de l'élément supprimé. La taille de la pool est maintenant 3.

		printf("Pool size: %u, capacity: %u\n", pool.Size(), pool.Capacity());
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Déplacement d'éléments entre deux pools (simulation de migration)
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkComponentPool.h"

	void ExampleMoveBetweenPools() {
		using namespace nkentseu::ecs;

		const ComponentMeta* meta = NkMetaOf<Health>();

		// Pool source avec quelques éléments.
		NkComponentPool srcPool(meta);
		uint32 srcIdx = srcPool.PushDefault();
		Health* h = srcPool.AtTyped<Health>(srcIdx);
		h->current = 50.0f;
		h->max     = 100.0f;

		// Pool destination vide.
		NkComponentPool dstPool(meta);

		// Déplacement de l'élément de srcPool vers dstPool.
		dstPool.MoveFrom(srcPool, srcIdx);
		// Après MoveFrom, l'élément est présent dans dstPool.
		// Il faut ensuite supprimer manuellement l'élément de srcPool.
		srcPool.SwapRemove(srcIdx);

		// Vérification.
		Health* moved = dstPool.AtTyped<Health>(0);
		printf("Moved health: current=%.1f, max=%.1f\n", moved->current, moved->max);
		// srcPool est maintenant vide.
		printf("Src pool size: %u, Dst pool size: %u\n", srcPool.Size(), dstPool.Size());
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Itération rapide sur le tableau brut (Data<T>)
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkComponentPool.h"

	void ExampleFastIteration() {
		using namespace nkentseu::ecs;

		const ComponentMeta* meta = NkMetaOf<Health>();
		NkComponentPool pool(meta);

		// Ajout de nombreux éléments.
		for (int i = 0; i < 1000; ++i) {
			uint32 idx = pool.PushDefault();
			Health* h = pool.AtTyped<Health>(idx);
			h->current = static_cast<float>(i);
			h->max     = 100.0f;
		}

		// Récupération du pointeur brut et itération directe (sans appels de fonction).
		Health* data = pool.Data<Health>();
		uint32 count = pool.Size();

		// Boucle très efficace (le compilateur peut vectoriser).
		for (uint32 i = 0; i < count; ++i) {
			data[i].current += 10.0f;
		}

		printf("Updated %u health components\n", count);
	}
*/

// -----------------------------------------------------------------------------
// Exemple 4 : Gestion de composants de taille nulle (Tags)
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Storage/NkComponentPool.h"

	// Définition d'un tag (struct vide).
	struct IsPlayer {};
	NK_COMPONENT(IsPlayer);

	void ExampleTagPool() {
		using namespace nkentseu::ecs;

		const ComponentMeta* meta = NkMetaOf<IsPlayer>();
		NkComponentPool pool(meta);

		// Ajout de "tags" : ils n'occupent aucune mémoire.
		uint32 idx1 = pool.PushDefault();
		uint32 idx2 = pool.PushDefault();

		// La taille logique augmente, mais la capacité reste à 0 (car isZeroSize).
		printf("Size: %u, Capacity: %u\n", pool.Size(), pool.Capacity());

		// At() retourne nullptr pour les tags.
		void* ptr = pool.At(idx1);
		assert(ptr == nullptr);

		// Suppression par swap‑remove (ne manipule aucune mémoire).
		pool.SwapRemove(idx1);
		printf("After remove: Size: %u\n", pool.Size());
	}
*/

// =============================================================================
```
