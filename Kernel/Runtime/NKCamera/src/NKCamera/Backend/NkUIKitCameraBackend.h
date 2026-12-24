// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkUIKitCameraBackend.h : le dorsal iOS de la capture caméra (AVFoundation, et CMMotionManager pour l'orientation).

/**
 * @file NkUIKitCameraBackend.h
 * @brief NkUIKitCameraBackend : AVFoundation pour le flux et la photo, CMMotionManager pour l'orientation. Le corps
 *        est dans NkUIKitCameraBackend.mm.
 * @ingroup CameraBackends
 */

#pragma once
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
				return NkPixelFormat::NK_PIXEL_BGRA8;
			}

			NkString GetLastError() const override {
				return mLastError;
			}

			// Appelé depuis le delegate ObjC
			/**
			 * @brief Reçoit une image d'AVFoundation, appelé par le délégué Objective-C, et la livre.
			 * @param pixelBuffer le CVPixelBufferRef de l'image, passé sans son type
			 * @param ts l'horodatage, en microsecondes
			 */
			void _OnVideoFrame(void *pixelBuffer, uint64 ts);
			/**
			 * @brief Reçoit le résultat d'une photo, appelé par le délégué Objective-C.
			 * @param data les octets de la photo, ou nullptr
			 * @param len leur nombre
			 * @param ok vrai si la photo est prise
			 * @param err le message d'erreur, ou nullptr
			 */
			void _OnPhotoCapture(void *data, size_t len, bool ok, const char *err);

		private:
			void *mPriv; // UIKitPrivate* (Pimpl pour éviter headers ObjC)

			NkCameraState mState = NkCameraState::NK_CAM_STATE_CLOSED;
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
