// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkAndroidWindow.cpp - NkWindow implementation for Android
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_ANDROID)

#include "NKWindow/Platform/Android/NkAndroidWindow.h"
#include "NKWindow/Platform/Android/NkAndroidDropTarget.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKLogger/NkLog.h" // SetMousePositionClient DIT ses refus : jamais un repli muet
#include "NKWindow/Core/NkWindowAudit.h" // refus NOMME (NK_WindowProp_Bg_Color)
#include "NKWindow/Core/NkWESystem.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h" // (02/12/2026, unkeny-suite-11) l'orientation et la zone sure, emises
#include "NKMemory/NkAllocator.h" // NkGetDefaultAllocator().New/Delete (regle maison : pas de new/delete)
#include "NKCore/NkAtomic.h"
#include "NKFileSystem/NkFile.h"

#include <android/configuration.h>
#include <android/log.h>
#include <sys/system_properties.h> // (15/12/2026, nkora-demarrage-3) debug.nkwindow.mutation (zone-sure-stable)
#include <android/native_window.h>
#include <android/native_activity.h>
#include <android/window.h>
#include <android_native_app_glue.h>
#include <jni.h>

#include "NKWindow/Core/NkReducedSurface.h" // (16/12/2026, nkora-vitesse-10)

namespace nkentseu {
	using namespace math;

	android_app *nk_android_global_app = nullptr;
	static NkSpinLock sAndroidWindowsMutex;
	static NkWindow *sAndroidLastWindow = nullptr;

	// Function-local statics avoid static init order fiasco with NkAllocator.
	static NkVector<NkWindow *> &AndroidWindows() {
		static NkVector<NkWindow *> sVec;
		return sVec;
	}

	static NkUnorderedMap<NkWindowId, NkWindow *> &AndroidWindowById() {
		static NkUnorderedMap<NkWindowId, NkWindow *> sMap;
		if (sMap.BucketCount() == 0) {
			sMap.Rehash(32);
		}
		return sMap;
	}

	NkWindow *NkAndroidFindWindowById(NkWindowId id) {
		NkScopedSpinLock lock(sAndroidWindowsMutex);
		auto *win = AndroidWindowById().Find(id);
		return win ? *win : nullptr;
	}

	NkVector<NkWindow *> NkAndroidGetWindowsSnapshot() {
		NkScopedSpinLock lock(sAndroidWindowsMutex);
		return AndroidWindows();
	}

	NkWindow *NkAndroidGetLastWindow() {
		NkScopedSpinLock lock(sAndroidWindowsMutex);
		return sAndroidLastWindow;
	}

	void NkAndroidRegisterWindow(NkWindow *window) {
		if (!window)
			return;
		const NkWindowId id = window->GetId();
		if (id == NK_INVALID_WINDOW_ID)
			return;

		NkScopedSpinLock lock(sAndroidWindowsMutex);
		auto &windows = AndroidWindows();
		bool found = false;
		for (uint32 i = 0; i < windows.Size(); ++i) {
			if (windows[i] == window) {
				found = true;
				break;
			}
		}
		if (!found)
			windows.PushBack(window);
		AndroidWindowById()[id] = window;
		sAndroidLastWindow = window;
	}

	void NkAndroidUnregisterWindow(NkWindow *window) {
		if (!window)
			return;

		NkScopedSpinLock lock(sAndroidWindowsMutex);
		auto &windows = AndroidWindows();

		// Remove window from vector
		for (uint32 i = 0; i < windows.Size(); ++i) {
			if (windows[i] == window) {
				windows.Erase(windows.begin() + i);
				break;
			}
		}

		// Remove from map
		NkWindowId staleId = NK_INVALID_WINDOW_ID;
		AndroidWindowById().ForEach([&](NkWindowId id, NkWindow *const &v) {
			if (v == window && staleId == NK_INVALID_WINDOW_ID)
				staleId = id;
		});
		if (staleId != NK_INVALID_WINDOW_ID) {
			AndroidWindowById().Erase(staleId);
		}

		if (sAndroidLastWindow == window) {
			sAndroidLastWindow = windows.Empty() ? nullptr : windows.Back();
		}
	}

	static bool NkAndroidAcquireJniEnv(android_app *app, JNIEnv **outEnv, bool *outAttached) {
		if (!app || !app->activity || !app->activity->vm || !outEnv || !outAttached) {
			return false;
		}

		*outEnv = nullptr;
		*outAttached = false;

		JavaVM *vm = app->activity->vm;
		if (vm->GetEnv(reinterpret_cast<void **>(outEnv), JNI_VERSION_1_6) == JNI_OK) {
			return *outEnv != nullptr;
		}

		if (vm->AttachCurrentThread(outEnv, nullptr) != JNI_OK || !*outEnv) {
			return false;
		}

		*outAttached = true;
		return true;
	}

	static void NkAndroidReleaseJniEnv(android_app *app, bool attached) {
		if (!attached || !app || !app->activity || !app->activity->vm) {
			return;
		}
		app->activity->vm->DetachCurrentThread();
	}

	// =========================================================================
	// CE QUE LE SYSTEME REFUSE DE LIVRER, IL ACCEPTE SOUVENT DE LE FAIRE
	// =========================================================================
	// Android ne livre JAMAIS a une application les touches ACCUEIL,
	// APPLICATIONS RECENTES, POWER, VEILLE et REVEIL. C'est une decision du
	// systeme, et aucun mappage n'y changera rien.
	//
	// ⚠️ MAIS « ne pas recevoir la touche » n'est pas « ne rien pouvoir
	// faire », et s'arreter au premier constat, c'est repondre a une question
	// plus etroite que celle qu'on pose. Ce qui suit obtient le RESULTAT que
	// l'on cherchait, par une autre porte -- et sans une ligne de Java a nous.

	// ── EMPECHER LA VEILLE ──────────────────────────────────────────────
	// FLAG_KEEP_SCREEN_ON (0x00000080) : tant qu'il est pose, l'ecran ne
	// s'eteint pas tout seul. C'est ce qu'un jeu veut pendant une partie --
	// et ce qu'il doit RETIRER en la quittant, sinon il vide la batterie
	// d'un utilisateur qui a repose son telephone.
	//
	// 📌 Pose sur la FENETRE, donc via `getWindow().addFlags(...)`. Et il faut
	// le faire sur le fil de l'interface : `runOnUiThread` prend un Runnable,
	// une classe Java qu'on ne peut pas sous-classer sans dex. On passe donc
	// par `ANativeActivity_setWindowFlags`, qui fait exactement cela depuis le
	// natif -- c'est la fonction que le NDK expose pour ce cas precis.
	bool NkAndroidKeepScreenOn(android_app *app, bool active) {
		if (!app || !app->activity) {
			return false;
		}
		const uint32 kKeepScreenOn = 0x00000080u; // AWINDOW_FLAG_KEEP_SCREEN_ON
		ANativeActivity_setWindowFlags(app->activity, active ? kKeepScreenOn : 0u,
									   active ? 0u : kKeepScreenOn);
		logger.Infof("[NkAndroidWindow] ecran maintenu allume : %s\n", active ? "oui" : "non");
		return true;
	}

	// ── BLOQUER ACCUEIL ET RECENTES ─────────────────────────────────────
	// `Activity.startLockTask()` epingle l'ecran : les boutons accueil et
	// applications recentes cessent de sortir de l'application. C'est la
	// reponse REELLE a « je veux ces boutons » -- non pas les recevoir, mais
	// les neutraliser, ce qui est ce qu'on voulait en les demandant.
	//
	// ⚠️ ET LE SYSTEME NE SE LAISSE PAS PRENDRE ENTIEREMENT : hors mode
	// « proprietaire d'appareil », Android affiche une confirmation et laisse
	// une sortie (appui long sur Retour + Recentes). C'est deliberé de sa
	// part, et c'est bien : une application qui pourrait sequestrer un
	// telephone serait une arme. On documente la limite au lieu de la
	// contourner.
	//
	// 📌 Usage prevu : un mode enfant (Mou), une demonstration en salon, un
	// examen. Pas un jeu ordinaire.
	bool NkAndroidFinishActivity(android_app *app) {
		if (!app || !app->activity) {
			return false;
		}
		ANativeActivity_finish(app->activity);
		return true;
	}

	bool NkAndroidPinScreen(android_app *app, bool active) {
		if (!app || !app->activity || !app->activity->clazz) {
			return false;
		}
		JNIEnv *env = nullptr;
		bool attached = false;
		if (!NkAndroidAcquireJniEnv(app, &env, &attached)) {
			return false;
		}
		bool ok = false;
		jobject activity = app->activity->clazz;
		jclass cls = env->GetObjectClass(activity);
		if (cls) {
			jmethodID m = env->GetMethodID(cls, active ? "startLockTask" : "stopLockTask", "()V");
			if (m) {
				env->CallVoidMethod(activity, m);
				ok = !env->ExceptionCheck();
			}
			if (env->ExceptionCheck()) {
				env->ExceptionClear();
			}
			env->DeleteLocalRef(cls);
		}
		NkAndroidReleaseJniEnv(app, attached);
		logger.Infof("[NkAndroidWindow] epinglage d'ecran %s : %s\n", active ? "demande" : "leve",
					 ok ? "accepte" : "REFUSE");
		return ok;
	}

	// ── SAVOIR POURQUOI ON EST PARTI ────────────────────────────────────
	// `PowerManager.isInteractive()` dit si l'ecran est allume. Interrogee au
	// moment ou l'application passe en arriere-plan, elle separe deux causes
	// que rien d'autre ne distingue :
	//
	//   ecran ETEINT -> bouton power, ou veille automatique
	//   ecran ALLUME -> accueil, recentes, ou une autre application
	//
	// ⚠️ ET ELLE NE SEPARE PAS ACCUEIL DE RECENTES. Aucune API publique ne le
	// fait. On rend donc ce qu'on sait, jamais ce qu'on suppose -- un
	// « probablement accueil » serait une invention que l'appelant croirait.
	//
	// 📌 `isInteractive` existe depuis l'API 20 ; avant, c'etait `isScreenOn`.
	// On essaie la recente, puis l'ancienne : un repli qui CHANGE de methode,
	// pas un repli qui invente une reponse.
	bool NkAndroidScreenOn(android_app *app, bool *out_of_service) {
		if (out_of_service) {
			*out_of_service = true; // on ne sait pas, jusqu'a preuve du contraire
		}
		if (!app || !app->activity || !app->activity->clazz) {
			return true;
		}
		JNIEnv *env = nullptr;
		bool attached = false;
		if (!NkAndroidAcquireJniEnv(app, &env, &attached)) {
			return true;
		}
		bool on = true;
		jobject activity = app->activity->clazz;
		jclass actClass = env->GetObjectClass(activity);
		if (actClass) {
			jmethodID getSvc = env->GetMethodID(actClass, "getSystemService",
												"(Ljava/lang/String;)Ljava/lang/Object;");
			if (getSvc) {
				jstring name = env->NewStringUTF("power");
				jobject pm = env->CallObjectMethod(activity, getSvc, name);
				if (pm && !env->ExceptionCheck()) {
					jclass pmClass = env->GetObjectClass(pm);
					jmethodID m = env->GetMethodID(pmClass, "isInteractive", "()Z");
					if (env->ExceptionCheck()) {
						env->ExceptionClear();
						m = env->GetMethodID(pmClass, "isScreenOn", "()Z"); // avant l'API 20
						if (env->ExceptionCheck()) {
							env->ExceptionClear();
							m = nullptr;
						}
					}
					if (m) {
						on = (env->CallBooleanMethod(pm, m) == JNI_TRUE);
						if (!env->ExceptionCheck() && out_of_service) {
							*out_of_service = false; // la reponse est REELLE
						}
					}
					env->DeleteLocalRef(pmClass);
					env->DeleteLocalRef(pm);
				}
				env->DeleteLocalRef(name);
			}
			if (env->ExceptionCheck()) {
				env->ExceptionClear();
			}
			env->DeleteLocalRef(actClass);
		}
		NkAndroidReleaseJniEnv(app, attached);
		return on;
	}

