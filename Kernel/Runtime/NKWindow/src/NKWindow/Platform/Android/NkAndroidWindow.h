// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkAndroidWindow.h
 * @brief Données Android de la fenêtre (NkWindow) : des données seulement.
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKANDROIDWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKANDROIDWINDOW_H__
// =============================================================================
// NkAndroidWindow.h — Android platform data for NkWindow (data only)
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"
#include "NKEvent/NkSafeArea.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkWindowId.h"

#if defined(NKENTSEU_PLATFORM_ANDROID)

#include <android/native_window.h>
#include <vector>
#include "NKContainers/Sequential/NkVector.h"

struct AConfiguration;
struct android_app;

namespace nkentseu {

	class NkAndroidDropTarget;

	struct NkWindowData {
			ANativeWindow *mNativeWindow = nullptr;
			AConfiguration *mAConfig = nullptr;
			struct android_app *mAndroidApp = nullptr;
			NkAndroidDropTarget *mDropTarget = nullptr;
			NkSurfaceHints mAppliedHints{};
			bool mExternal = false;

			uint32 mWidth = 0;
			uint32 mHeight = 0;
			uint32 mPrevWidth = 0;
			uint32 mPrevHeight = 0;

			bool mFullscreen = true;

			NkSafeAreaInsets mSafeArea{};
			/// La DEMANDE (ce que SetScreenOrientation a pris), pas la forme de l'écran : voir mView.
			NkScreenOrientation mOrientation = NkScreenOrientation::NK_ScreenOrientation_Auto;
			/// (02/12/2026) CE QUE L'ÉCRAN MONTRE : l'angle (0, 90, 180, 270, dans le sens de
			/// NkWindowOrientationChangedEvent ; -1 avant la première lecture) et la forme (portrait ou paysage), relus
			/// à chaque changement de configuration. NkWindowOrientationChangedEvent n'est émis que s'ils changent.
			int32 mRotationDeg = -1;
			NkScreenOrientation mView = NkScreenOrientation::NK_ScreenOrientation_Auto;
	};

	class NkWindow;
	NkWindow *NkAndroidFindWindowById(NkWindowId id);
	NkVector<NkWindow *> NkAndroidGetWindowsSnapshot();
	NkWindow *NkAndroidGetLastWindow();
	void NkAndroidRegisterWindow(NkWindow *window);
	void NkAndroidUnregisterWindow(NkWindow *window);
	bool NkAndroidHideSystemUI(struct android_app *app); // Masquer status bar + navigation bar
	/// @brief (02/12/2026) L'ÉCRAN A PEUT-ÊTRE TOURNÉ : relit l'angle (Display.getRotation), la forme
	///        (la configuration, sinon la taille) et la zone sûre de `window`. Émet NkWindowOrientationChangedEvent si
	///        l'angle ou la forme a changé, NkWindowSafeAreaChangedEvent si la zone sûre a changé ; rien sinon (un
	///        redimensionnement sans rotation n'émet rien). Appelée par le système d'événements sur
	///        APP_CMD_CONFIG_CHANGED et APP_CMD_WINDOW_RESIZED (les deux arrivent à chaque rotation : la seconde voit
	///        la zone sûre déjà recalculée).
	/// @param window La fenêtre Android à relire.
	void NkAndroidOnDisplayChanged(NkWindow &window);
	// La bascule de volume regle le flux MEDIA meme quand l'application se tait
	// (Activity.setVolumeControlStream par JNI -- aucun Java a nous n'est requis).
	bool NkAndroidSetVolumeControlStream(struct android_app *app);

	// ── CE QUE LE SYSTEME REFUSE DE LIVRER, IL ACCEPTE DE LE FAIRE ──────
	// Android ne livre jamais les touches ACCUEIL, RECENTES, POWER, VEILLE.
	// Ces trois-la obtiennent le resultat par une autre porte, sans Java.
	/// Empeche l'ecran de s'eteindre tant que `actif` vaut vrai.
	bool NkAndroidKeepScreenOn(struct android_app *app, bool active);
	/// Epingle l'ecran : accueil et recentes cessent de sortir de l'application.
	/// Hors mode proprietaire d'appareil, le systeme laisse une sortie -- et
	/// c'est deliberé de sa part.
	bool NkAndroidPinScreen(struct android_app *app, bool active);
	/// (07/11, 1.5.8) FERME l'activite : la boucle de l'application est finie (retour non reclame, fermeture demandee)
	/// et il faut le dire au systeme. Sans cela la boucle s'arretait mais l'activite restait au premier plan, figee : «
	/// retour sans effet » (constate sur l'emulateur avec FoodHunt).
	bool NkAndroidFinishActivity(struct android_app *app);
	/// Vrai si l'ecran est allume. `out_of_service` rend vrai quand la question
	/// n'a pas pu etre posee -- une reponse par defaut qui se tait serait
	/// indiscernable d'un ecran allume.
	bool NkAndroidScreenOn(struct android_app *app, bool *out_of_service);

	/// (06/12/2026) LA SONDE DE LA SAISIE, eteinte par defaut. `adb shell setprop debug.nkwindow.sonde 1`
	/// AVANT le lancement : chaque touche recue par la file native (action, code, drapeaux, caractere) et chaque texte
	/// remonte par l'IME (NkNativeActivity) s'ecrivent au journal, etiquette « NkSonde ». Lue une fois par processus.
	bool NkAndroidProbeInput();
	/// (06/12/2026) LA CONTRE-EPREUVE DU PONT IME : `adb shell setprop debug.nkwindow.mutation ime-muet` AVANT
	/// le lancement : le texte que l'IME remonte par NkNativeActivity est JETE, comme sous l'ancienne NativeActivity.
	/// Un banc de saisie doit alors rougir. Lue une fois par processus ; absente sur un telephone ordinaire.
	bool NkAndroidMutationImeMuted();
	/// (14/12/2026, nkora-clavier-2) L'ETAT REEL du clavier virtuel, tel que le contenu de l'activite le montre
	/// (NkAndroidEventSystem.cpp, NkAndroidFollowKeyboard) : IsSoftKeyboardVisible le suit. Un clavier ferme par le
	/// retour du systeme n'est plus « visible » (avant : vrai jusqu'au prochain HideSoftKeyboard du jeu).
	void NkAndroidRecordRealKeyboard(bool visible);
	/// (16/12/2026) Pose la taille des tampons d'une fenetre : l x h pixels de l'ecran (0, 0 : toute la fenetre),
	/// reduits par la regle de NKWindow/Core/NkReducedSurface.h s'il y en a une. Retient la taille REELLE, que la
	/// fenetre native ne dit plus.
	void NkAndroidSetBuffers(ANativeWindow *nw, int32 l, int32 h);
	void NkAndroidRealSize(ANativeWindow *nw, int32 &l, int32 &h);
	/// LA taille de la fenetre, pour tout le monde (rendu, mise en page, evenements) : celle des tampons. Sans
	/// reduction : getWidth, getHeight, comme avant. Reduite : la taille posee, car getWidth redit celle de l'ecran
	/// (mesure sur Android 14 : 1080 pour un tampon de 720, page decalee).
	void NkAndroidWindowSize(ANativeWindow *nw, int32 &l, int32 &h);

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_ANDROID

#endif // __NKENTSEU_NKWINDOW_NKANDROIDWINDOW_H__
