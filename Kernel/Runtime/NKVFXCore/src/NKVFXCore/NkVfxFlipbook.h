// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxFlipbook.h : les images animées d'une particule, lues sur une planche (flipbook).

/**
 * @file NkVfxFlipbook.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Quelle image d'une planche une particule montre à son âge, et où cette image se trouve.
 * @defgroup VfxFlipbook Images animées
 * @ingroup NKVFXCore
 *
 * Une planche a colonnes x lignes images, lues de gauche à droite puis de haut en bas. Le module dit QUELLE image
 * montrer et OÙ elle est ; la texture elle-même appartient à l'hôte. Déterministe, sans allocation, sans hôte : le
 * hasard est un tirage fourni par l'appelant.
 *
 * @note Le détail (cadence nulle ou positive, départ au hasard, cases qui se touchent au bit) :
 *       Docs/reference/fr/NKVFXCore/NkVfxModuleFlipbook.md. Banc : tests/test_flipbook.cpp (critères I1 à I6).
 */

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXFLIPBOOK_H__
#define __NKENTSEU_NKVFXCORE_NKVFXFLIPBOOK_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace vfx {

		// ---------------------------------------------------------------------
		// La planche
		// ---------------------------------------------------------------------

		/**
		 * @brief Le plus de colonnes, et de lignes, d'une planche.
		 * @ingroup VfxFlipbook
		 */
		constexpr uint32 NK_VFX_FLIPBOOK_SIDE_MAX = 64u;

		/**
		 * @struct NkVfxModuleFlipbook
		 * @brief Le module des images animées d'un émetteur : la planche, sa cadence, son départ.
		 * @note Cadence nulle : la planche défile une fois sur la vie ; avec `randomStart`, l'image tirée reste la même
		 *       toute la vie (un jeu de variantes : débris, flocons, feuilles).
		 * @ingroup VfxFlipbook
		 */
		struct NkVfxModuleFlipbook {
				bool present = false;	  ///< le module est actif (une ligne dans le texte .nkvfx)
				uint32 columns = 1u;	  ///< 1 à NK_VFX_FLIPBOOK_SIDE_MAX
				uint32 rows = 1u;		  ///< 1 à NK_VFX_FLIPBOOK_SIDE_MAX
				uint32 count = 0u;		  ///< images utilisées depuis la première (0 : colonnes x lignes)
				float32 frameRate = 0.f;  ///< images par seconde (>= 0) ; 0 : la planche une fois sur la vie
				bool randomStart = false; ///< l'image de départ est tirée, une fois par particule
				bool loop = true;		  ///< cadence > 0 : reprend au début (sinon reste sur la dernière)
		};

		/**
		 * @struct NkVfxFrameRect
		 * @brief Le rectangle d'une image sur la planche, en coordonnées de texture [0, 1] x [0, 1].
		 * @note u va vers la droite et v vers le BAS : la ligne 0 est en haut.
		 * @ingroup VfxFlipbook
		 */
		struct NkVfxFrameRect {
				float32 u0 = 0.f; ///< bord gauche
				float32 v0 = 0.f; ///< bord haut
				float32 u1 = 1.f; ///< bord droit
				float32 v1 = 1.f; ///< bord bas
		};

		// ---------------------------------------------------------------------
		// Les calculs
		// ---------------------------------------------------------------------

		/**
		 * @fn NkVfxFlipbookValid
		 * @brief Dit si un module d'images est valide.
		 * @param m Le module à vérifier.
		 * @return Vrai si colonnes et lignes sont dans [1, 64], `count` <= colonnes x lignes, et la cadence finie et >=
		 * 0.
		 * @ingroup VfxFlipbook
		 */
		bool NkVfxFlipbookValid(const NkVfxModuleFlipbook &m) noexcept;

		/**
		 * @fn NkVfxFrameCount
		 * @brief Le nombre d'images jouées.
		 * @param m Le module.
		 * @return `count`, ou colonnes x lignes quand `count` vaut 0 ; 1 pour un module invalide.
		 * @ingroup VfxFlipbook
		 */
		uint32 NkVfxFrameCount(const NkVfxModuleFlipbook &m) noexcept;

		/**
		 * @fn NkVfxFrameAtTime
		 * @brief L'image qu'une particule montre à son âge.
		 * @param m Le module.
		 * @param age L'âge de la particule, en secondes ; négatif ou NaN : comme 0.
		 * @param life La durée de vie de la particule, en secondes.
		 * @param draw Un entier tiré pour CETTE particule ; seul le départ au hasard s'en sert.
		 * @return L'indice de l'image, dans [0, NkVfxFrameCount(m)[.
		 * @ingroup VfxFlipbook
		 */
		uint32 NkVfxFrameAtTime(const NkVfxModuleFlipbook &m, float32 age, float32 life, uint32 draw) noexcept;

		/**
		 * @fn NkVfxFrameRectOf
		 * @brief Le rectangle d'une image sur la planche.
		 * @param m Le module.
		 * @param frame L'indice de l'image ; hors planche : la dernière case jouée.
		 * @return Le rectangle en coordonnées de texture.
		 * @ingroup VfxFlipbook
		 */
		NkVfxFrameRect NkVfxFrameRectOf(const NkVfxModuleFlipbook &m, uint32 frame) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXFLIPBOOK_H__
