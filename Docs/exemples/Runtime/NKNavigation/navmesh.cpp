// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKNavigation) : générer un NavMesh sur un sol plat avec un mur, puis chercher
// un chemin qui le contourne (NkNavMesh, A*).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à navmesh.attendu.

#include "NKNavigation/NKNavigation.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::nav;

// Le nom d'un statut, pour l'affichage.
static const char *NomDuStatut(NkPathStatus statut) {
	switch (statut) {
		case NkPathStatus::NK_PathStatus_Success:
			return "Success";
		case NkPathStatus::NK_PathStatus_Empty_Mesh:
			return "EmptyMesh";
		case NkPathStatus::NK_PathStatus_Start_Out_Of_Mesh:
			return "StartOutOfMesh";
		case NkPathStatus::NK_PathStatus_Goal_Out_Of_Mesh:
			return "GoalOutOfMesh";
		case NkPathStatus::NK_PathStatus_Unreachable:
			return "Unreachable";
	}
	return "?";
}

int main() {
	// [extrait:sol]
	// Le sol : un carré plat de 20 x 20 à la hauteur 0, en deux triangles.
	const NkVec3f sommets[4] = {{-10.f, 0.f, -10.f}, {10.f, 0.f, -10.f}, {10.f, 0.f, 10.f}, {-10.f, 0.f, 10.f}};
	const uint32 indices[6] = {0, 2, 1, 0, 3, 2};

	// Un mur de x = -1 à x = 1, de z = -10 à z = 6 : on ne passe qu'au-dessus de z = 6.
	NkNavObstacle mur;
	mur.min = {-1.f, 0.f, -10.f};
	mur.max = {1.f, 2.f, 6.f};
	// [/extrait]

	// [extrait:generer]
	NkNavMeshBuildDesc desc;
	desc.areaMin = {-10.f, -1.f, -10.f};
	desc.areaMax = {10.f, 1.f, 10.f};
	desc.cellSize = 1.f;
	desc.groundVerts = sommets;
	desc.groundVertCount = 4;
	desc.groundIndices = indices;
	desc.groundIndexCount = 6;
	desc.obstacles = &mur;
	desc.obstacleCount = 1;
	desc.agentRadius = 0.5f;

	NkNavMesh navmesh;
	const bool construit = navmesh.Build(desc);
	NkPrintln("NavMesh construit : {}, {} triangles, {} sommets", construit ? "oui" : "non", navmesh.TriangleCount(),
			  navmesh.VertexCount());
	// [/extrait]

	// [extrait:chemin]
	// De (-5, 0, 0) à (5, 0, 0) : le mur est au milieu, le chemin le contourne par z > 6.
	NkVector<NkVec3f> points;
	const NkPathStatus statut = navmesh.FindPath({-5.f, 0.f, 0.f}, {5.f, 0.f, 0.f}, points);
	float32 zMax = -1000.f;
	for (usize i = 0; i < points.Size(); ++i) {
		zMax = points[i].z > zMax ? points[i].z : zMax;
	}
	NkPrintln("chemin : {}, {} points de passage", NomDuStatut(statut), points.Size());
	if (statut == NkPathStatus::NK_PathStatus_Success) {
		const NkVec3f &premier = points[0];
		const NkVec3f &dernier = points[points.Size() - 1];
		NkPrintln("premier point : ({:.1f}, {:.1f}, {:.1f})", premier.x, premier.y, premier.z);
		NkPrintln("dernier point : ({:.1f}, {:.1f}, {:.1f})", dernier.x, dernier.y, dernier.z);
		NkPrintln("le chemin monte jusqu'à z = {:.1f} pour passer au-dessus du mur", zMax);
	}
	// [/extrait]

	// [extrait:echecs]
	// Un second mur ferme le passage : les deux moitiés du sol ne se touchent plus.
	NkNavObstacle murs[2] = {mur, mur};
	murs[1].min = {-1.f, 0.f, 6.f};
	murs[1].max = {1.f, 2.f, 10.f};
	desc.obstacles = murs;
	desc.obstacleCount = 2;
	navmesh.Build(desc);
	NkPrintln("passage fermé : {}", NomDuStatut(navmesh.FindPath({-5.f, 0.f, 0.f}, {5.f, 0.f, 0.f}, points)));

	// Un NavMesh vide ne trouve rien.
	NkNavMesh vide;
	NkPrintln("NavMesh vide : {}", NomDuStatut(vide.FindPath({0.f, 0.f, 0.f}, {1.f, 0.f, 1.f}, points)));
	// [/extrait]

	// [extrait:hors_du_navmesh]
	// Attention : un point très loin du NavMesh est ramené au triangle le plus proche ; la recherche réussit.
	navmesh.Build(desc);
	NkPrintln("vers (100, 0, 100), hors du NavMesh : {}",
			  NomDuStatut(navmesh.FindPath({5.f, 0.f, 0.f}, {100.f, 0.f, 100.f}, points)));
	// [/extrait]

	return 0;
}
