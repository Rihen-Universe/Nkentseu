// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#include "pch.h"
// =============================================================================
// NKEvent/NkKeyboardEvent.cpp
// Implémentation des utilitaires clavier cross-platform.
//
// Contenu :
//   - NkKeyToString, NkKeyIsModifier, NkKeyIsNumpad, NkKeyIsFunctionKey
//   - NkScancodeToString, NkScancodeToKey
//   - Conversions plateforme → USB HID : Win32, Linux, X11, macOS, Web DOM
//
// Design :
//   - Tables de mapping statiques pour performance et maintenance centralisée
//   - Switch exhaustifs optimisés par le compilateur (table de saut)
//   - Fonctions noexcept pour usage dans les hot paths de l'input
//   - Documentation des sources de mapping (specs USB HID, Win32, evdev...)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Date : 2024-2026
// License : Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================

#include "NKEvent/NkKeyboardEvent.h"
#include <cstring> // Pour std::strcmp dans les recherches de table

namespace nkentseu {

	// =====================================================================
	// NkKeyToString — Conversion NkKey → chaîne lisible pour débogage
	// =====================================================================

	/// @brief Convertit une valeur NkKey en son nom symbolique pour le débogage
	/// @param key La valeur de touche à convertir
	/// @return Pointeur vers une chaîne littérale statique (ex: "NK_A", "NK_ENTER")
	/// @note Fonction noexcept pour usage dans les contextes critiques
	/// @note Ne pas libérer la chaîne retournée — mémoire statique en lecture seule
	/// @note Retourne "NK_UNKNOWN" pour toute valeur non reconnue ou hors plage
	const char *NkKeyToString(NkKey key) noexcept {
		// Dispatch par switch exhaustif — optimisé en table de saut par le compilateur
		// Les cas sont groupés logiquement pour la maintenance
		switch (key) {
			// -------------------------------------------------------------
			// Valeur inconnue et touches de fonction F1–F24
			// -------------------------------------------------------------
			case NkKey::NK_Key_Unknown:
				return "NK_UNKNOWN";
			case NkKey::NK_Key_Escape:
				return "NK_ESCAPE";
			case NkKey::NK_Key_F1:
				return "NK_F1";
			case NkKey::NK_Key_F2:
				return "NK_F2";
			case NkKey::NK_Key_F3:
				return "NK_F3";
			case NkKey::NK_Key_F4:
				return "NK_F4";
			case NkKey::NK_Key_F5:
				return "NK_F5";
			case NkKey::NK_Key_F6:
				return "NK_F6";
			case NkKey::NK_Key_F7:
				return "NK_F7";
			case NkKey::NK_Key_F8:
				return "NK_F8";
			case NkKey::NK_Key_F9:
				return "NK_F9";
			case NkKey::NK_Key_F10:
				return "NK_F10";
			case NkKey::NK_Key_F11:
				return "NK_F11";
			case NkKey::NK_Key_F12:
				return "NK_F12";
			case NkKey::NK_Key_F13:
				return "NK_F13";
			case NkKey::NK_Key_F14:
				return "NK_F14";
			case NkKey::NK_Key_F15:
				return "NK_F15";
			case NkKey::NK_Key_F16:
				return "NK_F16";
			case NkKey::NK_Key_F17:
				return "NK_F17";
			case NkKey::NK_Key_F18:
				return "NK_F18";
			case NkKey::NK_Key_F19:
				return "NK_F19";
			case NkKey::NK_Key_F20:
				return "NK_F20";
			case NkKey::NK_Key_F21:
				return "NK_F21";
			case NkKey::NK_Key_F22:
				return "NK_F22";
			case NkKey::NK_Key_F23:
				return "NK_F23";
			case NkKey::NK_Key_F24:
				return "NK_F24";

			// -------------------------------------------------------------
			// Ligne supérieure : chiffres et symboles
			// -------------------------------------------------------------
			case NkKey::NK_Key_Grave:
				return "NK_GRAVE";
			case NkKey::NK_Key_Num_1:
				return "NK_NUM1";
			case NkKey::NK_Key_Num_2:
				return "NK_NUM2";
			case NkKey::NK_Key_Num_3:
				return "NK_NUM3";
			case NkKey::NK_Key_Num_4:
				return "NK_NUM4";
			case NkKey::NK_Key_Num_5:
				return "NK_NUM5";
			case NkKey::NK_Key_Num_6:
				return "NK_NUM6";
			case NkKey::NK_Key_Num_7:
				return "NK_NUM7";
			case NkKey::NK_Key_Num_8:
				return "NK_NUM8";
			case NkKey::NK_Key_Num_9:
				return "NK_NUM9";
			case NkKey::NK_Key_Num_0:
				return "NK_NUM0";
			case NkKey::NK_Key_Minus:
				return "NK_MINUS";
			case NkKey::NK_Key_Equals:
				return "NK_EQUALS";
			case NkKey::NK_Key_Back:
				return "NK_BACK";

			// -------------------------------------------------------------
			// Rangée QWERTY (première rangée alphabétique)
			// -------------------------------------------------------------
			case NkKey::NK_Key_Tab:
				return "NK_TAB";
			case NkKey::NK_Key_Q:
				return "NK_Q";
			case NkKey::NK_Key_W:
				return "NK_W";
			case NkKey::NK_Key_E:
				return "NK_E";
			case NkKey::NK_Key_R:
				return "NK_R";
			case NkKey::NK_Key_T:
				return "NK_T";
			case NkKey::NK_Key_Y:
				return "NK_Y";
			case NkKey::NK_Key_U:
				return "NK_U";
			case NkKey::NK_Key_I:
				return "NK_I";
			case NkKey::NK_Key_O:
				return "NK_O";
			case NkKey::NK_Key_P:
				return "NK_P";
			case NkKey::NK_Key_Left_Bracket:
				return "NK_LBRACKET";
			case NkKey::NK_Key_Right_Bracket:
				return "NK_RBRACKET";
			case NkKey::NK_Key_Backslash:
				return "NK_BACKSLASH";

			// -------------------------------------------------------------
			// Rangée ASDF (deuxième rangée alphabétique)
			// -------------------------------------------------------------
			case NkKey::NK_Key_Caps_Lock:
				return "NK_CAPSLOCK";
			case NkKey::NK_Key_A:
				return "NK_A";
			case NkKey::NK_Key_S:
				return "NK_S";
			case NkKey::NK_Key_D:
				return "NK_D";
			case NkKey::NK_Key_F:
				return "NK_F";
			case NkKey::NK_Key_G:
				return "NK_G";
			case NkKey::NK_Key_H:
				return "NK_H";
			case NkKey::NK_Key_J:
				return "NK_J";
			case NkKey::NK_Key_K:
				return "NK_K";
			case NkKey::NK_Key_L:
				return "NK_L";
			case NkKey::NK_Key_Semicolon:
				return "NK_SEMICOLON";
			case NkKey::NK_Key_Apostrophe:
				return "NK_APOSTROPHE";
			case NkKey::NK_Key_Enter:
				return "NK_ENTER";

			// -------------------------------------------------------------
			// Rangée ZXCV (troisième rangée alphabétique) + modificateurs
			// -------------------------------------------------------------
			case NkKey::NK_Key_Left_Shift:
				return "NK_LSHIFT";
			case NkKey::NK_Key_Z:
				return "NK_Z";
			case NkKey::NK_Key_X:
				return "NK_X";
			case NkKey::NK_Key_C:
				return "NK_C";
			case NkKey::NK_Key_V:
				return "NK_V";
			case NkKey::NK_Key_B:
				return "NK_B";
			case NkKey::NK_Key_N:
				return "NK_N";
			case NkKey::NK_Key_M:
				return "NK_M";
			case NkKey::NK_Key_Comma:
				return "NK_COMMA";
			case NkKey::NK_Key_Period:
				return "NK_PERIOD";
			case NkKey::NK_Key_Slash:
				return "NK_SLASH";
			case NkKey::NK_Key_Right_Shift:
				return "NK_RSHIFT";

			// -------------------------------------------------------------
			// Rangée inférieure : modificateurs et espace
			// -------------------------------------------------------------
			case NkKey::NK_Key_Left_Ctrl:
				return "NK_LCTRL";
			case NkKey::NK_Key_Left_Super:
				return "NK_LSUPER";
			case NkKey::NK_Key_Left_Alt:
				return "NK_LALT";
			case NkKey::NK_Key_Space:
				return "NK_SPACE";
			case NkKey::NK_Key_Right_Alt:
				return "NK_RALT";
			case NkKey::NK_Key_Right_Super:
				return "NK_RSUPER";
			case NkKey::NK_Key_Menu:
				return "NK_MENU";
			case NkKey::NK_Key_Right_Ctrl:
				return "NK_RCTRL";

			// -------------------------------------------------------------
			// Bloc navigation et édition
			// -------------------------------------------------------------
			case NkKey::NK_Key_Print_Screen:
				return "NK_PRINT_SCREEN";
			case NkKey::NK_Key_Scroll_Lock:
				return "NK_SCROLL_LOCK";
			case NkKey::NK_Key_Pause_Break:
				return "NK_PAUSE_BREAK";
			case NkKey::NK_Key_Insert:
				return "NK_INSERT";
			case NkKey::NK_Key_Delete:
				return "NK_DELETE";
			case NkKey::NK_Key_Home:
				return "NK_HOME";
			case NkKey::NK_Key_End:
				return "NK_END";
			case NkKey::NK_Key_Page_Up:
				return "NK_PAGE_UP";
			case NkKey::NK_Key_Page_Down:
				return "NK_PAGE_DOWN";

			// -------------------------------------------------------------
			// Flèches directionnelles
			// -------------------------------------------------------------
			case NkKey::NK_Key_Up:
				return "NK_UP";
			case NkKey::NK_Key_Down:
				return "NK_DOWN";
			case NkKey::NK_Key_Left:
				return "NK_LEFT";
			case NkKey::NK_Key_Right:
				return "NK_RIGHT";

			// -------------------------------------------------------------
			// Pavé numérique (Numpad)
			// -------------------------------------------------------------
			case NkKey::NK_Key_Num_Lock:
				return "NK_NUM_LOCK";
			case NkKey::NK_Key_Numpad_Div:
				return "NK_NUMPAD_DIV";
			case NkKey::NK_Key_Numpad_Mul:
				return "NK_NUMPAD_MUL";
			case NkKey::NK_Key_Numpad_Sub:
				return "NK_NUMPAD_SUB";
			case NkKey::NK_Key_Numpad_Add:
				return "NK_NUMPAD_ADD";
			case NkKey::NK_Key_Numpad_Enter:
				return "NK_NUMPAD_ENTER";
			case NkKey::NK_Key_Numpad_Dot:
				return "NK_NUMPAD_DOT";
			case NkKey::NK_Key_Numpad_0:
				return "NK_NUMPAD_0";
			case NkKey::NK_Key_Numpad_1:
				return "NK_NUMPAD_1";
			case NkKey::NK_Key_Numpad_2:
				return "NK_NUMPAD_2";
			case NkKey::NK_Key_Numpad_3:
				return "NK_NUMPAD_3";
			case NkKey::NK_Key_Numpad_4:
				return "NK_NUMPAD_4";
			case NkKey::NK_Key_Numpad_5:
				return "NK_NUMPAD_5";
			case NkKey::NK_Key_Numpad_6:
				return "NK_NUMPAD_6";
			case NkKey::NK_Key_Numpad_7:
				return "NK_NUMPAD_7";
			case NkKey::NK_Key_Numpad_8:
				return "NK_NUMPAD_8";
			case NkKey::NK_Key_Numpad_9:
				return "NK_NUMPAD_9";
			case NkKey::NK_Key_Numpad_Equals:
				return "NK_NUMPAD_EQUALS";

			// -------------------------------------------------------------
			// Touches multimédia
			// -------------------------------------------------------------
			case NkKey::NK_Key_Media_Play_Pause:
				return "NK_MEDIA_PLAY_PAUSE";
			case NkKey::NK_Key_Media_Stop:
				return "NK_MEDIA_STOP";
			case NkKey::NK_Key_Media_Next:
				return "NK_MEDIA_NEXT";
			case NkKey::NK_Key_Media_Prev:
				return "NK_MEDIA_PREV";
			case NkKey::NK_Key_Media_Volume_Up:
				return "NK_MEDIA_VOLUME_UP";
			case NkKey::NK_Key_Media_Volume_Down:
				return "NK_MEDIA_VOLUME_DOWN";
			case NkKey::NK_Key_Media_Mute:
				return "NK_MEDIA_MUTE";

			// -------------------------------------------------------------
			// Touches navigateur web
			// -------------------------------------------------------------
			case NkKey::NK_Key_Browser_Back:
				return "NK_BROWSER_BACK";
			case NkKey::NK_Key_Browser_Forward:
				return "NK_BROWSER_FORWARD";
			case NkKey::NK_Key_Browser_Refresh:
				return "NK_BROWSER_REFRESH";
			case NkKey::NK_Key_Browser_Home:
				return "NK_BROWSER_HOME";
			case NkKey::NK_Key_Browser_Search:
				return "NK_BROWSER_SEARCH";
			case NkKey::NK_Key_Browser_Favorites:
				return "NK_BROWSER_FAVORITES";

			// -------------------------------------------------------------
			// Divers / OEM / Réservé
			// -------------------------------------------------------------
			case NkKey::NK_Key_Sleep:
				return "NK_SLEEP";
			case NkKey::NK_Key_Clear:
				return "NK_CLEAR";
			case NkKey::NK_Key_Separator:
				return "NK_SEPARATOR";

			// -------------------------------------------------------------
			// Fallback : valeur hors plage ou non définie
			// -------------------------------------------------------------
			default:
				return "NK_UNKNOWN";
		}
	}

