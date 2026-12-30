// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

// =============================================================================
// NkAndroid.h
// Android NDK entry point.
// =============================================================================

/**
 * @file NkAndroid.h
 * @brief Point d'entrée Android (NDK) : android_main attend la fenêtre, lit le nom du paquet par JNI, fixe HOME,
 * démarre le runtime et appelle nkmain().
 * @ingroup NKWindow
 * @note args ne contient que le nom du paquet : Android ne transmet aucun argument utilisateur (voir
 * NkEntryState::GetArgs).
 */

#include "NKWindow/Core/NkEntry.h"
#include "NKLogger/NkLog.h"
#include "NKCore/NkTraits.h"

#include <stdlib.h> // (10/12/2026) setenv : HOME, le dossier prive de l'application
#include <android/looper.h>
#include <android_native_app_glue.h>
#include <jni.h>

#ifndef NK_APP_NAME
#define NK_APP_NAME "android_app"
#endif

#ifndef NK_ANDROID_BOOT_TAG
#define NK_ANDROID_BOOT_TAG "NkAndroidBoot"
#endif

#define NK_ANDROID_BOOTLOG(...) logger.Infof(__VA_ARGS__)

namespace nkentseu {
	inline NkEntryState *gState = nullptr;
	extern android_app *nk_android_global_app;
} // namespace nkentseu

/**
 * @fn android_main
 * @brief Point d'entrée du processus Android : attend APP_CMD_INIT_WINDOW avant nkmain(), fixe HOME sur le dossier
 * privé de l'application, lit le nom du paquet par JNI, démarre le runtime, appelle nkmain() puis l'arrête.
 * @param app État de l'application fourni par android_native_app_glue.
 * @note Rend la main sans appeler nkmain() si l'application est détruite ou sans fenêtre avant le démarrage, ou si le
 * runtime n'a pas démarré.
 * @note HOME reçoit internalDataPath de l'activité (/data/user/0/<paquet>/files), pour que les réglages ne partent pas
 * vers /data/.config : NkDirectory::GetHomeDirectory lit HOME.
 */
extern "C" void android_main(android_app *app) {
	NK_ANDROID_BOOTLOG("android_main enter app=%p", static_cast<void *>(app));
	if (!app) {
		NK_ANDROID_BOOTLOG("android_main abort: app == null");
		return;
	}

	// app_dummy();
	NK_ANDROID_BOOTLOG("app_dummy done");
	nkentseu::nk_android_global_app = app;

	// Wait explicitly for APP_CMD_INIT_WINDOW before entering nkmain().
	// This matches the stable startup pattern used in working examples.
	while (!app->window && !app->destroyRequested) {
		int events = 0;
		android_poll_source *source = nullptr;
		const int pollResult = ALooper_pollOnce(-1, nullptr, &events, reinterpret_cast<void **>(&source));
		if (pollResult >= 0 && source) {
			source->process(app, source);
		}
	}
	NK_ANDROID_BOOTLOG("window wait done window=%p destroyRequested=%d", static_cast<void *>(app->window),
					   app->destroyRequested);

	if (app->destroyRequested || !app->window) {
		NK_ANDROID_BOOTLOG("android_main early exit before state creation");
		nkentseu::nk_android_global_app = nullptr;
		return;
	}

	// (10/12/2026) LE DOSSIER DE L'UTILISATEUR SUR ANDROID : le dossier PRIVE de l'application
	// (internalDataPath de l'activite, /data/user/0/<paquet>/files). Avant, HOME valait « /data » : les reglages d'un
	// jeu Unkeny partaient vers /data/.config/Nkentseu/... (« reglages : ecriture impossible », APK 2 de NKORA, logcat
	// du 10/12 12:30), donc ni reglages ni profil gardes. NkDirectory::GetHomeDirectory lit HOME et GetAppDataDirectory
	// en tire HOME/.config : poser HOME ICI, au point d'entree, sert tous les jeux et applications Nkentseu sur
	// Android, sans toucher a l'en-tete de NKFileSystem. Preuve : sur l'emulateur, reglages ecrits puis relus apres
	// relance.
	if (app->activity && app->activity->internalDataPath && app->activity->internalDataPath[0] != '\0') {
		setenv("HOME", app->activity->internalDataPath, 1);
		NK_ANDROID_BOOTLOG("HOME = %s", app->activity->internalDataPath);
	}

	// Read package metadata with JNI.
	JNIEnv *env = nullptr;
	bool attachedThread = false;
	NK_ANDROID_BOOTLOG("before JNI attach vm=%p", app->activity ? static_cast<void *>(app->activity->vm) : nullptr);
	if (app->activity && app->activity->vm) {
		if (app->activity->vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK) {
			if (app->activity->vm->AttachCurrentThread(&env, nullptr) == JNI_OK) {
				attachedThread = true;
			} else {
				env = nullptr;
			}
		}
	}
	NK_ANDROID_BOOTLOG("after JNI attach env=%p attachedThread=%d", static_cast<void *>(env), attachedThread ? 1 : 0);

	nkentseu::NkString packageName;
	if (env && app->activity) {
		jobject actObj = app->activity->clazz;
		if (actObj) {
			jclass actCls = env->GetObjectClass(actObj);
			if (actCls) {
				jmethodID getPkg = env->GetMethodID(actCls, "getPackageName", "()Ljava/lang/String;");
				if (getPkg) {
					jstring jstr = static_cast<jstring>(env->CallObjectMethod(actObj, getPkg));
					if (jstr) {
						const char *cs = env->GetStringUTFChars(jstr, nullptr);
						if (cs) {
							packageName = cs;
							env->ReleaseStringUTFChars(jstr, cs);
						}
						env->DeleteLocalRef(jstr);
					}
				}
				env->DeleteLocalRef(actCls);
			}
		}
	}
	NK_ANDROID_BOOTLOG("packageName extracted length=%llu", static_cast<unsigned long long>(packageName.Size()));

	if (attachedThread && app->activity && app->activity->vm) {
		app->activity->vm->DetachCurrentThread();
	}
	NK_ANDROID_BOOTLOG("JNI detach done");

	nkentseu::NkVector<nkentseu::NkString> args;
	if (!packageName.Empty()) {
		args.PushBack(packageName);
	}
	NK_ANDROID_BOOTLOG("args built size=%llu", static_cast<unsigned long long>(args.Size()));

	if (!nkentseu::NkEntryRuntimeInit(NK_APP_NAME)) {
		NK_ANDROID_BOOTLOG("NkEntryRuntimeInit failed");
		nkentseu::nk_android_global_app = nullptr;
		return;
	}

	NK_ANDROID_BOOTLOG("before NkEntryState ctor");
	nkentseu::NkEntryState state(app, nkentseu::traits::NkMove(args));
	NK_ANDROID_BOOTLOG("after NkEntryState ctor");
	nkentseu::NkApplyEntryAppName(state, NK_APP_NAME);
	nkentseu::gState = &state;

	NK_ANDROID_BOOTLOG("before nkmain");
	nkmain(state);
	NK_ANDROID_BOOTLOG("after nkmain");

	nkentseu::gState = nullptr;
	nkentseu::NkEntryRuntimeShutdown(true);
	nkentseu::nk_android_global_app = nullptr;
	NK_ANDROID_BOOTLOG("android_main exit");
}
