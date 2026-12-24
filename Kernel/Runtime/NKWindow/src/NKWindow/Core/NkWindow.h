// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once

// =============================================================================
// NkWindow.h
// Classe publique Window — implémentation concrète.
// Les membres platform-spécifiques sont encapsulés dans NkWindowData,
// défini par le backend platform (NkWin32Window.h, NkXLibWindow.h…).
//
// Usage :
//   nkentseu::NkInitialise();
//   nkentseu::NkWindowConfig cfg; cfg.title = "Hello";
//   nkentseu::NkWindow window(cfg);
//   while (window.IsOpen()) {
//       nkentseu::NkEvents().PollEvents();
//       /* render */
//   }
//   nkentseu::NkClose();
// =============================================================================

#include "NkWindowConfig.h"
#include "NKEvent/NkSafeArea.h"
#include "NkSurface.h"
#include "NKEvent/NkWindowId.h"
#include "NKEvent/NkSystemEvent.h" // NkDisplayInfo, NkDisplayChange (�num�ration moniteurs)
#include "NKContainers/Sequential/NkVector.h"
#include "NKPlatform/NkPlatformDetect.h"
#include "NKMath/NKMath.h"
#include <string>

// Platform-specific NkWindowData struct definition
#if defined(NKENTSEU_PLATFORM_UWP)
#include "NKWindow/Platform/UWP/NkUWPWindow.h"
#elif defined(NKENTSEU_PLATFORM_XBOX)
#include "NKWindow/Platform/Xbox/NkXboxWindow.h"
#elif defined(NKENTSEU_PLATFORM_WINDOWS)
#include "NKWindow/Platform/Win32/NkWin32Window.h"
#elif defined(NKENTSEU_FORCE_WINDOWING_NOOP_ONLY)
#include "NKWindow/Platform/Noop/NkNoopWindow.h"
#elif defined(NKENTSEU_WINDOWING_WAYLAND)
#include "NKWindow/Platform/Wayland/NkWaylandWindow.h"
#elif defined(NKENTSEU_WINDOWING_XCB)
#include "NKWindow/Platform/XCB/NkXCBWindow.h"
#elif defined(NKENTSEU_WINDOWING_XLIB)
#include "NKWindow/Platform/XLib/NkXLibWindow.h"
#elif defined(NKENTSEU_PLATFORM_ANDROID)
#include "NKWindow/Platform/Android/NkAndroidWindow.h"
#elif defined(NKENTSEU_PLATFORM_MACOS)
#include "NKWindow/Platform/Cocoa/NkCocoaWindow.h"
#elif defined(NKENTSEU_PLATFORM_IOS)
#include "NKWindow/Platform/UIKit/NkUIKitWindow.h"
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include "NKWindow/Platform/Emscripten/NkEmscriptenWindow.h"
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
#include "NKWindow/Platform/HarmonyOS/NkHarmonyWindow.h"
#else
#include "NKWindow/Platform/Noop/NkNoopWindow.h"
#endif

namespace nkentseu {

	class NkEventSystem;

	// ---------------------------------------------------------------------------
	// NkClipboardImage — image du presse-papiers en pixels bruts.
	//
	// RGBA8 nu (width*height*4 octets, lignes du HAUT vers le bas) et non un
	// NkImage : NKWindow ne dépend PAS de NKImage (le fenêtrage n'a pas à tirer
	// les 12 codecs). Même choix que NkDropImageData côté NKEvent. L'application
	// qui veut un NkImage recopie les pixels (NkImage::Create + memcpy).
	// ---------------------------------------------------------------------------
	struct NkClipboardImage {
			uint32 width = 0;
			uint32 height = 0;
			NkVector<uint8> pixels; ///< RGBA8, taille = width * height * 4

			bool IsValid() const {
				return width > 0 && height > 0 && pixels.Size() == static_cast<usize>(width) * height * 4u;
			}
	};

	// ---------------------------------------------------------------------------
	// NkWindow — façade de fenêtre cross-plateforme
	// ---------------------------------------------------------------------------

	class NkWindow {
		public:
			NkWindow();
			explicit NkWindow(const NkWindowConfig &config);
			~NkWindow();

			NkWindow(const NkWindow &) = delete;
			NkWindow &operator=(const NkWindow &) = delete;
			NkWindow(NkWindow &&) = default;
			NkWindow &operator=(NkWindow &&) = default;

			// --- Cycle de vie ---
			bool Create(const NkWindowConfig &config);
			void Close();
			bool IsOpen() const;
			bool IsValid() const;

			// --- Identifiant ---
			NkWindowId GetId() const {
				return mId;
			}

			// --- Propriétés ---
			NkString GetTitle() const;
			void SetTitle(const NkString &title);
			/// Taille de la zone CLIENT, en pixels — la surface dessinable, sans
			/// barre de titre ni bordure. Interroge le SYSTEME, pas `mConfig`.
			/// ⚠️ `SetSize(GetSize())` est une IDENTITE : c'est le contrat, et il est
			///    mesure (NkWindowSonde, essai G). Cf. le bloc LE CONTRAT en tete de
			///    NkWindowConfig.h.
			math::NkVec2u GetSize() const;
			/// Coin haut-gauche de la FENETRE (cadre compris), en pixels ecran.
			math::NkVec2u GetPosition() const;
			float32 GetDpiScale() const;
			math::NkVec2u GetDisplaySize() const;
			math::NkVec2u GetDisplayPosition() const;
			NkError GetLastError() const;
			NkWindowConfig GetConfig() const;

			// --- Moniteurs / Display (hot-plug + DPI runtime) ---
			// �num�re tous les moniteurs connect�s. Recalcule � chaque appel
			// (refl�te l'�tat courant � utile apr�s un NkSystemDisplayEvent de
			// hot-plug). Le premier �l�ment n'est pas garanti d'�tre le primaire :
			// utiliser NkDisplayInfo::isPrimary pour l'identifier.
			NkVector<NkDisplayInfo> EnumerateMonitors() const;
			// Moniteur qui contient (majoritairement) cette fen�tre. Sur les
			// plateformes mono-�cran (mobile/web) retourne l'�cran courant.
			NkDisplayInfo GetCurrentMonitor() const;
			// Nombre de moniteurs connect�s (>= 1 si au moins un �cran).
			uint32 GetMonitorCount() const;

			// --- Manipulation ---
			/// Pose la taille de la zone CLIENT. Le cadre est ajoute par le dorsal,
			/// a UN seul endroit et jamais par l'appelant.
			void SetSize(uint32 width, uint32 height);

			void SetSize(const math::NkVec2u &size) {
				SetSize(size.x, size.y);
			}

			/// Pose le coin haut-gauche de la FENETRE (cadre compris).
			void SetPosition(int32 x, int32 y);

			void SetPosition(const math::NkVec2u &pos) {
				SetPosition(pos.x, pos.y);
			}

			// ⚠️ AUCUN `IsVisible()` N'EXISTE, NI ICI NI DANS NKEvent. Verifie le
			//    2026-09-26, site par site. Ce n'est pas un renvoi omis : il n'y a
			//    rien ou renvoyer. Pour savoir si la fenetre est affichee, il faut
			//    suivre soi-meme ce qu'on a demande -- ou ajouter le getter.
			void SetVisible(bool visible);
			void Minimize();
			void Maximize();
			void Restore();
			bool IsMaximized() const; ///< true si la fenetre est maximisee (pour barre de titre custom)
			/// true si la fenetre est REDUITE (barre des taches). A interroger avant
			/// de rendre/redimensionner : une fenetre reduite garde un rect de
			/// placeholder non nul (~160x28 sous Windows), tester la taille ne
			/// detecte donc jamais la minimisation.
			bool IsMinimized() const;
			void BeginDragMove();	  ///< hand-off natif du deplacement (barre de titre custom, fenetre sans bordure)
			// Presse-papiers texte (UTF-8). Win32 = vrai presse-papiers OS ; autres
			// plateformes = fallback interne a l'application (copier/coller intra-app).
			void SetClipboardText(const NkString &text);
			NkString GetClipboardText() const;
			/// (Q9, 21/09) L'IMAGE du presse-papiers -- un bitmap copie (capture,
			/// navigateur). RGBA 8 bits, du haut vers le bas. Win32 lit CF_DIBV5 puis
			/// CF_DIB (24 et 32 bits) ; les autres plateformes rendent faux AVEC leur
			/// motif (pas de silence).
			bool GetClipboardImage(NkVector<uint8> &rgba, int32 &w, int32 &h, NkString &reason) const;
			/// (05/11) LES FICHIERS du presse-papiers, dans le format de l'Explorateur de Windows (CF_HDROP + « Preferred
			/// DropEffect » : `couper` = deplacer au collage). Un SEUL presse-papiers : poser des fichiers remplace le texte,
			/// poser du texte remplace les fichiers. Faux : la plateforme ne sait pas (un repli interne tient alors la liste).
			bool SetClipboardFiles(const NkVector<NkString> &paths, bool cut);
			/// Les fichiers du presse-papiers (copies dans l'Explorateur, dans NKCode...). Faux : aucun.
			bool GetClipboardFiles(NkVector<NkString> &paths, bool &cut) const;
			/// (05/11) Glisse ces fichiers HORS de la fenetre (OLE DoDragDrop, l'Explorateur, une autre instance, une autre
			/// application) ; BLOQUE jusqu'au lacher. `effet` : 0 rien, 1 copie, 2 deplacement (la CIBLE l'a fait : l'appelant
			/// ne touche pas aux originaux, il releit seulement). `allowMove` faux : copie seule. Faux : indisponible.
			bool BeginFileDrag(const NkVector<NkString> &paths, bool allowMove, int32 &effect);
			/// (05/11, point 18) LE BOUTON AGRANDIR de la barre de titre DESSINEE par l'application (fenetre sans cadre), en
			/// pixels client ; a poser a chaque image. Windows 11 y ouvre au survol le panneau des dispositions (Snap Layouts) :
			/// le systeme ne sait pas ou est un bouton qu'on dessine, sauf si WM_NCHITTEST lui rend HTMAXBUTTON. Largeur nulle :
			/// aucun bouton. Sans effet hors Windows.
			void SetMaxButtonRect(int32 x, int32 y, int32 w, int32 h);
			/// (05/11, bancs) Ce que le SYSTEME repond pour un point client (WM_NCHITTEST) : 1 = HTCLIENT, 9 = HTMAXBUTTON...
			/// Hors Windows : 1.
			int32 NativeHitTest(int32 x, int32 y) const;
			/// (05/11) La poignee NATIVE de la fenetre (Win32 : le HWND), opaque, pour les composants natifs fils (NkWebView). Nul : aucune.
			void *NativeWindowHandle() const;
			/// (05/11, bancs) Les vrais messages de souris de Windows, envoyes a la fenetre sans toucher au vrai pointeur : le
			/// chemin complet que suit un utilisateur, depuis le systeme. Sans effet hors Windows.
			enum class NkBenchMouse { NK_BenchMouse_Maximize_Hover, NK_BenchMouse_Maximize_Press, NK_BenchMouse_Maximize_Release, NK_BenchMouse_Maximize_Leave, NK_BenchMouse_Move, NK_BenchMouse_Press, NK_BenchMouse_Release };
			void NativeMouse(NkBenchMouse gesture, int32 x, int32 y);
			/// (05/11, bancs) Hauteur de la fenetre moins celle de sa zone client. Hors Windows : 0.
			int32 NativeFrameHeight() const;
			/// Bord de redimensionnement pour BeginResize (fenetre sans bordure).
			enum class NkResizeEdge { NK_ResizeEdge_Left, NK_ResizeEdge_Right, NK_ResizeEdge_Top, NK_ResizeEdge_Bottom, NK_ResizeEdge_Top_Left, NK_ResizeEdge_Top_Right, NK_ResizeEdge_Bottom_Left, NK_ResizeEdge_Bottom_Right };
			void BeginResize(NkResizeEdge edge); ///< hand-off natif du redimensionnement par un bord
			// ⚠️ AUCUN `IsFullscreen()` N'EXISTE, nulle part (verifie le 2026-09-26).
			//    `IsMaximized()` et `IsMinimized()` existent, eux -- mais ils ne
			//    repondent PAS a la meme question : une fenetre plein ecran n'est ni
			//    maximisee ni minimisee. *Un renvoi vers une fonction au contrat
			//    different enverrait droit dans le piege suivant.*
			void SetFullscreen(bool fullscreen);

			// ── Decoration de la fenetre (bordure + barre de titre de l'OS) ──
			//
			// A l'execution, comme toute autre propriete de fenetre. Elle
			// n'etait reglable qu'a la CREATION (NkWindowConfig::frame), et sous
			// X11 elle etait meme purement ignoree : une application a barre de
			// titre custom se retrouvait avec DEUX jeux de boutons, les siens et
			// ceux du gestionnaire de fenetres.
			//
			// Mise en oeuvre : _MOTIF_WM_HINTS sous X11 (XLib/XCB),
			// zxdg_toplevel_decoration_v1 sous Wayland, style de fenetre sous
			// Win32. Sans effet la ou la notion n'existe pas (mobile, Web).
			void SetDecorated(bool decorated);
			bool IsDecorated() const;

			// ── Fenêtre discrète (outil flottant type tableau de références) ──
			//
			// Trois propriétés pensées ensemble : une fenêtre d'appoint qui reste
			// visible au-dessus du logiciel principal (topmost), qu'on estompe pour
			// voir au travers (opacité), voire qu'on laisse traverser par la souris
			// pour travailler dessous (click-through). Réglables aussi à la
			// CRÉATION via NkWindowConfig (évite le clignotement d'une fenêtre
			// créée « normale » puis corrigée une frame plus tard).
			//
			// Support par plateforme (l'intention est TOUJOURS mémorisée dans la
			// config pour que les getters restent cohérents) :
			//   - opacité      : Win32 (WS_EX_LAYERED + LWA_ALPHA), X11 XLib/XCB
			//                    (_NET_WM_WINDOW_OPACITY, respecté par les WM/
			//                    compositeurs courants), macOS (NSWindow.alphaValue).
			//                    Wayland : pas de protocole client → sans effet.
			//   - toujours-devant : Win32 (HWND_TOPMOST), X11 (_NET_WM_STATE_ABOVE),
			//                    macOS (NSFloatingWindowLevel). Wayland : pas de
			//                    protocole → sans effet.
			//   - click-through : Win32 (WS_EX_TRANSPARENT), macOS
			//                    (ignoresMouseEvents), Wayland (input region vide).
			//                    X11 : demande l'extension Shape (non liée) → sans
			//                    effet, chantier noté dans la ROADMAP.
			//   - mobile / Web / consoles : notions inexistantes → sans effet.

			/// Opacité globale de la fenêtre, contenu compris. [0..1], borné ;
			/// 1 = opaque. Indépendant de NkWindowConfig::transparent (qui, lui,
			/// rend le FOND composité : les deux se combinent).
			void SetOpacity(float32 opacity);
			float32 GetOpacity() const;

			// ── LA COULEUR DE FOND, APRES LA CREATION (26/09) ─────────────────
			//
			// `NkWindowConfig::bgColor` ne se reglait qu'a la creation. Rodolf a
			// demande a pouvoir en changer en cours de route — pour un theme
			// clair/sombre qui bascule, par exemple.
			//
			// ⚠️ ET CE SETTER LEVE UNE LIMITE QUE LA CONFIGURATION PORTE ENCORE.
			//    A la creation, la couleur alimente la brosse de la CLASSE de
			//    fenetre, nommee par `config.name` : deux fenetres de meme `name`
			//    et de `bgColor` differents partagent donc la brosse de la
			//    premiere, et la seconde recoit un refus nomme. Ce setter-ci pose
			//    une brosse PAR FENETRE, qui l'emporte sur celle de la classe :
			//    deux fenetres de meme `name` peuvent donc avoir deux fonds
			//    differents, a condition de passer par lui.
			//
			// ⚠️ CE FOND N'EST PEINT QUE SI PERSONNE NE PEINT PAR-DESSUS. Une
			//    application qui rend sa propre image a chaque tour couvre cette
			//    couleur : elle ne se voit alors qu'au redimensionnement et avant
			//    la premiere image. C'est le contrat d'un fond, pas un defaut.
			//
			// @param rgba Couleur au format 0xRRGGBBAA. L'alpha est ignore : une
			//             brosse GDI n'en a pas. Pour de la transparence, voyez
			//             `SetOpacity` et `NkWindowConfig::transparent`.
			void SetBackgroundColor(uint32 rgba);

			/// @brief La couleur de fond courante, 0xRRGGBBAA.
			uint32 GetBackgroundColor() const;

			/// La fenêtre reste au-dessus de toutes les fenêtres normales,
			/// même sans focus. L'utilisateur doit pouvoir le désactiver
			/// (c'est une option d'outil, jamais un état imposé).
			void SetAlwaysOnTop(bool onTop);
			bool IsAlwaysOnTop() const;