	// =====================================================================
	// NkInputNameEquals / NkKeyFromString — le chemin inverse
	// =====================================================================
	//
	// POURQUOI CES DEUX FONCTIONS EXISTENT
	//   Sans elles, une association touche-action ne peut pas etre relue depuis
	//   un fichier : on savait ecrire "NK_SPACE", pas le relire. Un menu de
	//   configuration des commandes etait donc impossible, et les associations
	//   restaient figees dans le code.
	//
	// POURQUOI ON NE FAIT PAS UNE SECONDE TABLE
	//   NkKeyFromString parcourt la table de NkKeyToString au lieu d'en tenir
	//   une a elle. Deux tables se contredisent tot ou tard : on ajoute une
	//   touche dans l'une et pas dans l'autre, et la lecture d'un fichier
	//   echoue en silence sur cette touche-la. Une seule source, aucun ecart
	//   possible. Le cout est un parcours de quelques centaines de comparaisons,
	//   paye au chargement d'une configuration, jamais dans la boucle de jeu.

	static const char *NkSkipPrefixes(const char *name) noexcept {
		static const char *const prefixes[] = {"NK_", "GP_", "GA_", "MB_", "SC_"};
		bool again = true;
		while (name != nullptr && again) {
			again = false;
			for (const char *prefix : prefixes) {
				const nk_size size = std::strlen(prefix);
				bool correspond = true;
				for (nk_size i = 0; i < size && correspond; ++i) {
					const char a = name[i];
					const char uppercase = (a >= 'a' && a <= 'z') ? static_cast<char>(a - 32) : a;
					correspond = (uppercase == prefix[i]);
				}
				if (correspond) {
					name += size;
					again = true;
					break;
				}
			}
		}
		return name;
	}

	bool NkInputNameEquals(const char *left, const char *right) noexcept {
		if (left == nullptr || right == nullptr)
			return false;
		const char *a = NkSkipPrefixes(left);
		const char *b = NkSkipPrefixes(right);
		while (*a != '\0' && *b != '\0') {
			char ca = *a, cb = *b;
			if (ca >= 'a' && ca <= 'z')
				ca = static_cast<char>(ca - 32);
			if (cb >= 'a' && cb <= 'z')
				cb = static_cast<char>(cb - 32);
			if (ca != cb)
				return false;
			++a;
			++b;
		}
		return *a == '\0' && *b == '\0';
	}

	NkKey NkKeyFromString(const char *name) noexcept {
		if (name == nullptr || *name == '\0')
			return NkKey::NK_Key_Unknown;
		for (uint32 value = 0; value < static_cast<uint32>(NkKey::NK_Key_Max); ++value) {
			const NkKey key = static_cast<NkKey>(value);
			if (NkInputNameEquals(NkKeyToString(key), name))
				return key;
		}
		return NkKey::NK_Key_Unknown;
	}

	// =====================================================================
	// Utilitaires de classification pour NkKey
	// =====================================================================

	/// @brief Vérifie si une touche est un modificateur principal (Ctrl/Alt/Shift/Super)
	/// @param key La touche à tester
	/// @return true si key est l'un des : LCTRL, RCTRL, LALT, RALT, LSHIFT, RSHIFT, LSUPER, RSUPER
	/// @note AltGr est considéré séparément via NkModifierState::altGr
	/// @note Fonction noexcept pour usage dans les hot paths de l'input
	bool NkKeyIsModifier(NkKey key) noexcept {
		// Switch compact pour les 8 modificateurs principaux
		switch (key) {
			case NkKey::NK_Key_Left_Ctrl:
			case NkKey::NK_Key_Right_Ctrl:
			case NkKey::NK_Key_Left_Shift:
			case NkKey::NK_Key_Right_Shift:
			case NkKey::NK_Key_Left_Alt:
			case NkKey::NK_Key_Right_Alt:
			case NkKey::NK_Key_Left_Super:
			case NkKey::NK_Key_Right_Super:
				return true;
			default:
				return false;
		}
	}

	/// @brief Vérifie si une touche appartient au pavé numérique
	/// @param key La touche à tester
	/// @return true si key est dans la plage NK_NUM_LOCK à NK_NUMPAD_EQUALS (inclus)
	/// @note Cette vérification par plage suppose que les NkKey::NK_NUMPAD_*
	///       sont consécutifs dans l'enum — garantie par la définition dans le header
	/// @note Fonction noexcept pour usage dans les hot paths de l'input
	bool NkKeyIsNumpad(NkKey key) noexcept {
		return (key >= NkKey::NK_Key_Num_Lock) && (key <= NkKey::NK_Key_Numpad_Equals);
	}

	/// @brief Vérifie si une touche est une touche de fonction (F1–F24)
	/// @param key La touche à tester
	/// @return true si key est dans la plage NK_F1 à NK_F24 (inclus)
	/// @note Cette vérification par plage suppose que les NkKey::NK_Key_F*
	///       sont consécutifs dans l'enum — garantie par la définition dans le header
	/// @note Fonction noexcept pour usage dans les hot paths de l'input
	bool NkKeyIsFunctionKey(NkKey key) noexcept {
		return (key >= NkKey::NK_Key_F1) && (key <= NkKey::NK_Key_F24);
	}

	// =====================================================================
	// NkScancodeToString — Conversion NkScancode → chaîne lisible
	// =====================================================================

	/// @brief Convertit un scancode USB HID en son nom symbolique pour le débogage
	/// @param sc Le scancode à convertir
	/// @return Pointeur vers une chaîne littérale statique (ex: "SC_A", "SC_ENTER")
	/// @note Fonction noexcept pour usage dans les contextes critiques
	/// @note Ne pas libérer la chaîne retournée — mémoire statique en lecture seule
	/// @note Retourne "SC_UNKNOWN" pour toute valeur non reconnue ou hors plage
	const char *NkScancodeToString(NkScancode sc) noexcept {
		// Dispatch par switch exhaustif — optimisé en table de saut par le compilateur
		// Les cas sont groupés par catégorie fonctionnelle pour la maintenance
		switch (sc) {
			// -------------------------------------------------------------
			// Lettres (ordre HID, position physique US-QWERTY)
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_A:
				return "SC_A";
			case NkScancode::NK_Scancode_B:
				return "SC_B";
			case NkScancode::NK_Scancode_C:
				return "SC_C";
			case NkScancode::NK_Scancode_D:
				return "SC_D";
			case NkScancode::NK_Scancode_E:
				return "SC_E";
			case NkScancode::NK_Scancode_F:
				return "SC_F";
			case NkScancode::NK_Scancode_G:
				return "SC_G";
			case NkScancode::NK_Scancode_H:
				return "SC_H";
			case NkScancode::NK_Scancode_I:
				return "SC_I";
			case NkScancode::NK_Scancode_J:
				return "SC_J";
			case NkScancode::NK_Scancode_K:
				return "SC_K";
			case NkScancode::NK_Scancode_L:
				return "SC_L";
			case NkScancode::NK_Scancode_M:
				return "SC_M";
			case NkScancode::NK_Scancode_N:
				return "SC_N";
			case NkScancode::NK_Scancode_O:
				return "SC_O";
			case NkScancode::NK_Scancode_P:
				return "SC_P";
			case NkScancode::NK_Scancode_Q:
				return "SC_Q";
			case NkScancode::NK_Scancode_R:
				return "SC_R";
			case NkScancode::NK_Scancode_S:
				return "SC_S";
			case NkScancode::NK_Scancode_T:
				return "SC_T";
			case NkScancode::NK_Scancode_U:
				return "SC_U";
			case NkScancode::NK_Scancode_V:
				return "SC_V";
			case NkScancode::NK_Scancode_W:
				return "SC_W";
			case NkScancode::NK_Scancode_X:
				return "SC_X";
			case NkScancode::NK_Scancode_Y:
				return "SC_Y";
			case NkScancode::NK_Scancode_Z:
				return "SC_Z";

			// -------------------------------------------------------------
			// Chiffres de la ligne supérieure
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_1:
				return "SC_1";
			case NkScancode::NK_Scancode_2:
				return "SC_2";
			case NkScancode::NK_Scancode_3:
				return "SC_3";
			case NkScancode::NK_Scancode_4:
				return "SC_4";
			case NkScancode::NK_Scancode_5:
				return "SC_5";
			case NkScancode::NK_Scancode_6:
				return "SC_6";
			case NkScancode::NK_Scancode_7:
				return "SC_7";
			case NkScancode::NK_Scancode_8:
				return "SC_8";
			case NkScancode::NK_Scancode_9:
				return "SC_9";
			case NkScancode::NK_Scancode_0:
				return "SC_0";

			// -------------------------------------------------------------
			// Touches de contrôle principales et ponctuation
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Enter:
				return "SC_ENTER";
			case NkScancode::NK_Scancode_Escape:
				return "SC_ESCAPE";
			case NkScancode::NK_Scancode_Backspace:
				return "SC_BACKSPACE";
			case NkScancode::NK_Scancode_Tab:
				return "SC_TAB";
			case NkScancode::NK_Scancode_Space:
				return "SC_SPACE";
			case NkScancode::NK_Scancode_Minus:
				return "SC_MINUS";
			case NkScancode::NK_Scancode_Equals:
				return "SC_EQUALS";
			case NkScancode::NK_Scancode_Left_Bracket:
				return "SC_LBRACKET";
			case NkScancode::NK_Scancode_Right_Bracket:
				return "SC_RBRACKET";
			case NkScancode::NK_Scancode_Backslash:
				return "SC_BACKSLASH";
			case NkScancode::NK_Scancode_Semicolon:
				return "SC_SEMICOLON";
			case NkScancode::NK_Scancode_Apostrophe:
				return "SC_APOSTROPHE";
			case NkScancode::NK_Scancode_Grave:
				return "SC_GRAVE";
			case NkScancode::NK_Scancode_Comma:
				return "SC_COMMA";
			case NkScancode::NK_Scancode_Period:
				return "SC_PERIOD";
			case NkScancode::NK_Scancode_Slash:
				return "SC_SLASH";

			// -------------------------------------------------------------
			// Verrous et touches de fonction
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Caps_Lock:
				return "SC_CAPS_LOCK";
			case NkScancode::NK_Scancode_F1:
				return "SC_F1";
			case NkScancode::NK_Scancode_F2:
				return "SC_F2";
			case NkScancode::NK_Scancode_F3:
				return "SC_F3";
			case NkScancode::NK_Scancode_F4:
				return "SC_F4";
			case NkScancode::NK_Scancode_F5:
				return "SC_F5";
			case NkScancode::NK_Scancode_F6:
				return "SC_F6";
			case NkScancode::NK_Scancode_F7:
				return "SC_F7";
			case NkScancode::NK_Scancode_F8:
				return "SC_F8";
			case NkScancode::NK_Scancode_F9:
				return "SC_F9";
			case NkScancode::NK_Scancode_F10:
				return "SC_F10";
			case NkScancode::NK_Scancode_F11:
				return "SC_F11";
			case NkScancode::NK_Scancode_F12:
				return "SC_F12";

			// -------------------------------------------------------------
			// Bloc navigation et édition
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Print_Screen:
				return "SC_PRINT_SCREEN";
			case NkScancode::NK_Scancode_Scroll_Lock:
				return "SC_SCROLL_LOCK";
			case NkScancode::NK_Scancode_Pause:
				return "SC_PAUSE";
			case NkScancode::NK_Scancode_Insert:
				return "SC_INSERT";
			case NkScancode::NK_Scancode_Home:
				return "SC_HOME";
			case NkScancode::NK_Scancode_Page_Up:
				return "SC_PAGE_UP";
			case NkScancode::NK_Scancode_Delete:
				return "SC_DELETE";
			case NkScancode::NK_Scancode_End:
				return "SC_END";
			case NkScancode::NK_Scancode_Page_Down:
				return "SC_PAGE_DOWN";
			case NkScancode::NK_Scancode_Right:
				return "SC_RIGHT";
			case NkScancode::NK_Scancode_Left:
				return "SC_LEFT";
			case NkScancode::NK_Scancode_Down:
				return "SC_DOWN";
			case NkScancode::NK_Scancode_Up:
				return "SC_UP";

			// -------------------------------------------------------------
			// Pavé numérique
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Num_Lock:
				return "SC_NUM_LOCK";
			case NkScancode::NK_Scancode_Numpad_Div:
				return "SC_NUMPAD_DIV";
			case NkScancode::NK_Scancode_Numpad_Mul:
				return "SC_NUMPAD_MUL";
			case NkScancode::NK_Scancode_Numpad_Sub:
				return "SC_NUMPAD_SUB";
			case NkScancode::NK_Scancode_Numpad_Add:
				return "SC_NUMPAD_ADD";
			case NkScancode::NK_Scancode_Numpad_Enter:
				return "SC_NUMPAD_ENTER";
			case NkScancode::NK_Scancode_Numpad_0:
				return "SC_NUMPAD_0";
			case NkScancode::NK_Scancode_Numpad_1:
				return "SC_NUMPAD_1";
			case NkScancode::NK_Scancode_Numpad_2:
				return "SC_NUMPAD_2";
			case NkScancode::NK_Scancode_Numpad_3:
				return "SC_NUMPAD_3";
			case NkScancode::NK_Scancode_Numpad_4:
				return "SC_NUMPAD_4";
			case NkScancode::NK_Scancode_Numpad_5:
				return "SC_NUMPAD_5";
			case NkScancode::NK_Scancode_Numpad_6:
				return "SC_NUMPAD_6";
			case NkScancode::NK_Scancode_Numpad_7:
				return "SC_NUMPAD_7";
			case NkScancode::NK_Scancode_Numpad_8:
				return "SC_NUMPAD_8";
			case NkScancode::NK_Scancode_Numpad_9:
				return "SC_NUMPAD_9";
			case NkScancode::NK_Scancode_Numpad_Dot:
				return "SC_NUMPAD_DOT";
			case NkScancode::NK_Scancode_Numpad_Equals:
				return "SC_NUMPAD_EQUALS";

			// -------------------------------------------------------------
			// Touches additionnelles et multimédia
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Application:
				return "SC_APPLICATION";
			case NkScancode::NK_Scancode_Mute:
				return "SC_MUTE";
			case NkScancode::NK_Scancode_Volume_Up:
				return "SC_VOLUME_UP";
			case NkScancode::NK_Scancode_Volume_Down:
				return "SC_VOLUME_DOWN";

			// -------------------------------------------------------------
			// Modificateurs (plage 0xE0–0xE7)
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Left_Ctrl:
				return "SC_LCTRL";
			case NkScancode::NK_Scancode_Left_Shift:
				return "SC_LSHIFT";
			case NkScancode::NK_Scancode_Left_Alt:
				return "SC_LALT";
			case NkScancode::NK_Scancode_Left_Super:
				return "SC_LSUPER";
			case NkScancode::NK_Scancode_Right_Ctrl:
				return "SC_RCTRL";
			case NkScancode::NK_Scancode_Right_Shift:
				return "SC_RSHIFT";
			case NkScancode::NK_Scancode_Right_Alt:
				return "SC_RALT";
			case NkScancode::NK_Scancode_Right_Super:
				return "SC_RSUPER";

			// -------------------------------------------------------------
			// Fallback : valeur hors plage ou non définie
			// -------------------------------------------------------------
			default:
				return "SC_UNKNOWN";
		}
	}

