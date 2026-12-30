/**
 * @file NkTexStack.h
 * @brief LA PILE DE CALQUES (16/12/2026). Rodolf : « ajouter si possible les calques aux textures procédurales et pareil
 *        pour le digital painting. »
 * @details UNE SEULE VÉRITÉ, LES NŒUDS. Un calque est un GROUPE de nœuds dont les « melange » sont enfilés, par leur entrée
 *          « fond », entre la matière de base et une carte de la sortie :
 *
 *              base ── melange(rouille) ── melange(mousse) ── sortie.couleur
 *
 *          La pile n'est donc rangée nulle part : elle se LIT dans le graphe, et le verbe « pile » y écrit. Déplacer un fil
 *          dans le canevas ou un calque dans la liste, c'est la même matière ; les couches de l'assistant sont des calques.
 *
 *              pile                                             la liste, du haut vers le bas
 *              pile ajouter couleur|matiere|image|motif|reglage "Nom" [couleur=#.. matiere=.. fichier=.. motif=.. filtre=..]
 *                           [opacite= mode= canaux=couleur,relief masque=aretes quantite=0.3 echelle= sur="Autre"
 *                           dossier="Usure"]
 *              pile regler "Nom" opacite=0.5 visible=non mode=multiplier mode.relief=ajouter opacite.metal=0.3 canal.metal=non
 *                           couleur=#a04020 rugosite=0.8 metal=0 occlusion=1
 *              pile masque "Nom" aretes|creux|relief|occlusion|taches...|aucun [quantite= echelle= inverse=oui]
 *              pile sur "Nom" "Autre" | pile sous "Nom" "Autre" | pile monter "Nom" | pile descendre "Nom"
 *              pile dossier "Nom" "Usure" | pile dossier "Nom" aucun      (un nom de dossier se règle et se range comme un
 *              calque) pile dupliquer "Nom" | pile renommer "Nom" "Nouveau" | pile retirer "Nom"
 *
 *          LA PEINTURE (plus tard) : des nœuds « image » au réglage role=peinture, un par carte, et un autre pour le masque.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXSTACK_H__
#define __NKENTSEU_NKGRAPH_NKTEXSTACK_H__

#include "NKTexture/NkTexDocument.h"

namespace nkentseu {
	namespace textures {

		/** @brief Le nombre de canaux d'une matiere : couleur, rugosite, metal, hauteur, occlusion (les entrees de la
		 * sortie). */
		static constexpr uint32 NK_TEX_CHANNELS = 5;
		/**
		 * @fn NkTexChannel
		 * @brief Le nom d'un canal : « couleur », « rugosite », « metal », « hauteur », « occlusion ».
		 * @param q Le rang du canal ; hors des bornes, celui de la couleur.
		 * @return Une chaine constante.
		 * @ingroup NKTexture
		 */
		const char *NkTexChannel(uint32 q);
		/**
		 * @fn NkTexChannelOf
		 * @brief Le canal que ce mot designe (« relief » vaut « hauteur »).
		 * @param word Le mot, accents et majuscules ignores.
		 * @return Le rang du canal, ou -1 si le mot n'en designe aucun.
		 * @ingroup NKTexture
		 */
		int32 NkTexChannelOf(const char *word);

		/**
		 * @enum NkTexLayerCategory
		 * @brief Le genre d'un calque : ce qu'il pose sur la matiere de dessous.
		 * @ingroup NKTexture
		 */
		enum class NkTexLayerCategory : uint8 {
			NK_TexLayerCategory_Color = 0, ///< une couleur
			NK_TexLayerCategory_Material, ///< une matiere de la bibliotheque
			NK_TexLayerCategory_Image, ///< une image
			NK_TexLayerCategory_Pattern, ///< un motif
			NK_TexLayerCategory_Setting, ///< un reglage de ce qu'il y a dessous
			NK_TexLayerCategory_Paint ///< de la peinture
		};
		/**
		 * @fn NkTexLayerCategoryName
		 * @brief Le nom d'un genre de calque, tel que le verbe « pile ajouter » le prend.
		 * @param g Le genre.
		 * @return Une chaine constante.
		 * @ingroup NKTexture
		 */
		const char *NkTexLayerCategoryName(NkTexLayerCategory g);

		/**
		 * @struct NkTexLayerChannel
		 * @brief Ce qu'un calque fait sur UNE carte de la sortie.
		 * @ingroup NKTexture
		 */
		struct NkTexLayerChannel {
				graph::NkNodeId node =
					graph::NK_NODE_INVALID; ///< son « melange » sur cette carte ; invalide : elle n'est pas touchée
				bool active = false;		///< vrai si le calque touche cette carte
				int32 mode = 0;				///< le rang dans le choix « mode » du catalogue
				float32 opacity = 1.f;		///< l'opacite propre a cette carte
		};

		/**
		 * @struct NkTexLayer
		 * @brief Un calque, tel qu'on le LIT dans le graphe : un groupe de noeuds « melange » enfiles devant la sortie.
		 * @note La pile n'est rangee nulle part : elle se lit dans le graphe (NkTexReadStack), et le verbe « pile » y
		 * ecrit.
		 * @ingroup NKTexture
		 */
		struct NkTexLayer {
				NkString name, folder;					   ///< son nom (celui du groupe), et son dossier (vide : aucun)
				bool visible = true, folderVisible = true; ///< le calque, et son dossier, sont-ils montres
				float32 opacity = 1.f, folderOpacity = 1.f; ///< l'opacite du calque, et celle de son dossier
				int32 rank = 0;								///< sa place dans la pile, lue dans le graphe
				NkTexLayerCategory category = NkTexLayerCategory::NK_TexLayerCategory_Pattern; ///< ce qu'il pose
				NkTexLayerChannel channels[NK_TEX_CHANNELS]; ///< ce qu'il fait sur chaque carte
				/** @brief Ce qu'il pose (l'image de ce noeud ; invalide : la couleur unie `plain`), et son masque. */
				graph::NkNodeId content = graph::NK_NODE_INVALID, mask = graph::NK_NODE_INVALID;
				float32 plain[3] = {0.5f, 0.5f, 0.5f}; ///< la couleur unie, quand `content` est invalide
				/** @brief Le masque tel qu'on l'a demande ; vide : il n'y en a pas, ou il est fait a la main. */
				NkString pattern;
				float32 quantity = 0.3f, scale = 0.f; ///< les reglages du masque demande
				int32 seed = -1;					  ///< la graine du masque ; -1 : pas encore choisie
				bool inverse = false;				  ///< le masque est-il inverse
				uint32 nodes = 0;					  ///< le nombre de noeuds du groupe
		};

		/**
		 * @fn NkTexReadStack
		 * @brief Lit les calques dans le graphe du document, du BAS vers le HAUT.
		 * @param d Le document.
		 * @param out Recoit les calques ; la matiere de base n'en est pas un.
		 * @ingroup NKTexture
		 */
		void NkTexReadStack(const NkTexDocument &d, NkVector<NkTexLayer> &out);
		/**
		 * @fn NkTexFindLayer
		 * @brief Cherche un calque par son nom (accents et majuscules ignores).
		 * @param stack Les calques lus par NkTexReadStack.
		 * @param name Le nom cherche.
		 * @return Son rang dans `stack`, ou -1 s'il est absent.
		 * @ingroup NKTexture
		 */
		int32 NkTexFindLayer(const NkVector<NkTexLayer> &stack, const char *name);
		/**
		 * @fn NkTexStackText
		 * @brief La pile en mots, du haut vers le bas : ce que « pile » repond, a une personne comme a un modele.
		 * @param d Le document.
		 * @param out Recoit le texte.
		 * @ingroup NKTexture
		 */
		void NkTexStackText(const NkTexDocument &d, NkString &out);
		/**
		 * @fn NkTexStackFilters
		 * @brief Les reglages qu'un calque peut poser sur ce qu'il y a dessous.
		 * @return Une chaine constante « teinte|niveaux|... ».
		 * @ingroup NKTexture
		 */
		const char *NkTexStackFilters();

		/**
		 * @fn NkTexMutationStack
		 * @brief CONTRE-EPREUVES des bancs.
		 * @param what 0 : normal ; 1 : ranger un calque oublie de refaire les fils ; 2 : un masque ne suit plus ce
		 * qu'il y a dessous.
		 * @ingroup NKTexture
		 */
		void NkTexMutationStack(int32 what);

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXSTACK_H__
