/**
 * @file NkWebView.h
 * @brief Vue web fille d'une fenêtre : WebView2 sous Windows, aucune vue ailleurs (Available rend false avec sa
 *        raison).
 * @details UNE VUE WEB DANS UNE FENETRE (05/11).
 *
 *          Rodolf : « de tel sorte qu'on puisse voir le resultat sur NKCode sans ouvrir un navigateur ». Windows : WebView2
 *          (Edge, le runtime Evergreen deja present sur Windows 11), une fenetre FILLE de la fenetre de l'application. Les
 *          autres plateformes : pas de vue (Available rend faux, avec sa raison), l'appelant ouvre le navigateur.
 *
 *          L'interface ne montre AUCUN type Windows ni COM : tout vit dans Platform/Win32/NkWin32WebView.cpp.
 *
 *          LE CHARGEUR : WebView2Loader.dll n'est PAS lie, il est charge par LoadLibrary (a cote de l'executable, ou
 *          NK_WEBVIEW2_LOADER). Absent, ou runtime absent : Available rend faux avec un message clair, Create rend nullptr,
 *          jamais un plantage.
 *
 *          LA CREATION EST ASYNCHRONE : Creer rend tout de suite ; l'etat passe de Creation a Pret (ou Echec) quand la boucle de
 *          messages de l'application a servi les rappels (elle les sert deja a chaque image).
 *
 *          UNE FENETRE FILLE RECOUVRE LE RENDU de l'application : l'appelant la cache (Montrer(false)) des qu'un menu, une
 *          modale ou un autre panneau passe par-dessus, et la repositionne (Position) a chaque image.
 * @ingroup NKWindow
 * @note L'interface ne montre aucun type Windows ni COM : tout vit dans Platform/Win32/NkWin32WebView.cpp.
 * @note WebView2Loader.dll n'est pas lié mais chargé par LoadLibrary (à côté de l'exécutable, ou NK_WEBVIEW2_LOADER) ;
 *       absent, ou runtime absent : Available rend false avec un message clair et Create rend nullptr, jamais un plantage.
 * @note La création est asynchrone : l'état passe de Creating à Ready (ou Failed) quand la boucle de messages de
 *       l'application a servi les rappels.
 * @note Une fenêtre fille recouvre le rendu : l'appelant la cache (Show(false)) dès qu'un menu, une modale ou un autre
 *       panneau passe par-dessus, et la repositionne (Position) à chaque image.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWEBVIEW_H__
#define __NKENTSEU_NKWINDOW_NKWEBVIEW_H__

#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {

	class NkWindow;

	/**
	 * @class NkWebView
	 * @brief Vue web fille d'une fenêtre, pour voir un résultat web sans ouvrir de navigateur.
	 * @ingroup NKWindow
	 */
	class NkWebView {
		public:
			/**
			 * @enum State
			 * @brief État de la vue : en création, prête ou en échec.
			 */
			enum class State : int32 { NK_State_Creating = 0, NK_State_Ready = 1, NK_State_Failed = -1 };

			/**
			 * @fn Available
			 * @brief Dit si une vue est possible ici.
			 * @param reason Reçoit la raison quand la réponse est false (chargeur absent, runtime absent, plateforme).
			 * @return true si une vue peut être créée.
			 */
			static bool Available(NkString &reason);

			/**
			 * @fn Create
			 * @brief Crée la vue, fille de la fenêtre, au rectangle client donné.
			 * @param window Fenêtre parente.
			 * @param x Abscisse du rectangle, en coordonnées client.
			 * @param y Ordonnée du rectangle, en coordonnées client.
			 * @param w Largeur du rectangle.
			 * @param h Hauteur du rectangle.
			 * @param folderData Dossier du profil de la vue (cache, cookies) ; créé s'il manque.
			 * @param reason Reçoit la raison d'un échec.
			 * @return La vue, ou nullptr si la plateforme ne sait pas en créer.
			 */
			static NkWebView *Create(NkWindow &window, int32 x, int32 y, int32 w, int32 h, const NkString &folderData,
									 NkString &reason);

			/// @brief Ferme la vue et libère sa ressource native.
			~NkWebView();
			/// @brief Copie interdite : la vue possède une ressource native.
			NkWebView(const NkWebView &) = delete;
			/// @brief Affectation par copie interdite, pour la même raison.
			NkWebView &operator=(const NkWebView &) = delete;

			/**
			 * @fn GetState
			 * @brief Donne l'état de la vue.
			 * @return Creating, Ready ou Failed.
			 */
			State GetState() const;
			/**
			 * @fn Reason
			 * @brief Donne la raison de l'échec.
			 * @return La raison, lue quand l'état est Failed.
			 */
			const NkString &Reason() const; ///< Echec : pourquoi

			/**
			 * @fn Navigate
			 * @brief Navigue vers une adresse.
			 * @param url Adresse à charger.
			 * @note Avant l'état Ready, la navigation est retenue et jouée dès que la vue est prête.
			 */
			void Navigate(const NkString &url); ///< avant Pret : retenue, jouee des que la vue est prete
			/**
			 * @fn Reload
			 * @brief Recharge la page courante.
			 */
			void Reload();
			/**
			 * @fn Previous
			 * @brief Revient à la page précédente de l'historique.
			 */
			void Previous();
			/**
			 * @fn Next
			 * @brief Avance à la page suivante de l'historique.
			 */
			void Next();
			/**
			 * @fn Position
			 * @brief Replace la vue dans la fenêtre parente.
			 * @param x Abscisse, en coordonnées client.
			 * @param y Ordonnée, en coordonnées client.
			 * @param w Largeur.
			 * @param h Hauteur.
			 */
			void Position(int32 x, int32 y, int32 w, int32 h);
			/**
			 * @fn Show
			 * @brief Montre ou cache la vue.
			 * @param visible true pour montrer, false pour cacher.
			 */
			void Show(bool visible);
			/**
			 * @fn IsVisible
			 * @brief Dit si la vue est montrée.
			 * @return true si la vue est visible.
			 */
			bool IsVisible() const;

			/**
			 * @fn Address
			 * @brief Donne l'adresse affichée.
			 * @return L'adresse courante.
			 */
			const NkString &Address() const; ///< l'adresse affichee
			/**
			 * @fn Title
			 * @brief Donne le dernier titre lu (par RequestTitle ou le titre du document).
			 * @return Le titre.
			 */
			const NkString &Title() const; ///< le dernier titre lu (RequestTitle ou le titre du document)
			/**
			 * @fn CanGoBack
			 * @brief Dit si l'historique permet de reculer.
			 * @return true si Previous a une page où aller.
			 */
			bool CanGoBack() const;
			/**
			 * @fn CanGoForward
			 * @brief Dit si l'historique permet d'avancer.
			 * @return true si Next a une page où aller.
			 */
			bool CanGoForward() const;
			/**
			 * @fn Loaded
			 * @brief Dit si la dernière navigation est terminée.
			 * @return true si elle est terminée.
			 */
			bool Loaded() const; ///< la derniere navigation est terminee
			/**
			 * @fn OnError
			 * @brief Dit si la dernière navigation terminée a échoué (l'adresse ne répond pas).
			 * @return true si elle a échoué.
			 */
			bool OnError() const; ///< ... et elle a echoue (l'adresse ne repond pas)
			/**
			 * @fn NavigationCount
			 * @brief Compte les navigations terminées, pour les bancs.
			 * @return Le nombre de navigations terminées.
			 */
			int32 NavigationCount() const; ///< combien de navigations terminees (les bancs)

			/**
			 * @fn RequestTitle
			 * @brief Lance document.title dans la page.
			 * @note Asynchrone : le résultat arrive dans Title().
			 */
			void RequestTitle();
			/**
			 * @fn CapturePng
			 * @brief Écrit une capture PNG de la vue, de façon asynchrone ; elle marche même fenêtre cachée.
			 * @param path Fichier PNG à écrire.
			 * @return false si la vue n'est pas prête.
			 * @note La fin se lit par CaptureDone et CaptureCode.
			 */
			bool CapturePng(const NkString &path);
			/**
			 * @fn CaptureDone
			 * @brief Dit si la capture demandée est terminée.
			 * @return true si CapturePng a fini.
			 */
			bool CaptureDone() const;
			/**
			 * @fn CaptureCode
			 * @brief Donne le code de la capture, pour les bancs.
			 * @return Le HRESULT de la capture ; 1 si le système n'a pas répondu.
			 */
			long CaptureCode() const; ///< HRESULT de la capture (1 : pas de reponse), pour les bancs

			/**
			 * @fn Close
			 * @brief Ferme la vue proprement ; plus aucun rappel ne la touche ensuite.
			 * @note Idempotente.
			 */
			void Close();

			/// L'etat interne (opaque : defini dans la plateforme). Public pour que les rappels de la plateforme le
			/// nomment.
			struct Impl;

		private:
			NkWebView();
			Impl *mImpl;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKWEBVIEW_H__
