/**
 * @file NkSfxRender.h
 * @brief Joue une recette hors ligne, dans un NkAudioSample que NKAudio lit, mélange ou écrit en WAV.
 * @details Même recette, même graine, mêmes paramètres : les mêmes octets. Une recette en boucle rend un tour exact :
 * la fin se raccorde au début, sans fondu, parce que toutes les sources font un nombre entier de tours et que les
 *          filtres et les effets ont déjà tourné avant le tour gardé.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSFXCORE_NKSFXRENDER_H__
#define __NKENTSEU_NKSFXCORE_NKSFXRENDER_H__

#include "NKAudio/NkAudio.h"
#include "NKCore/NkTypes.h"
#include "NKSFXCore/NkSfxRecipe.h"

namespace nkentseu {
	namespace sfx {

		/// @brief La valeur qu'un hôte donne à un paramètre de la recette.
		struct NkSfxParameterValue {
				char name[NK_SFX_NAME_MAX] = {}; ///< le nom du paramètre
				float32 value = 0.f;			 ///< la valeur au début du rendu, ramenée dans les bornes du paramètre
				float32 endValue = 0.f;			 ///< la valeur à la fin ; égale à `value`, sauf pour un passage
		};

		/// @brief Ce qui change d'un rendu à l'autre.
		struct NkSfxRenderSettings {
				uint32 seed = 1u;								 ///< la variante
				const NkSfxParameterValue *parameters = nullptr; ///< les paramètres réglés ; les autres ont leur défaut
				uint32 parameterCount = 0u;						 ///< le nombre de paramètres réglés
				const char *directory = nullptr; ///< le dossier de la recette, d'où partent ses échantillons
				/// @brief En secondes ; > 0 : un passage de cette durée, avec un début et une fin, tiré d'une boucle.
				float32 passageDuration = 0.f;
				uint32 extraWarmup = 0u;				  ///< des tours de préchauffe en plus, pour les bancs
				memory::NkAllocator *allocator = nullptr; ///< l'allocateur du son rendu ; nul : l'allocateur global
		};

		/// @brief Ce qu'un rendu dit de lui-même.
		struct NkSfxRenderReport {
				float32 mixPeakDb = -200.f; ///< la crête du mélange avant le plafond, en dBFS
				float32 reductionDb = 0.f;	///< ce que le plafond a retiré, en décibels (0 : rien)
				char reason[192] = {};		///< la raison d'un échec
		};

		/// @brief Rend une recette.
		/// @param recipe La recette ; elle est vérifiée avant le rendu.
		/// @param settings La graine, les paramètres du jeu et le dossier des échantillons.
		/// @param output Reçoit le son, à libérer par audio::NkAudioLoader::Free ; invalide en cas d'échec.
		/// @param report Facultatif : reçoit les mesures, ou la raison de l'échec.
		/// @return Vrai si le son est rendu.
		/// @note Le plafond de la recette est tenu par une baisse du son entier, jamais par un écrêtage.
		bool NkSfxRender(const NkSfxRecipe &recipe, const NkSfxRenderSettings &settings, audio::NkAudioSample &output,
						 NkSfxRenderReport *report = nullptr);

	} // namespace sfx
} // namespace nkentseu

#endif // __NKENTSEU_NKSFXCORE_NKSFXRENDER_H__
