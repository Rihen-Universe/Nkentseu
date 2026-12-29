// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKEVENT_NKLAYOUTKEY_H__
#define __NKENTSEU_NKEVENT_NKLAYOUTKEY_H__
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKEvent/src/NKEvent/NkLayoutKey.h
// @Brief   LA TOUCHE QUE LA DISPOSITION NOMME (keycode), a cote de sa POSITION
//          (NkKey, NkScancode) ; et AltGr separe de Ctrl+Alt.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// POURQUOI (14/10) : un utilisateur de NKCode sur AZERTY, rapporte par Rodolf :
// « Ctrl+Q selectionne tout quand Ctrl+A ne fait rien ; de plus il n'arrive pas
// a ecrire le symbole @ ». Deux causes :
//   1) NkKey suit la POSITION (les rangees US-QWERTY, voir NkScancodeToKey) : la
//      touche marquee Q sur AZERTY est a la place du A americain. C'est JUSTE
//      pour un jeu (ZQSD tombe sur WASD, les doigts ne bougent pas) et FAUX pour
//      un raccourci, qui se lit sur la lettre.
//   2) Windows envoie AltGr comme Ctrl gauche (simule) + Alt droit : AltGr+0
//      (« @ » en AZERTY) arrivait comme Ctrl+Alt+0. L'editeur de code jetait la
//      frappe parce que Ctrl etait tenu, et Ctrl+0 remettait le zoom a zero.
// Rodolf (14/10) : « on doit gerer les scancodes et les keycodes ». L'evenement
// garde les deux : GetKey() et GetScancode() pour la position (les jeux, le vol
// d'une camera), NkLayoutKey() pour la lettre (les raccourcis).
//
// MUTATIONS DE BANC, NK_CLAVIER_MUTATION :
//   position    la disposition n'est pas lue : la position sert aux raccourcis
//               (l'etat d'avant le 14/10) ;
//   altgr-ctrl  AltGr reste Ctrl+Alt (l'etat d'avant le 14/10) ;
//   minuscules  (18/12/2026) NkKeyFromCharacter ne lit plus 'a'..'z' (le
//               keysym d'une lettre sans Maj sous Linux) : (c5) du banc clavier ROUGE.
// Banc : Applications/NKCode/tools/banc_clavier.sh ; `UnkenyEditor --banc-clavier`.
// -----------------------------------------------------------------------------

#include "NKPlatform/NkPlatformDetect.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkKeycodeMap.h"
#include <cstdlib>
#include <cstring>

namespace nkentseu {

	/// La mutation de banc demandee (voir l'en-tete). Lue une fois.
	inline bool NkKeyboardMutation(const char *name) noexcept {
		static const char *const v = getenv("NK_CLAVIER_MUTATION");
		return v && name && std::strcmp(v, name) == 0;
	}

	/// (18/12/2026) LA LETTRE OU LE CHIFFRE d'un code natif qui vaut l'ASCII :
	/// 'A'..'Z' et 'a'..'z' rendent NK_A..NK_Z, '0'..'9' rendent NK_NUM0..NK_NUM9, tout autre
	/// code NK_UNKNOWN (la position sert alors). Fonction pure, la meme sur toutes les
	/// plateformes (le banc clavier de l'editeur d'Unkeny la juge sous Windows, (c3)).
	/// C'est le sens du code natif sous Linux (le keysym : XK_a vaut 'a', XK_A vaut 'A',
	/// XK_0 vaut '0') et sous macOS (le caractere sans modificateur, voir plus bas), comme le
	/// VK de Windows pour les lettres et les chiffres.
	inline NkKey NkKeyFromCharacter(uint32 c) noexcept {
		if (c >= 'a' && c <= 'z' && !NkKeyboardMutation("minuscules"))
			c -= static_cast<uint32>('a' - 'A');
		if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
			return NkKeycodeMap::NkKeyFromX11KeySym(c);
		return NkKey::NK_Key_Unknown;
	}

