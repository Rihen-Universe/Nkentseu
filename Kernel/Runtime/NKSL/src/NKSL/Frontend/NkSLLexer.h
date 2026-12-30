/**
 * @file NkSLLexer.h
 * @brief Analyse lexicale du langage NkSL.
 * @ingroup NKSL
 *
 *          NkSL a une syntaxe proche du GLSL, avec des annotations @ pour les liaisons (bindings).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSLLEXER_H__
#define __NKENTSEU_NKSL_NKSLLEXER_H__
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
		/// @brief Littéraux
		NK_SLTokenKind_Lit_Int,
		NK_SLTokenKind_Lit_Uint, ///< Littéral entier non signé.
		NK_SLTokenKind_Lit_Float, ///< Littéral flottant.
		NK_SLTokenKind_Lit_Double, ///< Littéral flottant double précision.
		NK_SLTokenKind_Lit_Bool, ///< Littéral booléen.
		NK_SLTokenKind_Lit_String, ///< Littéral chaîne.
		/// @brief Identifiants
		NK_SLTokenKind_Ident,
		/// @brief Mots-clés de types
		NK_SLTokenKind_Kw_Void,
		NK_SLTokenKind_Kw_Bool, ///< Mot-clé `bool`.
		NK_SLTokenKind_Kw_Int, ///< Mot-clé `int`.
		NK_SLTokenKind_Kw_Uint, ///< Mot-clé `uint`.
		NK_SLTokenKind_Kw_Float, ///< Mot-clé `float`.
		NK_SLTokenKind_Kw_Double, ///< Mot-clé `double`.
		NK_SLTokenKind_Kw_Half, ///< FP16 natif (additif) : float16_t (GLSL/VK) / half (HLSL/MSL)
		NK_SLTokenKind_Kw_Bvec2, ///< Mot-clé `bvec2`.
		NK_SLTokenKind_Kw_Bvec3, ///< Mot-clé `bvec3`.
		NK_SLTokenKind_Kw_Bvec4, ///< Mot-clé `bvec4`.
		NK_SLTokenKind_Kw_Ivec2, ///< Mot-clé `ivec2`.
		NK_SLTokenKind_Kw_Ivec3, ///< Mot-clé `ivec3`.
		NK_SLTokenKind_Kw_Ivec4, ///< Mot-clé `ivec4`.
		NK_SLTokenKind_Kw_Uvec2, ///< Mot-clé `uvec2`.
		NK_SLTokenKind_Kw_Uvec3, ///< Mot-clé `uvec3`.
		NK_SLTokenKind_Kw_Uvec4, ///< Mot-clé `uvec4`.
		NK_SLTokenKind_Kw_Vec2, ///< Mot-clé `vec2`.
		NK_SLTokenKind_Kw_Vec3, ///< Mot-clé `vec3`.
		NK_SLTokenKind_Kw_Vec4, ///< Mot-clé `vec4`.
		NK_SLTokenKind_Kw_Dvec2, ///< Mot-clé `dvec2`.
		NK_SLTokenKind_Kw_Dvec3, ///< Mot-clé `dvec3`.
		NK_SLTokenKind_Kw_Dvec4, ///< Mot-clé `dvec4`.
		NK_SLTokenKind_Kw_Mat2, ///< Mot-clé `mat2`.
		NK_SLTokenKind_Kw_Mat3, ///< Mot-clé `mat3`.
		NK_SLTokenKind_Kw_Mat4, ///< Mot-clé `mat4`.
		NK_SLTokenKind_Kw_Mat2x2, ///< Mot-clé `mat2x2`.
		NK_SLTokenKind_Kw_Mat2x3, ///< Mot-clé `mat2x3`.
		NK_SLTokenKind_Kw_Mat2x4, ///< Mot-clé `mat2x4`.
		NK_SLTokenKind_Kw_Mat3x2, ///< Mot-clé `mat3x2`.
		NK_SLTokenKind_Kw_Mat3x3, ///< Mot-clé `mat3x3`.
		NK_SLTokenKind_Kw_Mat3x4, ///< Mot-clé `mat3x4`.
		NK_SLTokenKind_Kw_Mat4x2, ///< Mot-clé `mat4x2`.
		NK_SLTokenKind_Kw_Mat4x3, ///< Mot-clé `mat4x3`.
		NK_SLTokenKind_Kw_Mat4x4, ///< Mot-clé `mat4x4`.
		NK_SLTokenKind_Kw_Dmat2, ///< Mot-clé `dmat2`.
		NK_SLTokenKind_Kw_Dmat3, ///< Mot-clé `dmat3`.
		NK_SLTokenKind_Kw_Dmat4, ///< Mot-clé `dmat4`.
		/// @brief Samplers
		NK_SLTokenKind_Kw_Sampler_2D,
		NK_SLTokenKind_Kw_Sampler_2D_Shadow, ///< Mot-clé `sampler2DShadow`.
		NK_SLTokenKind_Kw_Sampler_2D_Array, ///< Mot-clé `sampler2DArray`.
		NK_SLTokenKind_Kw_Sampler_2D_Array_Shadow, ///< Mot-clé `sampler2DArrayShadow`.
		NK_SLTokenKind_Kw_Samplercube, ///< Mot-clé `samplerCube`.
		NK_SLTokenKind_Kw_Samplercube_Shadow, ///< Mot-clé `samplerCubeShadow`.
		NK_SLTokenKind_Kw_Sampler_3D, ///< Mot-clé `sampler3D`.
		NK_SLTokenKind_Kw_Isampler_2D, ///< Mot-clé `isampler2D`.
		NK_SLTokenKind_Kw_Usampler_2D, ///< Mot-clé `usampler2D`.
		/// @brief Images
		NK_SLTokenKind_Kw_Image_2D,
		NK_SLTokenKind_Kw_Iimage_2D, ///< Mot-clé `iimage2D`.
		NK_SLTokenKind_Kw_Uimage_2D, ///< Mot-clé `uimage2D`.
		/// @brief Samplers/images additionnels (toutes dimensionalites)
		NK_SLTokenKind_Kw_Sampler_1D,
		NK_SLTokenKind_Kw_Sampler_1D_Array, ///< Mot-clé `sampler1DArray`.
		NK_SLTokenKind_Kw_Samplercube_Array, ///< Mot-clé `samplerCubeArray`.
		NK_SLTokenKind_Kw_Samplercube_Array_Shadow, ///< Mot-clé `samplerCubeArrayShadow`.
		NK_SLTokenKind_Kw_Sampler_2_Dms, ///< Mot-clé `sampler2DMS`.
		NK_SLTokenKind_Kw_Isampler_1D, ///< Mot-clé `isampler1D`.
		NK_SLTokenKind_Kw_Usampler_1D, ///< Mot-clé `usampler1D`.
		NK_SLTokenKind_Kw_Isampler_3D, ///< Mot-clé `isampler3D`.
		NK_SLTokenKind_Kw_Usampler_3D, ///< Mot-clé `usampler3D`.
		NK_SLTokenKind_Kw_Isamplercube, ///< Mot-clé `isamplerCube`.
		NK_SLTokenKind_Kw_Usamplercube, ///< Mot-clé `usamplerCube`.
		NK_SLTokenKind_Kw_Isampler_2D_Array, ///< Mot-clé `isampler2DArray`.
		NK_SLTokenKind_Kw_Usampler_2D_Array, ///< Mot-clé `usampler2DArray`.
		NK_SLTokenKind_Kw_Isamplercube_Array, ///< Mot-clé `isamplerCubeArray`.
		NK_SLTokenKind_Kw_Usamplercube_Array, ///< Mot-clé `usamplerCubeArray`.
		NK_SLTokenKind_Kw_Image_1D, ///< Mot-clé `image1D`.
		NK_SLTokenKind_Kw_Iimage_1D, ///< Mot-clé `iimage1D`.
		NK_SLTokenKind_Kw_Uimage_1D, ///< Mot-clé `uimage1D`.
		NK_SLTokenKind_Kw_Image_3D, ///< Mot-clé `image3D`.
		NK_SLTokenKind_Kw_Iimage_3D, ///< Mot-clé `iimage3D`.
		NK_SLTokenKind_Kw_Uimage_3D, ///< Mot-clé `uimage3D`.
		NK_SLTokenKind_Kw_Imagecube, ///< Mot-clé `imageCube`.
		NK_SLTokenKind_Kw_Iimagecube, ///< Mot-clé `iimageCube`.
		NK_SLTokenKind_Kw_Uimagecube, ///< Mot-clé `uimageCube`.
		NK_SLTokenKind_Kw_Image_2D_Array, ///< Mot-clé `image2DArray`.
		NK_SLTokenKind_Kw_Iimage_2D_Array, ///< Mot-clé `iimage2DArray`.
		NK_SLTokenKind_Kw_Uimage_2D_Array, ///< Mot-clé `uimage2DArray`.
		/// @brief (13/11/2026, plan RTX etape 2) le lancer de rayons en ligne
		NK_SLTokenKind_Kw_Accel_Struct,
		NK_SLTokenKind_Kw_Ray_Query, ///< Mot-clé `rayQuery`.
		/// @brief Qualificateurs de stockage
		NK_SLTokenKind_Kw_In,
		NK_SLTokenKind_Kw_Out, ///< Mot-clé `out`.
		NK_SLTokenKind_Kw_Inout, ///< Mot-clé `inout`.
		NK_SLTokenKind_Kw_Uniform, ///< Mot-clé `uniform`.
		NK_SLTokenKind_Kw_Buffer, ///< Mot-clé `buffer`.
		NK_SLTokenKind_Kw_Push_Constant, ///< Mot-clé `push_constant`.
		NK_SLTokenKind_Kw_Shared, ///< Mot-clé `shared`.
		NK_SLTokenKind_Kw_Workgroup, ///< Mot-clé `workgroup`.
		/// @brief Interpolation
		NK_SLTokenKind_Kw_Smooth,
		NK_SLTokenKind_Kw_Flat, ///< Mot-clé `flat`.
		NK_SLTokenKind_Kw_Noperspective, ///< Mot-clé `noperspective`.
		/// @brief Précision
		NK_SLTokenKind_Kw_Lowp,
		NK_SLTokenKind_Kw_Mediump, ///< Mot-clé `mediump`.
		NK_SLTokenKind_Kw_Highp, ///< Mot-clé `highp`.
		/// @brief Contrôle de flux
		NK_SLTokenKind_Kw_If,
		NK_SLTokenKind_Kw_Else, ///< Mot-clé `else`.
		NK_SLTokenKind_Kw_For, ///< Mot-clé `for`.
		NK_SLTokenKind_Kw_While, ///< Mot-clé `while`.
		NK_SLTokenKind_Kw_Do, ///< Mot-clé `do`.
		NK_SLTokenKind_Kw_Break, ///< Mot-clé `break`.
		NK_SLTokenKind_Kw_Continue, ///< Mot-clé `continue`.
		NK_SLTokenKind_Kw_Return, ///< Mot-clé `return`.
		NK_SLTokenKind_Kw_Discard, ///< Mot-clé `discard`.
		NK_SLTokenKind_Kw_Switch, ///< Mot-clé `switch`.
		NK_SLTokenKind_Kw_Case, ///< Mot-clé `case`.
		NK_SLTokenKind_Kw_Default, ///< Mot-clé `default`.
		/// @brief Struct / block
		NK_SLTokenKind_Kw_Struct,
		NK_SLTokenKind_Kw_Layout, ///< Mot-clé `layout`.
		/// @brief Qualificateurs compute
		NK_SLTokenKind_Kw_Local_Size_X,
		NK_SLTokenKind_Kw_Local_Size_Y, ///< Taille locale du groupe de calcul en y (local_size_y).
		NK_SLTokenKind_Kw_Local_Size_Z, ///< Taille locale du groupe de calcul en z (local_size_z).
		/// @brief Const
		NK_SLTokenKind_Kw_Const,
		NK_SLTokenKind_Kw_Invariant, ///< Mot-clé `invariant`.
		// Annotations NkSL (extensions au-delà de GLSL standard)
		NK_SLTokenKind_At_Binding,		 ///< @binding(set=0, binding=1)
		NK_SLTokenKind_At_Location,		 ///< @location(0)
		NK_SLTokenKind_At_Push_Constant, ///< @push_constant
		NK_SLTokenKind_At_Stage,		 ///< @stage(vertex)
		NK_SLTokenKind_At_Entry,		 ///< @entry
		NK_SLTokenKind_At_Builtin,		 ///< @builtin(position)
		/// @brief Builtins
		NK_SLTokenKind_Kw_Builtin_Position,
		NK_SLTokenKind_Kw_Builtin_Fragcoord, ///< Variable intégrée `gl_FragCoord`.
		NK_SLTokenKind_Kw_Builtin_Fragdepth, ///< Variable intégrée `gl_FragDepth`.
		NK_SLTokenKind_Kw_Builtin_Vertexid, ///< Variable intégrée `gl_VertexID`.
		NK_SLTokenKind_Kw_Builtin_Instanceid, ///< Variable intégrée `gl_InstanceID`.
		NK_SLTokenKind_Kw_Builtin_Frontfacing, ///< Variable intégrée `gl_FrontFacing`.
		NK_SLTokenKind_Kw_Builtin_Localinvid, ///< Variable intégrée `gl_LocalInvocationID`.
		NK_SLTokenKind_Kw_Builtin_Globalinvid, ///< Variable intégrée `gl_GlobalInvocationID`.
		NK_SLTokenKind_Kw_Builtin_Workinvid, ///< Variable intégrée `gl_WorkGroupID`.
		/// @brief Opérateurs
		NK_SLTokenKind_Op_Plus,
		NK_SLTokenKind_Op_Minus, ///< Opérateur `-`.
		NK_SLTokenKind_Op_Star, ///< Opérateur `*`.
		NK_SLTokenKind_Op_Slash, ///< Opérateur `/`.
		NK_SLTokenKind_Op_Percent, ///< Opérateur `%`.
		NK_SLTokenKind_Op_And, ///< Opérateur `&`.
		NK_SLTokenKind_Op_Or, ///< Opérateur `|`.
		NK_SLTokenKind_Op_Xor, ///< Opérateur `^`.
		NK_SLTokenKind_Op_Not, ///< Négation ; le lexeur ne le produit pas (`!` rend Op_Lnot).
		NK_SLTokenKind_Op_Tilde, ///< Opérateur `~`.
		NK_SLTokenKind_Op_Left_Shift, ///< Opérateur `<<`.
		NK_SLTokenKind_Op_Right_Shift, ///< Opérateur `>>`.
		NK_SLTokenKind_Op_Eq, ///< Opérateur `==`.
		NK_SLTokenKind_Op_Neq, ///< Opérateur `!=`.
		NK_SLTokenKind_Op_Lt, ///< Opérateur `<`.
		NK_SLTokenKind_Op_Gt, ///< Opérateur `>`.
		NK_SLTokenKind_Op_Le, ///< Opérateur `<=`.
		NK_SLTokenKind_Op_Ge, ///< Opérateur `>=`.
		NK_SLTokenKind_Op_Land, ///< Opérateur `&&`.
		NK_SLTokenKind_Op_Lor, ///< Opérateur `||`.
		NK_SLTokenKind_Op_Lnot, ///< Opérateur `!` (non logique).
		NK_SLTokenKind_Op_Assign, ///< Opérateur `=`.
		NK_SLTokenKind_Op_Plus_Assign, ///< Opérateur `+=`.
		NK_SLTokenKind_Op_Minus_Assign, ///< Opérateur `-=`.
		NK_SLTokenKind_Op_Star_Assign, ///< Opérateur `*=`.
		NK_SLTokenKind_Op_Slash_Assign, ///< Opérateur `/=`.
		NK_SLTokenKind_Op_And_Assign, ///< Opérateur `&=`.
		NK_SLTokenKind_Op_Or_Assign, ///< Opérateur `|=`.
		NK_SLTokenKind_Op_Xor_Assign, ///< Opérateur `^=`.
		NK_SLTokenKind_Op_Left_Shift_Assign, ///< Opérateur `<<=`.
		NK_SLTokenKind_Op_Right_Shift_Assign, ///< Opérateur `>>=`.
		NK_SLTokenKind_Op_Inc, ///< Opérateur `++`.
		NK_SLTokenKind_Op_Dec, ///< Opérateur `--`.
		NK_SLTokenKind_Op_Dot, ///< Opérateur `.`.
		NK_SLTokenKind_Op_Comma, ///< Opérateur `,`.
		NK_SLTokenKind_Op_Semicolon, ///< Opérateur `;`.
		NK_SLTokenKind_Op_Colon, ///< Opérateur `:`.
		NK_SLTokenKind_Op_Question, ///< Opérateur `?`.
		/// @brief Délimiteurs
		NK_SLTokenKind_Left_Paren,
		NK_SLTokenKind_Right_Paren, ///< Délimiteur `)`.
		NK_SLTokenKind_Left_Bracket, ///< Délimiteur `[`.
		NK_SLTokenKind_Right_Bracket, ///< Délimiteur `]`.
		NK_SLTokenKind_Left_Brace, ///< Délimiteur `{`.
		NK_SLTokenKind_Right_Brace, ///< Délimiteur `}`.
		NK_SLTokenKind_At,	 ///< @
		NK_SLTokenKind_Hash, ///< #
		/// @brief Spéciaux
		NK_SLTokenKind_End_Of_File,
		NK_SLTokenKind_Unknown, ///< Jeton non reconnu.
	};

	/**
	 * @struct NkSLToken
	 * @brief Un jeton lu dans le texte : sa nature, son texte brut, sa position et, pour un littéral, sa valeur.
	 * @ingroup NKSL
	 */
	struct NkSLToken {
			NkSLTokenKind kind = NkSLTokenKind::NK_SLTokenKind_Unknown; ///< Nature du jeton.
			NkString text; ///< texte brut du token
			uint32 line = 0; ///< Ligne du jeton dans le texte source.
			uint32 column = 0; ///< Colonne du jeton dans le texte source.

			/**
			 * @brief La valeur d'un littéral : intVal (entier signé), uintVal (suffixe u), floatVal (réel, simple
			 *        ou double), boolVal (true ou false) ; sans objet pour les autres jetons.
			 */
			union {
					int64 intVal = 0; ///< Valeur d'un littéral entier.
					uint64 uintVal; ///< Valeur d'un littéral entier non signé.
					double floatVal; ///< Valeur d'un littéral flottant.
					bool boolVal; ///< Valeur d'un littéral booléen.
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
