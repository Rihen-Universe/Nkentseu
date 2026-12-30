/**
 * @file NkSLCodeGen.h
 * @brief Les générateurs de code NkSL (version 4.0) : un par cible, et le relevé des liaisons.
 * @ingroup NKSL
 *
 *          Cibles : GLSL OpenGL, GLSL Vulkan 4.50 (layout(set, binding), GL_KHR_vulkan_glsl, subpassInput...), HLSL
 * DX11 (SM 5), HLSL DX12 (SM 6 et plus : register space, signature racine en ligne, opérations de vague, tas sans
 *          liaison SM 6.6), MSL natif ou par SPIRV-Cross, C++ pour le rendu logiciel. NkSLCodeGenHLSL_DX11 s'appelait
 *          NkSLCodeGenHLSL : l'alias est gardé.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSLCODEGEN_H__
#define __NKENTSEU_NKSL_NKSLCODEGEN_H__
#include "NKSL/Core/NkSLAST.h"

namespace nkentseu {

	/**
	 * @fn NkSLBaseTypeName
	 * @brief Le nom GLSL d'un type de base (utilitaire partagé par tous les générateurs).
	 * @param t Le type.
	 * @return Le nom (« vec3 », « mat4 », « sampler2D »...) ; « float » pour un type sans nom.
	 */
	const char *NkSLBaseTypeName(NkSLBaseType t);
	/**
	 * @fn NkSLTypeName
	 * @brief Le nom GLSL d'un type de base, en NkString.
	 * @param t Le type.
	 * @return NkSLBaseTypeName(t).
	 */
	NkString NkSLTypeName(NkSLBaseType t);

	/**
	 * @fn NkSLBaseTypeSize
	 * @brief La taille en octets d'un type de base, règles std140 des blocs d'uniformes.
	 * @param t Le type.
	 * @return La taille : 4 pour un scalaire 32 bits, 2 pour half, 8 pour double, 12 pour vec3, 48 pour mat3
	 *         (3 × vec4), 64 pour mat4 ; 0 pour un type sans taille (échantillonneur, structure...).
	 */
	inline uint32 NkSLBaseTypeSize(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_SLBaseType_Bool:
			case NkSLBaseType::NK_SLBaseType_Int:
			case NkSLBaseType::NK_SLBaseType_Uint:
			case NkSLBaseType::NK_SLBaseType_Float:
				return 4;
			case NkSLBaseType::NK_SLBaseType_Double:
				return 8;
			case NkSLBaseType::NK_SLBaseType_Half: // FP16 natif (additif) : 2 octets
				return 2;
			case NkSLBaseType::NK_SLBaseType_Ivec2:
			case NkSLBaseType::NK_SLBaseType_Uvec2:
			case NkSLBaseType::NK_SLBaseType_Vec2:
				return 8;
			case NkSLBaseType::NK_SLBaseType_Dvec2:
				return 16;
			case NkSLBaseType::NK_SLBaseType_Ivec3:
			case NkSLBaseType::NK_SLBaseType_Uvec3:
			case NkSLBaseType::NK_SLBaseType_Vec3:
				return 12;
			case NkSLBaseType::NK_SLBaseType_Dvec3:
				return 24;
			case NkSLBaseType::NK_SLBaseType_Ivec4:
			case NkSLBaseType::NK_SLBaseType_Uvec4:
			case NkSLBaseType::NK_SLBaseType_Vec4:
				return 16;
			case NkSLBaseType::NK_SLBaseType_Dvec4:
				return 32;
			case NkSLBaseType::NK_SLBaseType_Mat2:
				return 16;
			case NkSLBaseType::NK_SLBaseType_Mat3:
				return 48; // std140 : mat3 = 3 × vec4
			case NkSLBaseType::NK_SLBaseType_Mat4:
				return 64;
			default:
				return 0;
		}
	}

	/**
	 * @fn NkSLBaseTypeComponents
	 * @brief Le nombre de composantes d'un type de base.
	 * @param t Le type.
	 * @return 2, 3 ou 4 pour un vecteur, 4, 9 ou 16 pour mat2, mat3, mat4 ; 1 pour tout le reste.
	 */
	inline uint32 NkSLBaseTypeComponents(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_SLBaseType_Vec2:
			case NkSLBaseType::NK_SLBaseType_Ivec2:
			case NkSLBaseType::NK_SLBaseType_Uvec2:
			case NkSLBaseType::NK_SLBaseType_Dvec2:
				return 2;
			case NkSLBaseType::NK_SLBaseType_Vec3:
			case NkSLBaseType::NK_SLBaseType_Ivec3:
			case NkSLBaseType::NK_SLBaseType_Uvec3:
			case NkSLBaseType::NK_SLBaseType_Dvec3:
				return 3;
			case NkSLBaseType::NK_SLBaseType_Vec4:
			case NkSLBaseType::NK_SLBaseType_Ivec4:
			case NkSLBaseType::NK_SLBaseType_Uvec4:
			case NkSLBaseType::NK_SLBaseType_Dvec4:
				return 4;
			case NkSLBaseType::NK_SLBaseType_Mat2:
				return 4;
			case NkSLBaseType::NK_SLBaseType_Mat3:
				return 9;
			case NkSLBaseType::NK_SLBaseType_Mat4:
				return 16;
			default:
				return 1;
		}
	}

	/**
	 * @fn NkSLInjectExtensionIfUsed
	 * @brief Ajoute une ligne #extension au GLSL déjà généré, si un jeton y paraît (FP16 natif).
	 * @param src           Le texte GLSL généré.
	 * @param needle        Le jeton cherché (par exemple « float16_t »).
	 * @param extensionLine La ligne d'extension à insérer, sans saut de ligne final.
	 * @return Le texte, avec la ligne insérée juste après #version (ou en tête s'il n'y a pas de #version) ;
	 *         inchangé si le jeton est absent ou si la ligne y est déjà.
	 * @note Les générateurs GLSL écrivent leur en-tête AVANT le corps, sans savoir encore si float16_t servira :
	 *       ce post-traitement additif évite une pré-passe sur l'arbre et ne touche aucun chemin d'émission.
	 */
	inline NkString NkSLInjectExtensionIfUsed(const NkString &src, const char *needle, const char *extensionLine) {
		if (!src.Contains(needle) || src.Contains(extensionLine))
			return src;
		NkString::SizeType verPos = src.Find("#version");
		if (verPos == NkString::npos)
			return NkString(extensionLine) + "\n" + src;
		NkString::SizeType eol = src.Find('\n', verPos);
		if (eol == NkString::npos)
			return src + "\n" + NkString(extensionLine) + "\n";
		NkString out = src;
		out.Insert(eol + 1, NkString(extensionLine) + NkString("\n"));
		return out;
	}

	// =============================================================================
	// Classe de base
	// =============================================================================
	/**
	 * @class NkSLCodeGenBase
	 * @brief La base des générateurs de texte : la cible, le texte en cours, l'indentation et les diagnostics.
	 * @ingroup NKSL
	 */
	class NkSLCodeGenBase {
		public:
			/// @brief Construit le générateur pour une cible.
			/// @param target Langage de sortie.
			explicit NkSLCodeGenBase(NkSLTarget target) : mTarget(target) {
			}

			/// @brief Destructeur virtuel : un générateur se détruit par sa classe de base.
			virtual ~NkSLCodeGenBase() = default;
			/**
			 * @fn Generate
			 * @brief Génère le code d'un étage pour la cible du générateur.
			 * @param ast   L'arbre syntaxique, déjà analysé (lu, non libéré).
			 * @param stage L'étage à générer.
			 * @param opts  Les options de compilation (versions, liaisons, débogage...).
			 * @return Le résultat : success, le texte (source) ou les octets produits, erreurs et avertissements.
			 */
			virtual NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage,
											   const NkSLCompileOptions &opts) = 0;

			/**
			 * @fn GetTarget
			 * @brief La cible de ce générateur.
			 * @return La cible donnée à la construction.
			 */
			NkSLTarget GetTarget() const {
				return mTarget;
			}

		protected:
			void IndentPush() {
				mIndent++;
			}

			void IndentPop() {
				if (mIndent > 0)
					mIndent--;
			}

			NkString Indent() const;

			void Emit(const NkString &s) {
				mOutput += s;
			}

			void EmitLine(const NkString &s) {
				mOutput += Indent() + s + "\n";
			}

			void EmitNewLine() {
				mOutput += "\n";
			}

			NkString TypeToString(NkSLTypeNode *t);
			NkString BaseTypeToString(NkSLBaseType t);
			NkString StorageToString(NkSLStorageQual s);

			void AddError(uint32 l, const NkString &m) {
				mErrors.PushBack({l, 0, "", m, true});
			}

			void AddWarning(uint32 l, const NkString &m) {
				mWarnings.PushBack({l, 0, "", m, false});
			}

			NkSLTarget mTarget;
			NkString mOutput;
			uint32 mIndent = 0;
			NkVector<NkSLCompileError> mErrors, mWarnings;

			// Compute : taille de workgroup, renseignée par chaque GenProgram() depuis
			// NkSLProgramNode::localSize*. Sert à émettre layout(local_size_*) (GLSL/VK)
			// ou [numthreads(...)] (HLSL). Défaut 1,1,1 (stages non-compute).
			uint32 mLocalSizeX = 1, mLocalSizeY = 1, mLocalSizeZ = 1;
	};

	/**
	 * @fn NkSLImageFormatToHLSLElem
	 * @brief Le type d'élément HLSL d'un RWTexture2D (cs_5_0, cs_6_0) pour un format d'image NkSL.
	 * @param fmt Le format NkSL (« r32f », « rgba8 », « rgba16f », « r32ui »...).
	 * @return float, float2, int, uint, int4 ou uint4 selon les canaux et leur type ; float4 par défaut
	 *         (rgba8, rgba16f, rgba32f, rgb10_a2, format inconnu).
	 */
	inline const char *NkSLImageFormatToHLSLElem(const NkString &fmt) {
		if (fmt == "r32f" || fmt == "r16f")
			return "float";
		if (fmt == "rg32f" || fmt == "rg16f")
			return "float2";
		if (fmt == "r32i" || fmt == "r16i" || fmt == "r8i")
			return "int";
		if (fmt == "r32ui" || fmt == "r16ui" || fmt == "r8ui")
			return "uint";
		if (fmt == "rgba32i" || fmt == "rgba16i" || fmt == "rgba8i")
			return "int4";
		if (fmt == "rgba32ui" || fmt == "rgba16ui" || fmt == "rgba8ui")
			return "uint4";
		// rgba8 / rgba16f / rgba32f / rgb10_a2 / ...
		return "float4";
	}

	/**
	 * @fn NkSLImageFormatToMSLElem
	 * @brief Le type d'élément MSL (texture2d<T, ...>) pour un format d'image NkSL.
	 * @param fmt Le format NkSL.
	 * @return int pour les formats entiers signés, uint pour les non signés, float pour tous les autres.
	 */
	inline const char *NkSLImageFormatToMSLElem(const NkString &fmt) {
		if (fmt == "r32i" || fmt == "r16i" || fmt == "r8i" || fmt == "rgba32i" || fmt == "rgba16i" || fmt == "rgba8i")
			return "int";
		if (fmt == "r32ui" || fmt == "r16ui" || fmt == "r8ui" || fmt == "rgba32ui" || fmt == "rgba16ui" ||
			fmt == "rgba8ui")
			return "uint";
		return "float"; // formats float et normalisés (r32f, rgba8, rgba16f...)
	}

	// =============================================================================
	// GLSL : OpenGL 4.30+ (bindings aplatis, pas de set=)
	// =============================================================================
	/**
	 * @class NkSLCodeGenGLSL
	 * @brief Générateur GLSL pour OpenGL 4.30 et plus (liaisons aplaties, pas de set=).
	 * @ingroup NKSL
	 * @note Les push constants sont émulés par un tableau uniform vec4 _PushConstants[N] ; les locations
	 *       d'entrée et de sortie non précisées sont données dans l'ordre de déclaration.
	 */
	class NkSLCodeGenGLSL : public NkSLCodeGenBase {
		public:
			/**
			 * @brief Crée le générateur GLSL OpenGL (cible NK_SLTarget_GLSL).
			 */
			NkSLCodeGenGLSL() : NkSLCodeGenBase(NkSLTarget::NK_SLTarget_GLSL) {
			}

			/**
			 * @brief Génère le GLSL OpenGL d'un étage (voir NkSLCodeGenBase::Generate).
			 * @param ast   Le programme analysé.
			 * @param stage L'étage à générer.
			 * @param opts  Les options de compilation.
			 * @return Le texte GLSL dans source, ou les erreurs.
			 */
			NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) override;

		private:
			void GenProgram(NkSLProgramNode *prog);
			void GenDecl(NkSLNode *node);
			void GenVarDecl(NkSLVarDeclNode *v, bool isGlobal = false);
			void GenBlock(NkSLBlockDeclNode *b);
			void GenStruct(NkSLStructDeclNode *s);
			void GenFunction(NkSLFunctionDeclNode *fn);
			void GenStmt(NkSLNode *node);
			NkString GenExpr(NkSLNode *node);
			// Réécrit `inst.membre` d'un push_constant en accès `_PushConstants[...]` (GL).
			NkString RewritePushMember(const NkString &name);
			NkString GenCall(NkSLCallNode *call);
			NkString BuiltinToGLSL(const NkString &name, NkSLStage stage);
			NkString TypeQualifier(NkSLVarDeclNode *v, int bindingBase);
			NkString LiteralToStr(NkSLLiteralNode *lit);

			const NkSLCompileOptions *mOpts = nullptr;
			NkSLStage mStage = NkSLStage::NK_SLStage_Vertex;
			int mAutoBinding = 0;
			// Détection pour le Y-flip GL (réplique NkShaderConvert::flip_vert_y) :
			// on NE flippe PAS les VS depth-only (pas de varying out, ex. shadow) ni
			// 2D-pur-PC (push_constant sans UBO, ex. Render2D). Renseignés en pré-passe.
			bool mHasVaryingOut = false;
			bool mHasUBO = false;
			bool mHasPushConst = false;
			bool mHasInputs = false; // VS a des attributs in (sinon pas de flip)

			// Émulation push_constant GL : le device GL écrit les push constants via
			// glUniform4fv vers `uniform vec4 _PushConstants[N]` (NkOpenglCommandBuffer.h).
			// On émet ce tableau et on réécrit les accès `inst.membre` → _PushConstants[...].
			struct PushMember {
					NkString name;
					uint32 byteOffset = 0;
					NkSLBaseType type = NkSLBaseType::NK_SLBaseType_Float;
			};

			NkString mPushInstance; // nom de l'instance (ex "pc"), vide si aucun
			NkVector<PushMember> mPushMembers;
			uint32 mPushVec4Count = 0; // taille du tableau _PushConstants
			// Auto-assignation des locations d'interface (in/out) et bindings UBO quand
			// la source NkSL ne les precise pas. Indispensable en OpenGL : sans
			// layout(location=) explicite, le linker GL assigne les locations d'attributs
			// dans un ordre NON garanti -> aPos peut ne pas etre a la location 0 -> les
			// positions sont melangees -> ecran noir. Compteurs separes in/out, dans
			// l'ordre de declaration (le vertex out et le fragment in matchent alors).
			int mAutoInLoc = 0;
			int mAutoOutLoc = 0;
	};

	// =============================================================================
	// GLSL : Vulkan 4.50+ (layout(set=N, binding=M), extensions VK)
	//
	// Différences majeures par rapport à NK_SLTarget_GLSL :
	//   - #version 450 + #extension GL_KHR_vulkan_glsl : require
	//   - layout(set=N, binding=M) sur tous les uniforms/samplers (obligatoire)
	//   - push_constant : layout(push_constant) uniform Block { ... }
	//   - subpassInput / subpassLoad() pour les input attachments
	//   - gl_BaseVertex, gl_BaseInstance (si opts.vkDrawParams)
	//   - Pas de layout(binding=) aplatit : on conserve les set/binding d'origine
	//   - gl_VertexIndex, gl_InstanceIndex au lieu de gl_VertexID, gl_InstanceID
	// =============================================================================
	/**
	 * @class NkSLCodeGenGLSLVulkan
	 * @brief Générateur GLSL 4.50 pour Vulkan (layout(set, binding), push_constant, subpassInput).
	 * @ingroup NKSL
	 * @note Les locations d'entrée et de sortie sont toujours explicites (glslang les exige).
	 */
	class NkSLCodeGenGLSLVulkan : public NkSLCodeGenBase {
		public:
			/**
			 * @brief Crée le générateur GLSL Vulkan (cible NK_SLTarget_GLSL_Vulkan).
			 */
			NkSLCodeGenGLSLVulkan() : NkSLCodeGenBase(NkSLTarget::NK_SLTarget_GLSL_Vulkan) {
			}

			/**
			 * @brief Génère le GLSL Vulkan d'un étage (voir NkSLCodeGenBase::Generate).
			 * @param ast   Le programme analysé.
			 * @param stage L'étage à générer.
			 * @param opts  Les options de compilation.
			 * @return Le texte GLSL Vulkan dans source, ou les erreurs.
			 */
			NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) override;

		private:
			void GenProgram(NkSLProgramNode *prog);
			void GenDecl(NkSLNode *node);
			void GenVarDecl(NkSLVarDeclNode *v, bool isGlobal = false);
			void GenBlock(NkSLBlockDeclNode *b);
			void GenStruct(NkSLStructDeclNode *s);
			void GenFunction(NkSLFunctionDeclNode *fn);
			void GenStmt(NkSLNode *node);
			NkString GenExpr(NkSLNode *node);
			NkString GenCall(NkSLCallNode *call);
			NkString BuiltinToVkGLSL(const NkString &name, NkSLStage stage);
			NkString LiteralToStr(NkSLLiteralNode *lit);

			// Génère layout(set=N, binding=M) pour un uniform/sampler Vulkan
			NkString LayoutQualifier(const NkSLBinding &b, bool isBlock, bool isStorage, bool isPushConstant,
									 const char *extra = nullptr);

			const NkSLCompileOptions *mOpts = nullptr;
			NkSLStage mStage = NkSLStage::NK_SLStage_Vertex;
			int mAutoSet = 0;
			int mAutoBinding = 0;
			// Vulkan GLSL EXIGE des layout(location=) explicites sur toute l'interface
			// in/out (sinon glslang refuse -> SPIR-V echoue). Auto-assignation dans
			// l'ordre de declaration, compteurs separes in/out.
			int mAutoInLoc = 0;
			int mAutoOutLoc = 0;
	};

	// =============================================================================
	// (15/12/2026) L'INDICE SUR UNE MATRICE, COMMUN AUX DEUX GENERATEURS HLSL (DX11 et DX12 : une
	// regle, un chemin ; arbitrage du coordinateur). En GLSL, M[i] est la COLONNE i ; en HLSL (column_major, M * v ->
	// mul(M, v)), la LIGNE i. Une matrice indicee s'emet donc transpose(M)[i]. Definis dans NkSLCodeGenHLSL.cpp.
	// =============================================================================
	/**
	 * @fn NkSLInnerIndex
	 * @brief Le nom sous un double indice : pour models[k][i], le nœud de models (élément d'un tableau de matrices).
	 * @param idx L'indice extérieur.
	 * @return Le nœud du nom (identifiant ou membre) quand idx->array est lui-même un indice sur un nom, sinon nullptr.
	 * @note Son texte émis est passé à NkSLIndexHLSL comme innerArray.
	 */
	NkSLNode *NkSLInnerIndex(NkSLIndexNode *idx);
	/**
	 * @fn NkSLIndexHLSL
	 * @brief Le texte HLSL d'un accès indexé : transpose(M)[i] quand l'objet indexé est une matrice, sinon tab[i].
	 * @param idx        Le nœud d'indice (sa forme dit comment reconnaître une matrice).
	 * @param tab        Le texte émis de idx->array.
	 * @param innerArray Le texte émis du nom rendu par NkSLInnerIndex, ou vide.
	 * @param index      Le texte émis de idx->index.
	 * @param singles    Les noms des matrices seules connues du générateur (comparés sans la casse).
	 * @param arrays     Les noms des tableaux de matrices connus du générateur (comparés sans la casse).
	 * @return Le texte de l'accès.
	 * @note Une matrice est : un nom (ou un membre « .nom ») de singles absent de arrays ; l'élément d'un tableau de
	 *       arrays ; le résultat d'un constructeur matN, matNxM, de transpose ou de inverse.
	 *       NK_MUTATION_INDICE_LIGNE=1 rend l'ancienne traduction (contre-épreuve des bancs).
	 */
	NkString NkSLIndexHLSL(NkSLIndexNode *idx, const NkString &tab, const NkString &innerArray, const NkString &index,
						   const NkVector<NkString> &singles, const NkVector<NkString> &arrays);
	/**
	 * @fn NkSLScanMatrixLocals
	 * @brief Relève les variables locales de type matrice d'un sous-arbre (corps de fonction).
	 * @param node    La racine du sous-arbre ; nulle : rien.
	 * @param singles Reçoit les noms des matrices seules, en minuscules (ajoutés, la liste n'est pas vidée).
	 * @param arrays  Reçoit les noms des tableaux de matrices, en minuscules.
	 */
	void NkSLScanMatrixLocals(NkSLNode *node, NkVector<NkString> &singles, NkVector<NkString> &arrays);

	// =============================================================================
	// HLSL : DirectX 11 (SM5, fxc, register classiques)
	//
	// register(bN)  cbuffer
	// register(tN)  Texture2D / StructuredBuffer
	// register(sN)  SamplerState
	// register(uN)  RWTexture2D / RWStructuredBuffer
	// =============================================================================
	/**
	 * @class NkSLCodeGenHLSL_DX11
	 * @brief Générateur HLSL pour DirectX 11 (SM 5, fxc, registres b, t, s, u classiques).
	 * @ingroup NKSL
	 */
	class NkSLCodeGenHLSL_DX11 : public NkSLCodeGenBase {
		public:
			/**
			 * @brief Crée le générateur HLSL DirectX 11 (cible NK_SLTarget_HLSL_DX11).
			 */
			NkSLCodeGenHLSL_DX11() : NkSLCodeGenBase(NkSLTarget::NK_SLTarget_HLSL_DX11) {
			}

			/**
			 * @brief Génère le HLSL SM 5 d'un étage (voir NkSLCodeGenBase::Generate).
			 * @param ast   Le programme analysé.
			 * @param stage L'étage à générer.
			 * @param opts  Les options de compilation.
			 * @return Le texte HLSL dans source, ou les erreurs.
			 */
			NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) override;
			/**
			 * @fn IntrinsicToHLSLStatic
			 * @brief Le nom HLSL d'une fonction intégrée NkSL (mix devient lerp, fract devient frac...).
			 * @param name Le nom NkSL (GLSL).
			 * @return Le nom HLSL ; le nom reçu quand il n'a pas d'équivalent connu.
			 */
			static NkString IntrinsicToHLSLStatic(const NkString &name);

		private:
			void CollectDecls(NkSLProgramNode *prog);
			void GenProgram(NkSLProgramNode *prog);
			void GenDecl(NkSLNode *node);
			void GenVarDecl(NkSLVarDeclNode *v, bool isGlobal = false);
			void GenCBuffer(NkSLBlockDeclNode *b);
			void GenSBuffer(NkSLBlockDeclNode *b);
			void GenStruct(NkSLStructDeclNode *s);
			void GenFunction(NkSLFunctionDeclNode *fn);
			void GenInputOutputStructs();
			void GenGeometryShaderPrefix(NkSLStage stage);
			void GenTessellationShaders(NkSLProgramNode *prog);
			void GenStructuredBuffer(NkSLBlockDeclNode *b);
			void GenBindlessHeader();
			void GenStmt(NkSLNode *node);
			NkString GenExpr(NkSLNode *node);
			NkString GenCall(NkSLCallNode *call);
			NkString TypeToHLSL(NkSLTypeNode *t);
			NkString BaseTypeToHLSL(NkSLBaseType t);
			NkString BuiltinToHLSL(const NkString &name, NkSLStage stage);
			NkString SemanticFor(NkSLVarDeclNode *v, NkSLStage stage, bool isInput, bool isFragOut, int autoIndex);
			NkString IntrinsicToHLSL(const NkString &name);
			NkString LiteralToStr(NkSLLiteralNode *lit);

			const NkSLCompileOptions *mOpts = nullptr;
			NkSLStage mStage;
			NkString mInputStructName, mOutputStructName;
			NkVector<NkSLVarDeclNode *> mInputVars, mOutputVars, mUniforms;
			NkVector<NkSLBlockDeclNode *> mCBuffers, mSBuffers;
			NkVector<NkString> mMatrixNames;
			// (15/12/2026) L'INDICE SUR UNE MATRICE (NK_SLNodeKind_Expr_Index) : les noms des
			// matrices SEULES (membres de cbuffer prefixes, membres de struct, locales en minuscules, uniformes
			// globales) et des TABLEAUX de matrices (models[128] : models[i] est une matrice, models[i][j] une
			// colonne). Voir NkSLCodeGenHLSL.cpp.
			NkVector<NkString> mIndexedMatrixNames, mMatrixArrayNames;
			// (15/12/2026) L'ECHANTILLONNEUR DU MATERIAU : une texture 2D de la classe « wrap » au
			// binding < 12 lit l'echantillonneur de SON descripteur (<nom>_smp, registre s<binding>), comme Vulkan ; le
			// reste lit le bassin s12..s15. Voir NkSLCodeGenHLSL.cpp. mTexParams : les parametres sampler2D de la
			// fonction en cours ; mFunctions : les fonctions du programme (leurs parametres disent ou l'appel passe
			// aussi l'echantillonneur).
			bool HasOwnSampler(NkSLVarDeclNode *v) const;
			NkString SamplerName(const NkString &texObj) const;
			bool IsTextureParameter(const NkString &function, uint32 nbArgs, uint32 i) const;
			NkVector<NkString> mTexParams;
			NkVector<NkSLFunctionDeclNode *> mFunctions;
			bool mWritesDepth = false;
			// Vrai pendant le corps de l'entry point quand main retourne une struct
			// (PS_Output/VS_Output) : un `return;` nu doit devenir `return output;`.
			bool mInEntryReturnsStruct = false;
			// Compteur de binding PARTAGE (b/t/s/u) : le device DX mappe binding->slot.
			// Doit matcher le compteur partage du cote demo (ubo=0, shadow=1, albedo=2).
			int mReg = 0;
	};

	/**
	 * @typedef NkSLCodeGenHLSL
	 * @brief Ancien nom du générateur HLSL DX11, gardé pour la compatibilité.
	 * @ingroup NKSL
	 */
	using NkSLCodeGenHLSL = NkSLCodeGenHLSL_DX11;

	// =============================================================================
	// HLSL : DirectX 12 (SM6+, dxc, space N, wave ops)
	//
	// Différences majeures par rapport à NK_SLTarget_HLSL_DX11 :
	//   - #pragma pack_matrix(column_major)  (identique DX11)
	//   - register(bN, spaceM) / register(tN, spaceM) / etc.
	//   - RootSignature inline si opts.dx12InlineRootSignature
	//   - Wave Intrinsics SM6.0 : WaveGetLaneCount, WaveActiveSum, etc.
	//   - Mesh/Task shaders SM6.5 (via NkSLCodeGenAdvanced)
	//   - Bindless SM6.6 : ResourceDescriptorHeap[idx] / SamplerDescriptorHeap[idx]
	//     si opts.dx12BindlessHeap
	//   - SM6 → #define NKSL_SM  60  (SM6.0), 65 (SM6.5), 66 (SM6.6) etc.
	// =============================================================================
	/**
	 * @class NkSLCodeGenHLSL_DX12
	 * @brief Générateur HLSL pour DirectX 12 (SM 6 et plus, dxc, register space, opérations de vague, sans liaison).
	 * @ingroup NKSL
	 */
	class NkSLCodeGenHLSL_DX12 : public NkSLCodeGenBase {
		public:
			/**
			 * @brief Crée le générateur HLSL DirectX 12 (cible NK_SLTarget_HLSL_DX12).
			 */
			NkSLCodeGenHLSL_DX12() : NkSLCodeGenBase(NkSLTarget::NK_SLTarget_HLSL_DX12) {
			}

			/**
			 * @brief Génère le HLSL SM 6 d'un étage (voir NkSLCodeGenBase::Generate).
			 * @param ast   Le programme analysé.
			 * @param stage L'étage à générer.
			 * @param opts  Les options de compilation.
			 * @return Le texte HLSL dans source, ou les erreurs.
			 */
			NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) override;
			/**
			 * @fn IntrinsicToHLSLStatic
			 * @brief Le nom HLSL d'une fonction intégrée ou d'un constructeur NkSL (vec3 devient float3, mix lerp...).
			 * @param name Le nom NkSL (GLSL).
			 * @return Le nom HLSL ; le nom reçu quand il est identique en HLSL (abs, sin, pow, clamp...).
			 */
			static NkString IntrinsicToHLSLStatic(const NkString &name);

		private:
			void CollectDecls(NkSLProgramNode *prog);
			void GenProgram(NkSLProgramNode *prog);
			void GenDecl(NkSLNode *node);
			void GenVarDecl(NkSLVarDeclNode *v, bool isGlobal = false);
			void GenCBuffer(NkSLBlockDeclNode *b);
			void GenSBuffer(NkSLBlockDeclNode *b);
			void GenStruct(NkSLStructDeclNode *s);
			void GenFunction(NkSLFunctionDeclNode *fn);
			void GenInputOutputStructs();
			// DX12-specific
			void GenRootSignature();
			void GenBindlessHeader();
			NkString RegisterDecl(const char *regType, int slot, int space) const;
			NkString WaveIntrinsicToDX12(const NkString &name);
			void GenStmt(NkSLNode *node);
			NkString GenExpr(NkSLNode *node);
			NkString GenCall(NkSLCallNode *call);
			NkString TypeToHLSL(NkSLTypeNode *t);
			NkString BaseTypeToHLSL(NkSLBaseType t);
			NkString BuiltinToHLSL(const NkString &name, NkSLStage stage);
			NkString SemanticFor(NkSLVarDeclNode *v, NkSLStage stage, bool isInput, bool isFragOut, int autoIndex);
			NkString IntrinsicToHLSL(const NkString &name);
			NkString LiteralToStr(NkSLLiteralNode *lit);

			const NkSLCompileOptions *mOpts = nullptr;
			NkSLStage mStage;
			NkString mInputStructName, mOutputStructName;
			NkVector<NkSLVarDeclNode *> mInputVars, mOutputVars, mUniforms;
			NkVector<NkSLBlockDeclNode *> mCBuffers, mSBuffers;
			NkVector<NkString> mMatrixNames;
			// (15/12/2026) L'INDICE SUR UNE MATRICE, comme DX11 (NkSLIndexHLSL) : les matrices
			// SEULES (membres de cbuffer prefixes, de push constants, de struct, locales, globales) et les TABLEAUX.
			NkVector<NkString> mIndexedMatrixNames, mMatrixArrayNames;
			bool mWritesDepth = false;
			// Vrai pendant le corps de l'entry point (main retourne une struct) → `return;` nu
			// devient `return output;`.
			bool mInEntryReturnsStruct = false;
			// Register counters par slot type (DX12 utilise space séparé)
			// Compteur de binding PARTAGE (b/t/s/u). Le device DX mappe le numero de
			// binding du descripteur directement sur le slot du registre, et le demo binde
			// avec un compteur partage (ubo=0, shadow=1, albedo=2) comme GLSL. Donc le
			// registre HLSL doit = ce numero partage (ubo->b0, shadow->t1/s1, albedo->t2/s2)
			// et NON des compteurs separes par namespace (qui donnaient shadow->t0, albedo->t1).
			int mReg = 0;
	};

	// =============================================================================
	// MSL (générateur natif depuis AST)
	// =============================================================================
	/**
	 * @class NkSLCodeGen_MSL
	 * @brief Générateur MSL (Metal) natif, écrit directement depuis l'arbre syntaxique.
	 * @ingroup NKSL
	 */
	class NkSLCodeGen_MSL : public NkSLCodeGenBase {
		public:
			/**
			 * @brief Crée le générateur MSL natif (cible NK_SLTarget_MSL).
			 */
			NkSLCodeGen_MSL() : NkSLCodeGenBase(NkSLTarget::NK_SLTarget_MSL) {
			}

			/**
			 * @brief Génère le MSL d'un étage, directement depuis l'arbre (voir NkSLCodeGenBase::Generate).
			 * @param ast   Le programme analysé.
			 * @param stage L'étage à générer.
			 * @param opts  Les options de compilation.
			 * @return Le texte MSL dans source, ou les erreurs.
			 */
			NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) override;

		private:
			void CollectDecls(NkSLProgramNode *prog);
			void GenProgram(NkSLProgramNode *prog);
			void GenDecl(NkSLNode *node);
			void GenVarDecl(NkSLVarDeclNode *v, bool inStruct = false);
			void GenStruct(NkSLStructDeclNode *s);
			void GenFunction(NkSLFunctionDeclNode *fn);
			void GenInputOutputStructs();
			NkString BuildEntryPointSignature(NkSLFunctionDeclNode *fn);
			void GenStmt(NkSLNode *node);
			NkString GenExpr(NkSLNode *node);
			NkString GenCall(NkSLCallNode *call);
			NkString TypeToMSL(NkSLTypeNode *t);
			NkString BaseTypeToMSL(NkSLBaseType t);
			NkString BuiltinToMSL(const NkString &name, NkSLStage stage);
			NkString IntrinsicToMSL(const NkString &name);
			NkString AddressSpaceFor(NkSLStorageQual s);
			NkString LiteralToStr(NkSLLiteralNode *lit);

			const NkSLCompileOptions *mOpts = nullptr;
			NkSLStage mStage;
			NkVector<NkSLVarDeclNode *> mInputVars, mOutputVars, mUniformVars;
			NkVector<NkSLBlockDeclNode *> mBufferDecls;
			bool mWritesDepth = false;
	};

	// =============================================================================
	// MSL via SPIRV-Cross (chemin alternatif plus robuste pour les cas edge)
	// =============================================================================
	/**
	 * @class NkSLCodeGenMSLSpirvCross
	 * @brief Générateur MSL par SPIRV-Cross : arbre vers GLSL Vulkan, puis SPIR-V (glslang), puis MSL.
	 * @ingroup NKSL
	 * @note Sans SPIRV-Cross ou sans compilateur SPIR-V, Generate se replie sur NkSLCodeGen_MSL (le résultat
	 *       garde la cible NK_SLTarget_MSL_SPIRV_Cross).
	 */
	class NkSLCodeGenMSLSpirvCross : public NkSLCodeGenBase {
		public:
			/**
			 * @brief Crée le générateur MSL par SPIRV-Cross (cible NK_SLTarget_MSL_SPIRV_Cross).
			 */
			NkSLCodeGenMSLSpirvCross() : NkSLCodeGenBase(NkSLTarget::NK_SLTarget_MSL_SPIRV_Cross) {
			}

			/**
			 * @brief Génère le MSL d'un étage en passant par SPIR-V et SPIRV-Cross (voir la classe).
			 * @param ast   Le programme analysé.
			 * @param stage L'étage à générer.
			 * @param opts  Les options de compilation.
			 * @return Le texte MSL dans source, ou les erreurs.
			 */
			NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) override;
			/**
			 * @fn GenerateFromSPIRV
			 * @brief Traduit du SPIR-V déjà compilé en MSL par SPIRV-Cross.
			 * @param spirvWords Les mots SPIR-V d'un étage.
			 * @param stage      L'étage.
			 * @param opts       Les options (version MSL, plateforme...).
			 * @return Le résultat MSL ; sans SPIRV-Cross dans la construction (NKSL_HAS_SPIRV_CROSS), une erreur.
			 */
			NkSLCompileResult GenerateFromSPIRV(const NkVector<uint32> &spirvWords, NkSLStage stage,
												const NkSLCompileOptions &opts);

		private:
			NkSLCompileResult SPIRVToMSL(const NkVector<uint32> &spirvWords, NkSLStage stage,
										 const NkSLCompileOptions &opts);
	};

	// =============================================================================
	// C++ Software Rasterizer
	// =============================================================================
	/**
	 * @class NkSLCodeGenCPP
	 * @brief Générateur C++ : traduit un étage en code C++ pour le rendu logiciel.
	 * @ingroup NKSL
	 */
	class NkSLCodeGenCPP : public NkSLCodeGenBase {
		public:
			/**
			 * @brief Crée le générateur C++ du rendu logiciel (cible NK_SLTarget_Cplusplus).
			 */
			NkSLCodeGenCPP() : NkSLCodeGenBase(NkSLTarget::NK_SLTarget_Cplusplus) {
			}

			/**
			 * @brief Génère le C++ d'un étage pour le rendu logiciel (voir NkSLCodeGenBase::Generate).
			 * @param ast   Le programme analysé.
			 * @param stage L'étage à générer.
			 * @param opts  Les options de compilation.
			 * @return Le texte C++ dans source, ou les erreurs.
			 */
			NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) override;

		private:
			void GenProgram(NkSLProgramNode *prog);
			void GenDecl(NkSLNode *node);
			void GenFunction(NkSLFunctionDeclNode *fn, bool asEntry = false);
			void GenStmt(NkSLNode *node);
			NkString GenExpr(NkSLNode *node);
			NkString GenCall(NkSLCallNode *call);
			NkString TypeToCPP(NkSLTypeNode *t);
			NkString BaseTypeToCPP(NkSLBaseType t);
			NkString IntrinsicToCPP(const NkString &name);
			NkString LiteralToStr(NkSLLiteralNode *lit);

			const NkSLCompileOptions *mOpts = nullptr;
			NkSLStage mStage = NkSLStage::NK_SLStage_Vertex;
	};

	// =============================================================================
	// NkSLReflector : extraction automatique des bindings depuis l'AST
	// =============================================================================
	/**
	 * @class NkSLReflector
	 * @brief Relève les liaisons d'un programme (ressources, entrées de sommets, sorties) depuis l'arbre.
	 * @ingroup NKSL
	 */
	class NkSLReflector {
		public:
			/**
			 * @fn Reflect
			 * @brief Relève les ressources, entrées et sorties d'un étage, et la taille de groupe de calcul.
			 * @param ast   L'arbre syntaxique (lu) ; nul : une réflexion vide.
			 * @param stage L'étage relevé.
			 * @return La réflexion ; une ressource sans liaison explicite reçoit la suivante libre, en partant de 0
			 *         à chaque appel.
			 */
			NkSLReflection Reflect(NkSLProgramNode *ast, NkSLStage stage);

			/**
			 * @fn GenerateLayoutJSON
			 * @brief Décrit une réflexion en JSON.
			 * @param reflection La réflexion à décrire.
			 * @return Un objet JSON aux tableaux « resources », « vertex_inputs » et « stage_outputs ».
			 */
			NkString GenerateLayoutJSON(const NkSLReflection &reflection);
			/**
			 * @fn GenerateLayoutCPP
			 * @brief Écrit le code C++ qui remplit un NkDescriptorSetLayoutDesc d'après une réflexion.
			 * @param reflection La réflexion à traduire.
			 * @param varName    Le nom de la variable déclarée dans le code (« layout » par défaut).
			 * @return Le code C++, marqué comme généré.
			 */
			NkString GenerateLayoutCPP(const NkSLReflection &reflection, const NkString &varName = "layout");

		private:
			void ReflectDecl(NkSLNode *node, NkSLStage stage, NkSLReflection &out);
			void ReflectVarDecl(NkSLVarDeclNode *v, NkSLStage stage, NkSLReflection &out);
			void ReflectBlockDecl(NkSLBlockDeclNode *b, NkSLStage stage, NkSLReflection &out);
			void ReflectFunction(NkSLFunctionDeclNode *fn, NkSLStage stage, NkSLReflection &out);

			uint32 ComputeBlockSize(NkSLBlockDeclNode *b);
			uint32 ComputeMemberSize(NkSLVarDeclNode *m);

			int mAutoBinding = 0;
			int mAutoLocation = 0;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLCODEGEN_H__
