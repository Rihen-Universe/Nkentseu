// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// Tools/NkExplique/src/NkExplique2D.cpp : la peinture 2D (voir NkExplique2D.h).
//
// Le mélange se fait en sRVB (comme un logiciel de montage) : pixel = pixel x (1 - a) + couleur x a, `a` étant la
// couverture du pixel par la forme multipliée par l'opacité et l'alpha de la couleur.
// =============================================================================
#include "NkExplique2D.h"

#include "NKFileSystem/NkFile.h"
#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKImage/NKImage.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace explique {

		namespace {

			template <typename T> T Mini(T a, T b) {
				return a < b ? a : b;
			}
			template <typename T> T Maxi(T a, T b) {
				return a > b ? a : b;
			}
			float32 Borne01(float32 v) {
				return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			}
			int32 Plancher(float32 v) {
				const int32 i = (int32)v;
				return (v < 0.f && (float32)i != v) ? i - 1 : i;
			}

			bool Egal(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			// Mélange une couleur dans un pixel avec le poids a (0..1).
			void Melanger(uint8 *o, Couleur c, float32 a) {
				if (a <= 0.f)
					return;
				if (a > 1.f)
					a = 1.f;
				o[0] = (uint8)((float32)o[0] + ((float32)c.r - (float32)o[0]) * a + 0.5f);
				o[1] = (uint8)((float32)o[1] + ((float32)c.g - (float32)o[1]) * a + 0.5f);
				o[2] = (uint8)((float32)o[2] + ((float32)c.b - (float32)o[2]) * a + 0.5f);
			}

			uint32 Utf8(const char *&s) {
				const uint8 c = (uint8)*s++;
				if (c < 0x80)
					return c;
				const int32 n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
				uint32 cp = c & (0x3Fu >> n);
				for (int32 i = 0; i < n && *s; ++i)
					cp = (cp << 6) | ((uint8)*s++ & 0x3Fu);
				return cp;
			}

			// La boîte englobante (entière) d'une forme, bornée à l'image.
			bool Boite(const Image &im, float32 x0, float32 y0, float32 x1, float32 y1, int32 &a, int32 &b, int32 &c,
					   int32 &d) {
				a = Maxi(0, Plancher(x0) - 1);
				b = Maxi(0, Plancher(y0) - 1);
				c = Mini(im.l - 1, Plancher(x1) + 1);
				d = Mini(im.h - 1, Plancher(y1) + 1);
				return a <= c && b <= d;
			}

			// La distance signée au bord d'un rectangle arrondi (négative dedans).
			float32 DistanceArrondi(float32 px, float32 py, float32 cx, float32 cy, float32 dx, float32 dy, float32 r) {
				const float32 qx = (px > cx ? px - cx : cx - px) - (dx - r);
				const float32 qy = (py > cy ? py - cy : cy - py) - (dy - r);
				const float32 ax = Maxi(qx, 0.f), ay = Maxi(qy, 0.f);
				return math::NkSqrt(ax * ax + ay * ay) + Mini(Maxi(qx, qy), 0.f) - r;
			}

		} // namespace

		void Image::Creer(int32 largeur, int32 hauteur) {
			l = largeur;
			h = hauteur;
			px.Resize((usize)(l * h * 3));
			for (usize i = 0; i < px.Size(); ++i)
				px[i] = 0;
		}

		Police::~Police() {
			if (embarquee)
				NkFontEmbedded::FreeDecompressedData(embarquee);
		}

		bool ChargerPolice(Police &p, const char *nom) {
			if (Egal(nom, "inter") || Egal(nom, "cousine")) {
				const NkEmbeddedFontData *d =
					NkFontEmbedded::GetData(Egal(nom, "inter") ? NkEmbeddedFontId::NK_EmbeddedFontId_Inter : NkEmbeddedFontId::NK_EmbeddedFontId_Cousine);
				if (!d)
					return false;
				nkft_uint32 taille = 0;
				p.embarquee = NkFontEmbedded::DecompressData(*d, &taille);
				if (!p.embarquee || taille == 0)
					return false;
				p.ok = nkfont::NkInitFontFace(&p.info, p.embarquee, (nkft_size)taille);
			} else {
				p.fichier = NkFile::ReadAllBytes(nom);
				if (p.fichier.Size() == 0)
					return false;
				p.ok = nkfont::NkInitFontFace(&p.info, &p.fichier[0], (nkft_size)p.fichier.Size());
			}
			return p.ok;
		}

		float32 LargeurTexte(const Police &p, float32 taille, const char *texte) {
			const float32 ech = nkfont::NkScaleForPixelHeight(&p.info, taille);
			float32 x = 0.f;
			NkGlyphId avant = 0;
			const char *s = texte;
			while (*s) {
				const NkGlyphId g = nkfont::NkFindGlyphIndex(&p.info, Utf8(s));
				if (avant)
					x += (float32)nkfont::NkGetGlyphKernAdvance(&p.info, avant, g) * ech;
				nkft_int32 aw = 0, lsb = 0;
				nkfont::NkGetGlyphHMetrics(&p.info, g, &aw, &lsb);
				x += (float32)aw * ech;
				avant = g;
			}
			return x;
		}

		void Hauteurs(const Police &p, float32 taille, float32 &asc, float32 &desc) {
			const float32 ech = nkfont::NkScaleForPixelHeight(&p.info, taille);
			nkft_int32 a = 0, d = 0, gap = 0;
			nkfont::NkGetFontVMetrics(&p.info, &a, &d, &gap);
			asc = (float32)a * ech;
			desc = (float32)d * ech;
		}

		void PeindreTexte(Image &im, const Police &p, float32 taille, float32 x, float32 base, const char *texte, Couleur c,
						  float32 opacite, int32 graisse) {
			if (opacite <= 0.f || !texte[0])
				return;
			const float32 ech = nkfont::NkScaleForPixelHeight(&p.info, taille);
			float32 asc = 0.f, desc = 0.f;
			Hauteurs(p, taille, asc, desc);
			// la couverture du texte entier, dans une boîte qui le contient (avec la marge de la graisse)
			const int32 g = graisse > 0 ? graisse : 0;
			const int32 x0 = Plancher(x) - g - 2;
			const int32 y0 = Plancher(base - asc) - g - 2;
			const int32 cl = (int32)LargeurTexte(p, taille, texte) + 2 * g + 6;
			const int32 ch = (int32)(asc - desc) + 2 * g + 6;
			if (cl <= 0 || ch <= 0)
				return;
			NkVector<uint8> cov;
			cov.Resize((usize)(cl * ch));
			for (usize i = 0; i < cov.Size(); ++i)
				cov[i] = 0;
			NkVector<uint8> glyphe;
			float32 gx = x - (float32)x0; // la plume, dans la boîte
			const int32 gb = Plancher(base) - y0;
			NkGlyphId avant = 0;
			const char *s = texte;
			while (*s) {
				const NkGlyphId gl = nkfont::NkFindGlyphIndex(&p.info, Utf8(s));
				if (avant)
					gx += (float32)nkfont::NkGetGlyphKernAdvance(&p.info, avant, gl) * ech;
				const int32 xi = Plancher(gx);
				const float32 fx = gx - (float32)xi;
				nkft_int32 bx0 = 0, by0 = 0, bx1 = 0, by1 = 0;
				nkfont::NkGetGlyphBitmapBox(&p.info, gl, ech, ech, fx, 0.f, &bx0, &by0, &bx1, &by1);
				const int32 w = bx1 - bx0, hh = by1 - by0;
				if (w > 0 && hh > 0) {
					glyphe.Resize((usize)(w * hh));
					for (usize i = 0; i < glyphe.Size(); ++i)
						glyphe[i] = 0;
					nkfont::NkMakeGlyphBitmap(&p.info, &glyphe[0], w, hh, w, ech, ech, fx, 0.f, gl);
					for (int32 yy = 0; yy < hh; ++yy) {
						const int32 py = gb + by0 + yy;
						if (py < 0 || py >= ch)
							continue;
						for (int32 xx = 0; xx < w; ++xx) {
							const int32 pxx = xi + bx0 + xx;
							if (pxx < 0 || pxx >= cl)
								continue;
							uint8 &dd = cov[(usize)(py * cl + pxx)];
							dd = Maxi(dd, glyphe[(usize)(yy * w + xx)]);
						}
					}
				}
				nkft_int32 aw = 0, lsb = 0;
				nkfont::NkGetGlyphHMetrics(&p.info, gl, &aw, &lsb);
				gx += (float32)aw * ech;
				avant = gl;
			}
			// la graisse : un maximum sur un disque de rayon g (le trait s'épaissit de g px de chaque côté)
			if (g > 0) {
				NkVector<uint8> gras;
				gras.Resize(cov.Size());
				for (int32 yy = 0; yy < ch; ++yy)
					for (int32 xx = 0; xx < cl; ++xx) {
						uint8 m = 0;
						for (int32 dy = -g; dy <= g; ++dy)
							for (int32 dx = -g; dx <= g; ++dx) {
								if (dx * dx + dy * dy > g * g + g)
									continue;
								const int32 a = xx + dx, b = yy + dy;
								if (a < 0 || b < 0 || a >= cl || b >= ch)
									continue;
								m = Maxi(m, cov[(usize)(b * cl + a)]);
							}
						gras[(usize)(yy * cl + xx)] = m;
					}
				cov = gras;
			}
			const float32 op = opacite * (float32)c.a / 255.f;
			for (int32 yy = 0; yy < ch; ++yy) {
				const int32 py = y0 + yy;
				if (py < 0 || py >= im.h)
					continue;
				for (int32 xx = 0; xx < cl; ++xx) {
					const int32 pxx = x0 + xx;
					if (pxx < 0 || pxx >= im.l)
						continue;
					const uint8 v = cov[(usize)(yy * cl + xx)];
					if (v)
						Melanger(im.P(pxx, py), c, op * (float32)v / 255.f);
				}
			}
		}

		void Degrade(Image &im, Couleur haut, Couleur bas) {
			for (int32 y = 0; y < im.h; ++y) {
				const float32 t = im.h > 1 ? (float32)y / (float32)(im.h - 1) : 0.f;
				const uint8 r = (uint8)((float32)haut.r + ((float32)bas.r - (float32)haut.r) * t + 0.5f);
				const uint8 g = (uint8)((float32)haut.g + ((float32)bas.g - (float32)haut.g) * t + 0.5f);
				const uint8 b = (uint8)((float32)haut.b + ((float32)bas.b - (float32)haut.b) * t + 0.5f);
				for (int32 x = 0; x < im.l; ++x) {
					uint8 *o = im.P(x, y);
					o[0] = r;
					o[1] = g;
					o[2] = b;
				}
			}
		}

		void Vignette(Image &im, float32 force) {
			if (force <= 0.f)
				return;
			const float32 cx = 0.5f * (float32)im.l, cy = 0.5f * (float32)im.h;
			const float32 rmax2 = cx * cx + cy * cy;
			for (int32 y = 0; y < im.h; ++y)
				for (int32 x = 0; x < im.l; ++x) {
					const float32 dx = (float32)x + 0.5f - cx, dy = (float32)y + 0.5f - cy;
					const float32 r2 = (dx * dx + dy * dy) / rmax2;
					const float32 k = 1.f - force * r2 * r2; // doux au centre, plus fort dans les coins
					uint8 *o = im.P(x, y);
					for (int32 a = 0; a < 3; ++a)
						o[a] = (uint8)((float32)o[a] * (k < 0.f ? 0.f : k) + 0.5f);
				}
		}

		void Remplir(Image &im, float32 x0, float32 y0, float32 x1, float32 y1, Couleur c, float32 opacite) {
			int32 a, b, cc, d;
			if (!Boite(im, x0, y0, x1, y1, a, b, cc, d))
				return;
			const float32 op = opacite * (float32)c.a / 255.f;
			for (int32 y = b; y <= d; ++y) {
				const float32 py0 = (float32)y, py1 = (float32)y + 1.f;
				const float32 cy = Borne01(Mini(py1, y1) - Maxi(py0, y0));
				if (cy <= 0.f)
					continue;
				for (int32 x = a; x <= cc; ++x) {
					const float32 cx = Borne01(Mini((float32)x + 1.f, x1) - Maxi((float32)x, x0));
					if (cx > 0.f)
						Melanger(im.P(x, y), c, op * cx * cy);
				}
			}
		}

		void Cadre(Image &im, float32 x0, float32 y0, float32 x1, float32 y1, float32 ep, Couleur c, float32 opacite) {
			Remplir(im, x0, y0, x1, y0 + ep, c, opacite);
			Remplir(im, x0, y1 - ep, x1, y1, c, opacite);
			Remplir(im, x0, y0 + ep, x0 + ep, y1 - ep, c, opacite);
			Remplir(im, x1 - ep, y0 + ep, x1, y1 - ep, c, opacite);
		}

		void RectangleArrondi(Image &im, float32 x0, float32 y0, float32 x1, float32 y1, float32 rayon, Couleur fond,
							  float32 opFond, Couleur trait, float32 epTrait, float32 opacite) {
			int32 a, b, cc, d;
			if (!Boite(im, x0, y0, x1, y1, a, b, cc, d))
				return;
			const float32 cx = 0.5f * (x0 + x1), cy = 0.5f * (y0 + y1);
			const float32 dx = 0.5f * (x1 - x0), dy = 0.5f * (y1 - y0);
			const float32 r = Mini(rayon, Mini(dx, dy));
			const float32 of = opFond * opacite * (float32)fond.a / 255.f;
			const float32 ot = opacite * (float32)trait.a / 255.f;
			for (int32 y = b; y <= d; ++y)
				for (int32 x = a; x <= cc; ++x) {
					const float32 sd = DistanceArrondi((float32)x + 0.5f, (float32)y + 0.5f, cx, cy, dx, dy, r);
					const float32 dedans = Borne01(0.5f - sd);
					if (dedans <= 0.f)
						continue;
					uint8 *o = im.P(x, y);
					Melanger(o, fond, of * dedans);
					if (epTrait > 0.f) {
						// l'anneau intérieur de largeur epTrait : |sd + ep/2| <= ep/2
						const float32 m = sd + 0.5f * epTrait;
						const float32 ct = Borne01(0.5f * epTrait + 0.5f - (m < 0.f ? -m : m));
						Melanger(o, trait, ot * Mini(ct, dedans));
					}
				}
		}

		void Trait(Image &im, float32 xa, float32 ya, float32 xb, float32 yb, float32 ep, Couleur c, float32 opacite) {
			const float32 m = 0.5f * ep + 1.f;
			int32 a, b, cc, d;
			if (!Boite(im, Mini(xa, xb) - m, Mini(ya, yb) - m, Maxi(xa, xb) + m, Maxi(ya, yb) + m, a, b, cc, d))
				return;
			const float32 vx = xb - xa, vy = yb - ya;
			const float32 l2 = vx * vx + vy * vy;
			const float32 op = opacite * (float32)c.a / 255.f;
			for (int32 y = b; y <= d; ++y)
				for (int32 x = a; x <= cc; ++x) {
					const float32 px = (float32)x + 0.5f - xa, py = (float32)y + 0.5f - ya;
					float32 t = l2 > 1e-6f ? (px * vx + py * vy) / l2 : 0.f;
					t = Borne01(t);
					const float32 ex = px - t * vx, ey = py - t * vy;
					const float32 dist = math::NkSqrt(ex * ex + ey * ey);
					const float32 cov = Borne01(0.5f * ep + 0.5f - dist);
					if (cov > 0.f)
						Melanger(im.P(x, y), c, op * cov);
				}
		}

		void Disque(Image &im, float32 cx, float32 cy, float32 r, Couleur c, float32 opacite) {
			int32 a, b, cc, d;
			if (!Boite(im, cx - r - 1.f, cy - r - 1.f, cx + r + 1.f, cy + r + 1.f, a, b, cc, d))
				return;
			const float32 op = opacite * (float32)c.a / 255.f;
			for (int32 y = b; y <= d; ++y)
				for (int32 x = a; x <= cc; ++x) {
					const float32 dx = (float32)x + 0.5f - cx, dy = (float32)y + 0.5f - cy;
					const float32 cov = Borne01(r + 0.5f - math::NkSqrt(dx * dx + dy * dy));
					if (cov > 0.f)
						Melanger(im.P(x, y), c, op * cov);
				}
		}

		bool PoserPng(Image &im, const char *chemin) {
			NkImage src;
			if (!src.Load(chemin, 3) || src.Width() != im.l || src.Height() != im.h)
				return false;
			const int32 bpp = src.BytesPP();
			for (int32 y = 0; y < im.h; ++y) {
				const uint8 *ligne = src.RowPtr(y);
				for (int32 x = 0; x < im.l; ++x) {
					uint8 *o = im.P(x, y);
					o[0] = ligne[x * bpp + 0];
					o[1] = ligne[x * bpp + 1];
					o[2] = ligne[x * bpp + 2];
				}
			}
			return true;
		}

		void Fondu(Image &im, const Image &avant, float32 poidsAvant) {
			if (avant.l != im.l || avant.h != im.h || poidsAvant <= 0.f)
				return;
			const float32 w = Borne01(poidsAvant);
			for (usize i = 0; i < im.px.Size(); ++i)
				im.px[i] = (uint8)((float32)im.px[i] + ((float32)avant.px[i] - (float32)im.px[i]) * w + 0.5f);
		}

		bool EcrirePng(const Image &im, const char *chemin) {
			NkImage dst = NkImage::Wrap(const_cast<uint8 *>(&im.px[0]), im.l, im.h, NkImagePixelFormat::NK_ImagePixelFormat_RGB24, im.l * 3);
			return dst.SavePNG(chemin);
		}

		void Reduire(const Image &src, Image &dst, int32 x0, int32 y0, int32 l, int32 h) {
			for (int32 y = 0; y < h; ++y)
				for (int32 x = 0; x < l; ++x) {
					const int32 sx0 = x * src.l / l, sx1 = Maxi(sx0 + 1, (x + 1) * src.l / l);
					const int32 sy0 = y * src.h / h, sy1 = Maxi(sy0 + 1, (y + 1) * src.h / h);
					uint32 s[3] = {0, 0, 0}, n = 0;
					for (int32 yy = sy0; yy < sy1; ++yy)
						for (int32 xx = sx0; xx < sx1; ++xx) {
							const uint8 *p = src.P(xx, yy);
							s[0] += p[0];
							s[1] += p[1];
							s[2] += p[2];
							++n;
						}
					const int32 dx = x0 + x, dy = y0 + y;
					if (n == 0 || dx < 0 || dy < 0 || dx >= dst.l || dy >= dst.h)
						continue;
					uint8 *o = dst.P(dx, dy);
					for (int32 a = 0; a < 3; ++a)
						o[a] = (uint8)(s[a] / n);
				}
		}

	} // namespace explique
} // namespace nkentseu
