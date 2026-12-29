// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkSLLexer.cpp
// =============================================================================
#include "NKSL/Frontend/NkSLLexer.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include <cstring>
#include <cctype>

namespace nkentseu {

	// =============================================================================
	// Table des mots-clés
	// =============================================================================
	struct KwEntry {
			const char *text;
			NkSLTokenKind kind;
	};

	static const KwEntry kKeywords[] = {
		// Types scalaires
		{"void", NkSLTokenKind::NK_SLTokenKind_Kw_Void},
		{"bool", NkSLTokenKind::NK_SLTokenKind_Kw_Bool},
		{"int", NkSLTokenKind::NK_SLTokenKind_Kw_Int},
		{"uint", NkSLTokenKind::NK_SLTokenKind_Kw_Uint},
		{"float", NkSLTokenKind::NK_SLTokenKind_Kw_Float},
		{"double", NkSLTokenKind::NK_SLTokenKind_Kw_Double},
		{"half", NkSLTokenKind::NK_SLTokenKind_Kw_Half}, // FP16 natif (additif)
		// Vecteurs bool
		{"bvec2", NkSLTokenKind::NK_SLTokenKind_Kw_Bvec2},
		{"bvec3", NkSLTokenKind::NK_SLTokenKind_Kw_Bvec3},
		{"bvec4", NkSLTokenKind::NK_SLTokenKind_Kw_Bvec4},
		// Vecteurs int
		{"ivec2", NkSLTokenKind::NK_SLTokenKind_Kw_Ivec2},
		{"ivec3", NkSLTokenKind::NK_SLTokenKind_Kw_Ivec3},
		{"ivec4", NkSLTokenKind::NK_SLTokenKind_Kw_Ivec4},
		// Vecteurs uint
		{"uvec2", NkSLTokenKind::NK_SLTokenKind_Kw_Uvec2},
		{"uvec3", NkSLTokenKind::NK_SLTokenKind_Kw_Uvec3},
		{"uvec4", NkSLTokenKind::NK_SLTokenKind_Kw_Uvec4},
		// Vecteurs float
		{"vec2", NkSLTokenKind::NK_SLTokenKind_Kw_Vec2},
		{"vec3", NkSLTokenKind::NK_SLTokenKind_Kw_Vec3},
		{"vec4", NkSLTokenKind::NK_SLTokenKind_Kw_Vec4},
		// Vecteurs double
		{"dvec2", NkSLTokenKind::NK_SLTokenKind_Kw_Dvec2},
		{"dvec3", NkSLTokenKind::NK_SLTokenKind_Kw_Dvec3},
		{"dvec4", NkSLTokenKind::NK_SLTokenKind_Kw_Dvec4},
		// Matrices
		{"mat2", NkSLTokenKind::NK_SLTokenKind_Kw_Mat2},
		{"mat3", NkSLTokenKind::NK_SLTokenKind_Kw_Mat3},
		{"mat4", NkSLTokenKind::NK_SLTokenKind_Kw_Mat4},
		{"mat2x2", NkSLTokenKind::NK_SLTokenKind_Kw_Mat2x2},
		{"mat2x3", NkSLTokenKind::NK_SLTokenKind_Kw_Mat2x3},
		{"mat2x4", NkSLTokenKind::NK_SLTokenKind_Kw_Mat2x4},
		{"mat3x2", NkSLTokenKind::NK_SLTokenKind_Kw_Mat3x2},
		{"mat3x3", NkSLTokenKind::NK_SLTokenKind_Kw_Mat3x3},
		{"mat3x4", NkSLTokenKind::NK_SLTokenKind_Kw_Mat3x4},
		{"mat4x2", NkSLTokenKind::NK_SLTokenKind_Kw_Mat4x2},
		{"mat4x3", NkSLTokenKind::NK_SLTokenKind_Kw_Mat4x3},
		{"mat4x4", NkSLTokenKind::NK_SLTokenKind_Kw_Mat4x4},
		{"dmat2", NkSLTokenKind::NK_SLTokenKind_Kw_Dmat2},
		{"dmat3", NkSLTokenKind::NK_SLTokenKind_Kw_Dmat3},
		{"dmat4", NkSLTokenKind::NK_SLTokenKind_Kw_Dmat4},
		// Samplers
		{"sampler2D", NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2D},
		{"sampler2DShadow", NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2D_Shadow},
		{"sampler2DArray", NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2D_Array},
		{"sampler2DArrayShadow", NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2D_Array_Shadow},
		{"samplerCube", NkSLTokenKind::NK_SLTokenKind_Kw_Samplercube},
		{"samplerCubeShadow", NkSLTokenKind::NK_SLTokenKind_Kw_Samplercube_Shadow},
		{"sampler3D", NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_3D},
		{"isampler2D", NkSLTokenKind::NK_SLTokenKind_Kw_Isampler_2D},
		{"usampler2D", NkSLTokenKind::NK_SLTokenKind_Kw_Usampler_2D},
		// Images
		{"image2D", NkSLTokenKind::NK_SLTokenKind_Kw_Image_2D},
		{"iimage2D", NkSLTokenKind::NK_SLTokenKind_Kw_Iimage_2D},
		{"uimage2D", NkSLTokenKind::NK_SLTokenKind_Kw_Uimage_2D},
		// --- Samplers/images additionnels (toutes dimensionalites) ---
		{"sampler1D", NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_1D},
		{"sampler1DArray", NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_1D_Array},
		{"samplerCubeArray", NkSLTokenKind::NK_SLTokenKind_Kw_Samplercube_Array},
		{"samplerCubeArrayShadow", NkSLTokenKind::NK_SLTokenKind_Kw_Samplercube_Array_Shadow},
		{"sampler2DMS", NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2_Dms},
		{"isampler1D", NkSLTokenKind::NK_SLTokenKind_Kw_Isampler_1D},
		{"usampler1D", NkSLTokenKind::NK_SLTokenKind_Kw_Usampler_1D},
		{"isampler3D", NkSLTokenKind::NK_SLTokenKind_Kw_Isampler_3D},
		{"usampler3D", NkSLTokenKind::NK_SLTokenKind_Kw_Usampler_3D},
		{"isamplerCube", NkSLTokenKind::NK_SLTokenKind_Kw_Isamplercube},
		{"usamplerCube", NkSLTokenKind::NK_SLTokenKind_Kw_Usamplercube},
		{"isampler2DArray", NkSLTokenKind::NK_SLTokenKind_Kw_Isampler_2D_Array},
		{"usampler2DArray", NkSLTokenKind::NK_SLTokenKind_Kw_Usampler_2D_Array},
		{"isamplerCubeArray", NkSLTokenKind::NK_SLTokenKind_Kw_Isamplercube_Array},
		{"usamplerCubeArray", NkSLTokenKind::NK_SLTokenKind_Kw_Usamplercube_Array},
		{"image1D", NkSLTokenKind::NK_SLTokenKind_Kw_Image_1D},
		{"iimage1D", NkSLTokenKind::NK_SLTokenKind_Kw_Iimage_1D},
		{"uimage1D", NkSLTokenKind::NK_SLTokenKind_Kw_Uimage_1D},
		{"image3D", NkSLTokenKind::NK_SLTokenKind_Kw_Image_3D},
		{"iimage3D", NkSLTokenKind::NK_SLTokenKind_Kw_Iimage_3D},
		{"uimage3D", NkSLTokenKind::NK_SLTokenKind_Kw_Uimage_3D},
		{"imageCube", NkSLTokenKind::NK_SLTokenKind_Kw_Imagecube},
		{"iimageCube", NkSLTokenKind::NK_SLTokenKind_Kw_Iimagecube},
		{"uimageCube", NkSLTokenKind::NK_SLTokenKind_Kw_Uimagecube},
		{"image2DArray", NkSLTokenKind::NK_SLTokenKind_Kw_Image_2D_Array},
		{"iimage2DArray", NkSLTokenKind::NK_SLTokenKind_Kw_Iimage_2D_Array},
		{"uimage2DArray", NkSLTokenKind::NK_SLTokenKind_Kw_Uimage_2D_Array},
		// (13/11/2026, plan RTX etape 2) le lancer de rayons en ligne
		{"accelerationStructure", NkSLTokenKind::NK_SLTokenKind_Kw_Accel_Struct},
		{"rayQuery", NkSLTokenKind::NK_SLTokenKind_Kw_Ray_Query},
		// Qualificateurs de stockage
		{"in", NkSLTokenKind::NK_SLTokenKind_Kw_In},
		{"out", NkSLTokenKind::NK_SLTokenKind_Kw_Out},
		{"inout", NkSLTokenKind::NK_SLTokenKind_Kw_Inout},
		{"uniform", NkSLTokenKind::NK_SLTokenKind_Kw_Uniform},
		{"buffer", NkSLTokenKind::NK_SLTokenKind_Kw_Buffer},
		{"push_constant", NkSLTokenKind::NK_SLTokenKind_Kw_Push_Constant},
		{"shared", NkSLTokenKind::NK_SLTokenKind_Kw_Shared},
		{"workgroup", NkSLTokenKind::NK_SLTokenKind_Kw_Workgroup},
		// Interpolation
		{"smooth", NkSLTokenKind::NK_SLTokenKind_Kw_Smooth},
		{"flat", NkSLTokenKind::NK_SLTokenKind_Kw_Flat},
		{"noperspective", NkSLTokenKind::NK_SLTokenKind_Kw_Noperspective},
		// Précision
		{"lowp", NkSLTokenKind::NK_SLTokenKind_Kw_Lowp},
		{"mediump", NkSLTokenKind::NK_SLTokenKind_Kw_Mediump},
		{"highp", NkSLTokenKind::NK_SLTokenKind_Kw_Highp},
		// Flux
		{"if", NkSLTokenKind::NK_SLTokenKind_Kw_If},
		{"else", NkSLTokenKind::NK_SLTokenKind_Kw_Else},
		{"for", NkSLTokenKind::NK_SLTokenKind_Kw_For},
		{"while", NkSLTokenKind::NK_SLTokenKind_Kw_While},
		{"do", NkSLTokenKind::NK_SLTokenKind_Kw_Do},
		{"break", NkSLTokenKind::NK_SLTokenKind_Kw_Break},
		{"continue", NkSLTokenKind::NK_SLTokenKind_Kw_Continue},
		{"return", NkSLTokenKind::NK_SLTokenKind_Kw_Return},
		{"discard", NkSLTokenKind::NK_SLTokenKind_Kw_Discard},
		{"switch", NkSLTokenKind::NK_SLTokenKind_Kw_Switch},
		{"case", NkSLTokenKind::NK_SLTokenKind_Kw_Case},
		{"default", NkSLTokenKind::NK_SLTokenKind_Kw_Default},
		// Struct / layout
		{"struct", NkSLTokenKind::NK_SLTokenKind_Kw_Struct},
		{"layout", NkSLTokenKind::NK_SLTokenKind_Kw_Layout},
		// Const
		{"const", NkSLTokenKind::NK_SLTokenKind_Kw_Const},
		{"invariant", NkSLTokenKind::NK_SLTokenKind_Kw_Invariant},
		// Builtins
		{"gl_Position", NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Position},
		{"gl_FragCoord", NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Fragcoord},
		{"gl_FragDepth", NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Fragdepth},
		{"gl_VertexID", NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Vertexid},
		{"gl_InstanceID", NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Instanceid},
		{"gl_FrontFacing", NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Frontfacing},
		{"gl_LocalInvocationID", NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Localinvid},
		{"gl_GlobalInvocationID", NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Globalinvid},
		{"gl_WorkGroupID", NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Workinvid},
		// Booléens
		{"true", NkSLTokenKind::NK_SLTokenKind_Lit_Bool},
		{"false", NkSLTokenKind::NK_SLTokenKind_Lit_Bool},
		{nullptr, NkSLTokenKind::NK_SLTokenKind_Unknown},
	};

	// Annotations (commencent par @)
	struct AtEntry {
			const char *text;
			NkSLTokenKind kind;
	};

	static const AtEntry kAnnotations[] = {
		{"binding", NkSLTokenKind::NK_SLTokenKind_At_Binding},
		{"location", NkSLTokenKind::NK_SLTokenKind_At_Location},
		{"push_constant", NkSLTokenKind::NK_SLTokenKind_At_Push_Constant},
		{"stage", NkSLTokenKind::NK_SLTokenKind_At_Stage},
		{"entry", NkSLTokenKind::NK_SLTokenKind_At_Entry},
		{"builtin", NkSLTokenKind::NK_SLTokenKind_At_Builtin},
		{nullptr, NkSLTokenKind::NK_SLTokenKind_Unknown},
	};

	// =============================================================================
	NkSLLexer::NkSLLexer(const NkString &source, const NkString &filename) : mSource(source), mFilename(filename) {
	}

	// =============================================================================
	char NkSLLexer::Current() const {
		if (mPos >= (uint32)mSource.Size())
			return '\0';
		return mSource[mPos];
	}

	char NkSLLexer::LookAhead(uint32 offset) const {
		uint32 p = mPos + offset;
		if (p >= (uint32)mSource.Size())
			return '\0';
		return mSource[p];
	}

