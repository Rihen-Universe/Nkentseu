/**
 * @file NkTexDiff.h
 * @brief UN CANEVAS MODIFIE SA COPIE DU GRAPHE ; LE DOCUMENT, LUI, NE SE MODIFIE QUE PAR COMMANDES
 *        (16/12/2026). Cette fonction lit l'ecart entre les deux et l'ecrit en commandes : la souris,
 *        le clavier et l'IA passent ainsi par la meme porte, la meme annulation, le meme journal.
 * @details graph::NkNodeGraph copie = doc.Graphe();     // ce que la toile edite
 *          ... NkCanevasNoeuds(..., copie, etat, ...);
 *          if (etat.modifie) {
 *              NkTexApplyDiff(doc, copie, rendu);       // UN cran d'annulation
 *              copie = doc.Graphe();                     // la copie redevient celle du document
 *          }
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXDIFF_H__
#define __NKENTSEU_NKGRAPH_NKTEXDIFF_H__

#include "NKTexture/NkTexDocument.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @fn NkTexDiff
		 * @brief Les commandes qui menent du graphe de `doc` a `copy`.
		 * @param doc Le document, dans son etat actuel.
		 * @param copy La copie du graphe editee par la toile.
		 * @param commands Recoit les commandes, une par ligne de texte (videe d'abord).
		 * @note Les noeuds se reconnaissent a leur identite ET a leur type ; un noeud neuf sans nom, ou dont le
		 *       nom est pris, en recoit un.
		 * @ingroup NKTexture
		 */
		void NkTexDiff(const NkTexDocument &doc, const graph::NkNodeGraph &copy, NkVector<NkString> &commands);

		/**
		 * @fn NkTexApplyDiff
		 * @brief Joue en UN lot (un seul cran d'annulation) les commandes qui menent du document a `copy`.
		 * @param doc Le document a modifier.
		 * @param copy La copie du graphe editee par la toile.
		 * @param render Recoit la raison d'un refus.
		 * @return Faux si rien n'a change, ou si une commande est refusee : le document est alors celui d'avant.
		 * @ingroup NKTexture
		 */
		bool NkTexApplyDiff(NkTexDocument &doc, const graph::NkNodeGraph &copy, NkString &render);

		/**
		 * @fn NkTexMutationDiff
		 * @brief CONTRE-EPREUVE des bancs : les fils coupes ne sont plus ecrits.
		 * @param active Vrai pour casser volontairement l'ecart, faux pour le comportement normal.
		 * @ingroup NKTexture
		 */
		void NkTexMutationDiff(bool active);

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXDIFF_H__
