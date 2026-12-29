// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkPhotoCamera.cpp
// =============================================================================
// Description :
//   L'appareil photo d'un jeu (permission, ouverture, redressement, pause et reprise).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKCamera/NkPhotoCamera.h"

#include "NKCamera/NkCameraSystem.h"
#include "NKCamera/NkPhotoImport.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {

	// Le jeton court de chaque erreur.
	const char *NkPhotoCameraErrorToken(NkPhotoCameraError error) noexcept {
		switch (error) {
			case NkPhotoCameraError::NK_PhotoCameraError_None:
				return "aucune";
			case NkPhotoCameraError::NK_PhotoCameraError_Denied:
				return "refusee";
			case NkPhotoCameraError::NK_PhotoCameraError_Denied_Forever:
				return "refusee_definitivement";
			case NkPhotoCameraError::NK_PhotoCameraError_No_Camera:
				return "sans_camera";
			case NkPhotoCameraError::NK_PhotoCameraError_Busy:
				return "occupee";
			case NkPhotoCameraError::NK_PhotoCameraError_Disabled:
				return "coupee";
			case NkPhotoCameraError::NK_PhotoCameraError_Interrupted:
				return "interrompue";
			case NkPhotoCameraError::NK_PhotoCameraError_No_Image:
				return "sans_image";
			case NkPhotoCameraError::NK_PhotoCameraError_Internal:
				return "interne";
		}
		return "interne";
	}

	// L'angle qui redresse l'image, selon le côté de la caméra.
	int32 NkPhotoUprightAngle(int32 sensor, int32 display, NkCameraFacing facing) noexcept {
		// La rotation de l'appareil se voit À L'ENVERS depuis la caméra avant, qui regarde dans l'autre sens que le
		// joueur : d'où le signe. Une webcam (EXTERNAL, ANY) ne tourne pas avec l'écran.
		int32 angle = sensor;
		if (facing == NkCameraFacing::NK_CameraFacing_Front)
			angle = sensor + display;
		else if (facing == NkCameraFacing::NK_CameraFacing_Back)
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
		mState = NkPhotoCameraState::NK_PhotoCameraState_Failed;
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
		mError = NkPhotoCameraError::NK_PhotoCameraError_None;
		if (!mBackend) {
			mOwned = memory::NkMakeUnique<NkCameraBackend>();
			mBackend = mOwned.Get();
		}
		if (!mBackend) {
			Fail(NkPhotoCameraError::NK_PhotoCameraError_Internal);
			return false;
		}
		if (!mBackendReady) {
			mBackendReady = mBackend->Init();
			if (!mBackendReady) {
				Fail(NkPhotoCameraError::NK_PhotoCameraError_Internal);
				return false;
			}
		}
		const NkCameraPermission permission = mBackend->GetPermission();
		if (permission == NkCameraPermission::NK_CameraPermission_Granted)
			return Start();
		// Un refus passé ne décide pas du présent : on redemande, et c'est le système qui tranche (il répond tout de
		// suite, sans rien montrer, si le refus est définitif).
		if (permission != NkCameraPermission::NK_CameraPermission_Pending && !mBackend->RequestPermission()) {
			Fail(permission == NkCameraPermission::NK_CameraPermission_Denied_Forever
					 ? NkPhotoCameraError::NK_PhotoCameraError_Denied_Forever
					 : NkPhotoCameraError::NK_PhotoCameraError_Denied);
			return false;
		}
		mState = NkPhotoCameraState::NK_PhotoCameraState_Asking;
		return true;
	}

	// Liste les caméras, choisit la bonne et démarre son flux ; chaque refus devient un code.
	bool NkPhotoCamera::Start() {
		const NkCameraFacing wanted = mDevice < mDevices.Size() ? mDevices[mDevice].facing : mConfig.facing;
		const usize index = mDevice;
		const bool known = !mDevices.Empty();
		mDevices = mBackend->EnumerateDevices();
		if (mDevices.Empty()) {
			Fail(NkPhotoCameraError::NK_PhotoCameraError_No_Camera);
			return false;
		}
		if (!known || index >= mDevices.Size())
			PickDevice(wanted);
		NkCameraConfig stream;
		stream.deviceIndex = mDevices[mDevice].index;
		stream.preset = NkCameraResolution::NK_CameraResolution_Custom;
		stream.width = mConfig.width;
		stream.height = mConfig.height;
		stream.fps = mConfig.fps;
		stream.facing = mDevices[mDevice].facing;
		stream.Resolve();
		mHasFrame = false;
		mLastIndex = 0;
		if (!mBackend->StartStreaming(stream)) {
			switch (mBackend->GetErrorCode()) {
				case NkCameraErrorCode::NK_CameraErrorCode_Permission:
					Fail(NkPhotoCameraError::NK_PhotoCameraError_Denied);
					break;
				case NkCameraErrorCode::NK_CameraErrorCode_No_Device:
					Fail(NkPhotoCameraError::NK_PhotoCameraError_No_Camera);
					break;
				case NkCameraErrorCode::NK_CameraErrorCode_Busy:
					Fail(NkPhotoCameraError::NK_PhotoCameraError_Busy);
					break;
				case NkCameraErrorCode::NK_CameraErrorCode_Disabled:
					Fail(NkPhotoCameraError::NK_PhotoCameraError_Disabled);
					break;
				default:
					Fail(NkPhotoCameraError::NK_PhotoCameraError_Internal);
					break;
			}
			return false;
		}
		mOpenedAt = NkChrono::Now().seconds;
		mState = NkPhotoCameraState::NK_PhotoCameraState_Opening;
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
		if (mState != NkPhotoCameraState::NK_PhotoCameraState_Closed)
			Stop();
		mAutoSuspended = false;
		mState = NkPhotoCameraState::NK_PhotoCameraState_Closed;
		mError = NkPhotoCameraError::NK_PhotoCameraError_None;
		mDevices.Clear();
		mDevice = 0;
		mPreview = NkImage();
	}

	// Ferme la caméra en arrière-plan, sauf pendant la question de permission.
	void NkPhotoCamera::OnPause() {
		mAutoSuspended = false;
		// La question de permission met elle-même l'application en pause : elle ne doit pas s'annuler toute seule.
		if (mState == NkPhotoCameraState::NK_PhotoCameraState_Opening ||
			mState == NkPhotoCameraState::NK_PhotoCameraState_Live) {
			Stop();
			mState = NkPhotoCameraState::NK_PhotoCameraState_Suspended;
		}
	}

	// Rouvre au retour, si la permission tient toujours.
	void NkPhotoCamera::OnResume() {
		if (mState != NkPhotoCameraState::NK_PhotoCameraState_Suspended)
			return;
		// La permission a pu être retirée pendant l'absence, dans les réglages du téléphone.
		if (mBackend->GetPermission() != NkCameraPermission::NK_CameraPermission_Granted) {
			Fail(NkPhotoCameraError::NK_PhotoCameraError_Denied);
			return;
		}
		Start();
	}

	// Passe à la caméra de l'autre côté, sinon à la suivante.
	bool NkPhotoCamera::Switch() {
		if (!CanSwitch() || (mState != NkPhotoCameraState::NK_PhotoCameraState_Opening &&
							 mState != NkPhotoCameraState::NK_PhotoCameraState_Live))
			return false;
		const NkCameraFacing other = mDevices[mDevice].facing == NkCameraFacing::NK_CameraFacing_Front
										 ? NkCameraFacing::NK_CameraFacing_Back
										 : NkCameraFacing::NK_CameraFacing_Front;
		usize target = (mDevice + 1) % mDevices.Size();
		for (usize i = 0; i < mDevices.Size(); ++i) {
			if (mDevices[i].facing == other) {
				target = i;
				break;
			}
		}
		Stop();
		mDevice = target;
		return Start();
	}

	// Convertit en RGBA8, puis tourne et retourne l'image une fois droite.
	bool NkPhotoCamera::Upright(const NkCameraFrame &frame, bool mirror, NkImage &out) {
		NkCameraFrame copy = frame;
		// Le miroir de NkCameraSystem s'applique AVANT la rotation : sur un capteur couché il retournerait l'image de
		// haut en bas. On le coupe ici et on retourne l'image une fois droite.
		copy.flipHorizontal = false;
		if (!NkCameraSystem::ConvertToRGBA8(copy) || copy.width == 0 || copy.height == 0)
			return false;
		const usize stride = copy.stride >= copy.width * 4 ? copy.stride : copy.width * 4;
		if (copy.data.Size() < stride * (copy.height - 1) + usize(copy.width) * 4)
			return false;
		const NkImage view = NkImage::Wrap(copy.data.Data(), int32(copy.width), int32(copy.height),
										   NkImagePixelFormat::NK_ImagePixelFormat_RGBA32, int32(stride));
		const NkCameraDevice &device = mDevices[mDevice];
		const int32 angle =
			NkPhotoUprightAngle(device.sensorOrientation, mBackend->GetDisplayRotation(), device.facing);
		out = NkPhotoOrient(view, angle, mirror);
		return out.IsValid();
	}

	// Avance l'état : arrière-plan, réponse de permission, panne, première image, vue neuve.
	void NkPhotoCamera::Update() {
		// Le filet : un jeu qui oublie OnPause ne garde pas la caméra ouverte derrière une autre application. Seule une
		// pause posée ICI se lève ici ; celle que le jeu a demandée attend son OnResume.
		const bool behind = mBackend && mBackend->IsAppInBackground();
		if (behind && (mState == NkPhotoCameraState::NK_PhotoCameraState_Opening ||
					   mState == NkPhotoCameraState::NK_PhotoCameraState_Live)) {
			OnPause();
			mAutoSuspended = true;
		} else if (!behind && mAutoSuspended) {
			mAutoSuspended = false;
			OnResume();
		}
		if (behind)
			return; // la question de permission met aussi l'application derrière : sa réponse se lit au retour
		if (mState == NkPhotoCameraState::NK_PhotoCameraState_Asking) {
			switch (mBackend->GetPermission()) {
				case NkCameraPermission::NK_CameraPermission_Granted:
					Start();
					break;
				case NkCameraPermission::NK_CameraPermission_Denied:
					Fail(NkPhotoCameraError::NK_PhotoCameraError_Denied);
					break;
				case NkCameraPermission::NK_CameraPermission_Denied_Forever:
					Fail(NkPhotoCameraError::NK_PhotoCameraError_Denied_Forever);
					break;
				default:
					break;
			}
			return;
		}
		if (mState != NkPhotoCameraState::NK_PhotoCameraState_Opening &&
			mState != NkPhotoCameraState::NK_PhotoCameraState_Live)
			return;
		if (mBackend->GetState() != NkCameraState::NK_CameraState_Streaming) {
			const NkCameraErrorCode code = mBackend->GetErrorCode();
			Fail(code == NkCameraErrorCode::NK_CameraErrorCode_Busy ? NkPhotoCameraError::NK_PhotoCameraError_Busy
				 : code == NkCameraErrorCode::NK_CameraErrorCode_Disabled
					 ? NkPhotoCameraError::NK_PhotoCameraError_Disabled
					 : NkPhotoCameraError::NK_PhotoCameraError_Interrupted);
			return;
		}
		if (!mBackend->GetLastFrame(mFrame) || !mFrame.IsValid()) {
			if (!mHasFrame && NkChrono::Now().seconds - mOpenedAt > float64(mConfig.firstImageTimeout))
				Fail(NkPhotoCameraError::NK_PhotoCameraError_No_Image);
			return;
		}
		if (mHasFrame && mFrame.frameIndex == mLastIndex)
			return;
		const bool mirror = mConfig.mirrorFront && mDevices[mDevice].facing != NkCameraFacing::NK_CameraFacing_Back;
		if (!Upright(mFrame, mirror, mPreview)) {
			Fail(NkPhotoCameraError::NK_PhotoCameraError_Internal);
			return;
		}
		mHasFrame = true;
		mLastIndex = mFrame.frameIndex;
		++mPreviewVersion;
		mState = NkPhotoCameraState::NK_PhotoCameraState_Live;
	}

	// La photo est la dernière image, droite et sans miroir.
	bool NkPhotoCamera::TakePhoto(NkImage &out) {
		if (mState != NkPhotoCameraState::NK_PhotoCameraState_Live || !mHasFrame)
			return false;
		return Upright(mFrame, false, out);
	}

} // namespace nkentseu
