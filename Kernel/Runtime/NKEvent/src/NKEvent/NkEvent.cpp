// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#include "pch.h"
#include "NKCore/Text/NkSnprintf.h"
// =============================================================================
// NKEvent/NkEvent.cpp
// Implémentation des classes et utilitaires du système d'événements Nkentseu.
//
// Contenu :
//   - NkEventCategory::ToString / FromString : sérialisation des catégories
//   - NkEventType::ToString / FromString : sérialisation des types d'événements
//   - NkEvent : implémentation des méthodes de base (constructeurs, RTTI, ToString)
//
// Design :
//   - Séparation claire entre logique de sérialisation et logique métier
//   - Utilisation de NkFormat et NkChrono pour cohérence avec le reste du projet
//   - Fonctions ToString optimisées pour le débogage sans allocation excessive
//   - Implémentations virtuelles par défaut pour NkEvent (pattern Template Method)
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Date : 2024-2026
// License : Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================

#include "NKEvent/NkEvent.h"
#include "NKEvent/NkEventApi.h"
#include "NKContainers/String/NkFormat.h"
#include "NKTime/NkChrono.h"
#include <cstdio>

namespace nkentseu {

	// =====================================================================
	// NkEventCategory — Implémentation des méthodes de sérialisation
	// =====================================================================

	/// @brief Convertit une valeur de catégorie en chaîne lisible pour le débogage
	/// @param value La valeur de catégorie à convertir (flags combinables)
	/// @return NkString contenant les noms des flags actifs, séparés par '|'
	/// @note Gère les cas spéciaux NK_EventCategory_None et NK_EventCategory_All en priorité
	/// @note Utilise un lambda interne pour éviter la duplication de code d'append
	NkString NkEventCategory::ToString(NkEventCategory::Value value) {
		// Cas spéciaux : valeurs sentinelles traitées en priorité
		if (value == NK_EventCategory_None) {
			return "NONE";
		}
		if (value == NK_EventCategory_All) {
			return "ALL";
		}

		// Buffer de résultat pour construire la chaîne composite
		NkString result;

		// Lambda interne pour factoriser la logique d'ajout conditionnel de flag
		// Évite la duplication de code pour chaque catégorie possible
		auto append = [&](NkEventCategory::Value flag, const char *name) {
			// Ajoute le nom du flag seulement s'il est présent dans le set
			if (NkCategoryHas(value, flag)) {
				// Séparateur '|' si ce n'est pas le premier élément ajouté
				if (!result.Empty()) {
					result += '|';
				}
				// Concaténation du nom symbolique du flag
				result += name;
			}
		};

		// Exploration séquentielle de tous les flags définis
		// Ordre déterministe pour une sortie ToString() reproductible
		append(NK_EventCategory_Application, "APPLICATION");
		append(NK_EventCategory_Input, "INPUT");
		append(NK_EventCategory_Keyboard, "KEYBOARD");
		append(NK_EventCategory_Mouse, "MOUSE");
		append(NK_EventCategory_Window, "WINDOW");
		append(NK_EventCategory_Graphics, "GRAPHICS");
		append(NK_EventCategory_Touch, "TOUCH");
		append(NK_EventCategory_Gamepad, "GAMEPAD");
		append(NK_EventCategory_Custom, "CUSTOM");
		append(NK_EventCategory_Transfer, "TRANSFER");
		append(NK_EventCategory_Generic_HID, "GENERIC_HID");
		append(NK_EventCategory_Drop, "DROP");
		append(NK_EventCategory_System, "SYSTEM");

		// Fallback : retourne "UNKNOWN" si aucun flag connu n'a été détecté
		return result.Empty() ? "UNKNOWN" : result;
	}

	/// @brief Parse une chaîne pour retrouver la valeur de catégorie correspondante
	/// @param str La chaîne à parser (comparaison case-sensitive exacte)
	/// @return Valeur NkEventCategory::Value correspondante, ou NK_EventCategory_None si inconnue
	/// @note Ne gère pas les combinaisons de flags (ex: "INPUT|KEYBOARD")
	/// @note Pour un parsing avancé, utiliser un parser dédié en couche supérieure
	NkEventCategory::Value NkEventCategory::FromString(const NkString &str) {
		// Cas spéciaux : valeurs sentinelles traitées en priorité
		if (str == "NONE") {
			return NK_EventCategory_None;
		}
		if (str == "ALL") {
			return NK_EventCategory_All;
		}

		// Série de comparaisons séquentielles pour chaque flag défini
		// Ordre identique à ToString() pour cohérence bidirectionnelle
		if (str == "APPLICATION") {
			return NK_EventCategory_Application;
		}
		if (str == "INPUT") {
			return NK_EventCategory_Input;
		}
		if (str == "KEYBOARD") {
			return NK_EventCategory_Keyboard;
		}
		if (str == "MOUSE") {
			return NK_EventCategory_Mouse;
		}
		if (str == "WINDOW") {
			return NK_EventCategory_Window;
		}
		if (str == "GRAPHICS") {
			return NK_EventCategory_Graphics;
		}
		if (str == "TOUCH") {
			return NK_EventCategory_Touch;
		}
		if (str == "GAMEPAD") {
			return NK_EventCategory_Gamepad;
		}
		if (str == "CUSTOM") {
			return NK_EventCategory_Custom;
		}
		if (str == "TRANSFER") {
			return NK_EventCategory_Transfer;
		}
		if (str == "GENERIC_HID") {
			return NK_EventCategory_Generic_HID;
		}
		if (str == "DROP") {
			return NK_EventCategory_Drop;
		}
		if (str == "SYSTEM") {
			return NK_EventCategory_System;
		}

		// Fallback : retourne NK_EventCategory_None pour toute chaîne non reconnue
		return NK_EventCategory_None;
	}