	// =====================================================================
	// NkScancodeToKey — Mapping USB HID → NkKey (US-QWERTY invariant)
	// =====================================================================

	/// @brief Convertit un scancode USB HID vers son équivalent NkKey (position US-QWERTY)
	/// @param sc Le scancode USB HID à convertir
	/// @return NkKey correspondant à la position physique, ou NK_UNKNOWN si non mappé
	/// @note Cette fonction est le cœur du mapping cross-platform : elle garantit
	///       que la même touche physique produit le même NkKey sur toutes les plateformes
	/// @note Fonction noexcept pour usage dans les hot paths de l'input
	NkKey NkScancodeToKey(NkScancode sc) noexcept {
		// Dispatch par switch exhaustif — optimisé en table de saut par le compilateur
		// Mapping direct : chaque NkScancode → NkKey correspondant (même position physique)
		switch (sc) {
			// -------------------------------------------------------------
			// Lettres (mapping identité : position physique US-QWERTY)
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_A:
				return NkKey::NK_Key_A;
			case NkScancode::NK_Scancode_B:
				return NkKey::NK_Key_B;
			case NkScancode::NK_Scancode_C:
				return NkKey::NK_Key_C;
			case NkScancode::NK_Scancode_D:
				return NkKey::NK_Key_D;
			case NkScancode::NK_Scancode_E:
				return NkKey::NK_Key_E;
			case NkScancode::NK_Scancode_F:
				return NkKey::NK_Key_F;
			case NkScancode::NK_Scancode_G:
				return NkKey::NK_Key_G;
			case NkScancode::NK_Scancode_H:
				return NkKey::NK_Key_H;
			case NkScancode::NK_Scancode_I:
				return NkKey::NK_Key_I;
			case NkScancode::NK_Scancode_J:
				return NkKey::NK_Key_J;
			case NkScancode::NK_Scancode_K:
				return NkKey::NK_Key_K;
			case NkScancode::NK_Scancode_L:
				return NkKey::NK_Key_L;
			case NkScancode::NK_Scancode_M:
				return NkKey::NK_Key_M;
			case NkScancode::NK_Scancode_N:
				return NkKey::NK_Key_N;
			case NkScancode::NK_Scancode_O:
				return NkKey::NK_Key_O;
			case NkScancode::NK_Scancode_P:
				return NkKey::NK_Key_P;
			case NkScancode::NK_Scancode_Q:
				return NkKey::NK_Key_Q;
			case NkScancode::NK_Scancode_R:
				return NkKey::NK_Key_R;
			case NkScancode::NK_Scancode_S:
				return NkKey::NK_Key_S;
			case NkScancode::NK_Scancode_T:
				return NkKey::NK_Key_T;
			case NkScancode::NK_Scancode_U:
				return NkKey::NK_Key_U;
			case NkScancode::NK_Scancode_V:
				return NkKey::NK_Key_V;
			case NkScancode::NK_Scancode_W:
				return NkKey::NK_Key_W;
			case NkScancode::NK_Scancode_X:
				return NkKey::NK_Key_X;
			case NkScancode::NK_Scancode_Y:
				return NkKey::NK_Key_Y;
			case NkScancode::NK_Scancode_Z:
				return NkKey::NK_Key_Z;

			// -------------------------------------------------------------
			// Chiffres et symboles de la ligne supérieure
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_1:
				return NkKey::NK_Key_Num_1;
			case NkScancode::NK_Scancode_2:
				return NkKey::NK_Key_Num_2;
			case NkScancode::NK_Scancode_3:
				return NkKey::NK_Key_Num_3;
			case NkScancode::NK_Scancode_4:
				return NkKey::NK_Key_Num_4;
			case NkScancode::NK_Scancode_5:
				return NkKey::NK_Key_Num_5;
			case NkScancode::NK_Scancode_6:
				return NkKey::NK_Key_Num_6;
			case NkScancode::NK_Scancode_7:
				return NkKey::NK_Key_Num_7;
			case NkScancode::NK_Scancode_8:
				return NkKey::NK_Key_Num_8;
			case NkScancode::NK_Scancode_9:
				return NkKey::NK_Key_Num_9;
			case NkScancode::NK_Scancode_0:
				return NkKey::NK_Key_Num_0;
			case NkScancode::NK_Scancode_Enter:
				return NkKey::NK_Key_Enter;
			case NkScancode::NK_Scancode_Escape:
				return NkKey::NK_Key_Escape;
			case NkScancode::NK_Scancode_Backspace:
				return NkKey::NK_Key_Back;
			case NkScancode::NK_Scancode_Tab:
				return NkKey::NK_Key_Tab;
			case NkScancode::NK_Scancode_Space:
				return NkKey::NK_Key_Space;
			case NkScancode::NK_Scancode_Minus:
				return NkKey::NK_Key_Minus;
			case NkScancode::NK_Scancode_Equals:
				return NkKey::NK_Key_Equals;
			case NkScancode::NK_Scancode_Left_Bracket:
				return NkKey::NK_Key_Left_Bracket;
			case NkScancode::NK_Scancode_Right_Bracket:
				return NkKey::NK_Key_Right_Bracket;
			case NkScancode::NK_Scancode_Backslash:
				return NkKey::NK_Key_Backslash;
			case NkScancode::NK_Scancode_Nonus_Backslash: // claviers ISO (touche pres d'Entree / a gauche du Z) :
				return NkKey::NK_Key_Backslash;			  // meme role que l'antislash ANSI pour les raccourcis
			case NkScancode::NK_Scancode_Semicolon:
				return NkKey::NK_Key_Semicolon;
			case NkScancode::NK_Scancode_Apostrophe:
				return NkKey::NK_Key_Apostrophe;
			case NkScancode::NK_Scancode_Grave:
				return NkKey::NK_Key_Grave;
			case NkScancode::NK_Scancode_Comma:
				return NkKey::NK_Key_Comma;
			case NkScancode::NK_Scancode_Period:
				return NkKey::NK_Key_Period;
			case NkScancode::NK_Scancode_Slash:
				return NkKey::NK_Key_Slash;

			// -------------------------------------------------------------
			// Verrous et touches de fonction
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Caps_Lock:
				return NkKey::NK_Key_Caps_Lock;
			case NkScancode::NK_Scancode_F1:
				return NkKey::NK_Key_F1;
			case NkScancode::NK_Scancode_F2:
				return NkKey::NK_Key_F2;
			case NkScancode::NK_Scancode_F3:
				return NkKey::NK_Key_F3;
			case NkScancode::NK_Scancode_F4:
				return NkKey::NK_Key_F4;
			case NkScancode::NK_Scancode_F5:
				return NkKey::NK_Key_F5;
			case NkScancode::NK_Scancode_F6:
				return NkKey::NK_Key_F6;
			case NkScancode::NK_Scancode_F7:
				return NkKey::NK_Key_F7;
			case NkScancode::NK_Scancode_F8:
				return NkKey::NK_Key_F8;
			case NkScancode::NK_Scancode_F9:
				return NkKey::NK_Key_F9;
			case NkScancode::NK_Scancode_F10:
				return NkKey::NK_Key_F10;
			case NkScancode::NK_Scancode_F11:
				return NkKey::NK_Key_F11;
			case NkScancode::NK_Scancode_F12:
				return NkKey::NK_Key_F12;
			case NkScancode::NK_Scancode_F13:
				return NkKey::NK_Key_F13;
			case NkScancode::NK_Scancode_F14:
				return NkKey::NK_Key_F14;
			case NkScancode::NK_Scancode_F15:
				return NkKey::NK_Key_F15;
			case NkScancode::NK_Scancode_F16:
				return NkKey::NK_Key_F16;
			case NkScancode::NK_Scancode_F17:
				return NkKey::NK_Key_F17;
			case NkScancode::NK_Scancode_F18:
				return NkKey::NK_Key_F18;
			case NkScancode::NK_Scancode_F19:
				return NkKey::NK_Key_F19;
			case NkScancode::NK_Scancode_F20:
				return NkKey::NK_Key_F20;
			case NkScancode::NK_Scancode_F21:
				return NkKey::NK_Key_F21;
			case NkScancode::NK_Scancode_F22:
				return NkKey::NK_Key_F22;
			case NkScancode::NK_Scancode_F23:
				return NkKey::NK_Key_F23;
			case NkScancode::NK_Scancode_F24:
				return NkKey::NK_Key_F24;

			// -------------------------------------------------------------
			// Bloc navigation et édition
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Print_Screen:
				return NkKey::NK_Key_Print_Screen;
			case NkScancode::NK_Scancode_Scroll_Lock:
				return NkKey::NK_Key_Scroll_Lock;
			case NkScancode::NK_Scancode_Pause:
				return NkKey::NK_Key_Pause_Break;
			case NkScancode::NK_Scancode_Insert:
				return NkKey::NK_Key_Insert;
			case NkScancode::NK_Scancode_Home:
				return NkKey::NK_Key_Home;
			case NkScancode::NK_Scancode_Page_Up:
				return NkKey::NK_Key_Page_Up;
			case NkScancode::NK_Scancode_Delete:
				return NkKey::NK_Key_Delete;
			case NkScancode::NK_Scancode_End:
				return NkKey::NK_Key_End;
			case NkScancode::NK_Scancode_Page_Down:
				return NkKey::NK_Key_Page_Down;
			case NkScancode::NK_Scancode_Right:
				return NkKey::NK_Key_Right;
			case NkScancode::NK_Scancode_Left:
				return NkKey::NK_Key_Left;
			case NkScancode::NK_Scancode_Down:
				return NkKey::NK_Key_Down;
			case NkScancode::NK_Scancode_Up:
				return NkKey::NK_Key_Up;

			// -------------------------------------------------------------
			// Pavé numérique
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Num_Lock:
				return NkKey::NK_Key_Num_Lock;
			case NkScancode::NK_Scancode_Numpad_Div:
				return NkKey::NK_Key_Numpad_Div;
			case NkScancode::NK_Scancode_Numpad_Mul:
				return NkKey::NK_Key_Numpad_Mul;
			case NkScancode::NK_Scancode_Numpad_Sub:
				return NkKey::NK_Key_Numpad_Sub;
			case NkScancode::NK_Scancode_Numpad_Add:
				return NkKey::NK_Key_Numpad_Add;
			case NkScancode::NK_Scancode_Numpad_Enter:
				return NkKey::NK_Key_Numpad_Enter;
			case NkScancode::NK_Scancode_Numpad_0:
				return NkKey::NK_Key_Numpad_0;
			case NkScancode::NK_Scancode_Numpad_1:
				return NkKey::NK_Key_Numpad_1;
			case NkScancode::NK_Scancode_Numpad_2:
				return NkKey::NK_Key_Numpad_2;
			case NkScancode::NK_Scancode_Numpad_3:
				return NkKey::NK_Key_Numpad_3;
			case NkScancode::NK_Scancode_Numpad_4:
				return NkKey::NK_Key_Numpad_4;
			case NkScancode::NK_Scancode_Numpad_5:
				return NkKey::NK_Key_Numpad_5;
			case NkScancode::NK_Scancode_Numpad_6:
				return NkKey::NK_Key_Numpad_6;
			case NkScancode::NK_Scancode_Numpad_7:
				return NkKey::NK_Key_Numpad_7;
			case NkScancode::NK_Scancode_Numpad_8:
				return NkKey::NK_Key_Numpad_8;
			case NkScancode::NK_Scancode_Numpad_9:
				return NkKey::NK_Key_Numpad_9;
			case NkScancode::NK_Scancode_Numpad_Dot:
				return NkKey::NK_Key_Numpad_Dot;
			case NkScancode::NK_Scancode_Numpad_Equals:
				return NkKey::NK_Key_Numpad_Equals;

			// -------------------------------------------------------------
			// Touches additionnelles et multimédia
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Application:
				return NkKey::NK_Key_Menu;
			case NkScancode::NK_Scancode_Mute:
				return NkKey::NK_Key_Media_Mute;
			case NkScancode::NK_Scancode_Volume_Up:
				return NkKey::NK_Key_Media_Volume_Up;
			case NkScancode::NK_Scancode_Volume_Down:
				return NkKey::NK_Key_Media_Volume_Down;
			case NkScancode::NK_Scancode_Media_Play_Pause:
				return NkKey::NK_Key_Media_Play_Pause;
			case NkScancode::NK_Scancode_Media_Stop:
				return NkKey::NK_Key_Media_Stop;
			case NkScancode::NK_Scancode_Media_Next:
				return NkKey::NK_Key_Media_Next;
			case NkScancode::NK_Scancode_Media_Prev:
				return NkKey::NK_Key_Media_Prev;

			// -------------------------------------------------------------
			// Modificateurs
			// -------------------------------------------------------------
			case NkScancode::NK_Scancode_Left_Ctrl:
				return NkKey::NK_Key_Left_Ctrl;
			case NkScancode::NK_Scancode_Left_Shift:
				return NkKey::NK_Key_Left_Shift;
			case NkScancode::NK_Scancode_Left_Alt:
				return NkKey::NK_Key_Left_Alt;
			case NkScancode::NK_Scancode_Left_Super:
				return NkKey::NK_Key_Left_Super;
			case NkScancode::NK_Scancode_Right_Ctrl:
				return NkKey::NK_Key_Right_Ctrl;
			case NkScancode::NK_Scancode_Right_Shift:
				return NkKey::NK_Key_Right_Shift;
			case NkScancode::NK_Scancode_Right_Alt:
				return NkKey::NK_Key_Right_Alt;
			case NkScancode::NK_Scancode_Right_Super:
				return NkKey::NK_Key_Right_Super;

			// -------------------------------------------------------------
			// Fallback : scancode non reconnu ou hors plage
			// -------------------------------------------------------------
			default:
				return NkKey::NK_Key_Unknown;
		}
	}

