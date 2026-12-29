// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// Motion/ — la couche trajectoire (spline + suivi), le premier des trois etages de Cascadeur.
// =============================================================================
// NKAnima/NkMotionPath.h
// -----------------------------------------------------------------------------
// ANIMATION PAR TRAÇAGE DE COURBE (NkAnima). On trace une COURBE dans la scène
// (points de contrôle) et une cible la suit dans le temps ; selon le mode, la cible
// pilote : le RIG ENTIER (root global), un SEUL OS, ou un EFFECTEUR IK (→ NkIKSystem
// fait suivre toute la chaîne d'os naturellement).
//
//   • NkMotionCurve  — spline Catmull-Rom (passe par les points de contrôle),
//                      échantillonnage position + tangente + reparamétrage par
//                      longueur d'arc (vitesse constante), ouverte ou fermée.
//   • NkPathFollow   — playhead : avance de `dt` à `speed`, renvoie la cible
//                      (position + direction) sur la courbe ; loop/ping-pong.
//
// Pure Foundation (NKMath + NKContainers) : AUCUN GPU, testable headless. Le rendu
// de la courbe (debug) et le solveur IK sont chez le consommateur (éditeur NkAnima).
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKMOTIONPATH_H__
#define __NKENTSEU_NKANIMA_NKMOTIONPATH_H__

/**
 * @file NkMotionPath.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les trajectoires : une courbe lisse (Catmull-Rom) tracée dans la scène, et une tête de lecture qui la suit
 *        dans le temps (position, rotation, échelle).
 * @ingroup NKAnima
 */

#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include "NKMath/NkQuat.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Une courbe lisse (Catmull-Rom) qui passe par une liste de points de contrôle.
		 * @ingroup NKAnima
		 */
		struct NkMotionCurve {
			public:
				NkVector<math::NkVec3f> points; // points de contrôle (tracés dans la scène)
				bool closed = false;			// true = boucle (dernier relié au premier)

				/**
				 * @brief La position sur la courbe au paramètre `t`.
				 * @param t Le paramètre, de 0 à 1, réparti uniformément sur les segments (pas sur la longueur d'arc :
				 * pour une vitesse constante, voir SampleByDistance).
				 * @return La position ; {0, 0, 0} sans point, le point seul s'il n'y en a qu'un.
				 */
				math::NkVec3f SamplePosition(float32 t) const;
				/**
				 * @brief La tangente normalisée (la direction avant) au paramètre `t`.
				 * @param t Le paramètre, de 0 à 1.
				 * @return La tangente unitaire ; {0, 0, 1} avec moins de deux points.
				 */
				math::NkVec3f SampleTangent(float32 t) const;

				/**
				 * @brief La longueur approximative de la courbe.
				 * @param samplesPerSeg Le nombre d'échantillons par segment.
				 * @return La longueur, dans l'unité des points.
				 */
				float32 Length(int32 samplesPerSeg = 24) const;

				/**
				 * @brief La position à la distance d'arc `dist` depuis le début (vitesse constante).
				 * @param dist La distance, bornée à [0, Length] (repliée si la courbe est fermée).
				 * @param samplesPerSeg Le nombre d'échantillons par segment.
				 * @return La position.
				 */
				math::NkVec3f SampleByDistance(float32 dist, int32 samplesPerSeg = 24) const;
				/**
				 * @brief Le paramètre t qui correspond à la distance d'arc `dist`.
				 * @param dist La distance d'arc.
				 * @param samplesPerSeg Le nombre d'échantillons par segment.
				 * @return Le paramètre, de 0 à 1.
				 */
				float32 DistanceToT(float32 dist, int32 samplesPerSeg = 24) const;

				/**
				 * @brief L'auto-test de la courbe, sans carte graphique.
				 * @return true si tous les cas passent.
				 */
				static bool SelfTest();
		};

		/**
		 * @brief Comment la cible parcourt la courbe.
		 * @ingroup NKAnima
		 */
		enum class NkPathLoopMode {
			NK_PathLoopMode_Once,	 // s'arrête à la fin
			NK_PathLoopMode_Loop,	 // recommence au début
			NK_PathLoopMode_Pingpong // fait des allers-retours
		};

		/**
		 * @brief À quoi la cible est reliée ; le consommateur agit en conséquence.
		 * @ingroup NKAnima
		 */
		enum class NkPathTargetMode {
			NK_PathTargetMode_Global_Root, // déplace le rig entier (translation du root)
			NK_PathTargetMode_Single_Bone, // pilote la position d'un seul os
			NK_PathTargetMode_IK_Effector  // but d'un effecteur IK → NkIKSystem fait suivre la chaîne
		};

		/**
		 * @brief La tête de lecture qui suit une NkMotionCurve dans le temps.
		 * @ingroup NKAnima
		 */
		struct NkPathFollow {
			public:
				NkMotionCurve curve;
				float32 speed = 1.0f; // unités/seconde (le long de l'arc)
				NkPathLoopMode loop = NkPathLoopMode::NK_PathLoopMode_Loop;
				NkPathTargetMode target = NkPathTargetMode::NK_PathTargetMode_IK_Effector;

				// Orientation : up de référence pour aligner l'os sur la tangente (LookAt).
				math::NkVec3f up{0.f, 1.f, 0.f};
				bool orientToPath = true; // si false, rotation = identité

				// ÉCHELLE le long de la courbe : profil (x = t ∈ [0,1], y = facteur d'échelle uniforme),
				// échantillonné linéairement ; vide → échelle 1. Multiplié par baseScale.
				NkVector<math::NkVec2f> scaleProfile;
				math::NkVec3f baseScale{1.f, 1.f, 1.f};

				/**
				 * @brief La cible échantillonnée : une transformation complète (translation, rotation, échelle).
				 */
				struct NkPathTarget {
						math::NkVec3f position{0.f, 0.f, 0.f};
						math::NkQuatf rotation{};			  // orientée sur la tangente (LookAt forward/up)
						math::NkVec3f scale{1.f, 1.f, 1.f};	  // échelle échantillonnée
						math::NkVec3f forward{0.f, 0.f, 1.f}; // tangente normalisée (pratique)
						bool finished = false;				  // true si NK_PathLoopMode_Once a atteint la fin
				};

				/**
				 * @brief Avance la tête de lecture et rend la cible.
				 * @param dt Le pas de temps, en secondes.
				 * @return La cible (translation, rotation, échelle).
				 */
				NkPathTarget Advance(float32 dt);
				/**
				 * @brief La cible à une distance d'arc absolue, sans changer l'état.
				 * @param dist La distance d'arc depuis le début.
				 * @return La cible.
				 */
				NkPathTarget SampleAtDistance(float32 dist) const;
				/**
				 * @brief Ramène la tête de lecture au début, dans le sens avant.
				 */
				void Reset();

				/**
				 * @brief L'échelle uniforme au paramètre t, lue dans scaleProfile.
				 * @param t Le paramètre, de 0 à 1.
				 * @return Le facteur d'échelle ; 1 si le profil est vide.
				 */
				float32 SampleScale(float32 t) const;

				/**
				 * @brief La distance d'arc courante de la tête de lecture.
				 * @return La distance, dans l'unité des points.
				 */
				float32 CurrentDistance() const {
					return mDistance;
				}

			private:
				float32 mDistance = 0.f; // position d'arc courante
				int32 mDir = 1;			 // sens (pour ping-pong)
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKMOTIONPATH_H__
