#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKRAGDOLL_H__
#define __NKENTSEU_NKPHYSICS_NKRAGDOLL_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkRagdoll.h — Assemblage d'un corps articulé depuis une HIÉRARCHIE D'OS. [M9]
// GÉNÉRIQUE (aucune morphologie figée) : on décrit des os (parent, pose, forme,
// joint vers le parent) et le ragdoll crée les NkRigidBody + NkJoint correspondants
// dans le monde, avec self-collision désactivée (les os d'un même ragdoll ne se
// percutent pas). Humanoïde, quadrupède, créature, mécanique = juste des listes
// d'os différentes.
// =============================================================================
/**
 * @file NkRagdoll.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Corps articulé (ragdoll) construit depuis la vue d'un squelette et des attributs physiques par os.
 * @ingroup PhysicsModule
 */
#include "NKPhysics/NkPhysicsWorld.h"

namespace nkentseu {
	namespace physics {

		// ── UNE SEULE DEFINITION DE SQUELETTE (2026-09-04) ─────────────────────
		// Il y avait ici un troisieme `NkBoneDef` (parent + corps rigide + joint) :
		// un second squelette qui REDISAIT `parent`, et c'est exactement ce qui
		// diverge un jour. Rodolf : « j'espere que ce n'est pas un chantier
		// duplique » -- c'en etait un, a cet endroit precis.
		// Desormais le ragdoll se construit depuis une VUE du squelette du moteur
		// (les parents et la pose de repos MONDE, en tableaux bruts : NKPhysics
		// n'inclut pas NKAnima, et la vue n'est pas une copie) plus une table
		// d'ATTRIBUTS PHYSIQUES par os. Un os = le squelette + ses attributs.
		/**
		 * @brief Vue d'un squelette, sans copie : pour count os, l'indice du parent (-1 pour une racine), la position
		 *        de repos en repère monde et l'orientation de repos (nullptr veut dire identité). Les tableaux
		 *        appartiennent à l'appelant.
		 * @ingroup PhysicsModule
		 */
		struct NkSkeletonView {
				const int32 *parent = nullptr;	  // index du parent (-1 = racine)
				const NkVec3f *restPos = nullptr; // pose de repos MONDE du joint
				const NkQuatf *restRot = nullptr; // orientation de repos MONDE (nullptr = identite)
				uint32 count = 0;
		};

		// Ce qu'un os a de PHYSIQUE, et rien de topologique.
		/**
		 * @brief Attributs physiques d'un os, sans rien de topologique : nature du corps (NK_BodyType_Dynamic par
		 *        défaut ; NK_BodyType_Static ou NK_BodyType_Kinematic pour épingler l'os), décalage du centre de masse,
		 *        forme de collision en repère monde au repos, matériau, drapeaux, et l'articulation vers le parent
		 *        (sorte, pivot, axe, bornes d'angle de la charnière).
		 * @ingroup PhysicsModule
		 */
		struct NkRagdollBoneAttr {
				// NK_BodyType_Dynamic par defaut ; NK_BodyType_Static/NK_BodyType_Kinematic pour EPINGLER un os
				// (une racine tenue). C'est CreateBody qui en deduit la masse inverse : changer le
				// type apres coup laisse invMass = 1 et le solveur pousse un mur.
				NkBodyType type = NkBodyType::NK_BodyType_Dynamic;
				NkVec3f comOffset{};	  // centre de masse, relatif au joint (repere monde au repos)
				collision::NkShape shape; // forme de collision (capsule/box…), repere MONDE au repos
				NkPhysicsMaterial material{};
				uint32 flags = NK_BodyFlags_None;
				// Joint reliant cet os a son parent (ignore si racine) :
				NkJointType jointType = NkJointType::NK_JointType_Ball;
				NkVec3f jointPivot{};		// pivot monde (articulation)
				NkVec3f jointAxis{0, 0, 1}; // NK_JointType_Revolute : axe de charniere
				bool limitEnabled = false;
				float32 lowerAngle = 0.f, upperAngle = 0.f;
		};

		// La table d'attributs PAR DEFAUT derivee de la vue (2026-09-04) : une
		// capsule du joint vers son parent, la racine ancree (NK_BodyType_Kinematic, sphere).
		// C'est ce que l'editeur (NkRagdollBridge) fabriquait a cote de Build ;
		// un seul constructeur, donc la derivation vit ici, a cote de lui.
		// `out` : count entrees, ecrites en entier.
		/**
		 * @brief Remplit une table d'attributs par défaut depuis le squelette : chaque os ayant un parent reçoit une
		 *        capsule du joint vers son parent et une rotule au joint ; une racine devient NK_BodyType_Kinematic,
		 *        avec une sphère de rayon 1,5×boneRadius.
		 * @param skel Squelette lu (parents et positions de repos).
		 * @param boneRadius Rayon des capsules, en mètres.
		 * @param out Table de skel.count entrées, toutes réécrites.
		 */
		inline void NkRagdollAttrsFromSkeleton(const NkSkeletonView &skel, float32 boneRadius, NkRagdollBoneAttr *out) {
			for (uint32 i = 0; i < skel.count; ++i) {
				NkRagdollBoneAttr &a = out[i];
				a = NkRagdollBoneAttr{};
				const NkVec3f pos = skel.restPos[i];
				const int32 p = skel.parent[i];
				a.jointType = NkJointType::NK_JointType_Ball;
				a.jointPivot = pos;
				if (p >= 0 && (uint32)p < skel.count) {
					a.shape = collision::NkShape::Capsule3D(pos, skel.restPos[(uint32)p], boneRadius);
				} else {
					a.type = NkBodyType::NK_BodyType_Kinematic; // racine ancree : on la pilote, elle ne tombe pas
					a.shape = collision::NkShape::Sphere(pos, boneRadius * 1.5f);
				}
			}
		}

		/**
		 * @brief Corps articulé construit dans un NkPhysicsWorld depuis un squelette et une table d'attributs : un
		 *        corps rigide par os, une articulation par os ayant un parent. Garde les identifiants des corps et des
		 *        articulations, dans l'ordre des os.
		 * @ingroup PhysicsModule
		 */
		class NkRagdoll {
			public:
				// Construit le ragdoll dans `world`. `group` = bit de layer dédié : les os
				// partagent ce bit et l'excluent de leur masque -> AUCUNE self-collision,
				// mais collision normale avec le reste du monde.
				/**
				 * @brief Crée les corps et les articulations dans world : chaque corps est posé à la position de repos
				 *        de son os plus comOffset ; tous prennent group pour couche et ~group pour masque, donc les os
				 *        ne se touchent pas entre eux mais touchent le reste du monde. Les bornes d'angle ne servent
				 *        qu'aux charnières (NK_JointType_Revolute). Un précédent Build est oublié, pas détruit dans le
				 *        monde.
				 * @param world Monde où les corps et articulations sont créés.
				 * @param skel Squelette (parents, pose de repos).
				 * @param attrs Table de skel.count attributs, un par os.
				 * @param group Bit de couche propre à ce ragdoll (0x2 par défaut).
				 */
				void Build(NkPhysicsWorld &world, const NkSkeletonView &skel, const NkRagdollBoneAttr *attrs,
						   uint32 group = 0x2u) {
					mBodies.Clear();
					mJoints.Clear();
					const uint32 count = skel.count;
					for (uint32 i = 0; i < count; ++i) {
						const NkRagdollBoneAttr &bd = attrs[i];
						NkBodyDef def;
						def.type = bd.type;
						def.position = skel.restPos[i] + bd.comOffset; // la pose vient du SQUELETTE
						def.orientation = skel.restRot ? skel.restRot[i] : NkQuatf::Identity();
						def.material = bd.material;
						def.flags = bd.flags;
						def.layer = group;
						def.mask = ~group; // pas de self-collision
						mBodies.PushBack(world.CreateBody(def, bd.shape));
						mJoints.PushBack(NK_INVALID_JOINT);
					}
					for (uint32 i = 0; i < count; ++i) {
						const NkRagdollBoneAttr &bd = attrs[i];
						const int32 parent = skel.parent[i]; // la topologie vient du SQUELETTE
						if (parent < 0 || (uint32)parent >= count)
							continue;
						const NkBodyId p = mBodies[(uint32)parent], c = mBodies[i];
						NkJointId jid = NK_INVALID_JOINT;
						switch (bd.jointType) {
							case NkJointType::NK_JointType_Revolute:
								jid = world.CreateRevoluteJoint(p, c, bd.jointPivot, bd.jointAxis);
								if (bd.limitEnabled)
									world.SetRevoluteLimit(jid, bd.lowerAngle, bd.upperAngle);
								break;
							case NkJointType::NK_JointType_Weld:
								jid = world.CreateWeldJoint(p, c, bd.jointPivot);
								break;
							case NkJointType::NK_JointType_Distance:
								jid = world.CreateDistanceJoint(p, c, bd.jointPivot, bd.jointPivot);
								break;
							case NkJointType::NK_JointType_Ball:
							default:
								jid = world.CreateBallJoint(p, c, bd.jointPivot);
								break;
						}
						mJoints[i] = jid;
					}
				}

				/**
				 * @brief Nombre d'os construits.
				 * @return Le nombre de corps créés par le dernier Build.
				 */
				uint32 Count() const noexcept {
					return (uint32)mBodies.Size();
				}

				/**
				 * @brief Identifiant du corps d'un os.
				 * @param i Indice de l'os.
				 * @return L'identifiant du corps, ou NK_INVALID_BODY si i est hors bornes.
				 */
				NkBodyId Body(uint32 i) const noexcept {
					return i < (uint32)mBodies.Size() ? mBodies[i] : NK_INVALID_BODY;
				}

				/**
				 * @brief Identifiant de l'articulation qui relie un os à son parent.
				 * @param i Indice de l'os.
				 * @return L'identifiant de l'articulation, ou NK_INVALID_JOINT pour une racine ou un indice hors
				 *         bornes.
				 */
				NkJointId Joint(uint32 i) const noexcept {
					return i < (uint32)mJoints.Size() ? mJoints[i] : NK_INVALID_JOINT;
				}

				// ── Boîte à outils de COUPLAGE (NkAnima ; tout corps articulé) ──
				// Lit la pose physique courante : position (COM) + orientation par os.
				// -> NkAnima s'en sert pour PILOTER LE SKIN (ragdoll passif drive le mesh).
				/**
				 * @brief Lit la pose physique courante de chaque os : position du corps (centre de masse) et
				 *        orientation, dans l'ordre des os. Un corps introuvable donne un vecteur nul et un quaternion
				 *        par défaut.
				 * @param w Monde où vivent les corps.
				 * @param outPos Positions, vidées puis remplies (une par os).
				 * @param outRot Orientations, vidées puis remplies (une par os).
				 */
				void ReadPose(const NkPhysicsWorld &w, NkVector<NkVec3f> &outPos, NkVector<NkQuatf> &outRot) const {
					outPos.Clear();
					outRot.Clear();
					for (uint32 i = 0; i < (uint32)mBodies.Size(); ++i) {
						const NkRigidBody *b = w.GetBody(mBodies[i]);
						outPos.PushBack(b ? b->position : NkVec3f{});
						outRot.PushBack(b ? b->orientation : NkQuatf{});
					}
				}

				// Active le RAGDOLL ACTIF : moteurs PD sur tous les joints revolute.
				/**
				 * @brief Pose un moteur vers l'angle 0 sur chaque articulation du ragdoll. Seules les charnières
				 *        (NK_JointType_Revolute) le résolvent : sur une rotule, les champs du moteur sont posés sans
				 *        effet.
				 * @param w Monde où vivent les articulations.
				 * @param kp Gain proportionnel du moteur (vitesse angulaire visée = kp × écart d'angle), 25 par défaut.
				 * @param maxTorque Couple maximal du moteur, en N·m (500 par défaut).
				 */
				void SetActive(NkPhysicsWorld &w, float32 kp = 25.f, float32 maxTorque = 500.f) {
					for (uint32 i = 0; i < (uint32)mJoints.Size(); ++i)
						if (mJoints[i] != NK_INVALID_JOINT)
							w.SetRevoluteMotor(mJoints[i], 0.f, kp, maxTorque);
				}

				// Pilote vers une pose : angle cible par os (depuis l'animation). NkAnima -> physique.
				/**
				 * @brief Pose un moteur vers un angle cible sur chaque articulation (gain 25, couple maximal 500 N·m),
				 *        pour suivre une pose animée. Comme pour SetActive, seules les charnières le résolvent.
				 * @param w Monde où vivent les articulations.
				 * @param targetAngles Angle cible de chaque os, en radians (indice de l'os).
				 * @param n Nombre d'angles fournis ; les os au-delà gardent leur moteur.
				 */
				void SetPoseTargets(NkPhysicsWorld &w, const float32 *targetAngles, uint32 n) {
					for (uint32 i = 0; i < (uint32)mJoints.Size() && i < n; ++i)
						if (mJoints[i] != NK_INVALID_JOINT)
							w.SetRevoluteMotor(mJoints[i], targetAngles[i], 25.f, 500.f);
				}

			private:
				NkVector<NkBodyId> mBodies;
				NkVector<NkJointId> mJoints; // joint vers le parent (NK_INVALID_JOINT pour la racine)
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKRAGDOLL_H__
