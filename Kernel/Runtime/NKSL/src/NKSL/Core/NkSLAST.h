#pragma once
/**
 * @file NkSLAST.h
 * @brief Les nœuds de l'arbre syntaxique (AST) du langage NkSL.
 * @ingroup NKSL
 *
 * Un nœud possède ses enfants (children) et les libère à sa destruction ; les champs nommés d'un nœud
 * spécialisé (condition, body, left...) pointent vers des nœuds rangés aussi dans children par l'analyseur.
 */
#include "NKSL/Core/NkSLTypes.h"

namespace nkentseu {

	// =============================================================================
	// Types de nœuds AST
	// =============================================================================
	/**
	 * @brief La sorte d'un nœud : programme, déclaration, type, expression, instruction ou annotation.
	 * @ingroup NKSL
	 */
	enum class NkSLNodeKind : uint32 {
		// Programme
		NK_PROGRAM,
		NK_TRANSLATION_UNIT,

		// Déclarations
		NK_DECL_FUNCTION,
		NK_DECL_VAR,
		NK_DECL_STRUCT,
		NK_DECL_UNIFORM_BLOCK, // uniform Block { ... } name;
		NK_DECL_STORAGE_BLOCK, // buffer Block { ... } name;
		NK_DECL_PUSH_CONSTANT, // layout(push_constant) uniform Block { ... }
		NK_DECL_INPUT,		   // in type name;
		NK_DECL_OUTPUT,		   // out type name;
		NK_DECL_PARAM,		   // paramètre de fonction

		// Types
		NK_TYPE_BASIC,
		NK_TYPE_ARRAY,
		NK_TYPE_STRUCT_REF,

		// Expressions
		NK_EXPR_LITERAL,
		NK_EXPR_IDENT,
		NK_EXPR_UNARY,
		NK_EXPR_BINARY,
		NK_EXPR_TERNARY,
		NK_EXPR_CALL,	// foo(a, b)
		NK_EXPR_INDEX,	// a[i]
		NK_EXPR_MEMBER, // a.b
		NK_EXPR_CAST,	// type(expr)
		NK_EXPR_ASSIGN,

		// Statements
		NK_STMT_BLOCK,
		NK_STMT_EXPR,
		NK_STMT_IF,
		NK_STMT_FOR,
		NK_STMT_WHILE,
		NK_STMT_DO_WHILE,
		NK_STMT_RETURN,
		NK_STMT_BREAK,
		NK_STMT_CONTINUE,
		NK_STMT_DISCARD,
		NK_STMT_SWITCH,
		NK_STMT_CASE,

		// Annotations
		NK_ANNOTATION_BINDING,
		NK_ANNOTATION_LOCATION,
		NK_ANNOTATION_BUILTIN,
		NK_ANNOTATION_STAGE,
		NK_ANNOTATION_ENTRY,
	};

	// =============================================================================
	// Nœud AST de base
	// =============================================================================
	/**
	 * @brief Le nœud de base : sa sorte, sa position dans le texte, ses enfants et son parent.
	 * @ingroup NKSL
	 * @note Le destructeur libère tous les enfants : ne détruire que la racine.
	 */
	struct NkSLNode {
			NkSLNodeKind kind;
			uint32 line = 0;
			uint32 column = 0;
			NkVector<NkSLNode *> children;
			NkSLNode *parent = nullptr;

			explicit NkSLNode(NkSLNodeKind k, uint32 ln = 0, uint32 col = 0) : kind(k), line(ln), column(col) {
			}

			virtual ~NkSLNode() {
				for (auto *c : children)
					delete c;
			}

			/**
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
	 * @brief Un type (feuille) : type de base, nom de structure, taille de tableau.
	 * @ingroup NKSL
	 */
	struct NkSLTypeNode : NkSLNode {
			NkSLBaseType baseType = NkSLBaseType::NK_FLOAT;
			NkString typeName;	  // nom du struct si STRUCT
			uint32 arraySize = 0; // 0 = pas de tableau, UINT32_MAX = non borné
			bool isUnsized = false;

			NkSLTypeNode() : NkSLNode(NkSLNodeKind::NK_TYPE_BASIC) {
			}
	};

	/**
	 * @brief Une annotation @ : liaison, nom intégré, étage ou point d'entrée, selon sa sorte.
	 * @ingroup NKSL
	 */
	struct NkSLAnnotationNode : NkSLNode {
			NkSLBinding binding;
			NkString builtinName;
			NkSLStage stage = NkSLStage::NK_VERTEX;
			NkString entryPoint;

			NkSLAnnotationNode(NkSLNodeKind k) : NkSLNode(k) {
			}
	};

