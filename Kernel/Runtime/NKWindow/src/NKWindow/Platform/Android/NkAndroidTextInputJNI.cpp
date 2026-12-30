// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkAndroidTextInputJNI.cpp
// Implémentation native des méthodes de com.nkentseu.window.NkNativeActivity.
// Reçoit le texte composé par l'IME (via InputConnection) et le convertit en
// NkTextInputEvent / NkKeyPressEvent, poussés dans le système d'événements.
//
// Actif seulement si l'app inclut les .java (androidjavafiles) et déclare
// androidactivityclass("com.nkentseu.window.NkNativeActivity"). Sinon ces
// symboles ne sont jamais appelés (le backend retombe sur KeyCharacterMap).
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_ANDROID)

#include <jni.h>
#include <android/keycodes.h>
#include <android/input.h>
#include <android/log.h>
#include <cstdint>

#include "NKWindow/Platform/Android/NkAndroidWindow.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWESystem.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkKeyboardEvent.h"

namespace {
	using namespace nkentseu;

	// Fenêtre destinataire des événements clavier logiciel. Sur mobile il n'y a
	// en pratique qu'une fenêtre ; on prend la dernière enregistrée.
	NkWindowId TargetWindowId() {
		NkWindow *w = NkAndroidGetLastWindow();
		return w ? w->GetId() : NK_INVALID_WINDOW_ID;
	}

	void EmitKey(NkKey key, NkScancode sc, jint action, NkWindowId win) {
		if (win == NK_INVALID_WINDOW_ID) {
			return;
		}
		if (action == AKEY_EVENT_ACTION_DOWN) {
			NkKeyPressEvent e(key, sc, {}, 0, false, win);
			NkWESystem::Events().Enqueue_Public(e, win);
		} else if (action == AKEY_EVENT_ACTION_UP) {
			NkKeyReleaseEvent e(key, sc, {}, 0, false, win);
			NkWESystem::Events().Enqueue_Public(e, win);
		}
	}
} // namespace

