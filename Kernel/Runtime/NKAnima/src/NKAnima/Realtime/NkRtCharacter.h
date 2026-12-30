/**
 * @file NkRtCharacter.h
 * @brief La physique d'animation d'un personnage en une classe : équilibre, IK des pieds, ragdoll et ressorts,
 *        appelés une fois par image.
 * @details entree : la pose de l'ANIMATION (locale ; la racine porte deja la place du
 *                     personnage dans le monde), le sol de l'hote, dt ;
 *            sortie : la pose FINALE (monde), prete pour la peau (monde x inverseBind).
 *
 *          L'ordre d'une image, et pourquoi :
 *            1. FK de l'animation (recalee si un relevement a deplace le personnage) ;
 *            2. EQUILIBRE : le bassin glisse pour garder le centre de masse sur les appuis
 *               (les pieds animes en appui) ;
 *            3. IK DES PIEDS : le bassin descend au sol le plus bas, les jambes posent les
 *               pieds sur le sol reel -- la ou l'ANIMATION les met (pas apres le glissement
 *               de l'equilibre : c'est ce qui les garde plantes) ;
 *            4. RAGDOLL : apres un choc, la physique prend la main (fondu), puis rend la
 *               main a l'animation de relevement ; pendant ce temps, 2 et 3 dorment ;
 *            5. SECONDAIRE : les ressorts en DERNIER -- ils suivent la pose finale, donc
 *               la chute aussi.
 *
 *          Aucune allocation apres Setup. Le cout par image est mesure par le banc
 *          (tests/test_realtime.cpp, critere « cout »).
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRTCHARACTER_H__
#define __NKENTSEU_NKANIMA_NKRTCHARACTER_H__

#include "NKAnima/Realtime/NkFootIK.h"
#include "NKAnima/Realtime/NkLiveBalance.h"
#include "NKAnima/Realtime/NkRagdollBlend.h"
#include "NKAnima/Realtime/NkSpringBones.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/**
			 * @brief La physique d'animation d'un personnage : de la pose de l'animation (locale) à la pose finale
			 * (monde), prête pour la peau. Ordre d'une image : FK de l'animation, équilibre du bassin, IK des pieds,
			 * ragdoll après un choc, puis ressorts secondaires en dernier. Aucune allocation après Setup. Une instance
			 * par personnage, utilisée depuis un seul fil.
			 * @ingroup NKAnima
			 */
			class NkRtCharacter {
				public:
					/**
					 * @brief Pose le squelette (parents, repos local, noms) et alloue les tampons.
					 * Les jambes, le bassin et les chaînes secondaires se trouvent par les noms (foot/ankle ; ponytail,
					 * hair, tail, spring, jiggle, cape...).
					 * @param parents L'indice du parent de chaque articulation (-1 pour une racine) ; copié.
					 * @param bindLocal Le repos local de chaque articulation ; copié.
					 * @param names Le nom de chaque articulation ; lu pendant l'appel seulement.
					 * @param count Le nombre d'articulations.
					 * @return false si le squelette est invalide.
					 */
					bool Setup(const int32 *parents, const math::NkMat4f *bindLocal, const char *const *names,
							   uint32 count);

					/**
					 * @brief Calcule une image.
					 * @param animLocal La pose de l'animation, Count() matrices locales ; la racine porte déjà la place
					 * du personnage dans le monde.
					 * @param groundRefY La hauteur du sol sur lequel l'animation a été faite (monde, mètres).
					 * @param ground Le sol réel de l'hôte.
					 * @param dt Le pas de temps, en secondes.
					 */
					void Update(const math::NkMat4f *animLocal, float32 groundRefY, const NkRtGround &ground,
								float32 dt);
					/**
					 * @brief Remet a zero les lissages et les ressorts (teleportation, nouvelle scene).
					 */
					void Reset();

					/**
					 * @brief Le choc : un changement de vitesse sur une articulation, qui fait passer en ragdoll.
					 * @param joint L'indice de l'articulation frappée.
					 * @param deltaVelocity Le changement de vitesse, en m/s, dans le monde.
					 */
					void Hit(uint32 joint, const NkVec3f &deltaVelocity);

					/**
					 * @brief La pose finale de la dernière image, dans le monde.
					 * @return Count() matrices, possédées par l'instance, valides jusqu'au prochain Setup.
					 */
					[[nodiscard]] const math::NkMat4f *World() const noexcept {
						return mOut.Data();
					}

					/**
					 * @brief La pose de l'animation seule de la dernière image, dans le monde.
					 * @return Count() matrices, possédées par l'instance, valides jusqu'au prochain Setup.
					 */
					[[nodiscard]] const math::NkMat4f *AnimWorld() const noexcept {
						return mAnim.Data();
					}

					/**
					 * @brief Le nombre d'articulations.
					 * @return Le nombre posé par Setup.
					 */
					[[nodiscard]] uint32 Count() const noexcept {
						return rig.Count();
					}

					/**
					 * @brief Le repos de chaque articulation, dans le monde.
					 * @return Count() matrices, possédées par l'instance.
					 */
					[[nodiscard]] const math::NkMat4f *BindWorld() const noexcept {
						return mBindWorld.Data();
					}

					NkRtRig rig; ///< Le rig temps réel.
					NkLiveBalance balance; ///< L'équilibre.
					NkFootIK footIK; ///< L'IK des pieds.
					NkRagdollBlend ragdoll; ///< La bascule vers le ragdoll.
					NkSpringBones springs; ///< Les os à ressort.
					bool useBalance = true; ///< Vrai : l'équilibre est appliqué.
					bool useFootIK = true; ///< Vrai : l'IK des pieds est appliquée.
					bool useSprings = true; ///< Vrai : les os à ressort sont appliqués.
					float32 supportHalfWidth = 0.045f; ///< demi-largeur d'un pied (m)

					/**
					 * @brief Les points d'appui de la dernière image (pour l'affichage).
					 * @param count Reçoit le nombre de points.
					 * @return Les points, dans le monde ; possédés par l'instance.
					 */
					[[nodiscard]] const NkVec3f *Support(uint32 &count) const noexcept {
						count = mSupportCount;
						return mSupport;
					}

				private:
					NkVector<math::NkMat4f> mBindWorld, mLocal, mAnim, mOut, mPrev;
					NkVec3f mSupport[NkLiveBalance::kMaxSupport];
					uint32 mSupportCount = 0;
					float32 mLastDt = 1.f / 60.f;
					bool mHasPrev = false;
					NkRagdollPhase mPhaseBefore = NkRagdollPhase::NK_RagdollPhase_Animated;
			};

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRTCHARACTER_H__
