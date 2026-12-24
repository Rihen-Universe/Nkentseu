// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxCurve.cpp
// =============================================================================
// Les courbes et les dégradés sur la vie d'une particule (voir NkVfxCurve.h).
//
// Deux contre-épreuves du CODE (variable NK_WS_MUTATION, la même pour tous les bancs) :
//   - `vfx-courbe-segment-precedent` : l'instant d'une clé est rangé dans le segment PRÉCÉDENT (fraction 1 au lieu
//     de 0) ; une clé n'est plus atteinte au bit, un palier rend la clé d'avant : C1 doit rougir ;
//   - `vfx-courbe-lisse-lineaire` : l'interpolation lisse est faite linéaire : C2 doit rougir.
// =============================================================================

#include "NKVFXCore/NkVfxCourbe.h"

#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace vfx {

		namespace {

			bool MutationRequested(const char *name) noexcept {
				const char *m = env::GetEnvVar("NK_WS_MUTATION");
				if (m == nullptr || name == nullptr) {
					return false;
				}
				while (*m != '\0' && *m == *name) {
					++m;
					++name;
				}
				return *m == '\0' && *name == '\0';
			}

			/// Les contre-épreuves, lues une fois (l'évaluation est appelée pour chaque particule).
			struct Mutations {
					bool previousSegment;
					bool smoothAsLinear;
			};

			const Mutations &ReadMutations() noexcept {
				static const Mutations m = {MutationRequested("vfx-courbe-segment-precedent"),
											MutationRequested("vfx-courbe-lisse-lineaire")};
				return m;
			}

			/// Où tombe `t` parmi les `nb` clés (nb >= 1) : -1 sur ou avant la première (NaN compris), +1 sur ou après
			/// la dernière, 0 dans le segment [k, k + 1[ à la fraction `s` de [0, 1[.
			template <typename Cle>
			int32 Locate(const Cle *keys, uint32 count, float32 t, uint32 &k, float32 &s) noexcept {
				const bool previous = ReadMutations().previousSegment;
				if (!(t > keys[0].t)) {
					return -1;
				}
				const float32 last = keys[count - 1u].t;
				if (previous ? t > last : !(t < last)) {
					return 1;
				}
				k = 0u;
				for (uint32 i = 1u; i + 1u < count; ++i) {
					if (previous ? keys[i].t < t : keys[i].t <= t) {
						k = i;
					} else {
						break;
					}
				}
				s = (t - keys[k].t) / (keys[k + 1u].t - keys[k].t);
				return 0;
			}

			/// La part du chemin entre deux clés, selon l'interpolation.
			float32 EaseFraction(NkVfxInterpolation mode, float32 s) noexcept {
				if (mode == NkVfxInterpolation::NK_VfxInterpolation_Step) {
					return 0.f;
				}
				if (mode == NkVfxInterpolation::NK_VfxInterpolation_Smooth && !ReadMutations().smoothAsLinear) {
					return s * s * (3.f - 2.f * s);
				}
				return s;
			}

			template <typename Cle>
			bool KeyTimesValid(const Cle *keys, uint32 count, NkVfxInterpolation mode) noexcept {
				if (count == 0u || count > NK_VFX_KEYS_MAX || static_cast<uint8>(mode) > 2u) {
					return false;
				}
				if (!(keys[0].t >= 0.f) || !(keys[count - 1u].t <= 1.f)) {
					return false;
				}
				for (uint32 i = 1u; i < count; ++i) {
					if (!(keys[i].t > keys[i - 1u].t)) {
						return false;
					}
				}
				return true;
			}

		} // namespace

		bool NkVfxCurveValid(const NkVfxCurve &c) noexcept {
			return KeyTimesValid(c.keys, c.count, c.mode);
		}

		bool NkVfxGradientValid(const NkVfxGradient &d) noexcept {
			return KeyTimesValid(d.keys, d.count, d.mode);
		}

		float32 NkVfxEvaluate(const NkVfxCurve &c, float32 t) noexcept {
			if (c.count == 0u) {
				return 0.f;
			}
			const uint32 count = c.count > NK_VFX_KEYS_MAX ? NK_VFX_KEYS_MAX : c.count;
			uint32 k = 0u;
			float32 s = 0.f;
			const int32 where = Locate(c.keys, count, t, k, s);
			if (where < 0) {
				return c.keys[0].v;
			}
			if (where > 0) {
				return c.keys[count - 1u].v;
			}
			const float32 a = c.keys[k].v;
			const float32 b = c.keys[k + 1u].v;
			return a + (b - a) * EaseFraction(c.mode, s);
		}

		uint32 NkVfxEvaluate(const NkVfxGradient &d, float32 t) noexcept {
			if (d.count == 0u) {
				return 0u;
			}
			const uint32 count = d.count > NK_VFX_KEYS_MAX ? NK_VFX_KEYS_MAX : d.count;
			uint32 k = 0u;
			float32 s = 0.f;
			const int32 where = Locate(d.keys, count, t, k, s);
			if (where < 0) {
				return d.keys[0].color;
			}
			if (where > 0) {
				return d.keys[count - 1u].color;
			}
			const uint32 a = d.keys[k].color;
			const uint32 b = d.keys[k + 1u].color;
			const float32 f = EaseFraction(d.mode, s);
			uint32 r = 0u;
			for (uint32 i = 0u; i < 4u; ++i) {
				const uint32 offset = 24u - 8u * i;
				const float32 ca = static_cast<float32>((a >> offset) & 0xFFu);
				const float32 cb = static_cast<float32>((b >> offset) & 0xFFu);
				float32 v = ca + (cb - ca) * f + 0.5f;
				v = v < 0.f ? 0.f : (v > 255.f ? 255.f : v);
				r |= (static_cast<uint32>(v) & 0xFFu) << offset;
			}
			return r;
		}

	} // namespace vfx
} // namespace nkentseu