	// =========================================================================
	// La bascule de volume regle le flux MEDIA, meme quand l'application se tait
	// =========================================================================
	//
	// ⚠️ ON AVAIT ECRIT (NKAudio, 02/09) QUE C'ETAIT IMPOSSIBLE SANS JAVA. Faux :
	// `hasCode="false"` veut dire « pas de classes.dex A NOUS », pas « pas
	// d'objet Activity ». La NativeActivity est une Activity du framework, et
	// ses methodes publiques se demandent d'ici par JNI -- exactement comme
	// `getWindow` deux fonctions plus bas.
	//
	// Sans cet appel, la bascule suit le flux ACTIF : tant qu'aucun son n'a
	// joue, elle regle la SONNERIE, et l'utilisateur conclut que « les touches
	// de volume n'ont aucun effet sur le jeu » (Rodolf, 02/09). Avec lui, elle
	// regle le flux media des le demarrage, son ou pas.
	//
	// STREAM_MUSIC = 3 (android.media.AudioManager). On ne le lit pas par
	// reflexion : c'est une constante d'API publique, gelee depuis l'API 1.
	bool NkAndroidSetVolumeControlStream(android_app *app) {
		if (!app || !app->activity || !app->activity->clazz) {
			return false;
		}
		JNIEnv *env = nullptr;
		bool attached = false;
		if (!NkAndroidAcquireJniEnv(app, &env, &attached)) {
			return false;
		}
		bool ok = false;
		jobject activity = app->activity->clazz;
		jclass actClass = env->GetObjectClass(activity);
		if (actClass) {
			jmethodID m = env->GetMethodID(actClass, "setVolumeControlStream", "(I)V");
			if (m) {
				env->CallVoidMethod(activity, m, static_cast<jint>(3));
				ok = !env->ExceptionCheck();
			}
			if (env->ExceptionCheck()) {
				env->ExceptionClear();
			}
			env->DeleteLocalRef(actClass);
		}
		NkAndroidReleaseJniEnv(app, attached);
		if (!ok) {
			logger.Warn("[NkAndroidWindow] setVolumeControlStream(STREAM_MUSIC) a echoue : la bascule "
						"de volume suivra le flux actif");
		}
		return ok;
	}

	// =========================================================================
	// Masquage des barres système (status bar + navigation bar) via JNI
	// =========================================================================

	bool NkAndroidHideSystemUI(android_app *app) {
		if (!app || !app->activity || !app->activity->clazz) {
			return false;
		}

		JNIEnv *env = nullptr;
		bool attached = false;
		if (!NkAndroidAcquireJniEnv(app, &env, &attached)) {
			return false;
		}

#if defined(AWINDOW_FLAG_FULLSCREEN)
		ANativeActivity_setWindowFlags(app->activity, AWINDOW_FLAG_FULLSCREEN, 0);
#endif

		bool ok = false;
		jobject activity = app->activity->clazz;
		jclass actClass = env->GetObjectClass(activity);
		if (actClass) {
			jmethodID getWindow = env->GetMethodID(actClass, "getWindow", "()Landroid/view/Window;");
			if (getWindow) {
				jobject windowObj = env->CallObjectMethod(activity, getWindow);
				if (windowObj && !env->ExceptionCheck()) {
					jclass windowClass = env->GetObjectClass(windowObj);
					if (windowClass) {
						// API 30+ : cacher status bar + navigation bar via WindowInsetsController.
						jmethodID getInsetsController = env->GetMethodID(windowClass, "getInsetsController",
																		 "()Landroid/view/WindowInsetsController;");
						if (env->ExceptionCheck()) {
							env->ExceptionClear();
							getInsetsController = nullptr;
						}
						if (getInsetsController) {
							jobject controller = env->CallObjectMethod(windowObj, getInsetsController);
							if (controller && !env->ExceptionCheck()) {
								jclass controllerClass = env->GetObjectClass(controller);
								jclass typeClass = env->FindClass("android/view/WindowInsets$Type");
								if (env->ExceptionCheck()) {
									env->ExceptionClear();
									typeClass = nullptr;
								}

								if (controllerClass && typeClass) {
									jmethodID hideBars = env->GetMethodID(controllerClass, "hide", "(I)V");
									if (env->ExceptionCheck()) {
										env->ExceptionClear();
										hideBars = nullptr;
									}
									jmethodID setBehavior =
										env->GetMethodID(controllerClass, "setSystemBarsBehavior", "(I)V");
									if (env->ExceptionCheck()) {
										env->ExceptionClear();
										setBehavior = nullptr;
									}
									jmethodID systemBars = env->GetStaticMethodID(typeClass, "systemBars", "()I");
									if (env->ExceptionCheck()) {
										env->ExceptionClear();
										systemBars = nullptr;
									}

									jint bars = 0;
									if (systemBars) {
										bars = env->CallStaticIntMethod(typeClass, systemBars);
										if (env->ExceptionCheck()) {
											env->ExceptionClear();
											bars = 0;
										}
									}
									if (setBehavior) {
										env->CallVoidMethod(controller, setBehavior, 2);
										if (env->ExceptionCheck()) {
											env->ExceptionClear();
										}
									}
									if (hideBars && bars != 0) {
										env->CallVoidMethod(controller, hideBars, bars);
										if (!env->ExceptionCheck()) {
											ok = true;
										} else {
											env->ExceptionClear();
										}
									}
								}

								if (typeClass) {
									env->DeleteLocalRef(typeClass);
								}
								if (controllerClass) {
									env->DeleteLocalRef(controllerClass);
								}
								env->DeleteLocalRef(controller);
							} else {
								env->ExceptionClear();
							}
						}

						// Appel à DecorView
						jmethodID getDecorView = env->GetMethodID(windowClass, "getDecorView", "()Landroid/view/View;");
						if (getDecorView) {
							jobject decorView = env->CallObjectMethod(windowObj, getDecorView);
							if (decorView && !env->ExceptionCheck()) {
								jclass viewClass = env->GetObjectClass(decorView);
								if (viewClass) {
									// setSystemUiVisibility(flags)
									// Flags: LOW_PROFILE=1, HIDE_NAVIGATION=2, FULLSCREEN=4,
									// LAYOUT_STABLE=256, LAYOUT_HIDE_NAVIGATION=512,
									// LAYOUT_FULLSCREEN=1024, IMMERSIVE=2048,
									// IMMERSIVE_STICKY=4096.
									jmethodID setSystemUiVis =
										env->GetMethodID(viewClass, "setSystemUiVisibility", "(I)V");
									if (setSystemUiVis) {
										jint flags = 1 | 2 | 4 | 256 | 512 | 1024 | 2048 | 4096;
										env->CallVoidMethod(decorView, setSystemUiVis, flags);
										if (!env->ExceptionCheck()) {
											ok = true;
										} else {
											env->ExceptionClear();
										}
									}
									env->DeleteLocalRef(viewClass);
								}
								env->DeleteLocalRef(decorView);
							} else {
								env->ExceptionClear();
							}
						}
						env->DeleteLocalRef(windowClass);
					}
					env->DeleteLocalRef(windowObj);
				} else {
					env->ExceptionClear();
				}
			}
			env->DeleteLocalRef(actClass);
		}

		NkAndroidReleaseJniEnv(app, attached);
		return ok;
	}

