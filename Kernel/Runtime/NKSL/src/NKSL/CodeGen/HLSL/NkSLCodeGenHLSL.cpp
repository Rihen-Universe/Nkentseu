/**
 * @file NkSLCodeGenHLSL.cpp
 * @brief Génération HLSL SM5+ depuis l'AST NkSL.
 * @details Différences majeures GLSL→HLSL :
 *          - Les in/out deviennent des structs avec semantics
 *          - Les uniform blocks deviennent des cbuffer
 *          - Les samplers et textures sont séparés
 *          - mat4 → float4x4 (row-major vs column-major !)
 *          - mul() pour la multiplication matricielle
 *          - saturate(), lerp() etc. au lieu de clamp(), mix()
 *          - SV_Position, SV_Target, SV_Depth etc.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSL/CodeGen/NkSLCodeGen.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKContainers/String/NkFormat.h"
#include "NKPlatform/NkEnv.h" // (15/12/2026) NK_MUTATION_INDICE_LIGNE, la contre-epreuve de l'indice sur une matrice

namespace nkentseu {

	// Scan récursif pour détecter si gl_FragDepth est écrit dans le corps d'un shader
	// ⚠️ LA MEME REGLE QUE `BuiltinToHLSL`, ET C'EST TOUT L'ENJEU. La REFERENCE
	// (`output._Depth`) et la DECLARATION (`float _Depth : SV_Depth;`) sont
	// decidees a deux endroits ; si les deux ne reconnaissent pas `gl_FragDepth`
	// DE LA MEME FACON, le generateur emet un identifiant que rien ne definit.
	// `BuiltinToHLSL` minuscule avant de comparer ; ce scan-ci comparait la casse
	// exacte. Mesure du 07/09 sur ShadowLinear, meme shader le meme jour :
	//    DX11 -> struct PS_Output { float _Depth : SV_Depth; };
	//    DX12 -> struct NkOutput { };            <- vide, et `output._Depth` ecrit
	// dxc et fxc refusent tous deux, pour la meme raison.
	static bool NkSLIsFragDepth(const NkString &n) {
		NkString c(n);
		c.ToLower();
		return c == "gl_fragdepth";
	}

	static bool ScanWritesDepth(NkSLNode *node) {
		if (!node)
			return false;
		if (node->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Assign) {
			auto *a = static_cast<NkSLAssignNode *>(node);
			if (a->lhs && a->lhs->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Ident) {
				auto *id = static_cast<NkSLIdentNode *>(a->lhs);
				if (NkSLIsFragDepth(id->name))
					return true;
			}
		}
		for (auto *c : node->children)
			if (ScanWritesDepth(c))
				return true;
		return false;
	}

	// Scan récursif des déclarations locales de type matrice dans le corps d'une fonction
	static void ScanLocalMatrices(NkSLNode *node, NkVector<NkString> &out) {
		if (!node)
			return;
		if (node->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Var) {
			auto *v = static_cast<NkSLVarDeclNode *>(node);
			// Variable locale (pas uniforme/in/out) de type matrice
			if (v->type && NkSLTypeIsMatrix(v->type->baseType) &&
				v->storage == NkSLStorageQual::NK_SLStorageQual_None && !v->name.Empty())
				out.PushBack(v->name.ToLower());
		}
		for (auto *c : node->children)
			ScanLocalMatrices(c, out);
	}

	// (15/12/2026) Les locales de type matrice, separees en matrices SEULES et TABLEAUX de matrices
	// (noms en minuscules, comme ScanLocalMatrices), pour l'indice sur une matrice (NK_SLNodeKind_Expr_Index).
	// (15/12/2026) PARTAGEE avec DX12 (NkSLCodeGen.h) : ancien nom static ScanLocalMatricesIndice.
	void NkSLScanMatrixLocals(NkSLNode *node, NkVector<NkString> &singles, NkVector<NkString> &arrays) {
		if (!node)
			return;
		if (node->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Var) {
			auto *v = static_cast<NkSLVarDeclNode *>(node);
			if (v->type && NkSLTypeIsMatrix(v->type->baseType) &&
				v->storage == NkSLStorageQual::NK_SLStorageQual_None && !v->name.Empty()) {
				NkString name = v->name; // copie : ToLower change la chaine sur place
				name.ToLower();
				(v->type->arraySize != 0 ? arrays : singles).PushBack(name);
			}
		}
		for (auto *c : node->children)
			NkSLScanMatrixLocals(c, singles, arrays);
	}

	// Le texte emis d'une expression nomme-t-il l'une de ces variables ? Egal, ou fini par « .nom » (membre de struct,
	// slots[i].shadowMatrix). Sans la casse : les locales sont rangees en minuscules.
	static bool NkSLNamesOneOf(const NkString &text, const NkVector<NkString> &names) {
		NkString lower = text; // copies : ToLower change la chaine sur place
		lower.ToLower();
		for (const auto &n : names) {
			NkString nb = n;
			nb.ToLower();
			if (lower == nb || lower.EndsWith(NkString("." + nb).View()))
				return true;
		}
		return false;
	}

	// NK_MUTATION_INDICE_LIGNE=1 : la contre-epreuve du banc, l'ancienne traduction (l'indice recopie tel quel).
	static bool NkSLMutationIndexLine() {
		static const bool sMut = [] {
			const char *m = env::GetEnvVar("NK_MUTATION_INDICE_LIGNE");
			return m && m[0] == '1';
		}();
		return sMut;
	}

	// (15/12/2026) L'element d'un tableau de matrices (models[k], puis [i]) : le noeud du nom, sinon
	// nullptr. Voir NkSLCodeGen.h.
	NkSLNode *NkSLInnerIndex(NkSLIndexNode *idx) {
		if (!idx || !idx->array || idx->array->kind != NkSLNodeKind::NK_SLNodeKind_Expr_Index)
			return nullptr;
		auto *inner = static_cast<NkSLIndexNode *>(idx->array);
		if (inner->array && (inner->array->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Ident ||
							 inner->array->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Member))
			return inner->array;
		return nullptr;
	}

	// (15/12/2026) L'INDICE SUR UNE MATRICE, COMMUN A DX11 ET DX12 (NkSLCodeGen.h). Deplace ici,
	// sans changement de regle, depuis NkSLCodeGenHLSL_DX11::GenExpr (le commentaire de la regle y
	// reste).
	NkString NkSLIndexHLSL(NkSLIndexNode *idx, const NkString &tab, const NkString &innerArray, const NkString &index,
						   const NkVector<NkString> &singles, const NkVector<NkString> &arrays) {
		bool isMatrix = false;
		if (idx && idx->array && !NkSLMutationIndexLine()) {
			const NkSLNodeKind k = idx->array->kind;
			if (k == NkSLNodeKind::NK_SLNodeKind_Expr_Ident || k == NkSLNodeKind::NK_SLNodeKind_Expr_Member)
				isMatrix = NkSLNamesOneOf(tab, singles) && !NkSLNamesOneOf(tab, arrays);
			else if (k == NkSLNodeKind::NK_SLNodeKind_Expr_Index)
				isMatrix = !innerArray.Empty() && NkSLNamesOneOf(innerArray, arrays);
			else if (k == NkSLNodeKind::NK_SLNodeKind_Expr_Call) {
				static const char *kMatFn[] = {"mat2",	 "mat3",   "mat4",		"mat2x2",  "mat2x3",
											   "mat2x4", "mat3x2", "mat3x3",	"mat3x4",  "mat4x2",
											   "mat4x3", "mat4x4", "transpose", "inverse", nullptr};
				const NkString &f = static_cast<NkSLCallNode *>(idx->array)->callee;
				for (int q = 0; kMatFn[q] && !isMatrix; q++)
					isMatrix = (f == kMatFn[q]);
			}
		}
		if (isMatrix)
			return "transpose(" + tab + ")[" + index + "]";
		return tab + "[" + index + "]";
	}

	// static bool NkSLTypeIsMatrix(NkSLBaseType t) {
	//     return t == NkSLBaseType::NK_SLBaseType_Mat2   || t == NkSLBaseType::NK_SLBaseType_Mat3   ||
	//            t == NkSLBaseType::NK_SLBaseType_Mat4   || t == NkSLBaseType::NK_SLBaseType_Mat2x3 ||
	//            t == NkSLBaseType::NK_SLBaseType_Mat2x4 || t == NkSLBaseType::NK_SLBaseType_Mat3x2 ||
	//            t == NkSLBaseType::NK_SLBaseType_Mat3x4 || t == NkSLBaseType::NK_SLBaseType_Mat4x2 ||
	//            t == NkSLBaseType::NK_SLBaseType_Mat4x3;
	// }

	// =============================================================================
	NkString NkSLCodeGenHLSL::BaseTypeToHLSL(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_SLBaseType_Void:
				return "void";
			case NkSLBaseType::NK_SLBaseType_Bool:
				return "bool";
			case NkSLBaseType::NK_SLBaseType_Int:
				return "int";
			case NkSLBaseType::NK_SLBaseType_Ivec2:
				return "int2";
			case NkSLBaseType::NK_SLBaseType_Ivec3:
				return "int3";
			case NkSLBaseType::NK_SLBaseType_Ivec4:
				return "int4";
			case NkSLBaseType::NK_SLBaseType_Uint:
				return "uint";
			case NkSLBaseType::NK_SLBaseType_Uvec2:
				return "uint2";
			case NkSLBaseType::NK_SLBaseType_Uvec3:
				return "uint3";
			case NkSLBaseType::NK_SLBaseType_Uvec4:
				return "uint4";
			case NkSLBaseType::NK_SLBaseType_Float:
				return "float";
			case NkSLBaseType::NK_SLBaseType_Vec2:
				return "float2";
			case NkSLBaseType::NK_SLBaseType_Vec3:
				return "float3";
			case NkSLBaseType::NK_SLBaseType_Vec4:
				return "float4";
			case NkSLBaseType::NK_SLBaseType_Double:
				return "double";
			case NkSLBaseType::NK_SLBaseType_Half: // FP16 natif (additif) : mot-clé HLSL natif
				return "half";
			case NkSLBaseType::NK_SLBaseType_Dvec2:
				return "double2";
			case NkSLBaseType::NK_SLBaseType_Dvec3:
				return "double3";
			case NkSLBaseType::NK_SLBaseType_Dvec4:
				return "double4";
			// HLSL : les matrices sont row-major par défaut mais pour rester compatible
			// avec le code C++ column-major on utilise column_major explicitement
			case NkSLBaseType::NK_SLBaseType_Mat2:
				return "column_major float2x2";
			case NkSLBaseType::NK_SLBaseType_Mat3:
				return "column_major float3x3";
			case NkSLBaseType::NK_SLBaseType_Mat4:
				return "column_major float4x4";
			case NkSLBaseType::NK_SLBaseType_Mat2x3:
				return "column_major float2x3";
			case NkSLBaseType::NK_SLBaseType_Mat2x4:
				return "column_major float2x4";
			case NkSLBaseType::NK_SLBaseType_Mat3x2:
				return "column_major float3x2";
			case NkSLBaseType::NK_SLBaseType_Mat3x4:
				return "column_major float3x4";
			case NkSLBaseType::NK_SLBaseType_Mat4x2:
				return "column_major float4x2";
			case NkSLBaseType::NK_SLBaseType_Mat4x3:
				return "column_major float4x3";
			// Samplers HLSL (texture + sampler séparés ou combinés via SamplerState)
			case NkSLBaseType::NK_SLBaseType_Sampler_2D:
				return "Texture2D";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow:
				return "Texture2D"; // avec SamplerComparisonState
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Array:
				return "Texture2DArray";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Array_Shadow:
				return "Texture2DArray";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube:
				return "TextureCube";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube_Shadow:
				return "TextureCube";
			case NkSLBaseType::NK_SLBaseType_Sampler_3D:
				return "Texture3D";
			case NkSLBaseType::NK_SLBaseType_Isampler_2D:
				return "Texture2D<int4>";
			case NkSLBaseType::NK_SLBaseType_Usampler_2D:
				return "Texture2D<uint4>";
			case NkSLBaseType::NK_SLBaseType_Image_2D:
				return "RWTexture2D<float4>";
			case NkSLBaseType::NK_SLBaseType_Iimage_2D:
				return "RWTexture2D<int4>";
			case NkSLBaseType::NK_SLBaseType_Uimage_2D:
				return "RWTexture2D<uint4>";
			// --- Samplers/images additionnels (HLSL SM5). Cube en UAV -> RWTexture2DArray.
			case NkSLBaseType::NK_SLBaseType_Sampler_1D:
				return "Texture1D";
			case NkSLBaseType::NK_SLBaseType_Sampler_1D_Array:
				return "Texture1DArray";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array:
				return "TextureCubeArray";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array_Shadow:
				return "TextureCubeArray";
			case NkSLBaseType::NK_SLBaseType_Sampler_2_Dms:
				return "Texture2DMS<float4>";
			case NkSLBaseType::NK_SLBaseType_Isampler_1D:
				return "Texture1D<int4>";
			case NkSLBaseType::NK_SLBaseType_Usampler_1D:
				return "Texture1D<uint4>";
			case NkSLBaseType::NK_SLBaseType_Isampler_3D:
				return "Texture3D<int4>";
			case NkSLBaseType::NK_SLBaseType_Usampler_3D:
				return "Texture3D<uint4>";
			case NkSLBaseType::NK_SLBaseType_Isampler_Cube:
				return "TextureCube<int4>";
			case NkSLBaseType::NK_SLBaseType_Usampler_Cube:
				return "TextureCube<uint4>";
			case NkSLBaseType::NK_SLBaseType_Isampler_2D_Array:
				return "Texture2DArray<int4>";
			case NkSLBaseType::NK_SLBaseType_Usampler_2D_Array:
				return "Texture2DArray<uint4>";
			case NkSLBaseType::NK_SLBaseType_Isampler_Cube_Array:
				return "TextureCubeArray<int4>";
			case NkSLBaseType::NK_SLBaseType_Usampler_Cube_Array:
				return "TextureCubeArray<uint4>";
			case NkSLBaseType::NK_SLBaseType_Image_1D:
				return "RWTexture1D<float4>";
			case NkSLBaseType::NK_SLBaseType_Iimage_1D:
				return "RWTexture1D<int4>";
			case NkSLBaseType::NK_SLBaseType_Uimage_1D:
				return "RWTexture1D<uint4>";
			case NkSLBaseType::NK_SLBaseType_Image_3D:
				return "RWTexture3D<float4>";
			case NkSLBaseType::NK_SLBaseType_Iimage_3D:
				return "RWTexture3D<int4>";
			case NkSLBaseType::NK_SLBaseType_Uimage_3D:
				return "RWTexture3D<uint4>";
			case NkSLBaseType::NK_SLBaseType_Image_Cube:
				return "RWTexture2DArray<float4>";
			case NkSLBaseType::NK_SLBaseType_Iimage_Cube:
				return "RWTexture2DArray<int4>";
			case NkSLBaseType::NK_SLBaseType_Uimage_Cube:
				return "RWTexture2DArray<uint4>";
			case NkSLBaseType::NK_SLBaseType_Image_2D_Array:
				return "RWTexture2DArray<float4>";
			case NkSLBaseType::NK_SLBaseType_Iimage_2D_Array:
				return "RWTexture2DArray<int4>";
			case NkSLBaseType::NK_SLBaseType_Uimage_2D_Array:
				return "RWTexture2DArray<uint4>";
			default:
				return "float";
		}
	}

	NkString NkSLCodeGenHLSL::TypeToHLSL(NkSLTypeNode *t) {
		if (!t)
			return "void";
		// PAS de dimension d'array ici : HLSL veut l'array POSTFIXÉ après le nom
		// (`float4 a[32]`, comme C++). Le suffixe est ajouté via HlslArrSuffix() aux
		// sites de déclaration (membres cbuffer/struct, vars).
		if (t->baseType == NkSLBaseType::NK_SLBaseType_Struct)
			return t->typeName;
		return BaseTypeToHLSL(t->baseType);
	}

	// Suffixe d'array postfixé `[N]` (HLSL/C++), ou "" si scalaire.
	static NkString HlslArrSuffix(NkSLTypeNode *t) {
		if (t && t->arraySize > 0) {
			char buf[32];
			nkentseu::NkSnprintf(buf, sizeof(buf), "[%u]", t->arraySize);
			return NkString(buf);
		}
		return t && t->isUnsized ? NkString("[]") : NkString("");
	}

	// Nom HLSL d'un membre de cbuffer : préfixé par le nom de bloc. En HLSL les
	// membres de cbuffer vivent dans le scope GLOBAL : deux cbuffers avec un membre
	// homonyme (ex. `_pad` dans LightsUBO et ReflFloorUBO) provoquent X3003
	// "redefinition". Le préfixe par bloc (unique) garantit l'unicité. Le même préfixe
	// est appliqué à la déclaration ET à la référence (uCam.time → CameraUBO_time).
	static NkString NkSLCBMember(const NkString &blockName, const NkString &member) {
		return blockName + "_" + member;
	}

	// =============================================================================
	// POOL DE SAMPLERS PARTAGÉS (Option 1 : modèle static/immutable samplers)
	//
	// DX11 plafonne à 16 samplers (s0..s15). PBR déclare ~24 sampler2D → un sampler
	// par texture déborde. Mais ces textures n'ont besoin que de QUELQUES états de
	// filtrage distincts. On mutualise donc dans un petit pool fixe, placé en HAUT de
	// la plage (s12..s15) pour ne PAS percuter les shaders legacy qui bindent s0..s11.
	// Les textures gardent leur registre t<binding> (≤128 sur DX11, large).
	//   slot 0 -> nksl_smp_wrap  : register(s12)  linear/repeat   (albedo, normal, ORM…)
	//   slot 1 -> nksl_smp_clamp : register(s13)  linear/clamp    (IBL, LUT, cubemaps, shadow maps, reflection…)
	//   slot 2 -> nksl_smp_point : register(s14)  point/clamp     (data textures, réservé)
	//   slot 3 -> nksl_smp_cmp   : register(s15)  comparison      (sampler2DShadow…)
	// Le device DX11/DX12 crée 4 samplers statiques avec CES significations et les bind
	// à s12..s15. Generator et device s'accordent sur le SENS de chaque slot.
	// =============================================================================
	static constexpr int kNkSLSamplerPoolBase = 12; // s12..s15

	static int NkSLSamplerPoolSlot(NkSLVarDeclNode *v) {
		if (!v || !v->type)
			return 0;
		auto bt = v->type->baseType;
		// Samplers de comparaison (shadow hardware) -> slot 3.
		if (bt == NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow ||
			bt == NkSLBaseType::NK_SLBaseType_Sampler_2D_Array_Shadow ||
			bt == NkSLBaseType::NK_SLBaseType_Sampler_Cube_Shadow)
			return 3;
		// Cube / 3D / cube-array -> clamp (lookup directionnel / volume).
		bool wantClamp = bt == NkSLBaseType::NK_SLBaseType_Sampler_Cube ||
						 bt == NkSLBaseType::NK_SLBaseType_Sampler_3D ||
						 bt == NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array;
		// Un volume de bruit se répète dans les trois directions : son nom le dit (« tile »). Bridé, il s'étirait en
		// traînées dès la deuxième période (les nuages en volume), alors que les trois autres dorsaux le répétaient.
		if (bt == NkSLBaseType::NK_SLBaseType_Sampler_3D) {
			NkString volume = v->name; // copie : ToLower change l'objet
			volume.ToLower();
			if (volume.Contains("tile"))
				return 0;
		}
		if (!wantClamp) {
			NkString n = v->name.ToLower();
			// Heuristique par nom : ressources qui doivent clamper (pas de répétition).
			// Inclut les RT plein écran des passes post-process (HDR/bloom/SSAO/LDR/tonemap) :
			// échantillonnés en UV [0,1], un sampler WRAP fait BAVER le bord opposé (ex. le
			// bloom flippé sur DX11 → lueur fantôme en haut). DX12 masquait ça via le sampler
			// clamp lié au runtime ; DX11 utilise directement ce pool → il faut clamp ici.
			wantClamp = n.Contains("shadow") || n.Contains("irradiance") || n.Contains("prefilter") ||
						n.Contains("brdf") || n.Contains("lut") || n.Contains("sky") || n.Contains("env") ||
						n.Contains("ibl") || n.Contains("refl") || n.Contains("reflection") || n.Contains("hdr") ||
						n.Contains("bloom") || n.Contains("ssao") || n.Contains("ldr") || n.Contains("tone") ||
						n.Contains("depth") ||
						// RT source des passes plein écran (bloom down/up, FXAA, blur…) : nom
						// générique `uSrc`. Doit clamper (offsets de tap débordent [0,1] aux bords →
						// WRAP fait baver le bord opposé → lueur fantôme bloom en haut sur DX11).
						n.Contains("src");
		}
		return wantClamp ? 1 : 0;
	}

	// Retire le suffixe `_tex` d'un nom d'objet texture pour retrouver le nom de
	// l'uniforme sampler d'origine (les params de fonction n'ont pas ce suffixe).
	static NkString NkSLStripTexSuffix(const NkString &n) {
		if (n.EndsWith("_tex") && n.Size() > 4) {
			NkString r;
			for (uint32 i = 0; i + 4 < (uint32)n.Size(); i++)
				r += n[i];
			return r;
		}
		return n;
	}

	static NkString NkSLPoolSamplerName(const NkVector<NkSLVarDeclNode *> &uniforms, const NkString &texObj) {
		NkString texLow = NkSLStripTexSuffix(texObj);
		int slot = 0;
		for (auto *v : uniforms) {
			if (v && v->type && NkSLTypeIsSampler(v->type->baseType) && v->name.ToLower() == texLow) {
				slot = NkSLSamplerPoolSlot(v);
				break;
			}
		}
		switch (slot) {
			case 1:
				return "nksl_smp_clamp";
			case 2:
				return "nksl_smp_point";
			case 3:
				return "nksl_smp_cmp";
			default:
				return "nksl_smp_wrap";
		}
	}

	// =============================================================================
	// (15/12/2026) L'ECHANTILLONNEUR DU MATERIAU SOUS DX11 (arbitrage du coordinateur). Toute
	// texture « wrap » lisait le bassin (s12, lineaire, repetition) : l'echantillonneur que le moteur donne avec la
	// texture (son anisotropie, son adressage, son biais de mip) n'etait lu par personne, alors que Vulkan, la
	// reference, le lit. Le hall sous NK_ANISOTROPIE=16 n'avait que 63,5 % de ses pixels a 1/255 de Vulkan. Regle :
	//  - une texture 2D de la classe « wrap », au binding < 12, hors calcul : son propre echantillonneur, registre
	//    s<binding> (NkDirectX11CommandBuffer::BindDescriptorSet y lie celui du descripteur, ou celui du bassin s'il
	//    n'y en a pas : l'image d'avant) ;
	//  - les autres (cube, volume, comparaison, « clamp », binding >= 12, nuanceur de calcul) : le bassin, comme avant
	//    (16 registres au plus).
	//  - une texture passee a une fonction (sampler2D t) emporte son echantillonneur : deux parametres (t, t_smp),
	//  comme
	//    le generateur DX12.
	// NK_MUTATION_BASSIN=1 : la contre-epreuve, l'ancienne traduction (le bassin partout).
	// =============================================================================
	static bool NkSLMutationPool() {
		static const bool sMut = [] {
			const char *m = env::GetEnvVar("NK_MUTATION_BASSIN");
			return m && m[0] == '1';
		}();
		return sMut;
	}

	bool NkSLCodeGenHLSL::HasOwnSampler(NkSLVarDeclNode *v) const {
		if (!v || !v->type || mStage == NkSLStage::NK_SLStage_Compute || NkSLMutationPool())
			return false;
		return v->type->baseType == NkSLBaseType::NK_SLBaseType_Sampler_2D && v->binding.HasBinding() &&
			   v->binding.binding >= 0 && v->binding.binding < kNkSLSamplerPoolBase && NkSLSamplerPoolSlot(v) == 0;
	}

	NkString NkSLCodeGenHLSL::SamplerName(const NkString &texObj) const {
		NkString name = texObj; // copie : ToLower change l'objet
		name.ToLower();
		for (const NkString &p : mTexParams)
			if (p == name)
				return name + "_smp";
		const NkString base = NkSLStripTexSuffix(name);
		for (auto *v : mUniforms) {
			if (!v || !v->type || !NkSLTypeIsSampler(v->type->baseType))
				continue;
			NkString vn = v->name;
			vn.ToLower();
			if (vn == base)
				return HasOwnSampler(v) ? base + "_smp" : NkSLPoolSamplerName(mUniforms, texObj);
		}
		return NkSLPoolSamplerName(mUniforms, texObj);
	}

	// Vrai si l'argument i de l'appel va a un parametre sampler2D d'une fonction du programme (qui en attend donc
	// deux).
	bool NkSLCodeGenHLSL::IsTextureParameter(const NkString &function, uint32 nbArgs, uint32 i) const {
		if (mStage == NkSLStage::NK_SLStage_Compute || NkSLMutationPool())
			return false;
		for (auto *f : mFunctions)
			if (f && f->name == function && (uint32)f->params.Size() == nbArgs && i < nbArgs && f->params[i] &&
				f->params[i]->type && f->params[i]->type->baseType == NkSLBaseType::NK_SLBaseType_Sampler_2D)
				return true;
		return false;
	}

	NkString NkSLCodeGenHLSL::BuiltinToHLSL(const NkString &name, NkSLStage stage) {
		// 🔴 COMPARAISON INSENSIBLE A LA CASSE, et ce n'est pas une precaution de
		// style : le lexer traite `gl_FragCoord` comme un MOT-CLE
		// (`NK_SLTokenKind_Kw_Builtin_Fragcoord`, NkSLLexer.cpp:144) et la casse canonique se
		// perd avant d'arriver ici. Ecrite en camelCase, cette table ne pouvait
		// pas matcher `gl_fragcoord` : le generateur emettait alors l'identifiant
		// NU, une variable que HLSL ne connait pas.
		//
		// MESURE DU 2026-09-07 -- la chaine complete, du panneau au pilote :
		//   1. `shadowalpha.frag` sortait `NkBayer4(gl_fragcoord.xy)` ;
		//   2. D3D le refuse : `error X3004: undeclared identifier 'gl_fragcoord'` ;
		//   3. la creation de pipeline annoncait quand meme
		//      `shader_valid=1 pipeline_valid=1`, deux millisecondes plus tard ;
		//   4. l'ombre proportionnelle etait donc MORTE sur DX11 -- un objet a
		//      12 % d'opacite y projetait une ombre PLEINE ;
		//   5. Rodolf reglait « Opacite 0,12 » dans son panneau, et rien ne bougeait.
		// Portee mesuree avant de toucher au socle : sur les 171 shaders du cache,
		// UN SEUL emettait une variable integree nue -- celui-la.
		//
		// ⚠️ `SemanticFor`, dans ce meme fichier, compare DEJA ses noms en
		// minuscules par une table `nameLower` : l'insensibilite a la casse est
		// l'idiome du fichier, pas une invention de passage.
		//
		// ⚠️ Et on rend `name` TEL QUEL a la fin, jamais sa version minuscule :
		// tout ce qui n'est pas une variable integree doit ressortir intact.
		NkString n(name);
		n.ToLower();
		if (n == "gl_position")
			return "output._Position"; // struct field = _Position
		if (n == "gl_fragcoord")
			return "input._Position";
		if (n == "gl_fragdepth")
			return "output._Depth";
		if (n == "gl_vertexid")
			return "input._VertexID";
		if (n == "gl_instanceid")
			return "input._InstanceID";
		if (n == "gl_frontfacing")
			return "input.IsFrontFace";
		if (n == "gl_localinvocationid")
			return "GroupThreadID";
		if (n == "gl_globalinvocationid")
			return "DispatchThreadID";
		if (n == "gl_workgroupid")
			return "GroupID";
		return name;
	}

	// NkSLVarDeclNode* v, NkSLStage stage, bool isInput, int autoIndex
	// NkString NkSLCodeGenHLSL::SemanticFor(NkSLVarDeclNode* v, NkSLStage stage, bool isInput, int autoIndex) {
	//     // Si une location est spécifiée, utiliser TEXCOORD<N>
	//     if (v->binding.HasLocation()) {
	//         char buf[32]; snprintf(buf, sizeof(buf), "TEXCOORD%d", v->binding.location);
	//         return NkString(buf);
	//     }
	//     // Heuristiques par nom
	//     if (v->name.ToLower().Contains("position") || v->name.ToLower().Contains("pos"))
	//         return isInput ? "POSITION" : "SV_Position";
	//     if (v->name.ToLower().Contains("normal") || v->name.ToLower().Contains("nrm"))
	//         return "NORMAL";
	//     if (v->name.ToLower().Contains("color") || v->name.ToLower().Contains("col"))
	//         return "COLOR";
	//     if (v->name.ToLower().Contains("uv") || v->name.ToLower().Contains("texcoord"))
	//         return "TEXCOORD0";
	//     // Défaut
	//     // static int sSemanticIdx = 0;
	//     // char buf[32]; snprintf(buf, sizeof(buf), "TEXCOORD%d", sSemanticIdx++);
	//     char buf[32]; snprintf(buf, sizeof(buf), "TEXCOORD%d", autoIndex);

	//     return NkString(buf);
	// }

	NkString NkSLCodeGenHLSL::IntrinsicToHLSL(const NkString &name) {
		// Constructeurs de types GLSL → HLSL
		if (name == "vec2")
			return "float2";
		if (name == "vec3")
			return "float3";
		if (name == "vec4")
			return "float4";
		if (name == "ivec2")
			return "int2";
		if (name == "ivec3")
			return "int3";
		if (name == "ivec4")
			return "int4";
		if (name == "uvec2")
			return "uint2";
		if (name == "uvec3")
			return "uint3";
		if (name == "uvec4")
			return "uint4";
		if (name == "mat2")
			return "float2x2";
		if (name == "mat3")
			return "float3x3";
		if (name == "mat4")
			return "float4x4";
		// Intrinsèques GLSL → HLSL
		if (name == "mix")
			return "lerp";
		if (name == "fract")
			return "frac";
		if (name == "mod")
			return "fmod";
		if (name == "inversesqrt")
			return "rsqrt";
		// (13/11/2026) les reinterpretations de bits (le traceur : indices au bit pres dans des flottants)
		if (name == "floatBitsToInt")
			return "asint";
		if (name == "intBitsToFloat" || name == "uintBitsToFloat")
			return "asfloat";
		if (name == "dFdx")
			return "ddx";
		if (name == "dFdy")
			return "ddy";
		if (name == "atan" && false)
			return "atan2"; // atan(y,x) → atan2(y,x)
		// HLSL n'a pas de inverse() natif : on émet un helper nksl_inverse (surcharge mat3/mat4)
		if (name == "inverse")
			return "nksl_inverse";
		return name;
	}

	// =============================================================================
	NkSLCompileResult NkSLCodeGenHLSL::Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) {
		mOpts = &opts;
		mStage = stage;
		mOutput = "";
		mErrors.Clear();
		// Passe 1 : collecter in/out/uniforms/buffers
		CollectDecls(ast);

		// Passe 2 : générer
		GenProgram(ast);

		NkSLCompileResult res;
		res.success = mErrors.Empty();
		res.source = mOutput;
		res.target = NkSLTarget::NK_SLTarget_HLSL;
		res.stage = stage;
		res.errors = mErrors;
		res.warnings = mWarnings;
		for (uint32 i = 0; i < (uint32)res.source.Size(); i++)
			res.bytecode.PushBack((uint8)res.source[i]);
		return res;
	}

	void NkSLCodeGenHLSL::GenProgram(NkSLProgramNode *prog) {
		// Reset du compteur de binding partage (b/t/s/u) pour ce programme.
		mReg = 0;
		// (15/12/2026) les fonctions, pour savoir ou un appel passe aussi l'echantillonneur
		mTexParams.Clear();
		mFunctions.Clear();
		for (auto *child : prog->children)
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Function)
				mFunctions.PushBack(static_cast<NkSLFunctionDeclNode *>(child));
		// Taille de workgroup compute (depuis l'AST), pour [numthreads(...)].
		mLocalSizeX = prog->localSizeX;
		mLocalSizeY = prog->localSizeY;
		mLocalSizeZ = prog->localSizeZ;
		EmitLine("// Generated by NkSL Shader Compiler");
		EmitLine(NkFormat("// Target: HLSL SM{0}", mOpts->hlslShaderModel));
		EmitNewLine();

		// ── Helpers NKSL ─────────────────────────────────────────────────────────
		// nksl_texsize2d : équivalent de textureSize(sampler2D, lod), GetDimensions() est void
		EmitLine("float2 nksl_texsize2d(Texture2D t) { uint w,h; t.GetDimensions(w,h); return float2(w,h); }");
		// nksl_inverse : HLSL n'a pas de inverse() natif pour les matrices
		EmitLine("column_major float3x3 nksl_inverse(column_major float3x3 m) {");
		IndentPush();
		EmitLine("float a=m[0][0],b=m[0][1],c=m[0][2],d=m[1][0],e=m[1][1],f=m[1][2],g=m[2][0],h=m[2][1],k=m[2][2];");
		EmitLine("float det = a*(e*k-f*h) - b*(d*k-f*g) + c*(d*h-e*g);");
		EmitLine("float inv = 1.0f/det;");
		EmitLine("column_major float3x3 r;");
		EmitLine("r[0]=float3( (e*k-f*h)*inv, -(b*k-c*h)*inv,  (b*f-c*e)*inv );");
		EmitLine("r[1]=float3(-(d*k-f*g)*inv,  (a*k-c*g)*inv, -(a*f-c*d)*inv );");
		EmitLine("r[2]=float3( (d*h-e*g)*inv, -(a*h-b*g)*inv,  (a*e-b*d)*inv );");
		EmitLine("return r;");
		IndentPop();
		EmitLine("}");
		EmitNewLine();

		// Structs
		for (auto *child : prog->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Struct)
				GenStruct(static_cast<NkSLStructDeclNode *>(child));
		}

		// cbuffer
		for (auto *cb : mCBuffers)
			GenCBuffer(cb);

		// Storage buffers
		for (auto *child : prog->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Storage_Block)
				GenSBuffer(static_cast<NkSLBlockDeclNode *>(child));
		}

		// Textures et samplers (pour les uniformes sampler2D etc.).
		// Compteur PARTAGE mReg (continue apres les cbuffers) : le device DX mappe
		// binding->slot, donc t/s/u doivent suivre la meme numerotation que le cote
		// demo (ubo=0 -> shadow=1 -> albedo=2). Un sampler combine = UNE ressource :
		// texture ET sampler partagent le MEME slot.
		// Pool de samplers partagés (cf. NkSLSamplerPoolSlot) : on n'émet PAS un sampler
		// par texture (déborderait les 16 slots DX11). Les textures gardent t<binding> ;
		// les samplers sont mutualisés dans un pool s12..s15 émis une seule fois.
		bool poolUsed[4] = {false, false, false, false};
		for (auto *v : mUniforms) {
			if (!v->type)
				continue;
			if (NkSLTypeIsSampler(v->type->baseType)) {
				int b = v->binding.HasBinding() ? v->binding.binding : mReg++;
				char buf[128];
				// Lowercase : les références dans le corps sont en lowercase (id->name via AST)
				NkString texName = v->name.ToLower();
				// Texture (registre = binding ; DX11 SRV = 128 slots, large)
				nkentseu::NkSnprintf(buf, sizeof(buf), "%s %s_tex : register(t%d);",
									 BaseTypeToHLSL(v->type->baseType).CStr(), texName.CStr(), b);
				EmitLine(NkString(buf));
				poolUsed[NkSLSamplerPoolSlot(v)] = true;
				// (15/12/2026) l'echantillonneur du descripteur (HasOwnSampler)
				if (HasOwnSampler(v)) {
					nkentseu::NkSnprintf(buf, sizeof(buf), "SamplerState %s_smp : register(s%d);", texName.CStr(), b);
					EmitLine(NkString(buf));
				}
			} else if (NkSLTypeIsImage(v->type->baseType)) {
				// Storage image (UAV) : RWTexture2D typé selon le format si fourni.
				int u = v->binding.HasBinding() ? v->binding.binding : mReg++;
				NkString imgType =
					v->binding.HasImageFormat()
						? (NkString("RWTexture2D<") + NkSLImageFormatToHLSLElem(v->binding.imageFormat) + ">")
						: BaseTypeToHLSL(v->type->baseType);
				NkString vn = v->name.ToLower();
				char ibuf[160];
				nkentseu::NkSnprintf(ibuf, sizeof(ibuf), "%s %s : register(u%d);", imgType.CStr(), vn.CStr(), u);
				EmitLine(NkString(ibuf));
			}
		}
		// Pool de samplers partagés (émis seulement si référencé).
		{
			char sb[96];
			if (poolUsed[0]) {
				nkentseu::NkSnprintf(sb, sizeof(sb), "SamplerState nksl_smp_wrap : register(s%d);",
									 kNkSLSamplerPoolBase + 0);
				EmitLine(NkString(sb));
			}
			if (poolUsed[1]) {
				nkentseu::NkSnprintf(sb, sizeof(sb), "SamplerState nksl_smp_clamp : register(s%d);",
									 kNkSLSamplerPoolBase + 1);
				EmitLine(NkString(sb));
			}
			if (poolUsed[2]) {
				nkentseu::NkSnprintf(sb, sizeof(sb), "SamplerState nksl_smp_point : register(s%d);",
									 kNkSLSamplerPoolBase + 2);
				EmitLine(NkString(sb));
			}
			if (poolUsed[3]) {
				nkentseu::NkSnprintf(sb, sizeof(sb), "SamplerComparisonState nksl_smp_cmp : register(s%d);",
									 kNkSLSamplerPoolBase + 3);
				EmitLine(NkString(sb));
			}
		}
		if (!mUniforms.Empty())
			EmitNewLine();

		// Constantes globales (ex. SSAO kPoisson16[16], FXAA kContrastMin) : émises ici,
		// avant les fonctions qui les référencent. GenProgram ne les visitait pas → X3004.
		// Les globales `shared` (mémoire partagée du groupe de calcul) passent par le
		// MÊME point : c'est la seule boucle qui visite les NK_SLNodeKind_Decl_Var du programme, et
		// tant que le filtre exigeait `isConst`, la déclaration partagée n'était jamais
		// visitée : GenVarDecl avait beau savoir l'écrire, il n'était pas appelé.
		for (auto *child : prog->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Var) {
				auto *v = static_cast<NkSLVarDeclNode *>(child);
				if ((v->isConst && v->storage != NkSLStorageQual::NK_SLStorageQual_Uniform) ||
					v->storage == NkSLStorageQual::NK_SLStorageQual_Shared)
					GenVarDecl(v, true);
			}
		}
		EmitNewLine();

		// Génération déterministe des structs in/out (implémentée dans NkSLCodeGenHLSL_Structs.cpp)
		GenInputOutputStructs();

		// Fonctions
		for (auto *child : prog->children) {
			if (child && child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Function)
				GenFunction(static_cast<NkSLFunctionDeclNode *>(child));
		}
	}

	void NkSLCodeGenHLSL::GenCBuffer(NkSLBlockDeclNode *b) {
		// Push constant : DX11 n'a pas de push constants → émulé par un cbuffer à un
		// registre FIXE et RÉSERVÉ (b13, dernier slot DX11) que le device écrit via
		// NkDirectX11CommandBuffer::PushConstants. Doit matcher kNkDXPushConstantReg côté device.
		if (b->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant) {
			char pcbuf[64];
			nkentseu::NkSnprintf(pcbuf, sizeof(pcbuf), "cbuffer %s : register(b13)", b->blockName.CStr());
			EmitLine(NkString(pcbuf));
			EmitLine("{");
			IndentPush();
			for (auto *m : b->members)
				EmitLine(TypeToHLSL(m->type) + " " + NkSLCBMember(b->blockName, m->name) + HlslArrSuffix(m->type) +
						 ";");
			IndentPop();
			EmitLine("};");
			EmitNewLine();
			return;
		}
		// Compteur partage : avancer mReg meme si le binding est explicite (le parser
		// capture @binding pour les blocs mais pas pour les samplers).
		int reg = b->binding.HasBinding() ? b->binding.binding : mReg;
		if (reg >= mReg)
			mReg = reg + 1;
		char buf[64];
		nkentseu::NkSnprintf(buf, sizeof(buf), "cbuffer %s : register(b%d)", b->blockName.CStr(), reg);
		EmitLine(NkString(buf));
		EmitLine("{");
		IndentPush();
		for (auto *m : b->members) {
			EmitLine(TypeToHLSL(m->type) + " " + NkSLCBMember(b->blockName, m->name) + HlslArrSuffix(m->type) + ";");
		}
		IndentPop();
		EmitLine("};");
		EmitNewLine();
	}

	void NkSLCodeGenHLSL::GenSBuffer(NkSLBlockDeclNode *b) {
		int reg = b->binding.HasBinding() ? b->binding.binding : 0;
		char buf[64];
		nkentseu::NkSnprintf(buf, sizeof(buf), "RWStructuredBuffer<%s> %s : register(u%d);", b->blockName.CStr(),
							 b->instanceName.Empty() ? b->blockName.CStr() : b->instanceName.CStr(), reg);
		EmitLine(NkString(buf));
		EmitNewLine();
	}

	void NkSLCodeGenHLSL::GenStruct(NkSLStructDeclNode *s) {
		EmitLine("struct " + s->name);
		EmitLine("{");
		IndentPush();
		for (auto *m : s->members) {
			EmitLine(TypeToHLSL(m->type) + " " + m->name + HlslArrSuffix(m->type) + ";");
		}
		IndentPop();
		EmitLine("};");
		EmitNewLine();
	}

	void NkSLCodeGenHLSL::GenFunction(NkSLFunctionDeclNode *fn) {
		// Entry point : signature spéciale
		if (fn->isEntry || fn->name == "main") {
			// Compute (SM5) : attribut [numthreads(X,Y,Z)] obligatoire avant l'entrée.
			if (mStage == NkSLStage::NK_SLStage_Compute) {
				char nt[96];
				nkentseu::NkSnprintf(nt, sizeof(nt), "[numthreads(%u, %u, %u)]", mLocalSizeX, mLocalSizeY, mLocalSizeZ);
				EmitLine(NkString(nt));
			}
			bool hasOutput = (mStage == NkSLStage::NK_SLStage_Vertex && !mOutputStructName.Empty()) ||
							 (mStage == NkSLStage::NK_SLStage_Fragment && !mOutputStructName.Empty());
			NkString retType = hasOutput ? mOutputStructName : "void";
			NkString sig = retType + " main(";
			if (!mInputStructName.Empty())
				sig += mInputStructName + " input";
			if (mStage == NkSLStage::NK_SLStage_Compute) {
				if (!mInputStructName.Empty())
					sig += ", ";
				sig += "uint3 GroupThreadID : SV_GroupThreadID, ";
				sig += "uint3 DispatchThreadID : SV_DispatchThreadID, ";
				sig += "uint3 GroupID : SV_GroupID";
			}
			sig += ")";
			EmitLine(sig);
			EmitLine("{");
			IndentPush();
			// Déclarer la struct de sortie seulement si elle existe
			if (hasOutput)
				EmitLine(mOutputStructName + " output;");
			// SV_Depth : initialiser à 0 seulement si le shader écrit explicitement gl_FragDepth
			// (évite d'écraser la profondeur rasterisée dans les passes depth-only)
			if (mStage == NkSLStage::NK_SLStage_Fragment && mWritesDepth)
				EmitLine("output._Depth = 0.0f;");
			mInEntryReturnsStruct = hasOutput; // un `return;` nu → `return output;`
			if (fn->body)
				for (auto *s : fn->body->children)
					GenStmt(s);
			mInEntryReturnsStruct = false;
			// Y-FLIP DX (réplique le flip_vert_y de SPIRV-Cross / du générateur GL) : DX a un
			// NDC Y-bas + origine top-left comme VK, mais sans viewport négatif → la géométrie
			// 3D sort à l'ENVERS. On flippe Y du VS pour les shaders à attributs (3D), PAS les
			// fullscreen sans inputs (skybox/PP, déjà droits) ni 2D pur-push-constant ni depth-only.
			if (mStage == NkSLStage::NK_SLStage_Vertex && hasOutput) {
				bool hasInputs = !mInputVars.Empty();
				bool hasVaryingOut = !mOutputVars.Empty();
				bool hasPush = false, hasUBO = false;
				for (auto *cb : mCBuffers) {
					if (cb->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant)
						hasPush = true;
					else
						hasUBO = true;
				}
				bool purePC = hasPush && !hasUBO;
				bool depthOnly = !hasVaryingOut;
				bool noFlip = mOpts && mOpts->disableAutoYFlip; // pragma @gl-no-flip-y
				// ⚠️ LA NEGATION EST RETIREE. Mesure du 07/09, temoin cube a position
				// connue : avec elle, opengl 169.9 juste et dx11 549.1 RETOURNE ;
				// sans elle, l'inverse, miroir exact a 1 px. Sur DX elle etait donc
				// appliquee la ou il ne fallait pas. Le flip GLSL (`glFlipYPosition`)
				// RESTE : l'origine du framebuffer OpenGL est bien en bas.
				// ⚠️ ELLE INVERSAIT AUSSI L'ENROULEMENT. Voir le recalibrage explicite
				// dans NkDirectX11Device / NkDirectX12Device : sans lui, l'ombre DX
				// tombait a 221.48 avec 6 426 px au lieu de 439.57 avec 25 322.
				(void)hasInputs;
				(void)purePC;
				(void)depthOnly;
				(void)noFlip;
			}
			if (hasOutput)
				EmitLine("return output;");
			IndentPop();
			EmitLine("}");
			EmitNewLine();
			return;
		}

		// Fonction régulière
		mTexParams.Clear(); // (15/12/2026) les textures en parametre de CETTE fonction
		NkString sig = TypeToHLSL(fn->returnType) + " " + fn->name + "(";
		for (uint32 i = 0; i < (uint32)fn->params.Size(); i++) {
			auto *p = fn->params[i];
			if (i > 0)
				sig += ", ";
			switch (p->storage) {
				case NkSLStorageQual::NK_SLStorageQual_In:
					sig += "in ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Out:
					sig += "out ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Inout:
					sig += "inout ";
					break;
				default:
					break;
			}
			sig += TypeToHLSL(p->type);
			if (!p->name.Empty())
				sig += " " + p->name.ToLower();
			// (15/12/2026) une texture emporte son echantillonneur (SamplerName, GenCall)
			if (IsTextureParameter(fn->name, (uint32)fn->params.Size(), i) && !p->name.Empty()) {
				NkString pn = p->name;
				pn.ToLower();
				sig += ", SamplerState " + pn + "_smp";
				mTexParams.PushBack(pn);
			}
		}
		sig += ")";

		if (!fn->body) {
			EmitLine(sig + ";");
			EmitNewLine();
			return;
		}
		EmitLine(sig);
		GenStmt(fn->body);
		mTexParams.Clear(); // (15/12/2026)
		EmitNewLine();
	}

	void NkSLCodeGenHLSL::GenStmt(NkSLNode *node) {
		if (!node)
			return;
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Block: {
				EmitLine("{");
				IndentPush();
				for (auto *c : node->children)
					GenStmt(c);
				IndentPop();
				EmitLine("}");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Expr:
				if (!node->children.Empty())
					EmitLine(GenExpr(node->children[0]) + ";");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Var: {
				auto *v = static_cast<NkSLVarDeclNode *>(node);
				// Normaliser en lowercase : les références dans le corps de fonction
				// (NK_SLNodeKind_Expr_Ident) sont stockées en lowercase par l'AST NkSL,
				// donc les déclarations locales doivent l'être aussi.
				NkString line = (v->isConst ? "const " : "") + TypeToHLSL(v->type) + " " + v->name.ToLower() +
								HlslArrSuffix(v->type);
				if (v->initializer)
					line += " = " + GenExpr(v->initializer);
				EmitLine(line + ";");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_If: {
				auto *n = static_cast<NkSLIfNode *>(node);
				EmitLine("if (" + GenExpr(n->condition) + ")");
				GenStmt(n->thenBranch);
				if (n->elseBranch) {
					EmitLine("else");
					GenStmt(n->elseBranch);
				}
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_For: {
				auto *n = static_cast<NkSLForNode *>(node);
				NkString init, cond, inc;
				if (n->init) {
					if (n->init->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Var) {
						auto *vd = static_cast<NkSLVarDeclNode *>(n->init);
						init = TypeToHLSL(vd->type) + " " + vd->name.ToLower();
						if (vd->initializer)
							init += " = " + GenExpr(vd->initializer);
					} else
						init = GenExpr(n->init);
				}
				if (n->condition)
					cond = GenExpr(n->condition);
				if (n->increment)
					inc = GenExpr(n->increment);
				EmitLine("for (" + init + "; " + cond + "; " + inc + ")");
				GenStmt(n->body);
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_While: {
				auto *n = static_cast<NkSLWhileNode *>(node);
				EmitLine("while (" + GenExpr(n->condition) + ")");
				GenStmt(n->body);
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Do_While: {
				EmitLine("do");
				GenStmt(node->children[0]);
				EmitLine("while (" + GenExpr(node->children[1]) + ");");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Return: {
				auto *n = static_cast<NkSLReturnNode *>(node);
				if (n->value)
					EmitLine("return " + GenExpr(n->value) + ";");
				else if (mInEntryReturnsStruct)
					EmitLine("return output;"); // main retourne une struct
				else
					EmitLine("return;");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Break:
				EmitLine("break;");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Continue:
				EmitLine("continue;");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Discard:
				EmitLine("discard;");
				break;
			default:
				break;
		}
	}

	NkString NkSLCodeGenHLSL::GenExpr(NkSLNode *node) {
		if (!node)
			return "";
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Expr_Literal:
				return LiteralToStr(static_cast<NkSLLiteralNode *>(node));
			case NkSLNodeKind::NK_SLNodeKind_Expr_Ident: {
				auto *id = static_cast<NkSLIdentNode *>(node);
				// Vérifier d'abord les builtins GLSL
				NkString builtin = BuiltinToHLSL(id->name, mStage);
				if (builtin != id->name)
					return builtin;
				// Comparaison insensible à la casse : l'AST normalise en lowercase pour les
				// déclarations (v->name) mais les références dans le corps gardent la casse
				// d'origine (id->name). On utilise v->name pour l'output afin de matcher les
				// champs de struct générés par GenInputOutputStructs.
				NkString idLow = id->name.ToLower();
				for (auto *v : mInputVars)
					if (v->name.ToLower() == idLow)
						return "input." + v->name;
				for (auto *v : mOutputVars)
					if (v->name.ToLower() == idLow)
						return "output." + v->name;
				// Sampler uniforme référencé par identifiant nu (ex. passé en argument
				// d'une fonction : f(tAlbedo)) → l'objet texture HLSL est `<name>_tex`.
				for (auto *v : mUniforms)
					if (v->type && NkSLTypeIsSampler(v->type->baseType) && v->name.ToLower() == idLow)
						return idLow + "_tex";
				return id->name;
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Unary: {
				auto *u = static_cast<NkSLUnaryNode *>(node);
				NkString op = GenExpr(u->operand);
				return u->prefix ? (u->op + op) : (op + u->op);
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Binary: {
				auto *b = static_cast<NkSLBinaryNode *>(node);
				if (b->op == "*") {
					// Détecter la multiplication matrice*vecteur/matrice → mul() en HLSL.
					// Un résultat de mul() est aussi une matrice → vérifier StartsWith("mul(").
					NkString lhs = GenExpr(b->left);
					NkString rhs = GenExpr(b->right);
					bool lhsIsMat = lhs.StartsWith("mul(");
					// Casts/constructeurs de matrice (`mat3(m)` → `(float3x3)(...)`, ou
					// `float3x3(...)` constructeur, ou `nksl_inverse(...)`) produisent une
					// matrice → mul() requis. Sinon `(float3x3)(M) * v` émet `*` (X3020).
					// (15/12/2026) SAUF un indice : `M[i] * v` s'emet transpose(M)[i] * v (la colonne
					// i, NK_SLNodeKind_Expr_Index), dont le texte commence par « transpose( » mais qui est un VECTEUR
					// (mul y ferait un produit scalaire).
					if (!lhsIsMat && !(b->left && b->left->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Index)) {
						static const char *kMatPfx[] = {
							"(float2x2)",	 "(float3x3)", "(float4x4)", "(float2x3)", "(float3x2)", "(float2x4)",
							"(float4x2)",	 "(float3x4)", "(float4x3)", "float2x2(",  "float3x3(",	 "float4x4(",
							"float2x3(",	 "float3x2(",  "float2x4(",	 "float4x2(",  "float3x4(",	 "float4x3(",
							"nksl_inverse(", "transpose(", nullptr};
						for (int k = 0; kMatPfx[k]; k++)
							if (lhs.StartsWith(kMatPfx[k])) {
								lhsIsMat = true;
								break;
							}
					}
					if (!lhsIsMat) {
						for (const auto &mname : mMatrixNames)
							// Match exact (var/cbuffer-membre préfixé) OU accès membre de
							// struct/array (`slots[i].shadowMatrix` finit par `.shadowMatrix`).
							if (lhs == mname || lhs.EndsWith(NkString("." + mname).View())) {
								lhsIsMat = true;
								break;
							}
					}
					if (lhsIsMat)
						return "mul(" + lhs + ", " + rhs + ")";
					return "(" + lhs + " * " + rhs + ")";
				}
				return "(" + GenExpr(b->left) + " " + b->op + " " + GenExpr(b->right) + ")";
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Ternary:
				return "(" + GenExpr(node->children[0]) + " ? " + GenExpr(node->children[1]) + " : " +
					   GenExpr(node->children[2]) + ")";
			case NkSLNodeKind::NK_SLNodeKind_Expr_Assign: {
				auto *a = static_cast<NkSLAssignNode *>(node);
				return GenExpr(a->lhs) + " " + a->op + " " + GenExpr(a->rhs);
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Call:
				return GenCall(static_cast<NkSLCallNode *>(node));
			case NkSLNodeKind::NK_SLNodeKind_Expr_Member: {
				auto *m = static_cast<NkSLMemberNode *>(node);
				// Supprimer le préfixe d'instance cbuffer (ubo.mvp → mvp en HLSL)
				if (m->object && m->object->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Ident) {
					auto *id = static_cast<NkSLIdentNode *>(m->object);
					NkString idLow = id->name.ToLower();
					for (auto *cb : mCBuffers)
						if (!cb->instanceName.Empty() && cb->instanceName.ToLower() == idLow)
							return NkSLCBMember(cb->blockName, m->member); // membre global préfixé
				}
				return GenExpr(m->object) + "." + m->member;
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Index: {
				// (15/12/2026) LIMITE CONNUE, NON CORRIGEE ICI : l'indice est recopie tel quel. Sur
				// une MATRICE, M[i] est la colonne i en GLSL mais la LIGNE i en HLSL (column_major ne change que le
				// rangement en memoire), et M[i][j] s'y lit transpose. L'arbre n'a pas de type resolu : le generateur
				// ne sait pas si `array` est une matrice ou un tableau. Les nuanceurs lisent donc une colonne par un
				// produit (M x e_i, mul en HLSL) : voir pbr.vert.nksl (le plan du dessin, colonne 3 de normalMatrix,
				// faux sous DX11 avant). (15/12/2026) CORRIGE ICI (arbitrage du coordinateur) : M[i]
				// garde le sens GLSL, la COLONNE i. Les matrices sont column_major et M * v devient mul(M, v) : la
				// matrice HLSL est la meme que la GLSL, seul l'indice lit la ligne. Une matrice indicee s'emet donc
				// transpose(M)[i] (la colonne i), et M[i][j] devient transpose(M)[i][j] = M[j][i] en HLSL = la ligne j
				// de la colonne i, comme en GLSL. Le type n'est pas resolu dans l'arbre : est une matrice un nom
				// declare matrice SEULE (membre de cbuffer, de struct, locale, uniforme globale), l'element d'un
				// TABLEAU de matrices (models[k][i]), ou un constructeur ou transpose/inverse. Limite : un parametre de
				// fonction de type matrice n'est pas connu (indice recopie). Les cinq sites reecrits en M x e_i restent
				// justes. NK_MUTATION_INDICE_LIGNE=1 : l'ancienne traduction. Ancien code, garde : return
				// GenExpr(idx->array) + "[" + GenExpr(idx->index) + "]"; (15/12/2026) la decision
				// est DEPLACEE dans NkSLIndexHLSL (plus haut dans ce fichier), partagee avec DX12 : meme regle, meme
				// mutant.
				auto *idx = static_cast<NkSLIndexNode *>(node);
				NkSLNode *inner = NkSLInnerIndex(idx);
				const NkString tab = GenExpr(idx->array);
				const NkString innerArray = inner ? GenExpr(inner) : NkString();
				return NkSLIndexHLSL(idx, tab, innerArray, GenExpr(idx->index), mIndexedMatrixNames, mMatrixArrayNames);
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Expr:
				return node->children.Empty() ? "" : GenExpr(node->children[0]);
			default:
				return "/* unknown */";
		}
	}

	NkString NkSLCodeGenHLSL::GenCall(NkSLCallNode *call) {
		// Constructeur d'array GLSL `Type[](e0, e1, ...)` → initialiseur HLSL `{ e0, e1, ... }`
		// (HLSL n'a pas la syntaxe `Type[](...)`). Le callee encode la dim (ex. "vec2[]").
		{
			bool isArrayCtor = false;
			for (uint32 i = 0; i < call->callee.Size(); i++)
				if (call->callee[i] == '[') {
					isArrayCtor = true;
					break;
				}
			if (isArrayCtor) {
				NkString a;
				for (uint32 i = 0; i < (uint32)call->args.Size(); i++) {
					if (i > 0)
						a += ", ";
					a += GenExpr(call->args[i]);
				}
				return "{ " + a + " }";
			}
		}
		NkString name = call->calleeExpr ? GenExpr(call->calleeExpr) : call->callee;
		name = IntrinsicToHLSL(name);

		NkString args;
		for (uint32 i = 0; i < (uint32)call->args.Size(); i++) {
			if (i > 0)
				args += ", ";
			const NkString arg = GenExpr(call->args[i]);
			args += arg;
			// (15/12/2026) une texture passee a une fonction du programme emporte son
			// echantillonneur
			if (IsTextureParameter(call->callee, (uint32)call->args.Size(), i))
				args += ", " + SamplerName(arg);
		}

		// texture() / textureSize() : conversion GLSL→HLSL.
		// texName = objet texture (`<uniforme>_tex` ou nom de param de fonction nu).
		if (name == "texture" && call->args.Size() >= 2) {
			NkString texName = GenExpr(call->args[0]);
			NkString coord = GenExpr(call->args[1]);
			NkString base = NkSLStripTexSuffix(texName); // nom d'uniforme pour lookup
			// Détecter si c'est un sampler shadow (sampler2DShadow etc.)
			bool isShadow = false;
			for (auto *v : mUniforms) {
				if (!v->type)
					continue;
				if (v->name.ToLower() == base) {
					isShadow = (v->type->baseType == NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow ||
								v->type->baseType == NkSLBaseType::NK_SLBaseType_Sampler_2D_Array_Shadow ||
								v->type->baseType == NkSLBaseType::NK_SLBaseType_Sampler_Cube_Shadow);
					break;
				}
			}
			NkString smp = SamplerName(texName);
			if (isShadow) {
				// GLSL: texture(sampler2DShadow, vec3(u,v,compareZ)) → float
				// HLSL: tex.SampleCmpLevelZero(SamplerComparisonState, float2(u,v), compareZ)
				// Si l'argument est vec3(u,v,z) on extrait directement les composantes
				auto *coordNode = call->args[1];
				if (coordNode && coordNode->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Call) {
					auto *vc = static_cast<NkSLCallNode *>(coordNode);
					if ((vc->callee == "vec3" || vc->callee == "float3") && vc->args.Size() == 3) {
						NkString su = GenExpr(vc->args[0]);
						NkString sv = GenExpr(vc->args[1]);
						NkString sz = GenExpr(vc->args[2]);
						return texName + ".SampleCmpLevelZero(" + smp + ", float2(" + su + ", " + sv + "), " + sz + ")";
					}
				}
				// Fallback : swizzle .xy / .z sur le float3 généré (valide en HLSL SM5+)
				return texName + ".SampleCmpLevelZero(" + smp + ", (" + coord + ").xy, (" + coord + ").z)";
			}
			return texName + ".Sample(" + smp + ", " + coord + ")";
		}
		if (name == "textureSize" && call->args.Size() >= 1) {
			// HLSL : GetDimensions() est void, ne peut pas être inline
			// On utilise le helper nksl_texsize2d() émis dans le préambule
			NkString texName = GenExpr(call->args[0]);
			return "nksl_texsize2d(" + texName + ")";
		}
		// mat3(mat4) → (float3x3)(mat4_expr) en HLSL (extrait la sous-matrice 3x3 supérieure-gauche)
		if (name == "float3x3" && call->args.Size() == 1) {
			NkString arg = GenExpr(call->args[0]);
			return "(float3x3)(" + arg + ")";
		}
		// Constructeur vecteur avec 1 seul argument :
		// FXC (DX11/DX12) n'accepte pas float3(scalar) pour broadcaster un scalaire.
		// La forme cast (float3)(scalar) est valide et broadcaste correctement.
		// (fonctionne aussi si arg est déjà un vec3 : cast no-op)
		if ((name == "float2" || name == "float3" || name == "float4" || name == "int2" || name == "int3" ||
			 name == "int4" || name == "uint2" || name == "uint3" || name == "uint4" || name == "double2" ||
			 name == "double3" || name == "double4") &&
			call->args.Size() == 1) {
			NkString arg = GenExpr(call->args[0]);
			return "(" + name + ")(" + arg + ")";
		}
		// mix → lerp
		if (name == "mix" && call->args.Size() == 3) {
			NkString a = GenExpr(call->args[0]);
			NkString b = GenExpr(call->args[1]);
			NkString t = GenExpr(call->args[2]);
			return "lerp(" + a + ", " + b + ", " + t + ")";
		}
		// atan(y, x) à 2 arguments → atan2(y, x). atan(x) à 1 arg reste atan.
		if (name == "atan" && call->args.Size() == 2) {
			return "atan2(" + GenExpr(call->args[0]) + ", " + GenExpr(call->args[1]) + ")";
		}
		// Comparaisons vectorielles GLSL (retournent un bvec) → opérateurs HLSL
		// (qui retournent aussi un bool vector). lessThan(a,b) → (a < b), etc.
		if (call->args.Size() == 2) {
			const char *relOp = nullptr;
			if (name == "lessThan")
				relOp = "<";
			else if (name == "lessThanEqual")
				relOp = "<=";
			else if (name == "greaterThan")
				relOp = ">";
			else if (name == "greaterThanEqual")
				relOp = ">=";
			else if (name == "equal")
				relOp = "==";
			else if (name == "notEqual")
				relOp = "!=";
			if (relOp)
				return "(" + GenExpr(call->args[0]) + " " + relOp + " " + GenExpr(call->args[1]) + ")";
		}
		// textureLod(s, uv, lod) → s_tex.SampleLevel(poolSmp, uv, lod)  [IBL/HDR préfiltré]
		if (name == "textureLod" && call->args.Size() >= 3) {
			NkString t = GenExpr(call->args[0]);
			NkString base = NkSLStripTexSuffix(t);
			// Sampler shadow (sampler2DShadow…) : textureLod(s, vec3(uv,z), lod) est une
			// comparaison d'ombre à LOD explicite → SampleCmpLevelZero (atlas mono-mip,
			// le LOD est ignoré). Sinon X3013 (SampleLevel n'accepte pas un float3 sur Texture2D).
			bool isShadow = false;
			for (auto *v : mUniforms) {
				if (v->type && v->name.ToLower() == base) {
					isShadow = (v->type->baseType == NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow ||
								v->type->baseType == NkSLBaseType::NK_SLBaseType_Sampler_2D_Array_Shadow ||
								v->type->baseType == NkSLBaseType::NK_SLBaseType_Sampler_Cube_Shadow);
					break;
				}
			}
			if (isShadow) {
				NkString coord = GenExpr(call->args[1]);
				return t + ".SampleCmpLevelZero(" + SamplerName(t) + ", (" + coord + ").xy, (" + coord + ").z)";
			}
			return t + ".SampleLevel(" + SamplerName(t) + ", " + GenExpr(call->args[1]) + ", " +
				   GenExpr(call->args[2]) + ")";
		}
		// textureGrad(s, uv, dPdx, dPdy) → s.SampleGrad(poolSmp, uv, dPdx, dPdy)
		if (name == "textureGrad" && call->args.Size() >= 4) {
			NkString t = GenExpr(call->args[0]);
			return t + ".SampleGrad(" + SamplerName(t) + ", " + GenExpr(call->args[1]) + ", " + GenExpr(call->args[2]) +
				   ", " + GenExpr(call->args[3]) + ")";
		}
		// texelFetch(s, coord, lod) → s.Load(int3(coord, lod))  [2D]
		// (12/11/2026, MSAA) texelFetch(sampler2DMS, coord, echantillon) → s.Load(int2(coord), echantillon) :
		// Texture2DMS::Load prend l'echantillon a part (et non un niveau dans un int3)
		if (name == "texelFetch" && call->args.Size() >= 2) {
			NkString t = GenExpr(call->args[0]);
			NkString lod = (call->args.Size() >= 3) ? GenExpr(call->args[2]) : NkString("0");
			bool ms = false;
			{
				const NkString texLow = NkSLStripTexSuffix(t);
				for (auto *v : mUniforms)
					if (v && v->type && v->type->baseType == NkSLBaseType::NK_SLBaseType_Sampler_2_Dms &&
						v->name.ToLower() == texLow) {
						ms = true;
						break;
					}
			}
			if (ms)
				return t + ".Load(int2(" + GenExpr(call->args[1]) + "), " + lod + ")";
			return t + ".Load(int3(" + GenExpr(call->args[1]) + ", " + lod + "))";
		}
		// imageLoad(img, coord) → img[coord] ; imageStore(img, coord, val) → img[coord] = val
		if (name == "imageLoad" && call->args.Size() >= 2)
			return GenExpr(call->args[0]) + "[" + GenExpr(call->args[1]) + "]";
		if (name == "imageStore" && call->args.Size() >= 3)
			return GenExpr(call->args[0]) + "[" + GenExpr(call->args[1]) + "] = " + GenExpr(call->args[2]);
		// Atomics sur image → Interlocked* (RWTexture indexée).
		if (name == "imageAtomicAdd" && call->args.Size() >= 3)
			return "InterlockedAdd(" + GenExpr(call->args[0]) + "[" + GenExpr(call->args[1]) + "], " +
				   GenExpr(call->args[2]) + ")";
		// Atomiques sur tampon (2026-09-05) : forme Interlocked* a deux arguments -- SANS valeur de retour
		// (la forme a trois arguments est une instruction, pas une expression) : un `uint old = atomicAdd(...)`
		// n'est pas honore par CE generateur natif, dit ; le chemin GLSL -> SPIR-V -> SPIRV-Cross l'honore.
		if ((name == "atomicAdd" || name == "atomicMin" || name == "atomicMax" || name == "atomicAnd" ||
			 name == "atomicOr" || name == "atomicXor" || name == "atomicExchange") &&
			call->args.Size() >= 2) {
			NkString op = NkString("Interlocked") + NkString(name.CStr() + 6);
			return op + "(" + GenExpr(call->args[0]) + ", " + GenExpr(call->args[1]) + ")";
		}
		if (name == "atomicCompSwap" && call->args.Size() >= 3)
			return "InterlockedCompareStore(" + GenExpr(call->args[0]) + ", " + GenExpr(call->args[1]) + ", " +
				   GenExpr(call->args[2]) + ")";

		// CONVENTION MATRICE constructeur (cf. NkSLCodeGenHLSLDX12) : GLSL `matN(c0,c1,…)`
		// prend les COLONNES, HLSL `floatNxN(r0,r1,…)` prend les LIGNES. Un constructeur
		// multi-arguments doit être enveloppé dans transpose() pour que `M * v` (→ mul(M,v))
		// garde la sémantique colonne de GLSL. Sinon TBN transposé → normale fausse →
		// éclairage direct ≈ 0 (scène sombre DX11). Le cas 1-arg (mat3(mat4) cast) est
		// traité plus haut, sans transpose.
		{
			const bool isMatCtor = (name == "float2x2" || name == "float3x3" || name == "float4x4" ||
									name == "float2x3" || name == "float3x2" || name == "float2x4" ||
									name == "float4x2" || name == "float3x4" || name == "float4x3");
			if (isMatCtor && call->args.Size() > 1)
				return "transpose(" + name + "(" + args + "))";
		}

		return name + "(" + args + ")";
	}

	// =============================================================================
	// LiteralToStr HLSL
	// =============================================================================
	NkString NkSLCodeGenHLSL::LiteralToStr(NkSLLiteralNode *lit) {
		char buf[64];
		switch (lit->baseType) {
			case NkSLBaseType::NK_SLBaseType_Int:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%lld", (long long)lit->intVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Uint:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%lluu", (unsigned long long)lit->uintVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Float: {
				nkentseu::NkSnprintf(buf, sizeof(buf), "%.8g", lit->floatVal);
				NkString s(buf);
				bool hasDot = false;
				for (int i = 0; buf[i]; i++)
					if (buf[i] == '.' || buf[i] == 'e')
						hasDot = true;
				if (!hasDot)
					s += ".0";
				return s + "f";
			}
			case NkSLBaseType::NK_SLBaseType_Bool:
				return lit->boolVal ? "true" : "false";
			default:
				return "0";
		}
	}

	// =============================================================================
	// CollectDecls : passe 1 : collecter in/out/uniforms/buffers
	// Appelée par Generate() au lieu de la boucle inline
	// =============================================================================
	void NkSLCodeGenHLSL::CollectDecls(NkSLProgramNode *prog) {
		mInputVars.Clear();
		mOutputVars.Clear();
		mCBuffers.Clear();
		mSBuffers.Clear();
		mUniforms.Clear();
		mMatrixNames.Clear();
		mIndexedMatrixNames.Clear();
		mMatrixArrayNames.Clear();
		mWritesDepth = false;
		for (auto *child : prog->children) {
			if (!child)
				continue;
			switch (child->kind) {
				case NkSLNodeKind::NK_SLNodeKind_Decl_Input:
					mInputVars.PushBack(static_cast<NkSLVarDeclNode *>(child));
					break;
				case NkSLNodeKind::NK_SLNodeKind_Decl_Output:
					mOutputVars.PushBack(static_cast<NkSLVarDeclNode *>(child));
					break;
				case NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block:
				case NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant: {
					auto *cb = static_cast<NkSLBlockDeclNode *>(child);
					mCBuffers.PushBack(cb);
					// Collecter les membres de type matrice pour détecter mul() dans GenExpr.
					// Nom PRÉFIXÉ (= ce que GenExpr MEMBER émet) pour que `lhs == mname` matche.
					for (auto *m : cb->members)
						if (m->type && NkSLTypeIsMatrix(m->type->baseType))
							mMatrixNames.PushBack(NkSLCBMember(cb->blockName, m->name));
					// (15/12/2026) les memes, separees en matrices seules et tableaux (indice)
					for (auto *m : cb->members)
						if (m->type && NkSLTypeIsMatrix(m->type->baseType))
							(m->type->arraySize != 0 ? mMatrixArrayNames : mIndexedMatrixNames)
								.PushBack(NkSLCBMember(cb->blockName, m->name));
					break;
				}
				case NkSLNodeKind::NK_SLNodeKind_Decl_Struct: {
					// Membres de struct de type matrice (ex. ShadowSlot.shadowMatrix) : on
					// les détecte via EndsWith(".<membre>") dans le handler `*` → mul().
					auto *s = static_cast<NkSLStructDeclNode *>(child);
					for (auto *m : s->members)
						if (m->type && NkSLTypeIsMatrix(m->type->baseType)) {
							mMatrixNames.PushBack(m->name);
							// (15/12/2026) seule ou tableau, pour l'indice
							(m->type->arraySize != 0 ? mMatrixArrayNames : mIndexedMatrixNames).PushBack(m->name);
						}
					break;
				}
				case NkSLNodeKind::NK_SLNodeKind_Decl_Storage_Block:
					mSBuffers.PushBack(static_cast<NkSLBlockDeclNode *>(child));
					break;
				case NkSLNodeKind::NK_SLNodeKind_Decl_Var: {
					auto *v = static_cast<NkSLVarDeclNode *>(child);
					if (v->storage == NkSLStorageQual::NK_SLStorageQual_Uniform)
						mUniforms.PushBack(v);
					// (15/12/2026) une uniforme globale de type matrice, seule ou tableau (indice)
					if (v->type && NkSLTypeIsMatrix(v->type->baseType) && !v->name.Empty())
						(v->type->arraySize != 0 ? mMatrixArrayNames : mIndexedMatrixNames).PushBack(v->name);
					break;
				}
				case NkSLNodeKind::NK_SLNodeKind_Decl_Function:
					// Scanner les variables locales matricielles dans le corps de la fonction
					ScanLocalMatrices(child, mMatrixNames);
					// (15/12/2026) seules ou tableaux, pour l'indice sur une matrice
					NkSLScanMatrixLocals(child, mIndexedMatrixNames, mMatrixArrayNames);
					// Détecter si gl_FragDepth est écrit (pour conditionnellement émettre SV_Depth)
					if (mStage == NkSLStage::NK_SLStage_Fragment && ScanWritesDepth(child))
						mWritesDepth = true;
					break;
				default:
					break;
			}
		}
	}

	// =============================================================================
	// GenDecl + GenVarDecl HLSL
	// =============================================================================
	void NkSLCodeGenHLSL::GenDecl(NkSLNode *node) {
		if (!node)
			return;
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Decl_Struct:
				GenStruct(static_cast<NkSLStructDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block:
			case NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant:
				GenCBuffer(static_cast<NkSLBlockDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Storage_Block:
				GenSBuffer(static_cast<NkSLBlockDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Function:
				GenFunction(static_cast<NkSLFunctionDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Var:
				GenVarDecl(static_cast<NkSLVarDeclNode *>(node), true);
				break;
			default:
				break;
		}
	}

	void NkSLCodeGenHLSL::GenVarDecl(NkSLVarDeclNode *v, bool isGlobal) {
		if (!v || !v->type)
			return;
		// Mémoire PARTAGÉE du groupe de calcul : `shared` en NkSL/GLSL s'écrit
		// `groupshared` en HLSL. Sans ce cas, la déclaration tombait dans le `return`
		// ci-dessous et DISPARAISSAIT du HLSL généré : le corps référençait alors une
		// variable jamais déclarée (X3004) et, si un jour elle avait été déclarée sans
		// le qualificateur, chaque thread aurait eu SA copie : le noyau aurait rendu un
		// résultat faux sans rien signaler. C'est le seul qualificateur de stockage que
		// GLSL/GLSL-Vulkan/MSL émettaient et que les deux générateurs HLSL perdaient.
		if (isGlobal && v->storage == NkSLStorageQual::NK_SLStorageQual_Shared) {
			EmitLine("groupshared " + TypeToHLSL(v->type) + " " + v->name.ToLower() + HlslArrSuffix(v->type) + ";");
			return;
		}
		// Les globales in/out/uniform sont gérées via les structs : on émet seulement les const
		if (isGlobal) {
			if (!v->isConst)
				return; // les uniformes sont dans les cbuffers
		}
		// Nom en lowercase : l'AST NkSL normalise les RÉFÉRENCES d'identifiants en
		// lowercase, donc la déclaration globale const doit l'être aussi (sinon
		// `kContrastMin` déclaré vs `kcontrastmin` référencé → X3004 undeclared).
		NkString line = (v->isConst ? "static const " : "") + TypeToHLSL(v->type) + " " + v->name.ToLower() +
						HlslArrSuffix(v->type);
		if (v->initializer)
			line += " = " + GenExpr(v->initializer);
		EmitLine(line + ";");
	}

} // namespace nkentseu