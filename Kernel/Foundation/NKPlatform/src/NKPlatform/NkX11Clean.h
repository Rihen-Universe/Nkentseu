// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkX11Clean.h
// =============================================================================
// Description :
//   Retire les macros X11 qui collisionnent avec du C++ ordinaire.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
//
// X11 définit des macros aux noms courants (None, Bool, Status, Success...) qui remplacent le texte des
// énumérations qui suivent. Inclure ce fichier APRÈS X11, dans les fichiers mêlés au code moteur ; les
// constantes d'événements (KeyPress, Expose...) restent. Le pourquoi complet : manuel de NKPlatform, et
// Docs/archives/NKPlatform/exemples_des_entetes.md (section NkX11Clean.h).
//
#pragma once

#ifndef __NKENTSEU_PLATFORM_NKX11CLEAN_H__
#define __NKENTSEU_PLATFORM_NKX11CLEAN_H__

#if defined(__linux__) || defined(__FreeBSD__) || defined(__OpenBSD__)

// Valeurs conservées sous un autre nom, pour le code qui en a réellement besoin
// après la neutralisation.
namespace nkentseu {
	namespace platform {
		/// @brief `None` de X11 (« aucune ressource »), à utiliser à sa place.
		static const unsigned long NkX11None = 0UL;
		/// @brief Valeur de `ParentRelative` de X11 (fond de fenêtre repris du parent).
		static const unsigned long NkX11ParentRelative = 1UL;
	} // namespace platform
} // namespace nkentseu

// ── Noms en conflit avec du C++ ordinaire ──
//
// Cette liste ne contient QUE des noms dont la collision a été CONSTATÉE. Elle
// se limite aujourd'hui à `None`. Ne rien y ajouter « par précaution » :
// l'erreur a déjà été commise, et voici ce qu'elle a coûté.
//
// `Bool`, `Status` et `Success` avaient été ajoutés sans qu'aucune collision
// n'ait été observée. Or ce ne sont pas des macros décoratives : les en-têtes
// X11 s'en servent comme TYPES. Dans la variante XCB, `Xutil.h` est inclus
// APRÈS NKGui, donc après cette neutralisation, et il ne trouvait plus ses
// propres types. Des dizaines d'erreurs « unknown type name 'Status' », toutes
// provoquées par le correctif lui-même.
//
// RÈGLE : on n'ajoute un nom ici qu'après avoir vu l'erreur qu'il provoque, et
// après avoir vérifié qu'aucun en-tête X11 ne s'en sert comme type.
#ifdef None
#undef None // collisionne avec NkGuiInteract::None, NkGuiEdge::None, etc.
#endif

#endif // Linux / BSD

#endif // __NKENTSEU_PLATFORM_NKX11CLEAN_H__
