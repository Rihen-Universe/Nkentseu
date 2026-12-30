/**
 * @file NkEventState.h
 * @brief État global consolidé du système d'événements et des entrées au sein du
 * @details moteur NkEntseu. Ce fichier centralise deux catégories de fonctionnalités :
 *
 *            1. ÉTATS SÉMANTIQUES (classes légères) :
 *               Petites structures décrivant l'état qualitatif d'un composant particulier :
 *                 - NkWindowState    : Cycle de vie d'une fenêtre
 *                 - NkRegionState    : Survol curseur / contact dans une zone
 *                 - NkConnectionState : Connexion d'un périphérique
 *                 - NkResizeState    : Nature d'un redimensionnement
 *                 - NkAxisState      : État qualitatif d'un axe analogique
 *                 - NkAxisDirection  : Direction sémantique d'un contrôle multi-axe
 *                 - NkStatusState    : Disponibilité générique d'une ressource
 *                 - NkDraggedState   : Phase d'une opération de drag & drop
 *                 - NkFocusState     : État du focus clavier d'une fenêtre
 *
 *            2. SNAPSHOTS D'ENTRÉE (structs de polling) :
 *               Structures de snapshot mis à jour en temps réel par EventSystem :
 *                 - NkKeyboardInputState : Touches pressées, modificateurs, dernière touche
 *                 - NkMouseInputState    : Position, boutons, capture, survol
 *                 - NkTouchInputState    : Contacts tactiles actifs, centroïde
 *                 - NkGamepadInputState  : État d'une manette individuelle (boutons/axes)
 *                 - NkGamepadSetState    : Ensemble des slots de manettes (0..N-1)
 *                 - NkEventState         : Agrégat global de tous les snapshots ci-dessus
 *
 *               Ces snapshots sont mis à jour par EventSystem en réponse aux événements
 *               et peuvent être lus à tout moment par le code applicatif sans créer de
 *               couplage avec la boucle d'événements (pattern "polling sans callback").
 *
 *          Dépendances :
 *            - NkKeyboardEvent.h : NkKey, NkScancode, NkModifierState
 *            - NkMouseEvent.h    : NkMouseButton, NkButtonState, NkMouseButtons
 *            - NkTouchEvent.h    : NkTouchPoint, NK_MAX_TOUCH_POINTS
 *            - NkGamepadEvent.h  : NkGamepadButton, NkGamepadAxis, NkGamepadInfo
 *            - NKMemory/NkUtils.h : memory::NkMemSet pour les réinitialisations
 *
 *          Thread-safety :
 *            - Non thread-safe par défaut. Synchronisation externe requise si accès
 *              concurrent depuis plusieurs threads.
 *            - Lecture seule recommandée depuis le code applicatif.
 *            - Écriture réservée à EventSystem ou aux backends d'entrée.
 *
 *          Version : 1.0.0
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#ifndef NKENTSEU_EVENT_NKEVENTSTATE_H
#define NKENTSEU_EVENT_NKEVENTSTATE_H

#pragma once

#include "NkKeyboardEvent.h"
#include "NkMouseEvent.h"
#include "NkTouchEvent.h"
#include "NkGamepadEvent.h"
#include "NKMemory/NkUtils.h"

namespace nkentseu {
	// =========================================================================
	// Section : États sémantiques qualitatifs (classes légères)
	// =========================================================================

	/**
	 * @brief Décrit l'état courant du cycle de vie d'une fenêtre graphique.
	 *        Utilisé dans les événements de fenêtre et pour le polling d'état.
	 *
	 * Valeurs :
	 *   - NK_WINDOW_FULLSCREEN  : Fenêtre en mode plein écran exclusif
	 *   - NK_WINDOW_HIDDEN      : Fenêtre masquée mais non détruite
	 * Utilisation :
	 *   - Déclenchement d'actions conditionnelles selon l'état de la fenêtre.
	 *   - Adaptation du rendu (pause en minimized, ajustement en fullscreen...).
	 */
	struct NkWindowState {
			using Code = uint32; ///< Entier qui porte une valeur de cet état

			/// @brief Valeurs possibles de cet état.
			enum Value : Code {
				NK_WindowState_Undefined = 0, ///< État non initialisé ou inconnu
				NK_WindowState_Created, ///< Fenêtre créée et visible à l'écran
				NK_WindowState_Minimized, ///< Fenêtre réduite dans la barre des tâches
				NK_WindowState_Maximized, ///< Fenêtre agrandie pour occuper l'écran
				NK_WindowState_Fullscreen, ///< Fenêtre en plein écran exclusif
				NK_WindowState_Hidden, ///< Fenêtre masquée mais non détruite
				NK_WindowState_Closed ///< Fenêtre fermée, handle système détruit
			};

			/// @brief Nom lisible d'une valeur, pour les journaux.
			/// @param v Valeur à nommer.
			/// @return Chaîne statique, jamais nulle (un texte de repli pour une valeur inconnue) ; ne pas la libérer.
			static const char *ToString(Code v) noexcept {
				switch (v) {
					case NK_WindowState_Created:
						return "Created";
					case NK_WindowState_Minimized:
						return "Minimized";
					case NK_WindowState_Maximized:
						return "Maximized";
					case NK_WindowState_Fullscreen:
						return "Fullscreen";
					case NK_WindowState_Hidden:
						return "Hidden";
					case NK_WindowState_Closed:
						return "Closed";
					default:
						return "Undefined";
				}
			}
	};

	/**
	 * @brief Indique la relation spatiale entre un curseur/contact et une zone
	 *        définie (bouton UI, zone de drop, hotspot interactif...).
	 *
	 * Utilisation :
	 *   - Déclenchement d'effets hover/tooltip à l'entrée.
	 *   - Gestion des états visuels des boutons (normal/hover/pressed).
	 *   - Détection de drop targets pour le drag & drop.
	 */
	struct NkRegionState {
			using Code = uint32; ///< Entier qui porte une valeur de cet état

			/// @brief Valeurs possibles de cet état.
			enum Value : Code {
				NK_RegionState_Undefined = 0, ///< Relation non initialisée ou inconnue
				NK_RegionState_Entered, ///< Le curseur vient juste d'entrer dans la zone
				NK_RegionState_Inside, ///< Le curseur est actuellement à l'intérieur
				NK_RegionState_Exited ///< Le curseur vient juste de quitter la zone
			};

			/// @brief Nom lisible d'une valeur, pour les journaux.
			/// @param v Valeur à nommer.
			/// @return Chaîne statique, jamais nulle (un texte de repli pour une valeur inconnue) ; ne pas la libérer.
			static const char *ToString(Code v) noexcept {
				switch (v) {
					case NK_RegionState_Entered:
						return "Entered";
					case NK_RegionState_Inside:
						return "Inside";
					case NK_RegionState_Exited:
						return "Exited";
					default:
						return "Undefined";
				}
			}
	};

	/**
	 * @brief Décrit l'état de connexion d'un périphérique d'entrée (manette,
	 *        HID générique, périphérique audio...) au système.
	 *
	 * Utilisation :
	 *   - Mise à jour de l'interface selon la disponibilité des périphériques.
	 *   - Gestion dynamique des slots joueurs pour les manettes.
	 *   - Déclenchement de notifications de connexion/déconnexion.
	 */
	struct NkConnectionState {
			using Code = uint32; ///< Entier qui porte une valeur de cet état

			/// @brief Valeurs possibles de cet état.
			enum Value : Code {
				NK_ConnectionState_Undefined = 0, ///< État non initialisé ou inconnu
				NK_ConnectionState_Established, ///< Périphérique connecté et opérationnel
				NK_ConnectionState_Terminated ///< Périphérique déconnecté ou retiré
			};

			/// @brief Nom lisible d'une valeur, pour les journaux.
			/// @param v Valeur à nommer.
			/// @return Chaîne statique, jamais nulle (un texte de repli pour une valeur inconnue) ; ne pas la libérer.
			static const char *ToString(Code v) noexcept {
				switch (v) {
					case NK_ConnectionState_Established:
						return "Established";
					case NK_ConnectionState_Terminated:
						return "Terminated";
					default:
						return "Undefined";
				}
			}
	};

	/**
	 * @brief Décrit la nature d'un changement de dimensions d'une fenêtre ou
	 *        d'un framebuffer de rendu.
	 *
	 * Utilisation :
	 *   - Optimisation du re-rendu selon la direction du redimensionnement.
	 *   - Adaptation des effets de transition UI (zoom in/out).
	 *   - Déclenchement de recalculs de layout conditionnels.
	 */
	struct NkResizeState {
			using Code = uint32; ///< Entier qui porte une valeur de cet état

			/// @brief Valeurs possibles de cet état.
			enum Value : Code {
				NK_ResizeState_Undefined = 0, ///< Changement non initialisé ou inconnu
				NK_ResizeState_Expanded, ///< Nouvelle dimension > ancienne (agrandissement)
				NK_ResizeState_Reduced, ///< Nouvelle dimension < ancienne (réduction)
				NK_ResizeState_No_Change ///< Dimensions identiques (déplacement seulement)
			};

			/// @brief Nom lisible d'une valeur, pour les journaux.
			/// @param v Valeur à nommer.
			/// @return Chaîne statique, jamais nulle (un texte de repli pour une valeur inconnue) ; ne pas la libérer.
			static const char *ToString(Code v) noexcept {
				switch (v) {
					case NK_ResizeState_Expanded:
						return "Expanded";
					case NK_ResizeState_Reduced:
						return "Reduced";
					case NK_ResizeState_No_Change:
						return "NoChange";
					default:
						return "Undefined";
				}
			}
	};

	/**
	 * @brief Classification qualitative de la valeur d'un axe analogique.
	 *        Permet de déclencher des actions logiques sans seuils codés en dur.
	 *
	 * Utilisation :
	 *   - Détection de direction d'entrée sans gestion manuelle des seuils.
	 *   - Simplification des conditions de gameplay (ex: "si stick à droite...").
	 *   - Abstraction de la précision analogique pour des inputs binaires.
	 */
	struct NkAxisState {
			using Code = uint32; ///< Entier qui porte une valeur de cet état

			/// @brief Valeurs possibles de cet état.
			enum Value : Code {
				NK_AxisState_Undefined = 0, ///< État non initialisé ou valeur invalide
				NK_AxisState_Neutral, ///< Valeur dans la zone morte (|value| < deadzone)
				NK_AxisState_Positive, ///< Valeur dépasse le seuil positif (+deadzone)
				NK_AxisState_Negative ///< Valeur dépasse le seuil négatif (-deadzone)
			};

			/// @brief Nom lisible d'une valeur, pour les journaux.
			/// @param v Valeur à nommer.
			/// @return Chaîne statique, jamais nulle (un texte de repli pour une valeur inconnue) ; ne pas la libérer.
			static const char *ToString(Code v) noexcept {
				switch (v) {
					case NK_AxisState_Neutral:
						return "Neutral";
					case NK_AxisState_Positive:
						return "Positive";
					case NK_AxisState_Negative:
						return "Negative";
					default:
						return "Undefined";
				}
			}

			/// @brief Classe une valeur normalisée [-1,1] avec deadzone configurable
			static Value Classify(float value, float deadzone = 0.1f) noexcept {
				if (value > deadzone) {
					return NK_AxisState_Positive;
				}
				if (value < -deadzone) {
					return NK_AxisState_Negative;
				}
				return NK_AxisState_Neutral;
			}
	};

	/**
	 * @brief Décrit les dimensions spatiales d'un contrôle analogique multi-axe.
	 *        Utile pour l'abstraction des schémas de contrôle complexes.
	 *
	 * Utilisation :
	 *   - Configuration dynamique des schémas de contrôle par type de périphérique.
	 *   - Adaptation des prompts UI selon la dimensionalité des contrôles.
	 *   - Validation des mappings axe → action dans les options de contrôle.
	 */
	struct NkAxisDirection {
			using Code = uint32; ///< Entier qui porte une valeur de cet état

			/// @brief Valeurs possibles de cet état.
			enum Value : Code {
				NK_AxisDirection_Undefined = 0, ///< Direction non spécifiée
				NK_AxisDirection_Horizontal, ///< 1D horizontal (axe X seul)
				NK_AxisDirection_Vertical, ///< 1D vertical (axe Y seul)
				NK_AxisDirection_Depth, ///< 1D profondeur (axe Z seul)
				NK_AxisDirection_Horizontal_Vertical, ///< 2D XY (stick analogique standard)
				NK_AxisDirection_Horizontal_Depth, ///< 2D XZ (contrôle de vol/simulation)
				NK_AxisDirection_Vertical_Depth, ///< 2D YZ (contrôle spécialisé)
				NK_AxisDirection_All ///< 3D XYZ (contrôle spatial complet)
			};

			/// @brief Nom lisible d'une valeur, pour les journaux.
			/// @param v Valeur à nommer.
			/// @return Chaîne statique, jamais nulle (un texte de repli pour une valeur inconnue) ; ne pas la libérer.
			static const char *ToString(Code v) noexcept {
				switch (v) {
					case NK_AxisDirection_Horizontal:
						return "Horizontal";
					case NK_AxisDirection_Vertical:
						return "Vertical";
					case NK_AxisDirection_Depth:
						return "Depth";
					case NK_AxisDirection_Horizontal_Vertical:
						return "HorizVert";
					case NK_AxisDirection_Horizontal_Depth:
						return "HorizDepth";
					case NK_AxisDirection_Vertical_Depth:
						return "VertDepth";
					case NK_AxisDirection_All:
						return "All";
					default:
						return "Undefined";
				}
			}
	};

	/**
	 * @brief État générique de disponibilité d'un périphérique, service ou
	 *        ressource système au sein du moteur.
	 *
	 * Utilisation :
	 *   - Gestion robuste des ressources avec fallback en cas d'indisponibilité.
	 *   - Affichage d'état dans les menus de configuration système.
	 *   - Déclenchement de tentatives de reconnexion automatique.
	 */
	struct NkStatusState {
			using Code = uint32; ///< Entier qui porte une valeur de cet état

			/// @brief Valeurs possibles de cet état.
			enum Value : Code {
				NK_StatusState_Undefined = 0, ///< État non initialisé ou inconnu
				NK_StatusState_Connected, ///< Opérationnel et fonctionnel
				NK_StatusState_Disconnected, ///< Déconnecté mais récupérable (reconnectable)
				NK_StatusState_Unavailable ///< Non disponible (erreur matérielle, driver absent...)
			};

			/// @brief Nom lisible d'une valeur, pour les journaux.
			/// @param v Valeur à nommer.
			/// @return Chaîne statique, jamais nulle (un texte de repli pour une valeur inconnue) ; ne pas la libérer.
			static const char *ToString(Code v) noexcept {
				switch (v) {
					case NK_StatusState_Connected:
						return "Connected";
					case NK_StatusState_Disconnected:
						return "Disconnected";
					case NK_StatusState_Unavailable:
						return "Unavailable";
					default:
						return "Undefined";
				}
			}
	};

	/**
	 * @brief Phase d'une opération de glisser-déposer (drag & drop) dans l'interface.
	 *        Permet de gérer le cycle de vie complet d'un drag operation.
	 *
	 * Utilisation :
	 *   - Gestion des états visuels pendant le drag (opacité, curseur...).
	 *   - Validation des drop targets selon l'état de l'opération.
	 *   - Nettoyage des ressources temporaires en cas d'annulation.
	 */
	struct NkDraggedState {
			using Code = uint32; ///< Entier qui porte une valeur de cet état

			/// @brief Valeurs possibles de cet état.
			enum Value : Code {
				NK_DraggedState_Undefined = 0, ///< État non initialisé ou opération invalide
				NK_DraggedState_Active, ///< L'objet est en cours de glissement (drag en cours)
				NK_DraggedState_Dropped, ///< L'objet a été déposé sur une cible valide
				NK_DraggedState_Cancelled ///< L'opération a été annulée (Échap, clic droit...)
			};

			/// @brief Nom lisible d'une valeur, pour les journaux.
			/// @param v Valeur à nommer.
			/// @return Chaîne statique, jamais nulle (un texte de repli pour une valeur inconnue) ; ne pas la libérer.
			static const char *ToString(Code v) noexcept {
				switch (v) {
					case NK_DraggedState_Active:
						return "Active";
					case NK_DraggedState_Dropped:
						return "Dropped";
					case NK_DraggedState_Cancelled:
						return "Cancelled";
					default:
						return "Undefined";
				}
			}
	};

	/**
	 * @brief Indique si une fenêtre possède actuellement le focus clavier système.
	 *        Critique pour la gestion des inputs et de la pause automatique.
	 *
	 * Utilisation :
	 *   - Pause automatique du jeu lors de la perte de focus.
	 *   - Désactivation des raccourcis clavier quand la fenêtre n'est pas active.
	 *   - Adaptation du rendu (réduction de la fréquence d'update en background).
	 */
	struct NkFocusState {
			using Code = uint32; ///< Entier qui porte une valeur de cet état

			/// @brief Valeurs possibles de cet état.
			/// - NK_FocusState_Undefined : état non initialisé ou inconnu ;
			/// - NK_FocusState_Gained : la fenêtre vient d'obtenir le focus clavier ;
			/// - NK_FocusState_Lost : la fenêtre vient de perdre le focus clavier.
			enum Value : Code { NK_FocusState_Undefined = 0, NK_FocusState_Gained, NK_FocusState_Lost };

			/// @brief Nom lisible d'une valeur, pour les journaux.
			/// @param v Valeur à nommer.
			/// @return Chaîne statique, jamais nulle (un texte de repli pour une valeur inconnue) ; ne pas la libérer.
			static const char *ToString(Code v) noexcept {
				switch (v) {
					case NK_FocusState_Gained:
						return "Gained";
					case NK_FocusState_Lost:
						return "Lost";
					default:
						return "Undefined";
				}
			}
	};

	// =========================================================================
	// Section : Snapshots d'entrée pour le polling en temps réel
	// =========================================================================

	/**
	 * @brief Snapshot de l'état courant du clavier, mis à jour par EventSystem
	 *        en réponse aux événements NkKeyPressEvent / NkKeyReleaseEvent.
	 *
	 * Organisation mémoire :
	 * Taille approximative : ~64 octets + overhead des modificateurs
	 * Utilisation :
	 *   - Polling d'état clavier sans dépendance aux callbacks d'événements.
	 *   - Détection de combinaisons de touches (modificateurs + touche).
	 *   - Implémentation de raccourcis clavier et de bindings configurables.
	 * Notes :
	 *   - Les tableaux sont indexés par la valeur uint32 de NkKey/NkScancode.
	 *   - La méthode IsKeyPressed() inclut les vérifications de bounds.
	 */
	struct NkKeyboardInputState {
			static constexpr uint32 KEY_COUNT = 256; ///< Taille des tableaux d'état, indexés par la valeur de NkKey

			bool pressed[KEY_COUNT] = {}; ///< Bitset des touches actuellement enfoncées (indexé par NkKey)
			bool repeated[KEY_COUNT] = {}; ///< Bitset des touches en auto-repeat OS (subset de pressed)
			NkModifierState modifiers; ///< État des modificateurs (Ctrl, Alt, Shift, Super)
			NkKey lastKey = NkKey::NK_Key_Unknown; ///< Dernière touche/scancode traité pour référence
			/// @brief Dernière touche/scancode traité pour référence
			NkScancode lastScancode = NkScancode::NK_Scancode_Unknown;

			/// @brief Dit si une touche est enfoncée.
			/// @param key Touche à interroger.
			/// @return true si elle est enfoncée ; false pour une touche hors du tableau.
			bool IsKeyPressed(NkKey key) const noexcept {
				uint32 idx = static_cast<uint32>(key);
				return (idx < KEY_COUNT) ? pressed[idx] : false;
			}

			/// @brief Dit si une touche est en répétition automatique du système.
			/// @param key Touche à interroger.
			/// @return true si elle se répète ; false pour une touche hors du tableau.
			bool IsKeyRepeated(NkKey key) const noexcept {
				uint32 idx = static_cast<uint32>(key);
				return (idx < KEY_COUNT) ? repeated[idx] : false;
			}

			/// @brief Dit si au moins une touche est enfoncée.
			/// @return true dès qu'une touche du tableau est enfoncée.
			bool IsAnyKeyPressed() const noexcept {
				for (uint32 i = 0; i < KEY_COUNT; ++i) {
					if (pressed[i]) {
						return true;
					}
				}
				return false;
			}

			/// @brief Dit si Ctrl est enfoncé, d'après les modificateurs du dernier événement.
			/// @return true si Ctrl est maintenu.
			bool IsCtrlDown() const noexcept {
				return modifiers.ctrl;
			}

			/// @brief Dit si Alt est enfoncé, d'après les modificateurs du dernier événement.
			/// @return true si Alt est maintenu.
			bool IsAltDown() const noexcept {
				return modifiers.alt;
			}

			/// @brief Dit si Maj est enfoncé, d'après les modificateurs du dernier événement.
			/// @return true si Maj est maintenu.
			bool IsShiftDown() const noexcept {
				return modifiers.shift;
			}

			/// @brief Dit si Super est enfoncé, d'après les modificateurs du dernier événement.
			/// @return true si Super est maintenu.
			bool IsSuperDown() const noexcept {
				return modifiers.super;
			}

			/// @brief Enregistre l'appui d'une touche.
			/// @param key Touche enfoncée ; hors du tableau, seuls lastKey, lastScancode et modifiers changent.
			/// @param sc Code physique de la touche.
			/// @param mods Modificateurs au moment de l'appui.
			void OnKeyPress(NkKey key, NkScancode sc, const NkModifierState &mods) noexcept {
				uint32 idx = static_cast<uint32>(key);
				if (idx < KEY_COUNT) {
					pressed[idx] = true;
				}
				lastKey = key;
				lastScancode = sc;
				modifiers = mods;
			}

			/// @brief Enregistre la répétition automatique d'une touche maintenue.
			/// @param key Touche répétée.
			/// @param sc Code physique de la touche.
			/// @param mods Modificateurs au moment de la répétition.
			void OnKeyRepeat(NkKey key, NkScancode sc, const NkModifierState &mods) noexcept {
				uint32 idx = static_cast<uint32>(key);
				if (idx < KEY_COUNT) {
					pressed[idx] = true;
					repeated[idx] = true;
				}
				lastKey = key;
				lastScancode = sc;
				modifiers = mods;
			}

			/// @brief Enregistre le relâchement d'une touche (elle n'est plus ni enfoncée ni répétée).
			/// @param key Touche relâchée.
			/// @param mods Modificateurs au moment du relâchement.
			void OnKeyRelease(NkKey key, const NkModifierState &mods) noexcept {
				uint32 idx = static_cast<uint32>(key);
				if (idx < KEY_COUNT) {
					pressed[idx] = false;
					repeated[idx] = false;
				}
				modifiers = mods;
			}

			/// @brief Remet tout l'état du clavier à zéro (aucune touche enfoncée).
			void Clear() noexcept {
				memory::NkMemSet(pressed, 0, sizeof(pressed));
				memory::NkMemSet(repeated, 0, sizeof(repeated));
				modifiers = {};
				lastKey = NkKey::NK_Key_Unknown;
				lastScancode = NkScancode::NK_Scancode_Unknown;
			}
	};

	/**
	 * @brief Snapshot de l'état courant de la souris, avec positions relatives
	 *        et absolues, mouvements bruts et état des boutons.
	 *
	 * Utilisation :
	 *   - Contrôle de caméra FPS avec rawDelta pour précision maximale.
	 *   - Détection de drag/drop avec état des boutons et position.
	 *   - Menus contextuels avec détection de clic droit + modificateurs.
	 * Notes :
	 *   - Toutes les coordonnées sont en pixels physiques (non DPI-scalés).
	 *   - Le coin supérieur gauche de la zone client est l'origine (0,0).
	 */
	struct NkMouseInputState {
			int32 x = 0; ///< Position dans la zone client de la fenêtre [pixels]
			int32 y = 0; ///< Position dans la zone client de la fenêtre [pixels]
			int32 screenX = 0; ///< Position absolue sur l'écran [pixels]
			int32 screenY = 0; ///< Position absolue sur l'écran [pixels]
			int32 deltaX = 0; ///< Déplacement depuis le dernier poll (avec accélération OS)
			// ── LE DELTA DE L'IMAGE (2026-09-26) ─────────────────────────────
			// ⚠️ `deltaX/Y` ci-dessus est le delta du dernier EVENEMENT de
			//    mouvement : il PERSISTE tant que la souris ne bouge pas. Ces
			//    deux-ci CUMULENT les mouvements de l'image et sont remis a ZERO
			//    par `BeginFrame()`, que la boucle de l'application appelle.
			//    Souris immobile -> ils valent 0 ; `deltaX/Y` garde sa valeur.
			/// @brief Déplacement horizontal cumulé depuis BeginFrame() ; 0 quand la souris est immobile
			int32 frameDeltaX = 0;
			int32 frameDeltaY = 0; ///< Déplacement vertical cumulé depuis BeginFrame() ; 0 quand la souris est immobile
			int32 deltaY = 0; ///< Déplacement depuis le dernier poll (avec accélération OS)
			int32 rawDeltaX = 0; ///< Mouvement brut sans accélération (pour FPS/aiming)
			int32 rawDeltaY = 0; ///< Mouvement brut sans accélération (pour FPS/aiming)

			NkMouseButtons buttons; ///< Bitset des boutons actuellement enfoncés
			NkModifierState modifiers; ///< Modificateurs clavier au dernier événement souris

			// 🔴 CE CHAMP N'EST JAMAIS MIS A `true`. Mesure du 2026-09-26 :
			//    la SEULE ecriture du depot est `Clear()`, qui le remet a `false`.
			//    Sa documentation ci-dessus promet « Capture souris active
			//    (SetCapture / grab cursor) » -- elle decrit une INTENTION, pas un
			//    etat. Quiconque le lit obtient `false` en permanence.
			//
			// ⚠️ IL N'EST DONC PAS EXPOSE PAR `NkInput`, ET C'EST VOLONTAIRE :
			//    l'exposer serait livrer un mensonge. *Un accesseur qui rend
			//    toujours la meme valeur est pire qu'un accesseur absent : il
			//    repond.*
			//
			//    L'alimenter n'est PAS une ligne : `NkWindow::CaptureMouse` est
			//    implemente PAR DORSAL (13 fichiers Platform/), sans facade
			//    commune -- ce serait 13 sites a tenir d'accord. Decision de
			//    Rodolf. En attendant, le systeme sait repondre : `GetCapture()`
			//    sur Win32, comme le mesure `NkWindowSonde` essai I.
			//
			//    CONDITION DE RETRAIT de cet avertissement : le jour ou une
			//    ecriture a `true` existera, il part avec.
			bool captured = false; ///< Capture souris active (SetCapture / grab cursor)
			bool insideWindow = false; ///< Curseur dans la zone client de la fenêtre
			bool insideFrame = false; ///< Curseur dans le cadre de la fenêtre (titre, bordures...)

			/// @brief Dit si un bouton de souris est enfoncé.
			/// @param btn Bouton à interroger.
			/// @return true s'il est enfoncé.
			bool IsButtonPressed(NkMouseButton btn) const noexcept {
				return buttons.IsDown(btn);
			}

			/// @brief Dit si au moins un bouton de souris est enfoncé.
			/// @return true si un bouton quelconque est enfoncé.
			bool IsAnyButtonPressed() const noexcept {
				return buttons.Any();
			}

			/// @brief Dit si le bouton gauche est enfoncé.
			/// @return true s'il est enfoncé.
			bool IsLeftDown() const noexcept {
				return buttons.IsDown(NkMouseButton::NK_MouseButton_Left);
			}

			/// @brief Dit si le bouton droit est enfoncé.
			/// @return true s'il est enfoncé.
			bool IsRightDown() const noexcept {
				return buttons.IsDown(NkMouseButton::NK_MouseButton_Right);
			}

			/// @brief Dit si le bouton du milieu est enfoncé.
			/// @return true s'il est enfoncé.
			bool IsMiddleDown() const noexcept {
				return buttons.IsDown(NkMouseButton::NK_MouseButton_Middle);
			}

			/// @brief Enregistre un déplacement du curseur : calcule deltaX/Y et l'ajoute au delta de l'image.
			/// @param nx Nouvelle abscisse dans la zone client, en pixels.
			/// @param ny Nouvelle ordonnée dans la zone client, en pixels.
			/// @param nsx Nouvelle abscisse à l'écran, en pixels.
			/// @param nsy Nouvelle ordonnée à l'écran, en pixels.
			void OnMove(int32 nx, int32 ny, int32 nsx, int32 nsy) noexcept {
				deltaX = nx - x;
				deltaY = ny - y;
				// On CUMULE : plusieurs evenements peuvent arriver dans une image.
				frameDeltaX += deltaX;
				frameDeltaY += deltaY;
				x = nx;
				y = ny;
				screenX = nsx;
				screenY = nsy;
			}

			// Remet a zero le delta de l'image. A appeler UNE FOIS par image, au
			// debut -- via `NkInput.NewFrame()`.
			/// @brief Remet à zéro le delta de l'image.
			/// À appeler une fois par image, au début, par NkInput.NewFrame().
			void BeginFrame() noexcept {
				frameDeltaX = 0;
				frameDeltaY = 0;
			}

			/// @brief Enregistre un mouvement brut (sans accélération du système).
			/// @param rdx Déplacement horizontal brut.
			/// @param rdy Déplacement vertical brut.
			void OnRaw(int32 rdx, int32 rdy) noexcept {
				rawDeltaX = rdx;
				rawDeltaY = rdy;
			}

			/// @brief Enregistre l'appui d'un bouton.
			/// @param btn Bouton enfoncé.
			/// @param mods Modificateurs du clavier au moment de l'appui.
			void OnButtonPress(NkMouseButton btn, const NkModifierState &mods) noexcept {
				buttons.Set(btn);
				modifiers = mods;
			}

			/// @brief Enregistre le relâchement d'un bouton.
			/// @param btn Bouton relâché.
			/// @param mods Modificateurs du clavier au moment du relâchement.
			void OnButtonRelease(NkMouseButton btn, const NkModifierState &mods) noexcept {
				buttons.Clear(btn);
				modifiers = mods;
			}

			/// @brief Note que le curseur est entré dans la zone client.
			void OnEnter() noexcept {
				insideWindow = true;
			}

			/// @brief Note que le curseur a quitté la zone client ; tous les boutons sont relâchés (leur relâchement
			///        hors fenêtre ne serait pas reçu).
			void OnLeave() noexcept {
				insideWindow = false;
				buttons = {};
			}

			/// @brief Remet tout l'état de la souris à sa valeur initiale.
			void Clear() noexcept {
				x = 0;
				y = 0;
				screenX = 0;
				screenY = 0;
				deltaX = 0;
				deltaY = 0;
				frameDeltaX = 0;
				frameDeltaY = 0;
				rawDeltaX = 0;
				rawDeltaY = 0;
				buttons = {};
				modifiers = {};
				captured = false;
				insideWindow = false;
				insideFrame = false;
			}
	};

	/**
	 * @brief Snapshot de l'état courant du multi-touch, gérant jusqu'à
	 *        NK_MAX_TOUCH_POINTS contacts simultanés avec identification stable.
	 *
	 * Utilisation :
	 *   - Gestes multi-touch (pinch, rotate, swipe) via analyse des contacts.
	 *   - Contrôle de caméra ou d'interface via gestes tactiles complexes.
	 *   - Jeux mobiles avec inputs multi-doigts simultanés.
	 * Notes :
	 *   - NK_MAX_TOUCH_POINTS est défini dans NkTouchEvent.h (typiquement 10-20).
	 *   - Les positions sont en flottants pour précision sous-pixel.
	 */
	struct NkTouchInputState {
			/// @brief Un contact tactile suivi d'un événement à l'autre.
			struct TouchSlot {
					uint64 id = 0; ///< Identifiant unique du contact (stable pendant sa durée de vie)
					float32 x = 0.f; ///< Position du contact dans la zone client [pixels flottants]
					float32 y = 0.f; ///< Position du contact dans la zone client [pixels flottants]
					float32 pressure = 1.f; ///< Pression du contact [0.0 = aucun, 1.0 = maximal]
					bool active = false; ///< Indicateur de validité du slot (true = contact actif)
			};

			TouchSlot slots[NK_MAX_TOUCH_POINTS] = {}; ///< Contacts suivis ; seuls ceux dont active vaut true comptent
			uint32 activeCount = 0; ///< Nombre de contacts actifs actuellement
			float32 centroidX = 0.f; ///< Position moyenne (barycentre) des contacts actifs
			float32 centroidY = 0.f; ///< Position moyenne (barycentre) des contacts actifs

			/// @brief Retourne true si au moins un contact est actif
			bool IsTouching() const noexcept {
				return activeCount > 0;
			}

			/// @brief Retourne true si deux contacts ou plus sont actifs
			bool IsMultiTouch() const noexcept {
				return activeCount >= 2;
			}

			/// @brief Recherche un slot actif par identifiant (nullptr si absent)
			const TouchSlot *FindById(uint64 id) const noexcept {
				for (uint32 i = 0; i < NK_MAX_TOUCH_POINTS; ++i) {
					if (slots[i].active && slots[i].id == id) {
						return &slots[i];
					}
				}
				return nullptr;
			}

			/// @brief Ajout d'un nouveau contact dans un slot libre
			void OnBegin(const NkTouchPoint &pt) noexcept {
				for (uint32 i = 0; i < NK_MAX_TOUCH_POINTS; ++i) {
					if (!slots[i].active) {
						slots[i] = {pt.id, pt.clientX, pt.clientY, pt.pressure, true};
						++activeCount;
						UpdateCentroid();
						return;
					}
				}
			}

			/// @brief Mise à jour de position/pression d'un contact existant
			void OnMove(const NkTouchPoint &pt) noexcept {
				for (uint32 i = 0; i < NK_MAX_TOUCH_POINTS; ++i) {
					if (slots[i].active && slots[i].id == pt.id) {
						slots[i].x = pt.clientX;
						slots[i].y = pt.clientY;
						slots[i].pressure = pt.pressure;
						UpdateCentroid();
						return;
					}
				}
			}

			/// @brief Libération d'un slot lors de la fin d'un contact
			void OnEnd(uint64 id) noexcept {
				for (uint32 i = 0; i < NK_MAX_TOUCH_POINTS; ++i) {
					if (slots[i].active && slots[i].id == id) {
						slots[i] = {};
						if (activeCount > 0) {
							--activeCount;
						}
						UpdateCentroid();
						return;
					}
				}
			}

			/// @brief Annulation de tous les contacts (événement système)
			void OnCancel() noexcept {
				Clear();
			}

			/// @brief Recalcul du barycentre après modification
			void UpdateCentroid() noexcept {
				if (activeCount == 0) {
					centroidX = 0.f;
					centroidY = 0.f;
					return;
				}
				float32 sx = 0.f;
				float32 sy = 0.f;
				for (uint32 i = 0; i < NK_MAX_TOUCH_POINTS; ++i) {
					if (slots[i].active) {
						sx += slots[i].x;
						sy += slots[i].y;
					}
				}
				centroidX = sx / static_cast<float32>(activeCount);
				centroidY = sy / static_cast<float32>(activeCount);
			}

			/// @brief Oublie tous les contacts et remet le barycentre à zéro.
			void Clear() noexcept {
				for (auto &s : slots) {
					s = {};
				}
				activeCount = 0;
				centroidX = 0.f;
				centroidY = 0.f;
			}
	};

	/**
	 * @brief Snapshot de l'état d'une manette individuelle à un instant donné,
	 *        indexé par les énumérations NkGamepadButton et NkGamepadAxis.
	 *
	 * Notes importantes :
	 *   - La deadzone est appliquée en amont par le backend : les valeurs dans axes[]
	 *     sont déjà filtrées (0.0 si |valeur| < deadzone).
	 *   - BUTTON_COUNT et AXIS_COUNT sont dérivés des énumérations correspondantes.
	 *   - Les tableaux utilisent l'index uint32 de l'enum pour l'accès direct.
	 */
	struct NkGamepadInputState {
			/// @brief Nombre de boutons d'une manette, tiré de NkGamepadButton
			static constexpr uint32 BUTTON_COUNT = static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Max);
			/// @brief Nombre d'axes d'une manette, tiré de NkGamepadAxis
			static constexpr uint32 AXIS_COUNT = static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_Max);

			bool connected = false; ///< Indicateur de connexion de la manette au système
			NkGamepadInfo info; ///< Métadonnées de la manette (type, capacités, VID/PID...)
			float32 batteryLevel = -1.f; ///< Niveau de batterie [0.0-1.0] ou -1.0 (filaire/inconnu)

			bool buttons[BUTTON_COUNT] = {}; ///< Bitset des boutons actuellement enfoncés (indexé par NkGamepadButton)
			/// @brief Valeurs des axes après application de la deadzone (indexé par NkGamepadAxis)
			float32 axes[AXIS_COUNT] = {};
			float32 prevAxes[AXIS_COUNT] = {}; ///< Valeurs des axes au poll précédent pour calcul de delta

			/// @brief Vérifie si un bouton spécifique est enfoncé
			bool IsButtonDown(NkGamepadButton btn) const noexcept {
				uint32 idx = static_cast<uint32>(btn);
				return (idx < BUTTON_COUNT) ? buttons[idx] : false;
			}

			/// @brief Retourne la valeur courante d'un axe
			float32 GetAxis(NkGamepadAxis ax) const noexcept {
				uint32 idx = static_cast<uint32>(ax);
				return (idx < AXIS_COUNT) ? axes[idx] : 0.f;
			}

			/// @brief Retourne la valeur précédente d'un axe
			float32 GetPrevAxis(NkGamepadAxis ax) const noexcept {
				uint32 idx = static_cast<uint32>(ax);
				return (idx < AXIS_COUNT) ? prevAxes[idx] : 0.f;
			}

			/// @brief Classe qualitativement un axe via NkAxisState::Classify()
			NkAxisState::Value GetAxisState(NkGamepadAxis ax, float32 deadzone = 0.1f) const noexcept {
				return NkAxisState::Classify(GetAxis(ax), deadzone);
			}

			/// @brief Vérifie si la manette est connectée
			bool IsConnected() const noexcept {
				return connected;
			}

			/// @brief Placeholder pour état de charge (rempli par NkGamepadBatteryEvent)
			bool IsCharging() const noexcept {
				return false;
			}

			/// @brief Marque un bouton comme enfoncé
			void OnButtonPress(NkGamepadButton btn) noexcept {
				uint32 idx = static_cast<uint32>(btn);
				if (idx < BUTTON_COUNT) {
					buttons[idx] = true;
				}
			}

			/// @brief Marque un bouton comme relâché
			void OnButtonRelease(NkGamepadButton btn) noexcept {
				uint32 idx = static_cast<uint32>(btn);
				if (idx < BUTTON_COUNT) {
					buttons[idx] = false;
				}
			}

			/// @brief Met à jour la valeur d'un axe avec conservation de prev
			void OnAxisMove(NkGamepadAxis ax, float32 value) noexcept {
				uint32 idx = static_cast<uint32>(ax);
				if (idx < AXIS_COUNT) {
					prevAxes[idx] = axes[idx];
					axes[idx] = value;
				}
			}

			/// @brief Réinitialise tous les champs à l'état par défaut
			void Clear() noexcept {
				connected = false;
				batteryLevel = -1.f;
				memory::NkMemSet(buttons, 0, sizeof(buttons));
				memory::NkMemSet(axes, 0, sizeof(axes));
				memory::NkMemSet(prevAxes, 0, sizeof(prevAxes));
			}
	};

	static constexpr uint32 NK_MAX_GAMEPADS_STATE = 8; ///< Nombre maximal de manettes suivies en même temps

	/**
	 * @brief Conteneur gérant jusqu'à NK_MAX_GAMEPADS_STATE manettes simultanées,
	 *        avec accès indexé par slot joueur (0 = joueur 1, 1 = joueur 2, etc.).
	 *
	 * Utilisation :
	 *   - Jeux multi-joueurs locaux avec plusieurs manettes simultanées.
	 *   - Attribution dynamique des slots selon l'ordre de connexion.
	 *   - Gestion des déconnexions/reconnexions sans réorganisation des slots.
	 * Notes :
	 *   - Les slots non connectés retournent des valeurs par défaut (0/false).
	 *   - L'index idx est l'index du slot, pas l'identifiant système de la manette.
	 */
	struct NkGamepadSetState {
			NkGamepadInputState slots[NK_MAX_GAMEPADS_STATE]; ///< État de chaque emplacement (0 : joueur 1)
			uint32 connectedCount = 0; ///< Nombre d'emplacements occupés par une manette connectée

			/// @brief Accès à l'état d'un emplacement.
			/// @param idx Emplacement, de 0 à NK_MAX_GAMEPADS_STATE - 1.
			/// @return L'état de l'emplacement, ou nullptr si idx est hors bornes.
			NkGamepadInputState *GetSlot(uint32 idx) noexcept {
				return (idx < NK_MAX_GAMEPADS_STATE) ? &slots[idx] : nullptr;
			}

			/// @brief Accès en lecture à l'état d'un emplacement.
			/// @param idx Emplacement, de 0 à NK_MAX_GAMEPADS_STATE - 1.
			/// @return L'état de l'emplacement, ou nullptr si idx est hors bornes.
			const NkGamepadInputState *GetSlot(uint32 idx) const noexcept {
				return (idx < NK_MAX_GAMEPADS_STATE) ? &slots[idx] : nullptr;
			}

			/// @brief Dit si un bouton d'une manette est enfoncé.
			/// @param idx Emplacement de la manette.
			/// @param btn Bouton à interroger.
			/// @return true s'il est enfoncé ; false si idx est hors bornes.
			bool IsButtonDown(uint32 idx, NkGamepadButton btn) const noexcept {
				const auto *s = GetSlot(idx);
				return s && s->IsButtonDown(btn);
			}

			/// @brief Valeur d'un axe d'une manette.
			/// @param idx Emplacement de la manette.
			/// @param ax Axe à lire.
			/// @return La valeur de l'axe ; 0 si idx est hors bornes.
			float32 GetAxis(uint32 idx, NkGamepadAxis ax) const noexcept {
				const auto *s = GetSlot(idx);
				return s ? s->GetAxis(ax) : 0.f;
			}

			/// @brief Enregistre la connexion d'une manette : l'emplacement est remis à zéro puis marqué connecté.
			/// @param idx Emplacement attribué ; ignoré s'il est hors bornes.
			/// @param info Description de la manette.
			void OnConnect(uint32 idx, const NkGamepadInfo &info) noexcept {
				if (idx >= NK_MAX_GAMEPADS_STATE) {
					return;
				}
				slots[idx].Clear();
				slots[idx].connected = true;
				slots[idx].info = info;
				++connectedCount;
			}

			/// @brief Enregistre la déconnexion d'une manette : l'emplacement est remis à zéro.
			/// @param idx Emplacement libéré ; ignoré s'il est hors bornes.
			void OnDisconnect(uint32 idx) noexcept {
				if (idx >= NK_MAX_GAMEPADS_STATE) {
					return;
				}
				slots[idx].Clear();
				if (connectedCount > 0) {
					--connectedCount;
				}
			}

			/// @brief Remet tous les emplacements à zéro (aucune manette connectée).
			void Clear() noexcept {
				for (auto &s : slots) {
					s.Clear();
				}
				connectedCount = 0;
			}
	};

	// =========================================================================
	// Section : Classe agrégée NkEventState (point d'entrée principal)
	// =========================================================================

	/**
	 * @brief Agrégat global de tous les snapshots d'entrée, maintenu comme instance
	 *        unique par EventSystem et mis à jour en temps réel à chaque frame.
	 *        Point d'entrée principal pour le polling d'entrées dans le code applicatif.
	 *
	 * Accès en écriture (réservé à EventSystem) :
	 *   - Versions non-const des getters ci-dessus pour mise à jour interne
	 * Modèle d'utilisation :
	 *   - Lecture seule recommandée depuis le code applicatif
	 *   - Mise à jour réservée à EventSystem ou aux backends d'entrée
	 *   - Pas de synchronisation interne : externaliser si accès multi-threads
	 * Exemple d'usage :
	 *   @code
	 *   const auto& state = EventSystem::Instance().GetInputState();
	 *
	 *   // Clavier : détection de touche avec modificateur
	 *   if (state.keyboard.IsKeyPressed(NkKey::NK_Key_Space)
	 *       && state.keyboard.IsCtrlDown()) {
	 *       ToggleDebugOverlay();
	 *   }
	 *
	 *   // Souris : drag avec bouton gauche
	 *   if (state.mouse.IsLeftDown()) {
	 *       StartDrag(state.mouse.x, state.mouse.y);
	 *   }
	 *
	 *   // Manette : tir avec bouton SOUTH sur joueur 1
	 *   if (state.gamepads.IsButtonDown(0, NkGamepadButton::NK_GamepadButton_South)) {
	 *       FireWeapon(0);
	 *   }
	 *
	 *   // Manette : mouvement avec stick gauche
	 *   float lx = state.gamepads.GetAxis(0, NkGamepadAxis::NK_GamepadAxis_LX);
	 *   float ly = state.gamepads.GetAxis(0, NkGamepadAxis::NK_GamepadAxis_LY);
	 *   MovePlayer(0, lx, ly);
	 *   @endcode
	 */
	class NkEventState {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkEventState() = default;

			/// @brief Retourne une référence const au snapshot clavier
			const NkKeyboardInputState &GetKeyboard() const noexcept {
				return keyboard;
			}

			/// @brief Retourne une référence const au snapshot souris
			const NkMouseInputState &GetMouse() const noexcept {
				return mouse;
			}

			/// @brief Retourne une référence const au snapshot tactile
			const NkTouchInputState &GetTouch() const noexcept {
				return touch;
			}

			/// @brief Retourne une référence const au snapshot manettes
			const NkGamepadSetState &GetGamepads() const noexcept {
				return gamepads;
			}

			/// @brief Retourne une référence const au snapshot clavier
			NkKeyboardInputState &GetKeyboard() noexcept {
				return keyboard;
			}

			/// @brief Retourne une référence const au snapshot souris
			NkMouseInputState &GetMouse() noexcept {
				return mouse;
			}

			/// @brief Retourne une référence const au snapshot tactile
			NkTouchInputState &GetTouch() noexcept {
				return touch;
			}

			/// @brief Retourne une référence const au snapshot manettes
			NkGamepadSetState &GetGamepads() noexcept {
				return gamepads;
			}

			/// @brief Retourne true si au moins une entrée est active
			bool IsAnyInputActive() const noexcept {
				return keyboard.IsAnyKeyPressed() || mouse.IsAnyButtonPressed() || touch.IsTouching() ||
					   gamepads.connectedCount > 0;
			}

			/// @brief Remet à zéro tous les snapshots (focus change, reset...)
			void Clear() noexcept {
				keyboard.Clear();
				mouse.Clear();
				touch.Clear();
				gamepads.Clear();
			}

			NkKeyboardInputState keyboard; ///< Snapshot de l'état clavier (NkKeyboardInputState)
			NkMouseInputState mouse; ///< Snapshot de l'état souris (NkMouseInputState)
			NkTouchInputState touch; ///< Snapshot de l'état tactile (NkTouchInputState)
			NkGamepadSetState gamepads; ///< Snapshot de l'ensemble des manettes (NkGamepadSetState)
	};

} // namespace nkentseu

