// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKDIALOGS_H__
#define __NKENTSEU_NKWINDOW_NKDIALOGS_H__

// =============================================================================
// NkDialogs.h
// Boîtes de dialogue natives cross-platform (open/save file, message, couleur).
// Implémentations pour Windows, Linux (Zenity), macOS (osascript), et stubs.
// =============================================================================

/**
 * @file NkDialogs.h
 * @brief Boîtes de dialogue natives portables : ouvrir, enregistrer, dossier, message, couleur.
 * @ingroup NKWindow
 * @note Implémentations : Windows, Linux (Zenity), macOS (osascript) et replis vides.
 */

#include "NKPlatform/NkPlatformDetect.h"
#include "NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Functional/NkFunction.h"
#include <cstdlib> // pour system()
#include <cstdio>  // pour popen()

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {

	// ---------------------------------------------------------------------------
	// Résultat d'un dialogue
	// ---------------------------------------------------------------------------

	/**
	 * @struct NkDialogResult
	 * @brief Résultat d'un dialogue : validation, chemin choisi et couleur choisie.
	 * @ingroup NKWindow
	 */
	struct NkDialogResult {
			bool confirmed = false; ///< true si l'utilisateur a validé
			NkString path;			///< Chemin sélectionné (file dialogs)
			uint32 color = 0;		///< Couleur choisie RGBA (color picker)
	};

	// ---------------------------------------------------------------------------
	// NkDialogs — interface statique
	// ---------------------------------------------------------------------------

	/**
	 * @class NkDialogs
	 * @brief Interface statique des boîtes de dialogue natives (ouvrir, enregistrer, dossier, message, couleur),
	 * synchrones ou à rappel.
	 * @note Une fenêtre cachée n'ouvre aucune boîte du système : voir Blocked.
	 * @ingroup NKWindow
	 */
	class NkDialogs {
		public:
			/**
			 * @fn OpenFileDialog
			 * @brief Ouvre un dialogue de sélection de fichier.
			 * @param filter Filtre du type "*.png;*.jpg" ; vide pour tous les fichiers.
			 * @param title Titre de la boîte de dialogue.
			 * @return Le résultat : confirmed et path (confirmed vaut false si annulé).
			 */
			static NkDialogResult OpenFileDialog(const NkString &filter = "*.*", const NkString &title = "Open File");

			/**
			 * @fn SaveFileDialog
			 * @brief Ouvre un dialogue d'enregistrement de fichier.
			 * @param defaultExt Extension par défaut, sans point (par exemple "png").
			 * @param title Titre de la boîte de dialogue.
			 * @param initialDir Dossier affiché à l'ouverture ; vide pour le défaut du système.
			 * @return Le résultat : confirmed et path (confirmed vaut false si annulé).
			 */
			static NkDialogResult SaveFileDialog(const NkString &defaultExt = "", const NkString &title = "Save File",
												 const NkString &initialDir = "");

			/**
			 * @fn OpenFolderDialog
			 * @brief Ouvre un dialogue de sélection de dossier (façon « Open Folder »).
			 * @param title Titre de la boîte de dialogue.
			 * @return path = dossier choisi ; confirmed vaut false si annulé ou non pris en charge.
			 */
			static NkDialogResult OpenFolderDialog(const NkString &title = "Selectionner un dossier");

			/**
			 * @fn OpenMessageBox
			 * @brief Affiche une boîte de message.
			 * @param message Corps du message.
			 * @param title Titre de la fenêtre.
			 * @param type 0 = information, 1 = avertissement, 2 = erreur.
			 */
			static void OpenMessageBox(const NkString &message, const NkString &title = "Message", int type = 0);

			/**
			 * @fn ColorPicker
			 * @brief Ouvre un sélecteur de couleur.
			 * @param initial Couleur initiale, en RGBA.
			 * @return Le résultat : confirmed et color (confirmed vaut false si annulé).
			 */
			static NkDialogResult ColorPicker(uint32 initial = 0xFFFFFFFF);

			// -------------------------------------------------------------------
			// (07/10/2026) UNE FENETRE CACHEE N'OUVRE AUCUNE BOITE DU SYSTEME
			// -------------------------------------------------------------------
			// Une application lancee par une sonde (`NK_FENETRE_CACHEE=1`) cache sa
			// fenetre. Une boite du systeme, elle, surgissait quand meme sur l'ecran,
			// et tenait l'application jusqu'a ce que quelqu'un la ferme (NKCraft, le
			// 07/10 a 09 h 00 : un chemin de projet refuse, trois minutes de boite
			// modale sur l'ecran de travail).
			// La regle vit ICI, a la seule porte par laquelle les applications ouvrent
			// une boite du systeme : bloquee, chaque fonction ECRIT ce qu'elle aurait
			// montre (sortie standard) et rend « non confirme ». Fenetre visible, rien
			// ne change.

			/**
			 * @fn Blocked
			 * @brief Dit si les boîtes du système sont refusées.
			 * @return true si NK_FENETRE_CACHEE est posée (ni vide ni « 0 »), ou après SetBlocked(true).
			 * @note Bloquée, chaque fonction écrit sur la sortie standard ce qu'elle aurait montré et rend « non
			 * confirmé ».
			 */
			static bool Blocked();
			/**
			 * @fn SetBlocked
			 * @brief Permet à l'hôte d'imposer le refus des boîtes du système.
			 * @param blocked true pour refuser ; false rend la main à la variable d'environnement.
			 */
			static void SetBlocked(bool blocked);
			/**
			 * @fn RefusedCount
			 * @brief Compte les boîtes refusées depuis le lancement (pour les bancs).
			 * @return Le nombre de boîtes refusées.
			 */
			static uint32 RefusedCount();

			// -------------------------------------------------------------------
			// Variantes ASYNCHRONES (callback)
			// -------------------------------------------------------------------
			// Requises sur mobile : iOS présente ses pickers de façon asynchrone
			// (UIDocumentPickerViewController) — une API synchrone bloquerait la
			// runloop et provoquerait un interblocage. Sur desktop, ces variantes
			// enveloppent simplement l'implémentation synchrone (callback immédiat).
			// Le callback est invoqué sur le thread principal.
			/**
			 * @typedef Callback
			 * @brief Rappel d'un dialogue asynchrone, invoqué sur le thread principal.
			 * @param result Résultat du dialogue.
			 * @note Les variantes asynchrones sont requises sur mobile (iOS présente ses sélecteurs de façon
			 * asynchrone) ; sur bureau, elles enveloppent la version synchrone (rappel immédiat).
			 */
			using Callback = NkFunction<void(const NkDialogResult &)>;

			/**
			 * @fn OpenFileDialogAsync
			 * @brief Variante asynchrone de OpenFileDialog.
			 * @param cb Rappel appelé avec le résultat.
			 * @param filter Filtre des fichiers.
			 * @param title Titre de la boîte de dialogue.
			 */
			static void OpenFileDialogAsync(const Callback &cb, const NkString &filter = "*.*",
											const NkString &title = "Open File");
			/**
			 * @fn SaveFileDialogAsync
			 * @brief Variante asynchrone de SaveFileDialog.
			 * @param cb Rappel appelé avec le résultat.
			 * @param defaultExt Extension par défaut, sans point.
			 * @param title Titre de la boîte de dialogue.
			 */
			static void SaveFileDialogAsync(const Callback &cb, const NkString &defaultExt = "",
											const NkString &title = "Save File");
			/**
			 * @fn OpenFolderDialogAsync
			 * @brief Variante asynchrone de OpenFolderDialog.
			 * @param cb Rappel appelé avec le résultat.
			 * @param title Titre de la boîte de dialogue.
			 */
			static void OpenFolderDialogAsync(const Callback &cb, const NkString &title = "Selectionner un dossier");
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKDIALOGS_H__
