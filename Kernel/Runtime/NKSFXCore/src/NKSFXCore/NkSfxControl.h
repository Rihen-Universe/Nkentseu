/**
 * @file NkSfxControl.h
 * @brief Ce qui bouge dans une couche pendant un rendu : hauteur, volume, filtre et débit, à chaque instant.
 * @details Interne au module. Les courbes, les ondulations, les liens avec le jeu et le hasard s'additionnent dans
 * leurs unités, puis deviennent des multiplicateurs rangés tous les NK_SFX_CONTROL_STEP échantillons. Entre deux
 *          points, une droite : le volume ne fait jamais de marche.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSFXCORE_NKSFXCONTROL_H__
#define __NKENTSEU_NKSFXCORE_NKSFXCONTROL_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKSFXCore/NkSfxRecipe.h"

namespace nkentseu {
	namespace sfx {

		/// @brief Les échantillons entre deux points de contrôle.
		constexpr uint32 NK_SFX_CONTROL_STEP = 32u;

		/// @brief La valeur d'un paramètre pendant le rendu, du début à la fin.
		struct NkSfxParameterRamp {
				float32 from = 0.f; ///< au début
				float32 to = 0.f;	///< à la fin
		};

		/// @brief Ce que les couches d'un même rendu partagent.
		struct NkSfxRenderContext {
				const NkSfxRecipe *recipe = nullptr;			 ///< la recette
				NkSfxParameterRamp ramps[NK_SFX_PARAMETERS_MAX]; ///< les paramètres, dans l'ordre de la recette
				const char *directory = nullptr;				 ///< le dossier des échantillons
				float32 sampleRate = 48000.f;					 ///< en hertz
				uint32 channels = 1u;							 ///< 1 ou 2
				uint32 frames = 0u;								 ///< la longueur du rendu
				bool loop = false;								 ///< le rendu est un tour de boucle
				uint32 extraWarmup = 0u;						 ///< des tours de préchauffe en plus
				float32 commonPitch = 0.f;						 ///< le hasard commun, en demi-tons
				float32 commonVolume = 0.f;						 ///< le hasard commun, en décibels
		};

		/// @brief Les multiplicateurs d'une couche, d'un bout à l'autre de sa vie.
		class NkSfxControl {
			public:
				/// @brief Calcule tous les points de contrôle.
				/// @param context Le rendu.
				/// @param layer La couche.
				/// @param seed La graine de la couche pour cette variante.
				/// @param start Le rang du premier échantillon de la couche dans le rendu.
				/// @param frames La longueur de la couche, en échantillons.
				void Build(const NkSfxRenderContext &context, const NkSfxLayer &layer, uint64 seed, uint32 start,
						   uint32 frames);

				/// @brief Le multiplicateur d'une cible à un échantillon.
				/// @param target La cible.
				/// @param frame Le rang de l'échantillon dans la couche.
				/// @return Un rapport de fréquence ou de débit, ou un gain.
				float32 At(NkSfxTarget target, uint32 frame) const noexcept;

				/// @brief Dit si une cible change pendant la couche.
				/// @param target La cible.
				/// @return Vrai si elle bouge.
				bool Moves(NkSfxTarget target) const noexcept;

			private:
				NkVector<float32> mNodes[NK_SFX_TARGET_COUNT]; ///< les points, par cible
				bool mMoves[NK_SFX_TARGET_COUNT] = {};		   ///< la cible change
				uint32 mFrames = 0u;						   ///< la longueur de la couche
		};

	} // namespace sfx
} // namespace nkentseu

#endif // __NKENTSEU_NKSFXCORE_NKSFXCONTROL_H__
