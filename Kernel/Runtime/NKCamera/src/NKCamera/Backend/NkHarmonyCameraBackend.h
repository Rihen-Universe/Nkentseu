// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkHarmonyCameraBackend.h : le dorsal HarmonyOS de la capture caméra (ohcamera et récepteur d'images natif).

/**
 * @file NkHarmonyCameraBackend.h
 * @brief NkHarmonyCameraBackend : la caméra de HarmonyOS par ohcamera, les images par le récepteur natif, copiées en
 *        NV12 serré.
 * @ingroup CameraBackends
 *
 * Chaîne : OH_CameraManager -> entrée (la caméra) + sortie de vue (la surface du récepteur OH_ImageReceiverNative) dans
 * une OH_CaptureSession. Chaque image arrive sur un thread du système ; elle est copiée en NV12 serré et rendue aussitôt.
 *
 * Rien n'est deviné :
 *   - l'ordre des couleurs (NV12 ou NV21) et le pas des lignes se lisent sur le tampon (OH_NativeBuffer_GetConfig) ;
 *   - l'inclinaison du capteur vient de OH_CameraDevice_GetCameraOrientation.
 * Version 12 de l'API seulement : le rappel « avec donnée » du récepteur (OnImageArrive) est plus récent, et un symbole
 * absent empêcherait TOUTE l'application de se charger. Le rappel d'origine ne dit pas à qui il parle : l'instance
 * ouverte est donc gardée dans sActif (une seule caméra ouverte à la fois, comme sur tout téléphone).
 *
 * Bibliothèques : ohcamera, ohimage, image_receiver, native_buffer, ace_napi.z.
 * Permission (ohos.permission.CAMERA) et rotation de l'écran : par ArkTS (NkHarmonyPhotoBridge). Pas de vidéo.
 */

#pragma once

#include "NKCamera/NKICameraBackend.h"
#include "NKCamera/Backend/NkHarmonyPhotoBridge.h"
#include "NKContainers/String/NkFormat.h"
#include "NKCore/NkAtomic.h"
#include "NKImage/Core/NkImage.h"
#include "NKLogger/NkLog.h"
#include "NKMemory/NkFunction.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"

#include <multimedia/image_framework/image/image_native.h>
#include <multimedia/image_framework/image/image_receiver_native.h>
#include <native_buffer/native_buffer.h>
#include <ohcamera/camera.h>
#include <ohcamera/camera_device.h>
#include <ohcamera/camera_input.h>
#include <ohcamera/camera_manager.h>
#include <ohcamera/capture_session.h>
#include <ohcamera/preview_output.h>

// Absentes de l'émulateur (une version 12 d'avant la sortie) : déclarées faibles, elles valent nullptr là où elles
// manquent au lieu d'empêcher l'application de se charger.
#pragma weak OH_CameraManager_GetSupportedCameraOutputCapabilityWithSceneMode
#pragma weak OH_ImageNative_GetTimestamp

namespace nkentseu {

	/**
	 * @brief Le dorsal HarmonyOS : ohcamera pour la session, le récepteur d'images natif pour les images, une seule caméra ouverte à la fois.
	 * @ingroup CameraBackends
	 */
	class NkHarmonyCameraBackend : public NKICameraBackend {
		public:
			NkHarmonyCameraBackend() = default;

			~NkHarmonyCameraBackend() override {
				Shutdown();
			}

			bool Init() override {
				if (mGestion)
					return true;
				const Camera_ErrorCode e = OH_Camera_GetCameraManager(&mGestion);
				if (e != CAMERA_OK || !mGestion) {
					Echec("OH_Camera_GetCameraManager", e);
					mGestion = nullptr;
					return false;
				}
				return true;
			}

			void Shutdown() override {
				StopStreaming();
				if (mGestion) {
					OH_Camera_DeleteCameraManager(mGestion);
					mGestion = nullptr;
				}
			}

			NkVector<NkCameraDevice> EnumerateDevices() override {
				NkVector<NkCameraDevice> liste;
				Camera_Device *cameras = nullptr;
				uint32_t n = 0;
				if (!mGestion || OH_CameraManager_GetSupportedCameras(mGestion, &cameras, &n) != CAMERA_OK || !cameras)
					return liste;
				for (uint32_t i = 0; i < n; ++i) {
					NkCameraDevice d;
					d.index = i;
					d.id = cameras[i].cameraId ? cameras[i].cameraId : "";
					d.name = NkString("Camera ") + d.id;
					d.facing = cameras[i].cameraPosition == CAMERA_POSITION_FRONT  ? NkCameraFacing::NK_CAMERA_FACING_FRONT
							   : cameras[i].cameraPosition == CAMERA_POSITION_BACK ? NkCameraFacing::NK_CAMERA_FACING_BACK
																				   : NkCameraFacing::NK_CAMERA_FACING_EXTERNAL;
					uint32_t angle = 0;
					if (OH_CameraDevice_GetCameraOrientation(&cameras[i], &angle) == CAMERA_OK)
						d.sensorOrientation = int32(angle);
					Profils(cameras[i], [&d](const Camera_Profile &p) {
						NkCameraDevice::Mode m;
						m.width = p.size.width;
						m.height = p.size.height;
						m.fps = 30;
						m.format = NkPixelFormat::NK_PIXEL_NV12;
						d.modes.PushBack(m);
						return false;
					});
					liste.PushBack(traits::NkMove(d));
				}
				OH_CameraManager_DeleteSupportedCameras(mGestion, cameras, n);
				return liste;
			}

			void SetHotPlugCallback(NkCameraHotPlugCallback) override {
				// Un téléphone ne branche pas de caméra : EnumerateDevices est relu à chaque ouverture.
			}

			bool StartStreaming(const NkCameraConfig &config) override {
				StopStreaming();
				mErreur.Store(nk_int32(NkCameraErrorCode::NK_CAMERA_ERROR_INTERNAL));
				if (!mGestion) {
					mLastError = "gestionnaire de cameras absent";
					return false;
				}
				if (GetPermission() != NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED) {
					mErreur.Store(nk_int32(NkCameraErrorCode::NK_CAMERA_ERROR_PERMISSION));
					mLastError = "ohos.permission.CAMERA non accordee";
					return false;
				}
				Camera_Device *cameras = nullptr;
				uint32_t n = 0;
				const Camera_ErrorCode e = OH_CameraManager_GetSupportedCameras(mGestion, &cameras, &n);
				bool fait = false;
				if (e != CAMERA_OK || !cameras || config.deviceIndex >= n) {
					mErreur.Store(nk_int32(NkCameraErrorCode::NK_CAMERA_ERROR_NO_DEVICE));
					mLastError = "aucune camera a ce rang";
				}
				else
					fait = Ouvrir(cameras[config.deviceIndex], config);
				if (cameras)
					OH_CameraManager_DeleteSupportedCameras(mGestion, cameras, n);
				if (!fait) {
					const nk_int32 raison = mErreur.Load();
					StopStreaming();
					mErreur.Store(raison);
					logger.Errorf("[NkHarmonyCamera] %s", mLastError.CStr());
					return false;
				}
				mErreur.Store(nk_int32(NkCameraErrorCode::NK_CAMERA_ERROR_NONE));
				mState.Store(nk_int32(NkCameraState::NK_CAM_STATE_STREAMING));
				logger.Infof("[NkHarmonyCamera] flux %ux%u", mWidth, mHeight);
				return true;
			}

			void StopStreaming() override {
				{
					// Plus aucun rappel ne nous trouve, et celui qui lit une image a fini : ensuite seulement on détruit.
					threading::NkScopedLock<threading::NkMutex> lk(sVerrou);
					if (sActif == this)
						sActif = nullptr;
				}
				if (mSession) {
					OH_CaptureSession_Stop(mSession);
					OH_CaptureSession_Release(mSession);
					mSession = nullptr;
				}
				if (mEntree) {
					OH_CameraInput_Close(mEntree);
					OH_CameraInput_Release(mEntree);
					mEntree = nullptr;
				}
				if (mSortie) {
					OH_PreviewOutput_Release(mSortie);
					mSortie = nullptr;
				}
				if (mRecepteur) {
					OH_ImageReceiverNative_Off(mRecepteur);
					OH_ImageReceiverNative_Release(mRecepteur);
					mRecepteur = nullptr;
				}
				{
					threading::NkScopedLock<threading::NkMutex> lk(mMutex);
					mHasFrame = false;
				}
				mState.Store(nk_int32(NkCameraState::NK_CAM_STATE_CLOSED));
			}

			NkCameraState GetState() const override {
				return NkCameraState(uint32(mState.Load()));
			}