			/// La souris TRAVERSE la fenêtre : clics, molette et survol vont à la
			/// fenêtre du dessous. À coupler avec une opacité réduite, sinon la
			/// fenêtre semble « morte ». Prévoir une sortie clavier/raccourci
			/// global : une fois transparente aux clics, la fenêtre ne reçoit
			/// plus l'événement souris qui permettrait de la re-solidifier.
			void SetClickThrough(bool clickThrough);
			bool IsClickThrough() const;

			// ── Presse-papiers image (RGBA8 brut, cf. NkClipboardImage) ──
			//
			// Complète le presse-papiers texte ci-dessus, même philosophie :
			// Win32 = vrai presse-papiers OS (CF_DIBV5/CF_DIB, alpha préservé
			// quand la source le fournit) ; autres plateformes = fallback interne
			// à l'application (copier/coller intra-app) en attendant les
			// implémentations OS (X11 CLIPBOARD image/png, NSPasteboard,
			// wl_data_device — notées dans la ROADMAP).
			//
			// Limite Win32 assumée : les sources qui ne posent QU'un PNG (sans
			// DIB) ne sont pas lues — décoder du PNG exigerait NKImage, que
			// NKWindow ne tire pas. Dans la pratique, capture d'écran Windows et
			// navigateurs posent aussi un DIB.

			/// Dépose une image dans le presse-papiers. Retourne false si l'image
			/// est invalide ou si l'OS refuse.
			bool SetClipboardImage(const NkClipboardImage &image);
			/// Lit l'image du presse-papiers vers `out`. Retourne false s'il n'y
			/// a pas d'image (out est alors laissée vide/invalide).
			bool GetClipboardImage(NkClipboardImage &out) const;
			/// Vrai s'il y a une image disponible — test léger, sans copier les
			/// pixels (pour activer/griser un « Coller »).
			bool HasClipboardImage() const;

			bool SupportsOrientationControl() const;
			void SetScreenOrientation(NkScreenOrientation orientation);
			NkScreenOrientation GetScreenOrientation() const;
			void SetAutoRotateEnabled(bool enabled);
			bool IsAutoRotateEnabled() const;

			// --- Android specifics ---
			void SetHideSystemUI(bool hide); // Masquer status bar + navigation bar
			bool GetHideSystemUI() const;
			void SetLockOrientation(bool lock); // Emp�cher la rotation
			bool GetLockOrientation() const;

			// --- Souris ---
			// ⚠️ POUR *LIRE* LA POSITION DE LA SOURIS : `NkInput.MouseX()` /
			//    `MouseY()` dans **NKEvent** (NkEventDispatcher.h) -- il n'y a pas de
			//    getter ici. Ajoute le 2026-09-26 parce qu'un utilisateur a cherche
			//    la lecture la ou est l'ecriture, ce qui est le reflexe normal.
			//    *Une moitie de geste sans renvoi vers l'autre est un silence, pas
			//    une absence.*
			void SetMousePosition(uint32 x, uint32 y);

			// ── LA POSITION EN COORDONNEES **CLIENT** ────────────────────────────
			// POURQUOI ELLE EXISTE A COTE DE `SetMousePosition`, ET NE LA REMPLACE
			// PAS : `SetMousePosition` N'A PAS LE MEME CONTRAT SELON LA PLATEFORME.
			// Win32 appelle `SetCursorPos`, donc des coordonnees ECRAN ; XCB et XLib
			// font un warp RELATIF A LA FENETRE, donc des coordonnees fenetre. Le
			// meme appel avec les memes nombres ne designe pas le meme pixel. Aucun
			// appelant n'existait dans le depot, donc rien ne l'avait revele.
			// On N'Y TOUCHE PAS -- un appelant peut naitre ailleurs et compter sur
			// le contrat actuel. On AJOUTE celui qui a le meme sens partout.
			//
			// (x, y) est en pixels de la ZONE CLIENT, origine en haut a gauche.
			// Rend VRAI si le curseur a ete replace. Rend FAUX -- et le DIT dans le
			// journal -- si la plateforme ne sait pas le faire ou si l'appel systeme
			// echoue : jamais un repli muet, l'appelant doit pouvoir constater que
			// rien n'a bouge plutot que de croire que tout va bien.
			// ⚠️ POUR *LIRE* : `NkInput.MouseX()` / `MouseY()` (NKEvent) -- et elles
			//    sont en coordonnees CLIENT, donc elles s'accordent avec CELLE-CI,
			//    pas avec `SetMousePosition` dont le contrat varie par plateforme.
			//    C'est la paire coherente : ecrire ici, lire la.
			bool SetMousePositionClient(int32 x, int32 y);

