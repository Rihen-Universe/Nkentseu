// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NKICameraBackend.h — Contrat backend de capture caméra physique
// Convention : préfixe `NKI` pour les interfaces moteur (NK + I).
// =============================================================================

#include "NkCameraTypes.h"

namespace nkentseu {

	class NKICameraBackend {
		public:
			virtual ~NKICameraBackend() = default;

			// -----------------------------------------------------------------------
			// Cycle de vie
			// -----------------------------------------------------------------------
			virtual bool Init() = 0;
			virtual void Shutdown() = 0;

			// -----------------------------------------------------------------------
			// Énumération — retourne TOUS les périphériques disponibles
			// -----------------------------------------------------------------------
			virtual NkVector<NkCameraDevice> EnumerateDevices() = 0;

			/// Callback hot-plug (brancher/débrancher une webcam USB)
			virtual void SetHotPlugCallback(NkCameraHotPlugCallback cb) = 0;

			// -----------------------------------------------------------------------
			// Session — ouvrir LE périphérique identifié par config.deviceIndex
			// -----------------------------------------------------------------------
			virtual bool StartStreaming(const NkCameraConfig &config) = 0;
			virtual void StopStreaming() = 0;
			virtual NkCameraState GetState() const = 0;

			virtual void SetFrameCallback(NkFrameCallback cb) = 0;
			virtual bool GetLastFrame(NkCameraFrame &outFrame) = 0;

			// -----------------------------------------------------------------------
			// Capture photo
			// -----------------------------------------------------------------------
			virtual bool CapturePhoto(NkPhotoCaptureResult &out) = 0;
			virtual bool CapturePhotoToFile(const NkString &path) = 0;

			// -----------------------------------------------------------------------
			// Enregistrement vidéo
			// -----------------------------------------------------------------------
			virtual bool StartVideoRecord(const NkVideoRecordConfig &config) = 0;
			virtual void StopVideoRecord() = 0;
			virtual bool IsRecording() const = 0;
			virtual float GetRecordingDurationSeconds() const = 0;

			// -----------------------------------------------------------------------
			// Contrôles (implémentation optionnelle — retourne false si non supporté)
			// -----------------------------------------------------------------------
			virtual bool SetAutoFocus(bool e) {
				(void)e;
				return false;
			}

			virtual bool SetAutoExposure(bool e) {
				(void)e;
				return false;
			}

			virtual bool SetAutoWhiteBalance(bool e) {
				(void)e;
				return false;
			}

			virtual bool SetZoom(float level) {
				(void)level;
				return false;
			}

			virtual bool SetFlash(bool e) {
				(void)e;
				return false;
			}

			virtual bool SetTorch(bool e) {
				(void)e;
				return false;
			}

			virtual bool SetFocusPoint(float x, float y) {
				(void)x;
				(void)y;
				return false;
			}

			// -----------------------------------------------------------------------
			// Informations session
			// -----------------------------------------------------------------------
			virtual uint32 GetWidth() const = 0;
			virtual uint32 GetHeight() const = 0;
			virtual uint32 GetFPS() const = 0;
			virtual NkPixelFormat GetFormat() const = 0;
			virtual NkString GetLastError() const = 0;

			// -----------------------------------------------------------------------
			// Permission, code d'erreur et rotation (15/12/2026, unkeny-photo-1) : facultatifs, les valeurs par
			// défaut sont celles d'un ordinateur sans permission ni rotation d'écran.
			// -----------------------------------------------------------------------
			virtual NkCameraPermission GetPermission() {
				return NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED;
			}

			/// Pose la question au joueur, AU MOMENT de s'en servir. Rend tout de suite : la réponse se lit ensuite
			/// par GetPermission().
			virtual bool RequestPermission() {
				return false;
			}

			virtual NkCameraErrorCode GetErrorCode() const {
				return GetState() == NkCameraState::NK_CAM_STATE_ERROR ? NkCameraErrorCode::NK_CAMERA_ERROR_INTERNAL
																	   : NkCameraErrorCode::NK_CAMERA_ERROR_NONE;
			}

			/// Rotation du DESSIN à l'écran par rapport à la position naturelle de l'appareil (0, 90, 180, 270), au
			/// sens de Display.getRotation d'Android : l'opposé de la rotation physique.
			virtual int32 GetDisplayRotation() {
				return 0;
			}

			/// Vrai quand le système a mis l'application derrière une autre. NkPhotoCamera ferme alors la caméra
			/// d'elle-même, même si le jeu oublie OnPause().
			virtual bool IsAppInBackground() {
				return false;
			}

			// -----------------------------------------------------------------------
			// Orientation IMU (optionnel — mobile/XR uniquement)
			// -----------------------------------------------------------------------
			virtual bool GetOrientation(NkCameraOrientation &out) {
				(void)out;
				return false;
			}
	};

} // namespace nkentseu