extern "C" {

// public static native void nkCommitText(String text);
JNIEXPORT void JNICALL Java_com_nkentseu_window_NkNativeActivity_nkCommitText(JNIEnv *env, jclass, jstring text) {
	if (!text) {
		return;
	}
	const nkentseu::NkWindowId win = TargetWindowId();
	if (win == nkentseu::NK_INVALID_WINDOW_ID) {
		return;
	}
	const jsize len = env->GetStringLength(text);
	if (len <= 0) {
		return;
	}
	// (06/12/2026) la sonde (debug.nkwindow.sonde=1) et la contre-epreuve (debug.nkwindow.mutation=ime-muet :
	// le texte de l'IME est jete, comme sous l'ancienne NativeActivity)
	const bool muted = nkentseu::NkAndroidMutationImeMuted();
	if (nkentseu::NkAndroidProbeInput()) {
		const char *u8 = env->GetStringUTFChars(text, nullptr);
		__android_log_print(ANDROID_LOG_INFO, "NkSonde", "ime : texte remonte \"%s\" (%d unites)%s", u8 ? u8 : "",
							static_cast<int>(len), muted ? " JETE (mutation ime-muet)" : "");
		if (u8) {
			env->ReleaseStringUTFChars(text, u8);
		}
	}
	if (muted) {
		return;
	}
	const jchar *u16 = env->GetStringChars(text, nullptr);
	if (!u16) {
		return;
	}

	for (jsize i = 0; i < len; ++i) {
		uint32_t cp = static_cast<uint32_t>(u16[i]);
		// Recombine les paires de substitution UTF-16 en point de code.
		if (cp >= 0xD800 && cp <= 0xDBFF && (i + 1) < len) {
			const uint32_t lo = static_cast<uint32_t>(u16[i + 1]);
			if (lo >= 0xDC00 && lo <= 0xDFFF) {
				cp = 0x10000u + ((cp - 0xD800u) << 10) + (lo - 0xDC00u);
				++i;
			}
		}
		if (cp == '\n' || cp == '\r') {
			EmitKey(nkentseu::NkKey::NK_Key_Enter, nkentseu::NkScancode::NK_Scancode_Enter, AKEY_EVENT_ACTION_DOWN,
					win);
			EmitKey(nkentseu::NkKey::NK_Key_Enter, nkentseu::NkScancode::NK_Scancode_Enter, AKEY_EVENT_ACTION_UP, win);
			continue;
		}
		if (cp < 0x20 || cp == 0x7F) {
			continue;
		}
		nkentseu::NkTextInputEvent evt(cp, win);
		nkentseu::NkWESystem::Events().Enqueue_Public(evt, win);
	}
	env->ReleaseStringChars(text, u16);
}

// public static native void nkKeyEvent(int keyCode, int action, int metaState);
JNIEXPORT void JNICALL Java_com_nkentseu_window_NkNativeActivity_nkKeyEvent(JNIEnv *, jclass, jint keyCode, jint action,
																			jint /*metaState*/) {
	const nkentseu::NkWindowId win = TargetWindowId();
	if (win == nkentseu::NK_INVALID_WINDOW_ID) {
		return;
	}
	if (nkentseu::NkAndroidProbeInput()) { // (06/12/2026) la sonde
		__android_log_print(ANDROID_LOG_INFO, "NkSonde", "ime : touche remontee action=%d code=%d",
							static_cast<int>(action), static_cast<int>(keyCode));
	}
	nkentseu::NkKey key = nkentseu::NkKey::NK_Key_Unknown;
	nkentseu::NkScancode sc = nkentseu::NkScancode::NK_Scancode_Unknown;
	switch (keyCode) {
		case AKEYCODE_DEL:
			key = nkentseu::NkKey::NK_Key_Back;
			sc = nkentseu::NkScancode::NK_Scancode_Backspace;
			break;
		case AKEYCODE_FORWARD_DEL:
			key = nkentseu::NkKey::NK_Key_Delete;
			sc = nkentseu::NkScancode::NK_Scancode_Delete;
			break;
		case AKEYCODE_ENTER:
		case AKEYCODE_NUMPAD_ENTER:
			key = nkentseu::NkKey::NK_Key_Enter;
			sc = nkentseu::NkScancode::NK_Scancode_Enter;
			break;
		case AKEYCODE_TAB:
			key = nkentseu::NkKey::NK_Key_Tab;
			sc = nkentseu::NkScancode::NK_Scancode_Tab;
			break;
		case AKEYCODE_DPAD_LEFT:
			key = nkentseu::NkKey::NK_Key_Left;
			break;
		case AKEYCODE_DPAD_RIGHT:
			key = nkentseu::NkKey::NK_Key_Right;
			break;
		case AKEYCODE_DPAD_UP:
			key = nkentseu::NkKey::NK_Key_Up;
			break;
		case AKEYCODE_DPAD_DOWN:
			key = nkentseu::NkKey::NK_Key_Down;
			break;
		default:
			return;
	}
	EmitKey(key, sc, action, win);
}

// Ancre anti-GC : ces natives ne sont appelées QUE depuis Java (aucun référent
// C++), donc le linker les élimine du .so (--gc-sections) et l'appel Java échoue
// avec UnsatisfiedLinkError. On les référence ici ; NkWindow::Create (Android)
// appelle NkAndroidImeJniAnchor() pour forcer la conservation de ce fichier.
JNIEXPORT void *NkAndroidImeJniAnchor() {
	static void *const anchor[] = {
		reinterpret_cast<void *>(&Java_com_nkentseu_window_NkNativeActivity_nkCommitText),
		reinterpret_cast<void *>(&Java_com_nkentseu_window_NkNativeActivity_nkKeyEvent),
	};
	return anchor[0];
}

// (06/12/2026) L'ENREGISTREMENT EXPLICITE DES NATIVES. Le .so d'une NativeActivity est ouvert par
// l'activite elle-meme (loadNativeCode), PAS par System.loadLibrary : la machine Java ne le compte pas parmi ses
// bibliotheques et ne trouve donc pas Java_com_nkentseu_window_NkNativeActivity_* par leur nom (UnsatisfiedLinkError
// au premier caractere, sur le fil de l'interface : l'application meurt). RegisterNatives les lie sans dependre de
// cette recherche. Appele par le fil natif avant la premiere demande de clavier (NkAndroidTryActivityKeyboard), sur la
// classe de l'activite courante ; rend JNI_FALSE si elle ne les declare pas (NativeActivity standard).
JNIEXPORT jboolean NkAndroidImeRegisterNatives(JNIEnv *env, jclass classe) {
	if (!env || !classe) {
		return JNI_FALSE;
	}
	const JNINativeMethod methods[] = {
		{"nkCommitText", "(Ljava/lang/String;)V",
		 reinterpret_cast<void *>(&Java_com_nkentseu_window_NkNativeActivity_nkCommitText)},
		{"nkKeyEvent", "(III)V", reinterpret_cast<void *>(&Java_com_nkentseu_window_NkNativeActivity_nkKeyEvent)},
	};
	const jint r = env->RegisterNatives(classe, methods, 2);
	if (env->ExceptionCheck()) {
		env->ExceptionClear();
		return JNI_FALSE;
	}
	return r == JNI_OK ? JNI_TRUE : JNI_FALSE;
}

} // extern "C"

#endif // NKENTSEU_PLATFORM_ANDROID
