// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkAndroidEventSystem.cpp
// Android implementation of platform-specific NkEventSystem methods.
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_ANDROID)

#include "NKEvent/NkEventSystem.h"
#include "NKMemory/NkAllocator.h" // NkGetDefaultAllocator().New/Delete (regle maison : pas de new/delete)
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkKeycodeMap.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkTouchEvent.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKWindow/Core/NkWESystem.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Platform/Android/NkAndroidDropTarget.h"
#include "NKWindow/Platform/Android/NkAndroidGamepad.h"
#include "NKWindow/Platform/Android/NkAndroidWindow.h"
#include "NKLogger/NkLog.h"

#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkStringUtils.h"
#include "NKContainers/Sequential/NkVector.h"

#include "NkAndroidEventSystem.h"

#include <android/input.h>
#include <android/keycodes.h>
#include <android/looper.h>
#include <android/native_window.h>
#include <android/window.h>
#include <android_native_app_glue.h>
#include <android/log.h>
#include <jni.h>
#include <sys/system_properties.h>

#include "NKWindow/Core/NkReducedSurface.h" // (16/12/2026, nkora-vitesse-10)

#define NKLOGD(...) logger.Debugf(__VA_ARGS__)

namespace nkentseu {
	using namespace math;

	extern android_app *nk_android_global_app;

	static NkEventSystem *gAndroidEventSystem = nullptr;
	static NkWindowId gFocusedWindowId = NK_INVALID_WINDOW_ID;

	// (06/12/2026, nkora-12) Une propriete systeme lue UNE fois (-1 : pas encore lue). Deux fils peuvent la lire en meme
	// temps (le fil natif, le fil de l'interface par JNI) : ils ecrivent la meme valeur, l'ecart est sans effet.
	static bool PropertyEquals(const char *name, const char *expected, int32 &cache) {
		if (cache < 0) {
			char value[PROP_VALUE_MAX] = {0};
			const int lu = __system_property_get(name, value);
			int32 equal = lu > 0 ? 1 : 0;
			for (int32 i = 0; equal == 1 && (expected[i] != '\0' || value[i] != '\0'); ++i) {
				if (expected[i] != value[i]) {
					equal = 0;
				}
			}
			cache = equal;
		}
		return cache == 1;
	}

	bool NkAndroidProbeInput() {
		static int32 cache = -1;
		return PropertyEquals("debug.nkwindow.sonde", "1", cache);
	}

	bool NkAndroidMutationImeMuted() {
		static int32 cache = -1;
		return PropertyEquals("debug.nkwindow.mutation", "ime-muet", cache);
	}

	// (14/12/2026, nkora-clavier-2) la contre-epreuve du clavier virtuel : voir NkAndroidFollowKeyboard.
	static bool NkAndroidMutationKeyboardMuted() {
		static int32 cache = -1;
		return PropertyEquals("debug.nkwindow.mutation", "clavier-muet", cache);
	}

	// Convertit un keycode Android + metaState en point de code Unicode via
	// KeyCharacterMap (JNI). Renvoie 0 si la touche ne produit pas de caractère
	// imprimable (accent mort, touche de contrôle...). Permet d'émettre
	// NkTextInputEvent pour la saisie au clavier logiciel (caractères latins,
	// chiffres, ponctuation). La composition IME complexe (CJK) reste hors champ.
	static uint32 AKeyToUnicode(int32_t keycode, int32_t metaState) {
		if (!nk_android_global_app || !nk_android_global_app->activity || !nk_android_global_app->activity->vm) {
			return 0;
		}
		JavaVM *vm = nk_android_global_app->activity->vm;
		JNIEnv *env = nullptr;
		bool attached = false;
		if (vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK) {
			if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) {
				return 0;
			}
			attached = true;
		}