	// =====================================================================
	// NkScancodeFromWin32 — Mapping PS/2 Set-1 (Win32) → USB HID
	// =====================================================================

	/// @brief Convertit un scancode PS/2 Set-1 Win32 vers un scancode USB HID
	/// @param win32 Scancode brut (bits 16–23 du LPARAM de WM_KEYDOWN, valeur 0x00–0x7F)
	/// @param ext true si la touche est étendue (bit 24 du LPARAM = 1, préfixe 0xE0 PS/2)
	/// @return NkScancode USB HID équivalent, ou NK_Scancode_Unknown si non mappé
	/// @note Les touches étendues (flèches, Insert, Delete, Ctrl/Alt droits...)
	///       ont un scancode PS/2 identique aux touches non-étendues mais avec
	///       un préfixe 0xE0 — ce bit doit être passé séparément via le paramètre ext
	/// @note Fonction noexcept pour usage dans les hot paths de l'input
	NkScancode NkScancodeFromWin32(uint32 win32, bool ext) noexcept {
		// -------------------------------------------------------------
		// Table de mapping PS/2 Set-1 normale (0x00–0x58) → USB HID
		// Indexée directement par le scancode brut (0–127)
		// Les entrées non définies restent à NK_Scancode_Unknown (valeur par défaut)
		// -------------------------------------------------------------
		static const NkScancode kNormalTable[0x80] = {
			// 0x00–0x0F : Inconnu, Escape, Chiffres 1–9, 0, -, =, Backspace, Tab
			NkScancode::NK_Scancode_Unknown,   // 0x00
			NkScancode::NK_Scancode_Escape,	   // 0x01
			NkScancode::NK_Scancode_1,		   // 0x02
			NkScancode::NK_Scancode_2,		   // 0x03
			NkScancode::NK_Scancode_3,		   // 0x04
			NkScancode::NK_Scancode_4,		   // 0x05
			NkScancode::NK_Scancode_5,		   // 0x06
			NkScancode::NK_Scancode_6,		   // 0x07
			NkScancode::NK_Scancode_7,		   // 0x08
			NkScancode::NK_Scancode_8,		   // 0x09
			NkScancode::NK_Scancode_9,		   // 0x0A
			NkScancode::NK_Scancode_0,		   // 0x0B
			NkScancode::NK_Scancode_Minus,	   // 0x0C
			NkScancode::NK_Scancode_Equals,	   // 0x0D
			NkScancode::NK_Scancode_Backspace, // 0x0E
			NkScancode::NK_Scancode_Tab,	   // 0x0F

			// 0x10–0x1F : Q–P, [, ], Enter, LCtrl, A–L
			NkScancode::NK_Scancode_Q,			   // 0x10
			NkScancode::NK_Scancode_W,			   // 0x11
			NkScancode::NK_Scancode_E,			   // 0x12
			NkScancode::NK_Scancode_R,			   // 0x13
			NkScancode::NK_Scancode_T,			   // 0x14
			NkScancode::NK_Scancode_Y,			   // 0x15
			NkScancode::NK_Scancode_U,			   // 0x16
			NkScancode::NK_Scancode_I,			   // 0x17
			NkScancode::NK_Scancode_O,			   // 0x18
			NkScancode::NK_Scancode_P,			   // 0x19
			NkScancode::NK_Scancode_Left_Bracket,  // 0x1A
			NkScancode::NK_Scancode_Right_Bracket, // 0x1B
			NkScancode::NK_Scancode_Enter,		   // 0x1C
			NkScancode::NK_Scancode_Left_Ctrl,	   // 0x1D
			NkScancode::NK_Scancode_A,			   // 0x1E
			NkScancode::NK_Scancode_S,			   // 0x1F

			// 0x20–0x2F : D–K, ;, ', `, LShift, \, Z–M
			NkScancode::NK_Scancode_D,			// 0x20
			NkScancode::NK_Scancode_F,			// 0x21
			NkScancode::NK_Scancode_G,			// 0x22
			NkScancode::NK_Scancode_H,			// 0x23
			NkScancode::NK_Scancode_J,			// 0x24
			NkScancode::NK_Scancode_K,			// 0x25
			NkScancode::NK_Scancode_L,			// 0x26
			NkScancode::NK_Scancode_Semicolon,	// 0x27
			NkScancode::NK_Scancode_Apostrophe, // 0x28
			NkScancode::NK_Scancode_Grave,		// 0x29
			NkScancode::NK_Scancode_Left_Shift, // 0x2A
			NkScancode::NK_Scancode_Backslash,	// 0x2B
			NkScancode::NK_Scancode_Z,			// 0x2C
			NkScancode::NK_Scancode_X,			// 0x2D
			NkScancode::NK_Scancode_C,			// 0x2E
			NkScancode::NK_Scancode_V,			// 0x2F

			// 0x30–0x3F : B–/, RShift, Numpad *, LAlt, Space, CapsLock, F1–F6
			NkScancode::NK_Scancode_B,			 // 0x30
			NkScancode::NK_Scancode_N,			 // 0x31
			NkScancode::NK_Scancode_M,			 // 0x32
			NkScancode::NK_Scancode_Comma,		 // 0x33
			NkScancode::NK_Scancode_Period,		 // 0x34
			NkScancode::NK_Scancode_Slash,		 // 0x35
			NkScancode::NK_Scancode_Right_Shift, // 0x36
			NkScancode::NK_Scancode_Numpad_Mul,	 // 0x37
			NkScancode::NK_Scancode_Left_Alt,	 // 0x38
			NkScancode::NK_Scancode_Space,		 // 0x39
			NkScancode::NK_Scancode_Caps_Lock,	 // 0x3A
			NkScancode::NK_Scancode_F1,			 // 0x3B
			NkScancode::NK_Scancode_F2,			 // 0x3C
			NkScancode::NK_Scancode_F3,			 // 0x3D
			NkScancode::NK_Scancode_F4,			 // 0x3E
			NkScancode::NK_Scancode_F5,			 // 0x3F

			// 0x40–0x4F : F6–F10, NumLock, ScrollLock, Numpad 7–3, Numpad -
			NkScancode::NK_Scancode_F6,			 // 0x40
			NkScancode::NK_Scancode_F7,			 // 0x41
			NkScancode::NK_Scancode_F8,			 // 0x42
			NkScancode::NK_Scancode_F9,			 // 0x43
			NkScancode::NK_Scancode_F10,		 // 0x44
			NkScancode::NK_Scancode_Num_Lock,	 // 0x45
			NkScancode::NK_Scancode_Scroll_Lock, // 0x46
			NkScancode::NK_Scancode_Numpad_7,	 // 0x47
			NkScancode::NK_Scancode_Numpad_8,	 // 0x48
			NkScancode::NK_Scancode_Numpad_9,	 // 0x49
			NkScancode::NK_Scancode_Numpad_Sub,	 // 0x4A
			NkScancode::NK_Scancode_Numpad_4,	 // 0x4B
			NkScancode::NK_Scancode_Numpad_5,	 // 0x4C
			NkScancode::NK_Scancode_Numpad_6,	 // 0x4D
			NkScancode::NK_Scancode_Numpad_Add,	 // 0x4E
			NkScancode::NK_Scancode_Numpad_1,	 // 0x4F

			// 0x50–0x5F : Numpad 2–0, ., (SysRq), (Inconnu), ISO \, F11, F12
			NkScancode::NK_Scancode_Numpad_2,		 // 0x50
			NkScancode::NK_Scancode_Numpad_3,		 // 0x51
			NkScancode::NK_Scancode_Numpad_0,		 // 0x52
			NkScancode::NK_Scancode_Numpad_Dot,		 // 0x53
			NkScancode::NK_Scancode_Unknown,		 // 0x54 — SysRq (non mappé)
			NkScancode::NK_Scancode_Unknown,		 // 0x55
			NkScancode::NK_Scancode_Nonus_Backslash, // 0x56 — ISO backslash
			NkScancode::NK_Scancode_F11,			 // 0x57
			NkScancode::NK_Scancode_F12,			 // 0x58
			// 0x59–0x7F : Non définis → NK_Scancode_Unknown (remplissage automatique)
		};

		// -------------------------------------------------------------
		// Validation de la plage d'entrée : scancode Win32 doit être < 0x80
		// -------------------------------------------------------------
		if (win32 >= 0x80) {
			return NkScancode::NK_Scancode_Unknown;
		}

		// -------------------------------------------------------------
		// Gestion des touches étendues (préfixe 0xE0 PS/2)
		// Ces touches partagent le même scancode brut que les non-étendues
		// mais ont une sémantique différente (ex: Enter vs Numpad Enter)
		// -------------------------------------------------------------
		if (ext) {
			switch (win32) {
				case 0x1C:
					return NkScancode::NK_Scancode_Numpad_Enter; // Enter du pavé numérique
				case 0x1D:
					return NkScancode::NK_Scancode_Right_Ctrl; // Control droit
				case 0x35:
					return NkScancode::NK_Scancode_Numpad_Div; // Division du pavé numérique
				case 0x37:
					return NkScancode::NK_Scancode_Print_Screen; // Print Screen (étendu)
				case 0x38:
					return NkScancode::NK_Scancode_Right_Alt; // Alt droit (AltGr)
				case 0x47:
					return NkScancode::NK_Scancode_Home; // Home (flèche)
				case 0x48:
					return NkScancode::NK_Scancode_Up; // Flèche haut
				case 0x49:
					return NkScancode::NK_Scancode_Page_Up; // Page Up
				case 0x4B:
					return NkScancode::NK_Scancode_Left; // Flèche gauche
				case 0x4D:
					return NkScancode::NK_Scancode_Right; // Flèche droite
				case 0x4F:
					return NkScancode::NK_Scancode_End; // End
				case 0x50:
					return NkScancode::NK_Scancode_Down; // Flèche bas
				case 0x51:
					return NkScancode::NK_Scancode_Page_Down; // Page Down
				case 0x52:
					return NkScancode::NK_Scancode_Insert; // Insert
				case 0x53:
					return NkScancode::NK_Scancode_Delete; // Delete
				case 0x5B:
					return NkScancode::NK_Scancode_Left_Super; // Super gauche (Win/Cmd)
				case 0x5C:
					return NkScancode::NK_Scancode_Right_Super; // Super droit
				case 0x5D:
					return NkScancode::NK_Scancode_Application; // Touche Menu contextuel
				default:
					return NkScancode::NK_Scancode_Unknown; // Code étendu non reconnu
			}
		}

		// -------------------------------------------------------------
		// Fallback : lookup dans la table normale (non-étendue)
		// -------------------------------------------------------------
		return kNormalTable[win32];
	}

	// =====================================================================
	// NkScancodeFromLinux — Mapping evdev keycode → USB HID
	// =====================================================================

	/// @brief Convertit un keycode Linux evdev vers un scancode USB HID
	/// @param kc Code clavier evdev (0–255, issu de <linux/input-event-codes.h>)
	/// @return NkScancode USB HID équivalent, ou NK_Scancode_Unknown si non mappé
	/// @note Les keycodes evdev sont déjà proches du standard USB HID,
	///       ce qui simplifie le mapping direct via switch exhaustif
	/// @note Pour XCB/XLib, utiliser NkScancodeFromXKeycode() qui gère
	///       l'offset historique (xkeycode = evdev + 8)
	/// @note Fonction noexcept pour usage dans les hot paths de l'input
	NkScancode NkScancodeFromLinux(uint32 kc) noexcept {
		// Dispatch par switch exhaustif — optimisé en table de saut par le compilateur
		// Mapping direct evdev → USB HID (valeurs très proches, souvent identité)
		switch (kc) {
			// -------------------------------------------------------------
			// Échap, chiffres, symboles de la ligne supérieure
			// -------------------------------------------------------------
			case 1:
				return NkScancode::NK_Scancode_Escape;
			case 2:
				return NkScancode::NK_Scancode_1;
			case 3:
				return NkScancode::NK_Scancode_2;
			case 4:
				return NkScancode::NK_Scancode_3;
			case 5:
				return NkScancode::NK_Scancode_4;
			case 6:
				return NkScancode::NK_Scancode_5;
			case 7:
				return NkScancode::NK_Scancode_6;
			case 8:
				return NkScancode::NK_Scancode_7;
			case 9:
				return NkScancode::NK_Scancode_8;
			case 10:
				return NkScancode::NK_Scancode_9;
			case 11:
				return NkScancode::NK_Scancode_0;
			case 12:
				return NkScancode::NK_Scancode_Minus;
			case 13:
				return NkScancode::NK_Scancode_Equals;
			case 14:
				return NkScancode::NK_Scancode_Backspace;

			// -------------------------------------------------------------
			// Tab, lettres Q–P, crochets, Enter, modificateurs gauche
			// -------------------------------------------------------------
			case 15:
				return NkScancode::NK_Scancode_Tab;
			case 16:
				return NkScancode::NK_Scancode_Q;
			case 17:
				return NkScancode::NK_Scancode_W;
			case 18:
				return NkScancode::NK_Scancode_E;
			case 19:
				return NkScancode::NK_Scancode_R;
			case 20:
				return NkScancode::NK_Scancode_T;
			case 21:
				return NkScancode::NK_Scancode_Y;
			case 22:
				return NkScancode::NK_Scancode_U;
			case 23:
				return NkScancode::NK_Scancode_I;
			case 24:
				return NkScancode::NK_Scancode_O;
			case 25:
				return NkScancode::NK_Scancode_P;
			case 26:
				return NkScancode::NK_Scancode_Left_Bracket;
			case 27:
				return NkScancode::NK_Scancode_Right_Bracket;
			case 28:
				return NkScancode::NK_Scancode_Enter;
			case 29:
				return NkScancode::NK_Scancode_Left_Ctrl;

			// -------------------------------------------------------------
			// Lettres A–L, ponctuation, Shift gauche, backslash
			// -------------------------------------------------------------
			case 30:
				return NkScancode::NK_Scancode_A;
			case 31:
				return NkScancode::NK_Scancode_S;
			case 32:
				return NkScancode::NK_Scancode_D;
			case 33:
				return NkScancode::NK_Scancode_F;
			case 34:
				return NkScancode::NK_Scancode_G;
			case 35:
				return NkScancode::NK_Scancode_H;
			case 36:
				return NkScancode::NK_Scancode_J;
			case 37:
				return NkScancode::NK_Scancode_K;
			case 38:
				return NkScancode::NK_Scancode_L;
			case 39:
				return NkScancode::NK_Scancode_Semicolon;
			case 40:
				return NkScancode::NK_Scancode_Apostrophe;
			case 41:
				return NkScancode::NK_Scancode_Grave;
			case 42:
				return NkScancode::NK_Scancode_Left_Shift;
			case 43:
				return NkScancode::NK_Scancode_Backslash;

			// -------------------------------------------------------------
			// Lettres Z–M, ponctuation, Shift droit, Numpad *, Alt gauche
			// -------------------------------------------------------------
			case 44:
				return NkScancode::NK_Scancode_Z;
			case 45:
				return NkScancode::NK_Scancode_X;
			case 46:
				return NkScancode::NK_Scancode_C;
			case 47:
				return NkScancode::NK_Scancode_V;
			case 48:
				return NkScancode::NK_Scancode_B;
			case 49:
				return NkScancode::NK_Scancode_N;
			case 50:
				return NkScancode::NK_Scancode_M;
			case 51:
				return NkScancode::NK_Scancode_Comma;
			case 52:
				return NkScancode::NK_Scancode_Period;
			case 53:
				return NkScancode::NK_Scancode_Slash;
			case 54:
				return NkScancode::NK_Scancode_Right_Shift;
			case 55:
				return NkScancode::NK_Scancode_Numpad_Mul;
			case 56:
				return NkScancode::NK_Scancode_Left_Alt;
			case 57:
				return NkScancode::NK_Scancode_Space;

			// -------------------------------------------------------------
			// CapsLock, F1–F12, verrous, pavé numérique
			// -------------------------------------------------------------
			case 58:
				return NkScancode::NK_Scancode_Caps_Lock;
			case 59:
				return NkScancode::NK_Scancode_F1;
			case 60:
				return NkScancode::NK_Scancode_F2;
			case 61:
				return NkScancode::NK_Scancode_F3;
			case 62:
				return NkScancode::NK_Scancode_F4;
			case 63:
				return NkScancode::NK_Scancode_F5;
			case 64:
				return NkScancode::NK_Scancode_F6;
			case 65:
				return NkScancode::NK_Scancode_F7;
			case 66:
				return NkScancode::NK_Scancode_F8;
			case 67:
				return NkScancode::NK_Scancode_F9;
			case 68:
				return NkScancode::NK_Scancode_F10;
			case 69:
				return NkScancode::NK_Scancode_Num_Lock;
			case 70:
				return NkScancode::NK_Scancode_Scroll_Lock;
			case 71:
				return NkScancode::NK_Scancode_Numpad_7;
			case 72:
				return NkScancode::NK_Scancode_Numpad_8;
			case 73:
				return NkScancode::NK_Scancode_Numpad_9;
			case 74:
				return NkScancode::NK_Scancode_Numpad_Sub;
			case 75:
				return NkScancode::NK_Scancode_Numpad_4;
			case 76:
				return NkScancode::NK_Scancode_Numpad_5;
			case 77:
				return NkScancode::NK_Scancode_Numpad_6;
			case 78:
				return NkScancode::NK_Scancode_Numpad_Add;
			case 79:
				return NkScancode::NK_Scancode_Numpad_1;
			case 80:
				return NkScancode::NK_Scancode_Numpad_2;
			case 81:
				return NkScancode::NK_Scancode_Numpad_3;
			case 82:
				return NkScancode::NK_Scancode_Numpad_0;
			case 83:
				return NkScancode::NK_Scancode_Numpad_Dot;

			// -------------------------------------------------------------
			// ISO backslash, F11–F12, touches étendues (pavé numérique, navigation)
			// -------------------------------------------------------------
			case 86:
				return NkScancode::NK_Scancode_Nonus_Backslash;
			case 87:
				return NkScancode::NK_Scancode_F11;
			case 88:
				return NkScancode::NK_Scancode_F12;
			case 96:
				return NkScancode::NK_Scancode_Numpad_Enter;
			case 97:
				return NkScancode::NK_Scancode_Right_Ctrl;
			case 98:
				return NkScancode::NK_Scancode_Numpad_Div;
			case 99:
				return NkScancode::NK_Scancode_Print_Screen;
			case 100:
				return NkScancode::NK_Scancode_Right_Alt;

			// -------------------------------------------------------------
			// Navigation : Home, flèches, Page Up/Down, Insert, Delete
			// -------------------------------------------------------------
			case 102:
				return NkScancode::NK_Scancode_Home;
			case 103:
				return NkScancode::NK_Scancode_Up;
			case 104:
				return NkScancode::NK_Scancode_Page_Up;
			case 105:
				return NkScancode::NK_Scancode_Left;
			case 106:
				return NkScancode::NK_Scancode_Right;
			case 107:
				return NkScancode::NK_Scancode_End;
			case 108:
				return NkScancode::NK_Scancode_Down;
			case 109:
				return NkScancode::NK_Scancode_Page_Down;
			case 110:
				return NkScancode::NK_Scancode_Insert;
			case 111:
				return NkScancode::NK_Scancode_Delete;

			// -------------------------------------------------------------
			// Touches multimédia et système
			// -------------------------------------------------------------
			case 113:
				return NkScancode::NK_Scancode_Mute;
			case 114:
				return NkScancode::NK_Scancode_Volume_Down;
			case 115:
				return NkScancode::NK_Scancode_Volume_Up;
			case 119:
				return NkScancode::NK_Scancode_Pause;
			case 125:
				return NkScancode::NK_Scancode_Left_Super;
			case 126:
				return NkScancode::NK_Scancode_Right_Super;
			case 127:
				return NkScancode::NK_Scancode_Application;

			// -------------------------------------------------------------
			// Fallback : keycode non reconnu ou hors plage mappée
			// -------------------------------------------------------------
			default:
				return NkScancode::NK_Scancode_Unknown;
		}
	}

	/// @brief Convertit un keycode X11 (XCB/XLib) vers un scancode USB HID
	/// @param xkeycode Code clavier X11 (1–255, issu de xcb_keycode_t)
	/// @return NkScancode USB HID équivalent, ou NK_Scancode_Unknown si non mappé
	/// @note Les keycodes X11 ont un offset historique de +8 par rapport à evdev :
	///       xkeycode = evdev_keycode + 8
	/// @note Cette fonction applique automatiquement la soustraction de l'offset
	///       avant de déléguer à NkScancodeFromLinux()
	/// @note Fonction noexcept pour usage dans les hot paths de l'input
	NkScancode NkScancodeFromXKeycode(uint32 xkeycode) noexcept {
		// Validation : les keycodes X11 valides sont >= 8 (après offset)
		if (xkeycode >= 8) {
			// Soustraction de l'offset historique puis conversion evdev → USB HID
			return NkScancodeFromLinux(xkeycode - 8);
		}
		// Keycode trop bas pour être valide après soustraction d'offset
		return NkScancode::NK_Scancode_Unknown;
	}

	// =====================================================================
	// NkScancodeFromMac — Mapping Carbon keyCode (macOS) → USB HID
	// =====================================================================

	/// @brief Convertit un keyCode Carbon macOS vers un scancode USB HID
	/// @param kc Code clavier Carbon (0–127, issu de NSEvent.keyCode)
	/// @return NkScancode USB HID équivalent, ou NK_Scancode_Unknown si non mappé
	/// @note Les keyCodes macOS sont déjà basés sur la position physique
	///       (layout US-QWERTY de référence), ce qui simplifie le mapping
	/// @note Certains keyCodes macOS ont des sémantiques spécifiques :
	///       - 0x36/0x37 : Cmd droit/gauche → Super
	///       - 0x47 : Clear → Num Lock
	///       - 0x72 : Help → Insert
	/// @note Fonction noexcept pour usage dans les hot paths de l'input
	NkScancode NkScancodeFromMac(uint32 kc) noexcept {
		// Dispatch par switch exhaustif — optimisé en table de saut par le compilateur
		// Mapping direct Carbon keyCode → USB HID (basé sur position physique)
		switch (kc) {
			// -------------------------------------------------------------
			// Lettres (layout QWERTY US de référence — ordre non alphabétique)
			// -------------------------------------------------------------
			case 0x00:
				return NkScancode::NK_Scancode_A;
			case 0x01:
				return NkScancode::NK_Scancode_S;
			case 0x02:
				return NkScancode::NK_Scancode_D;
			case 0x03:
				return NkScancode::NK_Scancode_F;
			case 0x04:
				return NkScancode::NK_Scancode_H;
			case 0x05:
				return NkScancode::NK_Scancode_G;
			case 0x06:
				return NkScancode::NK_Scancode_Z;
			case 0x07:
				return NkScancode::NK_Scancode_X;
			case 0x08:
				return NkScancode::NK_Scancode_C;
			case 0x09:
				return NkScancode::NK_Scancode_V;
			case 0x0B:
				return NkScancode::NK_Scancode_B;
			case 0x0C:
				return NkScancode::NK_Scancode_Q;
			case 0x0D:
				return NkScancode::NK_Scancode_W;
			case 0x0E:
				return NkScancode::NK_Scancode_E;
			case 0x0F:
				return NkScancode::NK_Scancode_R;
			case 0x10:
				return NkScancode::NK_Scancode_Y;
			case 0x11:
				return NkScancode::NK_Scancode_T;

			// -------------------------------------------------------------
			// Chiffres et symboles de la ligne supérieure
			// -------------------------------------------------------------
			case 0x12:
				return NkScancode::NK_Scancode_1;
			case 0x13:
				return NkScancode::NK_Scancode_2;
			case 0x14:
				return NkScancode::NK_Scancode_3;
			case 0x15:
				return NkScancode::NK_Scancode_4;
			case 0x16:
				return NkScancode::NK_Scancode_6; // Note : 5 est à 0x17
			case 0x17:
				return NkScancode::NK_Scancode_5;
			case 0x18:
				return NkScancode::NK_Scancode_Equals;
			case 0x19:
				return NkScancode::NK_Scancode_9;
			case 0x1A:
				return NkScancode::NK_Scancode_7;
			case 0x1B:
				return NkScancode::NK_Scancode_Minus;
			case 0x1C:
				return NkScancode::NK_Scancode_8;
			case 0x1D:
				return NkScancode::NK_Scancode_0;
			case 0x1E:
				return NkScancode::NK_Scancode_Right_Bracket;
			case 0x1F:
				return NkScancode::NK_Scancode_O;
			case 0x20:
				return NkScancode::NK_Scancode_U;
			case 0x21:
				return NkScancode::NK_Scancode_Left_Bracket;
			case 0x22:
				return NkScancode::NK_Scancode_I;
			case 0x23:
				return NkScancode::NK_Scancode_P;

			// -------------------------------------------------------------
			// Enter, lettres L–M, ponctuation, Tab, Space, Grave, Backspace
			// -------------------------------------------------------------
			case 0x24:
				return NkScancode::NK_Scancode_Enter;
			case 0x25:
				return NkScancode::NK_Scancode_L;
			case 0x26:
				return NkScancode::NK_Scancode_J;
			case 0x27:
				return NkScancode::NK_Scancode_Apostrophe;
			case 0x28:
				return NkScancode::NK_Scancode_K;
			case 0x29:
				return NkScancode::NK_Scancode_Semicolon;
			case 0x2A:
				return NkScancode::NK_Scancode_Backslash;
			case 0x2B:
				return NkScancode::NK_Scancode_Comma;
			case 0x2C:
				return NkScancode::NK_Scancode_Slash;
			case 0x2D:
				return NkScancode::NK_Scancode_N;
			case 0x2E:
				return NkScancode::NK_Scancode_M;
			case 0x2F:
				return NkScancode::NK_Scancode_Period;
			case 0x30:
				return NkScancode::NK_Scancode_Tab;
			case 0x31:
				return NkScancode::NK_Scancode_Space;
			case 0x32:
				return NkScancode::NK_Scancode_Grave;
			case 0x33:
				return NkScancode::NK_Scancode_Backspace;

			// -------------------------------------------------------------
			// Échap, Super (Cmd), modificateurs
			// -------------------------------------------------------------
			case 0x35:
				return NkScancode::NK_Scancode_Escape;
			case 0x36:
				return NkScancode::NK_Scancode_Right_Super; // Cmd droit
			case 0x37:
				return NkScancode::NK_Scancode_Left_Super; // Cmd gauche
			case 0x38:
				return NkScancode::NK_Scancode_Left_Shift;
			case 0x39:
				return NkScancode::NK_Scancode_Caps_Lock;
			case 0x3A:
				return NkScancode::NK_Scancode_Left_Alt;
			case 0x3B:
				return NkScancode::NK_Scancode_Left_Ctrl;
			case 0x3C:
				return NkScancode::NK_Scancode_Right_Shift;
			case 0x3D:
				return NkScancode::NK_Scancode_Right_Alt;
			case 0x3E:
				return NkScancode::NK_Scancode_Right_Ctrl;

			// -------------------------------------------------------------
			// Touches de fonction F3–F20 (ordre non séquentiel sur macOS)
			// -------------------------------------------------------------
			case 0x40:
				return NkScancode::NK_Scancode_F17;
			case 0x43:
				return NkScancode::NK_Scancode_Numpad_Mul;
			case 0x45:
				return NkScancode::NK_Scancode_Numpad_Add;
			case 0x47:
				return NkScancode::NK_Scancode_Num_Lock; // Clear sur pavé numérique
			case 0x48:
				return NkScancode::NK_Scancode_Volume_Up;
			case 0x49:
				return NkScancode::NK_Scancode_Volume_Down;
			case 0x4A:
				return NkScancode::NK_Scancode_Mute;
			case 0x4B:
				return NkScancode::NK_Scancode_Numpad_Div;
			case 0x4C:
				return NkScancode::NK_Scancode_Numpad_Enter;
			case 0x4E:
				return NkScancode::NK_Scancode_Numpad_Sub;
			case 0x4F:
				return NkScancode::NK_Scancode_F18;
			case 0x50:
				return NkScancode::NK_Scancode_F19;
			case 0x51:
				return NkScancode::NK_Scancode_Numpad_Equals;

			// -------------------------------------------------------------
			// Pavé numérique 0–9
			// -------------------------------------------------------------
			case 0x52:
				return NkScancode::NK_Scancode_Numpad_0;
			case 0x53:
				return NkScancode::NK_Scancode_Numpad_1;
			case 0x54:
				return NkScancode::NK_Scancode_Numpad_2;
			case 0x55:
				return NkScancode::NK_Scancode_Numpad_3;
			case 0x56:
				return NkScancode::NK_Scancode_Numpad_4;
			case 0x57:
				return NkScancode::NK_Scancode_Numpad_5;
			case 0x58:
				return NkScancode::NK_Scancode_Numpad_6;
			case 0x59:
				return NkScancode::NK_Scancode_Numpad_7;
			case 0x5A:
				return NkScancode::NK_Scancode_F20;
			case 0x5B:
				return NkScancode::NK_Scancode_Numpad_8;
			case 0x5C:
				return NkScancode::NK_Scancode_Numpad_9;

			// -------------------------------------------------------------
			// Touches de fonction F1–F16 (ordre dispersé)
			// -------------------------------------------------------------
			case 0x60:
				return NkScancode::NK_Scancode_F5;
			case 0x61:
				return NkScancode::NK_Scancode_F6;
			case 0x62:
				return NkScancode::NK_Scancode_F7;
			case 0x63:
				return NkScancode::NK_Scancode_F3;
			case 0x64:
				return NkScancode::NK_Scancode_F8;
			case 0x65:
				return NkScancode::NK_Scancode_F9;
			case 0x67:
				return NkScancode::NK_Scancode_F11;
			case 0x69:
				return NkScancode::NK_Scancode_F13;
			case 0x6A:
				return NkScancode::NK_Scancode_F16;
			case 0x6B:
				return NkScancode::NK_Scancode_F14;
			case 0x6D:
				return NkScancode::NK_Scancode_F10;
			case 0x6F:
				return NkScancode::NK_Scancode_F12;
			case 0x71:
				return NkScancode::NK_Scancode_F15;

			// -------------------------------------------------------------
			// Navigation et édition
			// -------------------------------------------------------------
			case 0x72:
				return NkScancode::NK_Scancode_Insert; // Help = Insert sur macOS
			case 0x73:
				return NkScancode::NK_Scancode_Home;
			case 0x74:
				return NkScancode::NK_Scancode_Page_Up;
			case 0x75:
				return NkScancode::NK_Scancode_Delete;
			case 0x76:
				return NkScancode::NK_Scancode_F4;
			case 0x77:
				return NkScancode::NK_Scancode_End;
			case 0x78:
				return NkScancode::NK_Scancode_F2;
			case 0x79:
				return NkScancode::NK_Scancode_Page_Down;
			case 0x7A:
				return NkScancode::NK_Scancode_F1;

			// -------------------------------------------------------------
			// Flèches directionnelles
			// -------------------------------------------------------------
			case 0x7B:
				return NkScancode::NK_Scancode_Left;
			case 0x7C:
				return NkScancode::NK_Scancode_Right;
			case 0x7D:
				return NkScancode::NK_Scancode_Down;
			case 0x7E:
				return NkScancode::NK_Scancode_Up;

			// -------------------------------------------------------------
			// Fallback : keyCode non reconnu ou hors plage mappée
			// -------------------------------------------------------------
			default:
				return NkScancode::NK_Scancode_Unknown;
		}
	}

	// =====================================================================
	// NkScancodeFromDOMCode — Mapping DOM KeyboardEvent.code → USB HID
	// =====================================================================

	/// @brief Convertit un DOM code Web vers un scancode USB HID
	/// @param code Chaîne KeyboardEvent.code (ex: "KeyA", "Space", "ArrowLeft")
	/// @return NkScancode USB HID équivalent, ou NK_Scancode_Unknown si non reconnu ou nullptr
	/// @note Basé sur la spec UI Events : https://w3c.github.io/uievents-code/
	/// @note Les codes DOM sont layout-independent, idéaux pour un mapping fiable
	/// @note Cette fonction est utilisée dans le backend WebAssembly/WASM
	/// @note Fonction noexcept pour usage dans les hot paths de l'input
	NkScancode NkScancodeFromDOMCode(const char *code) noexcept {
		// -------------------------------------------------------------
		// Validation d'entrée : nullptr ou chaîne vide → UNKNOWN
		// -------------------------------------------------------------
		if (!code || !code[0]) {
			return NkScancode::NK_Scancode_Unknown;
		}

		// -------------------------------------------------------------
		// Structure d'entrée pour la table de recherche statique
		// -------------------------------------------------------------
		struct MappingEntry {
				const char *domCode; ///< Code DOM string (ex: "KeyA")
				NkScancode scancode; ///< Scancode USB HID équivalent
		};

		// -------------------------------------------------------------
		// Table de recherche statique : DOM code → NkScancode
		// Ordonnée logiquement par catégorie pour la maintenance
		// Terminée par une sentinelle {nullptr, NK_Scancode_Unknown}
		// -------------------------------------------------------------
		static const MappingEntry kTable[] = {// Lettres (KeyA–KeyZ)
											  {"KeyA", NkScancode::NK_Scancode_A},
											  {"KeyB", NkScancode::NK_Scancode_B},
											  {"KeyC", NkScancode::NK_Scancode_C},
											  {"KeyD", NkScancode::NK_Scancode_D},
											  {"KeyE", NkScancode::NK_Scancode_E},
											  {"KeyF", NkScancode::NK_Scancode_F},
											  {"KeyG", NkScancode::NK_Scancode_G},
											  {"KeyH", NkScancode::NK_Scancode_H},
											  {"KeyI", NkScancode::NK_Scancode_I},
											  {"KeyJ", NkScancode::NK_Scancode_J},
											  {"KeyK", NkScancode::NK_Scancode_K},
											  {"KeyL", NkScancode::NK_Scancode_L},
											  {"KeyM", NkScancode::NK_Scancode_M},
											  {"KeyN", NkScancode::NK_Scancode_N},
											  {"KeyO", NkScancode::NK_Scancode_O},
											  {"KeyP", NkScancode::NK_Scancode_P},
											  {"KeyQ", NkScancode::NK_Scancode_Q},
											  {"KeyR", NkScancode::NK_Scancode_R},
											  {"KeyS", NkScancode::NK_Scancode_S},
											  {"KeyT", NkScancode::NK_Scancode_T},
											  {"KeyU", NkScancode::NK_Scancode_U},
											  {"KeyV", NkScancode::NK_Scancode_V},
											  {"KeyW", NkScancode::NK_Scancode_W},
											  {"KeyX", NkScancode::NK_Scancode_X},
											  {"KeyY", NkScancode::NK_Scancode_Y},
											  {"KeyZ", NkScancode::NK_Scancode_Z},

											  // Chiffres (Digit0–Digit9)
											  {"Digit1", NkScancode::NK_Scancode_1},
											  {"Digit2", NkScancode::NK_Scancode_2},
											  {"Digit3", NkScancode::NK_Scancode_3},
											  {"Digit4", NkScancode::NK_Scancode_4},
											  {"Digit5", NkScancode::NK_Scancode_5},
											  {"Digit6", NkScancode::NK_Scancode_6},
											  {"Digit7", NkScancode::NK_Scancode_7},
											  {"Digit8", NkScancode::NK_Scancode_8},
											  {"Digit9", NkScancode::NK_Scancode_9},
											  {"Digit0", NkScancode::NK_Scancode_0},

											  // Touches de contrôle et ponctuation
											  {"Enter", NkScancode::NK_Scancode_Enter},
											  {"Escape", NkScancode::NK_Scancode_Escape},
											  {"Backspace", NkScancode::NK_Scancode_Backspace},
											  {"Tab", NkScancode::NK_Scancode_Tab},
											  {"Space", NkScancode::NK_Scancode_Space},
											  {"Minus", NkScancode::NK_Scancode_Minus},
											  {"Equal", NkScancode::NK_Scancode_Equals},
											  {"BracketLeft", NkScancode::NK_Scancode_Left_Bracket},
											  {"BracketRight", NkScancode::NK_Scancode_Right_Bracket},
											  {"Backslash", NkScancode::NK_Scancode_Backslash},
											  {"Semicolon", NkScancode::NK_Scancode_Semicolon},
											  {"Quote", NkScancode::NK_Scancode_Apostrophe},
											  {"Backquote", NkScancode::NK_Scancode_Grave},
											  {"Comma", NkScancode::NK_Scancode_Comma},
											  {"Period", NkScancode::NK_Scancode_Period},
											  {"Slash", NkScancode::NK_Scancode_Slash},
											  {"CapsLock", NkScancode::NK_Scancode_Caps_Lock},

											  // Touches de fonction F1–F24
											  {"F1", NkScancode::NK_Scancode_F1},
											  {"F2", NkScancode::NK_Scancode_F2},
											  {"F3", NkScancode::NK_Scancode_F3},
											  {"F4", NkScancode::NK_Scancode_F4},
											  {"F5", NkScancode::NK_Scancode_F5},
											  {"F6", NkScancode::NK_Scancode_F6},
											  {"F7", NkScancode::NK_Scancode_F7},
											  {"F8", NkScancode::NK_Scancode_F8},
											  {"F9", NkScancode::NK_Scancode_F9},
											  {"F10", NkScancode::NK_Scancode_F10},
											  {"F11", NkScancode::NK_Scancode_F11},
											  {"F12", NkScancode::NK_Scancode_F12},
											  {"F13", NkScancode::NK_Scancode_F13},
											  {"F14", NkScancode::NK_Scancode_F14},
											  {"F15", NkScancode::NK_Scancode_F15},
											  {"F16", NkScancode::NK_Scancode_F16},
											  {"F17", NkScancode::NK_Scancode_F17},
											  {"F18", NkScancode::NK_Scancode_F18},
											  {"F19", NkScancode::NK_Scancode_F19},
											  {"F20", NkScancode::NK_Scancode_F20},
											  {"F21", NkScancode::NK_Scancode_F21},
											  {"F22", NkScancode::NK_Scancode_F22},
											  {"F23", NkScancode::NK_Scancode_F23},
											  {"F24", NkScancode::NK_Scancode_F24},

											  // Navigation et édition
											  {"PrintScreen", NkScancode::NK_Scancode_Print_Screen},
											  {"ScrollLock", NkScancode::NK_Scancode_Scroll_Lock},
											  {"Pause", NkScancode::NK_Scancode_Pause},
											  {"Insert", NkScancode::NK_Scancode_Insert},
											  {"Home", NkScancode::NK_Scancode_Home},
											  {"PageUp", NkScancode::NK_Scancode_Page_Up},
											  {"Delete", NkScancode::NK_Scancode_Delete},
											  {"End", NkScancode::NK_Scancode_End},
											  {"PageDown", NkScancode::NK_Scancode_Page_Down},
											  {"ArrowRight", NkScancode::NK_Scancode_Right},
											  {"ArrowLeft", NkScancode::NK_Scancode_Left},
											  {"ArrowDown", NkScancode::NK_Scancode_Down},
											  {"ArrowUp", NkScancode::NK_Scancode_Up},

											  // Pavé numérique
											  {"NumLock", NkScancode::NK_Scancode_Num_Lock},
											  {"NumpadDivide", NkScancode::NK_Scancode_Numpad_Div},
											  {"NumpadMultiply", NkScancode::NK_Scancode_Numpad_Mul},
											  {"NumpadSubtract", NkScancode::NK_Scancode_Numpad_Sub},
											  {"NumpadAdd", NkScancode::NK_Scancode_Numpad_Add},
											  {"NumpadEnter", NkScancode::NK_Scancode_Numpad_Enter},
											  {"NumpadDecimal", NkScancode::NK_Scancode_Numpad_Dot},
											  {"Numpad0", NkScancode::NK_Scancode_Numpad_0},
											  {"Numpad1", NkScancode::NK_Scancode_Numpad_1},
											  {"Numpad2", NkScancode::NK_Scancode_Numpad_2},
											  {"Numpad3", NkScancode::NK_Scancode_Numpad_3},
											  {"Numpad4", NkScancode::NK_Scancode_Numpad_4},
											  {"Numpad5", NkScancode::NK_Scancode_Numpad_5},
											  {"Numpad6", NkScancode::NK_Scancode_Numpad_6},
											  {"Numpad7", NkScancode::NK_Scancode_Numpad_7},
											  {"Numpad8", NkScancode::NK_Scancode_Numpad_8},
											  {"Numpad9", NkScancode::NK_Scancode_Numpad_9},
											  {"NumpadEqual", NkScancode::NK_Scancode_Numpad_Equals},

											  // Modificateurs
											  {"ShiftLeft", NkScancode::NK_Scancode_Left_Shift},
											  {"ShiftRight", NkScancode::NK_Scancode_Right_Shift},
											  {"ControlLeft", NkScancode::NK_Scancode_Left_Ctrl},
											  {"ControlRight", NkScancode::NK_Scancode_Right_Ctrl},
											  {"AltLeft", NkScancode::NK_Scancode_Left_Alt},
											  {"AltRight", NkScancode::NK_Scancode_Right_Alt},
											  {"MetaLeft", NkScancode::NK_Scancode_Left_Super},
											  {"MetaRight", NkScancode::NK_Scancode_Right_Super},
											  {"OSLeft", NkScancode::NK_Scancode_Left_Super},	// Alias DOM pour Meta
											  {"OSRight", NkScancode::NK_Scancode_Right_Super}, // Alias DOM pour Meta
											  {"ContextMenu", NkScancode::NK_Scancode_Application},

											  // ISO / International
											  {"IntlBackslash", NkScancode::NK_Scancode_Nonus_Backslash},

											  // Touches multimédia
											  {"AudioVolumeMute", NkScancode::NK_Scancode_Mute},
											  {"AudioVolumeUp", NkScancode::NK_Scancode_Volume_Up},
											  {"AudioVolumeDown", NkScancode::NK_Scancode_Volume_Down},
											  {"MediaPlayPause", NkScancode::NK_Scancode_Media_Play_Pause},
											  {"MediaStop", NkScancode::NK_Scancode_Media_Stop},
											  {"MediaTrackNext", NkScancode::NK_Scancode_Media_Next},
											  {"MediaTrackPrevious", NkScancode::NK_Scancode_Media_Prev},

											  // Sentinelle de fin de table
											  {nullptr, NkScancode::NK_Scancode_Unknown}};

		// -------------------------------------------------------------
		// Recherche linéaire dans la table (O(n), n ~ 150 entrées)
		// Suffisant pour l'initialisation d'événements clavier (non hot path)
		// -------------------------------------------------------------
		for (const MappingEntry *entry = kTable; entry->domCode != nullptr; ++entry) {
			if (std::strcmp(code, entry->domCode) == 0) {
				return entry->scancode;
			}
		}

		// -------------------------------------------------------------
		// Fallback : code DOM non reconnu
		// -------------------------------------------------------------
		return NkScancode::NK_Scancode_Unknown;
	}

} // namespace nkentseu

// =============================================================================
// EXEMPLES D'UTILISATION DE NKKEYBOARDEVENT.CPP
// =============================================================================
// Ce fichier implémente les utilitaires de conversion cross-platform des codes clavier.
// Les exemples ci-dessous illustrent les patterns d'usage recommandés.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Logging de débogage avec NkKeyToString et NkScancodeToString
// -----------------------------------------------------------------------------
/*
	#include "NKEvent/NkKeyboardEvent.h"

	void DebugKeyEvent(const nkentseu::NkKeyboardEvent& event) {
		using namespace nkentseu;

		// Affichage complet pour analyse cross-platform
		NK_FOUNDATION_LOG_DEBUG(
			"KeyEvent: key={}({}) scancode={}({}) native=0x{:X} mods={}",
			NkKeyToString(event.GetKey()),
			static_cast<uint32>(event.GetKey()),
			NkScancodeToString(event.GetScancode()),
			static_cast<uint32>(event.GetScancode()),
			event.GetNativeKey(),
			event.GetModifiers().ToString()
		);

		// Classification rapide pour filtrage
		if (NkKeyIsModifier(event.GetKey())) {
			NK_FOUNDATION_LOG_TRACE("  → Modifier key detected");
		}
		if (NkKeyIsNumpad(event.GetKey())) {
			NK_FOUNDATION_LOG_TRACE("  → Numpad key detected");
		}
		if (NkKeyIsFunctionKey(event.GetKey())) {
			NK_FOUNDATION_LOG_TRACE("  → Function key detected");
		}
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Conversion backend-specific → NkKey dans un handler Win32
// -----------------------------------------------------------------------------
/*
	// Dans le backend Windows : traitement de WM_KEYDOWN
	LRESULT OnKeyDown(HWND hwnd, WPARAM wParam, LPARAM lParam) {
		using namespace nkentseu;

		// Extraction des paramètres Win32
		uint32 vkCode = static_cast<uint32>(wParam);
		uint32 scanCode = static_cast<uint32>((lParam >> 16) & 0xFF);
		bool isExtended = (lParam & 0x01000000) != 0;

		// Conversion en deux étapes : VK → Scancode → NkKey
		NkScancode sc = NkScancodeFromWin32(scanCode, isExtended);
		NkKey key = NkScancodeToKey(sc);

		// Construction de l'événement cross-platform
		NkKeyPressEvent keyEvent(
			key,
			sc,
			GetCurrentModifierState(),  // Helper lisant GetAsyncKeyState()
			vkCode,                     // Native key pour fallback/debug
			isExtended,
			GetWindowId(hwnd)
		);

		// Dispatch dans le système d'événements
		EventManager::GetInstance().Dispatch(keyEvent);

		return 0;  // Consommé
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Mapping DOM codes dans un backend WebAssembly
// -----------------------------------------------------------------------------
/*
	// Dans le backend Web/WASM : événement JavaScript KeyboardEvent
	extern "C" void OnWebKeyDown(const char* code, const char* key, bool repeat) {
		using namespace nkentseu;

		// Conversion DOM code → Scancode → NkKey
		NkScancode sc = NkScancodeFromDOMCode(code);
		NkKey nkKey = NkScancodeToKey(sc);

		if (nkKey == NkKey::NK_Key_Unknown) {
			// Fallback optionnel : tenter de mapper via le caractère
			// (moins fiable car dépend du layout clavier utilisateur)
			nkKey = FallbackKeyFromCharacter(key);
		}

		// Construction et dispatch de l'événement
		NkKeyPressEvent event(
			nkKey,
			sc,
			ParseWebModifiers(),  // Parse CtrlKey, ShiftKey, AltKey, MetaKey
			0,                    // Pas de native key en Web
			false,
			0
		);
		event.SetRepeat(repeat);

		EventManager::GetInstance().Dispatch(event);
	}

	// Fallback très simplifié : uniquement pour les lettres ASCII
	static NkKey FallbackKeyFromCharacter(const char* keyStr) {
		if (!keyStr || !*keyStr) return NkKey::NK_Key_Unknown;
		char c = keyStr[0];
		if (c >= 'a' && c <= 'z') {
			return static_cast<NkKey>(
				static_cast<uint32>(NkKey::NK_Key_A) + (c - 'a')
			);
		}
		if (c >= 'A' && c <= 'Z') {
			return static_cast<NkKey>(
				static_cast<uint32>(NkKey::NK_Key_A) + (c - 'A')
			);
		}
		return NkKey::NK_Key_Unknown;
	}
*/

// -----------------------------------------------------------------------------
// Exemple 4 : Test unitaire de conversion pour validation cross-platform
// -----------------------------------------------------------------------------
/*
	#include "NKEvent/NkKeyboardEvent.h"
	#include <cassert>

	void TestKeyConversion() {
		using namespace nkentseu;

		// Test : même touche physique → même NkKey sur toutes les plateformes
		struct TestCase {
			const char* platform;
			uint32 nativeCode;
			bool extended;
			NkKey expected;
		};

		static const TestCase tests[] = {
			{ "Win32", 0x1E, false, NkKey::NK_Key_A },      // 'A' PS/2
			{ "Win32", 0x1C, true,  NkKey::NK_Key_Numpad_Enter }, // Numpad Enter étendu
			{ "Linux", 30,    false, NkKey::NK_Key_A },      // 'A' evdev
			{ "X11",   38,    false, NkKey::NK_Key_A },      // 'A' X11 (30+8)
			{ "macOS", 0x00,  false, NkKey::NK_Key_A },      // 'A' Carbon
			{ "Web",   "KeyA", false, NkKey::NK_Key_A },     // 'A' DOM
		};

		for (const auto& test : tests) {
			NkScancode sc = NkScancode::NK_Scancode_Unknown;

			if (strcmp(test.platform, "Win32") == 0) {
				sc = NkScancodeFromWin32(test.nativeCode, test.extended);
			} else if (strcmp(test.platform, "Linux") == 0) {
				sc = NkScancodeFromLinux(test.nativeCode);
			} else if (strcmp(test.platform, "X11") == 0) {
				sc = NkScancodeFromXKeycode(test.nativeCode);
			} else if (strcmp(test.platform, "macOS") == 0) {
				sc = NkScancodeFromMac(test.nativeCode);
			} else if (strcmp(test.platform, "Web") == 0) {
				sc = NkScancodeFromDOMCode(reinterpret_cast<const char*>(test.nativeCode));
			}

			NkKey result = NkScancodeToKey(sc);
			assert(result == test.expected && "Key conversion mismatch");
		}
	}
*/

// -----------------------------------------------------------------------------
// Exemple 5 : Gestion des modificateurs avec NkKeyIsModifier
// -----------------------------------------------------------------------------
/*
	#include "NKEvent/NkKeyboardEvent.h"

	class ShortcutValidator {
	public:
		// Vérifie si une combinaison est un raccourci valide
		static bool IsValidShortcut(nkentseu::NkKey key, const nkentseu::NkModifierState& mods) {
			using namespace nkentseu;

			// Un raccourci doit avoir au moins un modificateur principal
			if (!mods.Any()) {
				return false;
			}

			// Les touches modificateurs seules ne sont pas des raccourcis
			if (NkKeyIsModifier(key)) {
				return false;
			}

			// Exemples de raccourcis bloqués
			if (key == NkKey::NK_Key_Escape && mods.ctrl) {
				return false;  // Ctrl+Esc réservé par l'OS
			}

			return true;
		}

		// Enregistrement d'un raccourci avec validation
		bool RegisterShortcut(ShortcutId id, NkKey key, NkModifierState mods) {
			if (!IsValidShortcut(key, mods)) {
				NK_FOUNDATION_LOG_WARNING("Invalid shortcut: {}+{}",
					mods.ToString(), NkKeyToString(key));
				return false;
			}
			mShortcuts[id] = { key, mods };
			return true;
		}

	private:
		struct ShortcutDef {
			NkKey key;
			NkModifierState mods;
		};
		std::unordered_map<ShortcutId, ShortcutDef> mShortcuts;
	};
*/

// =============================================================================
// NOTES DE MAINTENANCE ET BONNES PRATIQUES
// =============================================================================
/*
	1. AJOUT D'UNE NOUVELLE TOUCHE À NkKey/NkScancode :
	   a) Ajouter l'entrée dans les enums NkKey et NkScancode (avant les sentinelles)
	   b) Mettre à jour TOUS les switch dans ce fichier :
		  - NkKeyToString
		  - NkScancodeToString
		  - NkScancodeToKey
		  - NkScancodeFromWin32/Linux/Mac/DOM si la touche est supportée
	   c) Mettre à jour les helpers : NkKeyIsModifier/Numpad/FunctionKey si pertinent
	   d) Ajouter des tests unitaires pour chaque mapping plateforme

	2. PERFORMANCE DES SWITCH EXHAUSTIFS :
	   - Les compilateurs modernes optimisent les switch d'enum en tables de saut O(1)
	   - Garder les cases groupées logiquement pour la maintenance humaine
	   - Éviter les allocations ou appels de fonction dans les branches de switch

	3. GESTION DES CODES NON RECONNUS :
	   - Toujours retourner NK_UNKNOWN/NK_Scancode_Unknown pour les codes non mappés
	   - Logger en DEBUG (pas ERROR) pour éviter le spam en production
	   - Documenter dans la Doxygen quels codes sont supportés par chaque backend

	4. TESTS CROSS-PLATFORM :
	   - Tester que la même touche physique produit le même NkKey sur toutes les plateformes
	   - Valider les cas limites : touches étendues Win32, offset X11, DOM codes rares
	   - Tester avec différents layouts clavier (AZERTY, QWERTZ, Dvorak) pour NkTextInputEvent

	5. ÉVOLUTION DES SPÉCIFICATIONS :
	   - USB HID : https://usb.org/sites/default/files/hut1_2.pdf (Table 10: Keyboard)
	   - Win32 VK : https://learn.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes
	   - Linux evdev : /usr/include/linux/input-event-codes.h
	   - macOS Carbon : <Carbon/CarbonEvents.h> (legacy, préférer CGEvent si possible)
	   - Web DOM : https://w3c.github.io/uievents-code/

	6. DÉBOGAGE DES MAPPINGS :
	   - Activer NKENTSEU_INPUT_DEBUG pour logger les conversions inconnues
	   - Fournir un outil CLI pour tester interactivement : nk-keymap-test <platform> <code>
	   - Inclure les tables de mapping dans les builds de debug pour inspection via debugger
*/

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================