// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkSyntheticCameraBackend.h : une caméra SANS caméra, pour les bancs, l'aperçu de l'éditeur et les émulateurs.

/**
 * @file NkSyntheticCameraBackend.h
 * @brief NkSyntheticCameraBackend : un dorsal qui filme une scène connue, avec un capteur simulé par la géométrie et
 *        une permission, des refus et des pannes réglables.
 * @ingroup CameraBackends
 *
 * Pour les bancs (jamais la vraie caméra d'une machine), l'aperçu de l'éditeur et les émulateurs sans caméra.
 * Elle filme une scène connue : quatre quartiers de couleur (haut gauche rouge, haut droite vert, bas gauche bleu,
 * bas droite jaune) et un disque noir au centre. Une image retournée, couchée ou étirée se voit tout de suite.
 *
 * Le capteur est simulé par la GÉOMÉTRIE (des axes qu'on tourne avec l'appareil), pas par la formule qui redresse
 * l'image dans NkPhotoCamera : sinon la même erreur des deux côtés se compenserait et le banc serait vert pour rien.
 */

#pragma once

#include "NKCamera/NKICameraBackend.h"

namespace nkentseu {

	/**
	 * @brief Une caméra simulée : scène connue, capteur simulé par la géométrie, permission et pannes réglables, compteurs lus par les bancs.
	 * @ingroup CameraBackends
	 */
	class NkSyntheticCameraBackend : public NKICameraBackend {
		public:
			/**
			 * @brief Ce que l'appareil simulé a, et ce qu'il refuse. Modifiable à tout moment.
			 * @ingroup CameraBackends
			 */
			struct Settings {
					bool hasBack = true; ///< l'appareil a une caméra au dos
					bool hasFront = true; ///< l'appareil a une caméra côté écran
					int32 backSensor = 90;	 ///< capteur arrière d'un téléphone courant
					int32 frontSensor = 270; ///< capteur avant d'un téléphone courant
					int32 displayRotation = 0; ///< rotation de l'écran rendue par GetDisplayRotation
					NkPixelFormat format = NkPixelFormat::NK_PIXEL_YUV420; ///< format des images livrées
					NkCameraPermission permission = NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED; ///< état de la permission
					/** Réponse du joueur simulé, donnée après `answerDelay` lectures de la permission. */
					NkCameraPermission answer = NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED;
					uint32 answerDelay = 2; ///< lectures de la permission avant la réponse
					NkCameraErrorCode openError = NkCameraErrorCode::NK_CAMERA_ERROR_NONE; ///< l'échec à simuler à l'ouverture
					bool silent = false; ///< s'ouvre, mais ne livre jamais d'image
					bool background = false; ///< l'application est passée derrière une autre
			};

			Settings settings; ///< le réglage en cours

			// ── Compteurs lus par les bancs ─────────────────────────────────────
			uint32 openCount = 0; ///< ouvertures du flux
			uint32 closeCount = 0; ///< fermetures du flux
			uint32 askCount = 0; ///< questions de permission posées

			/**
			 * @brief Dit si le flux est ouvert.
			 * @return vrai dans l'état NK_CAM_STATE_STREAMING
			 */
			bool IsOpen() const {
				return mState == NkCameraState::NK_CAM_STATE_STREAMING;
			}

			/**
			 * @brief Une autre application prend la caméra pendant qu'on filme.
			 */
			void Interrupt() {
				if (!IsOpen())
					return;
				mState = NkCameraState::NK_CAM_STATE_ERROR;
				mError = NkCameraErrorCode::NK_CAMERA_ERROR_INTERRUPTED;
				++closeCount;
			}

			bool Init() override {
				return true;
			}

			void Shutdown() override {
				StopStreaming();
			}

			NkVector<NkCameraDevice> EnumerateDevices() override {
				NkVector<NkCameraDevice> liste;
				if (settings.hasBack)
					Ajouter(liste, "synthetique-arriere", NkCameraFacing::NK_CAMERA_FACING_BACK, settings.backSensor);
				if (settings.hasFront)
					Ajouter(liste, "synthetique-avant", NkCameraFacing::NK_CAMERA_FACING_FRONT, settings.frontSensor);
				return liste;
			}

