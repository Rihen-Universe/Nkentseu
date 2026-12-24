#pragma once
// -----------------------------------------------------------------------------
// @File    NkGuiImages.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiImages.h
 * @brief Le registre d'images du monteur : un nom de fichier donne un `texId`.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-graphe-images.md
 * @ingroup NKGui
 */

#ifndef __NKENTSEU_NKGUI_DOC_NKGUIIMAGES_H__
#define __NKENTSEU_NKGUI_DOC_NKGUIIMAGES_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKGui/Core/NkGuiTypes.h" // NkVec2 : la MEME porte que la draw-list

namespace nkentseu {
	namespace nkgui {

		/// Le premier numero de texture des images. Voir l'en-tete : cet espace est
		/// partage, et une collision ne CRIE PAS.
		constexpr uint32 kNkGuiImageTexId0 = 8192u;

		/**
		 * @brief Ce que le chargeur doit faire : lire le fichier `nom`, le decoder, et
		 * faire en sorte que le dorsal serve ses pixels sous `texId`. Il rend la
		 * taille en pixels -- c'est elle qui donne les proportions, et sans elle une
		 * image serait etiree pour remplir son rectangle.
		 *
		 * ⚠️ C'EST LE SEUL MORCEAU A ECRIRE HORS DU NOYAU, il est ecrit UNE FOIS
		 *    (`Integrations/NKGui/NkGuiImageLoader.h`) et les applications ne font
		 *    que l'installer. Tout le reste -- cache, numerotation, comptes,
		 *    marqueur visible -- est ici et se partage.
		 */
		using NkGuiChargeurImage = bool (*)(const char *nom, uint32 texId, NkVec2 &tailleOut,
											void *user);

		/**
		 * @brief Installe le chargeur d'images de l'application (écrit une fois dans
		 * Integrations/NKGui/NkGuiImageLoader.h).
		 * @param fn Le chargeur.
		 * @param user Donnée passée telle quelle au chargeur.
		 * @note Changer de chargeur vide le cache : les numéros déjà distribués ne désignent plus rien chez un
		 *       nouveau dorsal.
		 */
		void NkGuiPoserChargeurImage(NkGuiChargeurImage fn, void *user) noexcept;
		/**
		 * @brief Indique si un chargeur d'images est installé.
		 * @return Vrai si NkGuiPoserChargeurImage a posé un chargeur non nul.
		 */
		bool NkGuiChargeurImagePose() noexcept;

		/**
		 * @brief Ce que le registre a fait, pour que rien ne se perde en silence.
		 */
		struct NkGuiImagesRapport {
				uint32 demandees = 0;	 ///< appels a `Resoudre`
				uint32 servies = 0;		 ///< un `texId` valide a ete rendu
				uint32 duCache = 0;		 ///< servies sans relire le fichier
				uint32 introuvables = 0;  ///< le fichier n'existe pas / ne se decode pas
				uint32 sansChargeur = 0; ///< aucun chargeur pose : rien ne peut monter
				/// Le premier nom qui a manque. « il manque une image » sans dire
				/// LAQUELLE renvoie a chercher dans trente documents.
				NkString premiereIntrouvable;
		};

		/**
		 * @brief Resout un nom en numero de texture, en televersant au premier appel.
		 *
		 * Le nom est un chemin, relatif a la racine d'execution comme tout le reste
		 * des ressources (`Resources/...`).
		 *
		 * ⚠️ UN ECHEC N'EST PAS UNE EXCEPTION NI UN ZERO SILENCIEUX : la fonction
		 *    rend `false`, le rapport compte, et le monteur peint un marqueur
		 *    visible. Un carre muet a la place d'une image est precisement ce que
		 *    ce dépot a deja paye sur les icones.
		 * @param nom Le chemin de l'image, relatif à la racine d'exécution.
		 * @param texIdOut Reçoit le numéro de texture, à partir de kNkGuiImageTexId0.
		 * @param tailleOut Reçoit la taille de l'image, en pixels.
		 * @return Faux si aucun chargeur n'est posé ou si le fichier manque ou ne se décode pas ; le rapport le
		 *         compte.
		 */
		bool NkGuiResoudreImage(const char *nom, uint32 &texIdOut, NkVec2 &tailleOut) noexcept;

		/**
		 * @brief Le relevé courant, et sa remise a zero (une par image de rendu, comme les
		 * autres compteurs du monteur).
		 * @return Le relevé courant, statique.
		 */
		const NkGuiImagesRapport &NkGuiImagesReleve() noexcept;
		/**
		 * @brief Remet le relevé à zéro (une fois par image de rendu).
		 */
		void NkGuiImagesRemiseAZero() noexcept;

		/**
		 * @brief Vide le cache ET libere les numeros. A appeler quand le dorsal est
		 * recree : les `texId` d'avant ne designent plus rien.
		 *
		 * ⚠️ SANS ELLE, UN CHANGEMENT DE DORSAL LAISSE LE CACHE MENTIR. Il dirait
		 *    « deja televersee » pour des numeros que le nouveau dorsal ne connait
		 *    pas, et les images disparaitraient sans que rien ne le signale.
		 */
		void NkGuiImagesOublier() noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_DOC_NKGUIIMAGES_H__

// =============================================================================
// Copyright (c) 2024-2026 Rihen. Tous droits reserves.
// =============================================================================
