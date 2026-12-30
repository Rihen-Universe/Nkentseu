/**
 * @file NkSLAST.h
 * @brief Les nœuds de l'arbre syntaxique (AST) du langage NkSL.
 * @ingroup NKSL
 *
 *          Un nœud possède ses enfants (children) et les libère à sa destruction ; les champs nommés d'un nœud
 *          spécialisé (condition, body, left...) pointent vers des nœuds rangés aussi dans children par l'analyseur.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSLAST_H__
#define __NKENTSEU_NKSL_NKSLAST_H__
#include "NKSL/Core/NkSLTypes.h"

namespace nkentseu {

	// =============================================================================
	// Types de nœuds AST
	// =============================================================================
	/**
	 * @enum NkSLNodeKind
	 * @brief La sorte d'un nœud : programme, déclaration, type, expression, instruction ou annotation.
	 * @ingroup NKSL
	 */
	enum class NkSLNodeKind : uint32 {
		/// @brief Programme
		NK_SLNodeKind_Program,
		NK_SLNodeKind_Translation_Unit, ///< Unité de traduction.

		/// @brief Déclarations
		NK_SLNodeKind_Decl_Function,
		NK_SLNodeKind_Decl_Var, ///< Déclaration de variable.
		NK_SLNodeKind_Decl_Struct, ///< Déclaration de structure.
		NK_SLNodeKind_Decl_Uniform_Block, ///< uniform Block { ... } name;
		NK_SLNodeKind_Decl_Storage_Block, ///< buffer Block { ... } name;
		NK_SLNodeKind_Decl_Push_Constant, ///< layout(push_constant) uniform Block { ... }
		NK_SLNodeKind_Decl_Input,		  ///< in type name;
		NK_SLNodeKind_Decl_Output,		  ///< out type name;
		NK_SLNodeKind_Decl_Param,		  ///< paramètre de fonction

		/// @brief Types
		NK_SLNodeKind_Type_Basic,
		NK_SLNodeKind_Type_Array, ///< Type tableau.
		NK_SLNodeKind_Type_Struct_Ref, ///< Référence à un type structure.

		/// @brief Expressions
		NK_SLNodeKind_Expr_Literal,
		NK_SLNodeKind_Expr_Ident, ///< Identifiant.
		NK_SLNodeKind_Expr_Unary, ///< Opération unaire.
		NK_SLNodeKind_Expr_Binary, ///< Opération binaire.
		NK_SLNodeKind_Expr_Ternary, ///< Opération ternaire (condition ? a : b).
		NK_SLNodeKind_Expr_Call,   ///< foo(a, b)
		NK_SLNodeKind_Expr_Index,  ///< a[i]
		NK_SLNodeKind_Expr_Member, ///< a.b
		NK_SLNodeKind_Expr_Cast,   ///< type(expr)
		NK_SLNodeKind_Expr_Assign, ///< Affectation.

		/// @brief Statements
		NK_SLNodeKind_Stmt_Block,
		NK_SLNodeKind_Stmt_Expr, ///< Instruction expression.
		NK_SLNodeKind_Stmt_If, ///< Instruction if.
		NK_SLNodeKind_Stmt_For, ///< Boucle for.
		NK_SLNodeKind_Stmt_While, ///< Boucle while.
		NK_SLNodeKind_Stmt_Do_While, ///< Boucle do ... while.
		NK_SLNodeKind_Stmt_Return, ///< Instruction return.
		NK_SLNodeKind_Stmt_Break, ///< Instruction break.
		NK_SLNodeKind_Stmt_Continue, ///< Instruction continue.
		NK_SLNodeKind_Stmt_Discard, ///< Instruction discard.
		NK_SLNodeKind_Stmt_Switch, ///< Instruction switch.
		NK_SLNodeKind_Stmt_Case, ///< Étiquette case ou default.

		/// @brief Annotations
		NK_SLNodeKind_Annotation_Binding,
		NK_SLNodeKind_Annotation_Location, ///< Annotation d'emplacement.
		NK_SLNodeKind_Annotation_Builtin, ///< Annotation de variable intégrée.
		NK_SLNodeKind_Annotation_Stage, ///< Annotation d'étage.
		NK_SLNodeKind_Annotation_Entry, ///< Annotation de point d'entrée.
	};

	// =============================================================================
	// Nœud AST de base
	// =============================================================================
	/**
	 * @struct NkSLNode
	 * @brief Le nœud de base : sa sorte, sa position dans le texte, ses enfants et son parent.
	 * @ingroup NKSL
	 * @note Le destructeur libère tous les enfants : ne détruire que la racine.
	 */
	struct NkSLNode {
			NkSLNodeKind kind; ///< Nature du nœud.
			uint32 line = 0; ///< Ligne dans le texte source.
			uint32 column = 0; ///< Colonne dans le texte source.
			NkVector<NkSLNode *> children; ///< Enfants du nœud, possédés par lui.
			NkSLNode *parent = nullptr; ///< Parent ; nullptr pour la racine.

			/// @brief Construit un nœud d'une nature donnée.
			/// @param k Nature du nœud.
			/// @param ln Ligne dans le texte source.
			/// @param col Colonne dans le texte source.
			explicit NkSLNode(NkSLNodeKind k, uint32 ln = 0, uint32 col = 0) : kind(k), line(ln), column(col) {
			}

			/// @brief Détruit le nœud et ses enfants.
			virtual ~NkSLNode() {
				for (auto *c : children)
					delete c;
			}

			/**
			 * @fn AddChild
			 * @brief Ajoute un enfant, dont ce nœud devient le parent et le propriétaire.
			 * @param n L'enfant ; nul : ignoré.
			 */
			void AddChild(NkSLNode *n) {
				if (n) {
					n->parent = this;
					children.PushBack(n);
				}
			}
	};

	// =============================================================================
	// Nœuds spécialisés
	// =============================================================================

	/**
	 * @struct NkSLTypeNode
	 * @brief Un type (feuille) : type de base, nom de structure, taille de tableau.
	 * @ingroup NKSL
	 */
	struct NkSLTypeNode : NkSLNode {
			NkSLBaseType baseType = NkSLBaseType::NK_SLBaseType_Float; ///< Type de base.
			NkString typeName;	  ///< nom du struct si STRUCT
			uint32 arraySize = 0; ///< 0 = pas de tableau, UINT32_MAX = non borné
			bool isUnsized = false; ///< Vrai pour un tableau sans taille (T[]).

			/// @brief Construit un nœud de type de base.
			NkSLTypeNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Type_Basic) {
			}
	};

	/**
	 * @struct NkSLAnnotationNode
	 * @brief Une annotation @ : liaison, nom intégré, étage ou point d'entrée, selon sa sorte.
	 * @ingroup NKSL
	 */
	struct NkSLAnnotationNode : NkSLNode {
			NkSLBinding binding; ///< Liaison portée par l'annotation.
			NkString builtinName; ///< Nom de la variable intégrée, pour une annotation de ce genre.
			NkSLStage stage = NkSLStage::NK_SLStage_Vertex; ///< Étage, pour une annotation d'étage.
			NkString entryPoint; ///< Nom du point d'entrée, pour une annotation de ce genre.

			/// @brief Construit une annotation d'une nature donnée.
			/// @param k Nature de l'annotation.
			NkSLAnnotationNode(NkSLNodeKind k) : NkSLNode(k) {
			}
	};

	/**
	 * @struct NkSLVarDeclNode
	 * @brief Une déclaration de variable : nom, type, valeur initiale, qualificatifs et liaison.
	 * @ingroup NKSL
	 */
	struct NkSLVarDeclNode : NkSLNode {
			NkString name; ///< Nom de la variable.
			NkSLTypeNode *type = nullptr; ///< Type déclaré.
			NkSLNode *initializer = nullptr; ///< Expression d'initialisation ; nullptr si absente.
			NkSLStorageQual storage = NkSLStorageQual::NK_SLStorageQual_None; ///< Qualificatif de stockage.
			NkSLInterpolation interp = NkSLInterpolation::NK_SLInterpolation_Smooth; ///< Interpolation.
			NkSLPrecision precision = NkSLPrecision::NK_SLPrecision_None; ///< Précision.
			NkSLBinding binding; ///< Liaison (jeu, binding, emplacement).
			bool isConst = false; ///< Vrai si la variable est constante.
			bool isInvariant = false; ///< Vrai si la variable est invariante.
			bool isBuiltin = false; ///< Vrai si c'est une variable intégrée.
			NkString builtinName; ///< Nom de la variable intégrée.

			/// @brief Construit une déclaration de variable vide.
			NkSLVarDeclNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Decl_Var) {
			}
	};

	/**
	 * @struct NkSLBlockDeclNode
	 * @brief Un bloc d'uniformes ou de stockage : nom GLSL, instance, liaison et membres.
	 * @ingroup NKSL
	 */
	struct NkSLBlockDeclNode : NkSLNode {
			NkString blockName;	   ///< nom du block GLSL
			NkString instanceName; ///< nom de l'instance (peut être vide)
			/// @brief Qualificatif du bloc (uniform par défaut).
			NkSLStorageQual storage = NkSLStorageQual::NK_SLStorageQual_Uniform;
			NkSLBinding binding; ///< Liaison du bloc.
			NkVector<NkSLVarDeclNode *> members; ///< Membres du bloc.

			/// @brief Construit une déclaration de bloc vide.
			NkSLBlockDeclNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block) {
			}
	};

	/**
	 * @struct NkSLStructDeclNode
	 * @brief Une déclaration de structure : son nom et ses membres.
	 * @ingroup NKSL
	 */
	struct NkSLStructDeclNode : NkSLNode {
			NkString name; ///< Nom de la structure.
			NkVector<NkSLVarDeclNode *> members; ///< Membres de la structure.

			/// @brief Construit une déclaration de structure vide.
			NkSLStructDeclNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Decl_Struct) {
			}
	};

	/**
	 * @struct NkSLParamNode
	 * @brief Un paramètre de fonction : nom, type, qualificatif (in, out, inout) et précision.
	 * @ingroup NKSL
	 */
	struct NkSLParamNode : NkSLNode {
			NkString name; ///< Nom du paramètre.
			NkSLTypeNode *type = nullptr; ///< Type du paramètre.
			NkSLStorageQual storage = NkSLStorageQual::NK_SLStorageQual_None; ///< Qualificatif (in, out, inout).
			NkSLPrecision precision = NkSLPrecision::NK_SLPrecision_None; ///< Précision.

			/// @brief Construit un paramètre vide.
			NkSLParamNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Decl_Param) {
			}
	};

	/**
	 * @struct NkSLFunctionDeclNode
	 * @brief Une déclaration de fonction : nom, type rendu, paramètres et corps (nul pour un prototype).
	 * @ingroup NKSL
	 */
	struct NkSLFunctionDeclNode : NkSLNode {
			NkString name; ///< Nom de la fonction.
			NkSLTypeNode *returnType = nullptr; ///< Type de retour.
			NkVector<NkSLParamNode *> params; ///< Paramètres.
			NkSLNode *body = nullptr; ///< STMT_BLOCK ou nullptr si prototype
			bool isEntry = false;	  ///< @entry
			NkSLStage stage = NkSLStage::NK_SLStage_Vertex; ///< Étage de la fonction quand elle est un point d'entrée.

			/// @brief Construit une déclaration de fonction vide.
			NkSLFunctionDeclNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Decl_Function) {
			}
	};

	/**
	 * @struct NkSLLiteralNode
	 * @brief Un littéral : son type de base et sa valeur.
	 * @ingroup NKSL
	 */
	struct NkSLLiteralNode : NkSLNode {
			NkSLBaseType baseType = NkSLBaseType::NK_SLBaseType_Float; ///< Type du littéral.

			/**
			 * @brief La valeur, selon baseType : intVal, uintVal, floatVal (simple ou double) ou boolVal.
			 */
			union {
					int64 intVal = 0; ///< Valeur entière.
					uint64 uintVal; ///< Valeur entière non signée.
					double floatVal; ///< Valeur flottante.
					bool boolVal; ///< Valeur booléenne.
			};

			/// @brief Construit un littéral vide.
			NkSLLiteralNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Expr_Literal) {
			}
	};

	/**
	 * @struct NkSLIdentNode
	 * @brief Un identifiant (nom de variable, de constante ou de fonction).
	 * @ingroup NKSL
	 */
	struct NkSLIdentNode : NkSLNode {
			NkString name; ///< Nom de l'identifiant.

			/// @brief Construit un identifiant vide.
			NkSLIdentNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Expr_Ident) {
			}
	};

	/**
	 * @struct NkSLUnaryNode
	 * @brief Une opération unaire (-, +, !, ~, ++, --), préfixe ou suffixe (++ et -- seulement).
	 * @ingroup NKSL
	 */
	struct NkSLUnaryNode : NkSLNode {
			NkString op; ///< Texte de l'opérateur.
			bool prefix = true; ///< Vrai : opérateur préfixe ; faux : suffixe.
			NkSLNode *operand = nullptr; ///< Opérande.

			/// @brief Construit une opération unaire vide.
			NkSLUnaryNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Expr_Unary) {
			}
	};

	/**
	 * @struct NkSLBinaryNode
	 * @brief Une opération binaire : son opérateur et ses deux opérandes.
	 * @ingroup NKSL
	 */
	struct NkSLBinaryNode : NkSLNode {
			NkString op; ///< Texte de l'opérateur.
			NkSLNode *left = nullptr; ///< Opérande de gauche.
			NkSLNode *right = nullptr; ///< Opérande de droite.

			/// @brief Construit une opération binaire vide.
			NkSLBinaryNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Expr_Binary) {
			}
	};

	/**
	 * @struct NkSLCallNode
	 * @brief Un appel de fonction ou de constructeur (vec3(...), mat4(...)), avec ses arguments.
	 * @ingroup NKSL
	 */
	struct NkSLCallNode : NkSLNode {
			NkString callee;				///< nom de la fonction ou du constructeur
			NkSLNode *calleeExpr = nullptr; ///< si méthode
			NkVector<NkSLNode *> args; ///< Arguments de l'appel.

			/// @brief Construit un appel vide.
			NkSLCallNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Expr_Call) {
			}
	};

	/**
	 * @struct NkSLMemberNode
	 * @brief Un accès à un membre (objet.membre), swizzle compris (v.xyz).
	 * @ingroup NKSL
	 */
	struct NkSLMemberNode : NkSLNode {
			NkSLNode *object = nullptr; ///< Objet dont on lit un membre.
			NkString member; ///< Nom du membre ou du swizzle.

			/// @brief Construit un accès à un membre vide.
			NkSLMemberNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Expr_Member) {
			}
	};

	/**
	 * @struct NkSLIndexNode
	 * @brief Un accès indexé (tableau[indice]).
	 * @ingroup NKSL
	 */
	struct NkSLIndexNode : NkSLNode {
			NkSLNode *array = nullptr; ///< Expression indexée.
			NkSLNode *index = nullptr; ///< Expression de l'indice.

			/// @brief Construit une indexation vide.
			NkSLIndexNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Expr_Index) {
			}
	};

	/**
	 * @struct NkSLCastNode
	 * @brief Une conversion explicite vers un type.
	 * @ingroup NKSL
	 */
	struct NkSLCastNode : NkSLNode {
			NkSLTypeNode *targetType = nullptr; ///< Type visé.
			NkSLNode *expr = nullptr; ///< Expression convertie.

			/// @brief Construit une conversion vide.
			NkSLCastNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Expr_Cast) {
			}
	};

	/**
	 * @struct NkSLAssignNode
	 * @brief Une affectation, simple (=) ou composée (+=, -=...).
	 * @ingroup NKSL
	 */
	struct NkSLAssignNode : NkSLNode {
			NkString op; ///< "=", "+=", etc.
			NkSLNode *lhs = nullptr; ///< Membre de gauche.
			NkSLNode *rhs = nullptr; ///< Membre de droite.

			/// @brief Construit une affectation vide.
			NkSLAssignNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Expr_Assign) {
			}
	};

	/**
	 * @struct NkSLBlockNode
	 * @brief Un bloc d'instructions entre accolades ; les instructions sont ses enfants, dans l'ordre.
	 * @ingroup NKSL
	 */
	struct NkSLBlockNode : NkSLNode {
			// children = liste de statements

			/// @brief Construit un bloc d'instructions vide.
			NkSLBlockNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_Block) {
			}
	};

	/**
	 * @struct NkSLIfNode
	 * @brief Une instruction if : condition, branche alors, branche sinon (nulle s'il n'y en a pas).
	 * @ingroup NKSL
	 */
	struct NkSLIfNode : NkSLNode {
			NkSLNode *condition = nullptr; ///< Condition.
			NkSLNode *thenBranch = nullptr; ///< Branche prise si la condition est vraie.
			NkSLNode *elseBranch = nullptr; ///< Branche prise sinon ; nullptr si absente.

			/// @brief Construit un if vide.
			NkSLIfNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_If) {
			}
	};

	/**
	 * @struct NkSLForNode
	 * @brief Une boucle for : initialisation, condition, incrément et corps (chacun peut être nul sauf le corps).
	 * @ingroup NKSL
	 */
	struct NkSLForNode : NkSLNode {
			NkSLNode *init = nullptr; ///< Initialisation.
			NkSLNode *condition = nullptr; ///< Condition.
			NkSLNode *increment = nullptr; ///< Incrément.
			NkSLNode *body = nullptr; ///< Corps.

			/// @brief Construit une boucle for vide.
			NkSLForNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_For) {
			}
	};

	/**
	 * @struct NkSLWhileNode
	 * @brief Une boucle while : condition et corps.
	 * @ingroup NKSL
	 */
	struct NkSLWhileNode : NkSLNode {
			NkSLNode *condition = nullptr; ///< Condition.
			NkSLNode *body = nullptr; ///< Corps.

			/// @brief Construit une boucle while vide.
			NkSLWhileNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_While) {
			}
	};

	/**
	 * @struct NkSLReturnNode
	 * @brief Une instruction return, avec sa valeur (nulle pour une fonction void).
	 * @ingroup NKSL
	 */
	struct NkSLReturnNode : NkSLNode {
			NkSLNode *value = nullptr; ///< Valeur rendue ; nullptr si absente.

			/// @brief Construit un return vide.
			NkSLReturnNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Stmt_Return) {
			}
	};

	/**
	 * @struct NkSLProgramNode
	 * @brief La racine : un programme entier ; ses enfants sont les déclarations globales, dans l'ordre.
	 * @ingroup NKSL
	 * @note Porte aussi la taille de groupe de travail (calcul) et l'usage des requêtes de rayons.
	 */
	struct NkSLProgramNode : NkSLNode {
			NkString filename; ///< Nom du fichier source.
			NkSLStage stage = NkSLStage::NK_SLStage_Vertex; ///< Étage du programme.
			// children = déclarations globales dans l'ordre

			// Compute : taille de workgroup déclarée via
			//   layout(local_size_x = X, local_size_y = Y, local_size_z = Z) in;
			// Défaut 1,1,1 (ignoré pour les stages non-compute).
			uint32 localSizeX = 1; ///< Taille du groupe de calcul en x.
			uint32 localSizeY = 1; ///< Taille du groupe de calcul en y.
			uint32 localSizeZ = 1; ///< Taille du groupe de calcul en z.
			/// @brief (13/11/2026, plan RTX etape 2) le programme emploie accelerationStructure ou rayQuery : seules
			///        les cibles
			/// GLSL Vulkan et SPIR-V l'acceptent (NkSLCompiler refuse les autres avec un message clair)
			bool usesRayQuery = false;

			/// @brief Construit un programme vide.
			NkSLProgramNode() : NkSLNode(NkSLNodeKind::NK_SLNodeKind_Program) {
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLAST_H__
