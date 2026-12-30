/**
 * @file NkVoxelTypes.h
 * @brief Les types de base de l'édition de voxels : des calculs GPU bornés par la boîte de la brosse, le
 *        pendant 3D du sculpt pixol.
 * @details NKRenderer v5.0  (Tools/Voxel/)
 *
 *          Types fondamentaux du sous-systeme "Voxel" : edition d'un volume 3D via des
 *          dispatchs compute bornes a l'AABB de la brosse. C'est le pendant 3D de
 *          PixolSculpt : au lieu d'un canvas pixol 2D (image2D borne au dirty rect),
 *          on mute un volume 3D (image3D borne a une boite de voxels). Le cout est borne
 *          par le VOLUME TOUCHE, pas par la taille totale de la grille.
 *
 *          ⚠️ SQUELETTE : a implementer / tester plus tard. Voir DESIGN.md.
 *          Depend de : NkSL image3D + local_size 3D (desormais supportes dans NKRHI/SL),
 *          et de NkTextureDesc::Tex3D (storage 3D, NK_UNORDERED_ACCESS) cote RHI.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKVOXELTYPES_H__
#define __NKENTSEU_NKRENDERER_NKVOXELTYPES_H__
#include "NKContainers/String/NkString.h"
#include "NKMath/NKMath.h"
#include "NKRHI/Core/NkTypes.h"

namespace nkentseu {
	namespace renderer {

		using namespace math;

		static constexpr uint32 kNkVoxelVersion = 1; ///< Version du format des données de voxels.

		// Taille de tuile compute 3D par defaut (local_size_x/y/z).
		static constexpr uint32 kNkVoxelTileSize = 4; ///< 4x4x4 = 64 threads/groupe

		// ─────────────────────────────────────────────────────────────────────
		// Mode de brosse 3D. Chaque mode = un kernel compute distinct.
		// ─────────────────────────────────────────────────────────────────────
		/// @brief Mode de brosse 3D, un noyau de calcul par mode.
		enum class NkVoxelBrushMode : uint8 {
			NK_VoxelBrushMode_Add = 0,	   ///< Ajoute de la densite (depose de la matiere).
			NK_VoxelBrushMode_Sub = 1,	   ///< Retire de la densite (creuse).
			NK_VoxelBrushMode_Paint = 2,   ///< Peint la couleur sans changer la densite.
			NK_VoxelBrushMode_Smooth = 3,  ///< Lisse la densite (moyenne du voisinage 3D).
			NK_VoxelBrushMode_Flatten = 4, ///< Aplati vers un plan.
			NK_VoxelBrushMode_Count ///< Nombre de modes, pas un mode.
		};

		/// @brief Profil d'attenuation radiale (centre -> bord, en 3D).
		enum class NkVoxelFalloff : uint8 {
			NK_VoxelFalloff_Smooth = 0, ///< Décroissance lisse.
			NK_VoxelFalloff_Linear = 1, ///< Décroissance linéaire.
			NK_VoxelFalloff_Constant = 2, ///< Sans décroissance.
			NK_VoxelFalloff_Sphere = 3, ///< Décroissance en quart de sphère.
			NK_VoxelFalloff_Count ///< Nombre de lois, pas une loi.
		};

		/// @brief Formats des cibles du volume (storage images 3D, NK_UNORDERED_ACCESS).
		struct NkVoxelFormat {
				NkGPUFormat density = NkGPUFormat::NK_GPUFormat_R16_Float; ///< Densite signee (SDF-like) ou occupation.
				NkGPUFormat material = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm; ///< id mat / roughness / metallic.
				NkGPUFormat color = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;	  ///< Albedo peint.
		};

		/// @brief Config a la creation du sous-systeme.
		struct NkVoxelConfig {
				uint32 dimX = 256, dimY = 256, dimZ = 256; ///< Resolution de la grille.
				float32 voxelSize = 0.05f;				   ///< Unites monde par voxel.
				NkVec3f originWorld = {0, 0, 0};		   ///< Coin (0,0,0) de la grille en monde.
				NkVoxelFormat formats = {}; ///< Formats de stockage des données de voxels.
				bool enableColor = true; ///< Vrai pour stocker une couleur par voxel.
				bool resolveToGBuffer = true; ///< Raymarch -> G-buffer deferred.
				uint32 maxDabsPerFrame = 128; ///< Borne DURE du travail/frame.
				float32 dabSpacing = 0.35f;	  ///< Espacement des tampons le long du trace (x rayon).
		};

		/// @brief Statistiques d'une frame.
		struct NkVoxelStats {
				uint32 dabsDispatched = 0; ///< Tampons de brosse envoyés au calcul.
				uint32 bricksDispatched = 0; ///< Tuiles 3D reellement touchees.
				uint32 voxelsTouched = 0;	 ///< Estimation (bornee par dim^3).
				float32 cpuMs = 0.f; ///< Temps du processeur, en millisecondes.

				/// @brief Remet les compteurs à zéro.
				void Reset() noexcept {
					*this = NkVoxelStats{};
				}
		};

		/// @brief Boite de voxels en espace-grille : le "dirty region" 3D = working set
		/// borne d'une frame. C'est ce qui garantit le cout proportionnel au volume
		/// touche, et non a la grille entiere.
		struct NkVoxelBox {
				int32 minX = 0, minY = 0, minZ = 0; ///< Coin minimal, inclus.
				int32 maxX = 0, maxY = 0, maxZ = 0; ///< Coin maximal, exclu.

				/// @brief Dit si la boîte ne contient aucun voxel.
				/// @return Vrai si elle est vide.
				[[nodiscard]] bool IsEmpty() const noexcept {
					return maxX <= minX || maxY <= minY || maxZ <= minZ;
				}

				/// @brief La largeur de la boîte, en voxels.
				/// @return La différence des bornes en X.
				[[nodiscard]] int32 Width() const noexcept {
					return maxX - minX;
				}

				/// @brief La hauteur de la boîte, en voxels.
				/// @return La différence des bornes en Y.
				[[nodiscard]] int32 Height() const noexcept {
					return maxY - minY;
				}

				/// @brief La profondeur de la boîte, en voxels.
				/// @return La différence des bornes en Z.
				[[nodiscard]] int32 Depth() const noexcept {
					return maxZ - minZ;
				}
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKVOXELTYPES_H__
