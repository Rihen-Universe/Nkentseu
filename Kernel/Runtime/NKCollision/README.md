# NKCollision

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## En bref (24/12/2026)

**Rôle.** La détection de collision 2D et 3D de Nkentseu, sans bibliothèque standard : les formes (`NkShape` :
boîtes, cercles, sphères, capsules, cylindres, cônes, polygones et convexes, triangles, maillages, champs de hauteur,
plans), les tests de contact directs (`NkColTests.h`), le SAT pour les boîtes orientées (`NkColSAT.h`), GJK et EPA
pour tous les convexes (`NkColGJK.h`), les formes concaves (`NkColConcave.h`), les lancers de rayons et de formes
(`NkColCast.h`, `NkColRay2D.h`), le découpage des contacts en manifolds stables (`NkColClip.h`), la phase large
persistante (`NkDbvh`) et le monde de collision (`NkWorld` : corps, filtres, paires, événements d'entrée, de séjour
et de sortie, requêtes). La physique (`NKPhysics`) se pose au-dessus et résout les contacts trouvés ici.

**Dépendances.** `NKPlatform`, `NKCore`, `NKMemory`, `NKMath`, `NKContainers`, `NKLogger` (déclarées dans
`NKCollision.jenga` par `nkentseudependson`). Construction par Jenga depuis la racine. Utilisé par `NKPhysics`,
`NKNavigation`, `NKVFX`, `NKVFXCore` et quelques applications (`NkDrapeCuit`, `NkNavCoreDemo`...).

**Noms.** Les noms du code sont en anglais, la documentation en français (blocs `/** @brief @param @return */`
au-dessus de chaque symbole public). La table du renommage de ce module est
`Tools/EnglishNaming/tables/rename_NKCollision.tsv` (rejouable avec `nk_rename.py apply --table`) ; les valeurs de
`NkShapeType` s'écrivent `NK_ShapeType_Box_2D`, `NK_ShapeType_Sphere`...

**Exemple** (`Docs/exemples/Runtime/NKCollision/premiers_pas.cpp` : compilé avec les drapeaux du module, lié,
exécuté ; sa sortie est comparée à `premiers_pas.attendu`) :

```cpp
#include "NKCollision/NKCollision.h"
#include "NKContainers/String/NkPrint.h"

int main() {
    using namespace nkentseu;
    using namespace nkentseu::collision;

    // Deux sphères de rayon 1, centres à 1,5 : elles se chevauchent de 0,5.
    NkWorld world;
    const uint32 a = world.AddBody(NkShape::Sphere({0.f, 0.f, 0.f}, 1.f));
    const uint32 b = world.AddBody(NkShape::Sphere({1.5f, 0.f, 0.f}, 1.f));

    world.Step(); // une paire (a, b), normale de a vers b, profondeur 0,50 ; une entrée
    world.Step(); // la même paire : un séjour
    world.SetShape(b, NkShape::Sphere({5.f, 0.f, 0.f}, 1.f));
    world.Step(); // b s'est éloignée : une sortie

    NkRay3D rayon;
    rayon.origin = {-5.f, 0.f, 0.f};
    rayon.dir = {1.f, 0.f, 0.f};
    NkRayHit3D touche;
    if (world.Raycast3D(rayon, touche)) // touche le corps a à la distance 4
        NkPrintln("corps {} (a = {}), distance {:.2f}", touche.bodyId, a, touche.t);
    return 0;
}
```

**Où lire la suite.** Le guide de chaque classe : `Docs/reference/fr/NKCollision/` (`NkWorld.md`, `NkDbvh.md`,
`NkShape.md`, `NkRayHit3D.md`). L'état et les étapes du module : [ROADMAP](ROADMAP.md). Les bancs :
`tests/test_collision.cpp`.

**Pièges.** Une forme copiée dans le monde garde les POINTEURS de ses tableaux (sommets, indices, hauteurs) : ils
restent à l'appelant et doivent vivre aussi longtemps que le corps. Changer une forme par `GetBody` laisse la phase
large en retard : passer par `SetShape`. Les paires mixtes 2D/3D ne sont jamais testées. Aucune méthode n'est
protégée contre l'accès de plusieurs fils d'exécution.
