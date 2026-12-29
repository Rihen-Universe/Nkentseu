// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkUIKitCameraBackend.h
// =============================================================================
// Description :
//   Le dorsal iOS de la capture caméra (AVFoundation, et CMMotionManager pour l'orientation).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkUIKitCameraBackend.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkUIKitCameraBackend : AVFoundation pour le flux et la photo, CMMotionManager pour l'orientation. Le corps
 *        est dans NkUIKitCameraBackend.mm.
 * @ingroup CameraBackends
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKUIKITCAMERABACKEND_H__
#define __NKENTSEU_NKCAMERA_NKUIKITCAMERABACKEND_H__
#include "NKCamera/NKICameraBackend.h"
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
	class NkUIKitCameraBackend : public NKICameraBackend {
		public:
			NkUIKitCameraBackend();
			~NkUIKitCameraBackend() override;

			bool Init() override;
			void Shutdown() override;

			NkVector<NkCameraDevice> EnumerateDevices() override;

			void SetHotPlugCallback(NkCameraHotPlugCallback cb) override {
				mHotPlugCb = traits::NkMove(cb);
			}

			bool StartStreaming(const NkCameraConfig &c) override;
			void StopStreaming() override;

			NkCameraState GetState() const override {
				return mState;
			}

			void SetFrameCallback(NkFrameCallback cb) override {
				mFrameCb = traits::NkMove(cb);
			}

			bool GetLastFrame(NkCameraFrame &out) override;

			bool CapturePhoto(NkPhotoCaptureResult &res) override;
			bool CapturePhotoToFile(const NkString &path) override;
			bool StartVideoRecord(const NkVideoRecordConfig &cfg) override;
			void StopVideoRecord() override;
			bool IsRecording() const override;
			float GetRecordingDurationSeconds() const override;

			bool SetAutoFocus(bool e) override;
			bool SetAutoExposure(bool e) override;
			bool SetAutoWhiteBalance(bool e) override;
			bool SetZoom(float z) override;

			bool SetFlash(bool e) override {
				(void)e;
				return false;
			}

			bool SetTorch(bool e) override;
			bool SetFocusPoint(float x, float y) override;
			bool GetOrientation(NkCameraOrientation &out) override;

			uint32 GetWidth() const override {
				return mWidth;
			}

			uint32 GetHeight() const override {
				return mHeight;
			}

			uint32 GetFPS() const override {
				return mFPS;
			}

			NkPixelFormat GetFormat() const override {
				return NkPixelFormat::NK_PixelFormat_BGRA8;
			}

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