			void SetFrameCallback(NkFrameCallback cb) override {
				mFrameCb = traits::NkMove(cb);
			}

			bool GetLastFrame(NkCameraFrame &out) override {
				threading::NkScopedLock<threading::NkMutex> lk(mMutex);
				if (!mHasFrame)
					return false;
				out = mLastFrame;
				return true;
			}

			bool CapturePhoto(NkPhotoCaptureResult &r) override {
				r.success = GetLastFrame(r.frame);
				if (!r.success)
					r.errorMsg = "aucune image";
				return r.success;
			}

			bool CapturePhotoToFile(const NkString &) override {
				mLastError = "passer par NkPhotoCamera::TakePhoto puis NkPhotoSave";
				return false;
			}

			bool StartVideoRecord(const NkVideoRecordConfig &) override {
				mLastError = "enregistrement video absent du dorsal HarmonyOS";
				return false;
			}

			void StopVideoRecord() override {
			}

			bool IsRecording() const override {
				return false;
			}

			float GetRecordingDurationSeconds() const override {
				return 0.f;
			}

			uint32 GetWidth() const override {
				return mWidth;
			}

			uint32 GetHeight() const override {
				return mHeight;
			}

			uint32 GetFPS() const override {
				return 30;
			}

			NkPixelFormat GetFormat() const override {
				return NkPixelFormat::NK_PIXEL_NV12;
			}

			NkString GetLastError() const override {
				return mLastError;
			}

			NkCameraPermission GetPermission() override {
				return NkHarmonyCameraPermission();
			}

			bool RequestPermission() override {
				return NkHarmonyAskCamera();
			}

			NkCameraErrorCode GetErrorCode() const override {
				return NkCameraErrorCode(uint32(mErreur.Load()));
			}

			int32 GetDisplayRotation() override {
				return NkHarmonyDisplayRotation();
			}

			bool IsAppInBackground() override {
				return NkHarmonyInBackground();
			}

		private:
			void Echec(const char *quoi, Camera_ErrorCode e) {
				PoserErreur(e);
				mLastError = NkFormat("{0} : {1}", quoi, int32(e));
			}

			void PoserErreur(Camera_ErrorCode e) {
				mErreur.Store(nk_int32(e == CAMERA_CONFLICT_CAMERA		? NkCameraErrorCode::NK_CAMERA_ERROR_BUSY
									   : e == CAMERA_DEVICE_DISABLED	? NkCameraErrorCode::NK_CAMERA_ERROR_DISABLED
									   : e == CAMERA_DEVICE_PREEMPTED ? NkCameraErrorCode::NK_CAMERA_ERROR_INTERRUPTED
																		: NkCameraErrorCode::NK_CAMERA_ERROR_INTERNAL));
			}

			// Parcourt les profils de vue en YUV 4:2:0 ; `f` rend vrai pour s'arrêter.
			template <typename F> void Profils(const Camera_Device &camera, F f) {
				Camera_OutputCapability *c = nullptr;
				const Camera_ErrorCode e =
					OH_CameraManager_GetSupportedCameraOutputCapabilityWithSceneMode
						? OH_CameraManager_GetSupportedCameraOutputCapabilityWithSceneMode(mGestion, &camera, NORMAL_PHOTO, &c)
						: OH_CameraManager_GetSupportedCameraOutputCapability(mGestion, &camera, &c);
				if (e != CAMERA_OK || !c)
					return;
				for (uint32_t i = 0; i < c->previewProfilesSize; ++i) {
					const Camera_Profile *p = c->previewProfiles ? c->previewProfiles[i] : nullptr;
					if (p && p->format == CAMERA_FORMAT_YUV_420_SP && p->size.width > 0 && p->size.height > 0 && f(*p))
						break;
				}
				OH_CameraManager_DeleteSupportedCameraOutputCapability(mGestion, c);
			}

			bool Verifier(const char *quoi, Camera_ErrorCode e, const void *objet) {
				if (e == CAMERA_OK && objet)
					return true;
				Echec(quoi, e);
				return false;
			}

