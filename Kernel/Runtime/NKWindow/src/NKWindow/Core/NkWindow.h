// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKWINDOW_H__

// =============================================================================
// NkWindow.h
// Classe publique Window : implémentation concrète.
// Les membres platform-spécifiques sont encapsulés dans NkWindowData,
// défini par le backend platform (NkWin32Window.h, NkXLibWindow.h…).
//
// Usage :
//   nkentseu::NkInitialize();
//   nkentseu::NkWindowConfig cfg; cfg.title = "Hello";
//   nkentseu::NkWindow window(cfg);
//   while (window.IsOpen()) {
//       nkentseu::NkEvents().PollEvents();
//       /* render */
//   }
//   nkentseu::NkClose();
// =============================================================================

/**
 * @file NkWindow.h
 * @brief Fenêtre publique multiplateforme : cycle de vie, taille et position, presse-papiers, souris, curseur, clavier
 * logiciel, IME et surface graphique.
 * @ingroup NKWindow
 * @note Les membres propres à une plateforme sont encapsulés dans NkWindowData, défini par le dorsal (NkWin32Window.h,
 * NkXLibWindow.h...).
 * @note Usage : NkInitialize(), puis NkWindow window(cfg), puis une boucle while (window.IsOpen()) {
 * NkEvents().PollEvents(); }, puis NkClose().
 */

