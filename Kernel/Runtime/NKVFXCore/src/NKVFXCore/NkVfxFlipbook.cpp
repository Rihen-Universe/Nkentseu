// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxFlipbook.cpp : les images animées d'une particule, quelle case de la planche et où (voir NkVfxFlipbook.h).
// =============================================================================
// Contre-épreuve du CODE (NK_WS_MUTATION) : `vfx-images-decalee` (sur la vie, l'image est décalée d'une case : la
// première n'est jamais montrée) : I1 doit rougir.
// =============================================================================

#include "NKVFXCore/NkVfxFlipbook.h"

#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace vfx {

		namespace {

			/// Vrai si la contre-épreuve `name` est demandée par NK_WS_MUTATION (comparaison exacte du texte).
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

			/// La contre-épreuve `vfx-images-decalee`, lue une fois.
			bool ShiftedMutation() noexcept {
				static const bool m = MutationRequested("vfx-images-decalee");
				return m;
			}

		} // namespace

		// Une planche valide : 1 à NK_VFX_FLIPBOOK_SIDE_MAX colonnes et lignes, pas plus d'images que de cases.
		bool NkVfxFlipbookValid(const NkVfxModuleFlipbook &m) noexcept {
			if (m.columns == 0u || m.columns > NK_VFX_FLIPBOOK_SIDE_MAX || m.rows == 0u ||
				m.rows > NK_VFX_FLIPBOOK_SIDE_MAX) {
				return false;
			}
			if (m.count > m.columns * m.rows) {
				return false;
			}
			return m.frameRate >= 0.f && m.frameRate < 3.4e38f; // NaN et infini refusés
		}

		// Une planche invalide joue une seule image ; `count` nul veut dire toutes les cases.
		uint32 NkVfxFrameCount(const NkVfxModuleFlipbook &m) noexcept {
			if (!NkVfxFlipbookValid(m)) {
				return 1u;
			}
			return m.count != 0u ? m.count : m.columns * m.rows;
		}

		// L'image à un âge : une fois sur la vie (cadence nulle), ou à la cadence depuis l'image de départ.
		uint32 NkVfxFrameAtTime(const NkVfxModuleFlipbook &m, float32 age, float32 life, uint32 draw) noexcept {
			if (!NkVfxFlipbookValid(m)) {
				return 0u;
			}
			const uint32 total = NkVfxFrameCount(m);
			if (!(age > 0.f)) {
				age = 0.f; // négatif ou NaN
			}
			const uint32 start = m.randomStart ? draw % total : 0u;

			// Cadence nulle : la planche défile une fois sur la vie, ou reste sur la variante tirée.
			if (m.frameRate <= 0.f) {
				if (m.randomStart) {
					return start; // un jeu de variantes : l'image tirée reste
				}
				if (!(life > 0.f)) {
					return 0u;
				}
				const float32 u = age / life;
				if (!(u < 1.f)) {
					return total - 1u;
				}
				uint32 k = static_cast<uint32>(u * static_cast<float32>(total));
				if (ShiftedMutation()) {
					++k; // CONTRE-ÉPREUVE seulement
				}
				return k < total ? k : total - 1u;
			}

			// Cadence positive : l'image avance avec l'âge, en boucle ou jusqu'à la dernière.
			const float32 p = age * m.frameRate;
			const uint64 step = p >= 4.0e9f ? 4000000000ull : static_cast<uint64>(p);
			const uint64 i = static_cast<uint64>(start) + step;
			if (m.loop) {
				return static_cast<uint32>(i % total);
			}
			return i >= total ? total - 1u : static_cast<uint32>(i);
		}

		// Le rectangle d'une case, lue de gauche à droite puis de haut en bas.
		NkVfxFrameRect NkVfxFrameRectOf(const NkVfxModuleFlipbook &m, uint32 frame) noexcept {
			NkVfxFrameRect r;
			if (!NkVfxFlipbookValid(m)) {
				return r; // la planche entière
			}
			const uint32 total = NkVfxFrameCount(m);
			if (frame >= total) {
				frame = total - 1u;
			}
			const uint32 column = frame % m.columns;
			const uint32 row = frame / m.columns;
			const float32 cf = static_cast<float32>(m.columns);
			const float32 rf = static_cast<float32>(m.rows);

			// Le même calcul pour le bord droit d'une case et le bord gauche de la suivante : aucune couture.
			r.u0 = static_cast<float32>(column) / cf;
			r.u1 = static_cast<float32>(column + 1u) / cf;
			r.v0 = static_cast<float32>(row) / rf;
			r.v1 = static_cast<float32>(row + 1u) / rf;
			return r;
		}

	} // namespace vfx
} // namespace nkentseu