			bool Ouvrir(const Camera_Device &camera, const NkCameraConfig &config) {
				NkVector<NkCameraDevice::Mode> modes;
				NkVector<Camera_Profile> profils;
				Profils(camera, [&](const Camera_Profile &p) {
					NkCameraDevice::Mode m;
					m.width = p.size.width;
					m.height = p.size.height;
					modes.PushBack(m);
					profils.PushBack(p);
					return false;
				});
				const int32 choix = NkCameraChooseMode(modes, config.width, config.height);
				if (choix < 0) {
					mLastError = "aucun profil de vue YUV 4:2:0";
					return false;
				}
				const Camera_Profile profil = profils[usize(choix)];
				mWidth = profil.size.width;
				mHeight = profil.size.height;

				// Le récepteur : quatre tampons, la vue ne s'arrête pas pendant qu'on en lit un.
				OH_ImageReceiverOptions *options = nullptr;
				if (OH_ImageReceiverOptions_Create(&options) != IMAGE_SUCCESS || !options) {
					mLastError = "OH_ImageReceiverOptions_Create";
					return false;
				}
				Image_Size taille{mWidth, mHeight};
				OH_ImageReceiverOptions_SetSize(options, taille);
				OH_ImageReceiverOptions_SetCapacity(options, 4);
				const Image_ErrorCode ie = OH_ImageReceiverNative_Create(options, &mRecepteur);
				OH_ImageReceiverOptions_Release(options);
				uint64_t surface = 0;
				if (ie != IMAGE_SUCCESS || !mRecepteur ||
					OH_ImageReceiverNative_GetReceivingSurfaceId(mRecepteur, &surface) != IMAGE_SUCCESS) {
					mLastError = NkFormat("recepteur d'images : {0}", int32(ie));
					return false;
				}
				{
					threading::NkScopedLock<threading::NkMutex> lk(sVerrou);
					sActif = this;
				}
				OH_ImageReceiverNative_On(mRecepteur, SurImage);

				const NkString identifiant = NkFormat("{0}", surface);
				Camera_ErrorCode e = OH_CameraManager_CreatePreviewOutput(mGestion, &profil, identifiant.CStr(), &mSortie);
				if (!Verifier("CreatePreviewOutput", e, mSortie))
					return false;
				e = OH_CameraManager_CreateCameraInput(mGestion, &camera, &mEntree);
				if (!Verifier("CreateCameraInput", e, mEntree))
					return false;
				CameraInput_Callbacks rappels{};
				rappels.onError = SurErreurEntree;
				OH_CameraInput_RegisterCallback(mEntree, &rappels);
				e = OH_CameraInput_Open(mEntree);
				if (!Verifier("CameraInput_Open", e, mEntree))
					return false;
				e = OH_CameraManager_CreateCaptureSession(mGestion, &mSession);
				if (!Verifier("CreateCaptureSession", e, mSession))
					return false;
				OH_CaptureSession_SetSessionMode(mSession, NORMAL_PHOTO);
				if (!Verifier("BeginConfig", OH_CaptureSession_BeginConfig(mSession), mSession) ||
					!Verifier("AddInput", OH_CaptureSession_AddInput(mSession, mEntree), mSession) ||
					!Verifier("AddPreviewOutput", OH_CaptureSession_AddPreviewOutput(mSession, mSortie), mSession) ||
					!Verifier("CommitConfig", OH_CaptureSession_CommitConfig(mSession), mSession))
					return false;
				return Verifier("Start", OH_CaptureSession_Start(mSession), mSession);
			}

			static void SurErreurEntree(const Camera_Input *, Camera_ErrorCode e) {
				threading::NkScopedLock<threading::NkMutex> lk(sVerrou);
				if (!sActif || e == CAMERA_OK)
					return;
				sActif->PoserErreur(e);
				sActif->mState.Store(nk_int32(NkCameraState::NK_CAM_STATE_ERROR));
				logger.Errorf("[NkHarmonyCamera] erreur de la camera %d", int(e));
			}

			static void SurImage(OH_ImageReceiverNative *recepteur) {
				NkCameraFrame image;
				NkFrameCallback *cb = nullptr;
				{
					threading::NkScopedLock<threading::NkMutex> lk(sVerrou);
					if (!sActif || sActif->mRecepteur != recepteur || !sActif->Lire(recepteur, image))
						return;
					cb = sActif->mFrameCb ? &sActif->mFrameCb : nullptr;
				}
				if (cb)
					(*cb)(image);
			}