	// =====================================================================
	// NkEventType — Implémentation des méthodes de sérialisation
	// =====================================================================

	/// @brief Convertit un type d'événement en chaîne symbolique pour le débogage
	/// @param value La valeur NkEventType::Value à convertir
	/// @return NkString contenant le nom symbolique du type (ex: "NK_KEY_PRESSED")
	/// @note Implémentation par switch exhaustif pour optimisation compilateur
	/// @note Retourne "NK_UNKNOWN" pour toute valeur hors plage définie
	NkString NkEventType::ToString(NkEventType::Value value) {
		// Dispatch par switch pour optimisation par table de saut (O(1))
		switch (value) {
			// -----------------------------------------------------------------
			// Valeurs de base et sentinelles
			// -----------------------------------------------------------------
			case NK_EventType_None:
				return "NK_NONE";

			// -----------------------------------------------------------------
			// Groupe : Application — Cycle de vie et logique métier
			// -----------------------------------------------------------------
			case NK_EventType_App_Launch:
				return "NK_APP_LAUNCH";
			case NK_EventType_App_Tick:
				return "NK_APP_TICK";
			case NK_EventType_App_Update:
				return "NK_APP_UPDATE";
			case NK_EventType_App_Render:
				return "NK_APP_RENDER";
			case NK_EventType_App_Close:
				return "NK_APP_CLOSE";

			// -----------------------------------------------------------------
			// Groupe : Fenêtre — Gestion des fenêtres natives
			// -----------------------------------------------------------------
			case NK_EventType_Window_Create:
				return "NK_WINDOW_CREATE";
			case NK_EventType_Window_Close:
				return "NK_WINDOW_CLOSE";
			case NK_EventType_Window_Destroy:
				return "NK_WINDOW_DESTROY";
			case NK_EventType_Window_Paint:
				return "NK_WINDOW_PAINT";
			case NK_EventType_Window_Resize:
				return "NK_WINDOW_RESIZE";
			case NK_EventType_Window_Resize_Begin:
				return "NK_WINDOW_RESIZE_BEGIN";
			case NK_EventType_Window_Resize_End:
				return "NK_WINDOW_RESIZE_END";
			case NK_EventType_Window_Move:
				return "NK_WINDOW_MOVE";
			case NK_EventType_Window_Move_Begin:
				return "NK_WINDOW_MOVE_BEGIN";
			case NK_EventType_Window_Move_End:
				return "NK_WINDOW_MOVE_END";
			case NK_EventType_Window_Focus_Gained:
				return "NK_WINDOW_FOCUS_GAINED";
			case NK_EventType_Window_Focus_Lost:
				return "NK_WINDOW_FOCUS_LOST";
			case NK_EventType_Window_Minimize:
				return "NK_WINDOW_MINIMIZE";
			case NK_EventType_Window_Maximize:
				return "NK_WINDOW_MAXIMIZE";
			case NK_EventType_Window_Restore:
				return "NK_WINDOW_RESTORE";
			case NK_EventType_Window_Fullscreen:
				return "NK_WINDOW_FULLSCREEN";
			case NK_EventType_Window_Windowed:
				return "NK_WINDOW_WINDOWED";
			case NK_EventType_Window_DPI_Change:
				return "NK_WINDOW_DPI_CHANGE";
			case NK_EventType_Window_Theme_Change:
				return "NK_WINDOW_THEME_CHANGE";
			case NK_EventType_Window_Shown:
				return "NK_WINDOW_SHOWN";
			case NK_EventType_Window_Hidden:
				return "NK_WINDOW_HIDDEN";

			// -----------------------------------------------------------------
			// Groupe : Clavier — Entrées texte et touches
			// -----------------------------------------------------------------
			case NK_EventType_Key_Pressed:
				return "NK_KEY_PRESSED";
			case NK_EventType_Key_Repeated:
				return "NK_KEY_REPEATED";
			case NK_EventType_Key_Released:
				return "NK_KEY_RELEASED";
			case NK_EventType_Text_Input:
				return "NK_TEXT_INPUT";
			case NK_EventType_Char_Entered:
				return "NK_CHAR_ENTERED";

			// -----------------------------------------------------------------
			// Groupe : Souris — Pointage, clics et scroll
			// -----------------------------------------------------------------
			case NK_EventType_Mouse_Move:
				return "NK_MOUSE_MOVE";
			case NK_EventType_Mouse_Raw:
				return "NK_MOUSE_RAW";
			case NK_EventType_Mouse_Button_Pressed:
				return "NK_MOUSE_BUTTON_PRESSED";
			case NK_EventType_Mouse_Button_Released:
				return "NK_MOUSE_BUTTON_RELEASED";
			case NK_EventType_Mouse_Double_Click:
				return "NK_MOUSE_DOUBLE_CLICK";
			case NK_EventType_Mouse_Wheel_Vertical:
				return "NK_MOUSE_WHEEL_VERTICAL";
			case NK_EventType_Mouse_Wheel_Horizontal:
				return "NK_MOUSE_WHEEL_HORIZONTAL";
			case NK_EventType_Mouse_Enter:
				return "NK_MOUSE_ENTER";
			case NK_EventType_Mouse_Leave:
				return "NK_MOUSE_LEAVE";
			case NK_EventType_Mouse_Window:
				return "NK_MOUSE_WINDOW";
			case NK_EventType_Mouse_Window_Enter:
				return "NK_MOUSE_WINDOW_ENTER";
			case NK_EventType_Mouse_Window_Leave:
				return "NK_MOUSE_WINDOW_LEAVE";
			case NK_EventType_Mouse_Capture_Begin:
				return "NK_MOUSE_CAPTURE_BEGIN";
			case NK_EventType_Mouse_Capture_End:
				return "NK_MOUSE_CAPTURE_END";

			// -----------------------------------------------------------------
			// Groupe : Manette — Gamepads et contrôleurs
			// -----------------------------------------------------------------
			case NK_EventType_Gamepad_Connect:
				return "NK_GAMEPAD_CONNECT";
			case NK_EventType_Gamepad_Disconnect:
				return "NK_GAMEPAD_DISCONNECT";
			case NK_EventType_Gamepad_Button_Pressed:
				return "NK_GAMEPAD_BUTTON_PRESSED";
			case NK_EventType_Gamepad_Button_Released:
				return "NK_GAMEPAD_BUTTON_RELEASED";
			case NK_EventType_Gamepad_Axis_Motion:
				return "NK_GAMEPAD_AXIS_MOTION";
			case NK_EventType_Gamepad_Rumble:
				return "NK_GAMEPAD_RUMBLE";
			case NK_EventType_Gamepad_Stick:
				return "NK_GAMEPAD_STICK";
			case NK_EventType_Gamepad_Triggered:
				return "NK_GAMEPAD_TRIGGERED";

			// -----------------------------------------------------------------
			// Groupe : HID générique — Périphériques non catégorisés
			// -----------------------------------------------------------------
			case NK_EventType_Generic_Connect:
				return "NK_GENERIC_CONNECT";
			case NK_EventType_Generic_Disconnect:
				return "NK_GENERIC_DISCONNECT";
			case NK_EventType_Generic_Button_Pressed:
				return "NK_GENERIC_BUTTON_PRESSED";
			case NK_EventType_Generic_Button_Released:
				return "NK_GENERIC_BUTTON_RELEASED";
			case NK_EventType_Generic_Axis_Motion:
				return "NK_GENERIC_AXIS_MOTION";
			case NK_EventType_Generic_Rumble:
				return "NK_GENERIC_RUMBLE";
			case NK_EventType_Generic_Stick:
				return "NK_GENERIC_STICK";
			case NK_EventType_Generic_Triggered:
				return "NK_GENERIC_TRIGGERED";

			// -----------------------------------------------------------------
			// Groupe : Tactile / Gestures — Écrans tactiles et multi-touch
			// -----------------------------------------------------------------
			case NK_EventType_Touch_Begin:
				return "NK_TOUCH_BEGIN";
			case NK_EventType_Touch_Move:
				return "NK_TOUCH_MOVE";
			case NK_EventType_Touch_End:
				return "NK_TOUCH_END";
			case NK_EventType_Touch_Cancel:
				return "NK_TOUCH_CANCEL";
			case NK_EventType_Touch_Pressed:
				return "NK_TOUCH_PRESSED";
			case NK_EventType_Touch_Released:
				return "NK_TOUCH_RELEASED";
			case NK_EventType_Gesture_Pinch:
				return "NK_GESTURE_PINCH";
			case NK_EventType_Gesture_Rotate:
				return "NK_GESTURE_ROTATE";
			case NK_EventType_Gesture_Pan:
				return "NK_GESTURE_PAN";
			case NK_EventType_Gesture_Swipe:
				return "NK_GESTURE_SWIPE";
			case NK_EventType_Gesture_Tap:
				return "NK_GESTURE_TAP";
			case NK_EventType_Gesture_Long_Press:
				return "NK_GESTURE_LONG_PRESS";

			// -----------------------------------------------------------------
			// Groupe : Drag & Drop — Transfert interactif de données
			// -----------------------------------------------------------------
			case NK_EventType_Drop_File:
				return "NK_DROP_FILE";
			case NK_EventType_Drop_Text:
				return "NK_DROP_TEXT";
			case NK_EventType_Drop_Image:
				return "NK_DROP_IMAGE";
			case NK_EventType_Drop_Enter:
				return "NK_DROP_ENTER";
			case NK_EventType_Drop_Over:
				return "NK_DROP_OVER";
			case NK_EventType_Drop_Leave:
				return "NK_DROP_LEAVE";

			// -----------------------------------------------------------------
			// Groupe : Système — Événements OS et environnement
			// -----------------------------------------------------------------
			case NK_EventType_System_Power:
				return "NK_SYSTEM_POWER";
			case NK_EventType_System_Locale:
				return "NK_SYSTEM_LOCALE";
			case NK_EventType_System_Display:
				return "NK_SYSTEM_DISPLAY";
			case NK_EventType_System_Memory:
				return "NK_SYSTEM_MEMORY";

			// -----------------------------------------------------------------
			// Groupe : Transfert et Personnalisé
			// -----------------------------------------------------------------
			case NK_EventType_Transfer:
				return "NK_TRANSFER";
			case NK_EventType_Custom:
				return "NK_CUSTOM";
			case NK_EventType_Text_Composition:
				return "NK_TEXT_COMPOSITION";

			// -----------------------------------------------------------------
			// Fallback : valeur hors plage ou non définie
			// -----------------------------------------------------------------
			default:
				return "NK_UNKNOWN";
		}
	}

