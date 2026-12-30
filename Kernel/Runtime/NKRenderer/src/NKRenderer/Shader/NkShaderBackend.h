/**
 * @file NkShaderBackend.h
 * @brief La compilation des shaders pour chaque API (GLSL OpenGL et Vulkan, HLSL DX11 et DX12, MSL, NkSL).
 * @details NKRenderer v4.0  (Shader/)
 *
 *          Abstraction de compilation shader multi-API.
 *
 *          Backends supportés :
 *            GL : GLSL OpenGL 4.60 core
 *            VK : GLSL Vulkan (SPIR-V via glslang)
 *            DX11 : HLSL SM 5.0 (D3DCompile)
 *            DX12 : HLSL SM 6.x (DXC)
 *            MSL : Metal Shading Language 2.x
 *            NKSL : NkSL (NKRenderer Shader Language, compile vers tous les autres)
 *
 *          Différences importantes par backend :
 *            GL 4.60 :
 *              • layout(location=N) : attributs vertex
 *              • layout(binding=N) : samplers/UBOs
 *              • texture() / textureLod()
 *              • Pas de push constants
 *              • Flip Y en sortie du vertex shader : gl_Position.y *= -1 (si convention Vulkan)
 *
 *            Vulkan GLSL :
 *              • layout(set=N, binding=M) : descriptor sets
 *              • layout(push_constant) : push constants
 *              • Y négatif dans la projection (convention Vulkan NDC)
 *              • gl_VertexIndex au lieu de gl_VertexID
 *              • #extension GL_ARB_separate_shader_objects : enable obligatoire
 *
 *            HLSL DX11 (SM 5.0) :
 *              • cbuffer / ConstantBuffer<T> register(bN)
 *              • Texture2D t : register(tN); SamplerState s : register(sN)
 *              • SV_Position, SV_Target, SV_Depth
 *              • float4x4 = row-major par défaut (vs column-major OpenGL)
 *              • mul(v, M) : ordre inversé vs GLSL (M * v)
 *
 *            HLSL DX12 (SM 6.x) :
 *              • Idem DX11 + bindless : ResourceDescriptorHeap[], SamplerDescriptorHeap[]
 *              • RootConstants au lieu de push constants
 *              • Wave intrinsics : WaveActiveSum(), WavePrefixSum(), etc.
 *              • DXC requis (fxc obsolète)
 *
 *            MSL 2.x (Metal) :
 *              • struct VertexIn / VertexOut avec [[attribute(N)]]
 *              • constant T& ubo [[buffer(N)]]
 *              • texture2d<float> t [[texture(N)]], sampler s [[sampler(N)]]
 *              • Coordonnées UV Y inversé vs OpenGL
 *              • Device functions : device, threadgroup, constant address spaces
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSHADERBACKEND_H__
#define __NKENTSEU_NKRENDERER_NKSHADERBACKEND_H__
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKRenderer/Core/NkRendererConfig.h"

namespace nkentseu {
	namespace renderer {

		// =========================================================================
		// Étape de shader
		// =========================================================================
		/// @brief L'étage d'un shader.
		enum class NkShaderStage : uint8 {
			NK_ShaderStage_Vertex = 0, ///< Sommets.
			NK_ShaderStage_Fragment = 1, ///< Fragments.
			NK_ShaderStage_Geometry = 2, ///< Géométrie.
			NK_ShaderStage_Compute = 3, ///< Calcul.
			NK_ShaderStage_Tess_Ctrl = 4, ///< Contrôle de la subdivision.
			NK_ShaderStage_Tess_Eval = 5, ///< Évaluation de la subdivision.
			NK_ShaderStage_Mesh = 6, ///< DX12/Vulkan mesh shaders
			NK_ShaderStage_Task = 7, ///< Tâches des maillages.
		};

		// =========================================================================
		// Résultat de compilation
		// =========================================================================
		/// @brief Le résultat d'une compilation de shader.
		struct NkShaderCompileResult {
				bool success = false; ///< Vrai si la compilation a réussi.
				NkString errors; ///< Messages d'erreur.
				NkVector<uint8> bytecode; ///< SPIR-V (VK) ou DXBC/DXIL (DX11/12) ou source (GL/MSL)
				NkString preprocessed;	  ///< pour debug
		};

		// =========================================================================
		// Options de compilation
		// =========================================================================
		/// @brief Les options de compilation.
		struct NkShaderCompileOptions {
				NkString entryPoint = "main"; ///< Nom de la fonction d'entrée.
				NkString defines; ///< "DEFINE1=1;DEFINE2;..."
				bool debug = false; ///< Vrai pour les informations de mise au point.
				bool optimize = true; ///< Vrai pour optimiser.
				bool generateSPIRV = false; ///< pour VK depuis GLSL
				uint32 smMajor = 5; ///< Version majeure du modèle de shader.
				uint32 smMinor = 0; ///< Version mineure.
		};

		/**
		 * @brief interface compilateur
		 */
		class NkShaderBackend {
			public:
				/// @brief Détruit le dorsal.
				virtual ~NkShaderBackend() = default;

				/// @brief Compile un source.
				/// @param source Le source.
				/// @param stage L'étage.
				/// @param opts Options de compilation.
				/// @return Le résultat.
				virtual NkShaderCompileResult Compile(const NkString &source, NkShaderStage stage,
													  const NkShaderCompileOptions &opts = {}) = 0;

				/// @brief Dit si le rechargement à chaud est possible.
				/// @return Vrai si oui.
				virtual bool SupportsHotReload() const = 0;
				/// @brief Le nom du dorsal.
				/// @return Le nom.
				virtual NkString GetBackendName() const = 0;
		};

		// =========================================================================
		// Backends concrets
		// =========================================================================
		/// @brief Le dorsal de compilation OpenGL.
		class NkShaderBackendGL final : public NkShaderBackend {
			public:
				/// @brief Compile un source.
				/// @param src Le source.
				/// @param stage L'étage.
				/// @param opts Options de compilation.
				/// @return Le résultat.
				NkShaderCompileResult Compile(const NkString &src, NkShaderStage stage,
											  const NkShaderCompileOptions &opts = {}) override;

				/// @brief Dit si le rechargement à chaud est possible.
				/// @return Vrai si oui.
				bool SupportsHotReload() const override {
					return true;
				}

				/// @brief Le nom du dorsal.
				/// @return Le nom.
				NkString GetBackendName() const override {
					return "OpenGL GLSL 4.60";
				}
		};

		/// @brief Le dorsal de compilation Vulkan.
		class NkShaderBackendVK final : public NkShaderBackend {
			public:
				/// @brief Compile un source.
				/// @param src Le source.
				/// @param stage L'étage.
				/// @param opts Options de compilation.
				/// @return Le résultat.
				NkShaderCompileResult Compile(const NkString &src, NkShaderStage stage,
											  const NkShaderCompileOptions &opts = {}) override;

				/// @brief Dit si le rechargement à chaud est possible.
				/// @return Vrai si oui.
				bool SupportsHotReload() const override {
					return false;
				}

				/// @brief Le nom du dorsal.
				/// @return Le nom.
				NkString GetBackendName() const override {
					return "Vulkan GLSL → SPIR-V";
				}
		};

		/// @brief Le dorsal de compilation Direct3D 11.
		class NkShaderBackendDX11 final : public NkShaderBackend {
			public:
				/// @brief Compile un source.
				/// @param src Le source.
				/// @param stage L'étage.
				/// @param opts Options de compilation.
				/// @return Le résultat.
				NkShaderCompileResult Compile(const NkString &src, NkShaderStage stage,
											  const NkShaderCompileOptions &opts = {}) override;

				/// @brief Dit si le rechargement à chaud est possible.
				/// @return Vrai si oui.
				bool SupportsHotReload() const override {
					return true;
				}

				/// @brief Le nom du dorsal.
				/// @return Le nom.
				NkString GetBackendName() const override {
					return "HLSL DX11 SM5";
				}
		};

		/// @brief Le dorsal de compilation Direct3D 12.
		class NkShaderBackendDX12 final : public NkShaderBackend {
			public:
				/// @brief Compile un source.
				/// @param src Le source.
				/// @param stage L'étage.
				/// @param opts Options de compilation.
				/// @return Le résultat.
				NkShaderCompileResult Compile(const NkString &src, NkShaderStage stage,
											  const NkShaderCompileOptions &opts = {}) override;

				/// @brief Dit si le rechargement à chaud est possible.
				/// @return Vrai si oui.
				bool SupportsHotReload() const override {
					return false;
				}

				/// @brief Le nom du dorsal.
				/// @return Le nom.
				NkString GetBackendName() const override {
					return "HLSL DX12 SM6 (DXC)";
				}
		};

		/// @brief Le dorsal de compilation Metal.
		class NkShaderBackendMSL final : public NkShaderBackend {
			public:
				/// @brief Compile un source.
				/// @param src Le source.
				/// @param stage L'étage.
				/// @param opts Options de compilation.
				/// @return Le résultat.
				NkShaderCompileResult Compile(const NkString &src, NkShaderStage stage,
											  const NkShaderCompileOptions &opts = {}) override;

				/// @brief Dit si le rechargement à chaud est possible.
				/// @return Vrai si oui.
				bool SupportsHotReload() const override {
					return false;
				}

				/// @brief Le nom du dorsal.
				/// @return Le nom.
				NkString GetBackendName() const override {
					return "Metal MSL 2.x";
				}
		};

		/**
		 * @brief NkSL → backend cible
		 *
		 * NkSL est un GLSL-like avec extensions :
		 *   @vertex / @fragment / @compute : déclaration d'étapes
		 *   @uniform Block { ... } : uniform buffer
		 *   @push { ... } : push constants (Vulkan) / cbuffer (DX)
		 *   @in / @out : in/out avec location automatique
		 *   @texture(N) : sampler unifié
		 *   @target GL | VK | DX11 | DX12 | MSL : bloc conditionnel
		 */
		class NkShaderBackendNkSL final : public NkShaderBackend {
			public:
				/// @brief Construit le dorsal NkSL.
				/// @param targetApi Interface graphique visée.
				explicit NkShaderBackendNkSL(NkGraphicsApi targetApi);

				/// @brief Compile un source NkSL.
				/// @param src Le source.
				/// @param stage L'étage.
				/// @param opts Options de compilation.
				/// @return Le résultat.
				NkShaderCompileResult Compile(const NkString &src, NkShaderStage stage,
											  const NkShaderCompileOptions &opts = {}) override;

				/// @brief Transpile NkSL vers code source du backend cible
				NkString Transpile(const NkString &nkslSource, NkGraphicsApi target) const;

				/// @brief Dit si le rechargement à chaud est possible.
				/// @return Vrai si oui.
				bool SupportsHotReload() const override {
					return true;
				}

				/// @brief Le nom du dorsal.
				/// @return Le nom.
				NkString GetBackendName() const override {
					return "NkSL (transpiler)";
				}

			private:
				NkGraphicsApi mTarget;
				NkShaderBackend *mDelegate = nullptr; // backend cible instancié

				NkString TranspileToGL(const NkString &src) const;
				NkString TranspileToVK(const NkString &src) const;
				NkString TranspileToDX11(const NkString &src) const;
				NkString TranspileToDX12(const NkString &src) const;
				NkString TranspileToMSL(const NkString &src) const;
		};

		// =========================================================================
		// Fabrique
		// =========================================================================
		/// @brief Crée le dorsal d'une interface graphique.
		/// @param api Interface.
		/// @param useNkSL Vrai pour le dorsal NkSL.
		/// @return Le dorsal, ou nul.
		NkShaderBackend *NkCreateShaderBackend(NkGraphicsApi api, bool useNkSL = false);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSHADERBACKEND_H__
