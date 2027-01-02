/**
 * @file NkThumbnailStudio.cpp
 * @brief Le studio des vignettes : des triangles, des cartes, une lampe, une ombre (voir l'en-tête).
 * @details L'image se dessine deux fois plus grande, puis se réduit : les bords sont lisses. Une première passe garde,
 *          pour chaque point, le triangle le plus proche ; l'éclairage ne se calcule qu'ensuite, une fois par point.
 *          Un triangle transparent garde sa place à part, posé sur ce qu'il y a derrière.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2027 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "Thumbnails/NkThumbnailStudio.h"

#include "NKContainers/String/NkString.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace thumbnails {

		namespace {
			constexpr float32 kPi = 3.14159265f;
			constexpr int32 kOver = 2;			   ///< points par pixel, sur chaque côté
			constexpr int32 kShadowSide = 384;	   ///< côté de la carte d'ombre
			constexpr float32 kDistance = 4.2f;	   ///< recul de la caméra, en rayons du modèle
			constexpr float32 kExposure = 0.75f;   ///< un objet blanc garde ses faces
			constexpr float32 kGroundDark = 0.42f; ///< force de l'ombre au sol

			struct Vec {
					float32 x = 0.f;
					float32 y = 0.f;
					float32 z = 0.f;
			};

			Vec operator+(Vec a, Vec b) {
				return {a.x + b.x, a.y + b.y, a.z + b.z};
			}

			Vec operator-(Vec a, Vec b) {
				return {a.x - b.x, a.y - b.y, a.z - b.z};
			}

			Vec operator*(Vec a, float32 k) {
				return {a.x * k, a.y * k, a.z * k};
			}

			float32 Dot(Vec a, Vec b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			Vec Cross(Vec a, Vec b) {
				return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
			}

			Vec Unit(Vec a) {
				return a * (1.f / math::NkSqrt(Dot(a, a) + 1e-20f));
			}

			float32 Min(float32 a, float32 b) {
				return a < b ? a : b;
			}

			float32 Max(float32 a, float32 b) {
				return a > b ? a : b;
			}

			float32 Saturate(float32 v) {
				return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			}

			float32 Abs(float32 v) {
				return v < 0.f ? -v : v;
			}

			bool IsFinite(Vec a) {
				// Un nombre invalide n'est jamais inférieur à une borne.
				return Abs(a.x) < 1e18f && Abs(a.y) < 1e18f && Abs(a.z) < 1e18f;
			}

			/// La lumière linéaire de chaque valeur sRGB de 8 bits.
			struct SrgbTable {
					float32 value[256];

					SrgbTable() {
						for (int32 i = 0; i < 256; ++i) {
							const float32 c = static_cast<float32>(i) / 255.f;
							value[i] = c <= 0.04045f ? c / 12.92f : math::NkPow((c + 0.055f) / 1.055f, 2.4f);
						}
					}
			};

			const SrgbTable &Srgb() {
				static const SrgbTable table;
				return table;
			}

			struct Texel {
					float32 r = 1.f;
					float32 g = 1.f;
					float32 b = 1.f;
					float32 a = 1.f;
			};

			/// Lit la carte au niveau demandé, répétée et adoucie ; `isColor` décode le sRGB.
			Texel Sample(const NkStudioTexture &t, float32 u, float32 v, float32 level, bool isColor) {
				int32 k = static_cast<int32>(level + 0.5f);
				k = k < 0 ? 0 : k;
				if (k >= static_cast<int32>(t.levels.Size())) {
					k = static_cast<int32>(t.levels.Size()) - 1;
				}
				const int32 w = t.width >> k > 0 ? t.width >> k : 1;
				const int32 h = t.height >> k > 0 ? t.height >> k : 1;
				const uint8 *px = t.pixels.Data() + t.levels[static_cast<usize>(k)];
				u = (u - math::NkFloor(u)) * static_cast<float32>(w) - 0.5f;
				v = (v - math::NkFloor(v)) * static_cast<float32>(h) - 0.5f;
				const int32 x = static_cast<int32>(math::NkFloor(u));
				const int32 y = static_cast<int32>(math::NkFloor(v));
				const float32 fx = u - static_cast<float32>(x);
				const float32 fy = v - static_cast<float32>(y);
				const int32 xs[2] = {(x + w) % w, (x + 1) % w};
				const int32 ys[2] = {(y + h) % h, (y + 1) % h};
				const float32 *table = Srgb().value;
				Texel out{0.f, 0.f, 0.f, 0.f};
				for (int32 j = 0; j < 2; ++j) {
					for (int32 i = 0; i < 2; ++i) {
						const float32 part = (i == 0 ? 1.f - fx : fx) * (j == 0 ? 1.f - fy : fy);
						const uint8 *p =
							px + (static_cast<usize>(ys[j]) * static_cast<usize>(w) + static_cast<usize>(xs[i])) * 4u;
						out.r += part * (isColor ? table[p[0]] : static_cast<float32>(p[0]) / 255.f);
						out.g += part * (isColor ? table[p[1]] : static_cast<float32>(p[1]) / 255.f);
						out.b += part * (isColor ? table[p[2]] : static_cast<float32>(p[2]) / 255.f);
						out.a += part * static_cast<float32>(p[3]) / 255.f;
					}
				}
				return out;
			}

			/// La pièce de NkTexPreview : un sol sombre, un mur clair, une grande fenêtre à gauche.
			float32 Room(Vec d, float32 rough) {
				const float32 sky = 0.22f + 0.30f * Saturate(0.5f + 0.5f * d.y);
				const float32 blur = 0.05f + 0.9f * rough;
				const float32 fx = Saturate((0.42f - Abs(d.x + 0.62f)) / blur + 0.5f);
				const float32 fy = Saturate((0.40f - Abs(d.y - 0.35f)) / blur + 0.5f);
				return sky + 2.6f * fx * fy * Saturate(d.z * 2.f + 0.6f) / (1.f + 3.f * rough * rough);
			}

			/// La puissance cinquième de la formule de Schlick.
			float32 Fifth(float32 w) {
				return w * w * w * w * w;
			}

			/// Une épaule douce : les reflets ne se cassent pas en blanc.
			float32 Shoulder(float32 w) {
				return w < 0.6f ? w : 0.6f + 0.4f * (1.f - 1.f / (1.f + (w - 0.6f) / 0.4f));
			}

			/// Un sommet vu de la caméra : x à droite, y en haut, z vers l'œil ; puis sa place sur l'image.
			struct Seen {
					Vec place;
					Vec normal;
					float32 px = 0.f;
					float32 py = 0.f;
					float32 closeness = 0.f; ///< l'inverse de la distance à l'œil
			};

			/// Le point d'un triangle sous (x, y) : ses trois parts sur l'écran. Faux : dehors, ou triangle sans aire.
			bool Parts(const float32 (&ax)[3], const float32 (&ay)[3], float32 x, float32 y, float32 (&w)[3]) {
				const float32 area = (ax[1] - ax[0]) * (ay[2] - ay[0]) - (ax[2] - ax[0]) * (ay[1] - ay[0]);
				if (area > -1e-12f && area < 1e-12f) {
					return false;
				}
				w[1] = ((x - ax[0]) * (ay[2] - ay[0]) - (ax[2] - ax[0]) * (y - ay[0])) / area;
				w[2] = ((ax[1] - ax[0]) * (y - ay[0]) - (x - ax[0]) * (ay[1] - ay[0])) / area;
				w[0] = 1.f - w[1] - w[2];
				return w[0] >= 0.f && w[1] >= 0.f && w[2] >= 0.f;
			}

			/// Les bornes entières d'un triangle dans une image de `side` points ; faux s'il n'en touche aucun.
			bool Bounds(const float32 (&ax)[3], const float32 (&ay)[3], int32 side, int32 (&box)[4]) {
				const float32 x0 = Min(ax[0], Min(ax[1], ax[2]));
				const float32 x1 = Max(ax[0], Max(ax[1], ax[2]));
				const float32 y0 = Min(ay[0], Min(ay[1], ay[2]));
				const float32 y1 = Max(ay[0], Max(ay[1], ay[2]));
				const float32 end = static_cast<float32>(side);
				if (!(x1 >= 0.f && y1 >= 0.f && x0 < end && y0 < end)) {
					return false;
				}
				box[0] = static_cast<int32>(Max(x0 - 0.5f, 0.f));
				box[1] = static_cast<int32>(Max(y0 - 0.5f, 0.f));
				box[2] = static_cast<int32>(Min(x1 + 0.5f, end - 1.f));
				box[3] = static_cast<int32>(Min(y1 + 0.5f, end - 1.f));
				return true;
			}

			/// Tout ce qu'un dessin garde en route.
			struct Drawing {
					const NkStudioScene *scene = nullptr;
					const NkAtomicBool *stop = nullptr;
					NkStudioMaterial standard;
					NkVector<Seen> seen;
					bool isPlain = false; ///< tout dans la matière par défaut (contre-épreuve)
					int32 side = 0;		  ///< côté de l'image, en points
					float32 radius = 1.f;
					float32 eye = 1.f;	 ///< distance de l'œil au centre
					float32 scale = 1.f; ///< du plan de projection aux points
					float32 middleX = 0.f;
					float32 middleY = 0.f;
					Vec up;						 ///< le haut du monde, vu de la caméra
					float32 ground = 0.f;		 ///< la hauteur du sol sur `up`
					NkVector<float32> closeness; ///< le plus proche opaque
					NkVector<int32> triangle;	 ///< et son triangle, -1 : rien
					NkVector<float32> nearGlass; ///< le plus proche transparent
					NkVector<int32> glass;
					Vec lamp;
					Vec lampX;
					Vec lampY;
					NkVector<float32> shadow; ///< pour chaque point vu de la lampe, le plus proche d'elle

					bool Stopped() const {
						return stop != nullptr && stop->Load();
					}

					const NkStudioMaterial &MaterialOf(const NkStudioTriangle &t) const {
						const int32 count = static_cast<int32>(scene->materials.Size());
						return !isPlain && t.material >= 0 && t.material < count
								   ? scene->materials[static_cast<usize>(t.material)]
								   : standard;
					}

					const NkStudioTexture *TextureOf(int32 index) const {
						if (index < 0 || index >= static_cast<int32>(scene->textures.Size())) {
							return nullptr;
						}
						const NkStudioTexture &t = scene->textures[static_cast<usize>(index)];
						return t.levels.Empty() ? nullptr : &t;
					}
			};

			/// L'opacité de la matière en un point du triangle.
			float32 OpacityAt(const Drawing &d, const NkStudioTriangle &t, const NkStudioMaterial &m,
							  const float32 (&b)[3]) {
				float32 alpha = m.color.w;
				float32 u = 0.f;
				float32 v = 0.f;
				float32 tint = 0.f;
				for (int32 k = 0; k < 3; ++k) {
					const NkStudioVertex &s = d.scene->vertices[t.corner[k]];
					u += b[k] * s.uv.x;
					v += b[k] * s.uv.y;
					tint += b[k] * s.color.w;
				}
				alpha *= tint;
				if (const NkStudioTexture *map = d.TextureOf(m.colorMap)) {
					alpha *= Sample(*map, u, v, 1.f, false).a;
				}
				return alpha;
			}

			/// Place les sommets devant la caméra et cadre le modèle entier. Faux : rien de visible.
			bool Place(Drawing &d, const NkStudioView &view) {
				const NkVector<NkStudioVertex> &vertices = d.scene->vertices;
				Vec low{1e30f, 1e30f, 1e30f};
				Vec high{-1e30f, -1e30f, -1e30f};
				usize used = 0u;
				for (usize i = 0; i < d.scene->triangles.Size(); ++i) {
					for (int32 k = 0; k < 3; ++k) {
						const uint32 c = d.scene->triangles[i].corner[k];
						if (c >= vertices.Size()) {
							return false;
						}
						const Vec p{vertices[c].position.x, vertices[c].position.y, vertices[c].position.z};
						if (!IsFinite(p)) {
							return false;
						}
						low = {Min(low.x, p.x), Min(low.y, p.y), Min(low.z, p.z)};
						high = {Max(high.x, p.x), Max(high.y, p.y), Max(high.z, p.z)};
						++used;
					}
				}
				const Vec size = high - low;
				d.radius = 0.5f * math::NkSqrt(Dot(size, size));
				if (used == 0u || !(d.radius > 1e-12f)) {
					return false;
				}
				const float32 wide = Max(size.x, size.z);
				float32 height = view.height;
				if (view.raiseOnFlat && size.y < wide * 0.3f) {
					// Plus le modèle est plat, plus la caméra monte : 20 degrés à 30 %, 48 à plat.
					height += (48.f - height) * (1.f - size.y / (wide * 0.3f));
				}
				const float32 turn = view.turn * kPi / 180.f;
				const float32 pitch = height * kPi / 180.f;
				const Vec toEye{math::NkSin(turn) * math::NkCos(pitch), math::NkSin(pitch),
								math::NkCos(turn) * math::NkCos(pitch)};
				const Vec right{math::NkCos(turn), 0.f, -math::NkSin(turn)};
				const Vec above = Cross(toEye, right);
				const Vec middle = (low + high) * 0.5f;
				d.eye = d.radius * kDistance;
				d.up = {right.y, above.y, toEye.y};
				d.ground = low.y - middle.y;
				d.seen.Resize(vertices.Size());
				for (usize i = 0; i < vertices.Size(); ++i) {
					const Vec p = Vec{vertices[i].position.x, vertices[i].position.y, vertices[i].position.z} - middle;
					const Vec n{vertices[i].normal.x, vertices[i].normal.y, vertices[i].normal.z};
					d.seen[i].place = {Dot(p, right), Dot(p, above), Dot(p, toEye)};
					d.seen[i].normal = {Dot(n, right), Dot(n, above), Dot(n, toEye)};
				}
				float32 x0 = 1e30f;
				float32 x1 = -1e30f;
				float32 y0 = 1e30f;
				float32 y1 = -1e30f;
				for (usize i = 0; i < d.scene->triangles.Size(); ++i) {
					for (int32 k = 0; k < 3; ++k) {
						Seen &s = d.seen[d.scene->triangles[i].corner[k]];
						s.closeness = 1.f / (d.eye - s.place.z);
						s.px = s.place.x * s.closeness;
						s.py = s.place.y * s.closeness;
						x0 = Min(x0, s.px);
						x1 = Max(x1, s.px);
						y0 = Min(y0, s.py);
						y1 = Max(y1, s.py);
					}
				}
				const float32 span = Max(x1 - x0, y1 - y0);
				if (!(span > 1e-12f)) {
					return false;
				}
				const float32 fill = NkThumbnailMutation("cadrage") ? view.fill * 1.5f : view.fill;
				d.scale = fill * static_cast<float32>(d.side) / span;
				d.middleX = (x0 + x1) * 0.5f;
				d.middleY = (y0 + y1) * 0.5f;
				const float32 half = static_cast<float32>(d.side) * 0.5f;
				for (usize i = 0; i < d.seen.Size(); ++i) {
					Seen &s = d.seen[i];
					s.px = half + (s.px - d.middleX) * d.scale;
					s.py = half - (s.py - d.middleY) * d.scale;
				}
				return true;
			}

			/// Garde en chaque point le triangle le plus proche, et à part le plus proche des transparents.
			bool Cover(Drawing &d) {
				const usize count = static_cast<usize>(d.side) * static_cast<usize>(d.side);
				d.closeness.Resize(count, 0.f);
				d.triangle.Resize(count, -1);
				d.nearGlass.Resize(count, 0.f);
				d.glass.Resize(count, -1);
				for (usize i = 0; i < d.scene->triangles.Size(); ++i) {
					if ((i & 4095u) == 0u && d.Stopped()) {
						return false;
					}
					const NkStudioTriangle &t = d.scene->triangles[i];
					const NkStudioMaterial &m = d.MaterialOf(t);
					const Seen *s[3] = {&d.seen[t.corner[0]], &d.seen[t.corner[1]], &d.seen[t.corner[2]]};
					const float32 ax[3] = {s[0]->px, s[1]->px, s[2]->px};
					const float32 ay[3] = {s[0]->py, s[1]->py, s[2]->py};
					int32 box[4];
					if (!Bounds(ax, ay, d.side, box)) {
						continue;
					}
					const bool isPlain = m.alpha == NkStudioAlpha::NK_StudioAlpha_Opaque;
					for (int32 y = box[1]; y <= box[3]; ++y) {
						for (int32 x = box[0]; x <= box[2]; ++x) {
							float32 w[3];
							if (!Parts(ax, ay, static_cast<float32>(x) + 0.5f, static_cast<float32>(y) + 0.5f, w)) {
								continue;
							}
							const float32 closeness =
								w[0] * s[0]->closeness + w[1] * s[1]->closeness + w[2] * s[2]->closeness;
							const usize at = static_cast<usize>(y) * static_cast<usize>(d.side) + static_cast<usize>(x);
							if (closeness <= d.closeness[at]) {
								continue;
							}
							bool isGlass = false;
							if (!isPlain) {
								const float32 b[3] = {w[0] * s[0]->closeness / closeness,
													  w[1] * s[1]->closeness / closeness,
													  w[2] * s[2]->closeness / closeness};
								const float32 alpha = OpacityAt(d, t, m, b);
								if (m.alpha == NkStudioAlpha::NK_StudioAlpha_Mask ? alpha < m.alphaCutoff
																				  : alpha < 0.02f) {
									continue;
								}
								isGlass = m.alpha == NkStudioAlpha::NK_StudioAlpha_Blend && alpha < 0.98f;
							}
							if (!isGlass) {
								d.closeness[at] = closeness;
								d.triangle[at] = static_cast<int32>(i);
							} else if (closeness > d.nearGlass[at]) {
								d.nearGlass[at] = closeness;
								d.glass[at] = static_cast<int32>(i);
							}
						}
					}
				}
				return true;
			}

			/// La carte d'ombre : la scène vue de la lampe, sans perspective.
			bool CastShadow(Drawing &d) {
				d.lamp = Unit({-0.55f, 0.65f, 0.60f});
				d.lampX = Unit(Cross({0.f, 1.f, 0.f}, d.lamp));
				d.lampY = Cross(d.lamp, d.lampX);
				d.shadow.Resize(static_cast<usize>(kShadowSide) * static_cast<usize>(kShadowSide), -1e30f);
				const float32 half = static_cast<float32>(kShadowSide) * 0.5f;
				const float32 scale = half * 0.98f / d.radius;
				for (usize i = 0; i < d.scene->triangles.Size(); ++i) {
					if ((i & 4095u) == 0u && d.Stopped()) {
						return false;
					}
					const NkStudioTriangle &t = d.scene->triangles[i];
					const NkStudioMaterial &m = d.MaterialOf(t);
					if (m.alpha == NkStudioAlpha::NK_StudioAlpha_Blend && m.color.w < 0.5f) {
						continue; // une vitre laisse passer la lumière
					}
					float32 ax[3];
					float32 ay[3];
					float32 depth[3];
					for (int32 k = 0; k < 3; ++k) {
						const Vec p = d.seen[t.corner[k]].place;
						ax[k] = half + Dot(p, d.lampX) * scale;
						ay[k] = half + Dot(p, d.lampY) * scale;
						depth[k] = Dot(p, d.lamp);
					}
					int32 box[4];
					if (!Bounds(ax, ay, kShadowSide, box)) {
						continue;
					}
					for (int32 y = box[1]; y <= box[3]; ++y) {
						for (int32 x = box[0]; x <= box[2]; ++x) {
							float32 w[3];
							if (!Parts(ax, ay, static_cast<float32>(x) + 0.5f, static_cast<float32>(y) + 0.5f, w)) {
								continue;
							}
							if (m.alpha != NkStudioAlpha::NK_StudioAlpha_Opaque && OpacityAt(d, t, m, w) < 0.5f) {
								continue;
							}
							float32 &kept = d.shadow[static_cast<usize>(y) * static_cast<usize>(kShadowSide) +
													 static_cast<usize>(x)];
							kept = Max(kept, w[0] * depth[0] + w[1] * depth[1] + w[2] * depth[2]);
						}
					}
				}
				return true;
			}

			/// La part de lampe cachée au point `p`, adoucie sur (2 x reach + 1) points de côté espacés de `step`.
			float32 Hidden(const Drawing &d, Vec p, float32 bias, int32 reach, int32 step) {
				const float32 half = static_cast<float32>(kShadowSide) * 0.5f;
				const float32 scale = half * 0.98f / d.radius;
				const int32 x = static_cast<int32>(math::NkFloor(half + Dot(p, d.lampX) * scale));
				const int32 y = static_cast<int32>(math::NkFloor(half + Dot(p, d.lampY) * scale));
				const float32 depth = Dot(p, d.lamp) + bias;
				int32 hidden = 0;
				int32 total = 0;
				for (int32 j = -reach; j <= reach; ++j) {
					for (int32 i = -reach; i <= reach; ++i) {
						const int32 sx = x + i * step;
						const int32 sy = y + j * step;
						++total;
						if (sx >= 0 && sy >= 0 && sx < kShadowSide && sy < kShadowSide &&
							d.shadow[static_cast<usize>(sy) * static_cast<usize>(kShadowSide) +
									 static_cast<usize>(sx)] > depth) {
							++hidden;
						}
					}
				}
				return static_cast<float32>(hidden) / static_cast<float32>(total);
			}

			/// La couleur d'un triangle en un point de l'image, prête pour l'écran, et son opacité.
			Texel Light(const Drawing &d, int32 index, float32 x, float32 y) {
				const NkStudioTriangle &t = d.scene->triangles[static_cast<usize>(index)];
				const NkStudioMaterial &m = d.MaterialOf(t);
				const Seen *s[3] = {&d.seen[t.corner[0]], &d.seen[t.corner[1]], &d.seen[t.corner[2]]};
				const NkStudioVertex *v[3] = {&d.scene->vertices[t.corner[0]], &d.scene->vertices[t.corner[1]],
											  &d.scene->vertices[t.corner[2]]};
				const float32 ax[3] = {s[0]->px, s[1]->px, s[2]->px};
				const float32 ay[3] = {s[0]->py, s[1]->py, s[2]->py};
				float32 w[3] = {1.f, 0.f, 0.f};
				(void)Parts(ax, ay, x, y, w);
				const float32 closeness = w[0] * s[0]->closeness + w[1] * s[1]->closeness + w[2] * s[2]->closeness;
				Vec place;
				Vec normal;
				float32 uv[2] = {0.f, 0.f};
				Texel tint{0.f, 0.f, 0.f, 0.f};
				for (int32 k = 0; k < 3; ++k) {
					const float32 b = w[k] * s[k]->closeness / closeness;
					place = place + s[k]->place * b;
					normal = normal + s[k]->normal * b;
					uv[0] += b * v[k]->uv.x;
					uv[1] += b * v[k]->uv.y;
					tint.r += b * v[k]->color.x;
					tint.g += b * v[k]->color.y;
					tint.b += b * v[k]->color.z;
					tint.a += b * v[k]->color.w;
				}
				const Vec eye = Unit(Vec{0.f, 0.f, d.eye} - place);
				const Vec e1 = s[1]->place - s[0]->place;
				const Vec e2 = s[2]->place - s[0]->place;
				Vec flat = Unit(Cross(e1, e2));
				if (Dot(flat, eye) < 0.f) {
					flat = flat * -1.f;
				}
				// Une face vue de dos s'éclaire comme celle de devant ; un fichier sans normale prend celle du plan.
				Vec n = Dot(normal, normal) > 1e-12f ? Unit(normal) : flat;
				if (Dot(n, flat) < 0.f) {
					n = n * -1.f;
				}
				const Vec smooth = n;

				// Le niveau des cartes : combien de leurs points tombent dans un point de l'image.
				const float32 du1 = v[1]->uv.x - v[0]->uv.x;
				const float32 dv1 = v[1]->uv.y - v[0]->uv.y;
				const float32 du2 = v[2]->uv.x - v[0]->uv.x;
				const float32 dv2 = v[2]->uv.y - v[0]->uv.y;
				const float32 uvArea = du1 * dv2 - du2 * dv1;
				const float32 area = Abs((ax[1] - ax[0]) * (ay[2] - ay[0]) - (ax[2] - ax[0]) * (ay[1] - ay[0]));
				const auto read = [&](const NkStudioTexture &map, bool isColor) {
					// Le niveau dont un point couvre un point de l'image.
					float32 ratio = Abs(uvArea) * static_cast<float32>(map.width) * static_cast<float32>(map.height) /
									(area + 1e-9f);
					float32 level = 0.f;
					while (ratio > 2.f && level < 12.f) {
						ratio *= 0.25f;
						level += 1.f;
					}
					return Sample(map, uv[0], uv[1], level, isColor);
				};

				Texel base{m.color.x * tint.r, m.color.y * tint.g, m.color.z * tint.b, m.color.w * tint.a};
				if (const NkStudioTexture *map = d.TextureOf(m.colorMap)) {
					const Texel c = read(*map, true);
					base = {base.r * c.r, base.g * c.g, base.b * c.b, base.a * c.a};
				}
				float32 rough = m.roughness;
				float32 metal = m.metallic;
				if (const NkStudioTexture *map = d.TextureOf(m.roughMetalMap)) {
					const Texel c = read(*map, false);
					rough *= c.g;
					metal *= c.b;
				}
				rough = Max(Saturate(rough), 0.045f);
				metal = Saturate(metal);
				float32 open = 1.f;
				if (const NkStudioTexture *map = d.TextureOf(m.occlusionMap)) {
					open = read(*map, false).r;
				}
				const NkStudioTexture *relief = d.TextureOf(m.normalMap);
				if (relief != nullptr && Abs(uvArea) > 1e-14f) {
					const Texel c = read(*relief, false);
					const Vec along = (e1 * dv2 - e2 * dv1) * (1.f / uvArea);
					const Vec down = (e2 * du1 - e1 * du2) * (1.f / uvArea);
					const Vec tangent = Unit(along - n * Dot(along, n));
					const Vec rise = Unit(down - n * Dot(down, n)) * -1.f; // la carte descend, le relief monte
					n = Unit(tangent * ((c.r * 2.f - 1.f) * m.normalScale) +
							 rise * ((c.g * 2.f - 1.f) * m.normalScale) + n * Max(c.b * 2.f - 1.f, 0.05f));
				}

				// GGX et Fresnel, les formules et les dosages de NkTexPreview.
				const float32 nl = Saturate(Dot(n, d.lamp));
				const float32 nv = Saturate(Dot(n, eye)) + 1e-4f;
				const Vec middle = Unit(d.lamp + eye);
				const float32 nh = Saturate(Dot(n, middle));
				const float32 vh = Saturate(Dot(eye, middle));
				const float32 al = rough * rough;
				const float32 a2 = al * al;
				const float32 q = nh * nh * (a2 - 1.f) + 1.f;
				const float32 spread = a2 / (kPi * q * q + 1e-7f);
				const float32 kg = al * 0.5f;
				const float32 mask = 1.f / ((nl * (1.f - kg) + kg) * (nv * (1.f - kg) + kg) * 4.f + 1e-5f);
				const Vec mirror = n * (2.f * Dot(n, eye)) - eye;
				const float32 ambient = Room(n, 1.f);
				const float32 shine = Room(mirror, rough);
				float32 lit = 1.f;
				if (Dot(smooth, d.lamp) > 0.f) {
					lit = 1.f - Hidden(d, place + smooth * (d.radius * 0.02f), d.radius * 0.012f, 1, 1);
				}
				Vec glow{m.emission.x, m.emission.y, m.emission.z};
				if (const NkStudioTexture *map = d.TextureOf(m.emissionMap)) {
					const Texel c = read(*map, true);
					glow = {glow.x * c.r, glow.y * c.g, glow.z * c.b};
				}
				const float32 color[3] = {base.r, base.g, base.b};
				const float32 emitted[3] = {glow.x, glow.y, glow.z};
				float32 out[3];
				for (int32 k = 0; k < 3; ++k) {
					const float32 f0 = 0.04f * (1.f - metal) + color[k] * metal;
					const float32 direct = f0 + (1.f - f0) * Fifth(1.f - vh);
					const float32 around = f0 + (Max(1.f - rough, f0) - f0) * Fifth(1.f - nv);
					const float32 diffuse = color[k] * (1.f - metal);
					const float32 light = diffuse * (nl * lit * 1.15f + ambient * open) +
										  spread * mask * direct * nl * lit * 2.6f + around * shine * open * 1.4f +
										  emitted[k];
					out[k] = NkStudioToSrgb(Shoulder(light * kExposure));
				}
				const bool isGlass = m.alpha == NkStudioAlpha::NK_StudioAlpha_Blend;
				return {out[0], out[1], out[2], isGlass ? Saturate(base.a) : 1.f};
			}

			/// L'ombre au sol en un point sans modèle : 0 rien, 1 le plus noir.
			float32 GroundAt(const Drawing &d, float32 x, float32 y) {
				const float32 half = static_cast<float32>(d.side) * 0.5f;
				const float32 sx = (x - half) / d.scale + d.middleX;
				const float32 sy = (half - y) / d.scale + d.middleY;
				const float32 slope = d.up.x * sx + d.up.y * sy - d.up.z;
				if (slope > -1e-6f) {
					return 0.f; // au-dessus de l'horizon
				}
				const float32 away = (d.ground - d.up.z * d.eye) / slope;
				const Vec place{sx * away, sy * away, d.eye - away};
				const float32 hidden = Hidden(d, place, d.radius * 0.01f, 4, 3);
				// L'ombre s'éteint avant le bord de l'image.
				const float32 edge =
					Min(Min(x, y), Min(static_cast<float32>(d.side) - x, static_cast<float32>(d.side) - y));
				return hidden * Saturate(edge / (static_cast<float32>(d.side) * 0.08f));
			}

		} // namespace

		bool NkThumbnailMutation(const char *name) noexcept {
			const char *value = env::GetEnvVar("NK_VIGNETTES_MUTATION");
			return value != nullptr && NkString(value) == NkString(name);
		}

		float32 NkStudioToSrgb(float32 linear) noexcept {
			const float32 v = Saturate(linear);
			return v <= 0.0031308f ? 12.92f * v : 1.055f * math::NkPow(v, 1.f / 2.4f) - 0.055f;
		}

		bool NkStudioTexture::Set(const uint8 *rgba, int32 sourceWidth, int32 sourceHeight, int32 stride) {
			pixels.Clear();
			levels.Clear();
			width = 0;
			height = 0;
			if (rgba == nullptr || sourceWidth <= 0 || sourceHeight <= 0) {
				return false;
			}
			const int32 side = sourceWidth > sourceHeight ? sourceWidth : sourceHeight;
			const int32 kept = side > NK_STUDIO_TEXTURE_SIDE ? NK_STUDIO_TEXTURE_SIDE : side;
			const auto reduced = [&](int32 v) {
				// La même réduction pour les deux côtés ; jamais zéro.
				const int32 r = static_cast<int32>(static_cast<int64>(v) * kept / side);
				return r > 0 ? r : 1;
			};
			width = reduced(sourceWidth);
			height = reduced(sourceHeight);
			usize total = 0u;
			for (int32 w = width, h = height;; w = w > 1 ? w / 2 : 1, h = h > 1 ? h / 2 : 1) {
				levels.PushBack(total);
				total += static_cast<usize>(w) * static_cast<usize>(h) * 4u;
				if (w == 1 && h == 1) {
					break;
				}
			}
			pixels.Resize(total);
			// Le premier niveau : la moyenne des points de l'image sous chacun des siens.
			for (int32 y = 0; y < height; ++y) {
				const int32 y0 = static_cast<int32>(static_cast<int64>(y) * sourceHeight / height);
				int32 y1 = static_cast<int32>(static_cast<int64>(y + 1) * sourceHeight / height);
				y1 = y1 > y0 ? y1 : y0 + 1;
				for (int32 x = 0; x < width; ++x) {
					const int32 x0 = static_cast<int32>(static_cast<int64>(x) * sourceWidth / width);
					int32 x1 = static_cast<int32>(static_cast<int64>(x + 1) * sourceWidth / width);
					x1 = x1 > x0 ? x1 : x0 + 1;
					uint64 sum[4] = {0u, 0u, 0u, 0u};
					for (int32 j = y0; j < y1; ++j) {
						const uint8 *p =
							rgba + static_cast<usize>(j) * static_cast<usize>(stride) + static_cast<usize>(x0) * 4u;
						for (int32 i = x0; i < x1; ++i, p += 4) {
							for (int32 k = 0; k < 4; ++k) {
								sum[k] += p[k];
							}
						}
					}
					const uint64 count = static_cast<uint64>(x1 - x0) * static_cast<uint64>(y1 - y0);
					uint8 *o = pixels.Data() +
							   (static_cast<usize>(y) * static_cast<usize>(width) + static_cast<usize>(x)) * 4u;
					for (int32 k = 0; k < 4; ++k) {
						o[k] = static_cast<uint8>((sum[k] + count / 2u) / count);
					}
				}
			}
			int32 w = width;
			int32 h = height;
			for (usize level = 1; level < levels.Size(); ++level) {
				const int32 nw = w > 1 ? w / 2 : 1;
				const int32 nh = h > 1 ? h / 2 : 1;
				const uint8 *from = pixels.Data() + levels[level - 1u];
				uint8 *to = pixels.Data() + levels[level];
				for (int32 y = 0; y < nh; ++y) {
					const int32 ya = y * 2 < h ? y * 2 : h - 1;
					const int32 yb = ya + 1 < h ? ya + 1 : ya;
					for (int32 x = 0; x < nw; ++x) {
						const int32 xa = x * 2 < w ? x * 2 : w - 1;
						const int32 xb = xa + 1 < w ? xa + 1 : xa;
						for (int32 k = 0; k < 4; ++k) {
							const int32 sum = from[(ya * w + xa) * 4 + k] + from[(ya * w + xb) * 4 + k] +
											  from[(yb * w + xa) * 4 + k] + from[(yb * w + xb) * 4 + k];
							to[(y * nw + x) * 4 + k] = static_cast<uint8>((sum + 2) / 4);
						}
					}
				}
				w = nw;
				h = nh;
			}
			return true;
		}

		void NkStudioAddSphere(NkStudioScene &scene, int32 material) {
			constexpr int32 kRows = 64;
			constexpr int32 kColumns = 128;
			const uint32 first = static_cast<uint32>(scene.vertices.Size());
			for (int32 j = 0; j <= kRows; ++j) {
				const float32 v = static_cast<float32>(j) / static_cast<float32>(kRows);
				const float32 down = v * kPi;
				for (int32 i = 0; i <= kColumns; ++i) {
					const float32 u = static_cast<float32>(i) / static_cast<float32>(kColumns);
					const float32 round = u * 2.f * kPi;
					NkStudioVertex s;
					s.position = math::NkVec3f{math::NkSin(down) * math::NkSin(round), math::NkCos(down),
											   math::NkSin(down) * math::NkCos(round)};
					s.normal = s.position;
					s.uv = math::NkVec2f{u * 4.f, v * 2.f};
					scene.vertices.PushBack(s);
				}
			}
			for (int32 j = 0; j < kRows; ++j) {
				for (int32 i = 0; i < kColumns; ++i) {
					const uint32 a = first + static_cast<uint32>(j * (kColumns + 1) + i);
					const uint32 b = a + static_cast<uint32>(kColumns + 1);
					NkStudioTriangle t;
					t.material = material;
					t.corner[0] = a;
					t.corner[1] = b;
					t.corner[2] = b + 1u;
					scene.triangles.PushBack(t);
					t.corner[1] = b + 1u;
					t.corner[2] = a + 1u;
					scene.triangles.PushBack(t);
				}
			}
		}

		bool NkStudioDraw(const NkStudioScene &scene, const NkStudioView &view, const NkAtomicBool *stop,
						  NkVector<uint8> &rgba) {
			rgba.Clear();
			if (view.size < 8 || view.size > 2048 || scene.triangles.Empty()) {
				return false;
			}
			Drawing d;
			d.scene = &scene;
			d.stop = stop;
			d.side = view.size * kOver;
			d.isPlain = NkThumbnailMutation("matiere");
			if (!Place(d, view) || !Cover(d) || !CastShadow(d)) {
				return false;
			}
			rgba.Resize(static_cast<usize>(view.size) * static_cast<usize>(view.size) * 4u);
			for (int32 y = 0; y < view.size; ++y) {
				if (d.Stopped()) {
					return false;
				}
				for (int32 x = 0; x < view.size; ++x) {
					float32 sum[4] = {0.f, 0.f, 0.f, 0.f};
					for (int32 e = 0; e < kOver * kOver; ++e) {
						const int32 sx = x * kOver + e % kOver;
						const int32 sy = y * kOver + e / kOver;
						const usize at = static_cast<usize>(sy) * static_cast<usize>(d.side) + static_cast<usize>(sx);
						const float32 cx = static_cast<float32>(sx) + 0.5f;
						const float32 cy = static_cast<float32>(sy) + 0.5f;
						Texel c{0.f, 0.f, 0.f, 0.f}; // la couleur est déjà multipliée par l'opacité
						if (d.triangle[at] >= 0) {
							c = Light(d, d.triangle[at], cx, cy);
						} else if (view.groundShadow) {
							c.a = GroundAt(d, cx, cy) * kGroundDark;
						}
						if (d.glass[at] >= 0 && d.nearGlass[at] > d.closeness[at]) {
							const Texel g = Light(d, d.glass[at], cx, cy);
							const float32 rest = 1.f - g.a;
							c = {g.r * g.a + c.r * rest, g.g * g.a + c.g * rest, g.b * g.a + c.b * rest,
								 g.a + c.a * rest};
						}
						sum[0] += c.r;
						sum[1] += c.g;
						sum[2] += c.b;
						sum[3] += c.a;
					}
					uint8 *o = rgba.Data() +
							   (static_cast<usize>(y) * static_cast<usize>(view.size) + static_cast<usize>(x)) * 4u;
					const float32 alpha = sum[3] / static_cast<float32>(kOver * kOver);
					for (int32 k = 0; k < 3; ++k) {
						o[k] = sum[3] > 1e-5f ? static_cast<uint8>(Saturate(sum[k] / sum[3]) * 255.f + 0.5f) : uint8(0);
					}
					o[3] = static_cast<uint8>(Saturate(alpha) * 255.f + 0.5f);
				}
			}
			return true;
		}

	} // namespace thumbnails
} // namespace nkentseu
