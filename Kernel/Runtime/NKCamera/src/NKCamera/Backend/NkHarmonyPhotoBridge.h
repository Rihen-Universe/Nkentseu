#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkHarmonyPhotoBridge.h — ce que le natif demande à ArkTS pour les photos (HarmonyOS)
//
// ⚠️ LE PONT N'EST PAS ENCORE POSÉ (15/12/2026) : le sélecteur (photoAccessHelper.PhotoViewPicker) vit côté ArkTS, et
// NkHarmonyBridge.ts ne l'ouvre pas encore. Ces deux fonctions le disent au lieu de faire semblant : Launch() échoue et
// le jeu reçoit NK_PHOTO_ERROR_NO_PICKER. À faire : voir ROADMAP.md et l'état de l'agent unkeny-photo-1.
// =============================================================================

#include "NKContainers/String/NkString.h"

namespace nkentseu {

	/// Dossier privé de l'application (context.filesDir), donné par ArkTS. Vide tant que le pont n'est pas posé.
	inline NkString NkHarmonyPhotoFilesDir() {
		return NkString();
	}

	/// Demande au pont d'ouvrir le sélecteur. Faux : personne n'a pris la demande.
	inline bool NkHarmonyPhotoPick(const NkString &folder, const NkString &slot, uint32 maxSide, uint32 maxCount) {
		(void)folder;
		(void)slot;
		(void)maxSide;
		(void)maxCount;
		return false;
	}

} // namespace nkentseu
