/**
 * @file NkSfxCurve.cpp
 * @brief La validation et l'évaluation des courbes d'un son (voir NkSfxCurve.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSFXCore/NkSfxCurve.h"

namespace nkentseu {
	namespace sfx {

		namespace {

			/// Vrai pour un nombre ni infini ni NaN (toute comparaison avec un NaN est fausse).
			bool IsFinite(float32 x) noexcept {
				return x >= -3.4e38f && x <= 3.4e38f;
			}

		} // namespace

		bool NkSfxCurveValid(const NkSfxCurve &curve) noexcept {
			if (curve.count == 0u || curve.count > NK_SFX_KEYS_MAX) {
				return false;
			}
			if (curve.mode > NkSfxInterpolation::NK_SfxInterpolation_Smooth) {
				return false;
			}
			for (uint32 i = 0u; i < curve.count; ++i) {
				if (!IsFinite(curve.keys[i].position) || !IsFinite(curve.keys[i].value)) {
					return false;
				}
				if (i > 0u && !(curve.keys[i].position > curve.keys[i - 1u].position)) {
					return false;
				}
			}
			return true;
		}

		float32 NkSfxEvaluate(const NkSfxCurve &curve, float32 position) noexcept {
			const uint32 count = curve.count < NK_SFX_KEYS_MAX ? curve.count : NK_SFX_KEYS_MAX;
			if (count == 0u) {
				return 0.f;
			}
			// Écrit « pas plus grand » et non « plus petit ou égal » : un NaN rend la première clé.
			if (!(position > curve.keys[0].position)) {
				return curve.keys[0].value;
			}
			for (uint32 i = 1u; i < count; ++i) {
				const NkSfxKey &right = curve.keys[i];
				if (position >= right.position) {
					continue;
				}
				const NkSfxKey &left = curve.keys[i - 1u];
				if (curve.mode == NkSfxInterpolation::NK_SfxInterpolation_Step) {
					return left.value;
				}
				float32 t = (position - left.position) / (right.position - left.position);
				if (curve.mode == NkSfxInterpolation::NK_SfxInterpolation_Smooth) {
					t = t * t * (3.f - 2.f * t);
				}
				return left.value + (right.value - left.value) * t;
			}
			return curve.keys[count - 1u].value;
		}

	} // namespace sfx
} // namespace nkentseu