			void SetHotPlugCallback(NkCameraHotPlugCallback) override {
			}

			bool StartStreaming(const NkCameraConfig &config) override {
				StopStreaming();
				mError = settings.openError;
				if (settings.permission != NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED)
					mError = NkCameraErrorCode::NK_CAMERA_ERROR_PERMISSION;
				const NkVector<NkCameraDevice> liste = EnumerateDevices();
				if (mError == NkCameraErrorCode::NK_CAMERA_ERROR_NONE && config.deviceIndex >= liste.Size())
					mError = NkCameraErrorCode::NK_CAMERA_ERROR_NO_DEVICE;
				if (mError != NkCameraErrorCode::NK_CAMERA_ERROR_NONE) {
					mState = NkCameraState::NK_CAM_STATE_ERROR;
					return false;
				}
				mDevice = liste[config.deviceIndex];
				const int32 mode = NkCameraChooseMode(mDevice.modes, config.width, config.height);
				mWidth = mDevice.modes[usize(mode)].width;
				mHeight = mDevice.modes[usize(mode)].height;
				mFPS = config.fps;
				mFrameIndex = 0;
				mState = NkCameraState::NK_CAM_STATE_STREAMING;
				++openCount;
				return true;
			}

			void StopStreaming() override {
				if (IsOpen())
					++closeCount;
				mState = NkCameraState::NK_CAM_STATE_CLOSED;
			}

			NkCameraState GetState() const override {
				return mState;
			}

			void SetFrameCallback(NkFrameCallback cb) override {
				mFrameCb = traits::NkMove(cb);
			}

			bool GetLastFrame(NkCameraFrame &out) override {
				if (!IsOpen() || settings.silent)
					return false;
				Filmer(out);
				if (mFrameCb)
					mFrameCb(out);
				return true;
			}

			bool CapturePhoto(NkPhotoCaptureResult &r) override {
				r.success = GetLastFrame(r.frame);
				r.errorMsg = r.success ? "" : "Aucune image";
				return r.success;
			}

			bool CapturePhotoToFile(const NkString &) override {
				return false;
			}

			bool StartVideoRecord(const NkVideoRecordConfig &) override {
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
				return mWidth;
			}

			uint32 GetHeight() const override {
				return mHeight;
			}

			uint32 GetFPS() const override {
				return mFPS;
			}

			NkPixelFormat GetFormat() const override {
				return settings.format;
			}

			NkString GetLastError() const override {
				return mError == NkCameraErrorCode::NK_CAMERA_ERROR_NONE ? "" : "Refus simule par la camera synthetique";
			}

			NkCameraPermission GetPermission() override {
				if (settings.permission == NkCameraPermission::NK_CAMERA_PERMISSION_PENDING) {
					if (mAttente == 0)
						settings.permission = settings.answer;
					else
						--mAttente;
				}
				return settings.permission;
			}

			bool RequestPermission() override {
				++askCount;
				mAttente = settings.answerDelay;
				settings.permission = NkCameraPermission::NK_CAMERA_PERMISSION_PENDING;
				return true;
			}

			NkCameraErrorCode GetErrorCode() const override {
				return mError;
			}

			int32 GetDisplayRotation() override {
				return settings.displayRotation;
			}

			bool IsAppInBackground() override {
				return settings.background;
			}

