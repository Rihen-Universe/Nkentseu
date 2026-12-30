/**
 * @file NkFootIK.h
 * @brief L'IK des pieds sur sol irrégulier en temps réel : rayons sous les pieds, bassin abaissé, IK à deux os par
 *        jambe, pied incliné sur la normale du sol.
 * @details L'IK DES PIEDS SUR SOL IRREGULIER, en temps reel.
 *
 *          L'animation a ete faite sur un sol plat (a `groundRefY`) ; le monde ne l'est
 *          pas. A chaque image :
 *            1. sous chaque pied (cheville et orteil), un LANCER DE RAYON de l'hote donne la
 *               hauteur du sol et sa normale ; l'ecart au sol de reference est le DECALAGE
 *               du pied (positif sur une marche, negatif dans un creux) ;
 *            2. le BASSIN descend (ou monte) du plus petit decalage des pieds en appui :
 *               sans lui, la jambe tendue du pied le plus bas ne l'atteint pas ; et assez
 *               pour que chaque jambe en appui reste a PORTEE de sa cible ;
 *            3. chaque jambe est resolue par une IK A DEUX OS (hanche, genou, cheville)
 *               vers la cheville animee + son decalage ; le genou garde le plan de la pose
 *               animee (sinon : la direction des orteils) ;
 *            4. le pied reprend son orientation animee, puis s'incline sur la normale du
 *               sol, au prorata de son POIDS D'APPUI (un pied leve ne s'incline pas).
 *
 *          ⚠️ Les decalages et le bassin sont LISSES par un ressort critique dont l'etat
 *          est garde ici (valeur + vitesse) -- jamais en repartant de la pose courante,
 *          qui a deja bouge a l'image d'avant (un poids applique chaque image depuis la
 *          position courante devient un TAUX, memoire du 26/09).
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKFOOTIK_H__
#define __NKENTSEU_NKANIMA_NKFOOTIK_H__

#include "NKAnima/Realtime/NkRtGround.h"
#include "NKAnima/Realtime/NkRtRig.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/**
			 * @brief Les joints d'une jambe : hanche, genou, cheville, orteil (-1 : absent).
			 * @ingroup NKAnima
			 */
			struct NkFootIKLeg {
					/// @brief Indices des joints de la jambe : hanche, genou, cheville, orteil (-1 : absent).
					int32 hip = -1, knee = -1, ankle = -1, toe = -1;
			};

			/**
			 * @brief Les réglages de l'IK des pieds.
			 * @ingroup NKAnima
			 */
			struct NkFootIKSettings {
					float32 maxStepUp = 0.45f;	   ///< marche la plus haute cherchee (m)
					float32 maxStepDown = 0.45f;   ///< creux le plus profond cherche (m)
					float32 maxPelvisDrop = 0.45f; ///< le bassin descend au plus de... (m)
					float32 maxPelvisRise = 0.45f; ///< Le bassin monte au plus de cette hauteur (m).
					float32 pelvisSmoothTime = 0.06f; ///< s (0 : immediat)
					float32 footSmoothTime = 0.04f;	  ///< s (0 : immediat)
					float32 plantLow = 0.04f;		  ///< levee de la cheville en dessous : appui plein
					float32 plantHigh = 0.20f;		  ///< au-dessus : pied leve (poids 0)
					float32 maxFootTilt = 0.6f;		  ///< inclinaison maximale du pied (rad)
					float32 weight = 1.f;			  ///< dosage global (0 : l'animation)
			};

			/**
			 * @brief L'état d'une jambe après la dernière image (pour l'affichage et les bancs).
			 * @ingroup NKAnima
			 */
			struct NkFootIKLegState {
					bool grounded = false; ///< Vrai si le pied a trouvé le sol.
					NkVec3f groundPoint = {0.f, 0.f, 0.f}; ///< Point du sol sous le pied.
					NkVec3f groundNormal = {0.f, 1.f, 0.f}; ///< Normale du sol en ce point.
					float32 offset = 0.f; ///< decalage lisse applique (m)
					float32 plant = 0.f;  ///< poids d'appui (0..1)
					NkVec3f target = {0.f, 0.f, 0.f}; ///< Position visée par la cheville.
					float32 reachError = 0.f; ///< distance cheville-cible apres IK (m)
			};

			/**
			 * @brief L'IK des pieds d'un personnage sur un sol irrégulier.
			 * L'animation a été faite sur un sol plat (à `groundRefY`) ; à chaque image, le bassin descend du plus
			 * petit décalage des pieds en appui, chaque jambe est résolue vers la cheville animée plus son décalage, et
			 * le pied s'incline sur la normale du sol au prorata de son poids d'appui. Les décalages et le bassin sont
			 * lissés par un ressort critique dont l'état est gardé ici. Une instance par personnage.
			 * @ingroup NKAnima
			 */
			class NkFootIK {
				public:
					/**
					 * @brief Pose le squelette, sa pose de repos monde, et les jambes trouvées par leurs noms (foot ou
					 * ankle, puis le parent est le genou, son parent la hanche, le premier enfant l'orteil).
					 * @param rig Le squelette ; gardé par adresse, il doit vivre plus longtemps que l'instance.
					 * @param bindWorld La pose de repos monde, une matrice par joint (copiée).
					 * @param pelvis L'indice du bassin ; -1 pour le parent de la première hanche.
					 * @return Le nombre de jambes trouvées.
					 */
					uint32 Setup(const NkRtRig &rig, const math::NkMat4f *bindWorld, int32 pelvis = -1);
					/**
					 * @brief Ajoute une jambe donnée à la main (rig sans noms), après Setup.
					 * @param leg Les joints de la jambe.
					 * @return false avant Setup ou si un joint est hors du squelette.
					 */
					bool AddLeg(const NkFootIKLeg &leg);
					/**
					 * @brief Les lissages repartent de zero et la prochaine image se pose d'un coup
					 * (teleportation, changement de sol).
					 */
					void Reset();
					/**
					 * @brief Les lissages repartent de zero, SANS saut : la prochaine image glisse
					 * depuis l'animation (apres un relevement).
					 */
					void Relax();

					/**
					 * @brief Calcule une image : corrige en place la pose entrante.
					 * @param rig Le squelette.
					 * @param local La pose locale, pour rafraîchir les sous-arbres.
					 * @param world La pose entrante, dans le monde ; corrigée en place.
					 * @param footSource La pose où lire les pieds animés ; nullptr pour `world`. Un équilibre qui a
					 * déjà déplacé le bassin passe la pose d'avant lui, pour que les pieds restent plantés où
					 * l'animation les met.
					 * @param groundRefY La hauteur du sol sur lequel l'animation a été faite (monde, mètres).
					 * @param ground Le sol réel de l'hôte.
					 * @param dt Le pas de temps, en secondes.
					 */
					void Apply(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world,
							   const math::NkMat4f *footSource, float32 groundRefY, const NkRtGround &ground,
							   float32 dt);

					NkFootIKSettings settings; ///< Réglages de l'IK des pieds.

					/**
					 * @brief Le nombre de jambes.
					 * @return Le nombre de jambes trouvées ou ajoutées.
					 */
					[[nodiscard]] uint32 LegCount() const noexcept {
						return (uint32)mLegs.Size();
					}

					/**
					 * @brief L'état de la jambe `i` après la dernière image.
					 * @param i L'indice de la jambe (non vérifié).
					 * @return L'état, possédé par l'instance.
					 */
					[[nodiscard]] const NkFootIKLegState &LegState(uint32 i) const {
						return mLegs[i].st;
					}

					/**
					 * @brief Les joints de la jambe `i`.
					 * @param i L'indice de la jambe (non vérifié).
					 * @return Les joints, possédés par l'instance.
					 */
					[[nodiscard]] const NkFootIKLeg &LegJoints(uint32 i) const {
						return mLegs[i].j;
					}

					/**
					 * @brief Le décalage lissé du bassin à la dernière image.
					 * @return Le décalage vertical, en mètres (négatif : le bassin descend).
					 */
					[[nodiscard]] float32 PelvisOffset() const noexcept {
						return mPelvis;
					}

					/**
					 * @brief Le joint du bassin.
					 * @return Son indice, ou -1.
					 */
					[[nodiscard]] int32 Pelvis() const noexcept {
						return mPelvisJoint;
					}

					/**
					 * @brief La hauteur de cheville au repos, au-dessus du sol du repos.
					 * @param i L'indice de la jambe (non vérifié).
					 * @return La hauteur, en mètres.
					 */
					[[nodiscard]] float32 RestAnkleHeight(uint32 i) const {
						return mLegs[i].restAnkle;
					}

				private:
					struct Leg {
							NkFootIKLeg j;
							float32 restAnkle = 0.08f;
							float32 reach = 0.8f; ///< hanche-genou + genou-cheville (repos)
							float32 off = 0.f, offVel = 0.f;
							NkFootIKLegState st;
					};

					const NkRtRig *mRig = nullptr;
					NkVector<math::NkMat4f> mBind;
					float32 mBindFloor = 0.f;
					NkVector<Leg> mLegs;
					int32 mPelvisJoint = -1;
					float32 mPelvis = 0.f, mPelvisVel = 0.f;
					bool mPrimed = false;
			};

			/**
			 * @brief L'IK à deux os sur des matrices monde : la chaîne `a`, `b`, `c` est tournée pour que `c` atteigne
			 *        `target`, le coude ou le genou du côté de `poleDir`.
			 * Les sous-arbres sont rafraîchis depuis `local`.
			 * @param rig Le squelette.
			 * @param local La pose locale.
			 * @param world La pose monde ; modifiée en place.
			 * @param a Le premier joint (hanche, épaule).
			 * @param b Le joint du milieu (genou, coude).
			 * @param c Le bout (cheville, poignet).
			 * @param target La cible de `c`, dans le monde.
			 * @param poleDir La direction vers laquelle plier `b`, dans le monde.
			 * @return La distance restante à la cible, en mètres.
			 * @ingroup NKAnima
			 */
			float32 NkRtSolveTwoBone(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world, uint32 a,
									 uint32 b, uint32 c, const NkVec3f &target, const NkVec3f &poleDir);

			/**
			 * @brief Le ressort critique : un lissage sans dépassement, dont l'état est tenu par l'appelant.
			 * @param value La valeur lissée ; modifiée en place.
			 * @param velocity Sa vitesse ; modifiée en place.
			 * @param target La valeur visée.
			 * @param smoothTime Le temps de lissage, en secondes (0 : immédiat).
			 * @param dt Le pas de temps, en secondes.
			 * @ingroup NKAnima
			 */
			void NkRtSmoothDamp(float32 &value, float32 &velocity, float32 target, float32 smoothTime, float32 dt);

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKFOOTIK_H__
