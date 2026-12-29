#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXSETTINGS_H__
#define __NKENTSEU_NKGRAPH_NKTEXSETTINGS_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexSettings.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES REGLAGES D'UN NOEUD, VUS PAR QUELQU'UN (16/12/2026). Rodolf : « sur les noeud actuelle je ne vois pas
// comment modifier leurs proprieter ».
//   - leur groupe, leur unite, leur nom lisible : des donnees, les memes pour l'ecran et pour l'assistant ;
//   - LA PRISE D'IMAGE : un nombre peut venir d'une image. Le noir de l'image vaut `black`, son blanc vaut `white`.
//     L'entree s'ajoute au noeud APRES ses sorties : le rang des anciennes prises ne bouge pas ;
//   - LE REGLAGE DE LA MATIERE : un reglage choisi pour se regler sans ouvrir son noeud.

#include "NKTexture/NkTexGraph.h"

namespace nkentseu {
	namespace textures {

		/** @brief Propriete d'un noeud : ses prises d'image ouvertes, « joint 0 0.1; phase 0 1 ». */
		static const char *const NK_TP_SOCKETS = "prises";
		/** @brief Propriete d'un noeud : ses reglages montres dans ceux de la matiere, « colonnes Colonnes du mur;
		 * joint Joint ». */
		static const char *const NK_TP_EXPOSED = "exposes";

		/**
		 * @enum NkTexFamily
		 * @brief Le groupe d'un reglage dans le panneau : forme, hasard, couleur, nombre.
		 * @ingroup NKTexture
		 */
		enum class NkTexFamily : uint8 {
			NK_TexFamily_Shape = 0,
			NK_TexFamily_Random,
			NK_TexFamily_Color,
			NK_TexFamily_Number
		};
		/**
		 * @fn NkTexFamilyOf
		 * @brief Le groupe d'un reglage, tire de son genre et de son nom.
		 * @param r Le reglage du catalogue.
		 * @return NK_TexFamily_Color (couleur, rampe, saturation...), NK_TexFamily_Random (graine, desordre, usure, «
		 * _alea »...), sinon NK_TexFamily_Shape.
		 * @ingroup NKTexture
		 */
		NkTexFamily NkTexFamilyOf(const NkTexSetting &r);
		/**
		 * @fn NkTexFamilyName
		 * @brief Le nom affiche d'un groupe de reglages.
		 * @param f Le groupe.
		 * @return Une chaine constante.
		 * @ingroup NKTexture
		 */
		const char *NkTexFamilyName(NkTexFamily f);
		/**
		 * @fn NkTexUnit
		 * @brief L'unite d'un reglage : « ° », « mm », « tuile » (une fraction de la tuile), ou rien.
		 * @param r Le reglage.
		 * @return Une chaine constante, vide s'il n'a pas d'unite.
		 * @ingroup NKTexture
		 */
		const char *NkTexUnit(const NkTexSetting &r);
		/**
		 * @fn NkTexDisplay
		 * @brief Une cle telle qu'on la LIT (« echelle_x » : « échelle x »), accents compris.
		 * @param key La cle du reglage.
		 * @return Le texte a afficher.
		 * @ingroup NKTexture
		 */
		NkString NkTexDisplay(const char *key);
		/**
		 * @fn NkTexIsNumber
		 * @brief Dit si un reglage est un nombre, donc s'il peut recevoir une image.
		 * @param r Le reglage.
		 * @return Vrai pour un reel ou un entier qui n'appartient pas a un calque.
		 * @ingroup NKTexture
		 */
		bool NkTexIsNumber(const NkTexSetting &r);
		/**
		 * @fn NkTexMainOnes
		 * @brief Les reglages qu'on montre SUR le noeud, au plus trois : les premiers du catalogue.
		 * @param n La nature du noeud.
		 * @param out Recoit les rangs de ces reglages dans `n.reglages`.
		 * @return Leur nombre (0 a 3) ; les textes et les reglages de calque ne comptent pas.
		 * @ingroup NKTexture
		 */
		uint32 NkTexMainOnes(const NkTexKind &n, uint32 out[3]);
		/**
		 * @fn NkTexSeenSettings
		 * @brief Le nombre de reglages qu'une personne voit (ceux d'un calque appartiennent a la pile).
		 * @param n La nature du noeud.
		 * @return Le nombre de reglages hors calque.
		 * @ingroup NKTexture
		 */
		uint32 NkTexSeenSettings(const NkTexKind &n);

		/**
		 * @fn NkTexStepSize
		 * @brief Le pas d'un nombre : ce qu'un cran du curseur change, et l'arrondi de ce qu'on tire.
		 * @param r Le reglage.
		 * @return Le pas.
		 * @ingroup NKTexture
		 */
		float32 NkTexStepSize(const NkTexSetting &r);
		/**
		 * @fn NkTexClamp
		 * @brief Tient une valeur dans les bornes du reglage, et l'arrondit.
		 * @param r Le reglage.
		 * @param v La valeur.
		 * @param step L'arrondi (0 : sans arrondi).
		 * @return La valeur bornee et arrondie.
		 * @ingroup NKTexture
		 */
		float32 NkTexClamp(const NkTexSetting &r, float32 v, float32 step = 0.f);

