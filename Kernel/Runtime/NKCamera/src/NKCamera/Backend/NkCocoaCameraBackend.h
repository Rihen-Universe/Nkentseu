// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkCocoaCameraBackend.h
// =============================================================================
// Description :
//   Le dorsal macOS de la capture caméra (AVFoundation).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkCocoaCameraBackend.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkCocoaCameraBackend : AVCaptureSession et AVCaptureVideoDataOutput pour le flux, AVAssetWriter pour
 *        l'enregistrement vidéo H.264 en temps réel. Le corps est dans NkCocoaCameraBackend.mm.
 * @ingroup CameraBackends
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKCOCOACAMERABACKEND_H__
#define __NKENTSEU_NKCAMERA_NKCOCOACAMERABACKEND_H__

#include "NKCamera/NKICameraBackend.h"
#include "NKCore/NkTraits.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"

#include "NKTime/NkChrono.h"
#include <string>
#include <vector>
#include <thread>
#include <atomic>

#ifdef __OBJC__
#import <AVFoundation/AVFoundation.h>
#import <CoreMedia/CoreMedia.h>
#import <CoreVideo/CoreVideo.h>
#import <AppKit/AppKit.h>

// ---------------------------------------------------------------------------
// Delegate Objective-C : reçoit les frames de AVCaptureVideoDataOutput
// ---------------------------------------------------------------------------
@class NkAVDelegate;

#endif // __OBJC__

namespace nkentseu {

	/**
	 * @class NkCocoaCameraBackend
	 * @brief Le dorsal macOS : AVFoundation pour le flux et l'enregistrement.
	 * @ingroup CameraBackends
	 */
	class NkCocoaCameraBackend : public NKICameraBackend {
		public:
			NkCocoaCameraBackend();
			~NkCocoaCameraBackend() override;

			bool Init() override;
			void Shutdown() override;

			NkVector<NkCameraDevice> EnumerateDevices() override;

			void SetHotPlugCallback(NkCameraHotPlugCallback cb) override {
				mHotPlugCb = traits::NkMove(cb);
			}

			bool StartStreaming(const NkCameraConfig &config) override;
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

			bool StartVideoRecord(const NkVideoRecordConfig &config) override;
			void StopVideoRecord() override;
			bool IsRecording() const override;
			float GetRecordingDurationSeconds() const override;

			bool SetAutoFocus(bool e) override;
			bool SetTorch(bool e) override;
			bool SetZoom(float z) override;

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
			 * @fn OnSampleBuffer
			 * @brief Reçoit une image d'AVFoundation, appelé par le délégué Objective-C, et la livre.
			 * @param cmSampleBuffer le CMSampleBufferRef de l'image, passé sans son type
			 */
			void OnSampleBuffer(void *cmSampleBuffer);

		private:
			NkCameraState mState = NkCameraState::NK_CameraState_Closed;
			uint32 mWidth = 0, mHeight = 0, mFPS = 30;
			uint32 mFrameIdx = 0;
			NkString mLastError;

			threading::NkMutex mMutex;
			NkCameraFrame mLastFrame;
			bool mHasFrame = false;

			NkFrameCallback mFrameCb;
			NkCameraHotPlugCallback mHotPlugCb;

			// ObjC objects (void* pour éviter d'inclure les headers ObjC ici)
			void *mSession = nullptr;	  // AVCaptureSession*
			void *mInput = nullptr;		  // AVCaptureDeviceInput*
			void *mOutput = nullptr;	  // AVCaptureVideoDataOutput*
			void *mDelegate = nullptr;	  // NkAVDelegate*
			void *mAssetWriter = nullptr; // AVAssetWriter*
			void *mAssetInput = nullptr;  // AVAssetWriterInput*

			NkElapsedTime mRecordStart;
			bool mRecording = false;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKCOCOACAMERABACKEND_H__
