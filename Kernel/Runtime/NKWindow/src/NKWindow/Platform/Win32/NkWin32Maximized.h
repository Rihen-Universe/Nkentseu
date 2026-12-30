// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NkWin32Maximized.h
// @Brief   (17/12/2026, lot W1) La fenetre SANS CADRE agrandie et le plein ecran sous Win32 :
//          le rectangle client d'une fenetre agrandie, tire de la zone de travail de SON ecran ; les bords ou une
//          barre se masque seule ; ce que le plein ecran doit rendre ; les contre-epreuves du lot.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// =============================================================================
//  POURQUOI UN EN-TETE A PART, ET PAS NkWin32Window.h
// =============================================================================
//  NkWin32Window.h est lu par NkWindow.h, donc par tout le depot (NkWindowData est embarque par valeur dans NkWindow) :
//  y toucher reconstruit tout. Celui-ci n'est lu que par NkWin32EventSystem.cpp, NkWin32Window.cpp et la sonde
//  NkWindowSonde (essai K), qui eprouve ces fonctions telles que le dorsal les appelle.
//
// =============================================================================
//  LES CONTRE-EPREUVES (NK_WIN32_MUTATION=<nom>, lu une fois)
// =============================================================================
//    bascule              : Maximize() BASCULE comme avant le 17/12 (agrandie -> SW_RESTORE)        -> essai K, k1
//    rougit agrandi-metriques    : le client agrandi retire le cadre DU PROCESSUS, comme avant le 17/12   -> essai K,
//    k2 rougit agrandi-sans-masquee : la marge laissee a une barre masquee n'est pas posee                   -> essai
//    K, k4 rougit plein-ecran-ancien   : la geometrie du plein ecran d'avant (ecran principal, retour a la config) ->
//    k3 rougit
//  Sans la variable : aucune.
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWIN32MAXIMIZED_H__
#define __NKENTSEU_NKWINDOW_NKWIN32MAXIMIZED_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h> // SHAppBarMessage : les barres qui se masquent seules
#include <stdlib.h>	  // getenv : NK_WIN32_MUTATION
#include <string.h>	  // strcmp

// Windows 8.1 et plus ; absent des vieux en-tetes du SDK.
#ifndef ABM_GETAUTOHIDEBAREX
#define ABM_GETAUTOHIDEBAREX 0x0000000b
#endif

namespace nkentseu {

	/**
	 * @fn NkWin32Mutation
	 * @brief La contre-epreuve demandee par le banc vaut-elle `name` ? La variable est lue UNE fois (premier appel).
	 * @param name Le nom de la contre-épreuve à tester.
	 * @return Vrai si la variable d'environnement du banc vaut `name`, faux sinon.
	 */
	inline bool NkWin32Mutation(const char *name) {
		static const char *const value = getenv("NK_WIN32_MUTATION");
		return value != nullptr && name != nullptr && strcmp(value, name) == 0;
	}

	/**
	 * @enum (anonyme : les masques NK_WIN32_BORDER_LEFT, TOP, RIGHT, BOTTOM)
	 * @brief Les bords d'un ecran ou une barre (la barre des taches, ou toute barre d'application) se masque seule.
	 */
	enum : unsigned {
		NK_WIN32_BORDER_LEFT = 1u,
		NK_WIN32_BORDER_TOP = 2u,
		NK_WIN32_BORDER_RIGHT = 4u,
		NK_WIN32_BORDER_BOTTOM = 8u
	};

	/// Ce qu'une fenetre agrandie laisse libre le long d'une barre masquee : la barre ne revient que si le pointeur
	/// touche un pixel qui n'est pas a une fenetre qui couvre tout l'ecran. Deux pixels, comme les navigateurs.
	constexpr LONG kNkWin32HiddenBarMargin = 2;

	/**
	 * @fn NkWin32HiddenBorders
	 * @brief LES BORDS MASQUES DE L'ECRAN `screen` (rcMonitor). Une barre qui se masque ne reserve aucune zone de
	 * travail : on ne la cherche donc que sur les bords ou `work` (rcWork) touche le bord de l'ecran.
	 * @param screen Le rectangle de l'écran entier (rcMonitor).
	 * @param work La zone de travail de cet écran (rcWork).
	 * @return Les bords masqués, en combinaison de bits NK_WIN32_BORD_* ; 0 si aucun bord n'est masqué.
	 */
	inline unsigned NkWin32HiddenBorders(const RECT &screen, const RECT &work) {
		const UINT sides[4] = {ABE_LEFT, ABE_TOP, ABE_RIGHT, ABE_BOTTOM};
		const unsigned bits[4] = {NK_WIN32_BORDER_LEFT, NK_WIN32_BORDER_TOP, NK_WIN32_BORDER_RIGHT,
								  NK_WIN32_BORDER_BOTTOM};
		const bool free[4] = {work.left == screen.left, work.top == screen.top, work.right == screen.right,
							  work.bottom == screen.bottom};
		unsigned borders = 0u;
		for (int i = 0; i < 4; ++i) {
			if (!free[i])
				continue;
			APPBARDATA abd{};
			abd.cbSize = sizeof(abd);
			abd.uEdge = sides[i];
			abd.rc = screen;
			if (SHAppBarMessage(ABM_GETAUTOHIDEBAREX, &abd) != 0)
				borders |= bits[i];
		}
		return borders;
	}

