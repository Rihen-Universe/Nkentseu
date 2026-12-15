#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkPhotoCamera.h — l'appareil photo d'un jeu : ouvrir, voir, changer de caméra, photographier, fermer
//
// NkCameraSystem donne les images BRUTES d'un capteur. Un jeu veut autre chose : une image DROITE quelle que soit la
// tenue du téléphone, une vue avant en miroir (on se voit comme dans une glace) mais une photo à l'endroit, la
// permission demandée au moment de s'en servir, un message juste pour chaque refus, et une caméra qui se ferme dès
// que le joueur quitte l'application. Tout cela est ici, une fois, pour toutes les plateformes.
//
// Rien n'attend : Update() s'appelle une fois par image du jeu et fait avancer l'état. Un seul thread l'utilise.
// =============================================================================

#include "NKCamera/NKICameraBackend.h"
#include "NKImage/Core/NkImage.h"
#include "NKMemory/NkUniquePtr.h"

namespace nkentseu {

	enum class NkPhotoCameraState : uint32 {
		NK_PHOTO_CAMERA_CLOSED = 0,
		NK_PHOTO_CAMERA_ASKING,	   ///< la question de permission est à l'écran
		NK_PHOTO_CAMERA_OPENING,   ///< ouverte, première image attendue
		NK_PHOTO_CAMERA_LIVE,	   ///< la vue en direct avance
		NK_PHOTO_CAMERA_SUSPENDED, ///< application en arrière-plan : la caméra est RÉELLEMENT fermée
		NK_PHOTO_CAMERA_FAILED,	   ///< voir GetError()
	};

	/// Chaque valeur mérite son propre message pour le joueur (jetons : NkPhotoCameraErrorToken).
	enum class NkPhotoCameraError : uint32 {
		NK_PHOTO_CAMERA_ERROR_NONE = 0,
		NK_PHOTO_CAMERA_ERROR_DENIED,		  ///< « Autorise l'appareil photo pour te prendre en photo. »
		NK_PHOTO_CAMERA_ERROR_DENIED_FOREVER, ///< « Ouvre les réglages du téléphone pour l'autoriser. »
		NK_PHOTO_CAMERA_ERROR_NO_CAMERA,	  ///< « Cet appareil n'a pas de caméra. »
		NK_PHOTO_CAMERA_ERROR_BUSY,			  ///< « Une autre application se sert de la caméra. »
		NK_PHOTO_CAMERA_ERROR_DISABLED,		  ///< « La caméra est coupée sur cet appareil. »
		NK_PHOTO_CAMERA_ERROR_INTERRUPTED,	  ///< « La caméra s'est arrêtée. »
		NK_PHOTO_CAMERA_ERROR_NO_IMAGE,		  ///< ouverte, mais aucune image dans le délai
		NK_PHOTO_CAMERA_ERROR_INTERNAL,
	};

	const char *NkPhotoCameraErrorToken(NkPhotoCameraError error) noexcept;

	struct NkPhotoCameraConfig {
			NkCameraFacing facing = NkCameraFacing::NK_CAMERA_FACING_FRONT;
			uint32 width = 1280;
			uint32 height = 720;
			uint32 fps = 30;
			bool mirrorFront = true;			  ///< la VUE seulement ; la photo n'est jamais en miroir
			float32 firstImageTimeout = 6.f;	  ///< secondes avant NO_IMAGE
	};

	/// Angle horaire qui redresse l'image brute d'un capteur. `sensor` : NkCameraDevice::sensorOrientation ;
	/// `display` : rotation du dessin à l'écran (NKICameraBackend::GetDisplayRotation).
	int32 NkPhotoUprightAngle(int32 sensor, int32 display, NkCameraFacing facing) noexcept;

	class NkPhotoCamera {
		public:
			/// `backend` nul : la caméra de l'appareil. Sinon un dorsal fourni (caméra synthétique), non possédé.
			explicit NkPhotoCamera(NKICameraBackend *backend = nullptr);
			~NkPhotoCamera();

			NkPhotoCamera(const NkPhotoCamera &) = delete;
			NkPhotoCamera &operator=(const NkPhotoCamera &) = delete;

			/// Demande la permission s'il le faut, puis ouvre. Vrai si la demande est partie ; la suite par Update().
			bool Open(const NkPhotoCameraConfig &config = {});
			void Close();

			/// À appeler une fois par image du jeu.
			void Update();

			/// Arrière-plan : la caméra est fermée (une autre application peut la prendre) ; au retour elle se rouvre.
			void OnPause();
			void OnResume();

			bool CanSwitch() const;
			/// Passe de l'avant à l'arrière, ou à la caméra suivante.
			bool Switch();

			/// Photo droite, JAMAIS en miroir, à la taille du flux. Faux s'il n'y a pas d'image.
			bool TakePhoto(NkImage &out);

			NkPhotoCameraState GetState() const {
				return mState;
			}

			NkPhotoCameraError GetError() const {
				return mError;
			}

			NkString GetErrorDetail() const;

			NkCameraFacing GetFacing() const;

			/// Vue en direct : RGBA8, droite, en miroir si caméra avant. La version change à chaque image neuve :
			/// on ne renvoie à la carte graphique que ce qui a bougé.
			const NkImage &GetPreview() const {
				return mPreview;
			}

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
