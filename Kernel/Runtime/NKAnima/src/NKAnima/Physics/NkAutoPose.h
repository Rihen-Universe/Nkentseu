// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnimPhysics/NkAutoPose.h
// -----------------------------------------------------------------------------
// M3.5 (NkAnima — physique d'animation façon Cascadeur) : AUTO-POSING. Brique 5/6.
// Génère des poses INTERMÉDIAIRES physiquement plausibles entre deux clés : au lieu
// d'un simple lerp (qui peut faire basculer le personnage), on interpole PUIS on
// passe la pose par le correcteur d'équilibre (M3.4, NkPoseBalancer) → l'entre-deux
// reste en équilibre. Pondération réglable (curseur intention artistique ↔ physique).
// Pure Foundation (NKMath + NKContainers) : AUCUN GPU, testable headless.
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKAUTOPOSE_H__
#define __NKENTSEU_NKANIMA_NKAUTOPOSE_H__

/**
 * @file NkAutoPose.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La pose automatique : une interpolation entre deux poses, corrigée pour que la pose intermédiaire reste en
 *        équilibre.
 * @ingroup NKAnima
 */

#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKAnima/Physics/NkPoseMass.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief L'interpolation de poses corrigée pour l'équilibre (positions monde des articulations).
		 * @ingroup NKAnima
		 */
		struct NkAutoPose {
			public:
				/**
				 * @brief Interpole entre `poseA` et `poseB` (positions monde, linéairement) à `t`, puis corrige
				 * l'équilibre de la pose obtenue. Avec `plantedMask`, les appuis plantés restent fixes et le reste du
				 * corps se décale ; sans, tout le corps se décale.
				 * @param poseA La première pose : `count` positions monde.
				 * @param poseB La seconde pose : `count` positions monde.
				 * @param count Le nombre d'articulations.
				 * @param t La position entre les deux poses, de 0 (poseA) à 1 (poseB).
				 * @param mass Les masses des articulations (NkPoseMass), pour le centre de masse.
				 * @param plantedMask Les articulations plantées (`count` booléens), ou nullptr pour décaler tout le
				 * corps.
				 * @param supportPts Les points d'appui au sol, dans le monde.
				 * @param supportCount Le nombre de points d'appui.
				 * @param balanceStrength Le dosage, de 0 (interpolation brute) à 1 (centre de masse ramené sur le
				 * support).
				 * @param out Reçoit la pose corrigée (redimensionnée à `count`).
				 * @param groundNormal La normale du sol (+Y par défaut).
				 */
				static void BlendBalanced(const math::NkVec3f *poseA, const math::NkVec3f *poseB, int32 count,
										  float32 t, const NkPoseMass &mass, const bool *plantedMask,
										  const math::NkVec3f *supportPts, int32 supportCount, float32 balanceStrength,
										  NkVector<math::NkVec3f> &out,
										  const math::NkVec3f &groundNormal = math::NkVec3f{0.f, 1.f, 0.f});

				/**
				 * @brief L'auto-test du module, sans carte graphique.
				 * @return true si tous les cas passent.
				 */
				static bool SelfTest();
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKAUTOPOSE_H__
