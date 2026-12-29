#pragma once

#ifndef __NKENTSEU_NKANIMA_NKSPRINGBONES_H__
#define __NKENTSEU_NKANIMA_NKSPRINGBONES_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Realtime/NkSpringBones.h — LE MOUVEMENT SECONDAIRE A RESSORTS (os « suiveurs »).
//
// Une queue de cheval, une queue, une antenne, une sangle : des chaines d'os qui
// SUIVENT l'animation avec du retard, du depassement et du poids, au lieu de la
// recopier. Chaque os d'une chaine porte une particule au bout (sa « pointe ») :
//
//   la CIBLE        = ou la pointe serait si l'os gardait sa pose animee, sous son
//                     parent DEJA corrige (la chaine se plie de proche en proche) ;
//   le RESSORT      = raideur k vers la cible, amortissement c sur la vitesse
//                     RELATIVE a la cible (suivre n'est pas freine), trainee d sur
//                     la vitesse absolue (l'air), gravite g ;
//   les LIMITES     = longueur de l'os gardee exactement, angle maximal entre l'os
//                     simule et l'os anime, spheres de collision (la tete, le dos).
//
// ⚠️ L'INTEGRATION EST IMPLICITE (Euler retrograde), en sous-pas fixes :
//     v1 = (v0 + h (k (cible - x0) + c v_cible + g)) / (1 + h (c + d) + h^2 k)
// Elle est inconditionnellement stable : une raideur de 5 000 a 15 images par
// seconde converge au lieu d'exploser. C'est le critere « le ressort converge sans
// exploser » du banc ; la mutation NK_RtMutation_Spring_Explicit (Euler explicite, un
// seul pas par image) le fait rougir.
//
// Temps reel : cout par image = (os des chaines) x (sous-pas) + le rafraichissement
// du sous-arbre de chaque os tourne. Aucune allocation apres Setup.
// =============================================================================

/**
 * @file NkSpringBones.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le mouvement secondaire à ressorts : des chaînes d'os (queue de cheval, queue, antenne, sangle) qui suivent
 *        l'animation avec retard, dépassement et poids.
 * @ingroup NKAnima
 */

#include "NKAnima/Realtime/NkRtGround.h"
#include "NKAnima/Realtime/NkRtMath.h"
#include "NKAnima/Realtime/NkRtRig.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/**
			 * @brief Le réglage du ressort d'une chaîne.
			 * @ingroup NKAnima
			 */
			struct NkSpringParams {
					float32 stiffness = 90.f; ///< k (1/s^2) : le rappel vers la pose animee
					float32 damping = 9.f;	  ///< c (1/s)   : sur la vitesse RELATIVE a la cible
					float32 drag = 0.6f;	  ///< d (1/s)   : sur la vitesse absolue (l'air)
					float32 gravity = 1.f;	  ///< fraction de la gravite appliquee
					float32 maxAngle = 1.3f;  ///< ecart maximal a l'os anime (radians)
			};

			/**
			 * @brief Une sphère de collision portée par un joint (la tête, le dos) : les pointes n'y entrent pas.
			 * @ingroup NKAnima
			 */
			struct NkSpringCollider {
					int32 joint = -1;				  ///< le joint qui porte la sphere
					NkVec3f offset = {0.f, 0.f, 0.f}; ///< dans le repere de ce joint
					float32 radius = 0.1f;
			};

			/**
			 * @brief Les chaînes d'os à ressorts d'un personnage.
			 * Chaque os porte une particule à sa pointe, rappelée vers la pointe animée sous son parent déjà corrigé.
			 * L'intégration est implicite (Euler rétrograde) en sous-pas fixes : elle est stable quelle que soit la
			 * raideur. Aucune allocation après Setup ; une instance par personnage.
			 * @ingroup NKAnima
			 */
			class NkSpringBones {
				public:
					/**
					 * @brief Ajoute une chaîne, à appeler après Setup.
					 * @param joints Les joints de la chaîne, du plus proche du corps au bout ; le parent du premier est
					 * l'ancre (il suit l'animation).
					 * @param count Le nombre de joints.
					 * @param params Le réglage du ressort (copié).
					 * @param weight Le dosage, de 0 (l'animation) à 1.
					 * @return L'indice de la chaîne, ou -1.
					 */
					int32 AddChain(const uint32 *joints, uint32 count, const NkSpringParams &params,
								   float32 weight = 1.f);
					/**
					 * @brief Ajoute les chaînes dont le nom des os contient l'un des mots (« ponytail », « hair », «
					 * tail », « spring », « jiggle »...) : chaque suite d'os ainsi nommés, du parent à l'enfant,
					 * devient une chaîne.
					 * @param words Les mots cherchés.
					 * @param wordCount Le nombre de mots.
					 * @param params Le réglage du ressort de chaque chaîne (copié).
					 * @return Le nombre de chaînes ajoutées ; 0 avant Setup.
					 */
					uint32 AddChainsByName(const char *const *words, uint32 wordCount, const NkSpringParams &params);

					/**
					 * @brief Pose le squelette et sa pose de repos monde (les longueurs, les pointes).
					 * @param rig Le squelette ; gardé par adresse, il doit vivre plus longtemps que l'instance.
					 * @param bindWorld La pose de repos monde, une matrice par joint (copiée).
					 * @return false si `bindWorld` est nul ou le squelette vide.
					 */
					bool Setup(const NkRtRig &rig, const math::NkMat4f *bindWorld);
					/**
					 * @brief Pose les particules sur la pose donnée, vitesses nulles (début, téléportation).
					 * @param world La pose monde, une matrice par joint.
					 */
					void Reset(const math::NkMat4f *world);
					/**
					 * @brief Calcule une image : corrige en place la pose animée entrante, déjà en monde.
					 * @param rig Le squelette.
					 * @param local La pose animée locale, pour rafraîchir les sous-arbres.
					 * @param world La pose animée monde ; modifiée en place.
					 * @param dt Le pas de temps, en secondes (découpé en sous-pas d'au plus maxSubstep).
					 * @param ground Optionnel (nullptr) : le sol de l'hôte, que les pointes ne traversent pas.
					 */
					void Apply(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world, float32 dt,
							   const NkRtGround *ground = nullptr);

					/**
					 * @brief Ajoute une sphère de collision.
					 * @param c La sphère (copiée).
					 */
					void AddCollider(const NkSpringCollider &c) {
						mColliders.PushBack(c);
					}

					/**
					 * @brief Retire toutes les sphères de collision.
					 */
					void ClearColliders() {
						mColliders.Clear();
					}

					NkVec3f gravity = {0.f, -9.81f, 0.f};
					float32 maxSubstep = 1.f / 120.f; ///< le pas d'integration maximal
					float32 teleportDistance = 1.0f;  ///< un saut de l'ancre plus grand : Reset
					float32 groundRadius = 0.02f;	  ///< distance gardee au sol par les pointes (m)

					/**
					 * @brief Le nombre de chaînes.
					 * @return Le nombre de chaînes ajoutées.
					 */
					[[nodiscard]] uint32 ChainCount() const noexcept {
						return (uint32)mChains.Size();
					}

					/**
					 * @brief Le réglage de la chaîne `i`, modifiable.
					 * @param i L'indice de la chaîne (non vérifié).
					 * @return Le réglage, possédé par l'instance.
					 */
					NkSpringParams &Params(uint32 i) {
						return mChains[i].params;
					}

					/**
					 * @brief Le dosage de la chaîne `i`, modifiable : 0 rend l'animation, 1 le ressort.
					 * @param i L'indice de la chaîne (non vérifié).
					 * @return Le dosage, possédé par l'instance.
					 */
					float32 &Weight(uint32 i) {
						return mChains[i].weight;
					}

					/**
					 * @brief Le plus grand écart angulaire entre l'os simulé et l'os animé à la dernière image, que le
					 * banc et les démos lisent.
					 * @return L'écart, en radians.
					 */
					[[nodiscard]] float32 LastMaxDeviation() const noexcept {
						return mLastMaxDev;
					}

					/**
					 * @brief La pointe simulée du `k`-ième os de la chaîne `i`.
					 * @param i L'indice de la chaîne.
					 * @param k L'indice de l'os dans la chaîne.
					 * @return La pointe, dans le monde ; {0, 0, 0} hors des bornes.
					 */
					[[nodiscard]] NkVec3f Tip(uint32 i, uint32 k) const;

					/**
					 * @brief La plus grande vitesse de pointe de la dernière image.
					 * @return La vitesse, en m/s.
					 */
					[[nodiscard]] float32 LastMaxSpeed() const noexcept {
						return mLastMaxSpeed;
					}

				private:
					struct Bone {
							uint32 joint = 0;
							NkVec3f tipLocal = {0.f, 0.f, 0.f}; ///< la pointe dans le repere du joint
							float32 length = 0.f;
							NkVec3f p = {0.f, 0.f, 0.f}, v = {0.f, 0.f, 0.f};
							NkVec3f prevTarget = {0.f, 0.f, 0.f}, prevAnchor = {0.f, 0.f, 0.f};
					};

					struct Chain {
							NkVector<Bone> bones;
							NkSpringParams params;
							float32 weight = 1.f;
							bool primed = false;
					};

					const NkRtRig *mRig = nullptr;
					NkVector<math::NkMat4f> mBind; ///< la pose de repos monde (longueurs, pointes)
					NkVector<Chain> mChains;
					NkVector<NkSpringCollider> mColliders;
					float32 mLastMaxDev = 0.f;
					float32 mLastMaxSpeed = 0.f;
					bool mReady = false;
			};

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKSPRINGBONES_H__