		uint32 codepoint = 0;
		jclass kcmClass = env->FindClass("android/view/KeyCharacterMap");
		if (kcmClass) {
			jmethodID loadId = env->GetStaticMethodID(kcmClass, "load", "(I)Landroid/view/KeyCharacterMap;");
			jmethodID getId = env->GetMethodID(kcmClass, "get", "(II)I");
			if (loadId && getId) {
				// KeyCharacterMap.VIRTUAL_KEYBOARD = -1
				jobject kcm = env->CallStaticObjectMethod(kcmClass, loadId, static_cast<jint>(-1));
				if (kcm) {
					jint uc = env->CallIntMethod(kcm, getId, static_cast<jint>(keycode), static_cast<jint>(metaState));
					// COMBINING_ACCENT met le bit de signe → uc < 0, exclu par uc > 0.
					if (uc > 0) {
						codepoint = static_cast<uint32>(uc);
					}
					env->DeleteLocalRef(kcm);
				}
			}
			env->DeleteLocalRef(kcmClass);
		}
		if (env->ExceptionCheck()) {
			env->ExceptionClear();
			codepoint = 0;
		}
		if (attached) {
			vm->DetachCurrentThread();
		}
		return codepoint;
	}

	template <typename Fn> static void ForEachAndroidWindow(Fn &&fn) {
		const nkentseu::NkVector<NkWindow *> windows = NkAndroidGetWindowsSnapshot();
		for (NkWindow *window : windows) {
			if (!window) {
				continue;
			}
			const NkWindowId id = window->GetId();
			if (id == NK_INVALID_WINDOW_ID) {
				continue;
			}
			fn(*window, id);
		}
	}

	static NkWindowId ResolveActiveWindowId() {
		if (gFocusedWindowId != NK_INVALID_WINDOW_ID) {
			if (NkAndroidFindWindowById(gFocusedWindowId) != nullptr) {
				return gFocusedWindowId;
			}
			gFocusedWindowId = NK_INVALID_WINDOW_ID;
		}

		if (NkWindow *last = NkAndroidGetLastWindow()) {
			const NkWindowId id = last->GetId();
			if (id != NK_INVALID_WINDOW_ID) {
				return id;
			}
		}

		const nkentseu::NkVector<NkWindow *> windows = NkAndroidGetWindowsSnapshot();
		for (auto it = windows.rbegin(); it != windows.rend(); ++it) {
			NkWindow *window = *it;
			if (!window) {
				continue;
			}
			const NkWindowId id = window->GetId();
			if (id != NK_INVALID_WINDOW_ID) {
				return id;
			}
		}

		return NK_INVALID_WINDOW_ID;
	}

	static NkWindowId ResolveDropWindowId(NkWindowId requestedId) {
		if (requestedId != NK_INVALID_WINDOW_ID && NkAndroidFindWindowById(requestedId)) {
			return requestedId;
		}
		return ResolveActiveWindowId();
	}

	static void ForwardAndroidGamepadInput(AInputEvent *ev) {
		NkIGamepad *backend = NkWESystem::Gamepads().GetBackend();
		auto *androidBackend = dynamic_cast<NkAndroidGamepad *>(backend);
		if (androidBackend) {
			androidBackend->OnInputEvent(ev);
		}
	}

	static void UpdateWindowNativeSurface(NkWindow &window, android_app *app, bool detachOnly = false) {
		if (window.mData.mExternal) {
			if (!window.mData.mAndroidApp && app) {
				window.mData.mAndroidApp = app;
			}
			window.mData.mPrevWidth = window.mData.mWidth;
			window.mData.mPrevHeight = window.mData.mHeight;
			if (window.mData.mNativeWindow) {
				int32 width = 0, height = 0; // (16/12/2026, nkora-vitesse-10) avant : ANativeWindow_getWidth, getHeight
				NkAndroidWindowSize(window.mData.mNativeWindow, width, height);
				window.mData.mWidth = static_cast<uint32>(width);
				window.mData.mHeight = static_cast<uint32>(height);
			} else {
				window.mData.mWidth = 0;
				window.mData.mHeight = 0;
			}
			return;
		}

		window.mData.mAndroidApp = app;

		ANativeWindow *nativeWindow = (app && !detachOnly) ? app->window : nullptr;
		if (window.mData.mNativeWindow != nativeWindow) {
			if (window.mData.mNativeWindow) {
				ANativeWindow_release(window.mData.mNativeWindow);
			}
			window.mData.mNativeWindow = nativeWindow;
			if (window.mData.mNativeWindow) {
				ANativeWindow_acquire(window.mData.mNativeWindow);
				// ANativeWindow_setBuffersGeometry(window.mData.mNativeWindow, 0, 0, WINDOW_FORMAT_RGBA_8888); (avant la surface reduite)
				NkAndroidSetBuffers(window.mData.mNativeWindow, 0, 0); // (16/12/2026, nkora-vitesse-10)
			}
		}

		window.mData.mPrevWidth = window.mData.mWidth;
		window.mData.mPrevHeight = window.mData.mHeight;

		if (window.mData.mNativeWindow) {
			int32 width = 0, height = 0; // (16/12/2026, nkora-vitesse-10) avant : ANativeWindow_getWidth, getHeight
			NkAndroidWindowSize(window.mData.mNativeWindow, width, height);
			window.mData.mWidth = static_cast<uint32>(width);
			window.mData.mHeight = static_cast<uint32>(height);
		} else {
			window.mData.mWidth = 0;
			window.mData.mHeight = 0;
		}
	}

	static NkTouchPoint AndroidMotionToTouchPoint(AInputEvent *ev, int32_t idx, NkTouchPhase phase) {
		NkTouchPoint point;
		point.id = static_cast<uint64>(AMotionEvent_getPointerId(ev, static_cast<size_t>(idx)));
		point.phase = phase;
		// (16/12/2026, nkora-vitesse-10) en pixels de la SURFACE (reduite ou non) ; avant : sans NkSurfaceScale()
		point.clientX = AMotionEvent_getX(ev, static_cast<size_t>(idx)) * NkSurfaceScale();
		point.clientY = AMotionEvent_getY(ev, static_cast<size_t>(idx)) * NkSurfaceScale();
		point.screenX = AMotionEvent_getRawX(ev, static_cast<size_t>(idx));
		point.screenY = AMotionEvent_getRawY(ev, static_cast<size_t>(idx));
		return point;
	}

	// ── LA CORRESPONDANCE DES TOUCHES N'EST PAS ICI ─────────────────────
	// Elle vit dans `NkKeycodeMap::NkKeyFromAndroid` (NKEvent), la couche du
	// dessous -- ou toutes les plateformes tiennent la leur.
	//
	// ⚠️ IL Y AVAIT DEUX TABLES, ET LA VIVANTE ETAIT LA PLUS PAUVRE. Le
	// backend en portait une locale de 71 codes ; la partagee en a 124 et
	// personne ne l'appelait depuis Android. Mesure du 2026-09-03 : aucune
	// touche perdue en basculant, 53 gagnees -- dont les DIX boutons
	// physiques du boitier, volumes compris, qui n'arrivaient jamais a
	// l'application.
	//
	// ⚠️ ET LA TABLE PARTAGEE ETAIT FAUSSE SUR LES VOLUMES : elle mappait
	// 164/165 (VOLUME_MUTE et INFO) au lieu de 24/25. Le defaut avait
	// survecu precisement parce qu'elle etait morte pour Android : rien ne
	// pouvait la contredire. Corriger la table ET la brancher sont deux
	// gestes, et l'un sans l'autre n'aurait rien donne.
	static NkKey AKeyToNkKey(int32_t keycode) {
		return NkKeycodeMap::NkKeyFromAndroid(static_cast<uint32>(keycode));
	}

	// ── LIVRER N'EST PAS RECLAMER ───────────────────────────────────────
	// Rendre 1 a `AInputQueue_finishEvent` dit au systeme : « je m'en occupe,
	// n'y touche pas ». Pour une touche qui LUI appartient, c'est un vol :
	//
	//   volume  -> le systeme ne regle plus le son et n'affiche plus sa barre
	//   casque  -> le bouton du casque cesse de commander la lecture
	//   camera  -> le declencheur materiel ne declenche plus rien
	//
	// L'application reçoit quand meme l'evenement -- elle peut donc reagir,
	// afficher, compter -- mais le geste habituel continue de fonctionner.
	// C'est la difference entre « je veux savoir » et « je prends la main ».
	//
	// 📌 Le retour, lui, EST reclame : sans ca le systeme fermerait
	// l'activite sous les pieds du jeu.
	static bool IsSystemKey(NkKey key) {
		switch (key) {
			case NkKey::NK_Key_Media_Volume_Up:
			case NkKey::NK_Key_Media_Volume_Down:
			case NkKey::NK_Key_Media_Mute:
			case NkKey::NK_Key_Media_Play_Pause:
			case NkKey::NK_Key_Media_Stop:
			case NkKey::NK_Key_Media_Next:
			case NkKey::NK_Key_Media_Prev:
			case NkKey::NK_Key_Headset_Hook:
			case NkKey::NK_Key_Camera:
			case NkKey::NK_Key_Focus:
			case NkKey::NK_Key_Call:
			case NkKey::NK_Key_Endcall:
			case NkKey::NK_Key_Power:
			case NkKey::NK_Key_Home_Button:
			case NkKey::NK_Key_App_Switch:
			// Ajoutes le 2026-09-03 avec l'inventaire : eux aussi appartiennent
			// au systeme. Les reclamer priverait l'utilisateur de son
			// assistant, de sa luminosite ou de sa mise en veille -- pour un
			// jeu qui, la plupart du temps, ne voulait que le savoir.
			case NkKey::NK_Key_Assist:
			case NkKey::NK_Key_Voice_Assist:
			case NkKey::NK_Key_Brightness_Up:
			case NkKey::NK_Key_Brightness_Down:
			case NkKey::NK_Key_Sleep:
			case NkKey::NK_Key_Wakeup:
			case NkKey::NK_Key_Notification:
			case NkKey::NK_Key_Settings:
			case NkKey::NK_Key_Media_Play:
			case NkKey::NK_Key_Media_Pause:
				return true;
			default:
				return false;
		}
	}

	// (25/12/2026) les touchers remis à NKWindow (donc au jeu) : le bilan de la pompe du chargement compare ce compte
	// au début et à la fin du chargement (NkAndroidBilanAttente) ; il ne doit pas bouger pendant le chargement.
	static uint32 gTouchersRemisAuJeu = 0;

	static int32_t OnAndroidInputEvent(android_app * /*app*/, AInputEvent *ev) {
		if (!gAndroidEventSystem || !ev) {
			return 0;
		}

		const int32_t evType = AInputEvent_getType(ev);
		if (evType == AINPUT_EVENT_TYPE_MOTION) {
			++gTouchersRemisAuJeu;
		}
		const int32_t source = AInputEvent_getSource(ev);

		const bool isGamepadSource =
			((source & AINPUT_SOURCE_JOYSTICK) != 0) || ((source & AINPUT_SOURCE_GAMEPAD) != 0);

		if (isGamepadSource) {
			ForwardAndroidGamepadInput(ev);
			return 1;
		}

		NkWindowId targetWinId = ResolveActiveWindowId();
		if (targetWinId != NK_INVALID_WINDOW_ID) {
			gFocusedWindowId = targetWinId;
		}

		if (evType == AINPUT_EVENT_TYPE_KEY) {
			const int32_t keycode = AKeyEvent_getKeyCode(ev);
			const int32_t action = AKeyEvent_getAction(ev);
			const NkKey key = AKeyToNkKey(keycode);
			bool handledKey = false;
			if (key != NkKey::NK_Key_Unknown) {
				NkModifierState mods{};
				const int32_t meta = AKeyEvent_getMetaState(ev);
				mods.shift = (meta & AMETA_SHIFT_ON) != 0;
				mods.ctrl = (meta & AMETA_CTRL_ON) != 0;
				mods.alt = (meta & AMETA_ALT_ON) != 0;

				// L'evenement part TOUJOURS vers l'application ; seul le
				// fait de le RECLAMER au systeme est conditionnel.
				const bool isSystemKey = IsSystemKey(key);
				if (action == AKEY_EVENT_ACTION_DOWN) {
					NkKeyPressEvent event(key, NkScancode::NK_Scancode_Unknown, mods, static_cast<uint32>(keycode));
					gAndroidEventSystem->Enqueue_Public(event, targetWinId);
					handledKey = !isSystemKey;
				} else if (action == AKEY_EVENT_ACTION_UP) {
					NkKeyReleaseEvent event(key, NkScancode::NK_Scancode_Unknown, mods, static_cast<uint32>(keycode));
					gAndroidEventSystem->Enqueue_Public(event, targetWinId);
					handledKey = !isSystemKey;
				}
			}

			// Saisie de texte (clavier logiciel) : convertir la touche pressée en
			// caractère Unicode et émettre NkTextInputEvent. Indépendant du mapping
			// NkKey ci-dessus pour couvrir aussi la ponctuation non mappée.
			uint32 cpProbe = 0;
			if (action == AKEY_EVENT_ACTION_DOWN) {
				const int32_t metaAll = AKeyEvent_getMetaState(ev);
				const uint32 cp = AKeyToUnicode(keycode, metaAll);
				cpProbe = cp;
				if (cp >= 0x20 && cp != 0x7F) {
					NkTextInputEvent textEvent(cp, targetWinId);
					gAndroidEventSystem->Enqueue_Public(textEvent, targetWinId);
					handledKey = true;
				}
			}

			// (06/12/2026, nkora-12) LA SONDE : ce que la file native recoit VRAIMENT. Une action 2
			// (AKEY_EVENT_ACTION_MULTIPLE) porte une chaine de caracteres que l'API native ne sait pas lire : le texte
			// qu'elle transporte est perdu ici, et seule cette ligne le montre.
			if (NkAndroidProbeInput()) {
				__android_log_print(ANDROID_LOG_INFO, "NkSonde",
									"file native : touche action=%d code=%d drapeaux=0x%x meta=0x%x repetition=%d "
									"caractere=%u",
									static_cast<int>(action), static_cast<int>(keycode),
									static_cast<unsigned>(AKeyEvent_getFlags(ev)),
									static_cast<unsigned>(AKeyEvent_getMetaState(ev)),
									static_cast<int>(AKeyEvent_getRepeatCount(ev)), static_cast<unsigned>(cpProbe));
			}

			// Le RETOUR se reclame : sinon le systeme ferme l'activite avant
			// que le jeu ait vu la touche (elle est mise en file). C'est la
			// coquille qui decide de quitter -- voir NkCanvasApp.
			if (keycode == AKEYCODE_BACK || keycode == AKEYCODE_ESCAPE) {
				return 1;
			}
			return handledKey ? 1 : 0;
		}

		if (evType == AINPUT_EVENT_TYPE_MOTION) {
			const int32_t action = AMotionEvent_getAction(ev);
			const int32_t act = action & AMOTION_EVENT_ACTION_MASK;
			const int32_t ptrIdx =
				(action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
			const bool isTouchSource = (source & AINPUT_SOURCE_TOUCHSCREEN) == AINPUT_SOURCE_TOUCHSCREEN ||
									   (source & AINPUT_SOURCE_TOUCHPAD) == AINPUT_SOURCE_TOUCHPAD;
			const bool isMouseSource = (source & AINPUT_SOURCE_MOUSE) == AINPUT_SOURCE_MOUSE;

			NkTouchPoint points[NK_MAX_TOUCH_POINTS];
			uint32 count = 0;

			if (isTouchSource) {
				switch (act) {
					case AMOTION_EVENT_ACTION_DOWN:
					case AMOTION_EVENT_ACTION_POINTER_DOWN: {
						points[0] = AndroidMotionToTouchPoint(ev, ptrIdx, NkTouchPhase::NK_TouchPhase_Began);
						NkTouchBeginEvent event(points, 1);
						gAndroidEventSystem->Enqueue_Public(event, targetWinId);
						break;
					}
					case AMOTION_EVENT_ACTION_MOVE: {
						const int32_t n = static_cast<int32_t>(AMotionEvent_getPointerCount(ev));
						count = 0;
						for (int32_t i = 0; i < n && count < NK_MAX_TOUCH_POINTS; ++i) {
							points[count++] = AndroidMotionToTouchPoint(ev, i, NkTouchPhase::NK_TouchPhase_Moved);
						}
						NkTouchMoveEvent event(points, count);
						gAndroidEventSystem->Enqueue_Public(event, targetWinId);
						break;
					}
					case AMOTION_EVENT_ACTION_UP:
					case AMOTION_EVENT_ACTION_POINTER_UP: {
						points[0] = AndroidMotionToTouchPoint(ev, ptrIdx, NkTouchPhase::NK_TouchPhase_Ended);
						NkTouchEndEvent event(points, 1);
						gAndroidEventSystem->Enqueue_Public(event, targetWinId);
						break;
					}
					case AMOTION_EVENT_ACTION_CANCEL: {
						points[0] = AndroidMotionToTouchPoint(ev, 0, NkTouchPhase::NK_TouchPhase_Cancelled);
						NkTouchCancelEvent event(points, 1);
						gAndroidEventSystem->Enqueue_Public(event, targetWinId);
						break;
					}
					default:
						break;
				}
				return 1;
			}

			if (isMouseSource) {
				const float x = AMotionEvent_getX(ev, 0) * NkSurfaceScale(); // (16/12/2026, nkora-vitesse-10)
				const float y = AMotionEvent_getY(ev, 0) * NkSurfaceScale();
				switch (act) {
					case AMOTION_EVENT_ACTION_MOVE: {
						NkMouseMoveEvent event(static_cast<int32>(x), static_cast<int32>(y), static_cast<int32>(x),
											   static_cast<int32>(y), 0, 0);
						gAndroidEventSystem->Enqueue_Public(event, targetWinId);
						break;
					}
					case AMOTION_EVENT_ACTION_DOWN: {
						NkMouseButtonPressEvent event(NkMouseButton::NK_MouseButton_Left, static_cast<int32>(x),
													  static_cast<int32>(y));
						gAndroidEventSystem->Enqueue_Public(event, targetWinId);
						break;
					}
					case AMOTION_EVENT_ACTION_UP: {
						NkMouseButtonReleaseEvent event(NkMouseButton::NK_MouseButton_Left, static_cast<int32>(x),
														static_cast<int32>(y));
						gAndroidEventSystem->Enqueue_Public(event, targetWinId);
						break;
					}
					default:
						break;
				}
				return 1;
			}
		}

		return 0;
	}

	// =========================================================================
	// (10/12/2026, nkora-unkeny-14) LA FENETRE A GRANDI D'UN COTE : LA BANDE NOIRE DU HAUT
	// =========================================================================
	// Constat (NKORA, emulateur Pixel 6, APK 4) : SHORT_EDGES se pose au premier focus, APRES la creation de la surface
	// (NkAndroidWindow.cpp, NkAndroidRequestCutout). La fenetre passe de 1080x2272 a 1080x2400 (dumpsys : frame
	// [0,0][1080,2400] ; SurfaceFlinger : tampon 1080x2400) MAIS ANativeWindow_getHeight et EGL restent a 2272 : aucun
	// APP_CMD_WINDOW_RESIZED. Le jeu se met en page en 2272 et son glViewport tombe en bas (origine GL en bas) : les 128
	// lignes du haut restent NOIRES. Seule une surface recreee (arriere-plan puis retour) rattrapait la taille.
	// La vue de contenu de NativeActivity, elle, a la vraie taille : la colle la donne par APP_CMD_CONTENT_RECT_CHANGED.
	// Regle : si le contenu a grandi d'UN SEUL cote par rapport a la fenetre native (la decoupe ; pas une rotation, ou
	// les deux cotes changent, ni le clavier, qui retrecit le contenu), la taille des tampons est posee a celle du
	// contenu (ANativeWindow_setBuffersGeometry : getWidth/getHeight et EGL la suivent), puis le redimensionnement et la
	// zone sure, comme APP_CMD_WINDOW_RESIZED. Si les deux cotes different d'une taille posee avant (une rotation), la
	// main est rendue au defaut (0, 0). Une trace « tampons poses » va au logcat (balise NkSortie) pour les bancs.
	// Contre-epreuve : l'APK construit sans ce correctif (export_android5 de nkora-unkeny-13) garde la bande (banc
	// emulateur juger_emu.sh de nkora-unkeny-14).
	// (10/12/2026, nkora-unkeny-14, plus tard) CE CONSTAT ETAIT INCOMPLET : sur l'APK 6, cette regle ne trouve « rien a
	// poser » (contenu 1080x2125, fenetre native 1080x2272) et la bande reste. La vraie cause est la course au premier
	// focus : SHORT_EDGES n'etait jamais pose (voir NkAndroidWindow.cpp, « LA COURSE AU PREMIER FOCUS »). La regle est
	// gardee : sans effet quand la decoupe est posee, et sa trace « [NKWindow] contenu ... » sert au diagnostic.
	static bool sNkBuffersSet = false;

	// =========================================================================
	// (14/12/2026, nkora-clavier-2) LE CLAVIER VIRTUEL : SA HAUTEUR VA AU JEU
	// =========================================================================
	// Constat (NKORA, E04 « Choisis ton joueur », telephone de Rodolf et emulateur, ETAT_nkora-clavier.md) : le clavier
	// couvre le champ du pseudo et la page ne bouge pas. Android le dit pourtant : l'activite est en adjustResize, la vue
	// de contenu RETRECIT quand le clavier s'ouvre (mesure : contenu 1080x1242 pour une fenetre native 1080x2400 ; le bas
	// du contenu, 1389, est le HAUT du clavier en pixels de la fenetre ; au repos 2272, la barre de navigation). La
	// surface du jeu, elle, garde sa taille : le clavier se dessine PAR-DESSUS. NkAndroidFollowContent ne disait rien.
	// Regle : le plus grand bas du contenu vu pour une taille de fenetre est son REPOS (sans clavier ; il se reapprend
	// quand la fenetre change de taille : rotation, decoupe). Le clavier est VISIBLE quand le bas du contenu remonte de
	// plus de 15 % de la hauteur de la fenetre sous ce repos (la barre de navigation, 5 %, n'est pas un clavier) ; sa
	// HAUTEUR est alors la bande que le contenu laisse sous lui, en pixels de la surface : hauteur de la fenetre native
	// - bas du contenu. A chaque changement : NkWindowVirtualKeyboardChangedEvent(visible, hauteur) (le meme evenement
	// que HarmonyOS), une trace « [NKWindow] clavier virtuel » (balise NkSortie) et l'etat reel du clavier pour
	// IsSoftKeyboardVisible (NkAndroidRecordRealKeyboard : un clavier ferme par le retour du systeme n'est plus « visible »).
	// Contre-epreuve : `adb shell setprop debug.nkwindow.mutation clavier-muet` avant le lancement : aucun evenement, la
	// page ne monte plus (banc emulateur B3 de nkora-clavier-2).
	static int32 sNkContentRestBottom = 0;
	static int32 sNkContentRestL = 0;
	static int32 sNkContentRestH = 0;
	static bool sNkKeyboardVisible = false;
	static uint32 sNkKeyboardHeight = 0;

	static void NkAndroidFollowKeyboard(android_app *app, NkWindowId id, int32 fl, int32 fh) {
		const int32 bottom = static_cast<int32>(app->contentRect.bottom);
		if (fl <= 0 || fh <= 0 || bottom <= 0) {
			return;
		}
		if (fl != sNkContentRestL || fh != sNkContentRestH) {
			sNkContentRestL = fl;
			sNkContentRestH = fh;
			sNkContentRestBottom = bottom;
		} else if (bottom > sNkContentRestBottom) {
			sNkContentRestBottom = bottom;
		}
		const bool visible = (sNkContentRestBottom - bottom) * 100 > fh * 15;
		const uint32 height =
			visible && fh > bottom ? static_cast<uint32>(static_cast<float32>(fh - bottom) * NkSurfaceScale()) : 0u; // (16/12/2026, nkora-vitesse-10)
		if (visible == sNkKeyboardVisible && height == sNkKeyboardHeight) {
			return;
		}
		sNkKeyboardVisible = visible;
		sNkKeyboardHeight = height;
		const bool muted = NkAndroidMutationKeyboardMuted();
		__android_log_print(ANDROID_LOG_INFO, "NkSortie",
							"[NKWindow] clavier virtuel : visible=%d hauteur=%u (bas du contenu %d, repos %d, fenetre %dx%d)%s",
							visible ? 1 : 0, height, bottom, sNkContentRestBottom, fl, fh,
							muted ? " ; evenement retenu (mutation clavier-muet)" : "");
		if (muted) {
			return;
		}
		NkAndroidRecordRealKeyboard(visible);
		NkWindowVirtualKeyboardChangedEvent event(visible, height);
		gAndroidEventSystem->Enqueue_Public(event, id);
	}

	static void NkAndroidFollowContent(NkWindow &window, android_app *app, NkWindowId id) {
		if (!app || !window.mData.mNativeWindow || window.mData.mExternal) {
			return;
		}
		const int32 cl = static_cast<int32>(app->contentRect.right - app->contentRect.left);
		const int32 ch = static_cast<int32>(app->contentRect.bottom - app->contentRect.top);
		if (cl <= 0 || ch <= 0) {
			return;
		}
		ANativeWindow *nw = window.mData.mNativeWindow;
		// (16/12/2026, nkora-vitesse-10) la taille REELLE : celle des tampons, sauf pour une surface reduite. Avant : getWidth, getHeight.
		int32 fl = 0, fh = 0;
		NkAndroidRealSize(nw, fl, fh);
		const bool oneSide = (cl == fl && ch > fh) || (ch == fh && cl > fl);
		const bool bothSides = cl != fl && ch != fh;
		const char *what = "rien a poser";
		if (oneSide) {
			NkAndroidSetBuffers(nw, cl, ch); // avant (16/12/2026, nkora-vitesse-10) : ANativeWindow_setBuffersGeometry(nw, cl, ch, ...)
			sNkBuffersSet = true;
			what = "tampons poses a la taille du contenu (la decoupe)";
		} else if (bothSides && (sNkBuffersSet || (NkSurfaceScale() < 1.f && (cl > ch) != (fl > fh)))) {
			NkAndroidSetBuffers(nw, 0, 0); // avant (16/12/2026, nkora-vitesse-10) : ANativeWindow_setBuffersGeometry(nw, 0, 0, ...)
			sNkBuffersSet = false;
			what = "taille posee rendue au defaut (rotation)";
		}
		__android_log_print(ANDROID_LOG_INFO, "NkSortie", "[NKWindow] contenu %dx%d, fenetre native %dx%d : %s", cl, ch,
							fl, fh, what);
		const uint32 prevWidth = window.mData.mWidth;
		const uint32 prevHeight = window.mData.mHeight;
		const auto size = window.GetSize(); // relit la fenetre native (et met mData a jour)
		if (size.x != prevWidth || size.y != prevHeight) {
			window.mData.mPrevWidth = prevWidth;
			window.mData.mPrevHeight = prevHeight;
			NkWindowResizeEvent event(size.x, size.y, prevWidth, prevHeight);
			gAndroidEventSystem->Enqueue_Public(event, id);
			NkAndroidOnDisplayChanged(window);
		}
		// (14/12/2026, nkora-clavier-2) le clavier virtuel, d'apres le meme rectangle (voir NkAndroidFollowKeyboard)
		// NkAndroidFollowKeyboard(app, id, static_cast<int32>(taille.x), static_cast<int32>(taille.y)); (avant la surface reduite)
		NkAndroidRealSize(nw, fl, fh);
		NkAndroidFollowKeyboard(app, id, fl, fh); // (16/12/2026, nkora-vitesse-10)
	}

	static void OnAndroidAppCmd(android_app *app, int32_t cmd) {
		if (!gAndroidEventSystem) {
			return;
		}

		switch (cmd) {
			case APP_CMD_INIT_WINDOW: {
				ForEachAndroidWindow([&](NkWindow &window, NkWindowId id) {
					UpdateWindowNativeSurface(window, app);
					// Masquer les barres système a l'initialisation de la fenetre
					if (window.GetHideSystemUI()) {
						NkAndroidHideSystemUI(app);
					}
					NkWindowShownEvent event;
					gAndroidEventSystem->Enqueue_Public(event, id);
				});
				gFocusedWindowId = ResolveActiveWindowId();
				break;
			}
			case APP_CMD_TERM_WINDOW: {
				ForEachAndroidWindow([&](NkWindow &window, NkWindowId id) {
					UpdateWindowNativeSurface(window, app, true);
					NkWindowHiddenEvent event;
					gAndroidEventSystem->Enqueue_Public(event, id);
				});
				break;
			}
			case APP_CMD_GAINED_FOCUS: {
				// NOTE: La surface a déjà été mise à jour dans APP_CMD_INIT_WINDOW.
				// Ne pas appeler UpdateWindowNativeSurface ici — cela écraserait
				// le pointeur correctement mis à jour avec une valeur potentiellement
				// incohérente selon l'état de app->window à cet instant.
				gFocusedWindowId = ResolveActiveWindowId();

				// Masquer les barres système (status bar + navigation bar) pour fullscreen immersive
				NkAndroidHideSystemUI(app);

				ForEachAndroidWindow([&](NkWindow & /*window*/, NkWindowId id) {
					NkWindowFocusGainedEvent event;
					gAndroidEventSystem->Enqueue_Public(event, id);
				});
				break;
			}
			case APP_CMD_LOST_FOCUS: {
				ForEachAndroidWindow([&](NkWindow & /*window*/, NkWindowId id) {
					NkWindowFocusLostEvent event;
					gAndroidEventSystem->Enqueue_Public(event, id);
				});
				gFocusedWindowId = NK_INVALID_WINDOW_ID;
				break;
			}
			case APP_CMD_WINDOW_RESIZED: {
				ForEachAndroidWindow([&](NkWindow &window, NkWindowId id) {
					const uint32 prevWidth = window.mData.mWidth;
					const uint32 prevHeight = window.mData.mHeight;
					UpdateWindowNativeSurface(window, app);
					// Reappliquer les barres cachees apres redimensionnement
					if (window.GetHideSystemUI()) {
						NkAndroidHideSystemUI(app);
					}
					NkWindowResizeEvent event(window.mData.mWidth, window.mData.mHeight, prevWidth, prevHeight);
					gAndroidEventSystem->Enqueue_Public(event, id);
					// (02/12/2026, unkeny-suite-11) Apres une rotation, la zone sure est recalculee ici (pas encore
					// a APP_CMD_CONFIG_CHANGED) ; l'orientation n'est emise qu'une fois (elle ne change plus).
					NkAndroidOnDisplayChanged(window);
				});
				break;
			}
			case APP_CMD_CONTENT_RECT_CHANGED: {
				// (10/12/2026, nkora-unkeny-14) la vue de contenu a change de taille : voir NkAndroidFollowContent.
				// (15/12/2026, nkora-demarrage-3) ET la zone sure relue : les barres qui se cachent (plein écran immersif) changent
				// le rectangle de contenu, pas la taille de la fenêtre (posée plein écran) ; sans cette relecture, une zone lue
				// barres encore visibles le restait. NkAndroidOnDisplayChanged n'émet que ce qui change.
				// Avant : ForEachAndroidWindow([&](NkWindow &window, NkWindowId id) { NkAndroidFollowContent(window, app, id); });
				ForEachAndroidWindow([&](NkWindow &window, NkWindowId id) {
					NkAndroidFollowContent(window, app, id);
					NkAndroidOnDisplayChanged(window);
				});
				break;
			}
			case APP_CMD_CONFIG_CHANGED: {
				// (02/12/2026, unkeny-suite-11) L'ECRAN A TOURNE (ou la configuration a change) : le manifeste de
				// Jenga declare configChanges=orientation|screenSize, l'activite n'est donc pas recreee et la colle
				// vient de relire app->config. NkWindowOrientationChangedEvent si l'angle ou la forme change.
				ForEachAndroidWindow([&](NkWindow &window, NkWindowId /*id*/) { NkAndroidOnDisplayChanged(window); });
				break;
			}
			case APP_CMD_DESTROY: {
				ForEachAndroidWindow([&](NkWindow & /*window*/, NkWindowId id) {
					NkWindowDestroyEvent event;
					gAndroidEventSystem->Enqueue_Public(event, id);
				});
				break;
			}
			default:
				break;
		}
	}

	bool NkEventSystem::Init() {
		if (mReady) {
			return true;
		}

		mData = memory::NkGetDefaultAllocator().New<NkEventSystemData>();
		if (mData == nullptr)
			return false;

		mTotalEventCount = 0;
		{
			NkScopedSpinLock lock(mQueueMutex);
			mEventQueue.Clear();
		}
		mPumping = false;

		android_app *app = nk_android_global_app;
		if (!app) {
			NKLOGD("NkEventSystem::Init() - nk_android_global_app is null");
			return false;
		}

		mData->mAndroidApp = app;
		gAndroidEventSystem = this;
		gFocusedWindowId = ResolveActiveWindowId();

		app->onAppCmd = OnAndroidAppCmd;
		app->onInputEvent = OnAndroidInputEvent;

		mReady = true;
		return true;
	}

	void NkEventSystem::Shutdown() {
		android_app *app = mData->mAndroidApp ? mData->mAndroidApp : nk_android_global_app;
		if (app) {
			if (app->onAppCmd == OnAndroidAppCmd) {
				app->onAppCmd = nullptr;
			}
			if (app->onInputEvent == OnAndroidInputEvent) {
				app->onInputEvent = nullptr;
			}
		}

		gAndroidEventSystem = nullptr;
		gFocusedWindowId = NK_INVALID_WINDOW_ID;
		mData->mAndroidApp = nullptr;

		ClearAllCallbacks();
		mHidMapper.Clear();
		{
			NkScopedSpinLock lock(mQueueMutex);
			mEventQueue.Clear();
			mCurrentEvent.Reset();
		}
		mWindowCallbacks.Clear();
		mTotalEventCount = 0;
		mPumping = false;
		mPumpThreadId = 0;
		mReady = false;

		memory::NkGetDefaultAllocator().Delete(mData);
		mData = nullptr;
	}

	namespace {
		void NkAndroidRejouerAttente(android_app *app); // (25/12/2026) plus bas, avec la pompe du chargement
	}

	void NkEventSystem::PumpOS() {
		if (mPumping) {
			return;
		}
		mPumping = true;

		android_app *app = mData->mAndroidApp ? mData->mAndroidApp : nk_android_global_app;
		if (!app) {
			mPumping = false;
			return;
		}

		if (!app->looper) {
			mPumping = false;
			return;
		}

		// (25/12/2026) les commandes du cycle de vie notées pendant le chargement, rendues à NKWindow maintenant que le
		// jeu est construit (voir NkAndroidPomperFile)
		NkAndroidRejouerAttente(app);

		int events = 0;
		while (true) {
			android_poll_source *source = nullptr;
			const int pollResult = ALooper_pollOnce(0, nullptr, &events, reinterpret_cast<void **>(&source));
			if (pollResult < 0) {
				break;
			}

			if (source) {
				source->process(app, source);
			}

			if (app->destroyRequested) {
				ForEachAndroidWindow([&](NkWindow & /*window*/, NkWindowId id) {
					NkWindowCloseEvent event(false);
					Enqueue(event, id);
				});
				break;
			}
		}

		mPumping = false;
	}

	// (25/12/2026) LA POMPE DU CHARGEMENT (NKWindow/Core/NkSystemPump.cpp) : le chargement d'un jeu tenait le fil de
	// la colle sans servir sa file (un toucher attendait plus de 5 s : « l'application ne répond pas »). Le fil appelant
	// est-il celui de la colle (son ALooper) ; puis la lecture de la file, qui rend aussi la fenêtre native et sa taille.
	// RIEN N'EST REMIS AU JEU PENDANT CETTE LECTURE : Enqueue livre tout de suite aux rappels de l'application (voir
	// NkEventSystem::DeliverOnPumpThread), et le jeu est à moitié construit (un redimensionnement ou un toucher livré là
	// toucherait un rendu en chantier). Pendant la pompe, la colle appelle donc deux gestionnaires d'attente :
	//   - les commandes du cycle de vie : la colle fait son travail (fenêtre, état, configuration), la commande est
	//     NOTÉE et rejouée vers les gestionnaires de NKWindow par le premier PumpOS de la boucle (le jeu chargé) ;
	//   - les entrées : les touchers sont CONSOMMÉS (Android les tient pour lus : plus d'ANR) et comptés, jamais remis ;
	//     les touches sont rendues au système (volume, retour : son geste par défaut).
	// Contre-épreuve `setprop debug.nkwindow.mutation pompedirecte` : la pompe garde les gestionnaires de NKWindow (les
	// événements arrivent au jeu pendant le chargement ; le bilan le compte).
	namespace {
		struct NkAndroidWait {
				int32_t commandes[32];
				uint32 nbCommandes = 0;
				uint32 commandesVues = 0;
				uint32 touchers = 0;
				uint32 touches = 0;
		};
		NkAndroidWait gAttente;

		void OnAttenteAppCmd(android_app * /*app*/, int32_t cmd) {
			++gAttente.commandesVues;
			if (gAttente.nbCommandes > 0 && gAttente.commandes[gAttente.nbCommandes - 1] == cmd) {
				return; // la même commande deux fois de suite : une seule relecture suffit (l'état est relu au rejeu)
			}
			if (gAttente.nbCommandes < 32) {
				gAttente.commandes[gAttente.nbCommandes++] = cmd;
			} else {
				gAttente.commandes[31] = cmd; // plein : la dernière place suit la commande la plus récente
			}
		}

		int32_t OnAttenteInputEvent(android_app * /*app*/, AInputEvent *ev) {
			if (AInputEvent_getType(ev) == AINPUT_EVENT_TYPE_MOTION) {
				++gAttente.touchers;
				return 1;
			}
			++gAttente.touches;
			return 0;
		}

		// Le premier PumpOS de la boucle : les commandes notées pendant le chargement, rejouées dans l'ordre.
		void NkAndroidRejouerAttente(android_app *app) {
			if (gAttente.nbCommandes == 0) {
				return;
			}
			const uint32 n = gAttente.nbCommandes;
			gAttente.nbCommandes = 0;
			bool detruite = false;
			for (uint32 i = 0; i < n; ++i) {
				OnAndroidAppCmd(app, gAttente.commandes[i]);
				detruite = detruite || gAttente.commandes[i] == APP_CMD_DESTROY;
			}
			// la fermeture demandée pendant le chargement : ce que PumpOS aurait mis en file
			if (detruite && gAndroidEventSystem) {
				ForEachAndroidWindow([&](NkWindow & /*window*/, NkWindowId id) {
					NkWindowCloseEvent event(false);
					gAndroidEventSystem->Enqueue_Public(event, id);
				});
			}
			__android_log_print(ANDROID_LOG_INFO, "NkChargement", "commandes du chargement rejouees par la boucle : %u",
								(unsigned)n);
		}
	} // namespace

	bool NkAndroidFilDeLaFenetre() noexcept {
		android_app *app = nk_android_global_app;
		return app != nullptr && app->looper != nullptr && ALooper_forThread() == app->looper;
	}

	void NkAndroidPomperFile(bool directe, void **fenetreNative, int32 *width, int32 *height) noexcept {
		*fenetreNative = nullptr;
		*width = 0;
		*height = 0;
		android_app *app = nk_android_global_app;
		if (!app || !app->looper) {
			return;
		}
		if (!app->destroyRequested) {
			void (*cmdAvant)(android_app *, int32_t) = app->onAppCmd;
			int32_t (*entreeAvant)(android_app *, AInputEvent *) = app->onInputEvent;
			if (!directe) {
				app->onAppCmd = OnAttenteAppCmd;
				app->onInputEvent = OnAttenteInputEvent;
			}
			int events = 0;
			while (true) {
				android_poll_source *source = nullptr;
				const int pollResult = ALooper_pollOnce(0, nullptr, &events, reinterpret_cast<void **>(&source));
				if (pollResult < 0) {
					break;
				}
				if (source) {
					source->process(app, source);
				}
				if (app->destroyRequested) {
					break; // la commande est notée : le rejeu met la fermeture en file
				}
			}
			app->onAppCmd = cmdAvant;
			app->onInputEvent = entreeAvant;
		}
		if (app->window) {
			*fenetreNative = app->window;
			*width = static_cast<int32>(ANativeWindow_getWidth(app->window));
			*height = static_cast<int32>(ANativeWindow_getHeight(app->window));
		}
	}

	// Le bilan du chargement : ce que la pompe a consommé ou noté, et les événements remis au jeu jusqu'ici.
	void NkAndroidBilanAttente(uint32 *touchers, uint32 *touches, uint32 *commandes, uint64 *livres,
							   uint32 *touchersRemis) noexcept {
		*touchers = gAttente.touchers;
		*touches = gAttente.touches;
		*commandes = gAttente.commandesVues;
		*livres = gAndroidEventSystem ? gAndroidEventSystem->GetTotalEventCount() : 0u;
		*touchersRemis = gTouchersRemisAuJeu;
	}

	const char *NkEventSystem::GetPlatformName() const noexcept {
		return "Android";
	}

	void NkEventSystem::Enqueue_Public(NkEvent &evt, NkWindowId winId) {
		Enqueue(evt, winId);
	}

	static NkString JStringToUtf8(JNIEnv *env, jstring value) {
		if (!env || !value) {
			return {};
		}

		const char *raw = env->GetStringUTFChars(value, nullptr);
		if (!raw) {
			return {};
		}

		NkString utf8(raw);
		env->ReleaseStringUTFChars(value, raw);
		return utf8;
	}

} // namespace nkentseu

