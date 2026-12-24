// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxLumieresEmises.cpp
// =============================================================================
// Des braises 3D deviennent quelques lumières : le plan (x, z) passe au noyau sans hôte de NKVFXCore, la hauteur se
// moyenne à part. Voir NkVfxLumieresEmises.h (le pourquoi et la limite nommée).
// =============================================================================

#include "NKVFX/NkVfxLumieresEmises.h"

#include "NKPlatform/NkEnv.h"
#include "NKVFXCore/NkVfxNoyau2D.h"

namespace nkentseu {
	namespace vfx {

		namespace {
			/// Vrai si la contre-épreuve `nom` est demandée (NK_WS_MUTATION, la variable de tous les bancs). Deux
			/// contre-épreuves vivent ici : `vfx-lumieres-axes` (x et z échangés en sortie : L2 doit rougir) et
			/// `vfx-lumieres-hauteur` (la hauteur moyenne n'est plus pondérée par l'énergie : L3 doit rougir).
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
		} // namespace

		uint32 NkVfxLumieresDesBraises(const NkVfxEmission3D *braises, uint32 n, float32 cellule, NkVfxLumiere3D *sortie,
									   uint32 max, NkVfxBilanLumieres3D *bilan) noexcept {
			NkVfxBilanLumieres3D compte;
			if (braises == nullptr || sortie == nullptr) {
				n = 0u;
			}

			const uint32 lues = n < NK_VFX_BRAISES_3D_MAX ? n : NK_VFX_BRAISES_3D_MAX;
			compte.refusees = n - lues;
			const uint32 plafond = max < NK_VFX_LUMIERES_3D_MAX ? max : NK_VFX_LUMIERES_3D_MAX;

			// Le plan (x, z) de la scène devient le plan (x, y) du noyau. La hauteur se moyenne à part, pondérée par
			// l'énergie ; une braise sans énergie (ou d'énergie NaN : la comparaison échoue) ou de hauteur NaN n'y
			// entre pas, comme elle n'entre pas dans les groupes du noyau.
			const bool hauteurSansPoids = MutationDemandee("vfx-lumieres-hauteur");
			NkVfxEmission plan[NK_VFX_BRAISES_3D_MAX];
			float64 sommeHauteur = 0.0;
			float64 sommePoids = 0.0;

			for (uint32 i = 0u; i < lues; ++i) {
				const NkVfxEmission3D &e = braises[i];
				plan[i].x = e.x;
				plan[i].y = e.z;
				plan[i].r = e.r;
				plan[i].g = e.g;
				plan[i].b = e.b;
				const float32 poids = e.r + e.g + e.b;

				if (poids > 0.f && e.y == e.y) {
					const float64 w = hauteurSansPoids ? 1.0 : static_cast<float64>(poids);
					sommeHauteur += w * static_cast<float64>(e.y);
					sommePoids += w;
				}
			}

			const float32 hauteur = sommePoids > 0.0 ? static_cast<float32>(sommeHauteur / sommePoids) : 0.f;

			NkVfxGroupeLumiere groupes[NK_VFX_LUMIERES_3D_MAX];
			NkVfxBilanGroupes bg;
			const uint32 k = lues > 0u ? NkVfxRegrouperEmissions(plan, lues, cellule, groupes, plafond, &bg, true) : 0u;

			const bool axesEchanges = MutationDemandee("vfx-lumieres-axes");
			for (uint32 i = 0u; i < k; ++i) {
				NkVfxLumiere3D l;
				l.x = axesEchanges ? groupes[i].y : groupes[i].x;
				l.y = hauteur;
				l.z = axesEchanges ? groupes[i].x : groupes[i].y;
				l.r = groupes[i].r;
				l.g = groupes[i].g;
				l.b = groupes[i].b;
				l.nb = groupes[i].nb;
				sortie[i] = l;
			}

			compte.braises = bg.points;
			compte.lumieres = k;
			compte.fusionnees = bg.fusionnes;
			compte.debordees = bg.debordes;

			if (bilan != nullptr) {
				*bilan = compte;
			}

			return k;
		}

	} // namespace vfx
} // namespace nkentseu
