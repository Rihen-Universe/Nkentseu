/**
 * @file NkVoxelSystem.h
 * @brief La façade d'édition et de rendu d'un volume de voxels : une passe de calcul puis une marche de rayon
 *        dans NkRenderGraph.
 * @details NKRenderer v5.0  (Tools/Voxel/)
 *
 *          Sous-systeme facade d'edition/rendu d'un volume voxel. Possede le volume, le
 *          trace, les pipelines. S'enregistre dans le NkRenderGraph (passe NK_COMPUTE
 *          "Voxel_Edit" puis passe de rendu "Voxel_Raymarch" -> G-buffer), exactement
 *          comme NkPixolSculptSystem mais en 3D.
 *
 *          Deux voies de rendu (config) :
 *            A) RAYMARCH (defaut) : marche le volume en compute -> ecrit dans le G-buffer
 *               deferred -> la passe de lighting existante l'eclaire. Simple, "ZBrush-like".
 *            B) MESHING (futur) : marching cubes / surface nets en compute -> mesh GPU ->
 *               injecte dans NkRender3D (integration pipeline mesh/PBR classique).
 *
 *          ⚠️ SQUELETTE : a implementer / tester plus tard. Voir DESIGN.md (flux + diff
 *             d'integration dans NkRendererImpl). Peut partager le volume avec
 *             NkVoxelAOSystem (Tools/VoxelAO) plutot que d'en allouer un second.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKVOXELSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKVOXELSYSTEM_H__
#include "NKMemory/NkUniquePtr.h"
#include "NKMath/NKMath.h"
#include "NKRHI/Core/NkTypes.h"
#include "NKRHI/Core/NkComputeContext.h"
#include "NKRenderer/Tools/Voxel/NkVoxelVolume.h"
#include "NKRenderer/Tools/Voxel/NkVoxelStroke.h"
#include "NKRenderer/Tools/Voxel/NkVoxelPipelines.h"
#include "NKRenderer/Tools/Voxel/NkVoxelTypes.h"

namespace nkentseu {

	class NkIDevice;		// NKRHI
	class NkICommandBuffer; // NKRHI

	namespace renderer {

		class NkRenderGraph;
		class NkTextureLibrary;
		class NkShaderLibrary;

		/// @brief Le système de sculpture par voxels : volume, brosse, tracés et rendu.
		class NkVoxelSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkVoxelSystem() noexcept = default;
				/// @brief Détruit le système.
				~NkVoxelSystem() noexcept;

				/// @brief Crée les ressources.
				/// @param device Le périphérique.
				/// @param graph Le graphe de rendu.
				/// @param texLib Les textures.
				/// @param shaderLib Les shaders.
				/// @param cfg La configuration.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkRenderGraph *graph, NkTextureLibrary *texLib, NkShaderLibrary *shaderLib,
						  const NkVoxelConfig &cfg = {}) noexcept;
				/// @brief Libère les ressources.
				void Shutdown() noexcept;

				/// @brief Dit si le système est prêt.
				/// @return Vrai après une initialisation réussie.
				[[nodiscard]] bool IsValid() const noexcept {
					return mReady;
				}

				/// @brief Enregistre les passes (Edit compute + Raymarch) dans le graph.
				void RegisterToRenderGraph() noexcept;

				/// @brief Camera (pour le raymarch) : matrice inverse view-proj + position.
				void SetCamera(const NkMat4f &invViewProj, const NkVec3f &camPosWorld) noexcept;

				// ── API d'edition (monde -> voxel converti en interne) ───────────
				/// @brief Choisit la brosse.
				/// @param brush La brosse.
				void SetBrush(const NkVoxelBrush &brush) noexcept;

				/// @brief La brosse courante.
				/// @return La brosse.
				[[nodiscard]] const NkVoxelBrush &GetBrush() const noexcept {
					return mBrush;
				}

				/// @brief Commence un tracé à une position du monde.
				/// @param posWorld La position.
				/// @param pressure La pression.
				void BeginStrokeWorld(const NkVec3f &posWorld, float32 pressure = 1.f) noexcept;
				/// @brief Ajoute un échantillon au tracé.
				/// @param posWorld La position.
				/// @param pressure La pression.
				void AddStrokeSampleWorld(const NkVec3f &posWorld, float32 pressure = 1.f) noexcept;
				/// @brief Termine le tracé.
				void EndStroke() noexcept;
				/// @brief Vide le volume.
				void ClearVolume() noexcept;

				/// @brief Conversion monde <-> voxel (selon origin + voxelSize de la config).
				[[nodiscard]] NkVec3f WorldToVoxel(const NkVec3f &w) const noexcept;
				/// @brief Convertit une position en voxels vers le monde.
				/// @param v La position en voxels.
				/// @return La position monde.
				[[nodiscard]] NkVec3f VoxelToWorld(const NkVec3f &v) const noexcept;

				/// @brief Le volume de voxels.
				/// @return La référence au volume.
				[[nodiscard]] NkVoxelVolume &Volume() noexcept {
					return mVolume;
				}

				/// @brief Les mesures de la dernière image.
				/// @return Les statistiques.
				[[nodiscard]] const NkVoxelStats &Stats() const noexcept {
					return mStats;
				}

			private:
				void RecordEditPass(NkICommandBuffer *cmd) noexcept;
				void RecordRaymarchPass(NkICommandBuffer *cmd) noexcept;

				NkIDevice *mDevice = nullptr;
				NkRenderGraph *mGraph = nullptr;
				NkTextureLibrary *mTexLib = nullptr;
				NkShaderLibrary *mShaders = nullptr;
				NkVoxelConfig mCfg;
				bool mReady = false;

				// mCompute declare AVANT mPipelines : il possede le cache de
				// pipelines, donc il doit etre detruit APRES (ordre inverse de decl).
				NkComputeContext mCompute;
				NkVoxelVolume mVolume;
				NkVoxelStroke mStroke;
				NkVoxelPipelines mPipelines;
				NkVoxelBrush mBrush;
				NkVoxelStats mStats;

				NkMat4f mInvViewProj = NkMat4f::Identity();
				NkVec3f mCamPos = {0, 0, 0};
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKVOXELSYSTEM_H__
