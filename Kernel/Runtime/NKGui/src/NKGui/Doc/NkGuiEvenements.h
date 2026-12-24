// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once

/**
 * @file NkGuiEvenements.h
 * @brief Les événements : quand un `behavior` se déclenche.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-evenements.md
 * @ingroup NKGui
 */

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @brief Événement qui déclenche un comportement d'un document .nkgui (`Aucun` : le comportement passe à
		 * chaque image).
		 */
		enum class NkGuiEvent : uint8 {
			Aucun = 0,	 ///< pas de parenthèse : le comportement passe à chaque image
			Click,		 ///< déclenché
			Changed,	 ///< déclenché
			Hover,		 ///< déclenché
			DoubleClick, ///< reconnu, sans source
			ContextMenu, ///< reconnu, sans source
			Focus,		 ///< reconnu, sans source
			Blur,		 ///< reconnu, sans source
			KeyDown,	 ///< reconnu, sans source
			Wheel,		 ///< reconnu, sans source
			Submit,		 ///< reconnu, sans source
			DragStart,	 ///< reconnu, sans source
			Drop,		 ///< reconnu, sans source
			// ═══════════════════════════════════════════════════════════════
			//  L'ELARGISSEMENT DU 27/09 — Rodolf : « le système d'événements
			//  doit être complet et toucher même les custom event gamepad bref
			//  tout. »
			// ═══════════════════════════════════════════════════════════════
			//  📌 AUCUN DE CES NOMS N'EST INVENTE : ils ont tous une source
			//     dans NKEvent, mesurée le 27/09 — `NkPointerEvent.h`,
			//     `NkTouchEvent.h`, `NkGamepadEvent.h`, `NkGenericHidEvent.h`,
			//     `NkCustomEvent.h`, `NkDropEvent.h`, `NkTransferEvent.h`,
			//     `NkWindowEvent.h`. Ce qui manque n'est donc pas la source :
			//     c'est que `NkGuiInput` ne la porte pas jusqu'ici. Le travail
			//     restant est un ACHEMINEMENT, pas une invention — et c'est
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
			//    — donc à en oublier un sur mobile, où personne ne teste.
			//    `NkPointerEvent.h` existe précisément pour ça. L'appareil se lit
			//    dans la charge (`NkGuiEvtDetail::pointeur`), il ne se lit pas
			//    dans le nom de l'événement.
			PointerDown,   ///< reconnu, sans source — appui (souris, doigt, stylet)
			PointerUp,	   ///< reconnu, sans source
			PointerMove,   ///< reconnu, sans source
			PointerEnter,  ///< reconnu, sans source — entrée dans la zone
			PointerLeave,  ///< reconnu, sans source
			PointerCancel, ///< reconnu, sans source — le geste est ANNULE (appel,
						   ///< changement d'application, paume détectée). Sans lui,
						   ///< un glisser interrompu reste « en cours » pour toujours.

			// ── CLAVIER ET TEXTE ──────────────────────────────────────────
			KeyUp, ///< reconnu, sans source
			Char,  ///< reconnu, sans source — un CARACTERE, pas une touche : `KeyDown`
				   ///< dit quelle touche, `Char` dit ce qui s'écrit. Les confondre rend
				   ///< la saisie fausse dès qu'un clavier n'est pas le nôtre.

			// ── GLISSER-DEPOSER, COMPLETE ─────────────────────────────────
			DragOver, ///< reconnu, sans source — sans lui, aucun retour visuel pendant
					  ///< le survol : l'utilisateur ne sait pas où il peut lâcher.
			DragEnd,  ///< reconnu, sans source — le glisser finit SANS dépôt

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
			Resize,		  ///< reconnu, sans source
			Moved,		  ///< reconnu, sans source
			CloseRequest, ///< reconnu, sans source — DEMANDE de fermeture, refusable
						  ///< (« enregistrer avant de quitter ? »)
			DpiChanged,	  ///< reconnu, sans source — l'écran change d'échelle
			// ⚠️ `ResizeBegin`/`ResizeEnd` NE SONT PAS DU CONFORT. Pendant un
			//    redimensionnement tire a la souris, `Resize` arrive a chaque image :
			//    ce qui coute cher (reagencer, re-rastériser, relire un fichier) doit
			//    se faire UNE FOIS, a la fin. Sans ces deux bornes, soit on le fait
			//    soixante fois par seconde, soit on ne le fait pas du tout.
			ResizeBegin,	   ///< reconnu, sans source
			ResizeEnd,		   ///< reconnu, sans source
			MoveBegin,		   ///< reconnu, sans source
			MoveEnd,		   ///< reconnu, sans source
			Minimized,		   ///< reconnu, sans source
			Maximized,		   ///< reconnu, sans source
			Restored,		   ///< reconnu, sans source — sortie de minimise/maximise
			Fullscreen,		   ///< reconnu, sans source
			Windowed,		   ///< reconnu, sans source — retour du plein ecran
			Shown,			   ///< reconnu, sans source
			Hidden,			   ///< reconnu, sans source
			WindowCreated,	   ///< reconnu, sans source
			WindowDestroyed,   ///< reconnu, sans source
			/// ⚠️ DISTINCT DE `Focus`/`Blur`, ET LE NOM LE DIT EXPRES. Ceux-la sont le
			///    focus d'un WIDGET (quel champ reçoit les touches) ; ceux-ci celui de
			///    la FENETRE (l'application est-elle au premier plan). Les confondre
			///    ferait perdre le focus d'un champ chaque fois qu'on change
			///    d'application -- et le curseur reviendrait ailleurs.
			WindowFocusGained, ///< reconnu, sans source
			WindowFocusLost,   ///< reconnu, sans source
			/// Le theme du SYSTEME a change (clair <-> sombre). C'est ce qui permet a un
			/// document de suivre le reglage de l'utilisateur sans qu'il le redemande.
			ThemeChanged, ///< reconnu, sans source

			// ── LA MANETTE ────────────────────────────────────────────────
			// Sa source est la plus complète du dépôt : boutons, axes, mappage
			// persistant, HID génériques. Elle attend l'acheminement, pas l'écriture.
			GamepadButtonDown,	 ///< reconnu, sans source
			GamepadButtonUp,	 ///< reconnu, sans source
			GamepadAxis,		 ///< reconnu, sans source — sticks et gâchettes
			GamepadConnected,	 ///< reconnu, sans source
			GamepadDisconnected, ///< reconnu, sans source — une manette qui se
								 ///< débranche en pleine partie doit pouvoir METTRE EN
								 ///< PAUSE, pas laisser le personnage courir.
			HidInput,			 ///< reconnu, sans source — périphérique générique

			// ── PRESSE-PAPIERS ────────────────────────────────────────────
			Copy,  ///< reconnu, sans source
			Cut,   ///< reconnu, sans source
			Paste, ///< reconnu, sans source

			// ── ET CE QUE LE FORMAT NE PEUT PAS CONNAITRE ─────────────────
			// 🔴 `Custom` PORTE UN NOM, PAS UN TYPE. Le format route le FAIT que
			//    l'événement a eu lieu et son nom (`NkGuiEvtDetail::customNom`) ;
			//    ce qu'il TRANSPORTE appartient à qui l'a défini. Prétendre typer
			//    une charge inconnue aurait donné un tableau de valeurs
			//    positionnelles — « un indice n'est pas un nom », la faute que
			//    cette structure existe pour éviter.
			Custom,

			Inconnu ///< le mot n'est pas du vocabulaire : REFUSÉ et compté
		};

		/**
		 * @brief Vrai si l'événement a une source aujourd'hui. Les autres sont reconnus,
		 * comptés, et ne se déclenchent pas — ce n'est pas la même chose qu'un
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
		 *    déclencher — et le relevé aurait annoncé le contraire.
		 *
		 * 📌 À TENIR : chaque acheminement livré ajoute SON nom ici, et seulement
		 *    quand un témoin le montre déclenché. Un nom ajouté d'avance rend ce
		 *    compteur muet, et c'est le seul qui dit ce qui marche vraiment.
		 * @param e L'événement.
		 * @return Vrai pour Click, Changed et Hover, les seuls que NKGui produit aujourd'hui.
		 */
		inline bool NkGuiEventHasSources(NkGuiEvent e) noexcept {
			return e == NkGuiEvent::Click || e == NkGuiEvent::Changed
				   || e == NkGuiEvent::Hover;
		}

		namespace detail {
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
		 * @brief Lit un nom d'événement écrit dans un document.
		 * @param n Le nom ; vide : NkGuiEvent::Aucun.
		 * @return L'événement reconnu.
		 */
		inline NkGuiEvent NkGuiEventFromName(NkStringView n) noexcept {
			using detail::NkGEWordEqual;
			if (n.Size() == 0u)
				return NkGuiEvent::Aucun;
			if (NkGEWordEqual(n, "Click")) return NkGuiEvent::Click;
			if (NkGEWordEqual(n, "Changed")) return NkGuiEvent::Changed;
			if (NkGEWordEqual(n, "Hover")) return NkGuiEvent::Hover;
			if (NkGEWordEqual(n, "DoubleClick")) return NkGuiEvent::DoubleClick;
			if (NkGEWordEqual(n, "ContextMenu")) return NkGuiEvent::ContextMenu;
			if (NkGEWordEqual(n, "Focus")) return NkGuiEvent::Focus;
			if (NkGEWordEqual(n, "Blur")) return NkGuiEvent::Blur;
			if (NkGEWordEqual(n, "KeyDown")) return NkGuiEvent::KeyDown;
			if (NkGEWordEqual(n, "Wheel")) return NkGuiEvent::Wheel;
			if (NkGEWordEqual(n, "Submit")) return NkGuiEvent::Submit;
			if (NkGEWordEqual(n, "DragStart")) return NkGuiEvent::DragStart;
			if (NkGEWordEqual(n, "Drop")) return NkGuiEvent::Drop;
			// ── L'ELARGISSEMENT DU 27/09 ───────────────────────────────────
			if (NkGEWordEqual(n, "PointerDown")) return NkGuiEvent::PointerDown;
			if (NkGEWordEqual(n, "PointerUp")) return NkGuiEvent::PointerUp;
			if (NkGEWordEqual(n, "PointerMove")) return NkGuiEvent::PointerMove;
			if (NkGEWordEqual(n, "PointerEnter")) return NkGuiEvent::PointerEnter;
			if (NkGEWordEqual(n, "PointerLeave")) return NkGuiEvent::PointerLeave;
			if (NkGEWordEqual(n, "PointerCancel")) return NkGuiEvent::PointerCancel;
			if (NkGEWordEqual(n, "KeyUp")) return NkGuiEvent::KeyUp;
			if (NkGEWordEqual(n, "Char")) return NkGuiEvent::Char;
			if (NkGEWordEqual(n, "DragOver")) return NkGuiEvent::DragOver;
			if (NkGEWordEqual(n, "DragEnd")) return NkGuiEvent::DragEnd;
			if (NkGEWordEqual(n, "Resize")) return NkGuiEvent::Resize;
			if (NkGEWordEqual(n, "Moved")) return NkGuiEvent::Moved;
			if (NkGEWordEqual(n, "CloseRequest")) return NkGuiEvent::CloseRequest;
			if (NkGEWordEqual(n, "DpiChanged")) return NkGuiEvent::DpiChanged;
			if (NkGEWordEqual(n, "ResizeBegin")) return NkGuiEvent::ResizeBegin;
			if (NkGEWordEqual(n, "ResizeEnd")) return NkGuiEvent::ResizeEnd;
			if (NkGEWordEqual(n, "MoveBegin")) return NkGuiEvent::MoveBegin;
			if (NkGEWordEqual(n, "MoveEnd")) return NkGuiEvent::MoveEnd;
			if (NkGEWordEqual(n, "Minimized")) return NkGuiEvent::Minimized;
			if (NkGEWordEqual(n, "Maximized")) return NkGuiEvent::Maximized;
			if (NkGEWordEqual(n, "Restored")) return NkGuiEvent::Restored;
			if (NkGEWordEqual(n, "Fullscreen")) return NkGuiEvent::Fullscreen;
			if (NkGEWordEqual(n, "Windowed")) return NkGuiEvent::Windowed;
			if (NkGEWordEqual(n, "Shown")) return NkGuiEvent::Shown;
			if (NkGEWordEqual(n, "Hidden")) return NkGuiEvent::Hidden;
			if (NkGEWordEqual(n, "WindowCreated")) return NkGuiEvent::WindowCreated;
			if (NkGEWordEqual(n, "WindowDestroyed")) return NkGuiEvent::WindowDestroyed;
			if (NkGEWordEqual(n, "WindowFocusGained")) return NkGuiEvent::WindowFocusGained;
			if (NkGEWordEqual(n, "WindowFocusLost")) return NkGuiEvent::WindowFocusLost;
			if (NkGEWordEqual(n, "ThemeChanged")) return NkGuiEvent::ThemeChanged;
			if (NkGEWordEqual(n, "GamepadButtonDown")) return NkGuiEvent::GamepadButtonDown;
			if (NkGEWordEqual(n, "GamepadButtonUp")) return NkGuiEvent::GamepadButtonUp;
			if (NkGEWordEqual(n, "GamepadAxis")) return NkGuiEvent::GamepadAxis;
			if (NkGEWordEqual(n, "GamepadConnected")) return NkGuiEvent::GamepadConnected;
			if (NkGEWordEqual(n, "GamepadDisconnected"))
				return NkGuiEvent::GamepadDisconnected;
			if (NkGEWordEqual(n, "HidInput")) return NkGuiEvent::HidInput;
			if (NkGEWordEqual(n, "Copy")) return NkGuiEvent::Copy;
			if (NkGEWordEqual(n, "Cut")) return NkGuiEvent::Cut;
			if (NkGEWordEqual(n, "Paste")) return NkGuiEvent::Paste;
			if (NkGEWordEqual(n, "Custom")) return NkGuiEvent::Custom;
			return NkGuiEvent::Inconnu;
		}

		/**
		 * @brief Le nom d'un événement, pour les traces et les relevés.
		 * @param e L'événement.
		 * @return Son nom, une chaîne statique (« (chaque image) » pour `Aucun`).
		 */
		inline const char *NkGuiEventName(NkGuiEvent e) noexcept {
			switch (e) {
				case NkGuiEvent::Aucun: return "(chaque image)";
				case NkGuiEvent::Click: return "Click";
				case NkGuiEvent::Changed: return "Changed";
				case NkGuiEvent::Hover: return "Hover";
				case NkGuiEvent::DoubleClick: return "DoubleClick";
				case NkGuiEvent::ContextMenu: return "ContextMenu";
				case NkGuiEvent::Focus: return "Focus";
				case NkGuiEvent::Blur: return "Blur";
				case NkGuiEvent::KeyDown: return "KeyDown";
				case NkGuiEvent::Wheel: return "Wheel";
				case NkGuiEvent::Submit: return "Submit";
				case NkGuiEvent::DragStart: return "DragStart";
				case NkGuiEvent::Drop: return "Drop";
				// ⚠️ CHAQUE NOM AJOUTE A L'ENUMERATION DOIT VENIR ICI AUSSI, et le
				//    `default` est précisément ce qui rend l'oubli silencieux : un
				//    événement neuf s'afficherait « (inconnu) » dans tous les relevés
				//    alors qu'il est parfaitement reconnu. C'est arrivé le 27/09 sur
				//    les 23 noms de l'élargissement — corrigé dans le même souffle.
				case NkGuiEvent::PointerDown: return "PointerDown";
				case NkGuiEvent::PointerUp: return "PointerUp";
				case NkGuiEvent::PointerMove: return "PointerMove";
				case NkGuiEvent::PointerEnter: return "PointerEnter";
				case NkGuiEvent::PointerLeave: return "PointerLeave";
				case NkGuiEvent::PointerCancel: return "PointerCancel";
				case NkGuiEvent::KeyUp: return "KeyUp";
				case NkGuiEvent::Char: return "Char";
				case NkGuiEvent::DragOver: return "DragOver";
				case NkGuiEvent::DragEnd: return "DragEnd";
				case NkGuiEvent::Resize: return "Resize";
				case NkGuiEvent::Moved: return "Moved";
				case NkGuiEvent::CloseRequest: return "CloseRequest";
				case NkGuiEvent::DpiChanged: return "DpiChanged";
				case NkGuiEvent::ResizeBegin: return "ResizeBegin";
				case NkGuiEvent::ResizeEnd: return "ResizeEnd";
				case NkGuiEvent::MoveBegin: return "MoveBegin";
				case NkGuiEvent::MoveEnd: return "MoveEnd";
				case NkGuiEvent::Minimized: return "Minimized";
				case NkGuiEvent::Maximized: return "Maximized";
				case NkGuiEvent::Restored: return "Restored";
				case NkGuiEvent::Fullscreen: return "Fullscreen";
				case NkGuiEvent::Windowed: return "Windowed";
				case NkGuiEvent::Shown: return "Shown";
				case NkGuiEvent::Hidden: return "Hidden";
				case NkGuiEvent::WindowCreated: return "WindowCreated";
				case NkGuiEvent::WindowDestroyed: return "WindowDestroyed";
				case NkGuiEvent::WindowFocusGained: return "WindowFocusGained";
				case NkGuiEvent::WindowFocusLost: return "WindowFocusLost";
				case NkGuiEvent::ThemeChanged: return "ThemeChanged";
				case NkGuiEvent::GamepadButtonDown: return "GamepadButtonDown";
				case NkGuiEvent::GamepadButtonUp: return "GamepadButtonUp";
				case NkGuiEvent::GamepadAxis: return "GamepadAxis";
				case NkGuiEvent::GamepadConnected: return "GamepadConnected";
				case NkGuiEvent::GamepadDisconnected: return "GamepadDisconnected";
				case NkGuiEvent::HidInput: return "HidInput";
				case NkGuiEvent::Copy: return "Copy";
				case NkGuiEvent::Cut: return "Cut";
				case NkGuiEvent::Paste: return "Paste";
				case NkGuiEvent::Custom: return "Custom";
				default: return "(inconnu)";
			}
		}

		// =====================================================================
		//  CE QUI S'EST PRODUIT PENDANT UNE IMAGE
		// =====================================================================
		/**
		 * @brief ⚠️ IL SE VIDE À CHAQUE IMAGE, ET C'EST LE POINT. Un événement est un
		 *    FAIT DATÉ : le garder d'une image sur l'autre rejouerait le
		 *    comportement indéfiniment — c'est-à-dire exactement le défaut que
		 *    cette classe existe pour supprimer.
		 */
		class NkGuiEventLog {
			public:
				/**
				 * @brief Un fait de l'image : quel événement, et sur quel widget.
				 */
				struct Done {
						NkGuiEvent what = NkGuiEvent::Aucun;
						NkString who; ///< l'identifiant du widget
				};

				/**
				 * @brief Oublie les faits de l'image (à chaque image).
				 */
				void Clear() noexcept {
					mDone.Clear();
				}

				/**
				 * @brief Note qu'un événement s'est produit sur un widget à cette image.
				 * @param what L'événement ; `Aucun` est ignoré.
				 * @param who L'identifiant du widget ; vide : ignoré.
				 */
				void Note(NkGuiEvent what, NkStringView who) noexcept {
					if (what == NkGuiEvent::Aucun || who.Size() == 0u)
						return;
					Done f;
					f.what = what;
					f.who = NkString(who);
					mDone.PushBack(f);
				}

				/**
				 * @brief Indique si un événement s'est produit sur un widget à cette image.
				 * @param what L'événement.
				 * @param who L'identifiant du widget.
				 * @return Vrai si le fait a été noté.
				 */
				bool HasTriggered(NkGuiEvent what, NkStringView who) const noexcept {
					for (uint32 i = 0; i < (uint32)mDone.Size(); ++i)
						if (mDone[i].what == what
							&& mDone[i].who.Compare(NkString(who).CStr()) == 0)
							return true;
					return false;
				}

				/**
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
		//  LA MÉMOIRE DES VALEURS — `Changed` n'a pas d'autre source
		// =====================================================================
		/**
		 * @brief NKGui ne dit pas « cette valeur vient de changer » : elle dit ce
		 * qu'elle vaut. `Changed` se DÉDUIT donc d'une comparaison avec l'image
		 * précédente, et il faut bien la garder quelque part.
		 *
		 * ⚠️ LA PREMIÈRE IMAGE NE DÉCLENCHE RIEN. Une valeur vue pour la première
		 *    fois n'a pas « changé » : elle est apparue. Traiter l'apparition
		 *    comme un changement ferait partir tous les comportements au premier
		 *    tour, ce qui est exactement le comportement d'avant — en pire,
		 *    parce qu'on croirait avoir un événement.
		 */
		class NkGuiValueMemory {
			public:
				/**
				 * @brief La dernière valeur vue d'un widget, par sa clé : booléen, nombre et texte.
				 */
				struct Value {
						NkString key;
						bool b = false;
						float32 f = 0.f;
						char text[256] = {0};
						bool view = false;
				};

				/**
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
		 * @brief Ce que la couche d'événements a fait pendant une image.
		 */
		struct NkGuiEventsReport {
				uint32 done = 0;				///< événements survenus
				uint32 triggeredBehaviors = 0; ///< `behavior` exécutés
				uint32 ignoredBehaviors = 0;	///< leur événement ne s'est pas produit
				uint32 eventsWithoutSource = 0;	///< reconnus, pas encore déclenchables
				uint32 unknownEvents = 0;		///< le mot n'est pas du vocabulaire
		};

	} // namespace nkgui
} // namespace nkentseu