	/// (18/12/2026) La lettre que la disposition donne, lue dans le code natif
	/// HORS WINDOWS : Linux (XLib, XCB et Wayland posent le keysym de la disposition) et macOS
	/// (Cocoa pose le premier caractere de charactersIgnoringModifiers). Les lettres et les
	/// chiffres seulement ; NK_UNKNOWN ailleurs (Windows a son VK, les autres plateformes un
	/// code natif d'un autre sens : Android, iOS, le Web).
	inline NkKey NkLayoutKeyNonWindows(uint32 native) noexcept {
#if defined(NKENTSEU_PLATFORM_LINUX) || defined(NKENTSEU_PLATFORM_MACOS)
		return NkKeyFromCharacter(native);
#else
		(void)native;
		return NkKey::NK_Key_Unknown;
#endif
	}

	/// La touche que la DISPOSITION nomme. Sous Windows, le code virtuel porte par
	/// l'evenement (GetNativeKey, le VK de WM_KEYDOWN) suit la disposition pour les
	/// lettres et les chiffres : la touche marquee A sur AZERTY donne VK 'A', quelle
	/// que soit sa place. A defaut de code natif (un evenement fabrique sans lui) ou
	/// sur une autre plateforme (son code natif n'a pas ce sens), la position.
	/// ⚠️ NON FAIT : la disposition sous X11, Wayland et Cocoa (elles rendent la
	///    position, comme avant le 14/10). A faire quand une de ces plateformes aura
	///    un utilisateur : le keysym (X11) ou charactersIgnoringModifiers (Cocoa).
	/// (18/12/2026) FAIT pour les lettres et les chiffres sous Linux et macOS :
	///    NkLayoutKeyNonWindows. Avant : `#endif` puis `return e.GetKey();` (la
	///    position hors Windows ; la CI de l'editeur d'Unkeny en tirait 28 rouges par systeme).
	inline NkKey NkLayoutKey(const NkKeyboardEvent &e) noexcept {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		if (e.GetNativeKey() != 0 && !NkKeyboardMutation("position")) {
			const NkKey k = NkKeycodeMap::NkKeyFromWin32VK(e.GetNativeKey(), e.IsExtended());
			if (k != NkKey::NK_Key_Unknown)
				return k;
		}
#else
		if (e.GetNativeKey() != 0 && !NkKeyboardMutation("position")) {
			const NkKey k = NkLayoutKeyNonWindows(e.GetNativeKey());
			if (k != NkKey::NK_Key_Unknown)
				return k;
		}
#endif
		return e.GetKey();
	}

	/// Ecrit ctrl, alt et altGr de `m` d'apres les quatre touches TENUES. Windows tient
	/// AltGr comme Ctrl gauche + Alt droit : les deux ensemble sont AltGr, et ni Ctrl ni
	/// Alt (un Ctrl droit ou un Alt gauche tenus EN PLUS restent, eux, Ctrl et Alt).
	/// ⚠️ LIMITE CONNUE : sur une disposition sans AltGr (US), Ctrl gauche + Alt droit
	///    tenus a la main se lisent aussi AltGr. Windows lui-meme les confond ; les
	///    raccourcis Ctrl+Alt de la famille passent par Alt GAUCHE.
	inline void NkSplitAltGr(NkModifierState &m, bool ctrlLeft, bool ctrlRight, bool altLeft, bool altRight) noexcept {
		if (ctrlLeft && altRight && !NkKeyboardMutation("altgr-ctrl")) {
			m.altGr = true;
			m.ctrl = ctrlRight;
			m.alt = altLeft;
			return;
		}
		m.altGr = false;
		m.ctrl = ctrlLeft || ctrlRight;
		m.alt = altLeft || altRight;
	}

} // namespace nkentseu

#endif // __NKENTSEU_NKEVENT_NKLAYOUTKEY_H__
