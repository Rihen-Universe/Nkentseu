/**
 * @file NkHarmonyCameraBackend.h
 * @brief NkHarmonyCameraBackend : la caméra de HarmonyOS par ohcamera, les images par le récepteur natif, copiées en
 *        NV12 serré.
 * @ingroup CameraBackends
 *
 *          Chaîne : OH_CameraManager -> entrée (la caméra) + sortie de vue (la surface du récepteur OH_ImageReceiverNative) dans
 *          une OH_CaptureSession. Chaque image arrive sur un thread du système ; elle est copiée en NV12 serré et rendue
 *          aussitôt.
 *
 *          Rien n'est deviné :
 *            - l'ordre des couleurs (NV12 ou NV21) et le pas des lignes se lisent sur le tampon (OH_NativeBuffer_GetConfig) ;
 *            - l'inclinaison du capteur vient de OH_CameraDevice_GetCameraOrientation.
 *          Version 12 de l'API seulement : le rappel « avec donnée » du récepteur (OnImageArrive) est plus récent, et un symbole
 *          absent empêcherait TOUTE l'application de se charger. Le rappel d'origine ne dit pas à qui il parle : l'instance
 *          ouverte est donc gardée dans mActive (une seule caméra ouverte à la fois, comme sur tout téléphone).
 *
 *          Bibliothèques : ohcamera, ohimage, image_receiver, native_buffer, ace_napi.z.
 *          Permission (ohos.permission.CAMERA) et rotation de l'écran : par ArkTS (NkHarmonyPhotoBridge). Pas de vidéo.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKHARMONYCAMERABACKEND_H__
#define __NKENTSEU_NKCAMERA_NKHARMONYCAMERABACKEND_H__

#include "NKCamera/NkICameraBackend.h"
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
	 * @class NkHarmonyCameraBackend
	 * @brief Le dorsal HarmonyOS : ohcamera pour la session, le récepteur d'images natif pour les images, une seule
	 * caméra ouverte à la fois.
	 * @ingroup CameraBackends
	 */
	class NkHarmonyCameraBackend : public NkICameraBackend {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkHarmonyCameraBackend() = default;

			/// @brief Ferme la caméra et libère le dorsal (appelle Shutdown).
			~NkHarmonyCameraBackend() override {
				Shutdown();
			}

			/// @brief Prépare le dorsal (bibliothèques et services de la plateforme) (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::Init
			bool Init() override {
				if (mManager)
					return true;
				const Camera_ErrorCode e = OH_Camera_GetCameraManager(&mManager);
				if (e != CAMERA_OK || !mManager) {
					Fail("OH_Camera_GetCameraManager", e);
					mManager = nullptr;
					return false;
				}
				return true;
			}

			/// @brief Libère tout ce que le dorsal a pris ; la caméra est fermée (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::Shutdown
			void Shutdown() override {
				StopStreaming();
				if (mManager) {
					OH_Camera_DeleteCameraManager(mManager);
					mManager = nullptr;
				}
			}

			/// @brief Liste toutes les caméras disponibles (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::EnumerateDevices
			NkVector<NkCameraDevice> EnumerateDevices() override {
				NkVector<NkCameraDevice> list;
				Camera_Device *cameras = nullptr;
				uint32_t n = 0;
				if (!mManager || OH_CameraManager_GetSupportedCameras(mManager, &cameras, &n) != CAMERA_OK || !cameras)
					return list;
				for (uint32_t i = 0; i < n; ++i) {
					NkCameraDevice d;
					d.index = i;
					d.id = cameras[i].cameraId ? cameras[i].cameraId : "";
					d.name = NkString("Camera ") + d.id;
					d.facing =
						cameras[i].cameraPosition == CAMERA_POSITION_FRONT	? NkCameraFacing::NK_CameraFacing_Front
						: cameras[i].cameraPosition == CAMERA_POSITION_BACK ? NkCameraFacing::NK_CameraFacing_Back
																			: NkCameraFacing::NK_CameraFacing_External;
					uint32_t angle = 0;
					if (OH_CameraDevice_GetCameraOrientation(&cameras[i], &angle) == CAMERA_OK)
						d.sensorOrientation = int32(angle);
					Profiles(cameras[i], [&d](const Camera_Profile &p) {
						NkCameraDevice::Mode m;
						m.width = p.size.width;
						m.height = p.size.height;
						m.fps = 30;
						m.format = NkPixelFormat::NK_PixelFormat_NV12;
						d.modes.PushBack(m);
						return false;
					});
					list.PushBack(traits::NkMove(d));
				}
				OH_CameraManager_DeleteSupportedCameras(mManager, cameras, n);
				return list;
			}

			/// @brief Callback hot-plug (brancher/débrancher une webcam USB) (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::SetHotPlugCallback
			void SetHotPlugCallback(NkCameraHotPlugCallback) override {
				// Un téléphone ne branche pas de caméra : EnumerateDevices est relu à chaque ouverture.
			}

			/// @brief Ouvre la caméra choisie par `config.deviceIndex` et démarre le flux d'images (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::StartStreaming
			bool StartStreaming(const NkCameraConfig &config) override {
				StopStreaming();
				mError.Store(nk_int32(NkCameraErrorCode::NK_CameraErrorCode_Internal));
				if (!mManager) {
					mLastError = "gestionnaire de cameras absent";
					return false;
				}
				if (GetPermission() != NkCameraPermission::NK_CameraPermission_Granted) {
					mError.Store(nk_int32(NkCameraErrorCode::NK_CameraErrorCode_Permission));
					mLastError = "ohos.permission.CAMERA non accordee";
					return false;
				}
				Camera_Device *cameras = nullptr;
				uint32_t n = 0;
				const Camera_ErrorCode e = OH_CameraManager_GetSupportedCameras(mManager, &cameras, &n);
				bool done = false;
				if (e != CAMERA_OK || !cameras || config.deviceIndex >= n) {
					mError.Store(nk_int32(NkCameraErrorCode::NK_CameraErrorCode_No_Device));
					mLastError = "aucune camera a ce rang";
				} else
					done = OpenCamera(cameras[config.deviceIndex], config);
				if (cameras)
					OH_CameraManager_DeleteSupportedCameras(mManager, cameras, n);
				if (!done) {
					const nk_int32 reason = mError.Load();
					StopStreaming();
					mError.Store(reason);
					logger.Errorf("[NkHarmonyCamera] %s", mLastError.CStr());
					return false;
				}
				mError.Store(nk_int32(NkCameraErrorCode::NK_CameraErrorCode_None));
				mState.Store(nk_int32(NkCameraState::NK_CameraState_Streaming));
				logger.Infof("[NkHarmonyCamera] flux %ux%u", mWidth, mHeight);
				return true;
			}

			/// @brief Arrête le flux et ferme la caméra (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::StopStreaming
			void StopStreaming() override {
				{
					// Plus aucun rappel ne nous trouve, et celui qui lit une image a fini : ensuite seulement on
					// détruit.
					threading::NkScopedLock<threading::NkMutex> lk(mLock);
					if (mActive == this)
						mActive = nullptr;
				}
				if (mSession) {
					OH_CaptureSession_Stop(mSession);
					OH_CaptureSession_Release(mSession);
					mSession = nullptr;
				}
				if (mInput) {
					OH_CameraInput_Close(mInput);
					OH_CameraInput_Release(mInput);
					mInput = nullptr;
				}
				if (mOutput) {
					OH_PreviewOutput_Release(mOutput);
					mOutput = nullptr;
				}
				if (mReceiver) {
					OH_ImageReceiverNative_Off(mReceiver);
					OH_ImageReceiverNative_Release(mReceiver);
					mReceiver = nullptr;
				}
				{
					threading::NkScopedLock<threading::NkMutex> lk(mMutex);
					mHasFrame = false;
				}
				mState.Store(nk_int32(NkCameraState::NK_CameraState_Closed));
			}

			/// @brief L'état courant de la caméra (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetState
			NkCameraState GetState() const override {
				return NkCameraState(uint32(mState.Load()));
			}

			/// @brief Pose la fonction appelée pour chaque image livrée (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::SetFrameCallback
			void SetFrameCallback(NkFrameCallback cb) override {
				mFrameCb = traits::NkMove(cb);
			}

			/// @brief Copie la dernière image reçue (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetLastFrame
			bool GetLastFrame(NkCameraFrame &out) override {
				threading::NkScopedLock<threading::NkMutex> lk(mMutex);
				if (!mHasFrame)
					return false;
				out = mLastFrame;
				return true;
			}

			/// @brief Prend une photo (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::CapturePhoto
			bool CapturePhoto(NkPhotoCaptureResult &r) override {
				r.success = GetLastFrame(r.frame);
				if (!r.success)
					r.errorMsg = "aucune image";
				return r.success;
			}

			/// @brief Prend une photo et l'écrit dans un fichier (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::CapturePhotoToFile
			bool CapturePhotoToFile(const NkString &) override {
				mLastError = "passer par NkPhotoCamera::TakePhoto puis NkPhotoSave";
				return false;
			}

			/// @brief Démarre l'enregistrement d'une vidéo (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::StartVideoRecord
			bool StartVideoRecord(const NkVideoRecordConfig &) override {
				mLastError = "enregistrement video absent du dorsal HarmonyOS";
				return false;
			}

			/// @brief Arrête l'enregistrement et termine le fichier (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::StopVideoRecord
			void StopVideoRecord() override {
			}

			/// @brief Dit si un enregistrement est en cours (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::IsRecording
			bool IsRecording() const override {
				return false;
			}

			/// @brief La durée de l'enregistrement en cours (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetRecordingDurationSeconds
			float GetRecordingDurationSeconds() const override {
				return 0.f;
			}

			/// @brief La largeur des images du flux ouvert (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetWidth
			uint32 GetWidth() const override {
				return mWidth;
			}

			/// @brief La hauteur des images du flux ouvert (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetHeight
			uint32 GetHeight() const override {
				return mHeight;
			}

			/// @brief La cadence du flux ouvert (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetFPS
			uint32 GetFPS() const override {
				return 30;
			}

			/// @brief Le format des pixels livrés par le flux ouvert (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetFormat
			NkPixelFormat GetFormat() const override {
				return NkPixelFormat::NK_PixelFormat_NV12;
			}

			/// @brief La cause du dernier échec, en clair (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetLastError
			NkString GetLastError() const override {
				return mLastError;
			}

			/// @brief L'état de la permission d'utiliser la caméra (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetPermission
			NkCameraPermission GetPermission() override {
				return NkHarmonyCameraPermission();
			}

			/// @brief Pose la question au joueur, AU MOMENT de s'en servir. Rend tout de suite : la réponse se lit
			///        ensuite par GetPermission() (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::RequestPermission
			bool RequestPermission() override {
				return NkHarmonyAskCamera();
			}

			/// @brief La cause du dernier échec, en code (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetErrorCode
			NkCameraErrorCode GetErrorCode() const override {
				return NkCameraErrorCode(uint32(mError.Load()));
			}

			/// @brief Rotation du DESSIN à l'écran par rapport à la position naturelle de l'appareil (0, 90, 180, 270),
			///        au sens de Display.getRotation d'Android : l'opposé de la rotation physique (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::GetDisplayRotation
			int32 GetDisplayRotation() override {
				return NkHarmonyDisplayRotation();
			}

			/// @brief Vrai quand le système a mis l'application derrière une autre. NkPhotoCamera ferme alors la caméra
			///        d'elle-même, même si le jeu oublie OnPause() (dorsal HarmonyOS).
			/// @copydetails NkICameraBackend::IsAppInBackground
			bool IsAppInBackground() override {
				return NkHarmonyInBackground();
			}

		private:
			void Fail(const char *what, Camera_ErrorCode e) {
				SetError(e);
				mLastError = NkFormat("{0} : {1}", what, int32(e));
			}

			void SetError(Camera_ErrorCode e) {
				mError.Store(nk_int32(e == CAMERA_CONFLICT_CAMERA	 ? NkCameraErrorCode::NK_CameraErrorCode_Busy
									  : e == CAMERA_DEVICE_DISABLED	 ? NkCameraErrorCode::NK_CameraErrorCode_Disabled
									  : e == CAMERA_DEVICE_PREEMPTED ? NkCameraErrorCode::NK_CameraErrorCode_Interrupted
																	 : NkCameraErrorCode::NK_CameraErrorCode_Internal));
			}

			// Parcourt les profils de vue en YUV 4:2:0 ; `f` rend vrai pour s'arrêter.
			template <typename F> void Profiles(const Camera_Device &camera, F f) {
				Camera_OutputCapability *c = nullptr;
				const Camera_ErrorCode e =
					OH_CameraManager_GetSupportedCameraOutputCapabilityWithSceneMode
						? OH_CameraManager_GetSupportedCameraOutputCapabilityWithSceneMode(mManager, &camera,
																						   NORMAL_PHOTO, &c)
						: OH_CameraManager_GetSupportedCameraOutputCapability(mManager, &camera, &c);
				if (e != CAMERA_OK || !c)
					return;
				for (uint32_t i = 0; i < c->previewProfilesSize; ++i) {
					const Camera_Profile *p = c->previewProfiles ? c->previewProfiles[i] : nullptr;
					if (p && p->format == CAMERA_FORMAT_YUV_420_SP && p->size.width > 0 && p->size.height > 0 && f(*p))
						break;
				}
				OH_CameraManager_DeleteSupportedCameraOutputCapability(mManager, c);
			}

			bool Check(const char *what, Camera_ErrorCode e, const void *object) {
				if (e == CAMERA_OK && object)
					return true;
				Fail(what, e);
				return false;
			}

			bool OpenCamera(const Camera_Device &camera, const NkCameraConfig &config) {
				NkVector<NkCameraDevice::Mode> modes;
				NkVector<Camera_Profile> profiles;
				Profiles(camera, [&](const Camera_Profile &p) {
					NkCameraDevice::Mode m;
					m.width = p.size.width;
					m.height = p.size.height;
					modes.PushBack(m);
					profiles.PushBack(p);
					return false;
				});
				const int32 choice = NkCameraChooseMode(modes, config.width, config.height);
				if (choice < 0) {
					mLastError = "aucun profil de vue YUV 4:2:0";
					return false;
				}
				const Camera_Profile profile = profiles[usize(choice)];
				mWidth = profile.size.width;
				mHeight = profile.size.height;

				// Le récepteur : quatre tampons, la vue ne s'arrête pas pendant qu'on en lit un.
				OH_ImageReceiverOptions *options = nullptr;
				if (OH_ImageReceiverOptions_Create(&options) != IMAGE_SUCCESS || !options) {
					mLastError = "OH_ImageReceiverOptions_Create";
					return false;
				}
				Image_Size size{mWidth, mHeight};
				OH_ImageReceiverOptions_SetSize(options, size);
				OH_ImageReceiverOptions_SetCapacity(options, 4);
				const Image_ErrorCode ie = OH_ImageReceiverNative_Create(options, &mReceiver);
				OH_ImageReceiverOptions_Release(options);
				uint64_t surface = 0;
				if (ie != IMAGE_SUCCESS || !mReceiver ||
					OH_ImageReceiverNative_GetReceivingSurfaceId(mReceiver, &surface) != IMAGE_SUCCESS) {
					mLastError = NkFormat("recepteur d'images : {0}", int32(ie));
					return false;
				}
				{
					threading::NkScopedLock<threading::NkMutex> lk(mLock);
					mActive = this;
				}
				OH_ImageReceiverNative_On(mReceiver, OnImage);

				const NkString identifier = NkFormat("{0}", surface);
				Camera_ErrorCode e =
					OH_CameraManager_CreatePreviewOutput(mManager, &profile, identifier.CStr(), &mOutput);
				if (!Check("CreatePreviewOutput", e, mOutput))
					return false;
				e = OH_CameraManager_CreateCameraInput(mManager, &camera, &mInput);
				if (!Check("CreateCameraInput", e, mInput))
					return false;
				CameraInput_Callbacks callbacks{};
				callbacks.onError = OnInputError;
				OH_CameraInput_RegisterCallback(mInput, &callbacks);
				e = OH_CameraInput_Open(mInput);
				if (!Check("CameraInput_Open", e, mInput))
					return false;
				e = OH_CameraManager_CreateCaptureSession(mManager, &mSession);
				if (!Check("CreateCaptureSession", e, mSession))
					return false;
				OH_CaptureSession_SetSessionMode(mSession, NORMAL_PHOTO);
				if (!Check("BeginConfig", OH_CaptureSession_BeginConfig(mSession), mSession) ||
					!Check("AddInput", OH_CaptureSession_AddInput(mSession, mInput), mSession) ||
					!Check("AddPreviewOutput", OH_CaptureSession_AddPreviewOutput(mSession, mOutput), mSession) ||
					!Check("CommitConfig", OH_CaptureSession_CommitConfig(mSession), mSession))
					return false;
				return Check("Start", OH_CaptureSession_Start(mSession), mSession);
			}

			static void OnInputError(const Camera_Input *, Camera_ErrorCode e) {
				threading::NkScopedLock<threading::NkMutex> lk(mLock);
				if (!mActive || e == CAMERA_OK)
					return;
				mActive->SetError(e);
				mActive->mState.Store(nk_int32(NkCameraState::NK_CameraState_Error));
				logger.Errorf("[NkHarmonyCamera] erreur de la camera %d", int(e));
			}

			static void OnImage(OH_ImageReceiverNative *receiver) {
				NkCameraFrame image;
				NkFrameCallback *cb = nullptr;
				{
					threading::NkScopedLock<threading::NkMutex> lk(mLock);
					if (!mActive || mActive->mReceiver != receiver || !mActive->Read(receiver, image))
						return;
					cb = mActive->mFrameCb ? &mActive->mFrameCb : nullptr;
				}
				if (cb)
					(*cb)(image);
			}

			// Copie l'image la plus récente en NV12 serré.
			bool Read(OH_ImageReceiverNative *receiver, NkCameraFrame &image) {
				OH_ImageNative *source = nullptr;
				if (OH_ImageReceiverNative_ReadLatestImage(receiver, &source) != IMAGE_SUCCESS || !source)
					return false;
				const bool copied = CopyImage(source, image);
				OH_ImageNative_Release(source);
				if (!copied)
					return false;
				image.frameIndex = mIndex++;
				threading::NkScopedLock<threading::NkMutex> lk(mMutex);
				mLastFrame = image;
				mHasFrame = true;
				return true;
			}

			bool CopyImage(OH_ImageNative *source, NkCameraFrame &image) {
				size_t count = 0;
				if (OH_ImageNative_GetComponentTypes(source, nullptr, &count) != IMAGE_SUCCESS || count == 0 ||
					count > 8)
					return false;
				uint32_t values[8] = {};
				uint32_t *types = values;
				if (OH_ImageNative_GetComponentTypes(source, &types, &count) != IMAGE_SUCCESS)
					return false;
				OH_NativeBuffer *buffer = nullptr;
				size_t bytes = 0;
				if (OH_ImageNative_GetByteBuffer(source, types[0], &buffer) != IMAGE_SUCCESS || !buffer ||
					OH_ImageNative_GetBufferSize(source, types[0], &bytes) != IMAGE_SUCCESS)
					return false;
				OH_NativeBuffer_Config c{};
				OH_NativeBuffer_GetConfig(buffer, &c);
				const bool nv12 = c.format == NATIVEBUFFER_PIXEL_FMT_YCBCR_420_SP;
				const bool nv21 = c.format == NATIVEBUFFER_PIXEL_FMT_YCRCB_420_SP;
				const usize w = mWidth;
				const usize h = mHeight;
				const usize stride = c.stride > 0 && usize(c.stride) >= w ? usize(c.stride) : w;
				// La couleur commence après les lignes de lumière du TAMPON, parfois plus nombreuses que celles de
				// l'image.
				const usize rows = c.height > 0 && usize(c.height) >= h ? usize(c.height) : h;
				if ((!nv12 && !nv21) || bytes < stride * rows + stride * (h / 2 - 1) + w) {
					if (mIndex == 0)
						logger.Errorf("[NkHarmonyCamera] tampon non gere : format %d, pas %d, %u octets", int(c.format),
									  int(c.stride), unsigned(bytes));
					return false;
				}
				void *address = nullptr;
				if (OH_NativeBuffer_Map(buffer, &address) != 0 || !address)
					return false;
				const uint8 *luma = static_cast<const uint8 *>(address);
				const uint8 *color = luma + stride * rows;
				image.width = mWidth;
				image.height = mHeight;
				image.stride = mWidth;
				image.format = NkPixelFormat::NK_PixelFormat_NV12;
				image.data.Resize(w * h + w * (h / 2));
				uint8 *d = image.data.Data();
				for (usize y = 0; y < h; ++y)
					memory::NkCopy(d + y * w, luma + y * stride, w);
				for (usize y = 0; y < h / 2; ++y) {
					uint8 *l = d + w * h + y * w;
					const uint8 *s = color + y * stride;
					for (usize x = 0; x + 1 < w; x += 2) {
						l[x] = s[nv12 ? x : x + 1];
						l[x + 1] = s[nv12 ? x + 1 : x];
					}
				}
				OH_NativeBuffer_Unmap(buffer);
				int64_t ns = 0;
				if (OH_ImageNative_GetTimestamp && OH_ImageNative_GetTimestamp(source, &ns) == IMAGE_SUCCESS)
					image.timestampUs = uint64(ns / 1000);
				return true;
			}

			Camera_Manager *mManager = nullptr;
			Camera_Input *mInput = nullptr;
			Camera_PreviewOutput *mOutput = nullptr;
			Camera_CaptureSession *mSession = nullptr;
			OH_ImageReceiverNative *mReceiver = nullptr;

			NkAtomicInt32 mState{nk_int32(NkCameraState::NK_CameraState_Closed)};
			NkAtomicInt32 mError{0};
			uint32 mWidth = 0;
			uint32 mHeight = 0;
			uint32 mIndex = 0;
			NkString mLastError;
			NkFrameCallback mFrameCb;

			threading::NkMutex mMutex;
			NkCameraFrame mLastFrame;
			bool mHasFrame = false;

			static inline threading::NkMutex mLock; // toujours pris AVANT mMutex
			static inline NkHarmonyCameraBackend *mActive = nullptr;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKHARMONYCAMERABACKEND_H__
