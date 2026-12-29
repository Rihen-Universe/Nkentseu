// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexPreview.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LA MATIERE SUR UNE BOULE ECLAIREE, par le processeur (15/12/2026). Une carte a plat ne dit
// ni le brillant, ni le relief : le bois huile et le bois sec y sont la meme image. Cette vue
// sert la ou il n'y a pas de carte graphique (banc, vignette, telephone) ; dans NKCraft, la
// vue 3D garde le vrai moteur de rendu. Une lampe, un ciel en degrade, GGX et Fresnel.

#include "NKTexture/NkTexGraph.h"

#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace textures {

		namespace {
			struct V3 {
					float32 x, y, z;
			};

			V3 operator+(V3 a, V3 b) {
				return {a.x + b.x, a.y + b.y, a.z + b.z};
			}

			V3 operator*(V3 a, float32 k) {
				return {a.x * k, a.y * k, a.z * k};
			}

			float32 P(V3 a, V3 b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			V3 N(V3 a) {
				return a * (1.f / math::NkSqrt(P(a, a) + 1e-12f));
			}

			float32 Sat(float32 v) {
				return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			}

			/// Un pixel de carte, interpole et repete.
			void Read(const NkTexImage &im, float32 u, float32 v, float32 o[3]) {
				u = (u - math::NkFloor(u)) * (float32)im.w - 0.5f;
				v = (v - math::NkFloor(v)) * (float32)im.h - 0.5f;
				const int32 x = (int32)math::NkFloor(u), y = (int32)math::NkFloor(v);
				const float32 fx = u - (float32)x, fy = v - (float32)y;
				const int32 x0 = (x + im.w) % im.w, x1 = (x + 1) % im.w, y0 = (y + im.h) % im.h, y1 = (y + 1) % im.h;
				for (int32 k = 0; k < 3; ++k)
					o[k] = (im.Channel(x0, y0, k) * (1.f - fx) + im.Channel(x1, y0, k) * fx) * (1.f - fy) +
						   (im.Channel(x0, y1, k) * (1.f - fx) + im.Channel(x1, y1, k) * fx) * fy;
			}

			/// La piece : un sol sombre, un mur clair, une grande fenetre a gauche. Plus la matiere
			/// est rugueuse, plus le bord de la fenetre se fond.
			float32 Piece(V3 d, float32 rough) {
				const float32 sky = 0.22f + 0.30f * Sat(0.5f + 0.5f * d.y);
				const float32 blur = 0.05f + 0.9f * rough;
				const float32 fx = Sat((0.42f - (d.x + 0.62f > 0.f ? d.x + 0.62f : -(d.x + 0.62f))) / blur + 0.5f);
				const float32 fy = Sat((0.40f - (d.y - 0.35f > 0.f ? d.y - 0.35f : -(d.y - 0.35f))) / blur + 0.5f);
				return sky + 2.6f * fx * fy * Sat(d.z * 2.f + 0.6f) / (1.f + 3.f * rough * rough);
			}

			/// Ajoute a `s` la lumiere d'un point de matiere : `n` sa normale, `t` sa tangente, `b` l'autre, vers le
			/// bas. La ou la matiere est trouee (l'opacite), on voit `background`.
			void Shade(const NkTexMaps &c, float32 u, float32 v, V3 t, V3 b, V3 n, float32 background, float32 *s,
					   V3 eye = {0.f, 0.f, 1.f}) {
				const V3 lamp = N({-0.55f, 0.65f, 0.60f});
				float32 a[3], nm[3], o[3], op[3] = {1.f, 1.f, 1.f};
				Read(c.color, u, v, a);
				Read(c.normal, u, v, nm);
				Read(c.orm, u, v, o);
				if (c.opacity.Valid())
					Read(c.opacity, u, v, op);
				// convention OpenGL : le vert monte, la tangente b descend
				const V3 m = N(t * (nm[0] * 2.f - 1.f) + b * (nm[1] * 2.f - 1.f) * (b.y > 0.f ? 1.f : -1.f) +
							   n * (nm[2] * 2.f - 1.f));
				const float32 rough = o[1] < 0.045f ? 0.045f : Sat(o[1]), set = Sat(o[2]), occ = Sat(o[0]);
				const float32 nl = Sat(P(m, lamp)), nv = Sat(P(m, eye)) + 1e-4f;
				const V3 h = N(lamp + eye);
				const float32 nh = Sat(P(m, h)), vh = Sat(P(eye, h));
				const float32 al = rough * rough, a2 = al * al, q = nh * nh * (a2 - 1.f) + 1.f;
				const float32 D = a2 / (3.14159265f * q * q + 1e-7f), kg = al * 0.5f;
				const float32 G = 1.f / ((nl * (1.f - kg) + kg) * (nv * (1.f - kg) + kg) * 4.f + 1e-5f);
				auto Then5 = [](float32 w) {
					// La puissance cinquième (formule de Schlick).
					return w * w * w * w * w;
				};
				const V3 refl = m * (2.f * P(m, eye)) + eye * -1.f;
				const float32 amb = Piece(m, 1.f), spe = Piece(refl, rough);
				for (int32 k = 0; k < 3; ++k) {
					const float32 f0 = 0.04f * (1.f - set) + a[k] * set;
					const float32 F = f0 + (1.f - f0) * Then5(1.f - vh),
								  Fr = f0 + ((1.f - rough > f0 ? 1.f - rough : f0) - f0) * Then5(1.f - nv);
					const float32 dif = a[k] * (1.f - set);
					const float32 w = dif * (nl * 1.15f + amb * occ) + D * G * F * nl * 2.6f + Fr * spe * occ * 1.4f;
					s[k] += c.opacity.Valid() ? w * op[0] + background * (1.f - op[0]) : w;
				}
			}

			/// Une epaule douce : les reflets ne se cassent pas en blanc.
			inline float32 Shoulder(float32 w) {
				return w < 0.6f ? w : 0.6f + 0.4f * (1.f - 1.f / (1.f + (w - 0.6f) / 0.4f));
			}
		} // namespace

		bool NkTexFlat(const NkTexMaps &c, int32 size, float32 times, NkTexImage &out) {
			if (!c.color.Valid() || !c.normal.Valid() || !c.orm.Valid() || size < 16 || size > 4096)
				return false;
			out.Create(size, size, 3);
			for (int32 y = 0; y < size; ++y)
				for (int32 x = 0; x < size; ++x) {
					float32 s[3] = {};
					// on la regarde de pres : chaque bord se voit sous un autre angle, et la fenetre se reflete dans ce
					// qui brille
					const V3 eye = N(
						{1.3f * (0.5f - (float32)x / (float32)size), 1.3f * ((float32)y / (float32)size - 0.5f), 1.f});
					for (int32 e = 0; e < 4; ++e)
						Shade(c, ((float32)x + 0.25f + 0.5f * (float32)(e & 1)) / (float32)size * times,
							  ((float32)y + 0.25f + 0.5f * (float32)(e >> 1)) / (float32)size * times, {1.f, 0.f, 0.f},
							  {0.f, -1.f, 0.f}, {0.f, 0.f, 1.f}, 0.75f, s, eye);
					for (int32 k = 0; k < 3; ++k)
						out.px[(usize)((y * size + x) * 3 + k)] = Shoulder(s[k] / 4.f);
				}
			return true;
		}

		bool NkTexSphere(const NkTexMaps &c, int32 size, float32 repeat, NkTexImage &out) {
			if (!c.color.Valid() || !c.normal.Valid() || !c.orm.Valid() || size < 16 || size > 4096)
				return false;
			out.Create(size, size, 3);
			constexpr int32 kUnder = 2; // 2 x 2 par pixel : le bord de la boule et les fils d'un tissu
			for (int32 y = 0; y < size; ++y)
				for (int32 x = 0; x < size; ++x) {
					float32 s[3] = {};
					for (int32 e = 0; e < kUnder * kUnder; ++e) {
						const float32 px =
							(((float32)x + ((float32)(e % kUnder) + 0.5f) / kUnder) / (float32)size * 2.f - 1.f) *
							1.08f;
						const float32 py =
							(1.f - ((float32)y + ((float32)(e / kUnder) + 0.5f) / kUnder) / (float32)size * 2.f) *
							1.08f;
						const float32 r2 = px * px + py * py;
						if (r2 >= 1.f) { // le fond, un gris moyen un peu plus clair en haut
							for (float32 &k : s)
								k += 0.16f + 0.05f * py;
							continue;
						}
						const V3 n = {px, py, math::NkSqrt(1.f - r2)};
						const float32 lat = math::NkAsin(n.y), lon = math::NkAtan2(n.x, n.z);
						const float32 u = lon / 3.14159265f * repeat, v = (0.5f - lat / 3.14159265f) * repeat;
						const V3 t = N({n.z, 0.f, -n.x}), b = {t.y * n.z - t.z * n.y, t.z * n.x - t.x * n.z,
															   t.x * n.y - t.y * n.x}; // b : vers le bas
						Shade(c, u, v, t, b, n, 0.16f + 0.05f * py, s);
					}
					for (int32 k = 0; k < 3; ++k)
						out.px[(usize)((y * size + x) * 3 + k)] = Shoulder(s[k] / (float32)(kUnder * kUnder));
				}
			return true;
		}

		bool NkTexRepeat(const NkTexImage &im, int32 size, int32 times, NkTexImage &out) {
			if (!im.Valid() || times < 1 || size < 16)
				return false;
			out.Create(size, size, im.channels);
			const int32 n = (im.w * times + size - 1) / size > 1 ? (im.w * times + size / 2) / size
																 : 1; // moyenne : une reduction sans moire
			for (int32 y = 0; y < size; ++y)
				for (int32 x = 0; x < size; ++x)
					for (int32 k = 0; k < im.channels; ++k) {
						float32 s = 0.f;
						for (int32 j = 0; j < n; ++j)
							for (int32 i = 0; i < n; ++i)
								s += im.Channel((x * im.w * times / size + i) % im.w,
												(y * im.h * times / size + j) % im.h, k);
						out.px[(usize)((y * size + x) * im.channels + k)] = s / (float32)(n * n);
					}
			return true;
		}

	} // namespace textures
} // namespace nkentseu
