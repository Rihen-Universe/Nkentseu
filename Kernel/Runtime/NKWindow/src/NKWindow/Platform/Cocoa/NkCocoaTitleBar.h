// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCocoaTitleBar.h
 * @brief La barre de titre dessinée par l'application, sur macOS.
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKCOCOATITLEBAR_H__
#define __NKENTSEU_NKWINDOW_NKCOCOATITLEBAR_H__
// =============================================================================
// NkCocoaTitleBar.h — la barre de titre DESSINEE par l'application, sur macOS
// -----------------------------------------------------------------------------
// (14/12/2026, nkcode-mac) Rodolf : « cette histoire de fenetre type Mac, ca doit etre pour toutes nos applications,
// de telle sorte qu'en fonction du systeme elle s'ouvre comme sur ce dernier ».
//
// Nos editeurs (NkEditorShell, la famille NkFamilleEditeur) ouvrent une fenetre SANS CADRE (`frame = false`) et
// peignent eux-memes leur barre de titre. Sous Windows c'est la convention (VS Code). Sous macOS, le dorsal Cocoa en
// faisait une NSWindow `NSWindowStyleMaskBorderless`, SANS `Resizable` (NkCocoaWindow.mm, Create) :
//   - ni bords de redimensionnement, ni zoom (`zoom:` ne fait rien sur une fenetre non redimensionnable) ;
//   - pas de plein ecran (ni `NSWindowCollectionBehaviorFullScreenPrimary`, ni bouton vert) ;
//   - les trois boutons dessines A DROITE, facon Windows, au lieu des trois boutons du systeme A GAUCHE.
//
// Ces fonctions passent une telle fenetre en BARRE DE TITRE INTEGREE : NSWindow titree, barre transparente, titre
// masque, contenu en pleine taille (`NSWindowStyleMaskFullSizeContentView`) : les boutons sont ceux du systeme, a
// gauche, le zoom, le plein ecran et les bords sont ceux d'AppKit, et l'application continue de peindre toute la
// surface -- il lui suffit de laisser libre la place des boutons (`NkCocoaTitleBarRead`).
// (17/12/2026, M1) DEPUIS M1, LES BOUTONS DU SYSTEME SONT CACHES et ce sont les NOTRES (voir NkCocoaTitleBarInfo) ;
// la fenetre garde tout le reste d'AppKit (bords, zoom, plein ecran, glisser natif et rangement par le systeme).
//
// ⚠️ macOS SEULEMENT. Tout le contenu est sous garde : sous Windows et Linux, inclure cet en-tete ne produit RIEN, et
//    les appelants (le kit) n'appellent ces fonctions que sous `NKENTSEU_PLATFORM_MACOS`. Windows ne change donc pas
//    d'un caractere apres le preprocesseur ; Linux non plus.
// ⚠️ PAS DANS NkWindow.h : cet en-tete est inclus par tout le depot ; y declarer trois fonctions aurait fait
//    reconstruire toutes les applications, sous Windows aussi, pour des declarations que Windows ne voit pas.
// =============================================================================
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

#include "NKWindow/Core/NkWindow.h"

namespace nkentseu {

