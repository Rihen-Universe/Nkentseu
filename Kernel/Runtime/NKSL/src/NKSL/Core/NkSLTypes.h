#pragma once
/**
 * @file NkSLTypes.h
 * @brief Les types communs de NkSL (version 4.0) : cibles, étages, types de base, options, résultats, réflexion.
 * @ingroup NKSL
 *
 * NkSL est un langage de nuanceurs multiplateforme qui se compile vers :
 *   - GLSL 4.30 et plus (OpenGL) ;
 *   - GLSL Vulkan 4.50 et plus (layout(set=N) obligatoire, extensions Vulkan) ;
 *   - SPIR-V 1.0 et plus (Vulkan), par glslang embarqué ;
 *   - HLSL SM 5 (DX11, registres classiques, compatible fxc) ;
 *   - HLSL SM 6 (DX12, space N, opérations de vague, sans liaison SM 6.6, dxc) ;
 *   - MSL 2.0 et plus (Metal), natif ou par SPIRV-Cross embarqué ;
 *   - C++ (rendu logiciel).
 *
 * Version 4.0 : NK_GLSL_VULKAN ; NK_HLSL_DX11 (SM 5, renommé) ; NK_HLSL_DX12 (SM 6 et plus) ; NK_HLSL reste un
 * alias de NK_HLSL_DX11. Dépendances embarquées en sous-modules git, aucune dépendance système : glslang
 * (https://github.com/KhronosGroup/glslang) et SPIRV-Cross (https://github.com/KhronosGroup/SPIRV-Cross).
 */
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {

	// =============================================================================
	// Cible de compilation
	//
	// GLSL vs GLSL_VULKAN :
	//   NK_GLSL        → OpenGL 4.30+. Bindings aplatis (pas de set=).
	//                    Émet #version 430 core.
	//   NK_GLSL_VULKAN → Vulkan GLSL 4.50+. layout(set=N, binding=M) obligatoire.
	//                    Émet #version 450 + #extension GL_KHR_vulkan_glsl : require.
	//                    Destiné à être compilé en SPIR-V via glslang.
	//                    Supporte gl_BaseVertex/Instance, subpassInput, etc.
	//
	// HLSL_DX11 vs HLSL_DX12 :
	//   NK_HLSL_DX11   → Shader Model 5.0. register(bN/tN/sN/uN). cbuffer/tbuffer.
	//                    Compatible fxc.exe et d3dcompiler_47.dll.
	//   NK_HLSL_DX12   → Shader Model 6.0+. register(bN, spaceM). Nouveau pragma
	//                    RootSignature inline. Wave Intrinsics (SM6.0+).
	//                    Mesh/Task shaders (SM6.5). Raytracing (SM6.3).
	//                    ResourceDescriptorHeap/SamplerDescriptorHeap (SM6.6).
	//                    Compilé avec dxc.exe (DirectXShaderCompiler).
	// =============================================================================
	/**
	 * @brief Les cibles de compilation de NkSL.
	 * @ingroup NKSL
	 * @note NK_HLSL est un alias de NK_HLSL_DX11, gardé pour la compatibilité (à éviter dans le code neuf).
	 */
	enum class NkSLTarget : uint32 {
		NK_GLSL,			// OpenGL 4.30+      (bindings aplatis)
		NK_GLSL_VULKAN,		// Vulkan GLSL 4.50+ (layout set+binding)    ← NOUVEAU
		NK_SPIRV,			// Vulkan SPIR-V binaire
		NK_HLSL_DX11,		// DirectX 11  SM5   (fxc, register classiques)
		NK_HLSL_DX12,		// DirectX 12  SM6+  (dxc, space N, wave ops)  ← NOUVEAU
		NK_MSL,				// Metal 2.0+        (génération native AST)
		NK_MSL_SPIRV_CROSS, // Metal via SPIRV-Cross
		NK_CPLUSPLUS,		// Software rasterizer (C++ généré)
		NK_BYTECODE,		// Software rasterizer (bytecode NkSL exécuté par NkSLVM) ← NOUVEAU
		NK_COUNT,

		// Alias de rétrocompatibilité (ne pas utiliser dans le nouveau code)
		NK_HLSL = NK_HLSL_DX11,
	};

	/**
	 * @brief Le nom lisible d'une cible, pour les journaux.
	 * @param t La cible.
	 * @return Le nom (« GLSL », « Bytecode(NkSLVM) »...) ; « Unknown » hors de l'énumération.
	 */
	inline const char *NkSLTargetName(NkSLTarget t) {
		switch (t) {
			case NkSLTarget::NK_GLSL:
				return "GLSL-OpenGL";
			case NkSLTarget::NK_GLSL_VULKAN:
				return "GLSL-Vulkan";
			case NkSLTarget::NK_SPIRV:
				return "SPIR-V";
			case NkSLTarget::NK_HLSL_DX11:
				return "HLSL-DX11(SM5)";
			case NkSLTarget::NK_HLSL_DX12:
				return "HLSL-DX12(SM6)";
			case NkSLTarget::NK_MSL:
				return "MSL";
			case NkSLTarget::NK_MSL_SPIRV_CROSS:
				return "MSL(SPIRV-Cross)";
			case NkSLTarget::NK_CPLUSPLUS:
				return "C++";
			case NkSLTarget::NK_BYTECODE:
				return "Bytecode(NkSLVM)";
			default:
				return "Unknown";
		}
	}

	/**
	 * @brief Indique si la cible produit du GLSL.
	 * @param t La cible.
	 * @return true pour NK_GLSL et NK_GLSL_VULKAN.
	 */
	inline bool NkSLTargetIsGLSL(NkSLTarget t) {
		return t == NkSLTarget::NK_GLSL || t == NkSLTarget::NK_GLSL_VULKAN;
	}

	/**
	 * @brief Indique si la cible produit du HLSL.
	 * @param t La cible.
	 * @return true pour NK_HLSL_DX11 et NK_HLSL_DX12.
	 */
	inline bool NkSLTargetIsHLSL(NkSLTarget t) {
		return t == NkSLTarget::NK_HLSL_DX11 || t == NkSLTarget::NK_HLSL_DX12;
	}

	/**
	 * @brief Indique si la cible produit du MSL.
	 * @param t La cible.
	 * @return true pour NK_MSL et NK_MSL_SPIRV_CROSS.
	 */
	inline bool NkSLTargetIsMSL(NkSLTarget t) {
		return t == NkSLTarget::NK_MSL || t == NkSLTarget::NK_MSL_SPIRV_CROSS;
	}

	/**
	 * @brief Indique si la cible vise Vulkan.
	 * @param t La cible.
	 * @return true pour NK_GLSL_VULKAN et NK_SPIRV.
	 */
	inline bool NkSLTargetIsVulkan(NkSLTarget t) {
		return t == NkSLTarget::NK_GLSL_VULKAN || t == NkSLTarget::NK_SPIRV;
	}

	// =============================================================================
	// Stage de shader — enum CANONIQUE et UNIQUE (bitmask).
	// Unifie les anciens NkSLStage (séquentiel) et NkShaderStage (RHI). NKRHI en
	// porte le nom historique via `using NkShaderStage = NkSLStage;` (NkTypes.h) —
	// pas de duplication, pas de couplage inverse (NKRHI dépend de NKSL).
	// =============================================================================
	/**
	 * @brief L'étage d'un nuanceur, en drapeaux combinables (un bit par étage).
	 * @ingroup NKSL
	 * @note Énumération unique : NKRHI la nomme NkShaderStage (using, dans NkTypes.h), sans copie.
	 */
	enum class NkSLStage : uint32 {
		NK_VERTEX = 1 << 0,
		NK_FRAGMENT = 1 << 1, // Pixel
		NK_GEOMETRY = 1 << 2,
		NK_TESS_CTRL = 1 << 3,
		NK_TESS_CONTROL = NK_TESS_CTRL, // alias (compat ancien NkSLStage)
		NK_TESS_EVAL = 1 << 4,
		NK_COMPUTE = 1 << 5,
		NK_MESH = 1 << 6, // Mesh shaders (DX12/Vulkan 1.2+/Metal 3)
		NK_TASK = 1 << 7, // Amplification / Task
		NK_ALL_GRAPHICS = NK_VERTEX | NK_FRAGMENT | NK_GEOMETRY | NK_TESS_CTRL | NK_TESS_EVAL,
		NK_ALL = NK_ALL_GRAPHICS | NK_COMPUTE | NK_MESH | NK_TASK
	};

	// ── Opérateurs bitmask (étage = flags) ───────────────────────────────────
	/**
	 * @brief L'union de deux ensembles d'étages.
	 * @param a Premier ensemble.
	 * @param b Second ensemble.
	 * @return Les étages présents dans a ou dans b.
	 */
	inline NkSLStage operator|(NkSLStage a, NkSLStage b) {
		return static_cast<NkSLStage>(static_cast<uint32>(a) | static_cast<uint32>(b));
	}

	/**
	 * @brief L'intersection de deux ensembles d'étages.
	 * @param a Premier ensemble.
	 * @param b Second ensemble.
	 * @return Les étages présents dans a et dans b.
	 */
	inline NkSLStage operator&(NkSLStage a, NkSLStage b) {
		return static_cast<NkSLStage>(static_cast<uint32>(a) & static_cast<uint32>(b));
	}

	/**
	 * @brief Le complément d'un ensemble d'étages (sur les 32 bits).
	 * @param a L'ensemble.
	 * @return Tous les bits absents de a.
	 */
	inline NkSLStage operator~(NkSLStage a) {
		return static_cast<NkSLStage>(~static_cast<uint32>(a));
	}

	/**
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
	 * @brief Indique si un ensemble contient un étage.
	 * @param flags L'ensemble.
	 * @param s     L'étage (ou un ensemble).
	 * @return true s'il y a au moins un bit commun.
	 */
	inline bool NkSLStageHas(NkSLStage flags, NkSLStage s) {
		return (static_cast<uint32>(flags) & static_cast<uint32>(s)) != 0u;
	}

	/**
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
			{NkSLStage::NK_VERTEX, "VERTEX"},		{NkSLStage::NK_FRAGMENT, "FRAGMENT"},
			{NkSLStage::NK_GEOMETRY, "GEOMETRY"},	{NkSLStage::NK_TESS_CTRL, "TESS_CTRL"},
			{NkSLStage::NK_TESS_EVAL, "TESS_EVAL"}, {NkSLStage::NK_COMPUTE, "COMPUTE"},
			{NkSLStage::NK_MESH, "MESH"},			{NkSLStage::NK_TASK, "TASK"},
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
	 * @brief Le nom en minuscules d'un étage seul.
	 * @param s L'étage (un seul bit).
	 * @return « vertex », « fragment », « geometry », « tess_control », « tess_eval » ou « compute » ;
	 *         « unknown » pour mesh, task ou une combinaison (voir NkSLStageToString).
	 */
	inline const char *NkSLStageName(NkSLStage s) {
		switch (s) {
			case NkSLStage::NK_VERTEX:
				return "vertex";
			case NkSLStage::NK_FRAGMENT:
				return "fragment";
			case NkSLStage::NK_GEOMETRY:
				return "geometry";
			case NkSLStage::NK_TESS_CONTROL:
				return "tess_control";
			case NkSLStage::NK_TESS_EVAL:
				return "tess_eval";
			case NkSLStage::NK_COMPUTE:
				return "compute";
			default:
				return "unknown";
		}
	}

	// =============================================================================
	// Types NkSL (identiques à GLSL standard)
	// =============================================================================
	/**
	 * @brief Les types de base du langage, les mêmes qu'en GLSL (scalaires, vecteurs, matrices, échantillonneurs,
	 *        images), plus half et les types du lancer de rayons en ligne.
	 * @ingroup NKSL
	 */
	enum class NkSLBaseType : uint32 {
		NK_VOID,
		NK_BOOL,
		NK_INT,
		NK_IVEC2,
		NK_IVEC3,
		NK_IVEC4,
		NK_UINT,
		NK_UVEC2,
		NK_UVEC3,
		NK_UVEC4,
		NK_FLOAT,
		NK_VEC2,
		NK_VEC3,
		NK_VEC4,
		NK_DOUBLE,
		NK_DVEC2,
		NK_DVEC3,
		NK_DVEC4,
		NK_MAT2,
		NK_MAT3,
		NK_MAT4,
		NK_MAT2X3,
		NK_MAT2X4,
		NK_MAT3X2,
		NK_MAT3X4,
		NK_MAT4X2,
		NK_MAT4X3,
		NK_DMAT2,
		NK_DMAT3,
		NK_DMAT4,
		// Samplers
		NK_SAMPLER2D,
		NK_SAMPLER2D_SHADOW,
		NK_SAMPLER2D_ARRAY,
		NK_SAMPLER2D_ARRAY_SHADOW,
		NK_SAMPLER_CUBE,
		NK_SAMPLER_CUBE_SHADOW,
		NK_SAMPLER3D,
		NK_ISAMPLER2D,
		NK_USAMPLER2D,
		// --- Samplers additionnels (toutes dimensionalites). DOIVENT rester
		//     contigus avec les precedents : NkSLTypeIsSampler() teste une plage.
		NK_SAMPLER1D,
		NK_SAMPLER1D_ARRAY,
		NK_SAMPLER_CUBE_ARRAY,
		NK_SAMPLER_CUBE_ARRAY_SHADOW,
		NK_SAMPLER2DMS,
		NK_ISAMPLER1D,
		NK_USAMPLER1D,
		NK_ISAMPLER3D,
		NK_USAMPLER3D,
		NK_ISAMPLER_CUBE,
		NK_USAMPLER_CUBE,
		NK_ISAMPLER2D_ARRAY,
		NK_USAMPLER2D_ARRAY,
		NK_ISAMPLER_CUBE_ARRAY,
		NK_USAMPLER_CUBE_ARRAY, // <- dernier sampler
		// Storage images (DOIVENT rester contigus : NkSLTypeIsImage() teste une plage)
		NK_IMAGE2D,
		NK_IIMAGE2D,
		NK_UIMAGE2D,
		NK_IMAGE1D,
		NK_IIMAGE1D,
		NK_UIMAGE1D,
		NK_IMAGE3D,
		NK_IIMAGE3D,
		NK_UIMAGE3D,
		NK_IMAGE_CUBE,
		NK_IIMAGE_CUBE,
		NK_UIMAGE_CUBE,
		NK_IMAGE2D_ARRAY,
		NK_IIMAGE2D_ARRAY,
		NK_UIMAGE2D_ARRAY, // <- derniere image
		// Vulkan specifics
		NK_SUBPASS_INPUT,	 // subpassInput (Vulkan input attachment)
		NK_SUBPASS_INPUT_MS, // subpassInputMS (multisampled)
		// Struct / Array
		NK_STRUCT,
		NK_ARRAY,
		NK_UNKNOWN,
		// =====================================================================
		// FP16 natif (2026-07-25) — AJOUT PUREMENT ADDITIF.
		// Placé en tout dernier (après NK_UNKNOWN) pour ne DÉCALER AUCUNE valeur
		// numérique existante de cet enum (les checks par plage ailleurs dans le
		// codebase — IsScalar/IsVector/IsMatrix/NkSLTypeIsSampler/NkSLTypeIsImage —
		// comparent des bornes explicites (ex. <= NK_DOUBLE, <= NK_DVEC4) : les
		// décaler aurait pu inclure/exclure silencieusement d'autres types.
		// NK_HALF est donc traité par des `case` explicites partout où c'est
		// nécessaire, jamais par extension d'une plage existante.
		// Scalaire uniquement (pas de NK_HVEC2/3/4 dans cette passe) : suffisant
		// pour un kernel/shader utilisant `half` nativement (le cas d'usage
		// demandé). GLSL/GLSL-Vulkan → float16_t, SPIR-V → capacité Float16 (via
		// glslang, automatique depuis le texte GLSL-Vulkan), HLSL → half natif,
		// MSL → half natif. Taille 2 octets (voir NkSLBaseTypeSize).
		// =====================================================================
		NK_HALF,
		// =====================================================================
		// (13/11/2026, plan RTX etape 2) LE LANCER DE RAYONS EN LIGNE -- additif, en tout dernier (aucune valeur ne
		// bouge) : `accelerationStructure` (une TLAS liee comme une ressource, @binding) et `rayQuery` (une requete
		// locale, opaque). GLSL Vulkan et SPIR-V seulement (GL_EXT_ray_query, SPIR-V 1.4) ; les autres cibles les
		// refusent avec un message clair (NkSLCompiler).
		// =====================================================================
		NK_ACCEL_STRUCT,
		NK_RAY_QUERY
	};

	/**
	 * @brief Indique si le type sert au lancer de rayons en ligne.
	 * @param t Le type.
	 * @return true pour accelerationStructure et rayQuery.
	 */
	inline bool NkSLTypeIsRayQuery(NkSLBaseType t) {
		return t == NkSLBaseType::NK_ACCEL_STRUCT || t == NkSLBaseType::NK_RAY_QUERY;
	}

	/**
	 * @brief Indique si le type est un échantillonneur de texture.
	 * @param t Le type.
	 * @return true de NK_SAMPLER2D à NK_USAMPLER_CUBE_ARRAY (l'ordre de l'énumération compte).
	 */
	inline bool NkSLTypeIsSampler(NkSLBaseType t) {
		return t >= NkSLBaseType::NK_SAMPLER2D && t <= NkSLBaseType::NK_USAMPLER_CUBE_ARRAY;
	}

	/**
	 * @brief Indique si le type est une image en lecture et écriture.
	 * @param t Le type.
	 * @return true de NK_IMAGE2D à NK_UIMAGE2D_ARRAY (l'ordre de l'énumération compte).
	 */
	inline bool NkSLTypeIsImage(NkSLBaseType t) {
		return t >= NkSLBaseType::NK_IMAGE2D && t <= NkSLBaseType::NK_UIMAGE2D_ARRAY;
	}

	/**
	 * @brief Indique si le type est une matrice.
	 * @param t Le type.
	 * @return true pour mat2, mat3, mat4 et les matrices rectangulaires matNxM.
	 */
	inline bool NkSLTypeIsMatrix(NkSLBaseType t) {
		return t == NkSLBaseType::NK_MAT2 || t == NkSLBaseType::NK_MAT3 || t == NkSLBaseType::NK_MAT4 ||
			   t == NkSLBaseType::NK_MAT2X3 || t == NkSLBaseType::NK_MAT2X4 || t == NkSLBaseType::NK_MAT3X2 ||
			   t == NkSLBaseType::NK_MAT3X4 || t == NkSLBaseType::NK_MAT4X2 || t == NkSLBaseType::NK_MAT4X3;
	}

	// =============================================================================
	// Qualificateurs
	// =============================================================================
	/**
	 * @brief Le qualificatif de stockage d'une variable (in, out, uniform, buffer, push_constant, shared...).
	 * @ingroup NKSL
	 */
	enum class NkSLStorageQual : uint32 {
		NK_NONE,
		NK_IN,
		NK_OUT,
		NK_INOUT,
		NK_UNIFORM,
		NK_BUFFER,
		NK_PUSH_CONSTANT,
		NK_SHARED,
		NK_WORKGROUP,
		NK_INPUT_ATTACHMENT, // Vulkan subpassInput
	};

	/**
	 * @brief L'interpolation d'une variable entre étages : lisse, plate ou sans perspective.
	 * @ingroup NKSL
	 */
	enum class NkSLInterpolation : uint32 {
		NK_SMOOTH,
		NK_FLAT,
		NK_NOPERSPECTIVE,
	};

	/**
	 * @brief Le qualificatif de précision GLSL (lowp, mediump, highp), ou aucun.
	 * @ingroup NKSL
	 */
	enum class NkSLPrecision : uint32 { NK_NONE, NK_LOWP, NK_MEDIUMP, NK_HIGHP };

	// =============================================================================
	// Métadonnées de binding
	// =============================================================================
	/**
	 * @brief Les métadonnées de liaison d'une déclaration (@binding, @location...) ; -1 = non précisé.
	 * @ingroup NKSL
	 */
	struct NkSLBinding {
			int32 set = 0;
			int32 binding = -1;
			int32 location = -1;
			int32 offset = -1;
			int32 inputAttachment = -1; // subpass input index (Vulkan)
			// Format d'une storage image : "r32f", "rgba8", "rgba16f", "rgba32f"...
			// Vide si non applicable. Requis pour les images en écriture (GLSL).
			NkString imageFormat;

			/**
			 * @brief Indique si une liaison a été précisée.
			 * @return true si binding est positif ou nul.
			 */
			bool HasBinding() const {
				return binding >= 0;
			}

			/**
			 * @brief Indique si une location a été précisée.
			 * @return true si location est positive ou nulle.
			 */
			bool HasLocation() const {
				return location >= 0;
			}

			/**
			 * @brief Indique si un ensemble (set) est donné.
			 * @return true si set est positif ou nul ; set vaut 0 par défaut, donc vrai sauf valeur négative.
			 */
			bool HasSet() const {
				return set >= 0;
			}

			/**
			 * @brief Indique si la variable est une pièce jointe d'entrée Vulkan (subpassInput).
			 * @return true si inputAttachment est positif ou nul.
			 */
			bool HasInputAttachment() const {
				return inputAttachment >= 0;
			}

			/**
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
	 * @brief Un diagnostic de compilation : position, fichier, message, et s'il est bloquant.
	 * @ingroup NKSL
	 * @note Sert aussi aux avertissements (isFatal = false).
	 */
	struct NkSLCompileError {
			uint32 line = 0;
			uint32 column = 0;
			NkString file;
			NkString message;
			bool isFatal = true;
	};

	/**
	 * @brief Le résultat d'une compilation : succès, texte ou octets produits, diagnostics, cible et étage.
	 * @ingroup NKSL
	 */
	struct NkSLCompileResult {
			bool success = false;
			NkVector<uint8> bytecode;
			NkString source;
			NkVector<NkSLCompileError> errors;
			NkVector<NkSLCompileError> warnings;
			NkSLTarget target = NkSLTarget::NK_GLSL;
			NkSLStage stage = NkSLStage::NK_VERTEX;

			/**
			 * @brief Indique si le résultat est du texte (source) plutôt que des octets (bytecode).
			 * @return false pour SPIR-V seulement, true pour toutes les autres cibles.
			 */
			bool IsText() const {
				return target != NkSLTarget::NK_SPIRV;
			}

			/**
			 * @brief Le texte produit, en chaîne C.
			 * @return source.CStr(), valide tant que le résultat vit et que source ne change pas.
			 */
			const char *GetSource() const {
				return source.CStr();
			}

			/**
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
	 * @brief Les options de compilation : versions visées, liaisons, débogage, réglages par cible.
	 * @ingroup NKSL
	 */
	struct NkSLCompileOptions {
			// Versions
			uint32 glslVersion = 430;		// OpenGL : #version 430 core
			uint32 glslVulkanVersion = 450; // Vulkan : #version 450
			uint32 vulkanVersion = 100;		// spv 1.0
			// (10/11/2026, plan RTX etape 0) LA VERSION SPIR-V, choisie PAR NUANCEUR : 100 = 1.0 (le
			// defaut, inchange pour tous), 103 / 104 / 105 / 106. 104 est celle de rayQuery
			// (GL_EXT_ray_query). Lue par NkSLCompiler::GLSLtoSPIRV_glslang ; le client Vulkan suit
			// (1.0 pour 1.0, 1.1 pour 1.3 et 1.4, 1.2 pour 1.5, 1.3 pour 1.6).
			uint32 spirvVersion = 100;
			bool glslEs = false;

			// HLSL shader models (valeur ×10 : 50=SM5.0, 60=SM6.0, 66=SM6.6)
			uint32 hlslShaderModelDX11 = 50;
			uint32 hlslShaderModelDX12 = 60;

			// MSL version (valeur ×100 : 200=MSL 2.0, 300=MSL 3.0)
			uint32 mslVersion = 200;

			// Comportement
			bool debugInfo = false;
			bool optimize = true;
			bool strictMode = true;
			bool flipUVY = false;
			bool invertDepth = false;
			// GL : injecte `gl_Position.y = -gl_Position.y;` en fin de main() vertex
			// (NDC Vulkan Y-bas → OpenGL Y-haut). Équivalent du flip_vert_y de SPIRV-Cross.
			// Activé par le consommateur quand la source est en convention Vulkan (NKRenderer).
			bool glFlipYPosition = false;
			// Desactive TOUT flip/negate Y automatique du vertex (GL flip ci-dessus
			// ET negate Y des generateurs HLSL) : pour les VS qui rendent dans une
			// cible NON presentee (atlas d'ombre...) avec des varyings — le
			// heuristique inputs+varyings les classerait a tort. Active par le
			// consommateur via le pragma commentaire « @gl-no-flip-y » (NKRenderer).
			bool disableAutoYFlip = false;
			// (18/11/2026) Force le flip GL ci-dessus meme pour un VS « push constants sans UBO », que le heuristique
			// prend pour du 2D pur (matrice ortho en convention GL) : pour un VS de GEOMETRIE en convention Vulkan qui
			// n'a que des constantes poussees (motion.vert.nksl). Active par le pragma commentaire « @gl-flip-y ».
			bool glForceFlipYPosition = false;
			// NK_GLSL : ne pas émettre layout(set=) — aplatir vers layout(binding=)
			bool flattenGLSLBindings = true;
			bool preferSpirvCrossForMSL = true;

			// DX12 spécifique
			bool dx12InlineRootSignature = false; // émet [RootSignature(...)]
			uint32 dx12DefaultSpace = 0;		  // numéro de space par défaut
			bool dx12BindlessHeap = false;		  // SM6.6 ResourceDescriptorHeap

			// Vulkan GLSL spécifique
			bool vkDrawParams = false;	// émet gl_BaseVertex/Instance
			bool vkDebugPrintf = false; // GL_EXT_debug_printf

			NkString entryPoint = "main";

			// Compat : hlslShaderModel → DX11 par défaut
			uint32 hlslShaderModel = 50;
	};

	// =============================================================================
	// Reflection — descripteurs extraits automatiquement de l'AST
	// =============================================================================
	/**
	 * @brief La sorte d'une ressource relevée : bloc d'uniformes ou de stockage, push constants, texture, image...
	 * @ingroup NKSL
	 */
	enum class NkSLResourceKind : uint32 {
		NK_UNIFORM_BUFFER,
		NK_STORAGE_BUFFER,
		NK_PUSH_CONSTANT,
		NK_SAMPLED_TEXTURE,
		NK_STORAGE_IMAGE,
		NK_SAMPLER,
		NK_INPUT_ATTACHMENT,
	};

	/**
	 * @brief Une ressource relevée : nom, sorte, ensemble et liaison, étages, type, taille de tableau et octets.
	 * @ingroup NKSL
	 */
	struct NkSLResourceBinding {
			NkString name;
			NkSLResourceKind kind = NkSLResourceKind::NK_UNIFORM_BUFFER;
			uint32 set = 0;
			uint32 binding = 0;
			uint32 location = 0;
			NkSLStage stages = NkSLStage::NK_VERTEX;
			NkSLBaseType baseType = NkSLBaseType::NK_UNKNOWN;
			NkString typeName;
			uint32 arraySize = 0;
			uint32 sizeBytes = 0;
	};

	/**
	 * @brief Une entrée de sommet relevée : nom, location, type et nombre de composantes.
	 * @ingroup NKSL
	 */
	struct NkSLVertexInput {
			NkString name;
			uint32 location = 0;
			NkSLBaseType baseType = NkSLBaseType::NK_FLOAT;
			uint32 components = 1;
	};

	/**
	 * @brief Une sortie d'étage relevée : nom, location et type.
	 * @ingroup NKSL
	 */
	struct NkSLStageOutput {
			NkString name;
			uint32 location = 0;
			NkSLBaseType baseType = NkSLBaseType::NK_FLOAT;
	};

	/**
	 * @brief La réflexion d'un étage : ses ressources, ses entrées de sommets, ses sorties, sa taille de groupe.
	 * @ingroup NKSL
	 */
	struct NkSLReflection {
			NkVector<NkSLResourceBinding> resources;
			NkVector<NkSLVertexInput> vertexInputs;
			NkVector<NkSLStageOutput> stageOutputs;
			uint32 localSizeX = 1;
			uint32 localSizeY = 1;
			uint32 localSizeZ = 1;

			/**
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
