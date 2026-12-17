// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    NkWin32Agrandi.h
// @Brief   (17/12/2026, fenetres-natives-3, lot W1) La fenetre SANS CADRE agrandie et le plein ecran sous Win32 :
//          le rectangle client d'une fenetre agrandie, tire de la zone de travail de SON ecran ; les bords ou une
//          barre se masque seule ; ce que le plein ecran doit rendre ; les contre-epreuves du lot.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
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
//    bascule              : Maximize() BASCULE comme avant le 17/12 (agrandie -> SW_RESTORE)        -> essai K, k1 rougit
//    agrandi-metriques    : le client agrandi retire le cadre DU PROCESSUS, comme avant le 17/12   -> essai K, k2 rougit
//    agrandi-sans-masquee : la marge laissee a une barre masquee n'est pas posee                   -> essai K, k4 rougit
//    plein-ecran-ancien   : la geometrie du plein ecran d'avant (ecran principal, retour a la config) -> k3 rougit
//  Sans la variable : aucune.
// =============================================================================
#pragma once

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

	/// La contre-epreuve demandee par le banc vaut-elle `nom` ? La variable est lue UNE fois (premier appel).
	inline bool NkWin32Mutation(const char *nom) {
		static const char *const valeur = getenv("NK_WIN32_MUTATION");
		return valeur != nullptr && nom != nullptr && strcmp(valeur, nom) == 0;
	}

	/// Les bords d'un ecran ou une barre (la barre des taches, ou toute barre d'application) se masque seule.
	enum : unsigned {
		NK_WIN32_BORD_GAUCHE = 1u,
		NK_WIN32_BORD_HAUT = 2u,
		NK_WIN32_BORD_DROITE = 4u,
		NK_WIN32_BORD_BAS = 8u
	};

	/// Ce qu'une fenetre agrandie laisse libre le long d'une barre masquee : la barre ne revient que si le pointeur
	/// touche un pixel qui n'est pas a une fenetre qui couvre tout l'ecran. Deux pixels, comme les navigateurs.
	constexpr LONG kNkWin32MargeBarreMasquee = 2;

	/// LES BORDS MASQUES DE L'ECRAN `ecran` (rcMonitor). Une barre qui se masque ne reserve aucune zone de travail : on
	/// ne la cherche donc que sur les bords ou `travail` (rcWork) touche le bord de l'ecran.
	inline unsigned NkWin32BordsMasques(const RECT &ecran, const RECT &travail) {
		const UINT cotes[4] = {ABE_LEFT, ABE_TOP, ABE_RIGHT, ABE_BOTTOM};
		const unsigned bits[4] = {NK_WIN32_BORD_GAUCHE, NK_WIN32_BORD_HAUT, NK_WIN32_BORD_DROITE, NK_WIN32_BORD_BAS};
		const bool libre[4] = {travail.left == ecran.left, travail.top == ecran.top, travail.right == ecran.right,
							   travail.bottom == ecran.bottom};
		unsigned bords = 0u;
		for (int i = 0; i < 4; ++i) {
			if (!libre[i])
				continue;
			APPBARDATA abd{};
			abd.cbSize = sizeof(abd);
			abd.uEdge = cotes[i];
			abd.rc = ecran;
			if (SHAppBarMessage(ABM_GETAUTOHIDEBAREX, &abd) != 0)
				bords |= bits[i];
		}
		return bords;
	}

	/// LE RECTANGLE CLIENT D'UNE FENETRE SANS CADRE AGRANDIE (WM_NCCALCSIZE, la fenetre etant agrandie).
	///
	/// `propose`  : le rectangle de FENETRE que Windows donne : la zone de travail de l'ecran ou la fenetre s'agrandit,
	///              ELARGIE du cadre invisible -- a l'echelle de CET ecran (processus PMv2).
	/// `travail`  : la zone de travail de cet ecran (rcWork).
	/// `bordsMasques` : NK_WIN32_BORD_* (NkWin32BordsMasques).
	/// `cadreX/Y` : le cadre lu par GetSystemMetrics, a l'echelle du PROCESSUS : le repli seulement.
	///
	/// ⚠️ LE DEFAUT CORRIGE (17/12/2026). On retirait `SM_CXFRAME + SM_CXPADDEDBORDER` au rectangle propose. Ces
	///    metriques sont celles du processus, pas de l'ecran : sur un ecran d'une autre echelle, la fenetre agrandie
	///    debordait de quelques pixels sur l'ecran voisin (ou laissait un liseré). La zone de travail, elle, est exacte
	///    a toute echelle : on la prend. Le repli (ancien calcul) ne sert que si le rectangle propose ne la couvre pas
	///    (une taille maximale de l'application a borne l'agrandissement).
	inline RECT NkWin32RectAgrandi(const RECT &propose, const RECT &travail, unsigned bordsMasques, int cadreX,
								   int cadreY) {
		RECT r = propose;
		const bool couvre = propose.left <= travail.left && propose.top <= travail.top && propose.right >= travail.right &&
							propose.bottom >= travail.bottom;
		if (couvre && !NkWin32Mutation("agrandi-metriques")) {
			r = travail;
			if (!NkWin32Mutation("agrandi-sans-masquee")) {
				if (bordsMasques & NK_WIN32_BORD_GAUCHE)
					r.left += kNkWin32MargeBarreMasquee;
				if (bordsMasques & NK_WIN32_BORD_HAUT)
					r.top += kNkWin32MargeBarreMasquee;
				if (bordsMasques & NK_WIN32_BORD_DROITE)
					r.right -= kNkWin32MargeBarreMasquee;
				if (bordsMasques & NK_WIN32_BORD_BAS)
					r.bottom -= kNkWin32MargeBarreMasquee;
			}
			return r;
		}
		// Le repli, et l'etat d'avant le 17/12 sous `agrandi-metriques` : le cadre du processus.
		r.left += cadreX;
		r.top += cadreY;
		r.right -= cadreX;
		r.bottom -= cadreY;
		return r;
	}

	/// Le plein ecran garde, sur la fenetre elle-meme (propriete Win32), ce qu'il doit rendre : la place (dont le
	/// rectangle « normal » d'une fenetre agrandie), le rectangle et le style d'avant. Liberee a la sortie du plein
	/// ecran et a WM_NCDESTROY (NkWin32EventSystem.cpp). Defini dans NkWin32Window.cpp.
	void NkWin32OublierAvantPleinEcran(HWND hwnd);

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_WINDOWS && !UWP && !XBOX
