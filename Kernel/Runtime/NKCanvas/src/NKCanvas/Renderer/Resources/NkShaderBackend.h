/**
 * @file NkShaderBackend.h
 * @brief La table de rappels par laquelle NkShader agit sur le backend actif.
 * @details Dispatch table GPU pour NkShader (cross-API)
 *
 *          Pattern identique a NkTextureBackend : chaque backend renderer (Software,
 *          OpenGL, Vulkan, DX11, DX12, Metal) implemente les callbacks et appelle
 *          NkShaderSetBackend() en fin d'Initialize(). NkShader.cpp utilise la table
 *          active sans dependre du backend.
 *
 *          SOURCES PASSEES A `Create`
 *            On passe **toutes les variantes** au backend ; le backend choisit celle
 *            qui correspond a son API et ignore les autres. Si la variante requise
 *            n'est pas fournie, le backend retourne 0.
 *
 *          CALLBACKS
 *            - Create : compile + linke. Retourne un identifiant > 0 si OK, 0 sinon.
 *            - Destroy : libere les ressources GPU.
 *            - Use : active le shader pour les draws suivants. NkRenderTarget l'appelle
 *              juste avant un submit batch quand states.shader != nullptr.
 *            - SetUniform* : modifie un uniforme nomme du shader actif. Le backend
 *              resout le nom en location/binding et cache.
 *
 *          NO-COUPLAGE NKRHI
 *            Aucun include NKRHI ici. Les backends NKCanvas peuvent appeler shaderc/
 *            spirv-cross internement si necessaire, mais ce n'est pas exige par cette
 *            interface. OpenGL/DX/Metal peuvent compiler le source directement via
 *            leur API (glCompileShader, D3DCompile, MTLLibrary newLibraryWithSource).
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKSHADERBACKEND_H__
#define __NKENTSEU_NKCANVAS_NKSHADERBACKEND_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @struct NkShaderSources
		 * @brief Bundle de sources passees a Create. Chaque pointeur peut etre null
		 * si la source pour ce langage n'est pas fournie.
		 * @ingroup CanvasModule
		 */
		struct NkShaderSources {
				const char *glslVert = nullptr; ///< Source GLSL des sommets.
				const char *glslFrag = nullptr; ///< Source GLSL des fragments.
				const char *hlslVert = nullptr; ///< Source HLSL des sommets.
				const char *hlslFrag = nullptr; ///< Source HLSL des fragments.
				const char *mslVert = nullptr; ///< Source MSL des sommets.
				const char *mslFrag = nullptr; ///< Source MSL des fragments.
				const uint32 *spirvVert = nullptr; ///< SPIR-V des sommets.
				usize spirvVertWords = 0; ///< Nombre de mots du SPIR-V des sommets.
				const uint32 *spirvFrag = nullptr; ///< SPIR-V des fragments.
				usize spirvFragWords = 0; ///< Nombre de mots du SPIR-V des fragments.
		};

		/**
		 * @struct NkShaderBackend
		 * @brief La table de rappels par laquelle NkShader compile, détruit, active ses programmes et règle leurs
		 *        variables sur le backend actif. Seul OpenGL en enregistre une vraie ; les autres backends installent
		 *        le stub (NkShaderInstallUnsupportedBackend).
		 * @ingroup CanvasModule
		 */
		struct NkShaderBackend {
				/// @brief Crée un nuanceur à partir de ses sources et rend son identifiant.
				uint32 (*Create)(const NkShaderSources &sources) = nullptr;
				void (*Destroy)(uint32 id) = nullptr; ///< Détruit un nuanceur.
				void (*Use)(uint32 id) = nullptr; ///< Active un nuanceur.

				/// @brief Pose une variable uniforme réelle.
				void (*SetFloat)(uint32 id, const char *name, float v) = nullptr;
				/// @brief Pose une variable uniforme à deux composantes.
				void (*SetVec2)(uint32 id, const char *name, float x, float y) = nullptr;
				/// @brief Pose une variable uniforme à trois composantes.
				void (*SetVec3)(uint32 id, const char *name, float x, float y, float z) = nullptr;
				/// @brief Pose une variable uniforme à quatre composantes.
				void (*SetVec4)(uint32 id, const char *name, float x, float y, float z, float w) = nullptr;
				/// @brief Pose une matrice 4 x 4 uniforme.
				void (*SetMat4)(uint32 id, const char *name, const float *mat16) = nullptr;
				/**
				 * @brief `texGPUId` est l'identifiant retourne par NkTextureBackend::Create.
				 */
				void (*SetTexture)(uint32 id, const char *name, uint32 texGPUId, uint32 slot) = nullptr;
		};

		/**
		 * @fn NkShaderSetBackend
		 * @brief Enregistre la table de dispatch active (appele par chaque backend
		 * renderer en fin d'Initialize). Remplace les callbacks precedents.
		 * @param backend La table du backend ; elle remplace la précédente.
		 */
		void NkShaderSetBackend(const NkShaderBackend &backend);

		/**
		 * @fn NkShaderInstallUnsupportedBackend
		 * @brief Helper d'installation d'un backend stub pour les renderers qui n'ont
		 * pas encore d'implementation shader user-custom (Software/Vulkan/
		 * DX11/DX12/Metal au 2026-05-30). Tous les callbacks sont no-op (Create
		 * retourne 0 → NkShader::Compile retourne false → l'app sait via
		 * IsValid()). Le `backendName` est reserve a un log futur (ignore aujourd'hui).
		 * @param backendName Nom du backend, réservé à un journal futur : il est ignoré aujourd'hui, aucun journal
		 *                    n'est écrit.
		 */
		void NkShaderInstallUnsupportedBackend(const char *backendName);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKSHADERBACKEND_H__
