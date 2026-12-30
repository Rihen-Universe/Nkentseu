/**
 * @file NkSVGText.inl
 * @brief Le texte du codec SVG (SECTION 7bis) : <text> et ses fragments, les contours des glyphes fournis par
 *        une source injectée (NKImage ne dépend pas de NKFont).
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme, après NkSVGElements.inl : il ne se
 *       compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ═════════════════════════════════════════════════════════════════════════════
		// SECTION 7bis : <text> : LES CONTOURS DES GLYPHES, PAR UNE SOURCE INJECTEE
		// -----------------------------------------------------------------------------
		// NKImage NE DEPEND PAS DE NKFont, et ce n'est pas un detail de plomberie.
		// Faire dependre NKImage de NKFont reglait le texte d'un trait -- et faisait
		// payer les polices embarquees a TOUT consommateur de NKImage, y compris
		// celui qui ne veut que decoder un PNG. Nkentseu vise `Bare` (une console
		// sans OS) et le Web : ce poids n'y est pas negociable.
		//
		// Arbitrage du 2026-09-05 (sortie 2 de la porte des cycles) : LE BAS DEFINIT,
		// LE HAUT IMPLEMENTE ET INJECTE.
		//   - NKCore declare `NkIGlyphSource` / `NkIGlyphSink` -- le contrat minimal
		//     pour dessiner un glyphe : choisir une fonte, l'avance, les contours ;
		//   - NKFont l'implemente (`NkFontGlyphSource`) ;
		//   - ici on ne connait QUE le contrat. Aucune arete NKImage <-> NKFont dans
		//     les .jenga : c'est verifiable par un grep, et le banc le verifie.
		//
		// SANS SOURCE INJECTEE, le texte est SAUTE ET DIT (comme <use> ou <mask>),
		// jamais rendu vide en silence. L'application choisit, en une ligne :
		//     static NkFontGlyphSource glyphes;                 // NKFont
		//     NkSVGCodec::SetDefaultGlyphSource(&glyphes);
		//
		// POURQUOI LES CONTOURS ET PAS UN ATLAS. Un atlas est rasterise A UNE TAILLE
		// en pixels ; un SVG se re-rasterise a n'importe quelle taille (c'est son
		// interet) et porte des matrices qui tournent. Un atlas etire par une matrice
		// rend flou -- c'est ce que la sonde 81 de NkUIDesign mesure et refuse. Les
		// contours suivent la matrice sans perte, passent par le meme anticrenelage
		// que les formes, et acceptent un degrade.
		//
		// ⚠️ `font-size` EST LE CADRATIN (em) en SVG comme en CSS. NkFontAtlas
		// echelonne par (ascender - descender) : pour Inter les deux different d'un
		// facteur mesure a 1,25. On suit LA NORME -- un .svg doit etre juste pour un
		// navigateur d'abord -- et le temoin croise NOMME l'ecart avec le peintre.
		// ═════════════════════════════════════════════════════════════════════════════

		/// @brief Recoit les contours d'un glyphe et les pousse dans une NkShape. Les courbes
		/// sont aplaties ICI, avec la tolerance du rasteriseur qui va les remplir --
		/// c'est pour ca que la source rend des courbes et non des points.
		class NkGlyphSink final : public NkIGlyphSink {
			public:
				explicit NkGlyphSink(NkPathBuilder &pb) noexcept : mPb(pb) {
				}

				void GlyphMoveTo(float32 x, float32 y) noexcept override {
					if (mOpen)
						mPb.Close();
					mPb.StartContour(x, y);
					mOpen = true;
					mX = x;
					mY = y;
				}

				void GlyphLineTo(float32 x, float32 y) noexcept override {
					mPb.LineTo(x, y);
					mX = x;
					mY = y;
				}

				void GlyphQuadTo(float32 cx, float32 cy, float32 x, float32 y) noexcept override {
					FlattenQuad(mPb, mX, mY, cx, cy, x, y);
					mX = x;
					mY = y;
				}

				void GlyphCubicTo(float32 c1x, float32 c1y, float32 c2x, float32 c2y, float32 x,
								  float32 y) noexcept override {
					FlattenCubic(mPb, mX, mY, c1x, c1y, c2x, c2y, x, y);
					mX = x;
					mY = y;
				}

				void GlyphClose() noexcept override {
					// UN CONTOUR DE GLYPHE EST TOUJOURS FERME : laisse ouvert, il fait
					// fuir le remplissage nonzero sur toute la ligne.
					if (mOpen)
						mPb.Close();
					mOpen = false;
				}

			private:
				NkPathBuilder &mPb;
				float32 mX = 0.f, mY = 0.f;
				bool mOpen = false;
		};

		/// @brief Un morceau de texte : le contenu direct d'un <text>, ou celui d'un <tspan>.
		struct NkTextFragment {
				char txt[512] = {0};
				float32 fontSize = 16.f;
				char family[64] = {0};
				int32 weight = 400;
				NkSVGStyle style;
				char fillRef[64] = {0};
				bool posX = false, posY = false; ///< le fragment repositionne le curseur
				float32 x = 0.f, y = 0.f;
		};

		/// @brief L'etat d'un <text> en cours : on accumule les fragments jusqu'a </text>,
		/// PARCE QUE `text-anchor` a besoin de la largeur TOTALE, qu'on ne connait
		/// qu'a la fermeture. Poser les glyphes au fil de l'eau aurait interdit
		/// « middle » et « end », ou impose une seconde passe.
		/// Ou poser la ligne de base par rapport a `y` (dominant-baseline).
		enum class NkBaseline : uint8 {
			NK_Baseline_Alphabetic = 0, ///< le defaut : y EST la ligne de base
			NK_Baseline_Middle,			///< middle / central : le milieu de la hauteur d'x
			NK_Baseline_Hanging,		///< hanging / text-before-edge : y est le HAUT
			NK_Baseline_Bottom			///< text-after-edge : y est le BAS
		};

		struct NkTextState {
				bool active = false;
				float32 x = 0.f, y = 0.f;
				int32 anchor = 0; ///< 0 start, 1 middle, 2 end
				bool preserve = false;
				NkBaseline line = NkBaseline::NK_Baseline_Alphabetic;
				float32 wantedLength = 0.f; ///< textLength ; 0 = libre
				bool adjustGlyphs = false;	///< lengthAdjust="spacingAndGlyphs"
				char pathRef[64] = {0};		///< <textPath href="#id">
				NkVector<NkTextFragment> frags;
				NkSVGTransform xform = NkSVGTransform::Identity();
		};

		/// @brief Decode les entites XML et applique la regle des blancs de SVG :
		/// sans xml:space="preserve", les blancs sont reduits a UN espace et les
		/// bords sont rognes -- sans quoi l'INDENTATION du fichier deviendrait du
		/// texte visible.
		void CleanText(const char *src, usize n, bool preserve, char *out, usize outSz) noexcept {
			usize o = 0;
			bool prevSpace = true; // rogne les blancs de tete
			for (usize i = 0; i < n && o + 1 < outSz; ++i) {
				char c = src[i];
				if (c == '&') { // entites
					if (SvgStrNCmp(src + i, "&amp;", 5) == 0) {
						c = '&';
						i += 4;
					} else if (SvgStrNCmp(src + i, "&lt;", 4) == 0) {
						c = '<';
						i += 3;
					} else if (SvgStrNCmp(src + i, "&gt;", 4) == 0) {
						c = '>';
						i += 3;
					} else if (SvgStrNCmp(src + i, "&quot;", 6) == 0) {
						c = '"';
						i += 5;
					} else if (SvgStrNCmp(src + i, "&apos;", 6) == 0) {
						c = '\'';
						i += 5;
					} else if (src[i + 1] == '#') {
						usize j = i + 2;
						int32 code = 0;
						if (src[j] == 'x' || src[j] == 'X') {
							++j;
							while (j < n && HexDigit(src[j]) >= 0)
								code = code * 16 + HexDigit(src[j++]);
						} else {
							while (j < n && IsDigit(src[j]))
								code = code * 10 + (src[j++] - '0');
						}
						if (j < n && src[j] == ';' && code > 0) {
							char buf[8];
							const int32 nb = EncoderUTF8((uint32)code, buf, (int32)sizeof(buf));
							for (int32 k = 0; k < nb && o + 1 < outSz; ++k)
								out[o++] = buf[k];
							i = j;
							prevSpace = false;
							continue;
						}
					}
				}
				if (!preserve && IsSpace(c)) {
					if (prevSpace)
						continue;
					c = ' ';
					prevSpace = true;
				} else {
					prevSpace = false;
				}
				out[o++] = c;
			}
			if (!preserve)
				while (o > 0 && out[o - 1] == ' ')
					--o;
			out[o] = 0;
		}

		/// @brief Choisit la fonte du fragment et DIT le repli, une fois par famille.
		void ChooseFont(NkIGlyphSource &src, const NkTextFragment &fr, NkSkipList &skips) noexcept {
			// « Inter, sans-serif » -> « Inter » : guillemets et espaces retires.
			char fam[64];
			fam[0] = 0;
			{
				const char *p = SkipWS(fr.family);
				usize i = 0;
				while (*p && *p != ',' && i + 1 < sizeof(fam)) {
					if (*p != '"' && *p != '\'')
						fam[i++] = *p;
					++p;
				}
				while (i > 0 && IsSpace(fam[i - 1]))
					--i;
				fam[i] = 0;
			}
			if (!src.SelectFace(fam[0] ? fam : nullptr, fr.weight)) {
				char key[96];
				NkSnprintf(key, sizeof(key), "police:%s", fam[0] ? fam : "(defaut)");
				if (skips.Record(key))
					logger.Warn("[SVG] <text font-family=\"{0}\"> : police indisponible -- repli sur « {1} ». La "
								"forme des glyphes n'est PAS celle demandee.",
								fam[0] ? fam : "(defaut)", src.ActiveFamily());
			}
		}

		/// @brief Le chemin d'un <textPath>, aplati en polyligne, avec ses longueurs cumulees.
		struct NkTextPath {
				NkVector<float32> xs, ys, cumulative;
				float32 total = 0.f;

				/// @brief Le point et la TANGENTE a la distance @p d le long du chemin.
				bool Au(float32 d, float32 &x, float32 &y, float32 &tx, float32 &ty) const noexcept {
					if (xs.Size() < 2u)
						return false;
					if (d < 0.f || d > total)
						return false; // hors du chemin : le glyphe n'est pas pose (norme)
					uint32 i = 1;
					while (i + 1u < xs.Size() && cumulative[i] < d)
						++i;
					const float32 d0 = cumulative[i - 1u], d1 = cumulative[i];
					const float32 seg = (d1 - d0) > 1e-6f ? (d1 - d0) : 1e-6f;
					const float32 t = (d - d0) / seg;
					x = xs[i - 1u] + (xs[i] - xs[i - 1u]) * t;
					y = ys[i - 1u] + (ys[i] - ys[i - 1u]) * t;
					tx = (xs[i] - xs[i - 1u]) / seg;
					ty = (ys[i] - ys[i - 1u]) / seg;
					return true;
				}
		};

		/// @brief La largeur d'un fragment, en unites utilisateur (somme des avances).
		/// Le CRENAGE n'est PAS applique : le peintre de NKGui ne l'applique pas non
		/// plus (`x += g->advanceX`), et le temoin croise compare les deux.
		float32 FragmentWidth(NkIGlyphSource &src, const NkTextFragment &fr) noexcept {
			const char *p = fr.txt;
			const char *end = p + SvgStrLen(p);
			float32 w = 0.f;
			while (p < end) {
				const uint32 cp = DecoderUTF8(p, end);
				if (cp == 0u)
					break;
				w += src.Advance(cp, fr.fontSize);
			}
			return w;
		}

		/// @brief Pose les contours d'un fragment dans @p sh, a partir de (penX, penY).
		void ContoursDuFragment(NkShape &sh, NkIGlyphSource &src, const NkTextFragment &fr, float32 &penX, float32 penY,
								float32 extraSpace = 0.f) noexcept {
			NkPathBuilder pb(sh);
			NkGlyphSink sink(pb);
			const char *p = fr.txt;
			const char *end = p + SvgStrLen(p);
			while (p < end) {
				const uint32 cp = DecoderUTF8(p, end);
				if (cp == 0u)
					break;
				src.Outline(cp, fr.fontSize, penX, penY, sink); // false = espace : normal
				penX += src.Advance(cp, fr.fontSize) + extraSpace;
			}
		}

		// ─────────────────────────────────────────────────────────────────────────────
		// <textPath> : CHAQUE GLYPHE SUR SA TANGENTE
		// -----------------------------------------------------------------------------
		// Un glyphe est pose au MILIEU de son avance sur le chemin, tourne selon la
		// tangente a cet endroit. Le poser a son bord gauche ferait pivoter les
		// lettres autour d'un point excentre et les ferait « glisser » dans les
		// virages -- le milieu est ce qui donne un texte lisible en courbe.
		// ─────────────────────────────────────────────────────────────────────────────
		void ContoursOnPath(NkShape &sh, NkIGlyphSource &src, const NkTextFragment &fr, const NkTextPath &path,
							float32 &distance, float32 extraSpace = 0.f) noexcept {
			const char *p = fr.txt;
			const char *end = p + SvgStrLen(p);
			while (p < end) {
				const uint32 cp = DecoderUTF8(p, end);
				if (cp == 0u)
					break;
				const float32 av = src.Advance(cp, fr.fontSize);
				float32 x = 0.f, y = 0.f, tx = 1.f, ty = 0.f;
				if (path.Au(distance + av * 0.5f, x, y, tx, ty)) {
					// on emet le glyphe a l'origine, puis on le TOURNE sur sa tangente :
					// la source ne sait poser qu'un glyphe droit, et c'est tres bien --
					// une affine par glyphe suffit, et elle vit ici.
					const uint32 before = sh.xs.Size();
					NkPathBuilder pb(sh);
					NkGlyphSink sink(pb);
					src.Outline(cp, fr.fontSize, -av * 0.5f, 0.f, sink);
					for (uint32 k = before; k < sh.xs.Size(); ++k) {
						const float32 gx = sh.xs[k], gy = sh.ys[k];
						sh.xs[k] = x + tx * gx - ty * gy;
						sh.ys[k] = y + ty * gx + tx * gy;
					}
				}
				distance += av + extraSpace;
			}
		}

		/// @brief Ferme un <text> : c'est ICI qu'on connait la largeur totale, donc l'ancrage.
		void FinishText(NkVector<NkShape> &shapes, NkTextState &ts, NkIGlyphSource *source, NkSkipList &skips,
						const NkTextPath *path = nullptr) noexcept {
			if (!ts.active)
				return;
			ts.active = false;
			if (ts.frags.IsEmpty())
				return;
			if (!source) {
				// PAS DE SOURCE : on ne peint rien, ET ON LE DIT. Un <text> avale en
				// silence donnerait une image incomplete qui a l'air complete.
				if (skips.Record("text"))
					logger.Warn("[SVG] <text> saute : aucune source de glyphes fournie. Injectez-en une "
								"(NkSVGCodec::SetDefaultGlyphSource) -- NKFont en fournit une avec "
								"NkFontGlyphSource.");
				return;
			}

			// largeur totale (l'ancrage a besoin de la connaitre AVANT de poser)
			float32 width = 0.f;
			for (uint32 i = 0; i < ts.frags.Size(); ++i) {
				ChooseFont(*source, ts.frags[i], skips);
				width += FragmentWidth(*source, ts.frags[i]);
			}
			// ── textLength : le texte est ETIRE ou COMPRIME pour tenir la mesure ──
			//    « spacing » (le defaut) repartit l'ecart entre les glyphes ;
			//    « spacingAndGlyphs » met tout a l'echelle, glyphes compris.
			float32 extraSpace = 0.f, scaleGlyphs = 1.f;
			int32 nbGlyphs = 0;
			for (uint32 i = 0; i < ts.frags.Size(); ++i)
				for (const char *p = ts.frags[i].txt; *p; ++p)
					if (((uint8)*p & 0xC0u) != 0x80u)
						++nbGlyphs;
			if (ts.wantedLength > 0.f && width > 1e-4f) {
				if (ts.adjustGlyphs) {
					scaleGlyphs = ts.wantedLength / width;
				} else if (nbGlyphs > 1) {
					extraSpace = (ts.wantedLength - width) / (float32)(nbGlyphs - 1);
				}
				width = ts.wantedLength;
			}

			float32 penX = ts.x;
			if (ts.anchor == 1)
				penX -= width * 0.5f;
			else if (ts.anchor == 2)
				penX -= width;
			// ── dominant-baseline : `y` ne designe pas toujours la ligne de base ──
			float32 penY = ts.y;
			if (ts.line != NkBaseline::NK_Baseline_Alphabetic && source) {
				float32 asc = 0.f, desc = 0.f;
				if (source->Metrics(ts.frags[0].fontSize, asc, desc)) {
					if (ts.line == NkBaseline::NK_Baseline_Middle)
						penY += (asc - desc) * 0.5f;
					else if (ts.line == NkBaseline::NK_Baseline_Hanging)
						penY += asc;
					else if (ts.line == NkBaseline::NK_Baseline_Bottom)
						penY -= desc;
				} else if (skips.Record("dominant-baseline-metriques")) {
					logger.Warn("[SVG] dominant-baseline demande, mais la source de glyphes ne fournit pas de "
								"metriques -- `y` est traite comme la ligne de base.");
				}
			}

			NkShape sh;
			sh.style = ts.frags[0].style;
			// LES GLYPHES SE REMPLISSENT EN NONZERO. Un `fill-rule="evenodd"` herite
			// d'un ancetre creverait les contre-formes (le O deviendrait plein, le e
			// perdrait son oeil) : la regle du texte n'est pas celle du dessin.
			sh.style.fillEvenOdd = false;
			SvgStrNCpy(sh.fillRef, ts.frags[0].fillRef, 63);

			bool simulatedBold = false;
			for (uint32 i = 0; i < ts.frags.Size(); ++i) {
				NkTextFragment &fr = ts.frags[i];
				ChooseFont(*source, fr, skips);
				if (fr.posX)
					penX = fr.x;
				if (fr.posY)
					penY = fr.y;
				NkTextFragment adjust = fr;
				if (scaleGlyphs != 1.f)
					adjust.fontSize = fr.fontSize * scaleGlyphs;
				if (path)
					ContoursOnPath(sh, *source, adjust, *path, penX, extraSpace);
				else
					ContoursDuFragment(sh, *source, adjust, penX, penY, extraSpace);
				if (fr.weight >= 600)
					simulatedBold = true;
			}
			if (sh.contourStart.IsEmpty())
				return;
			// FAUSSE GRAISSE : les polices embarquees n'ont qu'une coupe. Un
			// font-weight >= 600 est rendu par un TRAIT de la couleur du remplissage
			// autour du glyphe -- plus d'encre, la meme forme. Ce n'est pas un vrai
			// Bold dessine par un typographe, et c'est dit.
			// LA SIMULATION N'A LIEU QUE SI LA SOURCE N'A PAS DE VRAIE COUPE GRASSE.
			// Quand l'application en declare une, on la prend -- un vrai Bold dessine
			// par un typographe n'a pas les memes formes qu'un contour epaissi, et
			// l'epaissir en plus le rendrait pateux.
			if (simulatedBold && source->ActiveWeight() < 600) {
				sh.style.stroke = sh.style.fill;
				sh.style.strokeOpacity = sh.style.fillOpacity;
				sh.style.strokeWidth = ts.frags[0].fontSize * 0.03f;
				if (skips.Record("font-weight"))
					logger.Warn("[SVG] font-weight >= 600 : la source de glyphes n'offre pas de coupe grasse -- "
								"graisse SIMULEE par un trait (ce n'est pas un vrai Bold). Une application peut "
								"en declarer une (NkFontGlyphSource::AjouterFonteFichier).");
			}
			ApplyTransform(sh, ts.xform);
			sh.ctm = ts.xform;
			shapes.PushBack(traits::NkMove(sh));
		}

