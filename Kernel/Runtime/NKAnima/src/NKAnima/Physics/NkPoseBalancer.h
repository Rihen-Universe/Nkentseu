// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnimPhysics/NkPoseBalancer.h
// -----------------------------------------------------------------------------
// M3.4 (NkAnima — physique d'animation façon Cascadeur) : OPTIMISEUR DE POSE
// SOUS CONTRAINTE D'ÉQUILIBRE. Brique 4/6 de M3 (le cœur). Ajuste une pose
// proposée (clip d'animation ou IA) pour ramener le CENTRE DE MASSE (M3.1) au-
// dessus du POLYGONE DE SUPPORT (M3.2/M3.3) — la « signature Cascadeur ».
//
// V1 = correction par décalage horizontal du corps vers le centroïde des appuis,
// pondérée par `strength` (curseur RÉALISME ↔ INTENTION artistique : 0 = pose
// inchangée, 1 = COM ramené sur le centroïde de support). Itérable / lissable.
// ⏳ Raffinements : correction ciblée tronc/bassin (pieds plantés) via la
// hiérarchie du squelette, respect des limites d'angle articulaires (NkIKSystem),
// lissage multi-frame. Pure Foundation : AUCUN GPU, testable headless.
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKPOSEBALANCER_H__
#define __NKENTSEU_NKANIMA_NKPOSEBALANCER_H__

/**
 * @file NkPoseBalancer.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La correction d'équilibre d'une pose : ramener le centre de masse au-dessus des appuis, en glissant le corps
 *        entier ou le seul haut du corps, avec un lissage d'une image à l'autre.
 * @ingroup NKAnima
 */

#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include "NKAnima/Physics/NkPoseMass.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le résultat d'une correction d'équilibre : l'état avant et après, et le décalage appliqué.
		 * @ingroup NKAnima
		 */
		struct NkBalanceCorrection {
				bool wasBalanced = false;			// équilibre AVANT correction
				bool nowBalanced = false;			// équilibre APRÈS
				math::NkVec3f shift{0.f, 0.f, 0.f}; // décalage monde (horizontal) appliqué à la pose
				float32 marginBefore = 0.f;			// marge d'équilibre avant (>0 = équilibré)
				float32 marginAfter = 0.f;			// marge après
		};

		/**
		 * @brief La correction d'équilibre d'une pose (fonctions statiques, sans état).
		 * @ingroup NKAnima
		 */
		struct NkPoseBalancer {
			public:
				/**
				 * @brief Correction grossière : glisse le corps entier vers le centroïde des appuis pour ramener le
				 * centre de masse au-dessus du support.
				 * @param jointWorld Les positions monde des articulations ; modifiées en place.
				 * @param count Le nombre d'articulations.
				 * @param mass Le modèle de masse (NkPoseMass) associé à `jointWorld`.
				 * @param supportPts Les points de contact au sol (NkContactDetector::DetectSupportPoints).
				 * @param supportCount Le nombre de points de contact.
				 * @param strength La part de la correction appliquée, de 0 à 1.
				 * @param groundNormal La normale du sol ; la composante le long d'elle n'est pas touchée.
				 * @return L'état avant et après, et le décalage appliqué.
				 * @note Grossier : tout le personnage glisse. Préférer BalanceByUpperShift dès qu'on connaît les
				 * appuis.
				 */
				static NkBalanceCorrection
				BalanceByShift(math::NkVec3f *jointWorld, int32 count, const NkPoseMass &mass,
							   const math::NkVec3f *supportPts, int32 supportCount, float32 strength,
							   const math::NkVec3f &groundNormal = math::NkVec3f{0.f, 1.f, 0.f});

				/**
				 * @brief Correction à pieds plantés : ne déplace que les articulations non plantées (le haut du corps),
				 * par itérations, sans bouger les appuis.
				 * @param jointWorld Les positions monde des articulations ; modifiées en place.
				 * @param count Le nombre d'articulations.
				 * @param mass Le modèle de masse (NkPoseMass) associé à `jointWorld`.
				 * @param plantedMask Pour chaque articulation, true si c'est un appui fixe à ne pas déplacer.
				 * @param supportPts Les points de contact au sol.
				 * @param supportCount Le nombre de points de contact.
				 * @param strength Le curseur réalisme ou intention, de 0 à 1.
				 * @param maxIters Le nombre d'itérations de convergence (la correction est presque linéaire : 2 ou 3
				 * suffisent).
				 * @param groundNormal La normale du sol.
				 * @return L'état avant et après, et le décalage appliqué.
				 */
				static NkBalanceCorrection
				BalanceByUpperShift(math::NkVec3f *jointWorld, int32 count, const NkPoseMass &mass,
									const bool *plantedMask, const math::NkVec3f *supportPts, int32 supportCount,
									float32 strength, int32 maxIters = 6,
									const math::NkVec3f &groundNormal = math::NkVec3f{0.f, 1.f, 0.f});

				/**
				 * @brief L'auto-test du module, sans carte graphique.
				 * @return true si tous les cas passent.
				 */
				static bool SelfTest();
		};

		/**
		 * @brief Le lissage d'une image à l'autre du décalage d'équilibre, contre les à-coups.
		 * Une instance par personnage ou par piste.
		 * @ingroup NKAnima
		 */
		struct NkBalanceSmoother {
			public:
				/**
				 * @brief Le décalage lissé à appliquer à cette image : se rapproche de `target` d'au plus
				 * `maxDeltaPerFrame` depuis l'image précédente.
				 * @param target Le décalage voulu, dans le monde, en mètres.
				 * @param maxDeltaPerFrame Le pas maximal par image, en mètres.
				 * @return Le décalage lissé, en mètres.
				 */
				math::NkVec3f Smooth(const math::NkVec3f &target, float32 maxDeltaPerFrame);
				/**
				 * @brief Oublie l'image précédente : le prochain Smooth rend directement sa cible.
				 */
				void Reset();

			private:
				math::NkVec3f mPrev{0.f, 0.f, 0.f};
				bool mHas = false;
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKPOSEBALANCER_H__