extern "C" JNIEXPORT void JNICALL Java_com_nkentseu_nkwindow_NkAndroidDropBridge_nativeDragEnter(
	JNIEnv * /*env*/, jclass /*clazz*/, jlong windowId, jfloat x, jfloat y, jint numItems, jboolean hasText,
	jboolean hasImage) {
	const nkentseu::NkWindowId target = nkentseu::ResolveDropWindowId(static_cast<nkentseu::NkWindowId>(windowId));
	if (target == nkentseu::NK_INVALID_WINDOW_ID) {
		return;
	}

	nkentseu::NkAndroidDropTarget::DispatchDragEnter(target, x, y,
													 static_cast<nkentseu::uint32>(numItems < 0 ? 0 : numItems),
													 hasText == JNI_TRUE, hasImage == JNI_TRUE);
}

extern "C" JNIEXPORT void JNICALL Java_com_nkentseu_nkwindow_NkAndroidDropBridge_nativeDragOver(JNIEnv * /*env*/,
																								jclass /*clazz*/,
																								jlong windowId,
																								jfloat x, jfloat y) {
	const nkentseu::NkWindowId target = nkentseu::ResolveDropWindowId(static_cast<nkentseu::NkWindowId>(windowId));
	if (target == nkentseu::NK_INVALID_WINDOW_ID) {
		return;
	}

	nkentseu::NkAndroidDropTarget::DispatchDragOver(target, x, y);
}

