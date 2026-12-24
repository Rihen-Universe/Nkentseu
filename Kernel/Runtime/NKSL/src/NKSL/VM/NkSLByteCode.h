#pragma once
/**
 * @file NkSLByteCode.h
 * @brief Jeu d'instructions du bytecode NkSL (cible NK_BYTECODE).
 * @ingroup NKSL
 *
 * Représentation intermédiaire COMPACTE à registres, émise depuis l'arbre syntaxique par NkSLCodeGenBytecode et
 * exécutée par NkSLVM (rendu logiciel). Remplacera les lambdas C++ écrites à la main dans NkSWShaderBridge.
 *
 * Modèle de valeur : tout est un vecteur de floats (jusqu'à 16 = mat4) :
 *   - scalaire (float, bool, int) : count = 1, v[0] ;
 *   - vecN : count = N, v[0..N-1] ;
 *   - mat3 : count = 9, par colonnes (colonne 0 = v[0..2]...) ;
 *   - mat4 : count = 16, par colonnes ;
 *   bool et int sont rangés en float (0.0 ou 1.0 ; conversions explicites par OP_FLOOR...).
 *
 * Modèle d'exécution : machine à registres (pas de pile d'opérandes). Chaque instruction lit et écrit des
 * registres ; le flot de contrôle saute vers des indices d'instruction résolus à la génération.
 *
 * Entrées et sorties (contrat avec l'hôte, NkSLVMEnv) : inputs et outputs sont des tableaux PLATS de floats,
 * indexés par décalage de composante (donné par le générateur, dans l'ordre des locations). Les uniformes sont
 * un bloc d'octets lu par décalage en octets.
 */
#include "NKSL/Core/NkSLTypes.h"

namespace nkentseu {

	/**
	 * @brief Une valeur à l'exécution : de 1 à 16 floats (scalaire, vecteur, mat3 ou mat4 par colonnes).
	 * @ingroup NKSL
	 */
	struct NkSLValue {
			float v[16] = {0};
			uint8 count = 1; // nb de floats valides (1,2,3,4,9,16)

			/**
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
	 * @brief Les codes d'opération du bytecode.
	 * @ingroup NKSL
	 * @note Opérandes : a = destination, b et c = sources, imm = indice ou valeur immédiate selon l'opération.
	 */
	enum class NkSLOp : uint16 {
		OP_NOP = 0,

		// Chargement / déplacement
		OP_LOADK,	  // a = const[imm]
		OP_MOV,		  // a = b
		OP_LOAD_IN,	  // a = inputs[imm..imm+count) ; count dans 'aux'
		OP_LOAD_UNI,  // a = uniforms@byteOffset(imm) ; count dans 'aux'
		OP_STORE_OUT, // outputs[imm..] = b ; count dans 'aux'

		// Construction / accès composantes
		OP_CONSTRUCT,  // a = vec<aux>( regs b..b+imm-1 concaténés ) ; imm=nb args, aux=count cible
		OP_SWIZZLE,	   // a = b.swizzle(imm) ; imm = masque 4×2bits, aux=count cible
		OP_WRITE_COMP, // a[composantes du masque imm] = b   (assignation swizzle/index, aux=count masque)
		OP_INDEX,	   // a = b[ (int)c ]  (colonne de matrice -> vecN, ou composante)

		// Arithmétique (composante par composante, broadcast scalaire)
		OP_ADD,
		OP_SUB,
		OP_MUL,
		OP_DIV,
		OP_NEG,
		OP_MOD,
		OP_MATMUL, // a = b * c  (mat*mat, mat*vec, vec*mat selon counts)

		// Comparaisons / logique (résultat scalaire 0/1)
		OP_LT,
		OP_GT,
		OP_LE,
		OP_GE,
		OP_EQ,
		OP_NE,
		OP_AND,
		OP_OR,
		OP_NOT,
		OP_ANY,
		OP_ALL, // réduction bvecN → scalaire (any/all)
		OP_CMP_LT,
		OP_CMP_GT,
		OP_CMP_LE,
		OP_CMP_GE,
		OP_CMP_EQ,
		OP_CMP_NE, // comparaisons composante (lessThan…)
		OP_LOAD_VID,
		OP_LOAD_IID, // gl_VertexID / gl_InstanceID (fournis par l'hôte)

		// Builtins maths
		OP_DOT,
		OP_CROSS,
		OP_NORMALIZE,
		OP_LENGTH,
		OP_DISTANCE,
		OP_REFLECT,
		OP_REFRACT,
		OP_MIX,
		OP_CLAMP,
		OP_SATURATE,
		OP_STEP,
		OP_SMOOTHSTEP,
		OP_POW,
		OP_SQRT,
		OP_INVSQRT,
		OP_ABS,
		OP_SIGN,
		OP_FLOOR,
		OP_CEIL,
		OP_FRACT,
		OP_MODF,
		OP_MIN,
		OP_MAX,
		OP_EXP,
		OP_LOG,
		OP_EXP2,
		OP_LOG2,
		OP_SIN,
		OP_COS,
		OP_TAN,
		OP_ASIN,
		OP_ACOS,
		OP_ATAN,
		OP_RADIANS,
		OP_DEGREES,
		OP_TRANSPOSE,
		OP_INVERSE,