			/**
			 * @brief Couleur de la scène. X vers la droite, Y vers le HAUT, pour qui regarde dans le même sens que la caméra.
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
				const bool droite = x > 0.f;
				const bool haut = y > 0.f;
				r = haut ? (droite ? 40 : 200) : (droite ? 220 : 40);
				g = haut ? (droite ? 180 : 40) : (droite ? 200 : 70);
				b = haut ? (droite ? 60 : 40) : (droite ? 50 : 200);
			}

		private:
			void Ajouter(NkVector<NkCameraDevice> &liste, const char *id, NkCameraFacing facing, int32 capteur) {
				NkCameraDevice d;
				d.index = uint32(liste.Size());
				d.id = id;
				d.name = id;
				d.facing = facing;
				d.sensorOrientation = capteur;
				// Le plus grand d'abord, comme les vrais téléphones.
				const uint32 tailles[4][2] = {{4000, 3000}, {1920, 1080}, {1280, 720}, {640, 480}};
				for (const auto &t : tailles) {
					NkCameraDevice::Mode m;
					m.width = t[0];
					m.height = t[1];
					m.format = settings.format;
					d.modes.PushBack(m);
				}
				liste.PushBack(traits::NkMove(d));
			}

			// Tourne un axe de `quarts` quarts de tour dans le sens inverse des aiguilles.
			static void Tourner(int32 quarts, float32 &x, float32 &y) {
				for (int32 i = ((quarts % 4) + 4) % 4; i > 0; --i) {
					const float32 ancien = x;
					x = -y;
					y = ancien;
				}
			}

			void Filmer(NkCameraFrame &out) {
				out = NkCameraFrame{};
				out.width = mWidth;
				out.height = mHeight;
				out.format = settings.format;
				out.range = NkColorRange::NK_COLOR_RANGE_FULL;
				out.frameIndex = ++mFrameIndex;
				// Les axes du capteur dans la scène. Tenue naturelle : le haut du capteur penche à droite de son
				// inclinaison. Puis le joueur tourne l'appareil : vu de la caméra arrière il tourne dans le sens
				// inverse des aiguilles ; la caméra avant, qui regarde le joueur, le voit tourner dans l'autre sens.
				float32 hx = 0.f, hy = 1.f, dx = 1.f, dy = 0.f;
				const int32 inclinaison = -mDevice.sensorOrientation / 90;
				const int32 tenue = settings.displayRotation / 90;
				const int32 total = inclinaison + (mDevice.facing == NkCameraFacing::NK_CAMERA_FACING_FRONT ? -tenue : tenue);
				Tourner(total, hx, hy);
				Tourner(total, dx, dy);
				const float32 demi = float32(mWidth < mHeight ? mWidth : mHeight) * 0.5f;
				const usize pixels = usize(mWidth) * usize(mHeight);
				const bool rgba = settings.format == NkPixelFormat::NK_PIXEL_RGBA8;
				const bool nv12 = settings.format == NkPixelFormat::NK_PIXEL_NV12;
				const usize demiLargeur = mWidth / 2;
				const usize chroma = demiLargeur * (mHeight / 2);
				out.stride = rgba ? mWidth * 4 : mWidth;
				out.data.Resize(rgba ? pixels * 4 : pixels + 2 * chroma);
				uint8 *d = out.data.Data();
				for (uint32 y = 0; y < mHeight; ++y) {
					const float32 py = (float32(mHeight) * 0.5f - float32(y) - 0.5f) / demi;
					for (uint32 x = 0; x < mWidth; ++x) {
						const float32 px = (float32(x) + 0.5f - float32(mWidth) * 0.5f) / demi;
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
						if ((x & 1) != 0 || (y & 1) != 0 || x / 2 >= demiLargeur || y / 2 >= mHeight / 2)
							continue;
						const uint8 u = uint8(128.f + 0.564f * (float32(b) - l) + 0.5f);
						const uint8 v = uint8(128.f + 0.713f * (float32(r) - l) + 0.5f);
						const usize c = usize(y / 2) * demiLargeur + x / 2;
						if (nv12) {
							d[pixels + c * 2] = u;
							d[pixels + c * 2 + 1] = v;
						}
						else {
							d[pixels + c] = u;
							d[pixels + chroma + c] = v;
						}
					}
				}
			}

			NkCameraState mState = NkCameraState::NK_CAM_STATE_CLOSED;
			NkCameraErrorCode mError = NkCameraErrorCode::NK_CAMERA_ERROR_NONE;
			NkCameraDevice mDevice;
			NkFrameCallback mFrameCb;
			uint32 mWidth = 0;
			uint32 mHeight = 0;
			uint32 mFPS = 30;
			uint32 mFrameIndex = 0;
			uint32 mAttente = 0;
	};

} // namespace nkentseu