			// Copie l'image la plus récente en NV12 serré.
			bool Lire(OH_ImageReceiverNative *recepteur, NkCameraFrame &image) {
				OH_ImageNative *source = nullptr;
				if (OH_ImageReceiverNative_ReadLatestImage(recepteur, &source) != IMAGE_SUCCESS || !source)
					return false;
				const bool lue = Copier(source, image);
				OH_ImageNative_Release(source);
				if (!lue)
					return false;
				image.frameIndex = mRang++;
				threading::NkScopedLock<threading::NkMutex> lk(mMutex);
				mLastFrame = image;
				mHasFrame = true;
				return true;
			}

			bool Copier(OH_ImageNative *source, NkCameraFrame &image) {
				size_t combien = 0;
				if (OH_ImageNative_GetComponentTypes(source, nullptr, &combien) != IMAGE_SUCCESS || combien == 0 || combien > 8)
					return false;
				uint32_t valeurs[8] = {};
				uint32_t *types = valeurs;
				if (OH_ImageNative_GetComponentTypes(source, &types, &combien) != IMAGE_SUCCESS)
					return false;
				OH_NativeBuffer *tampon = nullptr;
				size_t octets = 0;
				if (OH_ImageNative_GetByteBuffer(source, types[0], &tampon) != IMAGE_SUCCESS || !tampon ||
					OH_ImageNative_GetBufferSize(source, types[0], &octets) != IMAGE_SUCCESS)
					return false;
				OH_NativeBuffer_Config c{};
				OH_NativeBuffer_GetConfig(tampon, &c);
				const bool nv12 = c.format == NATIVEBUFFER_PIXEL_FMT_YCBCR_420_SP;
				const bool nv21 = c.format == NATIVEBUFFER_PIXEL_FMT_YCRCB_420_SP;
				const usize w = mWidth;
				const usize h = mHeight;
				const usize pas = c.stride > 0 && usize(c.stride) >= w ? usize(c.stride) : w;
				// La couleur commence après les lignes de lumière du TAMPON, parfois plus nombreuses que celles de l'image.
				const usize lignes = c.height > 0 && usize(c.height) >= h ? usize(c.height) : h;
				if ((!nv12 && !nv21) || octets < pas * lignes + pas * (h / 2 - 1) + w) {
					if (mRang == 0)
						logger.Errorf("[NkHarmonyCamera] tampon non gere : format %d, pas %d, %u octets", int(c.format), int(c.stride),
									  unsigned(octets));
					return false;
				}
				void *adresse = nullptr;
				if (OH_NativeBuffer_Map(tampon, &adresse) != 0 || !adresse)
					return false;
				const uint8 *lumiere = static_cast<const uint8 *>(adresse);
				const uint8 *couleur = lumiere + pas * lignes;
				image.width = mWidth;
				image.height = mHeight;
				image.stride = mWidth;
				image.format = NkPixelFormat::NK_PIXEL_NV12;
				image.data.Resize(w * h + w * (h / 2));
				uint8 *d = image.data.Data();
				for (usize y = 0; y < h; ++y)
					memory::NkCopy(d + y * w, lumiere + y * pas, w);
				for (usize y = 0; y < h / 2; ++y) {
					uint8 *l = d + w * h + y * w;
					const uint8 *s = couleur + y * pas;
					for (usize x = 0; x + 1 < w; x += 2) {
						l[x] = s[nv12 ? x : x + 1];
						l[x + 1] = s[nv12 ? x + 1 : x];
					}
				}
				OH_NativeBuffer_Unmap(tampon);
				int64_t ns = 0;
				if (OH_ImageNative_GetTimestamp && OH_ImageNative_GetTimestamp(source, &ns) == IMAGE_SUCCESS)
					image.timestampUs = uint64(ns / 1000);
				return true;
			}

			Camera_Manager *mGestion = nullptr;
			Camera_Input *mEntree = nullptr;
			Camera_PreviewOutput *mSortie = nullptr;
			Camera_CaptureSession *mSession = nullptr;
			OH_ImageReceiverNative *mRecepteur = nullptr;

			NkAtomicInt32 mState{nk_int32(NkCameraState::NK_CAM_STATE_CLOSED)};
			NkAtomicInt32 mErreur{0};
			uint32 mWidth = 0;
			uint32 mHeight = 0;
			uint32 mRang = 0;
			NkString mLastError;
			NkFrameCallback mFrameCb;

			threading::NkMutex mMutex;
			NkCameraFrame mLastFrame;
			bool mHasFrame = false;

			static inline threading::NkMutex sVerrou; // toujours pris AVANT mMutex
			static inline NkHarmonyCameraBackend *sActif = nullptr;
	};

} // namespace nkentseu
