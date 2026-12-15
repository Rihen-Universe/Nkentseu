#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkHarmonyPhotoBridge.h — HarmonyOS : ce que seul ArkTS sait faire pour la photo.
//
// Le sélecteur de photos et la question de permission n'existent que côté ArkTS. NkHarmonyBridge.ts (NKWindow) donne au
// natif deux fonctions au démarrage (nkPhotoInstaller) ; le jeu les appelle depuis son thread, elles s'exécutent sur
// celui de l'interface. Les réponses reviennent :
//   - l'image : par le fichier <dossier>/<nom>.choix, comme sous Android (voir NkPhotoPicker) ;
//   - la permission, l'arrière-plan et la rotation de l'écran : par nkPhotoPermission, nkPhotoArrierePlan et
//     nkPhotoRotation.
// Sans le pont ArkTS (application qui ne l'embarque pas), tout répond non, et le jeu le sait.
//
// Pas de bibliothèque native pour la permission ni pour l'écran (libability_access_control, libnative_display_manager) :
// l'émulateur de la version 12 ne les a pas, et une seule bibliothèque absente empêche TOUTE l'application de partir.
// =============================================================================

#include "NKCamera/NkCameraTypes.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {

	/// Le pont ArkTS s'est présenté : le sélecteur et la question de permission sont possibles.
	bool NkHarmonyPhotoReady();

	/// Dossier privé de l'application (context.filesDir), donné par ArkTS. Vide tant que le pont n'est pas posé.
	NkString NkHarmonyPhotoFilesDir();

	/// Demande au pont d'ouvrir le sélecteur. Faux : personne n'a pris la demande.
	bool NkHarmonyPhotoPick(const NkString &folder, const NkString &slot, uint32 maxSide, uint32 maxCount);

	/// État de ohos.permission.CAMERA, relu par ArkTS au démarrage et à chaque retour devant (réglages du téléphone).
	NkCameraPermission NkHarmonyCameraPermission();
	bool NkHarmonyAskCamera();

	/// Rotation de l'écran, en degrés : 0, 90, 180 ou 270.
	int32 NkHarmonyDisplayRotation();

	/// La fenêtre de l'application est cachée.
	bool NkHarmonyInBackground();

} // namespace nkentseu
