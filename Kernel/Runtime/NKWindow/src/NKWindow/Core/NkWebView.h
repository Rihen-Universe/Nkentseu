// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkWebView.h — UNE VUE WEB DANS UNE FENETRE (05/11).
//
// Rodolf : « de tel sorte qu'on puisse voir le resultat sur NKCode sans ouvrir un navigateur ». Windows : WebView2 (Edge, le
// runtime Evergreen deja present sur Windows 11), une fenetre FILLE de la fenetre de l'application. Les autres plateformes : pas de
// vue (Disponible rend faux, avec son motif), l'appelant ouvre le navigateur.
//
// L'interface ne montre AUCUN type Windows ni COM : tout vit dans Platform/Win32/NkWin32WebView.cpp.
//
// LE CHARGEUR : WebView2Loader.dll n'est PAS lie, il est charge par LoadLibrary (a cote de l'executable, ou NK_WEBVIEW2_LOADER). Absent,
// ou runtime absent : Disponible rend faux avec un message clair, Creer rend nullptr, jamais un plantage.
//
// LA CREATION EST ASYNCHRONE : Creer rend tout de suite ; l'etat passe de Creation a Pret (ou Echec) quand la boucle de messages de
// l'application a servi les rappels (elle les sert deja a chaque image).
//
// UNE FENETRE FILLE RECOUVRE LE RENDU de l'application : l'appelant la cache (Montrer(false)) des qu'un menu, une modale ou un autre
// panneau passe par-dessus, et la repositionne (Positionner) a chaque image.
// =============================================================================
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {

	class NkWindow;

	class NkWebView {
		public:
			enum class State : int32 { NK_WebViewState_Creating = 0, NK_WebViewState_Ready = 1, NK_WebViewState_Failed = -1 };

			/// Une vue est-elle possible ici ? Faux : `motif` dit pourquoi (chargeur absent, runtime absent, plateforme).
			static bool Available(NkString &reason);

			/// Cree la vue, fille de `fenetre`, au rectangle client donne. nullptr (avec `motif`) si la plateforme ne sait pas.
			/// `folderData` : le dossier du profil de la vue (cache, cookies) ; il est cree s'il manque.
			static NkWebView *Create(NkWindow &window, int32 x, int32 y, int32 w, int32 h, const NkString &folderData,
									NkString &reason);

			~NkWebView();
			NkWebView(const NkWebView &) = delete;
			NkWebView &operator=(const NkWebView &) = delete;

			State GetState() const;
			const NkString &Reason() const; ///< Echec : pourquoi

			void Navigate(const NkString &url); ///< avant Pret : retenue, jouee des que la vue est prete
			void Reload();
			void Previous();
			void Next();
			void Positionner(int32 x, int32 y, int32 w, int32 h);
			void Show(bool visible);
			bool IsVisible() const;

			const NkString &Address() const; ///< l'adresse affichee
			const NkString &Title() const;	 ///< le dernier titre lu (RequestTitle ou le titre du document)
			bool CanGoBack() const;
			bool CanGoForward() const;
			bool Loaded() const;	  ///< la derniere navigation est terminee
			bool OnError() const;	  ///< ... et elle a echoue (l'adresse ne repond pas)
			int32 Navigations() const; ///< combien de navigations terminees (les bancs)

			/// Lance `document.title` dans la page ; le resultat arrive dans Titre() (asynchrone).
			void RequestTitle();
			/// Ecrit une capture PNG de la vue (asynchrone, marche meme fenetre cachee) ; faux si la vue n'est pas prete.
			bool CapturePng(const NkString &path);
			bool CaptureDone() const;
			long CaptureCode() const; ///< HRESULT de la capture (1 : pas de reponse), pour les bancs

			/// Ferme proprement (idempotent) : plus aucun rappel ne touche cette vue apres.
			void Close();

			/// L'etat interne (opaque : defini dans la plateforme). Public pour que les rappels de la plateforme le nomment.
			struct Impl;

		private:
			NkWebView();
			Impl *mImpl;
	};

} // namespace nkentseu