	char NkSLLexer::Advance() {
		char c = Current();
		mPos++;
		if (c == '\n') {
			mLine++;
			mColumn = 1;
		} else {
			mColumn++;
		}
		return c;
	}

	bool NkSLLexer::Match(char expected) {
		if (Current() == expected) {
			Advance();
			return true;
		}
		return false;
	}

	bool NkSLLexer::IsAtEnd() const {
		return mPos >= (uint32)mSource.Size();
	}

	// =============================================================================
	void NkSLLexer::SkipWhitespaceAndComments() {
		for (;;) {
			while (!IsAtEnd() && (Current() == ' ' || Current() == '\t' || Current() == '\r' || Current() == '\n'))
				Advance();
			// Commentaire ligne
			if (Current() == '/' && LookAhead() == '/') {
				while (!IsAtEnd() && Current() != '\n')
					Advance();
				continue;
			}
			// Commentaire bloc
			if (Current() == '/' && LookAhead() == '*') {
				Advance();
				Advance();
				while (!IsAtEnd()) {
					if (Current() == '*' && LookAhead() == '/') {
						Advance();
						Advance();
						break;
					}
					Advance();
				}
				continue;
			}
			break;
		}
	}

	// =============================================================================
	bool NkSLLexer::IsAlpha(char c) {
		return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
	}

