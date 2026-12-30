// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKLAUNCHER_H__
#define __NKENTSEU_NKWINDOW_NKLAUNCHER_H__

// =============================================================================
// NkLauncher.h
// -----------------------------------------------------------------------------
// API portable pour lancer le navigateur / explorateur du systeme sur :
//   - une URL (https://...)
//   - un fichier (ouvrir avec l'app par defaut)
//   - un dossier (ouvrir dans l'explorateur)
//
// Implementations par plateforme :
//   Windows    : ShellExecuteA(NULL, "open", url, NULL, NULL, SW_SHOWNORMAL)
//   Linux      : system("xdg-open ...")
//   macOS      : system("open ...")
//   Android    : Intent.ACTION_VIEW via JNI (utilise nk_android_global_app)
//   iOS        : UIApplication openURL (Obj-C, branche via .mm)
//   Emscripten : EM_ASM(window.open(...))
//
// Toutes les methodes retournent true si l'invocation systeme a ete declenchee
// avec succes (n'attend pas la reponse du navigateur). false si erreur (URL
// nulle, plateforme non supportee, JNI rate, etc.).
//
// Securite : aucune validation ni sanitization de l'URL -- l'appelant est
// responsable de fournir une URL "trustworthy" (jamais une string venant
// directement d'un user-input non valide, pour eviter command injection sur
// Linux/macOS qui passent par system()).
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================

/**
 * @file NkLauncher.h
 * @brief Lancement portable du navigateur ou de l'explorateur du système : URL, fichier, dossier.
 * @ingroup NKWindow
 * @note Aucune validation de l'URL : l'appelant fournit une valeur de confiance (risque d'injection de commande sous
 * Linux et macOS, qui passent par system()).
 */

namespace nkentseu {

	/**
	 * @class NkLauncher
	 * @brief Lanceur portable : ouvre une URL, un fichier ou un dossier avec le programme du système.
	 * @note Chaque méthode rend true si l'invocation système est partie, sans attendre le navigateur ; false sur une
	 * erreur (argument nul, plateforme non prise en charge, JNI en échec).
	 * @ingroup NKWindow
	 */
	class NkLauncher {
		public:
			/**
			 * @fn OpenURL
			 * @brief Ouvre une URL dans le navigateur par défaut du système.
			 * @param url URL https://... ou autre protocole pris en charge par l'OS.
			 * @return true si l'invocation système a réussi.
			 */
			static bool OpenURL(const char *url) noexcept;

			/**
			 * @fn OpenFile
			 * @brief Ouvre un fichier avec l'application associée à son extension (par exemple .pdf vers la visionneuse
			 * PDF).
			 * @param filePath Chemin du fichier à ouvrir.
			 * @return true si l'invocation système a réussi.
			 */
			static bool OpenFile(const char *filePath) noexcept;

			/**
			 * @fn OpenFolder
			 * @brief Ouvre un dossier dans l'explorateur du système (Explorer, Finder, Nautilus...).
			 * @param folderPath Chemin du dossier à ouvrir.
			 * @return true si l'invocation système a réussi.
			 */
			static bool OpenFolder(const char *folderPath) noexcept;

			/**
			 * @fn RevealFile
			 * @brief Ouvre le dossier qui contient le fichier en y sélectionnant celui-ci, quand le système sait le
			 * faire ; sinon ouvre simplement le dossier.
			 * @param filePath Chemin du fichier à montrer.
			 * @return true si quelque chose a été ouvert.
			 * @note Windows : explorer /select,"..." ; macOS : open -R.
			 * @note Linux : aucun standard freedesktop ne permet de sélectionner un fichier (chaque gestionnaire a son
			 * option) : on ouvre le dossier.
			 */
			static bool RevealFile(const char *filePath) noexcept;

			/**
			 * @fn ToNativePath
			 * @brief Écrit le chemin dans la forme que le système exige.
			 * @param path Chemin source, écrit avec des barres obliques.
			 * @param out Tampon de sortie.
			 * @param cap Capacité de out en octets, terminateur compris.
			 * @return false si le chemin ne tient pas dans cap (on refuse de tronquer, car un chemin tronqué reste
			 * valide et désigne autre chose) ou si un argument est nul.
			 * @note Windows : les barres obliques deviennent des contre-obliques, car explorer.exe /select est une
			 * ligne de commande qui ne reconnaît pas la barre oblique : il ouvrirait son dossier par défaut en rendant
			 * un succès. Ailleurs : copie à l'identique.
			 * @note Publique pour que son effet, invisible depuis ShellExecute, puisse se mesurer par un banc.
			 */
			static bool ToNativePath(const char *path, char *out, unsigned long long cap) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKLAUNCHER_H__
