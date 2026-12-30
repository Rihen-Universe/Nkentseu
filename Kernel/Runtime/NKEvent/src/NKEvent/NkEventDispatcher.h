/**
 * @file NkEventDispatcher.h
 * @brief Trois outils complémentaires pour la gestion des événements et des entrées
 *        au sein du moteur NkEntseu, offrant à la fois un modèle push (événements)
 *        et pull (polling) pour une flexibilité maximale.
 * @details Composants :
 *
 *            1. NkEventDispatcher : Routeur d'événements typés (modèle push)
 *               - Analogue à EventBroker::Route<T> de l'ancien système.
 *               - Permet de router un NkEvent* vers des handlers fortement typés.
 *               - Macro NK_DISPATCH pour simplifier l'enregistrement des callbacks.
 *
 *            2. NkInputQuery : Interface de polling direct des entrées (modèle pull)
 *               - Analogue à InputManager::IsKeyDown / MouseAxis de l'ancien système.
 *               - Délègue exactement aux membres de NkEventState (NkEventState.h).
 *               - Instance globale stateless : NkInput (accès direct sans injection).
 *
 *            3. NkActionManager / NkAxisManager : Système d'actions et axes nommés
 *               - Inspirés d'ActionManager / AxisManager de l'ancien système.
 *               - Adaptés au nouveau système d'événements avec NkInputCode générique.
 *               - Support des modificateurs, répétition, et résolution dynamique.
 *
 *          Correspondance avec l'ancien système :
 *            EventBroker::Route<T>(fn)     → NkEventDispatcher::Dispatch<T>(fn)
 *            REGISTER_CLIENT_EVENT(m)      → NK_DISPATCH(d, T, m)
 *            InputManager::IsKeyDown()     → NkInput.IsKeyDown()
 *            InputManager::IsMouseDown()   → NkInput.IsMouseDown()
 *            InputManager::MousePosition   → NkInput.MouseX() / MouseY()
 *            InputManager::MouseDelta      → NkInput.MouseDeltaX() / MouseY()
 *            InputManager::GamepadAxis()   → NkInput.GamepadAxis()
 *            ActionManager                 → NkActionManager
 *            AxisManager                   → NkAxisManager
 *
 *          Version : 1.0.0
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#ifndef NKENTSEU_EVENT_NKEVENTDISPATCHER_H
#define NKENTSEU_EVENT_NKEVENTDISPATCHER_H

#pragma once

#include "NkEvent.h"
#include "NkEventState.h"
#include "NkKeyboardEvent.h"
#include "NkMouseEvent.h"
#include "NkGamepadEvent.h"
#include "NkGamepadSystem.h"
#include "NKCore/NkTraits.h"

namespace nkentseu {
	class NkEventSystem;
	class NkGamepadSystem;
} // namespace nkentseu

namespace nkentseu {
	// =========================================================================
	// Section : Alias de type pour les handlers d'événements
	// =========================================================================

	/**
	 * @brief Alias template pour les fonctions callback recevant un événement typé.
	 *        Retourne bool : true = événement consommé, false = propagation continue.
	 *
	 * Paramètre template :
	 *   - T : Type d'événement dérivé de NkEvent.
	 * Signature :
	 *   bool handler(T& event)
	 * Utilisation :
	 *   - Définition des signatures attendues par NkEventDispatcher::Dispatch.
	 *   - Compatibilité avec lambdas, fonctions libres et member functions.
	 */
	template <typename T> using NkEventHandler = NkFunction<bool(T &)>;

	// =========================================================================
	// Section : Classe NkEventDispatcher (routeur d'événements typés)
	// =========================================================================

	/**
	 * @brief Wrappeur léger sur un pointeur NkEvent* permettant de router
	 *        l'événement vers des handlers fortement typés via Dispatch<T>().
	 *        Implémente le pattern "type-safe event routing" sans RTTI coûteux.
	 *
	 * Cycle de vie :
	 *   - Créé temporairement dans OnEvent() pour chaque événement reçu.
	 *   - Ne possède pas l'événement : référence externe uniquement.
	 *   - Thread-safe : lecture seule de l'événement, pas de mutation interne.
	 * Fonctionnalités :
	 *   - Dispatch<T>() : Route vers handler si type correspond et non-handled.
	 *   - GetEvent() : Accès au pointeur NkEvent* sous-jacent.
	 *   - IsHandled() : Vérifie si l'événement a déjà été consommé.
	 *   - GetEventType() : Retourne le type enum de l'événement courant.
	 * Utilisation typique :
	 *   @code
	 *   void MyClass::OnEvent(NkEvent* ev) {
	 *       NkEventDispatcher dispatcher(ev);
	 *       NK_DISPATCH(dispatcher, NkKeyPressEvent, OnKeyPress);
	 *       NK_DISPATCH(dispatcher, NkMouseButtonEvent, OnMouseButton);
	 *   }
	 *   @endcode
	 * Notes :
	 *   - static_assert garantit que T dérive bien de NkEvent à la compilation.
	 *   - MarkHandled() appelé automatiquement si handler retourne true.
	 */
	class NkEventDispatcher {
		public:
			explicit NkEventDispatcher(NkEvent *ev) noexcept : mEvent(ev) {
			}

			/// @brief Attache le répartiteur à un événement, sans en prendre la propriété.
			/// @param ev Événement à répartir ; il doit vivre plus longtemps que le répartiteur.
			explicit NkEventDispatcher(NkEvent &ev) noexcept : mEvent(&ev) {
			}

			/// @brief Appelle le gestionnaire si l'événement est du type T.
			/// @tparam T Type d'événement attendu, dérivé de NkEvent.
			/// @param handler Fonction appelée avec l'événement typé ; son retour true marque l'événement comme traité.
			/// @return true si l'événement était du type T (le gestionnaire a été appelé).
			template <typename T> bool Dispatch(NkEventHandler<T> handler) {
				static_assert(traits::NkIsBaseOf_v<NkEvent, T>,
							  "NkEventDispatcher::Dispatch — T must derive from NkEvent");
				if (!mEvent || mEvent->IsHandled()) {
					return false;
				}
				if (mEvent->GetType() != T::GetStaticType()) {
					return false;
				}

				bool consumed = handler(static_cast<T &>(*mEvent));
				if (consumed) {
					mEvent->MarkHandled();
				}
				return consumed;
			}

			/// @brief Variante de Dispatch pour tout appelable (lambda, foncteur), sans passer par NkEventHandler.
			/// @tparam T Type d'événement attendu, dérivé de NkEvent.
			/// @tparam Fn Type de l'appelable.
			/// @param fn Appelable recevant l'événement typé.
			/// @return true si l'événement était du type T.
			template <typename T, typename Fn> bool Dispatch(Fn &&fn) {
				return Dispatch<T>(NkEventHandler<T>(traits::NkForward<Fn>(fn)));
			}

			/// @brief Événement en cours de répartition.
			/// @return Le pointeur reçu à la construction.
			NkEvent *GetEvent() const noexcept {
				return mEvent;
			}

			/// @brief Dit si un gestionnaire a déjà traité l'événement.
			/// @return true si l'événement est marqué traité.
			bool IsHandled() const noexcept {
				return mEvent && mEvent->IsHandled();
			}

			/// @brief Type de l'événement en cours de répartition.
			/// @return La valeur de NkEventType.
			NkEventType::Value GetEventType() const noexcept {
				return mEvent ? mEvent->GetType() : NkEventType::NK_EventType_None;
			}

		private:
			NkEvent *mEvent = nullptr;
	};

// =========================================================================
// Section : Macros de commodité pour l'enregistrement des handlers
// =========================================================================

// -------------------------------------------------------------------------
// Macro : NK_DISPATCH
// -------------------------------------------------------------------------
// Description :
//   Macro simplifiant l'enregistrement d'un handler member function
//   pour un type d'événement spécifique via NkEventDispatcher.
// Paramètres :
//   - dispatcher_ : Instance de NkEventDispatcher à utiliser.
//   - EventType_  : Type d'événement cible (dérivé de NkEvent).
//   - method_     : Nom de la member function à appeler.
// Signature attendue de method_ :
//   bool method_(EventType_& e)
// Expansion :
//   Crée un lambda capturant 'this' qui appelle la méthode spécifiée.
// Utilisation :
//   @code
//   void MyClass::OnEvent(NkEvent* ev) {
//       NkEventDispatcher dispatcher(ev);
//       NK_DISPATCH(dispatcher, NkKeyPressEvent, OnKeyPress);
//   }
//
//   bool MyClass::OnKeyPress(NkKeyPressEvent& e) {
//       // Traitement de l'événement...
//       return true; // true = consommé, false = propagation
//   }
//   @endcode
// -------------------------------------------------------------------------
#define NK_DISPATCH(dispatcher_, EventType_, method_)                                                                  \
	(dispatcher_).Dispatch<EventType_>([this](EventType_ &e_) -> bool { return this->method_(e_); })

