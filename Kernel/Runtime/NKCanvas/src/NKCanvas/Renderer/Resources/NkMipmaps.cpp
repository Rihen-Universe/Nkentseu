// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkMipmaps.cpp — voir NkMipmaps.h
// =============================================================================
#include "NkMipmaps.h"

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

		void NkMipLevelSize(uint32 w, uint32 h, uint32 niveau, uint32 &lw, uint32 &lh) {
			lw = niveau >= 32u ? 0u : (w >> niveau);
			lh = niveau >= 32u ? 0u : (h >> niveau);
			if (lw == 0u)
				lw = 1u;
			if (lh == 0u)
				lh = 1u;
		}

		const uint8 *NkMipChain::Level(const uint8 *base, uint32 niveau) const {
			if (niveau == 0u)
				return base;
			if (niveau >= levels)
				return nullptr;
			usize decalage = 0;
			for (uint32 n = 1; n < niveau; ++n) {
				uint32 lw = 0, lh = 0;
				NkMipLevelSize(width, height, n, lw, lh);
				decalage += static_cast<usize>(lw) * lh * 4u;
			}
			return pixels.Data() + decalage;
		}

		namespace {
			/// Recouvrement entier du pixel source `i` avec le pixel destination `x` : la source (sw pixels) et la
			/// destination (dw pixels) couvrent la meme longueur ; en unites de 1/(sw*dw), la source i occupe
			/// [i*dw, (i+1)*dw) et la destination x occupe [x*sw, (x+1)*sw).
			static inline uint64 Recouvrement(uint32 i, uint32 x, uint32 sw, uint32 dw) {
				const uint64 a0 = static_cast<uint64>(i) * dw;
				const uint64 a1 = a0 + dw;
				const uint64 b0 = static_cast<uint64>(x) * sw;
				const uint64 b1 = b0 + sw;
				const uint64 lo = a0 > b0 ? a0 : b0;
				const uint64 hi = a1 < b1 ? a1 : b1;
				return hi > lo ? hi - lo : 0u;
			}

			/// Un niveau : (sw x sh) -> (dw x dh).
			static void ReduireNiveau(const uint8 *src, uint32 sw, uint32 sh, uint8 *dst, uint32 dw, uint32 dh,
									  bool premultiplie) {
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
							const uint64 wy = Recouvrement(j, y, sh, dh);
							if (wy == 0u)
								continue;
							for (uint32 i = x0; i < x1; ++i) {
								const uint64 wx = Recouvrement(i, x, sw, dw);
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
						if (premultiplie && pa > 0u) {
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
			static void Adoucir(uint8 *px, uint32 w, uint32 h, bool premultiplie) {
				if (w < 2u && h < 2u)
					return;
				NkVector<uint8> tmp;
				tmp.Resize(static_cast<usize>(w) * h * 4u, 0);
				for (int32 passe = 0; passe < 2; ++passe) {
					const uint8 *in = passe == 0 ? px : tmp.Data();
					uint8 *out = passe == 0 ? tmp.Data() : px;
					for (uint32 y = 0; y < h; ++y) {
						for (uint32 x = 0; x < w; ++x) {
							uint32 pr = 0, pg = 0, pb = 0, pa = 0, pw = 0, nr = 0, ng = 0, nb = 0;
							for (int32 k = -1; k <= 1; ++k) {
								int32 xx = static_cast<int32>(x), yy = static_cast<int32>(y);
								if (passe == 0)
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
							if (premultiplie && pa > 0u) {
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
		} // namespace

		static int32 gMutationBanc = 0;

		void NkMipmapsMutationBanc(int32 mode) {
			gMutationBanc = mode;
		}

		bool NkBuildMipChain(const uint8 *rgba, uint32 w, uint32 h, NkMipChain &out, bool premultiplie) {
			if (gMutationBanc == 3)
				premultiplie = false;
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
				ReduireNiveau(src, sw, sh, dst, lw, lh, premultiplie);
				if (l >= 2u) // le niveau 1 reste la moyenne exacte 2x2 (reduction par 2 : mesure du banc)
					Adoucir(dst, lw, lh, premultiplie);
				src = dst;
				sw = lw;
				sh = lh;
				dst += static_cast<usize>(lw) * lh * 4u;
			}
			out.levels = n;
			if (gMutationBanc == 1 || gMutationBanc == 2) {
				// contre-epreuves : 1 = un texel sur 2^n du niveau 0 ; 2 = niveau 1 decale d'un pixel (il se relit par
				// Level(), les autres niveaux sont inchanges)
				uint8 *p = out.pixels.Data();
				for (uint32 l = 1; l < n; ++l) {
					uint32 lw = 0, lh = 0;
					NkMipLevelSize(w, h, l, lw, lh);
					if (gMutationBanc == 1) {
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
							uint8 *rang = p + static_cast<usize>(y) * lw * 4u;
							uint8 premier[4] = {rang[0], rang[1], rang[2], rang[3]};
							for (uint32 x = 0; x + 1u < lw; ++x)
								for (int32 c = 0; c < 4; ++c)
									rang[x * 4u + c] = rang[(x + 1u) * 4u + c];
							for (int32 c = 0; c < 4; ++c)
								rang[(lw - 1u) * 4u + c] = premier[c];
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
					bool actif;
			};
			static NkVector<NkMipImage> &RegistreImages() {
				static NkVector<NkMipImage> r;
				return r;
			}
		} // namespace

		void NkMipmapsPoserImage(uint32 texId, bool actif) {
			NkVector<NkMipImage> &r = RegistreImages();
			for (usize i = 0; i < r.Size(); ++i) {
				if (r[i].id == texId) {
					r[i].actif = actif;
					return;
				}
			}
			r.PushBack(NkMipImage{texId, actif});
		}

		bool NkMipmapsImageDemandee(uint32 texId) {
			NkVector<NkMipImage> &r = RegistreImages();
			for (usize i = 0; i < r.Size(); ++i) {
				if (r[i].id == texId)
					return r[i].actif;
			}
			return false;
		}

	} // namespace renderer
} // namespace nkentseu
