/**
 * @file NkSfxMeasure.h
 * @brief Les mesures d'un son rendu : crête, niveau, bords, couture de boucle, empreinte.
 * @details Elles disent si un son est propre, jamais s'il est beau : cela, il faut l'écouter.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSFXCORE_NKSFXMEASURE_H__
#define __NKENTSEU_NKSFXCORE_NKSFXMEASURE_H__

#include "NKAudio/NkAudio.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace sfx {

		/// @brief Les mesures d'un son.
		struct NkSfxMeasure {
				float32 peakDb = -200.f;	///< la crête, en dBFS
				float32 rmsDb = -200.f;		///< le niveau moyen, en dBFS
				float32 firstSample = 0.f;	///< la plus grande valeur absolue du premier instant, tous canaux
				float32 lastSample = 0.f;	///< la plus grande valeur absolue du dernier instant, tous canaux
				float32 meanOffset = 0.f;	///< la plus grande moyenne d'un canal, en valeur absolue
				float32 seamRatio = 0.f;	///< la cassure de la couture sur la plus forte du son (voir la note)
				float32 brightnessHz = 0.f; ///< les passages par zéro, en hertz : haut, le son est clair
				uint64 fingerprint = 0u;	///< l'empreinte de tous les bits du son
		};

		/// @brief Mesure un son.
		/// @param sample Le son ; invalide, toutes les mesures gardent leur défaut.
		/// @return Les mesures.
		/// @note La cassure est l'écart au prolongement en ligne droite des deux échantillons d'avant. Jusqu'à 1,
		/// la couture ne casse pas plus que le son lui-même. Elle n'a de sens que pour une boucle.
		NkSfxMeasure NkSfxMeasureSample(const audio::NkAudioSample &sample) noexcept;

	} // namespace sfx
} // namespace nkentseu

#endif // __NKENTSEU_NKSFXCORE_NKSFXMEASURE_H__
