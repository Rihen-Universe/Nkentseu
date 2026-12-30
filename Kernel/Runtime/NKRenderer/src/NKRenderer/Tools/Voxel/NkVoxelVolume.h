/**
 * @file NkVoxelVolume.h
 * @brief Le volume de voxels : des images de stockage 3D (densité, matériau, couleur), écrites par les brosses
 *        et lues par la marche de rayon.
 * @details NKRenderer v5.0  (Tools/Voxel/)
 *
 *          Le volume voxel : un jeu de storage images 3D (NK_UNORDERED_ACCESS)
 *          densite, materiau, couleur. Pendant 3D du "canvas pixol". Ecrit par les
 *          kernels de brosse, lu par le raymarch / le meshing.
 *
 *          ⚠️ SQUELETTE : creation/destruction des textures 3D a implementer.
 *          Pour les TRES gros volumes sans exploser la RAM/VRAM : voir NkVoxelBrickPool
 *          (volume epars streame, analogie HD geometry de ZBrush en 3D).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKVOXELVOLUME_H__
#define __NKENTSEU_NKRENDERER_NKVOXELVOLUME_H__
#include "NKRHI/Core/NkTypes.h"
#include "NKRenderer/Tools/Voxel/NkVoxelTypes.h"

namespace nkentseu {

	class NkIDevice;		// NKRHI
	class NkICommandBuffer; // NKRHI

	namespace renderer {

		class NkRenderGraph; // Core/NkRenderGraph.h

		/// @brief Le volume de voxels : textures de matière et de couleur.
		class NkVoxelVolume {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkVoxelVolume() noexcept = default;
				/// @brief Libère les textures.
				~NkVoxelVolume() noexcept;

				/// @brief Crée les textures.
				/// @param device Le périphérique.
				/// @param cfg La configuration.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, const NkVoxelConfig &cfg) noexcept;
				/// @brief Libère les textures.
				void Shutdown() noexcept;

				/// @brief Vide le volume.
				/// @param cmd Le tampon de commandes.
				void Clear(NkICommandBuffer *cmd) noexcept;

				/// @brief Dit si le volume est prêt.
				/// @return Vrai après une initialisation réussie.
				[[nodiscard]] bool IsValid() const noexcept {
					return mReady;
				}

				/// @brief La dimension en X.
				/// @return En voxels.
				[[nodiscard]] uint32 DimX() const noexcept {
					return mCfg.dimX;
				}

				/// @brief La dimension en Y.
				/// @return En voxels.
				[[nodiscard]] uint32 DimY() const noexcept {
					return mCfg.dimY;
				}

				/// @brief La dimension en Z.
				/// @return En voxels.
				[[nodiscard]] uint32 DimZ() const noexcept {
					return mCfg.dimZ;
				}

				/// @brief Handles RHI (storage images 3D, NK_UNORDERED_ACCESS).
				[[nodiscard]] NkTextureHandle Density() const noexcept {
					return mDensity;
				}

				/// @brief La texture des matières.
				/// @return Sa poignée.
				[[nodiscard]] NkTextureHandle Material() const noexcept {
					return mMaterial;
				}

				/// @brief La texture des couleurs.
				/// @return Sa poignée.
				[[nodiscard]] NkTextureHandle Color() const noexcept {
					return mColor;
				}

				/// @brief Importe les cibles dans le render graph (etat NK_UNORDERED_ACCESS).
				void ImportToGraph(NkRenderGraph *graph) noexcept;

				/// @brief NkGraphResId == uint32 (cf. NkRenderGraph.h).
				[[nodiscard]] uint32 ResDensity() const noexcept {
					return mResDensity;
				}

				/// @brief La résolution de la texture des matières.
				/// @return En voxels.
				[[nodiscard]] uint32 ResMaterial() const noexcept {
					return mResMaterial;
				}

				/// @brief La résolution de la texture de couleur.
				/// @return En voxels.
				[[nodiscard]] uint32 ResColor() const noexcept {
					return mResColor;
				}

			private:
				bool CreateTargets() noexcept;
				void DestroyTargets() noexcept;

				NkIDevice *mDevice = nullptr;
				NkVoxelConfig mCfg;
				bool mReady = false;

				NkTextureHandle mDensity, mMaterial, mColor;
				uint32 mResDensity = 0, mResMaterial = 0, mResColor = 0;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKVOXELVOLUME_H__
