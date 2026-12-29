// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkRoadSurface.cpp — la chaussée sentie par la roue, et sa dégradation par
// calcul (16/11/2026). Voir NkRoadSurface.h pour le pourquoi.
// =============================================================================
#include "NKPhysics/NkRoadSurface.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace physics {

		namespace {
			inline float32 Mn(float32 a, float32 b) noexcept {
				return a < b ? a : b;
			}

			inline float32 Mx(float32 a, float32 b) noexcept {
				return a > b ? a : b;
			}

			inline float32 Cl(float32 x, float32 a, float32 b) noexcept {
				return x < a ? a : (x > b ? b : x);
			}

			inline float32 Abs(float32 x) noexcept {
				return x < 0.f ? -x : x;
			}

			constexpr float32 kPi = 3.14159265358979f;

			// PCG32 (O'Neill, 2014), écrit ici : un générateur dont la suite ne dépend
			// que de la graine, sur toutes les plateformes. La route doit être la même
			// au bit pour la même graine.
			struct Pcg {
					uint64 state = 0u;
					uint64 inc = 1u;

					explicit Pcg(uint32 seed) noexcept {
						inc = ((uint64)seed << 1u) | 1u;
						state = 0u;
						Next();
						state += 0x853C49E6748FEA9BULL ^ (uint64)seed;
						Next();
					}

					uint32 Next() noexcept {
						const uint64 old = state;
						state = old * 6364136223846793005ULL + inc;
						const uint32 xorshifted = (uint32)(((old >> 18u) ^ old) >> 27u);
						const uint32 rot = (uint32)(old >> 59u);
						return (xorshifted >> rot) | (xorshifted << ((0u - rot) & 31u));
					}

					// [0, 1), 24 bits : exact en float32
					float32 Uniform() noexcept {
						return (float32)(Next() >> 8u) * (1.f / 16777216.f);
					}

					float32 Range(float32 a, float32 b) noexcept {
						return a + (b - a) * Uniform();
					}
			};

			// Hachage d'un nœud de grille -> [-1, 1]. Finaliseur de murmur3.
			inline float32 Lattice(int32 x, int32 z, uint32 seed) noexcept {
				uint32 h = (uint32)x * 0x8DA6B343u ^ (uint32)z * 0xD8163841u ^ seed * 0xCB1AB31Fu;
				h ^= h >> 16u;
				h *= 0x85EBCA6Bu;
				h ^= h >> 13u;
				h *= 0xC2B2AE35u;
				h ^= h >> 16u;
				return (float32)(h >> 8u) * (2.f / 16777216.f) - 1.f;
			}

			inline float32 Smooth(float32 t) noexcept {
				return t * t * (3.f - 2.f * t);
			}

			// Bruit de valeurs lissé, période 1 en unités de grille.
			float32 ValueNoise(float32 x, float32 z, uint32 seed) noexcept {
				const float32 fx = math::NkFloor(x), fz = math::NkFloor(z);
				const int32 ix = (int32)fx, iz = (int32)fz;
				const float32 tx = Smooth(x - fx), tz = Smooth(z - fz);
				const float32 a = Lattice(ix, iz, seed), b = Lattice(ix + 1, iz, seed);
				const float32 c = Lattice(ix, iz + 1, seed), d = Lattice(ix + 1, iz + 1, seed);
				const float32 ab = a + (b - a) * tx, cd = c + (d - c) * tx;
				return ab + (cd - ab) * tz;
			}

			// Trois octaves : longueurs d'onde 3 m, 1 m, 0,35 m (l'uni d'une chaussée),
			// normalisé dans [-1, 1].
			float32 Fbm(float32 x, float32 z, uint32 seed) noexcept {
				const float32 n0 = ValueNoise(x / 3.0f, z / 3.0f, seed);
				const float32 n1 = ValueNoise(x / 1.0f, z / 1.0f, seed + 101u);
				const float32 n2 = ValueNoise(x / 0.35f, z / 0.35f, seed + 202u);
				return (n0 + 0.5f * n1 + 0.25f * n2) * (1.f / 1.75f);
			}

			// Un nid-de-poule actif, gardé pour le remplir d'eau APRÈS tous les creusements.
			struct Hole {
					float32 cx = 0.f, cz = 0.f, a = 1.f, b = 1.f, cs = 1.f, sn = 0.f, depth = 0.f;
			};

			// rho : distance elliptique normalisée (1 = le bord).
			inline float32 Rho(const Hole &t, float32 x, float32 z) noexcept {
				const float32 dx = x - t.cx, dz = z - t.cz;
				const float32 u = (dx * t.cs + dz * t.sn) / t.a;
				const float32 v = (-dx * t.sn + dz * t.cs) / t.b;
				return math::NkSqrt(u * u + v * v);
			}

			// Profil : fond plat jusqu'à 0,6, puis paroi en cosinus jusqu'au bord.
			inline float32 Profil(float32 rho) noexcept {
				if (rho >= 1.f)
					return 0.f;
				if (rho <= 0.6f)
					return 1.f;
				return 0.5f * (1.f + math::NkCos(kPi * (rho - 0.6f) / 0.4f));
			}
		} // namespace

		NkRoadMaterialLaw NkRoadMaterialLawOf(NkRoadMaterial m) noexcept {
			// {facteur d'adhérence, facteur de roulement} — ordres de grandeur, voir l'en-tête.
			switch (m) {
				case NkRoadMaterial::NK_RoadMaterial_Asphalt:
					return {1.00f, 1.0f};
				case NkRoadMaterial::NK_RoadMaterial_Asphalt_Crack:
					return {0.90f, 1.2f};
				case NkRoadMaterial::NK_RoadMaterial_Laterite:
					return {0.70f, 2.5f};
				case NkRoadMaterial::NK_RoadMaterial_Gravel:
					return {0.60f, 2.0f};
				case NkRoadMaterial::NK_RoadMaterial_Mud:
					return {0.30f, 8.0f};
				case NkRoadMaterial::NK_RoadMaterial_Puddle:
					return {0.55f, 2.0f};
				default:
					return {1.00f, 1.0f};
			}
		}

		const char *NkRoadMaterialName(NkRoadMaterial m) noexcept {
			switch (m) {
				case NkRoadMaterial::NK_RoadMaterial_Asphalt:
					return "bitume";
				case NkRoadMaterial::NK_RoadMaterial_Asphalt_Crack:
					return "bitume_fissure";
				case NkRoadMaterial::NK_RoadMaterial_Laterite:
					return "laterite";
				case NkRoadMaterial::NK_RoadMaterial_Gravel:
					return "gravier";
				case NkRoadMaterial::NK_RoadMaterial_Mud:
					return "boue";
				case NkRoadMaterial::NK_RoadMaterial_Puddle:
					return "flaque";
				default:
					return "inconnue";
			}
		}

		void NkRoadSurface::Create(float32 originX, float32 originZ, float32 cell, uint32 nx, uint32 nz) {
			mX0 = originX;
			mZ0 = originZ;
			mCell = cell > 1e-4f ? cell : 1e-4f;
			mNx = nx;
			mNz = nz;
			const uint32 n = nx * nz;
			mRelief.Clear();
			mWater.Clear();
			mMat.Clear();
			mRelief.Resize(n, 0.f);
			mWater.Resize(n, 0.f);
			mMat.Resize(n, (uint8)NkRoadMaterial::NK_RoadMaterial_Asphalt);
			mMaxBump = 0.f;
		}

		void NkRoadSurface::Realign(float32 originX, float32 originZ) noexcept {
			mX0 = originX;
			mZ0 = originZ;
			Clear();
		}

		void NkRoadSurface::Clear() noexcept {
			const uint32 n = mNx * mNz;
			for (uint32 i = 0; i < n; ++i) {
				mRelief[i] = 0.f;
				mWater[i] = 0.f;
				mMat[i] = (uint8)NkRoadMaterial::NK_RoadMaterial_Asphalt;
			}
			mMaxBump = 0.f;
		}

		void NkRoadSurface::RefreshBounds() noexcept {
			float32 m = 0.f;
			const uint32 n = mNx * mNz;
			for (uint32 i = 0; i < n; ++i)
				m = Mx(m, mRelief[i]);
			mMaxBump = m;
		}

		bool NkRoadSurface::Inside(float32 x, float32 z) const noexcept {
			if (mNx < 2u || mNz < 2u)
				return false;
			const float32 fx = (x - mX0) / mCell, fz = (z - mZ0) / mCell;
			return fx >= 0.f && fz >= 0.f && fx <= (float32)(mNx - 1u) && fz <= (float32)(mNz - 1u);
		}

		float32 NkRoadSurface::Bilinear(const NkVector<float32> &a, float32 x, float32 z) const noexcept {
			if (!Inside(x, z))
				return 0.f;
			const float32 fx = (x - mX0) / mCell, fz = (z - mZ0) / mCell;
			uint32 i = (uint32)fx, k = (uint32)fz;
			if (i > mNx - 2u)
				i = mNx - 2u;
			if (k > mNz - 2u)
				k = mNz - 2u;
			const float32 tx = fx - (float32)i, tz = fz - (float32)k;
			const float32 a00 = a[Idx(i, k)], a10 = a[Idx(i + 1u, k)];
			const float32 a01 = a[Idx(i, k + 1u)], a11 = a[Idx(i + 1u, k + 1u)];
			const float32 b0 = a00 + (a10 - a00) * tx, b1 = a01 + (a11 - a01) * tx;
			return b0 + (b1 - b0) * tz;
		}

		float32 NkRoadSurface::SampleRelief(float32 x, float32 z) const noexcept {
			return Bilinear(mRelief, x, z);
		}

		float32 NkRoadSurface::SampleWater(float32 x, float32 z) const noexcept {
			return Bilinear(mWater, x, z);
		}

		float32 NkRoadSurface::SampleVisible(float32 x, float32 z) const noexcept {
			return Bilinear(mRelief, x, z) + Bilinear(mWater, x, z);
		}

		NkRoadMaterial NkRoadSurface::SampleMaterial(float32 x, float32 z) const noexcept {
			if (!Inside(x, z))
				return NkRoadMaterial::NK_RoadMaterial_Asphalt;
			uint32 i = (uint32)((x - mX0) / mCell + 0.5f), k = (uint32)((z - mZ0) / mCell + 0.5f);
			if (i > mNx - 1u)
				i = mNx - 1u;
			if (k > mNz - 1u)
				k = mNz - 1u;
			return (NkRoadMaterial)mMat[Idx(i, k)];
		}

		bool NkRoadSurface::Contact(float32 x, float32 z, float32 fx, float32 fz, float32 radius, float32 width,
									NkRoadContact &out) const noexcept {
			if (!Inside(x, z))
				return false;
			const float32 fl = math::NkSqrt(fx * fx + fz * fz);
			if (fl > 1e-6f) {
				fx /= fl;
				fz /= fl;
			} else {
				fx = 0.f;
				fz = 1.f;
			}
			const float32 lx = -fz, lz = fx; // travers de la roue, horizontal
			const float32 R = radius > 1e-3f ? radius : 1e-3f;
			const float32 L = 0.7f * R; // la bande où l'anneau peut toucher
			int32 n = (int32)(L / mCell);
			n = n < 1 ? 1 : (n > 48 ? 48 : n);
			const float32 ds = L / (float32)n;
			const float32 hw = width > 0.f ? 0.5f * width : 0.f;
			const float32 lats[3] = {-hw, 0.f, hw};
			const int32 nLat = hw > 0.f ? 3 : 1;
			float32 best = -1e30f, sBest = 0.f;
			for (int32 j = -n; j <= n; ++j) {
				const float32 s = (float32)j * ds;
				// sous l'axe, la chute de l'anneau est nulle EXACTEMENT : pas de sqrt arrondi
				const float32 drop = (j == 0) ? 0.f : (R - math::NkSqrt(Mx(R * R - s * s, 0.f)));
				float32 hmax = -1e30f;
				for (int32 q = 0; q < nLat; ++q) {
					const float32 o = (nLat == 1) ? 0.f : lats[q];
					hmax = Mx(hmax, SampleRelief(x + fx * s + lx * o, z + fz * s + lz * o));
				}
				const float32 e = hmax - drop;
				// à égalité, le point le plus proche de l'axe : sur le plat, s = 0 exactement
				if (e > best || (e == best && Abs(s) < Abs(sBest))) {
					best = e;
					sBest = s;
				}
			}
			out.offset = best;
			out.sAlong = sBest;
			out.material = SampleMaterial(x, z);
			const NkRoadMaterialLaw law = NkRoadMaterialLawOf(out.material);
			out.grip = law.grip;
			out.rolling = law.rolling;
			out.water = SampleWater(x, z);
			return true;
		}

		// =====================================================================
		// LA DÉGRADATION PAR CALCUL
		// Tous les tirages sont faits QUELLE QUE SOIT l'usure (voir l'en-tête) :
		// l'usure ne décide que de ce qui est actif et de la profondeur.
		// =====================================================================
		void NkRoadDegrade(NkRoadSurface &s, const NkRoadWear &w) noexcept {
			s.Clear();
			const uint32 nx = s.Nx(), nz = s.Nz();
			if (nx < 2u || nz < 2u)
				return;
			const float32 u = Cl(w.wear, 0.f, 1.f);
			const float32 p = Cl(w.rain, 0.f, 1.f);
			const float32 c = s.Cell(), x0 = s.OriginX(), z0 = s.OriginZ();
			const float32 W = s.SizeX(), Lz = s.SizeZ();
			const float32 area = W * Lz;
			Pcg rng(w.seed);

			// ── 1. L'UNI : une ondulation douce, d'amplitude croissante avec l'usure.
			// Route neuve : 0,5 mm de crête ; détruite : 6,5 mm.
			const uint32 uniformSeed = rng.Next();
			const float32 aUniform = 0.0005f + 0.006f * u;
			for (uint32 k = 0; k < nz; ++k) {
				const float32 z = z0 + (float32)k * c;
				for (uint32 i = 0; i < nx; ++i)
					s.Relief(i, k) = aUniform * Fbm(x0 + (float32)i * c, z, uniformSeed);
			}

			// ── 2. LES BORDS EFFONDRÉS : la chaussée s'émiette depuis ses rives, sur une
			// largeur qui varie le long de la route. Rien sous usure 0,15.
			const uint32 edgeSeed = rng.Next();
			const float32 edgeFall = 0.03f + 0.10f * u; // m, au ras de la rive
			for (uint32 side = 0; side < 2u; ++side) {
				for (uint32 k = 0; k < nz; ++k) {
					const float32 z = z0 + (float32)k * c;
					const float32 nb = 0.5f + 0.5f * ValueNoise(z / 2.5f, (float32)side * 17.f, edgeSeed);
					const float32 b = Mx(0.f, u - 0.15f) * (0.35f + 1.0f * nb); // m de rive effondrée
					if (b <= 0.f)
						continue;
					const uint32 nb_i = (uint32)(b / c) + 1u;
					for (uint32 j = 0; j < nb_i && j < nx; ++j) {
						const uint32 i = (side == 0u) ? j : (nx - 1u - j);
						const float32 d = (float32)j * c; // distance à la rive
						if (d >= b)
							break;
						const float32 t = (b - d) / b; // 0 à la limite intérieure, 1 à la rive
						s.Relief(i, k) -= edgeFall * Smooth(t);
						s.SetMaterial(i, k,
									  t > 0.5f ? NkRoadMaterial::NK_RoadMaterial_Gravel
											   : NkRoadMaterial::NK_RoadMaterial_Laterite);
					}
				}
			}

			// ── 3. LES FISSURES : des marches au hasard, 1,2 cm de large, quelques mm de
			// profondeur, et un halo de bitume fissuré (le faïençage autour).
			const uint32 nCrack = (uint32)(area * 0.12f + 0.5f);
			for (uint32 f = 0; f < nCrack; ++f) {
				const float32 threshold = rng.Uniform();
				const float32 fx0 = rng.Range(x0, x0 + W), fz0 = rng.Range(z0, z0 + Lz);
				const float32 ang0 = rng.Range(0.f, 2.f * kPi);
				const float32 length = rng.Range(0.6f, 3.0f);
				const float32 depthBase = rng.Range(0.003f, 0.006f);
				const uint32 stepSeed = rng.Next();
				if (!(threshold < u))
					continue; // tiré quand même : la suite des tirages ne dépend pas de l'usure
				const float32 depth = depthBase * (0.5f + u);
				Pcg stepRng(stepSeed);
				float32 px = fx0, pz = fz0, ang = ang0;
				const float32 step = 0.005f;
				const uint32 nStep = (uint32)(length / step);
				const float32 rf = 0.006f, halo = 0.15f;
				for (uint32 q = 0; q < nStep; ++q) {
					ang += stepRng.Range(-0.06f, 0.06f);
					px += math::NkCos(ang) * step;
					pz += math::NkSin(ang) * step;
					const bool withHalo = (q % 10u) == 0u;
					const float32 r = withHalo ? halo : rf;
					const int32 i0 = (int32)((px - r - x0) / c), i1 = (int32)((px + r - x0) / c) + 1;
					const int32 k0 = (int32)((pz - r - z0) / c), k1 = (int32)((pz + r - z0) / c) + 1;
					for (int32 kk = k0; kk <= k1; ++kk) {
						if (kk < 0 || kk >= (int32)nz)
							continue;
						for (int32 ii = i0; ii <= i1; ++ii) {
							if (ii < 0 || ii >= (int32)nx)
								continue;
							const float32 dx = x0 + (float32)ii * c - px, dz = z0 + (float32)kk * c - pz;
							const float32 d2 = dx * dx + dz * dz;
							if (d2 <= rf * rf)
								s.Relief((uint32)ii, (uint32)kk) = Mn(s.Relief((uint32)ii, (uint32)kk), -depth);
							if (withHalo && d2 <= halo * halo &&
								s.Material((uint32)ii, (uint32)kk) == NkRoadMaterial::NK_RoadMaterial_Asphalt)
								s.SetMaterial((uint32)ii, (uint32)kk, NkRoadMaterial::NK_RoadMaterial_Asphalt_Crack);
						}
					}
				}
			}

			// ── 4. LES NIDS-DE-POULE : des ellipses à fond plat et paroi douce. Ils
			// arrivent après les fissures : actifs si leur seuil est sous usure^1,5.
			const uint32 nHoles = (uint32)(area * 0.05f + 0.5f);
			const float32 uHole = u * math::NkSqrt(u);
			NkVector<Hole> active;
			for (uint32 t = 0; t < nHoles; ++t) {
				const float32 threshold = rng.Uniform();
				Hole tr;
				tr.cx = rng.Range(x0 + 0.3f, x0 + W - 0.3f);
				tr.cz = rng.Range(z0, z0 + Lz);
				const float32 r = rng.Range(0.12f, 0.45f);
				const float32 aspect = rng.Range(1.f, 1.6f);
				const float32 ang = rng.Range(0.f, kPi);
				const float32 depth0 = rng.Range(0.03f, 0.12f);
				if (!(threshold < uHole))
					continue;
				tr.a = r * aspect;
				tr.b = r;
				tr.cs = math::NkCos(ang);
				tr.sn = math::NkSin(ang);
				tr.depth = depth0 * (0.4f + 0.6f * u);
				active.PushBack(tr);
				const float32 rmax = tr.a;
				const int32 i0 = (int32)((tr.cx - rmax - x0) / c), i1 = (int32)((tr.cx + rmax - x0) / c) + 1;
				const int32 k0 = (int32)((tr.cz - rmax - z0) / c), k1 = (int32)((tr.cz + rmax - z0) / c) + 1;
				for (int32 kk = k0; kk <= k1; ++kk) {
					if (kk < 0 || kk >= (int32)nz)
						continue;
					for (int32 ii = i0; ii <= i1; ++ii) {
						if (ii < 0 || ii >= (int32)nx)
							continue;
						const float32 rho = Rho(tr, x0 + (float32)ii * c, z0 + (float32)kk * c);
						const float32 pr = Profil(rho);
						if (pr <= 0.f)
							continue;
						const uint32 ui = (uint32)ii, uk = (uint32)kk;
						s.Relief(ui, uk) = Mn(s.Relief(ui, uk), -tr.depth * pr);
						if (pr > 0.3f)
							s.SetMaterial(ui, uk,
										  tr.depth > 0.06f ? NkRoadMaterial::NK_RoadMaterial_Laterite
														   : NkRoadMaterial::NK_RoadMaterial_Asphalt_Crack);
					}
				}
			}

			// ── 5. LA PLUIE : chaque trou se remplit jusqu'à un niveau qui monte avec la
			// pluie ; à pluie 1, l'eau est à 2 mm sous le bord : LE TROU NE SE VOIT PLUS.
			// La roue, elle, lit le FOND (relief) : l'eau ne porte pas une voiture.
			// Et la latérite mise à nu devient de la boue (saison des pluies).
			if (p > 0.f) {
				for (uint32 t = 0; t < (uint32)active.Size(); ++t) {
					const Hole &tr = active[t];
					const float32 level = -(1.f - p) * tr.depth - 0.002f;
					const float32 rmax = tr.a;
					const int32 i0 = (int32)((tr.cx - rmax - x0) / c), i1 = (int32)((tr.cx + rmax - x0) / c) + 1;
					const int32 k0 = (int32)((tr.cz - rmax - z0) / c), k1 = (int32)((tr.cz + rmax - z0) / c) + 1;
					for (int32 kk = k0; kk <= k1; ++kk) {
						if (kk < 0 || kk >= (int32)nz)
							continue;
						for (int32 ii = i0; ii <= i1; ++ii) {
							if (ii < 0 || ii >= (int32)nx)
								continue;
							if (Rho(tr, x0 + (float32)ii * c, z0 + (float32)kk * c) >= 1.f)
								continue;
							const uint32 ui = (uint32)ii, uk = (uint32)kk;
							const float32 depth = level - s.Relief(ui, uk);
							if (depth > s.Water(ui, uk))
								s.Water(ui, uk) = depth;
							if (s.Water(ui, uk) > 0.005f)
								s.SetMaterial(ui, uk, NkRoadMaterial::NK_RoadMaterial_Puddle);
						}
					}
				}
				if (p >= 0.5f) {
					for (uint32 k = 0; k < nz; ++k)
						for (uint32 i = 0; i < nx; ++i)
							if (s.Material(i, k) == NkRoadMaterial::NK_RoadMaterial_Laterite)
								s.SetMaterial(i, k, NkRoadMaterial::NK_RoadMaterial_Mud);
				}
			}
			s.RefreshBounds();
		}

	} // namespace physics
} // namespace nkentseu
