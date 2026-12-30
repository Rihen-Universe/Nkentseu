/**
 * @file NkSVGElements.inl
 * @brief Les constructeurs de NkShape du codec SVG (SECTION 7), un par élément : rect, circle, ellipse, line,
 *        polyline, polygon, path et image.
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme, après NkSVGStyle.inl : il ne se
 *       compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ─────────────────────────────────────────────────────────────────────────────
		// SECTION 7 : Constructeurs de NkShape par tag SVG
		// ─────────────────────────────────────────────────────────────────────────────

		void ShapeFromRect(NkVector<NkShape> &shapes, const NkAttrPair *a, int32 n, const NkParseState &st) noexcept {
			const char *sw = FindAttr(a, n, "width");
			const char *sh = FindAttr(a, n, "height");
			if (!sw || !sh)
				return;
			const float32 x = ParseFloat(FindAttr(a, n, "x"));
			const float32 y = ParseFloat(FindAttr(a, n, "y"));
			const float32 w = ParseFloat(sw);
			const float32 h = ParseFloat(sh);
			if (w <= 0 || h <= 0)
				return;

			// ── rx / ry : la regle du W3C (SVG 1.1 §9.2), pas une approximation ──
			//   - « auto » ou absent des DEUX cotes : coins droits ;
			//   - un seul des deux donne : l'autre prend sa valeur ;
			//   - chacun borne a la MOITIE du cote correspondant.
			// Le coin est un ARC (quart d'ellipse par une Bezier cubique, k = 4/3
			// tan(pi/8)), jamais une suite de segments : a l'oeil comme au test,
			// un octogone n'est pas un arrondi.
			const char *srx = FindAttr(a, n, "rx");
			const char *sry = FindAttr(a, n, "ry");
			const bool rxAuto = (!srx || StrCaseCmp(srx, "auto") == 0);
			const bool ryAuto = (!sry || StrCaseCmp(sry, "auto") == 0);
			float32 rx = rxAuto ? 0.f : ParseFloat(srx);
			float32 ry = ryAuto ? 0.f : ParseFloat(sry);
			if (rxAuto && !ryAuto)
				rx = ry;
			else if (ryAuto && !rxAuto)
				ry = rx;
			if (rx < 0.f)
				rx = 0.f;
			if (ry < 0.f)
				ry = 0.f;
			if (rx > w * 0.5f)
				rx = w * 0.5f;
			if (ry > h * 0.5f)
				ry = h * 0.5f;

			NkShape s2;
			s2.style = st.style;
			NkPathBuilder pb(s2);
			if (rx > 0.f && ry > 0.f) {
				constexpr float32 k = 0.5522847498307933f;
				const float32 cx = rx * k, cy = ry * k;
				const float32 x0 = x, x1 = x + w, y0 = y, y1 = y + h;
				pb.StartContour(x0 + rx, y0);
				pb.LineTo(x1 - rx, y0);
				FlattenCubic(pb, x1 - rx, y0, x1 - rx + cx, y0, x1, y0 + ry - cy, x1, y0 + ry);
				pb.LineTo(x1, y1 - ry);
				FlattenCubic(pb, x1, y1 - ry, x1, y1 - ry + cy, x1 - rx + cx, y1, x1 - rx, y1);
				pb.LineTo(x0 + rx, y1);
				FlattenCubic(pb, x0 + rx, y1, x0 + rx - cx, y1, x0, y1 - ry + cy, x0, y1 - ry);
				pb.LineTo(x0, y0 + ry);
				FlattenCubic(pb, x0, y0 + ry, x0, y0 + ry - cy, x0 + rx - cx, y0, x0 + rx, y0);
			} else {
				pb.StartContour(x, y);
				pb.LineTo(x + w, y);
				pb.LineTo(x + w, y + h);
				pb.LineTo(x, y + h);
			}
			pb.Close();
			ApplyTransform(s2, st.xform);
			shapes.PushBack(traits::NkMove(s2));
		}

		/// @brief Cercle : approxime par 4 Beziers cubiques (k = (4/3)*tan(pi/8) ≈ 0.5523).
		void ShapeFromCircle(NkVector<NkShape> &shapes, const NkAttrPair *a, int32 n, const NkParseState &st) noexcept {
			const char *sr = FindAttr(a, n, "r");
			if (!sr)
				return;
			const float32 cx = ParseFloat(FindAttr(a, n, "cx"));
			const float32 cy = ParseFloat(FindAttr(a, n, "cy"));
			const float32 r = ParseFloat(sr);
			if (r <= 0)
				return;
			NkShape s2;
			s2.style = st.style;
			NkPathBuilder pb(s2);
			const float32 k = 0.5522847498307933f;
			// (19/12/2026) chaque quart coupe au moins a kQuarterTurnDepth (32 segments).
			constexpr int32 p = kQuarterTurnDepth;
			pb.StartContour(cx - r, cy);
			FlattenCubic(pb, cx - r, cy, cx - r, cy - r * k, cx - r * k, cy - r, cx, cy - r, 0, p);
			FlattenCubic(pb, cx, cy - r, cx + r * k, cy - r, cx + r, cy - r * k, cx + r, cy, 0, p);
			FlattenCubic(pb, cx + r, cy, cx + r, cy + r * k, cx + r * k, cy + r, cx, cy + r, 0, p);
			FlattenCubic(pb, cx, cy + r, cx - r * k, cy + r, cx - r, cy + r * k, cx - r, cy, 0, p);
			pb.Close();
			ApplyTransform(s2, st.xform);
			shapes.PushBack(traits::NkMove(s2));
		}

		void ShapeFromEllipse(NkVector<NkShape> &shapes, const NkAttrPair *a, int32 n, const NkParseState &st) noexcept {
			const char *srx = FindAttr(a, n, "rx");
			const char *sry = FindAttr(a, n, "ry");
			if (!srx || !sry)
				return;
			const float32 cx = ParseFloat(FindAttr(a, n, "cx"));
			const float32 cy = ParseFloat(FindAttr(a, n, "cy"));
			const float32 rx = ParseFloat(srx), ry = ParseFloat(sry);
			if (rx <= 0 || ry <= 0)
				return;
			NkShape s2;
			s2.style = st.style;
			NkPathBuilder pb(s2);
			const float32 k = 0.5522847498307933f;
			// (19/12/2026) chaque quart coupe au moins a kQuarterTurnDepth (32 segments).
			constexpr int32 p = kQuarterTurnDepth;
			pb.StartContour(cx - rx, cy);
			FlattenCubic(pb, cx - rx, cy, cx - rx, cy - ry * k, cx - rx * k, cy - ry, cx, cy - ry, 0, p);
			FlattenCubic(pb, cx, cy - ry, cx + rx * k, cy - ry, cx + rx, cy - ry * k, cx + rx, cy, 0, p);
			FlattenCubic(pb, cx + rx, cy, cx + rx, cy + ry * k, cx + rx * k, cy + ry, cx, cy + ry, 0, p);
			FlattenCubic(pb, cx, cy + ry, cx - rx * k, cy + ry, cx - rx, cy + ry * k, cx - rx, cy, 0, p);
			pb.Close();
			ApplyTransform(s2, st.xform);
			shapes.PushBack(traits::NkMove(s2));
		}

		void ShapeFromLine(NkVector<NkShape> &shapes, const NkAttrPair *a, int32 n, const NkParseState &st) noexcept {
			NkShape s2;
			s2.style = st.style;
			NkPathBuilder pb(s2);
			pb.StartContour(ParseFloat(FindAttr(a, n, "x1")), ParseFloat(FindAttr(a, n, "y1")));
			pb.LineTo(ParseFloat(FindAttr(a, n, "x2")), ParseFloat(FindAttr(a, n, "y2")));
			ApplyTransform(s2, st.xform);
			shapes.PushBack(traits::NkMove(s2));
		}

		void ShapeFromPolygon(NkVector<NkShape> &shapes, const NkAttrPair *a, int32 n, const NkParseState &st,
							  bool closed) noexcept {
			const char *pts = FindAttr(a, n, "points");
			if (!pts)
				return;
			NkShape s2;
			s2.style = st.style;
			NkPathBuilder pb(s2);
			const char *p = pts;
			bool first = true;
			while (*p) {
				p = SkipWSComma(p);
				if (!*p)
					break;
				const float32 x = ParseFloat(p, &p);
				p = SkipWSComma(p);
				if (!*p && first)
					break;
				const float32 y = ParseFloat(p, &p);
				if (first) {
					pb.StartContour(x, y);
					first = false;
				} else
					pb.LineTo(x, y);
			}
			if (closed)
				pb.Close();
			ApplyTransform(s2, st.xform);
			shapes.PushBack(traits::NkMove(s2));
		}

		// ─────────────────────────────────────────────────────────────────────────────
		// <image> : LA SOURCE : « data:image/...;base64,... » ou un chemin RELATIF AU
		// FICHIER SVG. Un href relatif ne veut rien dire sans savoir d'ou l'on lit :
		// le dossier du .svg est donc porte jusqu'ici (nullptr = on ne sait pas, et
		// on le DIT au lieu de deviner un chemin depuis le repertoire courant).
		// ─────────────────────────────────────────────────────────────────────────────

		/// @brief Decode « data:<type>;base64,<charge> ». @return image invalide si ce n'est
		/// pas une URL de donnees, ou si la charge est illisible (dit par l'appelant).
		NkImage ImageFromDataURL(const char *href, bool &wasDataURL) noexcept {
			wasDataURL = false;
			NkImage empty;
			if (!href || SvgStrNCmp(href, "data:", 5) != 0)
				return empty;
			wasDataURL = true;
			// on saute jusqu'a la virgule ; on exige base64 (le pourcent-encodage
			// d'un SVG imbrique n'est pas lu -- ce serait un autre palier, et il est dit)
			const char *comma = href;
			while (*comma && *comma != ',')
				++comma;
			if (*comma != ',')
				return empty;
			bool b64 = false;
			for (const char *p = href + 5; p < comma; ++p) {
				if (SvgStrNCmp(p, "base64", 6) == 0) {
					b64 = true;
					break;
				}
			}
			if (!b64) {
				logger.Warn("[SVG] <image> : data: sans « base64 » -- charge non lue.");
				return empty;
			}
			const char *payload = comma + 1;
			const usize nChars = SvgStrLen(payload);
			if (nChars == 0)
				return empty;
			// 4 caracteres -> 3 octets ; on alloue large, NkDecode rend la taille exacte
			const usize capacity = (nChars / 4u + 2u) * 3u;
			uint8 *raw = (uint8 *)NkAlloc(capacity);
			if (!raw)
				return empty;
			usize written = 0;
			const NkStringView view(payload, nChars);
			// NkDecode ECHOUE sur un caractere invalide (il ne devine pas) : on relaie
			// cet echec au lieu de peindre du bruit.
			if (!encoding::base64::NkDecode(view, raw, &written) || written == 0) {
				NkFree(raw);
				logger.Warn("[SVG] <image> : base64 illisible -- image ignoree.");
				return empty;
			}
			NkImage im;
			// 4 canaux exiges : le rasteriseur compose en RGBA, un PNG gris ou sans
			// alpha doit arriver au meme format que les autres.
			if (!im.LoadFromMemory(raw, written, 4)) {
				NkFree(raw);
				logger.Warn("[SVG] <image> : les octets base64 ne sont AUCUN des formats connus de NKImage.");
				return NkImage();
			}
			NkFree(raw);
			return im;
		}

		/// @brief Joint le dossier du .svg et un href relatif. Un href ABSOLU (C:/..., /...)
		/// est pris tel quel.
		void JoinPath(char *out, usize outSz, const char *base, const char *href) noexcept {
			out[0] = 0;
			if (!href)
				return;
			const bool absolute = (href[0] == '/' || href[0] == '\\' ||
								   (href[0] && href[1] == ':' && (href[2] == '/' || href[2] == '\\')));
			if (absolute || !base || !*base) {
				SvgStrNCpy(out, href, outSz - 1);
				out[outSz - 1] = 0;
				return;
			}
			SvgStrNCpy(out, base, outSz - 1);
			out[outSz - 1] = 0;
			usize l = SvgStrLen(out);
			if (l > 0 && out[l - 1] != '/' && out[l - 1] != '\\' && l + 1 < outSz) {
				out[l++] = '/';
				out[l] = 0;
			}
			SvgStrNCat(out, href, outSz - l - 1);
		}

		/// @brief Lit « <align> [meet|slice] » en entier : l'ajustement ET les deux
		/// alignements. Le defaut de la norme est `xMidYMid meet`.
		void ReadPreserveAspectRatio(const char *par, NkFitKind &fit, NkAlign &ax, NkAlign &ay) noexcept {
			fit = NkFitKind::NK_FitKind_Meet;
			ax = ay = NkAlign::NK_Align_Mid;
			if (!par)
				return;
			const char *p = SkipWS(par);
			if (SvgStrNCmp(p, "none", 4) == 0) {
				fit = NkFitKind::NK_FitKind_None;
				return;
			}
			for (const char *q = p; *q; ++q)
				if (SvgStrNCmp(q, "slice", 5) == 0) {
					fit = NkFitKind::NK_FitKind_Slice;
					break;
				}
			// ⚠️ LE JETON, PAS LA SOUS-CHAINE. « xMaxYMid » contient DEUX `x` : celui
			// du debut, et celui de « Max ». Balayer toute la chaine trouvait le
			// second (suivi de « YMid ») et ecrasait l'alignement lu au premier --
			// `xMaxYMid` rendait donc `xMidYMid`, en silence. L'alignement est UN
			// jeton de huit caracteres, en tete : on le lit LA, une fois.
			//   « x » + Min|Mid|Max + « Y » + Min|Mid|Max
			if (p[0] == 'x' && p[1] && p[2] && p[3] && p[4] == 'Y' && p[5] && p[6] && p[7]) {
				if (SvgStrNCmp(p + 1, "Min", 3) == 0)
					ax = NkAlign::NK_Align_Min;
				else if (SvgStrNCmp(p + 1, "Max", 3) == 0)
					ax = NkAlign::NK_Align_Max;
				else
					ax = NkAlign::NK_Align_Mid;
				if (SvgStrNCmp(p + 5, "Min", 3) == 0)
					ay = NkAlign::NK_Align_Min;
				else if (SvgStrNCmp(p + 5, "Max", 3) == 0)
					ay = NkAlign::NK_Align_Max;
				else
					ay = NkAlign::NK_Align_Mid;
			}
		}

		void ShapeFromImage(NkVector<NkShape> &shapes, const NkAttrPair *a, int32 n, const NkParseState &st,
							const char *baseDir, NkSkipList &skips) noexcept {
			const char *href = FindAttr(a, n, "href");
			if (!href)
				href = FindAttr(a, n, "xlink:href");
			if (!href || !*href)
				return;
			const float32 w = ParseFloat(FindAttr(a, n, "width"));
			const float32 h = ParseFloat(FindAttr(a, n, "height"));
			if (w <= 0.f || h <= 0.f)
				return;
			const float32 x = ParseFloat(FindAttr(a, n, "x"));
			const float32 y = ParseFloat(FindAttr(a, n, "y"));

			bool dataURL = false;
			NkImage im = ImageFromDataURL(href, dataURL);
			if (!dataURL) {
				char path[1024];
				JoinPath(path, sizeof(path), baseDir, href);
				if (!path[0])
					return;
				if (!baseDir && href[0] != '/' && !(href[0] && href[1] == ':')) {
					if (skips.Record("image-href-relatif"))
						logger.Warn("[SVG] <image href=\"{0}\"> : le SVG a ete decode SANS son dossier "
									"(Decode d'un buffer) -- le chemin est resolu depuis le repertoire courant.",
									href);
				}
				if (!im.Load(path, 4)) {
					logger.Warn("[SVG] <image> : « {0} » illisible -- image ignoree (le cadre reste vide).", path);
					return;
				}
			}
			if (!im.IsValid())
				return;

			const char *par = FindAttr(a, n, "preserveAspectRatio");

			NkShape s2;
			s2.style = st.style;
			s2.img = traits::NkMove(im);
			s2.ix = x;
			s2.iy = y;
			s2.iw = w;
			s2.ih = h;
			ReadPreserveAspectRatio(par, s2.fit, s2.alignX, s2.alignY);
			// les quatre coins de la boite, comme pour toute shape : ils donnent la
			// bbox de balayage, et ils suivent le transform du groupe parent.
			NkPathBuilder pb(s2);
			pb.StartContour(x, y);
			pb.LineTo(x + w, y);
			pb.LineTo(x + w, y + h);
			pb.LineTo(x, y + h);
			pb.Close();
			ApplyTransform(s2, st.xform);
			shapes.PushBack(traits::NkMove(s2));
		}

		void ShapeFromPath(NkVector<NkShape> &shapes, const NkAttrPair *a, int32 n, const NkParseState &st) noexcept {
			const char *d = FindAttr(a, n, "d");
			if (!d)
				return;
			NkShape s2;
			s2.style = st.style;
			NkPathBuilder pb(s2);
			ParsePathD(d, pb);
			ApplyTransform(s2, st.xform);
			shapes.PushBack(traits::NkMove(s2));
		}