#include "NkWindowConfig.h"
#include "NKEvent/NkSafeArea.h"
#include "NkSurface.h"
#include "NKEvent/NkWindowId.h"
#include "NKEvent/NkSystemEvent.h" // NkDisplayInfo, NkDisplayChange (énumération moniteurs)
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
	// NkClipboardImage : image du presse-papiers en pixels bruts.
	//
	// RGBA8 nu (width*height*4 octets, lignes du HAUT vers le bas) et non un
	// NkImage : NKWindow ne dépend PAS de NKImage (le fenêtrage n'a pas à tirer
	// les 12 codecs). Même choix que NkDropImageData côté NKEvent. L'application
	// qui veut un NkImage recopie les pixels (NkImage::Create + memcpy).
	// ---------------------------------------------------------------------------
	/**
	 * @struct NkClipboardImage
	 * @brief Image du presse-papiers en pixels bruts RGBA8 (lignes du haut vers le bas).
	 * @note Pixels bruts et non un NkImage : NKWindow ne dépend pas de NKImage (même choix que NkDropImageData côté
	 * NKEvent). L'application qui veut un NkImage recopie les pixels.
	 * @ingroup NKWindow
	 */
	struct NkClipboardImage {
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

	// ---------------------------------------------------------------------------
	// NkWindow : façade de fenêtre cross-plateforme
	// ---------------------------------------------------------------------------

	/**
	 * @class NkWindow
	 * @brief Façade de fenêtre multiplateforme ; non copiable, déplaçable.
	 * @ingroup NKWindow
	 */
	class NkWindow {
		public:
			/// @brief Construit une fenêtre fermée ; Create l'ouvre.
			NkWindow();
			/// @brief Construit la fenêtre et l'ouvre par Create.
			/// @param config Configuration de la fenêtre.
			explicit NkWindow(const NkWindowConfig &config);
			/// @brief Ferme la fenêtre si elle est encore ouverte.
			~NkWindow();

			/// @brief Copie interdite : une fenêtre possède sa fenêtre native.
			NkWindow(const NkWindow &) = delete;
			/// @brief Affectation par copie interdite, pour la même raison.
			NkWindow &operator=(const NkWindow &) = delete;
			/// @brief Déplacement : la fenêtre native passe à la nouvelle instance.
			NkWindow(NkWindow &&) = default;
			/**
			 * @fn operator=
			 * @brief Déplace une fenêtre dans une autre.
			 * @return Cette fenêtre.
			 */
			NkWindow &operator=(NkWindow &&) = default;

			// --- Cycle de vie ---
			/**
			 * @fn Create
			 * @brief Crée la fenêtre native.
			 * @param config Configuration de création.
			 * @return true si la fenêtre native a été obtenue ; sinon GetLastError() dit pourquoi.
			 */
			bool Create(const NkWindowConfig &config);
			/**
			 * @fn Close
			 * @brief Ferme la fenêtre native.
			 */
			void Close();
			/**
			 * @fn IsOpen
			 * @brief Dit si la fenêtre est ouverte.
			 * @return true si la fenêtre n'a pas été fermée.
			 */
			bool IsOpen() const;
			/**
			 * @fn IsValid
			 * @brief Dit si la fenêtre est ouverte et possède une fenêtre native.
			 * @return true si elle est ouverte et que la poignée native existe.
			 */
			bool IsValid() const;

			// --- Identifiant ---
			/**
			 * @fn GetId
			 * @brief Donne l'identifiant de la fenêtre dans le registre de NkWESystem.
			 * @return L'identifiant.
			 */
			NkWindowId GetId() const {
				return mId;
			}

			// --- Propriétés ---
			/**
			 * @fn GetTitle
			 * @brief Donne le titre de la fenêtre.
			 * @return Le titre.
			 */
			NkString GetTitle() const;
			/**
			 * @fn SetTitle
			 * @brief Change le titre de la fenêtre.
			 * @param title Nouveau titre.
			 */
			void SetTitle(const NkString &title);
			/**
			 * @fn GetSize
			 * @brief Donne la taille de la zone client, en pixels : la surface dessinable, sans barre de titre ni
			 * bordure.
			 * @return La taille client, interrogée au système et non à la configuration.
			 * @note SetSize(GetSize()) est une identité : c'est le contrat, et il est mesuré (NkWindowSonde, essai G).
			 * Voir le bloc « Le contrat taille et position » en tête de NkWindowConfig.h.
			 */
			math::NkVec2u GetSize() const;
			/**
			 * @fn GetPosition
			 * @brief Donne le coin haut-gauche de la fenêtre, cadre compris, en pixels écran.
			 * @return La position.
			 */
			math::NkVec2u GetPosition() const;
			/**
			 * @fn GetDpiScale
			 * @brief Donne l'échelle DPI de la fenêtre.
			 * @return L'échelle (1.0 = 96 DPI).
			 */
			float32 GetDpiScale() const;
			/**
			 * @fn GetDisplaySize
			 * @brief Donne la taille de l'écran.
			 * @return La taille de l'écran, en pixels.
			 * @note Win32 : l'écran principal (SM_CXSCREEN, SM_CYSCREEN) ; pour l'écran qui porte la fenêtre, utiliser
			 * GetCurrentMonitor().
			 */
			math::NkVec2u GetDisplaySize() const;
			/**
			 * @fn GetDisplayPosition
			 * @brief Donne la position de l'écran dans le bureau virtuel.
			 * @return La position de l'écran.
			 * @note Win32 : toujours (0, 0).
			 */
			math::NkVec2u GetDisplayPosition() const;
			/**
			 * @fn GetLastError
			 * @brief Donne la dernière erreur de la fenêtre.
			 * @return L'erreur ; IsOk() vaut true s'il n'y en a pas.
			 */
			NkError GetLastError() const;
			/**
			 * @fn GetConfig
			 * @brief Donne une copie de la configuration de la fenêtre.
			 * @return La configuration.
			 */
			NkWindowConfig GetConfig() const;

			// --- Moniteurs / Display (hot-plug + DPI runtime) ---
			// Énumère tous les moniteurs connectés. Recalcule à chaque appel
			// (reflète l'état courant, utile après un NkSystemDisplayEvent de
			// hot-plug). Le premier élément n'est pas garanti d'être le primaire :
			// utiliser NkDisplayInfo::isPrimary pour l'identifier.
			/**
			 * @fn EnumerateMonitors
			 * @brief Énumère tous les moniteurs connectés ; recalculé à chaque appel pour refléter l'état courant
			 * (utile après un NkSystemDisplayEvent de branchement à chaud).
			 * @return Les moniteurs ; le premier n'est pas garanti d'être le principal : utiliser
			 * NkDisplayInfo::isPrimary.
			 */
			NkVector<NkDisplayInfo> EnumerateMonitors() const;
			// Moniteur qui contient (majoritairement) cette fenêtre. Sur les
			// plateformes mono-écran (mobile/web) retourne l'écran courant.
			/**
			 * @fn GetCurrentMonitor
			 * @brief Donne le moniteur qui contient, en majorité, cette fenêtre.
			 * @return Le moniteur ; sur les plateformes à écran unique (mobile, web), l'écran courant.
			 */
			NkDisplayInfo GetCurrentMonitor() const;
			// Nombre de moniteurs connectés (>= 1 si au moins un écran).
			/**
			 * @fn GetMonitorCount
			 * @brief Compte les moniteurs connectés.
			 * @return Le nombre de moniteurs (au moins 1 s'il y a un écran).
			 */
			uint32 GetMonitorCount() const;

			// --- Manipulation ---
			/**
			 * @fn SetSize
			 * @brief Pose la taille de la zone client ; le cadre est ajouté par le dorsal, à un seul endroit, jamais
			 * par l'appelant.
			 * @param width Largeur client, en pixels.
			 * @param height Hauteur client, en pixels.
			 */
			void SetSize(uint32 width, uint32 height);

			/**
			 * @fn SetSize
			 * @brief Pose la taille de la zone client ; variante à vecteur de SetSize(width, height).
			 * @param size Taille client, en pixels.
			 */
			void SetSize(const math::NkVec2u &size) {
				SetSize(size.x, size.y);
			}

			/**
			 * @fn SetPosition
			 * @brief Pose le coin haut-gauche de la fenêtre, cadre compris.
			 * @param x Abscisse écran, en pixels.
			 * @param y Ordonnée écran, en pixels.
			 */
			void SetPosition(int32 x, int32 y);

			/**
			 * @fn SetPosition
			 * @brief Pose le coin haut-gauche de la fenêtre ; variante à vecteur de SetPosition(x, y).
			 * @param pos Position écran, en pixels.
			 */
			void SetPosition(const math::NkVec2u &pos) {
				SetPosition(pos.x, pos.y);
			}

			// ⚠️ AUCUN `IsVisible()` N'EXISTE, NI ICI NI DANS NKEvent. Verifie le
			//    2026-09-26, site par site. Ce n'est pas un renvoi omis : il n'y a
			//    rien ou renvoyer. Pour savoir si la fenetre est affichee, il faut
			//    suivre soi-meme ce qu'on a demande -- ou ajouter le getter.
			/**
			 * @fn SetVisible
			 * @brief Montre ou cache la fenêtre.
			 * @param visible true pour montrer, false pour cacher.
			 * @note Aucun IsVisible() n'existe, ni ici ni dans NKEvent : pour savoir si la fenêtre est affichée, suivre
			 * soi-même ce qu'on a demandé.
			 */
			void SetVisible(bool visible);
			/**
			 * @fn Minimize
			 * @brief Réduit la fenêtre dans la barre des tâches.
			 */
			void Minimize();
			/**
			 * @fn Maximize
			 * @brief Agrandit la fenêtre.
			 */
			void Maximize();
			/**
			 * @fn Restore
			 * @brief Rend à la fenêtre sa taille normale après réduction ou agrandissement.
			 */
			void Restore();
			/**
			 * @fn IsMaximized
			 * @brief Dit si la fenêtre est agrandie (utile pour une barre de titre dessinée).
			 * @return true si la fenêtre est agrandie.
			 */
			bool IsMaximized() const; ///< true si la fenetre est maximisee (pour barre de titre custom)
			/**
			 * @fn IsMinimized
			 * @brief Dit si la fenêtre est réduite dans la barre des tâches.
			 * @return true si la fenêtre est réduite.
			 * @note À interroger avant de rendre ou de redimensionner : une fenêtre réduite garde un rectangle de
			 * remplacement non nul (environ 160x28 sous Windows), donc tester la taille ne détecte jamais la réduction.
			 */
			bool IsMinimized() const;
			/**
			 * @fn BeginDragMove
			 * @brief Passe la main au système pour déplacer la fenêtre (barre de titre dessinée, fenêtre sans bordure).
			 */
			void BeginDragMove(); ///< hand-off natif du deplacement (barre de titre custom, fenetre sans bordure)
			// Presse-papiers texte (UTF-8). Win32 = vrai presse-papiers OS ; autres
			// plateformes = fallback interne a l'application (copier/coller intra-app).
			/**
			 * @fn SetClipboardText
			 * @brief Dépose du texte UTF-8 dans le presse-papiers.
			 * @param text Texte à déposer.
			 * @note Win32 : vrai presse-papiers du système ; autres plateformes : repli interne à l'application
			 * (copier-coller dans l'application seulement).
			 */
			void SetClipboardText(const NkString &text);
			/**
			 * @fn GetClipboardText
			 * @brief Lit le texte UTF-8 du presse-papiers.
			 * @return Le texte ; vide s'il n'y en a pas.
			 */
			NkString GetClipboardText() const;
			/**
			 * @fn GetClipboardImage
			 * @brief Lit l'image du presse-papiers (un bitmap copié : capture, navigateur) en RGBA 8 bits, du haut vers
			 * le bas.
			 * @param rgba Reçoit les pixels.
			 * @param w Reçoit la largeur.
			 * @param h Reçoit la hauteur.
			 * @param reason Reçoit le motif quand la réponse est false.
			 * @return false s'il n'y a pas d'image ou si la plateforme ne sait pas, avec son motif (jamais en silence).
			 * @note Win32 lit CF_DIBV5 puis CF_DIB (24 et 32 bits).
			 */
			bool GetClipboardImage(NkVector<uint8> &rgba, int32 &w, int32 &h, NkString &reason) const;
			/**
			 * @fn SetClipboardFiles
			 * @brief Pose des fichiers dans le presse-papiers, au format de l'Explorateur de Windows (CF_HDROP et «
			 * Preferred DropEffect »).
			 * @param paths Chemins des fichiers.
			 * @param cut true pour couper (le collage déplace), false pour copier.
			 * @return false si la plateforme ne sait pas (un repli interne tient alors la liste).
			 * @note Un seul presse-papiers : poser des fichiers remplace le texte, poser du texte remplace les
			 * fichiers.
			 */
			bool SetClipboardFiles(const NkVector<NkString> &paths, bool cut);
			/**
			 * @fn GetClipboardFiles
			 * @brief Lit les fichiers du presse-papiers (copiés dans l'Explorateur, dans NKCode...).
			 * @param paths Reçoit les chemins.
			 * @param cut Reçoit true si les fichiers sont à déplacer.
			 * @return false s'il n'y a aucun fichier.
			 */
			bool GetClipboardFiles(NkVector<NkString> &paths, bool &cut) const;
			/**
			 * @fn BeginFileDrag
			 * @brief Glisse ces fichiers hors de la fenêtre (OLE DoDragDrop : l'Explorateur, une autre instance, une
			 * autre application) ; bloque jusqu'au lâcher.
			 * @param paths Chemins des fichiers à glisser.
			 * @param allowMove false pour n'autoriser que la copie.
			 * @param effect Reçoit l'effet : 0 rien, 1 copie, 2 déplacement (c'est la cible qui l'a fait : l'appelant
			 * ne touche pas aux originaux, il relit seulement).
			 * @return false si indisponible.
			 */
			bool BeginFileDrag(const NkVector<NkString> &paths, bool allowMove, int32 &effect);
			/**
			 * @fn SetMaxButtonRect
			 * @brief Pose le bouton Agrandir de la barre de titre dessinée par l'application (fenêtre sans cadre), en
			 * pixels client ; à poser à chaque image.
			 * @param x Abscisse client du bouton.
			 * @param y Ordonnée client du bouton.
			 * @param w Largeur ; nulle : aucun bouton.
			 * @param h Hauteur du bouton.
			 * @note Windows 11 y ouvre au survol le panneau des dispositions (Snap Layouts) : le système ne sait pas où
			 * est un bouton dessiné, sauf si WM_NCHITTEST lui rend HTMAXBUTTON. Sans effet hors Windows.
			 */
			void SetMaxButtonRect(int32 x, int32 y, int32 w, int32 h);
			/**
			 * @fn NativeHitTest
			 * @brief Donne ce que le système répond pour un point client (WM_NCHITTEST), pour les bancs : 1 = HTCLIENT,
			 * 9 = HTMAXBUTTON...
			 * @param x Abscisse client.
			 * @param y Ordonnée client.
			 * @return La réponse du système ; 1 hors Windows.
			 */
			int32 NativeHitTest(int32 x, int32 y) const;
			/**
			 * @fn NativeWindowHandle
			 * @brief Donne la poignée native de la fenêtre (Win32 : le HWND), opaque, pour les composants natifs fils
			 * (NkWebView).
			 * @return La poignée ; nulle s'il n'y en a aucune.
			 */
			void *NativeWindowHandle() const;
			/**
			 * @enum NkBenchMouse
			 * @brief Gestes de souris que NativeMouse envoie à la fenêtre pour les bancs : survol, appui, relâchement
			 * et sortie du bouton Agrandir, déplacement, appui et relâchement.
			 * @ingroup NKWindow
			 */
			enum class NkBenchMouse {
				NK_BenchMouse_Maximize_Hover, ///< Survol du bouton Agrandir.
				NK_BenchMouse_Maximize_Press, ///< Appui sur le bouton Agrandir.
				NK_BenchMouse_Maximize_Release, ///< Relâchement sur le bouton Agrandir.
				NK_BenchMouse_Maximize_Leave, ///< Sortie du bouton Agrandir.
				NK_BenchMouse_Move, ///< Déplacement.
				NK_BenchMouse_Press, ///< Appui.
				NK_BenchMouse_Release ///< Relâchement.
			};
			/**
			 * @fn NativeMouse
			 * @brief Envoie à la fenêtre les vrais messages de souris de Windows, sans toucher au vrai pointeur : le
			 * chemin complet que suit un utilisateur, depuis le système (pour les bancs).
			 * @param gesture Geste à envoyer.
			 * @param x Abscisse client.
			 * @param y Ordonnée client.
			 * @note Sans effet hors Windows.
			 */
			void NativeMouse(NkBenchMouse gesture, int32 x, int32 y);
			/**
			 * @fn NativeFrameHeight
			 * @brief Donne la hauteur de la fenêtre moins celle de sa zone client, pour les bancs.
			 * @return La hauteur du cadre ; 0 hors Windows.
			 */
			int32 NativeFrameHeight() const;
			/**
			 * @enum NkResizeEdge
			 * @brief Bord ou coin de redimensionnement pour BeginResize (fenêtre sans bordure).
			 * @ingroup NKWindow
			 */
			enum class NkResizeEdge {
				NK_ResizeEdge_Left, ///< Bord gauche.
				NK_ResizeEdge_Right, ///< Bord droit.
				NK_ResizeEdge_Top, ///< Bord haut.
				NK_ResizeEdge_Bottom, ///< Bord bas.
				NK_ResizeEdge_Top_Left, ///< Coin haut gauche.
				NK_ResizeEdge_Top_Right, ///< Coin haut droit.
				NK_ResizeEdge_Bottom_Left, ///< Coin bas gauche.
				NK_ResizeEdge_Bottom_Right ///< Coin bas droit.
			};
			/**
			 * @fn BeginResize
			 * @brief Passe la main au système pour redimensionner la fenêtre par un bord.
			 * @param edge Bord ou coin saisi.
			 */
			void BeginResize(NkResizeEdge edge); ///< hand-off natif du redimensionnement par un bord
			// ⚠️ AUCUN `IsFullscreen()` N'EXISTE, nulle part (verifie le 2026-09-26).
			//    `IsMaximized()` et `IsMinimized()` existent, eux -- mais ils ne
			//    repondent PAS a la meme question : une fenetre plein ecran n'est ni
			//    maximisee ni minimisee. *Un renvoi vers une fonction au contrat
			//    different enverrait droit dans le piege suivant.*
			/**
			 * @fn SetFullscreen
			 * @brief Entre dans le plein écran ou en sort.
			 * @param fullscreen true pour entrer, false pour sortir.
			 * @note Aucun IsFullscreen() n'existe nulle part. IsMaximized() et IsMinimized() ne répondent pas à la même
			 * question : une fenêtre plein écran n'est ni agrandie ni réduite.
			 */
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
			/**
			 * @fn SetDecorated
			 * @brief Montre ou retire la décoration de l'OS (bordure et barre de titre), à l'exécution.
			 * @param decorated true pour décorer, false pour une fenêtre sans cadre.
			 * @note Mise en œuvre : _MOTIF_WM_HINTS sous X11 (XLib, XCB), zxdg_toplevel_decoration_v1 sous Wayland,
			 * style de fenêtre sous Win32. Sans effet là où la notion n'existe pas (mobile, web).
			 */
			void SetDecorated(bool decorated);
			/**
			 * @fn IsDecorated
			 * @brief Dit si la fenêtre porte la décoration de l'OS.
			 * @return true si elle est décorée.
			 */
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

			/**
			 * @fn SetOpacity
			 * @brief Pose l'opacité globale de la fenêtre, contenu compris ; indépendante de
			 * NkWindowConfig::transparent (qui rend le fond composité : les deux se combinent).
			 * @param opacity Opacité dans [0..1], bornée ; 1 = opaque.
			 * @note Win32 (WS_EX_LAYERED), X11 XLib et XCB (_NET_WM_WINDOW_OPACITY), macOS (NSWindow.alphaValue).
			 * Wayland : pas de protocole client, sans effet. Mobile, web, consoles : sans effet.
			 */
			void SetOpacity(float32 opacity);
			/**
			 * @fn GetOpacity
			 * @brief Donne l'opacité de la fenêtre.
			 * @return L'opacité ; 1.0 là où elle n'a pas été appliquée.
			 */
			float32 GetOpacity() const;

			// ── LA COULEUR DE FOND, APRES LA CREATION (26/09) ─────────────────
			//
			// `NkWindowConfig::bgColor` ne se reglait qu'a la creation. Rodolf a
			// demande a pouvoir en changer en cours de route : pour un theme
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
			/**
			 * @fn SetBackgroundColor
			 * @brief Change la couleur de fond après la création (par exemple pour un thème clair ou sombre qui
			 * bascule).
			 * @param rgba Couleur 0xRRGGBBAA ; l'alpha est ignoré (une brosse GDI n'en a pas). Pour de la transparence
			 * : SetOpacity et NkWindowConfig::transparent.
			 * @note Pose une brosse par fenêtre, qui l'emporte sur celle de la classe de fenêtre : deux fenêtres de
			 * même name peuvent ainsi avoir deux fonds différents, ce que la création seule refusait.
			 * @note Ce fond n'est peint que si personne ne peint par-dessus : une application qui rend sa propre image
			 * à chaque tour le couvre.
			 */
			void SetBackgroundColor(uint32 rgba);

			/**
			 * @fn GetBackgroundColor
			 * @brief Donne la couleur de fond courante.
			 * @return La couleur, au format 0xRRGGBBAA.
			 */
			uint32 GetBackgroundColor() const;

			/**
			 * @fn SetAlwaysOnTop
			 * @brief Garde la fenêtre au-dessus de toutes les fenêtres normales, même sans focus.
			 * @param onTop true pour garder au-dessus.
			 * @note Option d'outil que l'utilisateur doit pouvoir désactiver, jamais un état imposé. Win32
			 * (HWND_TOPMOST), X11 (_NET_WM_STATE_ABOVE), macOS (NSFloatingWindowLevel) ; Wayland : sans effet.
			 */
			void SetAlwaysOnTop(bool onTop);
			/**
			 * @fn IsAlwaysOnTop
			 * @brief Dit si la fenêtre reste au-dessus des autres.
			 * @return true si elle est au-dessus ; false là où la propriété n'a pas été appliquée.
			 */
			bool IsAlwaysOnTop() const;

			/**
			 * @fn SetClickThrough
			 * @brief Laisse la souris traverser la fenêtre : clics, molette et survol vont à la fenêtre du dessous.
			 * @param clickThrough true pour laisser traverser.
			 * @note À coupler avec une opacité réduite, sinon la fenêtre semble morte. Prévoir une sortie par clavier
			 * ou raccourci global : une fois transparente aux clics, la fenêtre ne reçoit plus l'événement souris qui
			 * permettrait de la rendre à nouveau solide.
			 * @note Win32 (WS_EX_TRANSPARENT), macOS (ignoresMouseEvents), Wayland (région d'entrée vide) ; X11 : sans
			 * effet, l'extension Shape n'est pas liée.
			 */
			void SetClickThrough(bool clickThrough);
			/**
			 * @fn IsClickThrough
			 * @brief Dit si la souris traverse la fenêtre.
			 * @return true si elle la traverse ; false là où la propriété n'a pas été appliquée.
			 */
			bool IsClickThrough() const;

			// ── Presse-papiers image (RGBA8 brut, cf. NkClipboardImage) ──
			//
			// Complète le presse-papiers texte ci-dessus, même philosophie :
			// Win32 = vrai presse-papiers OS (CF_DIBV5/CF_DIB, alpha préservé
			// quand la source le fournit) ; autres plateformes = fallback interne
			// à l'application (copier/coller intra-app) en attendant les
			// implémentations OS (X11 CLIPBOARD image/png, NSPasteboard,
			// wl_data_device : notées dans la ROADMAP).
			//
			// Limite Win32 assumée : les sources qui ne posent QU'un PNG (sans
			// DIB) ne sont pas lues : décoder du PNG exigerait NKImage, que
			// NKWindow ne tire pas. Dans la pratique, capture d'écran Windows et
			// navigateurs posent aussi un DIB.

			/**
			 * @fn SetClipboardImage
			 * @brief Dépose une image dans le presse-papiers.
			 * @param image Image RGBA8 brute.
			 * @return false si l'image est invalide ou si l'OS refuse.
			 * @note Win32 : vrai presse-papiers (CF_DIBV5 et CF_DIB, alpha préservé quand la source le fournit) ;
			 * autres plateformes : repli interne à l'application. Limite Win32 assumée : les sources qui ne posent
			 * qu'un PNG, sans DIB, ne sont pas lues (décoder du PNG exigerait NKImage).
			 */
			bool SetClipboardImage(const NkClipboardImage &image);
			/**
			 * @fn GetClipboardImage
			 * @brief Lit l'image du presse-papiers.
			 * @param out Reçoit l'image ; laissée vide et invalide s'il n'y en a pas.
			 * @return false s'il n'y a pas d'image.
			 */
			bool GetClipboardImage(NkClipboardImage &out) const;
			/**
			 * @fn HasClipboardImage
			 * @brief Dit s'il y a une image disponible, sans copier les pixels (pour activer ou griser un « Coller »).
			 * @return true s'il y a une image.
			 */
			bool HasClipboardImage() const;

			/**
			 * @fn SupportsOrientationControl
			 * @brief Dit si la plateforme sait régler l'orientation de l'écran.
			 * @return true si la plateforme la règle.
			 */
			bool SupportsOrientationControl() const;
			/**
			 * @fn SetScreenOrientation
			 * @brief Demande une orientation de l'écran.
			 * @param orientation Orientation voulue.
			 * @note Sans objet sur un bureau : un refus nommé est écrit au journal.
			 */
			void SetScreenOrientation(NkScreenOrientation orientation);
			/**
			 * @fn GetScreenOrientation
			 * @brief Donne l'orientation demandée.
			 * @return L'orientation.
			 */
			NkScreenOrientation GetScreenOrientation() const;
			/**
			 * @fn SetAutoRotateEnabled
			 * @brief Active ou coupe la rotation automatique suivant le capteur.
			 * @param enabled true pour activer.
			 */
			void SetAutoRotateEnabled(bool enabled);
			/**
			 * @fn IsAutoRotateEnabled
			 * @brief Dit si la rotation automatique est active.
			 * @return true si elle est active.
			 */
			bool IsAutoRotateEnabled() const;

			// --- Android specifics ---
			/**
			 * @fn SetHideSystemUI
			 * @brief Masque la barre d'état et la barre de navigation (Android).
			 * @param hide true pour masquer.
			 */
			void SetHideSystemUI(bool hide); // Masquer status bar + navigation bar
			/**
			 * @fn GetHideSystemUI
			 * @brief Dit si l'interface système est masquée.
			 * @return true si elle est masquée.
			 */
			bool GetHideSystemUI() const;
			/**
			 * @fn SetLockOrientation
			 * @brief Empêche ou autorise la rotation (Android).
			 * @param lock true pour empêcher la rotation.
			 */
			void SetLockOrientation(bool lock); // Empêcher la rotation
			/**
			 * @fn GetLockOrientation
			 * @brief Dit si la rotation est verrouillée.
			 * @return true si elle est verrouillée.
			 */
			bool GetLockOrientation() const;

			// --- Souris ---
			// ⚠️ POUR *LIRE* LA POSITION DE LA SOURIS : `NkInput.MouseX()` /
			//    `MouseY()` dans **NKEvent** (NkEventDispatcher.h) -- il n'y a pas de
			//    getter ici. Ajoute le 2026-09-26 parce qu'un utilisateur a cherche
			//    la lecture la ou est l'ecriture, ce qui est le reflexe normal.
			//    *Une moitie de geste sans renvoi vers l'autre est un silence, pas
			//    une absence.*
			/**
			 * @fn SetMousePosition
			 * @brief Replace le curseur de la souris.
			 * @param x Abscisse.
			 * @param y Ordonnée.
			 * @note Le contrat varie selon la plateforme : Win32 appelle SetCursorPos (coordonnées écran), XCB et XLib
			 * font un warp relatif à la fenêtre. Pour un sens identique partout, utiliser SetMousePositionClient ou
			 * NkPlaceMouseInWindow.
			 * @note Pour lire la position de la souris : NkInput.MouseX() et MouseY() dans NKEvent
			 * (NkEventDispatcher.h), il n'y a pas de getter ici.
			 */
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
			/**
			 * @fn SetMousePositionClient
			 * @brief Replace le curseur en coordonnées client, avec le même sens sur toutes les plateformes.
			 * @param x Abscisse en pixels de la zone client, origine en haut à gauche.
			 * @param y Ordonnée en pixels de la zone client.
			 * @return true si le curseur a été replacé ; false, avec une ligne au journal, si la plateforme ne sait pas
			 * ou si l'appel système échoue (jamais un repli muet).
			 * @note Pour lire : NkInput.MouseX() et MouseY() (NKEvent), en coordonnées client elles aussi : c'est la
			 * paire cohérente.
			 */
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
			/**
			 * @fn NkPlaceMouseInWindow
			 * @brief Replace le curseur en coordonnées client en nommant la fenêtre dans la signature ; délégation pure
			 * vers SetMousePositionClient.
			 * @param window Fenêtre visée.
			 * @param x Abscisse client.
			 * @param y Ordonnée client.
			 * @return Le résultat de SetMousePositionClient.
			 * @note Elle n'est pas dans NkInput, car NkInput vit dans NKEvent et NKWindow dépend de NKEvent : le graphe
			 * de dépendances impose la coupe.
			 */
			friend bool NkPlaceMouseInWindow(NkWindow &window, int32 x, int32 y);

			/**
			 * @fn SetMousePosition
			 * @brief Replace le curseur de la souris ; variante à vecteur de SetMousePosition(x, y).
			 * @param pos Position voulue.
			 */
			void SetMousePosition(const math::NkVec2u &pos) {
				SetMousePosition(pos.x, pos.y);
			}

			// ⚠️ AUCUNE LECTURE DE LA VISIBILITE DU CURSEUR n'existe, nulle part.
			//    Et attention au contrat sous-jacent : sur Win32 `ShowCursor` est un
			//    COMPTEUR, pas un booleen -- deux appels a false demandent deux
			//    appels a true pour revenir. Le banc `NkWindowSonde` (essai I) le
			//    mesure en interrogeant le systeme, faute de getter.
			/**
			 * @fn ShowMouse
			 * @brief Montre ou cache le curseur de la souris.
			 * @param show true pour montrer.
			 * @note Aucune lecture de la visibilité n'existe. Sur Win32, ShowCursor est un compteur et non un booléen :
			 * deux appels avec false demandent deux appels avec true pour revenir.
			 */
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
			/**
			 * @fn CaptureMouse
			 * @brief Capture ou libère la souris pour la fenêtre.
			 * @param capture true pour capturer.
			 * @note Implémenté par dorsal ; NkMouseInputState::captured n'est jamais alimenté : pour savoir si la
			 * capture est active, interroger le système (GetCapture() sous Win32).
			 */
			void CaptureMouse(bool capture);

			// --- Curseur ---
			// Forme du curseur dans la zone client (consommé par les UI : poignée de
			// redimensionnement, lien cliquable, champ texte...). Mappé sur les
			// curseurs natifs (Win32 IDC_*, etc.). IMPLEMENTEE SUR WIN32 SEULEMENT (26/09) : X11,
			// Wayland et macOS ecrivent un REFUS NOMME au journal ; mobile, web et
			// console sont sans objet. La phrase d avant -- "no-op sur mobile/web" --
			// est celle qu un utilisateur a lue avant de conclure que ses appels
			// etaient bons. Table : wiki/Runtime/NKWindow/Curseur-par-dorsal.md
			/**
			 * @enum NkCursorType
			 * @brief Forme du curseur dans la zone client (poignée de redimensionnement, lien, champ de texte...),
			 * mappée sur les curseurs natifs.
			 * @note Implémentée sur Win32 seulement : X11, Wayland et macOS écrivent un refus nommé au journal ;
			 * mobile, web et console sont sans objet. Table : wiki/Runtime/NKWindow/Curseur-par-dorsal.md.
			 * @ingroup NKWindow
			 */
			enum class NkCursorType {
				NK_CursorType_Arrow = 0,   ///< flèche standard
				NK_CursorType_Text_Input,  ///< I-beam (saisie texte)
				NK_CursorType_Hand,		   ///< main (lien)
				NK_CursorType_Resize_Ns,   ///< redimensionnement vertical  ↕
				NK_CursorType_Resize_We,   ///< redimensionnement horizontal ↔
				NK_CursorType_Resize_Nwse, ///< diagonale ↘↖
				NK_CursorType_Resize_Nesw  ///< diagonale ↗↙
			};
			// Persistant : à rappeler chaque frame avec le curseur voulu (sinon, sur
			// certaines plateformes, le système le réinitialise à la flèche).
			// ⚠️ AUCUN `GetCursor()` N'EXISTE, et ce n'est pas le manque le plus
			//    couteux ici : sur Win32 la forme est **reimposee a chaque mouvement**
			//    (WM_SETCURSOR), donc un getter renverrait ce qu'on a demande, pas ce
			//    que l'utilisateur voit. C'est ce qui a trompe un utilisateur reel le
			//    25/09. La table complete dorsal par dorsal :
			//    `wiki/Runtime/NKWindow/Curseur-par-dorsal.md`, et la demo
			//    `NkDemoCurseur` reproduit le piege a volonte.
			/**
			 * @fn SetCursor
			 * @brief Pose la forme du curseur.
			 * @param cursor Forme voulue.
			 * @note Persistant : à rappeler à chaque image avec la forme voulue, sinon, sur certaines plateformes, le
			 * système la réinitialise à la flèche.
			 * @note Aucun GetCursor() n'existe : sur Win32 la forme est réimposée à chaque mouvement (WM_SETCURSOR),
			 * donc un getter rendrait ce qu'on a demandé et non ce que l'utilisateur voit. La démo NkDemoCurseur
			 * reproduit le piège.
			 */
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
			/**
			 * @fn ClipMouseToClient
			 * @brief Empêche le curseur de sortir de la zone client (clip rectangulaire), pour les FPS et les RTS.
			 * @param clip true pour confiner, false pour relâcher.
			 * @note Natif quand c'est possible (Win32 ClipCursor, XLib XGrabPointer) ; sans effet sur les plateformes
			 * sans curseur.
			 * @note Le confinement survit au processus s'il n'est pas relâché : tout appelant doit appeler
			 * ClipMouseToClient(false) avant de quitter. Aucune lecture du confinement n'existe (GetClipCursor() sous
			 * Win32).
			 */
			void ClipMouseToClient(bool clip);

			// --- Clavier logiciel (mobile : iOS / Android) ---
			// Type de clavier logiciel demandé : influe sur la disposition des
			// touches proposées par l'OS (mappé sur UIKeyboardType iOS / inputType
			// Android). Ignoré sur les plateformes à clavier physique.
			/**
			 * @enum NkSoftKeyboardType
			 * @brief Type de clavier logiciel demandé : influe sur la disposition des touches proposées par l'OS
			 * (UIKeyboardType sous iOS, inputType sous Android).
			 * @note Ignoré sur les plateformes à clavier physique.
			 * @ingroup NKWindow
			 */
			enum class NkSoftKeyboardType {
				NK_SoftKeyboardType_Default = 0, ///< clavier alphanumérique standard
				NK_SoftKeyboardType_ASCII,		 ///< ASCII uniquement (identifiants, code)
				NK_SoftKeyboardType_Number,		 ///< pavé numérique (chiffres)
				NK_SoftKeyboardType_Phone,		 ///< pavé téléphone
				NK_SoftKeyboardType_Email,		 ///< optimisé e-mail (« @ » accessible)
				NK_SoftKeyboardType_URL,		 ///< optimisé URL (« / » et « .com » accessibles)
				NK_SoftKeyboardType_Decimal		 ///< numérique avec séparateur décimal
			};
			// Libellé / sémantique de la touche de retour du clavier logiciel.
			/**
			 * @enum NkSoftKeyboardReturnKey
			 * @brief Libellé et sémantique de la touche de retour du clavier logiciel : défaut, terminé, aller,
			 * suivant, rechercher, envoyer.
			 * @ingroup NKWindow
			 */
			enum class NkSoftKeyboardReturnKey {
				NK_SoftKeyboardReturnKey_Default = 0, ///< Touche Entrée par défaut.
				NK_SoftKeyboardReturnKey_Done, ///< Touche « Terminé ».
				NK_SoftKeyboardReturnKey_Go, ///< Touche « Aller ».
				NK_SoftKeyboardReturnKey_Next, ///< Touche « Suivant ».
				NK_SoftKeyboardReturnKey_Search, ///< Touche « Rechercher ».
				NK_SoftKeyboardReturnKey_Send ///< Touche « Envoyer ».
			};

			// Options d'un clavier logiciel (valeurs par défaut = saisie de texte
			// générique avec correction automatique).
			/**
			 * @struct NkSoftKeyboardConfig
			 * @brief Options d'un clavier logiciel ; les défauts font une saisie de texte générique avec correction
			 * automatique.
			 * @ingroup NKWindow
			 */
			struct NkSoftKeyboardConfig {
					/// @brief Type du clavier virtuel.
					NkSoftKeyboardType type = NkSoftKeyboardType::NK_SoftKeyboardType_Default;
					/// @brief Libellé de la touche Entrée du clavier virtuel.
					NkSoftKeyboardReturnKey returnKey = NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Default;
					bool autocorrect = true;	 ///< correction/suggestions automatiques
					bool autocapitalize = false; ///< majuscule auto en début de phrase
					bool secure = false;		 ///< champ mot de passe (saisie masquée)
			};

			// Affiche le clavier logiciel (mobile) et démarre une session de saisie.
			// La saisie est ensuite délivrée par le système d'événements :
			//   - NkTextInputEvent  pour chaque caractère Unicode (via GetUtf8/GetCodepoint) ;
			//   - NkKeyPressEvent/NkKeyReleaseEvent pour NK_BACK (retour arrière),
			//     NK_ENTER (retour) et NK_TAB (tabulation).
			// À appeler quand un champ texte prend le focus. No-op sur desktop
			// (clavier physique) et sur les backends sans clavier logiciel.
			// NB : pas de défaut `= {}` ici : clang-mingw (Windows) refuse un
			// brace-init d'une struct imbriquée à initialiseurs par défaut tant que
			// la classe englobante est incomplète ("default member initializer for
			// 'type' needed within definition of enclosing class"). Pour un appel
			// "défauts", passer explicitement `NkSoftKeyboardConfig{}`.
			/**
			 * @fn ShowSoftKeyboard
			 * @brief Affiche le clavier logiciel (mobile) et démarre une session de saisie.
			 * @param config Options du clavier ; pour les défauts, passer NkSoftKeyboardConfig{} (pas de valeur par
			 * défaut ici : clang-mingw refuse un brace-init d'une structure imbriquée tant que la classe englobante est
			 * incomplète).
			 * @note La saisie arrive par le système d'événements : NkTextInputEvent pour chaque caractère Unicode,
			 * NkKeyPressEvent et NkKeyReleaseEvent pour NK_BACK, NK_ENTER et NK_TAB.
			 * @note À appeler quand un champ de texte prend le focus ; sans effet sur bureau et sur les dorsaux sans
			 * clavier logiciel.
			 */
			void ShowSoftKeyboard(const NkSoftKeyboardConfig &config);
			// Masque le clavier logiciel et termine la session de saisie. No-op
			// là où ShowSoftKeyboard l'est.
			/**
			 * @fn HideSoftKeyboard
			 * @brief Masque le clavier logiciel et termine la session de saisie ; sans effet là où ShowSoftKeyboard
			 * l'est.
			 */
			void HideSoftKeyboard();
			// true si le clavier logiciel est actuellement affiché par cette fenêtre.
			/**
			 * @fn IsSoftKeyboardVisible
			 * @brief Dit si le clavier logiciel est affiché par cette fenêtre.
			 * @return true s'il est affiché.
			 */
			bool IsSoftKeyboardVisible() const;

			// --- Composition IME (29/09) ---
			// La zone ou le texte se saisit, en PIXELS CLIENT : l'IME y ouvre sa
			// composition et place sa liste de candidats JUSTE DESSOUS, sans la
			// recouvrir. A rappeler quand le curseur du champ bouge.
			// IMPLEMENTEE SUR WIN32 (IMM32) ; ailleurs, un refus NOMME au journal,
			// une seule fois (NkWindowRefuseMethod). La composition elle-meme
			// arrive par NkTextCompositionEvent (NKEvent/NkTextCompositionEvent.h).
			/**
			 * @fn SetTextInputArea
			 * @brief Pose la zone où le texte se saisit : l'IME y ouvre sa composition et place sa liste de candidats
			 * juste dessous, sans la recouvrir.
			 * @param x Abscisse client de la zone.
			 * @param y Ordonnée client de la zone.
			 * @param width Largeur de la zone.
			 * @param height Hauteur de la zone.
			 * @note À rappeler quand le curseur du champ bouge. Implémentée sur Win32 (IMM32) ; ailleurs, un refus
			 * nommé au journal, une seule fois (NkWindowRefuseMethod). La composition arrive par
			 * NkTextCompositionEvent.
			 */
			void SetTextInputArea(int32 x, int32 y, int32 width, int32 height);
			// true : l'APPLICATION dessine la composition dans son champ (NKGui le
			// sait), et l'IME n'affiche plus la sienne. false (DEFAUT) : l'IME
			// garde sa fenetre de composition, comme avant ce jour -- une
			// application qui ne lit pas NkTextCompositionEvent ne perd rien.
			/**
			 * @fn SetImeInlineComposition
			 * @brief Choisit qui dessine la composition de l'IME.
			 * @param inlineComposition true : l'application la dessine dans son champ (NKGui le sait) et l'IME
			 * n'affiche plus la sienne ; false (défaut) : l'IME garde sa fenêtre de composition.
			 */
			void SetImeInlineComposition(bool inlineComposition);
			/**
			 * @fn GetImeInlineComposition
			 * @brief Dit si l'application dessine la composition de l'IME.
			 * @return true si la composition est dessinée par l'application.
			 */
			bool GetImeInlineComposition() const;

			// --- Web / WASM ---
			/**
			 * @fn SetWebInputOptions
			 * @brief Règle la capture des entrées du dorsal web.
			 * @param options Options de capture.
			 */
			void SetWebInputOptions(const NkWebInputOptions &options);
			/**
			 * @fn GetWebInputOptions
			 * @brief Donne les options de capture des entrées du dorsal web.
			 * @return Les options.
			 */
			NkWebInputOptions GetWebInputOptions() const;

			// --- OS extras ---
			// ⚠️ AUCUN `GetProgress()` N'EXISTE, ni ici ni dans NKEvent (verifie le
			//    2026-09-26). La valeur n'est pas conservee : elle est poussee au
			//    systeme (barre des taches, dock) et oubliee. Un appelant qui a besoin
			//    de la relire doit la garder lui-meme.
			/**
			 * @fn SetProgress
			 * @brief Pousse une progression à la barre des tâches ou au dock.
			 * @param progress Progression dans [0..1].
			 * @note Aucun GetProgress() n'existe : la valeur est poussée au système et oubliée ; un appelant qui doit
			 * la relire la garde lui-même.
			 */
			void SetProgress(float progress);

			// --- Safe Area (mobile) ---
			/**
			 * @fn GetSafeAreaInsets
			 * @brief Donne les marges de la zone sûre (mobile) : où se trouvent encoche et découpes.
			 * @return Les marges.
			 */
			NkSafeAreaInsets GetSafeAreaInsets() const;

			// --- Surface graphique ---
			/**
			 * @fn GetSurfaceDesc
			 * @brief Donne le descripteur de surface natif, seul point de contact avec les dorsaux graphiques.
			 * @return Le descripteur de surface.
			 */
			NkSurfaceDesc GetSurfaceDesc() const;

			// Platform data : accessed directly by backend .cpp files
			struct NkWindowData mData;

			// Config accessible aux backends (.cpp plateforme), comme mData : permet
			// aux callbacks libres (ex. Wayland configure) de synchroniser la config.
			/**
			 * @fn ConfigData
			 * @brief Donne la configuration modifiable, pour les dorsaux de plateforme : permet aux rappels libres (par
			 * exemple Wayland configure) de synchroniser la configuration.
			 * @return La configuration de la fenêtre.
			 */
			NkWindowConfig &ConfigData() noexcept {
				return mConfig;
			}

		private:
			NkWindowId mId = 0;
			bool mIsOpen = false;
			NkWindowConfig mConfig;
			NkError mLastError;
	};

	/// @brief ⚠️ LA PORTE NOMMEE : delegation pure vers NkWindow::SetMousePositionClient.
	///    Voir le commentaire sur sa declaration `friend` dans la classe.
	///    Elle est DEHORS de la classe : c'est une fonction libre, pas une
	///    methode -- elle nomme la fenetre dans sa signature.
	inline bool NkPlaceMouseInWindow(NkWindow &window, int32 x, int32 y) {
		return window.SetMousePositionClient(x, y);
	}

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKWINDOW_H__
