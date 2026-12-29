// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkHarmonyPhotoBridge.cpp
// =============================================================================
// Description :
//   HarmonyOS, le pont NAPI de la photo (voir l'en-tête).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

// NkHarmonyOS.h (NKWindow) appelle NkHarmonyOnNapiInitPhoto au chargement de la bibliothèque, par un symbole FAIBLE :
// une application qui n'utilise pas NKCamera ne lie rien de ceci.

#include "NKCamera/Backend/NkHarmonyPhotoBridge.h"

#if defined(NKENTSEU_PLATFORM_HARMONYOS)

#include "NKCore/NkAtomic.h"
#include "NKLogger/NkLog.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"

#include <napi/native_api.h>

namespace nkentseu {

	namespace {

		struct NkArkPickRequest {
				NkString folder;
				NkString name;
				uint32 maxSide = 0;
				uint32 maxCount = 1;
		};

		threading::NkMutex gLock;
		NkString gPrivateFolder;
		napi_threadsafe_function gOpen = nullptr;
		napi_threadsafe_function gAsk = nullptr;
		NkAtomicInt32 gPermission{nk_int32(NkCameraPermission::NK_CameraPermission_Not_Asked)};
		NkAtomicBool gInBackground{false};
		NkAtomicInt32 gRotation{0};

		NkString NapiString(napi_env env, napi_value v) {
			size_t n = 0;
			if (napi_get_value_string_utf8(env, v, nullptr, 0, &n) != napi_ok || n == 0)
				return NkString();
			NkString s;
			s.Resize(n + 1);
			napi_get_value_string_utf8(env, v, s.Data(), n + 1, &n);
			s.Resize(n);
			return s;
		}

		// Sur le thread de l'interface : appelle la fonction ArkTS (folder, name, maxSide, maxCount).
		void CallOpen(napi_env env, napi_value function, void *, void *data) {
			memory::NkUniquePtr<NkArkPickRequest> d(static_cast<NkArkPickRequest *>(data));
			if (!env || !function || !d)
				return;
			napi_value a[4];
			napi_create_string_utf8(env, d->folder.CStr(), d->folder.Size(), &a[0]);
			napi_create_string_utf8(env, d->name.CStr(), d->name.Size(), &a[1]);
			napi_create_uint32(env, d->maxSide, &a[2]);
			napi_create_uint32(env, d->maxCount, &a[3]);
			napi_value undefinedValue;
			napi_get_undefined(env, &undefinedValue);
			napi_call_function(env, undefinedValue, function, 4, a, nullptr);
		}

		void CallAsk(napi_env env, napi_value function, void *, void *) {
			if (!env || !function)
				return;
			napi_value undefinedValue;
			napi_get_undefined(env, &undefinedValue);
			napi_call_function(env, undefinedValue, function, 0, nullptr, nullptr);
		}

		napi_threadsafe_function BindFunction(napi_env env, napi_value function,
											  napi_threadsafe_function_call_js callJs) {
			napi_valuetype type = napi_undefined;
			napi_typeof(env, function, &type);
			if (type != napi_function)
				return nullptr;
			napi_value name;
			napi_create_string_utf8(env, "NkPhoto", NAPI_AUTO_LENGTH, &name);
			napi_threadsafe_function f = nullptr;
			napi_create_threadsafe_function(env, function, nullptr, name, 0, 1, nullptr, nullptr, nullptr, callJs, &f);
			return f;
		}

		// nkPhotoInstaller(dossierPrive, ouvrir, demanderCamera)
		napi_value InstallBridge(napi_env env, napi_callback_info info) {
			size_t n = 3;
			napi_value a[3] = {nullptr, nullptr, nullptr};
			napi_get_cb_info(env, info, &n, a, nullptr, nullptr);
			if (n < 3)
				return nullptr;
			const NkString folder = NapiString(env, a[0]);
			napi_threadsafe_function openFunction = BindFunction(env, a[1], CallOpen);
			napi_threadsafe_function askFunction = BindFunction(env, a[2], CallAsk);
			threading::NkScopedLock<threading::NkMutex> lk(gLock);
			// Une activité recréée présente des fonctions neuves : les anciennes appartiennent à une page morte.
			if (gOpen)
				napi_release_threadsafe_function(gOpen, napi_tsfn_abort);
			if (gAsk)
				napi_release_threadsafe_function(gAsk, napi_tsfn_abort);
			gPrivateFolder = folder;
			gOpen = openFunction;
			gAsk = askFunction;
			logger.Infof("[NkHarmonyPhoto] pont pose, dossier %s", folder.CStr());
			return nullptr;
		}

		// nkPhotoPermission(etat) : une valeur de NkCameraPermission
		napi_value Permission(napi_env env, napi_callback_info info) {
			size_t n = 1;
			napi_value a = nullptr;
			napi_get_cb_info(env, info, &n, &a, nullptr, nullptr);
			int32_t state = 0;
			if (n == 1 && napi_get_value_int32(env, a, &state) == napi_ok && state >= 0 && state <= 4)
				gPermission.Store(state);
			return nullptr;
		}

		// nkPhotoRotation(quarts) : Display.rotation, de 0 à 3
		napi_value Rotation(napi_env env, napi_callback_info info) {
			size_t n = 1;
			napi_value a = nullptr;
			napi_get_cb_info(env, info, &n, &a, nullptr, nullptr);
			int32_t quarters = 0;
			if (n == 1 && napi_get_value_int32(env, a, &quarters) == napi_ok)
				gRotation.Store((quarters & 3) * 90);
			return nullptr;
		}

		// nkPhotoArrierePlan(cachee)
		napi_value OnBackground(napi_env env, napi_callback_info info) {
			size_t n = 1;
			napi_value a = nullptr;
			napi_get_cb_info(env, info, &n, &a, nullptr, nullptr);
			bool hidden = false;
			if (n == 1 && napi_get_value_bool(env, a, &hidden) == napi_ok)
				gInBackground.Store(hidden);
			return nullptr;
		}

	} // namespace

	// Le pont est posé quand ArkTS a donné ses fonctions.
	bool NkHarmonyPhotoReady() {
		threading::NkScopedLock<threading::NkMutex> lk(gLock);
		return gOpen != nullptr && !gPrivateFolder.Empty();
	}

	// Le dossier privé donné par ArkTS.
	NkString NkHarmonyPhotoFilesDir() {
		threading::NkScopedLock<threading::NkMutex> lk(gLock);
		return gPrivateFolder;
	}

	// Envoie la demande au fil de l'interface ; ArkTS la rend.
	bool NkHarmonyPhotoPick(const NkString &folder, const NkString &slot, uint32 maxSide, uint32 maxCount) {
		threading::NkScopedLock<threading::NkMutex> lk(gLock);
		if (!gOpen)
			return false;
		memory::NkUniquePtr<NkArkPickRequest> d = memory::NkMakeUnique<NkArkPickRequest>();
		d->folder = folder;
		d->name = slot;
		d->maxSide = maxSide;
		d->maxCount = maxCount > 0 ? maxCount : 1;
		if (napi_call_threadsafe_function(gOpen, d.Get(), napi_tsfn_nonblocking) != napi_ok)
			return false;
		(void)d.Release(); // rendue par CallOpen
		return true;
	}

	// La permission, tenue à jour par ArkTS.
	NkCameraPermission NkHarmonyCameraPermission() {
		return NkCameraPermission(uint32(gPermission.Load()));
	}

	// La rotation de l'écran, tenue à jour par ArkTS.
	int32 NkHarmonyDisplayRotation() {
		return gRotation.Load();
	}

	// Pose la question par ArkTS ; la permission est en attente jusqu'à la réponse.
	bool NkHarmonyAskCamera() {
		threading::NkScopedLock<threading::NkMutex> lk(gLock);
		if (!gAsk)
			return false;
		gPermission.Store(nk_int32(NkCameraPermission::NK_CameraPermission_Pending));
		return napi_call_threadsafe_function(gAsk, nullptr, napi_tsfn_nonblocking) == napi_ok;
	}

	// L'arrière-plan, tenu à jour par ArkTS.
	bool NkHarmonyInBackground() {
		return gInBackground.Load();
	}

} // namespace nkentseu

extern "C" __attribute__((visibility("default"))) void NkHarmonyOnNapiInitPhoto(napi_env env, napi_value exports) {
	const napi_property_descriptor p[] = {
		{"nkPhotoInstaller", nullptr, nkentseu::InstallBridge, nullptr, nullptr, nullptr, napi_enumerable, nullptr},
		{"nkPhotoPermission", nullptr, nkentseu::Permission, nullptr, nullptr, nullptr, napi_enumerable, nullptr},
		{"nkPhotoRotation", nullptr, nkentseu::Rotation, nullptr, nullptr, nullptr, napi_enumerable, nullptr},
		{"nkPhotoArrierePlan", nullptr, nkentseu::OnBackground, nullptr, nullptr, nullptr, napi_enumerable, nullptr},
	};
	napi_define_properties(env, exports, sizeof(p) / sizeof(p[0]), p);
}

#endif // NKENTSEU_PLATFORM_HARMONYOS
