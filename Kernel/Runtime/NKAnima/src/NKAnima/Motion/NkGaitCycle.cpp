// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Motion/NkGaitCycle.cpp — un cycle de marche, analyse (voir NkGaitCycle.h).
// =============================================================================
#include "NKAnima/Motion/NkGaitCycle.h"
#include "NKAnima/Realtime/NkRtRig.h" // les mutations des bancs

#include <cmath>

namespace nkentseu {
	namespace anim {

		using math::NkVec3f;

		namespace {
			NkVec3f VecAdd(const NkVec3f &a, const NkVec3f &b) {
				return NkVec3f(a.x + b.x, a.y + b.y, a.z + b.z);
			}

			NkVec3f VecSub(const NkVec3f &a, const NkVec3f &b) {
				return NkVec3f(a.x - b.x, a.y - b.y, a.z - b.z);
			}

			NkVec3f VecScale(const NkVec3f &a, float32 s) {
				return NkVec3f(a.x * s, a.y * s, a.z * s);
			}

			float32 VecLength(const NkVec3f &a) {
				return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
			}

			/// La phase ramenee a [0 ; 1[.
			float32 Phase(float32 phase) {
				const float32 u = phase - std::floor(phase);
				return (u >= 0.f && u < 1.f) ? u : 0.f;
			}

			/// Une suite periodique de N images (la derniere vaut la premiere), lue a la phase `phase`.
			NkVec3f SampleAt(const NkVector<NkVec3f> &sequence, float32 phase) {
				const usize n = sequence.Size();
				if (n == 0) {
					return NkVec3f(0.f, 0.f, 0.f);
				}
				if (n == 1) {
					return sequence[0];
				}
				const float32 x = Phase(phase) * (float32)(n - 1);
				usize k = (usize)x;
				if (k > n - 2) {
					k = n - 2;
				}
				const float32 t = x - (float32)k;
				return VecAdd(sequence[k], VecScale(VecSub(sequence[k + 1], sequence[k]), t));
			}
		} // namespace

		float32 NkGaitCycle::StrideLength() const noexcept {
			return VecLength(stride);
		}

		float32 NkGaitCycle::Speed() const noexcept {
			return duration > 0.f ? VecLength(stride) / duration : 0.f;
		}

		bool NkAnalyseGait(const NkVector<NkVec3f> &root, const NkVector<NkVector<NkVec3f>> &feet, float32 duration,
						   float32 plantSpeed, NkGaitCycle &out) {
			out = NkGaitCycle{};
			const usize n = root.Size();
			if (n < 3 || duration <= 0.f) {
				return false;
			}
			for (usize i = 0; i < feet.Size(); ++i) {
				if (feet[i].Size() != n) {
					return false;
				}
			}
			out.duration = duration;
			out.origin = root[0];
			// LA FOULEE : la derniere image est la premiere, avancee d'une foulee.
			// MUTATION gait_no_stride : elle n'est pas retiree -- la racine et les pieds
			// gardent leur avance, le repere moyen ne bouge plus.
			out.stride = rt::NkRtMutated(rt::NK_RtMutation_Gait_No_Stride) ? NkVec3f(0.f, 0.f, 0.f)
																		   : VecSub(root[n - 1], root[0]);
			const float32 step = 1.f / (float32)(n - 1);
			const float32 dt = duration * step;
			auto Frame = [&](usize k) {
				// La position de l'appui k le long de la marche.
				return VecAdd(out.origin, VecScale(out.stride, (float32)k * step));
			};
			out.residual.Resize(n);
			for (usize k = 0; k < n; ++k) {
				out.residual[k] = VecSub(root[k], Frame(k));
			}
			// La foulee VRAIE ferme la boucle des pieds dans le monde, mutation ou pas :
			// c'est elle qui dit ou est l'image d'avant la premiere, et ce qu'est « lent ».
			const NkVec3f loop = VecSub(root[n - 1], root[0]);
			const float32 threshold = plantSpeed > 0.f ? plantSpeed : VecLength(loop) / duration / 8.f;
			out.feet.Resize(feet.Size());
			for (usize i = 0; i < feet.Size(); ++i) {
				NkGaitFoot &f = out.feet[i];
				const NkVector<NkVec3f> &world = feet[i];
				f.track.Resize(n);
				f.planted.Resize(n);
				f.floor = world[0].y;
				for (usize k = 0; k < n; ++k) {
					f.track[k] = VecSub(world[k], Frame(k));
					f.floor = world[k].y < f.floor ? world[k].y : f.floor;
				}
				// Plante : la cheville ne bouge pas dans le MONDE (vitesse centree, la boucle
				// prolongee d'une foulee de part et d'autre).
				uint32 planted = 0;
				for (usize k = 0; k < n; ++k) {
					const NkVec3f prev = k > 0 ? world[k - 1] : VecSub(world[n - 2], loop);
					const NkVec3f next = k + 1 < n ? world[k + 1] : VecAdd(world[1], loop);
					const float32 v = VecLength(VecSub(next, prev)) / (2.f * dt);
					f.planted[k] = v < threshold ? 1u : 0u;
					if (k + 1 < n && f.planted[k] != 0u) {
						++planted;
					}
				}
				f.plantedShare = (float32)planted * step;
				for (usize k = 0; k + 1 < n; ++k) {
					if (f.planted[k] != 0u && f.planted[k + 1] != 0u) {
						const float32 d = VecLength(VecSub(world[k + 1], world[k]));
						f.slip = d > f.slip ? d : f.slip;
					}
				}
			}
			return true;
		}

		NkVec3f NkGaitSample(const NkVector<NkVec3f> &track, float32 phase) noexcept {
			return SampleAt(track, phase);
		}

		NkVec3f NkGaitRootResidual(const NkGaitCycle &g, float32 phase) noexcept {
			return SampleAt(g.residual, phase);
		}

		NkVec3f NkGaitFootPoint(const NkGaitCycle &g, uint32 foot, float32 phase) noexcept {
			if (foot >= (uint32)g.feet.Size()) {
				return NkVec3f(0.f, 0.f, 0.f);
			}
			return SampleAt(g.feet[foot].track, phase);
		}

		float32 NkGaitFootLift(const NkGaitCycle &g, uint32 foot, float32 phase) noexcept {
			if (foot >= (uint32)g.feet.Size()) {
				return 0.f;
			}
			const float32 u = Phase(phase);
			const float32 y = SampleAt(g.feet[foot].track, phase).y + g.origin.y + g.stride.y * u;
			const float32 h = y - g.feet[foot].floor;
			return h > 0.f ? h : 0.f;
		}

		bool NkGaitFootPlanted(const NkGaitCycle &g, uint32 foot, float32 phase) noexcept {
			if (foot >= (uint32)g.feet.Size() || g.feet[foot].planted.Size() < 2) {
				return false;
			}
			const usize n = g.feet[foot].planted.Size();
			usize k = (usize)(Phase(phase) * (float32)(n - 1) + 0.5f);
			if (k > n - 1) {
				k = n - 1;
			}
			return g.feet[foot].planted[k] != 0u;
		}

	} // namespace anim
} // namespace nkentseu
