// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKTWISTCONSTRAINT_H__
#define __NKENTSEU_NKANIMA_NKTWISTCONSTRAINT_H__
// =============================================================================
// NkTwistConstraint.h (08/12/2026)
//
// La contrainte des OS DE TORSION (avant-bras, bras, cou...) posee par NkAutoRig :
// un os T dont `twistSource` nomme un os S recopie la torsion de S, multipliee par
// `twistFraction` (NkArmature.h). Appliquee en espace MONDE, APRES la resolution
// (FK, IK ou leur melange) : elle ne depend que de la pose finale, donc la bascule
// IK/FK ne peut pas la faire sauter.
//
// Pour T, P son parent, S la source, Ps le parent de S, u l'axe de P au repos (monde),
// D_X = Rpose_X . Rrepos_X^T, L = D_Ps^T . D_S :
//   theta = 2 . atan2(q(L).xyz . u, q(L).w)        (q(L).w >= 0)
//   Rpose_T = D_P . Rot(u, f . theta) . Rrepos_T   ; origine de T transportee par P.
// Un os de torsion n'a pas d'enfant (NkAutoRig) : Apply ne rafraichit aucun sous-arbre.
// =============================================================================

/**
 * @file NkTwistConstraint.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La contrainte des os de torsion (avant-bras, bras, cou) : chacun recopie une fraction de la torsion de sa
 *        source, en espace monde, après la résolution.
 * @ingroup NKAnima
 */
#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include "NKAnima/Rig/NkArmature.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Un lien de torsion, lu dans l'armature (indices de ses os).
		 */
		struct NkTwistLink {
				uint32 bone = 0;				   ///< T, l'os de torsion
				int32 parent = -1;				   ///< P, son parent
				int32 source = -1;				   ///< S, l'os dont la torsion est recopiee
				int32 sourceParent = -1;		   ///< Ps, le parent de S (-1 : la racine, D = identite)
				float32 fraction = 0.f;			   ///< f (twistFraction)
				math::NkVec3f axis{0.f, 1.f, 0.f}; ///< u, l'axe tete -> queue de P au repos, monde, unitaire
				/// (08/12/2026, PLAN_epaule_rig) 0 : torsion (twistSource, la branche d'avant,
				/// inchangee) ; 1 : DEMI-BALANCEMENT d'un os d'aide (swingSource) : u est alors l'axe tete -> queue de
				/// S au repos, et
				///   L = D_Ps^T . D_S, q = q(L) (w >= 0), q_t = normalise(q.w, (q.xyz . u) u), swing = q . conj(q_t),
				///   Rpose_H = D_P . slerp(I, swing, f) . Rrepos_H ; origine de H transportee par P.
				///   Contre-epreuve du banc --banc-aide : NK_RIG34_MUT=1 garde la torsion (q au lieu du swing).
				uint8 kind = 0;
		};

		/**
		 * @brief Applique les liens de torsion d'une armature à une pose monde quelconque.
		 * Appliquée après la résolution (FK, IK ou leur mélange), elle ne dépend que de la pose finale : la bascule
		 * IK/FK ne peut pas la faire sauter.
		 * @ingroup NKAnima
		 */
		class NkTwistConstraint {
			public:
				/**
				 * @brief Lit twistSource et twistFraction de chaque os, et garde le repos (RestJointWorld).
				 * Un os de torsion sans parent, ou dont la source est introuvable, est ignoré.
				 * @param armature L'armature lue (non gardée : les liens en sont copiés).
				 * @return Le nombre de liens.
				 */
				uint32 Build(const NkArmature &armature);

				/**
				 * @brief Le nombre de liens.
				 * @return Le nombre de liens posés par Build.
				 */
				uint32 Count() const {
					return (uint32)mLinks.Size();
				}

				/**
				 * @brief Un lien.
				 * @param k L'indice du lien, de 0 à Count() - 1 (non vérifié).
				 * @return Le lien, possédé par l'instance.
				 */
				const NkTwistLink &Link(uint32 k) const {
					return mLinks[k];
				}

				/**
				 * @brief Les repères de joints au repos (monde), un par os de l'armature.
				 * @return Les repères, possédés par l'instance ; vide avant Build.
				 */
				const math::NkMat4f *Rest() const {
					return mRest.Data();
				}

				/**
				 * @brief Remplace le repère de chaque os de torsion (axes et origine) dans une pose monde.
				 * @param world Un repère de joint par os de l'armature (monde), pose quelconque ; modifié en place.
				 * Sans effet si nullptr ou avant Build.
				 */
				void Apply(math::NkMat4f *world) const;
				/**
				 * @brief La même contrainte sur des matrices de peau (monde x inverseBind), celles du lecteur et de
				 * l'éditeur. monde = peau x inverse(inverseBind), Apply, puis peau = monde x inverseBind pour les seuls
				 * os de torsion. Un os de torsion est une feuille : ses enfants éventuels ne sont pas refaits.
				 * @param skin Les matrices de peau, une par os ; modifiées en place.
				 * @param inverseBind L'inverse du repos de chaque os.
				 * @param n Le nombre d'os ; doit valoir celui de l'armature, sinon rien ne change.
				 * @return Le nombre de liens appliqués.
				 * @note Garde un tampon interne : une instance ne s'applique pas depuis deux fils à la fois.
				 */
				uint32 ApplyToSkin(math::NkMat4f *skin, const math::NkMat4f *inverseBind, uint32 n) const;
				/**
				 * @brief La torsion de `bone` par rapport à `parent` autour de `axis` : 2 atan2(q.xyz . axis, q.w), q =
				 *        D_parent^T D_bone, q.w >= 0.
				 * @param world Les repères monde de la pose.
				 * @param rest Les repères monde du repos.
				 * @param bone L'os mesuré.
				 * @param parent L'os de référence ; -1 pour l'identité.
				 * @param axis L'axe de torsion, au repos, dans le monde, unitaire.
				 * @return L'angle, en radians.
				 */
				static float32 TwistAngle(const math::NkMat4f *world, const math::NkMat4f *rest, int32 bone,
										  int32 parent, const math::NkVec3f &axis);
				/**
				 * @brief L'angle entre les rotations des axes de deux repères.
				 * @param a Le premier repère.
				 * @param b Le second repère.
				 * @return L'angle, en radians, de 0 à pi.
				 */
				static float32 AngleBetween(const math::NkMat4f &a, const math::NkMat4f &b);

			private:
				NkVector<NkTwistLink> mLinks;
				NkVector<math::NkMat4f> mRest;
				mutable NkVector<math::NkMat4f> mWorld; ///< tampon d'ApplyToSkin (pas d'allocation par image)
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKTWISTCONSTRAINT_H__
