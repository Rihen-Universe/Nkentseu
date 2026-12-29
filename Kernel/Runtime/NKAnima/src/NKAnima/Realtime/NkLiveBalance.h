#pragma once

#ifndef __NKENTSEU_NKANIMA_NKLIVEBALANCE_H__
#define __NKENTSEU_NKANIMA_NKLIVEBALANCE_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Realtime/NkLiveBalance.h — L'EQUILIBRE EN TEMPS REEL : le centre de masse
// ramene au-dessus des appuis.
//
// A chaque image : le centre de masse de la pose (NkPoseMass : une masse par
// joint, anthropometrique si les os sont nommes), projete au sol, est compare au
// POLYGONE D'APPUI (l'enveloppe convexe des points d'appui que donne l'hote ou
// l'IK des pieds). S'il en sort, ou s'approche du bord a moins de la marge voulue,
// le BASSIN glisse horizontalement vers l'interieur -- juste assez -- et l'IK des
// pieds, appelee apres, garde les pieds plantes. Le glissement est lisse (ressort
// critique, etat garde ici) et borne.
//
// Ce que le bassin deplace : tout le corps sauf ce que l'IK replante. La part du
// centre de masse qui suit le bassin est donc < 1 ; elle est estimee depuis les
// masses des jambes declarees (SetPinnedLegs), et le glissement la compense.
//
// Le polygone est calcule sans allocation (32 points au plus).
// =============================================================================

/**
 * @file NkLiveBalance.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'équilibre en temps réel : le centre de masse ramené au-dessus des appuis par un glissement lissé et borné
 *        du bassin.
 * @ingroup NKAnima
 */

#include "NKAnima/Physics/NkPoseMass.h"
#include "NKAnima/Realtime/NkRtMath.h"
#include "NKAnima/Realtime/NkRtRig.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/**
			 * @brief Les réglages de l'équilibre en temps réel.
			 * @ingroup NKAnima
			 */
			struct NkLiveBalanceSettings {
					float32 targetMargin = 0.03f; ///< marge voulue a l'interieur du polygone (m)
					float32 maxShift = 0.15f;	  ///< glissement maximal du bassin (m)
					float32 smoothTime = 0.12f;	  ///< s (0 : immediat)
					float32 weight = 1.f;		  ///< dosage (0 : l'animation)
			};

			/**
			 * @brief L'équilibre en temps réel d'un personnage.
			 * À chaque image, le centre de masse projeté au sol est comparé au polygone d'appui (l'enveloppe convexe
			 * des points d'appui) ; s'il en sort, ou s'approche du bord à moins de la marge voulue, le bassin glisse
			 * horizontalement vers l'intérieur, juste assez. Le glissement est lissé par un ressort critique dont
			 * l'état est gardé ici. Le polygone est calculé sans allocation (kMaxSupport points au plus). Une instance
			 * par personnage.
			 * @ingroup NKAnima
			 */
			class NkLiveBalance {
				public:
					/**
					 * @brief Le nombre maximal de points d'appui lus pour le polygone de sustentation ; les suivants
					 * sont ignorés.
					 */
					static constexpr uint32 kMaxSupport = 32u;

					/**
					 * @brief Pose les masses (anthropométriques si les os sont nommés, uniformes sinon) et le joint
					 * déplacé.
					 * @param rig Le squelette.
					 * @param pelvis L'indice du bassin ; hors du squelette, la première racine est prise.
					 * @return false si aucun joint ne peut servir de bassin.
					 */
					bool Setup(const NkRtRig &rig, int32 pelvis);
					/**
					 * @brief Les jambes que l'IK replantera (cheville, genou) : la part du centre de masse qui ne suit
					 * pas le bassin, compensée par le glissement.
					 * @param rig Le squelette.
					 * @param ankles L'indice de la cheville de chaque jambe.
					 * @param knees L'indice du genou de chaque jambe.
					 * @param count Le nombre de jambes.
					 */
					void SetPinnedLegs(const NkRtRig &rig, const uint32 *ankles, const uint32 *knees, uint32 count);
					/**
					 * @brief Remet à zéro le glissement et sa vitesse ; l'image suivante repart sans lissage.
					 */
					void Reset();
					/**
					 * @brief Le glissement repart de zero, sans saut (apres un relevement).
					 */
					void Relax();

					/**
					 * @brief Calcule une image : déplace le bassin dans `world` et rafraîchit ses descendants.
					 * @param rig Le squelette.
					 * @param local La pose locale de l'image.
					 * @param world La pose monde de l'image ; modifiée en place.
					 * @param support Les points d'appui, dans le monde.
					 * @param count Le nombre de points d'appui (kMaxSupport au plus pris en compte).
					 * @param dt Le pas de temps, en secondes.
					 * @return La marge prédite après correction, en mètres.
					 */
					float32 Apply(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world,
								  const NkVec3f *support, uint32 count, float32 dt);

					NkLiveBalanceSettings settings;

					/**
					 * @brief La marge signée du point `p`, projeté au sol, dans le polygone des points `pts`.
					 * @param p Le point, dans le monde.
					 * @param pts Les points du polygone, dans le monde.
					 * @param count Le nombre de points.
					 * @return La marge, en mètres : positive dedans ; pour un seul point ou un segment, l'opposé de la
					 * distance.
					 */
					static float32 SignedMargin(const NkVec3f &p, const NkVec3f *pts, uint32 count);

					/**
					 * @brief Le centre de masse de la dernière image.
					 * @return Le centre de masse, dans le monde.
					 */
					[[nodiscard]] NkVec3f Com() const noexcept {
						return mCom;
					}

					/**
					 * @brief Le glissement du bassin appliqué à la dernière image.
					 * @return Le glissement horizontal (y nul), en mètres.
					 */
					[[nodiscard]] NkVec3f Shift() const noexcept {
						return rt::V3(mShiftX, 0.f, mShiftZ);
					}

					/**
					 * @brief La marge avant correction, à la dernière image.
					 * @return La marge signée, en mètres.
					 */
					[[nodiscard]] float32 MarginBefore() const noexcept {
						return mMarginBefore;
					}

					/**
					 * @brief La part du centre de masse qui suit le bassin (estimée par SetPinnedLegs).
					 * @return Une fraction de 0,3 à 1.
					 */
					[[nodiscard]] float32 FollowFraction() const noexcept {
						return mFollow;
					}

					/**
					 * @brief Le modèle de masse, modifiable.
					 * @return Le modèle, possédé par l'instance.
					 */
					NkPoseMass &Mass() noexcept {
						return mMass;
					}

					/**
					 * @brief Le modèle de masse.
					 * @return Le modèle, possédé par l'instance.
					 */
					[[nodiscard]] const NkPoseMass &Mass() const noexcept {
						return mMass;
					}

				private:
					NkPoseMass mMass;
					int32 mPelvis = -1;
					float32 mFollow = 1.f;
					float32 mShiftX = 0.f, mShiftZ = 0.f, mVelX = 0.f, mVelZ = 0.f;
					NkVec3f mCom = {0.f, 0.f, 0.f};
					float32 mMarginBefore = 0.f;
					bool mPrimed = false;
			};

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKLIVEBALANCE_H__