			// ── LA MEME CHOSE, MAIS LA FENETRE EST NOMMEE (2026-09-26) ────────
			// Demandee par Rodolf : « un setter qui prend soit un id de fenetre
			// soit une fenetre elle-meme ». Elle rend EXPLICITE ce que
			// `SetMousePosition` avait d'implicite -- *sur quelle fenetre ?*
			//
			// ⚠️ ELLE DELEGUE, ELLE NE REIMPLEMENTE RIEN : un seul corps de code
			//    place le curseur, celui de `SetMousePositionClient`. *Plusieurs
			//    portes vers une seule implementation : tres bien. Deux
			//    implementations de la meme semantique : jamais.* Ce depot a paye
			//    trois secondes portes en deux jours, et elles ont toutes diverge.
			//
			// ⚠️ COORDONNEES CLIENT, SANS VARIANTE AMBIGUE. Une troisieme entree
			//    qui dirait juste « pose la souris » re-introduirait l'ambiguite
			//    ecran/fenetre deja payee au-dessus.
			//
			// ⚠️ ET POURQUOI ELLE N'EST PAS DANS `NkInput`, COMME PROPOSE :
			//    `NkInput` vit dans **NKEvent**, et **NKWindow depend de NKEvent**,
			//    pas l'inverse (NKEvent.jenga l. 28). Un setter dans NkInput qui
			//    appellerait NkWindow inverserait le graphe de dependances.
			//    *Le graphe impose la coupe.* L'en-tete de `NkInput` RENVOIE donc
			//    ici : les deux moities du geste restent nommees au meme endroit,
			//    ce qui etait le vrai besoin.
			friend bool NkPlaceMouseInWindow(NkWindow &window, int32 x, int32 y);

			void SetMousePosition(const math::NkVec2u &pos) {
				SetMousePosition(pos.x, pos.y);
			}

			// ⚠️ AUCUNE LECTURE DE LA VISIBILITE DU CURSEUR n'existe, nulle part.
			//    Et attention au contrat sous-jacent : sur Win32 `ShowCursor` est un
			//    COMPTEUR, pas un booleen -- deux appels a false demandent deux
			//    appels a true pour revenir. Le banc `NkWindowSonde` (essai I) le
			//    mesure en interrogeant le systeme, faute de getter.
			void ShowMouse(bool show);
			// 🔴 LE CHAMP DE LECTURE EXISTE ET PERSONNE NE L'ALIMENTE.
			//    `NkMouseInputState::captured` (NKEvent, NkEventState.h:583) est
			//    documente « Capture souris active (SetCapture / grab cursor) » --
			//    mais il n'est ecrit QUE par `Clear()`, qui le remet a `false`.
			//    **Personne ne le met jamais a `true`.** Mesure du 2026-09-26.
			//
			//    C'est pire qu'une absence de getter : un champ qui PROMET une
			//    information et rend toujours `false`. L'exposer via `NkInput`
			//    serait livrer un mensonge -- *un renvoi qui mente est pire que pas
			//    de renvoi*.
			//
			//    ET CE N'EST PAS UNE LIGNE A POSER : `CaptureMouse` est implemente
			//    PAR DORSAL (13 fichiers Platform/). Alimenter `captured` demanderait
			//    13 sites, ou une facade qui n'existe pas -- donc une decision, pas
			//    un branchement. En attendant : pour savoir si la capture est active,
			//    interroger le systeme (`GetCapture()` sur Win32), comme le fait
			//    `NkWindowSonde` essai I.
			void CaptureMouse(bool capture);

			// --- Curseur ---
			// Forme du curseur dans la zone client (consomm� par les UI : poign�e de
			// redimensionnement, lien cliquable, champ texte...). Mapp� sur les
			// curseurs natifs (Win32 IDC_*, etc.). IMPLEMENTEE SUR WIN32 SEULEMENT (26/09) : X11,
			// Wayland et macOS ecrivent un REFUS NOMME au journal ; mobile, web et
			// console sont sans objet. La phrase d avant -- "no-op sur mobile/web" --
			// est celle qu un utilisateur a lue avant de conclure que ses appels
			// etaient bons. Table : wiki/Runtime/NKWindow/Curseur-par-dorsal.md
			enum class NkCursorType {
				NK_CursorType_Arrow = 0,	///< fl�che standard
				NK_CursorType_Text_Input,	///< I-beam (saisie texte)
				NK_CursorType_Hand,		///< main (lien)
				NK_CursorType_Resize_Ns,	///< redimensionnement vertical  ↕
				NK_CursorType_Resize_We,	///< redimensionnement horizontal ↔
				NK_CursorType_Resize_Nwse, ///< diagonale ↘↖
				NK_CursorType_Resize_Nesw	///< diagonale ↗↙
			};
			// Persistant : � rappeler chaque frame avec le curseur voulu (sinon, sur
			// certaines plateformes, le syst�me le r�initialise � la fl�che).
			// ⚠️ AUCUN `GetCursor()` N'EXISTE, et ce n'est pas le manque le plus
			//    couteux ici : sur Win32 la forme est **reimposee a chaque mouvement**
			//    (WM_SETCURSOR), donc un getter renverrait ce qu'on a demande, pas ce
			//    que l'utilisateur voit. C'est ce qui a trompe un utilisateur reel le
			//    25/09. La table complete dorsal par dorsal :
			//    `wiki/Runtime/NKWindow/Curseur-par-dorsal.md`, et la demo
			//    `NkDemoCurseur` reproduit le piege a volonte.
			void SetCursor(NkCursorType cursor);

			// Empeche le curseur de sortir de la zone client de la fenetre
			// (clip rectangulaire). Indispensable pour les FPS / RTS qui
			// veulent tenir la souris en jeu sans qu'elle parte sur un autre
			// ecran. Cross-platform : implem native quand possible (Win32
			// ClipCursor, XLib XGrabPointer, ...), no-op sur les plateformes
			// sans curseur (mobile / web tactile).
			// ⚠️ AUCUNE LECTURE DU CONFINEMENT n'existe, nulle part. Le systeme, lui,
			//    sait repondre : `GetClipCursor()` sur Win32 -- c'est ainsi que
			//    `NkWindowSonde` (essai I) le mesure, faute de getter.
			//    ⚠️ Et le confinement SURVIT au processus s'il n'est pas relache :
			//    tout appelant doit appeler `ClipMouseToClient(false)` avant de
			//    quitter. `NkDemoCurseur` et `NkDemoDeltaSouris` le font.
			void ClipMouseToClient(bool clip);

			// --- Clavier logiciel (mobile : iOS / Android) ---
			// Type de clavier logiciel demand� � influe sur la disposition des
			// touches propos�es par l'OS (mapp� sur UIKeyboardType iOS / inputType
			// Android). Ignor� sur les plateformes � clavier physique.
			enum class NkSoftKeyboardType {
				NK_SoftKeyboardType_Default = 0, ///< clavier alphanum�rique standard
				NK_SoftKeyboardType_ASCII,		 ///< ASCII uniquement (identifiants, code)
				NK_SoftKeyboardType_Number,		 ///< pav� num�rique (chiffres)
				NK_SoftKeyboardType_Phone,		 ///< pav� t�l�phone
				NK_SoftKeyboardType_Email,		 ///< optimis� e-mail (� @ � accessible)
				NK_SoftKeyboardType_URL,		 ///< optimis� URL (� / � � .com � accessibles)
				NK_SoftKeyboardType_Decimal		 ///< num�rique avec s�parateur d�cimal
			};
			// Libell� / s�mantique de la touche de retour du clavier logiciel.
			enum class NkSoftKeyboardReturnKey { NK_SoftKeyboardReturnKey_Default = 0, NK_SoftKeyboardReturnKey_Done, NK_SoftKeyboardReturnKey_Go, NK_SoftKeyboardReturnKey_Next, NK_SoftKeyboardReturnKey_Search, NK_SoftKeyboardReturnKey_Send };

			// Options d'un clavier logiciel (valeurs par d�faut = saisie de texte
			// g�n�rique avec correction automatique).
			struct NkSoftKeyboardConfig {
					NkSoftKeyboardType type = NkSoftKeyboardType::NK_SoftKeyboardType_Default;
					NkSoftKeyboardReturnKey returnKey = NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Default;
					bool autocorrect = true;	 ///< correction/suggestions automatiques
					bool autocapitalize = false; ///< majuscule auto en d�but de phrase
					bool secure = false;		 ///< champ mot de passe (saisie masqu�e)
			};

			// Affiche le clavier logiciel (mobile) et d�marre une session de saisie.
			// La saisie est ensuite d�livr�e par le syst�me d'�v�nements :
			//   - NkTextInputEvent  pour chaque caract�re Unicode (via GetUtf8/GetCodepoint) ;
			//   - NkKeyPressEvent/NkKeyReleaseEvent pour NK_BACK (retour arri�re),
			//     NK_ENTER (retour) et NK_TAB (tabulation).
			// � appeler quand un champ texte prend le focus. No-op sur desktop
			// (clavier physique) et sur les backends sans clavier logiciel.
			// NB : pas de d�faut `= {}` ici � clang-mingw (Windows) refuse un
			// brace-init d'une struct imbriqu�e � initialiseurs par d�faut tant que
			// la classe englobante est incompl�te ("default member initializer for
			// 'type' needed within definition of enclosing class"). Pour un appel
			// "d�fauts", passer explicitement `NkSoftKeyboardConfig{}`.
			void ShowSoftKeyboard(const NkSoftKeyboardConfig &config);
			// Masque le clavier logiciel et termine la session de saisie. No-op
			// l� o� ShowSoftKeyboard l'est.
			void HideSoftKeyboard();
			// true si le clavier logiciel est actuellement affich� par cette fen�tre.
			bool IsSoftKeyboardVisible() const;

			// --- Composition IME (29/09) ---
			// La zone ou le texte se saisit, en PIXELS CLIENT : l'IME y ouvre sa
			// composition et place sa liste de candidats JUSTE DESSOUS, sans la
			// recouvrir. A rappeler quand le curseur du champ bouge.
			// IMPLEMENTEE SUR WIN32 (IMM32) ; ailleurs, un refus NOMME au journal,
			// une seule fois (NkWindowRefuseMethod). La composition elle-meme
			// arrive par NkTextCompositionEvent (NKEvent/NkTextCompositionEvent.h).
			void SetTextInputArea(int32 x, int32 y, int32 width, int32 height);
			// true : l'APPLICATION dessine la composition dans son champ (NKGui le
			// sait), et l'IME n'affiche plus la sienne. false (DEFAUT) : l'IME
			// garde sa fenetre de composition, comme avant ce jour -- une
			// application qui ne lit pas NkTextCompositionEvent ne perd rien.
			void SetImeInlineComposition(bool inlineComposition);
			bool GetImeInlineComposition() const;

			// --- Web / WASM ---
			void SetWebInputOptions(const NkWebInputOptions &options);
			NkWebInputOptions GetWebInputOptions() const;

			// --- OS extras ---
			// ⚠️ AUCUN `GetProgress()` N'EXISTE, ni ici ni dans NKEvent (verifie le
			//    2026-09-26). La valeur n'est pas conservee : elle est poussee au
			//    systeme (barre des taches, dock) et oubliee. Un appelant qui a besoin
			//    de la relire doit la garder lui-meme.
			void SetProgress(float progress);

			// --- Safe Area (mobile) ---
			NkSafeAreaInsets GetSafeAreaInsets() const;

			// --- Surface graphique ---
			NkSurfaceDesc GetSurfaceDesc() const;

			// Platform data — accessed directly by backend .cpp files
			struct NkWindowData mData;

			// Config accessible aux backends (.cpp plateforme), comme mData : permet
			// aux callbacks libres (ex. Wayland configure) de synchroniser la config.
			NkWindowConfig &ConfigData() noexcept {
				return mConfig;
			}

		private:
			NkWindowId mId = 0;
			bool mIsOpen = false;
			NkWindowConfig mConfig;
			NkError mLastError;
	};

	// ⚠️ LA PORTE NOMMEE : delegation pure vers NkWindow::SetMousePositionClient.
	//    Voir le commentaire sur sa declaration `friend` dans la classe.
	//    Elle est DEHORS de la classe : c'est une fonction libre, pas une
	//    methode -- elle nomme la fenetre dans sa signature.
	inline bool NkPlaceMouseInWindow(NkWindow &window, int32 x, int32 y) {
		return window.SetMousePositionClient(x, y);
	}

} // namespace nkentseu