	bool NkSLLexer::IsDigit(char c) {
		return c >= '0' && c <= '9';
	}

	bool NkSLLexer::IsAlNum(char c) {
		return IsAlpha(c) || IsDigit(c);
	}

	bool NkSLLexer::IsHexDigit(char c) {
		return IsDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
	}

	bool NkSLLexer::IsBinDigit(char c) {
		return c == '0' || c == '1';
	}

	void NkSLLexer::Error(const NkString &msg) {
		mErrors.PushBack({mLine, mColumn, mFilename, msg, true});
	}

	// Erreur POSITIONNÉE au DÉBUT du token fautif, et non là où le lexer se trouve
	// quand il s'en aperçoit : sur « 0x » suivi d'une parenthèse, mLine/mColumn
	// désignent déjà la parenthèse, ce qui envoie le lecteur au mauvais endroit.
	// C'est tout l'objet de l'exercice : dire QUOI et OÙ.
	void NkSLLexer::ErrorAt(uint32 line, uint32 column, const NkString &msg) {
		mErrors.PushBack({line, column, mFilename, msg, true});
	}

	// =============================================================================
	NkSLTokenKind NkSLLexer::KeywordOrIdent(const NkString &s) {
		for (int i = 0; kKeywords[i].text; i++) {
			if (s == kKeywords[i].text)
				return kKeywords[i].kind;
		}
		return NkSLTokenKind::NK_SLTokenKind_Ident;
	}