	/// (15/12/2026, nkora-demarrage-3) La contre-épreuve de la zone sure : `adb shell setprop debug.nkwindow.mutation
	/// zone-sure-stable` AVANT le lancement rend les retraits STABLES (les barres comptées même cachées, le défaut vu sur le
	/// téléphone de Rodolf). Lue une fois.
	static bool NkAndroidMutationZoneSureStable() {
		static int32 cache = -1;
		if (cache < 0) {
			char value[PROP_VALUE_MAX] = {0};
			const int lu = __system_property_get("debug.nkwindow.mutation", value);
			const char *expected = "zone-sure-stable";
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

	/// (15/12/2026, nkora-demarrage-3) API 30 et plus : les retraits des barres VISIBLES seulement,
	/// WindowInsets.getInsets(WindowInsets.Type.systemBars()) (une barre cachée compte 0). Faux si l'appel échoue (l'appelant
	/// reprend alors getSystemWindowInset*).
	static bool NkAndroidVisibleBars(JNIEnv *env, jobject insetsObj, jclass insetsClass, NkSafeAreaInsets &bars) {
		jclass typeClass = env->FindClass("android/view/WindowInsets$Type");
		if (!typeClass || env->ExceptionCheck()) {
			env->ExceptionClear();
			return false;
		}
		jmethodID systemBars = env->GetStaticMethodID(typeClass, "systemBars", "()I");
		if (!systemBars || env->ExceptionCheck()) {
			env->ExceptionClear();
			env->DeleteLocalRef(typeClass);
			return false;
		}
		const jint mask = env->CallStaticIntMethod(typeClass, systemBars);
		env->DeleteLocalRef(typeClass);
		if (env->ExceptionCheck()) {
			env->ExceptionClear();
			return false;
		}
		jmethodID getInsets = env->GetMethodID(insetsClass, "getInsets", "(I)Landroid/graphics/Insets;");
		if (!getInsets || env->ExceptionCheck()) {
			env->ExceptionClear();
			return false;
		}
		jobject insets = env->CallObjectMethod(insetsObj, getInsets, mask);
		if (!insets || env->ExceptionCheck()) {
			env->ExceptionClear();
			return false;
		}
		jclass insetsClass = env->GetObjectClass(insets);
		bool ok = insetsClass != nullptr;
		if (ok) {
			const jfieldID top = env->GetFieldID(insetsClass, "top", "I");
			const jfieldID bottom = env->GetFieldID(insetsClass, "bottom", "I");
			const jfieldID left = env->GetFieldID(insetsClass, "left", "I");
			const jfieldID right = env->GetFieldID(insetsClass, "right", "I");
			ok = top && bottom && left && right && !env->ExceptionCheck();
			if (ok) {
				bars.top = static_cast<float>(env->GetIntField(insets, top));
				bars.bottom = static_cast<float>(env->GetIntField(insets, bottom));
				bars.left = static_cast<float>(env->GetIntField(insets, left));
				bars.right = static_cast<float>(env->GetIntField(insets, right));
			}
			env->ExceptionClear();
			env->DeleteLocalRef(insetsClass);
		}
		env->DeleteLocalRef(insets);
		return ok;
	}

	/// (15/12/2026, nkora-demarrage-3) Avant l'API 30 : les drapeaux de l'interface système de la fenêtre
	/// (View.getWindowSystemUiVisibility) ; 0 si l'appel échoue (rien n'est retiré des retraits lus).
	static int32 NkAndroidSystemVisibility(JNIEnv *env, jobject decorView) {
		if (!decorView) {
			return 0;
		}
		jclass viewClass = env->GetObjectClass(decorView);
		if (!viewClass) {
			return 0;
		}
		jmethodID read = env->GetMethodID(viewClass, "getWindowSystemUiVisibility", "()I");
		env->DeleteLocalRef(viewClass);
		if (!read || env->ExceptionCheck()) {
			env->ExceptionClear();
			return 0;
		}
		const jint vis = env->CallIntMethod(decorView, read);
		if (env->ExceptionCheck()) {
			env->ExceptionClear();
			return 0;
		}
		return static_cast<int32>(vis);
	}

	static void NkAndroidUpdateSafeArea(NkWindow &window) {
		window.mData.mSafeArea = {};

		android_app *app = window.mData.mAndroidApp;
		if (!app || !app->activity || !app->activity->clazz) {
			return;
		}

		JNIEnv *env = nullptr;
		bool attached = false;
		if (!NkAndroidAcquireJniEnv(app, &env, &attached)) {
			return;
		}

		jobject activity = app->activity->clazz;
		jclass actClass = env->GetObjectClass(activity);
		if (!actClass) {
			NkAndroidReleaseJniEnv(app, attached);
			return;
		}

		jobject windowObj = nullptr;
		jobject decorView = nullptr;
		jobject insetsObj = nullptr;
		jclass insetsClass = nullptr;
		// (15/12/2026, nkora-demarrage-3) lus dans la boucle, tracés après elle (voir « LA TRACE DE LA ZONE SURE »)
		const int32 api = app->activity->sdkVersion;
		const bool stable = NkAndroidMutationZoneSureStable();
		NkSafeAreaInsets bars{};
		NkSafeAreaInsets cutoutInsets{};

		do {
			jmethodID getWindow = env->GetMethodID(actClass, "getWindow", "()Landroid/view/Window;");
			if (!getWindow) {
				break;
			}

			windowObj = env->CallObjectMethod(activity, getWindow);
			if (!windowObj || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}

			jclass windowClass = env->GetObjectClass(windowObj);
			if (!windowClass) {
				break;
			}

			jmethodID getDecorView = env->GetMethodID(windowClass, "getDecorView", "()Landroid/view/View;");
			env->DeleteLocalRef(windowClass);
			if (!getDecorView) {
				break;
			}

			decorView = env->CallObjectMethod(windowObj, getDecorView);
			if (!decorView || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}

			jclass viewClass = env->GetObjectClass(decorView);
			if (!viewClass) {
				break;
			}

			jmethodID getRootInsets =
				env->GetMethodID(viewClass, "getRootWindowInsets", "()Landroid/view/WindowInsets;");
			env->DeleteLocalRef(viewClass);
			if (!getRootInsets) {
				break;
			}

			insetsObj = env->CallObjectMethod(decorView, getRootInsets);
			if (!insetsObj || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}

			insetsClass = env->GetObjectClass(insetsObj);
			if (!insetsClass) {
				break;
			}

			auto getInset = [&](const char *methodName) -> float {
				jmethodID method = env->GetMethodID(insetsClass, methodName, "()I");
				if (!method) {
					return 0.0f;
				}
				jint value = env->CallIntMethod(insetsObj, method);
				if (env->ExceptionCheck()) {
					env->ExceptionClear();
					return 0.0f;
				}
				return static_cast<float>(value);
			};

			// (15/12/2026, nkora-demarrage-3) LES BARRES CACHÉES NE COMPTENT PLUS. Rodolf (APK NKORA du 15/12, son téléphone) :
			// « en haut et en bas les banderoles sont mal faites, trop d'espace » ; sa capture : barres cachées (plein écran
			// immersif, NkAndroidHideSystemUI), mais l'Accueil retiré d'environ 74 px en haut et 131 px en bas, soit la barre
			// d'état et la barre de navigation à trois boutons. Cause : getSystemWindowInset* rend les retraits STABLES (les
			// barres comme si elles étaient visibles) quand la fenêtre porte SYSTEM_UI_FLAG_LAYOUT_STABLE (256, posé par
			// NkAndroidHideSystemUI) : la règle d'Android 10 et d'avant, gardée par certains constructeurs ; l'émulateur 34
			// rendait 0 en bas, ce qui la cachait ici. Maintenant : API 30 et plus, getInsets(WindowInsets.Type.systemBars()),
			// qui ne compte que les barres VISIBLES ; avant 30, getSystemWindowInset* moins les barres que la fenêtre a cachées
			// (getWindowSystemUiVisibility : FULLSCREEN 4 pour le haut, HIDE_NAVIGATION 2 pour le bas et les côtés). La découpe
			// (plus bas) reste comptée : l'encoche est réelle, l'interface l'évite. Contre-épreuve : `adb shell setprop
			// debug.nkwindow.mutation zone-sure-stable` (les retraits stables, getStableInset* : le défaut du téléphone).
			// Avant :
			//   window.mData.mSafeArea.top = getInset("getSystemWindowInsetTop");   (de même bottom, left, right)
			bool read = false;
			if (stable) {
				bars.top = getInset("getStableInsetTop");
				bars.bottom = getInset("getStableInsetBottom");
				bars.left = getInset("getStableInsetLeft");
				bars.right = getInset("getStableInsetRight");
				read = true;
			} else if (api >= 30) {
				read = NkAndroidVisibleBars(env, insetsObj, insetsClass, bars);
			}
			if (!read) {
				bars.top = getInset("getSystemWindowInsetTop");
				bars.bottom = getInset("getSystemWindowInsetBottom");
				bars.left = getInset("getSystemWindowInsetLeft");
				bars.right = getInset("getSystemWindowInsetRight");
				if (!stable) {
					const int32 vis = NkAndroidSystemVisibility(env, decorView);
					if ((vis & 4) != 0) { // SYSTEM_UI_FLAG_FULLSCREEN : la barre d'état est cachée
						bars.top = 0.0f;
					}
					if ((vis & 2) != 0) { // SYSTEM_UI_FLAG_HIDE_NAVIGATION : la barre de navigation est cachée
						bars.bottom = 0.0f;
						bars.left = 0.0f;
						bars.right = 0.0f;
					}
				}
			}
			window.mData.mSafeArea = bars;

			// (02/12/2026, unkeny-suite-11) L'image sous la decoupe (cutoutShortEdges) : la zone sure dit OU est la
			// decoupe (DisplayCutout.getSafeInset*, API 28+), pour que l'interface l'evite. Le plus grand des deux
			// retraits, cote par cote. Sans ce reglage, rien ne change (la fenetre ne recouvre pas la decoupe).
			if (window.ConfigData().cutoutShortEdges) {
				jmethodID getCutout = env->GetMethodID(insetsClass, "getDisplayCutout", "()Landroid/view/DisplayCutout;");
				if (!getCutout || env->ExceptionCheck()) {
					env->ExceptionClear();
					break;
				}
				jobject cutout = env->CallObjectMethod(insetsObj, getCutout);
				if (env->ExceptionCheck()) {
					env->ExceptionClear();
					cutout = nullptr;
				}
				if (!cutout) {
					break; // pas de decoupe sous la fenetre (ou pas de decoupe du tout)
				}
				jclass cutoutClass = env->GetObjectClass(cutout);
				if (cutoutClass) {
					auto readCutout = [&](const char *methodName) -> float {
						jmethodID method = env->GetMethodID(cutoutClass, methodName, "()I");
						if (!method || env->ExceptionCheck()) {
							env->ExceptionClear();
							return 0.0f;
						}
						const jint value = env->CallIntMethod(cutout, method);
						if (env->ExceptionCheck()) {
							env->ExceptionClear();
							return 0.0f;
						}
						return static_cast<float>(value);
					};
					const float t = readCutout("getSafeInsetTop");
					const float b = readCutout("getSafeInsetBottom");
					const float l = readCutout("getSafeInsetLeft");
					const float r = readCutout("getSafeInsetRight");
					cutoutInsets.top = t; // (nkora-demarrage-3) pour la trace de la zone sure (plus bas)
					cutoutInsets.bottom = b;
					cutoutInsets.left = l;
					cutoutInsets.right = r;
					window.mData.mSafeArea.top = t > window.mData.mSafeArea.top ? t : window.mData.mSafeArea.top;
					window.mData.mSafeArea.bottom = b > window.mData.mSafeArea.bottom ? b : window.mData.mSafeArea.bottom;
					window.mData.mSafeArea.left = l > window.mData.mSafeArea.left ? l : window.mData.mSafeArea.left;
					window.mData.mSafeArea.right = r > window.mData.mSafeArea.right ? r : window.mData.mSafeArea.right;
					env->DeleteLocalRef(cutoutClass);
				}
				env->DeleteLocalRef(cutout);
			}
		} while (false);
		if (const float32 e = NkSurfaceScale(); e < 1.f) { // (16/12/2026, nkora-vitesse-10) en pixels de la surface
			NkSafeAreaInsets &r = window.mData.mSafeArea;
			r.top *= e;
			r.bottom *= e;
			r.left *= e;
			r.right *= e;
		}
		// (15/12/2026, nkora-demarrage-3) LA TRACE DE LA ZONE SURE (logcat, étiquette NkSortie : celle que lisent les bancs de
		// l'émulateur ; le journal général se tait après le démarrage d'une APK d'expédition), à chaque changement seulement.
		static NkSafeAreaInsets sReported{-1.0f, -1.0f, -1.0f, -1.0f};
		const NkSafeAreaInsets &z = window.mData.mSafeArea;
		if (z.top != sReported.top || z.bottom != sReported.bottom || z.left != sReported.left || z.right != sReported.right) {
			sReported = z;
			__android_log_print(ANDROID_LOG_INFO, "NkSortie",
								"[NKWindow] zone sure lue : haut %d bas %d gauche %d droite %d (barres %d/%d, decoupe %d/%d, api %d, %s)",
								static_cast<int>(z.top), static_cast<int>(z.bottom), static_cast<int>(z.left), static_cast<int>(z.right),
								static_cast<int>(bars.top), static_cast<int>(bars.bottom), static_cast<int>(cutoutInsets.top),
								static_cast<int>(cutoutInsets.bottom), static_cast<int>(api), stable ? "MUTATION zone-sure-stable" : "barres visibles");
		}

		if (insetsClass) {
			env->DeleteLocalRef(insetsClass);
		}
		if (insetsObj) {
			env->DeleteLocalRef(insetsObj);
		}
		if (decorView) {
			env->DeleteLocalRef(decorView);
		}
		if (windowObj) {
			env->DeleteLocalRef(windowObj);
		}
		env->DeleteLocalRef(actClass);
		NkAndroidReleaseJniEnv(app, attached);
	}

	static bool NkAndroidApplyOrientation(NkWindow &window, NkScreenOrientation orientation) {
		android_app *app = window.mData.mAndroidApp;
		if (!app || !app->activity || !app->activity->clazz) {
			return false;
		}

		JNIEnv *env = nullptr;
		bool attached = false;
		if (!NkAndroidAcquireJniEnv(app, &env, &attached)) {
			return false;
		}

		bool ok = false;
		jobject activity = app->activity->clazz;
		jclass actClass = env->GetObjectClass(activity);
		if (actClass) {
			jmethodID setRequestedOrientation = env->GetMethodID(actClass, "setRequestedOrientation", "(I)V");
			if (setRequestedOrientation) {
				jint requested = 10; // ActivityInfo.SCREEN_ORIENTATION_FULL_SENSOR
				// (02/12/2026, unkeny-suite-11) « LIBRE » : le capteur, mais le verrou de rotation de l'utilisateur
				// respecte (NkWindowConfig::autoRotateRespectsUserLock ; faux par defaut : rien ne change).
				if (window.ConfigData().autoRotateRespectsUserLock) {
					requested = 13; // ActivityInfo.SCREEN_ORIENTATION_FULL_USER
				}
				// (06/12/2026, mobile-suite-2) NkWindowConfig::orientationBothSides : les deux sens (6 SENSOR_LANDSCAPE,
				// 7 SENSOR_PORTRAIT) ; faux par defaut : un seul sens, comme avant.
				const bool bothDirections = window.ConfigData().orientationBothSides;
				if (orientation == NkScreenOrientation::NK_SCREEN_ORIENTATION_PORTRAIT) {
					requested = bothDirections ? 7 : 1; // SCREEN_ORIENTATION_SENSOR_PORTRAIT : SCREEN_ORIENTATION_PORTRAIT
				} else if (orientation == NkScreenOrientation::NK_SCREEN_ORIENTATION_LANDSCAPE) {
					requested = bothDirections ? 6 : 0; // SCREEN_ORIENTATION_SENSOR_LANDSCAPE : SCREEN_ORIENTATION_LANDSCAPE
				}

				env->CallVoidMethod(activity, setRequestedOrientation, requested);
				if (!env->ExceptionCheck()) {
					ok = true;
				} else {
					env->ExceptionClear();
				}
			}
			env->DeleteLocalRef(actClass);
		}

		NkAndroidReleaseJniEnv(app, attached);
		return ok;
	}

	// =========================================================================
	// (02/12/2026, unkeny-suite-11) L'IMAGE SOUS LA DECOUPE (SHORT_EDGES)
	// =========================================================================
	// ⚠️ SUR LE FIL DE L'INTERFACE, JAMAIS SUR CELUI DU JEU. Window.setAttributes passe par
	//    WindowManagerGlobal.updateViewLayout, qui fait View.setLayoutParams puis requestLayout :
	//    ViewRootImpl.checkThread leve CalledFromWrongThreadException depuis le fil d'android_main
	//    (la vue a moitie changee, le gestionnaire de fenetres non). Sans Java a nous, le seul code
	//    natif qui tourne sur le fil de l'interface, ce sont les rappels d'ANativeActivity : on
	//    enveloppe celui du focus (celui de la colle d'abord, puis le notre), et la decoupe se pose
	//    a chaque prise de focus (idempotent : rien ne bouge si le mode y est deja).
	static void (*sNkGlueOnWindowFocusChanged)(ANativeActivity *, int) = nullptr;
	static volatile bool sNkCutoutRequested = false;
	static volatile bool sNkCutoutPlaced = false;
	// (10/12/2026, nkora-unkeny-14) LA COURSE AU PREMIER FOCUS. Constat (NKORA, emulateur Pixel 6, APK 6) : le premier
	// focus (20:33:04.460) arrive AVANT la creation de NkWindow (~04.54), qui appelle NkAndroidRequestCutout. Le rappel
	// enveloppe n'existe pas encore au seul focus de la vie de l'activite : SHORT_EDGES n'est JAMAIS pose (dumpsys : pas de
	// cutoutMode ; frame [0,128][1080,2400]) et les 128 lignes du haut restent noires. Seule une sortie puis un retour
	// (nouveau focus) la posait. Regle : la demande enveloppe AUSSI les rappels du fil de l'interface qui suivent la
	// creation de la fenetre (le rectangle de contenu change quand les barres se cachent, NkAndroidHideSystemUI vient
	// APRES la demande ; la fenetre native change de taille) ; le premier qui passe pose la decoupe. Trace au logcat
	// (balise NkSortie) : « [NKWindow] decoupe posee (SHORT_EDGES) par <rappel> », pour les bancs (juger_emu.sh).
	static void (*sNkGlueOnContentRectChanged)(ANativeActivity *, const ARect *) = nullptr;
	static void (*sNkGlueOnNativeWindowResized)(ANativeActivity *, ANativeWindow *) = nullptr;
	static volatile bool sNkCutoutTraced = false;

	/// Pose LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES (1) sur la fenetre de `activity`. `env` : celui du fil de
	/// l'interface (activity->env). API < 28 : le champ n'existe pas, l'erreur est effacee, rien ne change.
	static bool NkAndroidSetCutoutOnUiThread(ANativeActivity *activity, JNIEnv *env) {
		if (!activity || !activity->clazz || !env) {
			return false;
		}
		bool ok = false;
		jobject act = activity->clazz;
		jclass actClass = env->GetObjectClass(act);
		jobject windowObj = nullptr;
		jclass windowClass = nullptr;
		jobject lp = nullptr;
		jclass lpClass = nullptr;
		do {
			if (!actClass) {
				break;
			}
			jmethodID getWindow = env->GetMethodID(actClass, "getWindow", "()Landroid/view/Window;");
			if (!getWindow || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			windowObj = env->CallObjectMethod(act, getWindow);
			if (!windowObj || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			windowClass = env->GetObjectClass(windowObj);
			if (!windowClass) {
				break;
			}
			jmethodID getAttributes =
				env->GetMethodID(windowClass, "getAttributes", "()Landroid/view/WindowManager$LayoutParams;");
			jmethodID setAttributes =
				env->GetMethodID(windowClass, "setAttributes", "(Landroid/view/WindowManager$LayoutParams;)V");
			if (!getAttributes || !setAttributes || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			lp = env->CallObjectMethod(windowObj, getAttributes);
			if (!lp || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			lpClass = env->GetObjectClass(lp);
			if (!lpClass) {
				break;
			}
			jfieldID mode = env->GetFieldID(lpClass, "layoutInDisplayCutoutMode", "I");
			if (!mode || env->ExceptionCheck()) {
				env->ExceptionClear(); // API < 28 : NoSuchFieldError
				break;
			}
			if (env->GetIntField(lp, mode) == 1) {
				ok = true; // deja pose : ne pas relancer une mise en page
				break;
			}
			env->SetIntField(lp, mode, 1); // WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES
			env->CallVoidMethod(windowObj, setAttributes, lp);
			if (env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			ok = true;
		} while (false);
		if (lpClass) {
			env->DeleteLocalRef(lpClass);
		}
		if (lp) {
			env->DeleteLocalRef(lp);
		}
		if (windowClass) {
			env->DeleteLocalRef(windowClass);
		}
		if (windowObj) {
			env->DeleteLocalRef(windowObj);
		}
		if (actClass) {
			env->DeleteLocalRef(actClass);
		}
		return ok;
	}

	/// Le rappel du focus, ENVELOPPE : celui de la colle d'abord (APP_CMD_GAINED_FOCUS / LOST_FOCUS comme avant),
	/// puis la decoupe, sur le fil de l'interface. Le refus est DIT, une fois.
	static void NkAndroidOnWindowFocusChangedUi(ANativeActivity *activity, int hasFocus) {
		if (sNkGlueOnWindowFocusChanged) {
			sNkGlueOnWindowFocusChanged(activity, hasFocus);
		}
		if (hasFocus && sNkCutoutRequested && activity) {
			const bool ok = NkAndroidSetCutoutOnUiThread(activity, activity->env);
			// (10/12/2026, nkora-unkeny-14) la meme trace logcat que les autres rappels (bancs de l'emulateur).
			if (ok && !sNkCutoutTraced) {
				sNkCutoutTraced = true;
				__android_log_print(ANDROID_LOG_INFO, "NkSortie", "[NKWindow] decoupe posee (SHORT_EDGES) par %s",
									"onWindowFocusChanged");
			}
			if (ok && !sNkCutoutPlaced) {
				logger.Info("[NKWindow] decoupe : l'image s'etend sous la decoupe des bords courts (SHORT_EDGES)");
			} else if (!ok && !sNkCutoutPlaced) {
				logger.Warn("[NKWindow] decoupe : SHORT_EDGES refuse (Android < 9, ou fenetre absente) ; la bande "
							"noire du mode DEFAULT reste");
			}
			sNkCutoutPlaced = true;
		}
	}

	/// (10/12/2026, nkora-unkeny-14) Pose la decoupe si elle est demandee et pas encore en place, sur le fil de
	/// l'interface (appelee par les rappels enveloppes ci-dessous). Idempotente : une fois le mode a 1,
	/// NkAndroidSetCutoutOnUiThread ne relance aucune mise en page. Un refus est retente au rappel suivant.
	static void NkAndroidSetCutoutIfRequested(ANativeActivity *activity, const char *ou) {
		if (!sNkCutoutRequested || !activity || sNkCutoutTraced) {
			return;
		}
		if (NkAndroidSetCutoutOnUiThread(activity, activity->env)) {
			sNkCutoutTraced = true;
			sNkCutoutPlaced = true;
			__android_log_print(ANDROID_LOG_INFO, "NkSortie", "[NKWindow] decoupe posee (SHORT_EDGES) par %s", ou);
		}
	}

	/// (10/12/2026, nkora-unkeny-14) Le rectangle de contenu, ENVELOPPE : celui de la colle d'abord
	/// (APP_CMD_CONTENT_RECT_CHANGED comme avant), puis la decoupe si elle attend encore (la course au premier focus).
	static void NkAndroidOnContentRectChangedUi(ANativeActivity *activity, const ARect *rect) {
		if (sNkGlueOnContentRectChanged) {
			sNkGlueOnContentRectChanged(activity, rect);
		}
		NkAndroidSetCutoutIfRequested(activity, "onContentRectChanged");
	}

	/// (10/12/2026, nkora-unkeny-14) La fenetre native redimensionnee, ENVELOPPEE : la colle d'abord
	/// (APP_CMD_WINDOW_RESIZED comme avant), puis la decoupe si elle attend encore.
	static void NkAndroidOnNativeWindowResizedUi(ANativeActivity *activity, ANativeWindow *window) {
		if (sNkGlueOnNativeWindowResized) {
			sNkGlueOnNativeWindowResized(activity, window);
		}
		NkAndroidSetCutoutIfRequested(activity, "onNativeWindowResized");
	}

	/// Demande la decoupe SHORT_EDGES : enveloppe le rappel du focus (une seule fois). Appelee sur le fil du jeu, a
	/// la creation de la fenetre ; la pose elle-meme a lieu sur le fil de l'interface, a la prise de focus.
	/// (10/12/2026, nkora-unkeny-14) ET au premier rectangle de contenu ou redimensionnement qui suit : le premier focus
	/// peut etre deja passe (voir « LA COURSE AU PREMIER FOCUS » plus haut).
	static void NkAndroidRequestCutout(android_app *app) {
		if (!app || !app->activity || !app->activity->callbacks) {
			return;
		}
		sNkCutoutRequested = true;
		ANativeActivityCallbacks *cb = app->activity->callbacks;
		if (cb->onWindowFocusChanged != &NkAndroidOnWindowFocusChangedUi) {
			sNkGlueOnWindowFocusChanged = cb->onWindowFocusChanged;
			cb->onWindowFocusChanged = &NkAndroidOnWindowFocusChangedUi;
		}
		if (cb->onContentRectChanged != &NkAndroidOnContentRectChangedUi) {
			sNkGlueOnContentRectChanged = cb->onContentRectChanged;
			cb->onContentRectChanged = &NkAndroidOnContentRectChangedUi;
		}
		if (cb->onNativeWindowResized != &NkAndroidOnNativeWindowResizedUi) {
			sNkGlueOnNativeWindowResized = cb->onNativeWindowResized;
			cb->onNativeWindowResized = &NkAndroidOnNativeWindowResizedUi;
		}
	}

	// =========================================================================
	// (02/12/2026, unkeny-suite-11) L'ECRAN A TOURNE : l'angle, la forme, l'evenement
	// =========================================================================
	/// L'angle de l'ecran, dans le sens de NkWindowOrientationChangedEvent (rotation PHYSIQUE horaire depuis la
	/// position naturelle). Display.getRotation rend l'angle du DESSIN, oppose a celui de l'appareil (sa doc :
	/// tourne de 90 degres a gauche, le dessin tourne de 90 a droite et rend ROTATION_90) : 90 vers 270, 270 vers
	/// 90. -1 si la lecture echoue.
	/// (or1, 15:43) `largeur`/`hauteur` (facultatifs) : la taille de l'ecran DANS SA ROTATION (Display.getRealSize),
	/// fraiche en meme temps que l'angle. app->config, elle, est encore l'ancienne a APP_CMD_WINDOW_RESIZED : la
	/// forme lue la disait « paysage » juste apres le passage en portrait. 0 si la lecture echoue.
	static int32 NkAndroidReadRotationDeg(android_app *app, int32 *width = nullptr, int32 *height = nullptr) {
		if (width) {
			*width = 0;
		}
		if (height) {
			*height = 0;
		}
		if (!app || !app->activity || !app->activity->clazz) {
			return -1;
		}
		JNIEnv *env = nullptr;
		bool attached = false;
		if (!NkAndroidAcquireJniEnv(app, &env, &attached)) {
			return -1;
		}
		int32 deg = -1;
		jobject activity = app->activity->clazz;
		jclass actClass = env->GetObjectClass(activity);
		jobject wm = nullptr;
		jclass wmClass = nullptr;
		jobject display = nullptr;
		jclass displayClass = nullptr;
		do {
			if (!actClass) {
				break;
			}
			jmethodID getWm = env->GetMethodID(actClass, "getWindowManager", "()Landroid/view/WindowManager;");
			if (!getWm || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			wm = env->CallObjectMethod(activity, getWm);
			if (!wm || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			wmClass = env->GetObjectClass(wm);
			if (!wmClass) {
				break;
			}
			jmethodID getDisplay = env->GetMethodID(wmClass, "getDefaultDisplay", "()Landroid/view/Display;");
			if (!getDisplay || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			display = env->CallObjectMethod(wm, getDisplay);
			if (!display || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			displayClass = env->GetObjectClass(display);
			if (!displayClass) {
				break;
			}
			jmethodID getRotation = env->GetMethodID(displayClass, "getRotation", "()I");
			if (!getRotation || env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			const jint r = env->CallIntMethod(display, getRotation);
			if (env->ExceptionCheck()) {
				env->ExceptionClear();
				break;
			}
			deg = static_cast<int32>(((4 - (r & 3)) & 3) * 90);
			// La taille de l'ecran dans sa rotation : Display.getRealSize(Point) (API 17+).
			if (width || height) {
				jclass pointClass = env->FindClass("android/graphics/Point");
				if (!pointClass || env->ExceptionCheck()) {
					env->ExceptionClear();
					break;
				}
				jmethodID ctor = env->GetMethodID(pointClass, "<init>", "()V");
				jmethodID getRealSize = env->GetMethodID(displayClass, "getRealSize", "(Landroid/graphics/Point;)V");
				jfieldID fx = env->GetFieldID(pointClass, "x", "I");
				jfieldID fy = env->GetFieldID(pointClass, "y", "I");
				if (!ctor || !getRealSize || !fx || !fy || env->ExceptionCheck()) {
					env->ExceptionClear();
					env->DeleteLocalRef(pointClass);
					break;
				}
				jobject point = env->NewObject(pointClass, ctor);
				if (point && !env->ExceptionCheck()) {
					env->CallVoidMethod(display, getRealSize, point);
					if (!env->ExceptionCheck()) {
						if (width) {
							*width = static_cast<int32>(env->GetIntField(point, fx));
						}
						if (height) {
							*height = static_cast<int32>(env->GetIntField(point, fy));
						}
					}
					env->ExceptionClear();
				} else {
					env->ExceptionClear();
				}
				if (point) {
					env->DeleteLocalRef(point);
				}
				env->DeleteLocalRef(pointClass);
			}
		} while (false);
		if (displayClass) {
			env->DeleteLocalRef(displayClass);
		}
		if (display) {
			env->DeleteLocalRef(display);
		}
		if (wmClass) {
			env->DeleteLocalRef(wmClass);
		}
		if (wm) {
			env->DeleteLocalRef(wm);
		}
		if (actClass) {
			env->DeleteLocalRef(actClass);
		}
		NkAndroidReleaseJniEnv(app, attached);
		return deg;
	}

	/// La FORME de l'ecran : la configuration que la colle vient de relire (APP_CMD_CONFIG_CHANGED), sinon la taille
	/// de la fenetre (la largeur l'emporte : paysage).
	static NkScreenOrientation NkAndroidReadView(const NkWindow &window, int32 screenWidth = 0, int32 screenHeight = 0) {
		// (or1, 15:43) La taille de l'ecran lue avec l'angle d'abord : elle est fraiche, la configuration non.
		if (screenWidth > 0 && screenHeight > 0) {
			return screenWidth >= screenHeight ? NkScreenOrientation::NK_SCREEN_ORIENTATION_LANDSCAPE
												: NkScreenOrientation::NK_SCREEN_ORIENTATION_PORTRAIT;
		}
		android_app *app = window.mData.mAndroidApp;
		if (app && app->config) {
			const int32_t o = AConfiguration_getOrientation(app->config);
			if (o == ACONFIGURATION_ORIENTATION_PORT) {
				return NkScreenOrientation::NK_SCREEN_ORIENTATION_PORTRAIT;
			}
			if (o == ACONFIGURATION_ORIENTATION_LAND) {
				return NkScreenOrientation::NK_SCREEN_ORIENTATION_LANDSCAPE;
			}
		}
		if (window.mData.mWidth == 0u || window.mData.mHeight == 0u) {
			return NkScreenOrientation::NK_SCREEN_ORIENTATION_AUTO;
		}
		return window.mData.mWidth >= window.mData.mHeight ? NkScreenOrientation::NK_SCREEN_ORIENTATION_LANDSCAPE
														   : NkScreenOrientation::NK_SCREEN_ORIENTATION_PORTRAIT;
	}

	void NkAndroidOnDisplayChanged(NkWindow &window) {
		if (!window.mData.mAndroidApp) {
			return;
		}
		// L'orientation : n'emettre que si l'angle OU la forme change (un simple redimensionnement n'emet rien, et
		// les deux commandes d'une meme rotation n'en font qu'un evenement).
		int32 le = 0, he = 0;
		const int32 deg = NkAndroidReadRotationDeg(window.mData.mAndroidApp, &le, &he);
		const NkScreenOrientation view = NkAndroidReadView(window, le, he);
		const bool first = window.mData.mRotationDeg < 0;
		if (deg >= 0 && (deg != window.mData.mRotationDeg || view != window.mData.mView)) {
			window.mData.mRotationDeg = deg;
			window.mData.mView = view;
			if (!first) {
				NkWindowOrientationChangedEvent evt(view, deg, window.GetId());
				NkWESystem::Events().Enqueue_Public(evt, window.GetId());
				logger.Info("[NKWindow] l'ecran a tourne : {0} degres, {1}", deg,
							view == NkScreenOrientation::NK_SCREEN_ORIENTATION_PORTRAIT ? "portrait" : "paysage");
			}
		}
		// La zone sure : la decoupe change de bord quand l'ecran tourne (avant : lue a la creation seulement).
		const NkSafeAreaInsets before = window.mData.mSafeArea;
		NkAndroidUpdateSafeArea(window);
		const NkSafeAreaInsets &after = window.mData.mSafeArea;
		if (before.top != after.top || before.bottom != after.bottom || before.left != after.left ||
			before.right != after.right) {
			NkWindowSafeAreaChangedEvent evt(after, window.GetId());
			NkWESystem::Events().Enqueue_Public(evt, window.GetId());
			logger.Info("[NKWindow] zone sure : haut {0}, bas {1}, gauche {2}, droite {3}", after.top, after.bottom,
						after.left, after.right);
		}
	}

	// =========================================================================
	// Interrogation du taux de rafraîchissement de l'écran (JNI)
	// Chaîne : activity.getWindowManager().getDefaultDisplay().getRefreshRate()
	// Retourne 60 Hz par défaut si l'API est indisponible.
	// =========================================================================

	static uint32 NkAndroidQueryRefreshRate(android_app *app) {
		if (!app || !app->activity || !app->activity->clazz) {
			return 60u;
		}

		JNIEnv *env = nullptr;
		bool attached = false;
		if (!NkAndroidAcquireJniEnv(app, &env, &attached)) {
			return 60u;
		}

		uint32 refresh = 60u;
		jobject activity = app->activity->clazz;
		jclass actClass = env->GetObjectClass(activity);
		if (actClass) {
			jmethodID getWM = env->GetMethodID(actClass, "getWindowManager", "()Landroid/view/WindowManager;");
			if (getWM) {
				jobject wm = env->CallObjectMethod(activity, getWM);
				if (wm && !env->ExceptionCheck()) {
					jclass wmClass = env->GetObjectClass(wm);
					if (wmClass) {
						jmethodID getDisplay =
							env->GetMethodID(wmClass, "getDefaultDisplay", "()Landroid/view/Display;");
						if (getDisplay) {
							jobject display = env->CallObjectMethod(wm, getDisplay);
							if (display && !env->ExceptionCheck()) {
								jclass displayClass = env->GetObjectClass(display);
								if (displayClass) {
									jmethodID getRefresh = env->GetMethodID(displayClass, "getRefreshRate", "()F");
									if (getRefresh) {
										jfloat rate = env->CallFloatMethod(display, getRefresh);
										if (!env->ExceptionCheck() && rate > 0.0f) {
											refresh = static_cast<uint32>(rate + 0.5f);
										} else {
											env->ExceptionClear();
										}
									}
									env->DeleteLocalRef(displayClass);
								}
								env->DeleteLocalRef(display);
							} else {
								env->ExceptionClear();
							}
						}
						env->DeleteLocalRef(wmClass);
					}
					env->DeleteLocalRef(wm);
				} else {
					env->ExceptionClear();
				}
			}
			env->DeleteLocalRef(actClass);
		}

		NkAndroidReleaseJniEnv(app, attached);
		return refresh;
	}

	// =========================================================================
	// Fonctions de synchronisation mData ↔ mConfig
	// =========================================================================

	static void SyncConfigFromWindow(const NkWindowData &data, NkWindowConfig &config) {
		config.width = data.mWidth;
		config.height = data.mHeight;
		config.screenOrientation = data.mOrientation;
		config.fullscreen = data.mFullscreen;
		// La visibilité est implicite sur Android, on garde config.visible
		// Le titre n'est pas récupérable, on garde config.title
		// La position n'est pas pertinente, on garde config.x/config.y
	}

	static void SyncWindowFromConfig(NkWindowData &data, const NkWindowConfig &config) {
		data.mOrientation = config.screenOrientation;
		data.mFullscreen = config.fullscreen;
		// Les autres propriétés seront appliquées via les méthodes dédiées
	}

	NkWindow::NkWindow() = default;

	NkWindow::NkWindow(const NkWindowConfig &config) {
		Create(config);
	}

	NkWindow::~NkWindow() {
		if (mIsOpen) {
			Close();
		}
	}

	// Ancre anti-GC : force le linker a conserver les natives JNI de l'IME
	// (definies dans NkAndroidTextInputJNI.cpp, appelees uniquement depuis Java).
	extern "C" void *NkAndroidImeJniAnchor();
	// (06/12/2026, nkora-12) NkAndroidTextInputJNI.cpp : lie nkCommitText / nkKeyEvent par RegisterNatives.
	extern "C" jboolean NkAndroidImeRegisterNatives(JNIEnv *env, jclass classe);

	bool NkWindow::Create(const NkWindowConfig &config) {
		// Reference l'ancre pour que --gc-sections ne retire pas nkCommitText/
		// nkKeyEvent du .so (sinon UnsatisfiedLinkError cote Java).
		static volatile void *const s_imeJniKeep = NkAndroidImeJniAnchor();
		(void)s_imeJniKeep;

		mConfig = config;
		mData.mAppliedHints = config.surfaceHints;
		mData.mExternal = false;
		mData.mAndroidApp = config.native.externalDisplayHandle != 0
								? reinterpret_cast<android_app *>(config.native.externalDisplayHandle)
								: nk_android_global_app;

		const bool wantsExternal = config.native.useExternalWindow;
		const bool hasExternalHandle = (config.native.externalWindowHandle != 0);
		if (wantsExternal && !hasExternalHandle) {
			mLastError = NkError(1, "Android: useExternalWindow=true but externalWindowHandle is null");
			return false;
		}

		if (wantsExternal && hasExternalHandle) {
			mData.mNativeWindow = reinterpret_cast<ANativeWindow *>(config.native.externalWindowHandle);
			mData.mExternal = true;
		} else {
			if (!mData.mAndroidApp) {
				mLastError = NkError(1, "Android: android_app is null");
				return false;
			}
			if (!mData.mAndroidApp->window) {
				mLastError = NkError(2, "Android: ANativeWindow is null");
				return false;
			}
			mData.mNativeWindow = mData.mAndroidApp->window;
		}

		if (!mData.mNativeWindow) {
			mLastError = NkError(2, "Android: ANativeWindow is null");
			return false;
		}

		ANativeWindow_acquire(mData.mNativeWindow);
		// ANativeWindow_setBuffersGeometry(mData.mNativeWindow, 0, 0, WINDOW_FORMAT_RGBA_8888); (avant la surface reduite)
		NkAndroidSetBuffers(mData.mNativeWindow, 0, 0); // (16/12/2026, nkora-vitesse-10)

		int32 width = 0, height = 0; // (16/12/2026, nkora-vitesse-10) avant : ANativeWindow_getWidth, getHeight
		NkAndroidWindowSize(mData.mNativeWindow, width, height);
		mData.mWidth = static_cast<uint32>(width);
		mData.mHeight = static_cast<uint32>(height);
		mData.mPrevWidth = mData.mWidth;
		mData.mPrevHeight = mData.mHeight;

		// Synchroniser mConfig avec les dimensions réelles
		mConfig.width = mData.mWidth;
		mConfig.height = mData.mHeight;

		if (mData.mAConfig) {
			AConfiguration_delete(mData.mAConfig);
			mData.mAConfig = nullptr;
		}
		mData.mAConfig = AConfiguration_new();
		if (mData.mAConfig && mData.mAndroidApp->activity && mData.mAndroidApp->activity->assetManager) {
			AConfiguration_fromAssetManager(mData.mAConfig, mData.mAndroidApp->activity->assetManager);
			// Expose l'AAssetManager au sous-systeme fichier pour que NkFile
			// (et donc NkImage::Load, futures NKFont/NKAudio) puisse acceder
			// aux ressources empaquetees dans assets/ de l'APK.
			NkFile::SetAndroidAssetManager(mData.mAndroidApp->activity->assetManager);
		}

		mData.mOrientation = config.screenOrientation;
		if (mData.mAndroidApp) {
			NkAndroidApplyOrientation(*this, mData.mOrientation);
			// (02/12/2026, unkeny-suite-11) L'image sous la decoupe, si la configuration la demande (faux par
			// defaut : rien ne change). Posee sur le fil de l'interface, a la prise de focus.
			if (config.cutoutShortEdges) {
				NkAndroidRequestCutout(mData.mAndroidApp);
			}
			NkAndroidUpdateSafeArea(*this);
			// (02/12/2026, unkeny-suite-11) Ce que l'ecran montre au depart : la premiere rotation se compare a ceci.
			{
				int32 le = 0, he = 0;
				mData.mRotationDeg = NkAndroidReadRotationDeg(mData.mAndroidApp, &le, &he);
				mData.mView = NkAndroidReadView(*this, le, he);
			}
			// La bascule de volume regle le flux media des la creation -- avant
			// le premier son, sinon elle regle la sonnerie. Voir la fonction.
			NkAndroidSetVolumeControlStream(mData.mAndroidApp);
			// Appliquer la configuration hideSystemUI a la creation de la fenetre
			if (config.hideSystemUI) {
				NkAndroidHideSystemUI(mData.mAndroidApp);
			}
		}

		mId = NkWESystem::Instance().RegisterWindow(this);
		NkAndroidRegisterWindow(this);

		mData.mDropTarget = memory::NkGetDefaultAllocator().New<NkAndroidDropTarget>(mId);
		if (mData.mDropTarget) {
			mData.mDropTarget->SetDropEnterCallback([this](const NkDropEnterEvent &event) {
				NkDropEnterEvent copy(event);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropOverCallback([this](const NkDropOverEvent &event) {
				NkDropOverEvent copy(event);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropLeaveCallback([this](const NkDropLeaveEvent &event) {
				NkDropLeaveEvent copy(event);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropFileCallback([this](const NkDropFileEvent &event) {
				NkDropFileEvent copy(event);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropTextCallback([this](const NkDropTextEvent &event) {
				NkDropTextEvent copy(event);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
		}

		mIsOpen = true;

		NkWindowCreateEvent e(mData.mWidth, mData.mHeight);
		NkWESystem::Events().Enqueue_Public(e, mId);
		return true;
	}

	void NkWindow::Close() {
		if (!mIsOpen) {
			return;
		}
		mIsOpen = false;

		NkAndroidUnregisterWindow(this);
		NkWESystem::Instance().UnregisterWindow(mId);
		mId = NK_INVALID_WINDOW_ID;

		if (mData.mDropTarget) {
			memory::NkGetDefaultAllocator().Delete(mData.mDropTarget);
			mData.mDropTarget = nullptr;
		}

		if (mData.mAConfig) {
			AConfiguration_delete(mData.mAConfig);
			mData.mAConfig = nullptr;
		}

		if (mData.mNativeWindow) {
			ANativeWindow_release(mData.mNativeWindow);
			mData.mNativeWindow = nullptr;
		}

		mData.mWidth = 0;
		mData.mHeight = 0;
		mData.mPrevWidth = 0;
		mData.mPrevHeight = 0;
		mData.mSafeArea = {};
		mData.mAndroidApp = nullptr;
		mData.mExternal = false;
	}

	bool NkWindow::IsOpen() const {
		return mIsOpen;
	}

	bool NkWindow::IsValid() const {
		return mIsOpen && mData.mNativeWindow != nullptr;
	}

	NkError NkWindow::GetLastError() const {
		return mLastError;
	}

	NkWindowConfig NkWindow::GetConfig() const {
		// Synchroniser avant de retourner
		if (mIsOpen) {
			SyncConfigFromWindow(mData, const_cast<NkWindow *>(this)->mConfig);
		}
		return mConfig;
	}

	NkString NkWindow::GetTitle() const {
		return mConfig.title;
	}

	NkVec2u NkWindow::GetSize() const {
		if (mData.mNativeWindow) {
			int32 width = 0, height = 0; // (16/12/2026, nkora-vitesse-10) avant : ANativeWindow_getWidth, getHeight
			NkAndroidWindowSize(mData.mNativeWindow, width, height);
			const uint32 width = static_cast<uint32>(width);
			const uint32 height = static_cast<uint32>(height);

			// Synchroniser mData et mConfig
			const_cast<NkWindow *>(this)->mData.mWidth = width;
			const_cast<NkWindow *>(this)->mData.mHeight = height;
			const_cast<NkWindow *>(this)->mConfig.width = width;
			const_cast<NkWindow *>(this)->mConfig.height = height;

			return {width, height};
		}
		return {mConfig.width, mConfig.height};
	}

	NkVec2u NkWindow::GetPosition() const {
		return {0, 0};
	}

	float NkWindow::GetDpiScale() const {
		android_app *app = mData.mAndroidApp ? mData.mAndroidApp : nk_android_global_app;
		if (!app || !app->activity || !app->activity->assetManager) {
			return 1.0f;
		}

		AConfiguration *config = AConfiguration_new();
		if (!config) {
			return 1.0f;
		}
		AConfiguration_fromAssetManager(config, app->activity->assetManager);
		const int32_t density = AConfiguration_getDensity(config);
		AConfiguration_delete(config);

		if (density <= 0) {
			return 1.0f;
		}
		return static_cast<float>(density) / 160.0f * NkSurfaceScale(); // (16/12/2026, nkora-vitesse-10) en pixels de la surface
	}

	NkVec2u NkWindow::GetDisplaySize() const {
		return GetSize();
	}

	NkVec2u NkWindow::GetDisplayPosition() const {
		return {0, 0};
	}

	// =========================================================================
	// Énumération des moniteurs / DPI
	//
	// Android est mono-écran du point de vue de l'application : un seul moniteur
	// factice est exposé, rempli à partir de la taille de l'ANativeWindow et de
	// la densité (DisplayMetrics via AConfiguration). La densité de référence
	// Android est 160 dpi (et non 96), donc dpiScale = densityDpi / 160.
	// =========================================================================

	// Construit l'unique NkDisplayInfo décrivant l'écran Android courant.
	static NkDisplayInfo NkAndroidFillDisplayInfo(const NkWindow &window) {
		NkDisplayInfo info;
		info.index = 0;
		info.isPrimary = true;

		// Taille de l'écran = taille de la surface plein écran.
		const NkVec2u size = window.GetDisplaySize();
		info.width = size.x;
		info.height = size.y;
		info.physWidth = size.x;
		info.physHeight = size.y;

		// Densité réelle (dpi) via AConfiguration ; baseline = 160 dpi.
		android_app *app = window.mData.mAndroidApp ? window.mData.mAndroidApp : nk_android_global_app;
		uint32 densityDpi = 160;
		if (app && app->activity && app->activity->assetManager) {
			AConfiguration *config = AConfiguration_new();
			if (config) {
				AConfiguration_fromAssetManager(config, app->activity->assetManager);
				const int32_t density = AConfiguration_getDensity(config);
				AConfiguration_delete(config);
				if (density > 0) {
					densityDpi = static_cast<uint32>(density);
				}
			}
		}
		info.dpiX = static_cast<float32>(densityDpi);
		info.dpiY = static_cast<float32>(densityDpi);
		info.dpiScale = static_cast<float32>(densityDpi) / 160.0f;

		// Fréquence de rafraîchissement via Display.getRefreshRate() (JNI).
		info.refreshRate = NkAndroidQueryRefreshRate(app);

		// Nom lisible.
		const char *name = "Android Display";
		usize i = 0;
		for (; name[i] != '\0' && i < sizeof(info.name) - 1; ++i)
			info.name[i] = name[i];
		info.name[i] = '\0';
		return info;
	}

	NkVector<NkDisplayInfo> NkWindow::EnumerateMonitors() const {
		NkVector<NkDisplayInfo> out;
		out.PushBack(NkAndroidFillDisplayInfo(*this));
		return out;
	}

	NkDisplayInfo NkWindow::GetCurrentMonitor() const {
		return NkAndroidFillDisplayInfo(*this);
	}

	uint32 NkWindow::GetMonitorCount() const {
		return 1u;
	}

	// Decoration : notion INEXISTANTE sur cette plateforme (pas de gestionnaire
	// de fenetres avec bordure ni barre de titre). On memorise l'intention pour
	// que IsDecorated() reste coherent, sans rien appliquer.
	void NkWindow::SetDecorated(bool decorated) {
		mConfig.frame = decorated;
	}

	bool NkWindow::IsDecorated() const {
		return mConfig.frame;
	}

	// ── Fenêtre discrète : notions de BUREAU (opacité de fenêtre, toujours-
	// devant, click-through) inexistantes sur cette plateforme. Même règle que
	// SetDecorated ci-dessus : on mémorise l'intention pour que les getters
	// restent cohérents, sans rien appliquer.
	void NkWindow::SetOpacity(float32 opacity) {
		mConfig.opacity = opacity < 0.0f ? 0.0f : (opacity > 1.0f ? 1.0f : opacity);
	}

	float32 NkWindow::GetOpacity() const {
		// ARBITRAGE DU 25/09 : un accesseur decrit le monde. Ce dorsal n'applique
		// pas l'opacite ; la fenetre est donc OPAQUE. Cf. IsAlwaysOnTop.
		return 1.0f;
	}

	// ── LA COULEUR DE FOND APRES LA CREATION — non tenue sur ce dorsal ─────
	//
	// La couleur est RANGEE (un accesseur doit rendre ce que l'appelant a
	// demande), mais rien ne la repeint : ce dorsal n'a pas de chemin equivalent
	// a la brosse de fenetre Win32. Le refus est donc NOMME, une fois, plutot
	// que laisse en silence — un reglage muet se prend pour un reglage tenu.
	void NkWindow::SetBackgroundColor(uint32 rgba) {
		mConfig.bgColor = rgba;
		NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Bg_Color, "Android",
							   "changer la couleur de fond APRES la creation n'est pas implemente sur ce "
							   "dorsal : la valeur est conservee et relue, mais rien n'est repeint. "
							   "Posez `bgColor` dans NkWindowConfig avant Create()");
	}

	uint32 NkWindow::GetBackgroundColor() const {
		return mConfig.bgColor;
	}


	void NkWindow::SetAlwaysOnTop(bool onTop) {
		mConfig.alwaysOnTop = onTop;
	}

	bool NkWindow::IsAlwaysOnTop() const {
		// ARBITRAGE DU 25/09 — UN ACCESSEUR DECRIT LE MONDE, PAS NOTRE MEMOIRE.
		// Ce dorsal n'applique PAS le toujours-devant. La fenetre n'est donc PAS
		// au-dessus, et c'est la seule reponse dont l'appelant puisse faire
		// quelque chose. Rendre `mConfig.alwaysOnTop` lui ferait croire l'inverse
		// de ce qu'il voit a l'ecran.
		// L'information « ta demande a ete ignoree » n'est pas perdue : le refus
		// nomme la donne UNE fois, AU MOMENT DE LA DEMANDE (NkWindowAudit.h).
		// Si un jour il faut distinguer « non applique » de « applique et faux »,
		// cela s'ecrira `NkWindowSupporte(propriete)` — pas en changeant celui-ci.
		return false;
	}

	void NkWindow::SetClickThrough(bool clickThrough) {
		mConfig.clickThrough = clickThrough;
	}

	bool NkWindow::IsClickThrough() const {
		// ARBITRAGE DU 25/09 : un accesseur decrit le monde. Ce dorsal ne rend pas
		// la fenetre transparente aux clics ; elle les recoit donc. Cf. IsAlwaysOnTop.
		return false;
	}

	void NkWindow::SetTitle(const NkString &title) {
		mConfig.title = title;
		// Sur Android, le titre n'est pas directement modifiable après création
	}

	void NkWindow::SetSize(uint32 width, uint32 height) {
		mConfig.width = width;
		mConfig.height = height;
		// Sur Android, la taille est contrôlée par le système
	}

	void NkWindow::SetPosition(int32, int32) {
	}

	void NkWindow::SetVisible(bool visible) {
		mConfig.visible = visible;
		// Sur Android, la visibilité est contrôlée par le système
	}

	void NkWindow::Minimize() {
	}

	void NkWindow::Maximize() {
	}

	bool NkWindow::IsMaximized() const {
		return false;
	}

	bool NkWindow::IsMinimized() const {
		return false; // arriere-plan gere par le cycle de vie Android, pas ici
	}

	void NkWindow::BeginDragMove() {
	}

	void NkWindow::BeginResize(NkResizeEdge) {
	}

	void NkWindow::Restore() {
	}

	void NkWindow::SetFullscreen(bool fullscreen) {
		mConfig.fullscreen = fullscreen;
		mData.mFullscreen = fullscreen;
		// Sur Android, le plein écran est géré par le système
	}

	bool NkWindow::SupportsOrientationControl() const {
		return true;
	}

	void NkWindow::SetScreenOrientation(NkScreenOrientation orientation) {
		if (NkAndroidApplyOrientation(*this, orientation)) {
			mData.mOrientation = orientation;
			mConfig.screenOrientation = orientation;
		}
	}

	NkScreenOrientation NkWindow::GetScreenOrientation() const {
		return mData.mOrientation;
	}

	void NkWindow::SetAutoRotateEnabled(bool enabled) {
		if (enabled) {
			SetScreenOrientation(NkScreenOrientation::NK_SCREEN_ORIENTATION_AUTO);
			return;
		}

		NkVec2u size = GetSize();
		const bool isLandscape = size.x >= size.y;
		SetScreenOrientation(isLandscape ? NkScreenOrientation::NK_SCREEN_ORIENTATION_LANDSCAPE
										 : NkScreenOrientation::NK_SCREEN_ORIENTATION_PORTRAIT);
	}

	bool NkWindow::IsAutoRotateEnabled() const {
		return mData.mOrientation == NkScreenOrientation::NK_SCREEN_ORIENTATION_AUTO;
	}

	void NkWindow::SetHideSystemUI(bool hide) {
		mConfig.hideSystemUI = hide;
		if (hide && mData.mAndroidApp) {
			NkAndroidHideSystemUI(mData.mAndroidApp);
		}
	}

	bool NkWindow::GetHideSystemUI() const {
		return mConfig.hideSystemUI;
	}

	void NkWindow::SetLockOrientation(bool lock) {
		mConfig.lockOrientation = lock;
		if (lock && mData.mOrientation == NkScreenOrientation::NK_SCREEN_ORIENTATION_AUTO) {
			// Forcer le paysage si verrouillé et en AUTO
			SetScreenOrientation(NkScreenOrientation::NK_SCREEN_ORIENTATION_LANDSCAPE);
		}
	}

	bool NkWindow::GetLockOrientation() const {
		return mConfig.lockOrientation;
	}

	// COORDONNEES CLIENT : NON IMPLEMENTE sur Android. On le DIT et on rend
	// FAUX -- un repli silencieux ferait croire a l'appelant que le curseur a
	// bouge, et le rebouclage de la vue 3D corrigerait alors un deplacement qui
	// n'a jamais eu lieu. Une absence annoncee se repare ; une absence muette se
	// decouvre par un defaut incomprehensible, des mois plus tard.
	bool NkWindow::SetMousePositionClient(int32 x, int32 y) {
		(void)x;
		(void)y;
		NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient : NON IMPLEMENTE sur Android.");
		return false;
	}

	void NkWindow::SetMousePosition(uint32, uint32) {
	}

	void NkWindow::ShowMouse(bool) {
	}

	void NkWindow::CaptureMouse(bool) {
	}

	// Mobile : pas de curseur natif (input tactile), no-op.
	void NkWindow::ClipMouseToClient(bool) {
	}

	void NkWindow::SetWebInputOptions(const NkWebInputOptions &options) {
		mConfig.webInput = options;
	}

	NkWebInputOptions NkWindow::GetWebInputOptions() const {
		return mConfig.webInput;
	}

	void NkWindow::SetProgress(float) {
	}

	// =========================================================================
	// Clavier logiciel Android (JNI → InputMethodManager)
	// =========================================================================
	//
	// NativeActivity n'expose pas de champ texte : on pilote directement
	// l'InputMethodManager du service système via JNI, sur la decor view de
	// l'activité. Les caractères tapés reviennent ensuite sous forme
	// d'événements clavier (AKEYCODE_*) traités par NkAndroidEventSystem, qui
	// émet aussi NkTextInputEvent (conversion keycode→Unicode via KeyCharacterMap).
	//
	// Limite : la composition IME complexe (CJK, dictée, suggestions) nécessite
	// une couche Java (InputConnection/EditText) — non couverte à ce niveau.

	static bool sAndroidSoftKeyboardVisible = false;

	static bool NkAndroidGetJNIEnv(JNIEnv *&outEnv, bool &attachedHere) {
		outEnv = nullptr;
		attachedHere = false;
		if (!nk_android_global_app || !nk_android_global_app->activity || !nk_android_global_app->activity->vm) {
			return false;
		}
		JavaVM *vm = nk_android_global_app->activity->vm;
		if (vm->GetEnv(reinterpret_cast<void **>(&outEnv), JNI_VERSION_1_6) != JNI_OK) {
			if (vm->AttachCurrentThread(&outEnv, nullptr) != JNI_OK || !outEnv) {
				return false;
			}
			attachedHere = true;
		}
		return true;
	}

	// Affiche (show=true) ou masque (show=false) le clavier logiciel système.
	static bool NkAndroidSetSoftKeyboard(bool show) {
		JNIEnv *env = nullptr;
		bool attachedHere = false;
		if (!NkAndroidGetJNIEnv(env, attachedHere)) {
			return false;
		}

		bool ok = false;
		jobject activity = nk_android_global_app->activity->clazz;
		jclass actClass = activity ? env->GetObjectClass(activity) : nullptr;

		if (actClass) {
			// imm = (InputMethodManager) activity.getSystemService("input_method");
			jmethodID getSystemService =
				env->GetMethodID(actClass, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
			jmethodID getWindow = env->GetMethodID(actClass, "getWindow", "()Landroid/view/Window;");

			if (getSystemService && getWindow) {
				jstring svcName = env->NewStringUTF("input_method");
				jobject imm = env->CallObjectMethod(activity, getSystemService, svcName);
				env->DeleteLocalRef(svcName);

				jobject window = env->CallObjectMethod(activity, getWindow);
				jobject decorView = nullptr;
				if (window) {
					jclass windowClass = env->GetObjectClass(window);
					jmethodID getDecorView = env->GetMethodID(windowClass, "getDecorView", "()Landroid/view/View;");
					if (getDecorView) {
						decorView = env->CallObjectMethod(window, getDecorView);
					}
					env->DeleteLocalRef(windowClass);
				}

				if (imm && decorView) {
					jclass immClass = env->GetObjectClass(imm);
					if (show) {
						// decorView.requestFocus() puis imm.showSoftInput(view, SHOW_FORCED=2)
						jclass viewClass = env->GetObjectClass(decorView);
						jmethodID requestFocus = env->GetMethodID(viewClass, "requestFocus", "()Z");
						if (requestFocus) {
							env->CallBooleanMethod(decorView, requestFocus);
						}
						env->DeleteLocalRef(viewClass);

						jmethodID showSoftInput =
							env->GetMethodID(immClass, "showSoftInput", "(Landroid/view/View;I)Z");
						if (showSoftInput) {
							env->CallBooleanMethod(imm, showSoftInput, decorView, 2);
							ok = true;
						}
					} else {
						// imm.hideSoftInputFromWindow(decorView.getWindowToken(), 0)
						jclass viewClass = env->GetObjectClass(decorView);
						jmethodID getWindowToken =
							env->GetMethodID(viewClass, "getWindowToken", "()Landroid/os/IBinder;");
						jobject token = getWindowToken ? env->CallObjectMethod(decorView, getWindowToken) : nullptr;
						env->DeleteLocalRef(viewClass);

						jmethodID hideSoftInput =
							env->GetMethodID(immClass, "hideSoftInputFromWindow", "(Landroid/os/IBinder;I)Z");
						if (hideSoftInput && token) {
							env->CallBooleanMethod(imm, hideSoftInput, token, 0);
							ok = true;
						}
						if (token) {
							env->DeleteLocalRef(token);
						}
					}
					env->DeleteLocalRef(immClass);
				}

				if (imm)
					env->DeleteLocalRef(imm);
				if (window)
					env->DeleteLocalRef(window);
				if (decorView)
					env->DeleteLocalRef(decorView);
			}
			env->DeleteLocalRef(actClass);
		}

		if (env->ExceptionCheck()) {
			env->ExceptionClear();
			ok = false;
		}
		if (attachedHere) {
			nk_android_global_app->activity->vm->DetachCurrentThread();
		}
		return ok;
	}

	// Traduit la config en valeur android.text.InputType (pour l'IME complet).
	static int NkAndroidInputType(const NkWindow::NkSoftKeyboardConfig &c) {
		// Constantes android.text.InputType (valeurs stables de l'API).
		constexpr int TYPE_CLASS_TEXT = 0x00000001;
		constexpr int TYPE_CLASS_NUMBER = 0x00000002;
		constexpr int TYPE_CLASS_PHONE = 0x00000003;
		constexpr int TYPE_TEXT_VARIATION_URI = 0x00000010;
		constexpr int TYPE_TEXT_VARIATION_EMAIL = 0x00000020;
		constexpr int TYPE_TEXT_VARIATION_PASSWORD = 0x00000080;
		constexpr int TYPE_NUMBER_FLAG_DECIMAL = 0x00002000;
		constexpr int TYPE_TEXT_FLAG_CAP_SENTENCES = 0x00004000;
		constexpr int TYPE_TEXT_FLAG_NO_SUGGESTION = 0x00080000;

		int t;
		switch (c.type) {
			case NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Number:
				t = TYPE_CLASS_NUMBER;
				break;
			case NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Phone:
				t = TYPE_CLASS_PHONE;
				break;
			case NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Decimal:
				t = TYPE_CLASS_NUMBER | TYPE_NUMBER_FLAG_DECIMAL;
				break;
			case NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Email:
				t = TYPE_CLASS_TEXT | TYPE_TEXT_VARIATION_EMAIL;
				break;
			case NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_URL:
				t = TYPE_CLASS_TEXT | TYPE_TEXT_VARIATION_URI;
				break;
			case NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_ASCII:
			case NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Default:
			default:
				t = TYPE_CLASS_TEXT;
				break;
		}
		const bool isText = (t & 0x0F) == TYPE_CLASS_TEXT;
		if (isText && c.secure)
			t |= TYPE_TEXT_VARIATION_PASSWORD;
		if (isText && !c.autocorrect)
			t |= TYPE_TEXT_FLAG_NO_SUGGESTION;
		if (isText && c.autocapitalize)
			t |= TYPE_TEXT_FLAG_CAP_SENTENCES;
		return t;
	}

	// Tente de piloter l'IME complet via l'Activity Java custom
	// (com.nkentseu.window.NkNativeActivity). Renvoie false si cette activity
	// n'est pas utilisée (méthode absente) → l'appelant retombe sur le clavier
	// natif basique.
	static bool NkAndroidTryActivityKeyboard(bool show, int inputType) {
		JNIEnv *env = nullptr;
		bool attachedHere = false;
		if (!NkAndroidGetJNIEnv(env, attachedHere)) {
			return false;
		}
		bool handled = false;
		jobject activity = (nk_android_global_app && nk_android_global_app->activity)
							   ? nk_android_global_app->activity->clazz
							   : nullptr;
		jclass cls = activity ? env->GetObjectClass(activity) : nullptr;
		if (cls) {
			if (show) {
				jmethodID m = env->GetMethodID(cls, "nkShowKeyboard", "(I)V");
				if (m) {
					// (06/12/2026, nkora-12) les natives de l'IME liees AVANT que l'IME puisse les appeler (voir
					// NkAndroidImeRegisterNatives) ; une fois par processus
					static bool sNativesLinked = false;
					if (!sNativesLinked) {
						sNativesLinked = NkAndroidImeRegisterNatives(env, cls) == JNI_TRUE;
						if (NkAndroidProbeInput()) {
							__android_log_print(ANDROID_LOG_INFO, "NkSonde", "ime : natives liees=%d",
												sNativesLinked ? 1 : 0);
						}
					}
					env->CallVoidMethod(activity, m, static_cast<jint>(inputType));
					handled = true;
				} else {
					env->ExceptionClear(); // NoSuchMethodError si activity standard
				}
			} else {
				jmethodID m = env->GetMethodID(cls, "nkHideKeyboard", "()V");
				if (m) {
					env->CallVoidMethod(activity, m);
					handled = true;
				} else {
					env->ExceptionClear();
				}
			}
			env->DeleteLocalRef(cls);
		}
		if (env->ExceptionCheck()) {
			env->ExceptionClear();
		}
		if (attachedHere) {
			nk_android_global_app->activity->vm->DetachCurrentThread();
		}
		return handled;
	}

	void NkWindow::ShowSoftKeyboard(const NkSoftKeyboardConfig &config) {
		// 1) IME complet (composition CJK, suggestions, dictée) si l'Activity Java
		//    custom est présente. 2) Sinon clavier natif basique (decor view +
		//    KeyCharacterMap dans NkAndroidEventSystem).
		if (NkAndroidTryActivityKeyboard(true, NkAndroidInputType(config))) {
			sAndroidSoftKeyboardVisible = true;
			return;
		}
		if (NkAndroidSetSoftKeyboard(true)) {
			sAndroidSoftKeyboardVisible = true;
		}
	}

	void NkWindow::HideSoftKeyboard() {
		if (!NkAndroidTryActivityKeyboard(false, 0)) {
			NkAndroidSetSoftKeyboard(false);
		}
		sAndroidSoftKeyboardVisible = false;
	}

	bool NkWindow::IsSoftKeyboardVisible() const {
		return sAndroidSoftKeyboardVisible;
	}

	// (14/12/2026, nkora-clavier-2) voir NkAndroidWindow.h
	// (16/12/2026, nkora-vitesse-10) LA SURFACE REDUITE (NkReducedSurface.h) : voir NkAndroidWindow.h.
	static int32 sNkRealL = 0; // la taille reelle de la fenetre, en pixels de l'ecran
	static int32 sNkRealH = 0;
	static int32 sNkBufferL = 0; // la taille des tampons quand ils sont reduits
	static int32 sNkBufferH = 0;
	static int32 sNkReportedL = 0; // ce que getWidth et getHeight disaient juste apres : s'ils changent, la fenetre a change
	static int32 sNkReportedH = 0;
	void NkAndroidSetBuffers(ANativeWindow *nw, int32 l, int32 h) {
		if (nw == nullptr) {
			return;
		}
		NkReducedSurface &s = NkReducedSurfaceState();
		ANativeWindow_setBuffersGeometry(nw, l, h, WINDOW_FORMAT_RGBA_8888); // (0, 0) : getWidth redit la taille de la fenetre
		sNkRealL = l > 0 ? l : ANativeWindow_getWidth(nw);
		sNkRealH = h > 0 ? h : ANativeWindow_getHeight(nw);
		s.scale = 1.f;
		if (s.rule == nullptr || sNkRealL <= 0 || sNkRealH <= 0) {
			return;
		}
		const float32 e = s.rule(static_cast<uint32>(sNkRealL < sNkRealH ? sNkRealL : sNkRealH));
		if (!(e >= 0.25f) || e >= 0.999f) {
			return;
		}
		const int32 l2 = static_cast<int32>(static_cast<float32>(sNkRealL) * e + 0.5f);
		const int32 h2 = static_cast<int32>(static_cast<float32>(sNkRealH) * e + 0.5f);
		if (ANativeWindow_setBuffersGeometry(nw, l2, h2, WINDOW_FORMAT_RGBA_8888) == 0) {
			s.scale = e;
			sNkBufferL = l2;
			sNkBufferH = h2;
			sNkReportedL = ANativeWindow_getWidth(nw);
			sNkReportedH = ANativeWindow_getHeight(nw);
			__android_log_print(ANDROID_LOG_INFO, "NkSortie", "[NKWindow] surface reduite : %dx%d pour un ecran de %dx%d", l2, h2, sNkRealL, sNkRealH);
		}
	}
	void NkAndroidRealSize(ANativeWindow *nw, int32 &l, int32 &h) {
		const bool reduced = NkSurfaceScale() < 1.f;
		l = reduced ? sNkRealL : ANativeWindow_getWidth(nw);
		h = reduced ? sNkRealH : ANativeWindow_getHeight(nw);
	}
	void NkAndroidWindowSize(ANativeWindow *nw, int32 &l, int32 &h) {
		l = ANativeWindow_getWidth(nw);
		h = ANativeWindow_getHeight(nw);
		if (NkSurfaceScale() >= 1.f) {
			return;
		}
		if (l != sNkReportedL || h != sNkReportedH) { // la fenetre a change (decoupe, ecran plie, rotation) : reduire la nouvelle taille
			NkAndroidSetBuffers(nw, 0, 0);
		}
		if (NkSurfaceScale() < 1.f) {
			l = sNkBufferL;
			h = sNkBufferH;
		}
	}

	void NkAndroidRecordRealKeyboard(bool visible) {
		sAndroidSoftKeyboardVisible = visible;
	}

	NkSafeAreaInsets NkWindow::GetSafeAreaInsets() const {
		if (!mConfig.respectSafeArea) {
			return {};
		}
		return mData.mSafeArea;
	}

	NkSurfaceDesc NkWindow::GetSurfaceDesc() const {
		NkSurfaceDesc desc;
		const auto size = GetSize(); // GetSize synchronise déjà mConfig
		desc.width = size.x;
		desc.height = size.y;
		desc.dpi = GetDpiScale();
		desc.nativeWindow = mData.mNativeWindow;
		desc.appliedHints = mData.mAppliedHints;
		return desc;
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_ANDROID
