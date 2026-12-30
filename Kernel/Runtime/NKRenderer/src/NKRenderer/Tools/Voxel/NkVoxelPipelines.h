/**
 * @file NkVoxelPipelines.h
 * @brief Le registre des pipelines de calcul des voxels, compilés et gardés par NkComputeContext.
 * @details NKRenderer v5.0  (Tools/Voxel/)
 *
 *          Registre des pipelines compute du voxel. S'appuie sur NkComputeContext :
 *          les kernels GLSL (Vulkan-style) sont compiles + mis en cache par le contexte
 *          (GetOrCompileGLSL), donc PAS d'I/O fichier ici. Les .comp.vk.glsl du dossier
 *          shaders/ restent la source de reference ; les chaines embarquees ci-dessous
 *          doivent rester synchronisees (ou, plus tard, chargees depuis le fichier).
 *
 *          ⚠️ NkSL : on pourrait passer par NkSL (image3D/local_size 3D supportes), mais
 *             GetOrCompileGLSL prend du GLSL inline -> on garde le GLSL canonique.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKVOXELPIPELINES_H__
#define __NKENTSEU_NKRENDERER_NKVOXELPIPELINES_H__
#include "NKRHI/Core/NkTypes.h"
#include "NKRenderer/Tools/Voxel/NkVoxelTypes.h"

namespace nkentseu {

	class NkComputeContext; // NKRHI/Core/NkComputeContext.h

	namespace renderer {

		/// @brief Les pipelines de calcul des voxels.
		class NkVoxelPipelines {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkVoxelPipelines() noexcept = default;
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				~NkVoxelPipelines() noexcept = default;

				/// @brief ctx : contexte compute du systeme (proprietaire du cache de pipelines).
				bool Init(NkComputeContext *ctx) noexcept;
				/// @brief Libère les pipelines.
				void Shutdown() noexcept;

				/// @brief Dit si les pipelines sont créés.
				/// @return Vrai si oui.
				[[nodiscard]] bool IsValid() const noexcept {
					return mCtx != nullptr;
				}

				/// @brief Pipeline d'edition (un seul kernel ; le mode est en push-constant).
				[[nodiscard]] NkPipelineHandle Edit() noexcept;
				/// @brief Pipeline de raymarch (volume -> G-buffer).
				[[nodiscard]] NkPipelineHandle Raymarch() noexcept;

			private:
				NkComputeContext *mCtx = nullptr;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKVOXELPIPELINES_H__
