/**
 * @file NkTwistConstraint.cpp
 * @brief (08/12/2026) La contrainte des os de torsion : voir NkTwistConstraint.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKAnima/Rig/NkTwistConstraint.h"
#include "NKAnima/Realtime/NkRtMath.h"
#include "NKPlatform/NkEnv.h" // (08/12/2026) contre-epreuve B1 : env::GetEnvVar

namespace nkentseu {
	namespace anim {

		namespace {
			// D_X = Rpose_X . Rrepos_X^T (identite pour -1).
			rt::NkRtQuat Delta(const math::NkMat4f *world, const math::NkMat4f *rest, int32 x) {
				if (x < 0) {
					return rt::QIdentity();
				}
				return rt::QNormalize(rt::QMul(rt::QFromMat(world[x]), rt::QConj(rt::QFromMat(rest[x]))));
			}

			// (08/12/2026) Contre-epreuve B1 de CRITERES_14 : lue une fois par processus.
			bool MutationB1() {
				static const int32 read = []() -> int32 {
					const char *v = env::GetEnvVar("NK_RIG14_MUTATION_B1");
					return (v != nullptr && v[0] == '1') ? 1 : 0;
				}();
				return read == 1;
			}

			// (08/12/2026) Contre-epreuve du banc --banc-aide (CRITERES_34 section 3) :
			// NK_RIG34_MUT=1, le lien d'aide suit q entier (la torsion n'est pas retiree). Lue une fois par processus.
			bool HelperMutated() {
				static const int32 read = []() -> int32 {
					const char *v = env::GetEnvVar("NK_RIG34_MUT");
					return (v != nullptr && v[0] == '1') ? 1 : 0;
				}();
				return read == 1;
			}
		} // namespace

		uint32 NkTwistConstraint::Build(const NkArmature &armature) {
			mLinks.Clear();
			armature.RestJointWorld(mRest);
			const uint32 n = armature.Count();
			for (uint32 i = 0; i < n; ++i) {
				const NkArmatureBone &b = armature.bones[i];
				// (08/12/2026) l'os d'aide : un lien kind 1, u = l'axe tete -> queue de S au repos.
				// Sans swingSource (tous les rigs d'avant NK_RIG34_AIDE), aucun lien de plus : les liens de torsion
				// sont les memes.
				if (!b.swingSource.Empty() && b.parent >= 0) {
					const int32 sa = armature.Find(b.swingSource.CStr());
					if (sa >= 0 && (uint32)sa != i) {
						NkTwistLink la;
						la.kind = 1;
						la.bone = i;
						la.parent = b.parent;
						la.source = sa;
						la.sourceParent = armature.bones[(uint32)sa].parent;
						la.fraction = b.swingFraction;
						const NkArmatureBone &sb = armature.bones[(uint32)sa];
						la.axis = rt::Normalize(rt::Sub(sb.tail, sb.head), rt::V3(0.f, 1.f, 0.f));
						mLinks.PushBack(la);
					}
				}
				if (b.twistSource.Empty() || b.parent < 0) {
					continue;
				}
				const int32 s = armature.Find(b.twistSource.CStr());
				if (s < 0 || (uint32)s == i) {
					continue;
				}
				NkTwistLink l;
				l.bone = i;
				l.parent = b.parent;
				l.source = s;
				l.sourceParent = armature.bones[(uint32)s].parent;
				l.fraction = b.twistFraction;
				const NkArmatureBone &p = armature.bones[(uint32)b.parent];
				l.axis = rt::Normalize(rt::Sub(p.tail, p.head), rt::V3(0.f, 1.f, 0.f));
				mLinks.PushBack(l);
			}
			return (uint32)mLinks.Size();
		}

		float32 NkTwistConstraint::TwistAngle(const math::NkMat4f *world, const math::NkMat4f *rest, int32 bone,
											  int32 parent, const math::NkVec3f &axis) {
			rt::NkRtQuat q = rt::QMul(rt::QConj(Delta(world, rest, parent)), Delta(world, rest, bone));
			if (q.w < 0.f) {
				q = rt::Q(-q.x, -q.y, -q.z, -q.w);
			}
			return 2.f * math::NkAtan2(q.x * axis.x + q.y * axis.y + q.z * axis.z, q.w);
		}

		float32 NkTwistConstraint::AngleBetween(const math::NkMat4f &a, const math::NkMat4f &b) {
			const rt::NkRtQuat q = rt::QMul(rt::QConj(rt::QFromMat(a)), rt::QFromMat(b));
			const float32 s = math::NkSqrt(q.x * q.x + q.y * q.y + q.z * q.z);
			return 2.f * math::NkAtan2(s, q.w < 0.f ? -q.w : q.w);
		}

		void NkTwistConstraint::Apply(math::NkMat4f *world) const {
			if (world == nullptr || mRest.Empty()) {
				return;
			}
			const math::NkMat4f *rest = mRest.Data();
			for (uint32 k = 0; k < (uint32)mLinks.Size(); ++k) {
				const NkTwistLink &l = mLinks[k];
				if (l.kind == 1u) {
					// (08/12/2026) LE DEMI-BALANCEMENT de l'os d'aide (NkTwistConstraint.h,
					// NkTwistLink::kind).
					rt::NkRtQuat q =
						rt::QMul(rt::QConj(Delta(world, rest, l.sourceParent)), Delta(world, rest, l.source));
					if (q.w < 0.f) {
						q = rt::Q(-q.x, -q.y, -q.z, -q.w);
					}
					const float32 tu = q.x * l.axis.x + q.y * l.axis.y + q.z * l.axis.z;
					const float32 nt = math::NkSqrt(tu * tu + q.w * q.w);
					const rt::NkRtQuat qt =
						nt > 1e-12f ? rt::Q(tu * l.axis.x / nt, tu * l.axis.y / nt, tu * l.axis.z / nt, q.w / nt)
									: rt::QIdentity();
					rt::NkRtQuat sw =
						HelperMutated() ? q : rt::QMul(q, rt::QConj(qt)); // MUTATION (NK_RIG34_MUT=1 seulement) : q
					if (sw.w < 0.f) {
						sw = rt::Q(-sw.x, -sw.y, -sw.z, -sw.w);
					}
					const float32 sv = math::NkSqrt(sw.x * sw.x + sw.y * sw.y + sw.z * sw.z);
					rt::NkRtQuat part = rt::QIdentity();
					if (sv > 1e-12f) { // slerp(I, swing, f) : meme axe, angle multiplie par f
						const float32 half = 0.5f * l.fraction * (2.f * math::NkAtan2(sv, sw.w));
						const float32 sn = math::NkSin(half) / sv;
						part = rt::Q(sw.x * sn, sw.y * sn, sw.z * sn, math::NkCos(half));
					}
					const rt::NkRtQuat dpa = Delta(world, rest, l.parent);
					const rt::NkRtQuat tota = rt::QMul(dpa, part);
					const math::NkMat4f &ra = rest[l.bone];
					const math::NkMat4f &rpa = rest[(uint32)l.parent];
					math::NkMat4f ma = ra;
					rt::SetAxes(ma, rt::QRotate(tota, rt::AxisX(ra)), rt::QRotate(tota, rt::AxisY(ra)),
								rt::QRotate(tota, rt::AxisZ(ra)));
					rt::SetOrigin(ma, rt::Add(rt::Origin(world[(uint32)l.parent]),
											  rt::QRotate(dpa, rt::Sub(rt::Origin(ra), rt::Origin(rpa)))));
					world[l.bone] = ma;
					continue;
				}
				const float32 theta = TwistAngle(world, rest, l.source, l.sourceParent, l.axis);
				const rt::NkRtQuat dp = Delta(world, rest, l.parent);
				// D_P . Rot(u, f.theta) = Rot(D_P u, f.theta) . D_P
				const rt::NkRtQuat tot = rt::QMul(rt::QFromAxisAngle(rt::QRotate(dp, l.axis), l.fraction * theta), dp);
				const math::NkMat4f &rt0 = rest[l.bone];
				const math::NkMat4f &rp = rest[(uint32)l.parent];
				math::NkMat4f m = rt0;
				rt::SetAxes(m, rt::QRotate(tot, rt::AxisX(rt0)), rt::QRotate(tot, rt::AxisY(rt0)),
							rt::QRotate(tot, rt::AxisZ(rt0)));
				rt::SetOrigin(m, rt::Add(rt::Origin(world[(uint32)l.parent]),
										 rt::QRotate(dp, rt::Sub(rt::Origin(rt0), rt::Origin(rp)))));
				world[l.bone] = m;
			}
		}

		uint32 NkTwistConstraint::ApplyToSkin(math::NkMat4f *skin, const math::NkMat4f *inverseBind, uint32 n) const {
			// (08/12/2026) La mutation de -14 (contre-epreuve prealable de B1, CRITERES_14) etait
			// ecrite EN DUR dans ce source (deux blocs « MUTATION TEMPORAIRE ») : elle ne s'active plus que par
			// NK_RIG14_MUTATION_B1=1, comme les autres mutations du banc. Sans la variable : le code d'avant -14, au
			// bit.
			const bool mutationB1 = MutationB1();
			// MUTATION (NK_RIG14_MUTATION_B1=1 seulement) : sans lien, tous les os par l'aller-retour.
			if (mutationB1 && skin != nullptr && inverseBind != nullptr && mLinks.Empty()) {
				for (uint32 j = 0; j < n; ++j) {
					skin[j] = (skin[j] * inverseBind[j].Inverse()) * inverseBind[j];
				}
				return 0;
			}
			if (skin == nullptr || inverseBind == nullptr || mLinks.Empty() || n != (uint32)mRest.Size()) {
				return 0;
			}
			if ((uint32)mWorld.Size() != n) {
				mWorld.Resize(n);
			}
			for (uint32 j = 0; j < n; ++j) {
				mWorld[j] = skin[j] * inverseBind[j].Inverse();
			}
			Apply(mWorld.Data());
			for (uint32 k = 0; k < (uint32)mLinks.Size(); ++k) {
				const uint32 b = mLinks[k].bone;
				skin[b] = mWorld[b] * inverseBind[b];
			}
			if (mutationB1) { // MUTATION (NK_RIG14_MUTATION_B1=1 seulement) : tous les os reecrits
				for (uint32 j = 0; j < n; ++j) {
					skin[j] = mWorld[j] * inverseBind[j];
				}
			}
			return (uint32)mLinks.Size();
		}

	} // namespace anim
} // namespace nkentseu
