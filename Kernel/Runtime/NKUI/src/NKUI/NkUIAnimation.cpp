// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NkUIAnimation.cpp
// @Brief   Implémentation des fonctions d'easing.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Animation helper implementation.
 * Main data: Interpolation, easing and animation stepping logic.
 * Change this file when: Animation timing or easing behavior needs adjustment.
 */

#include "NKUI/NkUIAnimation.h"
#include <cmath>

namespace nkentseu {
	namespace nkui {
		// ============================================================
		// Applique une fonction d'easing
		// ============================================================

		float32 NkUIEasing::Apply(NkEase ease, float32 t) noexcept {
			t = t < 0 ? 0 : (t > 1 ? 1 : t);

			switch (ease) {
				case NkEase::NK_Ease_Linear:
					return Linear(t);
				case NkEase::NK_Ease_In_Quad:
					return InQuad(t);
				case NkEase::NK_Ease_Out_Quad:
					return OutQuad(t);
				case NkEase::NK_Ease_In_Out_Quad:
					return InOutQuad(t);
				case NkEase::NK_Ease_In_Cubic:
					return InCubic(t);
				case NkEase::NK_Ease_Out_Cubic:
					return OutCubic(t);
				case NkEase::NK_Ease_In_Out_Cubic:
					return InOutCubic(t);
				case NkEase::NK_Ease_In_Quart:
					return t * t * t * t;
				case NkEase::NK_Ease_Out_Quart: {
					const float32 s = t - 1;
					return 1 - s * s * s * s;
				}
				case NkEase::NK_Ease_In_Out_Quart:
					return t < 0.5f ? 8 * t * t * t * t : 1 - 8 * (t - 1) * (t - 1) * (t - 1) * (t - 1);
				case NkEase::NK_Ease_In_Sine:
					return 1 - ::cosf(t * NKUI_PI * 0.5f);
				case NkEase::NK_Ease_Out_Sine:
					return ::sinf(t * NKUI_PI * 0.5f);
				case NkEase::NK_Ease_In_Out_Sine:
					return -(::cosf(NKUI_PI * t) - 1) * 0.5f;
				case NkEase::NK_Ease_In_Expo:
					return t == 0 ? 0 : ::powf(2, 10 * t - 10);
				case NkEase::NK_Ease_Out_Expo:
					return t == 1 ? 1 : 1 - ::powf(2, -10 * t);
				case NkEase::NK_Ease_In_Out_Expo:
					if (t == 0 || t == 1)
						return t;
					return t < 0.5f ? ::powf(2, 20 * t - 10) * 0.5f : (2 - ::powf(2, -20 * t + 10)) * 0.5f;
				case NkEase::NK_Ease_In_Elastic: {
					if (t <= 0 || t >= 1)
						return t;
					return -::powf(2, 10 * t - 10) * ::sinf((t * 10 - 10.75f) * 2 * NKUI_PI / 3);
				}
				case NkEase::NK_Ease_Out_Elastic:
					return OutElastic(t);
				case NkEase::NK_Ease_In_Out_Elastic: {
					if (t <= 0 || t >= 1)
						return t;
					return t < 0.5f
							   ? -::powf(2, 20 * t - 10) * ::sinf((20 * t - 11.125f) * 2 * NKUI_PI / 4.5f) * 0.5f
							   : (::powf(2, -20 * t + 10) * ::sinf((20 * t - 11.125f) * 2 * NKUI_PI / 4.5f)) * 0.5f + 1;
				}
				case NkEase::NK_Ease_In_Bounce:
					return 1 - OutBounce(1 - t);
				case NkEase::NK_Ease_Out_Bounce:
					return OutBounce(t);
				case NkEase::NK_Ease_In_Out_Bounce:
					return t < 0.5f ? (1 - OutBounce(1 - 2 * t)) * 0.5f : (1 + OutBounce(2 * t - 1)) * 0.5f;
				case NkEase::NK_Ease_In_Back: {
					const float32 c = 1.70158f;
					const float32 c2 = c + 1;
					return c2 * t * t * t - c * t * t;
				}
				case NkEase::NK_Ease_Out_Back:
					return OutBack(t);
				case NkEase::NK_Ease_In_Out_Back: {
					const float32 c = 1.70158f * 1.525f;
					return t < 0.5f ? (::powf(2 * t, 2) * ((c + 1) * 2 * t - c)) * 0.5f
									: (::powf(2 * t - 2, 2) * ((c + 1) * (t * 2 - 2) + c) + 2) * 0.5f;
				}
				default:
					return t;
			}
		}

	} // namespace nkui
} // namespace nkentseu