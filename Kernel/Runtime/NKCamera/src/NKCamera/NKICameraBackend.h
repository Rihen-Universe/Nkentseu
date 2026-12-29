// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NKICameraBackend.h
// =============================================================================
// Description :
//   Le contrat qu'un dorsal de plateforme remplit pour la capture caméra.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NKICameraBackend.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'interface NKICameraBackend : énumérer, ouvrir un flux, livrer des images, prendre une photo, enregistrer,
 *        et, en option, les réglages, la permission et l'orientation.
 * @defgroup CameraBackend Contrat d'un dorsal de caméra
 * @ingroup NKCamera
 *
 * Convention : préfixe `NKI` pour les interfaces moteur (NK + I). Un dorsal par plateforme
 * (src/NKCamera/Backend/), choisi par NkCameraSystem.
 *
 * @note Le détail : Docs/reference/fr/NKCamera/NkCameraSystem.md.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKICAMERABACKEND_H__
#define __NKENTSEU_NKCAMERA_NKICAMERABACKEND_H__

#include "NkCameraTypes.h"

namespace nkentseu {

	/**
	 * @class NKICameraBackend
	 * @brief Le contrat d'un dorsal de capture caméra : une implémentation par plateforme, pilotée par NkCameraSystem.
	 * @ingroup CameraBackend
	 */
	class NKICameraBackend {
		public:
			virtual ~NKICameraBackend() = default;

			// -----------------------------------------------------------------------
			// Cycle de vie
			// -----------------------------------------------------------------------
			/**
			 * @fn Init
			 * @brief Prépare le dorsal (bibliothèques et services de la plateforme).
			 * @return vrai si le dorsal est prêt
			 */
			virtual bool Init() = 0;
			/**
			 * @fn Shutdown
			 * @brief Libère tout ce que le dorsal a pris ; la caméra est fermée.
			 */
			virtual void Shutdown() = 0;

			// -----------------------------------------------------------------------
			// Énumération — retourne TOUS les périphériques disponibles
			// -----------------------------------------------------------------------
			/**
			 * @fn EnumerateDevices
			 * @brief Liste toutes les caméras disponibles.
			 * @return les caméras trouvées, dans l'ordre de leur NkCameraDevice::index
			 */
			virtual NkVector<NkCameraDevice> EnumerateDevices() = 0;

			/**
			 * @fn SetHotPlugCallback
			 * @brief Callback hot-plug (brancher/débrancher une webcam USB)
			 * @param cb la fonction appelée avec la nouvelle liste
			 */
			virtual void SetHotPlugCallback(NkCameraHotPlugCallback cb) = 0;

			// -----------------------------------------------------------------------
			// Session — ouvrir LE périphérique identifié par config.deviceIndex
			// -----------------------------------------------------------------------
			/**
			 * @fn StartStreaming
			 * @brief Ouvre la caméra choisie par `config.deviceIndex` et démarre le flux d'images.
			 * @param config le réglage d'ouverture
			 * @return vrai si le flux a démarré ; sinon la cause se lit par GetLastError()
			 */
			virtual bool StartStreaming(const NkCameraConfig &config) = 0;
			/**
			 * @fn StopStreaming
			 * @brief Arrête le flux et ferme la caméra.
			 */
			virtual void StopStreaming() = 0;
			/**
			 * @fn GetState
			 * @brief L'état courant de la caméra.
			 * @return l'état
			 */
			virtual NkCameraState GetState() const = 0;

			/**
			 * @fn SetFrameCallback
			 * @brief Pose la fonction appelée pour chaque image livrée.
			 * @param cb la fonction ; vide pour n'en plus appeler
			 */
			virtual void SetFrameCallback(NkFrameCallback cb) = 0;
			/**
			 * @fn GetLastFrame
			 * @brief Copie la dernière image reçue.
			 * @param outFrame reçoit l'image
			 * @return vrai si une image a été copiée
			 */
			virtual bool GetLastFrame(NkCameraFrame &outFrame) = 0;

			// -----------------------------------------------------------------------
			// Capture photo
			// -----------------------------------------------------------------------
			/**
			 * @fn CapturePhoto
			 * @brief Prend une photo.
			 * @param out reçoit le résultat (réussite, message, image)
			 * @return vrai si la photo est prise
			 */
			virtual bool CapturePhoto(NkPhotoCaptureResult &out) = 0;
			/**
			 * @fn CapturePhotoToFile
			 * @brief Prend une photo et l'écrit dans un fichier.
			 * @param path le chemin du fichier
			 * @return vrai si le fichier est écrit
			 */
			virtual bool CapturePhotoToFile(const NkString &path) = 0;

			// -----------------------------------------------------------------------
			// Enregistrement vidéo
			// -----------------------------------------------------------------------
			/**
			 * @fn StartVideoRecord
			 * @brief Démarre l'enregistrement d'une vidéo.
			 * @param config le réglage de l'enregistrement
			 * @return vrai si l'enregistrement a démarré
			 */
			virtual bool StartVideoRecord(const NkVideoRecordConfig &config) = 0;
			/**
			 * @fn StopVideoRecord
			 * @brief Arrête l'enregistrement et termine le fichier.
			 */
			virtual void StopVideoRecord() = 0;
			/**
			 * @fn IsRecording
			 * @brief Dit si un enregistrement est en cours.
			 * @return vrai pendant l'enregistrement
			 */
			virtual bool IsRecording() const = 0;
			/**
			 * @fn GetRecordingDurationSeconds
			 * @brief La durée de l'enregistrement en cours.
			 * @return la durée, en secondes
			 */
			virtual float GetRecordingDurationSeconds() const = 0;

			// -----------------------------------------------------------------------
			// Contrôles (implémentation optionnelle — retourne false si non supporté)
			// -----------------------------------------------------------------------
			/**
			 * @fn SetAutoFocus
			 * @brief Active ou coupe la mise au point automatique (facultatif).
			 * @param e vrai pour l'activer
			 * @return vrai si le dorsal l'a appliquée ; faux par défaut (non prise en charge)
			 */
			virtual bool SetAutoFocus(bool e) {
				(void)e;
				return false;
			}

			/**
			 * @fn SetAutoExposure
			 * @brief Active ou coupe l'exposition automatique (facultatif).
			 * @param e vrai pour l'activer
			 * @return vrai si le dorsal l'a appliquée ; faux par défaut (non prise en charge)
			 */
			virtual bool SetAutoExposure(bool e) {
				(void)e;
				return false;
			}

			/**
			 * @fn SetAutoWhiteBalance
			 * @brief Active ou coupe la balance des blancs automatique (facultatif).
			 * @param e vrai pour l'activer
			 * @return vrai si le dorsal l'a appliquée ; faux par défaut (non prise en charge)
			 */
			virtual bool SetAutoWhiteBalance(bool e) {
				(void)e;
				return false;
			}

			/**
			 * @fn SetZoom
			 * @brief Règle le zoom (facultatif).
			 * @param level le niveau de zoom, à l'échelle du dorsal
			 * @return vrai si le dorsal l'a appliqué ; faux par défaut (non pris en charge)
			 */
			virtual bool SetZoom(float level) {
				(void)level;
				return false;
			}

			/**
			 * @fn SetFlash
			 * @brief Active ou coupe le flash des photos (facultatif).
			 * @param e vrai pour l'activer
			 * @return vrai si le dorsal l'a appliqué ; faux par défaut (non pris en charge)
			 */
			virtual bool SetFlash(bool e) {
				(void)e;
				return false;
			}

			/**
			 * @fn SetTorch
			 * @brief Allume ou éteint la torche, lumière continue (facultatif).
			 * @param e vrai pour l'allumer
			 * @return vrai si le dorsal l'a appliqué ; faux par défaut (non pris en charge)
			 */
			virtual bool SetTorch(bool e) {
				(void)e;
				return false;
			}

