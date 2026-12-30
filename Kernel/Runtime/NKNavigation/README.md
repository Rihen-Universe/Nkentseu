# NKNavigation

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref (24/12/2026)

**Rôle.** Trouver un chemin, de deux façons, sans bibliothèque standard.

- **Sur un NavMesh** (`NkNavMesh`, `NKNavigation.h`) : `Build()` tire un maillage de triangles praticables d'un sol
  quelconque (une soupe de triangles), par une sonde verticale de NKCollision, en rejetant les trous, les pentes trop
  fortes et l'empreinte des obstacles ; `FindPath()` cherche ensuite un chemin A* d'un point à un autre. Le chemin
  passe par le milieu des arêtes franchies, sans lissage.
- **Sur une grille de cases** (`NkGridPath`, `NkGridPath.h`, à inclure à part) : le plus court chemin en pas vers les
  4 voisins (parcours en largeur), puis lissé en lignes droites (Bresenham), sans jamais couper le coin d'une case
  bloquée.

Les objets possèdent leurs données ; les tableaux passés à `Build()` restent à l'appelant et peuvent être libérés
juste après. Les recherches sont `const` : plusieurs fils peuvent chercher en même temps tant que personne ne modifie
le NavMesh ou la grille.

**À savoir.** Un point hors du NavMesh est ramené au triangle le plus proche : `FindPath()` ne rend jamais
`NK_PathStatus_Start_Out_Of_Mesh` ni `NK_PathStatus_Goal_Out_Of_Mesh` aujourd'hui. Un obstacle ne compte que par son empreinte au sol.

**Dépendances.** `NKCollision` (le test rayon-triangle), `NKMath`, `NKContainers`, `NKLogger`, et par eux `NKCore`,
`NKMemory`, `NKPlatform`. Aucune bibliothèque standard.

**Pour aller plus loin.** Les explications : `Docs/reference/fr/NKNavigation/NkNavMesh.md` et `NkGridPath.md`. Les
exemples compilés, dont la sortie est comparée à un fichier `.attendu` : `Docs/exemples/Runtime/NKNavigation/`
(`navmesh.cpp`, `grille.cpp`). Les tests : `tests/test_grid_path.cpp`.

**Exemple** (compilé avec les drapeaux du module, ses deux sources liées aux bibliothèques et exécuté : code 0 ; la
contre-épreuve qui attend 15 cases au lieu de 16 rend 1) :

```cpp
#include "NKNavigation/NKNavigation.h"
#include "NKNavigation/NkGridPath.h"

using namespace nkentseu;
using namespace nkentseu::nav;

int main() {
	// Une grille de 8 x 5 cases avec un mur en x = 3, de y = 0 à y = 3 : le chemin passe par la ligne y = 4.
	NkGridPath grille;
	grille.Init(8, 5);
	for (int32 y = 0; y <= 3; ++y) {
		grille.SetBlocked(3, y, true);
	}
	NkVector<NkGridCell> cases;
	const bool grilleOk = grille.FindPath(0, 0, 7, 0, cases, false) && cases.Size() == 16u;

	// Un sol plat de 20 x 20 en deux triangles, et un mur qui ne laisse passer qu'au-dessus de z = 6.
	const NkVec3f sol[4] = {{-10.f, 0.f, -10.f}, {10.f, 0.f, -10.f}, {10.f, 0.f, 10.f}, {-10.f, 0.f, 10.f}};
	const uint32 indices[6] = {0, 2, 1, 0, 3, 2};
	NkNavObstacle mur;
	mur.min = {-1.f, 0.f, -10.f};
	mur.max = {1.f, 2.f, 6.f};

	NkNavMeshBuildDesc desc; // zone par défaut : de -10 à 10 en x et en z, une case par unité
	desc.groundVerts = sol;
	desc.groundVertCount = 4;
	desc.groundIndices = indices;
	desc.groundIndexCount = 6;
	desc.obstacles = &mur;
	desc.obstacleCount = 1;
	desc.agentRadius = 0.5f;

	NkNavMesh navmesh;
	NkVector<NkVec3f> points;
	const bool navOk = navmesh.Build(desc) &&
					   navmesh.FindPath({-5.f, 0.f, 0.f}, {5.f, 0.f, 0.f}, points) == NkPathStatus::NK_PathStatus_Success &&
					   points.Size() > 2u;

	return (grilleOk && navOk) ? 0 : 1;
}
```
