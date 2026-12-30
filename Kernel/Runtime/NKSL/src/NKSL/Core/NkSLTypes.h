/**
 * @file NkSLTypes.h
 * @brief Les types communs de NkSL (version 4.0) : cibles, étages, types de base, options, résultats, réflexion.
 * @ingroup NKSL
 *
 *          NkSL est un langage de nuanceurs multiplateforme qui se compile vers :
 *            - GLSL 4.30 et plus (OpenGL) ;
 *            - GLSL Vulkan 4.50 et plus (layout(set=N) obligatoire, extensions Vulkan) ;
 *            - SPIR-V 1.0 et plus (Vulkan), par glslang embarqué ;
 *            - HLSL SM 5 (DX11, registres classiques, compatible fxc) ;
 *            - HLSL SM 6 (DX12, space N, opérations de vague, sans liaison SM 6.6, dxc) ;
 *            - MSL 2.0 et plus (Metal), natif ou par SPIRV-Cross embarqué ;
 *            - C++ (rendu logiciel).
 *
 *          Version 4.0 : NK_SLTarget_GLSL_Vulkan ; NK_SLTarget_HLSL_DX11 (SM 5, renommé) ; NK_SLTarget_HLSL_DX12 (SM 6 et plus)
 *          ; NK_SLTarget_HLSL reste un alias de NK_SLTarget_HLSL_DX11. Dépendances embarquées en sous-modules git, aucune
 *          dépendance système : glslang (https://github.com/KhronosGroup/glslang) et SPIRV-Cross
 *          (https://github.com/KhronosGroup/SPIRV-Cross).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSLTYPES_H__
#define __NKENTSEU_NKSL_NKSLTYPES_H__
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {

	// =============================================================================
	// Cible de compilation
	//
	// GLSL vs GLSL_VULKAN :
	//   NK_SLTarget_GLSL        → OpenGL 4.30+. Bindings aplatis (pas de set=).
	//                    Émet #version 430 core.
	//   NK_SLTarget_GLSL_Vulkan → Vulkan GLSL 4.50+. layout(set=N, binding=M) obligatoire.
	//                    Émet #version 450 + #extension GL_KHR_vulkan_glsl : require.
	//                    Destiné à être compilé en SPIR-V via glslang.
	//                    Supporte gl_BaseVertex/Instance, subpassInput, etc.
	//
	// HLSL_DX11 vs HLSL_DX12 :
	//   NK_SLTarget_HLSL_DX11   → Shader Model 5.0. register(bN/tN/sN/uN). cbuffer/tbuffer.
	//                    Compatible fxc.exe et d3dcompiler_47.dll.
	//   NK_SLTarget_HLSL_DX12   → Shader Model 6.0+. register(bN, spaceM). Nouveau pragma
	//                    RootSignature inline. Wave Intrinsics (SM6.0+).
	//                    Mesh/Task shaders (SM6.5). Raytracing (SM6.3).
	//                    ResourceDescriptorHeap/SamplerDescriptorHeap (SM6.6).
	//                    Compilé avec dxc.exe (DirectXShaderCompiler).
	// =============================================================================
	/**
	 * @enum NkSLTarget
	 * @brief Les cibles de compilation de NkSL.
	 * @ingroup NKSL
	 * @note NK_SLTarget_HLSL est un alias de NK_SLTarget_HLSL_DX11, gardé pour la compatibilité (à éviter dans le code
	 * neuf).
	 */
	enum class NkSLTarget : uint32 {
		NK_SLTarget_GLSL,			 ///< OpenGL 4.30+      (bindings aplatis)
		NK_SLTarget_GLSL_Vulkan,	 ///< Vulkan GLSL 4.50+ (layout set+binding)    ← NOUVEAU
		NK_SLTarget_SPIRV,			 ///< Vulkan SPIR-V binaire
		NK_SLTarget_HLSL_DX11,		 ///< DirectX 11  SM5   (fxc, register classiques)
		NK_SLTarget_HLSL_DX12,		 ///< DirectX 12  SM6+  (dxc, space N, wave ops)  ← NOUVEAU
		NK_SLTarget_MSL,			 ///< Metal 2.0+        (génération native AST)
		NK_SLTarget_MSL_SPIRV_Cross, ///< Metal via SPIRV-Cross
		NK_SLTarget_Cplusplus,		 ///< Software rasterizer (C++ généré)
		NK_SLTarget_Bytecode,		 ///< Software rasterizer (bytecode NkSL exécuté par NkSLVM) ← NOUVEAU
		NK_SLTarget_Count, ///< Nombre de cibles ; ce n'en est pas une.

		/// @brief Alias de rétrocompatibilité (ne pas utiliser dans le nouveau code)
		NK_SLTarget_HLSL = NK_SLTarget_HLSL_DX11,
	};

	/**
	 * @fn NkSLTargetName
	 * @brief Le nom lisible d'une cible, pour les journaux.
	 * @param t La cible.
	 * @return Le nom (« GLSL », « Bytecode(NkSLVM) »...) ; « Unknown » hors de l'énumération.
	 */
	inline const char *NkSLTargetName(NkSLTarget t) {
		switch (t) {
			case NkSLTarget::NK_SLTarget_GLSL:
				return "GLSL-OpenGL";
			case NkSLTarget::NK_SLTarget_GLSL_Vulkan:
				return "GLSL-Vulkan";
			case NkSLTarget::NK_SLTarget_SPIRV:
				return "SPIR-V";
			case NkSLTarget::NK_SLTarget_HLSL_DX11:
				return "HLSL-DX11(SM5)";
			case NkSLTarget::NK_SLTarget_HLSL_DX12:
				return "HLSL-DX12(SM6)";
			case NkSLTarget::NK_SLTarget_MSL:
				return "MSL";
			case NkSLTarget::NK_SLTarget_MSL_SPIRV_Cross:
				return "MSL(SPIRV-Cross)";
			case NkSLTarget::NK_SLTarget_Cplusplus:
				return "C++";
			case NkSLTarget::NK_SLTarget_Bytecode:
				return "Bytecode(NkSLVM)";
			default:
				return "Unknown";
		}
	}

	/**
	 * @fn NkSLTargetIsGLSL
	 * @brief Indique si la cible produit du GLSL.
	 * @param t La cible.
	 * @return true pour NK_SLTarget_GLSL et NK_SLTarget_GLSL_Vulkan.
	 */
	inline bool NkSLTargetIsGLSL(NkSLTarget t) {
		return t == NkSLTarget::NK_SLTarget_GLSL || t == NkSLTarget::NK_SLTarget_GLSL_Vulkan;
	}

	/**
	 * @fn NkSLTargetIsHLSL
	 * @brief Indique si la cible produit du HLSL.
	 * @param t La cible.
	 * @return true pour NK_SLTarget_HLSL_DX11 et NK_SLTarget_HLSL_DX12.
	 */
	inline bool NkSLTargetIsHLSL(NkSLTarget t) {
		return t == NkSLTarget::NK_SLTarget_HLSL_DX11 || t == NkSLTarget::NK_SLTarget_HLSL_DX12;
	}

	/**
	 * @fn NkSLTargetIsMSL
	 * @brief Indique si la cible produit du MSL.
	 * @param t La cible.
	 * @return true pour NK_SLTarget_MSL et NK_SLTarget_MSL_SPIRV_Cross.
	 */
	inline bool NkSLTargetIsMSL(NkSLTarget t) {
		return t == NkSLTarget::NK_SLTarget_MSL || t == NkSLTarget::NK_SLTarget_MSL_SPIRV_Cross;
	}

	/**
	 * @fn NkSLTargetIsVulkan
	 * @brief Indique si la cible vise Vulkan.
	 * @param t La cible.
	 * @return true pour NK_SLTarget_GLSL_Vulkan et NK_SLTarget_SPIRV.
	 */
	inline bool NkSLTargetIsVulkan(NkSLTarget t) {
		return t == NkSLTarget::NK_SLTarget_GLSL_Vulkan || t == NkSLTarget::NK_SLTarget_SPIRV;
	}

	// =============================================================================
	// Stage de shader : enum CANONIQUE et UNIQUE (bitmask).
	// Unifie les anciens NkSLStage (séquentiel) et NkShaderStage (RHI). NKRHI en
	// porte le nom historique via `using NkShaderStage = NkSLStage;` (NkTypes.h)
	// pas de duplication, pas de couplage inverse (NKRHI dépend de NKSL).
	// =============================================================================
	/**
	 * @enum NkSLStage
	 * @brief L'étage d'un nuanceur, en drapeaux combinables (un bit par étage).
	 * @ingroup NKSL
	 * @note Énumération unique : NKRHI la nomme NkShaderStage (using, dans NkTypes.h), sans copie.
	 */
	enum class NkSLStage : uint32 {
		NK_SLStage_Vertex = 1 << 0, ///< Étage des sommets.
		NK_SLStage_Fragment = 1 << 1, ///< Pixel
		NK_SLStage_Geometry = 1 << 2, ///< Étage de géométrie.
		NK_SLStage_Tess_Ctrl = 1 << 3, ///< Étage de contrôle de la tessellation.
		NK_SLStage_Tess_Control = NK_SLStage_Tess_Ctrl, ///< alias (compat ancien NkSLStage)
		NK_SLStage_Tess_Eval = 1 << 4, ///< Étage d'évaluation de la tessellation.
		NK_SLStage_Compute = 1 << 5, ///< Étage de calcul.
		NK_SLStage_Mesh = 1 << 6, ///< Mesh shaders (DX12/Vulkan 1.2+/Metal 3)
		NK_SLStage_Task = 1 << 7, ///< Amplification / Task
		NK_SLStage_All_Graphics = ///< Tous les étages graphiques.
			NK_SLStage_Vertex | NK_SLStage_Fragment | NK_SLStage_Geometry | NK_SLStage_Tess_Ctrl | NK_SLStage_Tess_Eval,
		/// @brief Tous les étages.
		NK_SLStage_All = NK_SLStage_All_Graphics | NK_SLStage_Compute | NK_SLStage_Mesh | NK_SLStage_Task
	};

	// ── Opérateurs bitmask (étage = flags) ───────────────────────────────────
	/**
	 * @fn operator|
	 * @brief L'union de deux ensembles d'étages.
	 * @param a Premier ensemble.
	 * @param b Second ensemble.
	 * @return Les étages présents dans a ou dans b.
	 */
	inline NkSLStage operator|(NkSLStage a, NkSLStage b) {
		return static_cast<NkSLStage>(static_cast<uint32>(a) | static_cast<uint32>(b));
	}

	/**
	 * @fn operator&
	 * @brief L'intersection de deux ensembles d'étages.
	 * @param a Premier ensemble.
	 * @param b Second ensemble.
	 * @return Les étages présents dans a et dans b.
	 */
	inline NkSLStage operator&(NkSLStage a, NkSLStage b) {
		return static_cast<NkSLStage>(static_cast<uint32>(a) & static_cast<uint32>(b));
	}

	/**
	 * @fn operator~
	 * @brief Le complément d'un ensemble d'étages (sur les 32 bits).
	 * @param a L'ensemble.
	 * @return Tous les bits absents de a.
	 */
	inline NkSLStage operator~(NkSLStage a) {
		return static_cast<NkSLStage>(~static_cast<uint32>(a));
	}

	/**
	 * @fn operator|=
	 * @brief Ajoute des étages à un ensemble.
	 * @param a L'ensemble modifié.
	 * @param b Les étages ajoutés.
	 * @return a, après l'ajout.
	 */
	inline NkSLStage &operator|=(NkSLStage &a, NkSLStage b) {
		a = a | b;
		return a;
	}

	/**
	 * @fn operator&=
	 * @brief Ne garde d'un ensemble que les étages communs avec un autre.
	 * @param a L'ensemble modifié.
	 * @param b Les étages gardés.
	 * @return a, après l'intersection.
	 */
	inline NkSLStage &operator&=(NkSLStage &a, NkSLStage b) {
		a = a & b;
		return a;
	}

	/**
	 * @fn NkSLStageHas
	 * @brief Indique si un ensemble contient un étage.
	 * @param flags L'ensemble.
	 * @param s     L'étage (ou un ensemble).
	 * @return true s'il y a au moins un bit commun.
	 */
	inline bool NkSLStageHas(NkSLStage flags, NkSLStage s) {
		return (static_cast<uint32>(flags) & static_cast<uint32>(s)) != 0u;
	}

	/**
	 * @fn NkSLStageToString
	 * @brief Le texte d'un ensemble d'étages, combinaisons comprises.
	 * @param s L'ensemble.
	 * @return Les noms séparés par « | » (« VERTEX|FRAGMENT ») ; « NONE » pour l'ensemble vide.
	 */
	inline NkString NkSLStageToString(NkSLStage s) {
		const uint32 v = static_cast<uint32>(s);
		NkString out;

		struct Bit {
				NkSLStage flag;
				const char *name;
		};

		static const Bit kBits[] = {
			{NkSLStage::NK_SLStage_Vertex, "VERTEX"},		{NkSLStage::NK_SLStage_Fragment, "FRAGMENT"},
			{NkSLStage::NK_SLStage_Geometry, "GEOMETRY"},	{NkSLStage::NK_SLStage_Tess_Ctrl, "TESS_CTRL"},
			{NkSLStage::NK_SLStage_Tess_Eval, "TESS_EVAL"}, {NkSLStage::NK_SLStage_Compute, "COMPUTE"},
			{NkSLStage::NK_SLStage_Mesh, "MESH"},			{NkSLStage::NK_SLStage_Task, "TASK"},
		};
		for (const Bit &b : kBits) {
			if (v & static_cast<uint32>(b.flag)) {
				if (!out.Empty())
					out += "|";
				out += b.name;
			}
		}
		if (out.Empty())
			out = "NONE";
		return out;
	}

	/**
	 * @fn NkSLStageName
	 * @brief Le nom en minuscules d'un étage seul.
	 * @param s L'étage (un seul bit).
	 * @return « vertex », « fragment », « geometry », « tess_control », « tess_eval » ou « compute » ;
	 *         « unknown » pour mesh, task ou une combinaison (voir NkSLStageToString).
	 */
	inline const char *NkSLStageName(NkSLStage s) {
		switch (s) {
			case NkSLStage::NK_SLStage_Vertex:
				return "vertex";
			case NkSLStage::NK_SLStage_Fragment:
				return "fragment";
			case NkSLStage::NK_SLStage_Geometry:
				return "geometry";
			case NkSLStage::NK_SLStage_Tess_Control:
				return "tess_control";
			case NkSLStage::NK_SLStage_Tess_Eval:
				return "tess_eval";
			case NkSLStage::NK_SLStage_Compute:
				return "compute";
			default:
				return "unknown";
		}
	}

	// =============================================================================
	// Types NkSL (identiques à GLSL standard)
	// =============================================================================
	/**
	 * @enum NkSLBaseType
	 * @brief Les types de base du langage, les mêmes qu'en GLSL (scalaires, vecteurs, matrices, échantillonneurs,
	 *        images), plus half et les types du lancer de rayons en ligne.
	 * @ingroup NKSL
	 */
	enum class NkSLBaseType : uint32 {
		NK_SLBaseType_Void, ///< Type void.
		NK_SLBaseType_Bool, ///< Type `bool`.
		NK_SLBaseType_Int, ///< Type `int`.
		NK_SLBaseType_Ivec2, ///< Type `ivec2`.
		NK_SLBaseType_Ivec3, ///< Type `ivec3`.
		NK_SLBaseType_Ivec4, ///< Type `ivec4`.
		NK_SLBaseType_Uint, ///< Type `uint`.
		NK_SLBaseType_Uvec2, ///< Type `uvec2`.
		NK_SLBaseType_Uvec3, ///< Type `uvec3`.
		NK_SLBaseType_Uvec4, ///< Type `uvec4`.
		NK_SLBaseType_Float, ///< Type `float`.
		NK_SLBaseType_Vec2, ///< Type `vec2`.
		NK_SLBaseType_Vec3, ///< Type `vec3`.
		NK_SLBaseType_Vec4, ///< Type `vec4`.
		NK_SLBaseType_Double, ///< Type `double`.
		NK_SLBaseType_Dvec2, ///< Type `dvec2`.
		NK_SLBaseType_Dvec3, ///< Type `dvec3`.
		NK_SLBaseType_Dvec4, ///< Type `dvec4`.
		NK_SLBaseType_Mat2, ///< Type `mat2`.
		NK_SLBaseType_Mat3, ///< Type `mat3`.
		NK_SLBaseType_Mat4, ///< Type `mat4`.
		NK_SLBaseType_Mat2x3, ///< Type `mat2x3`.
		NK_SLBaseType_Mat2x4, ///< Type `mat2x4`.
		NK_SLBaseType_Mat3x2, ///< Type `mat3x2`.
		NK_SLBaseType_Mat3x4, ///< Type `mat3x4`.
		NK_SLBaseType_Mat4x2, ///< Type `mat4x2`.
		NK_SLBaseType_Mat4x3, ///< Type `mat4x3`.
		NK_SLBaseType_Dmat2, ///< Type `dmat2`.
		NK_SLBaseType_Dmat3, ///< Type `dmat3`.
		NK_SLBaseType_Dmat4, ///< Type `dmat4`.
		/// @brief Samplers
		NK_SLBaseType_Sampler_2D,
		NK_SLBaseType_Sampler_2D_Shadow, ///< Type `sampler2DShadow`.
		NK_SLBaseType_Sampler_2D_Array, ///< Type `sampler2DArray`.
		NK_SLBaseType_Sampler_2D_Array_Shadow, ///< Type `sampler2DArrayShadow`.
		NK_SLBaseType_Sampler_Cube, ///< Type `samplerCube`.
		NK_SLBaseType_Sampler_Cube_Shadow, ///< Type `samplerCubeShadow`.
		NK_SLBaseType_Sampler_3D, ///< Type `sampler3D`.
		NK_SLBaseType_Isampler_2D, ///< Type `isampler2D`.
		NK_SLBaseType_Usampler_2D, ///< Type `usampler2D`.
		/// @brief --- Samplers additionnels (toutes dimensionalites). DOIVENT rester
		///     contigus avec les precedents : NkSLTypeIsSampler() teste une plage.
		NK_SLBaseType_Sampler_1D,
		NK_SLBaseType_Sampler_1D_Array, ///< Type `sampler1DArray`.
		NK_SLBaseType_Sampler_Cube_Array, ///< Type `samplerCubeArray`.
		NK_SLBaseType_Sampler_Cube_Array_Shadow, ///< Type `samplerCubeArrayShadow`.
		NK_SLBaseType_Sampler_2_Dms, ///< Type `sampler2DMS`.
		NK_SLBaseType_Isampler_1D, ///< Type `isampler1D`.
		NK_SLBaseType_Usampler_1D, ///< Type `usampler1D`.
		NK_SLBaseType_Isampler_3D, ///< Type `isampler3D`.
		NK_SLBaseType_Usampler_3D, ///< Type `usampler3D`.
		NK_SLBaseType_Isampler_Cube, ///< Type `isamplerCube`.
		NK_SLBaseType_Usampler_Cube, ///< Type `usamplerCube`.
		NK_SLBaseType_Isampler_2D_Array, ///< Type `isampler2DArray`.
		NK_SLBaseType_Usampler_2D_Array, ///< Type `usampler2DArray`.
		NK_SLBaseType_Isampler_Cube_Array, ///< Type `isamplerCubeArray`.
		/// @brief Type `usamplerCubeArray`.
		NK_SLBaseType_Usampler_Cube_Array, // <- dernier sampler
		/// @brief Storage images (DOIVENT rester contigus : NkSLTypeIsImage() teste une plage)
		NK_SLBaseType_Image_2D,
		NK_SLBaseType_Iimage_2D, ///< Type `iimage2D`.
		NK_SLBaseType_Uimage_2D, ///< Type `uimage2D`.
		NK_SLBaseType_Image_1D, ///< Type `image1D`.
		NK_SLBaseType_Iimage_1D, ///< Type `iimage1D`.
		NK_SLBaseType_Uimage_1D, ///< Type `uimage1D`.
		NK_SLBaseType_Image_3D, ///< Type `image3D`.
		NK_SLBaseType_Iimage_3D, ///< Type `iimage3D`.
		NK_SLBaseType_Uimage_3D, ///< Type `uimage3D`.
		NK_SLBaseType_Image_Cube, ///< Type `imageCube`.
		NK_SLBaseType_Iimage_Cube, ///< Type `iimageCube`.
		NK_SLBaseType_Uimage_Cube, ///< Type `uimageCube`.
		NK_SLBaseType_Image_2D_Array, ///< Type `image2DArray`.
		NK_SLBaseType_Iimage_2D_Array, ///< Type `iimage2DArray`.
		/// @brief Type `uimage2DArray`.
		NK_SLBaseType_Uimage_2D_Array, // <- derniere image
		// Vulkan specifics
		NK_SLBaseType_Subpass_Input,	///< subpassInput (Vulkan input attachment)
		NK_SLBaseType_Subpass_Input_MS, ///< subpassInputMS (multisampled)
		/// @brief Struct / Array
		NK_SLBaseType_Struct,
		NK_SLBaseType_Array, ///< Tableau.
		NK_SLBaseType_Unknown, ///< Type inconnu ou non résolu.
		// =====================================================================
		// FP16 natif (2026-07-25) : AJOUT PUREMENT ADDITIF.
		// Placé en tout dernier (après NK_SLBaseType_Unknown) pour ne DÉCALER AUCUNE valeur
		// numérique existante de cet enum (les checks par plage ailleurs dans le
		// codebase : IsScalar/IsVector/IsMatrix/NkSLTypeIsSampler/NkSLTypeIsImage
		// comparent des bornes explicites (ex. <= NK_SLBaseType_Double, <= NK_SLBaseType_Dvec4) : les
		// décaler aurait pu inclure/exclure silencieusement d'autres types.
		// NK_SLBaseType_Half est donc traité par des `case` explicites partout où c'est
		// nécessaire, jamais par extension d'une plage existante.
		// Scalaire uniquement (pas de NK_HVEC2/3/4 dans cette passe) : suffisant
		// pour un kernel/shader utilisant `half` nativement (le cas d'usage
		// demandé). GLSL/GLSL-Vulkan → float16_t, SPIR-V → capacité Float16 (via
		// glslang, automatique depuis le texte GLSL-Vulkan), HLSL → half natif,
		// MSL → half natif. Taille 2 octets (voir NkSLBaseTypeSize).
		// =====================================================================
		NK_SLBaseType_Half, ///< Flottant de 16 bits (2 octets).
		// =====================================================================
		// (13/11/2026, plan RTX etape 2) LE LANCER DE RAYONS EN LIGNE -- additif, en tout dernier (aucune valeur ne
		// bouge) : `accelerationStructure` (une TLAS liee comme une ressource, @binding) et `rayQuery` (une requete
		// locale, opaque). GLSL Vulkan et SPIR-V seulement (GL_EXT_ray_query, SPIR-V 1.4) ; les autres cibles les
		// refusent avec un message clair (NkSLCompiler).
		// =====================================================================
		NK_SLBaseType_Accel_Struct, ///< Structure d'accélération (accelerationStructure), liée comme une ressource.
		NK_SLBaseType_Ray_Query ///< Type `rayQuery`.
	};

	/**
	 * @fn NkSLTypeIsRayQuery
	 * @brief Indique si le type sert au lancer de rayons en ligne.
	 * @param t Le type.
	 * @return true pour accelerationStructure et rayQuery.
	 */
	inline bool NkSLTypeIsRayQuery(NkSLBaseType t) {
		return t == NkSLBaseType::NK_SLBaseType_Accel_Struct || t == NkSLBaseType::NK_SLBaseType_Ray_Query;
	}

	/**
	 * @fn NkSLTypeIsSampler
	 * @brief Indique si le type est un échantillonneur de texture.
	 * @param t Le type.
	 * @return true de NK_SLBaseType_Sampler_2D à NK_SLBaseType_Usampler_Cube_Array (l'ordre de l'énumération compte).
	 */
	inline bool NkSLTypeIsSampler(NkSLBaseType t) {
		return t >= NkSLBaseType::NK_SLBaseType_Sampler_2D && t <= NkSLBaseType::NK_SLBaseType_Usampler_Cube_Array;
	}

	/**
	 * @fn NkSLTypeIsImage
	 * @brief Indique si le type est une image en lecture et écriture.
	 * @param t Le type.
	 * @return true de NK_SLBaseType_Image_2D à NK_SLBaseType_Uimage_2D_Array (l'ordre de l'énumération compte).
	 */
	inline bool NkSLTypeIsImage(NkSLBaseType t) {
		return t >= NkSLBaseType::NK_SLBaseType_Image_2D && t <= NkSLBaseType::NK_SLBaseType_Uimage_2D_Array;
	}

	/**
	 * @fn NkSLTypeIsMatrix
	 * @brief Indique si le type est une matrice.
	 * @param t Le type.
	 * @return true pour mat2, mat3, mat4 et les matrices rectangulaires matNxM.
	 */
	inline bool NkSLTypeIsMatrix(NkSLBaseType t) {
		return t == NkSLBaseType::NK_SLBaseType_Mat2 || t == NkSLBaseType::NK_SLBaseType_Mat3 ||
			   t == NkSLBaseType::NK_SLBaseType_Mat4 || t == NkSLBaseType::NK_SLBaseType_Mat2x3 ||
			   t == NkSLBaseType::NK_SLBaseType_Mat2x4 || t == NkSLBaseType::NK_SLBaseType_Mat3x2 ||
			   t == NkSLBaseType::NK_SLBaseType_Mat3x4 || t == NkSLBaseType::NK_SLBaseType_Mat4x2 ||
			   t == NkSLBaseType::NK_SLBaseType_Mat4x3;
	}

	// =============================================================================
	// Qualificateurs
	// =============================================================================
	/**
	 * @enum NkSLStorageQual
	 * @brief Le qualificatif de stockage d'une variable (in, out, uniform, buffer, push_constant, shared...).
	 * @ingroup NKSL
	 */
	enum class NkSLStorageQual : uint32 {
		NK_SLStorageQual_None, ///< Aucun qualificatif.
		NK_SLStorageQual_In, ///< Qualificatif `in`.
		NK_SLStorageQual_Out, ///< Qualificatif `out`.
		NK_SLStorageQual_Inout, ///< Qualificatif `inout`.
		NK_SLStorageQual_Uniform, ///< Qualificatif `uniform`.
		NK_SLStorageQual_Buffer, ///< Qualificatif `buffer`.
		NK_SLStorageQual_Push_Constant, ///< Qualificatif `push_constant`.
		NK_SLStorageQual_Shared, ///< Qualificatif `shared`.
		NK_SLStorageQual_Workgroup, ///< Qualificatif `workgroup`.
		NK_SLStorageQual_Input_Attachment, ///< Vulkan subpassInput
	};

	/**
	 * @enum NkSLInterpolation
	 * @brief L'interpolation d'une variable entre étages : lisse, plate ou sans perspective.
	 * @ingroup NKSL
	 */
	enum class NkSLInterpolation : uint32 {
		NK_SLInterpolation_Smooth, ///< Interpolation en perspective.
		NK_SLInterpolation_Flat, ///< Sans interpolation.
		NK_SLInterpolation_Noperspective, ///< Interpolation linéaire à l'écran.
	};

	/**
	 * @enum NkSLPrecision
	 * @brief Le qualificatif de précision GLSL (lowp, mediump, highp), ou aucun.
	 * @ingroup NKSL
	 */
	enum class NkSLPrecision : uint32 {
		NK_SLPrecision_None, ///< Précision non précisée.
		NK_SLPrecision_Lowp, ///< Précision basse.
		NK_SLPrecision_Mediump, ///< Précision moyenne.
		NK_SLPrecision_Highp ///< Précision haute.
	};

	// =============================================================================
	// Métadonnées de binding
	// =============================================================================
	/**
	 * @struct NkSLBinding
	 * @brief Les métadonnées de liaison d'une déclaration (@binding, @location...) ; -1 = non précisé.
	 * @ingroup NKSL
	 */
	struct NkSLBinding {
			int32 set = 0; ///< Jeu de descripteurs.
			int32 binding = -1; ///< Numéro de liaison (-1 : non précisé).
			int32 location = -1; ///< Emplacement (-1 : non précisé).
			int32 offset = -1; ///< Décalage en octets (-1 : non précisé).
			int32 inputAttachment = -1; ///< subpass input index (Vulkan)
			/// @brief Format d'une storage image : "r32f", "rgba8", "rgba16f", "rgba32f"...
			/// Vide si non applicable. Requis pour les images en écriture (GLSL).
			NkString imageFormat;

			/**
			 * @fn HasBinding
			 * @brief Indique si une liaison a été précisée.
			 * @return true si binding est positif ou nul.
			 */
			bool HasBinding() const {
				return binding >= 0;
			}

			/**
			 * @fn HasLocation
			 * @brief Indique si une location a été précisée.
			 * @return true si location est positive ou nulle.
			 */
			bool HasLocation() const {
				return location >= 0;
			}

			/**
			 * @fn HasSet
			 * @brief Indique si un ensemble (set) est donné.
			 * @return true si set est positif ou nul ; set vaut 0 par défaut, donc vrai sauf valeur négative.
			 */
			bool HasSet() const {
				return set >= 0;
			}

			/**
			 * @fn HasInputAttachment
			 * @brief Indique si la variable est une pièce jointe d'entrée Vulkan (subpassInput).
			 * @return true si inputAttachment est positif ou nul.
			 */
			bool HasInputAttachment() const {
				return inputAttachment >= 0;
			}

			/**
			 * @fn HasImageFormat
			 * @brief Indique si un format d'image de stockage est donné.
			 * @return true si imageFormat n'est pas vide.
			 */
			bool HasImageFormat() const {
				return !imageFormat.Empty();
			}
	};

	// =============================================================================
	// Résultat de compilation
	// =============================================================================
	/**
	 * @struct NkSLCompileError
	 * @brief Un diagnostic de compilation : position, fichier, message, et s'il est bloquant.
	 * @ingroup NKSL
	 * @note Sert aussi aux avertissements (isFatal = false).
	 */
	struct NkSLCompileError {
			uint32 line = 0; ///< Ligne de l'erreur.
			uint32 column = 0; ///< Colonne de l'erreur.
			NkString file; ///< Fichier de l'erreur.
			NkString message; ///< Message.
			bool isFatal = true; ///< Vrai : l'erreur arrête la compilation.
	};

	/**
	 * @struct NkSLCompileResult
	 * @brief Le résultat d'une compilation : succès, texte ou octets produits, diagnostics, cible et étage.
	 * @ingroup NKSL
	 */
	struct NkSLCompileResult {
			bool success = false; ///< Vrai si la compilation a réussi.
			NkVector<uint8> bytecode; ///< Résultat binaire, pour les cibles qui en produisent un.
			NkString source; ///< Résultat en texte, pour les cibles qui en produisent un.
			NkVector<NkSLCompileError> errors; ///< Erreurs.
			NkVector<NkSLCompileError> warnings; ///< Avertissements.
			NkSLTarget target = NkSLTarget::NK_SLTarget_GLSL; ///< Cible compilée.
			NkSLStage stage = NkSLStage::NK_SLStage_Vertex; ///< Étage compilé.

			/**
			 * @fn IsText
			 * @brief Indique si le résultat est du texte (source) plutôt que des octets (bytecode).
			 * @return false pour SPIR-V seulement, true pour toutes les autres cibles.
			 */
			bool IsText() const {
				return target != NkSLTarget::NK_SLTarget_SPIRV;
			}

			/**
			 * @fn GetSource
			 * @brief Le texte produit, en chaîne C.
			 * @return source.CStr(), valide tant que le résultat vit et que source ne change pas.
			 */
			const char *GetSource() const {
				return source.CStr();
			}

			/**
			 * @fn AddError
			 * @brief Ajoute une erreur.
			 * @param line  La ligne dans le texte du nuanceur.
			 * @param msg   Le message.
			 * @param fatal true (défaut) : success passe à false ; false : l'erreur est notée sans faire échouer.
			 */
			void AddError(uint32 line, const NkString &msg, bool fatal = true) {
				errors.PushBack({line, 0, "", msg, fatal});
				if (fatal)
					success = false;
			}

			/**
			 * @fn AddWarning
			 * @brief Ajoute un avertissement ; success ne change pas.
			 * @param line La ligne dans le texte du nuanceur.
			 * @param msg  Le message.
			 */
			void AddWarning(uint32 line, const NkString &msg) {
				warnings.PushBack({line, 0, "", msg, false});
			}
	};

	// =============================================================================
	// Options de compilation
	// =============================================================================
	/**
	 * @struct NkSLCompileOptions
	 * @brief Les options de compilation : versions visées, liaisons, débogage, réglages par cible.
	 * @ingroup NKSL
	 */
	struct NkSLCompileOptions {
			// Versions
			uint32 glslVersion = 430;		///< OpenGL : #version 430 core
			uint32 glslVulkanVersion = 450; ///< Vulkan : #version 450
			uint32 vulkanVersion = 100;		///< spv 1.0
			/// @brief (10/11/2026, plan RTX etape 0) LA VERSION SPIR-V, choisie PAR NUANCEUR : 100 = 1.0 (le
			/// defaut, inchange pour tous), 103 / 104 / 105 / 106. 104 est celle de rayQuery
			/// (GL_EXT_ray_query). Lue par NkSLCompiler::GLSLtoSPIRVGlslang ; le client Vulkan suit
			/// (1.0 pour 1.0, 1.1 pour 1.3 et 1.4, 1.2 pour 1.5, 1.3 pour 1.6).
			uint32 spirvVersion = 100;
			bool glslEs = false; ///< Vrai : GLSL ES.

			/// @brief HLSL shader models (valeur ×10 : 50=SM5.0, 60=SM6.0, 66=SM6.6)
			uint32 hlslShaderModelDX11 = 50;
			uint32 hlslShaderModelDX12 = 60; ///< Modèle de shader visé pour DirectX 12 (60 : 6.0).

			/// @brief MSL version (valeur ×100 : 200=MSL 2.0, 300=MSL 3.0)
			uint32 mslVersion = 200;

			/// @brief Comportement
			bool debugInfo = false;
			bool optimize = true; ///< Vrai : optimiser.
			bool strictMode = true; ///< Vrai : mode strict.
			bool flipUVY = false; ///< Vrai : retourner la coordonnée v des textures.
			bool invertDepth = false; ///< Vrai : inverser la profondeur.
			/// @brief GL : injecte `gl_Position.y = -gl_Position.y;` en fin de main() vertex
			/// (NDC Vulkan Y-bas → OpenGL Y-haut). Équivalent du flip_vert_y de SPIRV-Cross.
			/// Activé par le consommateur quand la source est en convention Vulkan (NKRenderer).
			bool glFlipYPosition = false;
			/// @brief Desactive TOUT flip/negate Y automatique du vertex (GL flip ci-dessus
			/// ET negate Y des generateurs HLSL) : pour les VS qui rendent dans une
			/// cible NON presentee (atlas d'ombre...) avec des varyings : le
			/// heuristique inputs+varyings les classerait a tort. Active par le
			/// consommateur via le pragma commentaire « @gl-no-flip-y » (NKRenderer).
			bool disableAutoYFlip = false;
			/// @brief (18/11/2026) Force le flip GL ci-dessus meme pour un VS « push constants sans UBO », que le
			///        heuristique
			/// prend pour du 2D pur (matrice ortho en convention GL) : pour un VS de GEOMETRIE en convention Vulkan qui
			/// n'a que des constantes poussees (motion.vert.nksl). Active par le pragma commentaire « @gl-flip-y ».
			bool glForceFlipYPosition = false;
			/// @brief NK_SLTarget_GLSL : ne pas émettre layout(set=), aplatir vers layout(binding=)
			bool flattenGLSLBindings = true;
			bool preferSpirvCrossForMSL = true; ///< Vrai : préférer SPIRV-Cross pour produire le MSL.

			// DX12 spécifique
			bool dx12InlineRootSignature = false; ///< émet [RootSignature(...)]
			uint32 dx12DefaultSpace = 0;		  ///< numéro de space par défaut
			bool dx12BindlessHeap = false;		  ///< SM6.6 ResourceDescriptorHeap

			// Vulkan GLSL spécifique
			bool vkDrawParams = false;	///< émet gl_BaseVertex/Instance
			bool vkDebugPrintf = false; ///< GL_EXT_debug_printf

			NkString entryPoint = "main"; ///< Nom du point d'entrée.

			/// @brief Compat : hlslShaderModel → DX11 par défaut
			uint32 hlslShaderModel = 50;
	};

	// =============================================================================
	// Reflection : descripteurs extraits automatiquement de l'AST
	// =============================================================================
	/**
	 * @enum NkSLResourceKind
	 * @brief La sorte d'une ressource relevée : bloc d'uniformes ou de stockage, push constants, texture, image...
	 * @ingroup NKSL
	 */
	enum class NkSLResourceKind : uint32 {
		NK_SLResourceKind_Uniform_Buffer, ///< Tampon d'uniformes.
		NK_SLResourceKind_Storage_Buffer, ///< Tampon de stockage.
		NK_SLResourceKind_Push_Constant, ///< Constantes poussées.
		NK_SLResourceKind_Sampled_Texture, ///< Texture échantillonnée.
		NK_SLResourceKind_Storage_Image, ///< Image de stockage.
		NK_SLResourceKind_Sampler, ///< Échantillonneur seul.
		NK_SLResourceKind_Input_Attachment, ///< Attachement d'entrée.
	};

	/**
	 * @struct NkSLResourceBinding
	 * @brief Une ressource relevée : nom, sorte, ensemble et liaison, étages, type, taille de tableau et octets.
	 * @ingroup NKSL
	 */
	struct NkSLResourceBinding {
			NkString name; ///< Nom de la ressource.
			NkSLResourceKind kind = NkSLResourceKind::NK_SLResourceKind_Uniform_Buffer; ///< Genre de la ressource.
			uint32 set = 0; ///< Jeu de descripteurs.
			uint32 binding = 0; ///< Numéro de liaison.
			uint32 location = 0; ///< Emplacement.
			NkSLStage stages = NkSLStage::NK_SLStage_Vertex; ///< Étages qui utilisent la ressource.
			NkSLBaseType baseType = NkSLBaseType::NK_SLBaseType_Unknown; ///< Type de base.
			NkString typeName; ///< Nom du type, pour un bloc ou une structure.
			uint32 arraySize = 0; ///< Taille du tableau (0 : pas un tableau).
			uint32 sizeBytes = 0; ///< Taille en octets.
	};

	/**
	 * @struct NkSLVertexInput
	 * @brief Une entrée de sommet relevée : nom, location, type et nombre de composantes.
	 * @ingroup NKSL
	 */
	struct NkSLVertexInput {
			NkString name; ///< Nom de l'entrée.
			uint32 location = 0; ///< Emplacement.
			NkSLBaseType baseType = NkSLBaseType::NK_SLBaseType_Float; ///< Type de base.
			uint32 components = 1; ///< Nombre de composantes.
	};

	/**
	 * @struct NkSLStageOutput
	 * @brief Une sortie d'étage relevée : nom, location et type.
	 * @ingroup NKSL
	 */
	struct NkSLStageOutput {
			NkString name; ///< Nom de la sortie.
			uint32 location = 0; ///< Emplacement.
			NkSLBaseType baseType = NkSLBaseType::NK_SLBaseType_Float; ///< Type de base.
	};

	/**
	 * @struct NkSLReflection
	 * @brief La réflexion d'un étage : ses ressources, ses entrées de sommets, ses sorties, sa taille de groupe.
	 * @ingroup NKSL
	 */
	struct NkSLReflection {
			NkVector<NkSLResourceBinding> resources; ///< Ressources liées.
			NkVector<NkSLVertexInput> vertexInputs; ///< Entrées de sommet.
			NkVector<NkSLStageOutput> stageOutputs; ///< Sorties de l'étage.
			uint32 localSizeX = 1; ///< Taille du groupe de calcul en x.
			uint32 localSizeY = 1; ///< Taille du groupe de calcul en y.
			uint32 localSizeZ = 1; ///< Taille du groupe de calcul en z.

			/**
			 * @fn FindResource
			 * @brief Cherche une ressource par son nom.
			 * @param name Le nom cherché.
			 * @return La première ressource de ce nom, ou nullptr ; le pointeur vaut tant que resources ne change pas.
			 */
			const NkSLResourceBinding *FindResource(const NkString &name) const {
				for (auto &r : resources)
					if (r.name == name)
						return &r;
				return nullptr;
			}

			/**
			 * @fn FindBinding
			 * @brief Cherche une ressource par son ensemble et sa liaison.
			 * @param set     L'ensemble (set).
			 * @param binding La liaison (binding).
			 * @return La première ressource à cette place, ou nullptr.
			 */
			const NkSLResourceBinding *FindBinding(uint32 set, uint32 binding) const {
				for (auto &r : resources)
					if (r.set == set && r.binding == (uint32)binding)
						return &r;
				return nullptr;
			}

			/**
			 * @fn GetUBOSize
			 * @brief La taille en octets d'un bloc d'uniformes, cherché par son nom.
			 * @param name Le nom de la ressource.
			 * @return sizeBytes de la ressource ; 0 si elle est introuvable.
			 */
			uint32 GetUBOSize(const NkString &name) const {
				const NkSLResourceBinding *r = FindResource(name);
				return r ? r->sizeBytes : 0;
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLTYPES_H__
