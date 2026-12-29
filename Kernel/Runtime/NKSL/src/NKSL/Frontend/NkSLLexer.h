// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKSL_NKSLLEXER_H__
#define __NKENTSEU_NKSL_NKSLLEXER_H__
/**
 * @file NkSLLexer.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Analyse lexicale du langage NkSL.
 * @ingroup NKSL
 *
 * NkSL a une syntaxe proche du GLSL, avec des annotations @ pour les liaisons (bindings).
 */
#include "NKSL/Core/NkSLTypes.h"

namespace nkentseu {

	// =============================================================================
	// Tokens
	// =============================================================================
	/**
	 * @enum NkSLTokenKind
	 * @brief La nature d'un jeton : littéral, identifiant, mot-clé, opérateur, délimiteur ou fin du texte.
	 * @ingroup NKSL
	 */
	enum class NkSLTokenKind : uint32 {
		// Littéraux
		NK_SLTokenKind_Lit_Int,
		NK_SLTokenKind_Lit_Uint,
		NK_SLTokenKind_Lit_Float,
		NK_SLTokenKind_Lit_Double,
		NK_SLTokenKind_Lit_Bool,
		NK_SLTokenKind_Lit_String,
		// Identifiants
		NK_SLTokenKind_Ident,
		// Mots-clés de types
		NK_SLTokenKind_Kw_Void,
		NK_SLTokenKind_Kw_Bool,
		NK_SLTokenKind_Kw_Int,
		NK_SLTokenKind_Kw_Uint,
		NK_SLTokenKind_Kw_Float,
		NK_SLTokenKind_Kw_Double,
		NK_SLTokenKind_Kw_Half, // FP16 natif (additif) — float16_t (GLSL/VK) / half (HLSL/MSL)
		NK_SLTokenKind_Kw_Bvec2,
		NK_SLTokenKind_Kw_Bvec3,
		NK_SLTokenKind_Kw_Bvec4,
		NK_SLTokenKind_Kw_Ivec2,
		NK_SLTokenKind_Kw_Ivec3,
		NK_SLTokenKind_Kw_Ivec4,
		NK_SLTokenKind_Kw_Uvec2,
		NK_SLTokenKind_Kw_Uvec3,
		NK_SLTokenKind_Kw_Uvec4,
		NK_SLTokenKind_Kw_Vec2,
		NK_SLTokenKind_Kw_Vec3,
		NK_SLTokenKind_Kw_Vec4,
		NK_SLTokenKind_Kw_Dvec2,
		NK_SLTokenKind_Kw_Dvec3,
		NK_SLTokenKind_Kw_Dvec4,
		NK_SLTokenKind_Kw_Mat2,
		NK_SLTokenKind_Kw_Mat3,
		NK_SLTokenKind_Kw_Mat4,
		NK_SLTokenKind_Kw_Mat2x2,
		NK_SLTokenKind_Kw_Mat2x3,
		NK_SLTokenKind_Kw_Mat2x4,
		NK_SLTokenKind_Kw_Mat3x2,
		NK_SLTokenKind_Kw_Mat3x3,
		NK_SLTokenKind_Kw_Mat3x4,
		NK_SLTokenKind_Kw_Mat4x2,
		NK_SLTokenKind_Kw_Mat4x3,
		NK_SLTokenKind_Kw_Mat4x4,
		NK_SLTokenKind_Kw_Dmat2,
		NK_SLTokenKind_Kw_Dmat3,
		NK_SLTokenKind_Kw_Dmat4,
		// Samplers
		NK_SLTokenKind_Kw_Sampler_2D,
		NK_SLTokenKind_Kw_Sampler_2D_Shadow,
		NK_SLTokenKind_Kw_Sampler_2D_Array,
		NK_SLTokenKind_Kw_Sampler_2D_Array_Shadow,
		NK_SLTokenKind_Kw_Samplercube,
		NK_SLTokenKind_Kw_Samplercube_Shadow,
		NK_SLTokenKind_Kw_Sampler_3D,
		NK_SLTokenKind_Kw_Isampler_2D,
		NK_SLTokenKind_Kw_Usampler_2D,
		// Images
		NK_SLTokenKind_Kw_Image_2D,
		NK_SLTokenKind_Kw_Iimage_2D,
		NK_SLTokenKind_Kw_Uimage_2D,
		// Samplers/images additionnels (toutes dimensionalites)
		NK_SLTokenKind_Kw_Sampler_1D,
		NK_SLTokenKind_Kw_Sampler_1D_Array,
		NK_SLTokenKind_Kw_Samplercube_Array,
		NK_SLTokenKind_Kw_Samplercube_Array_Shadow,
		NK_SLTokenKind_Kw_Sampler_2_Dms,
		NK_SLTokenKind_Kw_Isampler_1D,
		NK_SLTokenKind_Kw_Usampler_1D,
		NK_SLTokenKind_Kw_Isampler_3D,
		NK_SLTokenKind_Kw_Usampler_3D,
		NK_SLTokenKind_Kw_Isamplercube,
		NK_SLTokenKind_Kw_Usamplercube,
		NK_SLTokenKind_Kw_Isampler_2D_Array,
		NK_SLTokenKind_Kw_Usampler_2D_Array,
		NK_SLTokenKind_Kw_Isamplercube_Array,
		NK_SLTokenKind_Kw_Usamplercube_Array,
		NK_SLTokenKind_Kw_Image_1D,
		NK_SLTokenKind_Kw_Iimage_1D,
		NK_SLTokenKind_Kw_Uimage_1D,
		NK_SLTokenKind_Kw_Image_3D,
		NK_SLTokenKind_Kw_Iimage_3D,
		NK_SLTokenKind_Kw_Uimage_3D,
		NK_SLTokenKind_Kw_Imagecube,
		NK_SLTokenKind_Kw_Iimagecube,
		NK_SLTokenKind_Kw_Uimagecube,
		NK_SLTokenKind_Kw_Image_2D_Array,
		NK_SLTokenKind_Kw_Iimage_2D_Array,
		NK_SLTokenKind_Kw_Uimage_2D_Array,
		// (13/11/2026, plan RTX etape 2) le lancer de rayons en ligne
		NK_SLTokenKind_Kw_Accel_Struct,
		NK_SLTokenKind_Kw_Ray_Query,
		// Qualificateurs de stockage
		NK_SLTokenKind_Kw_In,
		NK_SLTokenKind_Kw_Out,
		NK_SLTokenKind_Kw_Inout,
		NK_SLTokenKind_Kw_Uniform,
		NK_SLTokenKind_Kw_Buffer,
		NK_SLTokenKind_Kw_Push_Constant,
		NK_SLTokenKind_Kw_Shared,
		NK_SLTokenKind_Kw_Workgroup,
		// Interpolation
		NK_SLTokenKind_Kw_Smooth,
		NK_SLTokenKind_Kw_Flat,
		NK_SLTokenKind_Kw_Noperspective,
		// Précision
		NK_SLTokenKind_Kw_Lowp,
		NK_SLTokenKind_Kw_Mediump,
		NK_SLTokenKind_Kw_Highp,
		// Contrôle de flux
		NK_SLTokenKind_Kw_If,
		NK_SLTokenKind_Kw_Else,
		NK_SLTokenKind_Kw_For,
		NK_SLTokenKind_Kw_While,
		NK_SLTokenKind_Kw_Do,
		NK_SLTokenKind_Kw_Break,
		NK_SLTokenKind_Kw_Continue,
		NK_SLTokenKind_Kw_Return,
		NK_SLTokenKind_Kw_Discard,
		NK_SLTokenKind_Kw_Switch,
		NK_SLTokenKind_Kw_Case,
		NK_SLTokenKind_Kw_Default,
		// Struct / block
		NK_SLTokenKind_Kw_Struct,
		NK_SLTokenKind_Kw_Layout,
		// Qualificateurs compute
		NK_SLTokenKind_Kw_Local_Size_X,
		NK_SLTokenKind_Kw_Local_Size_Y,
		NK_SLTokenKind_Kw_Local_Size_Z,
		// Const
		NK_SLTokenKind_Kw_Const,
		NK_SLTokenKind_Kw_Invariant,
		// Annotations NkSL (extensions au-delà de GLSL standard)
		NK_SLTokenKind_At_Binding,		 // @binding(set=0, binding=1)
		NK_SLTokenKind_At_Location,		 // @location(0)
		NK_SLTokenKind_At_Push_Constant, // @push_constant
		NK_SLTokenKind_At_Stage,		 // @stage(vertex)
		NK_SLTokenKind_At_Entry,		 // @entry
		NK_SLTokenKind_At_Builtin,		 // @builtin(position)
		// Builtins
		NK_SLTokenKind_Kw_Builtin_Position,
		NK_SLTokenKind_Kw_Builtin_Fragcoord,
		NK_SLTokenKind_Kw_Builtin_Fragdepth,
		NK_SLTokenKind_Kw_Builtin_Vertexid,
		NK_SLTokenKind_Kw_Builtin_Instanceid,
		NK_SLTokenKind_Kw_Builtin_Frontfacing,
		NK_SLTokenKind_Kw_Builtin_Localinvid,
		NK_SLTokenKind_Kw_Builtin_Globalinvid,
		NK_SLTokenKind_Kw_Builtin_Workinvid,
		// Opérateurs
		NK_SLTokenKind_Op_Plus,
		NK_SLTokenKind_Op_Minus,
		NK_SLTokenKind_Op_Star,
		NK_SLTokenKind_Op_Slash,
		NK_SLTokenKind_Op_Percent,
		NK_SLTokenKind_Op_And,
		NK_SLTokenKind_Op_Or,
		NK_SLTokenKind_Op_Xor,
		NK_SLTokenKind_Op_Not,
		NK_SLTokenKind_Op_Tilde,
		NK_SLTokenKind_Op_Left_Shift,
		NK_SLTokenKind_Op_Right_Shift,
		NK_SLTokenKind_Op_Eq,
		NK_SLTokenKind_Op_Neq,
		NK_SLTokenKind_Op_Lt,
		NK_SLTokenKind_Op_Gt,
		NK_SLTokenKind_Op_Le,
		NK_SLTokenKind_Op_Ge,
		NK_SLTokenKind_Op_Land,
		NK_SLTokenKind_Op_Lor,
		NK_SLTokenKind_Op_Lnot,
		NK_SLTokenKind_Op_Assign,
		NK_SLTokenKind_Op_Plus_Assign,
		NK_SLTokenKind_Op_Minus_Assign,
		NK_SLTokenKind_Op_Star_Assign,
		NK_SLTokenKind_Op_Slash_Assign,
		NK_SLTokenKind_Op_And_Assign,
		NK_SLTokenKind_Op_Or_Assign,
		NK_SLTokenKind_Op_Xor_Assign,
		NK_SLTokenKind_Op_Left_Shift_Assign,
		NK_SLTokenKind_Op_Right_Shift_Assign,
		NK_SLTokenKind_Op_Inc,
		NK_SLTokenKind_Op_Dec,
		NK_SLTokenKind_Op_Dot,
		NK_SLTokenKind_Op_Comma,
		NK_SLTokenKind_Op_Semicolon,
		NK_SLTokenKind_Op_Colon,
		NK_SLTokenKind_Op_Question,
		// Délimiteurs
		NK_SLTokenKind_Left_Paren,
		NK_SLTokenKind_Right_Paren,
		NK_SLTokenKind_Left_Bracket,
		NK_SLTokenKind_Right_Bracket,
		NK_SLTokenKind_Left_Brace,
		NK_SLTokenKind_Right_Brace,
		NK_SLTokenKind_At,	 // @
		NK_SLTokenKind_Hash, // #
		// Spéciaux
		NK_SLTokenKind_End_Of_File,
		NK_SLTokenKind_Unknown,
	};

	/**
	 * @struct NkSLToken
	 * @brief Un jeton lu dans le texte : sa nature, son texte brut, sa position et, pour un littéral, sa valeur.
	 * @ingroup NKSL
	 */
	struct NkSLToken {
			NkSLTokenKind kind = NkSLTokenKind::NK_SLTokenKind_Unknown;
			NkString text; // texte brut du token
			uint32 line = 0;
			uint32 column = 0;

			/**
			 * @brief La valeur d'un littéral : intVal (entier signé), uintVal (suffixe u), floatVal (réel, simple
			 *        ou double), boolVal (true ou false) ; sans objet pour les autres jetons.
			 */
			union {
					int64 intVal = 0;
					uint64 uintVal;
					double floatVal;
					bool boolVal;
			};
	};

	// =============================================================================
	// NkSLLexer
	// =============================================================================
	/**
	 * @class NkSLLexer
	 * @brief Découpe un texte NkSL en jetons, à la demande, avec une file de jetons lus d'avance.
	 * @ingroup NKSL
	 */
	class NkSLLexer {
		public:
			/**
			 * @brief Prépare la lecture d'un texte.
			 * @param source   Le texte NkSL, copié par le lexer.
			 * @param filename Le nom porté par les erreurs (« shader » par défaut).
			 */
			explicit NkSLLexer(const NkString &source, const NkString &filename = "shader");

			/**
			 * @fn Next
			 * @brief Consomme le prochain jeton.
			 * @return Le jeton ; NK_SLTokenKind_End_Of_File à la fin du texte, puis encore à chaque appel.
			 */
			NkSLToken Next();
			/**
			 * @fn Peek
			 * @brief Regarde le prochain jeton sans le consommer.
			 * @return Le jeton que rendra le prochain Next().
			 */
			NkSLToken Peek();
			/**
			 * @fn PeekAt
			 * @brief Regarde un jeton plus loin, sans rien consommer.
			 * @param offset Le rang du jeton : 0 = le prochain (comme Peek), 1 = celui d'après, etc.
			 * @return Le jeton à ce rang ; NK_SLTokenKind_End_Of_File au-delà de la fin.
			 */
			NkSLToken PeekAt(uint32 offset);

			/**
			 * @fn IsAtEnd
			 * @brief Indique si le texte a été lu jusqu'au bout.
			 * @return true quand la lecture a atteint la fin du texte.
			 * @note Des jetons lus d'avance par Peek ou PeekAt peuvent encore attendre dans la file : pour savoir
			 *       s'il reste un jeton à consommer, comparer Peek().kind à NK_SLTokenKind_End_Of_File.
			 */
			bool IsAtEnd() const;

			/**
			 * @fn GetLine
			 * @brief La ligne où en est la lecture.
			 * @return Le numéro de ligne, à partir de 1.
			 * @note C'est la position de lecture, en avance sur les jetons lus d'avance : la position d'un jeton
			 *       se lit dans son champ line.
			 */
			uint32 GetLine() const {
				return mLine;
			}

			/**
			 * @fn GetColumn
			 * @brief La colonne où en est la lecture.
			 * @return Le numéro de colonne, à partir de 1.
			 */
			uint32 GetColumn() const {
				return mColumn;
			}

			/**
			 * @fn GetErrors
			 * @brief Les erreurs lexicales relevées (caractère inattendu, littéral mal formé, etc.).
			 * @return La liste des erreurs, valide tant que le lexer vit.
			 */
			const NkVector<NkSLCompileError> &GetErrors() const {
				return mErrors;
			}

		private:
			void SkipWhitespaceAndComments();
			NkSLToken ReadToken();
			NkSLToken ReadNumber();
			NkSLToken ReadIdentOrKeyword();
			NkSLToken ReadAnnotation();	  // commence par @
			NkSLToken ReadPreprocessor(); // commence par #
			NkSLToken ReadStringLiteral();
			NkSLToken ReadOperator();

			char Current() const;
			char LookAhead(uint32 offset = 1) const;
			char Advance();
			bool Match(char expected);
			bool MatchStr(const char *str);

			void Error(const NkString &msg);
			// Erreur rattachée à une position DONNÉE (début du token fautif) plutôt
			// qu'à la position courante du curseur : cf. NkSLLexer.cpp, ReadNumber.
			void ErrorAt(uint32 line, uint32 column, const NkString &msg);

			static NkSLTokenKind KeywordOrIdent(const NkString &s);
			static bool IsAlpha(char c);
			static bool IsDigit(char c);
			static bool IsAlNum(char c);
			static bool IsHexDigit(char c);
			static bool IsBinDigit(char c); // littéraux 0b / 0B

			NkString mSource;
			NkString mFilename;
			uint32 mPos = 0;
			uint32 mLine = 1;
			uint32 mColumn = 1;
			NkVector<NkSLToken> mLookahead; // buffer de lookahead
			NkVector<NkSLCompileError> mErrors;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLLEXER_H__