	/// @brief Parse une chaîne pour retrouver le type d'événement correspondant
	/// @param str La chaîne à parser (comparaison case-sensitive exacte)
	/// @return Valeur NkEventType::Value correspondante, ou NK_NONE si inconnue
	/// @note Implémentation naïve par série de if : optimisable par hash map si besoin
	/// @note Ne couvre pas tous les types : ajouter les nouveaux types lors de l'extension
	NkEventType::Value NkEventType::FromString(const NkString &str) {
		// Série de comparaisons séquentielles pour chaque type défini
		// Note : Cette implémentation est linéaire O(n) — suffisante pour le débogage
		// Pour un parsing fréquent en production, envisager une table de hachage

		// Groupe : Application
		if (str == "NK_APP_LAUNCH") {
			return NK_EventType_App_Launch;
		}
		if (str == "NK_APP_TICK") {
			return NK_EventType_App_Tick;
		}
		if (str == "NK_APP_UPDATE") {
			return NK_EventType_App_Update;
		}
		if (str == "NK_APP_RENDER") {
			return NK_EventType_App_Render;
		}
		if (str == "NK_APP_CLOSE") {
			return NK_EventType_App_Close;
		}

		// Groupe : Fenêtre
		if (str == "NK_WINDOW_CREATE") {
			return NK_EventType_Window_Create;
		}
		if (str == "NK_WINDOW_CLOSE") {
			return NK_EventType_Window_Close;
		}
		if (str == "NK_WINDOW_DESTROY") {
			return NK_EventType_Window_Destroy;
		}
		if (str == "NK_WINDOW_PAINT") {
			return NK_EventType_Window_Paint;
		}
		if (str == "NK_WINDOW_RESIZE") {
			return NK_EventType_Window_Resize;
		}
		if (str == "NK_WINDOW_RESIZE_BEGIN") {
			return NK_EventType_Window_Resize_Begin;
		}
		if (str == "NK_WINDOW_RESIZE_END") {
			return NK_EventType_Window_Resize_End;
		}
		if (str == "NK_WINDOW_MOVE") {
			return NK_EventType_Window_Move;
		}
		if (str == "NK_WINDOW_MOVE_BEGIN") {
			return NK_EventType_Window_Move_Begin;
		}
		if (str == "NK_WINDOW_MOVE_END") {
			return NK_EventType_Window_Move_End;
		}
		if (str == "NK_WINDOW_FOCUS_GAINED") {
			return NK_EventType_Window_Focus_Gained;
		}
		if (str == "NK_WINDOW_FOCUS_LOST") {
			return NK_EventType_Window_Focus_Lost;
		}
		if (str == "NK_WINDOW_MINIMIZE") {
			return NK_EventType_Window_Minimize;
		}
		if (str == "NK_WINDOW_MAXIMIZE") {
			return NK_EventType_Window_Maximize;
		}
		if (str == "NK_WINDOW_RESTORE") {
			return NK_EventType_Window_Restore;
		}
		if (str == "NK_WINDOW_FULLSCREEN") {
			return NK_EventType_Window_Fullscreen;
		}
		if (str == "NK_WINDOW_WINDOWED") {
			return NK_EventType_Window_Windowed;
		}
		if (str == "NK_WINDOW_DPI_CHANGE") {
			return NK_EventType_Window_DPI_Change;
		}
		if (str == "NK_WINDOW_THEME_CHANGE") {
			return NK_EventType_Window_Theme_Change;
		}
		if (str == "NK_WINDOW_SHOWN") {
			return NK_EventType_Window_Shown;
		}
		if (str == "NK_WINDOW_HIDDEN") {
			return NK_EventType_Window_Hidden;
		}

		// Groupe : Clavier
		if (str == "NK_KEY_PRESSED") {
			return NK_EventType_Key_Pressed;
		}
		if (str == "NK_KEY_REPEATED") {
			return NK_EventType_Key_Repeated;
		}
		if (str == "NK_KEY_RELEASED") {
			return NK_EventType_Key_Released;
		}
		if (str == "NK_TEXT_INPUT") {
			return NK_EventType_Text_Input;
		}
		if (str == "NK_CHAR_ENTERED") {
			return NK_EventType_Char_Entered;
		}

		// Groupe : Souris
		if (str == "NK_MOUSE_MOVE") {
			return NK_EventType_Mouse_Move;
		}
		if (str == "NK_MOUSE_RAW") {
			return NK_EventType_Mouse_Raw;
		}
		if (str == "NK_MOUSE_BUTTON_PRESSED") {
			return NK_EventType_Mouse_Button_Pressed;
		}
		if (str == "NK_MOUSE_BUTTON_RELEASED") {
			return NK_EventType_Mouse_Button_Released;
		}
		if (str == "NK_MOUSE_DOUBLE_CLICK") {
			return NK_EventType_Mouse_Double_Click;
		}
		if (str == "NK_MOUSE_WHEEL_VERTICAL") {
			return NK_EventType_Mouse_Wheel_Vertical;
		}
		if (str == "NK_MOUSE_WHEEL_HORIZONTAL") {
			return NK_EventType_Mouse_Wheel_Horizontal;
		}
		if (str == "NK_MOUSE_ENTER") {
			return NK_EventType_Mouse_Enter;
		}
		if (str == "NK_MOUSE_LEAVE") {
			return NK_EventType_Mouse_Leave;
		}
		if (str == "NK_MOUSE_WINDOW") {
			return NK_EventType_Mouse_Window;
		}
		if (str == "NK_MOUSE_WINDOW_ENTER") {
			return NK_EventType_Mouse_Window_Enter;
		}
		if (str == "NK_MOUSE_WINDOW_LEAVE") {
			return NK_EventType_Mouse_Window_Leave;
		}
		if (str == "NK_MOUSE_CAPTURE_BEGIN") {
			return NK_EventType_Mouse_Capture_Begin;
		}
		if (str == "NK_MOUSE_CAPTURE_END") {
			return NK_EventType_Mouse_Capture_End;
		}

		// Groupe : Transfert et Personnalisé (liste partielle — à étendre si besoin)
		if (str == "NK_TRANSFER") {
			return NK_EventType_Transfer;
		}
		if (str == "NK_CUSTOM") {
			return NK_EventType_Custom;
		}
		if (str == "NK_TEXT_COMPOSITION") {
			return NK_EventType_Text_Composition;
		}

		// Fallback : retourne NK_NONE pour toute chaîne non reconnue
		return NK_EventType_None;
	}

