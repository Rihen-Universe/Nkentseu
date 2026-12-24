// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkPhotoCamera.h : l'appareil photo d'un jeu (ouvrir, voir, changer de caméra, photographier, fermer).

/**
 * @file NkPhotoCamera.h
 * @brief NkPhotoCamera : une vue droite quelle que soit la tenue du téléphone, une photo jamais en miroir, la
 *        permission demandée au moment de s'en servir, un code par refus, et une caméra fermée dès que
 *        l'application passe derrière une autre.
 * @defgroup PhotoCamera Appareil photo d'un jeu
 * @ingroup NKCamera
 *
 * NkCameraSystem donne les images BRUTES d'un capteur. Un jeu veut autre chose : une image DROITE quelle que soit la
 * tenue du téléphone, une vue avant en miroir (on se voit comme dans une glace) mais une photo à l'endroit, la
 * permission demandée au moment de s'en servir, un message juste pour chaque refus, et une caméra qui se ferme dès
 * que le joueur quitte l'application. Tout cela est ici, une fois, pour toutes les plateformes.
 *
 * Rien n'attend : Update() s'appelle une fois par image du jeu et fait avancer l'état. Un seul fil l'utilise.
 *
 * @note Le détail (états, permission, redressement) : Docs/reference/fr/NKCamera/NkPhotoCamera.md.
 */

#pragma once

#include "NKCamera/NKICameraBackend.h"
#include "NKImage/Core/NkImage.h"
#include "NKMemory/NkUniquePtr.h"

namespace nkentseu {

	/**
	 * @brief L'état de l'appareil photo, avancé par NkPhotoCamera::Update.
	 * @ingroup PhotoCamera
	 */
	enum class NkPhotoCameraState : uint32 {
		NK_PHOTO_CAMERA_CLOSED = 0, ///< fermée
		NK_PHOTO_CAMERA_ASKING,	   ///< la question de permission est à l'écran
		NK_PHOTO_CAMERA_OPENING,   ///< ouverte, première image attendue
		NK_PHOTO_CAMERA_LIVE,	   ///< la vue en direct avance
		NK_PHOTO_CAMERA_SUSPENDED, ///< application en arrière-plan : la caméra est RÉELLEMENT fermée
		NK_PHOTO_CAMERA_FAILED,	   ///< voir GetError()
	};

	/**
	 * @brief Chaque valeur mérite son propre message pour le joueur (jetons : NkPhotoCameraErrorToken).
	 * @ingroup PhotoCamera
	 */
	enum class NkPhotoCameraError : uint32 {
		NK_PHOTO_CAMERA_ERROR_NONE = 0, ///< aucune erreur
		NK_PHOTO_CAMERA_ERROR_DENIED,		  ///< « Autorise l'appareil photo pour te prendre en photo. »
		NK_PHOTO_CAMERA_ERROR_DENIED_FOREVER, ///< « Ouvre les réglages du téléphone pour l'autoriser. »
		NK_PHOTO_CAMERA_ERROR_NO_CAMERA,	  ///< « Cet appareil n'a pas de caméra. »
		NK_PHOTO_CAMERA_ERROR_BUSY,			  ///< « Une autre application se sert de la caméra. »
		NK_PHOTO_CAMERA_ERROR_DISABLED,		  ///< « La caméra est coupée sur cet appareil. »
		NK_PHOTO_CAMERA_ERROR_INTERRUPTED,	  ///< « La caméra s'est arrêtée. »
		NK_PHOTO_CAMERA_ERROR_NO_IMAGE,		  ///< ouverte, mais aucune image dans le délai
		NK_PHOTO_CAMERA_ERROR_INTERNAL, ///< tout le reste ; le détail par NkPhotoCamera::GetErrorDetail()
	};

	/**
	 * @brief Le jeton court d'une erreur, pour choisir un message ou l'écrire dans un journal.
	 * @param error l'erreur
	 * @return « aucune », « refusee », « refusee_definitivement », « sans_camera », « occupee », « coupee », « interrompue », « sans_image » ou « interne »
	 * @ingroup PhotoCamera
	 */
	const char *NkPhotoCameraErrorToken(NkPhotoCameraError error) noexcept;

	/**
	 * @brief Le réglage d'ouverture de l'appareil photo : côté, taille, cadence, miroir de la vue et délai de la première image.
	 * @ingroup PhotoCamera
	 */
	struct NkPhotoCameraConfig {
			NkCameraFacing facing = NkCameraFacing::NK_CAMERA_FACING_FRONT; ///< le côté voulu ; sans caméra de ce côté, la première listée
			uint32 width = 1280; ///< largeur voulue, en pixels
			uint32 height = 720; ///< hauteur voulue, en pixels
			uint32 fps = 30; ///< cadence voulue
			bool mirrorFront = true;			  ///< la VUE seulement ; la photo n'est jamais en miroir
			float32 firstImageTimeout = 6.f;	  ///< secondes avant NO_IMAGE
	};

	/**
	 * @brief Angle horaire qui redresse l'image brute d'un capteur. `sensor` : NkCameraDevice::sensorOrientation ;
	 * `display` : rotation du dessin à l'écran (NKICameraBackend::GetDisplayRotation).
	 * @param sensor NkCameraDevice::sensorOrientation, en degrés
	 * @param display la rotation du dessin à l'écran, en degrés
	 * @param facing le côté : avant, l'angle vaut capteur + écran ; dos, capteur - écran ; autre (webcam), capteur seul
	 * @return l'angle, ramené dans [0, 360)
	 * @ingroup PhotoCamera
	 */
	int32 NkPhotoUprightAngle(int32 sensor, int32 display, NkCameraFacing facing) noexcept;

