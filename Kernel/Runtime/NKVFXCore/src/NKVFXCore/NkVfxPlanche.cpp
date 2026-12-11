// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxPlanche.cpp
// =============================================================================
// Les images animées d'une particule (voir NkVfxPlanche.h).
//
// Contre-épreuve du CODE (NK_WS_MUTATION) : `vfx-images-decalee` (sur la vie, l'image est décalée d'une case : la
// première n'est jamais montrée) : I1 doit rougir.
// =============================================================================

#include "NKVFXCore/NkVfxPlanche.h"

#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace vfx {

		namespace {

			bool MutationDemandee(const char *nom) noexcept {
				const char *m = env::GetEnvVar("NK_WS_MUTATION");
				if (m == nullptr || nom == nullptr) {
					return false;
				}
				while (*m != '\0' && *m == *nom) {
					++m;
					++nom;
				}
				return *m == '\0' && *nom == '\0';
			}

			bool Decalee() noexcept {
				static const bool m = MutationDemandee("vfx-images-decalee");
				return m;
			}

		} // namespace

		bool NkVfxImagesValide(const NkVfxModuleImages &m) noexcept {
			if (m.colonnes == 0u || m.colonnes > NK_VFX_PLANCHE_COTE_MAX || m.lignes == 0u ||
				m.lignes > NK_VFX_PLANCHE_COTE_MAX) {
				return false;
			}
			if (m.nombre > m.colonnes * m.lignes) {
				return false;
			}
			return m.cadence >= 0.f && m.cadence < 3.4e38f; // NaN et infini refusés
		}

		uint32 NkVfxImagesTotal(const NkVfxModuleImages &m) noexcept {
			if (!NkVfxImagesValide(m)) {
				return 1u;
			}
			return m.nombre != 0u ? m.nombre : m.colonnes * m.lignes;
		}

		uint32 NkVfxImageAuTemps(const NkVfxModuleImages &m, float32 age, float32 vie, uint32 tirage) noexcept {
			if (!NkVfxImagesValide(m)) {
				return 0u;
			}
			const uint32 total = NkVfxImagesTotal(m);
			if (!(age > 0.f)) {
				age = 0.f; // négatif ou NaN
			}
			const uint32 depart = m.hasard ? tirage % total : 0u;
			if (m.cadence <= 0.f) {
				if (m.hasard) {
					return depart; // un jeu de variantes : l'image tirée reste
				}
				if (!(vie > 0.f)) {
					return 0u;
				}
				const float32 u = age / vie;
				if (!(u < 1.f)) {
					return total - 1u;
				}
				uint32 k = static_cast<uint32>(u * static_cast<float32>(total));
				if (Decalee()) {
					++k; // CONTRE-ÉPREUVE seulement
				}
				return k < total ? k : total - 1u;
			}
			const float32 p = age * m.cadence;
			const uint64 pas = p >= 4.0e9f ? 4000000000ull : static_cast<uint64>(p);
			const uint64 i = static_cast<uint64>(depart) + pas;
			if (m.boucle) {
				return static_cast<uint32>(i % total);
			}
			return i >= total ? total - 1u : static_cast<uint32>(i);
		}

		NkVfxRectImage NkVfxRectDeImage(const NkVfxModuleImages &m, uint32 image) noexcept {
			NkVfxRectImage r;
			if (!NkVfxImagesValide(m)) {
				return r; // la planche entière
			}
			const uint32 total = NkVfxImagesTotal(m);
			if (image >= total) {
				image = total - 1u;
			}
			const uint32 col = image % m.colonnes;
			const uint32 lig = image / m.colonnes;
			const float32 cf = static_cast<float32>(m.colonnes);
			const float32 lf = static_cast<float32>(m.lignes);
			// Le même calcul pour le bord droit d'une case et le bord gauche de la suivante : aucune couture.
			r.u0 = static_cast<float32>(col) / cf;
			r.u1 = static_cast<float32>(col + 1u) / cf;
			r.v0 = static_cast<float32>(lig) / lf;
			r.v1 = static_cast<float32>(lig + 1u) / lf;
			return r;
		}

	} // namespace vfx
} // namespace nkentseu