		// Textures (samplerIdx = imm)
		OP_TEX_SAMPLE,		  // a = sample2D(imm, b.xy [, lod=c.x])
		OP_TEX_SAMPLE_SHADOW, // a = shadow2D(imm, b.xyz)  (xy=uv, z=compare) -> scalaire
		OP_TEX_SIZE,		  // a = textureSize(imm) -> vec2

		// Contrôle de flux
		OP_JMP,		// pc = imm
		OP_JZ,		// si b.x == 0 : pc = imm
		OP_JNZ,		// si b.x != 0 : pc = imm
		OP_DISCARD, // fragment : rejeter
		OP_RET,		// fin du shader

		OP_COUNT
	};

	/**
	 * @brief Une instruction : un code d'opération, trois registres, une valeur immédiate et un compte auxiliaire.
	 * @ingroup NKSL
	 */
	struct NkSLInstr {
			NkSLOp op = NkSLOp::OP_NOP;
			uint16 a = 0;  // registre destination
			uint16 b = 0;  // source 1
			uint16 c = 0;  // source 2
			int32 imm = 0; // constante / index in/uni/out / sampler / cible saut / masque
			uint8 aux = 0; // count auxiliaire (composantes I/O, taille construct…)
	};

	/**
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
	 * @brief Un échantillonneur de texture : son nom, sa liaison et s'il compare la profondeur (ombre).
	 * @ingroup NKSL
	 */
	struct NkSLVMSampler {
			NkString name;
			uint32 index = 0; // slot de binding (= reflection)
			bool isShadow = false;
	};

	/**
	 * @brief Le descripteur (set, binding) d'un bloc d'uniformes, rangé à son indice de bloc.
	 * @ingroup NKSL
	 * @note OP_LOAD_UNI.c porte l'indice de bloc ; l'hôte fournit env.uboBlobs[indice].
	 */
	struct NkSLUBOBlock {
			uint16 set = 0;
			uint16 binding = 0;
	};

	/**
	 * @brief Le programme de bytecode d'un étage : instructions, constantes, registres et disposition des données.
	 * @ingroup NKSL
	 */
	struct NkSLByteProgram {
			NkSLStage stage = NkSLStage::NK_VERTEX;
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
			 * @brief Indique si le programme contient du code.
			 * @return true s'il y a au moins une instruction.
			 */
			bool IsValid() const {
				return !code.Empty();
			}
	};

	/**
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
	 * @brief Le nombre de composantes d'un masque de swizzle.
	 * @param mask Le masque fait par NkSLMakeSwizzle.
	 * @return De 1 à 4.
	 */
	inline uint32 NkSLSwizzleCount(int32 mask) {
		return (uint32)((mask >> 8) & 7);
	}

	/**
	 * @brief L'indice source d'une composante d'un masque de swizzle.
	 * @param mask Le masque fait par NkSLMakeSwizzle.
	 * @param i    Le rang de la composante dans le résultat (0 à 3).
	 * @return L'indice lu : 0 à 3 pour x, y, z, w.
	 */
	inline uint8 NkSLSwizzleIdx(int32 mask, uint32 i) {
		return (uint8)((mask >> (i * 2)) & 3);
	}

	/**
	 * @brief L'environnement d'une exécution, fourni par l'hôte (périphérique logiciel).
	 * @ingroup NKSL
	 * @note Les tableaux plats sont remplis et lus par l'hôte selon la disposition des symboles du programme ;
	 *       les fonctions d'échantillonnage renvoient vers NkSWTexture, ctx est opaque pour la machine.
	 */
	struct NkSLVMEnv {
			const float *inputs = nullptr;	 // floats d'entrée  (taille = inputFloats)
			float *outputs = nullptr;		 // floats de sortie (taille = outputFloats)
			const uint8 *uniforms = nullptr; // blob UBO (mono-UBO / fallback bloc 0)
			const uint8 *uboBlobs[8] = {};	 // multi-UBO : blob par index de bloc (OP_LOAD_UNI.c)
			int vertexID = 0;				 // gl_VertexID   (fourni par l'hôte, stage vertex)
			int instanceID = 0;				 // gl_InstanceID

			// Échantillonnage texture (callbacks vers NkSWTexture). ctx = opaque hôte.
			void *ctx = nullptr;
			void (*sampleTex)(void *ctx, int sampler, float u, float v, float lod, float out[4]) = nullptr;
			float (*sampleShadow)(void *ctx, int sampler, float u, float v, float z) = nullptr;
			void (*texSize)(void *ctx, int sampler, float out[2]) = nullptr;

			bool discarded = false; // mis à true par OP_DISCARD
	};

} // namespace nkentseu
