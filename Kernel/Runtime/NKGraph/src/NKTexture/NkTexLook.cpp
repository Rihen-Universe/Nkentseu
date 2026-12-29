// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexLook.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Regarder une matiere : ses mesures, ses mots, son image (voir NkTexLook.h).

#include "NKTexture/NkTexLook.h"

#include "NKContainers/String/Encoding/NkBase64.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKImage/Core/NkImage.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace textures {

		namespace {
			constexpr int32 kSide = 128; ///< les mesures de motif et de couleur se font a cette taille

			struct Lab {
					float32 l = 0.f, a = 0.f, b = 0.f;
			};

			Lab ToLab(const float32 c[3]) {
				const float32 r = c[0] < 0.f ? 0.f : c[0], v = c[1] < 0.f ? 0.f : c[1], b = c[2] < 0.f ? 0.f : c[2];
				const float32 x = (0.4124f * r + 0.3576f * v + 0.1805f * b) / 0.9505f;
				const float32 y = 0.2126f * r + 0.7152f * v + 0.0722f * b;
				const float32 z = (0.0193f * r + 0.1192f * v + 0.9505f * b) / 1.089f;
				auto F = [](float32 t) {
					// La courbe de CIE Lab (racine cubique, linéaire près du noir).
					return t > 0.008856f ? math::NkCbrt(t) : 7.787f * t + 16.f / 116.f;
				};
				const float32 fx = F(x), fy = F(y), fz = F(z);
				return {116.f * fy - 16.f, 500.f * (fx - fy), 200.f * (fy - fz)};
			}

			float32 Diff(const Lab &p, const Lab &q) {
				const float32 d = p.l - q.l, e = p.a - q.a, f = p.b - q.b;
				return math::NkSqrt(d * d + e * e + f * f);
			}

			/// L'image ramenee a kCote x kCote, en moyennant : un canal (gris) ou trois.
			void Reduce(const NkTexImage &im, NkVector<float32> &out, int32 channels) {
				out.Resize((usize)(kSide * kSide * channels), 0.f);
				for (int32 y = 0; y < kSide; ++y)
					for (int32 x = 0; x < kSide; ++x) {
						const int32 x0 = x * im.w / kSide, y0 = y * im.h / kSide;
						int32 x1 = (x + 1) * im.w / kSide, y1 = (y + 1) * im.h / kSide;
						x1 = x1 > x0 ? x1 : x0 + 1;
						y1 = y1 > y0 ? y1 : y0 + 1;
						for (int32 k = 0; k < channels; ++k) {
							float32 s = 0.f;
							for (int32 j = y0; j < y1; ++j)
								for (int32 i = x0; i < x1; ++i)
									s += channels == 1 ? im.Gray(i, j) : im.Channel(i, j, k);
							out[(usize)((y * kSide + x) * channels + k)] = s / (float32)((x1 - x0) * (y1 - y0));
						}
					}
			}

			/// L'autocorrelation le long d'un axe : le premier vrai sommet apres la descente donne le pas du motif ;
			/// `grain` : le decalage ou l'image ne se ressemble plus qu'a moitie.
			int32 Step(const NkVector<float32> &v, bool vertical, float32 &grain) {
				float64 avg = 0.0, var = 0.0;
				for (usize i = 0; i < v.Size(); ++i)
					avg += v[i];
				avg /= (float64)v.Size();
				for (usize i = 0; i < v.Size(); ++i)
					var += ((float64)v[i] - avg) * ((float64)v[i] - avg);
				grain = 0.f;
				if (var < 1e-9)
					return 0;
				float32 r[kSide / 2 + 2] = {};
				for (int32 d = 0; d <= kSide / 2 + 1; ++d) {
					float64 s = 0.0;
					for (int32 y = 0; y < kSide; ++y)
						for (int32 x = 0; x < kSide; ++x) {
							const int32 x2 = vertical ? x : (x + d) % kSide, y2 = vertical ? (y + d) % kSide : y;
							s += ((float64)v[(usize)(y * kSide + x)] - avg) *
								 ((float64)v[(usize)(y2 * kSide + x2)] - avg);
						}
					r[d] = (float32)(s / var);
				}
				int32 bottom = 0;
				for (int32 d = 1; d <= kSide / 2 && !bottom; ++d) {
					if (grain == 0.f && r[d] < 0.5f)
						grain = (float32)(2 * d) / (float32)kSide;
					if (r[d] > r[d - 1] && r[d - 1] < 0.6f) // la descente est finie
						bottom = d;
				}
				if (grain == 0.f)
					grain = 1.f;
				if (!bottom)
					return 0;
				float32 top = 0.f;
				for (int32 d = bottom; d <= kSide / 2; ++d)
					top = r[d] > top ? r[d] : top;
				if (top < 0.3f || top - r[bottom - 1] < 0.15f)
					return 0;
				for (int32 d = bottom; d <= kSide / 2; ++d) // le PREMIER sommet presque aussi haut que le meilleur
					if (r[d] > 0.85f * top && r[d] >= r[d - 1] && r[d] >= r[d + 1])
						return (int32)((float32)kSide / (float32)d + 0.5f);
				return 0;
			}

			void Sentence(NkString &o, const char *format, ...) {
				char b[320];
				va_list a;
				va_start(a, format);
				NkVsnprintf(b, sizeof(b), format, a);
				va_end(a);
				o.Append(b);
			}

			const char *Brightness(float32 l) {
				return l < 14.f	  ? "très sombre"
					   : l < 34.f ? "sombre"
					   : l < 60.f ? "moyenne"
					   : l < 80.f ? "claire"
								  : "très claire";
			}

			const char *Surface(float32 r) {
				return r < 0.2f	  ? "très brillante"
					   : r < 0.4f ? "brillante"
					   : r < 0.6f ? "satinée"
					   : r < 0.8f ? "plutôt mate"
								  : "mate";
			}

			const char *Relief(float32 p) {
				return p < 0.015f ? "plat" : p < 0.07f ? "léger" : p < 0.2f ? "net" : "fort";
			}
		} // namespace

		NkString NkTexColorName(const float32 lin[3]) {
			// les valeurs sont celles des commandes (NkTexReadColor) : un mot dit ici se relit tel quel
			static const char *const kNames[][2] = {{"noir", "noir"},
													{"blanc", "blanc"},
													{"gris", "gris"},
													{"gris_clair", "gris clair"},
													{"gris_fonce", "gris foncé"},
													{"rouge", "rouge"},
													{"rouge_fonce", "rouge foncé"},
													{"bordeaux", "bordeaux"},
													{"brique", "rouge brique"},
													{"rose", "rose"},
													{"orange", "orange"},
													{"rouille", "rouille"},
													{"jaune", "jaune"},
													{"ocre", "ocre"},
													{"beige", "beige"},
													{"creme", "crème"},
													{"brun", "brun"},
													{"brun_fonce", "brun foncé"},
													{"brun_clair", "brun clair"},
													{"vert", "vert"},
													{"vert_fonce", "vert foncé"},
													{"vert_clair", "vert clair"},
													{"olive", "vert olive"},
													{"turquoise", "turquoise"},
													{"bleu", "bleu"},
													{"bleu_clair", "bleu clair"},
													{"bleu_nuit", "bleu nuit"},
													{"bleu_canard", "bleu canard"},
													{"violet", "violet"},
													{"mauve", "mauve"},
													{"aubergine", "aubergine"},
													{"taupe", "taupe"},
													{"saumon", "saumon"}};
			const Lab p = ToLab(lin);
			float32 better = 1e9f;
			const char *name = "gris";
			for (const auto &k : kNames) {
				float32 c[3];
				if (!NkTexReadColor(k[0], c))
					continue;
				const float32 d = Diff(p, ToLab(c));
				if (d < better) {
					better = d;
					name = k[1];
				}
			}
			return NkString(name);
		}

		void NkTexMeasure(const NkTexMaps &c, NkTexMeasures &m) {
			m = NkTexMeasures();
			if (!c.color.Valid())
				return;
			NkVector<float32> rgb, l, h;
			Reduce(c.color, rgb, 3);
			const int32 n = kSide * kSide;
			NkVector<Lab> lab;
			lab.Resize((usize)n);
			l.Resize((usize)n, 0.f);
			float64 s = 0.0, s2 = 0.0, average[3] = {};
			for (int32 i = 0; i < n; ++i) {
				lab[(usize)i] = ToLab(&rgb[(usize)i * 3u]);
				l[(usize)i] = lab[(usize)i].l;
				s += l[(usize)i];
				s2 += (float64)l[(usize)i] * (float64)l[(usize)i];
				for (int32 k = 0; k < 3; ++k)
					average[k] += rgb[(usize)(i * 3 + k)];
			}
			m.brightness = (float32)(s / n);
			const float64 v = s2 / n - (s / n) * (s / n);
			m.contrast = (float32)math::NkSqrt(v > 0.0 ? v : 0.0);
			for (int32 k = 0; k < 3; ++k)
				m.average[k] = (float32)(average[k] / n);

			// Les dominantes : quatre groupes, partis de clartes reparties ; toujours les memes pour la meme image.
			constexpr int32 K = 4;
			Lab center[K];
			float32 mn = 1e9f, mx = -1e9f;
			for (int32 i = 0; i < n; ++i) {
				mn = l[(usize)i] < mn ? l[(usize)i] : mn;
				mx = l[(usize)i] > mx ? l[(usize)i] : mx;
			}
			for (int32 k = 0; k < K; ++k) {
				const float32 wanted = mn + (mx - mn) * ((float32)k + 0.5f) / (float32)K;
				float32 better = 1e9f;
				for (int32 i = 0; i < n; i += 3)
					if (math::NkAbs(l[(usize)i] - wanted) < better) {
						better = math::NkAbs(l[(usize)i] - wanted);
						center[k] = lab[(usize)i];
					}
			}
			float64 sum[K][3] = {};
			int32 count[K] = {};
			for (int32 turn = 0; turn < 8; ++turn) {
				float64 sl[K][3] = {};
				for (int32 k = 0; k < K; ++k) {
					count[k] = 0;
					sum[k][0] = sum[k][1] = sum[k][2] = 0.0;
				}
				for (int32 i = 0; i < n; ++i) {
					int32 q = 0;
					float32 better = 1e9f;
					for (int32 k = 0; k < K; ++k) {
						const float32 d = Diff(lab[(usize)i], center[k]);
						if (d < better) {
							better = d;
							q = k;
						}
					}
					++count[q];
					sl[q][0] += lab[(usize)i].l;
					sl[q][1] += lab[(usize)i].a;
					sl[q][2] += lab[(usize)i].b;
					for (int32 k = 0; k < 3; ++k)
						sum[q][k] += rgb[(usize)(i * 3 + k)];
				}
				for (int32 k = 0; k < K; ++k)
					if (count[k])
						center[k] = {(float32)(sl[k][0] / count[k]), (float32)(sl[k][1] / count[k]),
									 (float32)(sl[k][2] / count[k])};
			}
			for (int32 k = 0; k < K; ++k) // deux groupes que l'oeil confond n'en font qu'un
				for (int32 q = k + 1; q < K; ++q)
					if (count[k] && count[q] && Diff(center[k], center[q]) < 9.f) {
						for (int32 i = 0; i < 3; ++i)
							sum[k][i] += sum[q][i];
						count[k] += count[q];
						count[q] = 0;
					}
			for (int32 turn = 0; turn < K; ++turn) {
				int32 q = -1;
				for (int32 k = 0; k < K; ++k)
					if (count[k] && (q < 0 || count[k] > count[q]))
						q = k;
				if (q < 0 || (float32)count[q] < 0.03f * (float32)n)
					break;
				NkTexDominant d;
				for (int32 i = 0; i < 3; ++i)
					d.lin[i] = (float32)(sum[q][i] / count[q]);
				d.part = (float32)count[q] / (float32)n;
				m.colors.PushBack(d);
				count[q] = 0;
			}

			// La surface et le relief, sur les cartes entieres
			const int32 N = c.orm.w * c.orm.h;
			float64 r = 0.0, r2 = 0.0, me = 0.0, pe = 0.0;
			for (int32 i = 0; i < N; ++i) {
				const float32 q = c.orm.px[(usize)(i * 3 + 1)];
				r += q;
				r2 += (float64)q * (float64)q;
				me += c.orm.px[(usize)(i * 3 + 2)];
			}
			for (int32 i = 0; i < c.normal.w * c.normal.h; ++i) {
				const float32 nx = c.normal.px[(usize)(i * 3)] * 2.f - 1.f,
							  ny = c.normal.px[(usize)(i * 3 + 1)] * 2.f - 1.f;
				pe += math::NkSqrt(nx * nx + ny * ny);
			}
			if (N > 0) {
				m.roughness = (float32)(r / N);
				const float64 vr = r2 / N - (r / N) * (r / N);
				m.roughnessDiff = (float32)math::NkSqrt(vr > 0.0 ? vr : 0.0);
				m.metal = (float32)(me / N);
			}
			if (c.normal.Valid())
				m.slope = (float32)(pe / (float64)(c.normal.w * c.normal.h));

			// Le motif : sur la clarte ; sur la hauteur quand la couleur est unie
			float32 gx = 0.f, gy = 0.f;
			if (m.contrast >= 1.f) {
				m.patternsX = Step(l, false, gx);
				m.patternsY = Step(l, true, gy);
			}
			if (!m.patternsX && !m.patternsY && m.slope > 0.015f && c.height.Valid()) {
				float32 hx = 0.f, hy = 0.f;
				Reduce(c.height, h, 1);
				m.patternsX = Step(h, false, hx);
				m.patternsY = Step(h, true, hy);
				gx = gx > 0.f ? gx : hx;
				gy = gy > 0.f ? gy : hy;
			}
			m.grain = gx < gy || gy == 0.f ? gx : gy;
			m.seam = NkTexSeam(c.color);
		}

		void NkTexTellMeasures(const NkTexMeasures &m, NkString &o) {
			o.Append("Couleurs : ");
			for (usize i = 0; i < m.colors.Size(); ++i)
				Sentence(o, "%s%s %s (%d %%)", i ? ", " : "", NkTexColorName(m.colors[i].lin).CStr(),
						 NkTexWriteColor(m.colors[i].lin).CStr(), (int)(m.colors[i].part * 100.f + 0.5f));
			Sentence(o, ". Clarté %s (%d sur 100), contraste %s.", Brightness(m.brightness), (int)(m.brightness + 0.5f),
					 m.contrast < 1.5f	 ? "nul : une couleur unie"
					 : m.contrast < 5.f	 ? "faible"
					 : m.contrast < 14.f ? "moyen"
										 : "fort");
			if (m.patternsX > 1 && m.patternsY > 1)
				Sentence(o, " Motif : environ %d éléments sur la largeur, %d sur la hauteur.", (int)m.patternsX,
						 (int)m.patternsY);
			else if (m.patternsX > 1 || m.patternsY > 1)
				Sentence(o, " Motif : des bandes, environ %d sur la %s.",
						 (int)(m.patternsX > 1 ? m.patternsX : m.patternsY), m.patternsX > 1 ? "largeur" : "hauteur");
			else if (m.contrast >= 1.5f)
				Sentence(o, " Motif : sans pas régulier, des taches %s (%d %% de la largeur).",
						 m.grain < 0.04f   ? "très fines"
						 : m.grain < 0.1f  ? "fines"
						 : m.grain < 0.25f ? "moyennes"
										   : "larges",
						 (int)(m.grain * 100.f + 0.5f));
			Sentence(o, " Surface %s (rugosité %.2f%s)%s.", Surface(m.roughness), (double)m.roughness,
					 m.roughnessDiff > 0.12f ? ", très variable d'un endroit à l'autre" : "",
					 m.metal > 0.6f	  ? ", en métal"
					 : m.metal > 0.1f ? ", en partie métallique"
									  : "");
			Sentence(o, " Relief %s.%s", Relief(m.slope),
					 m.seam < 2.f ? " Pas de couture." : " ATTENTION : une couture se voit au bord de la tuile.");
		}

		float32 NkTexTellChange(const NkTexMaps &before, const NkTexMeasures &ma, const NkTexMaps &after,
								const NkTexMeasures &mp, NkString &o) {
			NkVector<float32> a, b;
			Reduce(before.color, a, 3);
			Reduce(after.color, b, 3);
			int32 change = 0;
			Lab da, db;
			const float32 n = (float32)(kSide * kSide);
			for (int32 i = 0; i < kSide * kSide; ++i) {
				const Lab p = ToLab(&a[(usize)i * 3u]), q = ToLab(&b[(usize)i * 3u]);
				change += Diff(p, q) > 4.f ? 1 : 0;
				da = {da.l + p.l / n, da.a + p.a / n, da.b + p.b / n};
				db = {db.l + q.l / n, db.a + q.a / n, db.b + q.b / n};
			}
			const float32 part = (float32)change / n;
			NkString named;
			auto Said = [&](const char *t) {
				named.Append(named.Empty() ? "" : ", ");
				named.Append(t);
			};
			const float32 dl = db.l - da.l, dA = db.a - da.a, dB = db.b - da.b;
			if (math::NkAbs(dl) > 2.f)
				Said(dl > 0.f ? (dl > 12.f ? "bien plus claire" : "plus claire")
							  : (dl < -12.f ? "bien plus sombre" : "plus sombre"));
			if (dA > 3.f)
				Said("plus rouge");
			if (dA < -3.f)
				Said("plus verte");
			if (dB > 4.f)
				Said("plus jaune, plus chaude");
			if (dB < -4.f)
				Said("plus bleue, plus froide");
			if (math::NkAbs(mp.contrast - ma.contrast) > 2.f)
				Said(mp.contrast > ma.contrast ? "plus contrastée" : "plus unie");
			if (math::NkAbs(mp.roughness - ma.roughness) > 0.03f)
				Said(mp.roughness > ma.roughness ? "plus mate" : "plus brillante");
			if (math::NkAbs(mp.metal - ma.metal) > 0.05f)
				Said(mp.metal > ma.metal ? "plus métallique" : "moins métallique");
			if (mp.slope > ma.slope * 1.15f + 0.004f)
				Said("plus de relief");
			if (ma.slope > mp.slope * 1.15f + 0.004f)
				Said("moins de relief");
			const int32 xa = ma.patternsX > ma.patternsY ? ma.patternsX : ma.patternsY,
						xb = mp.patternsX > mp.patternsY ? mp.patternsX : mp.patternsY;
			if (xa > 1 && xb > 1 && (xb * 4 > xa * 5 || xa * 4 > xb * 5))
				Said(xb > xa ? "motif plus petit" : "motif plus gros");
			if (part < 0.005f && named.Empty())
				o.Append("rien de visible n'a changé");
			else {
				Sentence(o, "%d %% de l'image a changé", (int)(part * 100.f + 0.5f));
				if (!named.Empty()) {
					o.Append(" : ");
					o.Append(named);
				}
			}
			o.Append(".");
			return part;
		}

		bool NkTexSheet(const NkTexMaps &c, const NkTexMaps *before, int32 side, NkTexImage &out) {
			const NkTexMaps *ranks[2] = {before ? before : &c, &c};
			const int32 rows = before ? 2 : 1;
			out.Create(side * 2 + 4, side * rows + (rows - 1) * 4, 3);
			for (usize i = 0; i < out.px.Size(); ++i)
				out.px[i] = 1.f;
			for (int32 r = 0; r < rows; ++r) {
				NkTexImage ball, flat;
				if (!NkTexSphere(*ranks[r], side, 3.f, ball) || !NkTexRepeat(ranks[r]->color, side, 1, flat))
					return false;
				for (int32 y = 0; y < side; ++y)
					for (int32 x = 0; x < side * 2; ++x)
						for (int32 k = 0; k < 3; ++k) {
							const float32 v = x < side ? flat.Channel(x, y, k) : ball.Channel(x - side, y, k);
							out.px[(usize)(((y + r * (side + 4)) * out.w + x + (x < side ? 0 : 4)) * 3 + k)] =
								NkTexToSRGB(v < 0.f	  ? 0.f
											: v > 1.f ? 1.f
													  : v);
						}
			}
			return true;
		}

		bool NkTexPngBase64(const NkTexImage &im, NkString &out) {
			out = NkString();
			if (!im.Valid())
				return false;
			NkImage o = NkImage::Create((uint32)im.w, (uint32)im.h, 4, 0u);
			if (!o.IsValid())
				return false;
			for (int32 y = 0; y < im.h; ++y) {
				uint8 *l = o.RowPtr(y);
				for (int32 x = 0; x < im.w; ++x) {
					for (int32 k = 0; k < 3; ++k) {
						const float32 v = im.Channel(x, y, k);
						l[x * 4 + k] = (uint8)(int32)((v < 0.f ? 0.f : v > 1.f ? 1.f : v) * 255.f + 0.5f);
					}
					l[x * 4 + 3] = 255;
				}
			}
			uint8 *bytes = nullptr;
			usize size = 0;
			if (!o.EncodePNG(bytes, size) || !bytes)
				return false;
			out = encoding::base64::NkEncode(bytes, size);
			memory::NkFree(bytes);
			return !out.Empty();
		}

	} // namespace textures
} // namespace nkentseu
