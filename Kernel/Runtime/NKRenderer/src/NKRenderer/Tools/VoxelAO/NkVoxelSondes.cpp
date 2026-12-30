// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkVoxelSondes.cpp — les sondes remplies par la grille de voxels (voir l'en-tête).
// =============================================================================
#include "NkVoxelSondes.h"
#include "NkVoxelAOSystem.h"
#include "NKRenderer/Tools/PathTracer/NkSondesReflet.h" // (22/12/2026) les sondes de reflet de la lumiere vive
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkFunction.h"
#include "NKThreading/NkThreadPool.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace renderer {

		namespace {
			constexpr float32 kPiVx = 3.14159265f;
			/// un rayon qui a perdu cette part de sa lumière est arrêté
			constexpr float32 kMinRemaining = 0.02f;
			/// un plan franchi jusqu'à cette part de case AVANT l'entrée compte encore : la case du coin manqué n'a pas
			/// de face
			constexpr float32 kBefore = 0.6f;

			inline float32 Point(const float32 *a, const float32 *b) {
				return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
			}

			inline float32 Absolute(float32 x) {
				return x < 0.f ? -x : x;
			}

			inline uint32 Rank(uint8 mask, int32 sens) { // les sens présents avant celui-là
				uint32 n = 0;
				for (int32 s = 0; s < sens; ++s)
					n += (uint32)((mask >> s) & 1u);
				return n;
			}

			/// une base autour de n
			void Base(const float32 *n, float32 *t, float32 *b) {
				const float32 a[3] = {0.f, Absolute(n[1]) < 0.9f ? 1.f : 0.f, Absolute(n[1]) < 0.9f ? 0.f : 1.f};
				t[0] = a[1] * n[2] - a[2] * n[1];
				t[1] = a[2] * n[0] - a[0] * n[2];
				t[2] = a[0] * n[1] - a[1] * n[0];
				const float32 l = math::NkSqrt(Point(t, t));
				for (int32 q = 0; q < 3; ++q)
					t[q] /= l;
				b[0] = n[1] * t[2] - n[2] * t[1];
				b[1] = n[2] * t[0] - n[0] * t[2];
				b[2] = n[0] * t[1] - n[1] * t[0];
			}

			inline float32 Inverse2(uint32 b) { // l'inverse binaire, dans [0, 1)
				b = (b << 16u) | (b >> 16u);
				b = ((b & 0x55555555u) << 1u) | ((b & 0xAAAAAAAAu) >> 1u);
				b = ((b & 0x33333333u) << 2u) | ((b & 0xCCCCCCCCu) >> 2u);
				b = ((b & 0x0F0F0F0Fu) << 4u) | ((b & 0xF0F0F0F0u) >> 4u);
				b = ((b & 0x00FF00FFu) << 8u) | ((b & 0xFF00FF00u) >> 8u);
				return (float32)b * 2.3283064365386963e-10f;
			}

			inline uint32 Brouiller(uint32 h) {
				h ^= h >> 16u;
				h *= 0x7FEB352Du;
				h ^= h >> 15u;
				h *= 0x846CA68Bu;
				return h ^ (h >> 16u);
			}

			inline float32 Part(float32 x) {
				return x - math::NkFloor(x);
			}
		} // namespace

		// ── LES TRIANGLES, POINT PAR POINT ── chaque triangle est lu sur une trame d'une demi-case dans le plan de son
		// axe dominant : deux points voisins ne sautent jamais une case, un rayon (qui avance de face en face) ne passe
		// donc pas entre eux. Un triangle plus petit que la trame donne son centre, avec toute son aire. Un triangle
		// d'aplomb (un mur, un sol) dit aussi quels quarts de la case il touche, même d'un bord : le rayon passe
		// ailleurs, une fenêtre garde sa taille. (22/12/2026) ... au HUITIÈME de case (Face::couverture, 64 bits) : au
		// quart, le bord d'un mur couvrait tout un quart et la baie de la pièce d'essai perdait 13 % de son ciel (la
		// part du ciel des sondes : 0,871 du traceur).
		template <typename F> void NkVoxelRadii::Echantillonner(const NkVoxelAOSystem &v, F &&f) const {
			for (usize ti = 0; ti < v.mTriangles.Size(); ++ti) {
				const NkVoxelAOSystem::NkVoxelTri &T = v.mTriangles[ti];
				const float32 A[3] = {T.a.x, T.a.y, T.a.z}, B[3] = {T.b.x, T.b.y, T.b.z}, C[3] = {T.c.x, T.c.y, T.c.z};
				const float32 e0[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]},
							  e1[3] = {C[0] - A[0], C[1] - A[1], C[2] - A[2]};
				float32 n[3] = {e0[1] * e1[2] - e0[2] * e1[1], e0[2] * e1[0] - e0[0] * e1[2],
								e0[0] * e1[1] - e0[1] * e1[0]};
				const float32 l = math::NkSqrt(Point(n, n));
				if (l < 1e-12f)
					continue;
				for (int32 q = 0; q < 3; ++q)
					n[q] /= l;
				int32 a = 0; // l'axe dominant
				if (Absolute(n[1]) > Absolute(n[a]))
					a = 1;
				if (Absolute(n[2]) > Absolute(n[a]))
					a = 2;
				const int32 iu = (a + 1) % 3, iv = (a + 2) % 3;
				const float32 du = 0.5f * mVs[iu], dv = 0.5f * mVs[iv];
				// auto poser = [&](const float32 *p, float32 aire, uint8 quarts) {
				auto set = [&](const float32 *p, float32 aire, uint64 quarts) { // au huitième de case
					// un cheveu vers la matière : une face posée sur le bord de deux cases va toujours du côté du
					// solide
					int32 c[3];
					for (int32 q = 0; q < 3; ++q) {
						c[q] = (int32)math::NkFloor((p[q] - n[q] * 1e-3f * mVs[q] - mMn[q]) / mVs[q]);
						if (c[q] < 0 || c[q] >= mRes[q])
							return;
					}
					const usize idx = ((usize)c[2] * (usize)mRes[1] + (usize)c[1]) * (usize)mRes[0] + (usize)c[0];
					f(idx, a * 2 + (n[a] < 0.f ? 1 : 0), p, n, aire, quarts, T);
					if (T.bothWays) { // une feuille : ses deux côtés
						const float32 m[3] = {-n[0], -n[1], -n[2]};
						f(idx, a * 2 + (n[a] < 0.f ? 0 : 1), p, m, aire, quarts, T);
					}
				};
				float32 mn[2], mx[2];
				const int32 ax[2] = {iu, iv};
				for (int32 k = 0; k < 2; ++k) {
					const int32 q = ax[k];
					mn[k] = math::NkMin(A[q], math::NkMin(B[q], C[q]));
					mx[k] = math::NkMax(A[q], math::NkMax(B[q], C[q]));
					mn[k] = math::NkMax(mn[k],
										mMn[q]); // un terrain de deux kilomètres : seulement ce que la grille en voit
					mx[k] = math::NkMin(mx[k], mMx[q]);
				}
				if (mn[0] > mx[0] || mn[1] > mx[1])
					continue;
				const int32 u0 = (int32)math::NkFloor((mn[0] - mMn[iu]) / du),
							u1 = (int32)math::NkFloor((mx[0] - mMn[iu]) / du);
				const int32 v0 = (int32)math::NkFloor((mn[1] - mMn[iv]) / dv),
							v1 = (int32)math::NkFloor((mx[1] - mMn[iv]) / dv);
				const float32 aire = du * dv / Absolute(n[a]);
				const float32 det = n[a] * l; // le double de l'aire projetée, signée
				const bool aplomb = Absolute(n[a]) > 0.9999f;
				// le quart touché d'un bord : de combien s, t et s + t varient de son centre à son coin le plus
				// favorable
				const float32 k = 0.499f / Absolute(det), bs = k * (du * Absolute(e1[iv]) + dv * Absolute(e1[iu])),
							  bt = k * (dv * Absolute(e0[iu]) + du * Absolute(e0[iv])),
							  bst = k * (du * Absolute(e1[iv] - e0[iv]) + dv * Absolute(e1[iu] - e0[iu]));
				uint32 poses = 0;
				// (22/12/2026) LA COUVERTURE AU HUITIÈME DE CASE : le quart (i, j) de la trame donne ses 4 x 4
				// huitièmes que le triangle touche, même d'un bord (la même marge, au quart de sa taille), à leur place
				// parmi les 64 bits de la case (x + 8 y). Les quarts d'avant comptaient tout le quart : une baie y
				// perdait jusqu'à un quart de case par bord. NkVxSettings::quarterCoverage : le quart entier, l'image
				// d'avant au bit (la contre-épreuve).
				auto mask = [&](int32 i, int32 j, float32 pu, float32 pv) -> uint64 {
					const int32 ox = 4 * (i & 1), oy = 4 * (j & 1);
					if (mQuarterCoverage)
						return (uint64)0x0F0F0F0Fu << (ox + 8 * oy);
					uint64 m = 0u;
					const float32 hs = 0.25f * bs, ht = 0.25f * bt, hst = 0.25f * bst;
					for (int32 sy = 0; sy < 4; ++sy)
						for (int32 sx = 0; sx < 4; ++sx) {
							const float32 x = pu + ((float32)sx - 1.5f) * 0.25f * du - A[iu],
										  y = pv + ((float32)sy - 1.5f) * 0.25f * dv - A[iv];
							const float32 s = (x * e1[iv] - y * e1[iu]) / det, t = (y * e0[iu] - x * e0[iv]) / det;
							if (s >= -hs - 1e-5f && t >= -ht - 1e-5f && s + t <= 1.f + hst + 1e-5f)
								m |= (uint64)1u << (ox + sx + 8 * (oy + sy));
						}
					return m;
				};
				auto trame = [&](bool bords) {
					for (int32 j = v0; j <= v1; ++j)
						for (int32 i = u0; i <= u1; ++i) {
							const float32 pu = mMn[iu] + ((float32)i + 0.5f) * du,
										  pv = mMn[iv] + ((float32)j + 0.5f) * dv;
							const float32 x = pu - A[iu], y = pv - A[iv];
							const float32 s = (x * e1[iv] - y * e1[iu]) / det, t = (y * e0[iu] - x * e0[iv]) / det;
							const bool within = s >= -1e-5f && t >= -1e-5f && s + t <= 1.f + 1e-5f;
							if (within == bords || (bords && (s < -bs || t < -bt || s + t > 1.f + bst)))
								continue;
							const float32 p[3] = {A[0] + e0[0] * s + e1[0] * t, A[1] + e0[1] * s + e1[1] * t,
												  A[2] + e0[2] * s + e1[2] * t};
							// poser(p, bords ? 1e-3f * aire : aire, aplomb ? (uint8)(1u << ((i & 1) + 2 * (j & 1))) :
							// (uint8)15u);
							set(p, bords ? 1e-3f * aire : aire, aplomb ? mask(i, j, pu, pv) : ~(uint64)0u);
							++poses;
						}
				};
				trame(false);
				if (aplomb && poses > 0u)
					trame(true);
				if (poses == 0u) {
					const float32 p[3] = {(A[0] + B[0] + C[0]) / 3.f, (A[1] + B[1] + C[1]) / 3.f,
										  (A[2] + B[2] + C[2]) / 3.f};
					// poser(p, 0.5f * l, 15u);
					set(p, 0.5f * l, ~(uint64)0u);
				}
			}
		}

		// ── LE PARCOURS ── (Amanatides et Woo, 1987) les cases traversées, dans l'ordre, aucune n'est sautée. `f(case,
		// entrée, sortie)` est appelée pour celles qui ont une face ; elle rend faux pour arrêter.
		template <typename F>
		void NkVoxelRadii::Parcourir(const float32 *o, const float32 *d, float32 loin, F &&f) const {
			float32 entry = 0.f, output = loin;
			for (int32 q = 0; q < 3; ++q) {
				if (Absolute(d[q]) < 1e-9f) {
					if (o[q] < mMn[q] || o[q] >= mMx[q])
						return;
					continue;
				}
				const float32 t0 = (mMn[q] - o[q]) / d[q], t1 = (mMx[q] - o[q]) / d[q];
				entry = math::NkMax(entry, math::NkMin(t0, t1));
				output = math::NkMin(output, math::NkMax(t0, t1));
			}
			if (entry >= output)
				return;
			int32 c[3], pas[3];
			float32 next[3], delta[3];
			for (int32 q = 0; q < 3; ++q) {
				const float32 p = o[q] + d[q] * entry;
				c[q] = (int32)math::NkFloor((p - mMn[q]) / mVs[q]);
				c[q] = c[q] < 0 ? 0 : (c[q] >= mRes[q] ? mRes[q] - 1 : c[q]);
				pas[q] = d[q] > 0.f ? 1 : -1;
				if (Absolute(d[q]) < 1e-9f) {
					next[q] = delta[q] = 1e30f;
				} else {
					next[q] = (mMn[q] + (float32)(c[q] + (d[q] > 0.f ? 1 : 0)) * mVs[q] - o[q]) / d[q];
					delta[q] = mVs[q] / Absolute(d[q]);
				}
			}
			const usize saut[3] = {1u, (usize)mRes[0], (usize)mRes[0] * (usize)mRes[1]};
			usize idx = (usize)c[0] + (usize)c[1] * saut[1] + (usize)c[2] * saut[2];
			for (;;) {
				const int32 q = next[0] < next[1] ? (next[0] < next[2] ? 0 : 2) : (next[1] < next[2] ? 1 : 2);
				const float32 end = next[q] < output ? next[q] : output;
				if (mSens[idx] != 0u && !f(idx, c, entry, end))
					return;
				if (next[q] >= output)
					return;
				c[q] += pas[q];
				if (c[q] < 0 || c[q] >= mRes[q])
					return;
				idx = pas[q] > 0 ? idx + saut[q] : idx - saut[q];
				entry = next[q];
				next[q] += delta[q];
			}
		}

		// le point où le rayon franchit le plan est-il sur un quart couvert de la case ?
		bool NkVoxelRadii::Couvre(const Face &f, int32 sens, const int32 *c, const float32 *o, const float32 *d,
								  float32 t) const {
			// if (f.quarts == 15u)
			if (f.coverage == ~(uint64)0u)
				return true;
			const int32 a = sens / 2, iu = (a + 1) % 3, iv = (a + 2) % 3;
			const float32 x = (o[iu] + d[iu] * t - mMn[iu]) / mVs[iu] - (float32)c[iu],
						  y = (o[iv] + d[iv] * t - mMn[iv]) / mVs[iv] - (float32)c[iv];
			// return ((f.quarts >> ((x >= 0.5f ? 1 : 0) + (y >= 0.5f ? 2 : 0))) & 1u) != 0u;
			// (22/12/2026) le huitième de case (Face::couverture) ; x >= 0,5 <=> 8 x >= 4 : les quarts au bit
			int32 sx = (int32)math::NkFloor(x * 8.f), sy = (int32)math::NkFloor(y * 8.f);
			sx = sx < 0 ? 0 : (sx > 7 ? 7 : sx);
			sy = sy < 0 ? 0 : (sy > 7 ? 7 : sy);
			return ((f.coverage >> (sx + 8 * sy)) & 1u) != 0u;
		}

		void NkVoxelRadii::Draw(const float32 *o, const float32 *d, float32 loin, Hit &t) const {
			t = Hit{};
			float32 remaining = 1.f;
			bool vu = false; // la première matière qui arrête la moitié du rayon : c'est elle qui donne la distance
			const float32 aireCase = mVs[0] * mVs[0], tolerance = kBefore * mVs[0];
			Parcourir(o, d, loin, [&](usize idx, const int32 *cs, float32 entry, float32 end) {
				const uint8 mask = mSens[idx];
				const Face *face = &mFaces[mPremiere[idx]];
				float32 weights = 0.f, L[3] = {0.f, 0.f, 0.f}, best = 0.f, tDevant = 1e30f, tDos = 1e30f;
				for (int32 s = 0; s < 6; ++s) {
					if (!((mask >> s) & 1u))
						continue;
					const Face &fa = *face++;
					const float32 c = -Point(d, fa.n); // positif : le rayon vient de devant
					const float32 h0 =
						Point(fa.n, o) -
						fa.plan; // la hauteur du depart au-dessus du plan : derriere, il ne le franchira pas
					const float32 he = h0 - c * entry, hs = he - c * (end - entry);
					if (c > 1e-4f) {
						// (essai du 21/12) sans la condition sur h0, un rayon qui rase le plafond par-dessous touchait,
						// dans la case voisine, le dessus du toit de 5 cm, en plein soleil : la tolerance ne vaut que
						// pour qui vient de devant
						if (h0 < -1e-3f || hs > 1e-3f || he < -tolerance)
							continue; // le plan n'est pas franchi ici
						if (!Couvre(fa, s, cs, o, d, entry + (he > 0.f ? he / c : 0.f)))
							continue;
						const float32 w = c * fa.aire;
						weights += w;
						for (int32 q = 0; q < 3; ++q)
							L[q] += w * fa.L[q];
						if (w > best) {
							best = w;
							tDevant = entry + (he > 0.f ? he / c : 0.f);
						}
					} else if (c < -1e-4f && he < -1e-3f && hs > 1e-3f && fa.aire > 0.25f * aireCase &&
							   Couvre(fa, s, cs, o, d, entry + he / c))
						tDos = math::NkMin(tDos, entry + he / c);
				}
				if (weights <= 0.f && tDos > 1e29f)
					return true;
				const bool devant = weights > 0.f && tDevant <= tDos + 1e-3f;
				const float32 a = (float32)mOpacity[idx] / 255.f;
				if (devant)
					for (int32 q = 0; q < 3; ++q)
						t.radiance[q] += remaining * a * L[q] / weights;
				remaining *= 1.f - a;
				if (!vu && remaining < 0.5f) {
					vu = true;
					t.what = devant ? 0u : 1u;
					t.distance = devant ? tDevant : tDos;
				}
				return remaining > kMinRemaining;
			});
			if (remaining > kMinRemaining) { // sorti de la grille : le ciel, ou le sol qui continue
				float32 outsideIt[3] = {mSol[0], mSol[1], mSol[2]};
				if (d[1] > 0.f) {
					outsideIt[0] = outsideIt[1] = outsideIt[2] = 0.f;
					if (mCielAllume)
						mCiel.Read(d, outsideIt);
				}
				for (int32 q = 0; q < 3; ++q)
					t.radiance[q] += remaining * outsideIt[q];
				if (!vu) {
					t.what = d[1] > 0.f ? 2u : 0u;
					t.distance = loin;
				}
			}
			t.distance = t.distance > loin ? loin : t.distance;
		}

		void NkVxSky::Read(const float32 *d, float32 *rvb) const {
			rvb[0] = constante.x;
			rvb[1] = constante.y;
			rvb[2] = constante.z;
			if (l <= 0 || h <= 0 || table.Size() != (usize)l * (usize)h * 3u)
				return;
			const float32 y = d[1] > 1.f ? 1.f : (d[1] < -1.f ? -1.f : d[1]);
			float32 phi = math::NkAtan2(d[2], d[0]);
			phi = phi < 0.f ? phi + 2.f * kPiVx : phi;
			int32 j = (int32)(math::NkAcos(y) / kPiVx * (float32)h), i = (int32)(phi / (2.f * kPiVx) * (float32)l);
			j = j < 0 ? 0 : (j > h - 1 ? h - 1 : j);
			i = i < 0 ? 0 : (i > l - 1 ? l - 1 : i);
			const float32 *p = table.Data() + ((usize)j * (usize)l + (usize)i) * 3u;
			rvb[0] = p[0];
			rvb[1] = p[1];
			rvb[2] = p[2];
		}

		float32 NkVoxelRadii::Free(const float32 *o, const float32 *d, float32 loin) const {
			float32 remaining = 1.f;
			const float32 tolerance = kBefore * mVs[0];
			Parcourir(o, d, loin, [&](usize idx, const int32 *cs, float32 entry, float32 end) {
				const uint8 mask = mSens[idx];
				const Face *face = &mFaces[mPremiere[idx]];
				bool franchi = false;
				for (int32 s = 0; s < 6 && !franchi; ++s) {
					if (!((mask >> s) & 1u))
						continue;
					const Face &fa = *face++;
					const float32 c = -Point(d, fa.n);
					const float32 h0 = Point(fa.n, o) - fa.plan, he = h0 - c * entry, hs = he - c * (end - entry);
					franchi = c > 1e-4f ? (h0 >= -1e-3f && hs <= 1e-3f && he >= -tolerance)
										: (c < -1e-4f && he < -1e-3f && hs > 1e-3f);
					franchi = franchi && Couvre(fa, s, cs, o, d, entry + (he * c > 0.f ? he / c : 0.f));
				}
				if (franchi)
					remaining *= 1.f - (float32)mOpacity[idx] / 255.f;
				return remaining > kMinRemaining;
			});
			return remaining > kMinRemaining ? remaining : 0.f;
		}

		// le sol au-delà de la grille : celui de son bord (les faces tournées vers le haut, à moins d'un mètre), en
		// moyenne
		void NkVoxelRadii::GroundOutside(NkVxSummary *b) {
			float64 sum[3] = {0.0, 0.0, 0.0}, aire = 0.0;
			for (usize i = 0; i < mFaces.Size(); ++i) {
				const Face &f = mFaces[i];
				if (f.n[1] < 0.7f ||
					(f.p[0] > mMn[0] + 1.f && f.p[0] < mMx[0] - 1.f && f.p[2] > mMn[2] + 1.f && f.p[2] < mMx[2] - 1.f))
					continue;
				aire += (float64)f.aire;
				for (int32 q = 0; q < 3; ++q)
					sum[q] += (float64)(f.aire * f.L[q]);
			}
			for (int32 q = 0; q < 3; ++q) {
				mSol[q] = aire > 1e-6 ? (float32)(sum[q] / aire) : 0.f;
				if (b)
					b->groundOutside[q] = mSol[q];
			}
		}

		bool NkVoxelRadii::Preparer(const NkVoxelAOSystem &v, const NkVector<NkLightDesc> &lumieres,
									const NkVxSky &ciel, const NkVxSettings &r, NkVxSummary *b) {
			const NkElapsedTime t0 = NkChrono::Now();
			const NkVoxelAOConfig &cfg = v.mCfg;
			const usize total = (usize)cfg.resX * cfg.resY * cfg.resZ;
			mFaces.Clear();
			if (total == 0u || v.mOpacity.Size() != total || v.mTriangles.Empty())
				return false;
			const float32 mn[3] = {cfg.minBounds.x, cfg.minBounds.y, cfg.minBounds.z},
						  mx[3] = {cfg.maxBounds.x, cfg.maxBounds.y, cfg.maxBounds.z};
			const uint32 res[3] = {cfg.resX, cfg.resY, cfg.resZ};
			for (int32 q = 0; q < 3; ++q) {
				mMn[q] = mn[q];
				mMx[q] = mx[q];
				mRes[q] = (int32)res[q];
				mVs[q] = (mx[q] - mn[q]) / (float32)res[q];
			}
			mCiel = ciel;
			mSol[0] = mSol[1] = mSol[2] = 0.f;
			mOpacity = v.mOpacity;
			mSens.Resize(total);
			memory::NkSet(mSens.Data(), 0, total);
			using Triangle = NkVoxelAOSystem::NkVoxelTri;
			mQuarterCoverage = r.quarterCoverage; // (22/12/2026) la contre-épreuve : les quarts d'avant
			// Echantillonner(v, [&](usize idx, int32 sens, const float32 *, const float32 *, float32, uint8, const Tri
			// &) { mSens[idx] = (uint8)(mSens[idx] | (1u << sens)); });
			Echantillonner(
				v, [&](usize idx, int32 sens, const float32 *, const float32 *, float32, uint64, const Triangle &) {
					// Retient le sens du triangle.
					mSens[idx] = (uint8)(mSens[idx] | (1u << sens));
				});
			mPremiere.Resize(total);
			uint32 nb = 0;
			for (usize i = 0; i < total; ++i) {
				mPremiere[i] = nb;
				if (mSens[i] != 0u) {
					nb += Rank(mSens[i], 6);
					if (mOpacity[i] == 0u)
						mOpacity[i] =
							255u; // une face que la voxélisation a manquée d'un cheveu : elle arrête quand même
				}
			}
			mFaces.Resize(nb);
			for (usize i = 0; i < mFaces.Size(); ++i)
				mFaces[i] = Face{};
			// Echantillonner(v, [&](usize idx, int32 sens, const float32 *p, const float32 *n, float32 aire, uint8
			// quarts, const Tri &T) {
			Echantillonner(v, [&](usize idx, int32 sens, const float32 *p, const float32 *n, float32 aire,
								  uint64 quarts, const Triangle &T) {
				Face &f = mFaces[mPremiere[idx] + Rank(mSens[idx], sens)];
				const float32 a[3] = {T.albedo.x, T.albedo.y, T.albedo.z};
				f.aire += aire;
				// f.quarts = (uint8)(f.quarts | quarts);
				f.coverage |= quarts; // au huitième de case
				for (int32 q = 0; q < 3; ++q) {
					f.n[q] += aire * n[q];
					f.p[q] += aire * p[q];
					f.albedo[q] += aire * a[q];
				}
			});
			for (usize i = 0; i < mFaces.Size(); ++i) {
				Face &f = mFaces[i];
				const float32 l = math::NkSqrt(Point(f.n, f.n));
				for (int32 q = 0; q < 3; ++q) {
					f.n[q] = l > 1e-12f ? f.n[q] / l : (q == 1 ? 1.f : 0.f);
					f.p[q] = f.aire > 0.f ? f.p[q] / f.aire : 0.f;
					f.albedo[q] = f.aire > 0.f ? f.albedo[q] / f.aire : 0.f;
				}
				f.plan = Point(f.n, f.p);
			}
			const NkElapsedTime t1 = NkChrono::Now();

			threading::NkThreadPool &pool = r.group ? *r.group : threading::NkThreadPool::GetGlobal();
			auto forEach = [&](const auto &f) {
				pool.ParallelFor((nk_size)mFaces.Size(),
								 [&](nk_size i) {
									 // Une face par tâche.
									 f((usize)i);
								 },
								 (nk_size)64);
				pool.Join();
			};
			const float32 cheveu = 0.02f; // le départ, devant la face
			// les lumières : quatre points de la face
			forEach([&](usize i) {
				Face &f = mFaces[i];
				float32 t[3], bi[3];
				Base(f.n, t, bi);
				const math::NkVec3f centre{f.p[0], f.p[1], f.p[2]};
				for (usize li = 0; li < lumieres.Size(); ++li) {
					const NkLightDesc &L = lumieres[li];
					math::NkVec3f toward{0.f, 0.f, 0.f};
					float32 attenuation = 1.f, dist = 1e9f;
					if (!NkVoxelAOSystem::TowardLight(L, centre, toward, attenuation, dist, 0.4f * mVs[0]))
						continue;
					const float32 d[3] = {toward.x, toward.y, toward.z}, c = Point(f.n, d);
					if (c <= 0.f || attenuation <= 1e-5f)
						continue;
					float32 free = 0.f;
					for (int32 k = 0; k < 4; ++k) {
						const float32 x = ((k & 1) ? 0.25f : -0.25f) * mVs[0], y = ((k & 2) ? 0.25f : -0.25f) * mVs[0];
						const float32 o[3] = {f.p[0] + f.n[0] * cheveu + t[0] * x + bi[0] * y,
											  f.p[1] + f.n[1] * cheveu + t[1] * x + bi[1] * y,
											  f.p[2] + f.n[2] * cheveu + t[2] * x + bi[2] * y};
						free += 0.25f * Free(o, d, dist);
					}
					const float32 e = L.intensity * attenuation * c * free;
					f.direct[0] += L.color.x * e;
					f.direct[1] += L.color.y * e;
					f.direct[2] += L.color.z * e;
				}
				for (int32 q = 0; q < 3; ++q)
					f.L[q] = f.albedo[q] * f.direct[q] / kPiVx;
			});
			auto unique = [&]() { // LA MUTATION : la radiance de la case, sans côté
				if (!r.radianceUnique)
					return;
				for (usize i = 0; i < total; ++i) {
					const uint32 nf = Rank(mSens[i], 6);
					for (int32 q = 0; q < 3 && nf > 1u; ++q) {
						float32 s = 0.f;
						for (uint32 k = 0; k < nf; ++k)
							s += mFaces[mPremiere[i] + k].L[q];
						for (uint32 k = 0; k < nf; ++k)
							mFaces[mPremiere[i] + k].L[q] = s / (float32)nf;
					}
				}
			};
			unique();
			// le ciel et les autres faces : des rayons en cosinus. Chaque passe ne porte QUE la lumière renvoyée par la
			// précédente
			// (`somme` garde le total) : elle décroît, le nombre de rayons aussi, à bruit égal.
			NkVector<float32> fresh, sum;
			fresh.Resize(mFaces.Size() * 3u);
			sum.Resize(mFaces.Size() * 3u);
			for (usize i = 0; i < mFaces.Size() * 3u; ++i)
				sum[i] = mFaces[i / 3u].L[i % 3u];
			for (uint32 passe = 0; passe < r.passes; ++passe) {
				const int32 moitie = r.faceRays >> (passe < 16u ? passe : 16u), K = moitie > 64 ? moitie : 64;
				mCielAllume = passe == 0u;
				GroundOutside(nullptr);
				forEach([&](usize i) {
					const Face &f = mFaces[i];
					float32 t[3], bi[3], E[3] = {0.f, 0.f, 0.f};
					Base(f.n, t, bi);
					const uint32 h = Brouiller((uint32)i * 0x9E3779B1u + 1u);
					const float32 du = (float32)(h & 0xFFFFu) / 65536.f,
								  dv = (float32)(h >> 16u) / 65536.f; // une rotation par face, la même à chaque passe
					const float32 o[3] = {f.p[0] + f.n[0] * cheveu, f.p[1] + f.n[1] * cheveu, f.p[2] + f.n[2] * cheveu};
					for (int32 k = 0; k < K; ++k) {
						const float32 u = Part(((float32)k + 0.5f) / (float32)K + du),
									  w = Part(Inverse2((uint32)k) + dv);
						const float32 radius = math::NkSqrt(u), phi = 2.f * kPiVx * w;
						const float32 x = radius * math::NkCos(phi), y = radius * math::NkSin(phi),
									  z = math::NkSqrt(u < 1.f ? 1.f - u : 0.f);
						const float32 d[3] = {t[0] * x + bi[0] * y + f.n[0] * z, t[1] * x + bi[1] * y + f.n[1] * z,
											  t[2] * x + bi[2] * y + f.n[2] * z};
						Hit to;
						Draw(o, d, 1e9f, to);
						for (int32 q = 0; q < 3; ++q)
							E[q] += to.radiance[q];
					}
					for (int32 q = 0; q < 3; ++q)
						fresh[i * 3u + (usize)q] = f.albedo[q] * E[q] / (float32)K; // albedo / pi x (pi x moyenne)
				});
				for (usize i = 0; i < mFaces.Size(); ++i)
					for (int32 q = 0; q < 3; ++q)
						mFaces[i].L[q] = fresh[i * 3u + (usize)q];
				unique();
				for (usize i = 0; i < mFaces.Size() * 3u; ++i)
					sum[i] += mFaces[i / 3u].L[i % 3u];
			}
			for (usize i = 0; i < mFaces.Size() * 3u; ++i)
				mFaces[i / 3u].L[i % 3u] = sum[i];
			mCielAllume = true;
			GroundOutside(b);
			if (b) {
				b->faces = nb;
				b->msFaces = (t1 - t0).ToMilliseconds();
				b->msRebonds = (NkChrono::Now() - t1).ToMilliseconds();
			}
			return true;
		}

		// ── LES SONDES ── NkSdBake tire ses directions et réduit ses texels ; les rayons sont ceux de la grille
		namespace {
			const NkVoxelRadii *gRays =
				nullptr; // le crochet de NkSdSettings est une fonction nue ; une cuisson à la fois
			threading::NkThreadPool *gGroup = nullptr;

			bool BatchRays(const float32 *orig3, int32 m, const float32 *dirs, int32 n, const uint64 *, float32 dmax,
						   const NkTcSettings &, float32 *rad3, float32 *dist, uint8 *dos, uint64 *rays) {
				const NkVoxelRadii *g = gRays;
				if (!g)
					return false;
				threading::NkThreadPool &pool = gGroup ? *gGroup : threading::NkThreadPool::GetGlobal();
				pool.ParallelFor((nk_size)m,
								 [&](nk_size j) {
									 for (int32 i = 0; i < n; ++i) {
										 const usize k = (usize)j * (usize)n + (usize)i;
										 NkVoxelRadii::Hit t;
										 // le rayon va jusqu'au bout (au-dela de dmax il y a encore un mur) ; dmax ne
										 // borne que la distance rendue
										 g->Draw(orig3 + (usize)j * 3u, dirs + k * 3u, 1e9f, t);
										 for (usize q = 0; q < 3u; ++q)
											 rad3[k * 3u + q] = t.radiance[q];
										 dist[k] = t.distance < dmax ? t.distance : dmax;
										 dos[k] = t.what;
									 }
								 },
								 (nk_size)4);
				pool.Join();
				if (rays)
					*rays = (uint64)m * (uint64)n;
				return true;
			}
		} // namespace

		bool NkVxProbesBake(const NkVoxelAOSystem &v, const NkVector<NkLightDesc> &lumieres, const NkVxSky &ciel,
							const NkSdGrid &g, const NkVxSettings &r, NkSdVolume &volume, NkVxSummary *b) {
			NkVoxelRadii rays;
			if (gRays || !rays.Preparer(v, lumieres, ciel, r, b))
				return false;
			const NkElapsedTime t0 = NkChrono::Now();
			NkSdSettings rg;
			const float64 parSonde = r.rayBudget / (float64)(g.nx * g.ny * g.nz > 0 ? g.nx * g.ny * g.nz : 1);
			rg.rays =
				parSonde > 8.0 * (float64)r.rays ? 8 * r.rays : (parSonde > (float64)r.rays ? (int32)parSonde : r.rays);
			rg.batchRays = &BatchRays;
			NkSdStats st;
			gGroup = r.group;
			gRays = &rays;
			const bool ok = NkSdBake(g, rg, volume, &st, r.group);
			// gRays = nullptr; (22/12/2026) apres les sondes de reflet, qui tirent les memes rayons
			if (b) {
				b->sondes = st;
				b->msSondes = (NkChrono::Now() - t0).ToMilliseconds();
			}
			// (22/12/2026) LES SONDES DE REFLET (NkVxSettings::reflets) : le meme volume, les rayons de la grille,
			// sans lampes. Un refus laisse les sondes d'irradiance seules, comme avant (NkSrBake ne touche au volume
			// qu'a la fin).
			if (ok && r.reflets > 0) {
				const NkElapsedTime t1 = NkChrono::Now();
				NkSrSettings sr;
				sr.number = r.reflets;
				sr.rays = r.reflectionRays > 0 ? r.reflectionRays : 1;
				sr.lampes = false;
				sr.blurBuckets = r.reflectionBlurBuckets;
				// la taille du volume ne depend que de la grille (NkRrLiveLight::Armer cree ses textures a cette
				// taille)
				sr.completer = math::NkMax(r.reflets, r.refletsReserve);
				NkSrStats ss;
				if (NkSrBake(sr, rg, &BatchRays, volume, &ss, r.group) && b) {
					b->reflets = ss.sondes;
					b->reflectionsSide = ss.side;
					b->reflectionRays = ss.rays;
				}
				if (b)
					b->msReflets = (NkChrono::Now() - t1).ToMilliseconds();
			}
			gRays = nullptr;
			return ok;
		}

	} // namespace renderer
} // namespace nkentseu
