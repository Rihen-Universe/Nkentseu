/**
 * @file NkInputMap.h
 * @brief LE systeme d'entree configurable du noyau : un jeu ou une application
 *        declare des ACTIONS typees (bouton, axe 1D, axe 2D), les relie a des
 *        ENTREES dans des CONTEXTES empilables, et lit ensuite des actions --
 *        jamais des touches. Unkeny et Noge le partagent ; il ne connait ni l'un
 *        ni l'autre.
 * @details Caracteristiques :
 *            - Actions typees : NK_InputValueType_Button (0..1), NK_InputValueType_Axis_1D (-1..1),
 *              NK_InputValueType_Axis_2D (vecteur, longueur bornee a 1 : la diagonale au clavier
 *              n'est pas 41 % plus rapide).
 *            - Sources : un NkInputCode de NKEvent (touche, bouton de souris, molette,
 *              bouton et axe de manette -- MEME texte que NkLoadBindings), un composite
 *              (ZQSD/WASD -> axe 2D, deux touches -> axe 1D), un stick entier, le
 *              deplacement de la souris, une zone d'ecran, un joystick virtuel
 *              flottant, un geste de NkGestureRecognizer.
 *            - Modificateurs par liaison : zone morte axiale ou radiale (avec butee),
 *              echelle, inversion, permutation X/Y, courbe de reponse, lissage.
 *            - Declencheurs par liaison : enfonce (defaut), presse, relache, maintenu
 *              N s, tape, double tape ; ACCORD de touches (Ctrl+S), et l'accord bloque
 *              la touche seule du meme contexte (Ctrl+S n'est pas aussi « S »).
 *            - Contextes avec PRIORITE, allumes ou eteints ; un contexte qui CONSOMME
 *              reserve ses entrees : le menu (priorite 10) prend Echap et les fleches,
 *              le jeu (priorite 0) ne les voit plus tant que le menu est allume.
 *            - Un NkInputMap = UN joueur : ses peripheriques lui sont ATTRIBUES
 *              (clavier + souris, doigt, une manette, ou toutes). NkInputPlayers fait
 *              rejoindre une manette au premier joueur qui n'en a pas.
 *            - Capture « appuyez sur une touche » (BeginRebind) pour reconfigurer.
 *            - Texte lisible, ligne par ligne, ligne fautive refusee AVEC son numero
 *              (voir NkInputMapText.cpp pour le format).
 *            - Lecture par INTERROGATION (IsDown, WasPressed, Value, Value2D) ET par
 *              RAPPELS (OnAction : debut, en cours, fin).
 *            - Aucune allocation par image : les tableaux vivent a la declaration.
 *
 *          ⚠️ CE N'EST PAS NkActionManager / NkAxisManager, ET ILS RESTENT. Les deux
 *             gestionnaires de NkEventDispatcher.h (par noms, par rappels, alimentes
 *             automatiquement par NkWESystem) gardent leur API et leur conduite. Ce
 *             systeme-ci est plus complet ; le texte de NkLoadBindings y reste lisible
 *             pour les codes (« Key:SPACE »), pas pour les lignes (« action/axis »).
 *
 *          Usage :
 *              NkInputMap carte;
 *              const NkInputActionId sauter = carte.DeclareAction("Sauter", NkInputValueType::NK_InputValueType_Button);
 *              const NkInputActionId bouger = carte.DeclareAction("Bouger", NkInputValueType::NK_InputValueType_Axis_2D);
 *              const int32 jeu = carte.AddContext("Jeu", 0);
 *              carte.Context(jeu)->Add(NkInputBinding::Key(sauter, NkKey::NK_Key_Space));
 *              carte.Context(jeu)->Add(NkInputBinding::Composite2D(bouger, NkInputCode::Key(NkKey::NK_Key_D), ...));
 *              // chaque evenement : carte.Read(ev) ; chaque image : carte.Update(dt, &manettes)
 *              if (carte.WasPressed(sauter)) { ... }
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_EVENT_NKINPUTMAP_H__
#define __NKENTSEU_EVENT_NKINPUTMAP_H__

#include "NKContainers/Functional/NkFunction.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKEvent/NkEvent.h"
#include "NKEvent/NkEventApi.h"
#include "NKEvent/NkEventDispatcher.h"
#include "NKEvent/NkGamepadSystem.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkTouchEvent.h"
#include "NKMath/NKMath.h"

namespace nkentseu {

	// =========================================================================
	// Les types
	// =========================================================================

	/// @brief Forme de la valeur d'une action.
	enum class NkInputValueType : uint8 {
		NK_InputValueType_Button = 0, ///< 0..1 : sauter, tirer
		NK_InputValueType_Axis_1D,	  ///< -1..1 : avancer, tourner
		NK_InputValueType_Axis_2D	  ///< vecteur de longueur <= 1 : se deplacer, viser
	};

	using NkInputActionId = int32; ///< Identifiant d'une action dans sa carte d'entrées (son indice)
	static constexpr NkInputActionId NK_INPUT_ACTION_INVALID = -1; ///< Identifiant rendu quand l'action n'existe pas

	/// @brief Toutes les manettes branchees, pour un jeu a un seul joueur.
	static constexpr int32 NK_INPUT_ANY_GAMEPAD = -2;
	static constexpr int32 NK_INPUT_NO_GAMEPAD = -1; ///< Aucune manette pour ce joueur
	static constexpr int32 NK_INPUT_CHORD_MAX = 3; ///< Nombre maximal de touches d'un accord (Ctrl+Maj+S : trois)

	/// @brief Nature de la source d'une liaison.
	enum class NkInputSourceKind : uint8 {
		NK_InputSourceKind_None = 0, ///< Aucune source : la liaison est inerte
		NK_InputSourceKind_Code,		  ///< un NkInputCode (touche, souris, molette, bouton ou axe de manette)
		NK_InputSourceKind_Composite,	  ///< 2 codes (+, -) -> 1D ; 4 codes (droite, gauche, haut, bas) -> 2D
		NK_InputSourceKind_Stick,		  ///< un stick entier de la manette -> 2D (haut = +)
		NK_InputSourceKind_Mouse_Delta,	  ///< deplacement de la souris cette image, en pixels (bas = +)
		NK_InputSourceKind_Screen_Button, ///< un doigt dans la zone -> 1
		NK_InputSourceKind_Screen_Stick,  ///< joystick virtuel flottant -> 2D (haut = +)
		NK_InputSourceKind_Gesture		  ///< un geste de NkGestureRecognizer
	};

	/// @brief Geste tactile qu'une liaison peut écouter.
	enum class NkInputGesture : uint8 {
		NK_InputGesture_Tap = 0,	///< une impulsion par tape simple
		NK_InputGesture_Double_Tap, ///< une impulsion par double tape
		NK_InputGesture_Long_Press, ///< une impulsion par appui long
		NK_InputGesture_Swipe_Left, ///< une impulsion par balayage vers la gauche
		NK_InputGesture_Swipe_Right, ///< une impulsion par balayage vers la droite
		NK_InputGesture_Swipe_Up, ///< une impulsion par balayage vers le haut
		NK_InputGesture_Swipe_Down, ///< une impulsion par balayage vers le bas
		NK_InputGesture_Pinch,	///< 1D : somme des variations d'echelle de l'image (>0 = ecarter)
		NK_InputGesture_Rotate, ///< 1D : somme des variations d'angle de l'image, en degres
		NK_InputGesture_Pan,	///< 2D : deplacement du centroide de l'image, en pixels
		NK_InputGesture_Count ///< sentinelle : nombre de gestes, pas un geste
	};

	/// @brief Forme de la zone morte d'une liaison.
	enum class NkInputDeadZone : uint8 {
		NK_InputDeadZone_None = 0, ///< pas de zone morte
		NK_InputDeadZone_Axial, ///< composante par composante
		NK_InputDeadZone_Radial ///< sur la longueur du vecteur -- la bonne pour un stick
	};

	/// @brief Condition sous laquelle la valeur d'une liaison passe à l'action.
	enum class NkInputTriggerKind : uint8 {
		NK_InputTriggerKind_Down = 0,  ///< la valeur passe tant qu'elle existe (defaut)
		NK_InputTriggerKind_Pressed,   ///< une image, a l'enfoncement
		NK_InputTriggerKind_Released,  ///< une image, au relachement
		NK_InputTriggerKind_Hold,	   ///< passe une fois tenu `time` secondes
		NK_InputTriggerKind_Tap,	   ///< une image, au relachement, si tenu moins de `time` s
		NK_InputTriggerKind_Double_Tap ///< une image, au second enfoncement en moins de `time` s
	};

	/// @brief Moment de la vie d'une action, donné aux rappels.
	enum class NkInputPhase : uint8 {
		NK_InputPhase_Started = 0, ///< l'action vient de passer son seuil
		NK_InputPhase_Ongoing,	   ///< elle le tient (chaque image)
		NK_InputPhase_Completed	   ///< elle vient de le perdre
	};

	/// @brief Ce qu'une liaison fait a la valeur brute, dans cet ordre : zone morte,
	/// courbe, echelle, inversion, permutation, lissage.
	struct NkInputModifiers {
			NkInputDeadZone deadZone = NkInputDeadZone::NK_InputDeadZone_None; ///< forme de la zone morte
			float32 deadZoneMin = 0.f; ///< en deca : zero
			float32 deadZoneMax = 1.f; ///< au-dela : course pleine (une manette usee n'atteint pas 1)
			float32 scaleX = 1.f; ///< facteur appliqué à la composante X
			float32 scaleY = 1.f; ///< facteur appliqué à la composante Y
			bool invertX = false; ///< true pour inverser la composante X
			bool invertY = false; ///< true pour inverser la composante Y
			bool swapXY = false;	 ///< un axe 1D vers le Y d'une action 2D, ou l'inverse
			float32 curve = 1.f;	 ///< exposant de la reponse : 2 = doux au centre
			float32 smoothing = 0.f; ///< constante de temps en secondes, 0 = instantane
	};

	/// @brief Condition de déclenchement d'une liaison, avec sa durée.
	struct NkInputTrigger {
			NkInputTriggerKind kind = NkInputTriggerKind::NK_InputTriggerKind_Down; ///< condition retenue
			float32 time = 0.f; ///< HOLD / TAP / DOUBLE_TAP, en secondes
	};

	/// @brief Ce qu'une liaison lit : un code, un composite, un stick, la souris, une zone d'écran ou un geste.
	struct NkInputSource {
			NkInputSourceKind kind = NkInputSourceKind::NK_InputSourceKind_None; ///< nature de la source
			NkInputCode code; ///< code lu quand kind vaut NK_InputSourceKind_Code
			/// @brief Composite : 2 parties (plus, moins) ou 4 (droite, gauche, haut, bas).
			NkInputCode parts[4];
			uint8 partCount = 0; ///< nombre de parties du composite : 2 ou 4
			bool rightStick = false; ///< stick : true pour le stick droit, false pour le gauche
			/// @brief geste écouté quand kind vaut NK_InputSourceKind_Gesture
			NkInputGesture gesture = NkInputGesture::NK_InputGesture_Tap;
			/// @brief Zones et joystick : rectangle NORMALISE de la surface d'ecran.
			float32 zoneX = 0.f;
			float32 zoneY = 0.f; ///< ordonnée du rectangle normalisé
			float32 zoneW = 0.f; ///< largeur du rectangle normalisé
			float32 zoneH = 0.f; ///< hauteur du rectangle normalisé
			float32 radius = 0.08f; ///< joystick : course, en fraction de la HAUTEUR de la surface
	};

	/// @brief Une liaison : UNE source vers UNE action, avec ses modificateurs, son
	/// declencheur et son accord. Les constructeurs statiques et les With*
	/// se composent : `NkInputBinding::Key(a, k).WithTrigger(...)`.
	struct NKENTSEU_EVENT_CLASS_EXPORT NkInputBinding {
			NkInputActionId action = NK_INPUT_ACTION_INVALID; ///< action alimentée par la liaison
			NkInputSource source; ///< ce que la liaison lit
			NkInputModifiers modifiers; ///< traitement de la valeur brute
			NkInputTrigger trigger; ///< condition de déclenchement
			NkInputCode chord[NK_INPUT_CHORD_MAX]; ///< touches à tenir en même temps que la source
			uint8 chordCount = 0; ///< nombre de touches de l'accord

			/// @brief Liaison d'un code d'entrée quelconque.
			/// @param action Action alimentée.
			/// @param code Code lu.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding Code(NkInputActionId action, const NkInputCode &code) noexcept;
			/// @brief Liaison d'une touche du clavier.
			/// @param action Action alimentée.
			/// @param key Touche lue.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding Key(NkInputActionId action, NkKey key) noexcept;
			/// @brief Liaison d'un bouton de manette.
			/// @param action Action alimentée.
			/// @param button Bouton lu.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding GamepadButton(NkInputActionId action, NkGamepadButton button) noexcept;
			/// @brief Liaison d'un axe de manette.
			/// @param action Action alimentée.
			/// @param axis Axe lu.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding GamepadAxis(NkInputActionId action, NkGamepadAxis axis) noexcept;
			/// @brief Liaison de deux codes en un axe 1D.
			/// @param action Action alimentée.
			/// @param positive Code qui pousse vers +1.
			/// @param negative Code qui pousse vers -1.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding Composite1D(NkInputActionId action, const NkInputCode &positive,
											  const NkInputCode &negative) noexcept;
			/// @brief Liaison de quatre codes en un vecteur 2D (haut = +).
			/// @param action Action alimentée.
			/// @param right Code de la droite.
			/// @param left Code de la gauche.
			/// @param up Code du haut.
			/// @param down Code du bas.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding Composite2D(NkInputActionId action, const NkInputCode &right, const NkInputCode &left,
											  const NkInputCode &up, const NkInputCode &down) noexcept;
			/// @brief Liaison d'un stick entier de la manette, en 2D (haut = +).
			/// @param action Action alimentée.
			/// @param right true pour le stick droit.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding Stick(NkInputActionId action, bool right = false) noexcept;
			/// @brief Liaison du déplacement de la souris pendant l'image, en pixels (bas = +).
			/// @param action Action alimentée.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding MouseDelta(NkInputActionId action) noexcept;
			/// @brief Liaison d'un geste tactile.
			/// @param action Action alimentée.
			/// @param gesture Geste écouté.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding Gesture(NkInputActionId action, NkInputGesture gesture) noexcept;
			/// @brief Liaison d'un bouton d'écran : un doigt dans la zone vaut 1.
			/// @param action Action alimentée.
			/// @param x Abscisse de la zone, normalisée sur la surface d'écran.
			/// @param y Ordonnée de la zone, normalisée.
			/// @param w Largeur de la zone, normalisée.
			/// @param h Hauteur de la zone, normalisée.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding ScreenButton(NkInputActionId action, float32 x, float32 y, float32 w,
											   float32 h) noexcept;
			/// @brief Liaison d'un joystick virtuel flottant, en 2D (haut = +).
			/// @param action Action alimentée.
			/// @param x Abscisse de la zone, normalisée sur la surface d'écran.
			/// @param y Ordonnée de la zone, normalisée.
			/// @param w Largeur de la zone, normalisée.
			/// @param h Hauteur de la zone, normalisée.
			/// @param radius Course du joystick, en fraction de la hauteur de la surface.
			/// @return La liaison, à ajouter à un contexte.
			static NkInputBinding ScreenStick(NkInputActionId action, float32 x, float32 y, float32 w, float32 h,
											  float32 radius = 0.08f) noexcept;

			/// @brief Copie de la liaison avec une zone morte.
			/// @param kind Forme de la zone morte.
			/// @param minimum En deçà, la valeur vaut zéro.
			/// @param maximum Au-delà, la course est pleine.
			/// @return La liaison modifiée ; l'originale ne change pas.
			NkInputBinding WithDeadZone(NkInputDeadZone kind, float32 minimum, float32 maximum = 1.f) const noexcept;
			/// @brief Copie de la liaison avec une échelle.
			/// @param x Facteur de la composante X.
			/// @param y Facteur de la composante Y.
			/// @return La liaison modifiée ; l'originale ne change pas.
			NkInputBinding WithScale(float32 x, float32 y = 1.f) const noexcept;
			/// @brief Copie de la liaison avec des composantes inversées.
			/// @param x true pour inverser X.
			/// @param y true pour inverser Y.
			/// @return La liaison modifiée ; l'originale ne change pas.
			NkInputBinding Inverted(bool x, bool y = false) const noexcept;
			/// @brief Copie de la liaison avec X et Y permutés (un axe 1D vers le Y d'une action 2D, ou l'inverse).
			/// @return La liaison modifiée ; l'originale ne change pas.
			NkInputBinding SwappedXY() const noexcept;
			/// @brief Copie de la liaison avec une courbe de réponse.
			/// @param exponent Exposant de la réponse (2 : doux au centre).
			/// @return La liaison modifiée ; l'originale ne change pas.
			NkInputBinding WithCurve(float32 exponent) const noexcept;
			/// @brief Copie de la liaison avec un lissage.
			/// @param seconds Constante de temps, en secondes (0 : instantané).
			/// @return La liaison modifiée ; l'originale ne change pas.
			NkInputBinding WithSmoothing(float32 seconds) const noexcept;
			/// @brief Copie de la liaison avec une condition de déclenchement.
			/// @param kind Condition.
			/// @param time Durée pour Hold, Tap et Double_Tap, en secondes.
			/// @return La liaison modifiée ; l'originale ne change pas.
			NkInputBinding WithTrigger(NkInputTriggerKind kind, float32 time = 0.f) const noexcept;
			/// @brief Ajoute une touche a tenir EN MEME TEMPS (Ctrl de Ctrl+S). 3 au plus.
			NkInputBinding WithChord(const NkInputCode &code) const noexcept;
	};

	/// @brief Un ensemble de liaisons allume ou eteint d'un bloc : « Jeu », « Menu »,
	/// « Vehicule ». Plus sa PRIORITE est haute, plus tot il est lu.
	struct NKENTSEU_EVENT_CLASS_EXPORT NkInputContext {
			NkString name; ///< nom du contexte (« Jeu », « Menu »)
			int32 priority = 0; ///< priorité : la plus haute est lue en premier
			/// @brief true : les entrees liees ici sont RESERVEES aux contextes de
			/// priorite superieure ou egale, tant que celui-ci est allume.
			bool consume = true;
			bool enabled = true; ///< true : les liaisons du contexte sont lues
			NkVector<NkInputBinding> bindings; ///< liaisons du contexte

			/// @brief Rend l'indice de la liaison.
			int32 Add(const NkInputBinding &binding);
			/// @brief Retire une liaison.
			/// @param index Indice de la liaison.
			/// @return true si elle existait ; false pour un indice hors bornes.
			bool Remove(int32 index) noexcept;

			/// @brief Nombre de liaisons du contexte.
			/// @return La taille de la liste.
			int32 Count() const noexcept {
				return static_cast<int32>(bindings.Size());
			}
	};

	/// @brief L'etat d'une action, tel qu'on l'interroge.
	struct NkInputActionState {
			float32 x = 0.f; ///< valeur courante, composante X (la seule pour un bouton ou un axe 1D)
			float32 y = 0.f; ///< valeur courante, composante Y
			float32 prevX = 0.f; ///< composante X à l'image précédente
			float32 prevY = 0.f; ///< composante Y à l'image précédente
			float32 threshold = 0.5f; ///< longueur au-dela de laquelle l'action est « enfoncee »
			float32 heldTime = 0.f;	  ///< secondes depuis qu'elle l'est
			bool down = false; ///< true tant que la longueur de la valeur dépasse le seuil
			bool pressed = false;  ///< cette image
			bool released = false; ///< cette image
	};

	/// @brief Ce qu'une lecture de texte a fait, et ce qu'elle a refuse.
	struct NkInputMapReport {
			uint32 applied = 0; ///< nombre de lignes appliquées
			NkVector<NkString> errors; ///< une par ligne refusee, avec son numero

			/// @brief Dit si la lecture s'est faite sans refus.
			/// @return true si aucune ligne n'a été refusée.
			bool Ok() const noexcept {
				return errors.Empty();
			}
	};

	/// @brief Rappel d'action : identifiant, phase, état de l'action
	using NkInputCallback = NkFunction<void(NkInputActionId, NkInputPhase, const NkInputActionState &)>;

	/**
	 * @brief UN joueur
	 */
	class NKENTSEU_EVENT_CLASS_EXPORT NkInputMap {
		public:
			/// @brief Construit une carte vide : ni action, ni contexte.
			NkInputMap();

			// --- Actions ---------------------------------------------------------
			/// @brief Declare une action ; si le nom existe, rend l'existante (et ne change
			/// pas son type). @param threshold longueur ou l'action devient enfoncee.
			NkInputActionId DeclareAction(const char *name, NkInputValueType type, float32 threshold = 0.5f);
			/// @brief Cherche une action par son nom.
			/// @param name Nom de l'action.
			/// @return Son identifiant, ou NK_INPUT_ACTION_INVALID si elle n'existe pas.
			NkInputActionId FindAction(const char *name) const noexcept;
			/// @brief Nombre d'actions déclarées.
			/// @return Le nombre d'actions.
			int32 ActionCount() const noexcept;
			/// @brief Nom d'une action.
			/// @param id Identifiant de l'action.
			/// @return Son nom, ou une chaîne vide pour un identifiant inconnu.
			const char *ActionName(NkInputActionId id) const noexcept;
			/// @brief Forme de la valeur d'une action.
			/// @param id Identifiant de l'action.
			/// @return Son type ; NK_InputValueType_Button pour un identifiant inconnu.
			NkInputValueType ActionType(NkInputActionId id) const noexcept;
			/// @brief Oublie actions, contextes, liaisons et rappels.
			void Clear();

			// --- Contextes -------------------------------------------------------
			/// @brief Rend l'indice du contexte ; s'il existe, rend l'existant.
			int32 AddContext(const char *name, int32 priority = 0, bool consume = true);
			/// @brief Cherche un contexte par son nom.
			/// @param name Nom du contexte.
			/// @return Son indice, ou une valeur négative s'il n'existe pas.
			int32 FindContext(const char *name) const noexcept;
			/// @brief Nombre de contextes.
			/// @return Le nombre de contextes.
			int32 ContextCount() const noexcept;
			/// @brief ⚠️ LE POINTEUR VIT jusqu'au prochain AddContext (le tableau peut grandir).
			NkInputContext *Context(int32 index) noexcept;
			/// @brief Accès en lecture à un contexte.
			/// @param index Indice du contexte.
			/// @return Le contexte, ou nullptr pour un indice hors bornes ; le pointeur vit jusqu'au prochain
			///         AddContext.
			const NkInputContext *Context(int32 index) const noexcept;
			/// @brief Allume ou eteint un contexte (Push / Pop d'un menu). Eteindre un
			/// contexte relache ce que ses liaisons tenaient.
			bool SetContextEnabled(int32 index, bool enabled) noexcept;
			/// @brief Allume ou éteint un contexte désigné par son nom.
			/// @param name Nom du contexte.
			/// @param enabled true pour l'allumer.
			/// @return true si le contexte existe.
			bool SetContextEnabled(const char *name, bool enabled) noexcept;
			/// @brief A appeler apres avoir modifie les liaisons d'un contexte a la main :
			/// l'etat de chaque liaison (temps tenu, lissage) repart de zero.
			void BindingsChanged() noexcept;

			// --- Peripheriques de CE joueur -----------------------------------------
			void SetGamepad(int32 index) noexcept; ///< 0..7, NK_INPUT_NO_GAMEPAD, NK_INPUT_ANY_GAMEPAD

			/// @brief Manette attribuée à ce joueur.
			/// @return Un indice de 0 à 7, NK_INPUT_NO_GAMEPAD ou NK_INPUT_ANY_GAMEPAD.
			int32 GetGamepad() const noexcept {
				return mGamepad;
			}

			/// @brief Dit si ce joueur lit le clavier et la souris.
			/// @param accept true pour les lire.
			void SetAcceptKeyboardMouse(bool accept) noexcept;

			/// @brief Dit si le clavier et la souris sont lus par ce joueur.
			/// @return true s'ils le sont.
			bool AcceptsKeyboardMouse() const noexcept {
				return mAcceptKeyboardMouse;
			}

			/// @brief Dit si ce joueur lit l'écran tactile ; le refuser relâche les doigts suivis.
			/// @param accept true pour le lire.
			void SetAcceptTouch(bool accept) noexcept;

			/// @brief Dit si l'écran tactile est lu par ce joueur.
			/// @return true s'il l'est.
			bool AcceptsTouch() const noexcept {
				return mAcceptTouch;
			}

			/// @brief La surface des zones d'ecran, en PIXELS CLIENT. Sans surface, zones
			/// et joysticks sont inertes.
			void SetScreenSurface(float32 x, float32 y, float32 w, float32 h) noexcept;

			// --- Alimentation ------------------------------------------------------
			/// @brief Lit un evenement (clavier, souris, doigts, gestes). Rend true si une
			/// liaison d'un contexte allume vise cette entree (l'appelant peut la
			/// considerer comme prise par le jeu).
			bool Read(const NkEvent &event) noexcept;
			/// @brief Une image : calcule toutes les actions, puis appelle les rappels.
			/// `pads` peut etre nul. ⚠️ UNE FOIS PAR IMAGE, avant la logique.
			void Update(float32 dt, const NkGamepadSystem *pads) noexcept;
			/// @brief Relache tout (le jeu perd la main) : chaque action enfoncee passe
			/// en « relachee » TOUT DE SUITE, rappel COMPLETED compris.
			void ReleaseAll() noexcept;

			// --- Lecture par interrogation ------------------------------------------
			/// @brief Valeur d'une action (composante X).
			/// @param id Identifiant de l'action.
			/// @return La valeur ; 0 pour un identifiant inconnu.
			float32 Value(NkInputActionId id) const noexcept;
			/// @brief Valeur d'une action en deux dimensions.
			/// @param id Identifiant de l'action.
			/// @return Le vecteur (x, y) ; nul pour un identifiant inconnu.
			math::NkVec2f Value2D(NkInputActionId id) const noexcept;
			/// @brief Dit si une action est enfoncée.
			/// @param id Identifiant de l'action.
			/// @return true tant que sa valeur dépasse son seuil.
			bool IsDown(NkInputActionId id) const noexcept;
			/// @brief Dit si une action vient d'être enfoncée.
			/// @param id Identifiant de l'action.
			/// @return true pendant une seule image.
			bool WasPressed(NkInputActionId id) const noexcept;
			/// @brief Dit si une action vient d'être relâchée.
			/// @param id Identifiant de l'action.
			/// @return true pendant une seule image.
			bool WasReleased(NkInputActionId id) const noexcept;
			/// @brief Temps depuis lequel une action est enfoncée.
			/// @param id Identifiant de l'action.
			/// @return La durée en secondes.
			float32 HeldTime(NkInputActionId id) const noexcept;
			/// @brief État complet d'une action.
			/// @param id Identifiant de l'action.
			/// @return Son état ; un état vide pour un identifiant inconnu.
			const NkInputActionState &State(NkInputActionId id) const noexcept;
			/// @brief L'action avait-elle au moins une liaison dans un contexte ALLUME au
			/// dernier Update ? (Sinon, sa valeur est celle posee par programme.)
			bool IsBound(NkInputActionId id) const noexcept;
			/// @brief Pose une valeur PAR PROGRAMME (banc, script, IA). Si l'action a une
			/// liaison allumee, le prochain Update la recalcule depuis elle ; sinon
			/// la valeur posee RESTE (jusqu'a ce qu'une liaison s'allume). Une action
			/// sans liaison et sans valeur posee retombe a zero.
			void SetValue(NkInputActionId id, float32 x, float32 y = 0.f) noexcept;

			// --- Lecture par rappels -------------------------------------------------
			/// @brief Rend un jeton (> 0) pour RemoveCallback.
			uint32 OnAction(NkInputActionId id, NkInputPhase phase, NkInputCallback callback);
			/// @brief Retire un rappel.
			/// @param token Jeton rendu par OnAction ; un jeton inconnu est ignoré.
			void RemoveCallback(uint32 token) noexcept;

			// --- Reconfiguration : « appuyez sur une touche » -----------------------
			/// @brief La prochaine touche, le prochain bouton (souris, manette) ou le
			/// prochain axe pousse au-dela de la moitie remplace la source de la
			/// liaison (ou la PARTIE `part` d'un composite). Echap annule si
			/// `escapeCancels`. false si la liaison n'a pas de code a remplacer.
			bool BeginRebind(int32 context, int32 binding, int32 part = -1, bool escapeCancels = true) noexcept;

			/// @brief Dit si une capture « appuyez sur une touche » est en cours.
			/// @return true entre BeginRebind et sa fin.
			bool IsRebinding() const noexcept {
				return mRebind.active;
			}

			/// @brief Abandonne la capture en cours ; LastRebindSucceeded() rendra false.
			void CancelRebind() noexcept;

			/// @brief Vrai si la derniere capture a abouti (et pas annulee).
			bool LastRebindSucceeded() const noexcept {
				return mRebind.succeeded;
			}

			/// @brief Code capturé par la dernière reconfiguration.
			/// @return Le code retenu ; sans valeur si la capture n'a pas abouti.
			const NkInputCode &LastRebindCode() const noexcept {
				return mRebind.result;
			}

			// --- Texte ---------------------------------------------------------------
			/// @brief Ecrit actions, contextes et liaisons (NkInputMapText.cpp).
			NkString Save() const;
			/// @brief Relit un texte ecrit par Save ou a la main. `clearBindings` : les
			/// liaisons des contextes decrits sont remplacees (les actions et les
			/// contextes existants restent, avec leurs indices).
			NkInputMapReport Load(const NkString &text, bool clearBindings = true);

			// --- Diagnostic ------------------------------------------------------------
			/// @brief Dit si une touche est tenue, d'après les événements lus par cette carte (diagnostic).
			/// @param key Touche à interroger.
			/// @return true si elle est tenue.
			bool IsKeyHeld(NkKey key) const noexcept;
			/// @brief Nombre de doigts suivis par cette carte (diagnostic).
			/// @return Le nombre de contacts actifs.
			uint32 TouchCount() const noexcept;

		private:
			struct NkActionDef {
					char name[32] = {};
					NkInputValueType type = NkInputValueType::NK_InputValueType_Button;
			};

			struct NkBindingState {
					bool wasActive = false;
					float32 heldTime = 0.f;
					float32 sincePress = 1.0e9f;
					float32 smoothX = 0.f;
					float32 smoothY = 0.f;
					float32 lastX = 0.f;
					float32 lastY = 0.f;
			};

			struct NkFinger {
					uint64 id = 0;
					bool active = false;
					float32 u = 0.f;
					float32 v = 0.f;
					float32 u0 = 0.f;
					float32 v0 = 0.f;
					int32 stickContext = -1; ///< joystick qui l'a capture (contexte, liaison)
					int32 stickBinding = -1;
			};

			struct NkCallbackEntry {
					uint32 token = 0;
					NkInputActionId action = NK_INPUT_ACTION_INVALID;
					NkInputPhase phase = NkInputPhase::NK_InputPhase_Started;
					NkInputCallback callback;
			};

			struct NkRebindState {
					bool active = false;
					bool succeeded = false;
					bool escapeCancels = true;
					int32 context = -1;
					int32 binding = -1;
					int32 part = -1;
					NkInputCode result;
			};

			/// Une entree reservee par un contexte qui consomme (cle interne).
			struct NkReservedKey {
					uint8 kind = 0;
					uint32 code = 0;
			};

			math::NkVec2f EvaluateSource(const NkInputBinding &b, int32 ctx, int32 index,
										 const NkGamepadSystem *pads) const noexcept;
			float32 CodeValue(const NkInputCode &code, const NkGamepadSystem *pads) const noexcept;
			float32 PadAxis(NkGamepadAxis axis, const NkGamepadSystem *pads) const noexcept;
			bool PadButton(NkGamepadButton button, const NkGamepadSystem *pads) const noexcept;
			bool ChordHeld(const NkInputBinding &b, const NkGamepadSystem *pads) const noexcept;
			static math::NkVec2f ApplyModifiers(const NkInputModifiers &m, math::NkVec2f v, bool radialPair,
												NkBindingState &state, float32 dt) noexcept;
			bool IsReserved(const NkInputBinding &b) const noexcept;
			void Reserve(const NkInputBinding &b) noexcept;
			void ReserveKey(uint8 kind, uint32 code) noexcept;
			bool KeyReserved(uint8 kind, uint32 code) const noexcept;
			void Normalize(float32 x, float32 y, float32 &u, float32 &v) const noexcept;
			void CaptureFinger(NkFinger &f) noexcept;
			void FireCallbacks() noexcept;
			void FinishRebind(const NkInputCode &code) noexcept;
			void RebindFromPads(const NkGamepadSystem *pads) noexcept;
			void ResetBindingStates() noexcept;
			bool AnyBindingUses(const NkInputCode &code) const noexcept;
			bool AnyGestureBinding(NkInputGesture gesture) const noexcept;
			bool AnyKindBinding(NkInputSourceKind kind) const noexcept;
			bool FingerStick(const NkFinger &f, const NkInputSource *&source) const noexcept;
			void SortedContexts(int32 *order, int32 &count) const noexcept;

			NkVector<NkActionDef> mDefs;
			NkVector<NkInputActionState> mStates;
			NkVector<math::NkVec2f> mSums;
			NkVector<uint8> mBound;	 ///< l'action a-t-elle une liaison allumee cette image ?
			NkVector<uint8> mManual; ///< valeur posee par SetValue, gardee tant qu'aucune liaison ne s'allume
			NkVector<NkInputContext> mContexts;
			NkVector<NkVector<NkBindingState>> mBindingStates;
			NkVector<NkCallbackEntry> mCallbacks;
			uint32 mNextToken = 1;

			// Peripheriques
			int32 mGamepad = NK_INPUT_ANY_GAMEPAD;
			bool mAcceptKeyboardMouse = true;
			bool mAcceptTouch = true;
			bool mKeys[static_cast<uint32>(NkKey::NK_Key_Max)] = {};
			bool mMouse[static_cast<uint32>(NkMouseButton::NK_MouseButton_Max)] = {};
			float32 mWheelV = 0.f;
			float32 mWheelH = 0.f;
			float32 mMouseDX = 0.f;
			float32 mMouseDY = 0.f;
			NkFinger mFingers[NK_MAX_TOUCH_POINTS];
			float32 mSurfX = 0.f;
			float32 mSurfY = 0.f;
			float32 mSurfW = 0.f;
			float32 mSurfH = 0.f;
			float32 mGestureImpulse[static_cast<uint32>(NkInputGesture::NK_InputGesture_Count)] = {};
			float32 mPanX = 0.f;
			float32 mPanY = 0.f;

			// Reservations de l'image (contextes qui consomment) et blocages d'accord
			NkReservedKey mReserved[256];
			int32 mReservedCount = 0;
			NkInputCode mChordBlocked[32];
			int32 mChordBlockedCount = 0;

			NkRebindState mRebind;
			bool mPadButtonsBefore[NK_MAX_GAMEPADS][static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Max)] = {};
	};

	// =========================================================================
	// NkInputPlayers : plusieurs joueurs, et qui a quelle manette
	// =========================================================================
	/// @brief Garde des cartes (non possedees) et fait REJOINDRE une manette : la
	/// premiere manette non attribuee dont un bouton (Start, Sud...) vient
	/// d'etre enfonce est donnee au premier joueur qui n'en a pas.
	class NKENTSEU_EVENT_CLASS_EXPORT NkInputPlayers {
		public:
			static constexpr int32 MAX_PLAYERS = 4; ///< Nombre maximal de joueurs

			/// @brief Rend l'indice du joueur, ou -1 si plein.
			int32 Add(NkInputMap &map) noexcept;

			/// @brief Nombre de joueurs inscrits.
			/// @return Le nombre de cartes ajoutées.
			int32 Count() const noexcept {
				return mCount;
			}

			/// @brief Carte d'un joueur.
			/// @param index Indice du joueur.
			/// @return Sa carte, ou nullptr pour un indice hors bornes.
			NkInputMap *Player(int32 index) noexcept;
			/// @brief Le joueur qui tient cette manette, ou -1.
			int32 PlayerForGamepad(int32 pad) const noexcept;
			/// @brief Detecte les manettes qui rejoignent. Rend le joueur qui vient d'en
			/// recevoir une, ou -1. `joinButton` : NK_GamepadButton_Unknown = n'importe lequel.
			int32 Update(const NkGamepadSystem *pads,
						 NkGamepadButton joinButton = NkGamepadButton::NK_GamepadButton_Unknown) noexcept;

		private:
			NkInputMap *mMaps[MAX_PLAYERS] = {};
			int32 mCount = 0;
			bool mBefore[NK_MAX_GAMEPADS][static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Max)] = {};
	};

} // namespace nkentseu

#endif // __NKENTSEU_EVENT_NKINPUTMAP_H__
