// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkSLParser.cpp
// =============================================================================
#include "NKSL/Frontend/NkSLParser.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include <cstring>

namespace nkentseu {

	// Incremente/decremente un compteur de profondeur de recursion. Le decrement
	// est garanti sur tous les chemins de sortie (anti stack-overflow). NkSL ne
	// leve pas d'exception au parsing, donc inc/dec manuel suffirait, mais le RAII
	// reste correct pour les fonctions a sorties multiples (ParseStatement).
	namespace {
		struct NkSLDepthGuard {
				uint32 &d;

				explicit NkSLDepthGuard(uint32 &depth) noexcept : d(depth) {
					++d;
				}

				~NkSLDepthGuard() {
					--d;
				}
		};
	} // namespace

	// =============================================================================
	NkSLParser::NkSLParser(NkSLLexer &lexer) : mLexer(lexer) {
	}

	// =============================================================================
	// Utilitaires de consommation
	// =============================================================================
	NkSLToken NkSLParser::Peek() const {
		return const_cast<NkSLParser *>(this)->mLexer.Peek();
	}

	NkSLToken NkSLParser::PeekAt(uint32 offset) const {
		return const_cast<NkSLParser *>(this)->mLexer.PeekAt(offset);
	}

	NkSLToken NkSLParser::Consume() {
		return mLexer.Next();
	}

	NkSLToken NkSLParser::Consume(NkSLTokenKind expected, const char *errMsg) {
		if (Peek().kind == expected)
			return Consume();
		Error(NkString(errMsg) + " (got '" + Peek().text + "')", Peek().line);
		return Peek(); // Ne pas avancer sur erreur
	}

	bool NkSLParser::Check(NkSLTokenKind kind) const {
		return Peek().kind == kind;
	}

	bool NkSLParser::Match(NkSLTokenKind kind) {
		if (Check(kind)) {
			Consume();
			return true;
		}
		return false;
	}

	bool NkSLParser::IsAtEnd() const {
		return Peek().kind == NkSLTokenKind::NK_SLTokenKind_End_Of_File;
	}

	void NkSLParser::Error(const NkString &msg, uint32 line) {
		const NkSLToken cur = Peek();
		uint32 l = line > 0 ? line : cur.line;
		// La colonne n'est renseignée que si l'erreur porte bien sur le token
		// COURANT : quand l'appelant impose une ligne venue d'un nœud déjà
		// construit, la colonne du curseur désignerait un autre endroit. Mieux
		// vaut 0 (« inconnue ») qu'une position fausse.
		const uint32 c = (l == cur.line) ? cur.column : 0;
		mErrors.PushBack({l, c, "", msg, true});
	}

	void NkSLParser::Warning(const NkString &msg, uint32 line) {
		uint32 l = line > 0 ? line : Peek().line;
		mWarnings.PushBack({l, 0, "", msg, false});
	}

	void NkSLParser::Synchronize() {
		// Mode panique : avancer jusqu'à un point de synchronisation
		while (!IsAtEnd()) {
			NkSLTokenKind k = Peek().kind;
			if (k == NkSLTokenKind::NK_SLTokenKind_Op_Semicolon) {
				Consume();
				return;
			}
			if (k == NkSLTokenKind::NK_SLTokenKind_Right_Brace)
				return;
			if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Struct || k == NkSLTokenKind::NK_SLTokenKind_Kw_Uniform ||
				k == NkSLTokenKind::NK_SLTokenKind_Kw_Buffer || k == NkSLTokenKind::NK_SLTokenKind_Kw_In ||
				k == NkSLTokenKind::NK_SLTokenKind_Kw_Out || k == NkSLTokenKind::NK_SLTokenKind_At_Binding ||
				k == NkSLTokenKind::NK_SLTokenKind_At_Stage || k == NkSLTokenKind::NK_SLTokenKind_At_Entry ||
				IsTypeToken(k))
				return;
			Consume();
		}
	}

	// =============================================================================
	// Détection de tokens
	// =============================================================================
	bool NkSLParser::IsTypeToken(NkSLTokenKind k) const {
		// (12/11/2026, MSAA) sampler2DMS : le lexeur et la table de types le connaissaient, mais il est declare
		// APRES l'intervalle VOID..UIMAGE2D -- « Expected type name » a sa declaration. Les autres types de ce
		// groupe tardif (sampler1D, isampler3D...) restent hors de l'intervalle : aucun nuanceur ne les demande.
		// (13/11/2026, plan RTX etape 2) accelerationStructure et rayQuery, eux aussi hors de l'intervalle
		return (k >= NkSLTokenKind::NK_SLTokenKind_Kw_Void && k <= NkSLTokenKind::NK_SLTokenKind_Kw_Uimage_2D) ||
			   k == NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2_Dms ||
			   k == NkSLTokenKind::NK_SLTokenKind_Kw_Accel_Struct || k == NkSLTokenKind::NK_SLTokenKind_Kw_Ray_Query;
	}

	bool NkSLParser::IsQualifierToken(NkSLTokenKind k) const {
		return k == NkSLTokenKind::NK_SLTokenKind_Kw_In || k == NkSLTokenKind::NK_SLTokenKind_Kw_Out ||
			   k == NkSLTokenKind::NK_SLTokenKind_Kw_Inout || k == NkSLTokenKind::NK_SLTokenKind_Kw_Uniform ||
			   k == NkSLTokenKind::NK_SLTokenKind_Kw_Buffer || k == NkSLTokenKind::NK_SLTokenKind_Kw_Shared ||
			   k == NkSLTokenKind::NK_SLTokenKind_Kw_Const || k == NkSLTokenKind::NK_SLTokenKind_Kw_Smooth ||
			   k == NkSLTokenKind::NK_SLTokenKind_Kw_Flat || k == NkSLTokenKind::NK_SLTokenKind_Kw_Noperspective ||
			   k == NkSLTokenKind::NK_SLTokenKind_Kw_Lowp || k == NkSLTokenKind::NK_SLTokenKind_Kw_Mediump ||
			   k == NkSLTokenKind::NK_SLTokenKind_Kw_Highp || k == NkSLTokenKind::NK_SLTokenKind_Kw_Invariant;
	}

	// =============================================================================
	NkSLBaseType NkSLParser::TokenToBaseType(NkSLTokenKind k) const {
		switch (k) {
			case NkSLTokenKind::NK_SLTokenKind_Kw_Void:
				return NkSLBaseType::NK_SLBaseType_Void;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Bool:
				return NkSLBaseType::NK_SLBaseType_Bool;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Int:
				return NkSLBaseType::NK_SLBaseType_Int;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Uint:
				return NkSLBaseType::NK_SLBaseType_Uint;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Float:
				return NkSLBaseType::NK_SLBaseType_Float;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Double:
				return NkSLBaseType::NK_SLBaseType_Double;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Half: // FP16 natif (additif)
				return NkSLBaseType::NK_SLBaseType_Half;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Ivec2:
				return NkSLBaseType::NK_SLBaseType_Ivec2;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Ivec3:
				return NkSLBaseType::NK_SLBaseType_Ivec3;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Ivec4:
				return NkSLBaseType::NK_SLBaseType_Ivec4;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Uvec2:
				return NkSLBaseType::NK_SLBaseType_Uvec2;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Uvec3:
				return NkSLBaseType::NK_SLBaseType_Uvec3;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Uvec4:
				return NkSLBaseType::NK_SLBaseType_Uvec4;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Vec2:
				return NkSLBaseType::NK_SLBaseType_Vec2;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Vec3:
				return NkSLBaseType::NK_SLBaseType_Vec3;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Vec4:
				return NkSLBaseType::NK_SLBaseType_Vec4;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Dvec2:
				return NkSLBaseType::NK_SLBaseType_Dvec2;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Dvec3:
				return NkSLBaseType::NK_SLBaseType_Dvec3;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Dvec4:
				return NkSLBaseType::NK_SLBaseType_Dvec4;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Mat2:
				return NkSLBaseType::NK_SLBaseType_Mat2;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Mat3:
				return NkSLBaseType::NK_SLBaseType_Mat3;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Mat4:
				return NkSLBaseType::NK_SLBaseType_Mat4;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Mat2x3:
				return NkSLBaseType::NK_SLBaseType_Mat2x3;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Mat2x4:
				return NkSLBaseType::NK_SLBaseType_Mat2x4;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Mat3x2:
				return NkSLBaseType::NK_SLBaseType_Mat3x2;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Mat3x4:
				return NkSLBaseType::NK_SLBaseType_Mat3x4;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Mat4x2:
				return NkSLBaseType::NK_SLBaseType_Mat4x2;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Mat4x3:
				return NkSLBaseType::NK_SLBaseType_Mat4x3;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Dmat2:
				return NkSLBaseType::NK_SLBaseType_Dmat2;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Dmat3:
				return NkSLBaseType::NK_SLBaseType_Dmat3;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Dmat4:
				return NkSLBaseType::NK_SLBaseType_Dmat4;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2D:
				return NkSLBaseType::NK_SLBaseType_Sampler_2D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2D_Shadow:
				return NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2D_Array:
				return NkSLBaseType::NK_SLBaseType_Sampler_2D_Array;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2D_Array_Shadow:
				return NkSLBaseType::NK_SLBaseType_Sampler_2D_Array_Shadow;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Samplercube:
				return NkSLBaseType::NK_SLBaseType_Sampler_Cube;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Samplercube_Shadow:
				return NkSLBaseType::NK_SLBaseType_Sampler_Cube_Shadow;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_3D:
				return NkSLBaseType::NK_SLBaseType_Sampler_3D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Isampler_2D:
				return NkSLBaseType::NK_SLBaseType_Isampler_2D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Usampler_2D:
				return NkSLBaseType::NK_SLBaseType_Usampler_2D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Image_2D:
				return NkSLBaseType::NK_SLBaseType_Image_2D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Iimage_2D:
				return NkSLBaseType::NK_SLBaseType_Iimage_2D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Uimage_2D:
				return NkSLBaseType::NK_SLBaseType_Uimage_2D;
			// --- Samplers/images additionnels ---
			case NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_1D:
				return NkSLBaseType::NK_SLBaseType_Sampler_1D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_1D_Array:
				return NkSLBaseType::NK_SLBaseType_Sampler_1D_Array;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Samplercube_Array:
				return NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Samplercube_Array_Shadow:
				return NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array_Shadow;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Sampler_2_Dms:
				return NkSLBaseType::NK_SLBaseType_Sampler_2_Dms;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Isampler_1D:
				return NkSLBaseType::NK_SLBaseType_Isampler_1D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Usampler_1D:
				return NkSLBaseType::NK_SLBaseType_Usampler_1D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Isampler_3D:
				return NkSLBaseType::NK_SLBaseType_Isampler_3D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Usampler_3D:
				return NkSLBaseType::NK_SLBaseType_Usampler_3D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Isamplercube:
				return NkSLBaseType::NK_SLBaseType_Isampler_Cube;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Usamplercube:
				return NkSLBaseType::NK_SLBaseType_Usampler_Cube;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Isampler_2D_Array:
				return NkSLBaseType::NK_SLBaseType_Isampler_2D_Array;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Usampler_2D_Array:
				return NkSLBaseType::NK_SLBaseType_Usampler_2D_Array;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Isamplercube_Array:
				return NkSLBaseType::NK_SLBaseType_Isampler_Cube_Array;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Usamplercube_Array:
				return NkSLBaseType::NK_SLBaseType_Usampler_Cube_Array;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Image_1D:
				return NkSLBaseType::NK_SLBaseType_Image_1D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Iimage_1D:
				return NkSLBaseType::NK_SLBaseType_Iimage_1D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Uimage_1D:
				return NkSLBaseType::NK_SLBaseType_Uimage_1D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Image_3D:
				return NkSLBaseType::NK_SLBaseType_Image_3D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Iimage_3D:
				return NkSLBaseType::NK_SLBaseType_Iimage_3D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Uimage_3D:
				return NkSLBaseType::NK_SLBaseType_Uimage_3D;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Imagecube:
				return NkSLBaseType::NK_SLBaseType_Image_Cube;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Iimagecube:
				return NkSLBaseType::NK_SLBaseType_Iimage_Cube;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Uimagecube:
				return NkSLBaseType::NK_SLBaseType_Uimage_Cube;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Image_2D_Array:
				return NkSLBaseType::NK_SLBaseType_Image_2D_Array;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Iimage_2D_Array:
				return NkSLBaseType::NK_SLBaseType_Iimage_2D_Array;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Uimage_2D_Array:
				return NkSLBaseType::NK_SLBaseType_Uimage_2D_Array;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Accel_Struct:
				return NkSLBaseType::NK_SLBaseType_Accel_Struct;
			case NkSLTokenKind::NK_SLTokenKind_Kw_Ray_Query:
				return NkSLBaseType::NK_SLBaseType_Ray_Query;
			default:
				return NkSLBaseType::NK_SLBaseType_Unknown;
		}
	}

	// =============================================================================
	// Programme
	// =============================================================================
	NkSLProgramNode *NkSLParser::Parse() {
		auto *prog = new NkSLProgramNode();
		while (!IsAtEnd()) {
			try {
				NkSLNode *decl = ParseTopLevel();
				if (decl)
					prog->AddChild(decl);
				// Drainer les declarateurs supplementaires (declaration multiple).
				for (auto *extra : mPendingDecls)
					prog->AddChild(extra);
				mPendingDecls.Clear();
			} catch (...) {
				Synchronize();
			}
		}
		// Reporte la taille de workgroup collectée pendant le parsing.
		prog->localSizeX = mLocalSizeX;
		prog->localSizeY = mLocalSizeY;
		prog->localSizeZ = mLocalSizeZ;
		prog->usesRayQuery = mUsesRayQuery;

		// Les erreurs LEXICALES (littéral mal formé, caractère inconnu…) étaient
		// jusqu'ici collectées par le lexer et jamais lues par personne : seules
		// les erreurs du parser remontaient à NkSLCompiler, si bien qu'un `0xZZ`
		// se manifestait tout au bout de la chaîne sous la forme d'un « échec de
		// pipeline » qui ne désigne pas sa cause. Elles sont reversées ici, EN
		// TÊTE : la faute lexicale précède toujours les dégâts qu'elle provoque
		// en aval, et c'est elle qu'il faut lire en premier.
		const NkVector<NkSLCompileError> &lexErrors = mLexer.GetErrors();
		if (!lexErrors.Empty()) {
			NkVector<NkSLCompileError> merged;
			merged.Reserve(lexErrors.Size() + mErrors.Size());
			for (const auto &e : lexErrors)
				merged.PushBack(e);
			for (const auto &e : mErrors)
				merged.PushBack(e);
			mErrors = merged;
		}
		return prog;
	}

	// =============================================================================
	// Top-level : déterminer ce qu'on parse selon le contexte
	// =============================================================================
	NkSLNode *NkSLParser::ParseTopLevel() {
		NkSLTokenKind k = Peek().kind;

		// @binding / @location / @push_constant : RATTACHER à la déclaration suivante.
		// Sinon l'annotation devient un nœud orphelin que les générateurs ignorent →
		// bindings auto-assignés séquentiellement (0,1,2…) au lieu des numéros déclarés
		// → mismatch avec le layout de descripteurs du consommateur (ex. NKRenderer).
		if (k == NkSLTokenKind::NK_SLTokenKind_At_Binding || k == NkSLTokenKind::NK_SLTokenKind_At_Location ||
			k == NkSLTokenKind::NK_SLTokenKind_At_Push_Constant) {
			NkSLAnnotationNode *ann = ParseAnnotation();
			NkSLNode *decl = ParseTopLevel(); // la déclaration cible (ou annotations chaînées)
			NkSLBinding *tgt = nullptr;
			if (decl) {
				switch (decl->kind) {
					case NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block:
					case NkSLNodeKind::NK_SLNodeKind_Decl_Storage_Block:
					case NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant:
						tgt = &static_cast<NkSLBlockDeclNode *>(decl)->binding;
						break;
					case NkSLNodeKind::NK_SLNodeKind_Decl_Var:
					case NkSLNodeKind::NK_SLNodeKind_Decl_Input:
					case NkSLNodeKind::NK_SLNodeKind_Decl_Output:
						tgt = &static_cast<NkSLVarDeclNode *>(decl)->binding;
						break;
					default:
						break;
				}
			}
			if (tgt && ann) {
				if (ann->kind == NkSLNodeKind::NK_SLNodeKind_Annotation_Location) {
					if (ann->binding.HasLocation())
						tgt->location = ann->binding.location;
				} else { // BINDING / PUSH_CONSTANT
					if (ann->binding.HasSet())
						tgt->set = ann->binding.set;
					if (ann->binding.HasBinding())
						tgt->binding = ann->binding.binding;
					if (ann->binding.HasImageFormat())
						tgt->imageFormat = ann->binding.imageFormat;
				}
			}
			delete ann;
			return decl;
		}
		// @stage / @entry / @builtin : nœuds séparés (entry = fonction "main", stage
		// passé en externe à Compile). Inchangé.
		if (k == NkSLTokenKind::NK_SLTokenKind_At_Stage || k == NkSLTokenKind::NK_SLTokenKind_At_Entry ||
			k == NkSLTokenKind::NK_SLTokenKind_At_Builtin) {
			return ParseAnnotation();
		}

		// struct
		if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Struct)
			return ParseStructDecl();

		// uniform / buffer block
		if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Uniform) {
			// uniform Block { ... } ou uniform type name;
			NkSLToken next1 = PeekAt(1);
			if (next1.kind == NkSLTokenKind::NK_SLTokenKind_Ident || IsTypeToken(next1.kind)) {
				// Vérifie si c'est un block (uniform IDENT { ...)
				NkSLToken next2 = PeekAt(2);
				if (next2.kind == NkSLTokenKind::NK_SLTokenKind_Left_Brace)
					return ParseBlockDecl(NkSLStorageQual::NK_SLStorageQual_Uniform);
			}
			// uniform type name; → variable globale
			return ParseVarDecl(true);
		}

		if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Buffer)
			return ParseBlockDecl(NkSLStorageQual::NK_SLStorageQual_Buffer);

		// in / out → variable globale d'interface
		if (k == NkSLTokenKind::NK_SLTokenKind_Kw_In || k == NkSLTokenKind::NK_SLTokenKind_Kw_Out)
			return ParseVarDecl(true);

		// layout(push_constant) uniform Block { ... }
		// layout(local_size_x = X, local_size_y = Y, local_size_z = Z) in;  (compute)
		if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Layout) {
			Consume(); // 'layout'
			Consume(NkSLTokenKind::NK_SLTokenKind_Left_Paren, "Expected '(' after 'layout'");
			bool isPushConst = false;
			bool isLocalSize = false;
			while (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Paren) && !IsAtEnd()) {
				NkSLToken qual = Consume();
				if (qual.text == "push_constant") {
					isPushConst = true;
				}
				// Taille de workgroup compute. On lit la valeur ici (= N) pour ne
				// pas dépendre du classement keyword/ident du lexer (on teste .text).
				else if (qual.text == "local_size_x" || qual.text == "local_size_y" || qual.text == "local_size_z") {
					isLocalSize = true;
					if (Match(NkSLTokenKind::NK_SLTokenKind_Op_Assign)) {
						NkSLToken val =
							Consume(NkSLTokenKind::NK_SLTokenKind_Lit_Int, "Expected integer for local_size");
						uint32 v = (uint32)val.intVal;
						if (qual.text == "local_size_x")
							mLocalSizeX = v;
						else if (qual.text == "local_size_y")
							mLocalSizeY = v;
						else
							mLocalSizeZ = v;
					}
				} else if (qual.kind == NkSLTokenKind::NK_SLTokenKind_Op_Comma)
					continue;
				// On ignore les autres qualificateurs (binding=N, location=N, etc.)
				else if (qual.kind == NkSLTokenKind::NK_SLTokenKind_Op_Assign || IsTypeToken(qual.kind))
					continue;
				else if (qual.kind == NkSLTokenKind::NK_SLTokenKind_Lit_Int)
					continue;
				else if (qual.kind == NkSLTokenKind::NK_SLTokenKind_Ident)
					continue;
			}
			Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')' after layout qualifiers");
			if (isLocalSize) {
				// layout(local_size_*) in;  — ce n'est pas une déclaration :
				// on absorbe le 'in' et le ';' optionnels et on ne produit aucun nœud.
				Match(NkSLTokenKind::NK_SLTokenKind_Kw_In);
				Match(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon);
				return nullptr;
			}
			if (isPushConst)
				return ParseBlockDecl(NkSLStorageQual::NK_SLStorageQual_Push_Constant);
			return ParseBlockDecl(NkSLStorageQual::NK_SLStorageQual_Uniform);
		}

		// const
		if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Const)
			return ParseVarDecl(true);

		// shared : mémoire partagée d'un groupe de travail compute.
		// Le mot-clé, le qualificateur de stockage (NK_SLStorageQual_Shared) et son émission
		// (« shared » en GLSL, « groupshared » côté HLSL via SPIRV-Cross,
		// « threadgroup » en MSL) existaient déjà TOUS — seule cette ligne
		// manquait, si bien que la seule façon d'écrire un shader à mémoire
		// partagée était… de ne pas pouvoir l'écrire (« Unexpected token at top
		// level: 'shared' »). Une déclaration `shared` est forcément GLOBALE : sa
		// durée de vie est celle du groupe, pas celle d'un appel de fonction.
		if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Shared)
			return ParseVarDecl(true);

		// Qualificateurs d'interpolation avant in/out
		if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Smooth || k == NkSLTokenKind::NK_SLTokenKind_Kw_Flat ||
			k == NkSLTokenKind::NK_SLTokenKind_Kw_Noperspective)
			return ParseVarDecl(true);

		// Précision
		if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Lowp || k == NkSLTokenKind::NK_SLTokenKind_Kw_Mediump ||
			k == NkSLTokenKind::NK_SLTokenKind_Kw_Highp)
			return ParseVarDecl(true);

		// Type → variable globale ou fonction
		if (IsTypeToken(k)) {
			// Lookahead pour distinguer fonction et variable :
			// type IDENT ( ... ) → fonction
			// type IDENT ; ou = ... ; → variable
			NkSLToken name = PeekAt(1);
			if (name.kind == NkSLTokenKind::NK_SLTokenKind_Ident) {
				NkSLToken after = PeekAt(2);
				if (after.kind == NkSLTokenKind::NK_SLTokenKind_Left_Paren)
					return ParseFunctionDecl();
			}
			return ParseVarDecl(true);
		}

		// IDENT : struct ou fonction de type utilisateur
		if (k == NkSLTokenKind::NK_SLTokenKind_Ident) {
			NkSLToken after = PeekAt(2);
			if (after.kind == NkSLTokenKind::NK_SLTokenKind_Left_Paren)
				return ParseFunctionDecl();
			return ParseVarDecl(true);
		}

		// Semicolons parasites
		if (k == NkSLTokenKind::NK_SLTokenKind_Op_Semicolon) {
			Consume();
			return nullptr;
		}

		Error("Unexpected token at top level: '" + Peek().text + "'");
		Consume();
		return nullptr;
	}

	// =============================================================================
	// Annotation
	// =============================================================================
	NkSLAnnotationNode *NkSLParser::ParseAnnotation() {
		NkSLTokenKind ak = Peek().kind;
		auto *ann = new NkSLAnnotationNode(NkSLNodeKind::NK_SLNodeKind_Annotation_Binding);
		ann->line = Peek().line;
		Consume(); // consume l'annotation

		if (ak == NkSLTokenKind::NK_SLTokenKind_At_Binding || ak == NkSLTokenKind::NK_SLTokenKind_At_Location) {
			ann->kind = (ak == NkSLTokenKind::NK_SLTokenKind_At_Binding)
							? NkSLNodeKind::NK_SLNodeKind_Annotation_Binding
							: NkSLNodeKind::NK_SLNodeKind_Annotation_Location;
			ann->binding = ParseBindingArgs();
		} else if (ak == NkSLTokenKind::NK_SLTokenKind_At_Stage) {
			ann->kind = NkSLNodeKind::NK_SLNodeKind_Annotation_Stage;
			if (Match(NkSLTokenKind::NK_SLTokenKind_Left_Paren)) {
				NkSLToken stageToken = Consume();
				if (stageToken.text == "vertex")
					ann->stage = NkSLStage::NK_SLStage_Vertex;
				else if (stageToken.text == "fragment")
					ann->stage = NkSLStage::NK_SLStage_Fragment;
				else if (stageToken.text == "compute")
					ann->stage = NkSLStage::NK_SLStage_Compute;
				else if (stageToken.text == "geometry")
					ann->stage = NkSLStage::NK_SLStage_Geometry;
				Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')' after @stage argument");
			}
		} else if (ak == NkSLTokenKind::NK_SLTokenKind_At_Entry) {
			ann->kind = NkSLNodeKind::NK_SLNodeKind_Annotation_Entry;
			if (Match(NkSLTokenKind::NK_SLTokenKind_Left_Paren)) {
				ann->entryPoint = Consume().text;
				Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')' after @entry argument");
			}
		} else if (ak == NkSLTokenKind::NK_SLTokenKind_At_Builtin) {
			ann->kind = NkSLNodeKind::NK_SLNodeKind_Annotation_Builtin;
			if (Match(NkSLTokenKind::NK_SLTokenKind_Left_Paren)) {
				ann->builtinName = Consume().text;
				Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')' after @builtin argument");
			}
		}

		return ann;
	}

	NkSLBinding NkSLParser::ParseBindingArgs() {
		NkSLBinding b;
		if (!Match(NkSLTokenKind::NK_SLTokenKind_Left_Paren))
			return b;
		while (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Paren) && !IsAtEnd()) {
			NkSLToken name = Peek();
			if (name.kind == NkSLTokenKind::NK_SLTokenKind_Ident) {
				Consume(); // nom
				if (Match(NkSLTokenKind::NK_SLTokenKind_Op_Assign)) {
					if (name.text == "format") {
						// Valeur = identifiant de format d'image (r32f, rgba8, rgba16f...).
						b.imageFormat = Consume().text;
					} else {
						NkSLToken val =
							Consume(NkSLTokenKind::NK_SLTokenKind_Lit_Int, "Expected integer binding value");
						if (name.text == "set")
							b.set = (int32)val.intVal;
						if (name.text == "binding")
							b.binding = (int32)val.intVal;
						if (name.text == "location")
							b.location = (int32)val.intVal;
						if (name.text == "offset")
							b.offset = (int32)val.intVal;
					}
				}
			} else if (name.kind == NkSLTokenKind::NK_SLTokenKind_Lit_Int) {
				// @location(0) syntax courte
				Consume();
				b.location = (int32)name.intVal;
			}
			Match(NkSLTokenKind::NK_SLTokenKind_Op_Comma);
		}
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')' after binding args");
		return b;
	}

	// =============================================================================
	// Type
	// =============================================================================
	NkSLTypeNode *NkSLParser::ParseType() {
		auto *t = new NkSLTypeNode();
		t->line = Peek().line;

		NkSLTokenKind k = Peek().kind;
		if (IsTypeToken(k)) {
			t->baseType = TokenToBaseType(k);
			t->typeName = Consume().text;
			if (NkSLTypeIsRayQuery(t->baseType))
				mUsesRayQuery = true; // (13/11/2026, plan RTX etape 2) le compilateur refuse les cibles sans rayQuery
		} else if (k == NkSLTokenKind::NK_SLTokenKind_Ident) {
			// Type utilisateur (struct)
			t->baseType = NkSLBaseType::NK_SLBaseType_Struct;
			t->typeName = Consume().text;
		} else {
			Error("Expected type name");
			t->baseType = NkSLBaseType::NK_SLBaseType_Float;
		}

		// Tableau ?
		if (Match(NkSLTokenKind::NK_SLTokenKind_Left_Bracket)) {
			if (Check(NkSLTokenKind::NK_SLTokenKind_Right_Bracket)) {
				t->isUnsized = true;
				t->arraySize = 0;
			} else if (Check(NkSLTokenKind::NK_SLTokenKind_Lit_Int)) {
				t->arraySize = (uint32)Consume().intVal;
			}
			Consume(NkSLTokenKind::NK_SLTokenKind_Right_Bracket, "Expected ']'");
			t->kind = NkSLNodeKind::NK_SLNodeKind_Type_Array;
		}

		return t;
	}

	// =============================================================================
	// Déclaration de variable
	// =============================================================================
	NkSLVarDeclNode *NkSLParser::ParseVarDecl(bool expectSemi) {
		mPendingDecls.Clear(); // isole les declarateurs supplementaires de CET appel
		auto *decl = new NkSLVarDeclNode();
		decl->line = Peek().line;

		// Qualificateurs
		for (;;) {
			NkSLTokenKind k = Peek().kind;
			if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Const) {
				decl->isConst = true;
				Consume();
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Invariant) {
				decl->isInvariant = true;
				Consume();
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_In) {
				decl->storage = NkSLStorageQual::NK_SLStorageQual_In;
				Consume();
				decl->kind = NkSLNodeKind::NK_SLNodeKind_Decl_Input;
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Out) {
				decl->storage = NkSLStorageQual::NK_SLStorageQual_Out;
				Consume();
				decl->kind = NkSLNodeKind::NK_SLNodeKind_Decl_Output;
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Inout) {
				decl->storage = NkSLStorageQual::NK_SLStorageQual_Inout;
				Consume();
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Uniform) {
				decl->storage = NkSLStorageQual::NK_SLStorageQual_Uniform;
				Consume();
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Shared) {
				decl->storage = NkSLStorageQual::NK_SLStorageQual_Shared;
				Consume();
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Smooth) {
				decl->interp = NkSLInterpolation::NK_SLInterpolation_Smooth;
				Consume();
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Flat) {
				decl->interp = NkSLInterpolation::NK_SLInterpolation_Flat;
				Consume();
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Noperspective) {
				decl->interp = NkSLInterpolation::NK_SLInterpolation_Noperspective;
				Consume();
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Lowp) {
				decl->precision = NkSLPrecision::NK_SLPrecision_Lowp;
				Consume();
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Mediump) {
				decl->precision = NkSLPrecision::NK_SLPrecision_Mediump;
				Consume();
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Kw_Highp) {
				decl->precision = NkSLPrecision::NK_SLPrecision_Highp;
				Consume();
			} else
				break;
		}

		// Type
		decl->type = ParseType();

		// Nom
		if (Check(NkSLTokenKind::NK_SLTokenKind_Ident)) {
			decl->name = Consume().text;
		} else if (Check(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon)) {
			// Struct anonyme ou déclaration sans nom
		}

		// Array postfixé C-style : "type nom[N];" (ex. membres d'UBO `vec4 occ[32];`,
		// `Light2D lights[16];`). On applique la taille au type (le préfixé `type[N] nom`
		// est géré dans ParseType).
		if (decl->type && Match(NkSLTokenKind::NK_SLTokenKind_Left_Bracket)) {
			if (Check(NkSLTokenKind::NK_SLTokenKind_Right_Bracket)) {
				decl->type->arraySize = 0;
				decl->type->isUnsized = true;
			} else {
				decl->type->arraySize = (uint32)Consume().intVal;
			}
			Consume(NkSLTokenKind::NK_SLTokenKind_Right_Bracket, "Expected ']' after array size");
			// On NE met PAS kind=NK_SLNodeKind_Type_Array : ainsi GenVarDecl émet la forme
			// postfixée `type nom[N];` (standard GLSL/HLSL) au lieu de dépendre de
			// TypeToString pour un array préfixé.
		}

		// Initialisation
		if (Match(NkSLTokenKind::NK_SLTokenKind_Op_Assign)) {
			decl->initializer = ParseAssignment();
		}

		// Déclarateurs supplémentaires : "type a, b = expr, c;". Chacun partage les
		// qualificateurs/stockage et CLONE le type (le type n'est pas un enfant de
		// l'AST -> pas de double-free). Empilés dans mPendingDecls (drainés par
		// l'appelant).
		while (Check(NkSLTokenKind::NK_SLTokenKind_Op_Comma)) {
			Consume(); // ','
			auto *d = new NkSLVarDeclNode();
			d->line = Peek().line;
			d->kind = decl->kind;
			d->storage = decl->storage;
			d->interp = decl->interp;
			d->precision = decl->precision;
			d->isConst = decl->isConst;
			d->isInvariant = decl->isInvariant;
			auto *ct = new NkSLTypeNode();
			if (decl->type) {
				ct->baseType = decl->type->baseType;
				ct->typeName = decl->type->typeName;
				// arraySize NON copié : chaque déclarateur a SA propre dimension d'array
				// (ex. `vec4 a[32], b[32], c;` → a/b = [32], c = scalaire).
				ct->arraySize = 0;
				ct->isUnsized = false;
				ct->kind = decl->type->kind;
				ct->line = decl->type->line;
			}
			d->type = ct;
			if (Check(NkSLTokenKind::NK_SLTokenKind_Ident))
				d->name = Consume().text;
			// Array postfixé C-style pour CE déclarateur (ex. `vec4 a[32], b[32];`).
			if (d->type && Match(NkSLTokenKind::NK_SLTokenKind_Left_Bracket)) {
				if (Check(NkSLTokenKind::NK_SLTokenKind_Right_Bracket)) {
					d->type->arraySize = 0;
					d->type->isUnsized = true;
				} else
					d->type->arraySize = (uint32)Consume().intVal;
				Consume(NkSLTokenKind::NK_SLTokenKind_Right_Bracket, "Expected ']' after array size");
			}
			if (Match(NkSLTokenKind::NK_SLTokenKind_Op_Assign))
				d->initializer = ParseAssignment();
			mPendingDecls.PushBack(d);
		}

		if (expectSemi)
			Consume(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon, "Expected ';' after variable declaration");

		return decl;
	}

	// =============================================================================
	// Block (uniform / storage buffer / push_constant)
	// =============================================================================
	NkSLBlockDeclNode *NkSLParser::ParseBlockDecl(NkSLStorageQual storage) {
		auto *block = new NkSLBlockDeclNode();
		block->storage = storage;
		block->line = Peek().line;

		// Consume 'uniform' / 'buffer' si présent
		if (Peek().kind == NkSLTokenKind::NK_SLTokenKind_Kw_Uniform ||
			Peek().kind == NkSLTokenKind::NK_SLTokenKind_Kw_Buffer)
			Consume();

		// Nom du block
		if (Check(NkSLTokenKind::NK_SLTokenKind_Ident))
			block->blockName = Consume().text;

		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Brace, "Expected '{' for block declaration");

		while (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Brace) && !IsAtEnd()) {
			NkSLVarDeclNode *member = ParseVarDecl(true);
			block->members.PushBack(member);
			block->AddChild(member);
			// Membres multiples : "vec3 a, b;" dans un uniform/buffer block.
			for (auto *extra : mPendingDecls) {
				block->members.PushBack(extra);
				block->AddChild(extra);
			}
			mPendingDecls.Clear();
		}

		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Brace, "Expected '}'");

		// Nom d'instance optionnel
		if (Check(NkSLTokenKind::NK_SLTokenKind_Ident))
			block->instanceName = Consume().text;

		Consume(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon, "Expected ';' after block declaration");

		block->kind = storage == NkSLStorageQual::NK_SLStorageQual_Buffer
						  ? NkSLNodeKind::NK_SLNodeKind_Decl_Storage_Block
						  : (storage == NkSLStorageQual::NK_SLStorageQual_Push_Constant
								 ? NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant
								 : NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block);

		return block;
	}

	// =============================================================================
	// Struct
	// =============================================================================
	NkSLStructDeclNode *NkSLParser::ParseStructDecl() {
		auto *s = new NkSLStructDeclNode();
		s->line = Peek().line;
		Consume(); // 'struct'
		if (Check(NkSLTokenKind::NK_SLTokenKind_Ident))
			s->name = Consume().text;
		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Brace, "Expected '{'");
		while (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Brace) && !IsAtEnd()) {
			NkSLVarDeclNode *m = ParseVarDecl(true);
			s->members.PushBack(m);
			s->AddChild(m);
			// Membres multiples : "float x, y, z;" dans un struct.
			for (auto *extra : mPendingDecls) {
				s->members.PushBack(extra);
				s->AddChild(extra);
			}
			mPendingDecls.Clear();
		}
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Brace, "Expected '}'");
		Consume(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon, "Expected ';' after struct");
		return s;
	}

	// =============================================================================
	// Fonction
	// =============================================================================
	NkSLFunctionDeclNode *NkSLParser::ParseFunctionDecl(NkSLVarDeclNode *) {
		auto *fn = new NkSLFunctionDeclNode();
		fn->line = Peek().line;

		fn->returnType = ParseType();
		fn->name = Consume(NkSLTokenKind::NK_SLTokenKind_Ident, "Expected function name").text;

		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Paren, "Expected '('");
		while (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Paren) && !IsAtEnd()) {
			auto *param = new NkSLParamNode();
			param->line = Peek().line;
			// Qualificateur inout/in/out
			if (Check(NkSLTokenKind::NK_SLTokenKind_Kw_In)) {
				param->storage = NkSLStorageQual::NK_SLStorageQual_In;
				Consume();
			}
			if (Check(NkSLTokenKind::NK_SLTokenKind_Kw_Out)) {
				param->storage = NkSLStorageQual::NK_SLStorageQual_Out;
				Consume();
			}
			if (Check(NkSLTokenKind::NK_SLTokenKind_Kw_Inout)) {
				param->storage = NkSLStorageQual::NK_SLStorageQual_Inout;
				Consume();
			}
			param->type = ParseType();
			if (Check(NkSLTokenKind::NK_SLTokenKind_Ident))
				param->name = Consume().text;
			fn->params.PushBack(param);
			fn->AddChild(param);
			if (!Match(NkSLTokenKind::NK_SLTokenKind_Op_Comma))
				break;
		}
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')'");

		// Prototype uniquement (pas de corps)
		if (Match(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon)) {
			fn->body = nullptr;
		} else {
			fn->body = ParseBlock();
			fn->AddChild(fn->body);
		}

		return fn;
	}

	// =============================================================================
	// Statements
	// =============================================================================
	NkSLBlockNode *NkSLParser::ParseBlock() {
		auto *block = new NkSLBlockNode();
		block->line = Peek().line;
		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Brace, "Expected '{'");
		while (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Brace) && !IsAtEnd()) {
			NkSLNode *stmt = ParseStatement();
			if (stmt)
				block->AddChild(stmt);
			// Declaration locale multiple : "float a, b, c;"
			for (auto *extra : mPendingDecls)
				block->AddChild(extra);
			mPendingDecls.Clear();
		}
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Brace, "Expected '}'");
		return block;
	}

	NkSLNode *NkSLParser::ParseStatement() {
		NkSLDepthGuard _g(mDepth);
		if (mDepth > kMaxParseDepth) {
			Error("Imbrication d'instructions trop profonde (profondeur max atteinte)");
			if (!IsAtEnd())
				Consume(); // garantir la progression pour eviter une boucle
			return nullptr;
		}
		switch (Peek().kind) {
			case NkSLTokenKind::NK_SLTokenKind_Left_Brace:
				return ParseBlock();
			case NkSLTokenKind::NK_SLTokenKind_Kw_If:
				return ParseIfStmt();
			case NkSLTokenKind::NK_SLTokenKind_Kw_For:
				return ParseForStmt();
			case NkSLTokenKind::NK_SLTokenKind_Kw_While:
				return ParseWhileStmt();
			case NkSLTokenKind::NK_SLTokenKind_Kw_Do:
				return ParseDoWhileStmt();
			case NkSLTokenKind::NK_SLTokenKind_Kw_Return:
				return ParseReturnStmt();
			case NkSLTokenKind::NK_SLTokenKind_Kw_Switch:
				return ParseSwitchStmt();
			case NkSLTokenKind::NK_SLTokenKind_Kw_Break: {
				auto *n = new NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_Break, Peek().line);
				Consume();
				Consume(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon, "Expected ';'");
				return n;
			}
			case NkSLTokenKind::NK_SLTokenKind_Kw_Continue: {
				auto *n = new NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_Continue, Peek().line);
				Consume();
				Consume(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon, "Expected ';'");
				return n;
			}
			case NkSLTokenKind::NK_SLTokenKind_Kw_Discard: {
				auto *n = new NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_Discard, Peek().line);
				Consume();
				Consume(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon, "Expected ';'");
				return n;
			}
			case NkSLTokenKind::NK_SLTokenKind_Op_Semicolon:
				Consume();
				return nullptr;
			default: {
				// Déclaration locale vs expression. Une déclaration peut être préfixée de
				// qualificateurs (`const`, `highp`/`mediump`/`lowp`, `invariant`) AVANT le
				// type : `const float a = ...`. On les saute puis on teste `TYPE IDENT`.
				uint32 q = 0;
				for (;;) {
					NkSLTokenKind qk = PeekAt(q).kind;
					if (qk == NkSLTokenKind::NK_SLTokenKind_Kw_Const || qk == NkSLTokenKind::NK_SLTokenKind_Kw_Lowp ||
						qk == NkSLTokenKind::NK_SLTokenKind_Kw_Mediump ||
						qk == NkSLTokenKind::NK_SLTokenKind_Kw_Highp ||
						qk == NkSLTokenKind::NK_SLTokenKind_Kw_Invariant) {
						q++;
						continue;
					}
					break;
				}
				if (IsTypeToken(PeekAt(q).kind) && PeekAt(q + 1).kind == NkSLTokenKind::NK_SLTokenKind_Ident)
					return ParseVarDecl(true);
				return ParseExprStmt();
			}
		}
	}

	NkSLNode *NkSLParser::ParseIfStmt() {
		auto *n = new NkSLIfNode();
		n->line = Peek().line;
		Consume(); // 'if'
		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Paren, "Expected '('");
		n->condition = ParseExpression();
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')'");
		n->thenBranch = ParseStatement();
		if (Match(NkSLTokenKind::NK_SLTokenKind_Kw_Else))
			n->elseBranch = ParseStatement();
		n->AddChild(n->condition);
		n->AddChild(n->thenBranch);
		if (n->elseBranch)
			n->AddChild(n->elseBranch);
		return n;
	}

	NkSLNode *NkSLParser::ParseForStmt() {
		auto *n = new NkSLForNode();
		n->line = Peek().line;
		Consume(); // 'for'
		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Paren, "Expected '('");
		if (!Check(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon)) {
			if (IsTypeToken(Peek().kind) && PeekAt(1).kind == NkSLTokenKind::NK_SLTokenKind_Ident)
				n->init = ParseVarDecl(true);
			else
				n->init = ParseExprStmt();
		} else {
			Consume();
		}
		// Multi-decl en for-init ("for(int i,j;...)") non supporte : on jette les
		// extras pour ne pas polluer le drainage du bloc englobant.
		mPendingDecls.Clear();
		if (!Check(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon))
			n->condition = ParseExpression();
		Consume(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon, "Expected ';'");
		if (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Paren))
			n->increment = ParseExpression();
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')'");
		n->body = ParseStatement();
		return n;
	}

	NkSLNode *NkSLParser::ParseWhileStmt() {
		auto *n = new NkSLWhileNode();
		n->line = Peek().line;
		Consume(); // 'while'
		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Paren, "Expected '('");
		n->condition = ParseExpression();
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')'");
		n->body = ParseStatement();
		n->AddChild(n->condition);
		n->AddChild(n->body);
		return n;
	}

	NkSLNode *NkSLParser::ParseDoWhileStmt() {
		auto *n = new NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_Do_While, Peek().line);
		Consume(); // 'do'
		n->AddChild(ParseStatement());
		Consume(NkSLTokenKind::NK_SLTokenKind_Kw_While, "Expected 'while'");
		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Paren, "Expected '('");
		n->AddChild(ParseExpression());
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')'");
		Consume(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon, "Expected ';'");
		return n;
	}

	NkSLNode *NkSLParser::ParseReturnStmt() {
		auto *n = new NkSLReturnNode();
		n->line = Peek().line;
		Consume(); // 'return'
		if (!Check(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon)) {
			n->value = ParseExpression();
			n->AddChild(n->value);
		}
		Consume(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon, "Expected ';'");
		return n;
	}

	NkSLNode *NkSLParser::ParseSwitchStmt() {
		auto *n = new NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_Switch, Peek().line);
		Consume(); // 'switch'
		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Paren, "Expected '('");
		n->AddChild(ParseExpression());
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')'");
		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Brace, "Expected '{'");
		while (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Brace) && !IsAtEnd()) {
			if (Match(NkSLTokenKind::NK_SLTokenKind_Kw_Case)) {
				auto *cas = new NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_Case, Peek().line);
				cas->AddChild(ParseExpression());
				Consume(NkSLTokenKind::NK_SLTokenKind_Op_Colon, "Expected ':' after case");
				n->AddChild(cas);
			} else if (Match(NkSLTokenKind::NK_SLTokenKind_Kw_Default)) {
				Consume(NkSLTokenKind::NK_SLTokenKind_Op_Colon, "Expected ':' after default");
				n->AddChild(new NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_Case, Peek().line));
			} else {
				NkSLNode *stmt = ParseStatement();
				if (stmt)
					n->AddChild(stmt);
			}
		}
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Brace, "Expected '}'");
		return n;
	}

	NkSLNode *NkSLParser::ParseExprStmt() {
		auto *n = new NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_Expr, Peek().line);
		if (!Check(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon))
			n->AddChild(ParseExpression());
		Consume(NkSLTokenKind::NK_SLTokenKind_Op_Semicolon, "Expected ';'");
		return n;
	}

	// =============================================================================
	// Expressions — escalade de précédence
	// =============================================================================
	NkSLNode *NkSLParser::ParseExpression() {
		NkSLDepthGuard _g(mDepth);
		if (mDepth > kMaxParseDepth) {
			Error("Expression trop imbriquee (profondeur max atteinte)");
			return nullptr;
		}
		return ParseAssignment();
	}

	NkSLNode *NkSLParser::ParseAssignment() {
		NkSLNode *lhs = ParseTernary();
		// Opérateurs d'assignation
		NkSLTokenKind k = Peek().kind;
		if (k == NkSLTokenKind::NK_SLTokenKind_Op_Assign || k == NkSLTokenKind::NK_SLTokenKind_Op_Plus_Assign ||
			k == NkSLTokenKind::NK_SLTokenKind_Op_Minus_Assign || k == NkSLTokenKind::NK_SLTokenKind_Op_Star_Assign ||
			k == NkSLTokenKind::NK_SLTokenKind_Op_Slash_Assign || k == NkSLTokenKind::NK_SLTokenKind_Op_And_Assign ||
			k == NkSLTokenKind::NK_SLTokenKind_Op_Or_Assign || k == NkSLTokenKind::NK_SLTokenKind_Op_Xor_Assign ||
			k == NkSLTokenKind::NK_SLTokenKind_Op_Left_Shift_Assign ||
			k == NkSLTokenKind::NK_SLTokenKind_Op_Right_Shift_Assign) {
			auto *a = new NkSLAssignNode();
			a->op = Consume().text;
			a->lhs = lhs;
			a->rhs = ParseAssignment();
			a->AddChild(lhs);
			a->AddChild(a->rhs);
			return a;
		}
		return lhs;
	}

	NkSLNode *NkSLParser::ParseTernary() {
		NkSLNode *cond = ParseLogicalOr();
		if (Match(NkSLTokenKind::NK_SLTokenKind_Op_Question)) {
			auto *t = new NkSLNode(NkSLNodeKind::NK_SLNodeKind_Expr_Ternary, Peek().line);
			t->AddChild(cond);
			t->AddChild(ParseExpression());
			Consume(NkSLTokenKind::NK_SLTokenKind_Op_Colon, "Expected ':' in ternary");
			t->AddChild(ParseTernary());
			return t;
		}
		return cond;
	}

#define PARSE_BINARY(Name, Lower, ...)                                                                                 \
	NkSLNode *NkSLParser::Name() {                                                                                     \
		NkSLNode *left = Lower();                                                                                      \
		while (true) {                                                                                                 \
			NkSLTokenKind k = Peek().kind;                                                                             \
			bool match = false;                                                                                        \
			NkSLTokenKind ops[] = {__VA_ARGS__};                                                                       \
			for (auto op : ops) {                                                                                      \
				if (k == op) {                                                                                         \
					match = true;                                                                                      \
					break;                                                                                             \
				}                                                                                                      \
			}                                                                                                          \
			if (!match)                                                                                                \
				break;                                                                                                 \
			auto *b = new NkSLBinaryNode();                                                                            \
			b->op = Peek().text;                                                                                       \
			Consume();                                                                                                 \
			b->left = left;                                                                                            \
			b->right = Lower();                                                                                        \
			b->AddChild(b->left);                                                                                      \
			b->AddChild(b->right);                                                                                     \
			left = b;                                                                                                  \
		}                                                                                                              \
		return left;                                                                                                   \
	}

	PARSE_BINARY(ParseLogicalOr, ParseLogicalAnd, NkSLTokenKind::NK_SLTokenKind_Op_Lor)
	PARSE_BINARY(ParseLogicalAnd, ParseBitwiseOr, NkSLTokenKind::NK_SLTokenKind_Op_Land)
	PARSE_BINARY(ParseBitwiseOr, ParseBitwiseXor, NkSLTokenKind::NK_SLTokenKind_Op_Or)
	PARSE_BINARY(ParseBitwiseXor, ParseBitwiseAnd, NkSLTokenKind::NK_SLTokenKind_Op_Xor)
	PARSE_BINARY(ParseBitwiseAnd, ParseEquality, NkSLTokenKind::NK_SLTokenKind_Op_And)
	PARSE_BINARY(ParseEquality, ParseRelational, NkSLTokenKind::NK_SLTokenKind_Op_Eq,
				 NkSLTokenKind::NK_SLTokenKind_Op_Neq)
	PARSE_BINARY(ParseRelational, ParseShift, NkSLTokenKind::NK_SLTokenKind_Op_Lt, NkSLTokenKind::NK_SLTokenKind_Op_Gt,
				 NkSLTokenKind::NK_SLTokenKind_Op_Le, NkSLTokenKind::NK_SLTokenKind_Op_Ge)
	PARSE_BINARY(ParseShift, ParseAdditive, NkSLTokenKind::NK_SLTokenKind_Op_Left_Shift,
				 NkSLTokenKind::NK_SLTokenKind_Op_Right_Shift)
	PARSE_BINARY(ParseAdditive, ParseMultiplicative, NkSLTokenKind::NK_SLTokenKind_Op_Plus,
				 NkSLTokenKind::NK_SLTokenKind_Op_Minus)
	PARSE_BINARY(ParseMultiplicative, ParseUnary, NkSLTokenKind::NK_SLTokenKind_Op_Star,
				 NkSLTokenKind::NK_SLTokenKind_Op_Slash, NkSLTokenKind::NK_SLTokenKind_Op_Percent)