		// ── LA PLACE D'UN NOEUD SUR LA TOILE (unites du graphe) : l'ecran le dessine, le moteur le range ──
		constexpr float32 NK_TEX_NODE_LARGE = 190.f; ///< la largeur d'un noeud qui porte ses reglages
		constexpr float32 NK_TEX_NODE_HEADER = 28.f,
						  NK_TEX_NODE_ROW = 22.f; ///< la hauteur de l'entete, et d'une rangee de prise
		/**
		 * @brief La vignette et ses marges : moyenne (au depart), petite, grande.
		 * @note Rodolf (16/12/2026) : « les vignetes donnent de bonne information mais trop petit pour etre bien vue ».
		 *       L'ecran la dessine, le moteur ecarte les noeuds d'autant.
		 */
		constexpr float32 NK_TEX_NODE_IMAGES[3] = {148.f, 104.f, NK_TEX_NODE_LARGE};
		/**
		 * @fn NkTexImageNode
		 * @brief Le cote de la vignette des noeuds, choisi pour tout le programme.
		 * @return Le cote, en unites du graphe.
		 * @ingroup NKTexture
		 */
		float32 NkTexImageNode();
		/**
		 * @fn NkTexPlaceImageNode
		 * @brief Choisit le cote de la vignette des noeuds, pour tout le programme.
		 * @param side Le cote, en unites du graphe (une des valeurs de NK_TEX_NODE_IMAGES).
		 * @ingroup NKTexture
		 */
		void NkTexPlaceImageNode(float32 side);
		constexpr float32 NK_TEX_NODE_SETTING = 25.f; ///< un reglage sur le noeud
		constexpr float32 NK_TEX_NODE_REST = 19.f;	  ///< « plus de reglages »
		/**
		 * @fn NkTexBlockHeight
		 * @brief La hauteur du bloc d'un noeud : sa vignette, et ses reglages.
		 * @param n La nature du noeud.
		 * @param shown Faux : la vignette seule.
		 * @param all Vrai : tous les reglages visibles ; faux : les principaux.
		 * @return La hauteur, en unites du graphe.
		 * @ingroup NKTexture
		 */
		float32 NkTexBlockHeight(const NkTexKind &n, bool shown, bool all);
		/**
		 * @fn NkTexNodeHeight
		 * @brief La hauteur de tout le noeud, ses reglages principaux montres.
		 * @param n La nature du noeud.
		 * @return La hauteur, en unites du graphe.
		 * @ingroup NKTexture
		 */
		float32 NkTexNodeHeight(const NkTexKind &n);

		/**
		 * @struct NkTexSocketImage
		 * @brief Une prise d'image ouverte sur un reglage : le noir de l'image vaut `black`, son blanc vaut `white`.
		 * @ingroup NKTexture
		 */
		struct NkTexSocketImage {
				NkString setting;				  ///< la cle du reglage qui recoit l'image
				float32 black = 0.f, white = 1.f; ///< les valeurs du noir et du blanc de l'image
		};

		/**
		 * @fn NkTexReadSockets
		 * @brief Lit les prises d'image ouvertes d'un noeud (sa propriete NK_TP_SOCKETS).
		 * @param g Le graphe.
		 * @param n Le noeud.
		 * @param out Recoit les prises.
		 * @ingroup NKTexture
		 */
		void NkTexReadSockets(const graph::NkNodeGraph &g, graph::NkNodeId n, NkVector<NkTexSocketImage> &out);
		/**
		 * @fn NkTexWriteSockets
		 * @brief Ecrit des prises d'image dans le texte de la propriete NK_TP_SOCKETS.
		 * @param p Les prises.
		 * @return Le texte, « joint 0 0.1; phase 0 1 ».
		 * @ingroup NKTexture
		 */
		NkString NkTexWriteSockets(const NkVector<NkTexSocketImage> &p);
		/**
		 * @fn NkTexImageRange
		 * @brief La plage proposee a l'ouverture d'une prise : un gris moyen garde a peu pres la valeur d'avant.
		 * @param r Le reglage.
		 * @param value Sa valeur actuelle.
		 * @param black Recoit la valeur du noir.
		 * @param white Recoit la valeur du blanc.
		 * @ingroup NKTexture
		 */
		void NkTexImageRange(const NkTexSetting &r, float32 value, float32 &black, float32 &white);

		/**
		 * @struct NkTexExpose
		 * @brief Un reglage de noeud montre dans ceux de la matiere, sous un nom choisi.
		 * @ingroup NKTexture
		 */
		struct NkTexExpose {
				graph::NkNodeId node = graph::NK_NODE_INVALID; ///< le noeud qui porte le reglage
				NkString setting, name;						   ///< la cle du reglage, et le nom montre
		};

		/**
		 * @fn NkTexReadExposed
		 * @brief Les reglages de la matiere, dans l'ordre des noeuds.
		 * @param g Le graphe.
		 * @param out Recoit les reglages exposes.
		 * @ingroup NKTexture
		 */
		void NkTexReadExposed(const graph::NkNodeGraph &g, NkVector<NkTexExpose> &out);

		/**
		 * @fn NkTexMutationSockets
		 * @brief CONTRE-EPREUVE des bancs : une image branchee sur un reglage n'est pas lue.
		 * @param active Vrai pour casser volontairement, faux pour le comportement normal.
		 * @ingroup NKTexture
		 */
		void NkTexMutationSockets(bool active);
		/**
		 * @fn NkTexDeafSockets
		 * @brief Dit si la contre-epreuve NkTexMutationSockets est active.
		 * @return Vrai si les prises d'image sont volontairement sourdes.
		 * @ingroup NKTexture
		 */
		bool NkTexDeafSockets();

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXSETTINGS_H__