			/**
			 * @fn SetFocusPoint
			 * @brief Fait la mise au point sur un point de l'image (facultatif).
			 * @param x l'abscisse du point
			 * @param y l'ordonnée du point
			 * @return vrai si le dorsal l'a appliquée ; faux par défaut (non prise en charge)
			 */
			virtual bool SetFocusPoint(float x, float y) {
				(void)x;
				(void)y;
				return false;
			}

			// -----------------------------------------------------------------------
			// Informations session
			// -----------------------------------------------------------------------
			/**
			 * @fn GetWidth
			 * @brief La largeur des images du flux ouvert.
			 * @return la largeur, en pixels
			 */
			virtual uint32 GetWidth() const = 0;
			/**
			 * @fn GetHeight
			 * @brief La hauteur des images du flux ouvert.
			 * @return la hauteur, en pixels
			 */
			virtual uint32 GetHeight() const = 0;
			/**
			 * @fn GetFPS
			 * @brief La cadence du flux ouvert.
			 * @return les images par seconde
			 */
			virtual uint32 GetFPS() const = 0;
			/**
			 * @fn GetFormat
			 * @brief Le format des pixels livrés par le flux ouvert.
			 * @return le format, imposé par la plateforme
			 */
			virtual NkPixelFormat GetFormat() const = 0;
			/**
			 * @fn GetLastError
			 * @brief La cause du dernier échec, en clair.
			 * @return le message, pour un journal
			 */
			virtual NkString GetLastError() const = 0;

			// -----------------------------------------------------------------------
			// Permission, code d'erreur et rotation (15/12/2026) : facultatifs, les valeurs par
			// défaut sont celles d'un ordinateur sans permission ni rotation d'écran.
			// -----------------------------------------------------------------------
			/**
			 * @fn GetPermission
			 * @brief L'état de la permission d'utiliser la caméra.
			 * @return l'état ; accordée par défaut (plateforme sans permission)
			 */
			virtual NkCameraPermission GetPermission() {
				return NkCameraPermission::NK_CameraPermission_Granted;
			}

			/**
			 * @fn RequestPermission
			 * @brief Pose la question au joueur, AU MOMENT de s'en servir. Rend tout de suite : la réponse se lit
			 * ensuite par GetPermission().
			 * @return vrai si la question est posée ; faux par défaut
			 */
			virtual bool RequestPermission() {
				return false;
			}

			/**
			 * @fn GetErrorCode
			 * @brief La cause du dernier échec, en code.
			 * @return par défaut : NK_CameraErrorCode_Internal si l'état est NK_CameraState_Error, sinon
			 * NK_CameraErrorCode_None
			 */
			virtual NkCameraErrorCode GetErrorCode() const {
				return GetState() == NkCameraState::NK_CameraState_Error
						   ? NkCameraErrorCode::NK_CameraErrorCode_Internal
						   : NkCameraErrorCode::NK_CameraErrorCode_None;
			}

			/**
			 * @fn GetDisplayRotation
			 * @brief Rotation du DESSIN à l'écran par rapport à la position naturelle de l'appareil (0, 90, 180, 270),
			 * au sens de Display.getRotation d'Android : l'opposé de la rotation physique.
			 * @return la rotation, en degrés ; 0 par défaut
			 */
			virtual int32 GetDisplayRotation() {
				return 0;
			}

			/**
			 * @fn IsAppInBackground
			 * @brief Vrai quand le système a mis l'application derrière une autre. NkPhotoCamera ferme alors la caméra
			 * d'elle-même, même si le jeu oublie OnPause().
			 * @return vrai si l'application est derrière une autre ; faux par défaut
			 */
			virtual bool IsAppInBackground() {
				return false;
			}

			// -----------------------------------------------------------------------
			// Orientation IMU (optionnel — mobile/XR uniquement)
			// -----------------------------------------------------------------------
			/**
			 * @fn GetOrientation
			 * @brief Lit l'orientation de l'appareil (facultatif : mobile et réalité étendue).
			 * @param out reçoit l'orientation et l'accélération
			 * @return vrai si une orientation a été lue ; faux par défaut
			 */
			virtual bool GetOrientation(NkCameraOrientation &out) {
				(void)out;
				return false;
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKICAMERABACKEND_H__
