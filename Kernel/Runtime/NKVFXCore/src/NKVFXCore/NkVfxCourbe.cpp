// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxCourbe.cpp
// =============================================================================
// Les courbes et les dégradés sur la vie d'une particule (voir NkVfxCourbe.h).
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

			/// Les contre-épreuves, lues une fois (l'évaluation est appelée pour chaque particule).
			struct Mutations {
					bool segmentPrecedent;
					bool lisseLineaire;
			};

			const Mutations &Lues() noexcept {
				static const Mutations m = {MutationDemandee("vfx-courbe-segment-precedent"),
											MutationDemandee("vfx-courbe-lisse-lineaire")};
				return m;
			}

			/// Où tombe `t` parmi les `nb` clés (nb >= 1) : -1 sur ou avant la première (NaN compris), +1 sur ou après
			/// la dernière, 0 dans le segment [k, k + 1[ à la fraction `s` de [0, 1[.
			template <typename Cle>
			int32 Situer(const Cle *cles, uint32 nb, float32 t, uint32 &k, float32 &s) noexcept {
				const bool precedent = Lues().segmentPrecedent;
				if (!(t > cles[0].t)) {
					return -1;
				}
				const float32 derniere = cles[nb - 1u].t;
				if (precedent ? t > derniere : !(t < derniere)) {
					return 1;
				}
				k = 0u;
				for (uint32 i = 1u; i + 1u < nb; ++i) {
					if (precedent ? cles[i].t < t : cles[i].t <= t) {
						k = i;
					} else {
						break;
					}
				}
				s = (t - cles[k].t) / (cles[k + 1u].t - cles[k].t);
				return 0;
			}

			/// La part du chemin entre deux clés, selon l'interpolation.
			float32 Part(NkVfxInterpolation mode, float32 s) noexcept {
				if (mode == NkVfxInterpolation::NK_PALIER) {
					return 0.f;
				}
				if (mode == NkVfxInterpolation::NK_LISSE && !Lues().lisseLineaire) {
					return s * s * (3.f - 2.f * s);
				}
				return s;
			}

			template <typename Cle>
			bool InstantsValides(const Cle *cles, uint32 nb, NkVfxInterpolation mode) noexcept {
				if (nb == 0u || nb > NK_VFX_CLES_MAX || static_cast<uint8>(mode) > 2u) {
					return false;
				}
				if (!(cles[0].t >= 0.f) || !(cles[nb - 1u].t <= 1.f)) {
					return false;
				}
				for (uint32 i = 1u; i < nb; ++i) {
					if (!(cles[i].t > cles[i - 1u].t)) {
						return false;
					}
				}
				return true;
			}

		} // namespace

		bool NkVfxCourbeValide(const NkVfxCourbe &c) noexcept {
			return InstantsValides(c.cles, c.nb, c.mode);
		}

		bool NkVfxDegradeValide(const NkVfxDegrade &d) noexcept {
			return InstantsValides(d.cles, d.nb, d.mode);
		}

		float32 NkVfxEvaluer(const NkVfxCourbe &c, float32 t) noexcept {
			if (c.nb == 0u) {
				return 0.f;
			}
			const uint32 nb = c.nb > NK_VFX_CLES_MAX ? NK_VFX_CLES_MAX : c.nb;
			uint32 k = 0u;
			float32 s = 0.f;
			const int32 ou = Situer(c.cles, nb, t, k, s);
			if (ou < 0) {
				return c.cles[0].v;
			}
			if (ou > 0) {
				return c.cles[nb - 1u].v;
			}
			const float32 a = c.cles[k].v;
			const float32 b = c.cles[k + 1u].v;
			return a + (b - a) * Part(c.mode, s);
		}

		uint32 NkVfxEvaluer(const NkVfxDegrade &d, float32 t) noexcept {
			if (d.nb == 0u) {
				return 0u;
			}
			const uint32 nb = d.nb > NK_VFX_CLES_MAX ? NK_VFX_CLES_MAX : d.nb;
			uint32 k = 0u;
			float32 s = 0.f;
			const int32 ou = Situer(d.cles, nb, t, k, s);
			if (ou < 0) {
				return d.cles[0].couleur;
			}
			if (ou > 0) {
				return d.cles[nb - 1u].couleur;
			}
			const uint32 a = d.cles[k].couleur;
			const uint32 b = d.cles[k + 1u].couleur;
			const float32 f = Part(d.mode, s);
			uint32 r = 0u;
			for (uint32 i = 0u; i < 4u; ++i) {
				const uint32 decalage = 24u - 8u * i;
				const float32 ca = static_cast<float32>((a >> decalage) & 0xFFu);
				const float32 cb = static_cast<float32>((b >> decalage) & 0xFFu);
				float32 v = ca + (cb - ca) * f + 0.5f;
				v = v < 0.f ? 0.f : (v > 255.f ? 255.f : v);
				r |= (static_cast<uint32>(v) & 0xFFu) << decalage;
			}
			return r;
		}

	} // namespace vfx
} // namespace nkentseu
