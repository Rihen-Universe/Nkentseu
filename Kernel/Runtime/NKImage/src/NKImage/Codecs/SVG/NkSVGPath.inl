/**
 * @file NkSVGPath.inl
 * @brief La construction des chemins du codec SVG (SECTION 5) : NkPathBuilder, l'aplatissement des courbes de
 *        Bézier et les arcs, la lecture de l'attribut d.
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme, après NkSVGTypes.inl : il ne se
 *       compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ─────────────────────────────────────────────────────────────────────────────
		// SECTION 5 : Construction des paths : NkPathBuilder + Bezier flatten + Arc
		// ─────────────────────────────────────────────────────────────────────────────

		/// @brief Helper qui pousse des segments dans une NkShape. Gere les contours (M ouvre,
		/// Z ferme) + curseur courant + reflexion ctrl points (S/T).
		struct NkPathBuilder {
				NkShape &sh;
				float32 curX = 0, curY = 0;		// position du curseur
				float32 startX = 0, startY = 0; // debut du contour courant
				bool inContour = false;

				explicit NkPathBuilder(NkShape &s) noexcept : sh(s) {
				}

				void StartContour(float32 x, float32 y) noexcept {
					if (inContour)
						EndContour();
					sh.contourStart.PushBack((int32)sh.xs.Size());
					sh.contourLen.PushBack(1);
					sh.xs.PushBack(x);
					sh.ys.PushBack(y);
					startX = curX = x;
					startY = curY = y;
					inContour = true;
				}

				void LineTo(float32 x, float32 y) noexcept {
					if (!inContour) {
						StartContour(x, y);
						return;
					}
					sh.xs.PushBack(x);
					sh.ys.PushBack(y);
					sh.contourLen[sh.contourLen.Size() - 1]++;
					curX = x;
					curY = y;
				}

				void EndContour() noexcept {
					inContour = false;
				}

				void Close() noexcept {
					if (!inContour)
						return;
					if (math::NkFabs(curX - startX) > 1e-5f || math::NkFabs(curY - startY) > 1e-5f) {
						sh.xs.PushBack(startX);
						sh.ys.PushBack(startY);
						sh.contourLen[sh.contourLen.Size() - 1]++;
					}
					curX = startX;
					curY = startY;
					inContour = false;
				}
		};

		/// @brief Flatten cubique Bezier par subdivision adaptative (De Casteljau).
		/// Tolerance flatness = 0.5 px max d'erreur.
		/// (19/12/2026) `minDepth` : la courbe est coupee AU MOINS 2^minDepth fois, meme si elle
		/// parait deja plate (0, le defaut : la regle d'avant, inchangee). Les cercles, les ellipses et les arcs s'en
		/// servent (kQuarterTurnDepth) : la tolerance est en unites du DESSIN, avant la mise a l'echelle de la sortie ;
		/// un cercle de rayon 20 sortait en segments de 11 degres, et pres d'un point cardinal la corde rentrait
		/// jusqu'a 0,07 px dans le pixel qui touche l'axe (couvert a 94 % au lieu de 100 %, temoin K3 de TestSVG.cpp).
		void FlattenCubic(NkPathBuilder &pb, float32 x0, float32 y0, float32 x1, float32 y1, float32 x2, float32 y2,
						  float32 x3, float32 y3, int32 depth = 0, int32 minDepth = 0) noexcept {
			constexpr float32 kTol2 = 0.25f; // (0.5 px)^2
			constexpr int32 kMaxDepth = 12;
			if (depth >= kMaxDepth) {
				pb.LineTo(x3, y3);
				return;
			}
			// Distance des points de controle a la ligne (x0,y0)-(x3,y3).
			const float32 dx = x3 - x0, dy = y3 - y0;
			const float32 d1 = math::NkFabs((x1 - x3) * dy - (y1 - y3) * dx);
			const float32 d2 = math::NkFabs((x2 - x3) * dy - (y2 - y3) * dx);
			const float32 len2 = dx * dx + dy * dy;
			if (depth >= minDepth && (d1 + d2) * (d1 + d2) <= kTol2 * len2) {
				pb.LineTo(x3, y3);
				return;
			}
			// Subdivise en 2 par De Casteljau.
			const float32 x01 = (x0 + x1) * 0.5f, y01 = (y0 + y1) * 0.5f;
			const float32 x12 = (x1 + x2) * 0.5f, y12 = (y1 + y2) * 0.5f;
			const float32 x23 = (x2 + x3) * 0.5f, y23 = (y2 + y3) * 0.5f;
			const float32 x012 = (x01 + x12) * 0.5f, y012 = (y01 + y12) * 0.5f;
			const float32 x123 = (x12 + x23) * 0.5f, y123 = (y12 + y23) * 0.5f;
			const float32 xC = (x012 + x123) * 0.5f, yC = (y012 + y123) * 0.5f;
			FlattenCubic(pb, x0, y0, x01, y01, x012, y012, xC, yC, depth + 1, minDepth);
			FlattenCubic(pb, xC, yC, x123, y123, x23, y23, x3, y3, depth + 1, minDepth);
		}

		/// @brief (19/12/2026) La profondeur minimale d'un QUART DE TOUR de cercle ou d'ellipse : 2^5 = 32
		/// segments de 2,8 degres (128 par cercle). A 0,75 px d'un point cardinal, la corde ne s'ecarte plus du cercle
		/// que de 0,005 px, et la fleche reste sous 0,1 px jusqu'a 300 px de rayon ; au-dela, la regle de tolerance
		/// d'avant prend le relais.
		constexpr int32 kQuarterTurnDepth = 5;
		/// @brief Le pas d'angle d'un arc (la commande A) : pi / 64, comme un quart de tour coupe a kQuarterTurnDepth.
		constexpr float32 kArcStep = 0.04908738521234052f;

		/// @brief Flatten quadratique Bezier (eleve en cubique : c1 = p0+2/3(p1-p0), c2 = p2+2/3(p1-p2)).
		void FlattenQuad(NkPathBuilder &pb, float32 x0, float32 y0, float32 x1, float32 y1, float32 x2,
						 float32 y2) noexcept {
			const float32 cx1 = x0 + (2.f / 3.f) * (x1 - x0);
			const float32 cy1 = y0 + (2.f / 3.f) * (y1 - y0);
			const float32 cx2 = x2 + (2.f / 3.f) * (x1 - x2);
			const float32 cy2 = y2 + (2.f / 3.f) * (y1 - y2);
			FlattenCubic(pb, x0, y0, cx1, cy1, cx2, cy2, x2, y2);
		}

		/// @brief Convertit un arc elliptique en sequence de Beziers cubiques (W3C SVG 1.1).
		/// @p x1,y1 = position depart, @p x2,y2 = position arrivee.
		void FlattenArc(NkPathBuilder &pb, float32 x1, float32 y1, float32 rx, float32 ry, float32 angleDeg,
						bool largeArc, bool sweep, float32 x2, float32 y2) noexcept {
			if (rx == 0.f || ry == 0.f) {
				pb.LineTo(x2, y2);
				return;
			}
			rx = math::NkFabs(rx);
			ry = math::NkFabs(ry);
			const float32 rad = angleDeg * 0.017453292519943295f;
			const float32 cosA = math::NkCos(rad), sinA = math::NkSin(rad);
			// Step 1 : (x1', y1')
			const float32 dx2 = (x1 - x2) * 0.5f, dy2 = (y1 - y2) * 0.5f;
			const float32 x1p = cosA * dx2 + sinA * dy2;
			const float32 y1p = -sinA * dx2 + cosA * dy2;
			// Step 2 : (cx', cy')
			float32 rxs = rx * rx, rys = ry * ry;
			const float32 x1ps = x1p * x1p, y1ps = y1p * y1p;
			const float32 cr = x1ps / rxs + y1ps / rys;
			if (cr > 1.f) {
				const float32 s = math::NkSqrt(cr);
				rx *= s;
				ry *= s;
				rxs = rx * rx;
				rys = ry * ry;
			}
			float32 sq = (rxs * rys - rxs * y1ps - rys * x1ps) / (rxs * y1ps + rys * x1ps);
			sq = (sq < 0.f) ? 0.f : sq;
			const float32 coef = (largeArc == sweep ? -1.f : 1.f) * math::NkSqrt(sq);
			const float32 cxp = coef * (rx * y1p) / ry;
			const float32 cyp = -coef * (ry * x1p) / rx;
			// Step 3 : (cx, cy)
			const float32 cx = cosA * cxp - sinA * cyp + (x1 + x2) * 0.5f;
			const float32 cy = sinA * cxp + cosA * cyp + (y1 + y2) * 0.5f;
			// Step 4 : theta1 + dtheta
			auto angleFn = [](float32 ux, float32 uy, float32 vx, float32 vy) {
				const float32 dot = ux * vx + uy * vy;
				const float32 lenSq = (ux * ux + uy * uy) * (vx * vx + vy * vy);
				if (lenSq <= 0.f)
					return 0.f;
				float32 a = math::NkAcos(math::NkMax(-1.f, math::NkMin(1.f, dot / math::NkSqrt(lenSq))));
				if (ux * vy - uy * vx < 0.f)
					a = -a;
				return a;
			};
			const float32 ux1 = (x1p - cxp) / rx, uy1 = (y1p - cyp) / ry;
			const float32 ux2 = (-x1p - cxp) / rx, uy2 = (-y1p - cyp) / ry;
			const float32 theta1 = angleFn(1, 0, ux1, uy1);
			float32 dtheta = angleFn(ux1, uy1, ux2, uy2);
			if (!sweep && dtheta > 0)
				dtheta -= 6.283185307179586f;
			else if (sweep && dtheta < 0)
				dtheta += 6.283185307179586f;
			// Step 5 : approxime par 1 Bezier par quart de tour max.
			const int32 nSegs = (int32)math::NkCeil(math::NkFabs(dtheta) / 1.5707963267948966f);
			if (nSegs <= 0)
				return;
			const float32 dt = dtheta / (float32)nSegs;
			const float32 t = (4.f / 3.f) * math::NkTan(dt * 0.25f);
			// (19/12/2026) chaque morceau d'arc coupe au moins en pas de kArcStep (pi / 64), comme les
			// cercles (voir kQuarterTurnDepth) : un quart de tour donne 32 segments, un arc plus court d'autant moins.
			int32 arcDepth = 0;
			{
				float32 step = dt < 0.f ? -dt : dt;
				while (step > kArcStep * 1.001f && arcDepth < kQuarterTurnDepth) { // 1,001 : l'arrondi d'un quart exact
					step *= 0.5f;
					++arcDepth;
				}
			}
			float32 cxLast = x1, cyLast = y1;
			for (int32 i = 0; i < nSegs; ++i) {
				const float32 a0 = theta1 + dt * (float32)i;
				const float32 a1 = theta1 + dt * (float32)(i + 1);
				const float32 ca0 = math::NkCos(a0), sa0 = math::NkSin(a0);
				const float32 ca1 = math::NkCos(a1), sa1 = math::NkSin(a1);
				const float32 ex = cosA * (rx * ca1) - sinA * (ry * sa1) + cx;
				const float32 ey = sinA * (rx * ca1) + cosA * (ry * sa1) + cy;
				const float32 c1x = cosA * (rx * (ca0 - t * sa0)) - sinA * (ry * (sa0 + t * ca0)) + cx;
				const float32 c1y = sinA * (rx * (ca0 - t * sa0)) + cosA * (ry * (sa0 + t * ca0)) + cy;
				const float32 c2x = cosA * (rx * (ca1 + t * sa1)) - sinA * (ry * (sa1 - t * ca1)) + cx;
				const float32 c2y = sinA * (rx * (ca1 + t * sa1)) + cosA * (ry * (sa1 - t * ca1)) + cy;
				FlattenCubic(pb, cxLast, cyLast, c1x, c1y, c2x, c2y, ex, ey, 0, arcDepth);
				cxLast = ex;
				cyLast = ey;
			}
		}

		/// @brief Parser de l'attribut d="..." pour <path>.
		/// Decode toutes les commandes SVG, applique relative/absolue, gere les
		/// repetitions implicites (M suivi de coords = ML, M etc.).
		void ParsePathD(const char *d, NkPathBuilder &pb) noexcept {
			if (!d)
				return;
			const char *p = d;
			float32 prevCtrlX = 0, prevCtrlY = 0;
			char lastCmd = 0;
			while (*p) {
				p = SkipWSComma(p);
				if (!*p)
					break;
				char cmd = *p;
				const bool isCmd = (cmd >= 'A' && cmd <= 'Z') || (cmd >= 'a' && cmd <= 'z');
				if (isCmd) {
					++p;
				} else {
					// Repetition implicite : M -> L (M devient L pour les sets suivants),
					// m -> l. Les autres conservent leur commande.
					cmd = lastCmd;
					if (cmd == 'M')
						cmd = 'L';
					else if (cmd == 'm')
						cmd = 'l';
				}
				p = SkipWSComma(p);
				const bool rel = (cmd >= 'a' && cmd <= 'z');
				auto X = [&](float32 x) {
					// Abscisse absolue, que la commande soit relative ou non.
					return rel ? pb.curX + x : x;
				};
				auto Y = [&](float32 y) {
					// Ordonnée absolue, que la commande soit relative ou non.
					return rel ? pb.curY + y : y;
				};
				switch (cmd) {
					case 'M':
					case 'm': {
						const float32 x = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y = ParseFloat(p, &p);
						pb.StartContour(X(x), Y(y));
						prevCtrlX = pb.curX;
						prevCtrlY = pb.curY;
						break;
					}
					case 'L':
					case 'l': {
						const float32 x = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y = ParseFloat(p, &p);
						pb.LineTo(X(x), Y(y));
						prevCtrlX = pb.curX;
						prevCtrlY = pb.curY;
						break;
					}
					case 'H':
					case 'h': {
						const float32 x = ParseFloat(p, &p);
						pb.LineTo(X(x), pb.curY);
						prevCtrlX = pb.curX;
						prevCtrlY = pb.curY;
						break;
					}
					case 'V':
					case 'v': {
						const float32 y = ParseFloat(p, &p);
						pb.LineTo(pb.curX, Y(y));
						prevCtrlX = pb.curX;
						prevCtrlY = pb.curY;
						break;
					}
					case 'C':
					case 'c': {
						const float32 x1 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y1 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 x2 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y2 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 x3 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y3 = ParseFloat(p, &p);
						const float32 sx = pb.curX, sy = pb.curY;
						FlattenCubic(pb, sx, sy, X(x1), Y(y1), X(x2), Y(y2), X(x3), Y(y3));
						prevCtrlX = X(x2);
						prevCtrlY = Y(y2);
						break;
					}
					case 'S':
					case 's': {
						const float32 x2 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y2 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 x3 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y3 = ParseFloat(p, &p);
						const float32 sx = pb.curX, sy = pb.curY;
						const bool reflect = (lastCmd == 'C' || lastCmd == 'c' || lastCmd == 'S' || lastCmd == 's');
						const float32 c1x = reflect ? (2.f * sx - prevCtrlX) : sx;
						const float32 c1y = reflect ? (2.f * sy - prevCtrlY) : sy;
						FlattenCubic(pb, sx, sy, c1x, c1y, X(x2), Y(y2), X(x3), Y(y3));
						prevCtrlX = X(x2);
						prevCtrlY = Y(y2);
						break;
					}
					case 'Q':
					case 'q': {
						const float32 x1 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y1 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 x2 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y2 = ParseFloat(p, &p);
						const float32 sx = pb.curX, sy = pb.curY;
						FlattenQuad(pb, sx, sy, X(x1), Y(y1), X(x2), Y(y2));
						prevCtrlX = X(x1);
						prevCtrlY = Y(y1);
						break;
					}
					case 'T':
					case 't': {
						const float32 x2 = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y2 = ParseFloat(p, &p);
						const float32 sx = pb.curX, sy = pb.curY;
						const bool reflect = (lastCmd == 'Q' || lastCmd == 'q' || lastCmd == 'T' || lastCmd == 't');
						const float32 c1x = reflect ? (2.f * sx - prevCtrlX) : sx;
						const float32 c1y = reflect ? (2.f * sy - prevCtrlY) : sy;
						FlattenQuad(pb, sx, sy, c1x, c1y, X(x2), Y(y2));
						prevCtrlX = c1x;
						prevCtrlY = c1y;
						break;
					}
					case 'A':
					case 'a': {
						const float32 rx = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 ry = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 ang = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const int32 large = (int32)ParseFloat(p, &p);
						p = SkipWSComma(p);
						const int32 sweep = (int32)ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 x = ParseFloat(p, &p);
						p = SkipWSComma(p);
						const float32 y = ParseFloat(p, &p);
						const float32 sx = pb.curX, sy = pb.curY;
						const float32 ex = X(x), ey = Y(y);
						FlattenArc(pb, sx, sy, rx, ry, ang, large != 0, sweep != 0, ex, ey);
						pb.curX = ex;
						pb.curY = ey;
						if (pb.sh.contourLen.Size() > 0) {
							// Update du contourLen pour le dernier point d'arc.
							// FlattenArc -> FlattenCubic -> LineTo qui incremente contourLen,
							// donc rien a faire ici. Mais on met a jour curX/curY au-dessus
							// pour les commandes relatives suivantes.
						}
						prevCtrlX = pb.curX;
						prevCtrlY = pb.curY;
						break;
					}
					case 'Z':
					case 'z': {
						pb.Close();
						break;
					}
					default:
						// commande inconnue : on saute un caractere et continue
						++p;
						break;
				}
				lastCmd = cmd;
			}
		}

