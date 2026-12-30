/**
 * @file NkGamepadSystem.h
 * @brief Système gamepad / joystick cross-platform.
 * @details Architecture :
 *            NkGamepadSystem : possédé par NkSystem (plus de singleton autoproclamé)
 *            NkIGamepad : interface PIMPL par plateforme
 *
 *          CORRECTION 1 : NkGamepadSystem n'est plus un singleton.
 *            Avant : NkGamepadSystem::Instance().Init()   (Meyer singleton caché)
 *            Après : NkWESystem::Instance().GetGamepadSystem()  (propriété explicite)
 *            Le raccourci NkGamepads() délègue à NkSystem::Gamepads() (défini dans NkSystem.h).
 *
 *          Backends disponibles (implémentations concrètes) :
 *            NkWin32Gamepad : XInput (Xbox) + DirectInput HID (Win32)
 *            NkCocoaGamepad : IOKit HID / GCController (macOS)
 *            NkUIKitGamepad : GCController (iOS / tvOS)
 *            NkAndroidGamepad : android/input.h AInputEvent (Android)
 *            NkLinuxGamepad : evdev /dev/input/event* (Linux)
 *            NkEmscriptenGamepad : Gamepad Web API (WASM / navigateur)
 *            NkNoopGamepad : stub sans opération (headless / fallback)
 *
 *          Intégration avec EventSystem :
 *            PollGamepads() détecte les deltas de boutons et d'axes par rapport à
 *            l'état précédent et émet les événements NkGamepad* correspondants via
 *            EventSystem::DispatchEvent().
 *            EventSystem::PollEvents() appelle PollGamepads() automatiquement si
 *            SetAutoGamepadPoll(true) (activé par défaut).
 *
 *          Usage minimal :
 *            // Init (appelé automatiquement par NkSystem::Initialise) :
 *            NkWESystem::Instance().Initialise();
 *
 *            // Callbacks :
 *            NkGamepads().SetConnectCallback([](const NkGamepadInfo& info, bool connected) {
 *                Log("Gamepad", info.name, connected ? "connectée" : "déconnectée");
 *            });
 *
 *            // Boucle principale :
 *            NkGamepads().PollGamepads();
 *
 *            // Polling direct (ne génère pas d'événements) :
 *            if (NkGamepads().IsButtonDown(0, NkGamepadButton::NK_GamepadButton_South)) Fire();
 *            float lx = NkGamepads().GetAxis(0, NkGamepadAxis::NK_GamepadAxis_LX);
 *
 *            // Vibration :
 *            NkGamepads().Rumble(0, 0.5f, 0.3f, 0.f, 0.f, 200);
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKEVENT_NKGAMEPADSYSTEM_H__
#define __NKENTSEU_NKEVENT_NKGAMEPADSYSTEM_H__

#include "NkGamepadEvent.h"
#include "NkEventState.h"
#include "NkGamepadMappingPersistence.h"
#include "NKContainers/CacheFriendly/NkArray.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKCore/NkTraits.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKMemory/NkUtils.h"

namespace nkentseu {
	class NkEventSystem;
} // namespace nkentseu

namespace nkentseu {

	// ---------------------------------------------------------------------------
	// Constante
	// ---------------------------------------------------------------------------

	/// @brief Nombre maximal de manettes supportées simultanément
	inline constexpr uint32 NK_MAX_GAMEPADS = 8;
	/// @brief Valeur sentinelle pour désactiver un mapping bouton/axe.
	inline constexpr uint32 NK_GAMEPAD_UNMAPPED = 0xFFFFFFFFu;
	/// @brief Capacité de mapping boutons (physiques/logiques) demandée.
	inline constexpr uint32 NK_GAMEPAD_BUTTON_MAPPING_CAPACITY = 102;
	/// @brief Capacité de mapping axes (physiques/logiques) demandée.
	inline constexpr uint32 NK_GAMEPAD_AXIS_MAPPING_CAPACITY = 54;

	// ---------------------------------------------------------------------------
	// Snapshot complet d'une manette (pour le polling direct)
	// ---------------------------------------------------------------------------

	/**
	 * @brief Snapshot complet de l'état d'une manette à un instant donné.
	 *
	 * Différent de NkGamepadInputState (dans NkEventState.h) qui est mis à jour
	 * par les événements. NkGamepadSnapshot est fourni directement par le backend
	 * à chaque appel de Poll(), avant le calcul des deltas.
	 */
	struct NkGamepadSnapshot {
			bool connected = false; ///< true si une manette occupe cet emplacement
			NkGamepadInfo info; ///< Description de la manette

			// Boutons : capacité étendue pour les périphériques riches
			bool buttons[NK_GAMEPAD_BUTTON_MAPPING_CAPACITY] = {}; ///< État des boutons, indexé par bouton logique

			// Axes analogiques : capacité étendue
			float32 axes[NK_GAMEPAD_AXIS_MAPPING_CAPACITY] = {}; ///< Valeur des axes, indexée par axe logique

			// Capteurs (si disponibles)
			float32 gyroX = 0.f, gyroY = 0.f, gyroZ = 0.f;	  ///< [rad/s]
			float32 accelX = 0.f, accelY = 0.f, accelZ = 0.f; ///< [m/s²]

			// Batterie
			float32 batteryLevel = -1.f; ///< [0,1] ou -1 (filaire / inconnu)
			bool isCharging = false; ///< true pendant la charge de la batterie

			/// @brief Dit si un bouton est enfoncé.
			/// @param b Bouton à interroger.
			/// @return true s'il est enfoncé ; false pour un bouton hors du tableau.
			bool IsButtonDown(NkGamepadButton b) const noexcept {
				uint32 idx = static_cast<uint32>(b);
				return (idx < NK_GAMEPAD_BUTTON_MAPPING_CAPACITY) && buttons[idx];
			}

			/// @brief Valeur d'un axe.
			/// @param a Axe à lire.
			/// @return La valeur normalisée ; 0 pour un axe hors du tableau.
			float32 GetAxis(NkGamepadAxis a) const noexcept {
				uint32 idx = static_cast<uint32>(a);
				return (idx < NK_GAMEPAD_AXIS_MAPPING_CAPACITY) ? axes[idx] : 0.f;
			}

			/// @brief Remet l'instantané à zéro (manette absente).
			void Clear() noexcept {
				connected = false;
				info = {};
				memory::NkMemSet(buttons, 0, sizeof(buttons));
				memory::NkMemSet(axes, 0, sizeof(axes));
				gyroX = gyroY = gyroZ = 0.f;
				accelX = accelY = accelZ = 0.f;
				batteryLevel = -1.f;
				isCharging = false;
			}
	};

	// ---------------------------------------------------------------------------
	// Callbacks
	// ---------------------------------------------------------------------------

	/// @brief Rappel de connexion : description de la manette, puis true à la connexion et false à la déconnexion
	using NkGamepadConnectCallback = NkFunction<void(const NkGamepadInfo &, bool)>;
	/// @brief Rappel de bouton : emplacement, bouton, nouvel état
	using NkGamepadButtonCallback = NkFunction<void(uint32, NkGamepadButton, NkButtonState)>;
	/// @brief Rappel d'axe : emplacement, axe, nouvelle valeur
	using NkGamepadAxisCallback = NkFunction<void(uint32, NkGamepadAxis, float32)>;

	// ===========================================================================
	// NkIGamepad : interface PIMPL du backend manette
	// ===========================================================================

	/**
	 * @brief Interface pure pour le backend de gestion des manettes.
	 *
	 * Chaque plateforme fournit une implémentation concrète. Le backend est
	 * créé par NkGamepadSystem::Init() via une factory selon la plateforme compilée.
	 */
	class NkIGamepad {
		public:
			/// @brief Destructeur virtuel : un dorsal se détruit par un pointeur vers l'interface.
			virtual ~NkIGamepad() = default;

			// -----------------------------------------------------------------------
			// Cycle de vie
			// -----------------------------------------------------------------------

			/**
			 * @brief Initialise le backend (ouvre les descripteurs, enregistre les
			 *        callbacks OS, configure XInput…).
			 * @return true si l'initialisation a réussi.
			 */
			virtual bool Init() = 0;

			/**
			 * @brief Libère toutes les ressources (ferme les descripteurs, supprime
			 *        les callbacks OS…).
			 */
			virtual void Shutdown() = 0;

			// -----------------------------------------------------------------------
			// Polling
			// -----------------------------------------------------------------------

			/**
			 * @brief Pompe les événements manette et met à jour les snapshots internes.
			 *
			 * Cette méthode ne génère PAS d'événements NkGamepad* : c'est
			 * NkGamepadSystem::PollGamepads() qui compare avec l'état précédent
			 * et émet les événements.
			 */
			virtual void Poll() = 0;

			// -----------------------------------------------------------------------
			// Accès à l'état courant
			// -----------------------------------------------------------------------

			/// @brief Nombre de manettes actuellement connectées
			virtual uint32 GetConnectedCount() const = 0;

			/**
			 * @brief Snapshot complet de la manette à l'indice idx.
			 * @param idx  Indice de la manette (0-based).
			 */
			virtual const NkGamepadSnapshot &GetSnapshot(uint32 idx) const = 0;

			// -----------------------------------------------------------------------
			// Commandes de sortie
			// -----------------------------------------------------------------------

			/**
			 * @brief Lance une vibration sur la manette idx.
			 *
			 * Les valeurs sont dans [0,1]. L'implémentation ignore silencieusement
			 * si la manette ne supporte pas la vibration.
			 *
			 * @param idx          Indice de la manette.
			 * @param motorLow     Moteur basse fréquence [0,1].
			 * @param motorHigh    Moteur haute fréquence [0,1].
			 * @param triggerLeft  Gâchette gauche [0,1] (DualSense, Xbox Elite).
			 * @param triggerRight Gâchette droite [0,1].
			 * @param durationMs   Durée [ms], 0 = jusqu'à l'appel Stop suivant.
			 */
			virtual void Rumble(uint32 idx, float32 motorLow, float32 motorHigh, float32 triggerLeft,
								float32 triggerRight, uint32 durationMs) = 0;

			/**
			 * @brief Définit la couleur de la LED d'une manette.
			 *
			 * @param idx   Indice de la manette.
			 * @param rgba  Couleur RGBA 0xRRGGBBAA (ex: 0xFF0000FF = rouge opaque).
			 *
			 * @note  Supporté par DualSense, DualShock 4, Joy-Con.
			 *        Ignoré silencieusement si non supporté.
			 */
			virtual void SetLEDColor(uint32 idx, uint32 rgba) {
				(void)idx;
				(void)rgba;
			}

			/**
			 * @brief Retourne true si la manette dispose de capteurs inertiels
			 *        (gyroscope + accéléromètre).
			 */
			virtual bool HasMotion(uint32 idx) const noexcept {
				(void)idx;
				return false;
			}

			/**
			 * @brief Retourne le nom du backend (pour diagnostics).
			 * @return ex: "XInput", "evdev", "GCController", "WebGamepad"
			 */
			virtual const char *GetName() const noexcept = 0;
	};

	// ===========================================================================
	// NkGamepadSystem : possédé par NkSystem (CORRECTION 1 : plus de singleton)
	// ===========================================================================

	/**
	 * @brief Système de gestion des manettes cross-platform.
	 *
	 * Gère le cycle de vie du backend, maintient les snapshots par slot,
	 * détecte les deltas boutons/axes et émet les événements NkGamepad* via
	 * EventSystem::DispatchEvent().
	 *
	 * CORRECTION 1 : plus de singleton, NkSystem en est le propriétaire unique.
	 * Accès via : NkWESystem::Instance().GetGamepadSystem()  ou  NkGamepads()
	 */
	class NkGamepadSystem {
		public:
			/// @brief Nombre de boutons physiques qu'un profil peut réaffecter
			static constexpr uint32 BUTTON_COUNT = NK_GAMEPAD_BUTTON_MAPPING_CAPACITY;
			/// @brief Nombre d'axes physiques qu'un profil peut réaffecter
			static constexpr uint32 AXIS_COUNT = NK_GAMEPAD_AXIS_MAPPING_CAPACITY;
			/// @brief Nombre de boutons logiques (ceux des événements)
			static constexpr uint32 EVENT_BUTTON_COUNT = static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Max);
			/// @brief Nombre d'axes logiques (ceux des événements)
			static constexpr uint32 EVENT_AXIS_COUNT = static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_Max);

			/// @brief Réaffectation d'un axe physique vers un axe logique.
			struct NkAxisRemap {
					/// @brief Axe logique visé ; NK_GAMEPAD_UNMAPPED : axe désactivé
					uint32 logicalAxis = NK_GAMEPAD_UNMAPPED;
					float32 scale = 1.f; ///< Facteur appliqué à la valeur
					bool invert = false; ///< true pour inverser le sens de l'axe
			};

			/// @brief Profil de réaffectation des boutons et des axes d'un emplacement.
			struct NkRemapProfile {
					bool active = false; ///< true si le profil s'applique ; false : la manette est lue telle quelle
					NkArray<uint32, BUTTON_COUNT> buttonMap{}; ///< Bouton logique de chaque bouton physique
					NkArray<NkAxisRemap, AXIS_COUNT> axisMap{}; ///< Réaffectation de chaque axe physique
			};

			// Possédé par NkSystem : constructeur public pour déclaration membre valeur.
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkGamepadSystem() = default;

			/// @brief Arrête le système s'il est encore prêt.
			~NkGamepadSystem() {
				if (mReady)
					Shutdown();
			}

			/// @brief Copie interdite : un seul système de manettes par application.
			NkGamepadSystem(const NkGamepadSystem &) = delete;
			/// @brief Affectation par copie interdite : un seul système de manettes par application.
			NkGamepadSystem &operator=(const NkGamepadSystem &) = delete;

			// =========================================================================
			// Cycle de vie
			// =========================================================================

			/**
			 * @brief Initialise le système et le backend plateforme.
			 *
			 * Crée automatiquement le backend approprié selon la plateforme.
			 * Peut être appelé avec un backend externe (tests, mocking).
			 *
			 * @param backend  Backend personnalisé (nullptr = factory automatique).
			 * @return true si l'initialisation a réussi.
			 */
			bool Init(memory::NkUniquePtr<NkIGamepad> backend = {});

			/// @brief Libère le backend et l'état interne
			void Shutdown();

			/// @brief Dit si le système est initialisé.
			/// @return true entre l'initialisation et l'arrêt.
			bool IsReady() const noexcept {
				return mReady && static_cast<nk_bool>(mBackend);
			}

			// =========================================================================
			// Pompe (appeler chaque trame dans la boucle principale)
			// =========================================================================

			/**
			 * @brief Pompe le backend, détecte les deltas et émet les événements.
			 *
			 * Séquence pour chaque slot manette :
			 *   1. Appelle mBackend->Poll()
			 *   2. Compare le snapshot courant avec mPrevSnapshot[idx]
			 *   3. Pour chaque bouton changé : émet NkGamepadButtonPressEvent ou
			 *      NkGamepadButtonReleaseEvent via EventSystem::DispatchEvent()
			 *   4. Pour chaque axe ayant bougé au-delà d'un epsilon : émet
			 *      NkGamepadAxisEvent
			 *   5. Met à jour mPrevSnapshot[idx]
			 *   6. Appelle les callbacks directs mButtonCb, mAxisCb
			 *   7. Met à jour NkEventState dans EventSystem si activé
			 *
			 * Appelé automatiquement par EventSystem::PollEvents() si
			 * SetAutoGamepadPoll(true) (défaut).
			 */
			void PollGamepads();

			// =========================================================================
			// Callbacks directs (alternatif aux événements)
			// =========================================================================

			/**
			 * @brief Callback déclenché lors de la connexion / déconnexion d'une manette.
			 * @code
			 *   NkGamepads().SetConnectCallback([](const NkGamepadInfo& info, bool connected) {
			 *       Log(info.name, connected);
			 *   });
			 * @endcode
			 */
			void SetConnectCallback(NkGamepadConnectCallback cb) {
				mConnectCb = traits::NkMove(cb);
			}

			/**
			 * @brief Callback déclenché pour chaque changement d'état de bouton.
			 */
			void SetButtonCallback(NkGamepadButtonCallback cb) {
				mButtonCb = traits::NkMove(cb);
			}

			/**
			 * @brief Callback déclenché pour chaque mouvement d'axe significatif.
			 */
			void SetAxisCallback(NkGamepadAxisCallback cb) {
				mAxisCb = traits::NkMove(cb);
			}

			// =========================================================================
			// Polling direct (ne génère pas d'événements)
			// =========================================================================

			/// @brief Nombre de manettes connectées
			uint32 GetConnectedCount() const noexcept;

			/// @brief Retourne true si la manette idx est connectée
			bool IsConnected(uint32 idx) const noexcept;

			/**
			 * @brief Informations sur la manette idx.
			 * @return Référence vers des données vides si idx est invalide.
			 */
			const NkGamepadInfo &GetInfo(uint32 idx) const noexcept;

			/**
			 * @brief Snapshot complet de la manette idx.
			 * @return Référence vers un snapshot vide si idx est invalide.
			 */
			const NkGamepadSnapshot &GetSnapshot(uint32 idx) const noexcept;

			/// @brief Retourne true si le bouton btn est enfoncé sur la manette idx
			bool IsButtonDown(uint32 idx, NkGamepadButton btn) const noexcept;
			/// @brief Dit si un bouton est enfoncé, désigné par son indice logique (après réaffectation).
			/// @param idx Emplacement de la manette.
			/// @param btnIndex Indice du bouton.
			/// @return true s'il est enfoncé ; false si un indice est hors bornes.
			bool IsButtonDownByIndex(uint32 idx, uint32 btnIndex) const noexcept;

			/**
			 * @brief Valeur de l'axe ax sur la manette idx.
			 * @return Valeur normalisée [-1,1] ou [0,1] selon l'axe, 0 si invalide.
			 */
			float32 GetAxis(uint32 idx, NkGamepadAxis ax) const noexcept;
			/// @brief Valeur d'un axe désigné par son indice logique (après réaffectation).
			/// @param idx Emplacement de la manette.
			/// @param axisIndex Indice de l'axe.
			/// @return La valeur de l'axe ; 0 si un indice est hors bornes.
			float32 GetAxisByIndex(uint32 idx, uint32 axisIndex) const noexcept;

			/**
			 * @brief Snapshot brut (avant remapping utilisateur).
			 */
			const NkGamepadSnapshot &GetRawSnapshot(uint32 idx) const noexcept;
			/// @brief Dit si un bouton physique est enfoncé (avant réaffectation).
			/// @param idx Emplacement de la manette.
			/// @param btnIndex Indice physique du bouton.
			/// @return true s'il est enfoncé ; false si un indice est hors bornes.
			bool IsRawButtonDownByIndex(uint32 idx, uint32 btnIndex) const noexcept;
			/// @brief Valeur d'un axe physique (avant réaffectation).
			/// @param idx Emplacement de la manette.
			/// @param axisIndex Indice physique de l'axe.
			/// @return La valeur de l'axe ; 0 si un indice est hors bornes.
			float32 GetRawAxisByIndex(uint32 idx, uint32 axisIndex) const noexcept;

			// =========================================================================
			// Commandes de sortie
			// =========================================================================

			/**
			 * @brief Lance une vibration sur la manette idx.
			 *
			 * @param idx          Indice du joueur (0-based).
			 * @param motorLow     Moteur basse fréquence [0,1].
			 * @param motorHigh    Moteur haute fréquence [0,1].
			 * @param triggerLeft  Gâchette gauche [0,1].
			 * @param triggerRight Gâchette droite [0,1].
			 * @param durationMs   Durée [ms], 0 = infini jusqu'à Rumble(0,0,0,0).
			 */
			void Rumble(uint32 idx, float32 motorLow = 0.f, float32 motorHigh = 0.f, float32 triggerLeft = 0.f,
						float32 triggerRight = 0.f, uint32 durationMs = 100);

			/// @brief Arrête toutes les vibrations de la manette idx
			void RumbleStop(uint32 idx) {
				Rumble(idx, 0.f, 0.f, 0.f, 0.f, 0);
			}

			/// @brief Définit la couleur LED de la manette idx (0xRRGGBBAA)
			void SetLEDColor(uint32 idx, uint32 rgba);

			// =========================================================================
			// Configuration
			// =========================================================================

			/**
			 * @brief Zone morte appliquée par PollGamepads() avant émission d'un
			 *        NkGamepadAxisEvent.
			 *
			 * Si |value| < deadzone, l'axe est forcé à 0 et aucun événement n'est
			 * émis.
			 * @param deadzone  Valeur dans [0, 0.5] (défaut 0.08).
			 */
			void SetDeadzone(float32 deadzone) noexcept {
				if (!math::NkIsFinite(deadzone))
					deadzone = 0.08f;
				if (deadzone < 0.f)
					deadzone = 0.f;
				if (deadzone > 0.95f)
					deadzone = 0.95f;
				mDeadzone = deadzone;
			}

			/// @brief Zone morte appliquée aux axes.
			/// @return Le rayon de la zone morte.
			float32 GetDeadzone() const noexcept {
				return mDeadzone;
			}

			/**
			 * @brief Seuil de changement minimum sur un axe pour émettre un événement.
			 * @param epsilon  Valeur dans [0, 0.1] (défaut 0.001).
			 */
			void SetAxisEpsilon(float32 epsilon) noexcept {
				if (!math::NkIsFinite(epsilon))
					epsilon = 0.001f;
				if (epsilon < 0.f)
					epsilon = 0.f;
				if (epsilon > 1.f)
					epsilon = 1.f;
				mAxisEpsilon = epsilon;
			}

			/// @brief Variation minimale d'un axe qui produit un événement.
			/// @return Le seuil.
			float32 GetAxisEpsilon() const noexcept {
				return mAxisEpsilon;
			}

			// =========================================================================
			// Remapping utilisateur (gamepad -> layout logique)
			// =========================================================================

			/**
			 * @brief Remet le slot en mapping identité (aucun remap).
			 */
			void ClearMapping(uint32 idx) noexcept;

			/**
			 * @brief Remet tous les slots en mapping identité.
			 */
			void ClearAllMappings() noexcept;

			/**
			 * @brief Mappe un bouton physique (index backend) vers un bouton logique.
			 *        logicalButton = NK_GamepadButton_Unknown désactive ce bouton physique.
			 */
			void SetButtonMapByIndex(uint32 idx, uint32 physicalButtonIndex, NkGamepadButton logicalButton) noexcept;

			/**
			 * @brief Version typée de SetButtonMapByIndex.
			 */
			void SetButtonMap(uint32 idx, NkGamepadButton physicalButton, NkGamepadButton logicalButton) noexcept {
				SetButtonMapByIndex(idx, static_cast<uint32>(physicalButton), logicalButton);
			}

			/**
			 * @brief Mappe un axe physique vers un axe logique.
			 * @param invert Inverse le signe (utile pour Y).
			 * @param scale  Gain multiplicatif appliqué à l'axe.
			 */
			void SetAxisMapByIndex(uint32 idx, uint32 physicalAxisIndex, NkGamepadAxis logicalAxis, bool invert = false,
								   float32 scale = 1.f) noexcept;

			/**
			 * @brief Version typée de SetAxisMapByIndex.
			 */
			void SetAxisMap(uint32 idx, NkGamepadAxis physicalAxis, NkGamepadAxis logicalAxis, bool invert = false,
							float32 scale = 1.f) noexcept {
				SetAxisMapByIndex(idx, static_cast<uint32>(physicalAxis), logicalAxis, invert, scale);
			}

			/**
			 * @brief Désactive un bouton physique (il n'alimente plus l'état logique).
			 */
			void DisableButtonByIndex(uint32 idx, uint32 physicalButtonIndex) noexcept;

			/**
			 * @brief Désactive un axe physique.
			 */
			void DisableAxisByIndex(uint32 idx, uint32 physicalAxisIndex) noexcept;

			/**
			 * @brief Accès lecture au profil de remap d'un slot.
			 */
			const NkRemapProfile *GetMapping(uint32 idx) const noexcept;

			// =========================================================================
			// Persistance des profils de mapping (format configurable)
			// =========================================================================

			/// @brief Remplace l'implémentation de persistance des profils.
			/// @param persistence Nouvelle implémentation, dont le système prend la propriété ; nulle pour s'en passer.
			void SetMappingPersistence(memory::NkUniquePtr<NkIGamepadMappingPersistence> persistence);

			/// @brief Implémentation de persistance en service.
			/// @return L'implémentation, ou nullptr s'il n'y en a pas.
			NkIGamepadMappingPersistence *GetMappingPersistence() noexcept {
				return mMappingPersistence.Get();
			}

			/// @brief Implémentation de persistance en service, en lecture.
			/// @return L'implémentation, ou nullptr s'il n'y en a pas.
			const NkIGamepadMappingPersistence *GetMappingPersistence() const noexcept {
				return mMappingPersistence.Get();
			}

			/// @brief Rassemble les profils de réaffectation de tous les emplacements.
			/// @return Les données prêtes à être enregistrées.
			NkGamepadMappingProfileData ExportMappingProfile() const;
			/// @brief Applique des profils de réaffectation.
			/// @param profile Données à appliquer.
			/// @param clearExisting true : les profils en place sont d'abord effacés.
			/// @param outError Reçoit la raison d'un refus ; peut être nul.
			/// @return true si les données ont été appliquées.
			bool ImportMappingProfile(const NkGamepadMappingProfileData &profile, bool clearExisting = true,
									  NkString *outError = nullptr);

			/// @brief Enregistre les profils par l'implémentation de persistance.
			/// @param userId Utilisateur dont on enregistre les profils.
			/// @param outError Reçoit la raison d'un échec ; peut être nul.
			/// @return true si l'enregistrement a réussi ; false aussi quand aucune persistance n'est en service.
			bool SaveMappingProfile(const NkString &userId = {}, NkString *outError = nullptr) const;
			/// @brief Charge puis applique les profils d'un utilisateur.
			/// @param userId Utilisateur dont on charge les profils.
			/// @param clearExisting true : les profils en place sont d'abord effacés.
			/// @param outError Reçoit la raison d'un échec ; peut être nul.
			/// @return true si le chargement a réussi ; false aussi quand aucune persistance n'est en service.
			bool LoadMappingProfile(const NkString &userId = {}, bool clearExisting = true,
									NkString *outError = nullptr);

			// =========================================================================
			// Accès backend
			// =========================================================================

			// Injection de dependance -- appele par NkSystem::Initialise()
			/// @brief Branche le système d'événements qui reçoit les événements des manettes (appelé à
			///        l'initialisation).
			/// @param es Système d'événements, non possédé.
			void SetEventSystem(NkEventSystem *es) noexcept {
				mEventSystem = es;
			}

			/// @brief Dorsal de plateforme en service.
			/// @return Le dorsal, ou nullptr avant l'initialisation.
			NkIGamepad *GetBackend() noexcept {
				return mBackend.Get();
			}

			/// @brief Dorsal de plateforme en service, en lecture.
			/// @return Le dorsal, ou nullptr avant l'initialisation.
			const NkIGamepad *GetBackend() const noexcept {
				return mBackend.Get();
			}

		private:
			void FireConnect(const NkGamepadInfo &info, bool connected);
			void FireButton(uint32 idx, NkGamepadButton btn, NkButtonState state);
			void FireAxis(uint32 idx, NkGamepadAxis ax, float32 value, float32 prevValue);
			void ResetMappingToIdentity(uint32 idx) noexcept;
			void SyncMappedSnapshot(uint32 idx) noexcept;
			const NkGamepadSnapshot &ApplyRemap(uint32 idx, const NkGamepadSnapshot &raw) noexcept;
			static float32 ClampAxisForTarget(uint32 logicalAxisIndex, float32 value) noexcept;

			float32 ApplyDeadzone(float32 value) const noexcept {
				if (!math::NkIsFinite(value))
					return 0.f;
				if (value > mDeadzone)
					return value;
				if (value < -mDeadzone)
					return value;
				return 0.f;
			}

			memory::NkUniquePtr<NkIGamepad> mBackend;
			bool mReady = false;

			// Callbacks directs
			NkGamepadConnectCallback mConnectCb;
			NkGamepadButtonCallback mButtonCb;
			NkGamepadAxisCallback mAxisCb;

			// Snapshots précédents pour détection de delta
			NkArray<NkGamepadSnapshot, NK_MAX_GAMEPADS> mRawSnapshot;
			NkArray<NkGamepadSnapshot, NK_MAX_GAMEPADS> mMappedSnapshot;
			NkArray<NkGamepadSnapshot, NK_MAX_GAMEPADS> mPrevSnapshot;
			NkArray<NkRemapProfile, NK_MAX_GAMEPADS> mMappings;

			// Configuration
			float32 mDeadzone = 0.08f;
			float32 mAxisEpsilon = 0.001f;
			memory::NkUniquePtr<NkIGamepadMappingPersistence> mMappingPersistence;

			// Sentinelles pour les accès invalides
			static NkGamepadSnapshot mDummySnapshot;
			static NkGamepadInfo mDummyInfo;

			NkEventSystem *mEventSystem = nullptr; // injecte par NkSystem
	};

	// ---------------------------------------------------------------------------
	// Raccourci global
	// ---------------------------------------------------------------------------

	// NkGamepads() est défini dans NkSystem.h pour éviter la dépendance circulaire.
	// Il délègue à NkWESystem::Instance().GetGamepadSystem().
	// Inclure NkSystem.h (ou NkWindow.h) pour l'utiliser.

} // namespace nkentseu

#endif // __NKENTSEU_NKEVENT_NKGAMEPADSYSTEM_H__