	// =============================================================================
	NkSLToken NkSLLexer::ReadIdentOrKeyword() {
		NkSLToken tok;
		tok.line = mLine;
		tok.column = mColumn;
		NkString buf;
		while (!IsAtEnd() && IsAlNum(Current()))
			buf += Advance();
		tok.kind = KeywordOrIdent(buf);
		tok.text = buf;
		if (tok.kind == NkSLTokenKind::NK_SLTokenKind_Lit_Bool)
			tok.boolVal = (buf == "true");
		return tok;
	}

	// =============================================================================
	// Littéraux numériques : décimaux, flottants, HEXADÉCIMAUX (0x/0X) et BINAIRES
	// (0b/0B), signés comme non signés.
	//
	// POURQUOI L'HEXADÉCIMAL COMPTE ICI : tout noyau qui décode un format
	// quantifié par blocs (Q4_K, Q6_K…) n'est qu'une suite de masques et de
	// décalages. Écrits en décimal — 255u, 1023u, 2139095040u — ils sont
	// illisibles et invérifiables à l'œil ; `0xFFu`, `0x3FFu`, `0x7F800000u` se
	// relisent contre la spec. Le binaire rend en plus les masques de bits
	// contigus évidents (`0b1111u`).
	//
	// CE QUI EST DIAGNOSTIQUÉ (et pourquoi) : un littéral mal formé ne doit
	// JAMAIS se transformer silencieusement en deux tokens (« 0x » puis un
	// identifiant), sinon l'erreur ressort bien plus loin sous une forme qui ne
	// désigne pas la cause — au bout de la chaîne, un simple « échec de
	// pipeline ». Chaque défaut est donc signalé ICI, avec sa ligne et sa
	// colonne de DÉBUT.
	// =============================================================================
	NkSLToken NkSLLexer::ReadNumber() {
		NkSLToken tok;
		tok.line = mLine;
		tok.column = mColumn;
		const uint32 startLine = mLine;
		const uint32 startCol = mColumn;

		NkString buf;	 // texte brut, pour tok.text (diagnostics lisibles)
		NkString digits; // chiffres SEULS, sans préfixe ni suffixe -> strtoull
		bool isFloat = false, isDouble = false, isUint = false;
		int base = 10;
		uint32 digitCount = 0;

		if (Current() == '0' && (LookAhead() == 'x' || LookAhead() == 'X')) {
			base = 16;
			buf += Advance(); // '0'
			buf += Advance(); // 'x'
			while (!IsAtEnd() && IsHexDigit(Current())) {
				const char c = Advance();
				buf += c;
				digits += c;
				++digitCount;
			}
			if (digitCount == 0)
				ErrorAt(startLine, startCol,
						NkString("littéral hexadécimal sans chiffre après '") + buf + "' (attendu 0-9, a-f, A-F)");
			// 16 chiffres = 64 bits : au-delà, strtoull saturerait en silence et le
			// masque généré ne serait pas celui qui est écrit.
			else if (digitCount > 16)
				ErrorAt(startLine, startCol, NkString("littéral hexadécimal trop grand pour 64 bits : '") + buf + "'");
		} else if (Current() == '0' && (LookAhead() == 'b' || LookAhead() == 'B')) {
			// 0b n'existe pas en GLSL : aucun shader existant ne peut régresser,
			// l'ajout est strictement additif.
			base = 2;
			buf += Advance(); // '0'
			buf += Advance(); // 'b'
			while (!IsAtEnd() && IsBinDigit(Current())) {
				const char c = Advance();
				buf += c;
				digits += c;
				++digitCount;
			}
			if (digitCount == 0)
				ErrorAt(startLine, startCol,
						NkString("littéral binaire sans chiffre après '") + buf + "' (attendu 0 ou 1)");
			else if (digitCount > 64)
				ErrorAt(startLine, startCol, NkString("littéral binaire trop grand pour 64 bits : '") + buf + "'");
			// `0b12` : le '2' n'est pas un chiffre binaire. Le signaler ici évite
			// qu'il devienne un littéral décimal collé au précédent.
			else if (IsDigit(Current()))
				ErrorAt(startLine, startCol,
						NkString("chiffre '") + NkString(1, Current()) +
							"' invalide dans un littéral binaire (attendu 0 ou 1)");
		} else {
			while (!IsAtEnd() && IsDigit(Current())) {
				const char c = Advance();
				buf += c;
				digits += c;
			}
			// Partie fractionnaire : un '.' après les chiffres EST toujours le point
			// décimal (un littéral numérique n'a pas de membre), donc on accepte aussi
			// le point final sans chiffre `1.` (= 1.0, GLSL valide) en plus de `1.0`.
			if (Current() == '.') {
				isFloat = true;
				buf += Advance();
				while (!IsAtEnd() && IsDigit(Current()))
					buf += Advance();
			}
			if (Current() == 'e' || Current() == 'E') {
				isFloat = true;
				buf += Advance();
				if (Current() == '+' || Current() == '-')
					buf += Advance();
				uint32 expDigits = 0;
				while (!IsAtEnd() && IsDigit(Current())) {
					buf += Advance();
					++expDigits;
				}
				if (expDigits == 0)
					ErrorAt(startLine, startCol, NkString("exposant vide dans le littéral flottant '") + buf + "'");
			}
		}

		// --- Suffixe -----------------------------------------------------------
		// `lf`/`LF` (double, GLSL) est testé AVANT le 'f' seul, sinon `1.0lf` se
		// lirait comme `1.0l` + `f` et le 'l' resterait un identifiant orphelin.
		if ((Current() == 'l' || Current() == 'L') && (LookAhead() == 'f' || LookAhead() == 'F')) {
			isDouble = true;
			buf += Advance();
			buf += Advance();
		} else if (base == 10 && (Current() == 'f' || Current() == 'F')) {
			// En base 16, 'f' EST un chiffre : il a déjà été consommé plus haut.
			isFloat = true;
			buf += Advance();
		} else if (base == 10 && (Current() == 'd' || Current() == 'D')) {
			isDouble = true;
			buf += Advance();
		} else if (Current() == 'u' || Current() == 'U') {
			isUint = true;
			buf += Advance();
		}

		// Un caractère alphanumérique COLLÉ au littéral (`12abc`, `0xFFz`) est
		// toujours une faute de frappe. Sans ce contrôle il devient un identifiant
		// séparé et l'erreur ressort ailleurs, sur une ligne qui n'a rien à voir.
		if (!IsAtEnd() && IsAlNum(Current()))
			ErrorAt(startLine, startCol,
					NkString("caractère '") + NkString(1, Current()) + "' collé au littéral numérique '" + buf +
						"' (suffixe attendu : u, f, lf)");

		tok.text = buf;
		if (isDouble) {
			tok.kind = NkSLTokenKind::NK_SLTokenKind_Lit_Double;
			tok.floatVal = atof(buf.CStr());
		} else if (isFloat) {
			tok.kind = NkSLTokenKind::NK_SLTokenKind_Lit_Float;
			tok.floatVal = atof(buf.CStr());
		} else {
			const uint64 v = digits.Empty() ? 0ull : (uint64)strtoull(digits.CStr(), nullptr, base);
			// Un masque hexadécimal/binaire SANS suffixe qui dépasse la plage d'un
			// int 32 bits (`0xFFFFFFFF`) est un motif de BITS, pas un entier signé :
			// le générateur écrit les littéraux en DÉCIMAL, et « 4294967295 » ne
			// tient pas dans un int GLSL. On le classe donc uint — le suffixe reste
			// libre pour qui veut être explicite. En base 10, on ne touche à rien.
			const bool bitPatternTooBig = (base != 10) && !isUint && v > 0x7FFFFFFFull;
			if (isUint || bitPatternTooBig) {
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Lit_Uint;
				tok.uintVal = v;
			} else {
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Lit_Int;
				tok.intVal = (int64)v;
			}
		}
		return tok;
	}