#undef PARSE_BINARY

	NkSLNode *NkSLParser::ParseUnary() {
		NkSLTokenKind k = Peek().kind;
		if (k == NkSLTokenKind::NK_SLTokenKind_Op_Minus || k == NkSLTokenKind::NK_SLTokenKind_Op_Lnot ||
			k == NkSLTokenKind::NK_SLTokenKind_Op_Tilde || k == NkSLTokenKind::NK_SLTokenKind_Op_Plus ||
			k == NkSLTokenKind::NK_SLTokenKind_Op_Inc || k == NkSLTokenKind::NK_SLTokenKind_Op_Dec) {
			auto *u = new NkSLUnaryNode();
			u->op = Consume().text;
			u->prefix = true;
			u->operand = ParseUnary();
			u->AddChild(u->operand);
			return u;
		}
		return ParsePostfix();
	}

	NkSLNode *NkSLParser::ParsePostfix() {
		NkSLNode *base = ParsePrimary();
		for (;;) {
			NkSLTokenKind k = Peek().kind;
			if (k == NkSLTokenKind::NK_SLTokenKind_Op_Dot) {
				Consume();
				auto *m = new NkSLMemberNode();
				m->object = base;
				m->member = Consume(NkSLTokenKind::NK_SLTokenKind_Ident, "Expected member name").text;
				m->AddChild(base);
				base = m;
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Left_Bracket) {
				Consume();
				auto *idx = new NkSLIndexNode();
				idx->array = base;
				idx->index = ParseExpression();
				Consume(NkSLTokenKind::NK_SLTokenKind_Right_Bracket, "Expected ']'");
				idx->AddChild(base);
				idx->AddChild(idx->index);
				base = idx;
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Left_Paren) {
				// Appel de fonction via expr (méthode)
				Consume();
				auto *call = new NkSLCallNode();
				call->calleeExpr = base;
				while (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Paren) && !IsAtEnd()) {
					call->args.PushBack(ParseAssignment());
					call->AddChild(call->args.Back());
					if (!Match(NkSLTokenKind::NK_SLTokenKind_Op_Comma))
						break;
				}
				Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')'");
				base = call;
			} else if (k == NkSLTokenKind::NK_SLTokenKind_Op_Inc || k == NkSLTokenKind::NK_SLTokenKind_Op_Dec) {
				auto *u = new NkSLUnaryNode();
				u->op = Consume().text;
				u->prefix = false;
				u->operand = base;
				u->AddChild(base);
				base = u;
			} else
				break;
		}
		return base;
	}

	NkSLNode *NkSLParser::ParsePrimary() {
		NkSLToken tok = Peek();

		// Littéral
		if (tok.kind == NkSLTokenKind::NK_SLTokenKind_Lit_Int || tok.kind == NkSLTokenKind::NK_SLTokenKind_Lit_Uint ||
			tok.kind == NkSLTokenKind::NK_SLTokenKind_Lit_Float ||
			tok.kind == NkSLTokenKind::NK_SLTokenKind_Lit_Double ||
			tok.kind == NkSLTokenKind::NK_SLTokenKind_Lit_Bool) {
			Consume();
			auto *lit = new NkSLLiteralNode();
			lit->line = tok.line;
			switch (tok.kind) {
				case NkSLTokenKind::NK_SLTokenKind_Lit_Int:
					lit->baseType = NkSLBaseType::NK_SLBaseType_Int;
					lit->intVal = tok.intVal;
					break;
				case NkSLTokenKind::NK_SLTokenKind_Lit_Uint:
					lit->baseType = NkSLBaseType::NK_SLBaseType_Uint;
					lit->uintVal = tok.uintVal;
					break;
				case NkSLTokenKind::NK_SLTokenKind_Lit_Float:
					lit->baseType = NkSLBaseType::NK_SLBaseType_Float;
					lit->floatVal = tok.floatVal;
					break;
				case NkSLTokenKind::NK_SLTokenKind_Lit_Double:
					lit->baseType = NkSLBaseType::NK_SLBaseType_Double;
					lit->floatVal = tok.floatVal;
					break;
				case NkSLTokenKind::NK_SLTokenKind_Lit_Bool:
					lit->baseType = NkSLBaseType::NK_SLBaseType_Bool;
					lit->boolVal = tok.boolVal;
					break;
				default:
					break;
			}
			return lit;
		}

		// Builtin
		if (tok.kind >= NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Position &&
			tok.kind <= NkSLTokenKind::NK_SLTokenKind_Kw_Builtin_Workinvid) {
			Consume();
			auto *id = new NkSLIdentNode();
			id->name = tok.text;
			id->line = tok.line;
			return id;
		}

		// Type constructeur ou appel de fonction
		if (IsTypeToken(tok.kind)) {
			NkString typeName = Consume().text;
			// Constructeur d'array GLSL : `Type[](e0, e1, ...)` ou `Type[N](...)`.
			// On encode la dimension dans le callee (ex. "vec2[]") → le générateur émet
			// `vec2[](args)`. Indispensable pour les const arrays initialisés (ex. poisson).
			if (Check(NkSLTokenKind::NK_SLTokenKind_Left_Bracket)) {
				Consume(); // '['
				NkString suffix = "[";
				if (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Bracket))
					suffix += Consume().text; // taille (littéral)
				Consume(NkSLTokenKind::NK_SLTokenKind_Right_Bracket, "Expected ']' in array constructor");
				suffix += "]";
				return ParseCallOrCast(typeName + suffix);
			}
			if (Check(NkSLTokenKind::NK_SLTokenKind_Left_Paren))
				return ParseCallOrCast(typeName);
			// Type seul (improbable ici, mais safe)
			auto *id = new NkSLIdentNode();
			id->name = typeName;
			id->line = tok.line;
			return id;
		}

		// Identifiant
		if (tok.kind == NkSLTokenKind::NK_SLTokenKind_Ident) {
			NkString name = Consume().text;
			if (Check(NkSLTokenKind::NK_SLTokenKind_Left_Paren))
				return ParseCallOrCast(name);
			auto *id = new NkSLIdentNode();
			id->name = name;
			id->line = tok.line;
			return id;
		}

		// Parenthèse
		if (tok.kind == NkSLTokenKind::NK_SLTokenKind_Left_Paren) {
			Consume();
			NkSLNode *expr = ParseExpression();
			Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')'");
			return expr;
		}

		Error("Unexpected token in expression: '" + tok.text + "'", tok.line);
		Consume();
		return new NkSLLiteralNode(); // node vide de récupération
	}

	NkSLNode *NkSLParser::ParseCallOrCast(const NkString &name) {
		auto *call = new NkSLCallNode();
		call->callee = name;
		call->line = Peek().line;
		Consume(NkSLTokenKind::NK_SLTokenKind_Left_Paren, "Expected '('");
		while (!Check(NkSLTokenKind::NK_SLTokenKind_Right_Paren) && !IsAtEnd()) {
			call->args.PushBack(ParseAssignment());
			call->AddChild(call->args.Back());
			if (!Match(NkSLTokenKind::NK_SLTokenKind_Op_Comma))
				break;
		}
		Consume(NkSLTokenKind::NK_SLTokenKind_Right_Paren, "Expected ')'");
		return call;
	}

} // namespace nkentseu
