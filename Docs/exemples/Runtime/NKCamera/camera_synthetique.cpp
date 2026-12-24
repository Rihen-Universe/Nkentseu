// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKCamera) : un appareil photo sur la caméra synthétique, sans vraie caméra ni question
// au système : ouverture, vue en direct, photo droite ; puis l'angle qui redresse un capteur et le choix d'un mode.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à camera_synthetique.attendu.

#include "NKCamera/NkPhotoCamera.h"
#include "NKCamera/Backend/NkSyntheticCameraBackend.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// [extrait:appareil]
	// La caméra synthétique : une scène connue, et un capteur couché à 90 degrés au dos, comme sur un téléphone courant.
	NkSyntheticCameraBackend camera;
	NkPhotoCamera photo(&camera);
	NkPhotoCameraConfig config;
	config.facing = NkCameraFacing::NK_CAMERA_FACING_BACK;
	config.width = 640;
	config.height = 480;
	NkPrintln("ouverture : {}", photo.Open(config) ? "oui" : "non");

	// Rien n'attend : Update, appelé une fois par image du jeu, avance l'état jusqu'à la vue en direct.
	for (int32 i = 0; i < 6; ++i)
		photo.Update();
	NkPrintln("en direct : {}", photo.GetState() == NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE ? "oui" : "non");

	// La photo est droite : le capteur couché livre 640 sur 480, le téléphone tenu debout reçoit 480 sur 640.
	NkImage prise;
	if (photo.TakePhoto(prise))
		NkPrintln("photo : {} x {}", prise.Width(), prise.Height());
	photo.Close();
	// [/extrait]

	// [extrait:angle]
	// L'angle horaire qui redresse l'image : au dos, capteur moins écran ; à l'avant, capteur plus écran.
	NkPrintln("dos, capteur 90, écran 0 : {} degrés",
			  NkPhotoUprightAngle(90, 0, NkCameraFacing::NK_CAMERA_FACING_BACK));
	NkPrintln("dos, capteur 90, écran 90 : {} degrés",
			  NkPhotoUprightAngle(90, 90, NkCameraFacing::NK_CAMERA_FACING_BACK));
	NkPrintln("avant, capteur 270, écran 90 : {} degrés",
			  NkPhotoUprightAngle(270, 90, NkCameraFacing::NK_CAMERA_FACING_FRONT));
	// [/extrait]

	// [extrait:mode]
	// Le choix d'un mode : l'exact s'il existe, sinon le moindre coût. 800 x 600 prend 640 x 480, un peu trop petit,
	// plutôt que 4032 x 3024, qui couvre mais porte plus de vingt-cinq fois les pixels demandés.
	NkVector<NkCameraDevice::Mode> modes;
	modes.PushBack({640, 480, 30, NkPixelFormat::NK_PIXEL_YUV420});
	modes.PushBack({1280, 720, 30, NkPixelFormat::NK_PIXEL_YUV420});
	modes.PushBack({4032, 3024, 30, NkPixelFormat::NK_PIXEL_YUV420});
	const uint32 demandes[3][2] = {{1280, 720}, {800, 600}, {1600, 900}};
	for (int32 i = 0; i < 3; ++i) {
		const int32 rang = NkCameraChooseMode(modes, demandes[i][0], demandes[i][1]);
		NkPrintln("{} x {} : mode {} ({} x {})", demandes[i][0], demandes[i][1], rang, modes[rang].width,
				  modes[rang].height);
	}
	// [/extrait]
	return 0;
}
