#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexPile.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LA PILE DE CALQUES (16/12/2026). Rodolf : « ajouter si possible les calques aux textures procédurales et pareil
// pour le digital painting. »
//
// UNE SEULE VÉRITÉ, LES NŒUDS. Un calque est un GROUPE de nœuds dont les « melange » sont enfilés, par leur entrée
// « fond », entre la matière de base et une carte de la sortie :
//
//     base ── melange(rouille) ── melange(mousse) ── sortie.couleur
//
// La pile n'est donc rangée nulle part : elle se LIT dans le graphe, et le verbe « pile » y écrit. Déplacer un fil
// dans le canevas ou un calque dans la liste, c'est la même matière ; les couches de l'assistant sont des calques.
//
//     pile                                             la liste, du haut vers le bas
//     pile ajouter couleur|matiere|image|motif|reglage "Nom" [couleur=#.. matiere=.. fichier=.. motif=.. filtre=..]
//                  [opacite= mode= canaux=couleur,relief masque=aretes quantite=0.3 echelle= sur="Autre" dossier="Usure"]
//     pile regler "Nom" opacite=0.5 visible=non mode=multiplier mode.relief=ajouter opacite.metal=0.3 canal.metal=non
//                  couleur=#a04020 rugosite=0.8 metal=0 occlusion=1
//     pile masque "Nom" aretes|creux|relief|occlusion|taches...|aucun [quantite= echelle= inverse=oui]
//     pile sur "Nom" "Autre" | pile sous "Nom" "Autre" | pile monter "Nom" | pile descendre "Nom"
//     pile dossier "Nom" "Usure" | pile dossier "Nom" aucun      (un nom de dossier se règle et se range comme un calque)
//     pile dupliquer "Nom" | pile renommer "Nom" "Nouveau" | pile retirer "Nom"
//
// LA PEINTURE (plus tard) : des nœuds « image » au réglage role=peinture, un par carte, et un autre pour le masque.

#include "NKTexture/NkTexDocument.h"

namespace nkentseu {
	namespace textures {

		/** @brief Le nombre de canaux d'une matiere : couleur, rugosite, metal, hauteur, occlusion (les entrees de la sortie). */
		static constexpr uint32 NK_TEX_CANAUX = 5;
		/**
		 * @brief Le nom d'un canal : « couleur », « rugosite », « metal », « hauteur », « occlusion ».
		 * @param q Le rang du canal ; hors des bornes, celui de la couleur.
		 * @return Une chaine constante.
		 * @ingroup NKTexture
		 */
		const char *NkTexCanal(uint32 q);
		/**
		 * @brief Le canal que ce mot designe (« relief » vaut « hauteur »).
		 * @param word Le mot, accents et majuscules ignores.
		 * @return Le rang du canal, ou -1 si le mot n'en designe aucun.
		 * @ingroup NKTexture
		 */
		int32 NkTexCanalDe(const char *mot);

		/**
		 * @brief Le genre d'un calque : ce qu'il pose sur la matiere de dessous.
		 * @ingroup NKTexture
		 */
		enum class NkTexCalqueGenre : uint8 { NK_COULEUR = 0, NK_MATIERE, NK_IMAGE, NK_MOTIF, NK_REGLAGE, NK_PEINTURE };
		/**
		 * @brief Le nom d'un genre de calque, tel que le verbe « pile ajouter » le prend.
		 * @param g Le genre.
		 * @return Une chaine constante.
		 * @ingroup NKTexture
		 */
		const char *NkTexCalqueGenreNom(NkTexCalqueGenre g);

		/**
		 * @brief Ce qu'un calque fait sur UNE carte de la sortie.
		 * @ingroup NKTexture
		 */
		struct NkTexCalqueCanal {
				graph::NkNodeId noeud = graph::NK_NODE_INVALID; ///< son « melange » sur cette carte ; invalide : elle n'est pas touchée
				bool actif = false; ///< vrai si le calque touche cette carte
				int32 mode = 0; ///< le rang dans le choix « mode » du catalogue
				float32 opacite = 1.f; ///< l'opacite propre a cette carte
		};
		/**
		 * @brief Un calque, tel qu'on le LIT dans le graphe : un groupe de noeuds « melange » enfiles devant la sortie.
		 * @note La pile n'est rangee nulle part : elle se lit dans le graphe (NkTexLirePile), et le verbe « pile » y ecrit.
		 * @ingroup NKTexture
		 */
		struct NkTexCalque {
				NkString nom, dossier; ///< son nom (celui du groupe), et son dossier (vide : aucun)
				bool visible = true, dossierVisible = true; ///< le calque, et son dossier, sont-ils montres
				float32 opacite = 1.f, dossierOpacite = 1.f; ///< l'opacite du calque, et celle de son dossier
				int32 rang = 0; ///< sa place dans la pile, lue dans le graphe
				NkTexCalqueGenre genre = NkTexCalqueGenre::NK_MOTIF; ///< ce qu'il pose
				NkTexCalqueCanal canaux[NK_TEX_CANAUX]; ///< ce qu'il fait sur chaque carte
				/** @brief Ce qu'il pose (l'image de ce noeud ; invalide : la couleur unie `uni`), et son masque. */
				graph::NkNodeId contenu = graph::NK_NODE_INVALID, masque = graph::NK_NODE_INVALID;
				float32 uni[3] = {0.5f, 0.5f, 0.5f}; ///< la couleur unie, quand `contenu` est invalide
				/** @brief Le masque tel qu'on l'a demande ; vide : il n'y en a pas, ou il est fait a la main. */
				NkString motif;
				float32 quantite = 0.3f, echelle = 0.f; ///< les reglages du masque demande
				int32 graine = -1; ///< la graine du masque ; -1 : pas encore choisie
				bool inverse = false; ///< le masque est-il inverse
				uint32 noeuds = 0; ///< le nombre de noeuds du groupe
		};

		/**
		 * @brief Lit les calques dans le graphe du document, du BAS vers le HAUT.
		 * @param d Le document.
		 * @param out Recoit les calques ; la matiere de base n'en est pas un.
		 * @ingroup NKTexture
		 */
		void NkTexLirePile(const NkTexDocument &d, NkVector<NkTexCalque> &out);
		/**
		 * @brief Cherche un calque par son nom (accents et majuscules ignores).
		 * @param stack Les calques lus par NkTexLirePile.
		 * @param name Le nom cherche.
		 * @return Son rang dans `stack`, ou -1 s'il est absent.
		 * @ingroup NKTexture
		 */
		int32 NkTexTrouveCalque(const NkVector<NkTexCalque> &pile, const char *nom);
		/**
		 * @brief La pile en mots, du haut vers le bas : ce que « pile » repond, a une personne comme a un modele.
		 * @param d Le document.
		 * @param out Recoit le texte.
		 * @ingroup NKTexture
		 */
		void NkTexPileTexte(const NkTexDocument &d, NkString &out);
		/**
		 * @brief Les reglages qu'un calque peut poser sur ce qu'il y a dessous.
		 * @return Une chaine constante « teinte|niveaux|... ».
		 * @ingroup NKTexture
		 */
		const char *NkTexPileFiltres();

		/**
		 * @brief CONTRE-EPREUVES des bancs.
		 * @param what 0 : normal ; 1 : ranger un calque oublie de refaire les fils ; 2 : un masque ne suit plus ce qu'il y a dessous.
		 * @ingroup NKTexture
		 */
		void NkTexMutationPile(int32 quoi);

	} // namespace textures
} // namespace nkentseu
