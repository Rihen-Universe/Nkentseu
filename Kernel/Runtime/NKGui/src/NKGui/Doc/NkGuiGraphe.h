// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIGRAPHE_H__
#define __NKENTSEU_NKGUI_NKGUIGRAPHE_H__
// -----------------------------------------------------------------------------
// @File    NkGuiGraphe.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiGraphe.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le graphe nodal d'un document : `behavior "x" graph { node … wire … }`.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-graphe-images.md
 * @ingroup NKGui
 */

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @struct NkGuiGraphReport
		 * @brief Ce qu'une compilation de graphe a produit, et ce qu'elle a refusé.
		 */
		struct NkGuiGraphReport {
				uint32 graphs = 0;	 ///< sections `behavior … graph` rencontrées
				uint32 nodes = 0;	 ///< `node` lus
				uint32 children = 0; ///< liaisons `->` lues
				uint32 compiled = 0; ///< graphes traduits en script
				uint32 rejected = 0; ///< graphes NON exécutés
				/// Chaque refus, avec son nœud et sa cause. ⚠️ Un compte sans nom
				/// envoie chercher dans tout le fichier : c'est la leçon que ce
				/// dépôt a payée sur les débordements de région.
				NkVector<NkString> causes;

				/**
				 * @fn Own
				 * @brief Indique si aucun graphe n'a été refusé.
				 * @return Vrai si `refuses` vaut 0.
				 */
				bool Own() const noexcept {
					return rejected == 0u;
				}
		};

		/**
		 * @fn NkGuiCompileGraph
		 * @brief Compile une section `behavior "nom" graph { … }` en TEXTE DE SCRIPT.
		 *
		 * `slice` est la tranche verbatim entière, `behavior` compris. Rend faux
		 * si ce n'est pas un graphe, ou s'il ne compile pas — et dans le second
		 * cas `rap.causes` dit pourquoi.
		 *
		 * ⚠️ LE NOM DU COMPORTEMENT SORT AUSSI, parce que l'appelant en a besoin
		 *    pour savoir QUEL événement déclenche ce graphe. Le relire ailleurs
		 *    ferait deux analyses de la même ligne.
		 * @param slice La tranche verbatim entière de la section, `behavior` compris.
		 * @param nameOut Reçoit le nom du comportement.
		 * @param eventOut Reçoit l'événement qui déclenche le graphe.
		 * @param scriptOut Reçoit le texte de script compilé.
		 * @param rap Le rapport, complété des comptes et des causes de refus.
		 * @return Faux si la tranche n'est pas un graphe ou si elle ne compile pas (`rap.causes` dit pourquoi).
		 */
		bool NkGuiCompileGraph(NkStringView slice, NkString &nameOut, NkString &eventOut, NkString &scriptOut,
							   NkGuiGraphReport &rap) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#include "NKGui/Doc/NkGuiGraphe.inl"

#endif // __NKENTSEU_NKGUI_NKGUIGRAPHE_H__