extern "C" JNIEXPORT void JNICALL Java_com_nkentseu_nkwindow_NkAndroidDropBridge_nativeDragLeave(JNIEnv * /*env*/,
																								 jclass /*clazz*/,
																								 jlong windowId) {
	const nkentseu::NkWindowId target = nkentseu::ResolveDropWindowId(static_cast<nkentseu::NkWindowId>(windowId));
	if (target == nkentseu::NK_INVALID_WINDOW_ID) {
		return;
	}

	nkentseu::NkAndroidDropTarget::DispatchDragLeave(target);
}

extern "C" JNIEXPORT void JNICALL Java_com_nkentseu_nkwindow_NkAndroidDropBridge_nativeDropText(
	JNIEnv *env, jclass /*clazz*/, jlong windowId, jfloat x, jfloat y, jstring text, jstring mimeType) {
	const nkentseu::NkWindowId target = nkentseu::ResolveDropWindowId(static_cast<nkentseu::NkWindowId>(windowId));
	if (target == nkentseu::NK_INVALID_WINDOW_ID) {
		return;
	}

	const nkentseu::NkString textUtf8 = nkentseu::JStringToUtf8(env, text);
	const nkentseu::NkString mimeUtf8 = nkentseu::JStringToUtf8(env, mimeType);
	nkentseu::NkAndroidDropTarget::DispatchDropText(target, x, y, textUtf8, mimeUtf8);
}

extern "C" JNIEXPORT void JNICALL Java_com_nkentseu_nkwindow_NkAndroidDropBridge_nativeDropFiles(
	JNIEnv *env, jclass /*clazz*/, jlong windowId, jfloat x, jfloat y, jobjectArray paths) {
	const nkentseu::NkWindowId target = nkentseu::ResolveDropWindowId(static_cast<nkentseu::NkWindowId>(windowId));
	if (target == nkentseu::NK_INVALID_WINDOW_ID || !env) {
		return;
	}

	nkentseu::NkVector<nkentseu::NkString> utf8Paths;
	if (paths) {
		const jsize count = env->GetArrayLength(paths);
		utf8Paths.Reserve(static_cast<size_t>(count));

		for (jsize i = 0; i < count; ++i) {
			jobject obj = env->GetObjectArrayElement(paths, i);
			jstring str = static_cast<jstring>(obj);
			utf8Paths.PushBack(nkentseu::JStringToUtf8(env, str));
			env->DeleteLocalRef(str);
		}
	}

	nkentseu::NkAndroidDropTarget::DispatchDropFiles(target, x, y, utf8Paths);
}

#endif // NKENTSEU_PLATFORM_ANDROID