// -------------------------------------------------------------------------
// Macro : NK_DISPATCH_FREE
// -------------------------------------------------------------------------
// Description :
//   Macro pour l'enregistrement d'un handler libre (fonction ou lambda)
//   sans capture de 'this', pour plus de flexibilité.
// Paramètres :
//   - dispatcher_ : Instance de NkEventDispatcher à utiliser.
//   - EventType_  : Type d'événement cible (dérivé de NkEvent).
//   - fn_         : Fonction, lambda ou functor à appeler.
// Signature attendue de fn_ :
//   bool fn_(EventType_& e)  // ou compatible via conversion
// Utilisation :
//   @code
//   // Avec une fonction libre
//   bool HandleKeyPress(NkKeyPressEvent& e) { /*...*/ return true; }
//   NK_DISPATCH_FREE(dispatcher, NkKeyPressEvent, HandleKeyPress);
//
//   // Avec un lambda
//   NK_DISPATCH_FREE(dispatcher, NkKeyPressEvent,
//       [](NkKeyPressEvent& e) {
//           // Traitement...
//           return true;
//       }
//   );
//   @endcode
// -------------------------------------------------------------------------
#define NK_DISPATCH_FREE(dispatcher_, EventType_, fn_) (dispatcher_).Dispatch<EventType_>(fn_)

	// =========================================================================
	// Section : Classe NkInputQuery (polling direct des entrées)
	// =========================================================================

	/**
	 * @brief Interface de polling direct pour interroger l'état courant des
	 *        périphériques d'entrée sans attendre les callbacks d'événements.
	 *        Délègue exactement aux membres de NkEventState pour cohérence.
	 *
	 * Architecture :
	 *   - Instance globale stateless : NkInput (déclarée inline plus bas).
	 *   - Injection de dépendance via SetEventSystem/SetGamepadSystem.
	 *   - Fallback vers dummy state si systèmes non initialisés (safe par défaut).
	 * Catégories d'entrées supportées :
	 *   - Clavier : IsKeyDown(), IsKeyRepeated(), modificateurs, lastKey...
	 *   - Souris  : Position, delta, raw delta, boutons, insideWindow...
	 *   - Manette : IsGamepadDown(), GamepadAxis(), connexion, rumble...
	 * Thread-safety :
	 *   - Lecture seule : toutes les méthodes sont const et thread-safe.
	 *   - Écriture réservée à NkEventSystem via les setters d'injection.
	 * Utilisation typique :
	 *   @code
	 *   // Dans la boucle de jeu
	 *   if (NkInput.IsKeyDown(NkKey::NK_Key_Space)) {
	 *       Player::Jump();
	 *   }
	 *
	 *   // Contrôle de caméra FPS avec mouvement brut
	 *   float yaw = -NkInput.MouseRawDeltaX() * 0.002f;
	 *   Camera::RotateYaw(yaw);
	 *
	 *   // Input manette pour joueur 0
	 *   if (NkInput.IsGamepadDown(0, NkGamepadButton::NK_GamepadButton_South)) {
	 *       Player::Fire(0);
	 *   }
	 *   @endcode
	 * Notes :
	 *   - N'attend pas les événements : état snapshot au moment de l'appel.
	 *   - Idéal pour le gameplay réactif où la latence callback est critique.
	 */
	class NkInputQuery {
		public:
			// -----------------------------------------------------------------
			// Section : Méthodes de polling clavier
			// -----------------------------------------------------------------
			// Description :
			//   Interrogation de l'état courant du clavier via NkKeyboardInputState.
			//   Toutes les méthodes sont const et noexcept pour performance.
			// -----------------------------------------------------------------

			/// @brief Dit si une touche est enfoncée en ce moment.
			/// @param key Touche à interroger.
			/// @return true tant que la touche est maintenue.
			bool IsKeyDown(NkKey key) const noexcept;

			/// @brief Dit si une touche est en répétition automatique (maintien prolongé).
			/// @param key Touche à interroger.
			/// @return true si le dernier appui de cette touche est une répétition du système.
			bool IsKeyRepeated(NkKey key) const noexcept;

			/// @brief Dit si une touche Ctrl (gauche ou droite) est enfoncée.
			/// @return true si Ctrl est maintenu.
			bool IsCtrlDown() const noexcept;

			/// @brief Dit si une touche Alt est enfoncée.
			/// @return true si Alt est maintenu.
			bool IsAltDown() const noexcept;

			/// @brief Dit si une touche Maj est enfoncée.
			/// @return true si Maj est maintenu.
			bool IsShiftDown() const noexcept;

			/// @brief Dit si une touche Super (Windows, Commande) est enfoncée.
			/// @return true si Super est maintenu.
			bool IsSuperDown() const noexcept;

			/// @brief Dernière touche reçue.
			/// @return La touche du dernier événement clavier, ou la touche inconnue si aucun n'est arrivé.
			NkKey LastKey() const noexcept;

			/// @brief Dernier scancode reçu.
			/// @return Le code physique du dernier événement clavier.
			NkScancode LastScancode() const noexcept;

			// -----------------------------------------------------------------
			// Section : Méthodes de polling souris
			// -----------------------------------------------------------------
			// Description :
			//   Interrogation de l'état courant de la souris via NkMouseInputState.
			//   Coordonnées en pixels physiques, origine en haut-gauche fenêtre.
			// -----------------------------------------------------------------

			// ⚠️ POUR *ECRIRE* LA POSITION DE LA SOURIS : cote **NKWindow** --
			//    `NkPlaceMouseInWindow(fenetre, x, y)` (coordonnees CLIENT, fenetre
			//    nommee), ou `NkWindow::SetMousePositionClient`. Il n'y a pas de
			//    setter ici, et ce n'est pas un oubli : **NKWindow depend de
			//    NKEvent**, pas l'inverse -- un setter ici inverserait le graphe de
			//    dependances. *Le graphe impose la coupe.*
			//
			//    Ajoute le 2026-09-26 : un utilisateur avait cherche la LECTURE
			//    dans NKWindow, la ou est l'ECRITURE. Le renvoi va donc dans les
			//    DEUX SENS, pour que les deux moities du geste soient nommees de
			//    chaque cote.
			/// @brief Abscisse du curseur dans la zone client de la fenêtre.
			/// @return Position en pixels, origine en haut à gauche. L'écriture de la position se fait côté NKWindow
			///         (voir le commentaire ci-dessus).
			int32 MouseX() const noexcept;

			/// @brief Ordonnée du curseur dans la zone client de la fenêtre.
			/// @return Position en pixels, origine en haut à gauche.
			int32 MouseY() const noexcept;

			// ── LE DELTA DU DERNIER EVENEMENT -- IL PERSISTE ──────────────────
			// ⚠️ IL NE SE REMET PAS A ZERO quand la souris s'arrete : il garde la
			//    valeur du dernier mouvement recu. Ce n'est pas un defaut, c'est
			//    son contrat -- et c'est la BONNE fonction quand on veut la
			//    derniere DIRECTION connue meme a l'arret (inertie, elan, relance
			//    d'un geste interrompu).
			//
			//    Pour un deplacement « de cette image, zero si rien n'a bouge »,
			//    voir `MouseDeltaThisFrameX/Y()` juste en dessous. Les deux
			//    existent et aucune ne remplace l'autre.
			/// @brief Déplacement horizontal du DERNIER événement de souris.
			/// @return Le delta en pixels ; il persiste à l'arrêt (voir le contrat ci-dessus).
			int32 MouseDeltaX() const noexcept;

			/// @brief Déplacement vertical du DERNIER événement de souris.
			/// @return Le delta en pixels ; il persiste à l'arrêt (voir le contrat ci-dessus).
			int32 MouseDeltaY() const noexcept;

			// ── LE DELTA DE CETTE IMAGE -- IL SE REMET A ZERO ─────────────────
			// Somme des mouvements recus DEPUIS LE DERNIER `NewFrame()`. Souris
			// immobile -> 0. C'est la BONNE fonction pour faire tourner une
			// camera, tirer un gizmo, faire glisser un panneau : tout ce qui doit
			// s'arreter quand la main s'arrete.
			//
			// ⚠️ ELLE DEPEND DE `NewFrame()`, ET SON OUBLI NE SE TAIT PAS : si
			//    l'application ne l'appelle jamais, ces deux fonctions rendent 0 en
			//    permanence ET le journal le dit UNE FOIS. Un delta qui resterait
			//    silencieusement perime serait exactement le piege qu'on repare
			//    ici : mieux vaut un zero franc et une ligne de journal.
			/// @brief Déplacement horizontal cumulé depuis le dernier NewFrame().
			/// @return Le delta en pixels, 0 si la souris n'a pas bougé ; toujours 0 si NewFrame() n'est jamais appelé
			///         (le journal le signale une fois).
			int32 MouseDeltaThisFrameX() const noexcept;

			/// @brief Déplacement vertical cumulé depuis le dernier NewFrame().
			/// @return Le delta en pixels, 0 si la souris n'a pas bougé ; toujours 0 si NewFrame() n'est jamais appelé
			///         (le journal le signale une fois).
			int32 MouseDeltaThisFrameY() const noexcept;

			// Ouvre une nouvelle image : remet a zero le delta d'image ci-dessus.
			// A appeler UNE FOIS par tour de boucle, avant de depiler les
			// evenements.
			/// @brief Ouvre une nouvelle image : remet à zéro le delta d'image.
			/// À appeler une fois par tour de boucle, avant de dépiler les événements.
			void NewFrame() noexcept;

			/// @brief Déplacement horizontal brut de la souris (sans accélération du système).
			/// @return Le delta brut du dernier événement.
			int32 MouseRawDeltaX() const noexcept;

			/// @brief Déplacement vertical brut de la souris (sans accélération du système).
			/// @return Le delta brut du dernier événement.
			int32 MouseRawDeltaY() const noexcept;

			/// @brief Dit si un bouton de souris est enfoncé.
			/// @param btn Bouton à interroger.
			/// @return true tant que le bouton est maintenu.
			bool IsMouseDown(NkMouseButton btn) const noexcept;

			/// @brief Dit si le bouton gauche est enfoncé.
			/// @return true tant qu'il est maintenu.
			bool IsLeftDown() const noexcept;

			/// @brief Dit si le bouton droit est enfoncé.
			/// @return true tant qu'il est maintenu.
			bool IsRightDown() const noexcept;

			/// @brief Dit si le bouton du milieu est enfoncé.
			/// @return true tant qu'il est maintenu.
			bool IsMiddleDown() const noexcept;

			/// @brief Dit si au moins un bouton de souris est enfoncé.
			/// @return true si un bouton quelconque est maintenu.
			bool IsAnyMouseDown() const noexcept;

			/// @brief Dit si le curseur est au-dessus de la fenêtre.
			/// @return true entre l'entrée et la sortie du curseur.
			bool IsMouseInside() const noexcept;

			// -----------------------------------------------------------------
			// Section : Méthodes de polling manette
			// -----------------------------------------------------------------
			// Description :
			//   Interrogation de l'état des manettes via NkGamepadSetState.
			//   Index de slot : 0 = joueur 1, 1 = joueur 2, etc.
			// -----------------------------------------------------------------

			/// @brief Dit si un bouton de manette est enfoncé.
			/// @param idx Emplacement de la manette (0 : joueur 1).
			/// @param btn Bouton à interroger.
			/// @return true tant que le bouton est maintenu ; false si l'emplacement est vide.
			bool IsGamepadDown(uint32 idx, NkGamepadButton btn) const noexcept;

			/// @brief Valeur d'un axe de manette.
			/// @param idx Emplacement de la manette (0 : joueur 1).
			/// @param ax Axe à lire.
			/// @return La valeur normalisée de l'axe ; 0 si l'emplacement est vide.
			float32 GamepadAxis(uint32 idx, NkGamepadAxis ax) const noexcept;

			/// @brief Dit si une manette occupe un emplacement.
			/// @param idx Emplacement à interroger (0 : joueur 1).
			/// @return true si une manette y est connectée.
			bool IsGamepadConnected(uint32 idx) const noexcept;

			/// @brief Fait vibrer une manette.
			/// @param idx Emplacement de la manette (0 : joueur 1).
			/// @param motorLow Intensité du moteur basse fréquence, de 0 à 1.
			/// @param motorHigh Intensité du moteur haute fréquence, de 0 à 1.
			/// @param triggerLeft Intensité de la gâchette gauche, de 0 à 1.
			/// @param triggerRight Intensité de la gâchette droite, de 0 à 1.
			/// @param durationMs Durée de la vibration, en millisecondes.
			void GamepadRumble(uint32 idx, float32 motorLow = 0.f, float32 motorHigh = 0.f, float32 triggerLeft = 0.f,
							   float32 triggerRight = 0.f, uint32 durationMs = 100) const;

			// -----------------------------------------------------------------
			// Section : Injection de dépendances (réservé à NkSystem)
			// -----------------------------------------------------------------
			// Description :
			//   Méthodes pour injecter les pointeurs vers les systèmes globaux.
			//   Appelées automatiquement par NkSystem::Initialize().
			//   Ne pas appeler manuellement sauf pour tests unitaires.
			// -----------------------------------------------------------------

			/// @brief Branche le système d'événements lu par les interrogations (réservé à l'initialisation).
			/// @param es Système d'événements, non possédé ; nul pour débrancher.
			void SetEventSystem(NkEventSystem *es) noexcept {
				mEventSystem = es;
			}

			/// @brief Branche le système des manettes lu par les interrogations (réservé à l'initialisation).
			/// @param gs Système des manettes, non possédé ; nul pour débrancher.
			void SetGamepadSystem(NkGamepadSystem *gs) noexcept {
				mGamepadSystem = gs;
			}

		private:
			const NkEventState &State() const noexcept;

			NkEventSystem *mEventSystem = nullptr;
			NkGamepadSystem *mGamepadSystem = nullptr;
	};

	// -------------------------------------------------------------------------
	// Variable globale : NkInput
	// -------------------------------------------------------------------------
	// Description :
	//   Instance globale stateless de NkInputQuery pour accès direct.
	//   Toutes les méthodes étant const, pas de risque de race condition.
	//   Initialisée inline : pas de problème d'ordre d'initialisation statique.
	// Utilisation :
	//   - Accès direct : NkInput.IsKeyDown(NkKey::NK_Key_Space)
	//   - Pas besoin d'instancier : déjà disponible partout après inclusion.
	// Notes :
	//   - Les pointeurs internes sont nullptr jusqu'à injection par NkSystem.
	//   - Fallback vers dummy state si non initialisé : retourne valeurs par défaut.
	// -------------------------------------------------------------------------
	inline NkInputQuery NkInput;

	// =========================================================================
	// Section : Système d'actions et axes nommés (NkActionManager / NkAxisManager)
	// =========================================================================

	/**
	 * @brief Classification des périphériques d'entrée pour NkInputCode.
	 *        Permet d'unifier clavier, souris et manette dans un code générique.
	 *
	 * Utilisation :
	 *   - Champ 'device' de NkInputCode pour identification du périphérique.
	 *   - Routage dans NkAxisResolver pour lecture de la valeur appropriée.
	 */
	enum class NkInputDevice : uint32 {
		NK_InputDevice_Keyboard = 0, ///< Touches du clavier (NkKey)
		NK_InputDevice_Mouse = 1, ///< Boutons de souris (NkMouseButton)
		NK_InputDevice_Mousewheel = 2, ///< Molette de souris (horizontal/vertical)
		NK_InputDevice_Gamepad = 3, ///< Boutons de manette (NkGamepadButton)
		NK_InputDevice_Gamepad_Axis = 4 ///< Axes analogiques de manette (NkGamepadAxis)
	};

	/**
	 * @brief Code d'entrée générique identifiant de manière unique une source
	 *        d'input (touche, bouton, axe) avec modificateurs optionnels.
	 *
	 * Méthodes statiques de construction :
	 *   - Key()        : Crée un code pour une touche clavier.
	 *   - Mouse()      : Crée un code pour un bouton souris.
	 *   - Wheel()      : Crée un code pour la molette (horizontal/vertical).
	 *   - Gamepad()    : Crée un code pour un bouton de manette.
	 *   - GamepadAxis(): Crée un code pour un axe de manette.
	 * Opérateurs :
	 *   - operator== / != : Comparaison pour lookup dans les maps de commandes.
	 * Utilisation :
	 *   - Clé dans les maps NkActionManager::mCommands et NkAxisManager::mCommands.
	 *   - Transport dans les callbacks NkActionSubscriber / NkAxisSubscriber.
	 */
	struct NkInputCode {
			NkInputDevice device = NkInputDevice::NK_InputDevice_Keyboard; ///< Type de périphérique (NkInputDevice).
			uint32 code = 0; ///< Code spécifique au périphérique (NkKey, NkMouseButton...).
			uint32 modifier = 0; ///< Masque de modificateurs (Ctrl, Alt, Shift, Super).

			/// @brief Égalité de deux codes d'entrée.
			/// @param o Code comparé.
			/// @return true si le périphérique, le code et les modificateurs sont les mêmes.
			bool operator==(const NkInputCode &o) const noexcept {
				return device == o.device && code == o.code && modifier == o.modifier;
			}

			/// @brief Différence de deux codes d'entrée.
			/// @param o Code comparé.
			/// @return true si le périphérique, le code ou les modificateurs diffèrent.
			bool operator!=(const NkInputCode &o) const noexcept {
				return !(*this == o);
			}

			/// @brief Fabrique le code d'une touche du clavier.
			/// @param k Touche.
			/// @param mod Masque des modificateurs exigés (0 : aucun).
			/// @return Le code d'entrée.
			static NkInputCode Key(NkKey k, uint32 mod = 0) noexcept {
				return {NkInputDevice::NK_InputDevice_Keyboard, static_cast<uint32>(k), mod};
			}

			/// @brief Fabrique le code d'un bouton de souris.
			/// @param b Bouton.
			/// @param mod Masque des modificateurs exigés (0 : aucun).
			/// @return Le code d'entrée.
			static NkInputCode Mouse(NkMouseButton b, uint32 mod = 0) noexcept {
				return {NkInputDevice::NK_InputDevice_Mouse, static_cast<uint32>(b), mod};
			}

			/// @brief Fabrique le code de la molette.
			/// @param horizontal true pour la molette horizontale, false pour la verticale.
			/// @return Le code d'entrée.
			static NkInputCode Wheel(bool horizontal = false) noexcept {
				return {NkInputDevice::NK_InputDevice_Mousewheel, horizontal ? 1u : 0u, 0};
			}

			/// @brief Fabrique le code d'un bouton de manette.
			/// @param b Bouton.
			/// @param mod Masque des modificateurs exigés (0 : aucun).
			/// @return Le code d'entrée.
			static NkInputCode Gamepad(NkGamepadButton b, uint32 mod = 0) noexcept {
				return {NkInputDevice::NK_InputDevice_Gamepad, static_cast<uint32>(b), mod};
			}

			/// @brief Fabrique le code d'un axe de manette.
			/// @param a Axe.
			/// @return Le code d'entrée.
			static NkInputCode GamepadAxis(NkGamepadAxis a) noexcept {
				return {NkInputDevice::NK_InputDevice_Gamepad_Axis, static_cast<uint32>(a), 0};
			}

			// -----------------------------------------------------------------
			// Texte <-> code, pour lire et ecrire une configuration
			// -----------------------------------------------------------------
			//
			// La forme est « appareil:entree », par exemple :
			//
			//     Key:SPACE          Key:LEFT        Key:NK_ESCAPE
			//     Mouse:LEFT         Wheel:V         Wheel:H
			//     Gamepad:SOUTH      GamepadAxis:LEFT_X
			//
			// Sans les deux points, on suppose une touche : « SPACE » vaut
			// « Key:SPACE ». C'est la forme qu'un joueur ecrira le plus souvent,
			// et lui imposer un prefixe pour rien serait une facon de lui faire
			// payer notre implementation.

			/// @brief Ecrit le code sous la forme « appareil:entree ».
			NkString ToString() const {
				switch (device) {
					case NkInputDevice::NK_InputDevice_Mouse:
						return NkString("Mouse:") + NkMouseButtonToString(static_cast<NkMouseButton>(code));
					case NkInputDevice::NK_InputDevice_Mousewheel:
						return NkString(code == 1u ? "Wheel:H" : "Wheel:V");
					case NkInputDevice::NK_InputDevice_Gamepad:
						return NkString("Gamepad:") + NkGamepadButtonCanonicalName(static_cast<NkGamepadButton>(code));
					case NkInputDevice::NK_InputDevice_Gamepad_Axis:
						return NkString("GamepadAxis:") + NkGamepadAxisCanonicalName(static_cast<NkGamepadAxis>(code));
					case NkInputDevice::NK_InputDevice_Keyboard:
					default:
						return NkString("Key:") + NkKeyToString(static_cast<NkKey>(code));
				}
			}

			/// @brief Relit un code ecrit par ToString, ou tape par un joueur.
			/// @param texte « Key:SPACE », « Gamepad:SOUTH », ou simplement « SPACE ».
			/// @param valide Recoit false si le texte ne designe rien de connu.
			/// @return Le code, ou une touche NK_UNKNOWN si le texte est invalide.
			static NkInputCode FromString(const char *text, bool *valid = nullptr) noexcept {
				if (valid != nullptr)
					*valid = false;
				NkInputCode result{};
				if (text == nullptr || *text == '\0')
					return result;

				// Couper sur les deux points, sans allouer.
				const char *separator = text;
				while (*separator != '\0' && *separator != ':')
					++separator;

				char device[16] = {0};
				const char *input = text;
				if (*separator == ':') {
					const nk_size size = static_cast<nk_size>(separator - text);
					if (size >= sizeof(device))
						return result;
					for (nk_size i = 0; i < size; ++i)
						device[i] = text[i];
					input = separator + 1;
				} else {
					device[0] = 'K';
					device[1] = 'e';
					device[2] = 'y';
				}

				if (NkInputNameEquals(device, "Mouse")) {
					const NkMouseButton b = NkMouseButtonFromString(input);
					if (b == NkMouseButton::NK_MouseButton_Unknown)
						return result;
					if (valid != nullptr)
						*valid = true;
					return Mouse(b);
				}
				if (NkInputNameEquals(device, "Wheel")) {
					const bool horizontal = NkInputNameEquals(input, "H") || NkInputNameEquals(input, "Horizontal");
					if (valid != nullptr)
						*valid = true;
					return Wheel(horizontal);
				}
				if (NkInputNameEquals(device, "Gamepad")) {
					const NkGamepadButton b = NkGamepadButtonFromString(input);
					if (b == NkGamepadButton::NK_GamepadButton_Unknown)
						return result;
					if (valid != nullptr)
						*valid = true;
					return Gamepad(b);
				}
				if (NkInputNameEquals(device, "GamepadAxis")) {
					if (valid != nullptr)
						*valid = true;
					return GamepadAxis(NkGamepadAxisFromString(input));
				}
				if (NkInputNameEquals(device, "Key")) {
					const NkKey k = NkKeyFromString(input);
					if (k == NkKey::NK_Key_Unknown)
						return result;
					if (valid != nullptr)
						*valid = true;
					return Key(k);
				}
				return result;
			}

			/// @brief Surcharge pour NkString, la forme qu'un lecteur de fichier rend.
			static NkInputCode FromString(const NkString &text, bool *valid = nullptr) noexcept {
				return FromString(text.Data(), valid);
			}
	};

	/**
	 * @brief Commande d'action nommée associant un nom logique à un NkInputCode.
	 *        Permet le rebinding dynamique des contrôles sans changer le code jeu.
	 *
	 * Constructeur :
	 *   - Prend nom, code et optionnellement repeatable (défaut: true).
	 *   - Initialise mPrivRepeatable à la même valeur que mRepeatable.
	 * Méthodes d'accès :
	 *   - GetName()              : Retourne le nom logique de l'action.
	 *   - GetCode()              : Retourne le code d'entrée physique.
	 *   - IsRepeatable()         : Retourne la configurabilité de répétition.
	 *   - IsPrivateRepeatable()  : Retourne l'état interne de répétition.
	 *   - SetPrivateRepeatable() : Modifie l'état interne (réservé au manager).
	 * Opérateurs :
	 *   - operator== / != : Comparaison basée uniquement sur le code (pour lookup).
	 * Utilisation :
	 *   - Ajout via NkActionManager::AddCommand().
	 *   - Déclenchement via NkActionManager::TriggerAction().
	 * Notes :
	 *   - mPrivRepeatable gère l'état "déjà déclenché en maintien".
	 *   - Comparaison par code uniquement : une action = un input physique.
	 */
	struct NkActionCommand {
			/// @brief Construit une commande d'action.
			/// @param name Nom de l'action déclenchée.
			/// @param code Entrée physique qui la déclenche.
			/// @param repeatable true : l'action se répète tant que l'entrée est maintenue ; false : une fois par
			///                   appui.
			NkActionCommand(NkString name, NkInputCode code, bool repeatable = true)
				: mName(traits::NkMove(name)), mCode(code), mRepeatable(repeatable), mPrivRepeatable(repeatable) {
			}

			/// @brief Nom de l'action.
			/// @return Le nom donné à la construction.
			const NkString &GetName() const noexcept {
				return mName;
			}

			/// @brief Entrée physique de la commande.
			/// @return Le code donné à la construction.
			const NkInputCode &GetCode() const noexcept {
				return mCode;
			}

			/// @brief Dit si l'action se répète pendant le maintien.
			/// @return Le réglage donné à la construction.
			bool IsRepeatable() const noexcept {
				return mRepeatable;
			}

			/// @brief État interne de répétition (déjà déclenchée pendant ce maintien ou non).
			/// @return false quand l'action ne doit plus se déclencher avant le relâchement.
			bool IsPrivateRepeatable() const noexcept {
				return mPrivRepeatable;
			}

			/// @brief Modifie l'état interne de répétition (réservé au gestionnaire d'actions).
			/// @param v Nouvel état.
			void SetPrivateRepeatable(bool v) noexcept {
				mPrivRepeatable = v;
			}

			/// @brief Égalité de deux commandes.
			/// @param o Commande comparée.
			/// @return true si les deux portent le même code d'entrée (le nom ne compte pas).
			bool operator==(const NkActionCommand &o) const noexcept {
				return mCode == o.mCode;
			}

			/// @brief Différence de deux commandes.
			/// @param o Commande comparée.
			/// @return true si les codes d'entrée diffèrent.
			bool operator!=(const NkActionCommand &o) const noexcept {
				return !(*this == o);
			}

		private:
			NkString mName; ///< Nom logique de l'action (ex: "Jump", "Fire").
			NkInputCode mCode; ///< Code d'entrée physique associé (NkInputCode).
			bool mRepeatable = true; ///< Si true, l'action peut se répéter en maintien.
			bool mPrivRepeatable = true; ///< Flag interne pour gestion de l'état de répétition.

			friend class NkActionManager;
	};

	/**
	 * @brief Signature des callbacks pour les actions nommées.
	 *        Appelé lorsqu'une action est déclenchée ou relâchée.
	 *
	 * Paramètres du callback :
	 *   - actionName : Nom logique de l'action déclenchée.
	 *   - code       : Code d'entrée physique ayant déclenché l'action.
	 *   - isPressed  : true = pression, false = relâchement.
	 *   - isRepeat   : true = événement de répétition (maintien), false = initial.
	 * Utilisation :
	 *   - Enregistré via NkActionManager::CreateAction().
	 *   - Appelé par NkActionManager::FireAction() lors du déclenchement.
	 * Exemple :
	 *   @code
	 *   manager.CreateAction("Jump", [](
	 *       const NkString& name,
	 *       const NkInputCode& code,
	 *       bool isPressed,
	 *       bool isRepeat
	 *   ) {
	 *       if (isPressed && !isRepeat) {
	 *           Player::Jump();  // Saut uniquement au premier appui
	 *       }
	 *   });
	 *   @endcode
	 */
	using NkActionSubscriber = NkFunction<void(const NkString &, const NkInputCode &, bool, bool)>;

	/**
	 * @brief Commande d'axe nommée associant un nom logique à un NkInputCode
	 *        avec paramètres de transformation (scale, deadzone via minInterval).
	 *
	 * Constructeur :
	 *   - Prend nom, code, scale (défaut: 1.0) et minInterval (défaut: 0.0).
	 * Méthodes d'accès :
	 *   - GetName()        : Retourne le nom logique de l'axe.
	 *   - GetCode()        : Retourne le code d'entrée physique.
	 *   - GetScale()       : Retourne le facteur de scale configuré.
	 *   - GetMinInterval() : Retourne le seuil minimal de déclenchement.
	 * Opérateurs :
	 *   - operator== / != : Comparaison basée uniquement sur le code.
	 * Utilisation :
	 *   - Ajout via NkAxisManager::AddCommand().
	 *   - Évaluation via NkAxisManager::UpdateAxes() avec resolver.
	 * Notes :
	 *   - minInterval agit comme deadzone : |value*scale| < minInterval → ignoré.
	 *   - Scale appliqué avant le seuil : permet d'amplifier ou réduire la sensibilité.
	 * ── LA RAMPE : `sensitivity` et `gravity`, ajoutees le 26/09 ──────────────
	 *
	 * LE DEFAUT QU'ELLES CORRIGENT. Une touche est BINAIRE : le resolveur clavier
	 * rend 1 ou 0. Multiplie par `scale`, un axe passait donc de 0 a `scale` EN UN
	 * SEUL PAS : `scale = -100` donnait 0 puis -100, sans aucune valeur entre les
	 * deux. Rodolf l'a constate le 26/09 : « ca quitte de 0 directement a -100 au
	 * lieu de 0, -1, ... jusqu'a -100 ».
	 *
	 * Le calcul n'etait pas faux : la progression n'existait simplement pas.
	 *
	 *   - `sensitivity` : vitesse de montee VERS la cible, en FRACTION DE LA
	 *     COURSE PAR SECONDE. 3.0 traverse toute la course en un tiers de seconde.
	 *   - `gravity`     : vitesse de RETOUR vers zero quand rien n'est enfonce,
	 *     dans la meme unite.
	 *
	 * ⚠️ L'UNITE EST UNE FRACTION DE COURSE, PAS DES UNITES PAR SECONDE. Le
	 *    lissage travaille sur la valeur NORMALISEE, puis `scale` la convertit. Un
	 *    meme `sensitivity = 3` se comporte donc pareil pour un axe a -1 et pour un
	 *    axe a -100. L'autre unite obligerait a re-regler la rampe chaque fois
	 *    qu'on touche a `scale` : un couplage qui se paye plus tard.
	 *
	 * ⚠️ ZERO VEUT DIRE « INSTANTANE », ET C'EST LE DEFAUT. Un code ecrit avant le
	 *    26/09 garde donc EXACTEMENT son comportement, y compris s'il appelle la
	 *    surcharge a `dt`. Rien de ce qui existe ne change de conduite sans qu'on
	 *    l'ait demande.
	 */
	struct NkAxisCommand {
			/// @brief Construit une commande d'axe.
			/// @param name Nom de l'axe alimenté.
			/// @param code Entrée physique lue.
			/// @param scale Facteur appliqué à la valeur lue (signé : -1 inverse le sens).
			/// @param minInterval Seuil : une valeur dont le module, une fois mise à l'échelle, est plus petite est
			///                    ignorée.
			/// @param sensitivity Vitesse de montée vers la cible, en fraction de la course par seconde (0 :
			///                    instantané).
			/// @param gravity Vitesse de retour vers zéro, dans la même unité (0 : instantané).
			NkAxisCommand(NkString name, NkInputCode code, float scale = 1.f, float minInterval = 0.f,
						  float sensitivity = 0.f, float gravity = 0.f)
				: mName(traits::NkMove(name)), mCode(code), mScale(scale), mMinInterval(minInterval),
				  mSensitivity(sensitivity), mGravity(gravity) {
			}

			/// @brief Nom de l'axe.
			/// @return Le nom donné à la construction.
			const NkString &GetName() const noexcept {
				return mName;
			}

			/// @brief Entrée physique de la commande.
			/// @return Le code donné à la construction.
			const NkInputCode &GetCode() const noexcept {
				return mCode;
			}

			/// @brief Facteur d'échelle de la commande.
			/// @return L'échelle donnée à la construction.
			float GetScale() const noexcept {
				return mScale;
			}

			/// @brief Seuil en dessous duquel la valeur est ignorée.
			/// @return Le seuil donné à la construction.
			float GetMinInterval() const noexcept {
				return mMinInterval;
			}

			/// @brief Vitesse de montee vers la cible, en fraction de course par
			///        seconde. 0 = instantane (comportement d'avant le 26/09).
			float GetSensitivity() const noexcept {
				return mSensitivity;
			}

			/// @brief Vitesse de retour vers zero, meme unite. 0 = instantane.
			float GetGravity() const noexcept {
				return mGravity;
			}

			/// @brief Égalité de deux commandes.
			/// @param o Commande comparée.
			/// @return true si les deux portent le même code d'entrée.
			bool operator==(const NkAxisCommand &o) const noexcept {
				return mCode == o.mCode;
			}

			/// @brief Différence de deux commandes.
			/// @param o Commande comparée.
			/// @return true si les codes d'entrée diffèrent.
			bool operator!=(const NkAxisCommand &o) const noexcept {
				return !(*this == o);
			}

		private:
			NkString mName; ///< Nom logique de l'axe (ex: "MoveHorizontal", "LookY").
			NkInputCode mCode; ///< Code d'entrée physique associé (NkInputCode).
			float mScale = 1.f; ///< Facteur de multiplication appliqué à la valeur brute.
			float mMinInterval = 0.f; ///< Seuil minimal absolu pour déclencher le callback.
			float mSensitivity = 0.f;
			float mGravity = 0.f;
	};

	/**
	 * @brief Signature des callbacks pour les axes nommés.
	 *        Appelé à chaque frame lors de UpdateAxes() si seuil dépassé.
	 *
	 * Paramètres du callback :
	 *   - axisName : Nom logique de l'axe évalué.
	 *   - code     : Code d'entrée physique source de la valeur.
	 *   - value    : Valeur finale après application du scale et seuil.
	 * Utilisation :
	 *   - Enregistré via NkAxisManager::CreateAxis().
	 *   - Appelé par NkAxisManager::FireAxis() lors de l'évaluation.
	 * Exemple :
	 *   @code
	 *   manager.CreateAxis("MoveHorizontal", [](
	 *       const NkString& name,
	 *       const NkInputCode& code,
	 *       float value
	 *   ) {
	 *       Player::SetHorizontalInput(value);  // value ∈ [-1, +1] après transformations
	 *   });
	 *   @endcode
	 * Notes :
	 *   - Appelé même si value = 0, tant que |value| >= minInterval.
	 *   - Fréquence d'appel : chaque frame via UpdateAxes(), pas événementiel.
	 */
	using NkAxisSubscriber = NkFunction<void(const NkString &, const NkInputCode &, float)>;

	/**
	 * @brief Gestionnaire d'actions nommées permettant le mapping dynamique
	 *        entre inputs physiques et actions logiques du jeu.
	 *
	 * Responsabilités :
	 *   - Enregistrement des actions avec leurs handlers (CreateAction).
	 *   - Association d'inputs physiques aux actions (AddCommand).
	 *   - Déclenchement des handlers quand un input correspond (TriggerAction).
	 *   - Gestion de la répétition pour les inputs maintenus.
	 * Structures internes :
	 *   - mActions  : Map nom → handler (NkActionSubscriber) pour dispatch.
	 *   - mCommands : Map nom → liste de NkActionCommand pour lookup inverse.
	 * Méthodes publiques :
	 *   - CreateAction()  : Enregistre un handler pour une action nommée.
	 *   - AddCommand()    : Associe un input physique à une action.
	 *   - RemoveAction()  : Supprime une action et ses commandes associées.
	 *   - RemoveCommand() : Dissocie un input physique d'une action.
	 *   - TriggerAction() : Appelé par le dispatcher quand un input arrive.
	 *   - GetActionCount()/GetCommandCount() : Métriques pour debugging.
	 * Thread-safety :
	 *   - Non thread-safe par défaut. Synchronisation externe requise.
	 *   - TriggerAction() typiquement appelé depuis le thread principal.
	 * Utilisation typique :
	 *   @code
	 *   NkActionManager actionMgr;
	 *
	 *   // Enregistrement de l'action "Jump"
	 *   actionMgr.CreateAction("Jump", [](
	 *       const NkString& name,
	 *       const NkInputCode& code,
	 *       bool isPressed,
	 *       bool isRepeat
	 *   ) {
	 *       if (isPressed && !isRepeat) {
	 *           Player::Jump();
	 *       }
	 *   });
	 *
	 *   // Association de la touche Espace à "Jump"
	 *   actionMgr.AddCommand(NkActionCommand(
	 *       "Jump",
	 *       NkInputCode::Key(NkKey::NK_Key_Space)
	 *   ));
	 *
	 *   // Dans la boucle d'événements :
	 *   // NkEventDispatcher dispatcher(ev);
	 *   // NK_DISPATCH(dispatcher, NkKeyPressEvent, [this, &actionMgr](NkKeyPressEvent& e) {
	 *   //     actionMgr.TriggerAction(NkInputCode::Key(e.GetKey()), true);
	 *   //     return false;
	 *   // });
	 *   @endcode
	 */
	class NkActionManager {
		public:
			/// @brief Oublie toutes les actions et toutes leurs commandes.
			///
			/// Sert au changement de scene ou de niveau : on vide, puis on
			/// recharge les commandes de la scene suivante. Sans cela il
			/// faudrait retirer les actions une par une en connaissant leurs
			/// noms, ce qui oblige a tenir une liste a cote de la liste.
			void Clear() noexcept;

			/// @brief Parcourt toutes les commandes, pour les ecrire ou les afficher.
			/// @param visiteur Appele avec (nom de l'action, commande).
			template <typename Visitor> void ForEachCommand(Visitor &&visitor) const {
				mCommands.ForEach([&](const NkString &name, const NkVector<NkActionCommand> &cmds) {
					for (const auto &cmd : cmds)
						visitor(name, cmd);
				});
			}

			/// @brief Crée une action et lui attache son abonné.
			/// @param name Nom de l'action.
			/// @param handler Fonction appelée à chaque déclenchement.
			void CreateAction(const NkString &name, NkActionSubscriber handler);

			/// @brief Associe une entrée physique à une action.
			/// @param cmd Commande à ajouter ; son nom désigne l'action.
			void AddCommand(const NkActionCommand &cmd);

			/// @brief Retire une action et toutes ses commandes.
			/// @param name Nom de l'action.
			void RemoveAction(const NkString &name);

			/// @brief Retire une commande.
			/// @param cmd Commande à retirer (reconnue par son code d'entrée).
			void RemoveCommand(const NkActionCommand &cmd);

			/// @brief Déclenche les actions liées à une entrée.
			/// @param code Entrée qui vient de changer d'état.
			/// @param isPressed true à l'appui, false au relâchement.
			void TriggerAction(const NkInputCode &code, bool isPressed);

			/// @brief Nombre d'actions créées.
			/// @return Le nombre d'actions.
			uint64 GetActionCount() const noexcept {
				return mActions.Size();
			}

			/// @brief Nombre total de commandes, toutes actions confondues.
			/// @return Le nombre de commandes.
			uint64 GetCommandCount() const noexcept;

			/// @brief Nombre de commandes d'une action.
			/// @param name Nom de l'action.
			/// @return Le nombre de commandes ; 0 si l'action n'existe pas.
			uint64 GetCommandCount(const NkString &name) const noexcept;

		private:
			void FireAction(const NkString &name, const NkInputCode &code, bool isPressed, NkActionCommand &cmd);

			NkUnorderedMap<NkString, NkActionSubscriber> mActions;
			NkUnorderedMap<NkString, NkVector<NkActionCommand>> mCommands;
	};

	/**
	 * @brief Callback de résolution de valeur pour les axes nommés.
	 *        Convertit un (device, code) en valeur float lue depuis l'état d'entrée.
	 *
	 * Signature :
	 *   float resolver(NkInputDevice device, uint32 code)
	 * Utilisation :
	 *   - Passé à NkAxisManager::UpdateAxes() pour évaluation des axes.
	 *   - Implémenté typiquement via switch sur device + polling NkInput.
	 * Exemple d'implémentation :
	 *   @code
	 *   NkAxisResolver resolver = [](NkInputDevice dev, uint32 code) -> float {
	 *       switch (dev) {
	 *           case NkInputDevice::NK_InputDevice_Keyboard:
	 *               return NkInput.IsKeyDown(static_cast<NkKey>(code)) ? 1.f : 0.f;
	 *           case NkInputDevice::NK_InputDevice_Gamepad_Axis:
	 *               return NkInput.GamepadAxis(0, static_cast<NkGamepadAxis>(code));
	 *           default:
	 *               return 0.f;
	 *       }
	 *   };
	 *   axisManager.UpdateAxes(resolver);
	 *   @endcode
	 * Notes :
	 *   - Doit être noexcept et rapide : appelé pour chaque axe à chaque frame.
	 *   - Peut capturer des contextes externes via lambda si nécessaire.
	 *
	 * @param device Type de périphérique source (NkInputDevice).
	 * @param code Code spécifique au périphérique (NkKey, NkGamepadAxis...).
	 * @return Valeur float normalisée typiquement dans [-1, +1] ou [0, +1].
	 *         0.0 si l'input n'est pas actif ou non reconnu.
	 */
	using NkAxisResolver = NkFunction<float(NkInputDevice, uint32)>;

	/**
	 * @brief Gestionnaire d'axes nommés permettant le mapping dynamique
	 *        entre inputs analogiques physiques et axes logiques du jeu.
	 *
	 * Responsabilités :
	 *   - Enregistrement des axes avec leurs handlers (CreateAxis).
	 *   - Association d'inputs physiques aux axes avec transformations (AddCommand).
	 *   - Évaluation périodique des valeurs via resolver (UpdateAxes).
	 *   - Application de scale et deadzone (via minInterval) avant dispatch.
	 * Structures internes :
	 *   - mAxes     : Map nom → handler (NkAxisSubscriber) pour dispatch.
	 *   - mCommands : Map nom → liste de NkAxisCommand pour évaluation.
	 * Méthodes publiques :
	 *   - CreateAxis()  : Enregistre un handler pour un axe nommé.
	 *   - AddCommand()  : Associe un input physique à un axe avec paramètres.
	 *   - RemoveAxis()  : Supprime un axe et ses commandes associées.
	 *   - RemoveCommand(): Dissocie un input physique d'un axe.
	 *   - UpdateAxes()  : Évalue tous les axes via resolver et déclenche handlers.
	 *   - GetAxisCount()/GetCommandCount() : Métriques pour debugging.
	 * Cycle d'évaluation :
	 *   1. UpdateAxes(resolver) appelé chaque frame (typiquement dans Update()).
	 *   2. Pour chaque commande : valeur = resolver(device, code) * scale.
	 *   3. Si |valeur| >= minInterval : FireAxis() appelle le handler.
	 *   4. Handler reçoit (nom, code, valeur) pour traitement applicatif.
	 * Thread-safety :
	 *   - Non thread-safe par défaut. Synchronisation externe requise.
	 *   - UpdateAxes() typiquement appelé depuis le thread principal.
	 * Utilisation typique :
	 *   @code
	 *   NkAxisManager axisMgr;
	 *
	 *   // Enregistrement de l'axe "MoveHorizontal"
	 *   axisMgr.CreateAxis("MoveHorizontal", [](
	 *       const NkString& name,
	 *       const NkInputCode& code,
	 *       float value
	 *   ) {
	 *       Player::SetHorizontalInput(value);
	 *   });
	 *
	 *   // Association du stick gauche X de la manette 0
	 *   axisMgr.AddCommand(NkAxisCommand(
	 *       "MoveHorizontal",
	 *       NkInputCode::GamepadAxis(NkGamepadAxis::NK_GamepadAxis_LX),
	 *       1.2f,   // scale: +20% de sensibilité
	 *       0.1f    // minInterval: deadzone de 10%
	 *   ));
	 *
	 *   // Dans la boucle de jeu :
	 *   axisMgr.UpdateAxes([](NkInputDevice dev, uint32 code) -> float {
	 *       if (dev == NkInputDevice::NK_InputDevice_Gamepad_Axis) {
	 *           return NkInput.GamepadAxis(0, static_cast<NkGamepadAxis>(code));
	 *       }
	 *       return 0.f;
	 *   });
	 *   @endcode
	 */
	class NkAxisManager {
		public:
			/// @brief Oublie tous les axes et toutes leurs commandes.
			/// @see NkActionManager::Clear
			void Clear() noexcept;

			/// @brief Parcourt toutes les commandes, pour les ecrire ou les afficher.
			template <typename Visitor> void ForEachCommand(Visitor &&visitor) const {
				mCommands.ForEach([&](const NkString &name, const NkVector<NkAxisCommand> &cmds) {
					for (const auto &cmd : cmds)
						visitor(name, cmd);
				});
			}

			/// @brief Crée un axe et lui attache son abonné.
			/// @param name Nom de l'axe.
			/// @param handler Fonction appelée avec la valeur de l'axe.
			void CreateAxis(const NkString &name, NkAxisSubscriber handler);

			/// @brief Associe une entrée physique à un axe.
			/// @param cmd Commande à ajouter ; son nom désigne l'axe.
			void AddCommand(const NkAxisCommand &cmd);

			/// @brief Retire un axe, ses commandes et l'état de sa rampe.
			/// @param name Nom de l'axe.
			void RemoveAxis(const NkString &name);

			/// @brief Retire une commande.
			/// @param cmd Commande à retirer (reconnue par son code d'entrée).
			void RemoveCommand(const NkAxisCommand &cmd);

			/// @brief Evalue les axes SANS lissage : une touche donne tout de
			///        suite `scale`. C'est le comportement historique, et il reste
			///        le bon pour un deplacement a la case pres.
			/// @see UpdateAxes(const NkAxisResolver &, float) pour la rampe.
			void UpdateAxes(const NkAxisResolver &resolver);

			// ── LA SURCHARGE QUI RAMPE : ajoutee le 26/09 ─────────────────────
			//
			// Fait tendre chaque axe vers sa cible au lieu d'y sauter, a la vitesse
			// que `sensitivity` / `gravity` portent sur chaque commande.
			//
			// ⚠️ `dt` VIENT DE L'APPELANT, ET CE N'EST PAS UNE COMMODITE. Sans lui,
			//    la rampe avancerait d'un pas PAR IMAGE : le meme axe monterait
			//    deux fois plus vite sur une machine qui rend deux fois plus
			//    d'images. C'est le genre de dependance cachee qu'on ne retrouve
			//    plus une fois le jeu ecrit par-dessus.
			//
			// ⚠️ CETTE SURCHARGE GARDE UN ETAT PAR AXE. Deux consequences : elle
			//    veut etre appelee une fois par tour de boucle (pas deux), et
			//    `Clear()` / `RemoveAxis()` oublient cet etat avec le reste.
			//
			// @param dt Secondes ecoulees depuis l'appel precedent. Une valeur
			//           negative ou non finie est traitee comme 0 : la rampe ne
			//           bouge pas, plutot que de partir en arriere.
			/// @brief Met à jour les axes en les faisant tendre vers leur cible (rampe).
			/// À appeler une fois par tour de boucle : la surcharge garde un état par axe.
			/// @param resolver Fonction qui rend la valeur courante d'une entrée.
			/// @param dt Secondes écoulées depuis l'appel précédent ; une valeur négative ou non finie vaut 0.
			void UpdateAxes(const NkAxisResolver &resolver, float dt);

			/// @brief Valeur courante d'un axe lissé, ou 0 s'il n'a jamais été
			///        évalué. Utile pour un affichage de diagnostic.
			float GetAxisValue(const NkString &name) const noexcept;

			/// @brief Nombre d'axes créés.
			/// @return Le nombre d'axes.
			uint64 GetAxisCount() const noexcept {
				return mAxes.Size();
			}

			/// @brief Nombre total de commandes, tous axes confondus.
			/// @return Le nombre de commandes.
			uint64 GetCommandCount() const noexcept;

			/// @brief Nombre de commandes d'un axe.
			/// @param name Nom de l'axe.
			/// @return Le nombre de commandes ; 0 si l'axe n'existe pas.
			uint64 GetCommandCount(const NkString &name) const noexcept;

		private:
			void FireAxis(const NkString &name, const NkAxisCommand &cmd, float value);

			NkUnorderedMap<NkString, NkAxisSubscriber> mAxes;
			NkUnorderedMap<NkString, NkVector<NkAxisCommand>> mCommands;

			// Valeur NORMALISEE courante de chaque axe lisse, dans [-1, +1].
			// Elle n'existe que pour la surcharge a `dt` ; la version sans `dt`
			// ne la lit ni ne l'ecrit, et les deux peuvent donc cohabiter.
			NkUnorderedMap<NkString, float> mCurrent;
	};

