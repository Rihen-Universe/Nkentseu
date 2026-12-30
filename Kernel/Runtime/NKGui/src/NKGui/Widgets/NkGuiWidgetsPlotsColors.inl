/**
 * @file NkGuiWidgetsPlotsColors.inl
 * @brief Widgets immédiats, les graphiques (barre de progression, courbes, histogrammes) et les couleurs
 *        (bouton, sélecteur, champ).
 * @note Morceau de NkGuiWidgets.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ── Graphiques ────────────────────────────────────────────────────────
		void ProgressBar(NkGuiContext &ctx, float32 fraction, const char *overlay) noexcept {
			fraction = math::NkClamp(fraction, 0.f, 1.f);
			const float32 h = ctx.ItemHeight();
			const NkRect r = ctx.NextItemRect(0.f, h);
			ctx.DL().AddRectFilled(r, ctx.theme.track, ctx.theme.rounding);
			if (fraction > 0.f)
				ctx.DL().AddRectFilled({r.x, r.y, r.w * fraction, r.h}, ctx.theme.accent, ctx.theme.rounding);
			ctx.DL().AddRect(r, ctx.theme.border, 1.f, ctx.theme.rounding);
			NkString pct;
			const char *txt = overlay;

			if (!txt) {
				pct = NkString::Format("%d%%", static_cast<int32>(fraction * 100.f + 0.5f));
				txt = pct.CStr();
			}

			DrawCenteredLabel(ctx, r, txt, ctx.theme.text);
		}

		// Cœur partagé PlotLines / PlotHistogram.
		static void PlotEx(NkGuiContext &ctx, const char *label, const float32 *values, int32 count, float32 minV,
						   float32 maxV, float32 height, bool histogram) noexcept {
			const float32 h = height > 0.f ? height : 60.f;
			const NkRect r = ctx.NextItemRect(0.f, h);
			ctx.DL().AddRectFilled(r, ctx.theme.track, ctx.theme.rounding);
			ctx.DL().AddRect(r, ctx.theme.border, 1.f, ctx.theme.rounding);
			if (!values || count < 1)
				return;

			// Échelle : AUTO si maxV<=minV.
			float32 lo = minV, hi = maxV;
			if (hi <= lo) {
				lo = values[0];
				hi = values[0];

				for (int32 i = 1; i < count; ++i) {
					lo = math::NkMin(lo, values[i]);
					hi = math::NkMax(hi, values[i]);
				}
			}

			if (hi <= lo)
				hi = lo + 1.f;

			const float32 pad = 3.f;
			const NkRect g = {r.x + pad, r.y + pad, r.w - 2.f * pad, r.h - 2.f * pad};
			const bool hov = NkGuiRectContains(r, ctx.input.mousePos) &&
							 NkGuiRectContains(ctx.DL().CurrentClip(), ctx.input.mousePos);
			int32 hoverIdx = -1;

			const float32 invRange = g.h / (hi - lo);
			// y d'une valeur (0 = haut).
			const auto yOf = [&](float32 v) -> float32 {
				// L'ordonnée d'une valeur dans le cadre du graphe.
				return g.y + g.h - (v - lo) * invRange;
			};

			if (histogram) {
				const float32 base = (lo < 0.f && hi > 0.f) ? yOf(0.f) : g.y + g.h;
				const float32 bw = g.w / static_cast<float32>(count);

				for (int32 i = 0; i < count; ++i) {
					const float32 vx = g.x + bw * static_cast<float32>(i);
					const float32 vy = yOf(values[i]);
					const bool hb = hov && ctx.input.mousePos.x >= vx && ctx.input.mousePos.x < vx + bw;
					if (hb)
						hoverIdx = i;
					const float32 y0 = math::NkMin(vy, base), y1 = math::NkMax(vy, base);
					ctx.DL().AddRectFilled({vx + 1.f, y0, bw - 2.f, y1 - y0},
										   hb ? ctx.theme.buttonHover : ctx.theme.accent, 0.f);
				}
			} else {
				const float32 dx = count > 1 ? g.w / static_cast<float32>(count - 1) : 0.f;
				for (int32 i = 1; i < count; ++i)
					ctx.DL().AddLine({g.x + dx * (i - 1), yOf(values[i - 1])}, {g.x + dx * i, yOf(values[i])},
									 ctx.theme.accent, 1.6f);
				if (hov && count > 1) {
					int32 idx = static_cast<int32>(math::NkRound((ctx.input.mousePos.x - g.x) / dx));
					hoverIdx = math::NkClamp(idx, 0, count - 1);
					const NkVec2 hp = {g.x + dx * hoverIdx, yOf(values[hoverIdx])};
					ctx.DL().AddLine({hp.x, g.y}, {hp.x, g.y + g.h}, ctx.theme.border, 1.f);
					ctx.DL().AddCircleFilled(hp, 3.f, ctx.theme.text);
				}
			}

			if (!ctx.font || !ctx.font->Valid())
				return;
			const float32 baseY = r.y + ctx.font->Ascent() + 3.f;
			if (label && *label)
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 5.f, baseY}, label, ctx.theme.textDisabled,
								 -1.f, 0.f, LabelEnd(label));
			// ⭐ valeur sous le curseur affichée en direct (amélioration vs ImGui).
			if (hoverIdx >= 0) {
				const NkString s = NkString::Format("%.2f", values[hoverIdx]);
				const float32 tw = ctx.font->MeasureWidth(s.CStr());
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + r.w - tw - 5.f, baseY}, s.CStr(),
								 ctx.theme.text);
			}
		}

		void PlotLines(NkGuiContext &ctx, const char *label, const float32 *values, int32 count, float32 minV,
					   float32 maxV, float32 height) noexcept {
			PlotEx(ctx, label, values, count, minV, maxV, height, false);
		}

		void PlotHistogram(NkGuiContext &ctx, const char *label, const float32 *values, int32 count, float32 minV,
						   float32 maxV, float32 height) noexcept {
			PlotEx(ctx, label, values, count, minV, maxV, height, true);
		}

		// ── Couleur ───────────────────────────────────────────────────────────
		namespace {
			uint8 ColQ(float32 v) noexcept {
				v = math::NkClamp(v, 0.f, 1.f);
				return static_cast<uint8>(v * 255.f + 0.5f);
			}

			NkColor ColFromF(const float32 *c, bool alpha) noexcept {
				return NkColor{ColQ(c[0]), ColQ(c[1]), ColQ(c[2]), alpha ? ColQ(c[3]) : static_cast<uint8>(255)};
			}

			int32 PickerFind(NkGuiContext &ctx, NkGuiId id) noexcept {
				for (uint32 i = 0; i < ctx.pickerKeys.Size(); ++i)
					if (ctx.pickerKeys[i] == id)
						return static_cast<int32>(i);
				return -1;
			}

			// HSV courant (préserve la teinte mémorisée si le RGB n'a pas changé hors-picker).
			NkVec4 PickerGetHSV(NkGuiContext &ctx, NkGuiId id, const float32 *col) noexcept {
				const int32 idx = PickerFind(ctx, id);
				if (idx >= 0) {
					const NkVec4 st = ctx.pickerHSV[idx];
					const NkColor rgb = NkColor::FromHSV(math::NkHSV(st.x, st.y, st.z));
					const float32 tol = 1.6f / 255.f;
					if (math::NkAbs(rgb.r / 255.f - col[0]) < tol && math::NkAbs(rgb.g / 255.f - col[1]) < tol &&
						math::NkAbs(rgb.b / 255.f - col[2]) < tol)
						return NkVec4{st.x, st.y, st.z, col[3]}; // garde la teinte
				}

				const math::NkHSV h = ColFromF(col, true).ToHSV();
				return NkVec4{h.hue, h.saturation, h.value, col[3]};
			}

			void PickerSetHSV(NkGuiContext &ctx, NkGuiId id, const NkVec4 &v) noexcept {
				const int32 idx = PickerFind(ctx, id);
				if (idx >= 0)
					ctx.pickerHSV[idx] = v;
				else {
					ctx.pickerKeys.PushBack(id);
					ctx.pickerHSV.PushBack(v);
				}
			}

			// Vrai tant qu'on glisse dans `region` (clic dedans → capture, suit la souris hors-zone).
			bool ColorDragRegion(NkGuiContext &ctx, NkGuiId subid, const NkRect &region) noexcept {
				const bool hov = ctx.ItemHoverable(region, subid);
				if (hov && ctx.input.mouseClicked[0])
					ctx.activeId = subid;
				if (ctx.activeId == subid) {
					if (ctx.input.mouseReleased[0])
						ctx.activeId = NKGUI_ID_NONE;
					return true;
				}

				return false;
			}

			void DrawHueBar(NkGuiContext &ctx, const NkRect &r) noexcept {
				const float32 seg = r.h / 6.f;
				static const float32 H6[7] = {0.f, 60.f, 120.f, 180.f, 240.f, 300.f, 360.f};

				for (int32 i = 0; i < 6; ++i) {
					const NkColor a = NkColor::FromHSV(math::NkHSV(H6[i], 100.f, 100.f));
					const NkColor b = NkColor::FromHSV(math::NkHSV(H6[i + 1], 100.f, 100.f));
					ctx.DL().AddRectFilledMultiColor({r.x, r.y + seg * i, r.w, seg + 0.6f}, a, a, b, b);
				}

				ctx.DL().AddRect(r, ctx.theme.border, 1.f);
			}

			// Barre de VALEUR verticale : HSV(H,S,100) en haut → noir en bas. Glisser → V.
			bool DrawValueBar(NkGuiContext &ctx, NkGuiId subid, const NkRect &r, float32 H, float32 S,
							  float32 &V) noexcept {
				const NkColor top = NkColor::FromHSV(math::NkHSV(H, S, 100.f));
				ctx.DL().AddRectFilledMultiColor(r, top, top, NkColor{0, 0, 0, 255}, NkColor{0, 0, 0, 255});
				ctx.DL().AddRect(r, ctx.theme.border, 1.f);
				bool ch = false;

				if (ColorDragRegion(ctx, subid, r)) {
					V = math::NkClamp(1.f - (ctx.input.mousePos.y - r.y) / r.h, 0.f, 1.f) * 100.f;
					ch = true;
				}

				const float32 vy = r.y + (1.f - V / 100.f) * r.h;
				ctx.DL().AddRect({r.x - 2.f, vy - 2.f, r.w + 4.f, 4.f}, NkColor{255, 255, 255, 255}, 1.5f);
				return ch;
			}

			// Picker RADIAL : disque plein (hexagon=false) OU hexagone dégradé (hexagon=true).
			// teinte = angle, saturation = rayon/R, valeur fournie. Glisser → H,S.
			bool PickRadial(NkGuiContext &ctx, NkGuiId id, const NkRect &area, bool hexagon, float32 &H, float32 &S,
							float32 V) noexcept {
				const float32 R = area.w * 0.5f - 1.f;
				const NkVec2 ctr{area.x + area.w * 0.5f, area.y + area.h * 0.5f};
				const NkColor cC = NkColor::FromHSV(math::NkHSV(H, 0.f, V)); // centre = gris(V)
				const int32 N = hexagon ? 6 : 64;
				const float32 st = math::NK_2PI_F / static_cast<float32>(N);
				const float32 off = hexagon ? (math::NK_PI_F / 6.f) : 0.f; // hexagone pointe en haut
				for (int32 i = 0; i < N; ++i) {
					const float32 a0 = off + i * st, a1 = off + (i + 1) * st;
					const NkColor c0 = NkColor::FromHSV(math::NkHSV((i * st) / math::NK_2PI_F * 360.f, 100.f, V));
					const NkColor c1 = NkColor::FromHSV(math::NkHSV(((i + 1) * st) / math::NK_2PI_F * 360.f, 100.f, V));
					const NkVec2 p0{ctr.x + math::NkCos(a0) * R, ctr.y + math::NkSin(a0) * R};
					const NkVec2 p1{ctr.x + math::NkCos(a1) * R, ctr.y + math::NkSin(a1) * R};
					ctx.DL().AddTriangleMultiColor(ctr, p0, p1, cC, c0, c1);
				}

				bool ch = false;
				const float32 dx = ctx.input.mousePos.x - ctr.x, dy = ctx.input.mousePos.y - ctr.y;
				const float32 dist = math::NkSqrt(dx * dx + dy * dy);
				const NkGuiId did = id ^ 0xC010C001u;
				const bool inArea = NkGuiRectContains(area, ctx.input.mousePos) &&
									NkGuiRectContains(ctx.DL().CurrentClip(), ctx.input.mousePos);
				if (inArea && ctx.input.mouseClicked[0] && ctx.activeId == NKGUI_ID_NONE && dist <= R + 3.f)
					ctx.activeId = did;
				if (ctx.activeId == did) {
					if (ctx.input.mouseReleased[0])
						ctx.activeId = NKGUI_ID_NONE;
					float32 ang = math::NkAtan2(dy, dx);
					if (ang < 0.f)
						ang += math::NK_2PI_F;
					H = ang / math::NK_2PI_F * 360.f;
					S = math::NkClamp(dist / R, 0.f, 1.f) * 100.f;
					ch = true;
				}

				const float32 ca = H / 360.f * math::NK_2PI_F, rr = S / 100.f * R;
				const NkVec2 cp{ctr.x + math::NkCos(ca) * rr, ctr.y + math::NkSin(ca) * rr};
				ctx.DL().AddCircleFilled(cp, 5.f, NkColor{0, 0, 0, 255});
				ctx.DL().AddCircleFilled(cp, 3.5f, NkColor{255, 255, 255, 255});
				return ch;
			}

			// Palette NID D'ABEILLE : grille de pastilles hexagonales (teinte × saturation).
			// Clic = choisit la couleur de la cellule. Dimensions : cols×rows.
			bool PickHoney(NkGuiContext &ctx, const NkRect &area, float32 *col, float32 &H, float32 &S,
						   float32 &V) noexcept {
				const int32 cols = 7, rows = 5;
				const float32 rHex = 15.f, hsp = 1.732f * rHex, vsp = 1.5f * rHex;
				bool ch = false;

				for (int32 r = 0; r < rows; ++r) {
					const float32 cy = area.y + rHex + r * vsp;
					const float32 xoff = (r & 1) ? hsp * 0.5f : 0.f;

					for (int32 c = 0; c < cols; ++c) {
						const float32 cx = area.x + rHex + xoff + c * hsp;
						const float32 hue = static_cast<float32>(c) / cols * 360.f;
						const float32 sat = 100.f * static_cast<float32>(r + 1) / rows;
						const NkColor cc = NkColor::FromHSV(math::NkHSV(hue, sat, 100.f));
						NkVec2 corner[6];

						for (int32 k = 0; k < 6; ++k) {
							const float32 ang = (30.f + k * 60.f) * 0.0174533f;
							corner[k] = {cx + math::NkCos(ang) * rHex, cy + math::NkSin(ang) * rHex};
						}

						for (int32 k = 0; k < 6; ++k)
							ctx.DL().AddTriangleFilled({cx, cy}, corner[k], corner[(k + 1) % 6], cc);
						const float32 dx = ctx.input.mousePos.x - cx, dy = ctx.input.mousePos.y - cy;
						const bool hovCell = (dx * dx + dy * dy < rHex * rHex) &&
											 NkGuiRectContains(ctx.DL().CurrentClip(), ctx.input.mousePos);
						if (hovCell) {
							for (int32 k = 0; k < 6; ++k)
								ctx.DL().AddLine(corner[k], corner[(k + 1) % 6], NkColor{255, 255, 255, 255}, 1.5f);
							if (ctx.input.mouseClicked[0]) {
								col[0] = cc.r / 255.f;
								col[1] = cc.g / 255.f;
								col[2] = cc.b / 255.f;
								H = hue;
								S = sat;
								V = 100.f;
								ch = true;
							}
						}
					}
				}

				return ch;
			}
		} // namespace

		bool ColorButton(NkGuiContext &ctx, const char *idStr, const float32 *col, float32 w, float32 h,
						 NkGuiColorFlags /*flags*/) noexcept {
			const float32 hh = h > 0.f ? h : ctx.ItemHeight();
			const float32 ww = w > 0.f ? w : hh * 1.6f;
			const NkRect r = ctx.NextItemRect(ww, hh);
			bool hov = false, held = false;
			const bool clicked = ctx.ButtonBehavior(ctx.GetId(idStr), r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f,
													-1.f, &hov, &held);
			ctx.DL().AddRectFilled(r, ColFromF(col, false), ctx.theme.rounding);
			ctx.DL().AddRect(r, hov ? ctx.theme.accent : ctx.theme.border, 1.f, ctx.theme.rounding);
			return clicked;
		}

		bool ColorPicker4(NkGuiContext &ctx, const char *label, float32 *col, NkGuiColorFlags flags) noexcept {
			const NkGuiId id = ctx.GetId(label);
			const bool noAlpha = NkGuiHasColorFlag(flags, NkGuiColorFlags::NK_GuiColorFlags_No_Alpha);
			const bool wheel = NkGuiHasColorFlag(flags, NkGuiColorFlags::NK_GuiColorFlags_Wheel);
			const bool noInputs = NkGuiHasColorFlag(flags, NkGuiColorFlags::NK_GuiColorFlags_No_Inputs);
			const NkVec4 hsv = PickerGetHSV(ctx, id, col);
			float32 H = hsv.x, S = hsv.y, V = hsv.z, A = noAlpha ? 1.f : col[3];
			bool changed = false;

			const NkColor WHITE{255, 255, 255, 255}, BLACK{0, 0, 0, 255};
			const bool disc = NkGuiHasColorFlag(flags, NkGuiColorFlags::NK_GuiColorFlags_Disc);
			const bool hexg = NkGuiHasColorFlag(flags, NkGuiColorFlags::NK_GuiColorFlags_Hexagon);
			const bool honey = NkGuiHasColorFlag(flags, NkGuiColorFlags::NK_GuiColorFlags_Honeycomb);
			const bool radial = disc || hexg;
			const bool bar = !wheel && !radial && !honey;
			const float32 sq = 160.f, barW = 16.f, gap = 12.f;
			const float32 honeyW = 205.f, honeyH = 132.f;
			const float32 mainW = honey ? honeyW : sq;
			const float32 mainH = honey ? honeyH : sq;
			const int32 nBars = (noAlpha ? 0 : 1) + (bar ? 1 : 0) + (radial ? 1 : 0);
			const float32 totalW = mainW + nBars * (gap + barW);
			const NkRect area = ctx.NextItemRect(totalW, mainH);
			const NkColor hueCol = NkColor::FromHSV(math::NkHSV(H, 100.f, 100.f));
			float32 sbX = area.x + mainW + gap; // x de la prochaine barre latérale

			if (radial) {
				changed |= PickRadial(ctx, id, {area.x, area.y, sq, sq}, hexg, H, S, V);
				const NkRect valR = {sbX, area.y, barW, sq};
				sbX += barW + gap;
				changed |= DrawValueBar(ctx, id ^ 0xC010C002u, valR, H, S, V);
			} else if (honey) {
				changed |= PickHoney(ctx, {area.x, area.y, honeyW, honeyH}, col, H, S, V);
			} else if (wheel) {
				// ── Roue de teinte + triangle SV (circulaire ET triangulaire) ──
				const float32 R = sq * 0.5f;
				const NkVec2 ctr{area.x + R, area.y + R};
				const float32 rOut = R - 1.f, rIn = R * 0.74f;
				const int32 NSEG = 64;

				for (int32 i = 0; i < NSEG; ++i) {
					const float32 a0 = static_cast<float32>(i) / NSEG * math::NK_2PI_F;
					const float32 a1 = static_cast<float32>(i + 1) / NSEG * math::NK_2PI_F;
					const NkColor c0 = NkColor::FromHSV(math::NkHSV(a0 / math::NK_2PI_F * 360.f, 100.f, 100.f));
					const NkColor c1 = NkColor::FromHSV(math::NkHSV(a1 / math::NK_2PI_F * 360.f, 100.f, 100.f));
					const float32 x0 = math::NkCos(a0), y0 = math::NkSin(a0), x1 = math::NkCos(a1),
								  y1 = math::NkSin(a1);
					const NkVec2 i0{ctr.x + x0 * rIn, ctr.y + y0 * rIn}, o0{ctr.x + x0 * rOut, ctr.y + y0 * rOut};
					const NkVec2 i1{ctr.x + x1 * rIn, ctr.y + y1 * rIn}, o1{ctr.x + x1 * rOut, ctr.y + y1 * rOut};
					ctx.DL().AddTriangleMultiColor(i0, o0, o1, c0, c0, c1);
					ctx.DL().AddTriangleMultiColor(i0, o1, i1, c0, c1, c1);
				}

				const float32 ha = H / 360.f * math::NK_2PI_F, r3 = rIn - 1.f;
				const float32 T2 = 2.0943951f, T4 = 4.1887902f; // 120°, 240°
				const NkVec2 vHue{ctr.x + math::NkCos(ha) * r3, ctr.y + math::NkSin(ha) * r3};
				const NkVec2 vWhite{ctr.x + math::NkCos(ha + T2) * r3, ctr.y + math::NkSin(ha + T2) * r3};
				const NkVec2 vBlack{ctr.x + math::NkCos(ha + T4) * r3, ctr.y + math::NkSin(ha + T4) * r3};
				ctx.DL().AddTriangleMultiColor(vHue, vWhite, vBlack, hueCol, WHITE, BLACK);

				const float32 dx = ctx.input.mousePos.x - ctr.x, dy = ctx.input.mousePos.y - ctr.y;
				const float32 dist = math::NkSqrt(dx * dx + dy * dy);
				const NkGuiId ringId = id ^ 0xC010B001u, sortId = id ^ 0xC010B002u;
				const bool inArea = NkGuiRectContains(area, ctx.input.mousePos) &&
									NkGuiRectContains(ctx.DL().CurrentClip(), ctx.input.mousePos);
				if (inArea && ctx.input.mouseClicked[0] && ctx.activeId == NKGUI_ID_NONE) {
					if (dist >= rIn - 3.f && dist <= rOut + 3.f)
						ctx.activeId = ringId;
					else if (dist < rIn)
						ctx.activeId = sortId;
				}

				if (ctx.activeId == ringId) {
					if (ctx.input.mouseReleased[0])
						ctx.activeId = NKGUI_ID_NONE;
					float32 ang = math::NkAtan2(dy, dx);
					if (ang < 0.f)
						ang += math::NK_2PI_F;
					H = ang / math::NK_2PI_F * 360.f;
					changed = true;
				} else if (ctx.activeId == sortId) {
					if (ctx.input.mouseReleased[0])
						ctx.activeId = NKGUI_ID_NONE;
					// Barycentrique de la souris dans (vHue, vWhite, vBlack).
					const float32 e0x = vWhite.x - vHue.x, e0y = vWhite.y - vHue.y;
					const float32 e1x = vBlack.x - vHue.x, e1y = vBlack.y - vHue.y;
					const float32 e2x = ctx.input.mousePos.x - vHue.x, e2y = ctx.input.mousePos.y - vHue.y;
					const float32 d00 = e0x * e0x + e0y * e0y, d01 = e0x * e1x + e0y * e1y, d11 = e1x * e1x + e1y * e1y;
					const float32 d20 = e2x * e0x + e2y * e0y, d21 = e2x * e1x + e2y * e1y;
					const float32 den = d00 * d11 - d01 * d01;
					float32 wW = den != 0.f ? (d11 * d20 - d01 * d21) / den : 0.f;
					float32 wB = den != 0.f ? (d00 * d21 - d01 * d20) / den : 0.f;
					float32 wH = 1.f - wW - wB;
					if (wH < 0.f)
						wH = 0.f;
					if (wW < 0.f)
						wW = 0.f;
					if (wB < 0.f)
						wB = 0.f;
					const float32 sum = wH + wW + wB;
					if (sum > 0.f) {
						wH /= sum;
						wW /= sum;
					}

					V = (wH + wW) * 100.f;
					S = (wH + wW) > 0.f ? wH / (wH + wW) * 100.f : 0.f;
					changed = true;
				}

				// Curseurs : teinte (sur l'anneau) + SV (dans le triangle).
				const float32 ha2 = H / 360.f * math::NK_2PI_F, rMid = (rIn + rOut) * 0.5f;
				const NkVec2 hp{ctr.x + math::NkCos(ha2) * rMid, ctr.y + math::NkSin(ha2) * rMid};
				ctx.DL().AddCircleFilled(hp, 5.f, BLACK);
				ctx.DL().AddCircleFilled(hp, 3.5f, WHITE);
				const float32 wH2 = (S / 100.f) * (V / 100.f), wW2 = (1.f - S / 100.f) * (V / 100.f),
							  wB2 = 1.f - V / 100.f;
				const NkVec2 svc{vHue.x * wH2 + vWhite.x * wW2 + vBlack.x * wB2,
								 vHue.y * wH2 + vWhite.y * wW2 + vBlack.y * wB2};
				ctx.DL().AddCircleFilled(svc, 5.f, BLACK);
				ctx.DL().AddCircleFilled(svc, 3.5f, WHITE);
			} else {
				// ── Carré SV (2 passes) + barre de teinte ──
				const NkRect svR = {area.x, area.y, sq, sq};
				const NkRect hueR = {sbX, area.y, barW, sq};
				sbX += barW + gap;

				if (ColorDragRegion(ctx, id ^ 0xC010A001u, svR)) {
					S = math::NkClamp((ctx.input.mousePos.x - svR.x) / svR.w, 0.f, 1.f) * 100.f;
					V = math::NkClamp(1.f - (ctx.input.mousePos.y - svR.y) / svR.h, 0.f, 1.f) * 100.f;
					changed = true;
				}

				if (ColorDragRegion(ctx, id ^ 0xC010A002u, hueR)) {
					H = math::NkClamp((ctx.input.mousePos.y - hueR.y) / hueR.h, 0.f, 1.f) * 359.99f;
					changed = true;
				}

				ctx.DL().AddRectFilledMultiColor(svR, WHITE, hueCol, hueCol, WHITE);
				ctx.DL().AddRectFilledMultiColor(svR, NkColor{0, 0, 0, 0}, NkColor{0, 0, 0, 0}, BLACK, BLACK);
				ctx.DL().AddRect(svR, ctx.theme.border, 1.f);
				DrawHueBar(ctx, hueR);
				const NkVec2 svc = {svR.x + (S / 100.f) * svR.w, svR.y + (1.f - V / 100.f) * svR.h};
				ctx.DL().AddCircleFilled(svc, 5.f, BLACK);
				ctx.DL().AddCircleFilled(svc, 3.5f, WHITE);
				const float32 hy = hueR.y + (H / 360.f) * hueR.h;
				ctx.DL().AddRect({hueR.x - 2.f, hy - 2.f, hueR.w + 4.f, 4.f}, WHITE, 1.5f);
			}

			// Barre alpha (couleur opaque → transparente sur fond gris), à droite (sbX).
			if (!noAlpha) {
				const NkRect alfR = {sbX, area.y, barW, mainH};
				if (ColorDragRegion(ctx, id ^ 0xC010A003u, alfR)) {
					A = math::NkClamp(1.f - (ctx.input.mousePos.y - alfR.y) / alfR.h, 0.f, 1.f);
					changed = true;
				}

				NkColor full = NkColor::FromHSV(math::NkHSV(H, S, V));
				full.a = 255;
				NkColor clr = full;
				clr.a = 0;
				ctx.DL().AddRectFilled(alfR, NkColor{90, 90, 90, 255});
				ctx.DL().AddRectFilledMultiColor(alfR, full, full, clr, clr);
				ctx.DL().AddRect(alfR, ctx.theme.border, 1.f);
				const float32 ay = alfR.y + (1.f - A) * alfR.h;
				ctx.DL().AddRect({alfR.x - 2.f, ay - 2.f, alfR.w + 4.f, 4.f}, WHITE, 1.5f);
			}

			if (changed) {
				const NkColor rgb = NkColor::FromHSV(math::NkHSV(H, S, V));
				col[0] = rgb.r / 255.f;
				col[1] = rgb.g / 255.f;
				col[2] = rgb.b / 255.f;
				if (!noAlpha)
					col[3] = A;
			}

			// ── Champs numériques RGB + HSV (éditables, glisser/double-clic) ──
			if (!noInputs) {
				ctx.PushId(label);
				const NkColor cur = ColFromF(col, true);
				int32 Rr = cur.r, Gg = cur.g, Bb = cur.b;
				bool rgbCh = false;
				rgbCh |= DragInt(ctx, "R", Rr, 1.f, 0, 255);
				rgbCh |= DragInt(ctx, "G", Gg, 1.f, 0, 255);
				rgbCh |= DragInt(ctx, "B", Bb, 1.f, 0, 255);

				if (rgbCh) {
					col[0] = Rr / 255.f;
					col[1] = Gg / 255.f;
					col[2] = Bb / 255.f;
					const math::NkHSV nh = ColFromF(col, true).ToHSV();
					H = nh.hue;
					S = nh.saturation;
					V = nh.value;
					changed = true;
				}

				int32 Hi = static_cast<int32>(H + 0.5f), If = static_cast<int32>(S + 0.5f),
					  Vi = static_cast<int32>(V + 0.5f);
				bool hsvCh = false;
				hsvCh |= DragInt(ctx, "H", Hi, 1.f, 0, 360);
				hsvCh |= DragInt(ctx, "S", If, 1.f, 0, 100);
				hsvCh |= DragInt(ctx, "V", Vi, 1.f, 0, 100);

				if (hsvCh) {
					H = static_cast<float32>(Hi);
					S = static_cast<float32>(If);
					V = static_cast<float32>(Vi);
					const NkColor rgb = NkColor::FromHSV(math::NkHSV(H, S, V));
					col[0] = rgb.r / 255.f;
					col[1] = rgb.g / 255.f;
					col[2] = rgb.b / 255.f;
					changed = true;
				}

				if (!noAlpha) {
					int32 Ai = static_cast<int32>(A * 255.f + 0.5f);
					if (DragInt(ctx, "A", Ai, 1.f, 0, 255)) {
						A = Ai / 255.f;
						col[3] = A;
						changed = true;
					}
				}

				ctx.PopId();
			}

			PickerSetHSV(ctx, id, NkVec4{H, S, V, A});
			return changed;
		}

		bool ColorEdit4(NkGuiContext &ctx, const char *label, float32 *col, NkGuiColorFlags flags) noexcept {
			const NkGuiId id = ctx.GetId(label);
			const bool noAlpha = NkGuiHasColorFlag(flags, NkGuiColorFlags::NK_GuiColorFlags_No_Alpha);
			const float32 h = ctx.ItemHeight();
			const NkRect row = ctx.NextItemRect(0.f, h);
			bool changed = false;

			// Pastille cliquable (gauche).
			const NkRect sw = {row.x, row.y, h * 1.4f, h};
			bool shov = false, sheld = false;
			const bool sclick =
				ctx.ButtonBehavior(id, sw, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &shov, &sheld);
			ctx.DL().AddRectFilled(sw, ColFromF(col, false), ctx.theme.rounding);
			ctx.DL().AddRect(sw, (shov || ctx.IsPopupOpen(id)) ? ctx.theme.accent : ctx.theme.border, 1.f,
							 ctx.theme.rounding);

			if (sclick) {
				if (ctx.IsPopupOpen(id))
					ctx.ClosePopup();
				else
					ctx.OpenPopup(id);
			}

			// Code hexadécimal + label.
			if (ctx.font && ctx.font->Valid()) {
				const NkColor c = ColFromF(col, true);
				const NkString hex =
					noAlpha ? NkString::Format("#%02X%02X%02X", static_cast<uint32>(c.r), static_cast<uint32>(c.g),
											   static_cast<uint32>(c.b))
							: NkString::Format("#%02X%02X%02X%02X", static_cast<uint32>(c.r), static_cast<uint32>(c.g),
											   static_cast<uint32>(c.b), static_cast<uint32>(c.a));
				const float32 hx = sw.x + sw.w + 10.f;
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {hx, CenteredBaseline(ctx, row)}, hex.CStr(),
								 ctx.theme.text);
				if (label && *label)
					ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(),
									 {hx + ctx.font->MeasureWidth(hex.CStr()) + 14.f, CenteredBaseline(ctx, row)},
									 label, ctx.theme.text, -1.f, 0.f, LabelEnd(label));
			}

			// Popup picker sous la pastille (dimensionné selon mode + champs).
			if (ctx.IsPopupOpen(id)) {
				const bool noInputs = NkGuiHasColorFlag(flags, NkGuiColorFlags::NK_GuiColorFlags_No_Inputs);
				const float32 visualW =
					(NkGuiHasColorFlag(flags, NkGuiColorFlags::NK_GuiColorFlags_Wheel) ? 160.f : 160.f + 12.f + 16.f) +
					(noAlpha ? 0.f : 12.f + 16.f);
				const float32 pw = visualW + 24.f;
				const int32 nFields = noInputs ? 0 : (6 + (noAlpha ? 0 : 1));
				const float32 ph = 160.f + 16.f + nFields * (ctx.ItemHeight() + ctx.layout.itemSpacingY);
				NkRect pr = {sw.x, sw.y + h + 2.f, pw, ph};
				if (pr.y + pr.h > static_cast<float32>(ctx.viewH))
					pr.y = sw.y - ph - 2.f;
				if (pr.y < 0.f)
					pr.y = 2.f;
				if (BeginPopupLevel(ctx, id, 0, pr, sw)) {
					changed |= ColorPicker4(ctx, "##pick", col, flags);
					EndPopup(ctx);
				}
			}

			return changed;
		}

