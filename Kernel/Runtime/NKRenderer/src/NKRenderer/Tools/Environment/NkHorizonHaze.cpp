/**
 * @file NkHorizonHaze.cpp
 * @brief La couleur de la brume « horizon du ciel » (voir l'en-tête). Le calcul vient de NkRenduNoge.cpp (noge-rendu,
 *        01/12/2026), déplacé ici à l'identique.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/Environment/NkHorizonHaze.h"
#include "NKRenderer/Tools/Environment/NkCloudField.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"

namespace nkentseu {
	namespace renderer {

		math::NkVec3f NkFogHorizonColor(const NkSkyParams &ciel) {
			NkHosekSky hc;
			NkHosekSkyPrepare(ciel, hc);
			const float32 el = 0.05234f; // sin(3 degrés)
			const float32 co = math::NkSqrt(1.f - el * el);
			math::NkVec3f m{0.f, 0.f, 0.f};
			for (int32 k = 0; k < 16; ++k) {
				const float32 a = 6.2831853f * (static_cast<float32>(k) + 0.5f) / 16.f;
				const math::NkVec3f v = NkHosekCielEval(hc, co * math::NkCos(a), el, co * math::NkSin(a));
				m = math::NkVec3f{m.x + v.x, m.y + v.y, m.z + v.z};
			}
			// Sous des nuages en volume, l'air bas a la lumière du ciel bas qu'on voit, pas celle du ciel dégagé.
			const NkCloudSceneLight &clouds = NkSceneCloudLight();
			if (clouds.known && NkSceneClouds().Active())
				m = math::NkVec3f{m.x * clouds.hazeRatio.x, m.y * clouds.hazeRatio.y, m.z * clouds.hazeRatio.z};
			return math::NkVec3f{m.x / 16.f, m.y / 16.f, m.z / 16.f};
		}

	} // namespace renderer
} // namespace nkentseu
