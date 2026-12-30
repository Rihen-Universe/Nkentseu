/**
 * @file NkGuiWidgetsInput.inl
 * @brief Widgets immédiats de saisie : curseurs, glissières de valeur, champs de nombre, champ de texte sur une
 *        ligne et champ de texte sur plusieurs lignes.
 * @note Morceau de NkGuiWidgets.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		bool SliderFloat(NkGuiContext &ctx, const char *label, float32 &value, float32 vmin, float32 vmax) noexcept {
			const float32 h = ctx.ItemHeight();
			const NkRect r = ctx.NextItemRect(0.f, h); // remplit la largeur
			const NkGuiId id = ctx.GetId(label);

			const float32 trkW = (r.w * 0.55f > 40.f) ? r.w * 0.55f : 40.f;
			const NkRect track = {r.x, r.y + (r.h - 6.f) * 0.5f, trkW, 6.f};

			const bool hovered = ctx.ItemHoverable(track, id);
			if (hovered && ctx.input.mouseClicked[0])
				ctx.activeId = id;
			bool changed = false;
			if (ctx.activeId == id) {
				ctx.interact = NkGuiInteract::NK_GuiInteract_Edit_Widget;
				const float32 denom = track.w > 1.f ? track.w : 1.f;
				float32 t = (ctx.PositionGesture().x - track.x) / denom;
				if (t < 0.f)
					t = 0.f;
				else if (t > 1.f)
					t = 1.f;
				const float32 nv = vmin + t * (vmax - vmin);
				if (nv != value) {
					value = nv;
					changed = true;
				}

				if (ctx.input.mouseReleased[0])
					ctx.activeId = NKGUI_ID_NONE;
			}

			float32 tt = (vmax > vmin) ? (value - vmin) / (vmax - vmin) : 0.f;
			if (tt < 0.f)
				tt = 0.f;
			else if (tt > 1.f)
				tt = 1.f;

			ctx.DL().AddRectFilled(track, ctx.theme.track, 3.f);
			ctx.DL().AddRectFilled({track.x, track.y, track.w * tt, track.h}, ctx.theme.accent, 3.f);
			ctx.DL().AddCircleFilled({track.x + track.w * tt, track.y + track.h * 0.5f}, 7.f,
									 (ctx.activeId == id) ? NkColor{255, 255, 255, 255} : ctx.theme.buttonHover);

			if (ctx.font && ctx.font->Valid()) {
				const float32 baseY = CenteredBaseline(ctx, r);
				char buf[32];
				nkentseu::NkSnprintf(buf, sizeof(buf), "%.2f", static_cast<double>(value));
				const float32 vx = track.x + track.w + 12.f;
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {vx, baseY}, buf, ctx.theme.text);
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {vx + ctx.font->MeasureWidth(buf) + 14.f, baseY},
								 label, ctx.theme.text, -1.f, 0.f, LabelEnd(label));
			}

			return changed;
		}

		// ── Champs numériques : DragFloat/DragInt + steppers ─────────────────
		// Cœur : GLISSER horizontal pour changer la valeur, DOUBLE-CLIC pour la saisir
		// au clavier, boutons -/+ optionnels (stepBtns>0). Zéro stdlib : NkString pour
		// parse/format, NKMath pour clamp/round. Retourne true si la valeur a changé.
		static bool DragScalar(NkGuiContext &ctx, const char *label, float32 *v, float32 speed, float32 vmin,
							   float32 vmax, bool isInt, float32 stepBtns, NkGuiDragDir dir) noexcept {
			const float32 h = ctx.ItemHeight();
			const NkRect rowR = ctx.NextItemRect(0.f, h);
			const NkGuiId id = ctx.GetId(label);
			const float32 labelW = (ctx.font && ctx.font->Valid() && label && LabelEnd(label) != label)
									   ? ctx.font->MeasureWidth(label, LabelEnd(label)) + 14.f
									   : 0.f;
			const NkRect area = {rowR.x, rowR.y, rowR.w - labelW, rowR.h};

			NkRect field = area, minusR{0.f, 0.f, 0.f, 0.f}, plusR{0.f, 0.f, 0.f, 0.f};
			const bool hasBtn = stepBtns > 0.f;

			if (hasBtn) {
				const float32 bw = area.h;
				minusR = {area.x, area.y, bw, area.h};
				plusR = {area.x + area.w - bw, area.y, bw, area.h};
				field = {area.x + bw + 2.f, area.y, area.w - 2.f * bw - 4.f, area.h};
			}

			bool changed = false;
			auto fmtVal = [&]() -> NkString {
				return isInt ? NkString::Format("%d", static_cast<int32>(math::NkRound(*v)))
							 : NkString::Format("%.3f", static_cast<double>(*v));
			};

			// ── Édition TEXTE (déclenchée au double-clic) ────────────────────
			if (ctx.dragEditId == id) {
				ctx.inputId = id;
				ctx.inputClickConsumed = true;
				const bool clickAway = ctx.input.mouseClicked[0] && !NkGuiRectContains(field, ctx.input.mousePos);
				const bool submitted = TextEditField(ctx, field, ctx.dragBuf, static_cast<int32>(sizeof(ctx.dragBuf)),
													 true, NkGuiInputFlags::NK_GuiInputFlags_Chars_Decimal);
				bool done = false;
				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Escape))
					done = true;
				else if (submitted || clickAway) {
					float32 nv = *v;
					NkString(ctx.dragBuf).ToFloat(nv); // parse (Nkentseu)
					if (isInt)
						nv = math::NkRound(nv);
					nv = math::NkClamp(nv, vmin, vmax);
					if (nv != *v) {
						*v = nv;
						changed = true;
					}

					done = true;
				}

				if (done) {
					ctx.dragEditId = NKGUI_ID_NONE;
					ctx.inputId = NKGUI_ID_NONE;
				}

				if (hasBtn) {
					ctx.DL().AddRectFilled(minusR, ctx.theme.button, 3.f);
					DrawCenteredLabel(ctx, minusR, "-", ctx.theme.textDisabled);
					ctx.DL().AddRectFilled(plusR, ctx.theme.button, 3.f);
					DrawCenteredLabel(ctx, plusR, "+", ctx.theme.textDisabled);
				}

				if (ctx.font && ctx.font->Valid() && label && *label)
					ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(),
									 {area.x + area.w + 12.f, CenteredBaseline(ctx, area)}, label, ctx.theme.text, -1.f,
									 0.f, LabelEnd(label));
				return changed;
			}

			// ── Boutons -/+ (ids uniques par champ via PushId) ───────────────
			if (hasBtn) {
				ctx.PushId(label);
				if (Button(ctx, "-", minusR)) {
					*v = math::NkClamp(*v - stepBtns, vmin, vmax);
					changed = true;
				}

				if (Button(ctx, "+", plusR)) {
					*v = math::NkClamp(*v + stepBtns, vmin, vmax);
					changed = true;
				}

				ctx.PopId();
			}

			// ── Glisser sur le champ (double-clic = saisie). Direction configurable. ─
			const bool over = ctx.ItemHoverable(field, id);
			// Curseur ↔/↕ pendant le survol/le glisser (l'app l'applique si elle veut).
			if (over || ctx.activeId == id)
				ctx.wantCursor = (dir == NkGuiDragDir::NK_GuiDragDir_Vertical) ? NkGuiCursor::NK_GuiCursor_Resize_Ns
																			   : NkGuiCursor::NK_GuiCursor_Resize_Ew;
			if (over && ctx.input.mouseDoubleClicked[0]) {
				ctx.dragEditId = id;
				ctx.inputId = id;
				ctx.activeId = NKGUI_ID_NONE;
				const NkString s = fmtVal();
				const char *c = s.CStr();
				int32 l = 0;

				while (l < static_cast<int32>(sizeof(ctx.dragBuf)) - 1 && c && c[l]) {
					ctx.dragBuf[l] = c[l];
					++l;
				}

				ctx.dragBuf[l] = '\0';
				ctx.inputCaret = l;
				ctx.inputScroll = 0.f;
			} else if (over && ctx.input.mouseClicked[0]) {
				ctx.activeId = id;
				ctx.dragLastX = ctx.input.mousePos.x;
				ctx.dragLastY = ctx.input.mousePos.y;
			}

			if (ctx.activeId == id) {
				ctx.interact = NkGuiInteract::NK_GuiInteract_Edit_Widget;
				float32 delta = 0.f;
				if (dir == NkGuiDragDir::NK_GuiDragDir_Horizontal || dir == NkGuiDragDir::NK_GuiDragDir_Both)
					delta += ctx.PositionGesture().x - ctx.dragLastX;
				if (dir == NkGuiDragDir::NK_GuiDragDir_Vertical || dir == NkGuiDragDir::NK_GuiDragDir_Both)
					delta -= ctx.PositionGesture().y - ctx.dragLastY; // haut = augmente
				ctx.dragLastX = ctx.input.mousePos.x;
				ctx.dragLastY = ctx.input.mousePos.y;

				if (delta != 0.f) {
					*v = math::NkClamp(*v + delta * speed, vmin, vmax);
					changed = true;
				}

				if (ctx.input.mouseReleased[0])
					ctx.activeId = NKGUI_ID_NONE;
			}

			// ── Rendu du champ + valeur + label (les boutons sont déjà dessinés) ─
			const bool active = (ctx.activeId == id);
			ctx.DL().AddRectFilled(field, ctx.theme.track, ctx.theme.rounding);
			ctx.DL().AddRect(field, (active || over) ? ctx.theme.accent : ctx.theme.border, active ? 1.5f : 1.f,
							 ctx.theme.rounding);
			{
				const NkString s = fmtVal();
				DrawCenteredLabel(ctx, field, s.CStr(), ctx.theme.text);
			}

			if (ctx.font && ctx.font->Valid() && label && *label)
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(),
								 {area.x + area.w + 12.f, CenteredBaseline(ctx, area)}, label, ctx.theme.text, -1.f,
								 0.f, LabelEnd(label));
			return changed;
		}

		bool DragFloat(NkGuiContext &ctx, const char *label, float32 &v, float32 speed, float32 vmin, float32 vmax,
					   NkGuiDragDir dir) noexcept {
			return DragScalar(ctx, label, &v, speed, vmin, vmax, false, 0.f, dir);
		}

		bool DragInt(NkGuiContext &ctx, const char *label, int32 &v, float32 speed, int32 vmin, int32 vmax,
					 NkGuiDragDir dir) noexcept {
			float32 fv = static_cast<float32>(v);
			const bool c = DragScalar(ctx, label, &fv, speed, static_cast<float32>(vmin), static_cast<float32>(vmax),
									  true, 0.f, dir);
			if (c)
				v = static_cast<int32>(math::NkRound(fv));
			return c;
		}

		bool InputFloat(NkGuiContext &ctx, const char *label, float32 &v, float32 step, float32 vmin, float32 vmax,
						NkGuiDragDir dir) noexcept {
			return DragScalar(ctx, label, &v, step * 0.25f, vmin, vmax, false, step, dir);
		}

		bool InputInt(NkGuiContext &ctx, const char *label, int32 &v, int32 step, int32 vmin, int32 vmax,
					  NkGuiDragDir dir) noexcept {
			float32 fv = static_cast<float32>(v);
			const bool c = DragScalar(ctx, label, &fv, static_cast<float32>(step) * 0.25f, static_cast<float32>(vmin),
									  static_cast<float32>(vmax), true, static_cast<float32>(step), dir);
			if (c)
				v = static_cast<int32>(math::NkRound(fv));
			return c;
		}

		// Compte les codepoints UTF-8 dans [b, e) (octets non-continuation).
		static int32 CountCp(const char *b, const char *e) noexcept {
			int32 n = 0;
			for (const char *p = b; p < e; ++p)
				if ((static_cast<unsigned char>(*p) & 0xC0u) != 0x80u)
					++n;
			return n;
		}

		// Filtre/transforme un codepoint selon les flags ; 0 = rejeté.
		static uint32 FilterChar(uint32 cp, NkGuiInputFlags flags) noexcept {
			if (NkGuiHasInputFlag(flags, NkGuiInputFlags::NK_GuiInputFlags_No_Blank) && cp == ' ')
				return 0u;
			if (NkGuiHasInputFlag(flags, NkGuiInputFlags::NK_GuiInputFlags_Uppercase) && cp >= 'a' && cp <= 'z')
				cp -= 32u;
			if (NkGuiHasInputFlag(flags, NkGuiInputFlags::NK_GuiInputFlags_Chars_Decimal)) {
				const bool ok = (cp >= '0' && cp <= '9') || cp == '.' || cp == '+' || cp == '-' || cp == ',';
				if (!ok)
					return 0u;
			}

			if (NkGuiHasInputFlag(flags, NkGuiInputFlags::NK_GuiInputFlags_Chars_Hex)) {
				const bool ok = (cp >= '0' && cp <= '9') || (cp >= 'a' && cp <= 'f') || (cp >= 'A' && cp <= 'F');
				if (!ok)
					return 0u;
			}

			return cp;
		}

		// Cœur d'édition de texte à un RECT donné. Suppose le champ déjà focalisé
		// (l'appelant gère le focus). Gère : clic→caret, saisie filtrée (flags),
		// flèches (répétition), Home/End, backspace/delete, limite de caractères,
		// masque mot de passe, lecture seule. Dessine fond/bordure/texte/caret.
		// Réutilisé par InputText ET le renommage inline. Retourne true si Entrée.
		static bool TextEditField(NkGuiContext &ctx, const NkRect &field, char *buf, int32 bufSize, bool focused,
								  NkGuiInputFlags flags, int32 maxChars) noexcept {
			int32 len = 0;
			while (len < bufSize - 1 && buf[len])
				++len;
			int32 caret = ctx.inputCaret;
			if (caret > len)
				caret = len;
			if (caret < 0)
				caret = 0;

			const float32 padX = 6.f;
			const bool pw = NkGuiHasInputFlag(flags, NkGuiInputFlags::NK_GuiInputFlags_Password);
			const bool readOnly = NkGuiHasInputFlag(flags, NkGuiInputFlags::NK_GuiInputFlags_Read_Only);

			bool submitted = false;
			if (focused) {
				ctx.interact = NkGuiInteract::NK_GuiInteract_Edit_Widget;
				// Clic → caret. En mot de passe : fin de champ (repositionnement aux flèches).
				if (ctx.input.mouseClicked[0] && NkGuiRectContains(field, ctx.input.mousePos) && ctx.font &&
					ctx.font->Valid()) {
					if (pw)
						caret = len;
					else {
						const float32 originX = (field.x + padX) - ctx.inputScroll;
						caret = CaretFromX(ctx.font->Face(), buf, len, ctx.input.mousePos.x - originX);
					}

					ctx.inputClickConsumed = true;
				}

				if (!readOnly) {
					for (int32 k = 0; k < ctx.input.charCount; ++k) {
						uint32 cp = ctx.input.chars[k];
						if (cp < 32u)
							continue; // ignore les contrôles
						cp = FilterChar(cp, flags);
						if (cp == 0u)
							continue; // rejeté par les flags
						if (maxChars >= 0 && CountCp(buf, buf + len) >= maxChars)
							continue; // limite atteinte
						char tmp[5] = {};
						const int32 n = NkFontEncodeUTF8(cp, tmp, 5);

						if (n > 0 && len + n < bufSize) {
							::memmove(buf + caret + n, buf + caret, static_cast<usize>(len - caret + 1));
							::memcpy(buf + caret, tmp, static_cast<usize>(n));
							caret += n;
							len += n;
						}
					}

					if (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Backspace) && caret > 0) {
						const int32 p = PrevCharStart(buf, caret);
						const int32 n = caret - p;
						::memmove(buf + p, buf + caret, static_cast<usize>(len - caret + 1));
						caret = p;
						len -= n;
					}

					if (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Delete) && caret < len) {
						const int32 nx = NextCharStart(buf, len, caret);
						const int32 n = nx - caret;
						::memmove(buf + caret, buf + nx, static_cast<usize>(len - nx + 1));
						len -= n;
					}
				}

				// Navigation caret (autorisée même en lecture seule).
				if (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Left) && caret > 0)
					caret = PrevCharStart(buf, caret);
				if (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Right) && caret < len)
					caret = NextCharStart(buf, len, caret);
				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Home))
					caret = 0;
				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_End))
					caret = len;
				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Enter))
					submitted = true;
				ctx.inputCaret = caret;
			}

			// Rendu du champ (fond plus sombre si lecture seule).
			ctx.DL().AddRectFilled(field, readOnly ? NkColor{28, 30, 36, 255} : ctx.theme.track, ctx.theme.rounding);
			ctx.DL().AddRect(field, focused ? ctx.theme.accent : ctx.theme.border, focused ? 1.5f : 1.f,
							 ctx.theme.rounding);

			const NkRect clip = {field.x + padX, field.y, field.w - padX * 2.f, field.h};
			ctx.DL().PushClipRect(clip, true);

			if (ctx.font && ctx.font->Valid()) {
				const float32 baseY = CenteredBaseline(ctx, field);
				// Chaîne affichée : points si mot de passe.
				char mask[260];
				const char *draw = buf;
				float32 caretW;

				if (pw) {
					int32 cpTot = CountCp(buf, buf + len);
					if (cpTot > 256)
						cpTot = 256;
					for (int32 i = 0; i < cpTot; ++i)
						mask[i] = '*';
					mask[cpTot] = '\0';
					int32 cpBefore = CountCp(buf, buf + caret);
					if (cpBefore > cpTot)
						cpBefore = cpTot;
					caretW = ctx.font->Face()->CalcTextSizeX(mask, mask + cpBefore);
					draw = mask;
				} else {
					caretW = ctx.font->Face()->CalcTextSizeX(buf, buf + caret);
				}

				// ── LA COMPOSITION IME (29/09) : inseree AU CURSEUR, soulignee ──
				// Elle n'est PAS dans `buf` : elle n'y entrera que validee, par
				// PushChar. On l'affiche donc dans une copie. Sans composition
				// (le cas de toujours), `draw` et `caretW` restent ceux d'avant.
				// ⚠️ PAS en mot de passe ni en lecture seule : afficher en clair ce
				//    qu'on compose dans un champ masque trahirait le mot de passe.
				const char *comp = ctx.input.composition;
				const bool composing = focused && !pw && !readOnly && ctx.input.HasComposition();
				static char shown[2048];
				float32 compW = 0.f;
				float32 caretDispW = caretW;

				if (composing) {
					int32 compLen = 0;
					while (comp[compLen] != '\0') {
						++compLen;
					}

					if (len + compLen < static_cast<int32>(sizeof(shown))) {
						::memcpy(shown, buf, static_cast<usize>(caret));
						::memcpy(shown + caret, comp, static_cast<usize>(compLen));
						::memcpy(shown + caret + compLen, buf + caret, static_cast<usize>(len - caret));
						shown[len + compLen] = '\0';
						draw = shown;
						compW = ctx.font->Face()->CalcTextSizeX(comp, comp + compLen);
						// Le curseur de l'IME compte des CODE POINTS ; on le ramene
						// en octets pour mesurer.
						int32 bytes = 0;
						int32 cps = 0;

						while (bytes < compLen && cps < ctx.input.compositionCursor) {
							++bytes;
							while (bytes < compLen && (static_cast<unsigned char>(comp[bytes]) & 0xC0u) == 0x80u) {
								++bytes;
							}

							++cps;
						}

						caretDispW = caretW + ctx.font->Face()->CalcTextSizeX(comp, comp + bytes);
					}
				}

				if (focused) {
					const float32 viewW = clip.w;
					if (caretDispW - ctx.inputScroll > viewW)
						ctx.inputScroll = caretDispW - viewW;
					if (caretDispW - ctx.inputScroll < 0.f)
						ctx.inputScroll = caretDispW;
					if (ctx.inputScroll < 0.f)
						ctx.inputScroll = 0.f;
				}

				const float32 tx = clip.x - (focused ? ctx.inputScroll : 0.f);
				const NkColor tc = readOnly ? ctx.theme.textDisabled : ctx.theme.text;
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {tx, baseY}, draw, tc);

				if (composing && compW > 0.f) {
					// Le soulignement est la convention de TOUS les systemes : il
					// dit « ceci n'est pas encore ecrit ».
					ctx.DL().AddRectFilled({tx + caretW, baseY + 2.f, compW, 1.f}, tc);
				}

				if (focused && (composing || (static_cast<int32>(ctx.time * 2.f) & 1) == 0)) {
					ctx.DL().AddRectFilled({tx + caretDispW, field.y + 5.f, 1.5f, field.h - 10.f}, tc);
				}

				if (focused) {
					// Ou l'IME doit ouvrir sa composition et ses candidats : au
					// debut de la composition, sur toute sa largeur.
					ctx.imeZoneValid = true;
					ctx.imeZone = {tx + caretW, field.y, compW > 1.5f ? compW : 1.5f, field.h};
				}
			}

			ctx.DL().PopClipRect();
			return submitted;
		}

		bool InputTextEx(NkGuiContext &ctx, const char *label, char *buf, int32 bufSize, NkGuiInputFlags flags,
						 int32 maxChars) noexcept {
			if (!buf || bufSize <= 1)
				return false;
			const float32 h = ctx.ItemHeight();
			const NkRect rowR = ctx.NextItemRect(0.f, h);
			const NkGuiId id = ctx.GetId(label);

			const float32 labelW = (ctx.font && ctx.font->Valid() && label && LabelEnd(label) != label)
									   ? ctx.font->MeasureWidth(label, LabelEnd(label)) + 14.f
									   : 0.f;
			const NkRect field = {rowR.x, rowR.y, rowR.w - labelW, rowR.h};

			// Focus au clic (clic direct = réactif ; pas de gate hotIdPrev ici).
			// Le placement du caret sous le pointeur est géré par TextEditField.
			const bool over =
				NkGuiRectContains(field, ctx.input.mousePos) && (ctx.activeId == NKGUI_ID_NONE || ctx.activeId == id);
			if (over)
				ctx.hotId = id;
			if (over && ctx.input.mouseClicked[0] && ctx.inputId != id) {
				ctx.inputId = id;
				ctx.inputScroll = 0.f;
			}

			const bool focused = (ctx.inputId == id);
			// ⚠️ RELEVÉ (2026-08-30) : la nature `Champ` existait dans le vocabulaire
			//    sans qu'aucun widget ne la pose. La chaîne du designer a eu besoin
			//    de VISER un champ de saisie depuis un pilote (le champ « Contenu »
			//    de l'inspecteur NkUIDesign). Règle du 29/08 appliquée : trois
			//    lignes, le jour où un chantier en a besoin. `SELECTION` marque le
			//    champ qui a le focus clavier — un pilote sait alors si sa frappe
			//    arrivera, avant de taper.
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Field, id, label, field,
						static_cast<uint16>((ctx.IsDisabled() ? NK_GUI_STATE_DISABLED : 0) |
											(focused ? NK_GUI_STATE_SELECTED : 0)));
			const bool submitted = TextEditField(ctx, field, buf, bufSize, focused, flags, maxChars);

			if (ctx.font && ctx.font->Valid() && label && LabelEnd(label) != label) {
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(),
								 {field.x + field.w + 12.f, CenteredBaseline(ctx, field)}, label, ctx.theme.text, -1.f,
								 0.f, LabelEnd(label));
			}

			return submitted;
		}

		bool InputText(NkGuiContext &ctx, const char *label, char *buf, int32 bufSize) noexcept {
			return InputTextEx(ctx, label, buf, bufSize, NkGuiInputFlags::NK_GuiInputFlags_None, -1);
		}

		// ── Helpers de lignes (multi-ligne) — texte = lignes séparées par '\n' ─
		static int32 MlCountLines(const char *b, int32 len) noexcept {
			int32 n = 1;
			for (int32 i = 0; i < len; ++i)
				if (b[i] == '\n')
					++n;
			return n;
		}

		static int32 MlLineStart(const char *b, int32 len, int32 line) noexcept {
			if (line <= 0)
				return 0;
			int32 cnt = 0;
			for (int32 i = 0; i < len; ++i)
				if (b[i] == '\n') {
					if (++cnt == line)
						return i + 1;
				}
			return len;
		}

		static int32 MlLineEnd(const char *b, int32 len, int32 ls) noexcept {
			int32 i = ls;
			while (i < len && b[i] != '\n')
				++i;
			return i;
		}

		static int32 MlLineOf(const char *b, int32 len, int32 off) noexcept {
			int32 n = 0;
			for (int32 i = 0; i < off && i < len; ++i)
				if (b[i] == '\n')
					++n;
			return n;
		}

		// Découpe `b` en LIGNES VISUELLES (word-wrap à `wrapW` px) : renvoie l'offset de début
		// de chaque ligne visuelle (toujours >= 1 entrée). Un '\n' force une nouvelle ligne.
		// Sans face ou wrapW<=1 : une entrée par ligne LOGIQUE (aucun wrap).
		// (25/10) PUBLIQUE (déclarée dans NkGuiWidgets.h) : une seule règle de coupe pour ce champ et pour qui
		// peint le même texte hors du champ (les notes adhésives du tableau blanc de NKCode).
		void MlWrapStarts(const NkFont *face, const char *b, int32 len, float32 wrapW, NkVector<int32> &out) noexcept {
			out.Clear();
			out.PushBack(0);

			if (!face || wrapW <= 1.f) {
				for (int32 i = 0; i < len; ++i)
					if (b[i] == '\n')
						out.PushBack(i + 1);
				return;
			}

			int32 lineStart = 0, lastSpace = -1;
			float32 x = 0.f;
			int32 i = 0;

			while (i < len) {
				const char c = b[i];
				if (c == '\n') {
					out.PushBack(i + 1);
					lineStart = i + 1;
					lastSpace = -1;
					x = 0.f;
					++i;
					continue;
				}

				int32 cl = 1; // longueur du caractère UTF-8
				const unsigned char uc = (unsigned char)c;
				if (uc >= 0xF0)
					cl = 4;
				else if (uc >= 0xE0)
					cl = 3;
				else if (uc >= 0xC0)
					cl = 2;
				if (i + cl > len)
					cl = 1;
				const float32 cw = face->CalcTextSizeX(b + i, b + i + cl);
				if (c == ' ')
					lastSpace = i;
				if (x + cw > wrapW && i > lineStart) {
					int32 brk =
						(lastSpace >= lineStart) ? lastSpace + 1 : i; // coupe au dernier espace, sinon au caractère
					if (brk <= lineStart)
						brk = i; // sécurité anti-boucle
					out.PushBack(brk);
					lineStart = brk;
					lastSpace = -1;
					x = 0.f;
					i = brk; // reprend au break
					continue;
				}

				x += cw;
				i += cl;
			}
		}

		// Champ de saisie MULTI-LIGNE dans `rect` : édition 2D (Entrée = saut de ligne,
		// flèches ↑/↓ entre lignes en gardant la colonne, Home/End par ligne), clic 2D,
		// auto-défilement vers le caret + molette + scrollbar. Flags : ReadOnly, filtres
		// (CharsDecimal/Hex/Uppercase/NoBlank) + maxChars. Retourne true si le texte a
		// changé. `idStr` = id stable.
		bool InputTextMultiline(NkGuiContext &ctx, const char *idStr, char *buf, int32 bufSize, const NkRect &rect,
								NkGuiInputFlags flags, int32 maxChars, bool wrap) noexcept {
			if (!buf || bufSize <= 1)
				return false;
			const NkGuiId id = ctx.GetId(idStr);
			const bool readOnly = NkGuiHasInputFlag(flags, NkGuiInputFlags::NK_GuiInputFlags_Read_Only);
			const NkFont *face = (ctx.font && ctx.font->Valid()) ? ctx.font->Face() : nullptr;
			const float32 lineH = (ctx.font && ctx.font->Valid()) ? ctx.font->LineHeight() : 16.f;
			const float32 padX = 6.f, padY = 4.f;

			// Focus au clic. Changement de focus -> réinitialise la sélection/drag (pas hérités
			// du champ précédent qui partageait ctx.inputAnchor/ctx.inputDrag).
			const bool over = NkGuiRectContains(rect, ctx.input.mousePos) &&
							  ctx.PointReachable(ctx.input.mousePos) && // routeur d'occlusion unifie
							  (ctx.activeId == NKGUI_ID_NONE || ctx.activeId == id);
			if (over)
				ctx.hotId = id;
			if (over && ctx.input.mouseClicked[0] && ctx.inputId != id) {
				ctx.inputId = id;
				ctx.inputAnchor = -1;
				ctx.inputDrag = false;
			}

			const bool focused = (ctx.inputId == id);

			// Fond + bordure.
			ctx.DL().AddRectFilled(rect, readOnly ? NkColor{28, 30, 36, 255} : ctx.theme.track, ctx.theme.rounding);
			ctx.DL().AddRect(rect, focused ? ctx.theme.accent : ctx.theme.border, focused ? 1.5f : 1.f,
							 ctx.theme.rounding);

			int32 len = 0;
			while (len < bufSize - 1 && buf[len])
				++len;
			int32 caret = ctx.inputCaret;
			if (caret > len)
				caret = len;
			if (caret < 0)
				caret = 0;
			bool changed = false;

			NkGuiScrollState st = ScrollGet(ctx, id);
			const float32 sbW = 12.f;
			const NkRect inner = {rect.x + padX, rect.y + padY, rect.w - padX * 2.f - sbW, rect.h - padY * 2.f};

			// Lignes VISUELLES (word-wrap si `wrap`). Reconstruites après chaque édition.
			NkVector<int32> vstart;
			auto rebuildV = [&]() {
				// Recalcule le début de chaque ligne visuelle.
				MlWrapStarts(face, buf, len, wrap ? inner.w : 0.f, vstart);
			};
			rebuildV();
			auto vCount = [&]() -> int32 {
				// Le nombre de lignes affichées, repliées ou non.
				return wrap ? static_cast<int32>(vstart.Size()) : MlCountLines(buf, len);
			};

			auto vStartOf = [&](int32 line) -> int32 {
				if (!wrap)
					return MlLineStart(buf, len, line);
				if (line < 0)
					line = 0;
				return line < static_cast<int32>(vstart.Size()) ? vstart[static_cast<usize>(line)] : len;
			};

			auto vEndOf = [&](int32 line, int32 ls) -> int32 {
				if (!wrap)
					return MlLineEnd(buf, len, ls);
				int32 e = (line + 1 < static_cast<int32>(vstart.Size())) ? vstart[static_cast<usize>(line + 1)] : len;
				while (e > ls && (buf[e - 1] == '\n')) // n'affiche pas le '\n' terminal
					--e;
				return e;
			};

			auto vLineOf = [&](int32 off) -> int32 {
				if (!wrap)
					return MlLineOf(buf, len, off);
				int32 lo = 0;
				for (int32 v = 0; v < static_cast<int32>(vstart.Size()); ++v) {
					if (vstart[static_cast<usize>(v)] <= off)
						lo = v;
					else
						break;
				}

				return lo;
			};

			// Sélection (partagée entre widgets via ctx, comme inputCaret ; réinitialisée au
			// changement de focus ci-dessus). -1 = pas de sélection.
			int32 anchor = ctx.inputAnchor;
			if (anchor > len)
				anchor = len;
			if (focused) {
				ctx.interact = NkGuiInteract::NK_GuiInteract_Edit_Widget;
				auto hasSel = [&]() {
					// Une sélection existe-t-elle ?
					return anchor >= 0 && anchor != caret;
				};
				auto selLo = [&]() {
					// Début de la sélection.
					return anchor < caret ? anchor : caret;
				};
				auto selHi = [&]() {
					// Fin de la sélection.
					return anchor < caret ? caret : anchor;
				};
				auto copySel = [&]() {
					const int32 lo = selLo(), hi = selHi();
					NkString t2;
					for (int32 k = lo; k < hi; ++k)
						t2 += buf[k];
					ctx.SetClipboard(t2.CStr());
				};

				auto delSel = [&]() {
					const int32 lo = selLo(), hi = selHi(), n = hi - lo;
					::memmove(buf + lo, buf + hi, static_cast<usize>(len - hi + 1));
					len -= n;
					caret = lo;
					anchor = -1;
					changed = true;
				};

				// Clic → caret 2D (ligne par y, colonne par x). Simple = déplace + arme le
				// glissement (sélection) ; Maj+clic = étend depuis l'ancre ; double-clic = mot.
				if (ctx.input.mouseClicked[0] && over && face) {
					float32 relY = ctx.input.mousePos.y - inner.y + st.y;
					int32 line = (relY > 0.f) ? static_cast<int32>(relY / lineH) : 0;
					const int32 nL = vCount();
					if (line >= nL)
						line = nL - 1;
					const int32 ls = vStartOf(line);
					const int32 le = vEndOf(line, ls);
					const int32 c2 = ls + CaretFromX(face, buf + ls, le - ls, ctx.input.mousePos.x - inner.x);

					if (ctx.input.mouseDoubleClicked[0]) {
						auto isWord = [](char c) {
							return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
								   c == '_';
						};

						int32 a = c2, b = c2;
						while (a > 0 && isWord(buf[a - 1]))
							--a;
						while (b < len && isWord(buf[b]))
							++b;
						anchor = a;
						caret = b;
					} else if (ctx.input.shiftDown) {
						if (anchor < 0)
							anchor = caret;
						caret = c2;
					} else {
						caret = c2;
						anchor = c2;
						ctx.inputDrag = true;
					}

					ctx.inputClickConsumed = true;
				} else if (ctx.inputDrag && ctx.input.mouseDown[0] && face) {
					// Glissement en cours : étend la sélection jusqu'à la position souris.
					float32 relY = ctx.input.mousePos.y - inner.y + st.y;
					int32 line = (relY > 0.f) ? static_cast<int32>(relY / lineH) : 0;
					const int32 nL = vCount();
					if (line >= nL)
						line = nL - 1;
					if (line < 0)
						line = 0;
					const int32 ls = vStartOf(line);
					const int32 le = vEndOf(line, ls);
					caret = ls + CaretFromX(face, buf + ls, le - ls, ctx.input.mousePos.x - inner.x);
				}

				if (!ctx.input.mouseDown[0])
					ctx.inputDrag = false;
				// (05/11) ANNULER / REFAIRE : Ctrl+Z, Ctrl+Maj+Z, Ctrl+Y (Rodolf : « partout dans NKCode »). Avant, ce
				// champ copiait, coupait et collait mais n'annulait rien. L'historique : NkGuiTextUndo.h ; la
				// photographie « avant » est reprise apres l'annulation.
				NkGuiTextUndo &undo = NkGuiTextUndoOf();
				undo.Start(buf, buf, caret, ctx.time);
				bool editedOtherwise = false; // un coller / couper : un pas a lui seul
				if (!readOnly && ctx.input.ctrlDown && !ctx.input.altDown &&
					(ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Z) || ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Y))) {
					const bool redo = ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Y) || ctx.input.shiftDown;
					NkString t;
					int32 c = 0;

					if (redo ? undo.Redo(buf, caret, t, c) : undo.Cancel(buf, caret, t, c)) {
						int32 n = 0;
						while (t.CStr()[n] && n + 1 < bufSize)
							++n;
						::memcpy(buf, t.CStr(), static_cast<usize>(n));
						buf[n] = '\0';
						len = n;
						caret = c < 0 ? 0 : (c > len ? len : c);
						anchor = -1;
						changed = true;
					}

					undo.Start(buf, buf, caret, ctx.time);
				}

				if (ctx.input.wantSelectAll) {
					anchor = 0;
					caret = len;
					ctx.input.wantSelectAll = false;
				}

				if (ctx.input.wantCopy) {
					if (hasSel())
						copySel();
					ctx.input.wantCopy = false;
				}

				if (!readOnly && ctx.input.wantCut) {
					editedOtherwise = true;
					if (hasSel()) {
						copySel();
						delSel();
					}

					ctx.input.wantCut = false;
				}

				if (!readOnly && ctx.input.wantPaste) {
					editedOtherwise = true;
					if (hasSel())
						delSel();
					const NkString cb = ctx.GetClipboard();
					for (const char *s = cb.CStr(); *s; ++s) {
						const unsigned char uc = (unsigned char)*s;
						if (uc == '\r')
							continue; // normalise CRLF -> LF
						if (uc < 32 && uc != '\n' && uc != '\t')
							continue;
						if (maxChars >= 0 && CountCp(buf, buf + len) >= maxChars)
							break;
						if (len + 1 >= bufSize)
							break;
						::memmove(buf + caret + 1, buf + caret, static_cast<usize>(len - caret + 1));
						buf[caret] = (char)uc;
						++caret;
						++len;
						changed = true;
					}

					anchor = -1; // colle sans selection prealable : pas de "selection" fantome sur le texte colle
					ctx.input.wantPaste = false;
				}

				if (!readOnly) {
					for (int32 k = 0; k < ctx.input.charCount; ++k) {
						uint32 cp = ctx.input.chars[k];
						if (cp < 32u)
							continue;
						cp = FilterChar(cp, flags);
						if (cp == 0u)
							continue;
						if (maxChars >= 0 && CountCp(buf, buf + len) >= maxChars)
							continue; // limite
						if (hasSel())
							delSel();
						char tmp[5] = {};
						const int32 n = NkFontEncodeUTF8(cp, tmp, 5);

						if (n > 0 && len + n < bufSize) {
							::memmove(buf + caret + n, buf + caret, static_cast<usize>(len - caret + 1));
							::memcpy(buf + caret, tmp, static_cast<usize>(n));
							caret += n;
							len += n;
							anchor = -1; // frappe normale (pas de selection avant) : jamais de selection fantome apres
							changed = true;
						}
					}

					// Entrée = saut de ligne (pas de validation en multi-ligne).
					if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Enter) && len + 1 < bufSize &&
						(maxChars < 0 || CountCp(buf, buf + len) < maxChars)) {
						if (hasSel())
							delSel();
						::memmove(buf + caret + 1, buf + caret, static_cast<usize>(len - caret + 1));
						buf[caret] = '\n';
						caret += 1;
						len += 1;
						anchor = -1;
						changed = true;
					}

					if (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Backspace)) {
						if (hasSel())
							delSel();
						else if (caret > 0) {
							const int32 p = PrevCharStart(buf, caret);
							const int32 n = caret - p;
							::memmove(buf + p, buf + caret, static_cast<usize>(len - caret + 1));
							caret = p;
							len -= n;
							anchor = -1;
							changed = true;
						}
					}

					if (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Delete)) {
						if (hasSel())
							delSel();
						else if (caret < len) {
							const int32 nx = NextCharStart(buf, len, caret);
							const int32 n = nx - caret;
							::memmove(buf + caret, buf + nx, static_cast<usize>(len - nx + 1));
							len -= n;
							anchor = -1;
							changed = true;
						}
					}
				}

				undo.End(buf, caret, !editedOtherwise); // (05/11) le pas annulable de cette image
				if (changed) // le texte a bougé -> recalcule les lignes visuelles pour la nav/le rendu
					rebuildV();
				// Navigation. Maj = étend la sélection ; sinon la 1re pression sur une
				// sélection existante la COLLAPSE à la borne concernée (façon éditeurs standards).
				const bool shift = ctx.input.shiftDown;
				auto startSel = [&]() {
					if (anchor < 0)
						anchor = caret;
				};

				if (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Left)) {
					if (shift) {
						startSel();
						if (caret > 0)
							caret = PrevCharStart(buf, caret);
					} else {
						if (hasSel())
							caret = selLo();
						else if (caret > 0)
							caret = PrevCharStart(buf, caret);
						anchor = -1;
					}
				}

				if (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Right)) {
					if (shift) {
						startSel();
						if (caret < len)
							caret = NextCharStart(buf, len, caret);
					} else {
						if (hasSel())
							caret = selHi();
						else if (caret < len)
							caret = NextCharStart(buf, len, caret);
						anchor = -1;
					}
				}

				if ((ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Up) ||
					 ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Down)) &&
					face) {
					if (shift)
						startSel();
					else
						anchor = -1;
					const int32 cl = vLineOf(caret);
					const int32 cls = vStartOf(cl);
					const float32 cx = face->CalcTextSizeX(buf + cls, buf + caret); // colonne pixel courante
					const int32 nL = vCount();
					int32 tl = cl + (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Up) ? -1 : 1);

					if (tl >= 0 && tl < nL) {
						const int32 tls = vStartOf(tl);
						const int32 textLineEnd = vEndOf(tl, tls);
						caret = tls + CaretFromX(face, buf + tls, textLineEnd - tls, cx);
					}
				}

				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Home)) {
					if (shift)
						startSel();
					else
						anchor = -1;
					caret = vStartOf(vLineOf(caret));
				}

				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_End)) {
					if (shift)
						startSel();
					else
						anchor = -1;
					const int32 cl = vLineOf(caret);
					caret = vEndOf(cl, vStartOf(cl));
				}

				ctx.inputCaret = caret;
				ctx.inputAnchor = anchor;
			}

			// Molette (survol).
			if (over && ctx.input.wheel != 0.f)
				st.y -= ctx.input.wheel * 36.f;

			// Auto-défilement vers le caret.
			const int32 caretLine = vLineOf(caret);
			const float32 caretY = caretLine * lineH;

			if (focused) {
				if (caretY - st.y < 0.f)
					st.y = caretY;
				if (caretY + lineH - st.y > inner.h)
					st.y = caretY + lineH - inner.h;
			}

			const int32 nLines = vCount();
			const float32 contentH = nLines * lineH;
			float32 maxY = contentH - inner.h;
			if (maxY < 0.f)
				maxY = 0.f;
			if (st.y < 0.f)
				st.y = 0.f;
			if (st.y > maxY)
				st.y = maxY;

			// Rendu des lignes visibles + caret.
			ctx.DL().PushClipRect(inner, true);
			if (face) {
				const NkColor tc = readOnly ? ctx.theme.textDisabled : ctx.theme.text;
				const bool showSel = focused && anchor >= 0 && anchor != caret;
				const int32 selLoG = showSel ? (anchor < caret ? anchor : caret) : 0;
				const int32 selHiG = showSel ? (anchor < caret ? caret : anchor) : 0;
				int32 line = (st.y > 0.f) ? static_cast<int32>(st.y / lineH) : 0;

				for (; line < nLines; ++line) {
					const float32 y = inner.y + line * lineH - st.y;
					if (y >= inner.y + inner.h)
						break;
					const int32 ls = vStartOf(line);
					const int32 le = vEndOf(line, ls);

					if (showSel && selHiG > ls && selLoG < le) {
						const int32 hlLo = selLoG > ls ? selLoG : ls;
						const int32 hlHi = selHiG < le ? selHiG : le;
						const float32 xa = inner.x + face->CalcTextSizeX(buf + ls, buf + hlLo);
						const float32 xb = inner.x + face->CalcTextSizeX(buf + ls, buf + hlHi);
						const float32 hw = (xb - xa) > 0.f ? (xb - xa) : 2.f;
						ctx.DL().AddRectFilled({xa, y, hw, lineH}, NkColor{60, 110, 200, 110});
					}

					ctx.DL().AddTextRange(face, ctx.font->TexId(), {inner.x, y + ctx.font->Ascent()}, buf + ls,
										  buf + le, tc);
				}

				if (focused && (static_cast<int32>(ctx.time * 2.f) & 1) == 0) {
					const int32 cls = vStartOf(caretLine);
					const float32 cx = inner.x + face->CalcTextSizeX(buf + cls, buf + caret);
					const float32 cy = inner.y + caretLine * lineH - st.y;
					ctx.DL().AddRectFilled({cx, cy + 2.f, 1.5f, lineH - 4.f}, tc);
				}
			}

			ctx.DL().PopClipRect();

			// Scrollbar verticale (draggable) si débordement.
			if (maxY > 0.f) {
				const bool mlLight =
					((int32)ctx.theme.bgPrimary.r + (int32)ctx.theme.bgPrimary.g + (int32)ctx.theme.bgPrimary.b) > 384;
				const NkColor mlTrk = mlLight ? NkColor{0, 0, 0, 20} : NkColor{255, 255, 255, 16};
				const NkColor mlThb = mlLight ? NkColor{168, 176, 185, 255} : NkColor{80, 88, 98, 255};
				const NkColor mlThbH = mlLight ? NkColor{130, 138, 148, 255} : NkColor{120, 130, 142, 255};
				const NkRect track = {rect.x + rect.w - sbW, rect.y, sbW, rect.h};
				ctx.DL().AddRectFilled(track, mlTrk, 0.f);
				float32 thumbH = rect.h * (inner.h / contentH);
				if (thumbH < 24.f)
					thumbH = 24.f;
				if (thumbH > track.h)
					thumbH = track.h;
				const float32 thumbY = track.y + (st.y / maxY) * (track.h - thumbH);
				const NkRect thumb = {track.x + 2.f, thumbY, sbW - 4.f, thumbH};
				const NkGuiId sbId = id ^ 0x4D4C5343u;
				bool hov = false, held = false;
				ctx.ButtonBehavior(sbId, thumb, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);

				if (ctx.activeId == sbId && (track.h - thumbH) > 0.f) {
					st.y = ((ctx.PositionGesture().y - track.y - thumbH * 0.5f) / (track.h - thumbH)) * maxY;
					if (st.y < 0.f)
						st.y = 0.f;
					if (st.y > maxY)
						st.y = maxY;
				}

				ctx.DL().AddRectFilled(thumb, (hov || ctx.activeId == sbId) ? mlThbH : mlThb, 3.f);
			}

			st.maxY = maxY;
			ScrollSet(ctx, id, st);
			return changed;
		}