	// =============================================================================
	NkSLToken NkSLLexer::ReadAnnotation() {
		// Consomme '@'
		Advance();
		NkSLToken tok;
		tok.line = mLine;
		tok.column = mColumn;
		NkString buf;
		while (!IsAtEnd() && IsAlNum(Current()))
			buf += Advance();
		tok.text = "@" + buf;
		tok.kind = NkSLTokenKind::NK_SLTokenKind_At;
		for (int i = 0; kAnnotations[i].text; i++) {
			if (buf == kAnnotations[i].text) {
				tok.kind = kAnnotations[i].kind;
				break;
			}
		}
		return tok;
	}

	// =============================================================================
	NkSLToken NkSLLexer::ReadOperator() {
		NkSLToken tok;
		tok.line = mLine;
		tok.column = mColumn;
		char c = Advance();
		tok.text = NkString(1, c);

		auto twoChar = [&](char next, NkSLTokenKind two, NkSLTokenKind one) -> NkSLTokenKind {
			if (Match(next)) {
				tok.text += next;
				return two;
			}
			return one;
		};
		auto threeChar = [&](char second, char third, NkSLTokenKind three, char second2, NkSLTokenKind two2,
							 NkSLTokenKind one) -> NkSLTokenKind {
			if (Current() == second && LookAhead() == third) {
				tok.text += Advance();
				tok.text += Advance();
				return three;
			}
			if (Match(second2)) {
				tok.text += second2;
				return two2;
			}
			return one;
		};
		(void)threeChar;

		switch (c) {
			case '+':
				tok.kind = twoChar(
					'+', NkSLTokenKind::NK_SLTokenKind_Op_Inc,
					twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Plus_Assign, NkSLTokenKind::NK_SLTokenKind_Op_Plus));
				break;
			case '-':
				tok.kind = twoChar('-', NkSLTokenKind::NK_SLTokenKind_Op_Dec,
								   twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Minus_Assign,
										   NkSLTokenKind::NK_SLTokenKind_Op_Minus));
				break;
			case '*':
				tok.kind =
					twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Star_Assign, NkSLTokenKind::NK_SLTokenKind_Op_Star);
				break;
			case '/':
				tok.kind =
					twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Slash_Assign, NkSLTokenKind::NK_SLTokenKind_Op_Slash);
				break;
			case '%':
				tok.kind =
					twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Percent, NkSLTokenKind::NK_SLTokenKind_Op_Percent);
				break; // simplified
			case '=':
				tok.kind = twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Eq, NkSLTokenKind::NK_SLTokenKind_Op_Assign);
				break;
			case '!':
				tok.kind = twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Neq, NkSLTokenKind::NK_SLTokenKind_Op_Lnot);
				break;
			case '<':
				if (Match('<')) {
					tok.text += '<';
					tok.kind = twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Left_Shift_Assign,
									   NkSLTokenKind::NK_SLTokenKind_Op_Left_Shift);
				} else
					tok.kind = twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Le, NkSLTokenKind::NK_SLTokenKind_Op_Lt);
				break;
			case '>':
				if (Match('>')) {
					tok.text += '>';
					tok.kind = twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Right_Shift_Assign,
									   NkSLTokenKind::NK_SLTokenKind_Op_Right_Shift);
				} else
					tok.kind = twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Ge, NkSLTokenKind::NK_SLTokenKind_Op_Gt);
				break;
			case '&':
				tok.kind = twoChar(
					'&', NkSLTokenKind::NK_SLTokenKind_Op_Land,
					twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_And_Assign, NkSLTokenKind::NK_SLTokenKind_Op_And));
				break;
			case '|':
				tok.kind = twoChar(
					'|', NkSLTokenKind::NK_SLTokenKind_Op_Lor,
					twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Or_Assign, NkSLTokenKind::NK_SLTokenKind_Op_Or));
				break;
			case '^':
				tok.kind =
					twoChar('=', NkSLTokenKind::NK_SLTokenKind_Op_Xor_Assign, NkSLTokenKind::NK_SLTokenKind_Op_Xor);
				break;
			case '~':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Op_Tilde;
				break;
			case '.':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Op_Dot;
				break;
			case ',':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Op_Comma;
				break;
			case ';':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Op_Semicolon;
				break;
			case ':':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Op_Colon;
				break;
			case '?':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Op_Question;
				break;
			case '(':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Left_Paren;
				break;
			case ')':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Right_Paren;
				break;
			case '[':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Left_Bracket;
				break;
			case ']':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Right_Bracket;
				break;
			case '{':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Left_Brace;
				break;
			case '}':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Right_Brace;
				break;
			case '#':
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Hash;
				break;
			default:
				// Un caractère que le langage ne connaît pas produisait un token
				// NK_SLTokenKind_Unknown muet : le parser échouait ensuite sur « got '' », sans
				// dire quel caractère ni où. On le nomme et on le situe.
				tok.kind = NkSLTokenKind::NK_SLTokenKind_Unknown;
				ErrorAt(tok.line, tok.column, NkString("caractère inattendu '") + NkString(1, c) + "' dans la source");
				break;
		}
		return tok;
	}

	// =============================================================================
	NkSLToken NkSLLexer::ReadToken() {
		SkipWhitespaceAndComments();
		if (IsAtEnd()) {
			NkSLToken tok;
			tok.kind = NkSLTokenKind::NK_SLTokenKind_End_Of_File;
			tok.line = mLine;
			return tok;
		}
		char c = Current();
		if (c == '@')
			return ReadAnnotation();
		if (IsAlpha(c))
			return ReadIdentOrKeyword();
		if (IsDigit(c) || (c == '.' && IsDigit(LookAhead())))
			return ReadNumber();
		if (c == '"' || c == '\'')
			return ReadStringLiteral();
		return ReadOperator();
	}

	NkSLToken NkSLLexer::ReadStringLiteral() {
		NkSLToken tok;
		tok.line = mLine;
		tok.column = mColumn;
		char quote = Advance();
		NkString buf;
		while (!IsAtEnd() && Current() != quote) {
			if (Current() == '\\') {
				Advance();
				buf += Advance();
			} else
				buf += Advance();
		}
		if (!IsAtEnd())
			Advance(); // consume closing quote
		tok.kind = NkSLTokenKind::NK_SLTokenKind_Lit_String;
		tok.text = buf;
		return tok;
	}

	// =============================================================================
	NkSLToken NkSLLexer::Peek() {
		if (mLookahead.Empty()) {
			mLookahead.PushBack(ReadToken());
		}
		return mLookahead[0];
	}

	NkSLToken NkSLLexer::PeekAt(uint32 offset) {
		while ((uint32)mLookahead.Size() <= offset)
			mLookahead.PushBack(ReadToken());
		return mLookahead[offset];
	}

	NkSLToken NkSLLexer::Next() {
		if (!mLookahead.Empty()) {
			NkSLToken tok = mLookahead[0];
			mLookahead.Erase(mLookahead.Begin());
			return tok;
		}
		return ReadToken();
	}

} // namespace nkentseu
