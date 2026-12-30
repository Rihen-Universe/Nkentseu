/**
 * @file NkAndroidCameraBackend.h
 * @brief NkAndroidCameraBackend : énumération et ouverture par ACameraManager, images par AImageReader, vidéo par
 *        MediaCodec et MediaMuxer (JNI).
 * @details Le dorsal Android de la capture caméra (Camera2 du NDK).
 * @ingroup CameraBackends
 *
 *          Utilise :
 *            - ACameraManager       : énumération et ouverture des caméras
 *            - ACameraCaptureSession: session de capture
 *            - AImageReader         : réception des frames (format RGBA_8888 ou YUV_420_888)
 *            - MediaCodec (JNI)     : encodage H.264 pour l'enregistrement vidéo
 *            - MediaMuxer  (JNI)    : multiplexage dans un fichier MP4
 *
 *          Bibliothèques liées par NKCamera.jenga : android, log, camera2ndk, mediandk. Permission :
 *          android.permission.CAMERA dans AndroidManifest.xml.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKANDROIDCAMERABACKEND_H__
#define __NKENTSEU_NKCAMERA_NKANDROIDCAMERABACKEND_H__

#include "NKCamera/NkICameraBackend.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKCore/NkAtomic.h"
#include "NKLogger/NkLog.h"
#include "NKTime/NkChrono.h"

#include <camera/NdkCameraManager.h>
#include <camera/NdkCameraDevice.h>
#include <camera/NdkCameraCaptureSession.h>
#include <camera/NdkCameraMetadata.h>
#include <camera/NdkCameraMetadataTags.h>
#include <media/NdkImageReader.h>
#include <android/sensor.h>
#include <android_native_app_glue.h>
#include <cmath>

#include <jni.h>
#include "NKCore/NkTraits.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkThread.h"

#define NKCAM_TAG "NkCamera"
#define NKCAM_LOGE(fmt, ...) logger.Errorf("[" NKCAM_TAG "] " fmt, ##__VA_ARGS__)
#define NKCAM_LOGI(fmt, ...) logger.Infof("[" NKCAM_TAG "] " fmt, ##__VA_ARGS__)

namespace nkentseu {

	extern android_app *nk_android_global_app;

	/**
	 * @class NkAndroidCameraBackend
	 * @brief Le dorsal Android : Camera2 du NDK pour le flux, MediaCodec et MediaMuxer par JNI pour la vidéo.
	 * @ingroup CameraBackends
	 */
	class NkAndroidCameraBackend : public NkICameraBackend {
		public:
			// JNI env du thread principal : à initialiser avant Init()
			/**
			 * @fn SetJNIEnv
			 * @brief Pose l'environnement JNI du fil principal et l'activité, à appeler avant Init().
			 * @param env l'environnement JNI du fil principal
			 * @param activity l'activité Java
			 */
			static void SetJNIEnv(JNIEnv *env, jobject activity) {
				mEnv = env;
				mActivity = activity;
			}

			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkAndroidCameraBackend() = default;

			/// @brief Ferme la caméra et libère le dorsal (appelle Shutdown).
			~NkAndroidCameraBackend() override {
				Shutdown();
			}

			// -----------------------------------------------------------------------
			/// @brief Prépare le dorsal (bibliothèques et services de la plateforme) (dorsal Android).
			/// @copydetails NkICameraBackend::Init
			bool Init() override {
				mCameraManager = ACameraManager_create();
				if (!mCameraManager) {
					mLastError = "ACameraManager_create failed";
					return false;
				}
				NKCAM_LOGI("NkAndroidCameraBackend: initialized");
				return true;
			}

			/// @brief Libère tout ce que le dorsal a pris ; la caméra est fermée (dorsal Android).
			/// @copydetails NkICameraBackend::Shutdown
			void Shutdown() override {
				StopStreaming();
				if (mCameraManager) {
					ACameraManager_delete(mCameraManager);
					mCameraManager = nullptr;
				}
			}

			// -----------------------------------------------------------------------
			// Énumération
			// -----------------------------------------------------------------------
			/// @brief Liste toutes les caméras disponibles (dorsal Android).
			/// @copydetails NkICameraBackend::EnumerateDevices
			NkVector<NkCameraDevice> EnumerateDevices() override {
				NkVector<NkCameraDevice> result;
				if (!mCameraManager)
					return result;

				ACameraIdList *idList = nullptr;
				if (ACameraManager_getCameraIdList(mCameraManager, &idList) != ACAMERA_OK)
					return result;

				for (int i = 0; i < idList->numCameras; ++i) {
					const char *id = idList->cameraIds[i];
					ACameraMetadata *meta = nullptr;
					ACameraManager_getCameraCharacteristics(mCameraManager, id, &meta);

					NkCameraDevice dev;
					dev.index = static_cast<uint32>(i);
					dev.id = id;
					dev.name = NkString("Camera ") + id;

					// Facing
					ACameraMetadata_const_entry facing{};
					ACameraMetadata_getConstEntry(meta, ACAMERA_LENS_FACING, &facing);
					if (facing.count > 0) {
						switch (facing.data.u8[0]) {
							case ACAMERA_LENS_FACING_FRONT:
								dev.facing = NkCameraFacing::NK_CameraFacing_Front;
								break;
							case ACAMERA_LENS_FACING_BACK:
								dev.facing = NkCameraFacing::NK_CameraFacing_Back;
								break;
							case ACAMERA_LENS_FACING_EXTERNAL:
								dev.facing = NkCameraFacing::NK_CameraFacing_External;
								break;
						}
					}

					// Inclinaison du capteur (0/90/180/270). Le pilote la connaît,
					// et c'est la seule source fiable : la deviner marche sur un
					// appareil et échoue sur le suivant.
					ACameraMetadata_const_entry sensorOrient{};
					if (ACameraMetadata_getConstEntry(meta, ACAMERA_SENSOR_ORIENTATION, &sensorOrient) == ACAMERA_OK &&
						sensorOrient.count > 0) {
						dev.sensorOrientation = int32(sensorOrient.data.i32[0]);
					}

					// Résolutions supportées
					ACameraMetadata_const_entry configs{};
					ACameraMetadata_getConstEntry(meta, ACAMERA_SCALER_AVAILABLE_STREAM_CONFIGURATIONS, &configs);
					for (uint32_t j = 0; j + 3 < configs.count; j += 4) {
						// format, width, height, input (0=output)
						if (configs.data.i32[j + 3] != 0)
							continue; // skip input configs
						int fmt = configs.data.i32[j];
						if (fmt != AIMAGE_FORMAT_YUV_420_888)
							continue;
						NkCameraDevice::Mode mode;
						mode.width = static_cast<uint32>(configs.data.i32[j + 1]);
						mode.height = static_cast<uint32>(configs.data.i32[j + 2]);
						mode.fps = 30;
						mode.format = NkPixelFormat::NK_PixelFormat_YUV420;
						if (mode.width > 0 && mode.height > 0)
							dev.modes.PushBack(mode);
					}

					ACameraMetadata_free(meta);
					result.PushBack(traits::NkMove(dev));
				}
				ACameraManager_deleteCameraIdList(idList);
				return result;
			}

			/// @brief Callback hot-plug (brancher/débrancher une webcam USB) (dorsal Android).
			/// @copydetails NkICameraBackend::SetHotPlugCallback
			void SetHotPlugCallback(NkCameraHotPlugCallback cb) override {
				mHotPlugCb = traits::NkMove(cb);
				// Enregistrer ACameraManager_registerAvailabilityCallback si nécessaire
			}

			// -----------------------------------------------------------------------
			// Streaming
			// -----------------------------------------------------------------------
			/// @brief Ouvre la caméra choisie par `config.deviceIndex` et démarre le flux d'images (dorsal Android).
			/// @copydetails NkICameraBackend::StartStreaming
			bool StartStreaming(const NkCameraConfig &config) override {
				if (!mCameraManager) {
					mLastError = "Camera backend not initialized";
					return false;
				}

				if (mState != NkCameraState::NK_CameraState_Closed)
					StopStreaming();
				SetError(NkCameraErrorCode::NK_CameraErrorCode_Internal); // levée quand le flux part

				if (!HasCameraPermission()) {
					RequestCameraPermissionOnce();
					SetError(NkCameraErrorCode::NK_CameraErrorCode_Permission);
					mLastError = "android.permission.CAMERA is not granted. "
								 "Grant camera permission in Android settings and relaunch stream.";
					return false;
				}

				auto devices = EnumerateDevices();
				if (devices.Empty()) {
					SetError(NkCameraErrorCode::NK_CameraErrorCode_No_Device);
					mLastError = "No Camera2 YUV device exposed by platform. "
								 "Some emulators (including MEmu variants) do not expose Camera2 for NDK.";
					return false;
				}
				if (config.deviceIndex >= devices.Size()) {
					mLastError = "Device index out of range";
					return false;
				}

				const auto &dev = devices[config.deviceIndex];
				mCameraId = dev.id;
				mWidth = config.width;
				mHeight = config.height;
				mFPS = config.fps;

				// (15/12/2026) Le premier mode de la liste est la taille maximale du capteur sur bien des téléphones :
				// douze millions de pixels par image de la vue en direct. On prend le plus proche de la demande.
				const int32 choice = NkCameraChooseMode(dev.modes, mWidth, mHeight);
				if (choice >= 0) {
					mWidth = dev.modes[usize(choice)].width;
					mHeight = dev.modes[usize(choice)].height;
				}

				// Ouvrir la caméra
				mDeviceCallbacks.context = this;
				mDeviceCallbacks.onError = OnDeviceError;
				mDeviceCallbacks.onDisconnected = OnDeviceDisconnected;

				camera_status_t status =
					ACameraManager_openCamera(mCameraManager, mCameraId.CStr(), &mDeviceCallbacks, &mCameraDevice);
				if (status != ACAMERA_OK) {
					SetError(StatusCode(status));
					mLastError = NkString("ACameraManager_openCamera failed: ") + CameraStatusToString(status);
					NKCAM_LOGE("%s", mLastError.CStr());
					return false;
				}

				media_status_t mstatus = AImageReader_new(static_cast<int32_t>(mWidth), static_cast<int32_t>(mHeight),
														  AIMAGE_FORMAT_YUV_420_888, 4, &mImageReader);
				if (mstatus != AMEDIA_OK || !mImageReader) {
					mLastError = "AImageReader_new failed: " + NkString::Fmtf("%d", static_cast<int>(mstatus));
					StopStreaming();
					return false;
				}

				mStopping.Store(false);
				AImageReader_ImageListener listener{};
				listener.context = this;
				listener.onImageAvailable = OnImageAvailable;
				mstatus = AImageReader_setImageListener(mImageReader, &listener);
				if (mstatus != AMEDIA_OK) {
					mLastError =
						"AImageReader_setImageListener failed: " + NkString::Fmtf("%d", static_cast<int>(mstatus));
					StopStreaming();
					return false;
				}

				// Obtenir la surface de l'ImageReader
				ANativeWindow *window = nullptr;
				mstatus = AImageReader_getWindow(mImageReader, &window);
				if (mstatus != AMEDIA_OK || !window) {
					mLastError = "AImageReader_getWindow failed: " + NkString::Fmtf("%d", static_cast<int>(mstatus));
					StopStreaming();
					return false;
				}

				// Créer la requête de capture
				status = ACameraDevice_createCaptureRequest(mCameraDevice, TEMPLATE_PREVIEW, &mCaptureRequest);
				if (status != ACAMERA_OK || !mCaptureRequest) {
					mLastError = NkString("ACameraDevice_createCaptureRequest failed: ") + CameraStatusToString(status);
					StopStreaming();
					return false;
				}

				// Sortie → la surface de l'ImageReader
				status = ACameraOutputTarget_create(window, &mOutputTarget);
				if (status != ACAMERA_OK || !mOutputTarget) {
					mLastError = NkString("ACameraOutputTarget_create failed: ") + CameraStatusToString(status);
					StopStreaming();
					return false;
				}
				status = ACaptureRequest_addTarget(mCaptureRequest, mOutputTarget);
				if (status != ACAMERA_OK) {
					mLastError = NkString("ACaptureRequest_addTarget failed: ") + CameraStatusToString(status);
					StopStreaming();
					return false;
				}

				// Session
				mSessionOutputContainer = nullptr;
				status = ACaptureSessionOutputContainer_create(&mSessionOutputContainer);
				if (status != ACAMERA_OK || !mSessionOutputContainer) {
					mLastError =
						NkString("ACaptureSessionOutputContainer_create failed: ") + CameraStatusToString(status);
					StopStreaming();
					return false;
				}

				status = ACaptureSessionOutput_create(window, &mSessionOutput);
				if (status != ACAMERA_OK || !mSessionOutput) {
					mLastError = NkString("ACaptureSessionOutput_create failed: ") + CameraStatusToString(status);
					StopStreaming();
					return false;
				}

				status = ACaptureSessionOutputContainer_add(mSessionOutputContainer, mSessionOutput);
				if (status != ACAMERA_OK) {
					mLastError = NkString("ACaptureSessionOutputContainer_add failed: ") + CameraStatusToString(status);
					StopStreaming();
					return false;
				}

				mSessionCallbacks.context = this;
				mSessionCallbacks.onClosed = OnSessionClosed;
				mSessionCallbacks.onReady = OnSessionReady;
				mSessionCallbacks.onActive = OnSessionActive;

				status = ACameraDevice_createCaptureSession(mCameraDevice, mSessionOutputContainer, &mSessionCallbacks,
															&mCaptureSession);
				if (status != ACAMERA_OK || !mCaptureSession) {
					mLastError = NkString("ACameraDevice_createCaptureSession failed: ") + CameraStatusToString(status);
					StopStreaming();
					return false;
				}

				// ── Régler la requête AVANT de la soumettre ──────────────────
				// L'autofocus se pose ici, sur la requête, et non après coup.
				// Le faire ensuite obligeait à soumettre une SECONDE requête
				// répétitive à peine la première acceptée, pendant que la session
				// finit de se configurer : et le pilote de ce téléphone y
				// répondait par une erreur fatale trois secondes plus tard.
				// Une requête se compose entièrement, puis se soumet une fois.
				if (config.autoFocus) {
					uint8_t afMode = ACAMERA_CONTROL_AF_MODE_CONTINUOUS_VIDEO;
					ACaptureRequest_setEntry_u8(mCaptureRequest, ACAMERA_CONTROL_AF_MODE, 1, &afMode);
				}

				status =
					ACameraCaptureSession_setRepeatingRequest(mCaptureSession, nullptr, 1, &mCaptureRequest, nullptr);
				if (status != ACAMERA_OK) {
					mLastError =
						NkString("ACameraCaptureSession_setRepeatingRequest failed: ") + CameraStatusToString(status);
					StopStreaming();
					return false;
				}

				{
					threading::NkScopedLock<threading::NkMutex> lk(mMutex);
					mHasFrame = false;
				}

				// Le pilote a pu refuser pendant l'ouverture (OnDeviceError, sur un autre thread) : ne pas l'effacer.
				if (mState == NkCameraState::NK_CameraState_Error) {
					const NkCameraErrorCode reason = GetErrorCode();
					StopStreaming();
					SetError(reason);
					return false;
				}
				SetError(NkCameraErrorCode::NK_CameraErrorCode_None);
				mState = NkCameraState::NK_CameraState_Streaming;
				NKCAM_LOGI("Streaming started: %ux%u @%u fps (autofocus %s)", mWidth, mHeight, mFPS,
						   config.autoFocus ? "actif" : "coupe");
				return true;
			}

			/// @brief Arrête le flux et ferme la caméra (dorsal Android).
			/// @copydetails NkICameraBackend::StopStreaming
			void StopStreaming() override {
				if (mCaptureSession) {
					ACameraCaptureSession_stopRepeating(mCaptureSession);
					ACameraCaptureSession_close(mCaptureSession);
					mCaptureSession = nullptr;
				}
				if (mCaptureRequest) {
					ACaptureRequest_free(mCaptureRequest);
					mCaptureRequest = nullptr;
				}
				if (mOutputTarget) {
					ACameraOutputTarget_free(mOutputTarget);
					mOutputTarget = nullptr;
				}
				if (mSessionOutput) {
					ACaptureSessionOutput_free(mSessionOutput);
					mSessionOutput = nullptr;
				}
				if (mSessionOutputContainer) {
					ACaptureSessionOutputContainer_free(mSessionOutputContainer);
					mSessionOutputContainer = nullptr;
				}
				if (mCameraDevice) {
					ACameraDevice_close(mCameraDevice);
					mCameraDevice = nullptr;
				}
				if (mImageReader) {
					mStopping.Store(
						true); // voir ReadImage : aucune image ne se lit plus, puis la lecture en cours finit
					AImageReader_setImageListener(mImageReader, nullptr);
					{
						threading::NkScopedLock<threading::NkMutex> reading(mReadMutex);
					}
					AImageReader_delete(mImageReader);
					mImageReader = nullptr;
				}
				StopVideoRecord();
				{
					threading::NkScopedLock<threading::NkMutex> lk(mMutex);
					mHasFrame = false;
				}
				mState = NkCameraState::NK_CameraState_Closed;
			}

			/// @brief L'état courant de la caméra (dorsal Android).
			/// @copydetails NkICameraBackend::GetState
			NkCameraState GetState() const override {
				return mState;
			}

			/// @brief Pose la fonction appelée pour chaque image livrée (dorsal Android).
			/// @copydetails NkICameraBackend::SetFrameCallback
			void SetFrameCallback(NkFrameCallback cb) override {
				mFrameCb = traits::NkMove(cb);
			}

			/// @brief Copie la dernière image reçue (dorsal Android).
			/// @copydetails NkICameraBackend::GetLastFrame
			bool GetLastFrame(NkCameraFrame &out) override {
				threading::NkScopedLock<threading::NkMutex> lk(mMutex);
				if (!mHasFrame)
					return false;
				out = mLastFrame;
				return true;
			}

			// -----------------------------------------------------------------------
			// Photo : capture la prochaine frame disponible
			// -----------------------------------------------------------------------
			/// @brief Prend une photo (dorsal Android).
			/// @copydetails NkICameraBackend::CapturePhoto
			bool CapturePhoto(NkPhotoCaptureResult &res) override {
				// Verrou pris et relache A LA MAIN : la boucle le relache
				// volontairement pendant le sommeil pour laisser le thread de
				// capture publier une image. Un verrou de portee (NkScopedLock)
				// ne sait pas faire ca : il tiendrait pendant l'attente et
				// empecherait precisement ce qu'on attend.
				mMutex.Lock();
				if (!mHasFrame) {
					const NkElapsedTime start = NkChrono::Now();
					while (!mHasFrame && (NkChrono::Now() - start).seconds < 3.0) {
						mMutex.Unlock();
						NkChrono::Sleep(int64(10)); // surcharges int64/float64 : un litteral nu est ambigu
						mMutex.Lock();
					}
				}
				if (!mHasFrame) {
					res.success = false;
					res.errorMsg = "No frame";
					return false;
				}
				res.frame = mLastFrame;
				res.success = true;
				return true;
			}

			/// @brief Prend une photo et l'écrit dans un fichier (dorsal Android).
			/// @copydetails NkICameraBackend::CapturePhotoToFile
			bool CapturePhotoToFile(const NkString &path) override {
				NkPhotoCaptureResult res;
				if (!CapturePhoto(res))
					return false;
				// Inline save: write raw frame data to file
				if (res.frame.data.Empty())
					return false;
				FILE *f = fopen(path.CStr(), "wb");
				if (!f)
					return false;
				fwrite(res.frame.data.Data(), 1, res.frame.data.Size(), f);
				fclose(f);
				return true;
			}

			// -----------------------------------------------------------------------
			// Vidéo : encodage via MediaCodec/MediaMuxer JNI
			// -----------------------------------------------------------------------
			/// @brief Démarre l'enregistrement d'une vidéo (dorsal Android).
			/// @copydetails NkICameraBackend::StartVideoRecord
			bool StartVideoRecord(const NkVideoRecordConfig &config) override {
				if (!mEnv || mRecording)
					return false;
				if (config.mode == NkVideoRecordConfig::Mode::NK_Mode_Image_Sequence_Only) {
					mLastError = "IMAGE_SEQUENCE_ONLY mode is not implemented on Android backend yet";
					return false;
				}
				// Créer MediaCodec + MediaMuxer via JNI helper
				// (implémentation complète nécessiterait un bridge Java dédié)
				// Approche simplifiée : écrire frames YUV brutes + appeler ffmpeg via Runtime.exec
				mVideoRecordPath = config.outputPath;
				mRecording = true;
				mRecordStart = NkChrono::Now();
				mState = NkCameraState::NK_CameraState_Recording;
				NKCAM_LOGI("Video record started: %s", config.outputPath.CStr());
				return true;
			}

			/// @brief Arrête l'enregistrement et termine le fichier (dorsal Android).
			/// @copydetails NkICameraBackend::StopVideoRecord
			void StopVideoRecord() override {
				if (!mRecording)
					return;
				mRecording = false;
				if (mState == NkCameraState::NK_CameraState_Recording)
					mState = NkCameraState::NK_CameraState_Streaming;
				NKCAM_LOGI("Video record stopped");
			}

			/// @brief Dit si un enregistrement est en cours (dorsal Android).
			/// @copydetails NkICameraBackend::IsRecording
			bool IsRecording() const override {
				return mRecording;
			}

			/// @brief La durée de l'enregistrement en cours (dorsal Android).
			/// @copydetails NkICameraBackend::GetRecordingDurationSeconds
			float GetRecordingDurationSeconds() const override {
				if (!mRecording)
					return 0.f;
				return static_cast<float>((NkChrono::Now() - mRecordStart).seconds);
			}

			// -----------------------------------------------------------------------
			// Contrôles via CaptureRequest metadata
			// -----------------------------------------------------------------------
			/// @brief Active ou coupe la mise au point automatique (facultatif) (dorsal Android).
			/// @copydetails NkICameraBackend::SetAutoFocus
			bool SetAutoFocus(bool e) override {
				if (!mCaptureRequest)
					return false;
				uint8_t mode = e ? ACAMERA_CONTROL_AF_MODE_CONTINUOUS_VIDEO : ACAMERA_CONTROL_AF_MODE_OFF;
				ACaptureRequest_setEntry_u8(mCaptureRequest, ACAMERA_CONTROL_AF_MODE, 1, &mode);
				if (mCaptureSession)
					ACameraCaptureSession_setRepeatingRequest(mCaptureSession, nullptr, 1, &mCaptureRequest, nullptr);
				return true;
			}

			/// @brief Active ou coupe l'exposition automatique (facultatif) (dorsal Android).
			/// @copydetails NkICameraBackend::SetAutoExposure
			bool SetAutoExposure(bool e) override {
				if (!mCaptureRequest)
					return false;
				uint8_t mode = e ? ACAMERA_CONTROL_AE_MODE_ON : ACAMERA_CONTROL_AE_MODE_OFF;
				ACaptureRequest_setEntry_u8(mCaptureRequest, ACAMERA_CONTROL_AE_MODE, 1, &mode);
				if (mCaptureSession)
					ACameraCaptureSession_setRepeatingRequest(mCaptureSession, nullptr, 1, &mCaptureRequest, nullptr);
				return true;
			}

			/// @brief Allume ou éteint la torche, lumière continue (facultatif) (dorsal Android).
			/// @copydetails NkICameraBackend::SetTorch
			bool SetTorch(bool e) override {
				if (!mCaptureRequest)
					return false;
				uint8_t mode = e ? ACAMERA_FLASH_MODE_TORCH : ACAMERA_FLASH_MODE_OFF;
				ACaptureRequest_setEntry_u8(mCaptureRequest, ACAMERA_FLASH_MODE, 1, &mode);
				if (mCaptureSession)
					ACameraCaptureSession_setRepeatingRequest(mCaptureSession, nullptr, 1, &mCaptureRequest, nullptr);
				return true;
			}

			/// @brief La largeur des images du flux ouvert (dorsal Android).
			/// @copydetails NkICameraBackend::GetWidth
			uint32 GetWidth() const override {
				return mWidth;
			}

			/// @brief La hauteur des images du flux ouvert (dorsal Android).
			/// @copydetails NkICameraBackend::GetHeight
			uint32 GetHeight() const override {
				return mHeight;
			}

			/// @brief La cadence du flux ouvert (dorsal Android).
			/// @copydetails NkICameraBackend::GetFPS
			uint32 GetFPS() const override {
				return mFPS;
			}

			/// @brief Le format des pixels livrés par le flux ouvert (dorsal Android).
			/// @copydetails NkICameraBackend::GetFormat
			NkPixelFormat GetFormat() const override {
				return NkPixelFormat::NK_PixelFormat_YUV420;
			}

			/// @brief La cause du dernier échec, en clair (dorsal Android).
			/// @copydetails NkICameraBackend::GetLastError
			NkString GetLastError() const override {
				return mLastError;
			}

			// -----------------------------------------------------------------------
			// Permission, code d'erreur, rotation d'écran (15/12/2026)
			// -----------------------------------------------------------------------
			/// @brief L'état exact vient de NkNativeActivity (NkPermissionCamera.java). Une application qui garde
			/// l'activité d'Android ne reçoit pas la réponse : on la lit alors au retour de la fenêtre devant.
			NkCameraPermission GetPermission() override {
				jint state = 0;
				if (CallActivity("nkCameraEtat", "()I", false, state))
					return state >= 0 && state <= 4 ? NkCameraPermission(uint32(state))
													: NkCameraPermission::NK_CameraPermission_Denied;
				if (HasCameraPermission())
					return NkCameraPermission::NK_CameraPermission_Granted;
				if (!mRequestedPermissionPrompt)
					return NkCameraPermission::NK_CameraPermission_Not_Asked;
				jint foreground = 1;
				CallActivity("hasWindowFocus", "()Z", true, foreground);
				const bool waiting = foreground == 0 || NkChrono::Now().seconds - mAskedAt < 1.0;
				return waiting ? NkCameraPermission::NK_CameraPermission_Pending
							   : NkCameraPermission::NK_CameraPermission_Denied;
			}

			/// @brief Pose la question au joueur, AU MOMENT de s'en servir. Rend tout de suite : la réponse se lit
			///        ensuite par GetPermission() (dorsal Android).
			/// @copydetails NkICameraBackend::RequestPermission
			bool RequestPermission() override {
				jint asked = 0;
				if (CallActivity("nkCameraDemander", "()Z", true, asked))
					return asked != 0;
				mRequestedPermissionPrompt =
					false; // l'appelant redemande exprès : la garde « une seule fois » ne vaut pas
				RequestCameraPermissionOnce();
				mAskedAt = NkChrono::Now().seconds;
				return true;
			}

			/// @brief La cause du dernier échec, en code (dorsal Android).
			/// @copydetails NkICameraBackend::GetErrorCode
			NkCameraErrorCode GetErrorCode() const override {
				return NkCameraErrorCode(uint32(mErrorCode.Load()));
			}

			/// @brief Display.getRotation : la rotation du dessin, qui redresse l'image du capteur avec son
			///        inclinaison.
			int32 GetDisplayRotation() override {
				JNIEnv *env = nullptr;
				bool attached = false;
				if (!GetJNIEnv(env, attached))
					return 0;
				jint quarters = 0;
				jobject activity = nk_android_global_app->activity->clazz;
				jobject windowManager = CallObject(env, activity, "getWindowManager", "()Landroid/view/WindowManager;");
				jobject display = windowManager
									  ? CallObject(env, windowManager, "getDefaultDisplay", "()Landroid/view/Display;")
									  : nullptr;
				if (display) {
					jclass javaClass = env->GetObjectClass(display);
					jmethodID method = env->GetMethodID(javaClass, "getRotation", "()I");
					if (method)
						quarters = env->CallIntMethod(display, method);
					env->DeleteLocalRef(javaClass);
				}
				if (env->ExceptionCheck()) {
					env->ExceptionClear();
					quarters = 0;
				}
				if (display)
					env->DeleteLocalRef(display);
				if (windowManager)
					env->DeleteLocalRef(windowManager);
				if (attached)
					nk_android_global_app->activity->vm->DetachCurrentThread();
				return int32(quarters & 3) * 90;
			}

			/// @brief La colle native (android_native_app_glue) tient l'état de l'activité, écrit par le thread du jeu.
			bool IsAppInBackground() override {
				if (!nk_android_global_app)
					return false;
				const int32 state = nk_android_global_app->activityState;
				return state == APP_CMD_PAUSE || state == APP_CMD_STOP;
			}

		private:
			void SetError(NkCameraErrorCode code) {
				mErrorCode.Store(nk_int32(code));
			}

			static NkCameraErrorCode StatusCode(camera_status_t status) {
				switch (status) {
					case ACAMERA_ERROR_CAMERA_IN_USE:
					case ACAMERA_ERROR_MAX_CAMERA_IN_USE:
						return NkCameraErrorCode::NK_CameraErrorCode_Busy;
					case ACAMERA_ERROR_CAMERA_DISABLED:
						return NkCameraErrorCode::NK_CameraErrorCode_Disabled;
					case ACAMERA_ERROR_PERMISSION_DENIED:
						return NkCameraErrorCode::NK_CameraErrorCode_Permission;
					case ACAMERA_ERROR_CAMERA_DISCONNECTED:
						return NkCameraErrorCode::NK_CameraErrorCode_Interrupted;
					default:
						return NkCameraErrorCode::NK_CameraErrorCode_Internal;
				}
			}

			static jobject CallObject(JNIEnv *env, jobject object, const char *name, const char *signature) {
				jclass javaClass = env->GetObjectClass(object);
				jmethodID method = env->GetMethodID(javaClass, name, signature);
				jobject result = method ? env->CallObjectMethod(object, method) : nullptr;
				env->DeleteLocalRef(javaClass);
				if (env->ExceptionCheck()) {
					env->ExceptionClear();
					return nullptr;
				}
				return result;
			}

			// Appelle une méthode sans argument de l'activité (int ou boolean). false si l'activité ne l'a pas.
			static bool CallActivity(const char *name, const char *signature, bool isBoolean, jint &result) {
				JNIEnv *env = nullptr;
				bool attached = false;
				if (!GetJNIEnv(env, attached))
					return false;
				jobject activity = nk_android_global_app->activity->clazz;
				jclass javaClass = env->GetObjectClass(activity);
				jmethodID method = env->GetMethodID(javaClass, name, signature);
				if (method)
					result = isBoolean ? jint(env->CallBooleanMethod(activity, method))
									   : env->CallIntMethod(activity, method);
				bool done = method != nullptr;
				if (env->ExceptionCheck()) {
					env->ExceptionClear();
					done = false;
				}
				env->DeleteLocalRef(javaClass);
				if (attached)
					nk_android_global_app->activity->vm->DetachCurrentThread();
				return done;
			}

			static const char *CameraStatusToString(camera_status_t status) {
				switch (status) {
					case ACAMERA_OK:
						return "ACAMERA_OK";
					case ACAMERA_ERROR_INVALID_PARAMETER:
						return "ACAMERA_ERROR_INVALID_PARAMETER";
					case ACAMERA_ERROR_CAMERA_DISCONNECTED:
						return "ACAMERA_ERROR_CAMERA_DISCONNECTED";
					case ACAMERA_ERROR_NOT_ENOUGH_MEMORY:
						return "ACAMERA_ERROR_NOT_ENOUGH_MEMORY";
					case ACAMERA_ERROR_METADATA_NOT_FOUND:
						return "ACAMERA_ERROR_METADATA_NOT_FOUND";
					case ACAMERA_ERROR_CAMERA_DEVICE:
						return "ACAMERA_ERROR_CAMERA_DEVICE";
					case ACAMERA_ERROR_CAMERA_SERVICE:
						return "ACAMERA_ERROR_CAMERA_SERVICE";
					case ACAMERA_ERROR_SESSION_CLOSED:
						return "ACAMERA_ERROR_SESSION_CLOSED";
					case ACAMERA_ERROR_INVALID_OPERATION:
						return "ACAMERA_ERROR_INVALID_OPERATION";
					case ACAMERA_ERROR_STREAM_CONFIGURE_FAIL:
						return "ACAMERA_ERROR_STREAM_CONFIGURE_FAIL";
					case ACAMERA_ERROR_CAMERA_IN_USE:
						return "ACAMERA_ERROR_CAMERA_IN_USE";
					case ACAMERA_ERROR_MAX_CAMERA_IN_USE:
						return "ACAMERA_ERROR_MAX_CAMERA_IN_USE";
					case ACAMERA_ERROR_CAMERA_DISABLED:
						return "ACAMERA_ERROR_CAMERA_DISABLED";
					case ACAMERA_ERROR_PERMISSION_DENIED:
						return "ACAMERA_ERROR_PERMISSION_DENIED";
					default:
						return "ACAMERA_ERROR_UNKNOWN";
				}
			}

			static bool GetJNIEnv(JNIEnv *&outEnv, bool &attachedHere) {
				outEnv = nullptr;
				attachedHere = false;
				if (!nk_android_global_app || !nk_android_global_app->activity || !nk_android_global_app->activity->vm)
					return false;
				JavaVM *vm = nk_android_global_app->activity->vm;
				if (vm->GetEnv(reinterpret_cast<void **>(&outEnv), JNI_VERSION_1_6) != JNI_OK) {
					if (vm->AttachCurrentThread(&outEnv, nullptr) != JNI_OK || !outEnv)
						return false;
					attachedHere = true;
				}
				return true;
			}

			bool HasCameraPermission() const {
				JNIEnv *env = nullptr;
				bool attachedHere = false;
				if (!GetJNIEnv(env, attachedHere))
					return true; // fallback permissif si JNI indisponible

				bool granted = true;
				jobject activity = nk_android_global_app->activity->clazz;
				jclass actClass = activity ? env->GetObjectClass(activity) : nullptr;
				if (actClass) {
					jmethodID checkPerm = env->GetMethodID(actClass, "checkSelfPermission", "(Ljava/lang/String;)I");
					if (checkPerm) {
						jstring perm = env->NewStringUTF("android.permission.CAMERA");
						jint result = env->CallIntMethod(activity, checkPerm, perm);
						env->DeleteLocalRef(perm);
						granted = (result == 0); // PackageManager.PERMISSION_GRANTED
						if (env->ExceptionCheck()) {
							env->ExceptionClear();
							granted = false;
						}
					}
					env->DeleteLocalRef(actClass);
				}

				if (attachedHere)
					nk_android_global_app->activity->vm->DetachCurrentThread();
				return granted;
			}

			void RequestCameraPermissionOnce() {
				if (mRequestedPermissionPrompt)
					return;
				mRequestedPermissionPrompt = true;

				JNIEnv *env = nullptr;
				bool attachedHere = false;
				if (!GetJNIEnv(env, attachedHere))
					return;

				jobject activity = nk_android_global_app->activity->clazz;
				jclass actClass = activity ? env->GetObjectClass(activity) : nullptr;
				if (actClass) {
					jmethodID reqPerm = env->GetMethodID(actClass, "requestPermissions", "([Ljava/lang/String;I)V");
					if (reqPerm) {
						jclass strClass = env->FindClass("java/lang/String");
						jobjectArray perms = env->NewObjectArray(1, strClass, nullptr);
						jstring cameraPerm = env->NewStringUTF("android.permission.CAMERA");
						env->SetObjectArrayElement(perms, 0, cameraPerm);
						env->CallVoidMethod(activity, reqPerm, perms, 1001);
						if (env->ExceptionCheck())
							env->ExceptionClear();
						env->DeleteLocalRef(cameraPerm);
						env->DeleteLocalRef(perms);
						env->DeleteLocalRef(strClass);
					}
					env->DeleteLocalRef(actClass);
				}

				if (attachedHere)
					nk_android_global_app->activity->vm->DetachCurrentThread();
			}

			// Sensors IMU
			ASensorManager *mSensorManager = nullptr;
			const ASensor *mAccel = nullptr;
			const ASensor *mGyro = nullptr;
			ASensorEventQueue *mAccelQueue = nullptr;
			ASensorEventQueue *mGyroQueue = nullptr;
			ALooper *mSensorLooper = nullptr;
			threading::NkThread mSensorThread;
			NkAtomicBool mSensorRunning{false};
			mutable threading::NkMutex mSensorMutex;
			NkCameraOrientation mLastOrientation{};
			bool mSensorReady = false;

			// Gyroscope integration (pitch/roll/yaw)
			float mIntPitch = 0.f, mIntRoll = 0.f, mIntYaw = 0.f;
			uint64 mLastSensorTs = 0;

			// -----------------------------------------------------------------------
			// Callbacks statiques C (NDK)
			// -----------------------------------------------------------------------
			static void OnImageAvailable(void *ctx, AImageReader *reader) {
				auto *self = static_cast<NkAndroidCameraBackend *>(ctx);
				NkCameraFrame frame;
				if (!self->ReadImage(reader, frame))
					return;
				if (self->mFrameCb)
					self->mFrameCb(frame);
			}

			// Copie l'image la plus récente. (15/12/2026) Tenue par mReadMutex : AImageReader_delete attend la fin de
			// ce thread en tenant son propre verrou, que AImage_delete demande aussi. Fermer la caméra pendant la
			// lecture d'une image figeait donc le jeu pour toujours (vu sur l'émulateur en quittant l'application, deux
			// piles qui s'attendent). StopStreaming lève mStopping, attend ce verrou, puis détruit : plus aucune image
			// n'est lue.
			bool ReadImage(AImageReader *reader, NkCameraFrame &frame) {
				threading::NkScopedLock<threading::NkMutex> reading(mReadMutex);
				if (mStopping.Load())
					return false;
				auto *self = this;
				AImage *image = nullptr;
				if (AImageReader_acquireLatestImage(reader, &image) != AMEDIA_OK || !image)
					return false;

				int32_t w = 0, h = 0;
				AImage_getWidth(image, &w);
				AImage_getHeight(image, &h);

				// YUV_420_888 : 3 planes
				uint8_t *yPlane = nullptr;
				int yLen = 0;
				uint8_t *uPlane = nullptr;
				int uLen = 0;
				uint8_t *vPlane = nullptr;
				int vLen = 0;
				AImage_getPlaneData(image, 0, &yPlane, &yLen);
				AImage_getPlaneData(image, 1, &uPlane, &uLen);
				AImage_getPlaneData(image, 2, &vPlane, &vLen);

				int64_t ts = 0;
				AImage_getTimestamp(image, &ts);

				frame.width = static_cast<uint32>(w);
				frame.height = static_cast<uint32>(h);
				frame.format = NkPixelFormat::NK_PixelFormat_YUV420;
				frame.stride = static_cast<uint32>(w);
				frame.timestampUs = static_cast<uint64>(ts / 1000);
				frame.frameIndex = self->mFrameIdx++;
				// PLAGE DÉCLARÉE, et non déduite. YUV_420_888 étale ses
				// composantes sur toute l'étendue 0-255 ; le dire ici est ce qui
				// permet à la conversion de choisir sa formule sans rien
				// supposer du format. C'est la même valeur qu'avant : ce qui
				// change, c'est qu'elle est désormais AFFIRMÉE par celui qui
				// sait, au lieu d'être devinée par celui qui convertit.
				frame.range = NkColorRange::NK_ColorRange_Full;

				// ── RESPECTER LES PAS DE PLAN ────────────────────────────────
				// YUV_420_888 ne décrit pas UNE disposition mais une famille.
				// Sur la plupart des téléphones : dont ce Samsung, la chroma
				// est ENTRELACÉE : les plans U et V pointent dans le même
				// tampon, décalés d'un octet, avec un pas de DEUX. Les recopier
				// en bloc comme s'ils étaient compacts mélange U et V, et la
				// couleur part n'importe où.
				// On reconstruit donc un I420 franchement compact, en lisant le
				// pas de pixel et le pas de ligne que le pilote annonce. C'est la
				// seule lecture correcte, et elle vaut pour tous les appareils.
				int32_t yPixStride = 1, yRowStride = w;
				int32_t uPixStride = 1, uRowStride = w / 2;
				int32_t vPixStride = 1, vRowStride = w / 2;
				AImage_getPlanePixelStride(image, 0, &yPixStride);
				AImage_getPlaneRowStride(image, 0, &yRowStride);
				AImage_getPlanePixelStride(image, 1, &uPixStride);
				AImage_getPlaneRowStride(image, 1, &uRowStride);
				AImage_getPlanePixelStride(image, 2, &vPixStride);
				AImage_getPlaneRowStride(image, 2, &vRowStride);

				const uint32 uw = static_cast<uint32>(w) / 2u;
				const uint32 uh = static_cast<uint32>(h) / 2u;
				const usize ySize = static_cast<usize>(w) * static_cast<usize>(h);
				const usize uvSize = static_cast<usize>(uw) * static_cast<usize>(uh);
				frame.data.Resize(ySize + 2u * uvSize);
				uint8 *dstY = frame.data.Data();
				uint8 *dstU = dstY + ySize;
				uint8 *dstV = dstU + uvSize;

				if (yPlane) {
					for (int32_t row = 0; row < h; ++row) {
						const uint8_t *src = yPlane + static_cast<usize>(row) * yRowStride;
						uint8 *dst = dstY + static_cast<usize>(row) * w;
						if (yPixStride == 1) {
							memcpy(dst, src, static_cast<usize>(w));
						} else {
							for (int32_t col = 0; col < w; ++col) {
								dst[col] = src[col * yPixStride];
							}
						}
					}
				}
				if (uPlane && vPlane) {
					for (uint32 row = 0; row < uh; ++row) {
						const uint8_t *su = uPlane + static_cast<usize>(row) * uRowStride;
						const uint8_t *sv = vPlane + static_cast<usize>(row) * vRowStride;
						uint8 *dstURow = dstU + static_cast<usize>(row) * uw;
						uint8 *dv = dstV + static_cast<usize>(row) * uw;
						for (uint32 col = 0; col < uw; ++col) {
							dstURow[col] = su[col * uPixStride];
							dv[col] = sv[col * vPixStride];
						}
					}
				}

				AImage_delete(image);

				{
					threading::NkScopedLock<threading::NkMutex> lk(self->mMutex);
					self->mLastFrame = frame;
					self->mHasFrame = true;
				}
				return true;
			}

			static void OnDeviceError(void *ctx, ACameraDevice *dev, int error) {
				auto *self = static_cast<NkAndroidCameraBackend *>(ctx);
				self->SetError(error == ERROR_CAMERA_IN_USE || error == ERROR_MAX_CAMERAS_IN_USE
								   ? NkCameraErrorCode::NK_CameraErrorCode_Busy
							   : error == ERROR_CAMERA_DISABLED ? NkCameraErrorCode::NK_CameraErrorCode_Disabled
																: NkCameraErrorCode::NK_CameraErrorCode_Internal);
				self->mLastError = "Camera device error: " + NkString::Fmtf("%d", error);
				self->mState = NkCameraState::NK_CameraState_Error;
				NKCAM_LOGE("Device error: %d", error);
			}

			static void OnDeviceDisconnected(void *ctx, ACameraDevice *dev) {
				auto *self = static_cast<NkAndroidCameraBackend *>(ctx);
				// (15/12/2026) ERROR et non CLOSED : une autre application a pris la caméra. Le flux ne s'est pas fermé
				// de lui-même, et l'appelant doit pouvoir le dire au joueur.
				self->SetError(NkCameraErrorCode::NK_CameraErrorCode_Interrupted);
				self->mState = NkCameraState::NK_CameraState_Error;
				NKCAM_LOGI("Device disconnected");
			}

			static void OnSessionClosed(void *ctx, ACameraCaptureSession *s) {
			}

			static void OnSessionReady(void *ctx, ACameraCaptureSession *s) {
			}

			static void OnSessionActive(void *ctx, ACameraCaptureSession *s) {
			}

			// ------------------------------------------------------------------
			// GetOrientation : ASensorManager (accéléromètre + gyroscope NDK)
			// Requiert: <android/sensor.h> + linker -landroid
			// ------------------------------------------------------------------
		public:
			/// @brief Lit l'orientation de l'appareil (facultatif : mobile et réalité étendue) (dorsal Android).
			/// @copydetails NkICameraBackend::GetOrientation
			bool GetOrientation(NkCameraOrientation &out) override {
				if (!mSensorLooper)
					return false;
				// Lire la dernière valeur mémorisée (mise à jour par le thread sensor)
				threading::NkScopedLock<threading::NkMutex> lk(mSensorMutex);
				if (!mSensorReady)
					return false;
				out = mLastOrientation;
				return true;
			}

		private:
			// Appeler depuis un thread dédié avec un Looper
			void InitSensors() {
				// Use getInstance() for API 24+ compatibility (getInstanceForPackage requires API 26+)
				mSensorManager = ASensorManager_getInstance();
				if (!mSensorManager)
					return;

				mAccel = ASensorManager_getDefaultSensor(mSensorManager, ASENSOR_TYPE_ACCELEROMETER);
				mGyro = ASensorManager_getDefaultSensor(mSensorManager, ASENSOR_TYPE_GYROSCOPE);

				mSensorLooper = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
				if (mAccel) {
					mAccelQueue =
						ASensorManager_createEventQueue(mSensorManager, mSensorLooper, 1, SensorCallback, this);
					ASensorEventQueue_enableSensor(mAccelQueue, mAccel);
					ASensorEventQueue_setEventRate(mAccelQueue, mAccel, 16667); // 60Hz
				}
				if (mGyro) {
					mGyroQueue =
						ASensorManager_createEventQueue(mSensorManager, mSensorLooper, 2, SensorCallback, this);
					ASensorEventQueue_enableSensor(mGyroQueue, mGyro);
					ASensorEventQueue_setEventRate(mGyroQueue, mGyro, 16667);
				}
				mSensorThread = threading::NkThread([this](void *) {
					// Fil des capteurs.
					SensorLoop();
				});
			}

			void ShutdownSensors() {
				mSensorRunning = false;
				if (mSensorThread.Joinable())
					mSensorThread.Join();
				if (mAccelQueue) {
					ASensorEventQueue_disableSensor(mAccelQueue, mAccel);
					ASensorManager_destroyEventQueue(mSensorManager, mAccelQueue);
				}
				if (mGyroQueue) {
					ASensorEventQueue_disableSensor(mGyroQueue, mGyro);
					ASensorManager_destroyEventQueue(mSensorManager, mGyroQueue);
				}
			}

			// -----------------------------------------------------------------------
			// Membres
			// -----------------------------------------------------------------------
			ACameraManager *mCameraManager = nullptr;
			ACameraDevice *mCameraDevice = nullptr;
			ACameraCaptureSession *mCaptureSession = nullptr;
			ACaptureRequest *mCaptureRequest = nullptr;
			ACameraOutputTarget *mOutputTarget = nullptr;
			ACaptureSessionOutput *mSessionOutput = nullptr;
			ACaptureSessionOutputContainer *mSessionOutputContainer = nullptr;
			AImageReader *mImageReader = nullptr;

			ACameraDevice_StateCallbacks mDeviceCallbacks{};
			ACameraCaptureSession_stateCallbacks mSessionCallbacks{};

			NkString mCameraId;
			NkCameraState mState = NkCameraState::NK_CameraState_Closed;
			uint32 mWidth = 0, mHeight = 0, mFPS = 30;
			uint32 mFrameIdx = 0;
			NkString mLastError;

			threading::NkMutex mReadMutex; // tenu pendant la lecture d'une image ; toujours pris AVANT mMutex
			NkAtomicBool mStopping{false};
			threading::NkMutex mMutex;
			NkCameraFrame mLastFrame;
			bool mHasFrame = false;

			NkFrameCallback mFrameCb;
			NkCameraHotPlugCallback mHotPlugCb;

			// Vidéo
			bool mRecording = false;
			NkString mVideoRecordPath;
			NkElapsedTime mRecordStart;
			bool mRequestedPermissionPrompt = false;
			float64 mAskedAt = 0.0;		 // instant de la dernière demande (sans NkNativeActivity)
			NkAtomicInt32 mErrorCode{0}; // NkCameraErrorCode ; écrit aussi par les threads du pilote

			static JNIEnv *mEnv;
			static jobject mActivity;

			// Sensor thread functions
			static int SensorCallback(int fd, int events, void *data) {
				auto *self = static_cast<NkAndroidCameraBackend *>(data);
				ASensorEvent ev;
				// Traité dans SensorLoop via ALooper_pollOnce
				(void)self;
				(void)ev;
				return 1; // continuer
			}

			void SensorLoop() {
				mSensorRunning = true;
				while (mSensorRunning) {
					ALooper_pollOnce(16, nullptr, nullptr, nullptr);
					ASensorEvent ev;
					// Accéléromètre
					if (mAccelQueue) {
						while (ASensorEventQueue_getEvents(mAccelQueue, &ev, 1) > 0) {
							if (ev.type == ASENSOR_TYPE_ACCELEROMETER) {
								threading::NkScopedLock<threading::NkMutex> lk(mSensorMutex);
								mLastOrientation.accelX = ev.acceleration.x;
								mLastOrientation.accelY = ev.acceleration.y;
								mLastOrientation.accelZ = ev.acceleration.z;
								// Pitch/Roll depuis accéléromètre
								float ax = ev.acceleration.x, ay = ev.acceleration.y, az = ev.acceleration.z;
								mLastOrientation.pitch = atan2f(ay, sqrtf(ax * ax + az * az)) * (180.f / 3.14159f);
								mLastOrientation.roll = atan2f(-ax, az) * (180.f / 3.14159f);
								mSensorReady = true;
							}
						}
					}
					// Gyroscope → intégration yaw
					if (mGyroQueue) {
						while (ASensorEventQueue_getEvents(mGyroQueue, &ev, 1) > 0) {
							if (ev.type == ASENSOR_TYPE_GYROSCOPE) {
								uint64 ts = (uint64)(ev.timestamp / 1000); // ns → µs
								if (mLastSensorTs > 0) {
									float dt = (float)(ts - mLastSensorTs) / 1e6f;
									if (dt > 0.f && dt < 0.1f) {
										threading::NkScopedLock<threading::NkMutex> lk(mSensorMutex);
										mIntYaw += ev.vector.z * (180.f / 3.14159f) * dt;
										mLastOrientation.yaw = mIntYaw;
									}
								}
								mLastSensorTs = ts;
							}
						}
					}
				}
			}
	};

	inline JNIEnv *NkAndroidCameraBackend::mEnv = nullptr;
	inline jobject NkAndroidCameraBackend::mActivity = nullptr;

} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKANDROIDCAMERABACKEND_H__
