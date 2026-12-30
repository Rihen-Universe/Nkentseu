/**
 * @file NkHarmonyWindow.h
 * @brief Données HarmonyOS de la fenêtre (NkWindow).
 * @details HarmonyOS platform data for NkWindow
 *
 *          Supporte :
 *            - Phone / Tablet   : plein écran, tactile, orientation
 *            - PC / 2in1        : fenêtre redimensionnable, minimiser/maximiser/restaurer
 *            - Safe Area        : insets lus depuis OH_NativeXComponent
 *            - Rotation         : callbacks d'orientation système
 *            - Clavier virtuel  : show/hide via InputMethod ArkTS bridge
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKHARMONYWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKHARMONYWINDOW_H__

#include "NKPlatform/NkPlatformDetect.h"
#include "NKEvent/NkSafeArea.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkWindowId.h"

#if defined(NKENTSEU_PLATFORM_HARMONYOS)

#include <ace/xcomponent/native_interface_xcomponent.h>
#include <ace/xcomponent/native_xcomponent_key_event.h>
#include <native_window/external_window.h> // OHNativeWindow (le SDK 5.0 ne le tire pas par native_interface_xcomponent.h)
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	// -------------------------------------------------------------------------
	// Type de device HarmonyOS (détecté au runtime)
	// -------------------------------------------------------------------------
	/// @brief Type d'appareil HarmonyOS, détecté à l'exécution.
	enum class NkHarmonyDeviceType : uint32 {
		UNKNOWN = 0, ///< Type non détecté.
		PHONE = 1,	 ///< Smartphone
		TABLET = 2,	 ///< Tablette
		PC_2IN1 = 3, ///< PC / foldable / MateBook avec HarmonyOS PC
		TV = 4, ///< Téléviseur.
		WATCH = 5, ///< Montre.
	};

	/**
	 * @brief données platform portées par NkWindow::mData
	 */
	struct NkWindowData {
			// ── Surface native ───────────────────────────────────────────────────
			/// @brief Fenêtre native donnée par le système ; nullptr quand la surface est perdue.
			OHNativeWindow *mNativeWindow = nullptr;

			/// @brief Incrementee a CHAQUE creation de surface. Le systeme reutilise
			/// souvent la MEME adresse apres un passage en arriere-plan : comparer
			/// le pointeur ne suffit donc pas a savoir qu'il faut tout recreer.
			uint32 mSurfaceGeneration = 0;
			OH_NativeXComponent *mXComponent = nullptr; ///< Composant XComponent qui porte la surface.
			char mXComponentId[128] = {}; ///< Identifiant du XComponent, pour retrouver la fenêtre d'un événement.

			// ── Dimensions (pixels physiques) ─────────────────────────────────
			uint64_t mWidth = 0; ///< Largeur courante, en pixels.
			uint64_t mHeight = 0; ///< Hauteur courante, en pixels.
			uint64_t mPrevWidth = 0; ///< Largeur précédente, pour détecter un changement de taille.
			uint64_t mPrevHeight = 0; ///< Hauteur précédente, pour détecter un changement de taille.

			// ── Safe Area (notch, barre nav, punch-hole) ──────────────────────
			NkSafeAreaInsets mSafeArea{}; ///< Marges de la zone sûre (encoche, barres du système).

			// ── Orientation ───────────────────────────────────────────────────
			/// @brief Orientation demandée par l'application.
			NkScreenOrientation mOrientation = NkScreenOrientation::NK_ScreenOrientation_Auto;
			/// @brief Angle courant en degrés (0=portrait, 90=landscape, 180, 270)
			int32 mRotationDeg = 0;

			// ── Hints de surface ─────────────────────────────────────────────
			NkSurfaceHints mAppliedHints{}; ///< Hints de surface appliqués à la création.

			// ── Flags ─────────────────────────────────────────────────────────
			bool mExternal = false; ///< Vrai : fenêtre native fournie par l'application, non créée par NKWindow.
			bool mFullscreen = true; ///< phone/tablet
			bool mHideSystemUI = false; ///< Vrai si les barres du système sont masquées.
			bool mLockOrientation = false; ///< Vrai si l'orientation est verrouillée.
			bool mVisible = true; ///< Vrai si la fenêtre est visible.

			// ── État fenêtre PC (2in1 uniquement) ────────────────────────────
			bool mMinimized = false; ///< Vrai si la fenêtre est réduite (PC seulement).
			bool mMaximized = false; ///< Vrai si la fenêtre est agrandie (PC seulement).
			/// @brief Taille/position avant maximise (pour Restore)
			uint64_t mRestoreWidth = 0;
			uint64_t mRestoreHeight = 0; ///< Hauteur avant l'agrandissement, pour la restauration.

			// ── Type de device ────────────────────────────────────────────────
			/// @brief Type de l'appareil sur lequel la fenêtre tourne.
			NkHarmonyDeviceType mDeviceType = NkHarmonyDeviceType::UNKNOWN;

			// ── Clavier virtuel ───────────────────────────────────────────────
			bool mVirtualKeyboardVisible = false; ///< Vrai si le clavier virtuel est affiché.
			/// @brief Hauteur occupée par le clavier virtuel (pour ajuster le layout)
			uint32 mVirtualKeyboardHeight = 0;

			// ── DPI / densité ─────────────────────────────────────────────────
			float mDpiScale = 1.0f; ///< Facteur d'échelle de l'écran (1.0 = densité de référence).
	};

	// -------------------------------------------------------------------------
	// Helpers thread-safe : registre de fenêtres
	// -------------------------------------------------------------------------
	class NkWindow;

	/// @brief Retrouve une fenêtre par son identifiant.
	/// @param id Identifiant cherché.
	/// @return La fenêtre, ou nullptr.
	NkWindow *NkHarmonyFindWindowById(NkWindowId id);
	/// @brief Copie de la liste des fenêtres inscrites.
	/// @return Les fenêtres au moment de l'appel.
	NkVector<NkWindow *> NkHarmonyGetWindowsSnapshot();

	// Fenetre associee a un XComponent donne (comparaison par identifiant).
	// Utilisee par le routage tactile, cote point d'entree.
	NkWindow *NkHarmonyGetWindowForXComponent(OH_NativeXComponent *xcomp);
	/// @brief Dernière fenêtre inscrite.
	/// @return La fenêtre, ou nullptr si aucune n'est inscrite.
	NkWindow *NkHarmonyGetLastWindow();
	void NkHarmonyRegisterWindow(NkWindow *window);
	void NkHarmonyUnregisterWindow(NkWindow *window);

	// ── Callbacks surface (appelés par NkHarmonyEventSystem) ─────────────────
	void NkHarmonyOnSurfaceCreated(OH_NativeXComponent *, OHNativeWindow *);
	void NkHarmonyOnSurfaceChanged(OH_NativeXComponent *, OHNativeWindow *);
	void NkHarmonyOnSurfaceDestroyed(OH_NativeXComponent *);

	// ── Surface en attente ────────────────────────────────────────────────────
	/// @brief Le XComponent ArkTS crée sa surface pendant le chargement de la page,
	/// AVANT que nkmain() (lancé dans un thread dédié par NkHarmonyOS.h) n'ait
	/// créé la NkWindow. Dans ce cas, OnSurfaceCreated ne trouve aucune fenêtre
	/// à laquelle rattacher la surface : elle est mise en attente et adoptée par
	/// la prochaine NkWindow::Create(). NkHarmonySurfaceReady() permet au thread
	/// d'entrée d'attendre la surface avant d'appeler nkmain() : équivalent
	/// HarmonyOS de l'attente APP_CMD_INIT_WINDOW d'Android (NkAndroid.h).
	bool NkHarmonySurfaceReady();

	// ── Callbacks système (appelés depuis ArkTS via NAPI bridge) ─────────────
	/// @brief Orientation changée par le système (rotationDeg = 0/90/180/270)
	void NkHarmonyOnOrientationChanged(int32 rotationDeg);

	/// @brief Safe area mise à jour (insets en pixels)
	void NkHarmonyOnSafeAreaChanged(float top, float right, float bottom, float left);

	/// @brief Clavier virtuel affiché/caché : height en pixels
	void NkHarmonyOnVirtualKeyboardChanged(bool visible, uint32 height);

	/// @brief Fenêtre PC : minimize / maximize / restore depuis ArkTS windowStage
	void NkHarmonyOnWindowMinimized();
	/// @brief Fenêtre PC agrandie depuis le système : garde la taille d'avant pour la restauration et met l'état à
	///        jour.
	void NkHarmonyOnWindowMaximized();
	/// @brief Fenêtre PC restaurée depuis le système : met l'état à jour.
	void NkHarmonyOnWindowRestored();
	/// @brief La fenêtre a gagné ou perdu le focus.
	/// @param focused true si elle vient de le gagner.
	void NkHarmonyOnWindowFocusChanged(bool focused);

	/// @brief Détection du type de device
	NkHarmonyDeviceType NkHarmonyDetectDeviceType();

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_HARMONYOS

#endif // __NKENTSEU_NKWINDOW_NKHARMONYWINDOW_H__
