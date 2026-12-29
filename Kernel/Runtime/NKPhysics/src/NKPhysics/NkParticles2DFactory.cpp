// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkParticles2DFactory.cpp
// =============================================================================
#include "NKPhysics/NkParticles2DFactory.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace physics {

		namespace {
			constexpr float32 kPi = 3.14159265358979f;

			float32 Len2(const NkVec2f &v) noexcept {
				return v.x * v.x + v.y * v.y;
			}

			/// Remplit un disque de rayon R en reseau hexagonal d'espacement s.
			template <typename F> void HexDisk(const NkVec2f &center, float32 R, float32 s, F &&add) {
				const float32 dy = s * 0.8660254f;
				const int32 n = static_cast<int32>(R / dy) + 1;
				const int32 m = static_cast<int32>(R / s) + 1;
				for (int32 r = -n; r <= n; ++r) {
					const float32 y = static_cast<float32>(r) * dy;
					const float32 offset = (r & 1) ? s * 0.5f : 0.f;
					for (int32 c = -m; c <= m; ++c) {
						const float32 x = static_cast<float32>(c) * s + offset;
						if (x * x + y * y <= R * R) {
							add(center + NkVec2f(x, y));
						}
					}
				}
			}

			/// Relie toutes les paires du corps plus proches que `seuil`.
			void LinkNeighbors(NkParticles2D &p, uint32 ci, float32 threshold, bool exactRest, float32 rest) noexcept {
				const NkBodyP2D &c = p.bodies[ci];
				const float32 s2 = threshold * threshold;
				for (uint32 i = c.start; i < c.start + c.count; ++i) {
					for (uint32 j = i + 1; j < c.start + c.count; ++j) {
						const float32 d2 = Len2(p.particles[j].pos - p.particles[i].pos);
						if (d2 < s2) {
							p.Link(i, j, exactRest ? rest : math::NkSqrt(d2));
						}
					}
				}
			}

			/// Grille nx * ny, rangee par lignes. Les liens sont crees dans l'ordre
			/// que le RENDU relit : horizontaux, verticaux, puis le reste.
			uint32 Grid(NkParticles2D &p, uint32 ci, const NkVec2f &origin, int32 nx, int32 ny, float32 s,
						float32 radius, bool descending, bool bending) noexcept {
				NkBodyP2D &c = p.bodies[ci];
				c.nx = nx;
				c.ny = ny;
				c.spacing = s;
				const uint32 base = static_cast<uint32>(p.particles.Size());
				for (int32 j = 0; j < ny; ++j) {
					for (int32 i = 0; i < nx; ++i) {
						const float32 y = descending ? -static_cast<float32>(j) * s : static_cast<float32>(j) * s;
						p.AddParticle(ci, origin + NkVec2f(static_cast<float32>(i) * s, y), radius);
					}
				}
				auto id = [&](int32 i, int32 j) {
					// L'indice de la particule (i, j).
					return base + static_cast<uint32>(j * nx + i);
				};
				for (int32 j = 0; j < ny; ++j) {
					for (int32 i = 0; i + 1 < nx; ++i) {
						p.AddLink(id(i, j), id(i + 1, j), NkLinkKind2D::NK_LinkKind2D_Structure);
					}
				}
				for (int32 j = 0; j + 1 < ny; ++j) {
					for (int32 i = 0; i < nx; ++i) {
						p.AddLink(id(i, j), id(i, j + 1), NkLinkKind2D::NK_LinkKind2D_Structure);
					}
				}
				for (int32 j = 0; j + 1 < ny; ++j) {
					for (int32 i = 0; i + 1 < nx; ++i) {
						p.AddLink(id(i, j), id(i + 1, j + 1), NkLinkKind2D::NK_LinkKind2D_Shear);
						p.AddLink(id(i + 1, j), id(i, j + 1), NkLinkKind2D::NK_LinkKind2D_Shear);
					}
				}
				if (bending) {
					for (int32 j = 0; j < ny; ++j) {
						for (int32 i = 0; i + 2 < nx; ++i) {
							p.AddLink(id(i, j), id(i + 2, j), NkLinkKind2D::NK_LinkKind2D_Bending);
						}
					}
					for (int32 j = 0; j + 2 < ny; ++j) {
						for (int32 i = 0; i < nx; ++i) {
							p.AddLink(id(i, j), id(i, j + 2), NkLinkKind2D::NK_LinkKind2D_Bending);
						}
					}
				}
				return base;
			}

			uint32 Open(NkParticles2D &p, NkPresetP2D preset) noexcept {
				NkBodyP2D model;
				NkApplyPresetP2D(model, preset);
				const uint32 ci = p.NewBody(model.mat);
				const uint32 id = p.bodies[ci].id;
				const uint32 start = p.bodies[ci].start;
				p.bodies[ci] = model;
				p.bodies[ci].id = id;
				p.bodies[ci].start = start;
				p.bodies[ci].count = 0;
				return ci;
			}
		} // namespace

		void NkApplyPresetP2D(NkBodyP2D &c, NkPresetP2D preset) noexcept {
			c = NkBodyP2D{};
			switch (preset) {
				case NkPresetP2D::NK_PresetP2D_Balloon:
					c.mat = NkMaterialP2D::NK_MaterialP2D_Balloon;
					c.stiffness = 0.95f;
					c.pressure = 1.f;
					c.resistance = 2.4f;
					c.friction = 0.55f;
					c.rebond = 0.45f;
					c.autoCollision = false;
					break;
				case NkPresetP2D::NK_PresetP2D_Blob:
				case NkPresetP2D::NK_PresetP2D_Slime: {
					// Mesure (blob de 0,42 m au sol) : garde sa forme a l'impact,
					// tremble, puis s'affaisse en dome en ~5 s.
					const bool giant = preset == NkPresetP2D::NK_PresetP2D_Slime;
					c.mat = NkMaterialP2D::NK_MaterialP2D_Blob;
					c.spacing = 0.10f;
					c.stiffness = giant ? 0.30f : 0.40f;
					c.viscosity = giant ? 0.12f : 0.10f;
					c.cohesion = giant ? 0.45f : 0.60f;
					c.plasticity = giant ? 12.f : 7.f;
					c.resistance = 1.9f;
					c.friction = 0.25f;
					c.rebond = 0.05f;
					break;
				}
				case NkPresetP2D::NK_PresetP2D_Jelly:
					c.mat = NkMaterialP2D::NK_MaterialP2D_Jelly;
					c.stiffness = 0.55f;
					c.shapeStiffness = 0.035f;
					c.friction = 0.6f;
					c.rebond = 0.25f;
					c.autoCollision = false;
					break;
				case NkPresetP2D::NK_PresetP2D_Water:
					c.mat = NkMaterialP2D::NK_MaterialP2D_Water;
					c.spacing = 0.10f;
					c.viscosity = 0.03f;
					c.cohesion = 0.30f; // sous 0,2 une flaque s'etale en film d'une particule
					c.friction = 0.02f;
					c.rebond = 0.f;
					break;
				case NkPresetP2D::NK_PresetP2D_Honey:
					c.mat = NkMaterialP2D::NK_MaterialP2D_Honey;
					c.spacing = 0.10f;
					c.viscosity = 0.42f;
					c.cohesion = 0.55f;
					c.friction = 0.35f;
					c.rebond = 0.f;
					break;
				case NkPresetP2D::NK_PresetP2D_Sand:
					c.mat = NkMaterialP2D::NK_MaterialP2D_Sand;
					c.spacing = 0.095f;
					c.friction = 0.9f;
					c.rebond = 0.f;
					break;
				case NkPresetP2D::NK_PresetP2D_Crystal:
					c.mat = NkMaterialP2D::NK_MaterialP2D_Atoms;
					c.spacing = 0.14f;
					c.stiffness = 0.93f;
					c.resistance = 1.30f;
					c.friction = 0.5f;
					c.rebond = 0.1f;
					break;
				case NkPresetP2D::NK_PresetP2D_Fabric:
					c.mat = NkMaterialP2D::NK_MaterialP2D_Fabric;
					c.stiffness = 0.97f;
					c.resistance = 1.6f;
					c.friction = 0.4f;
					c.rebond = 0.f;
					c.autoCollision = false;
					c.particleMass = 0.5f;
					break;
				case NkPresetP2D::NK_PresetP2D_Rope:
					c.mat = NkMaterialP2D::NK_MaterialP2D_Rope;
					c.stiffness = 1.f;
					c.friction = 0.3f;
					c.rebond = 0.1f;
					c.autoCollision = false;
					break;
				case NkPresetP2D::NK_PresetP2D_Bridge:
					c.mat = NkMaterialP2D::NK_MaterialP2D_Rope;
					c.stiffness = 1.f;
					c.friction = 0.7f;
					c.rebond = 0.05f;
					c.autoCollision = false;
					c.particleMass = 1.5f;
					break;
				default:
					break;
			}
		}

		int32 NkCreateBalloonP2D(NkParticles2D &p, const NkVec2f &center, float32 R) noexcept {
			const uint32 ci = Open(p, NkPresetP2D::NK_PresetP2D_Balloon);
			// Arete ~ 2 rayons de particule : rien ne passe entre deux points.
			const int32 n =
				static_cast<int32>(2.f * kPi * R / 0.10f) < 12 ? 12 : static_cast<int32>(2.f * kPi * R / 0.10f);
			p.bodies[ci].nx = n;
			const uint32 base = static_cast<uint32>(p.particles.Size());
			for (int32 k = 0; k < n; ++k) {
				const float32 t = 2.f * kPi * static_cast<float32>(k) / static_cast<float32>(n);
				p.AddParticle(ci, center + NkVec2f(math::NkCos(t), math::NkSin(t)) * R, 0.052f);
			}
			for (int32 k = 0; k < n; ++k) {
				p.AddLink(base + static_cast<uint32>(k), base + static_cast<uint32>((k + 1) % n),
						  NkLinkKind2D::NK_LinkKind2D_Structure);
			}
			p.FinalizeBody(ci);
			return static_cast<int32>(ci);
		}

		int32 NkCreateBlobP2D(NkParticles2D &p, const NkVec2f &center, float32 R, NkPresetP2D preset) noexcept {
			const uint32 ci = Open(p, preset == NkPresetP2D::NK_PresetP2D_Slime ? NkPresetP2D::NK_PresetP2D_Slime
																				: NkPresetP2D::NK_PresetP2D_Blob);
			const float32 s = p.bodies[ci].spacing;
			HexDisk(center, R, s, [&](const NkVec2f &q) {
				// Une particule par point du disque.
				p.AddParticle(ci, q, s * 0.5f);
			});
			LinkNeighbors(p, ci, s * 1.3f, false, 0.f);
			p.FinalizeBody(ci);
			return static_cast<int32>(ci);
		}

		int32 NkCreateJellyP2D(NkParticles2D &p, const NkVec2f &center, int32 nx, int32 ny, float32 s) noexcept {
			const uint32 ci = Open(p, NkPresetP2D::NK_PresetP2D_Jelly);
			const NkVec2f origin =
				center - NkVec2f(static_cast<float32>(nx - 1) * s * 0.5f, static_cast<float32>(ny - 1) * s * 0.5f);
			Grid(p, ci, origin, nx, ny, s, s * 0.5f, false, true);
			p.FinalizeBody(ci);
			return static_cast<int32>(ci);
		}

		int32 NkCreateFluidP2D(NkParticles2D &p, const NkVec2f &center, float32 R, NkPresetP2D preset) noexcept {
			const int32 ci = NkOpenBrushP2D(p, preset);
			if (ci < 0) {
				return -1;
			}
			const float32 s = p.bodies[static_cast<uint32>(ci)].spacing;
			const float32 radius = preset == NkPresetP2D::NK_PresetP2D_Sand ? 0.046f : s * 0.5f;
			HexDisk(center, R, s, [&](const NkVec2f &q) {
				// Une particule par point du disque.
				p.AddParticle(static_cast<uint32>(ci), q, radius);
			});
			p.FinalizeBody(static_cast<uint32>(ci));
			return ci;
		}

		int32 NkOpenBrushP2D(NkParticles2D &p, NkPresetP2D preset) noexcept {
			if (preset != NkPresetP2D::NK_PresetP2D_Water && preset != NkPresetP2D::NK_PresetP2D_Honey &&
				preset != NkPresetP2D::NK_PresetP2D_Sand) {
				return -1;
			}
			return static_cast<int32>(Open(p, preset));
		}

		uint32 NkForP2D(NkParticles2D &p, uint32 ci, const NkVec2f &pos, float32 radius, int32 n,
						uint32 &seed) noexcept {
			if (ci >= p.bodies.Size() || ci + 1u != p.bodies.Size()) {
				return 0;
			}
			NkBodyP2D &c = p.bodies[ci];
			if (c.start + c.count != p.particles.Size()) {
				return 0;
			}
			auto random = [&]() {
				uint32 x = seed == 0 ? 0x9E3779B9u : seed;
				x ^= x << 13;
				x ^= x >> 17;
				x ^= x << 5;
				seed = x;
				return static_cast<float32>(x >> 8) * (1.f / 16777216.f);
			};
			const float32 s = c.spacing;
			const float32 r = c.mat == NkMaterialP2D::NK_MaterialP2D_Sand ? 0.046f : s * 0.5f;
			const float32 min2 = (s * 0.85f) * (s * 0.85f);
			uint32 added = 0;
			for (int32 k = 0; k < n * 3 && static_cast<int32>(added) < n; ++k) {
				const float32 ang = random() * 2.f * kPi;
				const float32 d = math::NkSqrt(random()) * radius;
				const NkVec2f q = pos + NkVec2f(math::NkCos(ang), math::NkSin(ang)) * d;
				const NkLimits2D &L = p.settings.limits;
				if (L.active && (q.y < L.bottom + r || q.y > L.top - r || q.x < L.left + r || q.x > L.right - r)) {
					continue;
				}
				// Pas de naissance DANS une autre particule : la pression
				// l'ejecterait a une vitesse absurde.
				bool free = true;
				for (uint32 i = 0; i < p.particles.Size() && free; ++i) {
					free = Len2(p.particles[i].pos - q) >= min2;
				}
				if (!free) {
					continue;
				}
				const uint32 id = p.AddParticle(ci, q, r);
				p.particles[id].vel = NkVec2f(0.f, -1.5f);
				++added;
			}
			return added;
		}

		int32 NkCreateCrystalP2D(NkParticles2D &p, const NkVec2f &center, bool disk) noexcept {
			const uint32 ci = Open(p, NkPresetP2D::NK_PresetP2D_Crystal);
			const float32 s = p.bodies[ci].spacing;
			if (!disk) {
				const int32 nx = 13;
				const int32 ny = 8;
				const float32 dy = s * 0.8660254f;
				const NkVec2f o =
					center - NkVec2f(static_cast<float32>(nx - 1) * s * 0.5f, static_cast<float32>(ny - 1) * dy * 0.5f);
				for (int32 j = 0; j < ny; ++j) {
					const int32 n = (j & 1) ? nx - 1 : nx;
					const float32 offset = (j & 1) ? s * 0.5f : 0.f;
					for (int32 i = 0; i < n; ++i) {
						p.AddParticle(ci,
									  o + NkVec2f(static_cast<float32>(i) * s + offset, static_cast<float32>(j) * dy),
									  s * 0.45f);
					}
				}
			} else {
				HexDisk(center, 0.62f, s, [&](const NkVec2f &q) {
					// Une particule par point du disque.
					p.AddParticle(ci, q, s * 0.45f);
				});
			}
			LinkNeighbors(p, ci, s * 1.1f, true, s);
			p.FinalizeBody(ci);
			return static_cast<int32>(ci);
		}

		int32 NkCreateFabricP2D(NkParticles2D &p, const NkVec2f &centerHigh, int32 nx, int32 ny, float32 s) noexcept {
			const uint32 ci = Open(p, NkPresetP2D::NK_PresetP2D_Fabric);
			const uint32 base = Grid(p, ci, centerHigh - NkVec2f(static_cast<float32>(nx - 1) * s * 0.5f, 0.f), nx, ny,
									 s, 0.04f, true, true);
			for (int32 i = 0; i < nx; i += 5) {
				p.TogglePin(base + static_cast<uint32>(i));
			}
			if (((nx - 1) % 5) != 0) {
				p.TogglePin(base + static_cast<uint32>(nx - 1));
			}
			p.FinalizeBody(ci);
			return static_cast<int32>(ci);
		}

		int32 NkCreateRopeP2D(NkParticles2D &p, const NkVec2f &high, int32 n, float32 s) noexcept {
			const uint32 ci = Open(p, NkPresetP2D::NK_PresetP2D_Rope);
			p.bodies[ci].spacing = s;
			p.bodies[ci].nx = n;
			const uint32 base = static_cast<uint32>(p.particles.Size());
			for (int32 i = 0; i < n; ++i) {
				const bool ballast = i == n - 1;
				const uint32 k =
					p.AddParticle(ci, high - NkVec2f(0.f, static_cast<float32>(i) * s), ballast ? 0.12f : 0.045f);
				if (ballast) {
					p.particles[k].mass = 8.f;
					p.particles[k].invMass = 1.f / 8.f;
				}
			}
			for (int32 i = 0; i + 1 < n; ++i) {
				p.AddLink(base + static_cast<uint32>(i), base + static_cast<uint32>(i + 1),
						  NkLinkKind2D::NK_LinkKind2D_Structure);
			}
			p.TogglePin(base);
			p.FinalizeBody(ci);
			return static_cast<int32>(ci);
		}

		int32 NkCreateBridgeP2D(NkParticles2D &p, const NkVec2f &a, const NkVec2f &b) noexcept {
			return NkCreateBridgeP2D(p, a, b, 1.06f, 0.f);
		}

		int32 NkCreateBridgeP2D(NkParticles2D &p, const NkVec2f &a, const NkVec2f &b, float32 soft,
								float32 mass) noexcept {
			const uint32 ci = Open(p, NkPresetP2D::NK_PresetP2D_Bridge);
			if (mass > 0.f) {
				p.bodies[ci].particleMass = mass;
			}
			const NkVec2f ab = b - a;
			const float32 L = math::NkSqrt(Len2(ab));
			int32 n = static_cast<int32>(L / 0.15f) + 1;
			n = n < 3 ? 3 : n;
			p.bodies[ci].spacing = L / static_cast<float32>(n - 1);
			p.bodies[ci].nx = n;
			const uint32 base = static_cast<uint32>(p.particles.Size());
			for (int32 i = 0; i < n; ++i) {
				const float32 t = static_cast<float32>(i) / static_cast<float32>(n - 1);
				p.AddParticle(ci, a + ab * t, 0.075f);
			}
			for (int32 i = 0; i + 1 < n; ++i) {
				const uint32 l = p.AddLink(base + static_cast<uint32>(i), base + static_cast<uint32>(i + 1),
										   NkLinkKind2D::NK_LinkKind2D_Structure);
				p.links[l].rest *= soft; // un peu de mou : un pont PEND
				p.links[l].initialRest = p.links[l].rest;
			}
			p.TogglePin(base);
			p.TogglePin(base + static_cast<uint32>(n - 1));
			p.FinalizeBody(ci);
			return static_cast<int32>(ci);
		}

	} // namespace physics
} // namespace nkentseu
