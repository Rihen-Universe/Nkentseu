/**
 * @file NkSLCodeGenBytecode.h
 * @brief Générateur de bytecode : arbre syntaxique NkSL vers NkSLByteProgram.
 * @ingroup NKSL
 *
 *          Compile la fonction d'entrée d'un étage en bytecode à registres, exécuté par NkSLVM (rendu logiciel).
 *          Couvre : littéraux, identifiants (entrée, sortie, uniforme, local), swizzles et accès aux membres d'un bloc
 *          d'uniformes, constructeurs vecN et matN, arithmétique, fonctions intégrées (normalize, dot, mix, clamp, pow,
 *          texture...), if, for, return ; les fonctions de l'utilisateur sont recopiées au site d'appel.
 *
 *          Convention des entrées et sorties (celle de NkSLByteProgram) :
 *            - inputs : attributs (sommets) ou variables interpolées (fragments), décalage en FLOAT par location ;
 *            - outputs : position et variables interpolées (sommets) ou fragColor (fragments), décalage en FLOAT ;
 *            - uniforms : membres du premier bloc d'uniformes, décalage en octets std140 (mat4, vec4, float serrés) ;
 *            - samplers : par liaison (comme la réflexion).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSLCODEGENBYTECODE_H__
#define __NKENTSEU_NKSL_NKSLCODEGENBYTECODE_H__
#include "NKSL/Core/NkSLAST.h"
#include "NKSL/VM/NkSLByteCode.h"

namespace nkentseu {

	/**
	 * @class NkSLCodeGenBytecode
	 * @brief Traduit l'arbre syntaxique d'un étage en programme de bytecode pour NkSLVM.
	 * @ingroup NKSL
	 */
	class NkSLCodeGenBytecode {
		public:
			/**
			 * @fn Generate
			 * @brief Compile la fonction d'entrée d'un étage en bytecode.
			 * @param ast    L'arbre syntaxique du programme (lu, non libéré).
			 * @param stage  L'étage à compiler : la fonction marquée comme entrée, sinon la fonction main.
			 * @param out    Le programme produit : les instructions et constantes s'y ajoutent, le passer vide.
			 * @param errors Les erreurs s'y ajoutent (la liste n'est pas vidée).
			 * @return true si errors est vide à la fin ; false si la fonction d'entrée manque ou si une erreur a
			 *         été relevée (y compris une erreur déjà présente dans errors à l'appel).
			 */
			bool Generate(NkSLProgramNode *ast, NkSLStage stage, NkSLByteProgram &out,
						  NkVector<NkSLCompileError> &errors);

		private:
			// ── Catégories de symboles ───────────────────────────────────────────
			enum class SymKind : uint8 {
				NK_SymKind_Input,
				NK_SymKind_Output,
				NK_SymKind_Uniform,
				NK_SymKind_Local,
				NK_SymKind_Sampler,
				NK_SymKind_UBO_Instance
			};

			struct Sym {
					SymKind kind;
					NkSLBaseType type = NkSLBaseType::NK_SLBaseType_Float;
					uint32 offset = 0; // float-offset (in/out) ou byteOffset (uniform) ou sampler idx
					uint16 reg = 0;	   // registre (local)
					uint8 count = 1;
					bool isShadow = false;
					uint16 block = 0; // multi-UBO : index de bloc UBO (pour NK_SLOp_Op_Load_Uni.c)
			};

			// Table de symboles LINÉAIRE (petit nombre de symboles par shader). Évite
			// le bug de rehash de NkUnorderedMap (Find peut renvoyer null après insert).
			struct SymTable {
					NkVector<NkString> names;
					NkVector<Sym> syms;

					/**
					 * @fn operator[]
					 * @brief Le symbole d'un nom, créé vide s'il n'existe pas.
					 * @param n Le nom cherché.
					 * @return Le symbole ; parcours à rebours : la liaison la plus récente (paramètre ou local d'une
					 *         fonction recopiée) masque l'extérieure.
					 */
					Sym &operator[](const NkString &n) {
						for (usize i = names.Size(); i-- > 0;)
							if (names[i] == n)
								return syms[i];
						names.PushBack(n);
						syms.PushBack(Sym{});
						return syms[syms.Size() - 1];
					}

					/**
					 * @fn Find
					 * @brief Cherche un symbole sans le créer.
					 * @param n Le nom cherché.
					 * @return La liaison la plus récente de ce nom, ou nullptr ; le pointeur vaut jusqu'au prochain
					 * ajout.
					 */
					Sym *Find(const NkString &n) {
						for (usize i = names.Size(); i-- > 0;)
							if (names[i] == n)
								return &syms[i];
						return nullptr;
					}

					/**
					 * @fn Push
					 * @brief Ajoute toujours une liaison, même si le nom existe (nouvelle portée).
					 * @param n Le nom.
					 * @param s Le symbole lié.
					 */
					void Push(const NkString &n, const Sym &s) {
						names.PushBack(n);
						syms.PushBack(s);
					} // toujours ajouter (scope)

					/**
					 * @fn Size
					 * @brief Le nombre de liaisons, à garder pour fermer une portée avec Truncate.
					 * @return Le nombre de liaisons.
					 */
					usize Size() const {
						return names.Size();
					}

					/**
					 * @fn Truncate
					 * @brief Ferme une portée : retire les liaisons ajoutées depuis.
					 * @param sz La taille gardée (valeur de Size() à l'ouverture de la portée).
					 */
					void Truncate(usize sz) {
						while (names.Size() > sz) {
							names.PopBack();
							syms.PopBack();
						}
					}

					/**
					 * @fn Clear
					 * @brief Retire toutes les liaisons.
					 */
					void Clear() {
						names.Clear();
						syms.Clear();
					}
			};

			// ── Inlining des fonctions utilisateur (E4) ──────────────────────────
			struct InlineFrame {
					uint16 resultReg = 0;
					NkVector<int32> retJumps;
			};

			NkVector<NkSLFunctionDeclNode *> mFuncs; // fonctions utilisateur (hors entrée)
			NkVector<InlineFrame> mInline;			 // pile d'inlines actifs (pour return)
			NkSLFunctionDeclNode *FindFunc(const NkString &name);

			// ── État de génération ───────────────────────────────────────────────
			NkSLByteProgram *mProg = nullptr;
			NkVector<NkSLCompileError> *mErr = nullptr;
			SymTable mSyms;
			uint16 mNextReg = 0;
			NkString mUboInstance; // nom de l'instance UBO (ex "ubo")

			// ── Helpers ──────────────────────────────────────────────────────────
			uint16 AllocReg();
			int32 AddConst(const NkSLValue &v);
			void Emit(NkSLOp op, uint16 a = 0, uint16 b = 0, uint16 c = 0, int32 imm = 0, uint8 aux = 0);
			void Error(uint32 line, const NkString &msg);

			void CollectSymbols(NkSLProgramNode *ast, NkSLStage stage);
			NkSLFunctionDeclNode *FindEntry(NkSLProgramNode *ast, NkSLStage stage);

			// Génère une EXPRESSION -> retourne le registre résultat. *outCount = composantes.
			uint16 GenExpr(NkSLNode *n, uint8 *outCount);
			// Génère un STATEMENT.
			void GenStmt(NkSLNode *n);
			// Assignation (lhs = rhs) avec gestion swizzle / output / local.
			void GenAssign(NkSLNode *lhs, uint16 rhsReg, uint8 rhsCount);

			// Swizzle "xyzw" -> masque ; -1 si invalide.
			static int32 ParseSwizzle(const NkString &s);
			// Builtin NkSL -> opcode ; NK_SLOp_Op_Nop si inconnu.
			static NkSLOp BuiltinOp(const NkString &name);
			// Constructeur vecN/matN -> count cible ; 0 si pas un constructeur.
			static uint8 ConstructorCount(const NkString &name);
			static NkSLBaseType TypeFromCtor(const NkString &name);
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLCODEGENBYTECODE_H__
