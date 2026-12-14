// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkCocoaBarreTitre.h — la barre de titre DESSINEE par l'application, sur macOS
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
// surface -- il lui suffit de laisser libre la place des boutons (`NkCocoaBarreTitreLire`).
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
	struct NkCocoaBarreTitreInfo {
			bool integree = false;		///< la fenetre a les boutons du systeme (barre transparente, contenu pleine taille)
			bool pleinEcran = false;	///< plein ecran natif : AppKit cache la barre, rien a reserver
			float32 margeGauche = 0.f;	///< largeur a laisser libre a gauche (les trois boutons + une marge)
			float32 hauteurBoutons = 0.f; ///< hauteur de la bande occupee par les boutons (depuis le haut)
	};

	/// Passe une fenetre SANS CADRE (`frame = false`) en barre de titre integree. Idempotent. Rend faux si la fenetre
	/// n'existe pas, si elle a un cadre (rien a faire : elle a deja la barre du systeme), ou si elle est transparente,
	/// utilitaire ou enfant (bulles, sondes, flottantes : elles restent sans bordure).
	bool NkCocoaBarreTitreIntegrer(NkWindow &fenetre);

	/// Ce que la barre integree reserve, a relire a chaque image (le plein ecran et l'echelle de l'ecran changent).
	NkCocoaBarreTitreInfo NkCocoaBarreTitreLire(const NkWindow &fenetre);

	/// Le double-clic sur la barre de titre, selon le reglage du systeme (Reglages > Bureau et Dock, « Double-cliquer
	/// sur la barre de titre d'une fenetre pour ») : agrandir/remplir (zoom), placer dans le Dock, ou rien.
	void NkCocoaBarreTitreDoubleClic(NkWindow &fenetre);

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS
