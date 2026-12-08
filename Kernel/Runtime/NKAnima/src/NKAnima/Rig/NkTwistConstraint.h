// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkTwistConstraint.h (08/12/2026, etude-rig-tripo-10)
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
#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include "NKAnima/Rig/NkArmature.h"

namespace nkentseu {
	namespace anim {

		/// Un lien de torsion, lu dans l'armature (indices de ses os).
		struct NkTwistLink {
				uint32 bone = 0;		  ///< T, l'os de torsion
				int32 parent = -1;		  ///< P, son parent
				int32 source = -1;		  ///< S, l'os dont la torsion est recopiee
				int32 sourceParent = -1;  ///< Ps, le parent de S (-1 : la racine, D = identite)
				float32 fraction = 0.f;	  ///< f (twistFraction)
				math::NkVec3f axis{0.f, 1.f, 0.f}; ///< u, l'axe tete -> queue de P au repos, monde, unitaire
				/// (08/12/2026, etude-rig-tripo-34, PLAN_epaule_rig) 0 : torsion (twistSource, la branche d'avant, inchangee) ;
				/// 1 : DEMI-BALANCEMENT d'un os d'aide (swingSource) : u est alors l'axe tete -> queue de S au repos, et
				///   L = D_Ps^T . D_S, q = q(L) (w >= 0), q_t = normalise(q.w, (q.xyz . u) u), swing = q . conj(q_t),
				///   Rpose_H = D_P . slerp(I, swing, f) . Rrepos_H ; origine de H transportee par P.
				///   Contre-epreuve du banc --banc-aide : NK_RIG34_MUT=1 garde la torsion (q au lieu du swing).
				uint8 kind = 0;
		};

		class NkTwistConstraint {
			public:
				/// Lit twistSource et twistFraction de chaque os ; garde le repos (RestJointWorld).
				/// Un os de torsion sans parent, ou dont la source est introuvable, est ignore.
				/// Rend le nombre de liens.
				uint32 Build(const NkArmature &armature);
				uint32 Count() const {
					return (uint32)mLinks.Size();
				}
				const NkTwistLink &Link(uint32 k) const {
					return mLinks[k];
				}
				/// Les reperes de joints au repos (monde), un par os de l'armature.
				const math::NkMat4f *Rest() const {
					return mRest.Data();
				}
				/// `world` : un repere de joint par os de l'armature (monde), pose quelconque.
				/// Remplace le repere de chaque os de torsion (axes ET origine).
				void Apply(math::NkMat4f *world) const;
				/// (08/12/2026, etude-rig-tripo-12) La meme contrainte sur des matrices de PEAU (monde x inverseBind),
				/// celles du lecteur et de l'editeur : monde = peau x inverse(inverseBind), Apply, puis peau = monde x
				/// inverseBind pour les seuls os de torsion. `n` doit valoir le nombre d'os de l'armature, sinon rien
				/// ne change. Un os de torsion est une FEUILLE : ses enfants eventuels ne sont pas refaits.
				/// Garde un tampon interne : une instance ne s'applique pas depuis deux fils a la fois. Rend le nombre
				/// de liens appliques.
				uint32 ApplyToSkin(math::NkMat4f *skin, const math::NkMat4f *inverseBind, uint32 n) const;
				/// La torsion (radians) de `bone` par rapport a `parent` (-1 : identite) autour de `axis`
				/// (repos, monde) : 2 . atan2(q.xyz . axis, q.w), q = D_parent^T . D_bone, q.w >= 0.
				static float32 TwistAngle(const math::NkMat4f *world, const math::NkMat4f *rest, int32 bone, int32 parent,
										  const math::NkVec3f &axis);
				/// L'angle (radians, 0 a pi) entre les rotations des axes de deux reperes.
				static float32 AngleBetween(const math::NkMat4f &a, const math::NkMat4f &b);

			private:
				NkVector<NkTwistLink> mLinks;
				NkVector<math::NkMat4f> mRest;
				mutable NkVector<math::NkMat4f> mWorld; ///< tampon d'ApplyToSkin (pas d'allocation par image)
		};

	} // namespace anim
} // namespace nkentseu
