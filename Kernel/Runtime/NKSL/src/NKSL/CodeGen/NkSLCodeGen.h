// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkSLCodeGen.h  — v4.0
// NOUVEAUTÉS :
//   - NkSLCodeGenGLSLVulkan  : backend GLSL 4.50 pour Vulkan
//     (layout(set=N,binding=M), #extension GL_KHR_vulkan_glsl, subpassInput…)
//   - NkSLCodeGenHLSL_DX12   : backend HLSL SM6+ pour DirectX 12
//     (register spaceN, inline RootSignature, wave ops, bindless heap SM6.6)
//   - NkSLCodeGenHLSL_DX11   : renommé depuis NkSLCodeGenHLSL (alias maintenu)
// =============================================================================
#include "NKSL/Core/NkSLAST.h"

namespace nkentseu {

	// Utilitaires libres partagés par tous les backends
	const char *NkSLBaseTypeName(NkSLBaseType t);
	NkString NkSLTypeName(NkSLBaseType t);

	// =============================================================================
	// Taille en bytes d'un type de base (std140 pour les UBO)
	// =============================================================================
	inline uint32 NkSLBaseTypeSize(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_BOOL:
			case NkSLBaseType::NK_INT:
			case NkSLBaseType::NK_UINT:
			case NkSLBaseType::NK_FLOAT:
				return 4;
			case NkSLBaseType::NK_DOUBLE:
				return 8;
			case NkSLBaseType::NK_HALF: // FP16 natif (additif) — 2 octets
				return 2;
			case NkSLBaseType::NK_IVEC2:
			case NkSLBaseType::NK_UVEC2:
			case NkSLBaseType::NK_VEC2:
				return 8;
			case NkSLBaseType::NK_DVEC2:
				return 16;
			case NkSLBaseType::NK_IVEC3:
			case NkSLBaseType::NK_UVEC3:
			case NkSLBaseType::NK_VEC3:
				return 12;
			case NkSLBaseType::NK_DVEC3:
				return 24;
			case NkSLBaseType::NK_IVEC4:
			case NkSLBaseType::NK_UVEC4:
			case NkSLBaseType::NK_VEC4:
				return 16;
			case NkSLBaseType::NK_DVEC4:
				return 32;
			case NkSLBaseType::NK_MAT2:
				return 16;
			case NkSLBaseType::NK_MAT3:
				return 48; // std140 : mat3 = 3 × vec4
			case NkSLBaseType::NK_MAT4:
				return 64;
			default:
				return 0;
		}
	}

	inline uint32 NkSLBaseTypeComponents(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_VEC2:
			case NkSLBaseType::NK_IVEC2:
			case NkSLBaseType::NK_UVEC2:
			case NkSLBaseType::NK_DVEC2:
				return 2;
			case NkSLBaseType::NK_VEC3:
			case NkSLBaseType::NK_IVEC3:
			case NkSLBaseType::NK_UVEC3:
			case NkSLBaseType::NK_DVEC3:
				return 3;
			case NkSLBaseType::NK_VEC4:
			case NkSLBaseType::NK_IVEC4:
			case NkSLBaseType::NK_UVEC4:
			case NkSLBaseType::NK_DVEC4:
				return 4;
			case NkSLBaseType::NK_MAT2:
				return 4;
			case NkSLBaseType::NK_MAT3:
				return 9;
			case NkSLBaseType::NK_MAT4:
				return 16;
			default:
				return 1;
		}
	}

	// =============================================================================
	// FP16 natif (additif) — injection d'un #extension GLSL après coup.
	//
	// Les générateurs GLSL / GLSL-Vulkan émettent leur en-tête (#version, puis
	// éventuellement d'autres #extension) AVANT de générer le corps ; au moment
	// d'écrire l'en-tête on ne sait pas encore si `float16_t` sera utilisé plus
	// loin dans le shader. Plutôt que de complexifier le flux d'émission existant
	// (pré-passe de scan de l'AST), on post-traite le texte déjà généré : si le
	// jeton `needle` apparaît quelque part dans la sortie, on insère la ligne
	// d'extension juste après la ligne `#version`. Pur post-traitement additif,
	// ne modifie aucun chemin d'émission existant.
	// =============================================================================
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
	class NkSLCodeGenBase {
		public:
			explicit NkSLCodeGenBase(NkSLTarget target) : mTarget(target) {
			}

			virtual ~NkSLCodeGenBase() = default;
			virtual NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage,
											   const NkSLCompileOptions &opts) = 0;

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

	// Mappe un format d'image NkSL ("r32f"/"rgba8"/"rgba16f"...) vers le type
	// d'élément HLSL d'un RWTexture2D (cs_5_0/cs_6_0). Défaut float4.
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

	// Mappe un format d'image NkSL vers le type d'élément MSL (texture2d<T,...>).
	inline const char *NkSLImageFormatToMSLElem(const NkString &fmt) {
		if (fmt == "r32i" || fmt == "r16i" || fmt == "r8i" || fmt == "rgba32i" || fmt == "rgba16i" || fmt == "rgba8i")
			return "int";
		if (fmt == "r32ui" || fmt == "r16ui" || fmt == "r8ui" || fmt == "rgba32ui" || fmt == "rgba16ui" ||
			fmt == "rgba8ui")
			return "uint";
		return "float"; // formats float et normalisés (r32f, rgba8, rgba16f...)
	}

	// =============================================================================
	// GLSL — OpenGL 4.30+ (bindings aplatis, pas de set=)
	// =============================================================================
	class NkSLCodeGenGLSL : public NkSLCodeGenBase {
		public:
			NkSLCodeGenGLSL() : NkSLCodeGenBase(NkSLTarget::NK_GLSL) {
			}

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
			NkSLStage mStage = NkSLStage::NK_VERTEX;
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
					NkSLBaseType type = NkSLBaseType::NK_FLOAT;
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
	// GLSL — Vulkan 4.50+ (layout(set=N, binding=M), extensions VK)
	//
	// Différences majeures par rapport à NK_GLSL :
	//   - #version 450 + #extension GL_KHR_vulkan_glsl : require
	//   - layout(set=N, binding=M) sur tous les uniforms/samplers (obligatoire)
	//   - push_constant : layout(push_constant) uniform Block { ... }
	//   - subpassInput / subpassLoad() pour les input attachments
	//   - gl_BaseVertex, gl_BaseInstance (si opts.vkDrawParams)
	//   - Pas de layout(binding=) aplatit — on conserve les set/binding d'origine
	//   - gl_VertexIndex, gl_InstanceIndex au lieu de gl_VertexID, gl_InstanceID
	// =============================================================================
	class NkSLCodeGenGLSLVulkan : public NkSLCodeGenBase {
		public:
			NkSLCodeGenGLSLVulkan() : NkSLCodeGenBase(NkSLTarget::NK_GLSL_VULKAN) {
			}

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
			NkSLStage mStage = NkSLStage::NK_VERTEX;
			int mAutoSet = 0;
			int mAutoBinding = 0;
			// Vulkan GLSL EXIGE des layout(location=) explicites sur toute l'interface
			// in/out (sinon glslang refuse -> SPIR-V echoue). Auto-assignation dans
			// l'ordre de declaration, compteurs separes in/out.
			int mAutoInLoc = 0;
			int mAutoOutLoc = 0;
	};

	// =============================================================================
	// (15/12/2026, rendu-tr-socle-10) L'INDICE SUR UNE MATRICE, COMMUN AUX DEUX GENERATEURS HLSL (DX11 et DX12 : une
	// regle, un chemin ; arbitrage du coordinateur). En GLSL, M[i] est la COLONNE i ; en HLSL (column_major, M * v ->
	// mul(M, v)), la LIGNE i. Une matrice indicee s'emet donc transpose(M)[i]. Definis dans NkSLCodeGenHLSL.cpp.
	//  - NkSL_IndiceDedans : quand idx->array est lui-meme un indice sur un nom (models[k], l'element d'un tableau de
	//    matrices), le noeud de ce nom (son texte emis est `tabDedans`), sinon nullptr ;
	//  - NkSL_IndiceHLSL : le texte de l'indice ; `tab` et `indice` sont les textes emis de idx->array et idx->index ;
	//    `seules` et `tableaux` les noms des matrices seules et des tableaux de matrices connus du generateur ;
	//    NK_MUTATION_INDICE_LIGNE=1 rend l'ancienne traduction (la contre-epreuve des bancs) ;
	//  - NkSL_ScanLocalesMatricesIndice : les locales de type matrice d'un corps de fonction, seules ou tableaux.
	// =============================================================================
	NkSLNode *NkSL_IndiceDedans(NkSLIndexNode *idx);
	NkString NkSL_IndiceHLSL(NkSLIndexNode *idx, const NkString &tab, const NkString &tabDedans, const NkString &indice,
							 const NkVector<NkString> &seules, const NkVector<NkString> &tableaux);
	void NkSL_ScanLocalesMatricesIndice(NkSLNode *node, NkVector<NkString> &seules, NkVector<NkString> &tableaux);

	// =============================================================================
	// HLSL — DirectX 11 (SM5, fxc, register classiques)
	//
	// register(bN)  cbuffer
	// register(tN)  Texture2D / StructuredBuffer
	// register(sN)  SamplerState
	// register(uN)  RWTexture2D / RWStructuredBuffer
	// =============================================================================
	class NkSLCodeGenHLSL_DX11 : public NkSLCodeGenBase {
		public:
			NkSLCodeGenHLSL_DX11() : NkSLCodeGenBase(NkSLTarget::NK_HLSL_DX11) {
			}

			NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) override;
			static NkString IntrinsicToHLSL_Static(const NkString &name);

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
			// (15/12/2026, rendu-tr-socle-9) L'INDICE SUR UNE MATRICE (NK_EXPR_INDEX) : les noms des matrices SEULES
			// (membres de cbuffer prefixes, membres de struct, locales en minuscules, uniformes globales) et des TABLEAUX
			// de matrices (models[128] : models[i] est une matrice, models[i][j] une colonne). Voir NkSLCodeGenHLSL.cpp.
			NkVector<NkString> mMatriceIndiceNoms, mMatriceTableauNoms;
			// (15/12/2026, rendu-tr-socle-11) L'ECHANTILLONNEUR DU MATERIAU : une texture 2D de la classe « wrap » au binding
			// < 12 lit l'echantillonneur de SON descripteur (<nom>_smp, registre s<binding>), comme Vulkan ; le reste lit le
			// bassin s12..s15. Voir NkSLCodeGenHLSL.cpp. mTexParams : les parametres sampler2D de la fonction en cours ;
			// mFonctions : les fonctions du programme (leurs parametres disent ou l'appel passe aussi l'echantillonneur).
			bool EchantillonneurPropre(NkSLVarDeclNode *v) const;
			NkString NomEchantillonneur(const NkString &texObj) const;
			bool ParametreTexture(const NkString &fonction, uint32 nbArgs, uint32 i) const;
			NkVector<NkString> mTexParams;
			NkVector<NkSLFunctionDeclNode *> mFonctions;
			bool mWritesDepth = false;
			// Vrai pendant le corps de l'entry point quand main retourne une struct
			// (PS_Output/VS_Output) : un `return;` nu doit devenir `return output;`.
			bool mInEntryReturnsStruct = false;
			// Compteur de binding PARTAGE (b/t/s/u) : le device DX mappe binding->slot.
			// Doit matcher le compteur partage du cote demo (ubo=0, shadow=1, albedo=2).
			int mReg = 0;
	};

	// Alias de rétrocompatibilité — l'ancien NkSLCodeGenHLSL pointe sur DX11
	using NkSLCodeGenHLSL = NkSLCodeGenHLSL_DX11;

	// =============================================================================
	// HLSL — DirectX 12 (SM6+, dxc, space N, wave ops)
	//
	// Différences majeures par rapport à NK_HLSL_DX11 :
	//   - #pragma pack_matrix(column_major)  (identique DX11)
	//   - register(bN, spaceM) / register(tN, spaceM) / etc.
	//   - RootSignature inline si opts.dx12InlineRootSignature
	//   - Wave Intrinsics SM6.0 : WaveGetLaneCount, WaveActiveSum, etc.
	//   - Mesh/Task shaders SM6.5 (via NkSLCodeGenAdvanced)
	//   - Bindless SM6.6 : ResourceDescriptorHeap[idx] / SamplerDescriptorHeap[idx]
	//     si opts.dx12BindlessHeap
	//   - SM6 → #define NKSL_SM  60  (SM6.0), 65 (SM6.5), 66 (SM6.6) etc.
	// =============================================================================
	class NkSLCodeGenHLSL_DX12 : public NkSLCodeGenBase {
		public:
			NkSLCodeGenHLSL_DX12() : NkSLCodeGenBase(NkSLTarget::NK_HLSL_DX12) {
			}

			NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) override;
			static NkString IntrinsicToHLSL_Static(const NkString &name);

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
			// (15/12/2026, rendu-tr-socle-10) L'INDICE SUR UNE MATRICE, comme DX11 (NkSL_IndiceHLSL) : les matrices
			// SEULES (membres de cbuffer prefixes, de push constants, de struct, locales, globales) et les TABLEAUX.
			NkVector<NkString> mMatriceIndiceNoms, mMatriceTableauNoms;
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
	class NkSLCodeGen_MSL : public NkSLCodeGenBase {
		public:
			NkSLCodeGen_MSL() : NkSLCodeGenBase(NkSLTarget::NK_MSL) {
			}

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
	class NkSLCodeGenMSLSpirvCross : public NkSLCodeGenBase {
		public:
			NkSLCodeGenMSLSpirvCross() : NkSLCodeGenBase(NkSLTarget::NK_MSL_SPIRV_CROSS) {
			}

			NkSLCompileResult Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) override;
			NkSLCompileResult GenerateFromSPIRV(const NkVector<uint32> &spirvWords, NkSLStage stage,
												const NkSLCompileOptions &opts);

		private:
			NkSLCompileResult SPIRVToMSL(const NkVector<uint32> &spirvWords, NkSLStage stage,
										 const NkSLCompileOptions &opts);
	};

	// =============================================================================
	// C++ Software Rasterizer
	// =============================================================================
	class NkSLCodeGenCPP : public NkSLCodeGenBase {
		public:
			NkSLCodeGenCPP() : NkSLCodeGenBase(NkSLTarget::NK_CPLUSPLUS) {
			}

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
			NkSLStage mStage = NkSLStage::NK_VERTEX;
	};

	// =============================================================================
	// NkSLReflector — extraction automatique des bindings depuis l'AST
	// =============================================================================
	class NkSLReflector {
		public:
			NkSLReflection Reflect(NkSLProgramNode *ast, NkSLStage stage);

			NkString GenerateLayoutJSON(const NkSLReflection &reflection);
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
