// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxLumieresEmises.cpp
// =============================================================================
// Des braises 3D deviennent quelques lumières : le plan (x, z) passe au noyau sans hôte de NKVFXCore, la hauteur se
// moyenne à part. Voir NkVfxLumieresEmises.h (le pourquoi et la limite nommée).
// =============================================================================

#include "NKVFX/NkVfxLumieresEmises.h"

#include "NKPlatform/NkEnv.h"
#include "NKVFXCore/NkVfxKernel2D.h"

namespace nkentseu {
	namespace vfx {

		namespace {
			/// Vrai si la contre-épreuve `nom` est demandée (NK_WS_MUTATION, la variable de tous les bancs). Deux
			/// contre-épreuves vivent ici : `vfx-lumieres-axes` (x et z échangés en sortie : L2 doit rougir) et
			/// `vfx-lumieres-hauteur` (la hauteur moyenne n'est plus pondérée par l'énergie : L3 doit rougir).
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
		} // namespace

		uint32 NkVfxLightsFromEmbers(const NkVfxEmission3D *embers, uint32 n, float32 cell, NkVfxLight3D *output,
									 uint32 max, NkVfxLightStats3D *stats) noexcept {
			NkVfxLightStats3D tally;
			if (embers == nullptr || output == nullptr) {
				n = 0u;
			}

			const uint32 readCount = n < NK_VFX_EMBERS_3D_MAX ? n : NK_VFX_EMBERS_3D_MAX;
			tally.rejected = n - readCount;
			const uint32 cap = max < NK_VFX_LIGHTS_3D_MAX ? max : NK_VFX_LIGHTS_3D_MAX;

			// Le plan (x, z) de la scène devient le plan (x, y) du noyau. La hauteur se moyenne à part, pondérée par
			// l'énergie ; une braise sans énergie (ou d'énergie NaN : la comparaison échoue) ou de hauteur NaN n'y
			// entre pas, comme elle n'entre pas dans les groupes du noyau.
			const bool unweightedHeight = MutationRequested("vfx-lumieres-hauteur");
			NkVfxEmission plane[NK_VFX_EMBERS_3D_MAX];
			float64 heightSum = 0.0;
			float64 weightSum = 0.0;

			for (uint32 i = 0u; i < readCount; ++i) {
				const NkVfxEmission3D &e = embers[i];
				plane[i].x = e.x;
				plane[i].y = e.z;
				plane[i].r = e.r;
				plane[i].g = e.g;
				plane[i].b = e.b;
				const float32 weight = e.r + e.g + e.b;

				if (weight > 0.f && e.y == e.y) {
					const float64 w = unweightedHeight ? 1.0 : static_cast<float64>(weight);
					heightSum += w * static_cast<float64>(e.y);
					weightSum += w;
				}
			}

			const float32 height = weightSum > 0.0 ? static_cast<float32>(heightSum / weightSum) : 0.f;

			NkVfxLightGroup groups[NK_VFX_LIGHTS_3D_MAX];
			NkVfxGroupingStats bg;
			const uint32 k = readCount > 0u ? NkVfxGroupEmissions(plane, readCount, cell, groups, cap, &bg, true) : 0u;

			const bool axesSwapped = MutationRequested("vfx-lumieres-axes");
			for (uint32 i = 0u; i < k; ++i) {
				NkVfxLight3D l;
				l.x = axesSwapped ? groups[i].y : groups[i].x;
				l.y = height;
				l.z = axesSwapped ? groups[i].x : groups[i].y;
				l.r = groups[i].r;
				l.g = groups[i].g;
				l.b = groups[i].b;
				l.count = groups[i].count;
				output[i] = l;
			}

			tally.embers = bg.points;
			tally.lights = k;
			tally.merged = bg.merged;
			tally.overflowed = bg.overflowed;

			if (stats != nullptr) {
				*stats = tally;
			}

			return k;
		}

	} // namespace vfx
} // namespace nkentseu
