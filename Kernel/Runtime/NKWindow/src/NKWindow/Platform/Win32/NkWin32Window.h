/**
 * @file NkWin32Window.h
 * @brief Win32 platform data for NkWindow (data only, no methods)
 * @details Point 2 : les globals HWND→NkWindow* sont désormais static dans le .cpp.
 *          Ce header n'expose que les fonctions d'accès : aucun extern visible.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWIN32WINDOW_H__
#define __NKENTSEU_NKWINDOW_NKWIN32WINDOW_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shobjidl.h>
#include <wingdi.h>
#include "NKWindow/Core/NkSurfaceHint.h"

namespace nkentseu {

	class NkWindow;
	class NkWin32DropTarget;

	// -------------------------------------------------------------------------
	// NkWindowData : données natives Win32 embarquées dans NkWindow (pas de pimpl)
	// -------------------------------------------------------------------------
	/**
	 * @struct NkWindowData
	 * @brief Données natives d'une fenêtre Win32 embarquées dans NkWindow (sans pimpl) : HWND, styles, icônes, cible de
	 * dépôt, état du bouton agrandir et curseur.
	 */
	struct NkWindowData {
			HWND mHwnd = nullptr; ///< Poignée de la fenêtre.
			HWND ParentHwnd = nullptr; ///< Fenêtre parente ; nullptr si la fenêtre est de premier niveau.
			/// @brief Fenêtre propriétaire créée pour une fenêtre utilitaire, détruite avec elle.
			HWND UtilityOwner = nullptr;
			/// @brief `modal` : la fenetre parent que NOUS avons desactivee, et que nous
			/// DEVONS reactiver. Nulle si la fenetre n'est pas modale : la remettre a
			/// nullptr apres reactivation evite qu'une double fermeture reactive deux
			/// fois une fenetre que quelqu'un d'autre aurait desactivee entretemps.
			HWND ModalOwner = nullptr;
			HINSTANCE HInstance = nullptr; ///< Instance du module qui a créé la fenêtre.
			DWORD DwStyle = 0; ///< Style Win32 de la fenêtre.
			DWORD DwExStyle = 0; ///< Style étendu Win32 de la fenêtre.
			/// @brief [FIX 2026-07-25] DEVMODEW EXPLICITE, jamais le macro DEVMODE :
			/// DEVMODE = DEVMODEA (156 o) ou DEVMODEW (220 o) selon que la TU
			/// définit UNICODE. Ce struct est embarqué par valeur dans NkWindow
			/// (donc dans NkApplication) : un projet compilé avec UNICODE (Nogee,
			/// NKWindow) et un sans (Engine/Noge) voyaient deux layouts décalés
			/// de 64 octets → ODR violation, GetDevice() lisait mDevice au
			/// mauvais offset → crash aléatoire au démarrage de Nogee.
			/// Le layout doit être indépendant des macros de la TU incluante.
			DEVMODEW DmScreen = {};
			/// @brief Interface de la barre des tâches (progression) ; nullptr si indisponible.
			ITaskbarList3 *TaskbarList = nullptr;
			/// @brief Cible de dépôt de la fenêtre ; nullptr si le dépôt n'est pas activé.
			NkWin32DropTarget *mDropTarget = nullptr;
			HICON IconSmall = nullptr; ///< Petite icône de la fenêtre.
			HICON IconBig = nullptr; ///< Grande icône de la fenêtre.
			/// @brief Procédure de fenêtre d'origine d'une fenêtre externe : les messages lui sont transmis.
			WNDPROC PrevWndProc = nullptr;
			LONG_PTR PrevUserData = 0; ///< Donnée utilisateur d'origine d'une fenêtre externe.
			bool mExternal = false; ///< Vrai : fenêtre native fournie par l'application, non créée par NKWindow.
			bool mBorderless = false; ///< frame=false : zone non-cliente supprimee (WM_NCCALCSIZE)
			bool MouseTracking = false; ///< Vrai si le suivi de sortie de la souris est armé.
			/// @brief (05/11, point 18) LE BOUTON AGRANDIR DE NOTRE BARRE DE TITRE, en coordonnees client :
			///        WM_NCHITTEST y rend
			/// HTMAXBUTTON, et Windows 11 ouvre au survol le panneau des dispositions (Snap Layouts), comme pour VS
			/// Code.
			int32 MaxBtn[4] = {0, 0, 0, 0};
			bool MaxBtnValid = false; ///< Vrai si MaxBtn porte un rectangle valide.
			bool MaxBtnHover = false;		 ///< WM_NCMOUSEMOVE a vu le survol (WM_NCMOUSELEAVE le rend)
			HCURSOR mClientCursor = nullptr; ///< curseur courant de la zone client (WM_SETCURSOR)
			NkSurfaceHints mAppliedHints{}; ///< Hints de surface appliqués à la création.
	};

	// -------------------------------------------------------------------------
	// Point 2 : registre backend Win32, accès via fonctions, pas via extern.
	// Les variables sWin32WindowMap et sWin32LastWindow sont static dans le .cpp
	// et totalement invisibles depuis l'extérieur.
	// -------------------------------------------------------------------------

	/**
	 * @fn NkWin32FindWindow
	 * @brief Recherche la NkWindow d'un HWND dans le registre Win32 (une NkUnorderedMap : temps constant en moyenne).
	 * @param hwnd Le HWND recherché.
	 * @return La NkWindow enregistrée pour `hwnd`, ou nul si elle ne l'est pas.
	 */
	NkWindow *NkWin32FindWindow(HWND hwnd);

	/**
	 * @fn NkWin32RegisterWindow
	 * @brief Enregistre une association HWND → NkWindow* dans le registre backend
	 * @param hwnd Le HWND à enregistrer.
	 * @param win La NkWindow associée.
	 */
	void NkWin32RegisterWindow(HWND hwnd, NkWindow *win);

	/**
	 * @fn NkWin32UnregisterWindow
	 * @brief Supprime l'association HWND → NkWindow* du registre backend
	 * @param hwnd Le HWND dont on retire l'association.
	 */
	void NkWin32UnregisterWindow(HWND hwnd);

	// -------------------------------------------------------------------------
	// Le fond PAR FENETRE : pose par NkWindow::SetBackgroundColor (26/09).
	//
	// La brosse est rangee dans une propriete du HWND plutot que dans
	// NkWindowData, dont l'agencement doit rester stable entre unites de
	// compilation. Le gestionnaire WM_ERASEBKGND la prefere a celle de la
	// CLASSE quand elle existe ; sinon il retombe sur la classe.
	// -------------------------------------------------------------------------

	/// Nom de la propriete Win32 qui porte la brosse de fond d'UNE fenetre.
	extern const wchar_t *kNkWin32PropBackground;

	/**
	 * @fn NkWin32ReleaseWindowBackground
	 * @brief Detruit la brosse de fond propre a cette fenetre, s'il y en a une.
	 * A appeler avant la destruction de la fenetre. Sans effet sinon.
	 * ⚠️ Ne touche JAMAIS a la brosse de la classe : celle-la appartient a la
	 *    classe et c'est UnregisterClass qui la detruit.
	 * @param hwnd La fenêtre dont on détruit la brosse de fond propre.
	 */
	void NkWin32ReleaseWindowBackground(HWND hwnd);

	/**
	 * @fn NkWin32GetLastWindow
	 * @brief Retourne la dernière fenêtre enregistrée (utile pour les messages orphelins)
	 * @return La dernière NkWindow enregistrée, ou nul s'il n'y en a pas.
	 */
	NkWindow *NkWin32GetLastWindow();

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_WINDOWS && !NKENTSEU_PLATFORM_UWP && !NKENTSEU_PLATFORM_XBOX

#endif // __NKENTSEU_NKWINDOW_NKWIN32WINDOW_H__
