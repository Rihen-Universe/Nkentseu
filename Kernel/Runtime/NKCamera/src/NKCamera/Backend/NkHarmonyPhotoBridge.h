// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkHarmonyPhotoBridge.h
// =============================================================================
// Description :
//   HarmonyOS, ce que seul ArkTS sait faire pour la photo (sélecteur, permission, écran).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkHarmonyPhotoBridge.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les fonctions du pont ArkTS de HarmonyOS : sélecteur de photos, permission de la caméra, rotation de l'écran
 *        et passage à l'arrière-plan.
 * @ingroup CameraBackends
 *
 * Le sélecteur de photos et la question de permission n'existent que côté ArkTS. NkHarmonyBridge.ts (NKWindow) donne au
 * natif deux fonctions au démarrage (nkPhotoInstaller) ; le jeu les appelle depuis son thread, elles s'exécutent sur
 * celui de l'interface. Les réponses reviennent :
 *   - l'image : par le fichier <dossier>/<nom>.choix, comme sous Android (voir NkPhotoPicker) ;
 *   - la permission, l'arrière-plan et la rotation de l'écran : par nkPhotoPermission, nkPhotoArrierePlan et
 *     nkPhotoRotation.
 * Sans le pont ArkTS (application qui ne l'embarque pas), tout répond non, et le jeu le sait.
 *
 * Pas de bibliothèque native pour la permission ni pour l'écran (libability_access_control, libnative_display_manager)
 * : l'émulateur de la version 12 ne les a pas, et une seule bibliothèque absente empêche TOUTE l'application de partir.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKHARMONYPHOTOBRIDGE_H__
#define __NKENTSEU_NKCAMERA_NKHARMONYPHOTOBRIDGE_H__

#include "NKCamera/NkCameraTypes.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {

	/**
	 * @fn NkHarmonyPhotoReady
	 * @brief Le pont ArkTS s'est présenté : le sélecteur et la question de permission sont possibles.
	 * @return vrai si le pont ArkTS est posé
	 * @ingroup CameraBackends
	 */
	bool NkHarmonyPhotoReady();

	/**
	 * @fn NkHarmonyPhotoFilesDir
	 * @brief Dossier privé de l'application (context.filesDir), donné par ArkTS. Vide tant que le pont n'est pas posé.
	 * @return le dossier privé ; vide sans le pont
	 * @ingroup CameraBackends
	 */
	NkString NkHarmonyPhotoFilesDir();

	/**
	 * @fn NkHarmonyPhotoPick
	 * @brief Demande au pont d'ouvrir le sélecteur. Faux : personne n'a pris la demande.
	 * @param folder le dossier privé où écrire la réponse
	 * @param slot le nom du choix
	 * @param maxSide le grand côté des images gardées
	 * @param maxCount le nombre d'images ; 0 compte pour 1
	 * @return vrai si la demande est partie vers ArkTS
	 * @ingroup CameraBackends
	 */
	bool NkHarmonyPhotoPick(const NkString &folder, const NkString &slot, uint32 maxSide, uint32 maxCount);

	/**
	 * @fn NkHarmonyCameraPermission
	 * @brief État de ohos.permission.CAMERA, relu par ArkTS au démarrage et à chaque retour devant (réglages du
	 * téléphone).
	 * @return l'état de la permission
	 * @ingroup CameraBackends
	 */
	NkCameraPermission NkHarmonyCameraPermission();
	/**
	 * @fn NkHarmonyAskCamera
	 * @brief Pose la question de permission par ArkTS ; la permission passe à NK_CameraPermission_Pending jusqu'à la
	 * réponse.
	 * @return vrai si la question est partie ; faux sans le pont
	 * @ingroup CameraBackends
	 */
	bool NkHarmonyAskCamera();

	/**
	 * @fn NkHarmonyDisplayRotation
	 * @brief Rotation de l'écran, en degrés : 0, 90, 180 ou 270.
	 * @return la rotation, en degrés
	 * @ingroup CameraBackends
	 */
	int32 NkHarmonyDisplayRotation();

	/**
	 * @fn NkHarmonyInBackground
	 * @brief La fenêtre de l'application est cachée.
	 * @return vrai si la fenêtre est cachée
	 * @ingroup CameraBackends
	 */
	bool NkHarmonyInBackground();

} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKHARMONYPHOTOBRIDGE_H__
