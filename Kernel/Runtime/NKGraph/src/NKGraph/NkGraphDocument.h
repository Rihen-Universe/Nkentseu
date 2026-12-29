// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKGRAPHDOCUMENT_H__
#define __NKENTSEU_NKGRAPH_NKGRAPHDOCUMENT_H__
// -----------------------------------------------------------------------------
// @File    NkGraphDocument.h
// @Brief   Document multi-graphes : sous-graphes reutilisables et PLAN APLATI.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// Le pourquoi (un document plutot qu'un graphe qui en contient d'autres, les
// trois cles de structure, le plan aplati) est dans le manuel :
// Docs/reference/fr/NKGraph/NkGraphDocument.md (deplace le 24/12/2026).
// -----------------------------------------------------------------------------

#include "NKGraph/NkNodeGraph.h"

namespace nkentseu {
	namespace graph {

		/**
		 * @brief Type du noeud d'INSTANCE : il appelle le graphe nomme dans son champ `subgraph`.
		 * @ingroup NKGraph
		 */
		static const char *const NK_NODE_INSTANCE = "graph.instance";
		/**
		 * @brief Type du noeud d'ENTREE d'un groupe : sa frontiere interieure, cote entrees.
		 * @ingroup NKGraph
		 */
		static const char *const NK_NODE_GROUP_IN = "graph.entree";
		/**
		 * @brief Type du noeud de SORTIE d'un groupe : sa frontiere interieure, cote sorties.
		 * @ingroup NKGraph
		 */
		static const char *const NK_NODE_GROUP_OUT = "graph.sortie";

		/**
		 * @brief Source d'une entree NON CONNECTEE dans un plan aplati.
		 * @note Ce n'est pas 0 : 0 est l'index valide de la premiere etape, et une
		 *       sentinelle a 0 ferait lire sa sortie a chaque entree libre.
		 * @ingroup NKGraph
		 */
		static const uint32 NK_EVAL_NO_SOURCE = 0xFFFFFFFFu;

		/**
		 * @struct NkEvalInput
		 * @brief Une entree d'une etape du plan : d'ou vient sa valeur.
		 * @note `srcStep` vaut NK_EVAL_NO_SOURCE pour une entree libre.
		 * @ingroup NKGraph
		 */
		struct NkEvalInput {
				int32 dstSocket = -1;				///< index du socket d'entree, sur le noeud de l'etape
				uint32 srcStep = NK_EVAL_NO_SOURCE; ///< index dans NkEvalPlan::steps
				int32 srcSocket = -1;				///< index du socket de sortie, sur le noeud source
		};

		/**
		 * @struct NkEvalStep
		 * @brief Une etape du plan aplati : un noeud d'un graphe du document, et ses entrees resolues.
		 * @ingroup NKGraph
		 */
		struct NkEvalStep {
				uint32 graph = 0;				 ///< index du graphe d'origine dans le document
				NkNodeId node = NK_NODE_INVALID; ///< identifiant du noeud dans ce graphe
				uint32 depth = 0;				 ///< profondeur d'imbrication (0 = graphe racine)
				NkString path;					 ///< chemin d'instanciation, pour les messages d'erreur
				NkVector<NkEvalInput> inputs;	 ///< une entree par socket d'entree branche ou libre
		};

		/**
		 * @struct NkEvalPlan
		 * @brief Le plan aplati : la liste lineaire des etapes, dans l'ordre d'evaluation.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKGraph/document_et_plan.cpp
		 * @ingroup NKGraph
		 */
		struct NkEvalPlan {
				NkVector<NkEvalStep> steps; ///< les etapes, chaque source avant ceux qui la lisent
				/** @brief Rempli en cas d'echec : QUEL socket, DANS QUEL groupe. */
				NkString errorDetail;

				/**
				 * @fn Clear
				 * @brief Vide les etapes et le message d'erreur.
				 */
				void Clear() {
					steps.Clear();
					errorDetail = NkString("");
				}

				/**
				 * @fn Size
				 * @brief Le nombre d'etapes du plan.
				 * @return La taille de `steps`.
				 */
				uint32 Size() const {
					return (uint32)steps.Size();
				}
		};

		/**
		 * @enum NkPlanError
		 * @brief Le resultat de NkGraphDocument::BuildPlan.
		 * @ingroup NKGraph
		 */
		enum class NkPlanError : uint8 {
			NK_PlanError_OK = 0,			 ///< le plan est construit
			NK_PlanError_Empty_Document,	 ///< aucun graphe, ou racine hors du document
			NK_PlanError_Unknown_Subgraph,	 ///< un noeud d'instance nomme un graphe absent
			NK_PlanError_Recursive_Subgraph, ///< un groupe s'instancie lui-meme, direct ou non
			NK_PlanError_Cycle,				 ///< cycle a l'interieur d'un graphe
			NK_PlanError_Too_Deep,			 ///< plus de 32 niveaux d'instances imbriquees
			/** @brief Les sockets du noeud d'instance ne correspondent plus a l'interface du groupe
			 *  (nom absent, en trop, ou type different). */
			NK_PlanError_Interface_Mismatch,
		};

		/**
		 * @fn NkPlanErrorName
		 * @brief Le nom court d'une erreur de plan, pour les messages.
		 * @param e L'erreur a nommer.
		 * @return Une chaine constante (« ok », « cycle », « interface-incompatible »...), « ? » si inconnue.
		 * @ingroup NKGraph
		 */
		const char *NkPlanErrorName(NkPlanError e);

		/**
		 * @class NkGraphDocument
		 * @brief Un document de plusieurs graphes nommes : des sous-graphes reutilisables et instancies.
		 * @note Le detail (frontieres, plan aplati, format) : Docs/reference/fr/NKGraph/NkGraphDocument.md.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKGraph/document_et_plan.cpp
		 * @ingroup NKGraph
		 */
		class NkGraphDocument {
			public:
				/**
				 * @fn AddGraph
				 * @brief Ajoute un graphe vide sous ce nom, ou rend celui qui le porte deja.
				 * @param name Le nom du graphe (nul est lu comme vide).
				 * @return L'index du graphe dans le document.
				 */
				uint32 AddGraph(const char *name);
				/**
				 * @fn FindGraph
				 * @brief Cherche un graphe par son nom.
				 * @param name Le nom cherche.
				 * @return Son index, ou -1 s'il n'existe pas.
				 */
				int32 FindGraph(const char *name) const;

				/**
				 * @fn GraphCount
				 * @brief Le nombre de graphes du document.
				 * @return Le nombre de graphes.
				 */
				uint32 GraphCount() const {
					return (uint32)mGraphs.Size();
				}

				/**
				 * @fn GraphAt
				 * @brief Le graphe a cet index, modifiable.
				 * @param i Index du graphe, inferieur a GraphCount() (non verifie).
				 * @return Une reference sur le graphe.
				 */
				NkNodeGraph &GraphAt(uint32 i) {
					return mGraphs[i];
				}

				/**
				 * @fn GraphAt
				 * @brief Le graphe a cet index, en lecture.
				 * @param i Index du graphe, inferieur a GraphCount() (non verifie).
				 * @return Une reference constante sur le graphe.
				 */
				const NkNodeGraph &GraphAt(uint32 i) const {
					return mGraphs[i];
				}

				/**
				 * @fn GraphName
				 * @brief Le nom du graphe a cet index.
				 * @param i Index du graphe, inferieur a GraphCount() (non verifie).
				 * @return Son nom.
				 */
				const NkString &GraphName(uint32 i) const {
					return mNames[i];
				}

				/**
				 * @fn SetRoot
				 * @brief Choisit le graphe racine, celui que BuildPlan aplatit.
				 * @param i Index du graphe racine.
				 */
				void SetRoot(uint32 i) {
					mRoot = i;
				}

				/**
				 * @fn Root
				 * @brief L'index du graphe racine.
				 * @return L'index choisi par SetRoot (0 par defaut).
				 */
				uint32 Root() const {
					return mRoot;
				}

				/**
				 * @fn BuildPlan
				 * @brief Aplatit le document depuis la racine : instances et frontieres disparaissent.
				 * @param out Le plan rendu ; vide en cas d'echec, avec `errorDetail` rempli.
				 * @return NkPlanError::NK_PlanError_OK, ou la raison de l'echec.
				 * @note Chaque entree pointe directement sur l'etape qui produit sa valeur, meme trois groupes plus
				 * loin.
				 */
				NkPlanError BuildPlan(NkEvalPlan &out) const;

				/**
				 * @fn Serialize
				 * @brief Ecrit le document en texte : `nkgraphdoc 1`, la racine, puis chaque graphe au format
				 * `.nkgraph`.
				 * @param out Le texte rendu (remplace).
				 */
				void Serialize(NkString &out) const;
				/**
				 * @fn Deserialize
				 * @brief Vide le document, puis relit un texte ecrit par Serialize.
				 * @param text Le texte a lire.
				 * @return Faux seulement si `text` est nul ou ne commence pas par `nkgraphdoc`.
				 * @note Un graphe interieur mal forme reste VIDE et le document rend pourtant vrai.
				 */
				bool Deserialize(const char *text);
				/**
				 * @fn Clear
				 * @brief Retire tous les graphes et remet la racine a 0.
				 */
				void Clear();

			private:
				NkVector<NkNodeGraph> mGraphs;
				NkVector<NkString> mNames;
				uint32 mRoot = 0;
		};

	} // namespace graph
} // namespace nkentseu

#include "NKGraph/NkGraphDocument.inl"

#endif // __NKENTSEU_NKGRAPH_NKGRAPHDOCUMENT_H__
