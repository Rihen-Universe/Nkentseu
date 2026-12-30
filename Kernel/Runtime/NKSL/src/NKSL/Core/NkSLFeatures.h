/**
 * @file NkSLFeatures.h
 * @brief Capacités avancées par cible (version 4.0) et générateurs d'enveloppes pour les étages avancés.
 * @ingroup NKSL
 *
 *          NkSLFeatureCaps::ForTarget dit ce qu'une cible sait faire (maillage, lancer de rayons, sans liaison...) ;
 *          ForHLSLDX12 le dit selon le modèle de nuanceur DX12. Les fonctions Generate... écrivent l'enveloppe HLSL ou
 *          MSL d'un étage avancé (maillage, tessellation, lancer de rayons) autour d'un corps fourni en texte, ou un
 *          en-tête d'accès sans liaison.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSLFEATURES_H__
#define __NKENTSEU_NKSL_NKSLFEATURES_H__
#include "NKSL/Core/NkSLTypes.h"

namespace nkentseu {

	// =============================================================================
	// Stages avancés (extensions de NkSLStage)
	// =============================================================================
	/**
	 * @brief Numéro de l'étage de tâche (amplification), à la suite des étages classiques.
	 * @note Ces huit numéros (6 à 13) ne sont lus par aucun code, et ce ne sont PAS les valeurs de NkSLStage, qui
	 *       sont des bits (NkSLStage::NK_SLStage_Task vaut 1 << 7). Pour un étage, utiliser NkSLStage.
	 */
	constexpr uint32 NK_SL_STAGE_TASK = 6;
	/**
	 * @brief Numéro de l'étage de maillage (voir NK_SL_STAGE_TASK).
	 */
	constexpr uint32 NK_SL_STAGE_MESH = 7;
	/**
	 * @brief Numéro de l'étage de génération de rayons (voir NK_SL_STAGE_TASK).
	 */
	constexpr uint32 NK_SL_STAGE_RAY_GEN = 8;
	/**
	 * @brief Numéro de l'étage « any hit » du lancer de rayons (voir NK_SL_STAGE_TASK).
	 */
	constexpr uint32 NK_SL_STAGE_ANY_HIT = 9;
	/**
	 * @brief Numéro de l'étage « closest hit » du lancer de rayons (voir NK_SL_STAGE_TASK).
	 */
	constexpr uint32 NK_SL_STAGE_CLOSEST = 10;
	/**
	 * @brief Numéro de l'étage « miss » du lancer de rayons (voir NK_SL_STAGE_TASK).
	 */
	constexpr uint32 NK_SL_STAGE_MISS = 11;
	/**
	 * @brief Numéro de l'étage d'intersection du lancer de rayons (voir NK_SL_STAGE_TASK).
	 */
	constexpr uint32 NK_SL_STAGE_INTERSECT = 12;
	/**
	 * @brief Numéro de l'étage appelable du lancer de rayons (voir NK_SL_STAGE_TASK).
	 */
	constexpr uint32 NK_SL_STAGE_CALLABLE = 13;

	// =============================================================================
	// Capacités par cible de compilation
	// =============================================================================
	/**
	 * @struct NkSLFeatureCaps
	 * @brief Les capacités d'une cible de compilation (un booléen par fonction avancée).
	 * @ingroup NKSL
	 */
	struct NkSLFeatureCaps {
			bool bindless = false;			  ///< Bindless resources
			bool meshShaders = false;		  ///< Mesh + Task shaders
			bool rayTracing = false;		  ///< Ray tracing
			bool tessellation = true;		  ///< Hull/domain shaders
			bool geometryShaders = true;	  ///< Geometry shaders
			bool computeAtomics = true;		  ///< Atomic image/buffer ops
			bool waveIntrinsics = false;	  ///< Wave/subgroup operations (SM6.0+ / SPV)
			bool int64Ops = false;			  ///< 64-bit integers
			bool fp16Ops = false;			  ///< 16-bit floats
			bool variableRateShading = false; ///< VRS
			bool subpassInput = false;		  ///< Vulkan input attachments (subpassLoad)
			bool pushConstants = false;		  ///< Vulkan push constants
			bool drawParams = false;		  ///< gl_BaseVertex/Instance (Vulkan/ARB)
			bool specializationConst = false; ///< Vulkan specialization constants
			bool rootSignature = false;		  ///< DX12 inline root signature
			bool bindlessHeapSM66 = false;	  ///< DX12 SM6.6 ResourceDescriptorHeap

			// ==========================================================================
			// Capacités par target
			// ==========================================================================
			/**
			 * @fn ForTarget
			 * @brief Les capacités d'une cible.
			 * @param t      La cible (GLSL, GLSL Vulkan, SPIR-V, HLSL DX11, HLSL DX12, MSL).
			 * @param hlslSM Le modèle de nuanceur × 10 (60 = SM 6.0), lu seulement pour HLSL DX12.
			 * @return Les capacités ; une cible non listée garde les valeurs par défaut de la structure.
			 * @note DX12 : opérations de vague et entiers 64 bits dès 60, flottants 16 bits dès 62, lancer de
			 *       rayons dès 63, débit variable dès 64, maillage dès 65, sans liaison dès 66.
			 */
			static NkSLFeatureCaps ForTarget(NkSLTarget t, uint32 hlslSM = 50) {
				NkSLFeatureCaps caps;
				switch (t) {
					// GLSL OpenGL 4.30+ : capacités classiques, pas d'extensions Vulkan
					case NkSLTarget::NK_SLTarget_GLSL:
						caps.tessellation = true;
						caps.geometryShaders = true;
						caps.computeAtomics = true;
						caps.bindless = false; // pas de bindless standard en GL (sauf ARB_bindless_texture)
						caps.meshShaders = false;
						caps.rayTracing = false;
						caps.subpassInput = false;
						caps.pushConstants = false;
						caps.waveIntrinsics = false;
						caps.drawParams = false;
						break;

					// GLSL Vulkan 4.50+ : extensions Vulkan activées
					case NkSLTarget::NK_SLTarget_GLSL_Vulkan:
						caps.tessellation = true;
						caps.geometryShaders = true;
						caps.computeAtomics = true;
						caps.subpassInput = true;		 // layout(input_attachment_index=N)
						caps.pushConstants = true;		 // layout(push_constant)
						caps.drawParams = true;			 // GL_ARB_shader_draw_parameters
						caps.specializationConst = true; // layout(constant_id=N) const
						caps.waveIntrinsics = false;	 // via GL_KHR_shader_subgroup (optionnel)
						caps.bindless = false;			 // via VK_EXT_descriptor_indexing (hors scope)
						caps.meshShaders = false;		 // via NV_mesh_shader (hors scope)
						caps.rayTracing = false;		 // via KHR_ray_tracing (hors scope)
						break;

					// SPIR-V : capacités Vulkan complètes
					case NkSLTarget::NK_SLTarget_SPIRV:
						caps.tessellation = true;
						caps.geometryShaders = true;
						caps.computeAtomics = true;
						caps.meshShaders = true;	// Vulkan 1.2+ avec extension
						caps.rayTracing = true;		// KHR_ray_tracing
						caps.bindless = true;		// VK_EXT_descriptor_indexing
						caps.waveIntrinsics = true; // KHR_shader_subgroup
						caps.int64Ops = true;
						caps.fp16Ops = true;
						caps.subpassInput = true;
						caps.pushConstants = true;
						caps.drawParams = true;
						caps.specializationConst = true;
						break;

					// HLSL DX11 : SM5, fxc, pas de wave/mesh/RT
					case NkSLTarget::NK_SLTarget_HLSL_DX11:
						caps.tessellation = true;
						caps.geometryShaders = true;
						caps.computeAtomics = true;
						caps.meshShaders = false;	 // SM6.5+ seulement
						caps.rayTracing = false;	 // SM6.3+ (DXR) seulement
						caps.bindless = false;		 // SM6.6 seulement
						caps.waveIntrinsics = false; // SM6.0+ seulement
						caps.int64Ops = false;
						caps.fp16Ops = false;
						caps.rootSignature = false;
						caps.bindlessHeapSM66 = false;
						break;

					// HLSL DX12 : SM6+, capacités selon la version du SM
					case NkSLTarget::NK_SLTarget_HLSL_DX12:
						caps.tessellation = true;
						caps.geometryShaders = true;
						caps.computeAtomics = true;
						caps.waveIntrinsics = (hlslSM >= 60); // SM6.0+
						caps.rayTracing = (hlslSM >= 63);	  // SM6.3+ (DXR)
						caps.meshShaders = (hlslSM >= 65);	  // SM6.5+
						caps.bindless = (hlslSM >= 66);		  // SM6.6+
						caps.bindlessHeapSM66 = (hlslSM >= 66);
						caps.int64Ops = (hlslSM >= 60);
						caps.fp16Ops = (hlslSM >= 62); // SM6.2+
						caps.rootSignature = true;
						caps.variableRateShading = (hlslSM >= 64); // SM6.4+ (VRS)
						break;

					// MSL : Metal
					case NkSLTarget::NK_SLTarget_MSL:
					case NkSLTarget::NK_SLTarget_MSL_SPIRV_Cross:
						caps.tessellation = false;	  // pas de tessellation native < Metal 3
						caps.geometryShaders = false; // pas de geometry shaders Metal
						caps.computeAtomics = true;
						caps.meshShaders = true;	// Metal 3 mesh shaders
						caps.rayTracing = true;		// Metal ray tracing (A14+/M1+)
						caps.bindless = true;		// Argument buffers Tier 2
						caps.waveIntrinsics = true; // SIMD-group operations
						caps.fp16Ops = true;
						break;

					default:
						break;
				}
				return caps;
			}

			/**
			 * @fn ForHLSLDX12
			 * @brief Les capacités HLSL DX12 pour un modèle de nuanceur précis.
			 * @param shaderModel Le modèle × 10 (60 = SM 6.0, 66 = SM 6.6).
			 * @return ForTarget(NK_SLTarget_HLSL_DX12, shaderModel).
			 */
			static NkSLFeatureCaps ForHLSLDX12(uint32 shaderModel) {
				return ForTarget(NkSLTarget::NK_SLTarget_HLSL_DX12, shaderModel);
			}
	};

	// =============================================================================
	// Mesh shader
	// =============================================================================
	/**
	 * @struct NkSLMeshShaderLayout
	 * @brief La forme d'un nuanceur de maillage : sommets et primitives au plus, topologie, taille de groupe.
	 * @ingroup NKSL
	 */
	struct NkSLMeshShaderLayout {
			uint32 maxVertices = 128; ///< Nombre maximal de sommets émis.
			uint32 maxPrimitives = 128; ///< Nombre maximal de primitives émises.
			NkString topology = "triangle"; ///< Topologie de sortie.
			uint32 groupSizeX = 128; ///< Taille du groupe en x.
			uint32 groupSizeY = 1; ///< Taille du groupe en y.
			uint32 groupSizeZ = 1; ///< Taille du groupe en z.
	};

	/**
	 * @fn GenerateMeshShaderHLSL
	 * @brief Écrit un nuanceur de maillage HLSL (SM 6.5 et plus) autour d'un corps donné.
	 * @param meshEntrySource Le corps de la fonction d'entrée, en HLSL, recopié tel quel.
	 * @param layout          Taille de groupe, topologie, sommets et primitives au plus.
	 * @param opts            Les options de compilation (non lues aujourd'hui).
	 * @return Le texte HLSL : structures MeshVertex et MeshPrimitive, attributs, main et SetMeshOutputCounts.
	 */
	NkString GenerateMeshShaderHLSL(const NkString &meshEntrySource, const NkSLMeshShaderLayout &layout,
									const NkSLCompileOptions &opts);

	/**
	 * @fn GenerateMeshShaderMSL
	 * @brief Écrit un nuanceur de maillage Metal 3 autour d'un corps donné.
	 * @param meshEntrySource Le corps de la fonction d'entrée, en MSL, recopié tel quel.
	 * @param layout          Taille de groupe, topologie (triangle, sinon ligne), sommets et primitives au plus.
	 * @param opts            Les options de compilation (non lues aujourd'hui).
	 * @return Le texte MSL.
	 */
	NkString GenerateMeshShaderMSL(const NkString &meshEntrySource, const NkSLMeshShaderLayout &layout,
								   const NkSLCompileOptions &opts);

	// =============================================================================
	// Tessellation (DX12 SM6 utilise le même mécanisme que DX11)
	// =============================================================================
	/**
	 * @struct NkSLTessLayout
	 * @brief La forme d'une tessellation HLSL : domaine, partition, topologie, points de contrôle, facteur.
	 * @ingroup NKSL
	 */
	struct NkSLTessLayout {
			NkString domain = "tri"; ///< Domaine de tessellation.
			NkString partitioning = "fractional_even"; ///< Mode de partition.
			NkString outputTopology = "triangle_cw"; ///< Topologie de sortie.
			uint32 outputControlPoints = 3; ///< Nombre de points de contrôle en sortie.
			NkString patchConstantFunc = "PatchConstantFunc"; ///< Nom de la fonction de constantes de patch.
			float defaultTessFactor = 4.0f; ///< Facteur de tessellation par défaut.
	};

	/**
	 * @fn GenerateTessControlHLSL
	 * @brief Écrit un nuanceur de coque (hull) HLSL et sa fonction de constantes de patch.
	 * @param source Le code HLSL ajouté dans le corps, recopié tel quel.
	 * @param layout Domaine, partition, topologie, points de contrôle, nom de la fonction de patch, facteur par
	 *               défaut (écrit dans toutes les arêtes et l'intérieur).
	 * @param opts   Les options de compilation (non lues aujourd'hui).
	 * @return Le texte HLSL.
	 */
	NkString GenerateTessControlHLSL(const NkString &source, const NkSLTessLayout &layout,
									 const NkSLCompileOptions &opts);

	/**
	 * @fn GenerateTessEvalHLSL
	 * @brief Écrit un nuanceur de domaine HLSL autour d'un corps donné.
	 * @param source Le code HLSL ajouté dans le corps, recopié tel quel.
	 * @param layout Le domaine (« tri » : coordonnées float3, sinon float2) et les points de contrôle.
	 * @param opts   Les options de compilation (non lues aujourd'hui).
	 * @return Le texte HLSL.
	 */
	NkString GenerateTessEvalHLSL(const NkString &source, const NkSLTessLayout &layout, const NkSLCompileOptions &opts);

	// =============================================================================
	// Ray tracing
	// =============================================================================
	/**
	 * @struct NkSLRayTracingConfig
	 * @brief Réglages du lancer de rayons : profondeur de récursion, lancer en ligne.
	 * @ingroup NKSL
	 * @note Aucun générateur ne lit encore cette structure.
	 */
	struct NkSLRayTracingConfig {
			uint32 maxRecursionDepth = 1; ///< Profondeur maximale de récursion des rayons.
			bool useInlineRT = false; ///< Vrai : lancer de rayons en ligne (requêtes de rayon).
	};

	/**
	 * @fn GenerateRayGenHLSL
	 * @brief Écrit un nuanceur de génération de rayons DXR ([shader("raygeneration")]) autour d'un corps.
	 * @param src  Le corps HLSL, recopié tel quel.
	 * @param opts Les options de compilation (non lues aujourd'hui).
	 * @return Le texte HLSL.
	 */
	NkString GenerateRayGenHLSL(const NkString &src, const NkSLCompileOptions &opts);
	/**
	 * @fn GenerateClosestHitHLSL
	 * @brief Écrit un nuanceur d'impact le plus proche DXR ([shader("closesthit")]) autour d'un corps.
	 * @param src  Le corps HLSL, recopié tel quel.
	 * @param opts Les options de compilation (non lues aujourd'hui).
	 * @return Le texte HLSL.
	 */
	NkString GenerateClosestHitHLSL(const NkString &src, const NkSLCompileOptions &opts);
	/**
	 * @fn GenerateMissHLSL
	 * @brief Écrit un nuanceur d'échec DXR ([shader("miss")]) autour d'un corps.
	 * @param src  Le corps HLSL, recopié tel quel.
	 * @param opts Les options de compilation (non lues aujourd'hui).
	 * @return Le texte HLSL.
	 */
	NkString GenerateMissHLSL(const NkString &src, const NkSLCompileOptions &opts);
	/**
	 * @fn GenerateAnyHitHLSL
	 * @brief Écrit un nuanceur d'impact quelconque DXR ([shader("anyhit")]) autour d'un corps.
	 * @param src  Le corps HLSL, recopié tel quel.
	 * @param opts Les options de compilation (non lues aujourd'hui).
	 * @return Le texte HLSL.
	 */
	NkString GenerateAnyHitHLSL(const NkString &src, const NkSLCompileOptions &opts);

	// =============================================================================
	// Bindless
	// =============================================================================
	/**
	 * @struct NkSLBindlessConfig
	 * @brief Réglages de l'accès sans liaison (bindless) : tas SM 6.6, tampons d'arguments Metal, descripteurs au plus.
	 * @ingroup NKSL
	 * @note Seul maxDescriptors est lu aujourd'hui (par GenerateBindlessMSL).
	 */
	struct NkSLBindlessConfig {
			bool useSM66Heap = true; ///< Vrai : tas de descripteurs du modèle de shader 6.6.
			bool useArgumentBuffers = true; ///< Vrai : tampons d'arguments.
			uint32 maxDescriptors = 1000000; ///< Nombre maximal de descripteurs.
	};

	/**
	 * @fn GenerateBindlessHLSL
	 * @brief Écrit l'en-tête HLSL d'accès sans liaison (SM 6.6, ResourceDescriptorHeap).
	 * @param cfg Les réglages (non lus aujourd'hui).
	 * @return Le texte HLSL : constantes poussées des indices et macros NK_BINDLESS_TEX, _TEX3D, _CUBE, _RWTEX,
	 *         _BUF, _RWBUF.
	 */
	NkString GenerateBindlessHLSL(const NkSLBindlessConfig &cfg);
	/**
	 * @fn GenerateBindlessMSL
	 * @brief Écrit l'en-tête MSL d'accès sans liaison (tampons d'arguments, niveau 2).
	 * @param cfg Les réglages : maxDescriptors donne la taille des tableaux de ressources.
	 * @return Le texte MSL.
	 */
	NkString GenerateBindlessMSL(const NkSLBindlessConfig &cfg);

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLFEATURES_H__
