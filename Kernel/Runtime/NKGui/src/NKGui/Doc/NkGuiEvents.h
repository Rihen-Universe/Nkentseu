/**
 * @file NkGuiEvents.h
 * @brief Les événements : quand un `behavior` se déclenche.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-evenements.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIEVENTS_H__
#define __NKENTSEU_NKGUI_NKGUIEVENTS_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @enum NkGuiEvent
		 * @brief Événement qui déclenche un comportement d'un document .nkgui (`Aucun` : le comportement passe à
		 * chaque image).
		 */
		enum class NkGuiEvent : uint8 {
			NK_GuiEvent_None = 0,	  ///< pas de parenthèse : le comportement passe à chaque image
			NK_GuiEvent_Click,		  ///< déclenché
			NK_GuiEvent_Changed,	  ///< déclenché
			NK_GuiEvent_Hover,		  ///< déclenché
			NK_GuiEvent_Double_Click, ///< reconnu, sans source
			NK_GuiEvent_Context_Menu, ///< reconnu, sans source
			NK_GuiEvent_Focus,		  ///< reconnu, sans source
			NK_GuiEvent_Blur,		  ///< reconnu, sans source
			NK_GuiEvent_Key_Down,	  ///< reconnu, sans source
			NK_GuiEvent_Wheel,		  ///< reconnu, sans source
			NK_GuiEvent_Submit,		  ///< reconnu, sans source
			NK_GuiEvent_Drag_Start,	  ///< reconnu, sans source
			NK_GuiEvent_Drop,		  ///< reconnu, sans source
			// ═══════════════════════════════════════════════════════════════
			//  L'ELARGISSEMENT DU 27/09 : Rodolf : « le système d'événements
			//  doit être complet et toucher même les custom event gamepad bref
			//  tout. »
			// ═══════════════════════════════════════════════════════════════
			//  📌 AUCUN DE CES NOMS N'EST INVENTE : ils ont tous une source
			//     dans NKEvent, mesurée le 27/09 : `NkPointerEvent.h`,
			//     `NkTouchEvent.h`, `NkGamepadEvent.h`, `NkGenericHidEvent.h`,
			//     `NkCustomEvent.h`, `NkDropEvent.h`, `NkTransferEvent.h`,
			//     `NkWindowEvent.h`. Ce qui manque n'est donc pas la source :
			//     c'est que `NkGuiInput` ne la porte pas jusqu'ici. Le travail
			//     restant est un ACHEMINEMENT, pas une invention : et c'est
			//     pourquoi ces noms entrent maintenant plutôt qu'au compte-goutte.
			//
			//  ⚠️ EN AJOUT SEUL, APRES `Drop` ET AVANT `Inconnu`. Rien ne
			//     persiste la valeur numérique (le format écrit des NOMS, et
			//     `NkGuiEventFromName` les relit), mais l'ordre reste une
			//     discipline : une énumération qu'on insère au milieu finit par
			//     décaler un tableau indexé par elle.

			// ── LE POINTEUR, UN SEUL VOCABULAIRE POUR TROIS APPAREILS ──────
			// 🔴 SOURIS, TACTILE ET STYLET NE SE DEDOUBLENT PAS. La tentation
			//    était d'écrire `TouchBegin/TouchMove/TouchEnd` à côté des
			//    événements souris : ça aurait TRIPLE le vocabulaire et forcé
			//    chaque document à écrire deux comportements pour un seul geste
			//    donc à en oublier un sur mobile, où personne ne teste.
			//    `NkPointerEvent.h` existe précisément pour ça. L'appareil se lit
			//    dans la charge (`NkGuiEvtDetail::pointeur`), il ne se lit pas
			//    dans le nom de l'événement.
			NK_GuiEvent_Pointer_Down,	///< reconnu, sans source : appui (souris, doigt, stylet)
			NK_GuiEvent_Pointer_Up,		///< reconnu, sans source
			NK_GuiEvent_Pointer_Move,	///< reconnu, sans source
			NK_GuiEvent_Pointer_Enter,	///< reconnu, sans source : entrée dans la zone
			NK_GuiEvent_Pointer_Leave,	///< reconnu, sans source
			NK_GuiEvent_Pointer_Cancel, ///< reconnu, sans source : le geste est ANNULE (appel,
										///< changement d'application, paume détectée). Sans lui,
										///< un glisser interrompu reste « en cours » pour toujours.

			// ── CLAVIER ET TEXTE ──────────────────────────────────────────
			NK_GuiEvent_Key_Up, ///< reconnu, sans source
			NK_GuiEvent_Char,	///< reconnu, sans source : un CARACTERE, pas une touche : `KeyDown`
								///< dit quelle touche, `Char` dit ce qui s'écrit. Les confondre rend
								///< la saisie fausse dès qu'un clavier n'est pas le nôtre.

			// ── GLISSER-DEPOSER, COMPLETE ─────────────────────────────────
			NK_GuiEvent_Drag_Over, ///< reconnu, sans source : sans lui, aucun retour visuel pendant
								   ///< le survol : l'utilisateur ne sait pas où il peut lâcher.
			NK_GuiEvent_Drag_End,  ///< reconnu, sans source : le glisser finit SANS dépôt

			// ── LA FENETRE ────────────────────────────────────────────────
			// 📌 CETTE FAMILLE A ETE COMPLETEE SUR UNE REMARQUE DE RODOLF (27/09) :
			//    « le nombre ne couvre pas tout comme minimizer maximizer etc. ou ça
			//    fait partie des événements custom. » Reponse mesuree : ce ne sont PAS
			//    des customs. `NkWindowEvent.h` les porte tous en premiere classe --
			//    Create, Close, Destroy, Paint, Show, Hide, DpiChange, ThemeChange,
			//    Resize (+begin/end), Move (+begin/end), FocusGained, FocusLost,
			//    Minimize, Maximize, Restore, Fullscreen, Windowed. Les ranger en
			//    « custom » aurait fait ecrire a chaque application le nom de son
			//    choix pour la meme chose : trois applications, trois orthographes de
			//    « minimise », et aucune reutilisable.
			NK_GuiEvent_Resize,		   ///< reconnu, sans source
			NK_GuiEvent_Moved,		   ///< reconnu, sans source
			NK_GuiEvent_Close_Request, ///< reconnu, sans source : DEMANDE de fermeture, refusable
									   ///< (« enregistrer avant de quitter ? »)
			NK_GuiEvent_DPI_Changed,   ///< reconnu, sans source : l'écran change d'échelle
			// ⚠️ `ResizeBegin`/`ResizeEnd` NE SONT PAS DU CONFORT. Pendant un
			//    redimensionnement tire a la souris, `Resize` arrive a chaque image :
			//    ce qui coute cher (reagencer, re-rastériser, relire un fichier) doit
			//    se faire UNE FOIS, a la fin. Sans ces deux bornes, soit on le fait
			//    soixante fois par seconde, soit on ne le fait pas du tout.
			NK_GuiEvent_Resize_Begin,	  ///< reconnu, sans source
			NK_GuiEvent_Resize_End,		  ///< reconnu, sans source
			NK_GuiEvent_Move_Begin,		  ///< reconnu, sans source
			NK_GuiEvent_Move_End,		  ///< reconnu, sans source
			NK_GuiEvent_Minimized,		  ///< reconnu, sans source
			NK_GuiEvent_Maximized,		  ///< reconnu, sans source
			NK_GuiEvent_Restored,		  ///< reconnu, sans source : sortie de minimise/maximise
			NK_GuiEvent_Fullscreen,		  ///< reconnu, sans source
			NK_GuiEvent_Windowed,		  ///< reconnu, sans source : retour du plein ecran
			NK_GuiEvent_Shown,			  ///< reconnu, sans source
			NK_GuiEvent_Hidden,			  ///< reconnu, sans source
			NK_GuiEvent_Window_Created,	  ///< reconnu, sans source
			NK_GuiEvent_Window_Destroyed, ///< reconnu, sans source
			/// ⚠️ DISTINCT DE `Focus`/`Blur`, ET LE NOM LE DIT EXPRES. Ceux-la sont le
			///    focus d'un WIDGET (quel champ reçoit les touches) ; ceux-ci celui de
			///    la FENETRE (l'application est-elle au premier plan). Les confondre
			///    ferait perdre le focus d'un champ chaque fois qu'on change
			///    d'application -- et le curseur reviendrait ailleurs.
			NK_GuiEvent_Window_Focus_Gained, ///< reconnu, sans source
			NK_GuiEvent_Window_Focus_Lost,	 ///< reconnu, sans source
			/// Le theme du SYSTEME a change (clair <-> sombre). C'est ce qui permet a un
			/// document de suivre le reglage de l'utilisateur sans qu'il le redemande.
			NK_GuiEvent_Theme_Changed, ///< reconnu, sans source

			// ── LA MANETTE ────────────────────────────────────────────────
			// Sa source est la plus complète du dépôt : boutons, axes, mappage
			// persistant, HID génériques. Elle attend l'acheminement, pas l'écriture.
			NK_GuiEvent_Gamepad_Button_Down,  ///< reconnu, sans source
			NK_GuiEvent_Gamepad_Button_Up,	  ///< reconnu, sans source
			NK_GuiEvent_Gamepad_Axis,		  ///< reconnu, sans source : sticks et gâchettes
			NK_GuiEvent_Gamepad_Connected,	  ///< reconnu, sans source
			NK_GuiEvent_Gamepad_Disconnected, ///< reconnu, sans source : une manette qui se
											  ///< débranche en pleine partie doit pouvoir METTRE EN
											  ///< PAUSE, pas laisser le personnage courir.
			NK_GuiEvent_HID_Input,			  ///< reconnu, sans source : périphérique générique

			// ── PRESSE-PAPIERS ────────────────────────────────────────────
			NK_GuiEvent_Copy,  ///< reconnu, sans source
			NK_GuiEvent_Cut,   ///< reconnu, sans source
			NK_GuiEvent_Paste, ///< reconnu, sans source

			// ── ET CE QUE LE FORMAT NE PEUT PAS CONNAITRE ─────────────────
			// 🔴 `Custom` PORTE UN NOM, PAS UN TYPE. Le format route le FAIT que
			//    l'événement a eu lieu et son nom (`NkGuiEvtDetail::customNom`) ;
			//    ce qu'il TRANSPORTE appartient à qui l'a défini. Prétendre typer
			//    une charge inconnue aurait donné un tableau de valeurs
			//    positionnelles : « un indice n'est pas un nom », la faute que
			//    cette structure existe pour éviter.
			NK_GuiEvent_Custom, ///< Évènement propre à l'application.

			NK_GuiEvent_Unknown ///< le mot n'est pas du vocabulaire : REFUSÉ et compté
		};

		/**
		 * @fn NkGuiEventHasSources
		 * @brief Vrai si l'événement a une source aujourd'hui. Les autres sont reconnus,
		 * comptés, et ne se déclenchent pas : ce n'est pas la même chose qu'un
		 * mot inconnu, et les deux compteurs sont séparés pour cette raison.
		 *
		 * 🔴 CETTE FONCTION EST LE GARDE-FOU « DECLARER N'EST PAS LIVRER » DE CE
		 *    COUPLE DE FICHIERS, et elle ne doit JAMAIS être en avance sur le code.
		 *    Le 27/09 le vocabulaire est passé de 12 à 35 noms (pointeur, clavier,
		 *    fenêtre, manette, presse-papiers, custom) : trois seulement ont une
		 *    source. La tentation, en élargissant, était de faire rendre `true` à
		 *    tout le nouveau lot « puisque NKEvent les produit ». Ç'aurait été un
		 *    mensonge d'un cran : NKEvent les produit, mais `NkGuiInput` ne les
		 *    porte pas encore jusqu'ici, donc aucun document ne les verrait se
		 *    déclencher : et le relevé aurait annoncé le contraire.
		 *
		 * 📌 À TENIR : chaque acheminement livré ajoute SON nom ici, et seulement
		 *    quand un témoin le montre déclenché. Un nom ajouté d'avance rend ce
		 *    compteur muet, et c'est le seul qui dit ce qui marche vraiment.
		 * @param e L'événement.
		 * @return Vrai pour Click, Changed et Hover, les seuls que NKGui produit aujourd'hui.
		 */
		inline bool NkGuiEventHasSources(NkGuiEvent e) noexcept {
			return e == NkGuiEvent::NK_GuiEvent_Click || e == NkGuiEvent::NK_GuiEvent_Changed ||
				   e == NkGuiEvent::NK_GuiEvent_Hover;
		}

		namespace detail {
			/// @brief Compare un mot à une chaîne.
			/// @param a Le mot lu.
			/// @param b La chaîne attendue.
			/// @return Vrai si les deux sont égaux.
			inline bool NkGEWordEqual(NkStringView a, const char *b) noexcept {
				const uint32 n = (uint32)a.Size();
				uint32 i = 0;
				for (; i < n && b[i]; ++i) {
					char x = a.Data()[i], y = b[i];
					if (x >= 'A' && x <= 'Z')
						x = (char)(x - 'A' + 'a');
					if (y >= 'A' && y <= 'Z')
						y = (char)(y - 'A' + 'a');
					if (x != y)
						return false;
				}
				return i == n && b[i] == '\0';
			}
		} // namespace detail

		/**
		 * @fn NkGuiEventFromName
		 * @brief Lit un nom d'événement écrit dans un document.
		 * @param n Le nom ; vide : NkGuiEvent::NK_GuiEvent_None.
		 * @return L'événement reconnu.
		 */
		inline NkGuiEvent NkGuiEventFromName(NkStringView n) noexcept {
			using detail::NkGEWordEqual;
			if (n.Size() == 0u)
				return NkGuiEvent::NK_GuiEvent_None;
			if (NkGEWordEqual(n, "Click"))
				return NkGuiEvent::NK_GuiEvent_Click;
			if (NkGEWordEqual(n, "Changed"))
				return NkGuiEvent::NK_GuiEvent_Changed;
			if (NkGEWordEqual(n, "Hover"))
				return NkGuiEvent::NK_GuiEvent_Hover;
			if (NkGEWordEqual(n, "DoubleClick"))
				return NkGuiEvent::NK_GuiEvent_Double_Click;
			if (NkGEWordEqual(n, "ContextMenu"))
				return NkGuiEvent::NK_GuiEvent_Context_Menu;
			if (NkGEWordEqual(n, "Focus"))
				return NkGuiEvent::NK_GuiEvent_Focus;
			if (NkGEWordEqual(n, "Blur"))
				return NkGuiEvent::NK_GuiEvent_Blur;
			if (NkGEWordEqual(n, "KeyDown"))
				return NkGuiEvent::NK_GuiEvent_Key_Down;
			if (NkGEWordEqual(n, "Wheel"))
				return NkGuiEvent::NK_GuiEvent_Wheel;
			if (NkGEWordEqual(n, "Submit"))
				return NkGuiEvent::NK_GuiEvent_Submit;
			if (NkGEWordEqual(n, "DragStart"))
				return NkGuiEvent::NK_GuiEvent_Drag_Start;
			if (NkGEWordEqual(n, "Drop"))
				return NkGuiEvent::NK_GuiEvent_Drop;
			// ── L'ELARGISSEMENT DU 27/09 ───────────────────────────────────
			if (NkGEWordEqual(n, "PointerDown"))
				return NkGuiEvent::NK_GuiEvent_Pointer_Down;
			if (NkGEWordEqual(n, "PointerUp"))
				return NkGuiEvent::NK_GuiEvent_Pointer_Up;
			if (NkGEWordEqual(n, "PointerMove"))
				return NkGuiEvent::NK_GuiEvent_Pointer_Move;
			if (NkGEWordEqual(n, "PointerEnter"))
				return NkGuiEvent::NK_GuiEvent_Pointer_Enter;
			if (NkGEWordEqual(n, "PointerLeave"))
				return NkGuiEvent::NK_GuiEvent_Pointer_Leave;
			if (NkGEWordEqual(n, "PointerCancel"))
				return NkGuiEvent::NK_GuiEvent_Pointer_Cancel;
			if (NkGEWordEqual(n, "KeyUp"))
				return NkGuiEvent::NK_GuiEvent_Key_Up;
			if (NkGEWordEqual(n, "Char"))
				return NkGuiEvent::NK_GuiEvent_Char;
			if (NkGEWordEqual(n, "DragOver"))
				return NkGuiEvent::NK_GuiEvent_Drag_Over;
			if (NkGEWordEqual(n, "DragEnd"))
				return NkGuiEvent::NK_GuiEvent_Drag_End;
			if (NkGEWordEqual(n, "Resize"))
				return NkGuiEvent::NK_GuiEvent_Resize;
			if (NkGEWordEqual(n, "Moved"))
				return NkGuiEvent::NK_GuiEvent_Moved;
			if (NkGEWordEqual(n, "CloseRequest"))
				return NkGuiEvent::NK_GuiEvent_Close_Request;
			if (NkGEWordEqual(n, "DpiChanged"))
				return NkGuiEvent::NK_GuiEvent_DPI_Changed;
			if (NkGEWordEqual(n, "ResizeBegin"))
				return NkGuiEvent::NK_GuiEvent_Resize_Begin;
			if (NkGEWordEqual(n, "ResizeEnd"))
				return NkGuiEvent::NK_GuiEvent_Resize_End;
			if (NkGEWordEqual(n, "MoveBegin"))
				return NkGuiEvent::NK_GuiEvent_Move_Begin;
			if (NkGEWordEqual(n, "MoveEnd"))
				return NkGuiEvent::NK_GuiEvent_Move_End;
			if (NkGEWordEqual(n, "Minimized"))
				return NkGuiEvent::NK_GuiEvent_Minimized;
			if (NkGEWordEqual(n, "Maximized"))
				return NkGuiEvent::NK_GuiEvent_Maximized;
			if (NkGEWordEqual(n, "Restored"))
				return NkGuiEvent::NK_GuiEvent_Restored;
			if (NkGEWordEqual(n, "Fullscreen"))
				return NkGuiEvent::NK_GuiEvent_Fullscreen;
			if (NkGEWordEqual(n, "Windowed"))
				return NkGuiEvent::NK_GuiEvent_Windowed;
			if (NkGEWordEqual(n, "Shown"))
				return NkGuiEvent::NK_GuiEvent_Shown;
			if (NkGEWordEqual(n, "Hidden"))
				return NkGuiEvent::NK_GuiEvent_Hidden;
			if (NkGEWordEqual(n, "WindowCreated"))
				return NkGuiEvent::NK_GuiEvent_Window_Created;
			if (NkGEWordEqual(n, "WindowDestroyed"))
				return NkGuiEvent::NK_GuiEvent_Window_Destroyed;
			if (NkGEWordEqual(n, "WindowFocusGained"))
				return NkGuiEvent::NK_GuiEvent_Window_Focus_Gained;
			if (NkGEWordEqual(n, "WindowFocusLost"))
				return NkGuiEvent::NK_GuiEvent_Window_Focus_Lost;
			if (NkGEWordEqual(n, "ThemeChanged"))
				return NkGuiEvent::NK_GuiEvent_Theme_Changed;
			if (NkGEWordEqual(n, "GamepadButtonDown"))
				return NkGuiEvent::NK_GuiEvent_Gamepad_Button_Down;
			if (NkGEWordEqual(n, "GamepadButtonUp"))
				return NkGuiEvent::NK_GuiEvent_Gamepad_Button_Up;
			if (NkGEWordEqual(n, "GamepadAxis"))
				return NkGuiEvent::NK_GuiEvent_Gamepad_Axis;
			if (NkGEWordEqual(n, "GamepadConnected"))
				return NkGuiEvent::NK_GuiEvent_Gamepad_Connected;
			if (NkGEWordEqual(n, "GamepadDisconnected"))
				return NkGuiEvent::NK_GuiEvent_Gamepad_Disconnected;
			if (NkGEWordEqual(n, "HidInput"))
				return NkGuiEvent::NK_GuiEvent_HID_Input;
			if (NkGEWordEqual(n, "Copy"))
				return NkGuiEvent::NK_GuiEvent_Copy;
			if (NkGEWordEqual(n, "Cut"))
				return NkGuiEvent::NK_GuiEvent_Cut;
			if (NkGEWordEqual(n, "Paste"))
				return NkGuiEvent::NK_GuiEvent_Paste;
			if (NkGEWordEqual(n, "Custom"))
				return NkGuiEvent::NK_GuiEvent_Custom;
			return NkGuiEvent::NK_GuiEvent_Unknown;
		}

		/**
		 * @fn NkGuiEventName
		 * @brief Le nom d'un événement, pour les traces et les relevés.
		 * @param e L'événement.
		 * @return Son nom, une chaîne statique (« (chaque image) » pour `Aucun`).
		 */
		inline const char *NkGuiEventName(NkGuiEvent e) noexcept {
			switch (e) {
				case NkGuiEvent::NK_GuiEvent_None:
					return "(chaque image)";
				case NkGuiEvent::NK_GuiEvent_Click:
					return "Click";
				case NkGuiEvent::NK_GuiEvent_Changed:
					return "Changed";
				case NkGuiEvent::NK_GuiEvent_Hover:
					return "Hover";
				case NkGuiEvent::NK_GuiEvent_Double_Click:
					return "DoubleClick";
				case NkGuiEvent::NK_GuiEvent_Context_Menu:
					return "ContextMenu";
				case NkGuiEvent::NK_GuiEvent_Focus:
					return "Focus";
				case NkGuiEvent::NK_GuiEvent_Blur:
					return "Blur";
				case NkGuiEvent::NK_GuiEvent_Key_Down:
					return "KeyDown";
				case NkGuiEvent::NK_GuiEvent_Wheel:
					return "Wheel";
				case NkGuiEvent::NK_GuiEvent_Submit:
					return "Submit";
				case NkGuiEvent::NK_GuiEvent_Drag_Start:
					return "DragStart";
				case NkGuiEvent::NK_GuiEvent_Drop:
					return "Drop";
				// ⚠️ CHAQUE NOM AJOUTE A L'ENUMERATION DOIT VENIR ICI AUSSI, et le
				//    `default` est précisément ce qui rend l'oubli silencieux : un
				//    événement neuf s'afficherait « (inconnu) » dans tous les relevés
				//    alors qu'il est parfaitement reconnu. C'est arrivé le 27/09 sur
				//    les 23 noms de l'élargissement : corrigé dans le même souffle.
				case NkGuiEvent::NK_GuiEvent_Pointer_Down:
					return "PointerDown";
				case NkGuiEvent::NK_GuiEvent_Pointer_Up:
					return "PointerUp";
				case NkGuiEvent::NK_GuiEvent_Pointer_Move:
					return "PointerMove";
				case NkGuiEvent::NK_GuiEvent_Pointer_Enter:
					return "PointerEnter";
				case NkGuiEvent::NK_GuiEvent_Pointer_Leave:
					return "PointerLeave";
				case NkGuiEvent::NK_GuiEvent_Pointer_Cancel:
					return "PointerCancel";
				case NkGuiEvent::NK_GuiEvent_Key_Up:
					return "KeyUp";
				case NkGuiEvent::NK_GuiEvent_Char:
					return "Char";
				case NkGuiEvent::NK_GuiEvent_Drag_Over:
					return "DragOver";
				case NkGuiEvent::NK_GuiEvent_Drag_End:
					return "DragEnd";
				case NkGuiEvent::NK_GuiEvent_Resize:
					return "Resize";
				case NkGuiEvent::NK_GuiEvent_Moved:
					return "Moved";
				case NkGuiEvent::NK_GuiEvent_Close_Request:
					return "CloseRequest";
				case NkGuiEvent::NK_GuiEvent_DPI_Changed:
					return "DpiChanged";
				case NkGuiEvent::NK_GuiEvent_Resize_Begin:
					return "ResizeBegin";
				case NkGuiEvent::NK_GuiEvent_Resize_End:
					return "ResizeEnd";
				case NkGuiEvent::NK_GuiEvent_Move_Begin:
					return "MoveBegin";
				case NkGuiEvent::NK_GuiEvent_Move_End:
					return "MoveEnd";
				case NkGuiEvent::NK_GuiEvent_Minimized:
					return "Minimized";
				case NkGuiEvent::NK_GuiEvent_Maximized:
					return "Maximized";
				case NkGuiEvent::NK_GuiEvent_Restored:
					return "Restored";
				case NkGuiEvent::NK_GuiEvent_Fullscreen:
					return "Fullscreen";
				case NkGuiEvent::NK_GuiEvent_Windowed:
					return "Windowed";
				case NkGuiEvent::NK_GuiEvent_Shown:
					return "Shown";
				case NkGuiEvent::NK_GuiEvent_Hidden:
					return "Hidden";
				case NkGuiEvent::NK_GuiEvent_Window_Created:
					return "WindowCreated";
				case NkGuiEvent::NK_GuiEvent_Window_Destroyed:
					return "WindowDestroyed";
				case NkGuiEvent::NK_GuiEvent_Window_Focus_Gained:
					return "WindowFocusGained";
				case NkGuiEvent::NK_GuiEvent_Window_Focus_Lost:
					return "WindowFocusLost";
				case NkGuiEvent::NK_GuiEvent_Theme_Changed:
					return "ThemeChanged";
				case NkGuiEvent::NK_GuiEvent_Gamepad_Button_Down:
					return "GamepadButtonDown";
				case NkGuiEvent::NK_GuiEvent_Gamepad_Button_Up:
					return "GamepadButtonUp";
				case NkGuiEvent::NK_GuiEvent_Gamepad_Axis:
					return "GamepadAxis";
				case NkGuiEvent::NK_GuiEvent_Gamepad_Connected:
					return "GamepadConnected";
				case NkGuiEvent::NK_GuiEvent_Gamepad_Disconnected:
					return "GamepadDisconnected";
				case NkGuiEvent::NK_GuiEvent_HID_Input:
					return "HidInput";
				case NkGuiEvent::NK_GuiEvent_Copy:
					return "Copy";
				case NkGuiEvent::NK_GuiEvent_Cut:
					return "Cut";
				case NkGuiEvent::NK_GuiEvent_Paste:
					return "Paste";
				case NkGuiEvent::NK_GuiEvent_Custom:
					return "Custom";
				default:
					return "(inconnu)";
			}
		}

		// =====================================================================
		//  CE QUI S'EST PRODUIT PENDANT UNE IMAGE
		// =====================================================================
		/**
		 * @class NkGuiEventLog
		 * @brief ⚠️ IL SE VIDE À CHAQUE IMAGE, ET C'EST LE POINT. Un événement est un
		 *    FAIT DATÉ : le garder d'une image sur l'autre rejouerait le
		 *    comportement indéfiniment : c'est-à-dire exactement le défaut que
		 *    cette classe existe pour supprimer.
		 */
		class NkGuiEventLog {
			public:
				/**
				 * @struct Done
				 * @brief Un fait de l'image : quel événement, et sur quel widget.
				 */
				struct Done {
						NkGuiEvent what = NkGuiEvent::NK_GuiEvent_None; ///< Évènement traité.
						NkString who; ///< l'identifiant du widget
				};

				/**
				 * @fn Clear
				 * @brief Oublie les faits de l'image (à chaque image).
				 */
				void Clear() noexcept {
					mDone.Clear();
				}

				/**
				 * @fn Note
				 * @brief Note qu'un événement s'est produit sur un widget à cette image.
				 * @param what L'événement ; `Aucun` est ignoré.
				 * @param who L'identifiant du widget ; vide : ignoré.
				 */
				void Note(NkGuiEvent what, NkStringView who) noexcept {
					if (what == NkGuiEvent::NK_GuiEvent_None || who.Size() == 0u)
						return;
					Done f;
					f.what = what;
					f.who = NkString(who);
					mDone.PushBack(f);
				}

				/**
				 * @fn HasTriggered
				 * @brief Indique si un événement s'est produit sur un widget à cette image.
				 * @param what L'événement.
				 * @param who L'identifiant du widget.
				 * @return Vrai si le fait a été noté.
				 */
				bool HasTriggered(NkGuiEvent what, NkStringView who) const noexcept {
					for (uint32 i = 0; i < (uint32)mDone.Size(); ++i)
						if (mDone[i].what == what && mDone[i].who.Compare(NkString(who).CStr()) == 0)
							return true;
					return false;
				}

				/**
				 * @fn Count
				 * @brief Nombre de faits notés à cette image.
				 * @return Le nombre de faits.
				 */
				uint32 Count() const noexcept {
					return (uint32)mDone.Size();
				}

			private:
				NkVector<Done> mDone;
		};

		// =====================================================================
		//  LA MÉMOIRE DES VALEURS : `Changed` n'a pas d'autre source
		// =====================================================================
		/**
		 * @class NkGuiValueMemory
		 * @brief NKGui ne dit pas « cette valeur vient de changer » : elle dit ce
		 * qu'elle vaut. `Changed` se DÉDUIT donc d'une comparaison avec l'image
		 * précédente, et il faut bien la garder quelque part.
		 *
		 * ⚠️ LA PREMIÈRE IMAGE NE DÉCLENCHE RIEN. Une valeur vue pour la première
		 *    fois n'a pas « changé » : elle est apparue. Traiter l'apparition
		 *    comme un changement ferait partir tous les comportements au premier
		 *    tour, ce qui est exactement le comportement d'avant : en pire,
		 *    parce qu'on croirait avoir un événement.
		 */
		class NkGuiValueMemory {
			public:
				/**
				 * @struct Value
				 * @brief La dernière valeur vue d'un widget, par sa clé : booléen, nombre et texte.
				 */
				struct Value {
						NkString key; ///< Nom de la valeur.
						bool b = false; ///< Valeur booléenne.
						float32 f = 0.f; ///< Valeur réelle.
						char text[256] = {0}; ///< Valeur textuelle.
						bool view = false; ///< Vrai si la valeur n'est qu'une vue d'une donnée de l'application.
				};

				/**
				 * @fn Compare
				 * @brief Compare et met à jour. Rend vrai si la valeur a CHANGÉ (donc
				 * jamais au premier passage).
				 * @param key La clé du widget.
				 * @param b Sa valeur booléenne à cette image.
				 * @param f Sa valeur numérique à cette image.
				 * @param text Sa valeur texte à cette image ; nul accepté.
				 * @return Vrai si la valeur a changé depuis l'image précédente ; jamais à la première rencontre.
				 */
				bool Compare(NkStringView key, bool b, float32 f, const char *text) noexcept {
					Value *v = Find(key);
					if (!v) {
						Value n;
						n.key = NkString(key);
						n.b = b;
						n.f = f;
						Copy(n.text, text);
						n.view = true;
						mV.PushBack(n);
						return false; // apparition, pas changement
					}
					const bool change = (v->b != b) || (v->f != f) || !SameText(v->text, text);
					v->b = b;
					v->f = f;
					Copy(v->text, text);
					return change;
				}

				/**
				 * @fn Forget
				 * @brief Oublie toutes les valeurs retenues.
				 */
				void Forget() noexcept {
					mV.Clear();
				}

			private:
				Value *Find(NkStringView key) noexcept {
					for (uint32 i = 0; i < (uint32)mV.Size(); ++i)
						if (mV[i].key.Compare(NkString(key).CStr()) == 0)
							return &mV[i];
					return nullptr;
				}

				static void Copy(char *dst, const char *src) noexcept {
					uint32 i = 0;
					if (src)
						for (; i < 255u && src[i]; ++i)
							dst[i] = src[i];
					dst[i] = '\0';
				}

				static bool SameText(const char *a, const char *b) noexcept {
					if (!b)
						return a[0] == '\0';
					uint32 i = 0;
					for (; a[i] && b[i]; ++i)
						if (a[i] != b[i])
							return false;
					return a[i] == b[i];
				}

				NkVector<Value> mV;
		};

		/**
		 * @struct NkGuiEventsReport
		 * @brief Ce que la couche d'événements a fait pendant une image.
		 */
		struct NkGuiEventsReport {
				uint32 done = 0;				///< événements survenus
				uint32 triggeredBehaviors = 0;	///< `behavior` exécutés
				uint32 ignoredBehaviors = 0;	///< leur événement ne s'est pas produit
				uint32 eventsWithoutSource = 0; ///< reconnus, pas encore déclenchables
				uint32 unknownEvents = 0;		///< le mot n'est pas du vocabulaire
		};

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUIEVENTS_H__
