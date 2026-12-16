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

		static constexpr uint32 NK_TEX_CANAUX = 5; ///< couleur, rugosite, metal, hauteur, occlusion : les entrées de la sortie
		const char *NkTexCanal(uint32 q);		   ///< « couleur », « rugosite », « metal », « hauteur », « occlusion »
		/// Le canal que ce mot désigne (« relief » vaut « hauteur ») ; -1 : aucun.
		int32 NkTexCanalDe(const char *mot);

		enum class NkTexCalqueGenre : uint8 { NK_COULEUR = 0, NK_MATIERE, NK_IMAGE, NK_MOTIF, NK_REGLAGE, NK_PEINTURE };
		const char *NkTexCalqueGenreNom(NkTexCalqueGenre g);

		struct NkTexCalqueCanal {
				graph::NkNodeId noeud = graph::NK_NODE_INVALID; ///< son « melange » sur cette carte ; invalide : elle n'est pas touchée
				bool actif = false;
				int32 mode = 0; ///< le rang dans le choix « mode » du catalogue
				float32 opacite = 1.f;
		};
		struct NkTexCalque {
				NkString nom, dossier;
				bool visible = true, dossierVisible = true;
				float32 opacite = 1.f, dossierOpacite = 1.f;
				int32 rang = 0;
				NkTexCalqueGenre genre = NkTexCalqueGenre::NK_MOTIF;
				NkTexCalqueCanal canaux[NK_TEX_CANAUX];
				/// Ce qu'il pose : l'image de ce nœud ; invalide : la couleur unie `uni`.
				graph::NkNodeId contenu = graph::NK_NODE_INVALID, masque = graph::NK_NODE_INVALID;
				float32 uni[3] = {0.5f, 0.5f, 0.5f};
				/// Le masque tel qu'on l'a demandé ; `motif` vide : il n'y en a pas, ou il est fait à la main.
				NkString motif;
				float32 quantite = 0.3f, echelle = 0.f;
				int32 graine = -1;
				bool inverse = false;
				uint32 noeuds = 0;
		};

		/// Les calques, du BAS vers le HAUT. La matière de base n'en est pas un.
		void NkTexLirePile(const NkTexDocument &d, NkVector<NkTexCalque> &out);
		/// Le rang du calque de ce nom (accents et majuscules ignorés) ; -1 : absent.
		int32 NkTexTrouveCalque(const NkVector<NkTexCalque> &pile, const char *nom);
		/// La pile en mots, du haut vers le bas : ce que « pile » répond, à une personne comme à un modèle.
		void NkTexPileTexte(const NkTexDocument &d, NkString &out);
		/// « teinte|niveaux|... » : les réglages qu'un calque peut poser sur ce qu'il y a dessous.
		const char *NkTexPileFiltres();

		/// CONTRE-ÉPREUVES des bancs : 1, ranger un calque oublie de refaire les fils ; 2, un masque ne suit plus ce qu'il y a dessous.
		void NkTexMutationPile(int32 quoi);

	} // namespace textures
} // namespace nkentseu
