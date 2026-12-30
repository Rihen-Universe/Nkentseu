// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxCurve.h : les courbes d'un effet sur la vie d'une particule (taille, vitesse, rotation, couleur).

/**
 * @file NkVfxCurve.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Des clés (instant, valeur) et une interpolation, évaluées sur l'âge relatif d'une particule.
 * @defgroup VfxCurves Courbes d'effet
 * @ingroup NKVFXCore
 *
 * L'instant est l'âge RELATIF de la particule : 0 à sa naissance, 1 à sa mort. Déterministe, sans allocation,
 * sans hôte : des tableaux de taille fixe et NKCore seulement.
 *
 * @note Le détail (les trois interpolations, les bords, pourquoi une clé est atteinte au bit) :
 *       Docs/reference/fr/NKVFXCore/NkVfxCurve.md. Banc : tests/test_curve.cpp (critères C1 à C6).
 */

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXCURVE_H__
#define __NKENTSEU_NKVFXCORE_NKVFXCURVE_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace vfx {

		// ---------------------------------------------------------------------
		// Les clés et l'interpolation
		// ---------------------------------------------------------------------

		/**
		 * @brief Le plus de clés d'une courbe ou d'un dégradé.
		 * @note Huit suffisent à une taille qui gonfle puis retombe, ou à un feu qui passe du blanc au rouge puis au
		 * noir.
		 * @ingroup VfxCurves
		 */
		constexpr uint32 NK_VFX_KEYS_MAX = 8u;

		/**
		 * @enum NkVfxInterpolation
		 * @brief La façon de passer d'une clé à la suivante.
		 * @ingroup VfxCurves
		 */
		enum class NkVfxInterpolation : uint8 {
			NK_VfxInterpolation_Step = 0,	///< la valeur de la clé de gauche, jusqu'à la clé suivante
			NK_VfxInterpolation_Linear = 1, ///< une droite entre deux clés
			NK_VfxInterpolation_Smooth = 2	///< smoothstep entre deux clés : tangentes nulles, aucun dépassement
		};

		/**
		 * @struct NkVfxKey
		 * @brief Une clé d'une courbe réelle : un instant et sa valeur.
		 * @ingroup VfxCurves
		 */
		struct NkVfxKey {
				float32 t = 0.f; ///< [0, 1] l'âge relatif
				float32 v = 0.f; ///< la valeur à cet instant
		};

		// ---------------------------------------------------------------------
		// Les courbes
		// ---------------------------------------------------------------------

		/**
		 * @struct NkVfxCurve
		 * @brief Une courbe de valeurs réelles sur la vie d'une particule.
		 * @note Valide : 1 à NK_VFX_KEYS_MAX clés, d'instants dans [0, 1] strictement croissants (NkVfxCurveValid).
		 * @ingroup VfxCurves
		 */
		struct NkVfxCurve {
				bool present = false; ///< le module est actif (une ligne dans le texte .nkvfx)
				NkVfxInterpolation mode =
					NkVfxInterpolation::NK_VfxInterpolation_Linear; ///< l'interpolation entre clés
				uint32 count = 0u;									///< le nombre de clés utilisées dans `keys`
				NkVfxKey keys[NK_VFX_KEYS_MAX];						///< les clés, dans l'ordre des instants
		};

		/**
		 * @struct NkVfxColorKey
		 * @brief Une clé d'un dégradé : un instant et sa couleur.
		 * @ingroup VfxCurves
		 */
		struct NkVfxColorKey {
				float32 t = 0.f;   ///< [0, 1] l'âge relatif
				uint32 color = 0u; ///< RGBA (0xRRGGBBAA)
		};

		/**
		 * @struct NkVfxGradient
		 * @brief Un dégradé de couleurs RGBA sur la vie ; l'alpha y est une composante comme les autres.
		 * @ingroup VfxCurves
		 */
		struct NkVfxGradient {
				bool present = false; ///< le module est actif (une ligne dans le texte .nkvfx)
				NkVfxInterpolation mode =
					NkVfxInterpolation::NK_VfxInterpolation_Linear; ///< l'interpolation entre clés
				uint32 count = 0u;									///< le nombre de clés utilisées dans `keys`
				NkVfxColorKey keys[NK_VFX_KEYS_MAX];				///< les clés, dans l'ordre des instants
		};

		// ---------------------------------------------------------------------
		// Validation et évaluation
		// ---------------------------------------------------------------------

		/**
		 * @fn NkVfxCurveValid
		 * @brief Dit si une courbe est valide.
		 * @param c La courbe à vérifier.
		 * @return Vrai si elle a 1 à NK_VFX_KEYS_MAX clés, d'instants dans [0, 1] strictement croissants (un NaN n'y
		 *         est jamais), et un mode connu.
		 * @ingroup VfxCurves
		 */
		bool NkVfxCurveValid(const NkVfxCurve &c) noexcept;

		/**
		 * @fn NkVfxGradientValid
		 * @brief Dit si un dégradé est valide, avec la même règle que NkVfxCurveValid.
		 * @param d Le dégradé à vérifier.
		 * @return Vrai si ses clés et son mode sont valides.
		 * @ingroup VfxCurves
		 */
		bool NkVfxGradientValid(const NkVfxGradient &d) noexcept;

		/**
		 * @fn NkVfxEvaluate
		 * @brief La valeur d'une courbe à un âge relatif.
		 * @param c La courbe.
		 * @param t L'âge relatif, de 0 (naissance) à 1 (mort).
		 * @return La valeur interpolée ; hors de [0, 1] ou NaN : la valeur de la clé du bord ; sans clé : 0.
		 * @ingroup VfxCurves
		 */
		float32 NkVfxEvaluate(const NkVfxCurve &c, float32 t) noexcept;

		/**
		 * @fn NkVfxEvaluate
		 * @brief La couleur d'un dégradé à un âge relatif.
		 * @param d Le dégradé.
		 * @param t L'âge relatif, de 0 (naissance) à 1 (mort).
		 * @return La couleur RGBA, chaque composante interpolée puis arrondie au plus proche ; sans clé : 0 (noir
		 *         transparent).
		 * @ingroup VfxCurves
		 */
		uint32 NkVfxEvaluate(const NkVfxGradient &d, float32 t) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXCURVE_H__
