/**
 * @file NkSLSymbolTable.h
 * @brief Table des symboles de l'analyse sémantique NkSL : portées imbriquées, résolution des noms, surcharges.
 * @ingroup NKSL
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSLSYMBOLTABLE_H__
#define __NKENTSEU_NKSL_NKSLSYMBOLTABLE_H__
#include "NKSL/Core/NkSLAST.h"
#include "NKContainers/Associative/NkUnorderedMap.h"

#if defined(Bool)
#undef Bool
#endif

namespace nkentseu {

	// =============================================================================
	// Représentation d'un type résolu (après analyse sémantique)
	// =============================================================================
	/**
	 * @struct NkSLResolvedType
	 * @brief Un type résolu par l'analyse sémantique : type de base, nom de structure, tableau, const, référence.
	 * @ingroup NKSL
	 */
	struct NkSLResolvedType {
			NkSLBaseType base = NkSLBaseType::NK_SLBaseType_Unknown; ///< Type de base.
			NkString typeName;	  ///< nom du struct si base==STRUCT
			uint32 arraySize = 0; ///< 0 = pas tableau
			bool isUnsized = false; ///< Vrai pour un tableau sans taille.
			bool isConst = false; ///< Vrai si le type est constant.
			bool isRef = false; ///< out / inout param

			/**
			 * @fn IsVoid
			 * @brief Indique si le type est void.
			 * @return true pour void.
			 */
			bool IsVoid() const {
				return base == NkSLBaseType::NK_SLBaseType_Void;
			}

			/**
			 * @fn IsScalar
			 * @brief Indique si le type est un scalaire.
			 * @return true pour bool, int, uint, float, double et half ; aussi, à tort, pour les vecteurs ivec, uvec
			 *         et vec (voir la note).
			 * @note DÉFAUT CONNU (24/12/2026) : NkSLBaseType entrelace scalaires et vecteurs (INT, IVEC2..IVEC4,
			 *       UINT, UVEC..., FLOAT, VEC..., DOUBLE) ; la plage BOOL..DOUBLE prend donc aussi ces vecteurs.
			 */
			bool IsScalar() const {
				// NK_SLBaseType_Half est en fin d'enum (additif pur, cf NkSLBaseType) donc hors de
				// la plage BOOL..DOUBLE : case explicite nécessaire.
				return (base >= NkSLBaseType::NK_SLBaseType_Bool && base <= NkSLBaseType::NK_SLBaseType_Double) ||
					   base == NkSLBaseType::NK_SLBaseType_Half;
			}

			/**
			 * @fn IsVector
			 * @brief Indique si le type est un vecteur.
			 * @return true de NK_SLBaseType_Ivec2 à NK_SLBaseType_Dvec4 : les vecteurs, mais aussi, à tort, uint, float
			 * et double.
			 * @note DÉFAUT CONNU (24/12/2026) : même cause que IsScalar, l'énumération entrelace les deux familles.
			 */
			bool IsVector() const {
				return base >= NkSLBaseType::NK_SLBaseType_Ivec2 && base <= NkSLBaseType::NK_SLBaseType_Dvec4;
			}

			/**
			 * @fn IsMatrix
			 * @brief Indique si le type est une matrice.
			 * @return true de NK_SLBaseType_Mat2 à NK_SLBaseType_Dmat4.
			 */
			bool IsMatrix() const {
				return base >= NkSLBaseType::NK_SLBaseType_Mat2 && base <= NkSLBaseType::NK_SLBaseType_Dmat4;
			}

			/**
			 * @fn IsSampler
			 * @brief Indique si le type est un échantillonneur.
			 * @return NkSLTypeIsSampler(base).
			 */
			bool IsSampler() const {
				return NkSLTypeIsSampler(base);
			}

			/**
			 * @fn IsImage
			 * @brief Indique si le type est une image de stockage.
			 * @return NkSLTypeIsImage(base).
			 */
			bool IsImage() const {
				return NkSLTypeIsImage(base);
			}

			/**
			 * @fn IsNumeric
			 * @brief Indique si le type est numérique.
			 * @return true pour un scalaire, un vecteur ou une matrice.
			 */
			bool IsNumeric() const {
				return IsScalar() || IsVector() || IsMatrix();
			}

			/**
			 * @fn IsFloat
			 * @brief Indique si le type est réel simple précision (ou half).
			 * @return true pour float, half, vec2 à vec4 et toutes les matrices.
			 */
			bool IsFloat() const {
				return base == NkSLBaseType::NK_SLBaseType_Float || base == NkSLBaseType::NK_SLBaseType_Half ||
					   (base >= NkSLBaseType::NK_SLBaseType_Vec2 && base <= NkSLBaseType::NK_SLBaseType_Vec4) ||
					   IsMatrix();
			}

			/**
			 * @fn ComponentCount
			 * @brief Le nombre de composantes scalaires.
			 * @return 1 pour un scalaire, 2 à 4 pour un vecteur, 4, 9 ou 16 pour mat2, mat3, mat4 ; 0 pour les autres
			 *         types (matrices rectangulaires et doubles comprises).
			 */
			uint32 ComponentCount() const;

			/**
			 * @fn ScalarBase
			 * @brief Le type scalaire sous-jacent (vec3 donne float, ivec2 donne int).
			 * @return Le scalaire des vecteurs et des matrices carrées ; le type lui-même pour un scalaire ou un autre
			 *         type (matrices rectangulaires comprises).
			 */
			NkSLBaseType ScalarBase() const;

			/**
			 * @fn operator==
			 * @brief Compare deux types résolus.
			 * @param o L'autre type.
			 * @return true si base, typeName et arraySize sont égaux (const et référence ne comptent pas).
			 */
			bool operator==(const NkSLResolvedType &o) const {
				return base == o.base && typeName == o.typeName && arraySize == o.arraySize;
			}

			/**
			 * @fn operator!=
			 * @brief Compare deux types résolus.
			 * @param o L'autre type.
			 * @return La négation de operator==.
			 */
			bool operator!=(const NkSLResolvedType &o) const {
				return !(*this == o);
			}

			/**
			 * @fn Void
			 * @brief Fabrique le type void.
			 * @return Le type résolu void.
			 */
			static NkSLResolvedType Void() {
				return {NkSLBaseType::NK_SLBaseType_Void};
			}

			/**
			 * @fn Bool
			 * @brief Fabrique le type bool.
			 * @return Le type résolu bool.
			 */
			static NkSLResolvedType Bool() {
				return {NkSLBaseType::NK_SLBaseType_Bool};
			}

			/**
			 * @fn Int
			 * @brief Fabrique le type int.
			 * @return Le type résolu int.
			 */
			static NkSLResolvedType Int() {
				return {NkSLBaseType::NK_SLBaseType_Int};
			}

			/**
			 * @fn UInt
			 * @brief Fabrique le type uint.
			 * @return Le type résolu uint.
			 */
			static NkSLResolvedType UInt() {
				return {NkSLBaseType::NK_SLBaseType_Uint};
			}

			/**
			 * @fn Float
			 * @brief Fabrique le type float.
			 * @return Le type résolu float.
			 */
			static NkSLResolvedType Float() {
				return {NkSLBaseType::NK_SLBaseType_Float};
			}

			/**
			 * @fn Vec2
			 * @brief Fabrique le type vec2.
			 * @return Le type résolu vec2.
			 */
			static NkSLResolvedType Vec2() {
				return {NkSLBaseType::NK_SLBaseType_Vec2};
			}

			/**
			 * @fn Vec3
			 * @brief Fabrique le type vec3.
			 * @return Le type résolu vec3.
			 */
			static NkSLResolvedType Vec3() {
				return {NkSLBaseType::NK_SLBaseType_Vec3};
			}

			/**
			 * @fn Vec4
			 * @brief Fabrique le type vec4.
			 * @return Le type résolu vec4.
			 */
			static NkSLResolvedType Vec4() {
				return {NkSLBaseType::NK_SLBaseType_Vec4};
			}

			/**
			 * @fn Mat3
			 * @brief Fabrique le type mat3.
			 * @return Le type résolu mat3.
			 */
			static NkSLResolvedType Mat3() {
				return {NkSLBaseType::NK_SLBaseType_Mat3};
			}

			/**
			 * @fn Mat4
			 * @brief Fabrique le type mat4.
			 * @return Le type résolu mat4.
			 */
			static NkSLResolvedType Mat4() {
				return {NkSLBaseType::NK_SLBaseType_Mat4};
			}

			/**
			 * @fn FromNode
			 * @brief Résout un nœud de type de l'arbre.
			 * @param t Le nœud ; nul : void.
			 * @return Le type : base, nom de structure, taille de tableau et tableau non borné recopiés du nœud.
			 */
			static NkSLResolvedType FromNode(NkSLTypeNode *t);
	};

	// =============================================================================
	// Entrée dans la table des symboles
	// =============================================================================
	/**
	 * @enum NkSLSymbolKind
	 * @brief La sorte d'un symbole : variable, fonction, type de structure, paramètre, variable ou fonction intégrée.
	 * @ingroup NKSL
	 */
	enum class NkSLSymbolKind : uint32 {
		NK_SLSymbolKind_Variable, ///< Variable.
		NK_SLSymbolKind_Function, ///< Fonction.
		NK_SLSymbolKind_Struct_Type, ///< Type structure.
		NK_SLSymbolKind_Parameter, ///< Paramètre de fonction.
		NK_SLSymbolKind_Builtin_Var, ///< Variable intégrée.
		NK_SLSymbolKind_Builtin_Func, ///< Fonction intégrée.
	};

	/**
	 * @struct NkSLFunctionOverload
	 * @brief Une surcharge de fonction : types des paramètres, type rendu, déclaration (nulle pour une intégrée).
	 * @ingroup NKSL
	 */
	struct NkSLFunctionOverload {
			NkVector<NkSLResolvedType> paramTypes; ///< Types des paramètres.
			NkSLResolvedType returnType; ///< Type de retour.
			NkSLFunctionDeclNode *decl = nullptr; ///< nullptr pour les builtins
			bool isBuiltin = false; ///< Vrai pour une fonction intégrée.
	};

	/**
	 * @struct NkSLSymbol
	 * @brief Une entrée de la table : nom, sorte, type (variable) ou surcharges (fonction), déclaration et ligne.
	 * @ingroup NKSL
	 */
	struct NkSLSymbol {
			NkString name; ///< Nom du symbole.
			NkSLSymbolKind kind = NkSLSymbolKind::NK_SLSymbolKind_Variable; ///< Genre du symbole.
			NkSLResolvedType type;					  ///< pour variables/params
			NkVector<NkSLFunctionOverload> overloads; ///< pour fonctions
			NkSLStructDeclNode *structDecl = nullptr; ///< Déclaration de la structure, pour un type structure.
			NkSLVarDeclNode *varDecl = nullptr; ///< Déclaration de la variable, pour une variable.
			uint32 line = 0; ///< Ligne de la déclaration.
	};

	// =============================================================================
	// Scope (portée)
	// =============================================================================
	/**
	 * @struct NkSLScope
	 * @brief Une portée : ses symboles, sa portée parente, et si elle ouvre une fonction ou une boucle.
	 * @ingroup NKSL
	 */
	struct NkSLScope {
			NkUnorderedMap<NkString, NkSLSymbol> symbols; ///< Symboles de la portée, par nom.
			NkSLScope *parent = nullptr; ///< Portée englobante ; nullptr pour la portée globale.
			NkSLResolvedType returnType; ///< type retour de la fonction courante
			bool isFunction = false; ///< Vrai pour la portée d'une fonction.
			bool isLoop = false; ///< Vrai pour la portée d'une boucle.

			/**
			 * @fn Find
			 * @brief Cherche un nom dans cette portée, puis dans les portées parentes.
			 * @param name Le nom cherché.
			 * @return Le symbole le plus proche, ou nullptr.
			 */
			NkSLSymbol *Find(const NkString &name);
			/**
			 * @fn Define
			 * @brief Définit un symbole dans cette portée (copié).
			 * @param sym Le symbole, rangé sous sym.name.
			 * @return false si le nom existe déjà dans CETTE portée (rien n'est changé) ; masquer un nom parent est
			 *         permis.
			 */
			bool Define(const NkSLSymbol &sym);
			/**
			 * @fn Has
			 * @brief Indique si un nom est défini dans cette portée seule (sans les parentes).
			 * @param name Le nom cherché.
			 * @return true s'il y est.
			 */
			bool Has(const NkString &name) const;
	};

	// =============================================================================
	// Table des symboles complète
	// =============================================================================
	/**
	 * @class NkSLSymbolTable
	 * @brief La table des symboles complète : une pile de portées, la portée globale avec les intégrés GLSL.
	 * @ingroup NKSL
	 * @note Les portées sont allouées par new et gardées dans mScopes ; aucun destructeur ne les libère
	 *       aujourd'hui (fuite à chaque table, relevée le 24/12/2026).
	 */
	class NkSLSymbolTable {
		public:
			/**
			 * @brief Crée la portée globale et y enregistre les variables et fonctions intégrées.
			 */
			NkSLSymbolTable();

			/**
			 * @fn PushScope
			 * @brief Ouvre une portée fille de la portée courante, qui devient la courante.
			 * @param isFunction true pour le corps d'une fonction (borne IsInLoop et CurrentReturnType).
			 * @param isLoop     true pour le corps d'une boucle (break et continue y sont permis).
			 * @param returnType Le type rendu par la fonction, si isFunction.
			 */
			void PushScope(bool isFunction = false, bool isLoop = false,
						   NkSLResolvedType returnType = NkSLResolvedType::Void());
			/**
			 * @fn PopScope
			 * @brief Ferme la portée courante : sa parente redevient la courante ; sans effet sur la portée globale.
			 */
			void PopScope();

			/**
			 * @fn CurrentScope
			 * @brief La portée courante.
			 * @return La portée ouverte en dernier (la globale au départ).
			 */
			NkSLScope *CurrentScope() {
				return mCurrent;
			}

			/**
			 * @fn Define
			 * @brief Définit un symbole dans la portée courante.
			 * @param sym Le symbole (copié).
			 * @return false si le nom existe déjà dans la portée courante.
			 */
			bool Define(const NkSLSymbol &sym);

			/**
			 * @fn Resolve
			 * @brief Résout un nom, de la portée courante vers la globale.
			 * @param name Le nom cherché.
			 * @return Le symbole le plus proche, ou nullptr.
			 */
			NkSLSymbol *Resolve(const NkString &name);

			/**
			 * @fn ResolveFunction
			 * @brief Choisit la surcharge d'une fonction qui convient à des arguments.
			 * @param name     Le nom de la fonction (utilisateur ou intégrée).
			 * @param argTypes Les types des arguments, dans l'ordre.
			 * @return La surcharge de même arité qui demande le moins de conversions implicites (une correspondance
			 *         exacte gagne) ; pour une intégrée sans correspondance, la première surcharge si tous les
			 *         arguments sont numériques ou des échantillonneurs (fonctions génériques genType) ; sinon nullptr.
			 */
			const NkSLFunctionOverload *ResolveFunction(const NkString &name,
														const NkVector<NkSLResolvedType> &argTypes);

			/**
			 * @fn IsInLoop
			 * @brief Indique si la portée courante est dans une boucle (break et continue permis).
			 * @return true si une portée de boucle est rencontrée avant la portée de la fonction.
			 */
			bool IsInLoop() const;
			/**
			 * @fn CurrentReturnType
			 * @brief Le type rendu par la fonction en cours.
			 * @return Le type de la portée de fonction la plus proche ; void hors de toute fonction.
			 */
			NkSLResolvedType CurrentReturnType() const;
			/**
			 * @fn IsInFunction
			 * @brief Indique si la portée courante est dans le corps d'une fonction.
			 * @return true si une portée de fonction l'englobe.
			 */
			bool IsInFunction() const;

			/**
			 * @fn IsAssignable
			 * @brief Indique si une valeur d'un type peut être affectée à un autre (opérateurs, affectations, appels).
			 * @param from Le type de la valeur.
			 * @param to   Le type de la destination.
			 * @return true si les types sont égaux ou si la conversion implicite existe.
			 */
			static bool IsAssignable(const NkSLResolvedType &from, const NkSLResolvedType &to);
			/**
			 * @fn IsImplicitlyConvertible
			 * @brief Indique si une conversion implicite existe.
			 * @param from Le type de départ.
			 * @param to   Le type d'arrivée.
			 * @return true pour int vers float, uint ou double, float vers double, ivecN vers vecN (même N) ;
			 *         false pour tout le reste (types égaux compris).
			 */
			static bool IsImplicitlyConvertible(const NkSLResolvedType &from, const NkSLResolvedType &to);
			/**
			 * @fn BinaryResultType
			 * @brief Le type du résultat d'une opération binaire (vec3 * float donne vec3, etc.).
			 * @param op  L'opérateur, en texte (« + », « * », « == », « && »...).
			 * @param lhs Le type de l'opérande gauche.
			 * @param rhs Le type de l'opérande droit.
			 * @return bool pour une comparaison ou un opérateur logique ; sinon le type commun : égal, vecteur ou
			 *         matrice face à un scalaire, mat × vec et mat × mat pour mat3 et mat4, puis la conversion
			 *         implicite ; à défaut, lhs.
			 * @note DÉFAUT CONNU (24/12/2026) : le test des comparaisons contient `op >= "<="`, une comparaison de
			 *       chaînes : « ^ », « | », « >> » sont aussi typés bool.
			 */
			static NkSLResolvedType BinaryResultType(const NkString &op, const NkSLResolvedType &lhs,
													 const NkSLResolvedType &rhs);
			/**
			 * @fn VectorSize
			 * @brief Le nombre de composantes d'un type vecteur.
			 * @param t Le type.
			 * @return 2, 3 ou 4 pour un vecteur ; 1 pour tout autre type.
			 */
			static uint32 VectorSize(NkSLBaseType t);

		private:
			void RegisterBuiltins();
			void RegisterBuiltinFunctions();
			void RegisterBuiltinVars();

			NkSLScope *mCurrent = nullptr;
			NkVector<NkSLScope *> mScopes; // ownership
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLSYMBOLTABLE_H__
