// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxKernel2D.h : trois calculs purs des effets, sans hôte (lumière émise, distorsion de chaleur, ruban).

/**
 * @file NkVfxKernel2D.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le noyau sans hôte des effets : regrouper des braises en lumières, déformer par la chaleur, border un ruban.
 * @defgroup VfxKernel2D Noyau 2D des effets
 * @ingroup NKVFXCore
 *
 * Tout hôte peut appeler ces calculs : un dessin léger sur le processeur, ou NKVFX, le dessin complet sur la carte
 * graphique. Aucune scène, aucun ECS, aucune liste de dessin : NKCore et NKMath seulement. Déterministes (même entrée,
 * mêmes octets en sortie) et sans allocation (la sortie est fournie par l'appelant).
 *
 * @note Le détail (pourquoi l'énergie est conservée quand le plafond mord, le champ nul sur le bord, les onglets) :
 *       Docs/reference/fr/NKVFXCore/NkVfxLightGroup.md. Banc : tests/test_kernel.cpp (critères N1 à N7).
 */

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXKERNEL2D_H__
#define __NKENTSEU_NKVFXCORE_NKVFXKERNEL2D_H__

#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace vfx {

		// ---------------------------------------------------------------------
		// La lumière émise
		// ---------------------------------------------------------------------

		/**
		 * @struct NkVfxEmission
		 * @brief Une particule qui émet : sa position et l'énergie qu'elle donne.
		 * @note L'énergie est la couleur linéaire fois l'intensité, déjà pondérée par l'alpha : une braise qui s'éteint
		 *       donne moins.
		 * @ingroup VfxKernel2D
		 */
		struct NkVfxEmission {
				float32 x = 0.f; ///< position
				float32 y = 0.f; ///< position
				float32 r = 0.f; ///< énergie rouge
				float32 g = 0.f; ///< énergie verte
				float32 b = 0.f; ///< énergie bleue
		};

		/**
		 * @struct NkVfxLightGroup
		 * @brief Un groupe de braises devenu UNE lumière.
		 * @ingroup VfxKernel2D
		 */
		struct NkVfxLightGroup {
				float32 x = 0.f;	  ///< barycentre de l'énergie
				float32 y = 0.f;	  ///< barycentre de l'énergie
				float32 r = 0.f;	  ///< somme des énergies rouges
				float32 g = 0.f;	  ///< somme des énergies vertes
				float32 b = 0.f;	  ///< somme des énergies bleues
				float32 weight = 0.f; ///< r + g + b : ce qui ordonne les groupes quand le plafond mord
				uint32 count = 0u;	  ///< braises du groupe, fusions comprises
				int32 cx = 0;		  ///< colonne de la cellule d'origine (l'ordre de sortie, stable)
				int32 cy = 0;		  ///< ligne de la cellule d'origine
		};

		/**
		 * @struct NkVfxGroupingStats
		 * @brief Le compte d'un regroupement : rien ne disparaît sans être compté.
		 * @ingroup VfxKernel2D
		 */
		struct NkVfxGroupingStats {
				uint32 points = 0u;		///< braises retenues (énergie > 0)
				uint32 groups = 0u;		///< groupes rendus
				uint32 merged = 0u;		///< groupes écartés par le plafond, versés dans le plus proche gardé
				uint32 overflowed = 0u; ///< braises tombées hors du travail (plus de NK_VFX_WORKING_GROUPS cellules)
		};

		/**
		 * @brief Les cellules distinctes suivies à la fois.
		 * @note Au-delà, une braise rejoint le groupe le plus proche, et elle est comptée dans `overflowed`.
		 * @ingroup VfxKernel2D
		 */
		constexpr uint32 NK_VFX_WORKING_GROUPS = 64u;

		/**
		 * @fn NkVfxGroupEmissions
		 * @brief Regroupe des émissions par cellules carrées, une lumière par groupe.
		 * @param pts Les émissions.
		 * @param n Le nombre d'émissions dans `pts`.
		 * @param cell Le côté d'une cellule, dans l'unité des positions.
		 * @param output Reçoit les groupes, rangés par cellule (cy puis cx).
		 * @param max Le plus de groupes écrits dans `output`.
		 * @param stats Reçoit le compte du regroupement ; facultatif.
		 * @param conserve Vrai : un groupe écarté par le plafond est versé dans le plus proche gardé (l'énergie est
		 *        conservée). Faux : il est jeté, l'ancienne façon naïve dont seule la contre-épreuve du banc se sert.
		 * @return Le nombre de groupes écrits.
		 * @ingroup VfxKernel2D
		 */
		uint32 NkVfxGroupEmissions(const NkVfxEmission *pts, uint32 n, float32 cell, NkVfxLightGroup *output,
								   uint32 max, NkVfxGroupingStats *stats = nullptr, bool conserve = true) noexcept;

		// ---------------------------------------------------------------------
		// La distorsion de chaleur
		// ---------------------------------------------------------------------

		/**
		 * @struct NkVfxDistortionZone
		 * @brief Une zone de distorsion, dans le repère où l'on déplace.
		 * @note Par exemple l'écran de l'hôte, en pixels, y vers le BAS. Le noyau ne sait pas ce qu'on déplace :
		 *       sommets, UV ou pixels.
		 * @ingroup VfxKernel2D
		 */
		struct NkVfxDistortionZone {
				float32 x0 = 0.f;		///< le rectangle [x0, x1] x [y0, y1]
				float32 y0 = 0.f;		///< haut du rectangle
				float32 x1 = 0.f;		///< droite du rectangle
				float32 y1 = 0.f;		///< le BAS : le pied de la colonne chaude
				float32 strength = 0.f; ///< amplitude maximale du déplacement
				float32 length = 1.f;	///< longueur d'onde des ondulations
				float32 speed = 0.f;	///< vitesse de montée des ondulations, en unités par seconde
				float32 edge = 0.5f;	///< ]0, 1] : la part de la demi-largeur (et du haut) où le champ s'estompe
				float32 time = 0.f;		///< secondes de l'horloge de l'hôte (pas fixe compté, jamais l'horloge murale)
				float32 phase = 0.f;	///< tirée de la graine : deux feux voisins ne battent pas ensemble
		};

		/**
		 * @fn NkVfxSeedPhase
		 * @brief La phase tirée d'une graine.
		 * @param seed La graine.
		 * @return Une phase dans [0, 2 pi[ ; même graine, même phase sur toute machine (hachage entier).
		 * @ingroup VfxKernel2D
		 */
		float32 NkVfxSeedPhase(uint32 seed) noexcept;

		/**
		 * @fn NkVfxInZone
		 * @brief Dit si un point est dans le rectangle de la zone.
		 * @param z La zone.
		 * @param x Abscisse du point.
		 * @param y Ordonnée du point.
		 * @return Vrai si le point est dans le rectangle, bords compris.
		 * @ingroup VfxKernel2D
		 */
		bool NkVfxInZone(const NkVfxDistortionZone &z, float32 x, float32 y) noexcept;

		/**
		 * @fn NkVfxDistortionOffset
		 * @brief Le déplacement de chaleur en un point.
		 * @param z La zone.
		 * @param x Abscisse du point.
		 * @param y Ordonnée du point.
		 * @return Le déplacement : nul hors du rectangle et EXACTEMENT nul sur son bord (smoothstep), |d| <= 1,1 x
		 *         `strength`.
		 * @note Le zéro exact sur le bord laisse une géométrie coupée le long du bord se recoller sans fissure.
		 * @ingroup VfxKernel2D
		 */
		math::NkVec2f NkVfxDistortionOffset(const NkVfxDistortionZone &z, float32 x, float32 y) noexcept;

		// ---------------------------------------------------------------------
		// Le ruban
		// ---------------------------------------------------------------------

		/**
		 * @brief Le plus de points d'un ruban construit en une fois.
		 * @ingroup VfxKernel2D
		 */
		constexpr uint32 NK_VFX_RIBBON_POINTS_MAX = 64u;

		/**
		 * @fn NkVfxBuildRibbon
		 * @brief Les deux bords d'un ruban le long d'une polyligne.
		 * @param pts Les points, du plus récent au plus ancien ; au plus NK_VFX_RIBBON_POINTS_MAX sont lus.
		 * @param halfWidths La demi-largeur du ruban en chaque point.
		 * @param n Le nombre de points.
		 * @param maxMiter L'onglet d'un coude est borné à `maxMiter` fois la demi-largeur : un coude en épingle ne
		 * lance pas une pointe à l'infini.
		 * @param left Reçoit le bord gauche.
		 * @param right Reçoit le bord droit.
		 * @param source Reçoit, pour chaque sortie k, l'indice du point d'entrée dont elle vient ; facultatif.
		 * @return Le nombre de paires écrites ; 0 s'il y a moins de deux points distincts.
		 * @note Un point confondu avec le précédent gardé (à moins de 1e-6) est sauté : aucun NaN.
		 * @ingroup VfxKernel2D
		 */
		uint32 NkVfxBuildRibbon(const math::NkVec2f *pts, const float32 *halfWidths, uint32 n, float32 maxMiter,
								math::NkVec2f *left, math::NkVec2f *right, uint32 *source = nullptr) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXKERNEL2D_H__