	/**
	 * @brief Une déclaration de variable : nom, type, valeur initiale, qualificatifs et liaison.
	 * @ingroup NKSL
	 */
	struct NkSLVarDeclNode : NkSLNode {
			NkString name;
			NkSLTypeNode *type = nullptr;
			NkSLNode *initializer = nullptr;
			NkSLStorageQual storage = NkSLStorageQual::NK_NONE;
			NkSLInterpolation interp = NkSLInterpolation::NK_SMOOTH;
			NkSLPrecision precision = NkSLPrecision::NK_NONE;
			NkSLBinding binding;
			bool isConst = false;
			bool isInvariant = false;
			bool isBuiltin = false;
			NkString builtinName;

			NkSLVarDeclNode() : NkSLNode(NkSLNodeKind::NK_DECL_VAR) {
			}
	};

	/**
	 * @brief Un bloc d'uniformes ou de stockage : nom GLSL, instance, liaison et membres.
	 * @ingroup NKSL
	 */
	struct NkSLBlockDeclNode : NkSLNode {
			NkString blockName;	   // nom du block GLSL
			NkString instanceName; // nom de l'instance (peut être vide)
			NkSLStorageQual storage = NkSLStorageQual::NK_UNIFORM;
			NkSLBinding binding;
			NkVector<NkSLVarDeclNode *> members;

			NkSLBlockDeclNode() : NkSLNode(NkSLNodeKind::NK_DECL_UNIFORM_BLOCK) {
			}
	};

	/**
	 * @brief Une déclaration de structure : son nom et ses membres.
	 * @ingroup NKSL
	 */
	struct NkSLStructDeclNode : NkSLNode {
			NkString name;
			NkVector<NkSLVarDeclNode *> members;

			NkSLStructDeclNode() : NkSLNode(NkSLNodeKind::NK_DECL_STRUCT) {
			}
	};

	/**
	 * @brief Un paramètre de fonction : nom, type, qualificatif (in, out, inout) et précision.
	 * @ingroup NKSL
	 */
	struct NkSLParamNode : NkSLNode {
			NkString name;
			NkSLTypeNode *type = nullptr;
			NkSLStorageQual storage = NkSLStorageQual::NK_NONE;
			NkSLPrecision precision = NkSLPrecision::NK_NONE;

			NkSLParamNode() : NkSLNode(NkSLNodeKind::NK_DECL_PARAM) {
			}
	};

	/**
	 * @brief Une déclaration de fonction : nom, type rendu, paramètres et corps (nul pour un prototype).
	 * @ingroup NKSL
	 */
	struct NkSLFunctionDeclNode : NkSLNode {
			NkString name;
			NkSLTypeNode *returnType = nullptr;
			NkVector<NkSLParamNode *> params;
			NkSLNode *body = nullptr; // STMT_BLOCK ou nullptr si prototype
			bool isEntry = false;	  // @entry
			NkSLStage stage = NkSLStage::NK_VERTEX;

			NkSLFunctionDeclNode() : NkSLNode(NkSLNodeKind::NK_DECL_FUNCTION) {
			}
	};

	/**
	 * @brief Un littéral : son type de base et sa valeur.
	 * @ingroup NKSL
	 */
	struct NkSLLiteralNode : NkSLNode {
			NkSLBaseType baseType = NkSLBaseType::NK_FLOAT;

			/**
			 * @brief La valeur, selon baseType : intVal, uintVal, floatVal (simple ou double) ou boolVal.
			 */
			union {
					int64 intVal = 0;
					uint64 uintVal;
					double floatVal;
					bool boolVal;
			};

			NkSLLiteralNode() : NkSLNode(NkSLNodeKind::NK_EXPR_LITERAL) {
			}
	};

	/**
	 * @brief Un identifiant (nom de variable, de constante ou de fonction).
	 * @ingroup NKSL
	 */
	struct NkSLIdentNode : NkSLNode {
			NkString name;

			NkSLIdentNode() : NkSLNode(NkSLNodeKind::NK_EXPR_IDENT) {
			}
	};

	/**
	 * @brief Une opération unaire (-, +, !, ~, ++, --), préfixe ou suffixe (++ et -- seulement).
	 * @ingroup NKSL
	 */
	struct NkSLUnaryNode : NkSLNode {
			NkString op;
			bool prefix = true;
			NkSLNode *operand = nullptr;

			NkSLUnaryNode() : NkSLNode(NkSLNodeKind::NK_EXPR_UNARY) {
			}
	};

	/**
	 * @brief Une opération binaire : son opérateur et ses deux opérandes.
	 * @ingroup NKSL
	 */
	struct NkSLBinaryNode : NkSLNode {
			NkString op;
			NkSLNode *left = nullptr;
			NkSLNode *right = nullptr;

			NkSLBinaryNode() : NkSLNode(NkSLNodeKind::NK_EXPR_BINARY) {
			}
	};

	/**
	 * @brief Un appel de fonction ou de constructeur (vec3(...), mat4(...)), avec ses arguments.
	 * @ingroup NKSL
	 */
	struct NkSLCallNode : NkSLNode {
			NkString callee;				// nom de la fonction ou du constructeur
			NkSLNode *calleeExpr = nullptr; // si méthode
			NkVector<NkSLNode *> args;

			NkSLCallNode() : NkSLNode(NkSLNodeKind::NK_EXPR_CALL) {
			}
	};

	/**
	 * @brief Un accès à un membre (objet.membre), swizzle compris (v.xyz).
	 * @ingroup NKSL
	 */
	struct NkSLMemberNode : NkSLNode {
			NkSLNode *object = nullptr;
			NkString member;

			NkSLMemberNode() : NkSLNode(NkSLNodeKind::NK_EXPR_MEMBER) {
			}
	};

	/**
	 * @brief Un accès indexé (tableau[indice]).
	 * @ingroup NKSL
	 */
	struct NkSLIndexNode : NkSLNode {
			NkSLNode *array = nullptr;
			NkSLNode *index = nullptr;

			NkSLIndexNode() : NkSLNode(NkSLNodeKind::NK_EXPR_INDEX) {
			}
	};

	/**
	 * @brief Une conversion explicite vers un type.
	 * @ingroup NKSL
	 */
	struct NkSLCastNode : NkSLNode {
			NkSLTypeNode *targetType = nullptr;
			NkSLNode *expr = nullptr;

			NkSLCastNode() : NkSLNode(NkSLNodeKind::NK_EXPR_CAST) {
			}
	};

	/**
	 * @brief Une affectation, simple (=) ou composée (+=, -=...).
	 * @ingroup NKSL
	 */
	struct NkSLAssignNode : NkSLNode {
			NkString op; // "=", "+=", etc.
			NkSLNode *lhs = nullptr;
			NkSLNode *rhs = nullptr;

			NkSLAssignNode() : NkSLNode(NkSLNodeKind::NK_EXPR_ASSIGN) {
			}
	};

	/**
	 * @brief Un bloc d'instructions entre accolades ; les instructions sont ses enfants, dans l'ordre.
	 * @ingroup NKSL
	 */
	struct NkSLBlockNode : NkSLNode {
			// children = liste de statements

			NkSLBlockNode() : NkSLNode(NkSLNodeKind::NK_STMT_BLOCK) {
			}
	};

	/**
	 * @brief Une instruction if : condition, branche alors, branche sinon (nulle s'il n'y en a pas).
	 * @ingroup NKSL
	 */
	struct NkSLIfNode : NkSLNode {
			NkSLNode *condition = nullptr;
			NkSLNode *thenBranch = nullptr;
			NkSLNode *elseBranch = nullptr;

			NkSLIfNode() : NkSLNode(NkSLNodeKind::NK_STMT_IF) {
			}
	};

	/**
	 * @brief Une boucle for : initialisation, condition, incrément et corps (chacun peut être nul sauf le corps).
	 * @ingroup NKSL
	 */
	struct NkSLForNode : NkSLNode {
			NkSLNode *init = nullptr;
			NkSLNode *condition = nullptr;
			NkSLNode *increment = nullptr;
			NkSLNode *body = nullptr;

			NkSLForNode() : NkSLNode(NkSLNodeKind::NK_STMT_FOR) {
			}
	};

	/**
	 * @brief Une boucle while : condition et corps.
	 * @ingroup NKSL
	 */
	struct NkSLWhileNode : NkSLNode {
			NkSLNode *condition = nullptr;
			NkSLNode *body = nullptr;

			NkSLWhileNode() : NkSLNode(NkSLNodeKind::NK_STMT_WHILE) {
			}
	};

	/**
	 * @brief Une instruction return, avec sa valeur (nulle pour une fonction void).
	 * @ingroup NKSL
	 */
	struct NkSLReturnNode : NkSLNode {
			NkSLNode *value = nullptr;

			NkSLReturnNode() : NkSLNode(NkSLNodeKind::NK_STMT_RETURN) {
			}
	};

	/**
	 * @brief La racine : un programme entier ; ses enfants sont les déclarations globales, dans l'ordre.
	 * @ingroup NKSL
	 * @note Porte aussi la taille de groupe de travail (calcul) et l'usage des requêtes de rayons.
	 */
	struct NkSLProgramNode : NkSLNode {
			NkString filename;
			NkSLStage stage = NkSLStage::NK_VERTEX;
			// children = déclarations globales dans l'ordre

			// Compute : taille de workgroup déclarée via
			//   layout(local_size_x = X, local_size_y = Y, local_size_z = Z) in;
			// Défaut 1,1,1 (ignoré pour les stages non-compute).
			uint32 localSizeX = 1;
			uint32 localSizeY = 1;
			uint32 localSizeZ = 1;
			// (13/11/2026, plan RTX etape 2) le programme emploie accelerationStructure ou rayQuery : seules les cibles
			// GLSL Vulkan et SPIR-V l'acceptent (NkSLCompiler refuse les autres avec un message clair)
			bool usesRayQuery = false;

			NkSLProgramNode() : NkSLNode(NkSLNodeKind::NK_PROGRAM) {
			}
	};

} // namespace nkentseu
