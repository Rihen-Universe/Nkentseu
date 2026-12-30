/**
 * @file NkSyntheticCameraBackend.h
 * @brief NkSyntheticCameraBackend : un dorsal qui filme une scène connue, avec un capteur simulé par la géométrie et
 *        une permission, des refus et des pannes réglables.
 * @details Une caméra SANS caméra, pour les bancs, l'aperçu de l'éditeur et les émulateurs.
 * @ingroup CameraBackends
 *
 *          Pour les bancs (jamais la vraie caméra d'une machine), l'aperçu de l'éditeur et les émulateurs sans caméra.
 *          Elle filme une scène connue : quatre quartiers de couleur (haut gauche rouge, haut droite vert, bas gauche bleu,
 *          bas droite jaune) et un disque noir au centre. Une image retournée, couchée ou étirée se voit tout de suite.
 *
 *          Le capteur est simulé par la GÉOMÉTRIE (des axes qu'on tourne avec l'appareil), pas par la formule qui redresse
 *          l'image dans NkPhotoCamera : sinon la même erreur des deux côtés se compenserait et le banc serait vert pour rien.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKSYNTHETICCAMERABACKEND_H__
#define __NKENTSEU_NKCAMERA_NKSYNTHETICCAMERABACKEND_H__

#include "NKCamera/NkICameraBackend.h"

namespace nkentseu {

	/**
	 * @class NkSyntheticCameraBackend
	 * @brief Une caméra simulée : scène connue, capteur simulé par la géométrie, permission et pannes réglables,
	 * compteurs lus par les bancs.
	 * @ingroup CameraBackends
	 */
	class NkSyntheticCameraBackend : public NkICameraBackend {
		public:
			/**
			 * @struct Settings
			 * @brief Ce que l'appareil simulé a, et ce qu'il refuse. Modifiable à tout moment.
			 * @ingroup CameraBackends
			 */
			struct Settings {
					bool hasBack = true;	   ///< l'appareil a une caméra au dos
					bool hasFront = true;	   ///< l'appareil a une caméra côté écran
					int32 backSensor = 90;	   ///< capteur arrière d'un téléphone courant
					int32 frontSensor = 270;   ///< capteur avant d'un téléphone courant
					int32 displayRotation = 0; ///< rotation de l'écran rendue par GetDisplayRotation
					NkPixelFormat format = NkPixelFormat::NK_PixelFormat_YUV420; ///< format des images livrées
					NkCameraPermission permission =
						NkCameraPermission::NK_CameraPermission_Granted; ///< état de la permission
					/** @brief Réponse du joueur simulé, donnée après `answerDelay` lectures de la permission. */
					NkCameraPermission answer = NkCameraPermission::NK_CameraPermission_Granted;
					uint32 answerDelay = 2; ///< lectures de la permission avant la réponse
					NkCameraErrorCode openError =
						NkCameraErrorCode::NK_CameraErrorCode_None; ///< l'échec à simuler à l'ouverture
					bool silent = false;							///< s'ouvre, mais ne livre jamais d'image
					bool background = false;						///< l'application est passée derrière une autre
			};

			Settings settings; ///< le réglage en cours

			// ── Compteurs lus par les bancs ─────────────────────────────────────
			uint32 openCount = 0;  ///< ouvertures du flux
			uint32 closeCount = 0; ///< fermetures du flux
			uint32 askCount = 0;   ///< questions de permission posées

			/**
			 * @fn IsOpen
			 * @brief Dit si le flux est ouvert.
			 * @return vrai dans l'état NK_CameraState_Streaming
			 */
			bool IsOpen() const {
				return mState == NkCameraState::NK_CameraState_Streaming;
			}

			/**
			 * @fn Interrupt
			 * @brief Une autre application prend la caméra pendant qu'on filme.
			 */
			void Interrupt() {
				if (!IsOpen())
					return;
				mState = NkCameraState::NK_CameraState_Error;
				mError = NkCameraErrorCode::NK_CameraErrorCode_Interrupted;
				++closeCount;
			}

			/// @brief Prépare le dorsal (bibliothèques et services de la plateforme) (dorsal synthétique).
			/// @copydetails NkICameraBackend::Init
			bool Init() override {
				return true;
			}

			/// @brief Libère tout ce que le dorsal a pris ; la caméra est fermée (dorsal synthétique).
			/// @copydetails NkICameraBackend::Shutdown
			void Shutdown() override {
				StopStreaming();
			}

			/// @brief Liste toutes les caméras disponibles (dorsal synthétique).
			/// @copydetails NkICameraBackend::EnumerateDevices
			NkVector<NkCameraDevice> EnumerateDevices() override {
				NkVector<NkCameraDevice> list;
				if (settings.hasBack)
					AddDevice(list, "synthetique-arriere", NkCameraFacing::NK_CameraFacing_Back, settings.backSensor);
				if (settings.hasFront)
					AddDevice(list, "synthetique-avant", NkCameraFacing::NK_CameraFacing_Front, settings.frontSensor);
				return list;
			}

			/// @brief Callback hot-plug (brancher/débrancher une webcam USB) (dorsal synthétique).
			/// @copydetails NkICameraBackend::SetHotPlugCallback
			void SetHotPlugCallback(NkCameraHotPlugCallback) override {
			}

			/// @brief Ouvre la caméra choisie par `config.deviceIndex` et démarre le flux d'images (dorsal
			///        synthétique).
			/// @copydetails NkICameraBackend::StartStreaming
			bool StartStreaming(const NkCameraConfig &config) override {
				StopStreaming();
				mError = settings.openError;
				if (settings.permission != NkCameraPermission::NK_CameraPermission_Granted)
					mError = NkCameraErrorCode::NK_CameraErrorCode_Permission;
				const NkVector<NkCameraDevice> list = EnumerateDevices();
				if (mError == NkCameraErrorCode::NK_CameraErrorCode_None && config.deviceIndex >= list.Size())
					mError = NkCameraErrorCode::NK_CameraErrorCode_No_Device;
				if (mError != NkCameraErrorCode::NK_CameraErrorCode_None) {
					mState = NkCameraState::NK_CameraState_Error;
					return false;
				}
				mDevice = list[config.deviceIndex];
				const int32 mode = NkCameraChooseMode(mDevice.modes, config.width, config.height);
				mWidth = mDevice.modes[usize(mode)].width;
				mHeight = mDevice.modes[usize(mode)].height;
				mFPS = config.fps;
				mFrameIndex = 0;
				mState = NkCameraState::NK_CameraState_Streaming;
				++openCount;
				return true;
			}

			/// @brief Arrête le flux et ferme la caméra (dorsal synthétique).
			/// @copydetails NkICameraBackend::StopStreaming
			void StopStreaming() override {
				if (IsOpen())
					++closeCount;
				mState = NkCameraState::NK_CameraState_Closed;
			}

			/// @brief L'état courant de la caméra (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetState
			NkCameraState GetState() const override {
				return mState;
			}

			/// @brief Pose la fonction appelée pour chaque image livrée (dorsal synthétique).
			/// @copydetails NkICameraBackend::SetFrameCallback
			void SetFrameCallback(NkFrameCallback cb) override {
				mFrameCb = traits::NkMove(cb);
			}

			/// @brief Copie la dernière image reçue (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetLastFrame
			bool GetLastFrame(NkCameraFrame &out) override {
				if (!IsOpen() || settings.silent)
					return false;
				Shoot(out);
				if (mFrameCb)
					mFrameCb(out);
				return true;
			}

			/// @brief Prend une photo (dorsal synthétique).
			/// @copydetails NkICameraBackend::CapturePhoto
			bool CapturePhoto(NkPhotoCaptureResult &r) override {
				r.success = GetLastFrame(r.frame);
				r.errorMsg = r.success ? "" : "Aucune image";
				return r.success;
			}

			/// @brief Prend une photo et l'écrit dans un fichier (dorsal synthétique).
			/// @copydetails NkICameraBackend::CapturePhotoToFile
			bool CapturePhotoToFile(const NkString &) override {
				return false;
			}

			/// @brief Démarre l'enregistrement d'une vidéo (dorsal synthétique).
			/// @copydetails NkICameraBackend::StartVideoRecord
			bool StartVideoRecord(const NkVideoRecordConfig &) override {
				return false;
			}

			/// @brief Arrête l'enregistrement et termine le fichier (dorsal synthétique).
			/// @copydetails NkICameraBackend::StopVideoRecord
			void StopVideoRecord() override {
			}

			/// @brief Dit si un enregistrement est en cours (dorsal synthétique).
			/// @copydetails NkICameraBackend::IsRecording
			bool IsRecording() const override {
				return false;
			}

			/// @brief La durée de l'enregistrement en cours (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetRecordingDurationSeconds
			float GetRecordingDurationSeconds() const override {
				return 0.f;
			}

			/// @brief La largeur des images du flux ouvert (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetWidth
			uint32 GetWidth() const override {
				return mWidth;
			}

			/// @brief La hauteur des images du flux ouvert (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetHeight
			uint32 GetHeight() const override {
				return mHeight;
			}

			/// @brief La cadence du flux ouvert (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetFPS
			uint32 GetFPS() const override {
				return mFPS;
			}

			/// @brief Le format des pixels livrés par le flux ouvert (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetFormat
			NkPixelFormat GetFormat() const override {
				return settings.format;
			}

			/// @brief La cause du dernier échec, en clair (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetLastError
			NkString GetLastError() const override {
				return mError == NkCameraErrorCode::NK_CameraErrorCode_None ? ""
																			: "Refus simule par la camera synthetique";
			}

			/// @brief L'état de la permission d'utiliser la caméra (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetPermission
			NkCameraPermission GetPermission() override {
				if (settings.permission == NkCameraPermission::NK_CameraPermission_Pending) {
					if (mWaiting == 0)
						settings.permission = settings.answer;
					else
						--mWaiting;
				}
				return settings.permission;
			}

			/// @brief Pose la question au joueur, AU MOMENT de s'en servir. Rend tout de suite : la réponse se lit
			///        ensuite par GetPermission() (dorsal synthétique).
			/// @copydetails NkICameraBackend::RequestPermission
			bool RequestPermission() override {
				++askCount;
				mWaiting = settings.answerDelay;
				settings.permission = NkCameraPermission::NK_CameraPermission_Pending;
				return true;
			}

			/// @brief La cause du dernier échec, en code (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetErrorCode
			NkCameraErrorCode GetErrorCode() const override {
				return mError;
			}

			/// @brief Rotation du DESSIN à l'écran par rapport à la position naturelle de l'appareil (0, 90, 180, 270),
			///        au sens de Display.getRotation d'Android : l'opposé de la rotation physique (dorsal synthétique).
			/// @copydetails NkICameraBackend::GetDisplayRotation
			int32 GetDisplayRotation() override {
				return settings.displayRotation;
			}

			/// @brief Vrai quand le système a mis l'application derrière une autre. NkPhotoCamera ferme alors la caméra
			///        d'elle-même, même si le jeu oublie OnPause() (dorsal synthétique).
			/// @copydetails NkICameraBackend::IsAppInBackground
			bool IsAppInBackground() override {
				return settings.background;
			}

			/**
			 * @fn SceneColor
			 * @brief Couleur de la scène. X vers la droite, Y vers le HAUT, pour qui regarde dans le même sens que la
			 * caméra.
			 * @param x l'abscisse dans la scène, le centre en 0 (le disque noir a pour rayon 0,3)
			 * @param y l'ordonnée dans la scène, vers le haut
			 * @param r reçoit le rouge
			 * @param g reçoit le vert
			 * @param b reçoit le bleu
			 */
			static void SceneColor(float32 x, float32 y, uint8 &r, uint8 &g, uint8 &b) {
				if (x * x + y * y < 0.09f) {
					r = g = b = 10;
					return;
				}
				const bool right = x > 0.f;
				const bool up = y > 0.f;
				r = up ? (right ? 40 : 200) : (right ? 220 : 40);
				g = up ? (right ? 180 : 40) : (right ? 200 : 70);
				b = up ? (right ? 60 : 40) : (right ? 50 : 200);
			}

		private:
			void AddDevice(NkVector<NkCameraDevice> &list, const char *id, NkCameraFacing facing, int32 sensor) {
				NkCameraDevice d;
				d.index = uint32(list.Size());
				d.id = id;
				d.name = id;
				d.facing = facing;
				d.sensorOrientation = sensor;
				// Le plus grand d'abord, comme les vrais téléphones.
				const uint32 sizes[4][2] = {{4000, 3000}, {1920, 1080}, {1280, 720}, {640, 480}};
				for (const auto &t : sizes) {
					NkCameraDevice::Mode m;
					m.width = t[0];
					m.height = t[1];
					m.format = settings.format;
					d.modes.PushBack(m);
				}
				list.PushBack(traits::NkMove(d));
			}

			// Tourne un axe de `quarts` quarts de tour dans le sens inverse des aiguilles.
			static void Rotate(int32 quarters, float32 &x, float32 &y) {
				for (int32 i = ((quarters % 4) + 4) % 4; i > 0; --i) {
					const float32 previous = x;
					x = -y;
					y = previous;
				}
			}

			void Shoot(NkCameraFrame &out) {
				out = NkCameraFrame{};
				out.width = mWidth;
				out.height = mHeight;
				out.format = settings.format;
				out.range = NkColorRange::NK_ColorRange_Full;
				out.frameIndex = ++mFrameIndex;
				// Les axes du capteur dans la scène. Tenue naturelle : le haut du capteur penche à droite de son
				// inclinaison. Puis le joueur tourne l'appareil : vu de la caméra arrière il tourne dans le sens
				// inverse des aiguilles ; la caméra avant, qui regarde le joueur, le voit tourner dans l'autre sens.
				float32 hx = 0.f, hy = 1.f, dx = 1.f, dy = 0.f;
				const int32 tilt = -mDevice.sensorOrientation / 90;
				const int32 grip = settings.displayRotation / 90;
				const int32 total = tilt + (mDevice.facing == NkCameraFacing::NK_CameraFacing_Front ? -grip : grip);
				Rotate(total, hx, hy);
				Rotate(total, dx, dy);
				const float32 half = float32(mWidth < mHeight ? mWidth : mHeight) * 0.5f;
				const usize pixels = usize(mWidth) * usize(mHeight);
				const bool rgba = settings.format == NkPixelFormat::NK_PixelFormat_RGBA8;
				const bool nv12 = settings.format == NkPixelFormat::NK_PixelFormat_NV12;
				const usize halfWidth = mWidth / 2;
				const usize chroma = halfWidth * (mHeight / 2);
				out.stride = rgba ? mWidth * 4 : mWidth;
				out.data.Resize(rgba ? pixels * 4 : pixels + 2 * chroma);
				uint8 *d = out.data.Data();
				for (uint32 y = 0; y < mHeight; ++y) {
					const float32 py = (float32(mHeight) * 0.5f - float32(y) - 0.5f) / half;
					for (uint32 x = 0; x < mWidth; ++x) {
						const float32 px = (float32(x) + 0.5f - float32(mWidth) * 0.5f) / half;
						uint8 r, g, b;
						SceneColor(dx * px + hx * py, dy * px + hy * py, r, g, b);
						if (rgba) {
							uint8 *p = d + (usize(y) * mWidth + x) * 4;
							p[0] = r;
							p[1] = g;
							p[2] = b;
							p[3] = 255;
							continue;
						}
						const float32 l = 0.299f * r + 0.587f * g + 0.114f * b;
						d[usize(y) * mWidth + x] = uint8(l + 0.5f);
						if ((x & 1) != 0 || (y & 1) != 0 || x / 2 >= halfWidth || y / 2 >= mHeight / 2)
							continue;
						const uint8 u = uint8(128.f + 0.564f * (float32(b) - l) + 0.5f);
						const uint8 v = uint8(128.f + 0.713f * (float32(r) - l) + 0.5f);
						const usize c = usize(y / 2) * halfWidth + x / 2;
						if (nv12) {
							d[pixels + c * 2] = u;
							d[pixels + c * 2 + 1] = v;
						} else {
							d[pixels + c] = u;
							d[pixels + chroma + c] = v;
						}
					}
				}
			}

			NkCameraState mState = NkCameraState::NK_CameraState_Closed;
			NkCameraErrorCode mError = NkCameraErrorCode::NK_CameraErrorCode_None;
			NkCameraDevice mDevice;
			NkFrameCallback mFrameCb;
			uint32 mWidth = 0;
			uint32 mHeight = 0;
			uint32 mFPS = 30;
			uint32 mFrameIndex = 0;
			uint32 mWaiting = 0;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKSYNTHETICCAMERABACKEND_H__