	// =====================================================================
	// NkEvent — Implémentation des méthodes de base
	// =====================================================================

	/// @brief Retourne le timestamp courant en millisecondes depuis l'init système
	/// @return NkTimestampMs représentant le temps écoulé en ms
	/// @note Utilise NkChrono::Now() pour cohérence avec le reste du framework
	/// @note Conversion explicite pour garantir le type uint64 attendu
	NkTimestampMs NkEvent::GetCurrentTimestamp() {
		return static_cast<NkTimestampMs>(NkChrono::Now().milliseconds);
	}

	/// @brief Constructeur paramétré avec identifiant de fenêtre source
	/// @param windowId Identifiant unique de la fenêtre émettrice (0 si global)
	/// @note Initialise le timestamp automatiquement à la construction
	/// @note mHandled est initialisé à false par défaut (événement non consommé)
	NkEvent::NkEvent(uint64 windowId) : mWindowID(windowId), mTimestamp(GetCurrentTimestamp()), mHandled(false) {
	}

	/// @brief Constructeur par défaut pour événement global (sans fenêtre)
	/// @note windowId = 0 par convention pour les événements système globaux
	/// @note Timestamp capturé au moment de la construction pour cohérence temporelle
	NkEvent::NkEvent() : mWindowID(0), mTimestamp(GetCurrentTimestamp()), mHandled(false) {
	}

	/// @brief Constructeur de copie — copie profonde des membres de base
	/// @param other Référence constante vers l'événement source à dupliquer
	/// @note Copie les trois membres : windowId, timestamp, handled
	/// @note Les données spécifiques aux dérivés sont copiées via leur propre copy-ctor
	NkEvent::NkEvent(const NkEvent &other)
		: mWindowID(other.mWindowID), mTimestamp(other.mTimestamp), mHandled(other.mHandled) {
	}

	// -------------------------------------------------------------------------
	// Implémentations virtuelles par défaut — à surcharger dans les dérivés
	// -------------------------------------------------------------------------

	/// @brief Retourne le type de l'événement (implémentation par défaut)
	/// @return NkEventType::NK_NONE pour la classe de base
	/// @note Les classes dérivées DOIVENT surcharger cette méthode via NK_EVENT_TYPE_FLAGS
	NkEventType::Value NkEvent::GetType() const {
		return NkEventType::NK_EventType_None;
	}

	/// @brief Retourne le nom de classe C++ de l'événement (implémentation par défaut)
	/// @return Littéral "NkEvent" pour la classe de base
	/// @note Utile pour le débogage quand le type exact n'est pas disponible
	const char *NkEvent::GetName() const {
		return "NkEvent";
	}

	/// @brief Retourne la représentation string du type (implémentation par défaut)
	/// @return Littéral "NK_NONE" pour la classe de base
	/// @note Délègue à NkEventType::ToString() dans les implémentations dérivées
	const char *NkEvent::GetTypeStr() const {
		return "NK_NONE";
	}

	/// @brief Retourne les flags de catégorie (implémentation par défaut)
	/// @return NK_EventCategory_None pour la classe de base (aucune catégorie)
	/// @note Les classes dérivées DOIVENT surcharger via NK_EVENT_CATEGORY_FLAGS
	uint32 NkEvent::GetCategoryFlags() const {
		return static_cast<uint32>(NkEventCategory::NK_EventCategory_None);
	}

	/// @brief Crée une copie polymorphe de l'événement (implémentation par défaut)
	/// @return Pointeur brut vers un nouveau NkEvent (caller responsable du delete)
	/// @note Pattern Prototype : les dérivés doivent retourner new Derived(*this)
	NkEvent *NkEvent::Clone() const {
		return nkentseu::memory::NkGetDefaultAllocator().New<NkEvent>(*this);
	}

	/// @brief Génère une représentation lisible de l'événement pour logs et débogage
	/// @return NkString formaté contenant type, catégorie, timestamp, windowId et état
	/// @note Format : [NkEvent type=... cat=... ts=... window=... handled=...]
	/// @note Utilise snprintf pour formatage numérique sécurisé sans allocation temporaire
	NkString NkEvent::ToString() const {
		// Buffers temporaires pour formatage des valeurs numériques
		// Taille généreuse pour éviter tout overflow (uint64 max = 20 chiffres + null)
		char tsBuffer[32];
		char windowBuffer[32];

		// Formatage sécurisé du timestamp en millisecondes (uint64 → string)
		nkentseu::NkSnprintf(tsBuffer, sizeof(tsBuffer), "%llu", static_cast<unsigned long long>(mTimestamp));

		// Formatage sécurisé de l'identifiant de fenêtre (uint64 → string)
		nkentseu::NkSnprintf(windowBuffer, sizeof(windowBuffer), "%llu", static_cast<unsigned long long>(mWindowID));

		// Construction progressive de la chaîne de sortie via NkString
		// Évite les allocations multiples grâce à la capacité pré-allouée de NkString
		NkString out("[NkEvent type=");
		out.Append(GetTypeStr() ? GetTypeStr() : "NK_NONE");
		out.Append(" cat=");
		out.Append(NkEventCategory::ToString(GetCategory()));
		out.Append(" ts=");
		out.Append(tsBuffer);
		out.Append(" window=");
		out.Append(windowBuffer);
		out.Append(" handled=");
		out.Append(mHandled ? "true" : "false");
		out.Append("]");

		// Retourne la chaîne complète formatée pour affichage ou logging
		return out;
	}

	/// @brief Wrapper statique vers NkEventType::ToString pour commodité d'usage
	/// @param type Valeur NkEventType::Value à convertir en chaîne
	/// @return NkString contenant le nom symbolique du type
	/// @note Délègue directement à NkEventType::ToString() — aucun traitement supplémentaire
	NkString NkEvent::TypeToString(NkEventType::Value type) {
		return NkEventType::ToString(type);
	}

	/// @brief Wrapper statique vers NkEventCategory::ToString pour commodité d'usage
	/// @param category Valeur NkEventCategory::Value à convertir en chaîne
	/// @return NkString contenant le nom symbolique de la catégorie
	/// @note Délègue directement à NkEventCategory::ToString() — aucun traitement supplémentaire
	NkString NkEvent::CategoryToString(NkEventCategory::Value category) {
		return NkEventCategory::ToString(category);
	}

} // namespace nkentseu

// =============================================================================
// EXEMPLES D'UTILISATION ET NOTES D'IMPLÉMENTATION
// =============================================================================
// Ce fichier contient l'implémentation des utilitaires de sérialisation et
// des méthodes de base de NkEvent. Les exemples ci-dessous illustrent l'usage.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Sérialisation/désérialisation des catégories d'événements
// -----------------------------------------------------------------------------
/*
	#include "NKEvent/NkEvent.h"

	void DebugEventCategory(nkentseu::NkEventCategory::Value category) {
		using namespace nkentseu;

		// Conversion vers chaîne pour affichage
		NkString catStr = NkEventCategory::ToString(category);
		NK_FOUNDATION_LOG_INFO("Event category: {}", catStr);

		// Parsing inverse (attention : ne gère pas les combinaisons "A|B")
		auto parsed = NkEventCategory::FromString("INPUT");
		if (parsed != NK_EventCategory_None) {
			NK_FOUNDATION_LOG_DEBUG("Parsed category flag: {}", parsed);
		}

		// Test de présence de flag dans un set combiné
		auto filter = NK_EventCategory_Input | NK_EventCategory_Keyboard;
		if (NkCategoryHas(category, NK_EventCategory_Keyboard)) {
			NK_FOUNDATION_LOG_TRACE("Keyboard-related event detected");
		}
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Sérialisation des types d'événements pour logging
// -----------------------------------------------------------------------------
/*
	#include "NKEvent/NkEvent.h"

	void LogEventType(const nkentseu::NkEvent& event) {
		using namespace nkentseu;

		// Méthode 1 : Via la méthode d'instance de NkEvent
		NkString typeStr = event.GetTypeStr();  // "NK_KEY_PRESSED"

		// Méthode 2 : Via le wrapper statique
		NkString typeStr2 = NkEvent::TypeToString(event.GetType());

		// Méthode 3 : Via ToString() complet pour débogage détaillé
		NkString fullDebug = event.ToString();
		// Résultat : "[NkEvent type=NK_KEY_PRESSED cat=INPUT|KEYBOARD ts=12345 window=1 handled=false]"

		NK_FOUNDATION_LOG_DEBUG("Event: {} | Full: {}", typeStr, fullDebug);
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Utilisation du timestamp pour profiling événementiel
// -----------------------------------------------------------------------------
/*
	#include "NKEvent/NkEvent.h"
	#include "NKTime/NkChrono.h"

	class EventLatencyTracker {
	public:
		void OnEventReceived(const nkentseu::NkEvent& event) {
			using namespace nkentseu;

			// Calcul de la latence entre génération et réception
			NkTimestampMs now = static_cast<NkTimestampMs>(NkChrono::Now().milliseconds);
			NkTimestampMs latency = now - event.GetTimestamp();

			// Alerting si latence excessive (>100ms)
			if (latency > 100) {
				NK_FOUNDATION_LOG_WARNING(
					"High event latency: {}ms for type={}",
					latency,
					event.GetTypeStr()
				);
			}

			// Statistiques agrégées par type d'événement
			mLatencyStats[event.GetType()] += latency;
			mEventCounts[event.GetType()]++;
		}

		void ReportStats() {
			for (const auto& [type, totalLatency] : mLatencyStats) {
				uint64 count = mEventCounts[type];
				float avg = count > 0 ? static_cast<float>(totalLatency) / count : 0.f;
				NK_FOUNDATION_LOG_INFO(
					"Type {}: {} events, avg latency {:.2f}ms",
					NkEvent::TypeToString(type),
					count,
					avg
				);
			}
		}

	private:
		nkentseu::NkUnorderedMap<nkentseu::NkEventType::Value, uint64> mLatencyStats;
		nkentseu::NkUnorderedMap<nkentseu::NkEventType::Value, uint64> mEventCounts;
	};
*/

// -----------------------------------------------------------------------------
// Exemple 4 : Pattern Clone() pour replay d'événements ou tests
// -----------------------------------------------------------------------------
/*
	#include "NKEvent/NkEvent.h"
	#include <memory>

	class EventRecorder {
	public:
		// Enregistrement d'un événement pour replay ultérieur
		void Record(const nkentseu::NkEvent& event) {
			// Clone polymorphe pour copie profonde du type exact
			std::unique_ptr<nkentseu::NkEvent> copy(event.Clone());

			// Reset de l'état "handled" pour permettre un re-dispatch propre
			copy->Unmark();

			// Stockage pour replay différé
			mRecordedEvents.push_back(std::move(copy));
		}

		// Replay de tous les événements enregistrés
		void Replay(nkentseu::event::EventManager& dispatcher) {
			for (const auto& eventPtr : mRecordedEvents) {
				if (eventPtr && eventPtr->IsValid()) {
					dispatcher.Dispatch(*eventPtr);
				}
			}
		}

		// Clear de l'historique pour libérer la mémoire
		void Clear() {
			mRecordedEvents.clear();
		}

	private:
		std::vector<std::unique_ptr<nkentseu::NkEvent>> mRecordedEvents;
	};

	// Usage :
	// EventRecorder recorder;
	// recorder.Record(keyPressEvent);  // Copie profonde via Clone()
	// recorder.Replay(eventManager);   // Re-dispatch pour tests ou démo
*/