	/**
	 * @fn NkWin32MaximizedRect
	 * @brief LE RECTANGLE CLIENT D'UNE FENETRE SANS CADRE AGRANDIE (WM_NCCALCSIZE, la fenetre etant agrandie).
	 *
	 * `propose`  : le rectangle de FENETRE que Windows donne : la zone de travail de l'ecran ou la fenetre s'agrandit,
	 *              ELARGIE du cadre invisible -- a l'echelle de CET ecran (processus PMv2).
	 * `work`     : la zone de travail de cet ecran (rcWork).
	 * `bordersMasks` : NK_WIN32_BORD_* (NkWin32HiddenBorders).
	 * `frameX/Y` : le cadre lu par GetSystemMetrics, a l'echelle du PROCESSUS : le repli seulement.
	 *
	 * ⚠️ LE DEFAUT CORRIGE (17/12/2026). On retirait `SM_CXFRAME + SM_CXPADDEDBORDER` au rectangle propose. Ces
	 *    metriques sont celles du processus, pas de l'ecran : sur un ecran d'une autre echelle, la fenetre agrandie
	 *    debordait de quelques pixels sur l'ecran voisin (ou laissait un liseré). La zone de travail, elle, est exacte
	 *    a toute echelle : on la prend. Le repli (ancien calcul) ne sert que si le rectangle propose ne la couvre pas
	 *    (une taille maximale de l'application a borne l'agrandissement).
	 * @param propose Le rectangle de FENÊTRE que Windows propose, élargi du cadre invisible.
	 * @param work La zone de travail de l'écran où la fenêtre s'agrandit (rcWork).
	 * @param bordersMasks Les bords masqués de l'écran, en NK_WIN32_BORD_* (NkWin32HiddenBorders).
	 * @param frameX Épaisseur du cadre horizontal lue par GetSystemMetrics, à l'échelle du processus : le repli
	 * seulement.
	 * @param frameY Épaisseur du cadre vertical lue par GetSystemMetrics, à l'échelle du processus : le repli
	 * seulement.
	 * @return Le rectangle client de la fenêtre agrandie.
	 */
	inline RECT NkWin32MaximizedRect(const RECT &propose, const RECT &work, unsigned bordersMasks, int frameX,
									 int frameY) {
		RECT r = propose;
		const bool covers = propose.left <= work.left && propose.top <= work.top && propose.right >= work.right &&
							propose.bottom >= work.bottom;
		if (covers && !NkWin32Mutation("agrandi-metriques")) {
			r = work;
			if (!NkWin32Mutation("agrandi-sans-masquee")) {
				if (bordersMasks & NK_WIN32_BORDER_LEFT)
					r.left += kNkWin32HiddenBarMargin;
				if (bordersMasks & NK_WIN32_BORDER_TOP)
					r.top += kNkWin32HiddenBarMargin;
				if (bordersMasks & NK_WIN32_BORDER_RIGHT)
					r.right -= kNkWin32HiddenBarMargin;
				if (bordersMasks & NK_WIN32_BORDER_BOTTOM)
					r.bottom -= kNkWin32HiddenBarMargin;
			}
			return r;
		}
		// Le repli, et l'etat d'avant le 17/12 sous `agrandi-metriques` : le cadre du processus.
		r.left += frameX;
		r.top += frameY;
		r.right -= frameX;
		r.bottom -= frameY;
		return r;
	}

	/**
	 * @fn NkWin32ForgetBeforeFullscreen
	 * @brief Le plein ecran garde, sur la fenetre elle-meme (propriete Win32), ce qu'il doit rendre : la place (dont le
	 * rectangle « normal » d'une fenetre agrandie), le rectangle et le style d'avant. Liberee a la sortie du plein
	 * ecran et a WM_NCDESTROY (NkWin32EventSystem.cpp). Defini dans NkWin32Window.cpp.
	 * @param hwnd La fenêtre dont on oublie l'état d'avant le plein écran.
	 */
	void NkWin32ForgetBeforeFullscreen(HWND hwnd);

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_WINDOWS && !UWP && !XBOX

#endif // __NKENTSEU_NKWINDOW_NKWIN32MAXIMIZED_H__