// =========================================================================
// Section : Macros de commodité pour les subscribers d'actions/axes
// =========================================================================

// -------------------------------------------------------------------------
// Macro : NK_ACTION_SUBSCRIBER
// -------------------------------------------------------------------------
// Description :
//   Macro simplifiant l'enregistrement d'un handler member function
//   pour une action nommée via NkActionManager::CreateAction.
// Paramètre :
//   - method_ : Nom de la member function à appeler.
// Signature attendue de method_ :
//   void method_(
//       const NkString& actionName,
//       const NkInputCode& code,
//       bool isPressed,
//       bool isRepeat
//   )
// Expansion :
//   Crée un lambda capturant 'this' qui délègue à la méthode spécifiée.
// Utilisation :
//   @code
//   class PlayerController {
//   public:
//       void Initialize(NkActionManager& mgr) {
//           mgr.CreateAction("Jump", NK_ACTION_SUBSCRIBER(OnJumpAction));
//       }
//
//   private:
//       void OnJumpAction(
//           const NkString& name,
//           const NkInputCode& code,
//           bool isPressed,
//           bool isRepeat
//       ) {
//           if (isPressed && !isRepeat) {
//               Jump();
//           }
//       }
//   };
//   @endcode
// -------------------------------------------------------------------------
#define NK_ACTION_SUBSCRIBER(method_)                                                                                  \
	[this](const NkString &n_, const NkInputCode &c_, bool p_, bool r_) { this->method_(n_, c_, p_, r_); }

