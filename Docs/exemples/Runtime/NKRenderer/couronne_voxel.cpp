/**
 * @file couronne_voxel.cpp
 * @brief Exemple de la documentation (NKRenderer) : la couronne d'un arbre dans la grille de la lumière indirecte, en boîte
 *        puis en ellipsoïde au bord doux (NkVoxelOccluder::forme). La voxelisation est celle de NkVoxelAOSystem::Build
 *        (VoxeliserOccludeur, statique) : l'exemple tourne sans GPU. Compilé et exécuté à chaque construction de la
 *        documentation ; sa sortie est comparée à couronne_voxel.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/VoxelAO/NkVoxelAOSystem.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using renderer::NkVoxelAOConfig;
	using renderer::NkVoxelAOSystem;
	using renderer::NkVoxelOccluder;

	// une petite grille : 48 m x 12 m x 48 m en 64 x 16 x 64 voxels de 0,75 m
	NkVoxelAOConfig grille;
	grille.minBounds = {-24.f, -2.f, -24.f};
	grille.maxBounds = {24.f, 10.f, 24.f};
	grille.resX = 64u;
	grille.resY = 16u;
	grille.resZ = 64u;
	const uint32 n = grille.resX * grille.resY * grille.resZ;

	// la couronne d'un arbre de 9 m, de rayon 3 m : la boîte du tiers de la hauteur au sommet
	NkVoxelOccluder couronne;
	couronne.minWorld = {-3.f, 3.f, -3.f};
	couronne.maxWorld = {3.f, 9.f, 3.f};
	couronne.opacity = 0.3f; // au cœur, par voxel
	couronne.albedo = {0.12f, 0.20f, 0.07f};

	NkVector<uint8> opacite, albedo;
	for (int32 forme = 0; forme < 2; ++forme) {
		opacite.Resize(n);
		albedo.Resize(n * 3u);
		for (uint32 i = 0; i < n; ++i)
			opacite[i] = 0u;
		for (uint32 i = 0; i < n * 3u; ++i)
			albedo[i] = 0u;
		couronne.shape = forme == 0 ? renderer::NK_VoxelShape_Box : renderer::NK_VoxelShape_Ellipsoid;
		const uint32 marques = NkVoxelAOSystem::VoxeliserOccludeur(couronne, grille, opacite.Data(), albedo.Data());
		NkPrintln("{} : {} voxels marques ; opacite au centre {:.2f}, au coin de la boite {:.2f}",
				  forme == 0 ? "boite" : "ellipsoide", marques,
				  (float64)NkVoxelAOSystem::OpacityAtPoint(couronne, {0.f, 6.f, 0.f}),
				  (float64)NkVoxelAOSystem::OpacityAtPoint(couronne, {2.8f, 8.8f, 2.8f}));
	}
	return 0;
}
