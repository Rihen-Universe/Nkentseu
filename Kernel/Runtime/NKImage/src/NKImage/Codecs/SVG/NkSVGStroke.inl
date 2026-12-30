/**
 * @file NkSVGStroke.inl
 * @brief Le trait du codec SVG (SECTION 9, deuxième partie) : polygones orientés, disques, pointillés
 *        (stroke-dasharray) et le ruban qui épaissit le chemin (BuildStrokeShape).
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme, après NkSVGRasterizer.inl : il ne
 *       se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ─────────────────────────────────────────────────────────────────────────────
		// Pousse un polygone dans la NkShape destination en FORCANT l'orientation CCW puis
		// en fermant le contour. Indispensable : le stroke est rasterise en union de
		// multiples sous-polygones (quads de segment + disques/triangles de jointure) ;
		// si certains etaient CW et d'autres CCW, la regle nonzero les annulerait
		// (winding +1/-1 = 0 -> trous). Tout CCW -> winding >= 1 partout -> union pleine.
		// ─────────────────────────────────────────────────────────────────────────────
		void PushPolyCCW(NkShape &dst, const float32 *px, const float32 *py, int32 n) noexcept {
			if (n < 3)
				return;
			float32 area = 0.f;
			for (int32 i = 0; i < n; ++i) {
				const int32 j = (i + 1) % n;
				area += px[i] * py[j] - px[j] * py[i];
			}
			const bool ccw = area > 0.f;
			const int32 cStart = (int32)dst.xs.Size();
			if (ccw) {
				for (int32 i = 0; i < n; ++i) {
					dst.xs.PushBack(px[i]);
					dst.ys.PushBack(py[i]);
				}
			} else {
				for (int32 i = n - 1; i >= 0; --i) {
					dst.xs.PushBack(px[i]);
					dst.ys.PushBack(py[i]);
				}
			}
			// Ferme (re-pousse le premier point pousse).
			dst.xs.PushBack(dst.xs[(uint32)cStart]);
			dst.ys.PushBack(dst.ys[(uint32)cStart]);
			dst.contourStart.PushBack(cStart);
			dst.contourLen.PushBack((int32)dst.xs.Size() - cStart);
		}

		/// @brief Pousse un disque approxime (20 cotes) : pour cap/join "round".
		void PushDisc(NkShape &dst, float32 cx, float32 cy, float32 r) noexcept {
			if (r <= 0.f)
				return;
			constexpr int32 N = 20;
			float32 px[N], py[N];
			for (int32 i = 0; i < N; ++i) {
				const float32 a = (float32)i * (6.283185307179586f / (float32)N);
				px[i] = cx + r * math::NkCos(a);
				py[i] = cy + r * math::NkSin(a);
			}
			PushPolyCCW(dst, px, py, N);
		}

		// ─────────────────────────────────────────────────────────────────────────────
		// Construit une "shape ruban" autour du chemin source pour rasteriser le stroke.
		// Honore stroke-linecap (butt/round/square) et stroke-linejoin (miter/round/bevel)
		// + stroke-miterlimit. Approche par tampons : un quad par segment, une jointure
		// par vertex interieur, un cap par extremite ouverte. Tout passe par PushPolyCCW
		// (union nonzero correcte). Le resultat est rempli par RasterizeShape avec la
		// couleur stroke en "fill".
		// ─────────────────────────────────────────────────────────────────────────────
		// ─────────────────────────────────────────────────────────────────────────────
		// stroke-dasharray : DECOUPER LE CHEMIN AVANT DE L'EPAISSIR
		// -----------------------------------------------------------------------------
		// Un trait en pointilles n'est pas un trait avec des trous : c'est un chemin
		// COUPE en morceaux, dont chacun est ensuite epaissi normalement. Le faire
		// dans cet ordre donne gratuitement le bon comportement aux extremites --
		// chaque tiret recoit ses propres terminaisons (`stroke-linecap`), ce qu'un
		// effacement a posteriori n'aurait pas su produire.
		//
		// Un motif de longueur IMPAIRE est repete deux fois (norme SVG 1.1) : « 5 »
		// veut dire « 5 pleins, 5 vides », pas « 5 pleins » puis rien.
		// ─────────────────────────────────────────────────────────────────────────────
		void SplitIntoDashes(const NkShape &src, const NkSVGStyle &st, float32 scale, NkShape &dst) noexcept {
			// le motif, en pixels de destination, double s'il est impair
			float32 pattern[NkSVGStyle::kMaxDashes * 2];
			int32 nm = 0;
			for (int32 r = 0; r < ((st.nDashes % 2 == 1) ? 2 : 1); ++r)
				for (int32 i = 0; i < st.nDashes && nm < (int32)(sizeof(pattern) / sizeof(pattern[0])); ++i)
					pattern[nm++] = st.dashes[i] * scale;
			float32 period = 0.f;
			for (int32 i = 0; i < nm; ++i)
				period += pattern[i];
			if (nm <= 0 || period <= 1e-6f)
				return;

			for (uint32 ci = 0; ci < src.contourStart.Size(); ++ci) {
				const int32 start = src.contourStart[ci];
				const int32 len = src.contourLen[ci];
				if (len < 2)
					continue;
				// ou en est-on dans le motif ? `stroke-dashoffset` decale le depart.
				float32 phase = st.dashOffset * scale;
				phase = phase - period * math::NkFloor(phase / period);
				int32 idx = 0;
				bool full = true;
				while (phase >= pattern[idx]) {
					phase -= pattern[idx];
					idx = (idx + 1) % nm;
					full = !full;
				}
				float32 remaining = pattern[idx] - phase;

				bool isOpen = false;
				int32 cStart = 0;
				auto openContour = [&](float32 x, float32 y) {
					cStart = (int32)dst.xs.Size();
					dst.xs.PushBack(x);
					dst.ys.PushBack(y);
					isOpen = true;
				};
				auto push = [&](float32 x, float32 y) {
					dst.xs.PushBack(x);
					dst.ys.PushBack(y);
				};
				auto close = [&]() {
					if (!isOpen)
						return;
					const int32 n = (int32)dst.xs.Size() - cStart;
					if (n >= 2) {
						dst.contourStart.PushBack(cStart);
						dst.contourLen.PushBack(n);
					} else {
						while ((int32)dst.xs.Size() > cStart) {
							dst.xs.PopBack();
							dst.ys.PopBack();
						}
					}
					isOpen = false;
				};

				if (full)
					openContour(src.xs[(uint32)start], src.ys[(uint32)start]);
				for (int32 k = 0; k < len - 1; ++k) {
					float32 ax = src.xs[(uint32)(start + k)], ay = src.ys[(uint32)(start + k)];
					const float32 bx = src.xs[(uint32)(start + k + 1)], by = src.ys[(uint32)(start + k + 1)];
					float32 dx = bx - ax, dy = by - ay;
					float32 L = math::NkSqrt(dx * dx + dy * dy);
					if (L < 1e-9f)
						continue;
					dx /= L;
					dy /= L;
					while (L > remaining) {
						ax += dx * remaining;
						ay += dy * remaining;
						L -= remaining;
						if (full) {
							push(ax, ay);
							close();
						} else {
							openContour(ax, ay);
						}
						full = !full;
						idx = (idx + 1) % nm;
						remaining = pattern[idx];
						if (remaining <= 1e-6f) { // une longueur nulle : on ne boucle pas dessus
							full = !full;
							idx = (idx + 1) % nm;
							remaining = pattern[idx];
							if (remaining <= 1e-6f)
								return;
						}
					}
					remaining -= L;
					if (full)
						push(bx, by);
				}
				close();
			}
		}

		void BuildStrokeShape(const NkShape &src, float32 hwPx, NkSVGLineCap cap, NkSVGLineJoin join, float32 miterLimit,
							  NkShape &dst) noexcept {
			if (hwPx <= 0.f)
				return;
			if (miterLimit < 1.f)
				miterLimit = 1.f;

			for (uint32 ci = 0; ci < src.contourStart.Size(); ++ci) {
				const int32 start = src.contourStart[ci];
				const int32 len = src.contourLen[ci];
				if (len < 2)
					continue;

				const bool closed = (math::NkFabs(src.xs[start] - src.xs[start + len - 1]) < 1e-4f &&
									 math::NkFabs(src.ys[start] - src.ys[start + len - 1]) < 1e-4f);
				const int32 nPts = closed ? (len - 1) : len;
				if (nPts < 2)
					continue;

				auto PX = [&](int32 i) {
					// Abscisse du point i de la portion.
					return src.xs[start + i];
				};
				auto PY = [&](int32 i) {
					// Ordonnée du point i de la portion.
					return src.ys[start + i];
				};

				const int32 segCount = closed ? nPts : (nPts - 1);

				// ── Un quad par segment ───────────────────────────────────────────────
				for (int32 s = 0; s < segCount; ++s) {
					const int32 i0 = s;
					const int32 i1 = (s + 1) % nPts;
					float32 ax = PX(i0), ay = PY(i0);
					float32 bx = PX(i1), by = PY(i1);
					float32 dx = bx - ax, dy = by - ay;
					const float32 l = math::NkSqrt(dx * dx + dy * dy);
					if (l < 1e-6f)
						continue;
					dx /= l;
					dy /= l;
					const float32 nx = -dy * hwPx, ny = dx * hwPx; // perpendiculaire * demi-largeur

					// Cap "square" : etend le segment de hwPx aux extremites ouvertes.
					if (!closed && cap == NkSVGLineCap::NK_SVGLineCap_Square) {
						if (s == 0) {
							ax -= dx * hwPx;
							ay -= dy * hwPx;
						}
						if (s == segCount - 1) {
							bx += dx * hwPx;
							by += dy * hwPx;
						}
					}
					const float32 qx[4] = {ax + nx, bx + nx, bx - nx, ax - nx};
					const float32 qy[4] = {ay + ny, by + ny, by - ny, ay - ny};
					PushPolyCCW(dst, qx, qy, 4);
				}

				// ── Jointures aux vertices interieurs (et tous pour un contour ferme) ──
				const int32 jStart = closed ? 0 : 1;
				const int32 jEnd = closed ? nPts : (nPts - 1);
				for (int32 v = jStart; v < jEnd; ++v) {
					const int32 prev = (v - 1 + nPts) % nPts;
					const int32 next = (v + 1) % nPts;
					float32 idx = PX(v) - PX(prev), idy = PY(v) - PY(prev);
					float32 odx = PX(next) - PX(v), ody = PY(next) - PY(v);
					const float32 li = math::NkSqrt(idx * idx + idy * idy);
					const float32 lo = math::NkSqrt(odx * odx + ody * ody);
					if (li < 1e-6f || lo < 1e-6f)
						continue;
					idx /= li;
					idy /= li;
					odx /= lo;
					ody /= lo;
					const float32 vx = PX(v), vy = PY(v);

					if (join == NkSVGLineJoin::NK_SVGLineJoin_Round) {
						PushDisc(dst, vx, vy, hwPx);
						continue;
					}
					// Perpendiculaires (unitaires) des deux segments.
					const float32 niX = -idy, niY = idx; // perp entrant
					const float32 noX = -ody, noY = odx; // perp sortant

					bool doMiter = (join == NkSVGLineJoin::NK_SVGLineJoin_Miter);
					float32 apX = 0.f, apY = 0.f, amX = 0.f, amY = 0.f;
					if (doMiter) {
						// Bisectrice des perpendiculaires -> direction du miter.
						float32 bx = niX + noX, by = niY + noY;
						const float32 bl = math::NkSqrt(bx * bx + by * by);
						if (bl < 1e-4f) {
							doMiter = false; // U-turn : pas de miter, bevel.
						} else {
							bx /= bl;
							by /= bl;
							const float32 cosHalf = bx * niX + by * niY; // dot(bisect, perpIn)
							if (cosHalf < 1e-4f) {
								doMiter = false;
							} else {
								const float32 ratio = 1.f / cosHalf; // miterLength / hw
								if (ratio > miterLimit) {
									doMiter = false; // depasse la limite -> bevel
								} else {
									const float32 mlen = hwPx * ratio;
									apX = vx + bx * mlen;
									apY = vy + by * mlen;
									amX = vx - bx * mlen;
									amY = vy - by * mlen;
								}
							}
						}
					}

					if (doMiter) {
						// (19/12/2026) LA POINTE INCLUT LE SOMMET. Avant : deux triangles {coin,
						// pointe, coin}, « l'interieur est couvert par les quads ». Faux du cote EXTERIEUR du virage :
						// les deux quads s'arretent chacun sur une arete perpendiculaire a SON segment, et ces aretes
						// se croisent AU SOMMET ; entre elles, du sommet jusqu'au bord, une fente en coin que rien ne
						// couvrait (a 90 degres : un triangle de hw x hw / 2). Sur un cercle (un sommet tous les 11
						// degres), la fente traversait l'anneau a chaque sommet : 216 sur 255 au point cardinal d'un
						// anneau au lieu de 255 (temoins K1, K2, K5 de TestSVG.cpp), et l'embleme d'Unkeny restait gris
						// a ses points cardinaux. Ici un cerf-volant {sommet, coin, pointe, coin}, convexe, de chaque
						// cote ; du cote interieur il tombe dans le recouvrement des quads (sans effet). Le biseau
						// (plus bas) incluait deja le sommet.
						const float32 tpX[4] = {vx, vx + niX * hwPx, apX, vx + noX * hwPx};
						const float32 tpY[4] = {vy, vy + niY * hwPx, apY, vy + noY * hwPx};
						PushPolyCCW(dst, tpX, tpY, 4);
						const float32 tmX[4] = {vx, vx - niX * hwPx, amX, vx - noX * hwPx};
						const float32 tmY[4] = {vy, vy - niY * hwPx, amY, vy - noY * hwPx};
						PushPolyCCW(dst, tmX, tmY, 4);
					} else {
						// Bevel : comble le coin par un triangle de chaque cote vers le vertex.
						const float32 tpX[3] = {vx + niX * hwPx, vx + noX * hwPx, vx};
						const float32 tpY[3] = {vy + niY * hwPx, vy + noY * hwPx, vy};
						PushPolyCCW(dst, tpX, tpY, 3);
						const float32 tmX[3] = {vx - niX * hwPx, vx - noX * hwPx, vx};
						const float32 tmY[3] = {vy - niY * hwPx, vy - noY * hwPx, vy};
						PushPolyCCW(dst, tmX, tmY, 3);
					}
				}

				// ── Caps "round" aux extremites ouvertes ──────────────────────────────
				if (!closed && cap == NkSVGLineCap::NK_SVGLineCap_Round) {
					PushDisc(dst, PX(0), PY(0), hwPx);
					PushDisc(dst, PX(nPts - 1), PY(nPts - 1), hwPx);
				}
			}
		}

