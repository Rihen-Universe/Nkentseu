// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Realtime/NkFootIK.cpp — l'IK des pieds sur sol irregulier (voir l'en-tete).
// =============================================================================
#include "NKAnima/Realtime/NkFootIK.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			namespace {
				char LowerChar(char c) {
					return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
				}

				bool Contains(const char *name, const char *word) {
					for (; *name != '\0'; ++name) {
						const char *a = name, *b = word;
						while (*a != '\0' && *b != '\0' && LowerChar(*a) == LowerChar(*b)) {
							++a;
							++b;
						}
						if (*b == '\0')
							return true;
					}
					return false;
				}

				bool LooksLikeFoot(const char *name) {
					return Contains(name, "foot") || Contains(name, "ankle") || Contains(name, "pied") ||
						   Contains(name, "cheville");
				}
			} // namespace

			void NkRtSmoothDamp(float32 &value, float32 &velocity, float32 target, float32 smoothTime, float32 dt) {
				if (smoothTime <= 1e-5f || dt <= 0.f) {
					value = target;
					velocity = 0.f;
					return;
				}
				const float32 omega = 2.f / smoothTime;
				const float32 x = omega * dt;
				const float32 e = 1.f / (1.f + x + 0.48f * x * x + 0.235f * x * x * x);
				const float32 change = value - target;
				const float32 temp = (velocity + omega * change) * dt;
				velocity = (velocity - omega * temp) * e;
				value = target + (change + temp) * e;
			}

			float32 NkRtSolveTwoBone(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world, uint32 a,
									 uint32 b, uint32 c, const NkVec3f &target, const NkVec3f &poleDir) {
				const NkVec3f A = Origin(world[a]), B = Origin(world[b]), C = Origin(world[c]);
				const float32 l1 = Distance(A, B), l2 = Distance(B, C);
				if (l1 < 1e-6f || l2 < 1e-6f)
					return Distance(C, target);
				const NkVec3f toTarget = Sub(target, A);
				float32 d = Length(toTarget);
				const NkVec3f dir = Normalize(toTarget, Normalize(Sub(C, A), V3(0.f, -1.f, 0.f)));
				const float32 dMax = (l1 + l2) * 0.99995f;
				const float32 dMin = std::fabs(l1 - l2) * 1.0001f + 1e-5f;
				d = Clamp(d, dMin, dMax);
				const NkVec3f pole = Sub(poleDir, Scale(dir, Dot(poleDir, dir)));
				const NkVec3f n = Normalize(pole, AnyPerpendicular(dir));
				const float32 cosA = Clamp((l1 * l1 + d * d - l2 * l2) / (2.f * l1 * d), -1.f, 1.f);
				const float32 sinA = std::sqrt(1.f - cosA * cosA);
				const NkVec3f B2 = Add(A, Add(Scale(dir, l1 * cosA), Scale(n, l1 * sinA)));
				const NkVec3f C2 = Madd(A, dir, d);
				RotateAbout(world[a], QFromTo(Sub(B, A), Sub(B2, A)), A);
				rig.RefreshDescendants(a, local, world);
				const NkVec3f Bn = Origin(world[b]), Cn = Origin(world[c]);
				RotateAbout(world[b], QFromTo(Sub(Cn, Bn), Sub(C2, Bn)), Bn);
				rig.RefreshDescendants(b, local, world);
				return Distance(Origin(world[c]), target);
			}

			uint32 NkFootIK::Setup(const NkRtRig &rig, const math::NkMat4f *bindWorld, int32 pelvis) {
				mRig = &rig;
				mLegs.Clear();
				mBind.Clear();
				mPelvisJoint = -1;
				Reset();
				if (bindWorld == nullptr || rig.Count() == 0u)
					return 0u;
				mBind.Resize(rig.Count());
				mBindFloor = 1e30f;
				for (uint32 j = 0; j < rig.Count(); ++j) {
					mBind[j] = bindWorld[j];
					if (bindWorld[j].m31 < mBindFloor)
						mBindFloor = bindWorld[j].m31;
				}
				for (uint32 j = 0; j < rig.Count(); ++j) {
					if (!LooksLikeFoot(rig.Name(j)))
						continue;
					const int32 knee = rig.Parent(j);
					if (knee < 0 || LooksLikeFoot(rig.Name((uint32)knee)))
						continue;
					const int32 hip = rig.Parent((uint32)knee);
					if (hip < 0)
						continue;
					NkFootIKLeg l;
					l.hip = hip;
					l.knee = knee;
					l.ankle = (int32)j;
					l.toe = rig.FirstChild(j);
					(void)AddLeg(l);
				}
				if (pelvis >= 0 && (uint32)pelvis < rig.Count()) {
					mPelvisJoint = pelvis;
				} else if (!mLegs.Empty()) {
					const int32 p = rig.Parent((uint32)mLegs[0].j.hip);
					mPelvisJoint = p >= 0 ? p : mLegs[0].j.hip;
				}
				return (uint32)mLegs.Size();
			}

			bool NkFootIK::AddLeg(const NkFootIKLeg &leg) {
				if (mRig == nullptr)
					return false;
				const NkRtRig &rig = *mRig;
				const uint32 n = rig.Count();
				if (leg.hip < 0 || leg.knee < 0 || leg.ankle < 0 || (uint32)leg.hip >= n || (uint32)leg.knee >= n ||
					(uint32)leg.ankle >= n)
					return false;
				// La chaine doit descendre : genou sous la hanche, cheville sous le genou.
				if (!rig.IsInSubtree((uint32)leg.knee, (uint32)leg.hip) ||
					!rig.IsInSubtree((uint32)leg.ankle, (uint32)leg.knee))
					return false;
				Leg l;
				l.j = leg;
				if (l.j.toe >= 0 && ((uint32)l.j.toe >= n || !rig.IsInSubtree((uint32)l.j.toe, (uint32)leg.ankle)))
					l.j.toe = -1;
				l.restAnkle = mBind[(uint32)leg.ankle].m31 - mBindFloor;
				l.reach = Distance(Origin(mBind[(uint32)leg.hip]), Origin(mBind[(uint32)leg.knee])) +
						  Distance(Origin(mBind[(uint32)leg.knee]), Origin(mBind[(uint32)leg.ankle]));
				mLegs.PushBack(l);
				if (mPelvisJoint < 0) {
					const int32 p = rig.Parent((uint32)leg.hip);
					mPelvisJoint = p >= 0 ? p : leg.hip;
				}
				return true;
			}

			void NkFootIK::Reset() {
				mPelvis = 0.f;
				mPelvisVel = 0.f;
				mPrimed = false;
				for (uint32 i = 0; i < (uint32)mLegs.Size(); ++i) {
					mLegs[i].off = 0.f;
					mLegs[i].offVel = 0.f;
				}
			}

			void NkFootIK::Relax() {
				Reset();
				mPrimed = true;
			}

			void NkFootIK::Apply(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world,
								 const math::NkMat4f *footSource, float32 groundRefY, const NkRtGround &ground,
								 float32 dt) {
				if (mLegs.Empty() || mPelvisJoint < 0 || NkRtMutated(NK_RtMutation_Footik_Off))
					return;
				const NkFootIKSettings &s = settings;
				const float32 weight = Clamp(s.weight, 0.f, 1.f);
				if (weight <= 0.f)
					return;
				const math::NkMat4f *src = footSource != nullptr ? footSource : world;
				const NkVec3f up = V3(0.f, 1.f, 0.f);
				const NkVec3f down = V3(0.f, -1.f, 0.f);
				const float32 length = s.maxStepUp + s.maxStepDown;

				// 1. Le sol sous chaque pied.
				bool anySupport = false;
				float32 lowest = 1e30f;
				for (uint32 i = 0; i < (uint32)mLegs.Size(); ++i) {
					Leg &l = mLegs[i];
					const NkVec3f a = Origin(src[(uint32)l.j.ankle]);
					NkRtRayHit h;
					bool hit = ground.Cast(V3(a.x, groundRefY + s.maxStepUp, a.z), down, length, h);
					NkVec3f point = h.point, normal = h.normal;
					if (l.j.toe >= 0) {
						const NkVec3f t = Origin(src[(uint32)l.j.toe]);
						NkRtRayHit ht;
						if (ground.Cast(V3(t.x, groundRefY + s.maxStepUp, t.z), down, length, ht)) {
							if (!hit || ht.point.y > point.y) {
								point = ht.point;
								normal = hit ? Normalize(Add(normal, ht.normal), up) : ht.normal;
							} else {
								normal = Normalize(Add(normal, ht.normal), up);
							}
							hit = true;
						}
					}
					const float32 target = hit ? point.y - groundRefY : 0.f;
					const float32 lift = (a.y - groundRefY) - l.restAnkle;
					l.st.grounded = hit;
					l.st.groundPoint = point;
					l.st.groundNormal = hit ? Normalize(normal, up) : up;
					l.st.plant = 1.f - SmoothStep(s.plantLow, s.plantHigh, lift);
					if (!mPrimed) {
						l.off = target;
						l.offVel = 0.f;
					} else {
						NkRtSmoothDamp(l.off, l.offVel, target, s.footSmoothTime, dt);
					}
					l.st.offset = l.off;
					if (l.st.plant >= 0.5f) {
						anySupport = true;
						if (target < lowest)
							lowest = target;
					}
				}

				// 2. Le bassin : du plus petit decalage des pieds en appui.
				float32 pelvis = anySupport ? lowest : 0.f;
				// ... et assez pour que chaque jambe en appui ATTEIGNE sa cible : une
				// jambe tendue dont la hanche a glisse (l'equilibre) ne la touche plus.
				for (uint32 i = 0; i < (uint32)mLegs.Size() && anySupport; ++i) {
					const Leg &l = mLegs[i];
					if (l.st.plant < 0.5f)
						continue;
					const NkVec3f H0 = Origin(world[(uint32)l.j.hip]);
					const NkVec3f T = Madd(Origin(src[(uint32)l.j.ankle]), up, l.off * weight);
					const float32 lmax = 0.995f * l.reach;
					const float32 dx = H0.x - T.x, dz = H0.z - T.z;
					const float32 r2 = dx * dx + dz * dz;
					if (r2 < lmax * lmax) {
						const float32 pMax = T.y - H0.y + std::sqrt(lmax * lmax - r2);
						if (pMax < pelvis)
							pelvis = pMax;
					}
				}
				pelvis = Clamp(pelvis, -s.maxPelvisDrop, s.maxPelvisRise);
				if (NkRtMutated(NK_RtMutation_Footik_No_Pelvis))
					pelvis = 0.f;
				if (!mPrimed) {
					mPelvis = pelvis * weight;
					mPelvisVel = 0.f;
				} else {
					NkRtSmoothDamp(mPelvis, mPelvisVel, pelvis * weight, s.pelvisSmoothTime, dt);
				}
				const uint32 pj = (uint32)mPelvisJoint;
				world[pj].m31 += mPelvis;
				rig.RefreshDescendants(pj, local, world);

				// 3. et 4. Chaque jambe, puis son pied.
				for (uint32 i = 0; i < (uint32)mLegs.Size(); ++i) {
					Leg &l = mLegs[i];
					const uint32 ih = (uint32)l.j.hip, ik = (uint32)l.j.knee, ia = (uint32)l.j.ankle;
					const NkVec3f aAnim = Origin(src[ia]);
					const NkVec3f target = Madd(aAnim, up, l.off * weight);
					// Le cote du genou : le plan de la pose (sinon les orteils, sinon +Z).
					const NkVec3f A = Origin(world[ih]), B = Origin(world[ik]), C = Origin(world[ia]);
					const NkVec3f dir = Normalize(Sub(C, A), down);
					NkVec3f pole = Sub(Sub(B, A), Scale(dir, Dot(Sub(B, A), dir)));
					if (Length(pole) < 0.01f * Distance(A, B)) {
						NkVec3f toe = V3(0.f, 0.f, 1.f);
						if (l.j.toe >= 0)
							toe = Sub(Origin(world[(uint32)l.j.toe]), C);
						pole = Sub(toe, Scale(dir, Dot(toe, dir)));
					}
					l.st.reachError = NkRtSolveTwoBone(rig, local, world, ih, ik, ia, target, pole);
					l.st.target = target;
					// Le pied : son orientation animee, puis la pente au prorata de l'appui.
					const NkRtQuat qReturn = QMul(QFromMat(src[ia]), QConj(QFromMat(world[ia])));
					NkRtQuat qSlope = QFromTo(up, l.st.groundNormal);
					const float32 angle = QAngle(qSlope);
					float32 part = l.st.plant * weight;
					if (angle > s.maxFootTilt && angle > 1e-6f)
						part *= s.maxFootTilt / angle;
					qSlope = QScale(qSlope, part);
					RotateAbout(world[ia], QMul(qSlope, qReturn), Origin(world[ia]));
					rig.RefreshDescendants(ia, local, world);
				}
				mPrimed = true;
			}

		} // namespace rt
	} // namespace anim
} // namespace nkentseu
