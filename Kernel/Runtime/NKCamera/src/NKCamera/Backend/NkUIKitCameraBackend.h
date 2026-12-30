/**
 * @file NkUIKitCameraBackend.h
 * @brief NkUIKitCameraBackend : AVFoundation pour le flux et la photo, CMMotionManager pour l'orientation. Le corps
 *        est dans NkUIKitCameraBackend.mm.
 * @details Le dorsal iOS de la capture caméra (AVFoundation, et CMMotionManager pour l'orientation).
 * @ingroup CameraBackends
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKUIKITCAMERABACKEND_H__
#define __NKENTSEU_NKCAMERA_NKUIKITCAMERABACKEND_H__
#include "NKCamera/NkICameraBackend.h"
#include "NKCore/NkTraits.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"

#include "NKTime/NkChrono.h"
#include <atomic>
#include <string>
#include <vector>

namespace nkentseu {

	/**
	 * @class NkUIKitCameraBackend
	 * @brief Le dorsal iOS : AVFoundation pour le flux et la photo, CMMotionManager pour l'orientation.
	 * @ingroup CameraBackends
	 */
	class NkUIKitCameraBackend : public NkICameraBackend {
		public:
			/// @brief Construit le dorsal et alloue son état privé.
			NkUIKitCameraBackend();
			/// @brief Ferme la caméra (appelle Shutdown) et libère l'état privé.
			~NkUIKitCameraBackend() override;

			/// @brief Prépare le dorsal (bibliothèques et services de la plateforme) (dorsal iOS).
			/// @copydetails NkICameraBackend::Init
			bool Init() override;
			/// @brief Libère tout ce que le dorsal a pris ; la caméra est fermée (dorsal iOS).
			/// @copydetails NkICameraBackend::Shutdown
			void Shutdown() override;

			/// @brief Liste toutes les caméras disponibles (dorsal iOS).
			/// @copydetails NkICameraBackend::EnumerateDevices
			NkVector<NkCameraDevice> EnumerateDevices() override;

			/// @brief Callback hot-plug (brancher/débrancher une webcam USB) (dorsal iOS).
			/// @copydetails NkICameraBackend::SetHotPlugCallback
			void SetHotPlugCallback(NkCameraHotPlugCallback cb) override {
				mHotPlugCb = traits::NkMove(cb);
			}

			/// @brief Ouvre la caméra choisie par `config.deviceIndex` et démarre le flux d'images (dorsal iOS).
			/// @copydetails NkICameraBackend::StartStreaming
			bool StartStreaming(const NkCameraConfig &c) override;
			/// @brief Arrête le flux et ferme la caméra (dorsal iOS).
			/// @copydetails NkICameraBackend::StopStreaming
			void StopStreaming() override;

			/// @brief L'état courant de la caméra (dorsal iOS).
			/// @copydetails NkICameraBackend::GetState
			NkCameraState GetState() const override {
				return mState;
			}

			/// @brief Pose la fonction appelée pour chaque image livrée (dorsal iOS).
			/// @copydetails NkICameraBackend::SetFrameCallback
			void SetFrameCallback(NkFrameCallback cb) override {
				mFrameCb = traits::NkMove(cb);
			}

			/// @brief Copie la dernière image reçue (dorsal iOS).
			/// @copydetails NkICameraBackend::GetLastFrame
			bool GetLastFrame(NkCameraFrame &out) override;

			/// @brief Prend une photo (dorsal iOS).
			/// @copydetails NkICameraBackend::CapturePhoto
			bool CapturePhoto(NkPhotoCaptureResult &res) override;
			/// @brief Prend une photo et l'écrit dans un fichier (dorsal iOS).
			/// @copydetails NkICameraBackend::CapturePhotoToFile
			bool CapturePhotoToFile(const NkString &path) override;
			/// @brief Démarre l'enregistrement d'une vidéo (dorsal iOS).
			/// @copydetails NkICameraBackend::StartVideoRecord
			bool StartVideoRecord(const NkVideoRecordConfig &cfg) override;
			/// @brief Arrête l'enregistrement et termine le fichier (dorsal iOS).
			/// @copydetails NkICameraBackend::StopVideoRecord
			void StopVideoRecord() override;
			/// @brief Dit si un enregistrement est en cours (dorsal iOS).
			/// @copydetails NkICameraBackend::IsRecording
			bool IsRecording() const override;
			/// @brief La durée de l'enregistrement en cours (dorsal iOS).
			/// @copydetails NkICameraBackend::GetRecordingDurationSeconds
			float GetRecordingDurationSeconds() const override;

			/// @brief Active ou coupe la mise au point automatique (facultatif) (dorsal iOS).
			/// @copydetails NkICameraBackend::SetAutoFocus
			bool SetAutoFocus(bool e) override;
			/// @brief Active ou coupe l'exposition automatique (facultatif) (dorsal iOS).
			/// @copydetails NkICameraBackend::SetAutoExposure
			bool SetAutoExposure(bool e) override;
			/// @brief Active ou coupe la balance des blancs automatique (facultatif) (dorsal iOS).
			/// @copydetails NkICameraBackend::SetAutoWhiteBalance
			bool SetAutoWhiteBalance(bool e) override;
			/// @brief Règle le zoom (facultatif) (dorsal iOS).
			/// @copydetails NkICameraBackend::SetZoom
			bool SetZoom(float z) override;

			/// @brief Active ou coupe le flash des photos (facultatif) (dorsal iOS).
			/// @copydetails NkICameraBackend::SetFlash
			bool SetFlash(bool e) override {
				(void)e;
				return false;
			}

			/// @brief Allume ou éteint la torche, lumière continue (facultatif) (dorsal iOS).
			/// @copydetails NkICameraBackend::SetTorch
			bool SetTorch(bool e) override;
			/// @brief Fait la mise au point sur un point de l'image (facultatif) (dorsal iOS).
			/// @copydetails NkICameraBackend::SetFocusPoint
			bool SetFocusPoint(float x, float y) override;
			/// @brief Lit l'orientation de l'appareil (facultatif : mobile et réalité étendue) (dorsal iOS).
			/// @copydetails NkICameraBackend::GetOrientation
			bool GetOrientation(NkCameraOrientation &out) override;

			/// @brief La largeur des images du flux ouvert (dorsal iOS).
			/// @copydetails NkICameraBackend::GetWidth
			uint32 GetWidth() const override {
				return mWidth;
			}

			/// @brief La hauteur des images du flux ouvert (dorsal iOS).
			/// @copydetails NkICameraBackend::GetHeight
			uint32 GetHeight() const override {
				return mHeight;
			}

			/// @brief La cadence du flux ouvert (dorsal iOS).
			/// @copydetails NkICameraBackend::GetFPS
			uint32 GetFPS() const override {
				return mFPS;
			}

			/// @brief Le format des pixels livrés par le flux ouvert (dorsal iOS).
			/// @copydetails NkICameraBackend::GetFormat
			NkPixelFormat GetFormat() const override {
				return NkPixelFormat::NK_PixelFormat_BGRA8;
			}

			/// @brief La cause du dernier échec, en clair (dorsal iOS).
			/// @copydetails NkICameraBackend::GetLastError
			NkString GetLastError() const override {
				return mLastError;
			}

			// Appelé depuis le delegate ObjC
			/**
			 * @fn _OnVideoFrame
			 * @brief Reçoit une image d'AVFoundation, appelé par le délégué Objective-C, et la livre.
			 * @param pixelBuffer le CVPixelBufferRef de l'image, passé sans son type
			 * @param ts l'horodatage, en microsecondes
			 */
			void _OnVideoFrame(void *pixelBuffer, uint64 ts);
			/**
			 * @fn _OnPhotoCapture
			 * @brief Reçoit le résultat d'une photo, appelé par le délégué Objective-C.
			 * @param data les octets de la photo, ou nullptr
			 * @param len leur nombre
			 * @param ok vrai si la photo est prise
			 * @param err le message d'erreur, ou nullptr
			 */
			void _OnPhotoCapture(void *data, size_t len, bool ok, const char *err);

		private:
			void *mPriv; // UIKitPrivate* (Pimpl pour éviter headers ObjC)

			NkCameraState mState = NkCameraState::NK_CameraState_Closed;
			uint32 mWidth = 0, mHeight = 0, mFPS = 30, mFrameIdx = 0;
			NkString mLastError;
			bool mRecording = false;
			uint64 mFirstFrameTime = 0;

			threading::NkMutex mMutex;
			NkCameraFrame mLastFrame;
			bool mHasFrame = false;

			threading::NkMutex mPhotoMutex;
			NkPhotoCaptureResult mPhotoPending;
			bool mPhotoReady = false;

			NkFrameCallback mFrameCb;
			NkCameraHotPlugCallback mHotPlugCb;

			NkElapsedTime mRecordStart;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKUIKITCAMERABACKEND_H__
