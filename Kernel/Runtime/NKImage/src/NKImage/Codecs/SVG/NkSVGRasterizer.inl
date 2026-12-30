/**
 * @file NkSVGRasterizer.inl
 * @brief Le rasteriseur du codec SVG (SECTION 9, première partie) : balayage par lignes anticrénelé, peinture
 *        des dégradés et des motifs, pose des <image>, RasterizeShape.
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme, après NkSVGParser.inl : il ne se
 *       compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ─────────────────────────────────────────────────────────────────────────────
		// SECTION 9 : Rasterizer scanline AA (supersample 2x)
		// ─────────────────────────────────────────────────────────────────────────────

		struct NkScanEdge {
				float32 x;
				int32 dir;
		};

		// ─────────────────────────────────────────────────────────────────────────────
		// LA PEINTURE D'UN DEGRADE : ON VA DU PIXEL VERS LE DEGRADE, jamais l'inverse
		// -----------------------------------------------------------------------------
		// L'ancienne version transportait la GEOMETRIE du degrade (deux points, ou un
		// centre et un rayon) vers l'espace des pixels. Ca marche tant que la matrice
		// ne fait que translater et mettre a l'echelle -- et ca ment des qu'elle
		// tourne ou cisaille : un cercle transporte par trois nombres redevient un
		// cercle, alors qu'il doit devenir une ELLIPSE. C'est aussi pour ca que
		// `gradientTransform` etait silencieusement IGNORE en objectBoundingBox.
		//
		// Ici on garde le degrade dans SON espace et on y ramene chaque pixel par une
		// matrice inverse. Consequences, toutes gratuites : gradientTransform vaut
		// dans les DEUX modes d'unites, une ellipse est une ellipse, et le foyer
		// (fx/fy) se pose sans cas particulier.
		// ─────────────────────────────────────────────────────────────────────────────
		struct NkGradPaint {
				NkGradKind kind = NkGradKind::NK_GradKind_Linear;
				NkGradSpread spread = NkGradSpread::NK_GradSpread_Pad;
				const NkGradStop *stops = nullptr;
				int32 nStops = 0;
				NkSVGTransform inv;						///< pixel -> espace du degrade
				float32 x1 = 0, y1 = 0, x2 = 1, y2 = 0; // linear, dans SON espace
				float32 cx = 0, cy = 0, r = 1;			// radial, dans SON espace
				float32 fx = 0, fy = 0;					// le foyer
		};

		/// @brief Peinture par MOTIF : une tuile deja rasterisee, plus la matrice qui ramene
		/// un pixel dans l'espace du motif. Le carrelage est un simple modulo.
		struct NkPatternPaint {
				const NkImage *tile = nullptr;
				NkSVGTransform inv;	   ///< pixel -> espace du motif
				float32 periodX = 1.f; ///< la periode, en pixels de la tuile
				float32 periodY = 1.f;
		};

		/// @brief Lerp deux couleurs (composantes + alpha).
		NkSVGColor LerpStopColor(const NkSVGColor &a, const NkSVGColor &b, float32 f) noexcept {
			if (f < 0.f)
				f = 0.f;
			if (f > 1.f)
				f = 1.f;
			NkSVGColor c;
			c.r = (uint8)((float32)a.r + ((float32)b.r - (float32)a.r) * f);
			c.g = (uint8)((float32)a.g + ((float32)b.g - (float32)a.g) * f);
			c.b = (uint8)((float32)a.b + ((float32)b.b - (float32)a.b) * f);
			c.a = (uint8)((float32)a.a + ((float32)b.a - (float32)a.a) * f);
			c.none = false;
			return c;
		}

		/// @brief Evalue la couleur du gradient au pixel (px,py).
		NkSVGColor EvalGrad(const NkGradPaint &gp, float32 px, float32 py) noexcept {
			if (gp.nStops <= 0)
				return NkSVGColor::Transparent();
			// le pixel, ramene dans l'espace ou le degrade est decrit
			gp.inv.Apply(px, py);
			float32 t;
			if (gp.kind == NkGradKind::NK_GradKind_Linear) {
				const float32 dx = gp.x2 - gp.x1, dy = gp.y2 - gp.y1;
				const float32 l2 = dx * dx + dy * dy;
				t = (l2 > 1e-9f) ? ((px - gp.x1) * dx + (py - gp.y1) * dy) / l2 : 0.f;
			} else if (gp.r <= 1e-6f) {
				t = 1.f;
			} else {
				// LE FOYER (SVG 1.1 §13.2.3) : le degrade court du foyer F vers le
				// cercle, le long du rayon qui passe par le pixel. On cherche le
				// scalaire k tel que F + k (P - F) touche le cercle ; la valeur du
				// degrade est alors 1/k. Foyer au centre -> on retombe exactement sur
				// la distance normalisee, sans cas particulier.
				const float32 dx = px - gp.fx, dy = py - gp.fy;
				const float32 fcx = gp.fx - gp.cx, fcy = gp.fy - gp.cy;
				const float32 a = dx * dx + dy * dy;
				if (a <= 1e-12f) {
					t = 0.f;
				} else {
					const float32 b = dx * fcx + dy * fcy;
					const float32 c = fcx * fcx + fcy * fcy - gp.r * gp.r;
					float32 disc = b * b - a * c;
					if (disc < 0.f)
						disc = 0.f;
					const float32 k = (-b + math::NkSqrt(disc)) / a;
					t = (k > 1e-6f) ? (1.f / k) : 1.f;
				}
			}
			// spreadMethod.
			if (gp.spread == NkGradSpread::NK_GradSpread_Pad) {
				if (t < 0.f)
					t = 0.f;
				if (t > 1.f)
					t = 1.f;
			} else if (gp.spread == NkGradSpread::NK_GradSpread_Repeat) {
				t = t - math::NkFloor(t);
			} else { // Reflect
				float32 u = math::NkFabs(t);
				u = u - 2.f * math::NkFloor(u * 0.5f);
				if (u > 1.f)
					u = 2.f - u;
				t = u;
			}
			// Echantillonne les stops (supposes tries par offset croissant).
			if (t <= gp.stops[0].offset)
				return gp.stops[0].color;
			if (t >= gp.stops[gp.nStops - 1].offset)
				return gp.stops[gp.nStops - 1].color;
			for (int32 i = 0; i < gp.nStops - 1; ++i) {
				const float32 o0 = gp.stops[i].offset;
				const float32 o1 = gp.stops[i + 1].offset;
				if (t <= o1) {
					const float32 seg = o1 - o0;
					const float32 f = (seg > 1e-6f) ? (t - o0) / seg : 0.f;
					return LerpStopColor(gp.stops[i].color, gp.stops[i + 1].color, f);
				}
			}
			return gp.stops[gp.nStops - 1].color;
		}

		/// @brief Inverse d'une affine [a c e ; b d f]. @return false si degeneree (det ~ 0).
		bool Invert(const NkSVGTransform &m, NkSVGTransform &out) noexcept {
			const float32 det = m.a * m.d - m.b * m.c;
			if (math::NkFabs(det) < 1e-12f)
				return false;
			const float32 inv = 1.f / det;
			out.a = m.d * inv;
			out.b = -m.b * inv;
			out.c = -m.c * inv;
			out.d = m.a * inv;
			out.e = (m.c * m.f - m.d * m.e) * inv;
			out.f = (m.b * m.e - m.a * m.f) * inv;
			return true;
		}

		/// @brief Echantillon BILINEAIRE (bord repete) d'une image RGBA, en pixels source.
		void SampleBilinear(const NkImage &src, float32 fx, float32 fy, float32 out[4]) noexcept {
			const int32 w = src.Width(), h = src.Height(), ch = src.Channels();
			const uint8 *px = src.Pixels();
			float32 sx = fx - 0.5f, sy = fy - 0.5f;
			int32 x0 = (int32)math::NkFloor(sx), y0 = (int32)math::NkFloor(sy);
			const float32 tx = sx - (float32)x0, ty = sy - (float32)y0;
			int32 x1 = x0 + 1, y1 = y0 + 1;
			auto bound = [](int32 v, int32 hi) {
				// Indice ramené dans [0, hi - 1].
				return v < 0 ? 0 : (v >= hi ? hi - 1 : v);
			};
			x0 = bound(x0, w);
			x1 = bound(x1, w);
			y0 = bound(y0, h);
			y1 = bound(y1, h);
			const int32 st = src.Stride();
			auto read = [&](int32 x, int32 y, float32 c[4]) {
				const uint8 *p = px + (usize)y * (usize)st + (usize)x * (usize)ch;
				c[0] = (float32)p[0];
				c[1] = (float32)(ch > 1 ? p[1] : p[0]);
				c[2] = (float32)(ch > 2 ? p[2] : p[0]);
				c[3] = (float32)(ch > 3 ? p[3] : 255);
			};
			float32 c00[4], c10[4], c01[4], c11[4];
			read(x0, y0, c00);
			read(x1, y0, c10);
			read(x0, y1, c01);
			read(x1, y1, c11);
			for (int32 k = 0; k < 4; ++k) {
				const float32 h0 = c00[k] + (c10[k] - c00[k]) * tx;
				const float32 h1 = c01[k] + (c11[k] - c01[k]) * tx;
				out[k] = h0 + (h1 - h0) * ty;
			}
		}

		// ─────────────────────────────────────────────────────────────────────────────
		// LA POSE D'UNE <image> : on balaie la BOITE TRANSFORMEE et, pour chaque pixel,
		// on revient dans l'espace utilisateur par l'INVERSE de la matrice totale. Un
		// aller (image -> ecran) aurait laisse des trous des que la matrice tourne ou
		// agrandit ; le retour n'en laisse aucun, et il donne la rotation gratuitement.
		// Les bords sont anticreneles par 2x2 sous-echantillons -- le seul endroit ou
		// une image posee de biais se juge.
		// ─────────────────────────────────────────────────────────────────────────────
		void RasterizeImage(NkImage &dst, const NkShape &sh, const NkImage &src, const NkSVGTransform &total) noexcept {
			if (!src.IsValid() || !sh.style.visible)
				return;
			NkSVGTransform inv;
			if (!Invert(total, inv))
				return;
			const float32 alphaGlobal = sh.style.opacity * sh.style.fillOpacity;
			if (alphaGlobal <= 0.f)
				return;

			const int32 W = dst.Width(), H = dst.Height();
			// bbox du quad deja transforme (les points de la shape sont en destination)
			float32 minx = 1e30f, miny = 1e30f, maxx = -1e30f, maxy = -1e30f;
			for (uint32 i = 0; i < sh.xs.Size(); ++i) {
				if (sh.xs[i] < minx)
					minx = sh.xs[i];
				if (sh.xs[i] > maxx)
					maxx = sh.xs[i];
				if (sh.ys[i] < miny)
					miny = sh.ys[i];
				if (sh.ys[i] > maxy)
					maxy = sh.ys[i];
			}
			int32 x0 = (int32)math::NkFloor(minx), x1 = (int32)math::NkCeil(maxx);
			int32 y0 = (int32)math::NkFloor(miny), y1 = (int32)math::NkCeil(maxy);
			if (x0 < 0)
				x0 = 0;
			if (y0 < 0)
				y0 = 0;
			if (x1 > W)
				x1 = W;
			if (y1 > H)
				y1 = H;
			if (x0 >= x1 || y0 >= y1)
				return;

			const float32 nw = (float32)src.Width(), nh = (float32)src.Height();
			if (nw <= 0.f || nh <= 0.f)
				return;
			// preserveAspectRatio : l'echelle image -> boite, et le centrage.
			float32 scale = 1.f, offx = 0.f, offy = 0.f, scaleY = 1.f;
			if (sh.fit == NkFitKind::NK_FitKind_None) {
				scale = sh.iw / nw;
				scaleY = sh.ih / nh;
			} else {
				const float32 sx = sh.iw / nw, sy = sh.ih / nh;
				scale = (sh.fit == NkFitKind::NK_FitKind_Meet) ? (sx < sy ? sx : sy) : (sx > sy ? sx : sy);
				scaleY = scale;
				// LES NEUF ALIGNEMENTS : Min cale au bord, Max a l'autre, Mid centre.
				const float32 remainingX = sh.iw - nw * scale, remainingY = sh.ih - nh * scaleY;
				offx = (sh.alignX == NkAlign::NK_Align_Min)
						   ? 0.f
						   : ((sh.alignX == NkAlign::NK_Align_Max) ? remainingX : remainingX * 0.5f);
				offy = (sh.alignY == NkAlign::NK_Align_Min)
						   ? 0.f
						   : ((sh.alignY == NkAlign::NK_Align_Max) ? remainingY : remainingY * 0.5f);
			}

			uint8 *pixels = dst.Pixels();
			const int32 stride = dst.Stride();
			for (int32 py = y0; py < y1; ++py) {
				for (int32 px = x0; px < x1; ++px) {
					// 2x2 sous-echantillons : couverture ET couleur moyennee
					float32 acc[4] = {0.f, 0.f, 0.f, 0.f};
					int32 inside = 0;
					for (int32 sy2 = 0; sy2 < 2; ++sy2) {
						for (int32 sx2 = 0; sx2 < 2; ++sx2) {
							float32 ux = (float32)px + 0.25f + 0.5f * (float32)sx2;
							float32 uy = (float32)py + 0.25f + 0.5f * (float32)sy2;
							inv.Apply(ux, uy); // -> espace utilisateur
							const float32 bx = ux - sh.ix, by = uy - sh.iy;
							if (bx < 0.f || by < 0.f || bx > sh.iw || by > sh.ih)
								continue; // hors de la boite <image>
							const float32 fx = (bx - offx) / scale;
							const float32 fy = (by - offy) / scaleY;
							if (fx < 0.f || fy < 0.f || fx > nw || fy > nh)
								continue; // « meet » : la bande vide autour de l'image
							float32 c[4];
							SampleBilinear(src, fx, fy, c);
							for (int32 k = 0; k < 4; ++k)
								acc[k] += c[k];
							++inside;
						}
					}
					if (inside == 0)
						continue;
					const float32 inv4 = 1.f / (float32)inside;
					const float32 coverage = (float32)inside * 0.25f;
					const float32 sa = (acc[3] * inv4 / 255.f) * alphaGlobal * coverage;
					if (sa <= 0.f)
						continue;
					const int32 isa = (int32)(sa * 255.f + 0.5f);
					if (isa <= 0)
						continue;
					const int32 invA = 255 - isa;
					uint8 *p = pixels + (usize)py * (usize)stride + (usize)px * 4u;
					for (int32 k = 0; k < 3; ++k) {
						const int32 sc = (int32)(acc[k] * inv4 + 0.5f);
						p[k] = (uint8)((sc * isa + (int32)p[k] * invA + 127) / 255);
					}
					const int32 a2 = (int32)p[3] + isa - ((int32)p[3] * isa + 127) / 255;
					p[3] = (uint8)(a2 > 255 ? 255 : (a2 < 0 ? 0 : a2));
				}
			}
		}

		/// @param clip  masque alpha (une valeur par pixel de l'image) ou nullptr.
		///             La couverture de chaque pixel est MULTIPLIEE par lui : c'est
		///             tout ce qu'est un decoupage, et c'est pour ca qu'il n'a pas
		///             besoin de calque.
		void RasterizeShape(NkImage &img, const NkShape &sh, const NkGradPaint *paint = nullptr,
							const uint8 *clip = nullptr, const NkPatternPaint *pattern = nullptr) noexcept {
			if (sh.contourStart.IsEmpty())
				return;
			const NkSVGColor &fill = sh.style.fill;
			if (fill.none)
				return;
			if (!sh.style.visible)
				return;

			// Alpha effectif = fill.a * opacity * fill-opacity (range 0..1).
			// En mode gradient, l'alpha varie par pixel -> on ne pre-calcule que le facteur global.
			const float32 styleA = sh.style.opacity * sh.style.fillOpacity;
			const float32 alphaF = (float32)fill.a / 255.f * styleA;
			if (!paint && !pattern && alphaF <= 0.f)
				return;

			const int32 W = img.Width();
			const int32 H = img.Height();
			if (W <= 0 || H <= 0)
				return;

			// BBox du shape pour limiter les scanlines.
			float32 minY = 1e30f, maxY = -1e30f;
			for (uint32 i = 0; i < sh.ys.Size(); ++i) {
				if (sh.ys[i] < minY)
					minY = sh.ys[i];
				if (sh.ys[i] > maxY)
					maxY = sh.ys[i];
			}
			int32 y0 = (int32)math::NkFloor(minY);
			int32 y1 = (int32)math::NkCeil(maxY);
			if (y0 < 0)
				y0 = 0;
			if (y1 > H)
				y1 = H;
			if (y0 >= y1)
				return;

			// Supersample factor vertical pour AA edges.
			constexpr int32 kSS = 2;

			// Buffer de couverture par pixel (0..255) pour la ligne courante.
			uint8 *covRow = (uint8 *)NkAlloc((usize)W);
			if (!covRow)
				return;

			uint8 *pixels = img.Pixels();
			const int32 stride = img.Stride();
			const bool evenOdd = sh.style.fillEvenOdd;

			constexpr int32 kMaxEdges = 4096;
			NkScanEdge edges[kMaxEdges];

			for (int32 py = y0; py < y1; ++py) {
				// std::memset(covRow, 0, (usize)W); // avant le 25/12/2026 (lot 1)
				NkMemSet(covRow, 0, (usize)W);

				// Pour chaque sub-scanline (2x AA).
				for (int32 ss = 0; ss < kSS; ++ss) {
					const float32 ySub = (float32)py + ((float32)ss + 0.5f) / (float32)kSS;
					int32 nEdges = 0;
					// Collecte les intersections de tous les segments.
					for (uint32 ci = 0; ci < sh.contourStart.Size(); ++ci) {
						const int32 start = sh.contourStart[ci];
						const int32 len = sh.contourLen[ci];
						if (len < 2)
							continue;
						for (int32 k = 0; k < len - 1; ++k) {
							const float32 xA = sh.xs[start + k];
							const float32 yA = sh.ys[start + k];
							const float32 xB = sh.xs[start + k + 1];
							const float32 yB = sh.ys[start + k + 1];
							// Segment cross la sub-scanline ?
							if ((yA <= ySub && yB > ySub) || (yB <= ySub && yA > ySub)) {
								const float32 t = (ySub - yA) / (yB - yA);
								const float32 x = xA + (xB - xA) * t;
								if (nEdges < kMaxEdges) {
									edges[nEdges].x = x;
									edges[nEdges].dir = (yA <= ySub) ? +1 : -1;
									++nEdges;
								}
							}
						}
					}
					if (nEdges < 2)
						continue;
					// Tri par x croissant (insertion sort, nEdges typiquement petit).
					for (int32 i = 1; i < nEdges; ++i) {
						NkScanEdge tmp = edges[i];
						int32 j = i - 1;
						while (j >= 0 && edges[j].x > tmp.x) {
							edges[j + 1] = edges[j];
							--j;
						}
						edges[j + 1] = tmp;
					}

					// Remplit selon fill-rule.
					if (evenOdd) {
						for (int32 i = 0; i + 1 < nEdges; i += 2) {
							float32 xL = edges[i].x;
							float32 xR = edges[i + 1].x;
							if (xL > xR)
								traits::NkSwap(xL, xR);
							int32 ixL = (int32)math::NkFloor(xL);
							int32 ixR = (int32)math::NkCeil(xR);
							if (ixL < 0)
								ixL = 0;
							if (ixR > W)
								ixR = W;
							for (int32 x = ixL; x < ixR; ++x) {
								const float32 pL = (float32)x;
								const float32 pR = (float32)(x + 1);
								float32 cov = math::NkMin(pR, xR) - math::NkMax(pL, xL);
								if (cov <= 0.f)
									continue;
								if (cov > 1.f)
									cov = 1.f;
								const int32 add = (int32)(cov * (255.f / (float32)kSS));
								const int32 s = (int32)covRow[x] + add;
								covRow[x] = (uint8)(s > 255 ? 255 : s);
							}
						}
					} else {
						// Non-zero : winding counter.
						int32 winding = 0;
						float32 spanStart = 0.f;
						bool open = false;
						for (int32 i = 0; i < nEdges; ++i) {
							const int32 prev = winding;
							winding += edges[i].dir;
							if (prev == 0 && winding != 0) {
								spanStart = edges[i].x;
								open = true;
							} else if (prev != 0 && winding == 0 && open) {
								float32 xL = spanStart;
								float32 xR = edges[i].x;
								if (xL > xR)
									traits::NkSwap(xL, xR);
								int32 ixL = (int32)math::NkFloor(xL);
								int32 ixR = (int32)math::NkCeil(xR);
								if (ixL < 0)
									ixL = 0;
								if (ixR > W)
									ixR = W;
								for (int32 x = ixL; x < ixR; ++x) {
									const float32 pL = (float32)x;
									const float32 pR = (float32)(x + 1);
									float32 cov = math::NkMin(pR, xR) - math::NkMax(pL, xL);
									if (cov <= 0.f)
										continue;
									if (cov > 1.f)
										cov = 1.f;
									const int32 add = (int32)(cov * (255.f / (float32)kSS));
									const int32 s = (int32)covRow[x] + add;
									covRow[x] = (uint8)(s > 255 ? 255 : s);
								}
								open = false;
							}
						}
					}
				}

				// Blend la row dans l'image (premultiplied alpha src-over).
				uint8 *dst = pixels + (usize)py * (usize)stride;
				const uint8 *clipRow = clip ? (clip + (usize)py * (usize)W) : nullptr;
				for (int32 x = 0; x < W; ++x) {
					uint8 c = covRow[x];
					if (c == 0)
						continue;
					if (clipRow) {
						const int32 m = (int32)clipRow[x];
						if (m == 0)
							continue;
						c = (uint8)(((int32)c * m + 127) / 255);
						if (c == 0)
							continue;
					}
					// Couleur source : solide ou echantillonnee dans le gradient.
					int32 srcR, srcG, srcB;
					float32 baseA;
					if (pattern && pattern->tile && pattern->tile->IsValid()) {
						// LE PIXEL REVIENT DANS L'ESPACE DU MOTIF, puis modulo : c'est
						// tout le carrelage. Une tuile, quelle que soit la surface.
						float32 mx = (float32)x + 0.5f, my = (float32)py + 0.5f;
						pattern->inv.Apply(mx, my);
						float32 u = mx - pattern->periodX * math::NkFloor(mx / pattern->periodX);
						float32 v = my - pattern->periodY * math::NkFloor(my / pattern->periodY);
						const float32 fx = u * (float32)pattern->tile->Width() / pattern->periodX;
						const float32 fy = v * (float32)pattern->tile->Height() / pattern->periodY;
						float32 c4[4];
						SampleBilinear(*pattern->tile, fx, fy, c4);
						srcR = (int32)c4[0];
						srcG = (int32)c4[1];
						srcB = (int32)c4[2];
						baseA = (c4[3] / 255.f) * styleA;
					} else if (paint) {
						const NkSVGColor gc = EvalGrad(*paint, (float32)x + 0.5f, (float32)py + 0.5f);
						srcR = gc.r;
						srcG = gc.g;
						srcB = gc.b;
						baseA = (float32)gc.a / 255.f * styleA;
					} else {
						srcR = fill.r;
						srcG = fill.g;
						srcB = fill.b;
						baseA = alphaF;
					}
					const float32 alpha = baseA * (float32)c / 255.f;
					const int32 sa = (int32)(alpha * 255.f);
					if (sa <= 0)
						continue;
					const int32 invA = 255 - sa;
					uint8 *px = dst + (usize)x * 4;
					// ── mix-blend-mode : la couleur SOURCE est melangee au FOND avant
					//    d'etre composee. Formule de CSS Compositing :
					//    Cs' = (1 - da) Cs + da B(Cb, Cs). A fond transparent (da = 0)
					//    on retombe exactement sur la source : un mode de fusion ne
					//    change rien la ou il n'y a rien, et c'est ce qu'on veut.
					if (sh.style.blend != NkSVGBlend::NK_SVGBlend_Normal) {
						const float32 da = (float32)px[3] / 255.f;
						int32 *sc[3] = {&srcR, &srcG, &srcB};
						for (int32 k = 0; k < 3; ++k) {
							const float32 cs = (float32)(*sc[k]) / 255.f;
							const float32 cb = (float32)px[k] / 255.f;
							const float32 b =
								(sh.style.blend == NkSVGBlend::NK_SVGBlend_Multiply) ? (cs * cb) : (cs + cb - cs * cb);
							float32 v = (1.f - da) * cs + da * b;
							if (v < 0.f)
								v = 0.f;
							if (v > 1.f)
								v = 1.f;
							*sc[k] = (int32)(v * 255.f + 0.5f);
						}
					}
					px[0] = (uint8)((srcR * sa + (int32)px[0] * invA + 127) / 255);
					px[1] = (uint8)((srcG * sa + (int32)px[1] * invA + 127) / 255);
					px[2] = (uint8)((srcB * sa + (int32)px[2] * invA + 127) / 255);
					const int32 a2 = (int32)px[3] + sa - ((int32)px[3] * sa + 127) / 255;
					px[3] = (uint8)(a2 > 255 ? 255 : (a2 < 0 ? 0 : a2));
				}
			}

			NkFree(covRow);
		}