// -----------------------------------------------------------------------------
// Exemple 5 : Extension de NkEvent avec un type personnalisé
// -----------------------------------------------------------------------------
/*
	#include "NKEvent/NkEvent.h"

	// Déclaration d'un événement personnalisé dans un module métier
	class NkPlayerJumpEvent final : public nkentseu::NkEvent {
	public:
		// Macros pour éviter la duplication de code boilerplate
		NK_EVENT_TYPE_FLAGS(NK_CUSTOM)  // Ou définir un nouveau type dans NkEventType
		NK_EVENT_CATEGORY_FLAGS(
			nkentseu::NkEventCategory::NK_EventCategory_Input |
			nkentseu::NkEventCategory::NK_EventCategory_Custom
		)

		// Constructeur avec paramètres métier
		NkPlayerJumpEvent(uint64 windowId, float jumpHeight, uint32 playerId)
			: NkEvent(windowId)
			, mJumpHeight(jumpHeight)
			, mPlayerId(playerId)
		{
		}

		// Surcharge de Clone() pour copie polymorphe correcte
		nkentseu::NkEvent* Clone() const override {
			return new NkPlayerJumpEvent(*this);
		}

		// Surcharge de ToString() pour débogage significatif
		nkentseu::NkString ToString() const override {
			return nkentseu::NkFormat(
				"NkPlayerJumpEvent[playerId={} height={:.2f} window={}]",
				mPlayerId,
				mJumpHeight,
				GetWindowId()
			);
		}

		// Accesseurs métier
		float GetJumpHeight() const noexcept { return mJumpHeight; }
		uint32 GetPlayerId() const noexcept { return mPlayerId; }

	private:
		float mJumpHeight;
		uint32 mPlayerId;
	};

	// Utilisation :
	// NkPlayerJumpEvent jumpEvt(1, 2.5f, 42);
	// if (jumpEvt.Is<NkPlayerJumpEvent>()) { ... }  // RTTI léger
	// auto* ptr = jumpEvt.As<NkPlayerJumpEvent>();  // Casting type-safe
*/

// =============================================================================
// NOTES DE MAINTENANCE ET OPTIMISATIONS
// =============================================================================
/*
	1. PERFORMANCE DE ToString() / FromString() :
	   - NkEventType::ToString() utilise un switch : optimisé en table de saut par le compilateur
	   - NkEventType::FromString() utilise des if séquentiels : O(n) mais acceptable pour le debug
	   - Pour un parsing fréquent en production, envisager une std::unordered_map<string, Value>

	2. GESTION DES COMBINAISONS DE FLAGS :
	   - NkEventCategory::ToString() gère les combinaisons via '|' (ex: "INPUT|KEYBOARD")
	   - NkEventCategory::FromString() ne parse PAS les combinaisons : conception intentionnelle
	   - Pour parser "A|B", implémenter un splitter en couche supérieure si nécessaire

	3. SÉCURITÉ DES BUFFERS TEMPORAIRES :
	   - snprintf utilisé avec sizeof(buffer) pour éviter tout overflow
	   - Buffers de taille 32 : suffisants pour uint64 (max 20 chiffres) + null terminator
	   - Alternative moderne : utiliser NkFormat() si disponible pour plus de type-safety

	4. EXTENSIBILITÉ DES ENUMS :
	   - Lors de l'ajout d'un nouveau NkEventType::Value :
		 a) Ajouter le case dans ToString() (switch exhaustif — le compilateur avertira si oublié)
		 b) Ajouter le if dans FromString() si le parsing inverse est requis
		 c) Mettre à jour la documentation Doxygen de l'enum dans NkEvent.h

	5. COMPATIBILITÉ MULTIPLATEFORME :
	   - snprintf est disponible sur toutes les plateformes cibles (C99+)
	   - Pour MSVC ancien, utiliser _snprintf_s avec gestion de retour spécifique si nécessaire
	   - NkChrono::Now() abstrait les différences d'API temps entre OS

	6. MÉMOIRE ET ALLOCATIONS :
	   - ToString() alloue via NkString : éviter d'appeler dans des boucles critiques
	   - Pour du logging haute fréquence, envisager un buffer pré-alloué ou logging asynchrone
	   - Clone() retourne un pointeur brut : toujours envelopper dans std::unique_ptr en appelant
*/

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================