	/// Ce que le systeme reserve dans une barre de titre integree, en PIXELS de la zone client (le repere des
	/// evenements souris et du dessin : points x backingScaleFactor).
	///
	/// (17/12/2026, M1) LES BOUTONS SONT LES NOTRES. Rodolf : « biensur ca doit etre sur nos system
	/// personaliser pas ceux natif ». La fenetre integree reste titree (bords, zoom, plein ecran et rangement d'AppKit)
	/// mais les trois boutons du systeme sont CACHES ; l'application peint les siens et appelle Close, Minimize,
	/// Maximize/Restore, NkCocoaTitleBarMaximizeMenu. `integree` GARDE SON SENS d'avant (« les boutons du systeme sont
	/// la ») : il est donc FAUX par defaut depuis M1, et le kit d'avant M2 peint alors ses boutons au lieu d'une place
	/// vide. Le kit de M2 lit `titree` et `systemButtons`. NK_MAC_BARRE=boutons-systeme (contre-epreuve des bancs) rend
	/// l'etat du 14/12 : boutons du systeme visibles, `integree` vrai.
	struct NkCocoaTitleBarInfo {
			bool integrated =
				false; ///< les boutons du SYSTEME sont visibles (titree + systemButtons) : le sens du 14/12
			bool fullScreen = false;	 ///< plein ecran natif : AppKit cache la barre, rien a reserver
			float32 leftMargin = 0.f;	 ///< largeur a laisser libre a gauche (les trois boutons + une marge)
			float32 buttonsHeight = 0.f; ///< hauteur de la bande occupee par les boutons (depuis le haut)
			// (17/12/2026, M1) ce que le kit de M2 lit
			bool titled = false;		///< titree, barre transparente, contenu pleine taille : bords et zoom d'AppKit
			bool systemButtons = false; ///< les boutons du systeme sont visibles (contre-epreuve seulement)
			bool zoomed = false;		///< agrandie (zoom du Mac) : notre bouton montre « restaurer »
			bool placed = false;		///< placee a gauche ou a droite par NkCocoaTitleBarPlace (pas agrandie)
			bool menusVisible = true;	///< la barre des menus du systeme est montree (en plein ecran : souris en haut)
			float32 menusHeight = 0.f;	///< hauteur de la barre des menus (encoche comprise) : en plein ecran, notre
										///< barre se pose dessous quand `menusVisible`
	};

	/// (17/12/2026, M1) Ou placer la fenetre sur SON ecran (la partie utile : sans la barre des menus ni le Dock).
	enum class NkCocoaPlacement : uint32 {
		NK_COCOA_PLACEMENT_LEFT = 0, ///< moitie gauche de l'ecran
		NK_COCOA_PLACEMENT_RIGHT,	 ///< moitie droite de l'ecran
		NK_COCOA_PLACEMENT_FILL,	 ///< tout l'ecran utile (le zoom du Mac : Maximize)
		NK_COCOA_PLACEMENT_CENTRER	 ///< meme taille, au centre
	};

	/// Passe une fenetre SANS CADRE (`frame = false`) en barre de titre integree. Idempotent. Rend faux si la fenetre
	/// n'existe pas, si elle a un cadre (rien a faire : elle a deja la barre du systeme), ou si elle est transparente,
	/// utilitaire ou enfant (bulles, sondes, flottantes : elles restent sans bordure).
	bool NkCocoaTitleBarIntegrate(NkWindow &window);

	/// Ce que la barre integree reserve, a relire a chaque image (le plein ecran et l'echelle de l'ecran changent).
	NkCocoaTitleBarInfo NkCocoaTitleBarRead(const NkWindow &window);

	/// Le double-clic sur la barre de titre, selon le reglage du systeme (Reglages > Bureau et Dock, « Double-cliquer
	/// sur la barre de titre d'une fenetre pour ») : agrandir/remplir (zoom), placer dans le Dock, ou rien.
	void NkCocoaTitleBarDoubleClick(NkWindow &window);

	/// (17/12/2026, M1) Place la fenetre sur la moitie gauche ou droite de son ecran, le remplit ou la centre, comme
	/// le menu du bouton vert. Le cadre d'avant est garde : Restore() y revient, et tirer la barre (BeginDragMove) la
	/// rend a cette taille sous le pointeur. Rend faux en plein ecran ou sans fenetre.
	bool NkCocoaTitleBarPlace(NkWindow &window, NkCocoaPlacement placement);

	/// (17/12/2026, M1) Le menu de NOTRE bouton agrandir, natif (NSMenu) : Plein ecran, Placer a gauche de l'ecran,
	/// Placer a droite de l'ecran, Remplir l'ecran (ou Restaurer), Centrer. Ouvert sous le point (x, y) en PIXELS de la
	/// zone client (origine en haut a gauche) ; rend la main quand le menu se ferme ; vrai si une entree a ete choisie.
	/// L'application l'ouvre au survol prolonge de son bouton agrandir (0,6 s, comme le bouton vert) ou au clic droit.
	bool NkCocoaTitleBarMaximizeMenu(NkWindow &window, float32 xPx, float32 yPx);

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS

#endif // __NKENTSEU_NKWINDOW_NKCOCOATITLEBAR_H__
