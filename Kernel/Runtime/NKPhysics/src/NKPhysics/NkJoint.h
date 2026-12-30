/**
 * @file NkJoint.h
 * @brief Articulations entre deux corps rigides (distance, rotule, charnière, soudure), résolues par NkPhysicsWorld.
 * @details Articulations (contraintes entre 2 corps). [M7] ZÉRO STL.
 *          Primitives GÉNÉRIQUES (aucune notion de morphologie) : assemblées en n'importe
 *          quel squelette (humanoïde, animal, créature, mécanique). Résolues dans le même
 *          solveur séquentiel que les contacts (masse effective + biais + warm-start).
 *
 *            M7 cut 1 : NK_JointType_Distance (longueur cible) + NK_JointType_Ball (point-à-point, 3 DOF) = épaule/hanche.
 *            À venir  : NK_JointType_Revolute (pivot 1 DOF + limites), NK_JointType_Prismatic, NK_JointType_Weld,
 *                       + moteurs/drives (M8).
 * @ingroup PhysicsModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKJOINT_H__
#define __NKENTSEU_NKPHYSICS_NKJOINT_H__
#include "NKPhysics/NkPhysicsTypes.h"
#include "NKMath/NkQuat.h"

namespace nkentseu {
	namespace physics {

		/** @brief Quaternion de réels 32 bits, repris de NKMath (nkentseu::math::NkQuatf). */
		using NkQuatf = nkentseu::math::NkQuatf;

		/**
		 * @brief Identifiant d'une articulation, rendu par les fonctions Create*Joint de NkPhysicsWorld ; 0
		 *        (NK_INVALID_JOINT) veut dire « aucune » (création refusée).
		 */
		using NkJointId = uint32;
		/** @brief L'identifiant d'articulation qui veut dire « aucune » (0). */
		static constexpr NkJointId NK_INVALID_JOINT = 0u;

		/**
		 * @brief Sorte d'articulation. NK_JointType_Distance, NK_JointType_Ball, NK_JointType_Revolute et
		 *        NK_JointType_Weld sont créées et résolues par NkPhysicsWorld ; NK_JointType_Prismatic est déclarée,
		 *        mais aucune fonction ne la crée ni ne la résout à ce jour.
		 * @ingroup PhysicsModule
		 */
		enum class NkJointType : uint8 {
			NK_JointType_Distance = 0, ///< garde 2 ancres à une distance cible (corde, entretoise)
			NK_JointType_Ball,		   ///< point-à-point : les 2 ancres coïncident (épaule, hanche)
			NK_JointType_Revolute,	   ///< [M7+] pivot 1 DOF (coude, genou, roue) + limites
			NK_JointType_Prismatic,	   ///< [M7+] glissière 1 DOF (piston, ascenseur) + limites
			NK_JointType_Weld		   ///< [M7+] soudure rigide (position + orientation)
		};

		// Articulation entre les corps `a` et `b` (tous deux réels ; pour un point fixe,
		// utiliser un corps NK_BodyType_Static comme ancre). Ancres en repère LOCAL (relatif au COM).
		/**
		 * @brief Articulation entre les corps a et b : ancres et axes en repère local (relatifs au centre de masse),
		 *        longueur cible (NK_JointType_Distance), orientation relative de référence (NK_JointType_Weld,
		 *        NK_JointType_Revolute), impulsions accumulées du solveur, et pour NK_JointType_Revolute un moteur
		 *        proportionnel vers un angle et des bornes d'angle. id est l'identifiant rendu par la création ; il
		 *        ne change pas quand une autre articulation est retirée.
		 * @ingroup PhysicsModule
		 */
		struct NkJoint {
				NkJointType type = NkJointType::NK_JointType_Ball; ///< Type de liaison.
				NkBodyId a = NK_INVALID_BODY, b = NK_INVALID_BODY; ///< Les deux corps liés.
				NkVec3f localAnchorA{};		 ///< ancre dans le repère local de A
				NkVec3f localAnchorB{};		 ///< ancre dans le repère local de B
				NkVec3f localAxisA{0, 0, 1}; ///< NK_JointType_Revolute : axe de charnière (repère local A)
				NkVec3f localAxisB{0, 0, 1}; ///< NK_JointType_Revolute : axe de charnière (repère local B)
				float32 restLength = 0.f;	 ///< NK_JointType_Distance : longueur cible
				NkQuatf refRotation{}; ///< NK_JointType_Weld/NK_JointType_Revolute : orientation relative de référence
									   // (qA⁻¹·qB)
				NkVec3f impulse{};	   ///< warm-start linéaire (ball/point-à-point : 3 axes ; distance : .x)
				NkVec3f angImpulse{};  ///< warm-start angulaire (weld : 3 axes monde)
				/// @brief ── M8 : moteur (drive PD vers un angle) + limites, autour de l'axe de charnière ──
				bool motorEnabled = false;
				float32 targetAngle = 0.f; ///< angle cible (rad)
				float32 motorKp = 10.f;	   ///< gain proportionnel : vitesse désirée = kp·(cible−θ)
				float32 maxMotorTorque = 1e30f; ///< Couple moteur maximal.
				float32 motorImpulse = 0.f; ///< accumulateur moteur (clamp ±maxTorque·dt)
				bool limitEnabled = false; ///< Active les bornes d'angle.
				float32 lowerAngle = 0.f, upperAngle = 0.f; ///< bornes d'angle (rad)
				bool enabled = true; ///< Vrai si la liaison agit.
				/// @brief Identifiant rendu par Create*Joint, posé par le monde (25/12/2026) : il ne change pas quand
				///        une
				/// articulation créée avant est retirée (avant, l'identifiant valait l'indice + 1 et se décalait).
				NkJointId id = NK_INVALID_JOINT;
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKJOINT_H__
