// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkHarmonyPhotoBridge.cpp : HarmonyOS, le pont NAPI de la photo (voir l'en-tête).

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

		struct NkDemandePhoto {
				NkString dossier;
				NkString nom;
				uint32 grandCote = 0;
				uint32 combien = 1;
		};

		threading::NkMutex gVerrou;
		NkString gDossierPrive;
		napi_threadsafe_function gOuvrir = nullptr;
		napi_threadsafe_function gDemander = nullptr;
		NkAtomicInt32 gPermission{nk_int32(NkCameraPermission::NK_CAMERA_PERMISSION_NOT_ASKED)};
		NkAtomicBool gDerriere{false};
		NkAtomicInt32 gRotation{0};

		NkString Texte(napi_env env, napi_value v) {
			size_t n = 0;
			if (napi_get_value_string_utf8(env, v, nullptr, 0, &n) != napi_ok || n == 0)
				return NkString();
			NkString s;
			s.Resize(n + 1);
			napi_get_value_string_utf8(env, v, s.Data(), n + 1, &n);
			s.Resize(n);
			return s;
		}

		// Sur le thread de l'interface : appelle la fonction ArkTS (dossier, nom, grandCote, combien).
		void AppelerOuvrir(napi_env env, napi_value fonction, void *, void *donnees) {
			memory::NkUniquePtr<NkDemandePhoto> d(static_cast<NkDemandePhoto *>(donnees));
			if (!env || !fonction || !d)
				return;
			napi_value a[4];
			napi_create_string_utf8(env, d->dossier.CStr(), d->dossier.Size(), &a[0]);
			napi_create_string_utf8(env, d->nom.CStr(), d->nom.Size(), &a[1]);
			napi_create_uint32(env, d->grandCote, &a[2]);
			napi_create_uint32(env, d->combien, &a[3]);
			napi_value rien;
			napi_get_undefined(env, &rien);
			napi_call_function(env, rien, fonction, 4, a, nullptr);
		}

		void AppelerDemander(napi_env env, napi_value fonction, void *, void *) {
			if (!env || !fonction)
				return;
			napi_value rien;
			napi_get_undefined(env, &rien);
			napi_call_function(env, rien, fonction, 0, nullptr, nullptr);
		}

		napi_threadsafe_function Relier(napi_env env, napi_value fonction, napi_threadsafe_function_call_js appel) {
			napi_valuetype type = napi_undefined;
			napi_typeof(env, fonction, &type);
			if (type != napi_function)
				return nullptr;
			napi_value nom;
			napi_create_string_utf8(env, "NkPhoto", NAPI_AUTO_LENGTH, &nom);
			napi_threadsafe_function f = nullptr;
			napi_create_threadsafe_function(env, fonction, nullptr, nom, 0, 1, nullptr, nullptr, nullptr, appel, &f);
			return f;
		}

		// nkPhotoInstaller(dossierPrive, ouvrir, demanderCamera)
		napi_value Installer(napi_env env, napi_callback_info info) {
			size_t n = 3;
			napi_value a[3] = {nullptr, nullptr, nullptr};
			napi_get_cb_info(env, info, &n, a, nullptr, nullptr);
			if (n < 3)
				return nullptr;
			const NkString dossier = Texte(env, a[0]);
			napi_threadsafe_function ouvrir = Relier(env, a[1], AppelerOuvrir);
			napi_threadsafe_function demander = Relier(env, a[2], AppelerDemander);
			threading::NkScopedLock<threading::NkMutex> lk(gVerrou);
			// Une activité recréée présente des fonctions neuves : les anciennes appartiennent à une page morte.
			if (gOuvrir)
				napi_release_threadsafe_function(gOuvrir, napi_tsfn_abort);
			if (gDemander)
				napi_release_threadsafe_function(gDemander, napi_tsfn_abort);
			gDossierPrive = dossier;
			gOuvrir = ouvrir;
			gDemander = demander;
			logger.Infof("[NkHarmonyPhoto] pont pose, dossier %s", dossier.CStr());
			return nullptr;
		}

		// nkPhotoPermission(etat) : une valeur de NkCameraPermission
		napi_value Permission(napi_env env, napi_callback_info info) {
			size_t n = 1;
			napi_value a = nullptr;
			napi_get_cb_info(env, info, &n, &a, nullptr, nullptr);
			int32_t etat = 0;
			if (n == 1 && napi_get_value_int32(env, a, &etat) == napi_ok && etat >= 0 && etat <= 4)
				gPermission.Store(etat);
			return nullptr;
		}

		// nkPhotoRotation(quarts) : Display.rotation, de 0 à 3
		napi_value Rotation(napi_env env, napi_callback_info info) {
			size_t n = 1;
			napi_value a = nullptr;
			napi_get_cb_info(env, info, &n, &a, nullptr, nullptr);
			int32_t quarts = 0;
			if (n == 1 && napi_get_value_int32(env, a, &quarts) == napi_ok)
				gRotation.Store((quarts & 3) * 90);
			return nullptr;
		}

		// nkPhotoArrierePlan(cachee)
		napi_value ArrierePlan(napi_env env, napi_callback_info info) {
			size_t n = 1;
			napi_value a = nullptr;
			napi_get_cb_info(env, info, &n, &a, nullptr, nullptr);
			bool cachee = false;
			if (n == 1 && napi_get_value_bool(env, a, &cachee) == napi_ok)
				gDerriere.Store(cachee);
			return nullptr;
		}

	} // namespace

	// Le pont est posé quand ArkTS a donné ses fonctions.
	bool NkHarmonyPhotoReady() {
		threading::NkScopedLock<threading::NkMutex> lk(gVerrou);
		return gOuvrir != nullptr && !gDossierPrive.Empty();
	}

	// Le dossier privé donné par ArkTS.
	NkString NkHarmonyPhotoFilesDir() {
		threading::NkScopedLock<threading::NkMutex> lk(gVerrou);
		return gDossierPrive;
	}

	// Envoie la demande au fil de l'interface ; ArkTS la rend.
	bool NkHarmonyPhotoPick(const NkString &folder, const NkString &slot, uint32 maxSide, uint32 maxCount) {
		threading::NkScopedLock<threading::NkMutex> lk(gVerrou);
		if (!gOuvrir)
			return false;
		memory::NkUniquePtr<NkDemandePhoto> d = memory::NkMakeUnique<NkDemandePhoto>();
		d->dossier = folder;
		d->nom = slot;
		d->grandCote = maxSide;
		d->combien = maxCount > 0 ? maxCount : 1;
		if (napi_call_threadsafe_function(gOuvrir, d.Get(), napi_tsfn_nonblocking) != napi_ok)
			return false;
		(void)d.Release(); // rendue par AppelerOuvrir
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
		threading::NkScopedLock<threading::NkMutex> lk(gVerrou);
		if (!gDemander)
			return false;
		gPermission.Store(nk_int32(NkCameraPermission::NK_CAMERA_PERMISSION_PENDING));
		return napi_call_threadsafe_function(gDemander, nullptr, napi_tsfn_nonblocking) == napi_ok;
	}

	// L'arrière-plan, tenu à jour par ArkTS.
	bool NkHarmonyInBackground() {
		return gDerriere.Load();
	}

} // namespace nkentseu

extern "C" __attribute__((visibility("default"))) void NkHarmonyOnNapiInitPhoto(napi_env env, napi_value exports) {
	const napi_property_descriptor p[] = {
		{"nkPhotoInstaller", nullptr, nkentseu::Installer, nullptr, nullptr, nullptr, napi_enumerable, nullptr},
		{"nkPhotoPermission", nullptr, nkentseu::Permission, nullptr, nullptr, nullptr, napi_enumerable, nullptr},
		{"nkPhotoRotation", nullptr, nkentseu::Rotation, nullptr, nullptr, nullptr, napi_enumerable, nullptr},
		{"nkPhotoArrierePlan", nullptr, nkentseu::ArrierePlan, nullptr, nullptr, nullptr, napi_enumerable, nullptr},
	};
	napi_define_properties(env, exports, sizeof(p) / sizeof(p[0]), p);
}

#endif // NKENTSEU_PLATFORM_HARMONYOS
