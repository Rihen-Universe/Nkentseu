// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxFlipbook.h
// =============================================================================
// Description :
//   LES IMAGES ANIMÉES d'une particule (11/12/2026, vfx-7, lot 2 de Tests/agents_14-10/PLAN_vfx.md, section 3) : une
//   PLANCHE de colonnes x lignes images (lues de gauche à droite, puis de haut en bas), une CADENCE, une image de
//   départ AU HASARD. Le module dit QUELLE image une particule montre à son âge, et OÙ elle est sur la planche ; la
//   texture elle-même appartient à l'hôte (le dessin léger d'Unkeny, le dessin complet de NKVFX).
//   - Cadence nulle : la planche défile UNE fois sur la vie de la particule (image = partie entière de âge/vie x
//     nombre). Avec le hasard, l'image tirée RESTE la même toute la vie : la planche est alors un jeu de variantes
//     (débris, flocons, feuilles).
//   - Cadence positive (images par seconde) : l'image avance avec l'âge, à partir de l'image de départ (0, ou tirée
//     au hasard) ; en boucle elle reprend au début, sinon elle reste sur la dernière.
//
// Caractéristiques :
//   - DÉTERMINISTE, SANS ALLOCATION, SANS HÔTE ; le hasard est un TIRAGE fourni par l'appelant (le producteur le tire de
//     l'indice de naissance de la particule : un plafond qui mord ne décale pas les images des suivantes).
//   - Les cases de la planche se touchent AU BIT : le bord droit d'une case est le bord gauche de la suivante (même
//     calcul), le bord de la planche est exactement 0 et 1 (aucune couture).
//
// Banc : tests/test_flipbook.cpp (NKVFXCore_Tests, critères I1 à I6).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXFLIPBOOK_H__
#define __NKENTSEU_NKVFXCORE_NKVFXFLIPBOOK_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace vfx {

		/// Le plus de colonnes (et de lignes) d'une planche.
		constexpr uint32 NK_VFX_FLIPBOOK_SIDE_MAX = 64u;

		struct NkVfxModuleFlipbook {
				bool present = false;
				uint32 columns = 1u;  ///< 1 à NK_VFX_FLIPBOOK_SIDE_MAX
				uint32 rows = 1u;	   ///< 1 à NK_VFX_FLIPBOOK_SIDE_MAX
				uint32 count = 0u;	   ///< images utilisées depuis la première (0 : colonnes x lignes)
				float32 frameRate = 0.f; ///< images par seconde (>= 0) ; 0 : la planche une fois sur la vie
				bool randomStart = false;   ///< l'image de départ est tirée (par particule)
				bool loop = true;	   ///< cadence > 0 : reprend au début (sinon reste sur la dernière)
		};

		/// Le rectangle d'une image sur la planche, en coordonnées de texture : u vers la droite, v vers le BAS (la
		/// ligne 0 est en haut), [0, 1] x [0, 1].
		struct NkVfxFrameRect {
				float32 u0 = 0.f;
				float32 v0 = 0.f;
				float32 u1 = 1.f;
				float32 v1 = 1.f;
		};

		/// Vrai si colonnes et lignes sont dans [1, 64], nombre <= colonnes x lignes, cadence finie et >= 0.
		bool NkVfxFlipbookValid(const NkVfxModuleFlipbook &m) noexcept;

		/// Le nombre d'images jouées (nombre, ou colonnes x lignes) ; 1 pour un module invalide.
		uint32 NkVfxFrameCount(const NkVfxModuleFlipbook &m) noexcept;

		/// L'image montrée à l'âge `age` (s) d'une particule de vie `vie` (s), dans [0, total[. `tirage` : un entier
		/// tiré pour CETTE particule (seul le hasard s'en sert). Âge négatif ou NaN : comme 0.
		uint32 NkVfxFrameAtTime(const NkVfxModuleFlipbook &m, float32 age, float32 life, uint32 draw) noexcept;

		/// Le rectangle de l'image `image` (hors planche : la dernière case jouée).
		NkVfxFrameRect NkVfxFrameRectOf(const NkVfxModuleFlipbook &m, uint32 frame) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXFLIPBOOK_H__
