// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkNoopCameraBackend.h
// =============================================================================
// Description :
//   Le dorsal vide, pour les serveurs, les bancs et les plateformes sans caméra.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkNoopCameraBackend.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkNoopCameraBackend : aucune caméra listée, un flux « ouvert » qui ne livre aucune image ; photo et
 * enregistrement échouent.
 * @defgroup CameraBackends Dorsaux de plateforme
 * @ingroup NKCamera
 *
 * Un dorsal par plateforme, dans src/NKCamera/Backend/ ; NkCameraSystem choisit le sien à la compilation
 * (NkCameraBackend).
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKNOOPCAMERABACKEND_H__
#define __NKENTSEU_NKCAMERA_NKNOOPCAMERABACKEND_H__
#include "NKCamera/NKICameraBackend.h"

namespace nkentseu {
	/**
	 * @class NkNoopCameraBackend
	 * @brief Le dorsal vide : Init réussit, la liste des caméras est vide, StartStreaming réussit sans jamais livrer
	 * d'image, photo et enregistrement échouent.
	 * @ingroup CameraBackends
	 */
	class NkNoopCameraBackend : public NKICameraBackend {
		public:
			bool Init() override {
				return true;
			}

			void Shutdown() override {
			}

			NkVector<NkCameraDevice> EnumerateDevices() override {
				return {};
			}

			void SetHotPlugCallback(NkCameraHotPlugCallback) override {
			}

			bool StartStreaming(const NkCameraConfig &) override {
				mState = NkCameraState::NK_CameraState_Streaming;
				return true;
			}

			void StopStreaming() override {
				mState = NkCameraState::NK_CameraState_Closed;
			}

			NkCameraState GetState() const override {
				return mState;
			}

			void SetFrameCallback(NkFrameCallback) override {
			}

			bool GetLastFrame(NkCameraFrame &) override {
				return false;
			}

			bool CapturePhoto(NkPhotoCaptureResult &r) override {
				r.success = false;
				r.errorMsg = "Noop";
				return false;
			}

			bool CapturePhotoToFile(const NkString &) override {
				return false;
			}

			bool StartVideoRecord(const NkVideoRecordConfig &cfg) override {
				if (cfg.mode == NkVideoRecordConfig::Mode::NK_Mode_Image_Sequence_Only)
					mLastError = "IMAGE_SEQUENCE_ONLY mode is not implemented on NOOP backend";
				else
					mLastError = "Noop camera backend cannot record";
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
				return 0;
			}

			uint32 GetHeight() const override {
				return 0;
			}

			uint32 GetFPS() const override {
				return 0;
			}

			NkPixelFormat GetFormat() const override {
				return NkPixelFormat::NK_PixelFormat_Unknown;
			}

			NkString GetLastError() const override {
				return mLastError.Empty() ? "Noop camera — no hardware" : mLastError;
			}

		private:
			NkCameraState mState = NkCameraState::NK_CameraState_Closed;
			NkString mLastError;
	};
} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKNOOPCAMERABACKEND_H__
