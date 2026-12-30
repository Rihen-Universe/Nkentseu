/**
 * @file NkWindowConfig.h
 * @brief Configuration de création d'une fenêtre : position, taille, comportement, apparence, identité, mobile et web.
 * @details Changement par rapport à la version précédente :
 *          → Ajout du champ `surfaceHints` (NkSurfaceHints).
 *            Ce champ est optionnel. Laisser vide pour Vulkan, DirectX, Metal,
 *            Software, EGL. Rempli automatiquement par
 *            NkGraphicsContextFactory::PrepareWindowConfig() pour OpenGL/GLX.
 * @ingroup NKWindow
 * @note Explication détaillée : Docs/reference/fr/NKWindow/NkWindowConfig.md.
 * @note La taille est toujours la zone client ; la position est toujours le coin haut-gauche de la fenêtre, cadre
 *       compris.
 * @note Tous les réglages ne sont pas tenus par tous les dorsaux : un réglage demandé et non tenu sort au journal en
 *       refus nommé (voir NkWindowAudit.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWINDOWCONFIG_H__
#define __NKENTSEU_NKWINDOW_NKWINDOWCONFIG_H__

#include "NkTypes.h"
#include "NKEvent/NkSafeArea.h"
#include "NkSurfaceHint.h"					  // ← seul ajout d'include
#include "NKContainers/Sequential/NkVector.h" // NkWindowIconImage (pixels de l'icone)

namespace nkentseu {

	/**
	 * @struct NkWebInputOptions
	 * @brief Options de capture des entrées pour le dorsal web (clavier, souris, toucher, raccourcis du navigateur,
	 * menu contextuel).
	 * @ingroup NKWindow
	 */
	struct NkWebInputOptions {
			bool captureKeyboard = true; ///< Vrai : le clavier est capté.
			bool allowBrowserShortcuts = true; ///< Vrai : les raccourcis du navigateur restent actifs.
			bool captureMouseMove = true; ///< Vrai : les déplacements de la souris sont captés.
			bool captureMouseLeft = true; ///< Vrai : le bouton gauche est capté.
			bool captureMouseMiddle = true; ///< Vrai : le bouton du milieu est capté.
			bool captureMouseRight = false; ///< Vrai : le bouton droit est capté.
			bool captureMouseWheel = true; ///< Vrai : la molette est captée.
			bool captureTouch = true; ///< Vrai : le toucher est capté.
			bool preventContextMenu = false; ///< Vrai : le menu contextuel du navigateur est bloqué.
	};

	// -------------------------------------------------------------------------
	// NkNativeWindowOptions
	// Options natives avancées (cross-backend via handles opaques).
	//
	// Interprétation des handles:
	//   - Windows : externalWindowHandle/parentWindowHandle = HWND
	//   - XLib    : externalWindowHandle/parentWindowHandle = ::Window
	//   - XCB     : externalWindowHandle/parentWindowHandle = xcb_window_t
	//   - Wayland : externalWindowHandle = non supporte, parentWindowHandle = xdg_toplevel*
	//   - macOS   : externalWindowHandle/parentWindowHandle = NSWindow*
	//   - iOS     : externalWindowHandle = UIWindow*, parentWindowHandle = UIView*
	//   - Android : externalWindowHandle = ANativeWindow*
	//   - Web     : externalWindowHandle = const char* (canvas selector, ex: "#canvas")
	//   - UWP/Xbox/Noop : externalWindowHandle = handle opaque
	//
	// externalDisplayHandle est utilisé uniquement quand nécessaire:
	//   - XLib : Display*
	//   - XCB  : xcb_connection_t*
	//   - Wayland : wl_display*
	//   - macOS : NSScreen*
	//   - iOS   : UIScreen* (création interne uniquement)
	//   - Android : android_app* (optionnel)
	//   - Web : const char* (canvas selector alternatif)
	// -------------------------------------------------------------------------
	/**
	 * @struct NkNativeWindowOptions
	 * @brief Options natives avancées de création de fenêtre, par poignées opaques valables pour tous les dorsaux.
	 * @note Poignées externes : Windows HWND ; XLib ::Window ; XCB xcb_window_t ; Wayland (parent seulement)
	 * xdg_toplevel* ; macOS NSWindow* ; iOS UIWindow* (externe) et UIView* (parent) ; Android ANativeWindow* ; web
	 * const char* (sélecteur du canevas, par exemple "#canvas") ; UWP, Xbox et Noop : poignée opaque.
	 * @note externalDisplayHandle ne sert que si besoin : XLib Display*, XCB xcb_connection_t*, Wayland wl_display*,
	 * macOS NSScreen*, iOS UIScreen* (création interne seulement), Android android_app* (facultatif), web sélecteur de
	 * canevas alternatif.
	 * @ingroup NKWindow
	 */
	struct NkNativeWindowOptions {
			/// @brief Vrai : NKWindow s'attache à une fenêtre existante au lieu d'en créer une.
			bool useExternalWindow = false;
			uintptr externalWindowHandle = 0; ///< Fenêtre native existante.
			uintptr externalDisplayHandle = 0; ///< Affichage natif existant.

			uintptr parentWindowHandle = 0; ///< Fenêtre native parente.
			bool utilityWindow = false; ///< Vrai : fenêtre utilitaire.

			/// @brief Win32 seulement : copie le format de pixel de ce HWND avant la création du contexte WGL.
			uintptr win32PixelFormatShareWindowHandle = 0;
	};

	// -------------------------------------------------------------------------
	// NkWindowIconImage : UNE taille de l'icone de la fenetre, en pixels bruts.
	//
	// RGBA8 nu (width*height*4 octets, lignes du HAUT vers le bas, alpha NON
	// premultiplie) et non un fichier : NKWindow ne depend PAS de NKImage (meme
	// choix que NkClipboardImage). L'application, qui sait decoder son image,
	// donne les tailles qu'elle veut ; le systeme choisit celle qui lui convient.
	// -------------------------------------------------------------------------
	/**
	 * @struct NkWindowIconImage
	 * @brief Une taille de l'icône de la fenêtre, en pixels bruts RGBA8 (lignes du haut vers le bas, alpha non
	 * prémultiplié).
	 * @note Des pixels et non un fichier : NKWindow ne dépend pas de NKImage. L'application donne les tailles qu'elle
	 * veut, le système choisit celle qui lui convient.
	 * @ingroup NKWindow
	 */
	struct NkWindowIconImage {
			uint32 width = 0; ///< Largeur en pixels.
			uint32 height = 0; ///< Hauteur en pixels.
			NkVector<uint8> pixels; ///< RGBA8, taille = width * height * 4

			/**
			 * @fn IsValid
			 * @brief Dit si l'image est utilisable.
			 * @return true si la largeur et la hauteur sont non nulles et que pixels contient exactement width * height
			 * * 4 octets.
			 */
			bool IsValid() const {
				return width > 0 && height > 0 && pixels.Size() == static_cast<usize>(width) * height * 4u;
			}
	};

	// ═══════════════════════════════════════════════════════════════════════
	// LE CONTRAT TAILLE / POSITION : ecrit le 25/09/2026, apres un defaut qui a
	// vecu des mois : `SetSize(GetSize())` n'etait PAS l'identite, et la fenetre
	// des editeurs grossissait de +16 px en largeur et +39 en hauteur A CHAQUE
	// LANCEMENT (ils sauvent leur geometrie a la fermeture et la restaurent au
	// demarrage). Signature d'un cote qui parle CLIENT et d'un autre FENETRE.
	//
	//   LA TAILLE EST TOUJOURS LA ZONE **CLIENT** : la surface ou l'on dessine,
	//   sans barre de titre ni bordure.
	//     `width` / `height`, `minWidth` / `minHeight`, `maxWidth` / `maxHeight`,
	//     `NkWindow::GetSize()`, `NkWindow::SetSize()`.
	//     C'est aussi la taille de la swapchain : demander 1280x720 donne
	//     1280x720 pixels a peindre, sur toutes les plateformes.
	//
	//   LA POSITION EST TOUJOURS LE COIN HAUT-GAUCHE DE LA **FENETRE** : cadre
	//   compris, parce que c'est le seul point que l'utilisateur voit et que le
	//   systeme sait placer.
	//     `x` / `y`, `NkWindow::GetPosition()`, `NkWindow::SetPosition()`.
	//
	// Consequences a connaitre :
	//   • `SetSize(GetSize())` est une IDENTITE. Dix cycles ne deplacent rien.
	//     C'est le critere que mesure `NkWindowSonde` (essai G).
	//   • une fenetre SANS CADRE a fenetre == client : la conversion ne doit
	//     RIEN ajouter, et c'est la garde qui manquait aux deux tiers des sites.
	//   • la conversion client -> fenetre n'existe qu'a UN endroit par dorsal.
	//     Si vous en ecrivez une deuxieme, vous reintroduisez ce defaut.
	// ═══════════════════════════════════════════════════════════════════════
	//
	// NkWindowConfig
	//
	// ⚠️ TOUS CES REGLAGES NE SONT PAS TENUS PAR TOUS LES DORSAUX, et c'est
	//    ecrit noir sur blanc : `wiki/Runtime/NKWindow/Proprietes-par-dorsal.md`
	//    donne la table de verite propriete x dorsal (agit / silence / refus
	//    nomme / sans objet). Elle existe parce qu'un utilisateur a pose
	//    `resizable = false`, vu sa fenetre se redimensionner quand meme, et
	//    cherche l'erreur chez lui pendant que le defaut etait chez nous.
	//
	// ⚠️ DEPUIS LE 25/09/2026, UN REGLAGE NON TENU LE DIT. Si la valeur
	//    demandee differe du defaut et que le dorsal ne l'honore pas, un REFUS
	//    NOMME sort au journal, une fois, avec le nom du champ et celui de la
	//    plateforme (voir `NkWindowAudit.h`). Si votre reglage ne produit rien
	//    et que le journal est muet, le defaut est ailleurs que dans ce struct.
	//
	// ⚠️ UN ACCESSEUR DECRIT LE MONDE, PAS NOTRE MEMOIRE. `IsAlwaysOnTop()`,
	//    `GetOpacity()`, `IsClickThrough()` rendent ce que la fenetre EST : donc
	//    `false` / `1.0` / `false` la ou la propriete n'a pas ete appliquee, et
	//    la ou il n'y a pas (ou plus) de fenetre native.
	// -------------------------------------------------------------------------
	/**
	 * @struct NkWindowConfig
	 * @brief Configuration de création d'une fenêtre, à remplir avant NkWindow::Create.
	 * @note Contrat taille et position : width, height, minWidth, minHeight, maxWidth, maxHeight et
	 * NkWindow::GetSize/SetSize parlent de la zone client (c'est aussi la taille de la swapchain) ; x, y et
	 * NkWindow::GetPosition/SetPosition parlent du coin haut-gauche de la fenêtre, cadre compris. SetSize(GetSize())
	 * est une identité, et la conversion client vers fenêtre n'existe qu'à un endroit par dorsal.
	 * @note Un accesseur décrit le monde, pas la mémoire de NKWindow : IsAlwaysOnTop(), GetOpacity() et
	 * IsClickThrough() rendent false, 1.0 et false là où la propriété n'a pas été appliquée ou là où il n'y a pas de
	 * fenêtre native.
	 * @note Table de vérité propriété par dorsal : wiki/Runtime/NKWindow/Proprietes-par-dorsal.md.
	 * @ingroup NKWindow
	 */
	struct NkWindowConfig {
			/// @brief --- Position et taille ---
			/// x, y      : coin haut-gauche de la FENETRE (cadre compris)
			/// width,    : taille de la zone CLIENT (surface dessinable)
			/// height : cf. LE CONTRAT ci-dessus. Ne pas melanger.
			int32 x = 100;
			int32 y = 100; ///< Ordonnée du coin haut gauche de la fenêtre, cadre compris.
			uint32 width = 1280; ///< Largeur de la zone client.
			uint32 height = 720; ///< Hauteur de la zone client.
			uint32 minWidth = 160; ///< Largeur minimale.
			uint32 minHeight = 90; ///< Hauteur minimale.
			uint32 maxWidth = 0xFFFF; ///< Largeur maximale.
			uint32 maxHeight = 0xFFFF; ///< Hauteur maximale.

			/// @brief --- Comportement ---
			bool centered = true;
			bool resizable = true; ///< Redimensionnable.
			bool movable = true; ///< Déplaçable.
			bool closable = true; ///< Fermable.
			bool minimizable = true; ///< Réductible.
			bool maximizable = true; ///< Agrandissable.
			bool canFullscreen = true; ///< Plein écran permis.
			bool fullscreen = false; ///< Ouverte en plein écran.
			bool modal = false; ///< Modale.
			bool vsync = true; ///< Synchronisation verticale.
			bool dropEnabled = false; ///< Dépôt de fichiers accepté.
			/// @brief Orientation de l'écran.
			NkScreenOrientation screenOrientation = NkScreenOrientation::NK_ScreenOrientation_Auto;

			/// @brief --- Apparence ---
			bool frame = true;
			bool hasShadow = true; ///< Ombre.
			bool transparent = false; ///< Fond transparent.
			bool visible = true; ///< Visible à la création.
			uint32 bgColor = 0x141414FF; ///< Couleur de fond (0xRRGGBBAA).

			// ── Fenêtre discrète (outils flottants type tableau de références) ──
			// Ces trois réglages existent aussi à l'exécution (SetAlwaysOnTop,
			// SetOpacity, SetClickThrough) ; les poser ici évite le clignotement
			// d'une fenêtre créée « normale » puis corrigée une frame plus tard.
			// Support par plateforme : voir la doc des méthodes dans NkWindow.h.
			bool alwaysOnTop = false;  ///< reste au-dessus des autres fenêtres
			bool clickThrough = false; ///< transparente aux clics (la souris traverse)
			float32 opacity = 1.0f;	   ///< opacité globale [0..1], 1 = opaque

			// ── FENETRE QUI NE PREND PAS LE FOCUS (25/09) ────────────────────
			// Elle s'affiche, elle se rend, mais elle ne devient PAS la fenetre active :
			// le clavier et les clics restent a ce que l'utilisateur faisait. C'est le
			// besoin des fenetres de MESURE.
			//
			// POURQUOI (deux faux defauts en une nuit, 24/09) : une sonde qui passe au
			// premier plan recoit les clics et les frappes de l'utilisateur. Une demande
			// est partie d'un composeur que personne n'avait valide ; un presse-papiers a
			// ete ecrit, et on en a conclu a tort que l'envoi copiait. **Une sonde qui
			// recoit de l'entree humaine ne mesure plus le produit : elle fabrique des
			// defauts qui n'existent pas.**
			//
			// ⚠️ CE N'EST PAS `clickThrough`. Celle-la laisse la souris TRAVERSER la
			//    fenetre (elle atteint ce qu'il y a dessous) ; celle-ci garde les clics
			//    QUI LA VISENT et refuse seulement de VOLER LE FOCUS. Deux besoins
			//    voisins, deux styles differents.
			//
			// ⚠️ PORTEE REELLE, PAR PLATEFORME -- et ce qui n'est pas tenu est REFUSE A
			//    VOIX HAUTE au lieu d'etre ignore :
			//      Win32  : WS_EX_NOACTIVATE + SW_SHOWNOACTIVATE. Tenu.
			//      autres : NON TENU aujourd'hui. Le dorsal ecrit un refus nomme dans le
			//               journal au lieu de laisser croire que la fenetre est
			//               discrete -- un reglage affiche qui ne change rien est pire
			//               qu'un reglage absent.
			bool noActivate = false; ///< ne prend jamais le focus (fenetres de mesure)

			/// @brief --- Identité ---
			NkString title = "NkWindow";
			NkString name = "NkApp"; ///< Nom de l'application.
			NkString iconPath; ///< Chemin de l'icône.
			/// @brief (08/10) L'ICONE EN PIXELS, une ou plusieurs tailles (16, 32, 48...).
			///
			/// ⚠️ `iconPath` ET `iconImages` NE SONT PAS LA MEME PORTE, et aucun dorsal
			///    ne tient les deux :
			///      XLib, XCB : `iconImages` -> _NET_WM_ICON (barre des taches,
			///                  Alt+Tab). `iconPath` y est REFUSE A VOIX HAUTE : le
			///                  serveur X n'a pas d'icone « par fichier » et NKWindow
			///                  ne decode pas d'image. Avant le 08/10 il etait ignore
			///                  en silence, et la fenetre n'avait pas d'icone.
			///      Win32     : `iconPath` (un .ico, LoadImageW) ; sans lui, l'icone
			///                  embarquee dans l'exe. `iconImages` n'y est pas lu.
			///      Cocoa, Web: `iconPath`. `iconImages` n'y est pas lu.
			NkVector<NkWindowIconImage> iconImages;
			NkNativeWindowOptions native; ///< Options de la fenêtre native.

			/// @brief --- Mobile / Safe Area ---
			bool respectSafeArea = true;

			// --- Android specifics ---
			bool hideSystemUI = false;	  ///< Masquer status bar + navigation bar
			bool lockOrientation = false; ///< Empêcher la rotation
			/// @brief (02/12/2026) L'IMAGE SOUS LA DÉCOUPE (l'encoche, le trou de la caméra) : vrai, la
			///        fenêtre s'étend sous la découpe des bords COURTS, en portrait comme en paysage (Android 9, API
			///        28+ : LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES). La zone sûre (GetSafeAreaInsets) dit alors où
			///        est la découpe, pour que l'interface l'évite. Faux (le défaut) : rien ne change, le système
			///        laisse une bande noire en paysage (le mode DEFAULT). Ignoré hors d'Android.
			bool cutoutShortEdges = false;
			/// @brief (02/12/2026) « LIBRE » : vrai, NK_ScreenOrientation_Auto suit le capteur EN
			///        RESPECTANT le verrou de rotation que l'utilisateur a mis sur son téléphone (Android :
			///        SCREEN_ORIENTATION_FULL_USER, 13). Faux (le défaut) : AUTO suit le capteur même verrou mis
			///        (SCREEN_ORIENTATION_FULL_SENSOR, 10), comme avant. Lu à chaque SetScreenOrientation : changer ce
			///        champ (ConfigData()) puis rappeler SetScreenOrientation(AUTO) passe de « capteur » à « libre » en
			///        cours de jeu. Ignoré hors d'Android.
			bool autoRotateRespectsUserLock = false;
			/// @brief (06/12/2026) PAYSAGE ET PORTRAIT DANS LES DEUX SENS (Android). Vrai : une demande
			///        NK_ScreenOrientation_Landscape pose SCREEN_ORIENTATION_SENSOR_LANDSCAPE (6 : le paysage, d'un
			///        cote ou de l'autre selon le capteur) et PORTRAIT pose SENSOR_PORTRAIT (7 : le portrait, a
			///        l'endroit ou a l'envers). Faux (le defaut : rien ne change pour les autres applications) :
			///        LANDSCAPE (0) et PORTRAIT (1), un seul sens. Lu a chaque SetScreenOrientation. Ignore hors
			///        d'Android.
			bool orientationBothSides = false;

			/// @brief --- Web / WASM ---
			NkWebInputOptions webInput;

			// ── Hints de surface ────────────────────────────────────────────────────
			// Remplis par NkGraphicsContextFactory::PrepareWindowConfig() AVANT Create().
			// NkWindow transmet ces hints au backend platform (XLib, XCB…)
			// sans les interpréter.
			// Pour la grande majorité des cas (Vulkan, Metal, DirectX, Software,
			// OpenGL/WGL, OpenGL/EGL) : laisser vide, ne rien faire.
			// Pour OpenGL/GLX sur Linux uniquement : appeler PrepareWindowConfig().
			NkSurfaceHints surfaceHints; ///< ← seul ajout dans ce struct
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKWINDOWCONFIG_H__
