/**
 * @file NkImageResample.cpp
 * @brief Les opérations géométriques de NkImage : BlitRegion (copie de région, avec mise à l'échelle et
 *        filtres), Crop, Resize et ReduceHalf (le niveau de mipmap suivant).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKImage/Core/NkImage.h"
#include "NKImage/Core/NkImageMemory.h" // NkImageFree, NkImageAlloc, NkImageCopyBytes

namespace nkentseu {
	using namespace nkentseu::memory;

	// =========================================================================
	//  §20  NkImage — BlitRegion (blit avec scaling optionnel)
	// =========================================================================

	/**
	 * Noyau direct de BlitRegion : copie sans redimensionnement.
	 * La région source et la destination ont les mêmes dimensions.
	 * Précondition : toutes les coordonnées sont valides et dans les bornes.
	 */
	void NkImage::BlitRegionDirect(const NkImage &src, int32 sx, int32 sy, int32 sw, int32 sh, int32 dx,
								   int32 dy) noexcept {
		const int32 bpp = BytesPP();
		const int32 rowBytes = sw * bpp;
		for (int32 row = 0; row < sh; ++row) {
			NkImageCopyBytes(RowPtr(dy + row) + dx * bpp, src.RowPtr(sy + row) + sx * bpp, rowBytes);
		}
	}

	/**
	 * Noyau scalé de BlitRegion : copie avec interpolation bilinéaire.
	 * La région source (sw × sh) est redimensionnée vers (dw × dh) pixels
	 * de destination. Toutes les coordonnées sont valides.
	 *
	 * L'interpolation bilinéaire calcule pour chaque pixel destination le
	 * point correspondant dans la source (en virgule flottante) et interpole
	 * entre les 4 pixels voisins.
	 */
	void NkImage::BlitRegionScaled(const NkImage &src, int32 sx, int32 sy, int32 sw, int32 sh, int32 dx, int32 dy,
								   int32 dw, int32 dh) noexcept {
		const int32 bpp = BytesPP();

		// Facteurs de mise à l'échelle (source par pixel destination)
		const float xScale = float(sw) / float(dw);
		const float yScale = float(sh) / float(dh);

		for (int32 row = 0; row < dh; ++row) {
			// Position dans la source (coordonnée flottante centrée)
			const float fy = (row + 0.5f) * yScale - 0.5f;
			const int32 y0 = int32(fy);
			const float yt = fy - float(y0); // fraction [0, 1)
			// Clip bas
			const int32 y0c = (y0 >= sh ? sh - 1 : (y0 < 0 ? 0 : y0));
			const int32 y1c = (y0 + 1 >= sh ? sh - 1 : (y0 + 1 < 0 ? 0 : y0 + 1));

			for (int32 col = 0; col < dw; ++col) {
				const float fx = (col + 0.5f) * xScale - 0.5f;
				const int32 x0 = int32(fx);
				const float xt = fx - float(x0);
				const int32 x0c = (x0 >= sw ? sw - 1 : (x0 < 0 ? 0 : x0));
				const int32 x1c = (x0 + 1 >= sw ? sw - 1 : (x0 + 1 < 0 ? 0 : x0 + 1));

				// 4 pixels sources (coin haut-gauche, haut-droit, bas-gauche, bas-droit)
				const uint8 *p00 = src.RowPtr(sy + y0c) + (sx + x0c) * bpp;
				const uint8 *p10 = src.RowPtr(sy + y0c) + (sx + x1c) * bpp;
				const uint8 *p01 = src.RowPtr(sy + y1c) + (sx + x0c) * bpp;
				const uint8 *p11 = src.RowPtr(sy + y1c) + (sx + x1c) * bpp;

				uint8 *dp = RowPtr(dy + row) + (dx + col) * bpp;

				// Interpolation bilinéaire par canal
				for (int32 c = 0; c < bpp; ++c) {
					float v = float(p00[c]) * (1.0f - xt) * (1.0f - yt) + float(p10[c]) * xt * (1.0f - yt) +
							  float(p01[c]) * (1.0f - xt) * yt + float(p11[c]) * xt * yt;
					dp[c] = uint8(v < 0.0f ? 0 : (v > 255.0f ? 255 : v + 0.5f));
				}
			}
		}
	}

	/**
	 * Copie (blit) une sous-région de `src` dans une sous-région de *this,
	 * avec redimensionnement optionnel par interpolation bilinéaire.
	 *
	 * Comportement selon les tailles des régions :
	 *   - srcRegion vide (w==0 && h==0) → utilise l'image src entière.
	 *   - dstRegion vide (w==0 && h==0) → copie sans scaling à (left, top).
	 *   - Tailles différentes            → scaling bilinéaire.
	 *   - Tailles identiques             → copie directe (plus rapide).
	 *
	 * Les deux images doivent avoir le même format pixel.
	 * Les régions source et destination sont clippées aux bornes avant tout travail.
	 *
	 * @return false si les images sont invalides ou de formats différents.
	 */
	bool NkImage::BlitRegion(const NkImage &src, const math::NkIntRect &srcRegion,
							 const math::NkIntRect &dstRegion) noexcept {
		if (!IsValid() || !src.IsValid())
			return false;
		if (mFormat != src.mFormat)
			return false;

		// ── Résolution de la région source ────────────────────────────────────
		int32 sx = srcRegion.left;
		int32 sy = srcRegion.top;
		int32 sw = (srcRegion.width > 0) ? srcRegion.width : src.mWidth;
		int32 sh = (srcRegion.height > 0) ? srcRegion.height : src.mHeight;

		// ── Résolution de la région destination ───────────────────────────────
		int32 dx = dstRegion.left;
		int32 dy = dstRegion.top;
		// Si dstRegion vide : même taille que la source (pas de scaling)
		bool noScale = (dstRegion.width == 0 && dstRegion.height == 0);
		int32 dw = noScale ? sw : dstRegion.width;
		int32 dh = noScale ? sh : dstRegion.height;

		// ── Clipping de la région source dans src ─────────────────────────────
		// Bord gauche
		if (sx < 0) {
			int32 clip = -sx;
			sx = 0;
			sw -= clip;
			if (!noScale) {
				// Ajuste la region destination proportionnellement
				int32 dClip = int32(clip * float(dw) / float(sw + clip) + 0.5f);
				dx += dClip;
				dw -= dClip;
			} else {
				dx += clip;
				dw -= clip;
			}
		}
		// Bord haut
		if (sy < 0) {
			int32 clip = -sy;
			sy = 0;
			sh -= clip;
			if (!noScale) {
				int32 dClip = int32(clip * float(dh) / float(sh + clip) + 0.5f);
				dy += dClip;
				dh -= dClip;
			} else {
				dy += clip;
				dh -= clip;
			}
		}
		// Bord droit
		if (sx + sw > src.mWidth)
			sw = src.mWidth - sx;
		// Bord bas
		if (sy + sh > src.mHeight)
			sh = src.mHeight - sy;

		// ── Clipping de la région destination dans *this ──────────────────────
		if (dx < 0) {
			dx = 0;
			dw += dx;
		}
		if (dy < 0) {
			dy = 0;
			dh += dy;
		}
		if (dx + dw > mWidth)
			dw = mWidth - dx;
		if (dy + dh > mHeight)
			dh = mHeight - dy;

		// Après clipping il peut ne rien rester
		if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
			return true;

		// ── Sélection du noyau selon le besoin de scaling ─────────────────────
		if (sw == dw && sh == dh) {
			// Pas de scaling : copie directe ligne par ligne
			BlitRegionDirect(src, sx, sy, sw, sh, dx, dy);
		} else {
			// Scaling : interpolation bilinéaire
			BlitRegionScaled(src, sx, sy, sw, sh, dx, dy, dw, dh);
		}
		return true;
	}

	// ═════════════════════════════════════════════════════════════════════════════
	//  NkImage — BlitRegion (sous-région src → sous-région dst, avec scale)
	// ═════════════════════════════════════════════════════════════════════════════

	/**
	 * Copie une sous-région de `src` (srcRegion) vers une sous-région de *this
	 * (dstRegion) avec redimensionnement bilinéaire si les tailles diffèrent.
	 *
	 * Cas d'usage typiques :
	 *   1. Scale simple      : srcRegion = pleine image, dstRegion = zone cible
	 *   2. Sprite sheet      : srcRegion = frame, dstRegion = position dans l'atlas
	 *   3. Thumbnail partiel : srcRegion = zone d'intérêt, dstRegion = miniature
	 *
	 * Comportement :
	 *   - Si srcRegion est vide (w==0 || h==0) → utilise l'image source entière.
	 *   - Si dstRegion est vide (w==0 || h==0) → utilise *this entier.
	 *   - Si les tailles source et destination sont identiques → copie pixel-perfect
	 *     (pas d'interpolation, plus rapide).
	 *   - Sinon → interpolation bilinéaire pour le scaling.
	 *   - Les deux images DOIVENT avoir le même format pixel.
	 *   - Les régions sont clippées aux bornes de leurs images respectives.
	 *   - Formats HDR (float) : interpolation bilinéaire sur les floats directement.
	 *
	 * @param src        Image source.
	 * @param srcRegion  Région à lire dans src (NkIntRect). Vide = image entière.
	 * @param dstRegion  Région à écrire dans *this (NkIntRect). Vide = *this entier.
	 * @param filter     Filtre d'interpolation pour le scaling
	 *                   (NK_ResizeFilter_Nearest ou NK_ResizeFilter_Bilinear, défaut NK_ResizeFilter_Bilinear).
	 * @return true si l'opération a réussi.
	 */
	bool NkImage::BlitRegion(const NkImage &src, const math::NkIntRect &srcRegion, const math::NkIntRect &dstRegion,
							 NkResizeFilter filter) noexcept {
		if (!IsValid() || !src.IsValid())
			return false;
		if (mFormat != src.mFormat)
			return false;

		// ── Résolution des régions (vide → image entière) ─────────────────────────

		int32 sX = srcRegion.left;
		int32 sY = srcRegion.top;
		int32 sW = (srcRegion.width > 0) ? srcRegion.width : src.mWidth;
		int32 sH = (srcRegion.height > 0) ? srcRegion.height : src.mHeight;

		int32 dX = dstRegion.left;
		int32 dY = dstRegion.top;
		int32 dW = (dstRegion.width > 0) ? dstRegion.width : mWidth;
		int32 dH = (dstRegion.height > 0) ? dstRegion.height : mHeight;

		// ── Clamp des régions aux bornes de leurs images ──────────────────────────

		// Source : ne peut pas déborder au-delà des bords de src
		if (sX < 0) {
			sW += sX;
			sX = 0;
		}
		if (sY < 0) {
			sH += sY;
			sY = 0;
		}
		if (sX + sW > src.mWidth)
			sW = src.mWidth - sX;
		if (sY + sH > src.mHeight)
			sH = src.mHeight - sY;

		// Destination : ne peut pas déborder au-delà des bords de *this
		if (dX < 0) {
			dW += dX;
			dX = 0;
		}
		if (dY < 0) {
			dH += dY;
			dY = 0;
		}
		if (dX + dW > mWidth)
			dW = mWidth - dX;
		if (dY + dH > mHeight)
			dH = mHeight - dY;

		// Après clamp, rien à faire
		if (sW <= 0 || sH <= 0 || dW <= 0 || dH <= 0)
			return true;

		const int32 bpp = BytesPP();

		// ── Copie directe si les tailles coïncident (pixel-perfect) ───────────────

		if (sW == dW && sH == dH) {
			const int32 rowBytes = sW * bpp;
			for (int32 row = 0; row < sH; ++row) {
				NkImageCopyBytes(RowPtr(dY + row) + dX * bpp, src.RowPtr(sY + row) + sX * bpp, rowBytes);
			}
			return true;
		}

		// ── Scaling avec interpolation ────────────────────────────────────────────
		//
		// Principe : pour chaque pixel de destination (dx, dy), calcule la
		// coordonnée fractionnaire correspondante dans la région source.
		// Le facteur de scale est : srcSize / dstSize (peut être > 1 ou < 1).
		//
		// Coordonnée source fractionnaire :
		//   fx = sX + (x + 0.5) * (sW / dW) - 0.5
		//   fy = sY + (y + 0.5) * (sH / dH) - 0.5
		// Le +0.5/-0.5 centre l'échantillon au milieu du pixel de destination.

		const float32 scaleX = float32(sW) / float32(dW);
		const float32 scaleY = float32(sH) / float32(dH);

		if (filter == NkResizeFilter::NK_ResizeFilter_Area && !IsHDR()) {
			// ── Moyenne par cellule (« area averaging »), pondérée par l'alpha ────
			//
			// Principe. Réduire une image, c'est remplacer chaque cellule de
			// scaleX x scaleY pixels sources par UN pixel. L'échantillonnage
			// bilinéaire ne lit que 4 voisins : quand scale > 2 il saute des pixels
			// (crénelage). La moyenne de TOUS les pixels de la cellule est le filtre
			// « boîte » exact : chaque pixel source pèse 1 dans la cellule.
			//
			// Pondération par l'alpha. Un pixel transparent n'a pas de couleur
			// propre (son RGB est arbitraire, souvent la couleur du fond). Si on
			// moyennait RGB sans pondérer, un contour d'aliment sur fond blanc
			// transparent verrait un halo blanc. On calcule donc, avec a_i l'alpha
			// du pixel i et c_i sa couleur,
			//     C = somme(c_i * a_i) / somme(a_i)       (couleur « prémultipliée »)
			//     A = somme(a_i) / N                      (alpha moyen de la cellule)
			// Si somme(a_i) = 0 la cellule est entièrement transparente : on garde
			// la moyenne simple des couleurs (sans importance, alpha = 0).
			// Formats sans alpha (GRAY8, RGB24) : tous les poids valent 1.
			const int32 ch = Channels();
			const bool aAlpha = (ch == 2 || ch == 4);
			const int32 nColor = aAlpha ? ch - 1 : ch;
			for (int32 dy = 0; dy < dH; ++dy) {
				const int32 y0 = sY + int32(float32(dy) * scaleY);
				int32 y1 = sY + int32(float32(dy + 1) * scaleY + 0.999999f);
				if (y1 <= y0)
					y1 = y0 + 1;
				if (y1 > src.mHeight)
					y1 = src.mHeight;
				uint8 *dstRow = RowPtr(dY + dy) + dX * bpp;
				for (int32 dx = 0; dx < dW; ++dx) {
					const int32 x0 = sX + int32(float32(dx) * scaleX);
					int32 x1 = sX + int32(float32(dx + 1) * scaleX + 0.999999f);
					if (x1 <= x0)
						x1 = x0 + 1;
					if (x1 > src.mWidth)
						x1 = src.mWidth;
					float64 sumC[3] = {0.0, 0.0, 0.0};
					float64 sumCFull[3] = {0.0, 0.0, 0.0}; // moyenne non pondérée (repli)
					float64 sumA = 0.0;
					int32 n = 0;
					for (int32 yy = y0; yy < y1; ++yy) {
						const uint8 *row = src.RowPtr(yy);
						for (int32 xx = x0; xx < x1; ++xx) {
							const uint8 *p = row + xx * bpp;
							const float64 a = aAlpha ? float64(p[nColor]) : 255.0;
							for (int32 c = 0; c < nColor; ++c) {
								sumC[c] += float64(p[c]) * a;
								sumCFull[c] += float64(p[c]);
							}
							sumA += a;
							++n;
						}
					}
					uint8 *dp = dstRow + dx * bpp;
					if (n == 0) {
						continue;
					}
					for (int32 c = 0; c < nColor; ++c) {
						const float64 v = (sumA > 0.0) ? sumC[c] / sumA : sumCFull[c] / float64(n);
						dp[c] = uint8(v + 0.5);
					}
					if (aAlpha) {
						dp[nColor] = uint8(sumA / float64(n) + 0.5);
					}
				}
			}
			return true;
		}

		if (filter == NkResizeFilter::NK_ResizeFilter_Lanczos_3 && !IsHDR() && bpp == Channels() && bpp <= 4) {
			// ── Lanczos-3, separable (27/11/2026, pour NKORA) ─────────────
			//
			// Avant : NK_ResizeFilter_Lanczos_3 tombait sur le bilineaire (4 voisins, « pas encore
			// implemente ») : en reduction au-dela de 2 il saute des pixels (crenelage),
			// et NKORA, qui met les boutons de sa direction artistique a la taille de
			// l'ecran, en sortait des bords qui s'ecartaient de la source.
			//
			// Le filtre : L(x) = sinc(x) sinc(x / 3) pour |x| < 3, 0 au-dela. En
			// REDUCTION (scale > 1) le noyau s'elargit du facteur de reduction (support
			// 3 x scale), sinon il ne filtre rien de ce qu'il saute ; en agrandissement
			// il garde son support de 3. Chaque pixel de destination est la somme
			// normalisee des pixels sources sous son noyau, centre en (d + 0.5) x scale.
			// C'est la convention de Pillow (Image.LANCZOS), la reference du banc.
			//
			// Alpha : comme Pillow et comme NK_ResizeFilter_Area, la couleur est filtree
			// PREMULTIPLIEE (c x a), puis divisee par l'alpha filtre : un bord
			// transparent ne deteint pas sa couleur arbitraire sur le bord opaque.
			// Deux passes en flottants (horizontale puis verticale), arrondi a la fin.
			const int32 ch = Channels();
			const bool aAlpha = (ch == 2 || ch == 4);
			const int32 nColor = aAlpha ? ch - 1 : ch;
			const auto lanczos = [](float64 x) -> float64 {
				static constexpr float64 PI_L = 3.14159265358979323846;
				if (x < 0.0) {
					x = -x;
				}
				if (x >= 3.0) {
					return 0.0;
				}
				if (x < 1e-8) {
					return 1.0;
				}
				const float64 px = PI_L * x;
				return 3.0 * math::NkSin(px) * math::NkSin(px / 3.0) / (px * px);
			};

			// Les poids d'un axe : pour chaque pixel de destination, [premier, nombre)
			// et ses poids normalises, ranges a la suite (au plus `kernelWidth` par pixel).
			struct Axis {
					int32 *first = nullptr;
					int32 *count = nullptr;
					float64 *weight = nullptr;
					int32 kernelWidth = 0;
			};

			const auto buildAxis = [&lanczos](int32 start, int32 sizeSrc, int32 sizeDst, int32 limitSrc,
											  Axis &a) -> bool {
				const float64 scale = float64(sizeSrc) / float64(sizeDst);
				const float64 filterScale = scale > 1.0 ? scale : 1.0;
				const float64 support = 3.0 * filterScale;
				a.kernelWidth = int32(support * 2.0) + 3;
				a.first = static_cast<int32 *>(NkImageAlloc(usize(sizeDst) * sizeof(int32)));
				a.count = static_cast<int32 *>(NkImageAlloc(usize(sizeDst) * sizeof(int32)));
				a.weight = static_cast<float64 *>(NkImageAlloc(usize(sizeDst) * usize(a.kernelWidth) * sizeof(float64)));
				if (a.first == nullptr || a.count == nullptr || a.weight == nullptr) {
					return false;
				}
				for (int32 d = 0; d < sizeDst; ++d) {
					const float64 centre = (float64(d) + 0.5) * scale;
					int32 x0 = int32(centre - support + 0.5);
					int32 x1 = int32(centre + support + 0.5);
					if (x0 < 0) {
						x0 = 0;
					}
					if (x1 > sizeSrc) {
						x1 = sizeSrc;
					}
					if (start + x1 > limitSrc) {
						x1 = limitSrc - start;
					}
					if (x1 - x0 > a.kernelWidth) {
						x1 = x0 + a.kernelWidth;
					}
					float64 *w = a.weight + usize(d) * usize(a.kernelWidth);
					float64 sum = 0.0;
					for (int32 k = 0; k < x1 - x0; ++k) {
						w[k] = lanczos((float64(x0 + k) - centre + 0.5) / filterScale);
						sum += w[k];
					}
					for (int32 k = 0; k < x1 - x0; ++k) {
						w[k] = sum != 0.0 ? w[k] / sum : 0.0;
					}
					a.first[d] = start + x0;
					a.count[d] = x1 - x0 > 0 ? x1 - x0 : 0;
				}
				return true;
			};
			const auto freeAxis = [](Axis &a) {
				NkImageFree(a.first);
				NkImageFree(a.count);
				NkImageFree(a.weight);
			};
			// Chaque passe rend des OCTETS (arrondis, bornes a 0..255), comme Pillow : ses lobes negatifs ne
			// depassent pas d'une passe a l'autre. Mesure (tn25/lanczos_essai.py, 16x8 -> 7x5) : sans cette
			// quantification, 12 niveaux d'ecart a Pillow sur la couleur et 7 sur l'alpha ; avec, 2 et 0.
			const auto quantize = [](float64 v) -> float64 {
				return v <= 0.0 ? 0.0 : (v >= 255.0 ? 255.0 : float64(int32(v + 0.5)));
			};
			Axis ax, ay;
			bool ok = buildAxis(sX, sW, dW, src.mWidth, ax) && buildAxis(sY, sH, dH, src.mHeight, ay);
			// la passe horizontale : sH lignes de dW pixels, premultipliees, en flottants
			float64 *pass =
				ok ? static_cast<float64 *>(NkImageAlloc(usize(sH) * usize(dW) * usize(ch) * sizeof(float64))) : nullptr;
			ok = ok && pass != nullptr;
			if (ok) {
				for (int32 y = 0; y < sH; ++y) {
					const uint8 *row = src.RowPtr(sY + y);
					for (int32 d = 0; d < dW; ++d) {
						const float64 *w = ax.weight + usize(d) * usize(ax.kernelWidth);
						float64 acc[4] = {0.0, 0.0, 0.0, 0.0};
						for (int32 k = 0; k < ax.count[d]; ++k) {
							const uint8 *p = row + (ax.first[d] + k) * bpp;
							const float64 a = aAlpha ? float64(p[nColor]) / 255.0 : 1.0;
							for (int32 c = 0; c < nColor; ++c) {
								acc[c] += w[k] * float64(p[c]) * a;
							}
							if (aAlpha) {
								acc[nColor] += w[k] * float64(p[nColor]);
							}
						}
						float64 *o = pass + (usize(y) * usize(dW) + usize(d)) * usize(ch);
						for (int32 c = 0; c < ch; ++c) {
							o[c] = quantize(acc[c]);
						}
					}
				}
				// la passe verticale, puis la couleur divisee par l'alpha filtre, arrondie
				for (int32 dy = 0; dy < dH; ++dy) {
					const float64 *w = ay.weight + usize(dy) * usize(ay.kernelWidth);
					uint8 *dstRow = RowPtr(dY + dy) + dX * bpp;
					for (int32 d = 0; d < dW; ++d) {
						float64 acc[4] = {0.0, 0.0, 0.0, 0.0};
						for (int32 k = 0; k < ay.count[dy]; ++k) {
							const float64 *p = pass + (usize(ay.first[dy] - sY + k) * usize(dW) + usize(d)) * usize(ch);
							for (int32 c = 0; c < ch; ++c) {
								acc[c] += w[k] * p[c];
							}
						}
						const auto byte = [](float64 v) -> uint8 {
							return v <= 0.0 ? uint8(0) : (v >= 255.0 ? uint8(255) : uint8(v + 0.5));
						};
						uint8 *dp = dstRow + d * bpp;
						for (int32 c = 0; c < ch; ++c) {
							acc[c] = quantize(acc[c]);
						}
						const float64 alpha = aAlpha ? acc[nColor] : 255.0;
						for (int32 c = 0; c < nColor; ++c) {
							dp[c] = alpha > 0.0 ? byte(acc[c] * 255.0 / alpha) : uint8(0);
						}
						if (aAlpha) {
							dp[nColor] = byte(alpha);
						}
					}
				}
			}
			NkImageFree(pass);
			freeAxis(ax);
			freeAxis(ay);
			return ok;
		}

		if (filter == NkResizeFilter::NK_ResizeFilter_Nearest) {
			// ── Plus proche voisin ────────────────────────────────────────────────
			for (int32 dy = 0; dy < dH; ++dy) {
				// Coordonnée source Y : arrondi au pixel le plus proche
				const int32 sy2 = sY + int32((dy + 0.5f) * scaleY);
				const int32 syC = (sy2 < 0) ? 0 : (sy2 >= src.mHeight ? src.mHeight - 1 : sy2);

				uint8 *dstRow = RowPtr(dY + dy) + dX * bpp;
				const uint8 *srcRow = src.RowPtr(syC);

				for (int32 dx = 0; dx < dW; ++dx) {
					const int32 sx2 = sX + int32((dx + 0.5f) * scaleX);
					const int32 sxC = (sx2 < 0) ? 0 : (sx2 >= src.mWidth ? src.mWidth - 1 : sx2);
					NkImageCopyBytes(dstRow + dx * bpp, srcRow + sxC * bpp, bpp);
				}
			}

		} else {
			// ── Bilinéaire (défaut pour NK_ResizeFilter_Bilinear, NK_ResizeFilter_Bicubic, NK_ResizeFilter_Lanczos_3)
			// ─────
			//
			// Note : NK_ResizeFilter_Bicubic et NK_ResizeFilter_Lanczos_3 ne sont pas encore implémentés ici.
			// Ils tombent en fallback bilinéaire, ce qui est correct et safe.
			// L'implémentation bicubique/lanczos peut être ajoutée sans changer
			// l'interface : il suffit d'un switch sur `filter` ici.
			//
			// Bilinéaire : interpolation sur 4 voisins (p00, p10, p01, p11).
			// Pour les formats HDR (float), on travaille directement sur les floats.

			const bool isHDR = IsHDR();
			// bppF = nombre de float32 par pixel pour les formats HDR
			const int32 bppF = bpp / int32(sizeof(float32));

			for (int32 dy = 0; dy < dH; ++dy) {
				const float32 fy = sY + (dy + 0.5f) * scaleY - 0.5f;
				const int32 y0 = int32(fy);
				const float32 yt = fy - float32(y0);
				// Clamp des indices sources aux bornes de src
				const int32 sy0 = (y0 < 0) ? 0 : (y0 >= src.mHeight ? src.mHeight - 1 : y0);
				const int32 sy1 = (y0 + 1 < src.mHeight) ? y0 + 1 : sy0;

				uint8 *dstRow = RowPtr(dY + dy) + dX * bpp;

				for (int32 dx = 0; dx < dW; ++dx) {
					const float32 fx = sX + (dx + 0.5f) * scaleX - 0.5f;
					const int32 x0 = int32(fx);
					const float32 xt = fx - float32(x0);
					const int32 sx0 = (x0 < 0) ? 0 : (x0 >= src.mWidth ? src.mWidth - 1 : x0);
					const int32 sx1 = (x0 + 1 < src.mWidth) ? x0 + 1 : sx0;

					uint8 *dp = dstRow + dx * bpp;

					if (isHDR) {
						// ── Interpolation bilinéaire sur float32 ─────────────────
						const float32 *p00 = reinterpret_cast<const float32 *>(src.RowPtr(sy0) + sx0 * bpp);
						const float32 *p10 = reinterpret_cast<const float32 *>(src.RowPtr(sy0) + sx1 * bpp);
						const float32 *p01 = reinterpret_cast<const float32 *>(src.RowPtr(sy1) + sx0 * bpp);
						const float32 *p11 = reinterpret_cast<const float32 *>(src.RowPtr(sy1) + sx1 * bpp);
						float32 *out = reinterpret_cast<float32 *>(dp);
						for (int32 c = 0; c < bppF; ++c) {
							out[c] = p00[c] * (1.0f - xt) * (1.0f - yt) + p10[c] * xt * (1.0f - yt) +
									 p01[c] * (1.0f - xt) * yt + p11[c] * xt * yt;
						}
					} else {
						// ── Interpolation bilinéaire sur uint8 ───────────────────
						const uint8 *p00 = src.RowPtr(sy0) + sx0 * bpp;
						const uint8 *p10 = src.RowPtr(sy0) + sx1 * bpp;
						const uint8 *p01 = src.RowPtr(sy1) + sx0 * bpp;
						const uint8 *p11 = src.RowPtr(sy1) + sx1 * bpp;
						for (int32 c = 0; c < bpp; ++c) {
							float32 v = float32(p00[c]) * (1.0f - xt) * (1.0f - yt) +
										float32(p10[c]) * xt * (1.0f - yt) + float32(p01[c]) * (1.0f - xt) * yt +
										float32(p11[c]) * xt * yt;
							// Arrondi correct avec clamp [0, 255]
							dp[c] = uint8(v < 0.0f ? 0 : (v > 255.0f ? 255 : v + 0.5f));
						}
					}
				}
			}
		}
		return true;
	}

	// =========================================================================
	//  §21  NkImage — Crop
	// =========================================================================

	/**
	 * Retourne une sous-région de l'image comme nouvelle image allouée.
	 *
	 * La région (x, y, w, h) doit être entièrement dans les bornes de l'image.
	 * Utilise Alloc + copie ligne par ligne pour respecter le stride.
	 *
	 * @return Nouvelle image owning, ou nullptr si la région est invalide.
	 */
	NkImage NkImage::Crop(int32 x, int32 y, int32 w, int32 h) const noexcept {
		NkImage dst;
		if (!IsValid())
			return dst;
		if (x < 0 || y < 0 || w <= 0 || h <= 0)
			return dst;
		if (x + w > mWidth || y + h > mHeight)
			return dst;

		dst = Alloc(w, h, mFormat);
		if (!dst.IsValid())
			return dst;

		const int32 bpp = BytesPP();
		const int32 rowBytes = w * bpp;
		for (int32 row = 0; row < h; ++row) {
			NkImageCopyBytes(dst.RowPtr(row), RowPtr(y + row) + x * bpp, rowBytes);
		}
		dst.mSrcFmt = mSrcFmt;
		return dst;
	}

	// =========================================================================
	//  §22  NkImage — Resize
	// =========================================================================

	/**
	 * Redimensionne l'image à (nw × nh) pixels.
	 * Retourne une nouvelle image owning.
	 *
	 * Implémentation :
	 *   NK_ResizeFilter_Nearest  : accès direct au pixel le plus proche (O(nw*nh)).
	 *   NK_ResizeFilter_Bilinear : interpolation sur 4 voisins avec pondération bilinéaire.
	 *   NK_ResizeFilter_Bicubic, NK_ResizeFilter_Lanczos_3 : fallback bilinéaire (non encore implémentés).
	 *   NK_ResizeFilter_Area : moyenne par cellule pondérée par l'alpha (formats 8 bits).
	 *
	 * Les coordonnées sources fractionnaires sont centrées sur les pixels
	 * (+0.5/-0.5) pour éviter le décalage d'un demi-pixel aux bords.
	 */
	NkImage NkImage::Resize(int32 nw, int32 nh, NkResizeFilter f) const noexcept {
		NkImage dst;
		if (!IsValid() || nw <= 0 || nh <= 0)
			return dst;

		// BlitRegion gere tous les cas : meme format, meme taille -> copie,
		// tailles differentes -> scaling. On cree la destination et on delegue.
		dst = Alloc(nw, nh, mFormat);
		if (!dst.IsValid())
			return dst;

		math::NkIntRect srcFull{0, 0, mWidth, mHeight};
		math::NkIntRect dstFull{0, 0, nw, nh};

		if (!dst.BlitRegion(*this, srcFull, dstFull, f)) {
			dst.Unload(); // rend l'image invalide sans toucher au struct
			return dst;
		}
		dst.mSrcFmt = mSrcFmt;
		return dst;
	}

	// =========================================================================
	// ReduceHalf — le niveau de mipmap suivant, par moyenne de blocs 2x2
	// =========================================================================
	NkImage NkImage::ReduceHalf() const noexcept {
		NkImage dst;
		if (!IsValid())
			return dst;
		if (mWidth <= 1 && mHeight <= 1)
			return dst; // pas de niveau suivant

		const int32 nw = (mWidth > 1) ? (mWidth / 2) : 1;
		const int32 nh = (mHeight > 1) ? (mHeight / 2) : 1;

		dst = Alloc(nw, nh, mFormat);
		if (!dst.IsValid())
			return dst;
		dst.mSrcFmt = mSrcFmt;

		const int32 ch = ChannelsOf(mFormat);
		const bool floatImage = (mFormat == NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F ||
								 mFormat == NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F);

		for (int32 y = 0; y < nh; ++y) {
			// Les deux lignes sources du bloc. Sur une hauteur impaire la
			// seconde est repliee sur la derniere ligne existante.
			const int32 y0 = (mHeight > 1) ? (y * 2) : 0;
			const int32 y1 = (y0 + 1 < mHeight) ? (y0 + 1) : y0;
			const uint8 *r0 = RowPtr(y0);
			const uint8 *r1 = RowPtr(y1);
			uint8 *rd = dst.RowPtr(y);

			for (int32 x = 0; x < nw; ++x) {
				const int32 x0 = (mWidth > 1) ? (x * 2) : 0;
				const int32 x1 = (x0 + 1 < mWidth) ? (x0 + 1) : x0;

				if (floatImage) {
					const float32 *a = reinterpret_cast<const float32 *>(r0) + usize(x0) * ch;
					const float32 *b = reinterpret_cast<const float32 *>(r0) + usize(x1) * ch;
					const float32 *c = reinterpret_cast<const float32 *>(r1) + usize(x0) * ch;
					const float32 *d = reinterpret_cast<const float32 *>(r1) + usize(x1) * ch;
					float32 *o = reinterpret_cast<float32 *>(rd) + usize(x) * ch;
					for (int32 k = 0; k < ch; ++k)
						o[k] = (a[k] + b[k] + c[k] + d[k]) * 0.25f;
				} else {
					const uint8 *a = r0 + usize(x0) * ch;
					const uint8 *b = r0 + usize(x1) * ch;
					const uint8 *c = r1 + usize(x0) * ch;
					const uint8 *d = r1 + usize(x1) * ch;
					uint8 *o = rd + usize(x) * ch;
					for (int32 k = 0; k < ch; ++k) {
						// Arrondi au plus proche : + 2 avant la division par 4.
						const uint32 s = uint32(a[k]) + uint32(b[k]) + uint32(c[k]) + uint32(d[k]) + 2u;
						o[k] = uint8(s / 4u);
					}
				}
			}
		}
		return dst;
	}

} // namespace nkentseu
