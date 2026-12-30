/**
 * @file NkNoopCameraBackend.h
 * @brief NkNoopCameraBackend : aucune caméra listée, un flux « ouvert » qui ne livre aucune image ; photo et
 *        enregistrement échouent.
 * @details Le dorsal vide, pour les serveurs, les bancs et les plateformes sans caméra.
 * @defgroup CameraBackends Dorsaux de plateforme
 * @ingroup NKCamera
 *
 *          Un dorsal par plateforme, dans src/NKCamera/Backend/ ; NkCameraSystem choisit le sien à la compilation
 *          (NkCameraBackend).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKNOOPCAMERABACKEND_H__
#define __NKENTSEU_NKCAMERA_NKNOOPCAMERABACKEND_H__
#include "NKCamera/NkICameraBackend.h"

namespace nkentseu {
	/**
	 * @class NkNoopCameraBackend
	 * @brief Le dorsal vide : Init réussit, la liste des caméras est vide, StartStreaming réussit sans jamais livrer
	 * d'image, photo et enregistrement échouent.
	 * @ingroup CameraBackends
	 */
	class NkNoopCameraBackend : public NkICameraBackend {
		public:
			/// @brief Prépare le dorsal (bibliothèques et services de la plateforme) (dorsal sans caméra).
			/// @copydetails NkICameraBackend::Init
			bool Init() override {
				return true;
			}

			/// @brief Libère tout ce que le dorsal a pris ; la caméra est fermée (dorsal sans caméra).
			/// @copydetails NkICameraBackend::Shutdown
			void Shutdown() override {
			}

			/// @brief Liste toutes les caméras disponibles (dorsal sans caméra).
			/// @copydetails NkICameraBackend::EnumerateDevices
			NkVector<NkCameraDevice> EnumerateDevices() override {
				return {};
			}

			/// @brief Callback hot-plug (brancher/débrancher une webcam USB) (dorsal sans caméra).
			/// @copydetails NkICameraBackend::SetHotPlugCallback
			void SetHotPlugCallback(NkCameraHotPlugCallback) override {
			}

			/// @brief Ouvre la caméra choisie par `config.deviceIndex` et démarre le flux d'images (dorsal sans
			///        caméra).
			/// @copydetails NkICameraBackend::StartStreaming
			bool StartStreaming(const NkCameraConfig &) override {
				mState = NkCameraState::NK_CameraState_Streaming;
				return true;
			}

			/// @brief Arrête le flux et ferme la caméra (dorsal sans caméra).
			/// @copydetails NkICameraBackend::StopStreaming
			void StopStreaming() override {
				mState = NkCameraState::NK_CameraState_Closed;
			}

			/// @brief L'état courant de la caméra (dorsal sans caméra).
			/// @copydetails NkICameraBackend::GetState
			NkCameraState GetState() const override {
				return mState;
			}

			/// @brief Pose la fonction appelée pour chaque image livrée (dorsal sans caméra).
			/// @copydetails NkICameraBackend::SetFrameCallback
			void SetFrameCallback(NkFrameCallback) override {
			}

			/// @brief Copie la dernière image reçue (dorsal sans caméra).
			/// @copydetails NkICameraBackend::GetLastFrame
			bool GetLastFrame(NkCameraFrame &) override {
				return false;
			}

			/// @brief Prend une photo (dorsal sans caméra).
			/// @copydetails NkICameraBackend::CapturePhoto
			bool CapturePhoto(NkPhotoCaptureResult &r) override {
				r.success = false;
				r.errorMsg = "Noop";
				return false;
			}

			/// @brief Prend une photo et l'écrit dans un fichier (dorsal sans caméra).
			/// @copydetails NkICameraBackend::CapturePhotoToFile
			bool CapturePhotoToFile(const NkString &) override {
				return false;
			}

			/// @brief Démarre l'enregistrement d'une vidéo (dorsal sans caméra).
			/// @copydetails NkICameraBackend::StartVideoRecord
			bool StartVideoRecord(const NkVideoRecordConfig &cfg) override {
				if (cfg.mode == NkVideoRecordConfig::Mode::NK_Mode_Image_Sequence_Only)
					mLastError = "IMAGE_SEQUENCE_ONLY mode is not implemented on NOOP backend";
				else
					mLastError = "Noop camera backend cannot record";
				return false;
			}

			/// @brief Arrête l'enregistrement et termine le fichier (dorsal sans caméra).
			/// @copydetails NkICameraBackend::StopVideoRecord
			void StopVideoRecord() override {
			}

			/// @brief Dit si un enregistrement est en cours (dorsal sans caméra).
			/// @copydetails NkICameraBackend::IsRecording
			bool IsRecording() const override {
				return false;
			}

			/// @brief La durée de l'enregistrement en cours (dorsal sans caméra).
			/// @copydetails NkICameraBackend::GetRecordingDurationSeconds
			float GetRecordingDurationSeconds() const override {
				return 0.f;
			}

			/// @brief La largeur des images du flux ouvert (dorsal sans caméra).
			/// @copydetails NkICameraBackend::GetWidth
			uint32 GetWidth() const override {
				return 0;
			}

			/// @brief La hauteur des images du flux ouvert (dorsal sans caméra).
			/// @copydetails NkICameraBackend::GetHeight
			uint32 GetHeight() const override {
				return 0;
			}

			/// @brief La cadence du flux ouvert (dorsal sans caméra).
			/// @copydetails NkICameraBackend::GetFPS
			uint32 GetFPS() const override {
				return 0;
			}

			/// @brief Le format des pixels livrés par le flux ouvert (dorsal sans caméra).
			/// @copydetails NkICameraBackend::GetFormat
			NkPixelFormat GetFormat() const override {
				return NkPixelFormat::NK_PixelFormat_Unknown;
			}

			/// @brief La cause du dernier échec, en clair (dorsal sans caméra).
			/// @copydetails NkICameraBackend::GetLastError
			NkString GetLastError() const override {
				return mLastError.Empty() ? "Noop camera — no hardware" : mLastError;
			}

		private:
			NkCameraState mState = NkCameraState::NK_CameraState_Closed;
			NkString mLastError;
	};
} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKNOOPCAMERABACKEND_H__
