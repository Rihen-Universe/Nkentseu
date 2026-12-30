/**
 * @file NkCocoaCameraBackend.h
 * @brief NkCocoaCameraBackend : AVCaptureSession et AVCaptureVideoDataOutput pour le flux, AVAssetWriter pour
 *        l'enregistrement vidéo H.264 en temps réel. Le corps est dans NkCocoaCameraBackend.mm.
 * @details Le dorsal macOS de la capture caméra (AVFoundation).
 * @ingroup CameraBackends
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKCOCOACAMERABACKEND_H__
#define __NKENTSEU_NKCAMERA_NKCOCOACAMERABACKEND_H__

#include "NKCamera/NkICameraBackend.h"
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
	class NkCocoaCameraBackend : public NkICameraBackend {
		public:
			/// @brief Construit un dorsal inactif ; rien n'est pris avant Init.
			NkCocoaCameraBackend();
			/// @brief Ferme la caméra et libère le dorsal (appelle Shutdown).
			~NkCocoaCameraBackend() override;

			/// @brief Prépare le dorsal (bibliothèques et services de la plateforme) (dorsal macOS).
			/// @copydetails NkICameraBackend::Init
			bool Init() override;
			/// @brief Libère tout ce que le dorsal a pris ; la caméra est fermée (dorsal macOS).
			/// @copydetails NkICameraBackend::Shutdown
			void Shutdown() override;

			/// @brief Liste toutes les caméras disponibles (dorsal macOS).
			/// @copydetails NkICameraBackend::EnumerateDevices
			NkVector<NkCameraDevice> EnumerateDevices() override;

			/// @brief Callback hot-plug (brancher/débrancher une webcam USB) (dorsal macOS).
			/// @copydetails NkICameraBackend::SetHotPlugCallback
			void SetHotPlugCallback(NkCameraHotPlugCallback cb) override {
				mHotPlugCb = traits::NkMove(cb);
			}

			/// @brief Ouvre la caméra choisie par `config.deviceIndex` et démarre le flux d'images (dorsal macOS).
			/// @copydetails NkICameraBackend::StartStreaming
			bool StartStreaming(const NkCameraConfig &config) override;
			/// @brief Arrête le flux et ferme la caméra (dorsal macOS).
			/// @copydetails NkICameraBackend::StopStreaming
			void StopStreaming() override;

			/// @brief L'état courant de la caméra (dorsal macOS).
			/// @copydetails NkICameraBackend::GetState
			NkCameraState GetState() const override {
				return mState;
			}

			/// @brief Pose la fonction appelée pour chaque image livrée (dorsal macOS).
			/// @copydetails NkICameraBackend::SetFrameCallback
			void SetFrameCallback(NkFrameCallback cb) override {
				mFrameCb = traits::NkMove(cb);
			}

			/// @brief Copie la dernière image reçue (dorsal macOS).
			/// @copydetails NkICameraBackend::GetLastFrame
			bool GetLastFrame(NkCameraFrame &out) override;

			/// @brief Prend une photo (dorsal macOS).
			/// @copydetails NkICameraBackend::CapturePhoto
			bool CapturePhoto(NkPhotoCaptureResult &res) override;
			/// @brief Prend une photo et l'écrit dans un fichier (dorsal macOS).
			/// @copydetails NkICameraBackend::CapturePhotoToFile
			bool CapturePhotoToFile(const NkString &path) override;

			/// @brief Démarre l'enregistrement d'une vidéo (dorsal macOS).
			/// @copydetails NkICameraBackend::StartVideoRecord
			bool StartVideoRecord(const NkVideoRecordConfig &config) override;
			/// @brief Arrête l'enregistrement et termine le fichier (dorsal macOS).
			/// @copydetails NkICameraBackend::StopVideoRecord
			void StopVideoRecord() override;
			/// @brief Dit si un enregistrement est en cours (dorsal macOS).
			/// @copydetails NkICameraBackend::IsRecording
			bool IsRecording() const override;
			/// @brief La durée de l'enregistrement en cours (dorsal macOS).
			/// @copydetails NkICameraBackend::GetRecordingDurationSeconds
			float GetRecordingDurationSeconds() const override;

			/// @brief Active ou coupe la mise au point automatique (facultatif) (dorsal macOS).
			/// @copydetails NkICameraBackend::SetAutoFocus
			bool SetAutoFocus(bool e) override;
			/// @brief Allume ou éteint la torche, lumière continue (facultatif) (dorsal macOS).
			/// @copydetails NkICameraBackend::SetTorch
			bool SetTorch(bool e) override;
			/// @brief Règle le zoom (facultatif) (dorsal macOS).
			/// @copydetails NkICameraBackend::SetZoom
			bool SetZoom(float z) override;

			/// @brief Lit l'orientation de l'appareil (facultatif : mobile et réalité étendue) (dorsal macOS).
			/// @copydetails NkICameraBackend::GetOrientation
			bool GetOrientation(NkCameraOrientation &out) override;

			/// @brief La largeur des images du flux ouvert (dorsal macOS).
			/// @copydetails NkICameraBackend::GetWidth
			uint32 GetWidth() const override {
				return mWidth;
			}

			/// @brief La hauteur des images du flux ouvert (dorsal macOS).
			/// @copydetails NkICameraBackend::GetHeight
			uint32 GetHeight() const override {
				return mHeight;
			}

			/// @brief La cadence du flux ouvert (dorsal macOS).
			/// @copydetails NkICameraBackend::GetFPS
			uint32 GetFPS() const override {
				return mFPS;
			}

			/// @brief Le format des pixels livrés par le flux ouvert (dorsal macOS).
			/// @copydetails NkICameraBackend::GetFormat
			NkPixelFormat GetFormat() const override {
				return NkPixelFormat::NK_PixelFormat_BGRA8;
			}

			/// @brief La cause du dernier échec, en clair (dorsal macOS).
			/// @copydetails NkICameraBackend::GetLastError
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
