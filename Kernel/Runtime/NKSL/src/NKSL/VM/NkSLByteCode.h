/**
 * @file NkSLByteCode.h
 * @brief Jeu d'instructions du bytecode NkSL (cible NK_SLTarget_Bytecode).
 * @ingroup NKSL
 *
 *          Représentation intermédiaire COMPACTE à registres, émise depuis l'arbre syntaxique par NkSLCodeGenBytecode et
 *          exécutée par NkSLVM (rendu logiciel). Remplacera les lambdas C++ écrites à la main dans NkSWShaderBridge.
 *
 *          Modèle de valeur : tout est un vecteur de floats (jusqu'à 16 = mat4) :
 *            - scalaire (float, bool, int) : count = 1, v[0] ;
 *            - vecN : count = N, v[0..N-1] ;
 *            - mat3 : count = 9, par colonnes (colonne 0 = v[0..2]...) ;
 *            - mat4 : count = 16, par colonnes ;
 *            bool et int sont rangés en float (0.0 ou 1.0 ; conversions explicites par NK_SLOp_Op_Floor...).
 *
 *          Modèle d'exécution : machine à registres (pas de pile d'opérandes). Chaque instruction lit et écrit des
 *          registres ; le flot de contrôle saute vers des indices d'instruction résolus à la génération.
 *
 *          Entrées et sorties (contrat avec l'hôte, NkSLVMEnv) : inputs et outputs sont des tableaux PLATS de floats,
 *          indexés par décalage de composante (donné par le générateur, dans l'ordre des locations). Les uniformes sont
 *          un bloc d'octets lu par décalage en octets.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSLBYTECODE_H__
#define __NKENTSEU_NKSL_NKSLBYTECODE_H__
#include "NKSL/Core/NkSLTypes.h"

namespace nkentseu {

	/**
	 * @struct NkSLValue
	 * @brief Une valeur à l'exécution : de 1 à 16 floats (scalaire, vecteur, mat3 ou mat4 par colonnes).
	 * @ingroup NKSL
	 */
	struct NkSLValue {
			float v[16] = {0};
			uint8 count = 1; // nb de floats valides (1,2,3,4,9,16)

			/**
			 * @fn Scalar
			 * @brief Fabrique une valeur scalaire.
			 * @param x La valeur.
			 * @return Une valeur à une composante (count = 1, v[0] = x).
			 */
			static NkSLValue Scalar(float x) {
				NkSLValue r;
				r.count = 1;
				r.v[0] = x;
				return r;
			}
	};

	/**
	 * @enum NkSLOp
	 * @brief Les codes d'opération du bytecode.
	 * @ingroup NKSL
	 * @note Opérandes : a = destination, b et c = sources, imm = indice ou valeur immédiate selon l'opération.
	 */
	enum class NkSLOp : uint16 {
		NK_SLOp_Op_Nop = 0,

		// Chargement / déplacement
		NK_SLOp_Op_Loadk,	  // a = const[imm]
		NK_SLOp_Op_MOV,		  // a = b
		NK_SLOp_Op_Load_In,	  // a = inputs[imm..imm+count) ; count dans 'aux'
		NK_SLOp_Op_Load_Uni,  // a = uniforms@byteOffset(imm) ; count dans 'aux'
		NK_SLOp_Op_Store_Out, // outputs[imm..] = b ; count dans 'aux'

		// Construction / accès composantes
		NK_SLOp_Op_Construct,  // a = vec<aux>( regs b..b+imm-1 concaténés ) ; imm=nb args, aux=count cible
		NK_SLOp_Op_Swizzle,	   // a = b.swizzle(imm) ; imm = masque 4×2bits, aux=count cible
		NK_SLOp_Op_Write_Comp, // a[composantes du masque imm] = b   (assignation swizzle/index, aux=count masque)
		NK_SLOp_Op_Index,	   // a = b[ (int)c ]  (colonne de matrice -> vecN, ou composante)

		// Arithmétique (composante par composante, broadcast scalaire)
		NK_SLOp_Op_Add,
		NK_SLOp_Op_Sub,
		NK_SLOp_Op_Mul,
		NK_SLOp_Op_Div,
		NK_SLOp_Op_Neg,
		NK_SLOp_Op_Mod,
		NK_SLOp_Op_Matmul, // a = b * c  (mat*mat, mat*vec, vec*mat selon counts)

		// Comparaisons / logique (résultat scalaire 0/1)
		NK_SLOp_Op_Lt,
		NK_SLOp_Op_Gt,
		NK_SLOp_Op_Le,
		NK_SLOp_Op_Ge,
		NK_SLOp_Op_Eq,
		NK_SLOp_Op_Ne,
		NK_SLOp_Op_And,
		NK_SLOp_Op_Or,
		NK_SLOp_Op_Not,
		NK_SLOp_Op_Any,
		NK_SLOp_Op_All, // réduction bvecN → scalaire (any/all)
		NK_SLOp_Op_Cmp_Lt,
		NK_SLOp_Op_Cmp_Gt,
		NK_SLOp_Op_Cmp_Le,
		NK_SLOp_Op_Cmp_Ge,
		NK_SLOp_Op_Cmp_Eq,
		NK_SLOp_Op_Cmp_Ne, // comparaisons composante (lessThan…)
		NK_SLOp_Op_Load_Vid,
		NK_SLOp_Op_Load_Iid, // gl_VertexID / gl_InstanceID (fournis par l'hôte)

		// Builtins maths
		NK_SLOp_Op_Dot,
		NK_SLOp_Op_Cross,
		NK_SLOp_Op_Normalize,
		NK_SLOp_Op_Length,
		NK_SLOp_Op_Distance,
		NK_SLOp_Op_Reflect,
		NK_SLOp_Op_Refract,
		NK_SLOp_Op_Mix,
		NK_SLOp_Op_Clamp,
		NK_SLOp_Op_Saturate,
		NK_SLOp_Op_Step,
		NK_SLOp_Op_Smoothstep,
		NK_SLOp_Op_Pow,
		NK_SLOp_Op_Sqrt,
		NK_SLOp_Op_Invsqrt,
		NK_SLOp_Op_Abs,
		NK_SLOp_Op_Sign,
		NK_SLOp_Op_Floor,
		NK_SLOp_Op_Ceil,
		NK_SLOp_Op_Fract,
		NK_SLOp_Op_Modf,
		NK_SLOp_Op_Min,
		NK_SLOp_Op_Max,
		NK_SLOp_Op_Exp,
		NK_SLOp_Op_Log,
		NK_SLOp_Op_Exp_2,
		NK_SLOp_Op_Log_2,
		NK_SLOp_Op_Sin,
		NK_SLOp_Op_Cos,
		NK_SLOp_Op_Tan,
		NK_SLOp_Op_Asin,
		NK_SLOp_Op_Acos,
		NK_SLOp_Op_Atan,
		NK_SLOp_Op_Radians,
		NK_SLOp_Op_Degrees,
		NK_SLOp_Op_Transpose,
		NK_SLOp_Op_Inverse,

		// Textures (samplerIdx = imm)
		NK_SLOp_Op_Tex_Sample,		  // a = sample2D(imm, b.xy [, lod=c.x])
		NK_SLOp_Op_Tex_Sample_Shadow, // a = shadow2D(imm, b.xyz)  (xy=uv, z=compare) -> scalaire
		NK_SLOp_Op_Tex_Size,		  // a = textureSize(imm) -> vec2

		// Contrôle de flux
		NK_SLOp_Op_Jmp,		// pc = imm
		NK_SLOp_Op_Jz,		// si b.x == 0 : pc = imm
		NK_SLOp_Op_Jnz,		// si b.x != 0 : pc = imm
		NK_SLOp_Op_Discard, // fragment : rejeter
		NK_SLOp_Op_Ret,		// fin du shader

		NK_SLOp_Op_Count
	};

	/**
	 * @struct NkSLInstr
	 * @brief Une instruction : un code d'opération, trois registres, une valeur immédiate et un compte auxiliaire.
	 * @ingroup NKSL
	 */
	struct NkSLInstr {
			NkSLOp op = NkSLOp::NK_SLOp_Op_Nop;
			uint16 a = 0;  // registre destination
			uint16 b = 0;  // source 1
			uint16 c = 0;  // source 2
			int32 imm = 0; // constante / index in/uni/out / sampler / cible saut / masque
			uint8 aux = 0; // count auxiliaire (composantes I/O, taille construct…)
	};

	/**
	 * @struct NkSLVMSymbol
	 * @brief Une entrée, une sortie ou un uniforme : son nom et sa place dans le tableau plat ou le bloc d'octets.
	 * @ingroup NKSL
	 */
	struct NkSLVMSymbol {
			NkString name;
			uint32 offset = 0;	 // offset en FLOATS (in/out) ou en OCTETS (uniform)
			uint8 count = 1;	 // nb de composantes (floats)
			uint32 location = 0; // location/ordre déclaré (in/out)
	};

	/**
	 * @struct NkSLVMSampler
	 * @brief Un échantillonneur de texture : son nom, sa liaison et s'il compare la profondeur (ombre).
	 * @ingroup NKSL
	 */
	struct NkSLVMSampler {
			NkString name;
			uint32 index = 0; // slot de binding (= reflection)
			bool isShadow = false;
	};

	/**
	 * @struct NkSLUBOBlock
	 * @brief Le descripteur (set, binding) d'un bloc d'uniformes, rangé à son indice de bloc.
	 * @ingroup NKSL
	 * @note NK_SLOp_Op_Load_Uni.c porte l'indice de bloc ; l'hôte fournit env.uboBlobs[indice].
	 */
	struct NkSLUBOBlock {
			uint16 set = 0;
			uint16 binding = 0;
	};

	/**
	 * @struct NkSLByteProgram
	 * @brief Le programme de bytecode d'un étage : instructions, constantes, registres et disposition des données.
	 * @ingroup NKSL
	 */
	struct NkSLByteProgram {
			NkSLStage stage = NkSLStage::NK_SLStage_Vertex;
			NkVector<NkSLInstr> code;
			NkVector<NkSLValue> constants;
			uint32 regCount = 0; // nb de registres requis

			NkVector<NkSLVMSymbol> inputs;	 // attributs (vertex) ou varyings (fragment)
			NkVector<NkSLVMSymbol> outputs;	 // position+varyings (vertex) ou fragColor (fragment)
			NkVector<NkSLVMSymbol> uniforms; // membres d'UBO (par byteOffset, dans le bloc)
			NkVector<NkSLVMSampler> samplers;
			NkVector<NkSLUBOBlock> uboBlocks; // multi-UBO : (set,binding) par index de bloc

			uint32 inputFloats = 0;	 // taille du tableau d'inputs (floats)
			uint32 outputFloats = 0; // taille du tableau d'outputs (floats)

			/**
			 * @fn IsValid
			 * @brief Indique si le programme contient du code.
			 * @return true s'il y a au moins une instruction.
			 */
			bool IsValid() const {
				return !code.Empty();
			}
	};

	/**
	 * @fn NkSLMakeSwizzle
	 * @brief Encode un masque de swizzle : 4 composantes sur 2 bits chacune, et leur nombre.
	 * @param a Première composante : 0 à 3 pour x, y, z, w.
	 * @param b Deuxième composante, ou 0xFF si absente.
	 * @param c Troisième composante, ou 0xFF si absente.
	 * @param d Quatrième composante, ou 0xFF si absente.
	 * @return Le masque : bits 0 à 7 = les indices, bits 8 à 10 = le nombre de composantes (1 à 4).
	 * @note Le nombre vient de la dernière composante présente : passer les composantes dans l'ordre, sans trou.
	 */
	inline int32 NkSLMakeSwizzle(uint8 a, uint8 b = 0xFF, uint8 c = 0xFF, uint8 d = 0xFF) {
		// chaque composante : 0..3 = x/y/z/w, 0xFF = absente. On encode count + indices.
		uint32 n = 1;
		if (b != 0xFF)
			n = 2;
		if (c != 0xFF)
			n = 3;
		if (d != 0xFF)
			n = 4;
		uint32 m = (a & 3) | ((b & 3) << 2) | ((c & 3) << 4) | ((d & 3) << 6) | (n << 8);
		return (int32)m;
	}

	/**
	 * @fn NkSLSwizzleCount
	 * @brief Le nombre de composantes d'un masque de swizzle.
	 * @param mask Le masque fait par NkSLMakeSwizzle.
	 * @return De 1 à 4.
	 */
	inline uint32 NkSLSwizzleCount(int32 mask) {
		return (uint32)((mask >> 8) & 7);
	}

	/**
	 * @fn NkSLSwizzleIdx
	 * @brief L'indice source d'une composante d'un masque de swizzle.
	 * @param mask Le masque fait par NkSLMakeSwizzle.
	 * @param i    Le rang de la composante dans le résultat (0 à 3).
	 * @return L'indice lu : 0 à 3 pour x, y, z, w.
	 */
	inline uint8 NkSLSwizzleIdx(int32 mask, uint32 i) {
		return (uint8)((mask >> (i * 2)) & 3);
	}

	/**
	 * @struct NkSLVMEnv
	 * @brief L'environnement d'une exécution, fourni par l'hôte (périphérique logiciel).
	 * @ingroup NKSL
	 * @note Les tableaux plats sont remplis et lus par l'hôte selon la disposition des symboles du programme ;
	 *       les fonctions d'échantillonnage renvoient vers NkSWTexture, ctx est opaque pour la machine.
	 */
	struct NkSLVMEnv {
			const float *inputs = nullptr;	 // floats d'entrée  (taille = inputFloats)
			float *outputs = nullptr;		 // floats de sortie (taille = outputFloats)
			const uint8 *uniforms = nullptr; // blob UBO (mono-UBO / fallback bloc 0)
			const uint8 *uboBlobs[8] = {};	 // multi-UBO : blob par index de bloc (NK_SLOp_Op_Load_Uni.c)
			int vertexID = 0;				 // gl_VertexID   (fourni par l'hôte, stage vertex)
			int instanceID = 0;				 // gl_InstanceID

			// Échantillonnage texture (callbacks vers NkSWTexture). ctx = opaque hôte.
			void *ctx = nullptr;
			void (*sampleTex)(void *ctx, int sampler, float u, float v, float lod, float out[4]) = nullptr;
			float (*sampleShadow)(void *ctx, int sampler, float u, float v, float z) = nullptr;
			void (*texSize)(void *ctx, int sampler, float out[2]) = nullptr;

			bool discarded = false; // mis à true par NK_SLOp_Op_Discard
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLBYTECODE_H__
