#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexEcart.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// UN CANEVAS MODIFIE SA COPIE DU GRAPHE ; LE DOCUMENT, LUI, NE SE MODIFIE QUE PAR COMMANDES
// (16/12/2026). Cette fonction lit l'ecart entre les deux et l'ecrit en commandes : la souris,
// le clavier et l'IA passent ainsi par la meme porte, la meme annulation, le meme journal.
//
//      graph::NkNodeGraph copie = doc.Graphe();     // ce que la toile edite
//      ... NkCanevasNoeuds(..., copie, etat, ...);
//      if (etat.modifie) {
//          NkTexJouerEcart(doc, copie, rendu);       // UN cran d'annulation
//          copie = doc.Graphe();                     // la copie redevient celle du document
//      }

#include "NKTexture/NkTexDocument.h"

namespace nkentseu {
	namespace textures {

		/// Les commandes qui menent du graphe de `doc` a `copie`. Les noeuds se reconnaissent a leur
		/// identite ; un noeud neuf sans nom, ou dont le nom est pris, en recoit un.
		void NkTexEcart(const NkTexDocument &doc, const graph::NkNodeGraph &copie, NkVector<NkString> &commandes);

		/// Les joue en UN lot. Faux : rien n'a change, ou une commande est refusee (dans `rendu`) ; alors
		/// le document est celui d'avant.
		bool NkTexJouerEcart(NkTexDocument &doc, const graph::NkNodeGraph &copie, NkString &rendu);

		/// CONTRE-EPREUVE des bancs : vrai, les fils coupes ne sont plus ecrits.
		void NkTexMutationEcart(bool actif);

	} // namespace textures
} // namespace nkentseu