	/**
	 * @brief L'appareil photo d'un jeu : permission, ouverture, vue droite, changement de caméra, photo, pause et reprise, sur le dorsal de la plateforme ou sur un dorsal fourni.
	 * @ingroup PhotoCamera
	 */
	class NkPhotoCamera {
		public:
			/**
			 * @brief Prépare l'appareil photo, sans rien ouvrir.
			 * @param backend nul : la caméra de l'appareil (le dorsal de la plateforme, créé par Open) ; sinon un dorsal
			 *        fourni (caméra synthétique), non possédé
			 */
			explicit NkPhotoCamera(NKICameraBackend *backend = nullptr);
			/**
			 * @brief Ferme la caméra ; un dorsal préparé par Init est libéré par Shutdown, même s'il est fourni.
			 */
			~NkPhotoCamera();

			NkPhotoCamera(const NkPhotoCamera &) = delete;
			NkPhotoCamera &operator=(const NkPhotoCamera &) = delete;

			/**
			 * @brief Demande la permission s'il le faut, puis ouvre. Vrai si la demande est partie ; la suite par Update().
			 * @param config le réglage d'ouverture
			 * @return vrai si la caméra s'ouvre ou si la question est posée ; faux en échec (GetError())
			 */
			bool Open(const NkPhotoCameraConfig &config = {});
			/**
			 * @brief Ferme la caméra et oublie les caméras listées ; l'état revient à NK_PHOTO_CAMERA_CLOSED, sans erreur.
			 */
			void Close();

			/**
			 * @brief À appeler une fois par image du jeu.
			 */
			void Update();

			/**
			 * @brief Arrière-plan : la caméra est fermée (une autre application peut la prendre) ; au retour elle se rouvre.
			 */
			void OnPause();
			/**
			 * @brief Retour au premier plan : rouvre une caméra suspendue, ou échoue en NK_PHOTO_CAMERA_ERROR_DENIED si la permission a été retirée entre-temps.
			 */
			void OnResume();

			/**
			 * @brief Dit si une autre caméra est disponible.
			 * @return vrai si plus d'une caméra est listée
			 */
			bool CanSwitch() const;
			/**
			 * @brief Passe de l'avant à l'arrière, ou à la caméra suivante.
			 * @return vrai si l'autre caméra s'ouvre ; faux s'il n'y en a qu'une, ou si la vue n'est ni en ouverture ni en direct
			 */
			bool Switch();

			/**
			 * @brief Photo droite, JAMAIS en miroir, à la taille du flux. Faux s'il n'y a pas d'image.
			 * @param out reçoit la photo, en RGBA8
			 * @return vrai si une image est là (état NK_PHOTO_CAMERA_LIVE)
			 */
			bool TakePhoto(NkImage &out);

			/**
			 * @brief L'état de l'appareil photo.
			 * @return l'état
			 */
			NkPhotoCameraState GetState() const {
				return mState;
			}

			/**
			 * @brief La cause de l'échec, à traduire en message pour le joueur.
			 * @return le code ; NK_PHOTO_CAMERA_ERROR_NONE sans échec
			 */
			NkPhotoCameraError GetError() const {
				return mError;
			}

			/**
			 * @brief Le détail donné par le dorsal, pour un journal.
			 * @return NKICameraBackend::GetLastError, ou une chaîne vide sans dorsal
			 */
			NkString GetErrorDetail() const;

			/**
			 * @brief Le côté de la caméra ouverte.
			 * @return le côté de la caméra choisie, ou celui du réglage si aucune n'est listée
			 */
			NkCameraFacing GetFacing() const;

			/**
			 * @brief Vue en direct : RGBA8, droite, en miroir si NkPhotoCameraConfig::mirrorFront et si la caméra n'est pas
			 * celle du dos. La version change à chaque image neuve : on ne renvoie à la carte graphique que ce qui a bougé.
			 * @return l'image de la vue ; vide avant la première image
			 */
			const NkImage &GetPreview() const {
				return mPreview;
			}

			/**
			 * @brief La version de la vue, augmentée à chaque image neuve.
			 * @return le nombre de vues produites
			 */
			uint64 GetPreviewVersion() const {
				return mPreviewVersion;
			}

		private:
			bool Start();
			void Stop();
			void Fail(NkPhotoCameraError error);
			bool PickDevice(NkCameraFacing facing);
			bool Upright(const NkCameraFrame &frame, bool mirror, NkImage &out);

			memory::NkUniquePtr<NKICameraBackend> mOwned;
			NKICameraBackend *mBackend = nullptr;
			bool mBackendReady = false;
			bool mAutoSuspended = false; // suspendue par Update(), sans que le jeu l'ait demandé

			NkPhotoCameraConfig mConfig;
			NkPhotoCameraState mState = NkPhotoCameraState::NK_PHOTO_CAMERA_CLOSED;
			NkPhotoCameraError mError = NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NONE;

			NkVector<NkCameraDevice> mDevices;
			usize mDevice = 0;

			NkCameraFrame mFrame;
			bool mHasFrame = false;
			uint32 mLastIndex = 0;
			float64 mOpenedAt = 0.0;

			NkImage mPreview;
			uint64 mPreviewVersion = 0;
	};

} // namespace nkentseu