// -------------------------------------------------------------------------
// Macro : NK_AXIS_SUBSCRIBER
// -------------------------------------------------------------------------
// Description :
//   Macro simplifiant l'enregistrement d'un handler member function
//   pour un axe nommé via NkAxisManager::CreateAxis.
// Paramètre :
//   - method_ : Nom de la member function à appeler.
// Signature attendue de method_ :
//   void method_(
//       const NkString& axisName,
//       const NkInputCode& code,
//       float value
//   )
// Expansion :
//   Crée un lambda capturant 'this' qui délègue à la méthode spécifiée.
// Utilisation :
//   @code
//   class CameraController {
//   public:
//       void Initialize(NkAxisManager& mgr) {
//           mgr.CreateAxis("LookY", NK_AXIS_SUBSCRIBER(OnLookYAxis));
//       }
//
//   private:
//       void OnLookYAxis(
//           const NkString& name,
//           const NkInputCode& code,
//           float value
//       ) {
//           RotatePitch(-value * 0.002f);  // value ∈ [-1, +1]
//       }
//   };
//   @endcode
// -------------------------------------------------------------------------
#define NK_AXIS_SUBSCRIBER(method_)                                                                                    \
	[this](const NkString &n_, const NkInputCode &c_, float v_) { this->method_(n_, c_, v_); }

	// =========================================================================
	// Section : commandes en TEXTE
	// =========================================================================
	//
	// POURQUOI DU TEXTE ET PAS UN FICHIER
	//   NKEvent ne lit aucun fichier, et ne doit pas commencer. Il recoit un
	//   contenu deja en memoire, comme le font les bibliotheques qui savent
	//   charger « depuis la memoire ». L'application reste alors libre : elle lit
	//   un fichier avec NKFileSystem, ou elle recoit le texte du reseau, ou elle
	//   convertit son propre format vers celui-ci. Aucune dependance ajoutee, et
	//   aucun format impose au dela de ces quelques lignes.
	//
	// LE FORMAT, une association par ligne
	//
	//     # les lignes vides et celles qui commencent par # sont ignorees
	//     action Sauter   Key:SPACE     once
	//     action Sauter   Gamepad:SOUTH once
	//     action Tirer    Mouse:LEFT
	//     axis   Horizontal Key:RIGHT    1
	//     axis   Horizontal Key:LEFT    -1
	//     axis   Horizontal GamepadAxis:LEFT_X 1
	//
	//   `action <nom> <code> [once|repeat]`  : `repeat` par defaut, comme l'API.
	//   `axis   <nom> <code> <echelle>`      : l'echelle est un nombre signe.
	//
	//   Le nom d'une action ou d'un axe doit avoir ete cree AVANT le chargement,
	//   par CreateAction ou CreateAxis : c'est le code du jeu qui decide ce qui
	//   existe, le fichier ne decide que des touches. Une ligne qui nomme une
	//   action inconnue est signalee, pas inventee.

	/// @brief Ce qu'un chargement a fait, et ce qu'il a refuse.
	struct NkBindingsReport {
			uint32 applied = 0;		   ///< associations posees
			NkVector<NkString> errors; ///< une par ligne refusee, avec son numero

			/// @brief Dit si le chargement s'est fait sans refus.
			/// @return true si aucune ligne n'a été refusée.
			bool Ok() const noexcept {
				return errors.Empty();
			}
	};

	/// @brief Pose des commandes decrites par du texte.
	/// @param texte Le contenu, dans le format ci-dessus.
	/// @param actions Gestionnaire d'actions, dont les noms existent deja.
	/// @param axes Gestionnaire d'axes, dont les noms existent deja.
	/// @return Le compte des associations posees et la liste des refus.
	/// @note Rien n'est efface : appelez Clear() avant si vous rechargez tout.

	/// @brief Ecrit les commandes actuelles dans le format ci-dessus.
	/// @note L'aller-retour avec NkLoadBindings ne perd rien.
	// =========================================================================
	// Commandes en TEXTE : lecture et ecriture
	// =========================================================================

	namespace detail {

		/// @brief Decoupe une ligne en mots, sur espaces et tabulations.
		/// @return Le nombre de mots trouves, au plus `capacite`.
		inline uint32 NkSplitWords(const NkString &line, NkString *words, uint32 capacity) {
			uint32 count = 0;
			const char *p = line.Data();
			if (p == nullptr)
				return 0;
			while (*p != '\0' && count < capacity) {
				while (*p == ' ' || *p == '\t' || *p == '\r')
					++p;
				if (*p == '\0')
					break;
				const char *start = p;
				while (*p != '\0' && *p != ' ' && *p != '\t' && *p != '\r')
					++p;
				words[count] = NkString(start, static_cast<nk_size>(p - start));
				++count;
			}
			return count;
		}

		/// @brief Lit un nombre signe simple, sans notation exponentielle.
		inline bool NkReadNumber(const NkString &text, float &output) {
			const char *p = text.Data();
			if (p == nullptr || *p == '\0')
				return false;
			float sign = 1.f;
			if (*p == '+' || *p == '-') {
				if (*p == '-')
					sign = -1.f;
				++p;
			}
			bool atLeastOneDigit = false;
			float integer = 0.f;
			while (*p >= '0' && *p <= '9') {
				integer = integer * 10.f + static_cast<float>(*p - '0');
				++p;
				atLeastOneDigit = true;
			}
			if (*p == '.' || *p == ',') {
				++p;
				float weight = 0.1f;
				while (*p >= '0' && *p <= '9') {
					integer += static_cast<float>(*p - '0') * weight;
					weight *= 0.1f;
					++p;
					atLeastOneDigit = true;
				}
			}
			if (!atLeastOneDigit || *p != '\0')
				return false;
			output = sign * integer;
			return true;
		}

	} // namespace detail

	/// @brief Charge des associations de touches depuis un texte (format décrit ci-dessus).
	/// @param text Texte à lire, une association par ligne.
	/// @param actions Gestionnaire d'actions ; les actions nommées doivent déjà exister.
	/// @param axes Gestionnaire d'axes ; les axes nommés doivent déjà exister.
	/// @return Le compte des associations posées et une erreur par ligne refusée.
	inline NkBindingsReport NkLoadBindings(const NkString &text, NkActionManager &actions, NkAxisManager &axes) {
		NkBindingsReport report;

		const char *p = text.Data();
		if (p == nullptr)
			return report;

		uint32 number = 0;
		while (*p != '\0') {
			const char *start = p;
			while (*p != '\0' && *p != '\n')
				++p;
			const NkString line(start, static_cast<nk_size>(p - start));
			if (*p == '\n')
				++p;
			++number;

			NkString words[4];
			const uint32 count = detail::NkSplitWords(line, words, 4);
			if (count == 0)
				continue; // ligne vide
			if (words[0].Data() != nullptr && words[0].Data()[0] == '#')
				continue; // commentaire

			if (count < 3) {
				report.errors.PushBack(NkString::Fmt("ligne {0} : il faut au moins « type nom code »", number));
				continue;
			}

			bool validCode = false;
			const NkInputCode code = NkInputCode::FromString(words[2], &validCode);
			if (!validCode) {
				report.errors.PushBack(NkString::Fmt("ligne {0} : entree inconnue « {1} »", number, words[2]));
				continue;
			}

			if (NkInputNameEquals(words[0].Data(), "action")) {
				bool repeatable = true;
				if (count >= 4) {
					if (NkInputNameEquals(words[3].Data(), "once"))
						repeatable = false;
					else if (!NkInputNameEquals(words[3].Data(), "repeat")) {
						report.errors.PushBack(
							NkString::Fmt("ligne {0} : attendu « once » ou « repeat », lu « {1} »", number, words[3]));
						continue;
					}
				}
				const uint64 before = actions.GetCommandCount(words[1]);
				actions.AddCommand(NkActionCommand(words[1], code, repeatable));
				if (actions.GetCommandCount(words[1]) == before) {
					report.errors.PushBack(NkString::Fmt(
						"ligne {0} : action « {1} » inconnue, creez-la avant de charger", number, words[1]));
					continue;
				}
				++report.applied;
			} else if (NkInputNameEquals(words[0].Data(), "axis")) {
				if (count < 4) {
					report.errors.PushBack(NkString::Fmt("ligne {0} : un axe demande une echelle", number));
					continue;
				}
				float scale = 0.f;
				if (!detail::NkReadNumber(words[3], scale)) {
					report.errors.PushBack(NkString::Fmt("ligne {0} : echelle illisible « {1} »", number, words[3]));
					continue;
				}
				const uint64 before = axes.GetCommandCount(words[1]);
				axes.AddCommand(NkAxisCommand(words[1], code, scale));
				if (axes.GetCommandCount(words[1]) == before) {
					report.errors.PushBack(
						NkString::Fmt("ligne {0} : axe « {1} » inconnu, creez-le avant de charger", number, words[1]));
					continue;
				}
				++report.applied;
			} else {
				report.errors.PushBack(
					NkString::Fmt("ligne {0} : attendu « action » ou « axis », lu « {1} »", number, words[0]));
			}
		}

		return report;
	}

	/// @brief Écrit les associations de touches dans le format lu par NkLoadBindings.
	/// @param actions Gestionnaire d'actions à écrire.
	/// @param axes Gestionnaire d'axes à écrire.
	/// @return Le texte, une association par ligne.
	inline NkString NkSaveBindings(const NkActionManager &actions, const NkAxisManager &axes) {
		NkString output = "# Commandes, ecrites par NkSaveBindings.\n"
						  "# action <nom> <code> [once|repeat]\n"
						  "# axis   <nom> <code> <echelle>\n";

		actions.ForEachCommand([&](const NkString &name, const NkActionCommand &cmd) {
			output += NkString::Fmt("action {0} {1} {2}\n", name, cmd.GetCode().ToString(),
									cmd.IsRepeatable() ? "repeat" : "once");
		});
		axes.ForEachCommand([&](const NkString &name, const NkAxisCommand &cmd) {
			output += NkString::Fmt("axis {0} {1} {2}\n", name, cmd.GetCode().ToString(), cmd.GetScale());
		});
		return output;
	}

} // namespace nkentseu

