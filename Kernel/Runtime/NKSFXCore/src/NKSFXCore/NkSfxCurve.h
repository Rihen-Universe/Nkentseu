/**
 * @file NkSfxCurve.h
 * @brief Des clés (position, valeur) et une interpolation : ce qui change dans un son, selon le temps ou selon le jeu.
 * @details La même courbe sert à deux choses : sur la vie d'une couche, la position est l'instant relatif (0 au début,
 *          1 à la fin) ; sur un paramètre du jeu, la position est la valeur du paramètre (une vitesse, une force).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSFXCORE_NKSFXCURVE_H__
#define __NKENTSEU_NKSFXCORE_NKSFXCURVE_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace sfx {

		/// @brief Le plus de clés d'une courbe.
		constexpr uint32 NK_SFX_KEYS_MAX = 8u;

		/// @brief La façon de passer d'une clé à la suivante.
		enum class NkSfxInterpolation : uint8 {
			NK_SfxInterpolation_Step = 0,	///< la valeur de la clé de gauche (« palier » dans le texte)
			NK_SfxInterpolation_Linear = 1, ///< une droite entre deux clés (« lineaire »)
			NK_SfxInterpolation_Smooth = 2	///< une transition aux tangentes nulles (« lisse »)
		};

		/// @brief Une clé : une position et sa valeur.
		struct NkSfxKey {
				float32 position = 0.f; ///< l'instant relatif, ou la valeur du paramètre
				float32 value = 0.f;	///< la valeur à cette position
		};

		/// @brief Une courbe de valeurs réelles.
		/// @note Valide : 1 à NK_SFX_KEYS_MAX clés finies, aux positions strictement croissantes.
		struct NkSfxCurve {
				NkSfxInterpolation mode = NkSfxInterpolation::NK_SfxInterpolation_Linear; ///< l'interpolation
				uint32 count = 0u;				///< le nombre de clés utilisées
				NkSfxKey keys[NK_SFX_KEYS_MAX]; ///< les clés, dans l'ordre
		};

		/// @brief Dit si une courbe est valide.
		/// @param curve La courbe à vérifier.
		/// @return Vrai si elle a 1 à NK_SFX_KEYS_MAX clés finies, aux positions croissantes, et un mode connu.
		bool NkSfxCurveValid(const NkSfxCurve &curve) noexcept;

		/// @brief La valeur d'une courbe à une position.
		/// @param curve La courbe.
		/// @param position L'instant relatif ou la valeur du paramètre.
		/// @return La valeur interpolée ; hors des clés, la valeur de la clé du bord ; sans clé, 0.
		float32 NkSfxEvaluate(const NkSfxCurve &curve, float32 position) noexcept;

	} // namespace sfx
} // namespace nkentseu

#endif // __NKENTSEU_NKSFXCORE_NKSFXCURVE_H__
