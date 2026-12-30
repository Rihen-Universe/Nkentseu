// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxPreview.cpp : l'aperçu d'un effet .nkvfx (voir NkVfxPreview.h) : l'instantané en forme close, le résumé,
// l'effet neuf.
// =============================================================================
// Deux contre-épreuves du CODE vivent ici (NK_WS_MUTATION, la variable de tous les bancs) :
//   - `vfx-apercu-immobile` : chaque particule reste à son point d'apparition (A2 doit rougir) ;
//   - `vfx-apercu-premier-emetteur` : seul le premier émetteur est montré (A3 doit rougir).
// =============================================================================

#include "NKVFXCore/NkVfxPreview.h"

#include "NKMath/NKMath.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace vfx {

		namespace {

			/// Vrai si la contre-épreuve `name` est demandée (comme NkVfxFormat.cpp).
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

			/// Le mélange de bits d'un tirage (fin de MurmurHash3, améliorée) : une entrée, une sortie, aucun état.
			uint32 MixBits(uint32 x) noexcept {
				x ^= x >> 16;
				x *= 0x7FEB352Du;
				x ^= x >> 15;
				x *= 0x846CA68Bu;
				x ^= x >> 16;
				return x;
			}

			/// Un tirage dans [0, 1) : les 24 bits hauts (exacts en float32).
			float32 UnitFloat(uint32 h) noexcept {
				return static_cast<float32>(h >> 8) * (1.f / 16777216.f);
			}

			/// Le point à la fraction `t` du chemin de `a` à `b`.
			float32 Lerp(float32 a, float32 b, float32 t) noexcept {
				return a + (b - a) * t;
			}

			/// Une composante RGBA (0 = rouge, octet haut) mélangée entre deux couleurs.
			uint32 LerpColor(uint32 a, uint32 b, float32 t) noexcept {
				uint32 r = 0u;
				for (uint32 k = 0u; k < 4u; ++k) {
					const uint32 offset = 24u - 8u * k;
					const float32 ca = static_cast<float32>((a >> offset) & 0xFFu);
					const float32 cb = static_cast<float32>((b >> offset) & 0xFFu);
					float32 c = Lerp(ca, cb, t) + 0.5f;
					c = c < 0.f ? 0.f : (c > 255.f ? 255.f : c);
					r |= (static_cast<uint32>(c) & 0xFFu) << offset;
				}
				return r;
			}

			/// Le régime d'un émetteur : les particules vivantes en même temps (débit x vie moyenne, plus la rafale),
			/// borné par son plafond. Zéro : il n'émet rien.
			float32 SteadyStateCount(const NkVfxEmitter &e) noexcept {
				const float32 life = (e.minLife + e.maxLife) * 0.5f;
				float32 r =
					(e.spawnRate > 0.f && life > 0.f ? e.spawnRate * life : 0.f) + static_cast<float32>(e.burst);
				const float32 cap = static_cast<float32>(e.maxParticles);
				r = r > cap ? cap : r;
				return r > 0.f ? r : 0.f;
			}

			/// Agrandit la boîte `b` pour contenir le disque du point `p` (une boîte vide devient ce disque).
			void GrowBox(NkVfxPreviewBox &b, const NkVfxPreviewPoint &p) noexcept {
				const float32 x0 = p.x - p.radius, x1 = p.x + p.radius, y0 = p.y - p.radius, y1 = p.y + p.radius;
				if (b.x0 > b.x1) {
					b.x0 = x0;
					b.x1 = x1;
					b.y0 = y0;
					b.y1 = y1;
					return;
				}
				b.x0 = x0 < b.x0 ? x0 : b.x0;
				b.x1 = x1 > b.x1 ? x1 : b.x1;
				b.y0 = y0 < b.y0 ? y0 : b.y0;
				b.y1 = y1 > b.y1 ? y1 : b.y1;
			}

			/// Écrit `s` à partir de `buffer[n]` ; faux s'il ne tient pas (zéro final compris).
			bool Append(char *buffer, uint32 capacity, uint32 &n, const char *s) noexcept {
				for (; *s != '\0'; ++s) {
					if (n + 1u >= capacity) {
						return false;
					}
					buffer[n++] = *s;
				}
				buffer[n] = '\0';
				return true;
			}

			/// Écrit `v` en décimal à partir de `buffer[n]` (les chiffres sont tirés à l'envers, puis remis dans
			/// l'ordre).
			bool AppendInteger(char *buffer, uint32 capacity, uint32 &n, uint32 v) noexcept {
				char digits[12] = {};
				uint32 k = 0u;
				do {
					digits[k++] = static_cast<char>('0' + v % 10u);
					v /= 10u;
				} while (v != 0u && k < 11u);
				char place[12] = {};
				for (uint32 i = 0u; i < k; ++i) {
					place[i] = digits[k - 1u - i];
				}
				return Append(buffer, capacity, n, place);
			}

		} // namespace

		// L'instantané : la part de chaque émetteur, puis chaque particule placée en forme close à son âge.
		uint32 NkVfxSnapshot(const NkVfxSystem &s, NkVfxPreviewPoint *output, uint32 max,
							 NkVfxPreviewBox *box) noexcept {
			if (box != nullptr) {
				*box = NkVfxPreviewBox();
			}
			const uint32 emitterCount = s.emitterCount < NK_VFX_EMITTERS_MAX ? s.emitterCount : NK_VFX_EMITTERS_MAX;
			if (output == nullptr || max == 0u || emitterCount == 0u) {
				return 0u;
			}
			const bool firstOnly = MutationRequested("vfx-apercu-premier-emetteur");
			const bool still = MutationRequested("vfx-apercu-immobile");
			// La part de chaque émetteur : son régime, réduit d'un même facteur si le total dépasse `max` ou le plafond
			// du système ; un émetteur qui émet a toujours au moins un point (il se voit).
			float32 steadyCounts[NK_VFX_EMITTERS_MAX] = {};
			float32 total = 0.f;
			for (uint32 e = 0u; e < emitterCount; ++e) {
				steadyCounts[e] = (firstOnly && e > 0u) ? 0.f : SteadyStateCount(s.emitters[e]);
				total += steadyCounts[e];
			}
			if (total <= 0.f) {
				return 0u;
			}
			uint32 bound = max;
			bound = (s.cap > 0u && s.cap < bound) ? s.cap : bound;
			const float32 factor = total > static_cast<float32>(bound) ? static_cast<float32>(bound) / total : 1.f;
			uint32 n = 0u;
			for (uint32 e = 0u; e < emitterCount && n < bound; ++e) {
				if (steadyCounts[e] <= 0.f) {
					continue;
				}
				const NkVfxEmitter &em = s.emitters[e];
				uint32 share = static_cast<uint32>(steadyCounts[e] * factor + 0.5f);
				share = share == 0u ? 1u : share;
				share = share > bound - n ? bound - n : share;
				// Une rafale SEULE (aucun débit) : toutes ses particules ont le même âge, peu après le tir.
				const bool burstOnly = em.spawnRate <= 0.f;
				const uint32 seed = MixBits(s.seed * 0x9E3779B9u ^ MixBits(em.seed + 0x632BE5ABu * (e + 1u)));
				for (uint32 k = 0u; k < share; ++k) {
					const uint32 h = MixBits(seed ^ (0x85EBCA6Bu * (k + 1u)));
					const float32 u0 = UnitFloat(MixBits(h + 0x27D4EB2Fu));
					const float32 u1 = UnitFloat(MixBits(h + 0x165667B1u));
					const float32 u2 = UnitFloat(MixBits(h + 0xD3A2646Cu));
					const float32 u3 = UnitFloat(MixBits(h + 0xFD7046C5u));
					const float32 u4 = UnitFloat(MixBits(h + 0xB55A4F09u));
					const float32 life = Lerp(em.minLife, em.maxLife, u0);
					// L'âge, réparti sur la vie (régime établi : une particule à chaque fraction de vie).
					const float32 fraction =
						burstOnly ? 0.35f : (static_cast<float32>(k) + 0.5f) / static_cast<float32>(share);
					const float32 t = life > 0.f ? life * fraction : 0.f;

					// L'apparition dans la zone.
					float32 x0 = 0.f, y0 = 0.f;
					switch (em.zone) {
						case NkVfxZone::NK_VfxZone_Disc: {
							const float32 r = em.zoneRadius * math::NkSqrt(u1);
							const float32 a = 6.2831853f * u2;
							x0 = r * math::NkCos(a);
							y0 = r * math::NkSin(a);
							break;
						}
						case NkVfxZone::NK_VfxZone_Line:
							x0 = (u1 - 0.5f) * em.zoneWidth;
							break;
						case NkVfxZone::NK_VfxZone_Box:
							// Le format v1 n'a pas de hauteur de boîte : largeur x (2 x rayon).
							x0 = (u1 - 0.5f) * em.zoneWidth;
							y0 = (u2 * 2.f - 1.f) * em.zoneRadius;
							break;
						default:
							break;
					}

					// La vitesse : la direction, écartée de la dispersion au plus.
					const float32 angle = em.direction + (u3 * 2.f - 1.f) * em.spread;
					const float32 speed = Lerp(em.minSpeed, em.maxSpeed, u4);
					const float32 vx = speed * math::NkCos(angle);
					const float32 vy = speed * math::NkSin(angle);
					// (v2) Le point d'émission.
					x0 += em.offsetX;
					y0 += em.offsetY;

					// Le mouvement EXACT : dv/dt = -drag·v - gravity·ŷ + gravityX·x̂ (gravityX : v2, nulle en v1).
					float32 x = x0, y = y0;
					if (!still) {
						if (em.drag > 1e-4f) {
							const float32 f = (1.f - math::NkExp(-em.drag * t)) / em.drag;
							x = x0 + vx * f + em.gravityX * (t - f) / em.drag;
							y = y0 + vy * f - em.gravity * (t - f) / em.drag;
						} else {
							x = x0 + vx * t + 0.5f * em.gravityX * t * t;
							y = y0 + vy * t - 0.5f * em.gravity * t * t;
						}
					}

					// Le point écrit : sa position, puis sa taille et sa couleur à son âge relatif `v`.
					const float32 v = life > 0.f ? fraction : 0.f;
					NkVfxPreviewPoint &p = output[n++];
					p.x = x;
					p.y = y;
					// (v2) La courbe de taille multiplie la taille début-fin ; le dégradé remplace les trois
					// couleurs. La courbe de vitesse n'entre pas dans cette forme close (le mouvement exact n'y a plus
					// d'expression simple) : l'aperçu la néglige, c'est dit ; la rotation ne se voit pas sur un point.
					float32 size = Lerp(em.startSize, em.endSize, v);
					if (em.sizeCurve.present) {
						size *= NkVfxEvaluate(em.sizeCurve, v);
					}
					p.radius = size > 0.f ? size * 0.5f : 0.f;
					p.color = em.gradient.present ? NkVfxEvaluate(em.gradient, v)
							  : v < 0.5f		  ? LerpColor(em.startColor, em.midColor, v * 2.f)
												  : LerpColor(em.midColor, em.endColor, v * 2.f - 1.f);
					p.emitter = static_cast<uint8>(e);
					p.shape = static_cast<uint8>(em.shape);
					p.additive = em.additive;
					if (box != nullptr) {
						GrowBox(*box, p);
					}
				}
			}
			return n;
		}

		// Le résumé compte, émetteur par émetteur, les modules présents.
		NkVfxSummary NkVfxSummarize(const NkVfxSystem &s) noexcept {
			NkVfxSummary r;
			r.emitters = s.emitterCount < NK_VFX_EMITTERS_MAX ? s.emitterCount : NK_VFX_EMITTERS_MAX;
			r.cap = s.cap;
			r.dimension = s.dimension;
			for (uint32 e = 0u; e < r.emitters; ++e) {
				r.trails += s.emitters[e].trail.present ? 1u : 0u;
				r.lights += s.emitters[e].light.present ? 1u : 0u;
				r.distortions += s.emitters[e].distortion.present ? 1u : 0u;
			}
			return r;
		}

		// Le résumé en clair : le nombre d'émetteurs, puis les modules présents ; tout ou rien dans le tampon.
		uint32 NkVfxDescribe(const NkVfxSystem &s, char *buffer, uint32 capacity) noexcept {
			if (buffer == nullptr || capacity == 0u) {
				return 0u;
			}
			buffer[0] = '\0';
			const NkVfxSummary r = NkVfxSummarize(s);
			uint32 n = 0u;
			bool ok = true;
			if (r.emitters == 0u) {
				ok = Append(buffer, capacity, n, "aucun émetteur");
			} else {
				ok = AppendInteger(buffer, capacity, n, r.emitters) &&
					 Append(buffer, capacity, n, r.emitters == 1u ? " émetteur" : " émetteurs");
				const char *modules[3] = {r.trails > 0u ? "traînée" : nullptr, r.lights > 0u ? "lumière" : nullptr,
										  r.distortions > 0u ? "distorsion" : nullptr};
				bool first = true;
				for (uint32 k = 0u; k < 3u && ok; ++k) {
					if (modules[k] == nullptr) {
						continue;
					}
					ok = Append(buffer, capacity, n, first ? " · " : ", ") && Append(buffer, capacity, n, modules[k]);
					first = false;
				}
			}
			if (!ok) {
				buffer[0] = '\0';
				return 0u;
			}
			return n;
		}

		// L'effet neuf : un système par défaut et un seul émetteur d'étincelles chaudes, additives.
		void NkVfxNewEffect(NkVfxSystem &output) noexcept {
			output = NkVfxSystem();
			output.emitterCount = 1u;
			NkVfxEmitter &e = output.emitters[0];
			const char name[] = "etincelles";
			for (uint32 i = 0u; i + 1u < sizeof(name) && i + 1u < NK_VFX_NAME_MAX; ++i) {
				e.name[i] = name[i];
			}
			e.spawnRate = 40.f;
			e.zone = NkVfxZone::NK_VfxZone_Disc;
			e.zoneRadius = 0.15f;
			e.minLife = 0.6f;
			e.maxLife = 1.2f;
			e.minSpeed = 0.8f;
			e.maxSpeed = 1.6f;
			e.spread = 0.45f;
			e.gravity = 0.6f;
			e.drag = 0.4f;
			e.startSize = 0.12f;
			e.endSize = 0.02f;
			e.startColor = 0xFFE08AFFu; // jaune chaud
			e.midColor = 0xFF8A2EC0u;	// orange
			e.endColor = 0xB0301800u;	// braise éteinte
			e.additive = true;
		}

	} // namespace vfx
} // namespace nkentseu