#endif // NKENTSEU_EVENT_NKEVENTSTATE_H

// =============================================================================
// Section : Exemples d'utilisation (à titre informatif - en commentaire)
// =============================================================================

/*
// -----------------------------------------------------------------------------
// Exemple 1 : Polling d'entrées dans la boucle de jeu principale
// -----------------------------------------------------------------------------
void GameLoop::Update() {
	// Accès au snapshot global d'entrées (lecture seule)
	const auto& inputState = EventSystem::Instance().GetInputState();

	// --- Gestion du clavier ---
	// Déplacement du personnage avec touches directionnelles
	float moveX = 0.f;
	float moveY = 0.f;

	if (inputState.keyboard.IsKeyPressed(NkKey::NK_Key_A)
		|| inputState.keyboard.IsKeyPressed(NkKey::NK_Key_Left)) {
		moveX = -1.f;
	}
	if (inputState.keyboard.IsKeyPressed(NkKey::NK_Key_D)
		|| inputState.keyboard.IsKeyPressed(NkKey::NK_Key_Right)) {
		moveX = +1.f;
	}
	if (inputState.keyboard.IsKeyPressed(NkKey::NK_Key_W)
		|| inputState.keyboard.IsKeyPressed(NkKey::NK_Key_Up)) {
		moveY = +1.f;
	}
	if (inputState.keyboard.IsKeyPressed(NkKey::NK_Key_S)
		|| inputState.keyboard.IsKeyPressed(NkKey::NK_Key_Down)) {
		moveY = -1.f;
	}

	// Application du mouvement si une direction est pressée
	if (moveX != 0.f || moveY != 0.f) {
		// Normalisation pour mouvement diagonal cohérent
		const float length = std::sqrt(moveX * moveX + moveY * moveY);
		if (length > 0.f) {
			moveX /= length;
			moveY /= length;
		}
		// PlayerController::Move(moveX, moveY);
	}

	// Action avec modificateur : sprint avec Shift
	if (inputState.keyboard.IsKeyPressed(NkKey::NK_Key_Left_Shift)
		|| inputState.keyboard.IsKeyPressed(NkKey::NK_Key_Right_Shift)) {
		// PlayerController::EnableSprint(true);
	}

	// --- Gestion de la souris ---
	// Rotation de caméra FPS avec mouvement brut (sans accélération OS)
	if (inputState.mouse.IsLeftDown()) {
		constexpr float MOUSE_SENSITIVITY = 0.002f;
		float yaw   = -static_cast<float>(inputState.mouse.rawDeltaX) * MOUSE_SENSITIVITY;
		float pitch = -static_cast<float>(inputState.mouse.rawDeltaY) * MOUSE_SENSITIVITY;
		// CameraController::Rotate(yaw, pitch);
	}

	// Clic droit pour menu contextuel à la position du curseur
	if (inputState.mouse.IsButtonPressed(NkMouseButton::NK_MouseButton_Right)) {
		// UIManager::ShowContextMenu(inputState.mouse.x, inputState.mouse.y);
	}

	// --- Gestion des manettes ---
	// Support multi-joueurs avec itération sur les slots connectés
	for (uint32 playerIdx = 0; playerIdx < NK_MAX_GAMEPADS_STATE; ++playerIdx) {
		const auto* gamepad = inputState.gamepads.GetSlot(playerIdx);
		if (!gamepad || !gamepad->IsConnected()) {
			continue;
		}

		// Mouvement avec stick gauche
		float lx = gamepad->GetAxis(NkGamepadAxis::NK_GamepadAxis_LX);
		float ly = gamepad->GetAxis(NkGamepadAxis::NK_GamepadAxis_LY);
		// PlayerController::Move(playerIdx, lx, ly);

		// Action avec bouton SOUTH (A/Cross)
		if (gamepad->IsButtonDown(NkGamepadButton::NK_GamepadButton_South)) {
			// PlayerController::Jump(playerIdx);
		}

		// Vibration haptique en retour d'impact (événement sortant)
		// if (PlayerController::IsTakingDamage(playerIdx)) {
		//     NkGamepadRumbleEvent rumble(
		//         playerIdx,
		//         0.0f,    // motorLow
		//         0.9f,    // motorHigh: vibration intense
		//         0.0f,    // triggerLeft
		//         0.0f,    // triggerRight
		//         100      // durationMs
		//     );
		//     EventSystem::Instance().Dispatch(rumble);
		// }
	}

	// --- Gestion du tactile (mobile) ---
	if (inputState.touch.IsTouching()) {
		// Contrôle virtuel : premier contact = mouvement, second = action
		const auto* firstTouch = inputState.touch.FindById(0);
		if (firstTouch && firstTouch->active) {
			// Mapping de la position du doigt sur un joystick virtuel
			// VirtualJoystick::Update(firstTouch->x, firstTouch->y);
		}

		// Geste de pinch pour zoom caméra (si multi-touch)
		if (inputState.touch.IsMultiTouch()) {
			// GestureRecognizer::ProcessPinch(inputState.touch);
		}
	}
}

// -----------------------------------------------------------------------------
// Exemple 2 : Détection d'états qualitatifs avec NkAxisState
// -----------------------------------------------------------------------------
void HandleSteeringInput(const NkGamepadInputState& gamepad) {
	// Classification qualitative de l'axe de direction
	const auto axisState = gamepad.GetAxisState(
		NkGamepadAxis::NK_GamepadAxis_LX,
		0.15f  // deadzone de 15%
	);

	switch (axisState) {
		case NkAxisState::NK_AxisState_Positive:
			// VehicleController::TurnRight();
			break;
		case NkAxisState::NK_AxisState_Negative:
			// VehicleController::TurnLeft();
			break;
		case NkAxisState::NK_AxisState_Neutral:
		default:
			// VehicleController::CenterSteering();
			break;
	}
}

// -----------------------------------------------------------------------------
// Exemple 3 : Gestion des transitions de focus fenêtre
// -----------------------------------------------------------------------------
void OnWindowFocusChanged(const NkWindowFocusEvent& event) {
	const auto& inputState = EventSystem::Instance().GetInputState();

	if (event.GetFocusState() == NkFocusState::NK_FocusState_Lost) {
		// Perte de focus : pause automatique et nettoyage des inputs
		// Game::Pause();
		inputState.Clear();  // Évite les inputs "fantômes" au retour de focus
		NK_LOG_INFO("Jeu en pause - fenêtre sans focus");
	} else {
		// Gain de focus : reprise si le jeu était en pause
		// if (Game::IsPausedByFocusLoss()) {
		//     Game::Resume();
		//     NK_LOG_INFO("Jeu repris - fenêtre active");
		// }
	}
}

// -----------------------------------------------------------------------------
// Exemple 4 : Détection de gestes multi-touch complexes
// -----------------------------------------------------------------------------
void ProcessTouchGestures(const NkTouchInputState& touchState) {
	// Détection de swipe : mouvement rapide avec un seul contact
	if (touchState.activeCount == 1) {
		const auto* touch = touchState.FindById(0);
		if (touch && touch->active) {
			static float32 lastX = touch->x;
			static float32 lastY = touch->y;
			static uint64 lastTime = 0;

			const uint64 currentTime = Platform::GetTimeMs();
			const float32 dx = touch->x - lastX;
			const float32 dy = touch->y - lastY;
			const uint64 dt = currentTime - lastTime;

			if (dt > 0 && dt < 200) {  // Swipe détecté si < 200ms
				const float32 speed = std::sqrt(dx * dx + dy * dy) / static_cast<float32>(dt);
				if (speed > 0.5f) {  // Seuil de vitesse pour swipe
					if (std::abs(dx) > std::abs(dy)) {
						// Swipe horizontal
						// UIManager::NavigateHorizontally(dx > 0 ? 1 : -1);
					} else {
						// Swipe vertical
						// UIManager::NavigateVertically(dy > 0 ? 1 : -1);
					}
				}
			}

			lastX = touch->x;
			lastY = touch->y;
			lastTime = currentTime;
		}
	}

	// Détection de pinch/zoom : deux contacts qui s'éloignent ou se rapprochent
	if (touchState.activeCount >= 2) {
		const auto* t1 = touchState.FindById(0);
		const auto* t2 = touchState.FindById(1);
		if (t1 && t2 && t1->active && t2->active) {
			const float32 currentDist = std::sqrt(
				(t2->x - t1->x) * (t2->x - t1->x)
				+ (t2->y - t1->y) * (t2->y - t1->y)
			);
			static float32 lastDist = currentDist;

			const float32 delta = currentDist - lastDist;
			if (std::abs(delta) > 10.f) {  // Seuil de 10 pixels pour zoom
				// CameraController::Zoom(delta > 0 ? 1.f : -1.f);
			}

			lastDist = currentDist;
		}
	}
}

// -----------------------------------------------------------------------------
// Exemple 5 : Réinitialisation conditionnelle des inputs
// -----------------------------------------------------------------------------
void ResetInputsOnSceneChange() {
	auto& inputState = EventSystem::Instance().GetInputState();

	// Conservation des états de connexion des manettes
	NkGamepadSetState preservedGamepads;
	for (uint32 i = 0; i < NK_MAX_GAMEPADS_STATE; ++i) {
		const auto* slot = inputState.gamepads.GetSlot(i);
		if (slot && slot->IsConnected()) {
			preservedGamepads.OnConnect(i, slot->info);
		}
	}

	// Réinitialisation complète
	inputState.Clear();

	// Restauration des connexions de manettes
	for (uint32 i = 0; i < NK_MAX_GAMEPADS_STATE; ++i) {
		const auto* preserved = preservedGamepads.GetSlot(i);
		if (preserved && preserved->IsConnected()) {
			inputState.gamepads.OnConnect(i, preserved->info);
		}
	}

	NK_LOG_DEBUG("Inputs réinitialisés, connexions manettes préservées");
}

// -----------------------------------------------------------------------------
// Exemple 6 : Debug overlay affichant l'état des entrées en temps réel
// -----------------------------------------------------------------------------
void RenderInputDebugOverlay() {
	const auto& state = EventSystem::Instance().GetInputState();

	// En-tête
	// DebugUI::BeginPanel("Input State");

	// Section clavier
	// DebugUI::Text("Keyboard:");
	if (state.keyboard.IsAnyKeyPressed()) {
		for (uint32 i = 0; i < NkKeyboardInputState::KEY_COUNT; ++i) {
			if (state.keyboard.pressed[i]) {
				// DebugUI::Text("  Key %u: PRESSED", i);
			}
		}
	} else {
		// DebugUI::Text("  (no keys pressed)");
	}

	// Section souris
	// DebugUI::Text("Mouse: pos=(%d,%d) delta=(%d,%d) buttons=0x%02X",
	//     state.mouse.x, state.mouse.y,
	//     state.mouse.deltaX, state.mouse.deltaY,
	//     state.mouse.buttons.Value());

	// Section manettes
	// DebugUI::Text("Gamepads: %u connected", state.gamepads.connectedCount);
	for (uint32 i = 0; i < NK_MAX_GAMEPADS_STATE; ++i) {
		const auto* gp = state.gamepads.GetSlot(i);
		if (gp && gp->IsConnected()) {
			// DebugUI::Text("  Slot %u: %s", i, gp->info.name);
			// DebugUI::Text("    Battery: %.0f%%", gp->batteryLevel * 100.f);
		}
	}

	// DebugUI::EndPanel();
}

// -----------------------------------------------------------------------------
// Exemple 7 : Binding dynamique des touches via configuration utilisateur
// -----------------------------------------------------------------------------
class InputBindingManager {
public:
	void Initialize() {
		// Chargement des bindings depuis la configuration utilisateur
		// auto config = ConfigLoader::Load("input/bindings.json");
		// for (const auto& binding : config.GetBindings()) {
		//     mBindings[binding.actionName] = binding.inputSpec;
		// }
	}

	bool IsActionTriggered(
		const NkEventState& inputState,
		const NkString& actionName
	) const noexcept {
		const auto it = mBindings.find(actionName);
		if (it == mBindings.end()) {
			return false;
		}

		const InputSpec& spec = it->second;

		// Vérification clavier
		if (spec.type == InputType::KEYBOARD) {
			return inputState.keyboard.IsKeyPressed(spec.key);
		}

		// Vérification souris
		if (spec.type == InputType::MOUSE) {
			return inputState.mouse.IsButtonPressed(spec.mouseButton);
		}

		// Vérification manette
		if (spec.type == InputType::GAMEPAD) {
			return inputState.gamepads.IsButtonDown(
				spec.gamepadSlot,
				spec.gamepadButton
			);
		}

		return false;
	}

private:
	enum class InputType { KEYBOARD, MOUSE, GAMEPAD };

	struct InputSpec {
		InputType type = InputType::KEYBOARD;
		NkKey key = NkKey::NK_Key_Unknown;
		NkMouseButton mouseButton = NkMouseButton::NK_MouseButton_Unknown;
		uint32 gamepadSlot = 0;
		NkGamepadButton gamepadButton = NkGamepadButton::NK_GamepadButton_Unknown;
	};

	std::unordered_map<NkString, InputSpec> mBindings;
};

// -----------------------------------------------------------------------------
// Exemple 8 : Test unitaire de NkEventState
// -----------------------------------------------------------------------------
void TestNkEventState() {
	NkEventState state;

	// Test initial : tous les inputs doivent être inactifs
	NK_ASSERT(!state.IsAnyInputActive());
	NK_ASSERT(!state.keyboard.IsKeyPressed(NkKey::NK_Key_Space));
	NK_ASSERT(!state.mouse.IsLeftDown());
	NK_ASSERT(state.gamepads.connectedCount == 0);

	// Simulation d'appui sur une touche
	NkModifierState mods{};
	state.keyboard.OnKeyPress(NkKey::NK_Key_Space, NkScancode::NK_Scancode_Space, mods);
	NK_ASSERT(state.keyboard.IsKeyPressed(NkKey::NK_Key_Space));
	NK_ASSERT(state.IsAnyInputActive());

	// Simulation de mouvement de souris
	state.mouse.OnMove(100, 200, 1100, 300);
	NK_ASSERT(state.mouse.x == 100);
	NK_ASSERT(state.mouse.y == 200);
	NK_ASSERT(state.mouse.screenX == 1100);
	NK_ASSERT(state.mouse.screenY == 300);

	// Simulation de connexion d'une manette
	NkGamepadInfo gpInfo{};
	gpInfo.index = 0;
	strcpy_s(gpInfo.name, "Test Gamepad");
	state.gamepads.OnConnect(0, gpInfo);
	NK_ASSERT(state.gamepads.connectedCount == 1);
	NK_ASSERT(state.gamepads.GetSlot(0)->IsConnected());

	// Simulation d'appui sur un bouton de manette
	state.gamepads.GetSlot(0)->OnButtonPress(NkGamepadButton::NK_GamepadButton_South);
	NK_ASSERT(state.gamepads.IsButtonDown(0, NkGamepadButton::NK_GamepadButton_South));

	// Test de Clear()
	state.Clear();
	NK_ASSERT(!state.IsAnyInputActive());
	NK_ASSERT(state.gamepads.connectedCount == 0);

	NK_LOG_INFO("Tests de NkEventState passés avec succès");
}
*/