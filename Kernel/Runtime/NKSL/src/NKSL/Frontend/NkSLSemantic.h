/**
 * @file NkSLSemantic.h
 * @brief Analyse sémantique d'un programme NkSL (version 2.1) : types, portées, liaisons, points d'entrée.
 * @ingroup NKSL
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSLSEMANTIC_H__
#define __NKENTSEU_NKSL_NKSLSEMANTIC_H__
#include "NKSL/Core/NkSLAST.h"
#include "NKSL/Frontend/NkSLSymbolTable.h"

namespace nkentseu {

	/**
	 * @struct NkSLSemanticResult
	 * @brief Le résultat de l'analyse sémantique : succès, erreurs et avertissements.
	 * @ingroup NKSL
	 */
	struct NkSLSemanticResult {
			bool success = false; ///< Vrai si l'analyse n'a trouvé aucune erreur.
			NkVector<NkSLCompileError> errors, warnings; ///< Erreurs et avertissements.

			/**
			 * @fn AddError
			 * @brief Ajoute une erreur ; success passe à false.
			 * @param l La ligne dans le texte du nuanceur.
			 * @param m Le message.
			 */
			void AddError(uint32 l, const NkString &m) {
				errors.PushBack({l, 0, "", m, true});
				success = false;
			}

			/**
			 * @fn AddWarning
			 * @brief Ajoute un avertissement ; success ne change pas.
			 * @param l La ligne dans le texte du nuanceur.
			 * @param m Le message.
			 */
			void AddWarning(uint32 l, const NkString &m) {
				warnings.PushBack({l, 0, "", m, false});
			}
	};

	/**
	 * @class NkSLSemantic
	 * @brief L'analyseur sémantique d'un étage : vérifie l'arbre et relève entrées, sorties, blocs et uniformes.
	 * @ingroup NKSL
	 */
	class NkSLSemantic {
		public:
			/**
			 * @brief Prépare l'analyse d'un étage.
			 * @param stage L'étage analysé (les variables intégrées et les règles en dépendent).
			 */
			explicit NkSLSemantic(NkSLStage stage);

			/**
			 * @fn Analyze
			 * @brief Analyse un programme : déclarations, types, conflits de liaison, présence d'un point d'entrée.
			 * @param program L'arbre syntaxique (lu ; les listes Get... pointent dans cet arbre). Nul : une erreur.
			 * @return Le résultat ; success est faux s'il y a au moins une erreur.
			 * @note Le résultat s'accumule dans l'analyseur : un analyseur pour un programme, Analyze une fois.
			 */
			NkSLSemanticResult Analyze(NkSLProgramNode *program);

			/**
			 * @fn GetInputVars
			 * @brief Les variables d'entrée (in) relevées par Analyze.
			 * @return Les déclarations, valides tant que l'arbre analysé vit.
			 */
			const NkVector<NkSLVarDeclNode *> &GetInputVars() const {
				return mInputVars;
			}

			/**
			 * @fn GetOutputVars
			 * @brief Les variables de sortie (out) relevées par Analyze.
			 * @return Les déclarations, valides tant que l'arbre analysé vit.
			 */
			const NkVector<NkSLVarDeclNode *> &GetOutputVars() const {
				return mOutputVars;
			}

			/**
			 * @fn GetBlocks
			 * @brief Les blocs d'uniformes et de stockage relevés par Analyze.
			 * @return Les déclarations, valides tant que l'arbre analysé vit.
			 */
			const NkVector<NkSLBlockDeclNode *> &GetBlocks() const {
				return mBlocks;
			}

			/**
			 * @fn GetUniforms
			 * @brief Les uniformes hors bloc (textures, échantillonneurs, valeurs isolées) relevés par Analyze.
			 * @return Les déclarations, valides tant que l'arbre analysé vit.
			 */
			const NkVector<NkSLVarDeclNode *> &GetUniforms() const {
				return mUniforms;
			}

			/**
			 * @fn GetEntryPoints
			 * @brief Les fonctions marquées @entry relevées par Analyze.
			 * @return Les déclarations, valides tant que l'arbre analysé vit ; vide : un avertissement a été émis.
			 */
			const NkVector<NkSLFunctionDeclNode *> &GetEntryPoints() const {
				return mEntryPoints;
			}

			/**
			 * @fn TypeName
			 * @brief Le nom lisible d'un type résolu, pour les messages.
			 * @param t Le type.
			 * @return Le nom GLSL (« vec3 », « mat4 »...) ou le nom de la structure.
			 */
			static NkString TypeName(const NkSLResolvedType &t);

			/**
			 * @fn CheckStageInterface
			 * @brief Vérifie que les sorties des sommets nourrissent les entrées des fragments.
			 * @param vertexSem   L'analyseur de l'étage des sommets, après Analyze.
			 * @param fragmentSem L'analyseur de l'étage des fragments, après Analyze.
			 * @param errors      Les diagnostics s'y ajoutent : erreurs (types différents, locations différentes
			 *                    quand les deux en ont une) et avertissements (entrée sans sortie de même nom,
			 *                    sortie non lue).
			 * @return false s'il y a au moins une erreur ; les avertissements ne comptent pas.
			 * @note L'appariement se fait par nom de variable.
			 */
			static bool CheckStageInterface(const NkSLSemantic &vertexSem, const NkSLSemantic &fragmentSem,
											NkVector<NkSLCompileError> &errors);

		private:
			void AnalyzeProgram(NkSLProgramNode *);
			void AnalyzeDecl(NkSLNode *);
			void AnalyzeVarDecl(NkSLVarDeclNode *, bool isGlobal = false);
			void AnalyzeBlockDecl(NkSLBlockDeclNode *);
			void AnalyzeStructDecl(NkSLStructDeclNode *);
			void AnalyzeFunction(NkSLFunctionDeclNode *);
			void AnalyzeStmt(NkSLNode *);
			void AnalyzeBlock(NkSLBlockNode *);
			void AnalyzeIf(NkSLIfNode *);
			void AnalyzeFor(NkSLForNode *);
			void AnalyzeWhile(NkSLWhileNode *);
			void AnalyzeReturn(NkSLReturnNode *);
			void AnalyzeSwitch(NkSLNode *);

			NkSLResolvedType TypeOf(NkSLNode *);
			NkSLResolvedType TypeOfLiteral(NkSLLiteralNode *);
			NkSLResolvedType TypeOfIdent(NkSLIdentNode *);
			NkSLResolvedType TypeOfUnary(NkSLUnaryNode *);
			NkSLResolvedType TypeOfBinary(NkSLBinaryNode *);
			NkSLResolvedType TypeOfTernary(NkSLNode *);
			NkSLResolvedType TypeOfCall(NkSLCallNode *);
			NkSLResolvedType TypeOfMember(NkSLMemberNode *);
			NkSLResolvedType TypeOfIndex(NkSLIndexNode *);
			NkSLResolvedType TypeOfAssign(NkSLAssignNode *);
			NkSLResolvedType TypeOfCast(NkSLCastNode *);

			NkSLResolvedType ValidateSwizzle(const NkSLResolvedType &base, const NkString &sw, uint32 line);
			NkSLResolvedType ValidateBuiltinCall(const NkString &name, const NkVector<NkSLResolvedType> &argTypes,
												 uint32 line);
			NkSLResolvedType ValidateConstructorCall(NkSLBaseType targetType,
													 const NkVector<NkSLResolvedType> &argTypes, uint32 line);

			// Vérifie si lhs op rhs est valide malgré des types différents (mat*vec, scalar*vec, etc.)
			static bool AreCompatibleForOp(const NkString &op, const NkSLResolvedType &lhs,
										   const NkSLResolvedType &rhs);

			void CheckBindings();
			void CheckEntryPoints();
			void Error(uint32 line, const NkString &msg);
			void Warning(uint32 line, const NkString &msg);

			NkSLStage mStage;
			NkSLSymbolTable mSymbols;
			NkSLSemanticResult mResult;

			NkVector<NkSLVarDeclNode *> mInputVars, mOutputVars, mUniforms;
			NkVector<NkSLBlockDeclNode *> mBlocks;
			NkVector<NkSLFunctionDeclNode *> mEntryPoints;
			NkUnorderedMap<uint32, NkString> mUsedBindings;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLSEMANTIC_H__
