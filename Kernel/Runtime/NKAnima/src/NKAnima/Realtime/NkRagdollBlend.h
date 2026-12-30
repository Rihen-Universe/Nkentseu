/**
 * @file NkRagdollBlend.h
 * @brief La bascule animation et ragdoll avec fondu, puis le relèvement : un ragdoll léger à particules, et sa
 *        machine à états.
 * @details NkPoseRagdoll : un ragdoll LEGER, propre a NKAnima (aucune dependance a la
 *          physique du monde) : une particule par joint, des contraintes de distance
 *          (les os, rigides ; la flexion de chaque articulation, bornee ; le bassin et la
 *          poitrine, rigides grace a une particule virtuelle hors du plan), la gravite,
 *          le sol de l'hote (lancer de rayon), le frottement. Dynamique a positions
 *          (PBD, Verlet), en sous-pas fixes : stable, bon marche, deterministe.
 *          Les ROTATIONS des os se relisent sur les particules : chaque os tourne de la
 *          rotation minimale qui porte sa direction de depart sur sa direction courante,
 *          apres la rotation de son parent (la torsion vient du parent) ; le bassin et la
 *          poitrine lisent un repere complet.
 *
 *          NkRagdollBlend : la machine a etats.
 *            Animated  -> (choc) Falling : le ragdoll PART DE LA POSE ANIMEE COURANTE, avec
 *                         sa VITESSE (pose d'avant) -- aucun saut de pose ; le fondu monte
 *                         de 0 a 1 en `fadeIn` ;
 *            Ragdoll   : la physique seule ; immobile pendant `getUpDelay` -> GettingUp ;
 *            GettingUp : de la pose figee du ragdoll vers l'animation de relevement (que
 *                         l'hote joue : ventre ou dos, FaceUp()), RECALEE au sol : le bassin
 *                         de l'animation est pose sous le bassin du ragdoll, tourne vers
 *                         son cap. Le recalage reste applique ensuite (Relocation()) ; l'hote
 *                         le reprend dans sa propre transformation (TakeRelocation).
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRAGDOLLBLEND_H__
#define __NKENTSEU_NKANIMA_NKRAGDOLLBLEND_H__

#include "NKAnima/Physics/NkPoseMass.h"
#include "NKAnima/Realtime/NkRtGround.h"
#include "NKAnima/Realtime/NkRtRig.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/**
			 * @brief Les réglages du ragdoll léger.
			 * @ingroup NKAnima
			 */
			struct NkRagdollSettings {
					float32 gravity = -9.81f; ///< Pesanteur le long de y (m/s²).
					float32 substep = 1.f / 120.f; ///< Pas de la simulation, en secondes.
					uint32 iterations = 8u; ///< Itérations du solveur de contraintes par pas.
					float32 damping = 0.35f;	 ///< amortissement de la vitesse (1/s)
					float32 friction = 0.5f;	 ///< part de la vitesse tangente perdue par sous-pas au contact
					float32 radius = 0.06f;		 ///< rayon des particules (m)
					float32 limbMaxBend = 2.6f;	 ///< flexion max d'un membre (rad, genou, coude)
					float32 spineMaxBend = 0.9f; ///< flexion max de la colonne et du cou (rad)
					float32 settleSpeed = 0.12f; ///< sous cette vitesse (m/s), le corps « repose »
			};

			/**
			 * @brief Un ragdoll léger, propre à NKAnima (aucune dépendance à la physique du monde) : une particule par
			 * joint, des contraintes de distance, la gravité, le sol de l'hôte, le frottement. Dynamique à positions
			 * (Verlet) en sous-pas fixes : stable, bon marché, déterministe. Les rotations des os se relisent sur les
			 * particules : chaque os tourne de la rotation minimale qui porte sa direction de départ sur sa direction
			 * courante, après la rotation de son parent ; le bassin et la poitrine lisent un repère complet.
			 * @ingroup NKAnima
			 */
			class NkPoseRagdoll {
				public:
					/**
					 * @brief Pose le squelette, sa pose de repos monde et ses masses, et construit les contraintes.
					 * @param rig Le squelette ; gardé par adresse, il doit vivre plus longtemps que l'instance.
					 * @param bindWorld La pose de repos monde, une matrice par joint (copiée).
					 * @param mass Optionnel (nullptr) : le modèle de masse ; sans lui, les masses sont égales.
					 * @return false si le squelette est vide ou `bindWorld` nul.
					 */
					bool Setup(const NkRtRig &rig, const math::NkMat4f *bindWorld, const NkPoseMass *mass = nullptr);
					/**
					 * @brief Démarre depuis une pose ; la vitesse vient de la pose précédente.
					 * @param now La pose de départ, dans le monde.
					 * @param prev La pose précédente, dans le monde.
					 * @param dtPrev Le temps entre `prev` et `now`, en secondes.
					 */
					void Start(const math::NkMat4f *now, const math::NkMat4f *prev, float32 dtPrev);
					/**
					 * @brief Un changement de vitesse sur un joint, à moitié sur ses voisins.
					 * @param joint L'indice du joint.
					 * @param deltaVelocity Le changement de vitesse, en m/s, dans le monde.
					 */
					void ApplyImpulse(uint32 joint, const NkVec3f &deltaVelocity);
					/**
					 * @brief Avance la simulation, en sous-pas d'au plus `settings.substep`.
					 * @param dt Le pas de temps, en secondes.
					 * @param ground Le sol de l'hôte.
					 */
					void Step(float32 dt, const NkRtGround &ground);
					/**
					 * @brief La pose du ragdoll, dans le monde.
					 * @param worldOut Reçoit une matrice par joint.
					 */
					void ReadPose(math::NkMat4f *worldOut) const;

					NkRagdollSettings settings; ///< Réglages de la simulation.

					/**
					 * @brief La plus grande vitesse de particule au dernier pas.
					 * @return La vitesse, en m/s.
					 */
					[[nodiscard]] float32 MaxSpeed() const noexcept {
						return mMaxSpeed;
					}

					/**
					 * @brief Le temps passé sous la vitesse de repos (`settings.settleSpeed`).
					 * @return Le temps, en secondes.
					 */
					[[nodiscard]] float32 RestTime() const noexcept {
						return mRestTime;
					}

					/**
					 * @brief Setup a-t-il réussi ?
					 * @return true si un squelette est posé.
					 */
					[[nodiscard]] bool Ready() const noexcept {
						return mRig != nullptr;
					}

					/**
					 * @brief La position de la particule d'un joint.
					 * @param j L'indice du joint (non vérifié).
					 * @return La position, dans le monde.
					 */
					[[nodiscard]] NkVec3f Particle(uint32 j) const {
						return mX[j];
					}

					/**
					 * @brief Le pire écart relatif des os rigides.
					 * @return L'écart relatif ; 0 pour des longueurs exactes.
					 */
					[[nodiscard]] float32 MaxBoneStretch() const;

					/**
					 * @brief L'avant du corps au repos : des chevilles vers les orteils, sinon +Z.
					 * @return La direction, unitaire, dans le monde.
					 */
					[[nodiscard]] NkVec3f BindForward() const noexcept {
						return mForward0;
					}

					/**
					 * @brief La rotation d'un os depuis le départ, relue à ReadPose.
					 * @param j L'indice du joint (non vérifié).
					 * @return La rotation, dans le monde.
					 */
					[[nodiscard]] NkRtQuat DeltaRotation(uint32 j) const {
						return mDelta[j];
					}

				private:
					struct Constraint {
							uint32 a = 0, b = 0;
							float32 minimum = 0.f, maximum = 0.f;
							bool isBone = false; ///< un os (rigide), pour MaxBoneStretch
					};

					void Constrain(uint32 a, uint32 b, float32 minimum, float32 maximum, bool isBone);
					void Recompute() const;

					const NkRtRig *mRig = nullptr;
					NkVector<math::NkMat4f> mBind;
					uint32 mJoints = 0;			  ///< les particules 0..mJoints-1 sont les joints
					NkVector<NkVec3f> mX, mXPrev; ///< joints, puis particules virtuelles
					NkVector<float32> mInvMass;
					NkVector<uint8> mGroundOk; ///< le sol sous chaque particule (ce sous-pas)
					NkVector<NkVec3f> mGroundP, mGroundN;
					NkVector<Constraint> mC;
					NkVector<int32> mVirtual;	  ///< par joint : sa particule virtuelle, ou -1
					NkVector<NkVec3f> mVirtLocal; ///< la particule virtuelle dans le repere du joint
					NkVector<uint32> mVirtOwner;  ///< par particule virtuelle : son joint
					// Le depart : rotations, echelles, directions, reperes.
					NkVector<NkRtQuat> mR0;
					NkVector<NkVec3f> mS0, mD0;
					NkVector<NkRtQuat> mF0;
					mutable NkVector<NkRtQuat> mDelta;
					NkVec3f mForward0 = {0.f, 0.f, 1.f};
					float32 mMaxSpeed = 0.f, mRestTime = 0.f;
			};

			/**
			 * @brief La phase de la bascule : animé, chute (fondu vers le ragdoll), ragdoll, relèvement.
			 * @ingroup NKAnima
			 */
			enum class NkRagdollPhase : uint8 {
				NK_RagdollPhase_Animated = 0, ///< L'animation pilote le corps.
				NK_RagdollPhase_Falling, ///< Chute : fondu de l'animation vers le ragdoll.
				NK_RagdollPhase_Ragdoll, ///< Le ragdoll pilote le corps.
				NK_RagdollPhase_Getting_Up ///< Relèvement : de la pose figée à l'animation.
			};

			/**
			 * @brief Les durées de la bascule et du relèvement.
			 * @ingroup NKAnima
			 */
			struct NkRagdollBlendSettings {
					float32 fadeIn = 0.10f;		  ///< s : de l'animation au ragdoll
					float32 getUpDelay = 0.5f;	  ///< s immobile avant de se relever
					float32 getUpDuration = 1.1f; ///< s : de la pose figee a l'animation
					bool autoGetUp = true; ///< Vrai : le personnage se relève seul après getUpDelay.
			};

			/**
			 * @brief La machine à états de la bascule entre l'animation et le ragdoll.
			 * Animé, puis au choc la chute : le ragdoll part de la pose animée courante avec sa vitesse, aucun saut de
			 * pose, et le fondu monte de 0 à 1 en `fadeIn`. Ragdoll : la physique seule ; immobile pendant
			 * `getUpDelay`, le relèvement commence. Relèvement : de la pose figée du ragdoll vers l'animation de
			 * relèvement que l'hôte joue (ventre ou dos, FaceUp), recalée au sol sous le bassin du ragdoll. Le recalage
			 * reste appliqué ensuite (Relocation) jusqu'à ce que l'hôte le reprenne (TakeRelocation).
			 * @ingroup NKAnima
			 */
			class NkRagdollBlend {
				public:
					/**
					 * @brief Pose le squelette, sa pose de repos monde et ses masses.
					 * @param rig Le squelette ; gardé par adresse, il doit vivre plus longtemps que l'instance.
					 * @param bindWorld La pose de repos monde, une matrice par joint (copiée).
					 * @param mass Optionnel (nullptr) : le modèle de masse.
					 * @return false si le squelette est vide ou `bindWorld` nul.
					 */
					bool Setup(const NkRtRig &rig, const math::NkMat4f *bindWorld, const NkPoseMass *mass = nullptr);
					/**
					 * @brief Le choc : le ragdoll part de la dernière pose montrée, à la vitesse tirée de la
					 * précédente, et reçoit un changement de vitesse sur un joint.
					 * @param now La dernière pose montrée, dans le monde.
					 * @param prev La pose précédente, dans le monde.
					 * @param dtPrev Le temps entre `prev` et `now`, en secondes.
					 * @param joint L'indice du joint frappé.
					 * @param deltaVelocity Le changement de vitesse, en m/s, dans le monde.
					 */
					void Trigger(const math::NkMat4f *now, const math::NkMat4f *prev, float32 dtPrev, uint32 joint,
								 const NkVec3f &deltaVelocity);
					/**
					 * @brief Le relevement, tout de suite (sinon automatique apres `getUpDelay`).
					 */
					void StartGetUp();
					/**
					 * @brief Calcule une image.
					 * @param rig Le squelette.
					 * @param world En entrée, la pose animée (déjà recalée par Relocation si l'hôte ne l'a pas reprise)
					 * ; en sortie, la pose finale, en place.
					 * @param dt Le pas de temps, en secondes.
					 * @param ground Le sol de l'hôte.
					 */
					void Update(const NkRtRig &rig, math::NkMat4f *world, float32 dt, const NkRtGround &ground);

					NkPoseRagdoll ragdoll; ///< Le ragdoll simulé.
					NkRagdollBlendSettings settings; ///< Durées de la bascule et du relèvement.

					/**
					 * @brief La phase courante.
					 * @return La phase.
					 */
					[[nodiscard]] NkRagdollPhase Phase() const noexcept {
						return mPhase;
					}

					/**
					 * @brief Le poids du ragdoll dans la pose finale.
					 * @return Le fondu, de 0 (l'animation) à 1 (le ragdoll).
					 */
					[[nodiscard]] float32 Blend() const noexcept {
						return mBlend;
					}

					/**
					 * @brief Le temps passé dans la phase courante.
					 * @return Le temps, en secondes.
					 */
					[[nodiscard]] float32 PhaseTime() const noexcept {
						return mTime;
					}

					/**
					 * @brief Couché sur le dos ou sur le ventre, au début du relèvement.
					 * @return true sur le dos, false sur le ventre.
					 */
					[[nodiscard]] bool FaceUp() const noexcept {
						return mFaceUp;
					}

					/**
					 * @brief Le recalage du personnage (de l'espace de l'animation au monde) depuis le dernier
					 * relèvement.
					 * @return La matrice, possédée par l'instance ; l'identité sans recalage.
					 */
					[[nodiscard]] const math::NkMat4f &Relocation() const noexcept {
						return mReloc;
					}

					/**
					 * @brief Un recalage attend-il d'être repris par l'hôte ?
					 * @return true si Relocation n'est pas l'identité.
					 */
					[[nodiscard]] bool RelocationActive() const noexcept {
						return mRelocActive;
					}

					/**
					 * @brief L'hôte reprend le recalage dans sa propre transformation : il est rendu, puis remis à
					 * l'identité.
					 * @param out Reçoit le recalage.
					 * @return false s'il n'y en avait pas.
					 */
					bool TakeRelocation(math::NkMat4f &out);

				private:
					void Blend(const NkRtRig &rig, const math::NkMat4f *a, const math::NkMat4f *b, float32 t,
							   math::NkMat4f *out);
					void ComputeRealignment(const NkRtRig &rig, const math::NkMat4f *anim);

					NkRagdollPhase mPhase = NkRagdollPhase::NK_RagdollPhase_Animated;
					float32 mTime = 0.f, mBlend = 0.f;
					bool mFaceUp = true;
					bool mRelocActive = false;
					bool mRealignmentReady = false;
					math::NkMat4f mReloc = math::NkMat4f::Identity();
					math::NkMat4f mDeltaFrame =
						math::NkMat4f::Identity(); ///< le recalage ajoute a l'image du relevement
					math::NkMat4f mBindPelvis = math::NkMat4f::Identity();
					NkVector<math::NkMat4f> mRag, mFrozen, mTmp, mLa, mLb;
			};

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRAGDOLLBLEND_H__
