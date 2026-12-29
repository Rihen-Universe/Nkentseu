// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKSL_NKSLPARSER_H__
#define __NKENTSEU_NKSL_NKSLPARSER_H__
/**
 * @file NkSLParser.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Analyseur syntaxique récursif descendant du langage NkSL.
 * @ingroup NKSL
 *
 * Lit les jetons du NkSLLexer et produit un NkSLProgramNode (l'arbre syntaxique complet).
 */
#include "NKSL/Frontend/NkSLLexer.h"
#include "NKSL/Core/NkSLAST.h"

namespace nkentseu {

	/**
	 * @class NkSLParser
	 * @brief Analyseur syntaxique NkSL : jetons en entrée, arbre syntaxique en sortie.
	 * @ingroup NKSL
	 */
	class NkSLParser {
		public:
			/**
			 * @brief Prépare l'analyse d'un texte déjà confié au lexer.
			 * @param lexer Le lexer qui fournit les jetons ; il doit vivre aussi longtemps que l'analyseur.
			 */
			explicit NkSLParser(NkSLLexer &lexer);

			/**
			 * @fn Parse
			 * @brief Analyse le programme entier, jusqu'à la fin du texte.
			 * @return L'arbre syntaxique, alloué par new : l'appelant le libère (NkSLCompiler le confie à une
			 *         garde locale). Jamais nul, même en cas d'erreurs.
			 * @note Une erreur est notée dans GetErrors(), puis l'analyse reprend au point de synchronisation
			 *       suivant (mode panique) : une seule passe relève plusieurs erreurs.
			 */
			NkSLProgramNode *Parse();

			/**
			 * @fn GetErrors
			 * @brief Les erreurs relevées pendant Parse().
			 * @return La liste des erreurs, valide tant que l'analyseur vit.
			 */
			const NkVector<NkSLCompileError> &GetErrors() const {
				return mErrors;
			}

			/**
			 * @fn GetWarnings
			 * @brief Les avertissements relevés pendant Parse().
			 * @return La liste des avertissements, valide tant que l'analyseur vit.
			 */
			const NkVector<NkSLCompileError> &GetWarnings() const {
				return mWarnings;
			}

			/**
			 * @fn HasErrors
			 * @brief Indique si Parse() a relevé au moins une erreur.
			 * @return true s'il y a au moins une erreur.
			 */
			bool HasErrors() const {
				return !mErrors.Empty();
			}

		private:
			// ── Déclarations globales ─────────────────────────────────────────────────
			NkSLNode *ParseTopLevel();
			NkSLFunctionDeclNode *ParseFunctionDecl(NkSLVarDeclNode *protoHead = nullptr);
			NkSLVarDeclNode *ParseVarDecl(bool expectSemi = true);
			NkSLStructDeclNode *ParseStructDecl();
			NkSLBlockDeclNode *ParseBlockDecl(NkSLStorageQual storage);

			// ── Annotations ───────────────────────────────────────────────────────────
			NkSLAnnotationNode *ParseAnnotation();
			NkSLBinding ParseBindingArgs();

			// ── Types ─────────────────────────────────────────────────────────────────
			NkSLTypeNode *ParseType();
			NkSLBaseType TokenToBaseType(NkSLTokenKind kind) const;
			bool IsTypeToken(NkSLTokenKind kind) const;
			bool IsQualifierToken(NkSLTokenKind kind) const;

			// ── Statements ────────────────────────────────────────────────────────────
			NkSLNode *ParseStatement();
			NkSLBlockNode *ParseBlock();
			NkSLNode *ParseIfStmt();
			NkSLNode *ParseForStmt();
			NkSLNode *ParseWhileStmt();
			NkSLNode *ParseDoWhileStmt();
			NkSLNode *ParseReturnStmt();
			NkSLNode *ParseSwitchStmt();
			NkSLNode *ParseExprStmt();

			// ── Expressions (précédence d'opérateurs par montée) ─────────────────────
			NkSLNode *ParseExpression();
			NkSLNode *ParseAssignment();
			NkSLNode *ParseTernary();
			NkSLNode *ParseLogicalOr();
			NkSLNode *ParseLogicalAnd();
			NkSLNode *ParseBitwiseOr();
			NkSLNode *ParseBitwiseXor();
			NkSLNode *ParseBitwiseAnd();
			NkSLNode *ParseEquality();
			NkSLNode *ParseRelational();
			NkSLNode *ParseShift();
			NkSLNode *ParseAdditive();
			NkSLNode *ParseMultiplicative();
			NkSLNode *ParseUnary();
			NkSLNode *ParsePostfix();
			NkSLNode *ParsePrimary();
			NkSLNode *ParseCallOrCast(const NkString &name);

			// ── Utilitaires ───────────────────────────────────────────────────────────
			NkSLToken Consume();
			NkSLToken Consume(NkSLTokenKind expected, const char *errMsg);
			bool Check(NkSLTokenKind kind) const;
			bool Match(NkSLTokenKind kind);
			bool IsAtEnd() const;
			NkSLToken Peek() const;
			NkSLToken PeekAt(uint32 offset) const;

			void Error(const NkString &msg, uint32 line = 0);
			void Warning(const NkString &msg, uint32 line = 0);

			// Synchronisation après erreur (mode panique)
			void Synchronize();

			NkSLLexer &mLexer;
			NkSLToken mCurrent;
			bool mHasCurrent = false;
			NkVector<NkSLCompileError> mErrors;
			NkVector<NkSLCompileError> mWarnings;

			// Compute : taille de workgroup collectée depuis layout(local_size_*) in;
			// puis recopiée dans le NkSLProgramNode à la fin de Parse().
			uint32 mLocalSizeX = 1;
			uint32 mLocalSizeY = 1;
			uint32 mLocalSizeZ = 1;
			bool mUsesRayQuery = false; ///< (13/11/2026, plan RTX etape 2) un type accelerationStructure ou rayQuery vu

			// Garde anti stack-overflow : profondeur de récursion expression/statement.
			// Au-delà, on émet une erreur et on arrête de récurser (pas de crash).
			static constexpr uint32 kMaxParseDepth = 512;
			uint32 mDepth = 0;

			// Déclarateurs supplémentaires d'une déclaration multiple (ex. "vec3 a, b, c;").
			// ParseVarDecl renvoie le 1er déclarateur et empile les suivants ici ; les
			// sites qui construisent des listes (top-level, blocs, membres struct/block)
			// les drainent juste après l'appel (puis Clear()). Évite un nœud "groupe"
			// que tous les backends devraient connaître.
			NkVector<NkSLVarDeclNode *> mPendingDecls;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLPARSER_H__