#endif // NKENTSEU_EVENT_NKEVENTDISPATCHER_H

// =============================================================================
// Section : Exemples d'utilisation (à titre informatif - en commentaire)
// =============================================================================

/*
// -----------------------------------------------------------------------------
// Exemple 1 : Routage d'événements avec NkEventDispatcher
// -----------------------------------------------------------------------------
class GameInputHandler {
public:
	void OnEvent(NkEvent* ev) {
		NkEventDispatcher dispatcher(ev);

		// Routage des événements clavier
		NK_DISPATCH(dispatcher, NkKeyPressEvent, OnKeyPress);
		NK_DISPATCH(dispatcher, NkKeyReleaseEvent, OnKeyRelease);

		// Routage des événements souris
		NK_DISPATCH(dispatcher, NkMouseButtonEvent, OnMouseButton);
		NK_DISPATCH(dispatcher, NkMouseMoveEvent, OnMouseMove);

		// Routage des événements manette
		NK_DISPATCH(dispatcher, NkGamepadButtonPressEvent, OnGamepadButtonPress);
		NK_DISPATCH(dispatcher, NkGamepadAxisEvent, OnGamepadAxis);
	}

private:
	bool OnKeyPress(NkKeyPressEvent& e) {
		if (e.GetKey() == NkKey::NK_Key_Escape) {
			// UIManager::TogglePause();
			return true;  // Consommé : ne pas propager
		}
		return false;  // Non consommé : propagation continue
	}

	bool OnKeyRelease(NkKeyReleaseEvent& e) {
		// Traitement au relâchement si nécessaire
		return false;
	}

	bool OnMouseButton(NkMouseButtonEvent& e) {
		if (e.GetButton() == NkMouseButton::NK_MouseButton_Left
			&& e.GetState() == NkButtonState::NK_ButtonState_Pressed) {
			// StartDrag(e.GetX(), e.GetY());
		}
		return false;
	}

	bool OnMouseMove(NkMouseMoveEvent& e) {
		// if (NkInput.IsLeftDown()) {
		//     UpdateDrag(e.GetX(), e.GetY());
		// }
		return false;
	}

	bool OnGamepadButtonPress(NkGamepadButtonPressEvent& e) {
		const auto playerIdx = e.GetGamepadIndex();
		const auto button = e.GetButton();

		if (button == NkGamepadButton::NK_GamepadButton_South) {
			// Player::Jump(playerIdx);
		}
		return false;
	}

	bool OnGamepadAxis(NkGamepadAxisEvent& e) {
		const auto playerIdx = e.GetGamepadIndex();
		const auto axis = e.GetAxis();
		const auto value = e.GetValue();

		if (axis == NkGamepadAxis::NK_GamepadAxis_LX) {
			// Player::SetHorizontalInput(playerIdx, value);
		} else if (axis == NkGamepadAxis::NK_GamepadAxis_LY) {
			// Player::SetVerticalInput(playerIdx, value);
		}
		return false;
	}
};

// -----------------------------------------------------------------------------
// Exemple 2 : Polling direct avec NkInput (instance globale)
// -----------------------------------------------------------------------------
void GameLoop::Update() {
	// --- Contrôles clavier ---
	// Déplacement avec touches directionnelles
	float moveX = 0.f;
	float moveY = 0.f;

	if (NkInput.IsKeyDown(NkKey::NK_Key_A) || NkInput.IsKeyDown(NkKey::NK_Key_Left)) {
		moveX = -1.f;
	}
	if (NkInput.IsKeyDown(NkKey::NK_Key_D) || NkInput.IsKeyDown(NkKey::NK_Key_Right)) {
		moveX = +1.f;
	}
	if (NkInput.IsKeyDown(NkKey::NK_Key_W) || NkInput.IsKeyDown(NkKey::NK_Key_Up)) {
		moveY = +1.f;
	}
	if (NkInput.IsKeyDown(NkKey::NK_Key_S) || NkInput.IsKeyDown(NkKey::NK_Key_Down)) {
		moveY = -1.f;
	}

	// Normalisation diagonale
	if (moveX != 0.f || moveY != 0.f) {
		const float len = std::sqrt(moveX * moveX + moveY * moveY);
		if (len > 0.f) {
			moveX /= len;
			moveY /= len;
		}
		// Player::Move(moveX, moveY);
	}

	// Sprint avec Shift
	if (NkInput.IsShiftDown()) {
		// Player::EnableSprint(true);
	}

	// --- Contrôles souris (FPS) ---
	// Rotation de caméra avec mouvement brut (sans accélération OS)
	if (NkInput.IsLeftDown()) {
		constexpr float SENSITIVITY = 0.002f;
		float yaw = -static_cast<float>(NkInput.MouseRawDeltaX()) * SENSITIVITY;
		float pitch = -static_cast<float>(NkInput.MouseRawDeltaY()) * SENSITIVITY;
		// Camera::Rotate(yaw, pitch);
	}

	// Zoom avec molette
	const int wheelDelta = NkInput.MouseDeltaY();  // Ou logique wheel dédiée
	if (wheelDelta != 0) {
		// Camera::Zoom(wheelDelta > 0 ? 1.f : -1.f);
	}

	// --- Contrôles manette (multi-joueurs) ---
	for (uint32 playerIdx = 0; playerIdx < 4; ++playerIdx) {
		if (!NkInput.IsGamepadConnected(playerIdx)) {
			continue;
		}

		// Mouvement avec stick gauche
		float lx = NkInput.GamepadAxis(playerIdx, NkGamepadAxis::NK_GamepadAxis_LX);
		float ly = NkInput.GamepadAxis(playerIdx, NkGamepadAxis::NK_GamepadAxis_LY);
		// Player::Move(playerIdx, lx, ly);

		// Action avec bouton SOUTH
		if (NkInput.IsGamepadDown(playerIdx, NkGamepadButton::NK_GamepadButton_South)) {
			// Player::Jump(playerIdx);
		}

		// Vibration haptique en retour d'impact
		// if (Player::IsTakingDamage(playerIdx)) {
		//     NkInput.GamepadRumble(
		//         playerIdx,
		//         0.0f,   // motorLow
		//         0.9f,   // motorHigh
		//         0.0f,   // triggerLeft
		//         0.0f,   // triggerRight
		//         100     // durationMs
		//     );
		// }
	}
}

// -----------------------------------------------------------------------------
// Exemple 3 : Configuration d'actions nommées avec NkActionManager
// -----------------------------------------------------------------------------
void SetupActionBindings(NkActionManager& actionMgr) {
	// Action "Jump" : déclenchée par Espace ou bouton A de manette
	actionMgr.CreateAction("Jump", NK_ACTION_SUBSCRIBER(OnJumpAction));

	actionMgr.AddCommand(NkActionCommand(
		"Jump",
		NkInputCode::Key(NkKey::NK_Key_Space)  // Clavier : Espace
	));

	actionMgr.AddCommand(NkActionCommand(
		"Jump",
		NkInputCode::Gamepad(NkGamepadButton::NK_GamepadButton_South)  // Manette : A/Cross
	));

	// Action "Fire" : déclenchée par clic gauche ou bouton X de manette
	actionMgr.CreateAction("Fire", NK_ACTION_SUBSCRIBER(OnFireAction));

	actionMgr.AddCommand(NkActionCommand(
		"Fire",
		NkInputCode::Mouse(NkMouseButton::NK_MouseButton_Left)  // Souris : clic gauche
	));

	actionMgr.AddCommand(NkActionCommand(
		"Fire",
		NkInputCode::Gamepad(NkGamepadButton::NK_GamepadButton_East)  // Manette : B/Circle
	));

	// Action "Pause" : déclenchée par Échap ou bouton Start
	actionMgr.CreateAction("Pause", NK_ACTION_SUBSCRIBER(OnPauseAction));

	actionMgr.AddCommand(NkActionCommand(
		"Pause",
		NkInputCode::Key(NkKey::NK_Key_Escape)  // Clavier : Échap
	));

	actionMgr.AddCommand(NkActionCommand(
		"Pause",
		NkInputCode::Gamepad(NkGamepadButton::NK_GamepadButton_Start)  // Manette : Start
	));
}

void GameInputHandler::OnJumpAction(
	const NkString& name,
	const NkInputCode& code,
	bool isPressed,
	bool isRepeat
) {
	// Saut uniquement au premier appui (pas en répétition)
	if (isPressed && !isRepeat) {
		// Player::Jump();
	}
}

void GameInputHandler::OnFireAction(
	const NkString& name,
	const NkInputCode& code,
	bool isPressed,
	bool isRepeat
) {
	// Tir en maintien : répétable si configuré
	if (isPressed) {
		// Player::Fire();
	}
}

void GameInputHandler::OnPauseAction(
	const NkString& name,
	const NkInputCode& code,
	bool isPressed,
	bool isRepeat
) {
	// Pause uniquement au premier appui
	if (isPressed && !isRepeat) {
		// UIManager::TogglePause();
	}
}

// -----------------------------------------------------------------------------
// Exemple 4 : Configuration d'axes nommés avec NkAxisManager
// -----------------------------------------------------------------------------
void SetupAxisBindings(NkAxisManager& axisMgr) {
	// Axe "MoveHorizontal" : stick gauche X ou touches A/D
	axisMgr.CreateAxis("MoveHorizontal", NK_AXIS_SUBSCRIBER(OnMoveHorizontal));

	// Manette : stick gauche X avec scale 1.2 et deadzone 10%
	axisMgr.AddCommand(NkAxisCommand(
		"MoveHorizontal",
		NkInputCode::GamepadAxis(NkGamepadAxis::NK_GamepadAxis_LX),
		1.2f,   // scale: +20% sensibilité
		0.1f    // minInterval: deadzone 10%
	));

	// Clavier : touche D = +1, A = -1 (binaire)
	// Note: nécessite un resolver spécial pour inputs binaires

	// Axe "LookY" : souris Y ou stick droit Y de manette
	axisMgr.CreateAxis("LookY", NK_AXIS_SUBSCRIBER(OnLookY));

	// Souris : mouvement vertical brut
	// (géré via resolver personnalisé car NkInput.MouseRawDeltaY() n'est pas un axe)

	// Manette : stick droit Y avec inversion et deadzone
	axisMgr.AddCommand(NkAxisCommand(
		"LookY",
		NkInputCode::GamepadAxis(NkGamepadAxis::NK_GamepadAxis_RY),
		-1.0f,  // scale: inversion pour contrôle "flight stick"
		0.15f   // minInterval: deadzone 15%
	));
}

void GameInputHandler::OnMoveHorizontal(
	const NkString& name,
	const NkInputCode& code,
	float value
) {
	// value ∈ [-1, +1] après application du scale et deadzone
	// Player::SetHorizontalInput(value);
}

void GameInputHandler::OnLookY(
	const NkString& name,
	const NkInputCode& code,
	float value
) {
	// value ∈ [-1, +1], déjà inversé si scale = -1.0
	constexpr float MOUSE_SENSITIVITY = 0.002f;
	// Camera::RotatePitch(value * MOUSE_SENSITIVITY);
}

// -----------------------------------------------------------------------------
// Exemple 5 : Resolver personnalisé pour NkAxisManager::UpdateAxes
// -----------------------------------------------------------------------------
NkAxisResolver BuildDefaultAxisResolver() {
	return [](NkInputDevice device, uint32 code) -> float {
		switch (device) {
			case NkInputDevice::NK_InputDevice_Keyboard: {
				// Inputs clavier binaires : 0 ou 1
				const NkKey key = static_cast<NkKey>(code);
				return NkInput.IsKeyDown(key) ? 1.f : 0.f;
			}

			case NkInputDevice::NK_InputDevice_Mouse: {
				// Boutons souris binaires : 0 ou 1
				const NkMouseButton btn = static_cast<NkMouseButton>(code);
				return NkInput.IsMouseDown(btn) ? 1.f : 0.f;
			}

			case NkInputDevice::NK_InputDevice_Gamepad_Axis: {
				// Axes de manette : valeurs analogiques [-1, +1] ou [0, +1]
				const NkGamepadAxis axis = static_cast<NkGamepadAxis>(code);
				return NkInput.GamepadAxis(0, axis);  // Slot joueur 0
			}

			case NkInputDevice::NK_InputDevice_Mousewheel: {
				// Molette : code 0 = vertical, 1 = horizontal
				// Retourne le delta accumulé depuis le dernier appel
				// (nécessite un état interne ou délégation à NkInput)
				return 0.f;  // Placeholder
			}

			default:
				return 0.f;
		}
	};
}

// Utilisation dans la boucle de jeu :
// void GameLoop::Update() {
//     static NkAxisResolver resolver = BuildDefaultAxisResolver();
//     axisManager.UpdateAxes(resolver);
// }

// -----------------------------------------------------------------------------
// Exemple 6 : Rebinding dynamique des contrôles à l'exécution
// -----------------------------------------------------------------------------
void RebindJumpToNewKey(NkActionManager& actionMgr, NkKey newKey) {
	// Suppression de l'ancienne association (si existante)
	actionMgr.RemoveCommand(NkActionCommand(
		"Jump",
		NkInputCode::Key(NkKey::NK_Key_Space)  // Ancienne touche
	));

	// Ajout de la nouvelle association
	actionMgr.AddCommand(NkActionCommand(
		"Jump",
		NkInputCode::Key(newKey)  // Nouvelle touche configurée par l'utilisateur
	));

	// Sauvegarde dans la configuration utilisateur
	// Config::SetBinding("Jump", "keyboard", static_cast<uint32>(newKey));
}

void RebindJumpToGamepadButton(NkActionManager& actionMgr, NkGamepadButton newBtn) {
	// Suppression de l'ancienne association manette
	actionMgr.RemoveCommand(NkActionCommand(
		"Jump",
		NkInputCode::Gamepad(NkGamepadButton::NK_GamepadButton_South)
	));

	// Ajout de la nouvelle association
	actionMgr.AddCommand(NkActionCommand(
		"Jump",
		NkInputCode::Gamepad(newBtn)
	));

	// Sauvegarde dans la configuration
	// Config::SetBinding("Jump", "gamepad", static_cast<uint32>(newBtn));
}

// -----------------------------------------------------------------------------
// Exemple 7 : Test unitaire de NkInputQuery (mock des systèmes)
// -----------------------------------------------------------------------------
void TestNkInputQuery() {
	// Setup : injection de mocks pour NkEventSystem et NkGamepadSystem
	// MockEventSystem mockEvents;
	// MockGamepadSystem mockGamepads;
	// NkInput.SetEventSystem(&mockEvents);
	// NkInput.SetGamepadSystem(&mockGamepads);

	// Test clavier : touche non pressée par défaut
	NK_ASSERT(NkInput.IsKeyDown(NkKey::NK_Key_Space) == false);

	// Simulation : mockEvents.keyboard.OnKeyPress(NkKey::NK_Key_Space, ...);
	// NK_ASSERT(NkInput.IsKeyDown(NkKey::NK_Key_Space) == true);

	// Test souris : position par défaut (0,0)
	NK_ASSERT(NkInput.MouseX() == 0);
	NK_ASSERT(NkInput.MouseY() == 0);

	// Simulation : mockEvents.mouse.OnMove(100, 200, ...);
	// NK_ASSERT(NkInput.MouseX() == 100);
	// NK_ASSERT(NkInput.MouseY() == 200);

	// Test manette : non connectée par défaut
	NK_ASSERT(NkInput.IsGamepadConnected(0) == false);

	// Nettoyage
	NkInput.SetEventSystem(nullptr);
	NkInput.SetGamepadSystem(nullptr);

	NK_LOG_INFO("Tests de NkInputQuery passés avec succès");
}

// -----------------------------------------------------------------------------
// Exemple 8 : Intégration complète dans un contrôleur de joueur
// -----------------------------------------------------------------------------
class PlayerController {
public:
	void Initialize(
		NkEventSystem* eventSys,
		NkGamepadSystem* gamepadSys,
		NkActionManager* actionMgr,
		NkAxisManager* axisMgr
	) {
		// Injection dans NkInput (fait normalement par NkSystem::Initialize)
		NkInput.SetEventSystem(eventSys);
		NkInput.SetGamepadSystem(gamepadSys);

		// Enregistrement des actions
		if (actionMgr) {
			actionMgr->CreateAction("Jump", NK_ACTION_SUBSCRIBER(OnJump));
			actionMgr->CreateAction("Fire", NK_ACTION_SUBSCRIBER(OnFire));

			actionMgr->AddCommand(NkActionCommand(
				"Jump",
				NkInputCode::Key(NkKey::NK_Key_Space)
			));
			actionMgr->AddCommand(NkActionCommand(
				"Jump",
				NkInputCode::Gamepad(NkGamepadButton::NK_GamepadButton_South)
			));
		}

		// Enregistrement des axes
		if (axisMgr) {
			axisMgr->CreateAxis("Move", NK_AXIS_SUBSCRIBER(OnMove));
			axisMgr->AddCommand(NkAxisCommand(
				"Move",
				NkInputCode::GamepadAxis(NkGamepadAxis::NK_GamepadAxis_LX),
				1.0f,
				0.1f
			));
		}
	}

	void Update() {
		// Polling direct pour les inputs critiques (réactivité maximale)
		if (NkInput.IsKeyDown(NkKey::NK_Key_P)) {
			// DebugToggle();
		}

		// Évaluation des axes nommés (si configurés)
		// if (mAxisManager) {
		//     mAxisManager->UpdateAxes(BuildDefaultAxisResolver());
		// }
	}

private:
	void OnJump(
		const NkString& name,
		const NkInputCode& code,
		bool isPressed,
		bool isRepeat
	) {
		if (isPressed && !isRepeat) {
			// Jump();
		}
	}

	void OnFire(
		const NkString& name,
		const NkInputCode& code,
		bool isPressed,
		bool isRepeat
	) {
		if (isPressed) {
			// Fire();
		}
	}

	void OnMove(
		const NkString& name,
		const NkInputCode& code,
		float value
	) {
		// SetHorizontalInput(value);
	}

	NkAxisResolver BuildDefaultAxisResolver() {
		return [](NkInputDevice dev, uint32 code) -> float {
			if (dev == NkInputDevice::NK_InputDevice_Gamepad_Axis) {
				return NkInput.GamepadAxis(0, static_cast<NkGamepadAxis>(code));
			}
			return 0.f;
		};
	}

	// NkActionManager* mActionManager = nullptr;
	// NkAxisManager* mAxisManager = nullptr;
};
*/