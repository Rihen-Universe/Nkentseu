// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkMipmaps.cpp — voir NkMipmaps.h
// =============================================================================
#include "NkMipmaps.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace renderer {

		uint32 NkMipLevelCount(uint32 w, uint32 h) {
			uint32 d = w > h ? w : h;
			uint32 n = 0;
			while (d > 0u) {
				++n;
				d >>= 1u;
			}
			return n == 0u ? 1u : n;
		}

		void NkMipLevelSize(uint32 w, uint32 h, uint32 level, uint32 &lw, uint32 &lh) {
			lw = level >= 32u ? 0u : (w >> level);
			lh = level >= 32u ? 0u : (h >> level);
			if (lw == 0u)
				lw = 1u;
			if (lh == 0u)
				lh = 1u;
		}

		const uint8 *NkMipChain::Level(const uint8 *base, uint32 level) const {
			if (level == 0u)
				return base;
			if (level >= levels)
				return nullptr;
			usize offset = 0;
			for (uint32 n = 1; n < level; ++n) {
				uint32 lw = 0, lh = 0;
				NkMipLevelSize(width, height, n, lw, lh);
				offset += static_cast<usize>(lw) * lh * 4u;
			}
			return pixels.Data() + offset;
		}

		namespace {
			/// Recouvrement entier du pixel source `i` avec le pixel destination `x` : la source (sw pixels) et la
			/// destination (dw pixels) couvrent la meme longueur ; en unites de 1/(sw*dw), la source i occupe
			/// [i*dw, (i+1)*dw) et la destination x occupe [x*sw, (x+1)*sw).
			static inline uint64 Overlap(uint32 i, uint32 x, uint32 sw, uint32 dw) {
				const uint64 a0 = static_cast<uint64>(i) * dw;
				const uint64 a1 = a0 + dw;
				const uint64 b0 = static_cast<uint64>(x) * sw;
				const uint64 b1 = b0 + sw;
				const uint64 lo = a0 > b0 ? a0 : b0;
				const uint64 hi = a1 < b1 ? a1 : b1;
				return hi > lo ? hi - lo : 0u;
			}

			/// Un niveau : (sw x sh) -> (dw x dh).
			static void ReduceLevel(const uint8 *src, uint32 sw, uint32 sh, uint8 *dst, uint32 dw, uint32 dh,
									bool premultiplied) {
				for (uint32 y = 0; y < dh; ++y) {
					const uint32 y0 = static_cast<uint32>(static_cast<uint64>(y) * sh / dh);
					uint32 y1 = static_cast<uint32>((static_cast<uint64>(y + 1u) * sh + dh - 1u) / dh);
					if (y1 > sh)
						y1 = sh;
					for (uint32 x = 0; x < dw; ++x) {
						const uint32 x0 = static_cast<uint32>(static_cast<uint64>(x) * sw / dw);
						uint32 x1 = static_cast<uint32>((static_cast<uint64>(x + 1u) * sw + dw - 1u) / dw);
						if (x1 > sw)
							x1 = sw;
						uint64 pr = 0, pg = 0, pb = 0, pa = 0, pw = 0;
						uint64 nr = 0, ng = 0, nb = 0;
						for (uint32 j = y0; j < y1; ++j) {
							const uint64 wy = Overlap(j, y, sh, dh);
							if (wy == 0u)
								continue;
							for (uint32 i = x0; i < x1; ++i) {
								const uint64 wx = Overlap(i, x, sw, dw);
								if (wx == 0u)
									continue;
								const uint64 w = wx * wy;
								const uint8 *p = src + (static_cast<usize>(j) * sw + i) * 4u;
								const uint64 a = p[3];
								pw += w;
								pa += w * a;
								pr += w * a * p[0];
								pg += w * a * p[1];
								pb += w * a * p[2];
								nr += w * p[0];
								ng += w * p[1];
								nb += w * p[2];
							}
						}
						uint8 *o = dst + (static_cast<usize>(y) * dw + x) * 4u;
						if (pw == 0u) {
							o[0] = o[1] = o[2] = o[3] = 0;
							continue;
						}
						o[3] = static_cast<uint8>((pa + pw / 2u) / pw);
						if (premultiplied && pa > 0u) {
							// de-premultiplie : couleur = somme(a*c) / somme(a)
							o[0] = static_cast<uint8>((pr + pa / 2u) / pa);
							o[1] = static_cast<uint8>((pg + pa / 2u) / pa);
							o[2] = static_cast<uint8>((pb + pa / 2u) / pa);
						} else {
							// invisible (alpha nul partout) ou moyenne naive demandee
							o[0] = static_cast<uint8>((nr + pw / 2u) / pw);
							o[1] = static_cast<uint8>((ng + pw / 2u) / pw);
							o[2] = static_cast<uint8>((nb + pw / 2u) / pw);
						}
					}
				}
			}

			/// Adoucissement [1 2 1] / 4 (separable, bords repetes, alpha premultiplie) du niveau qui vient d'etre
			/// calcule : la boite 2x2 seule laisse passer des frequences au-dessus de celles de l'ecran ; l'echantillon
			/// trilineaire d'un niveau trop vif scintille encore quand l'image bouge de 0,1 px (mesure du banc).
			static void Soften(uint8 *px, uint32 w, uint32 h, bool premultiplied) {
				if (w < 2u && h < 2u)
					return;
				NkVector<uint8> tmp;
				tmp.Resize(static_cast<usize>(w) * h * 4u, 0);
				for (int32 pass = 0; pass < 2; ++pass) {
					const uint8 *in = pass == 0 ? px : tmp.Data();
					uint8 *out = pass == 0 ? tmp.Data() : px;
					for (uint32 y = 0; y < h; ++y) {
						for (uint32 x = 0; x < w; ++x) {
							uint32 pr = 0, pg = 0, pb = 0, pa = 0, pw = 0, nr = 0, ng = 0, nb = 0;
							for (int32 k = -1; k <= 1; ++k) {
								int32 xx = static_cast<int32>(x), yy = static_cast<int32>(y);
								if (pass == 0)
									xx += k;
								else
									yy += k;
								xx = xx < 0 ? 0 : (xx >= static_cast<int32>(w) ? static_cast<int32>(w) - 1 : xx);
								yy = yy < 0 ? 0 : (yy >= static_cast<int32>(h) ? static_cast<int32>(h) - 1 : yy);
								const uint32 kw = k == 0 ? 2u : 1u;
								const uint8 *p = in + (static_cast<usize>(yy) * w + static_cast<uint32>(xx)) * 4u;
								const uint32 a = p[3];
								pw += kw;
								pa += kw * a;
								pr += kw * a * p[0];
								pg += kw * a * p[1];
								pb += kw * a * p[2];
								nr += kw * p[0];
								ng += kw * p[1];
								nb += kw * p[2];
							}
							uint8 *o = out + (static_cast<usize>(y) * w + x) * 4u;
							o[3] = static_cast<uint8>((pa + pw / 2u) / pw);
							if (premultiplied && pa > 0u) {
								o[0] = static_cast<uint8>((pr + pa / 2u) / pa);
								o[1] = static_cast<uint8>((pg + pa / 2u) / pa);
								o[2] = static_cast<uint8>((pb + pa / 2u) / pa);
							} else {
								o[0] = static_cast<uint8>((nr + pw / 2u) / pw);
								o[1] = static_cast<uint8>((ng + pw / 2u) / pw);
								o[2] = static_cast<uint8>((nb + pw / 2u) / pw);
							}
						}
					}
				}
			}

			/// Poids du filtre sinus cardinal fenetre (Lanczos, rayon 3) : sinc(x) * sinc(x / 3) pour |x| < 3.
			static inline float LanczosWeight(float x) {
				if (x < 0.f)
					x = -x;
				if (x >= 3.f)
					return 0.f;
				if (x < 1e-6f)
					return 1.f;
				const float pi = 3.14159265358979f;
				const float px = pi * x;
				return (math::NkSin(px) / px) * (math::NkSin(px / 3.f) / (px / 3.f));
			}

			/// Reduction (sw x sh) -> (dw x dh) par un filtre passe-bas Lanczos 3 separable : le rayon du noyau est
			/// multiplie par le rapport de reduction (la coupure suit la frequence du niveau d'arrivee), l'alpha est
			/// PREMULTIPLIE, les bords sont repetes, les valeurs sont bornees a [0, 255].
			static void ReduceLanczos(const uint8 *src, uint32 sw, uint32 sh, uint8 *dst, uint32 dw, uint32 dh,
									  bool premultiplied, float widen = 1.f) {
				// passe horizontale -> tampon flottant (dw x sh x 4 : a*r, a*g, a*b, a ; ou r, g, b, a si non
				// premultiplie)
				NkVector<float> tmp;
				tmp.Resize(static_cast<usize>(dw) * sh * 4u, 0.f);
				const float rx = static_cast<float>(sw) / static_cast<float>(dw);
				const float ry = static_cast<float>(sh) / static_cast<float>(dh);
				const float ex = (rx > 1.f ? rx : 1.f) * widen; // etalement du noyau
				const float ey = (ry > 1.f ? ry : 1.f) * widen;
				for (uint32 y = 0; y < sh; ++y) {
					for (uint32 x = 0; x < dw; ++x) {
						const float c = (static_cast<float>(x) + 0.5f) * rx - 0.5f;
						const int32 i0 = static_cast<int32>(c - 3.f * ex) - 1;
						const int32 i1 = static_cast<int32>(c + 3.f * ex) + 1;
						float acc[4] = {0.f, 0.f, 0.f, 0.f};
						float ws = 0.f;
						for (int32 i = i0; i <= i1; ++i) {
							const float w = LanczosWeight((static_cast<float>(i) - c) / ex);
							if (w == 0.f)
								continue;
							const int32 ii = i < 0 ? 0 : (i >= static_cast<int32>(sw) ? static_cast<int32>(sw) - 1 : i);
							const uint8 *p = src + (static_cast<usize>(y) * sw + static_cast<uint32>(ii)) * 4u;
							const float a = premultiplied ? static_cast<float>(p[3]) / 255.f : 1.f;
							acc[0] += w * a * p[0];
							acc[1] += w * a * p[1];
							acc[2] += w * a * p[2];
							acc[3] += w * static_cast<float>(p[3]);
							ws += w;
						}
						float *o = tmp.Data() + (static_cast<usize>(y) * dw + x) * 4u;
						for (int32 k = 0; k < 4; ++k)
							o[k] = acc[k] / ws;
					}
				}
				// passe verticale puis de-premultiplication
				for (uint32 y = 0; y < dh; ++y) {
					const float c = (static_cast<float>(y) + 0.5f) * ry - 0.5f;
					const int32 j0 = static_cast<int32>(c - 3.f * ey) - 1;
					const int32 j1 = static_cast<int32>(c + 3.f * ey) + 1;
					for (uint32 x = 0; x < dw; ++x) {
						float acc[4] = {0.f, 0.f, 0.f, 0.f};
						float ws = 0.f;
						for (int32 j = j0; j <= j1; ++j) {
							const float w = LanczosWeight((static_cast<float>(j) - c) / ey);
							if (w == 0.f)
								continue;
							const int32 jj = j < 0 ? 0 : (j >= static_cast<int32>(sh) ? static_cast<int32>(sh) - 1 : j);
							const float *p = tmp.Data() + (static_cast<usize>(jj) * dw + x) * 4u;
							acc[0] += w * p[0];
							acc[1] += w * p[1];
							acc[2] += w * p[2];
							acc[3] += w * p[3];
							ws += w;
						}
						for (int32 k = 0; k < 4; ++k)
							acc[k] /= ws;
						// alpha borne, couleur de-premultipliee (somme(a*c) / somme(a)) puis bornee
						float a = acc[3] < 0.f ? 0.f : (acc[3] > 255.f ? 255.f : acc[3]);
						uint8 *o = dst + (static_cast<usize>(y) * dw + x) * 4u;
						o[3] = static_cast<uint8>(a + 0.5f);
						const float an = a / 255.f;
						for (int32 k = 0; k < 3; ++k) {
							float v = (premultiplied && an > 1e-4f) ? acc[k] / an : acc[k];
							v = v < 0.f ? 0.f : (v > 255.f ? 255.f : v);
							o[k] = static_cast<uint8>(v + 0.5f);
						}
					}
				}
			}
		} // namespace

		static int32 gMutationBench = 0;

		void NkMipmapsBenchMutation(int32 mode) {
			gMutationBench = mode;
		}

		bool NkBuildMipChain(const uint8 *rgba, uint32 w, uint32 h, NkMipChain &out, bool premultiplied) {
			if (gMutationBench == 3)
				premultiplied = false;
			out.pixels.Clear();
			out.levels = 1u;
			out.width = w;
			out.height = h;
			if (!rgba || w == 0u || h == 0u)
				return false;
			const uint32 n = NkMipLevelCount(w, h);
			if (n <= 1u)
				return true;
			usize total = 0;
			for (uint32 l = 1; l < n; ++l) {
				uint32 lw = 0, lh = 0;
				NkMipLevelSize(w, h, l, lw, lh);
				total += static_cast<usize>(lw) * lh * 4u;
			}
			out.pixels.Resize(total, 0);
			const uint8 *src = rgba;
			uint32 sw = w, sh = h;
			uint8 *dst = out.pixels.Data();
			for (uint32 l = 1; l < n; ++l) {
				uint32 lw = 0, lh = 0;
				NkMipLevelSize(w, h, l, lw, lh);
				if (gMutationBench == 4) // essai : Lanczos 3 depuis le niveau 0
					ReduceLanczos(rgba, w, h, dst, lw, lh, premultiplied);
				else if (gMutationBench == 5) // essai : Lanczos 3 depuis le niveau precedent
					ReduceLanczos(src, sw, sh, dst, lw, lh, premultiplied);
				else if (gMutationBench ==
						 6) // essai : Lanczos 3 depuis le niveau 0, noyau elargi de 1,5 (coupure plus basse)
					ReduceLanczos(rgba, w, h, dst, lw, lh, premultiplied, 1.5f);
				else {
					ReduceLevel(src, sw, sh, dst, lw, lh, premultiplied);
					if (l >= 2u) // le niveau 1 reste la moyenne exacte 2x2 (reduction par 2 : mesure du banc)
						Soften(dst, lw, lh, premultiplied);
				}
				src = dst;
				sw = lw;
				sh = lh;
				dst += static_cast<usize>(lw) * lh * 4u;
			}
			out.levels = n;
			if (gMutationBench == 1 || gMutationBench == 2) {
				// contre-epreuves : 1 = un texel sur 2^n du niveau 0 ; 2 = niveau 1 decale d'un pixel (il se relit par
				// Level(), les autres niveaux sont inchanges)
				uint8 *p = out.pixels.Data();
				for (uint32 l = 1; l < n; ++l) {
					uint32 lw = 0, lh = 0;
					NkMipLevelSize(w, h, l, lw, lh);
					if (gMutationBench == 1) {
						for (uint32 y = 0; y < lh; ++y)
							for (uint32 x = 0; x < lw; ++x) {
								uint32 sx = x << l, sy = y << l;
								sx = sx < w ? sx : w - 1u;
								sy = sy < h ? sy : h - 1u;
								const uint8 *s = rgba + (static_cast<usize>(sy) * w + sx) * 4u;
								uint8 *d = p + (static_cast<usize>(y) * lw + x) * 4u;
								d[0] = s[0];
								d[1] = s[1];
								d[2] = s[2];
								d[3] = s[3];
							}
					} else if (l == 1u && lw > 1u) {
						for (uint32 y = 0; y < lh; ++y) {
							uint8 *rank = p + static_cast<usize>(y) * lw * 4u;
							uint8 first[4] = {rank[0], rank[1], rank[2], rank[3]};
							for (uint32 x = 0; x + 1u < lw; ++x)
								for (int32 c = 0; c < 4; ++c)
									rank[x * 4u + c] = rank[(x + 1u) * 4u + c];
							for (int32 c = 0; c < 4; ++c)
								rank[(lw - 1u) * 4u + c] = first[c];
						}
					}
					p += static_cast<usize>(lw) * lh * 4u;
				}
			}
			return true;
		}

		// -----------------------------------------------------------------------------
		// Le registre des images qui veulent leurs niveaux (par identifiant de televersement)
		// -----------------------------------------------------------------------------
		namespace {
			struct NkMipImage {
					uint32 id;
					bool active;
			};

			static NkVector<NkMipImage> &ImageRegistry() {
				static NkVector<NkMipImage> r;
				return r;
			}
		} // namespace

		void NkMipmapsSetImage(uint32 texId, bool active) {
			NkVector<NkMipImage> &r = ImageRegistry();
			for (usize i = 0; i < r.Size(); ++i) {
				if (r[i].id == texId) {
					r[i].active = active;
					return;
				}
			}
			r.PushBack(NkMipImage{texId, active});
		}

		bool NkMipmapsRequestedImage(uint32 texId) {
			NkVector<NkMipImage> &r = ImageRegistry();
			for (usize i = 0; i < r.Size(); ++i) {
				if (r[i].id == texId)
					return r[i].active;
			}
			return false;
		}

	} // namespace renderer
} // namespace nkentseu
