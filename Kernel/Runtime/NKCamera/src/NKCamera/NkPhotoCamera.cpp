// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkPhotoCamera.cpp : l'appareil photo d'un jeu (permission, ouverture, redressement, pause et reprise).

#include "NKCamera/NkPhotoCamera.h"

#include "NKCamera/NkCameraSystem.h"
#include "NKCamera/NkPhotoImport.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {

	// Le jeton court de chaque erreur.
	const char *NkPhotoCameraErrorToken(NkPhotoCameraError error) noexcept {
		switch (error) {
			case NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NONE:
				return "aucune";
			case NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED:
				return "refusee";
			case NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED_FOREVER:
				return "refusee_definitivement";
			case NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_CAMERA:
				return "sans_camera";
			case NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_BUSY:
				return "occupee";
			case NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DISABLED:
				return "coupee";
			case NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERRUPTED:
				return "interrompue";
			case NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_IMAGE:
				return "sans_image";
			case NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERNAL:
				return "interne";
		}
		return "interne";
	}

	// L'angle qui redresse l'image, selon le côté de la caméra.
	int32 NkPhotoUprightAngle(int32 sensor, int32 display, NkCameraFacing facing) noexcept {
		// La rotation de l'appareil se voit À L'ENVERS depuis la caméra avant, qui regarde dans l'autre sens que le
		// joueur : d'où le signe. Une webcam (EXTERNAL, ANY) ne tourne pas avec l'écran.
		int32 angle = sensor;
		if (facing == NkCameraFacing::NK_CAMERA_FACING_FRONT)
			angle = sensor + display;
		else if (facing == NkCameraFacing::NK_CAMERA_FACING_BACK)
			angle = sensor - display;
		return ((angle % 360) + 360) % 360;
	}

	// Le dorsal fourni n'est pas possédé ; sans lui, Open crée celui de la plateforme.
	NkPhotoCamera::NkPhotoCamera(NKICameraBackend *backend) : mBackend(backend) {
	}

	// Ferme, puis libère le dorsal préparé.
	NkPhotoCamera::~NkPhotoCamera() {
		Close();
		if (mBackend && mBackendReady)
			mBackend->Shutdown();
	}

	// Arrête le flux et retient la cause de l'échec.
	void NkPhotoCamera::Fail(NkPhotoCameraError error) {
		Stop();
		mError = error;
		mState = NkPhotoCameraState::NK_PHOTO_CAMERA_FAILED;
	}

	// Le message du dorsal.
	NkString NkPhotoCamera::GetErrorDetail() const {
		return mBackend ? mBackend->GetLastError() : NkString();
	}

	// Le côté de la caméra choisie, sinon celui du réglage.
	NkCameraFacing NkPhotoCamera::GetFacing() const {
		return mDevice < mDevices.Size() ? mDevices[mDevice].facing : mConfig.facing;
	}

	// Il faut au moins deux caméras pour changer.
	bool NkPhotoCamera::CanSwitch() const {
		return mDevices.Size() > 1;
	}

	// La première caméra du côté voulu, sinon la première de la liste.
	bool NkPhotoCamera::PickDevice(NkCameraFacing facing) {
		if (mDevices.Empty())
			return false;
		for (usize i = 0; i < mDevices.Size(); ++i) {
			if (mDevices[i].facing == facing) {
				mDevice = i;
				return true;
			}
		}
		// Pas de caméra de ce côté : la première fait l'affaire, plutôt qu'un refus.
		mDevice = 0;
		return true;
	}

	// Prépare le dorsal, puis ouvre, ou pose la question de permission.
	bool NkPhotoCamera::Open(const NkPhotoCameraConfig &config) {
		Close();
		mConfig = config;
		mError = NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NONE;
		if (!mBackend) {
			mOwned = memory::NkMakeUnique<NkCameraBackend>();
			mBackend = mOwned.Get();
		}
		if (!mBackend) {
			Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERNAL);
			return false;
		}
		if (!mBackendReady) {
			mBackendReady = mBackend->Init();
			if (!mBackendReady) {
				Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERNAL);
				return false;
			}
		}
		const NkCameraPermission permission = mBackend->GetPermission();
		if (permission == NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED)
			return Start();
		// Un refus passé ne décide pas du présent : on redemande, et c'est le système qui tranche (il répond tout de
		// suite, sans rien montrer, si le refus est définitif).
		if (permission != NkCameraPermission::NK_CAMERA_PERMISSION_PENDING && !mBackend->RequestPermission()) {
			Fail(permission == NkCameraPermission::NK_CAMERA_PERMISSION_DENIED_FOREVER
					 ? NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED_FOREVER
					 : NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED);
			return false;
		}
		mState = NkPhotoCameraState::NK_PHOTO_CAMERA_ASKING;
		return true;
	}

	// Liste les caméras, choisit la bonne et démarre son flux ; chaque refus devient un code.
	bool NkPhotoCamera::Start() {
		const NkCameraFacing voulu = mDevice < mDevices.Size() ? mDevices[mDevice].facing : mConfig.facing;
		const usize rang = mDevice;
		const bool connu = !mDevices.Empty();
		mDevices = mBackend->EnumerateDevices();
		if (mDevices.Empty()) {
			Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_CAMERA);
			return false;
		}
		if (!connu || rang >= mDevices.Size())
			PickDevice(voulu);
		NkCameraConfig flux;
		flux.deviceIndex = mDevices[mDevice].index;
		flux.preset = NkCameraResolution::NK_CAM_RES_CUSTOM;
		flux.width = mConfig.width;
		flux.height = mConfig.height;
		flux.fps = mConfig.fps;
		flux.facing = mDevices[mDevice].facing;
		flux.Resolve();
		mHasFrame = false;
		mLastIndex = 0;
		if (!mBackend->StartStreaming(flux)) {
			switch (mBackend->GetErrorCode()) {
				case NkCameraErrorCode::NK_CAMERA_ERROR_PERMISSION:
					Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED);
					break;
				case NkCameraErrorCode::NK_CAMERA_ERROR_NO_DEVICE:
					Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_CAMERA);
					break;
				case NkCameraErrorCode::NK_CAMERA_ERROR_BUSY:
					Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_BUSY);
					break;
				case NkCameraErrorCode::NK_CAMERA_ERROR_DISABLED:
					Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DISABLED);
					break;
				default:
					Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERNAL);
					break;
			}
			return false;
		}
		mOpenedAt = NkChrono::Now().seconds;
		mState = NkPhotoCameraState::NK_PHOTO_CAMERA_OPENING;
		return true;
	}

	// Arrête le flux du dorsal.
	void NkPhotoCamera::Stop() {
		if (mBackend && mBackendReady)
			mBackend->StopStreaming();
		mHasFrame = false;
	}

	// Ferme et revient à l'état de départ.
	void NkPhotoCamera::Close() {
		if (mState != NkPhotoCameraState::NK_PHOTO_CAMERA_CLOSED)
			Stop();
		mAutoSuspended = false;
		mState = NkPhotoCameraState::NK_PHOTO_CAMERA_CLOSED;
		mError = NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NONE;
		mDevices.Clear();
		mDevice = 0;
		mPreview = NkImage();
	}

	// Ferme la caméra en arrière-plan, sauf pendant la question de permission.
	void NkPhotoCamera::OnPause() {
		mAutoSuspended = false;
		// La question de permission met elle-même l'application en pause : elle ne doit pas s'annuler toute seule.
		if (mState == NkPhotoCameraState::NK_PHOTO_CAMERA_OPENING || mState == NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE) {
			Stop();
			mState = NkPhotoCameraState::NK_PHOTO_CAMERA_SUSPENDED;
		}
	}

	// Rouvre au retour, si la permission tient toujours.
	void NkPhotoCamera::OnResume() {
		if (mState != NkPhotoCameraState::NK_PHOTO_CAMERA_SUSPENDED)
			return;
		// La permission a pu être retirée pendant l'absence, dans les réglages du téléphone.
		if (mBackend->GetPermission() != NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED) {
			Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED);
			return;
		}
		Start();
	}

	// Passe à la caméra de l'autre côté, sinon à la suivante.
	bool NkPhotoCamera::Switch() {
		if (!CanSwitch() || (mState != NkPhotoCameraState::NK_PHOTO_CAMERA_OPENING && mState != NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE))
			return false;
		const NkCameraFacing autre = mDevices[mDevice].facing == NkCameraFacing::NK_CAMERA_FACING_FRONT
										 ? NkCameraFacing::NK_CAMERA_FACING_BACK
										 : NkCameraFacing::NK_CAMERA_FACING_FRONT;
		usize cible = (mDevice + 1) % mDevices.Size();
		for (usize i = 0; i < mDevices.Size(); ++i) {
			if (mDevices[i].facing == autre) {
				cible = i;
				break;
			}
		}
		Stop();
		mDevice = cible;
		return Start();
	}

	// Convertit en RGBA8, puis tourne et retourne l'image une fois droite.
	bool NkPhotoCamera::Upright(const NkCameraFrame &frame, bool mirror, NkImage &out) {
		NkCameraFrame copie = frame;
		// Le miroir de NkCameraSystem s'applique AVANT la rotation : sur un capteur couché il retournerait l'image de
		// haut en bas. On le coupe ici et on retourne l'image une fois droite.
		copie.flipHorizontal = false;
		if (!NkCameraSystem::ConvertToRGBA8(copie) || copie.width == 0 || copie.height == 0)
			return false;
		const usize pas = copie.stride >= copie.width * 4 ? copie.stride : copie.width * 4;
		if (copie.data.Size() < pas * (copie.height - 1) + usize(copie.width) * 4)
			return false;
		const NkImage vue = NkImage::Wrap(copie.data.Data(), int32(copie.width), int32(copie.height),
										  NkImagePixelFormat::NK_ImagePixelFormat_RGBA32, int32(pas));
		const NkCameraDevice &device = mDevices[mDevice];
		const int32 angle = NkPhotoUprightAngle(device.sensorOrientation, mBackend->GetDisplayRotation(), device.facing);
		out = NkPhotoOrient(vue, angle, mirror);
		return out.IsValid();
	}

	// Avance l'état : arrière-plan, réponse de permission, panne, première image, vue neuve.
	void NkPhotoCamera::Update() {
		// Le filet : un jeu qui oublie OnPause ne garde pas la caméra ouverte derrière une autre application. Seule une
		// pause posée ICI se lève ici ; celle que le jeu a demandée attend son OnResume.
		const bool derriere = mBackend && mBackend->IsAppInBackground();
		if (derriere && (mState == NkPhotoCameraState::NK_PHOTO_CAMERA_OPENING || mState == NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE)) {
			OnPause();
			mAutoSuspended = true;
		}
		else if (!derriere && mAutoSuspended) {
			mAutoSuspended = false;
			OnResume();
		}
		if (derriere)
			return; // la question de permission met aussi l'application derrière : sa réponse se lit au retour
		if (mState == NkPhotoCameraState::NK_PHOTO_CAMERA_ASKING) {
			switch (mBackend->GetPermission()) {
				case NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED:
					Start();
					break;
				case NkCameraPermission::NK_CAMERA_PERMISSION_DENIED:
					Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED);
					break;
				case NkCameraPermission::NK_CAMERA_PERMISSION_DENIED_FOREVER:
					Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED_FOREVER);
					break;
				default:
					break;
			}
			return;
		}
		if (mState != NkPhotoCameraState::NK_PHOTO_CAMERA_OPENING && mState != NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE)
			return;
		if (mBackend->GetState() != NkCameraState::NK_CAM_STATE_STREAMING) {
			const NkCameraErrorCode code = mBackend->GetErrorCode();
			Fail(code == NkCameraErrorCode::NK_CAMERA_ERROR_BUSY		? NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_BUSY
				 : code == NkCameraErrorCode::NK_CAMERA_ERROR_DISABLED ? NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DISABLED
																		: NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERRUPTED);
			return;
		}
		if (!mBackend->GetLastFrame(mFrame) || !mFrame.IsValid()) {
			if (!mHasFrame && NkChrono::Now().seconds - mOpenedAt > float64(mConfig.firstImageTimeout))
				Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_IMAGE);
			return;
		}
		if (mHasFrame && mFrame.frameIndex == mLastIndex)
			return;
		const bool miroir = mConfig.mirrorFront && mDevices[mDevice].facing != NkCameraFacing::NK_CAMERA_FACING_BACK;
		if (!Upright(mFrame, miroir, mPreview)) {
			Fail(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERNAL);
			return;
		}
		mHasFrame = true;
		mLastIndex = mFrame.frameIndex;
		++mPreviewVersion;
		mState = NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE;
	}

	// La photo est la dernière image, droite et sans miroir.
	bool NkPhotoCamera::TakePhoto(NkImage &out) {
		if (mState != NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE || !mHasFrame)
			return false;
		return Upright(mFrame, false, out);
	}

} // namespace nkentseu
