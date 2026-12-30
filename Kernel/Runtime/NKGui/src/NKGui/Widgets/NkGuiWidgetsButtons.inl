/**
 * @file NkGuiWidgetsButtons.inl
 * @brief Widgets immédiats de base : fond de panneau, textes (simples et repliés), boutons, cases à cocher à deux
 *        et trois états, cascade d'un arbre de cases.
 * @note Morceau de NkGuiWidgets.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		void PanelBackground(NkGuiContext &ctx, const NkRect &r) noexcept {
			ctx.DL().AddRectFilled(r, ctx.theme.panel, ctx.theme.rounding);
			ctx.DL().AddRect(r, ctx.theme.border, 1.f, ctx.theme.rounding);
		}

		float32 TextAt(NkGuiContext &ctx, const NkVec2 &topLeft, const char *s, const NkColor &col) noexcept {
			if (!ctx.font || !ctx.font->Valid() || !s)
				return 0.f;
			// topLeft = coin haut-gauche → ligne de base = y + ascender.
			const float32 baseY = topLeft.y + ctx.font->Ascent();
			ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {topLeft.x, baseY}, s, col);
			return ctx.font->MeasureWidth(s);
		}

		float32 TextAt(NkGuiContext &ctx, const NkVec2 &topLeft, const char *s) noexcept {
			return TextAt(ctx, topLeft, s, ctx.theme.text);
		}

		// Dessine un libellé centré dans un rect (helper interne).
		static void DrawCenteredLabel(NkGuiContext &ctx, const NkRect &r, const char *label,
									  const NkColor &col) noexcept {
			if (!ctx.font || !ctx.font->Valid() || !label)
				return;
			const float32 tw = ctx.font->MeasureWidth(label, LabelEnd(label));
			const float32 tx = r.x + (r.w - tw) * 0.5f;
			const float32 baseY = r.y + (r.h - ctx.font->LineHeight()) * 0.5f + ctx.font->Ascent();
			ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {tx, baseY}, label, col, r.w - 6.f, 0.f,
							 LabelEnd(label));
		}

		bool ButtonEx(NkGuiContext &ctx, const char *label, const NkRect &r, NkGuiButtonFlags flags,
					  float32 repeatDelay, float32 repeatRate) noexcept {
			const NkGuiId id = ctx.GetId(label);
			bool hovered = false, held = false;
			const bool pressed = ctx.ButtonBehavior(id, r, flags, repeatDelay, repeatRate, &hovered, &held);

			// ⚠️ LE RELEVE SE POSE AVANT LE HOOK DE STYLE, ET C'EST LA SEULE
			//    PLACE JUSTE. `StyleDraw` sort par un `return` : note en dessous,
			//    tout bouton re-skinne par l'application deviendrait invisible au
			//    releve — c'est-a-dire exactement les boutons d'un editeur qui
			//    soigne son apparence, donc ceux qu'on cherche le plus souvent.
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Button, id, label, r,
						static_cast<uint16>((ctx.IsDisabled() ? NK_GUI_STATE_DISABLED : 0) |
											(hovered ? NK_GUI_STATE_HOVERED : 0) | (held ? NK_GUI_STATE_PRESSED : 0)));

			// Hook de style : l'app peut re-skinner totalement le bouton.
			if (StyleDraw(ctx, NkGuiStyleKind::NK_GuiStyleKind_Button, r, id, label, hovered, held, false,
						  ctx.IsDisabled()))
				return pressed;

			const NkColor col = held ? ctx.theme.buttonActive : hovered ? ctx.theme.buttonHover : ctx.theme.button;
			ctx.DL().AddRectFilled(r, col, ctx.theme.rounding);
			ctx.DL().AddRect(r, ctx.theme.border, 1.f, ctx.theme.rounding);
			const NkColor lc = ctx.IsDisabled() ? ctx.theme.textDisabled
							   : held			? NkColor{255, 255, 255, 255}
												: ctx.theme.text;
			DrawCenteredLabel(ctx, r, label, lc);
			return pressed;
		}

		bool Button(NkGuiContext &ctx, const char *label, const NkRect &r) noexcept {
			return ButtonEx(ctx, label, r, NkGuiButtonFlags::NK_GuiButtonFlags_None);
		}

		bool RepeatButton(NkGuiContext &ctx, const char *label, const NkRect &r, float32 repeatDelay,
						  float32 repeatRate) noexcept {
			return ButtonEx(ctx, label, r, NkGuiButtonFlags::NK_GuiButtonFlags_Repeat, repeatDelay, repeatRate);
		}

		// ── Widgets auto-layout ─────────────────────────────────────────────────

		void Text(NkGuiContext &ctx, const char *s) noexcept {
			const float32 lh = (ctx.font && ctx.font->Valid()) ? ctx.font->LineHeight() : 16.f;
			const float32 w = (ctx.font && ctx.font->Valid()) ? ctx.font->MeasureWidth(s) : 0.f;
			const NkRect r = ctx.NextItemRect(w, lh);
			TextAt(ctx, {r.x, r.y}, s, ctx.IsDisabled() ? ctx.theme.textDisabled : ctx.theme.text);
			// Un libelle n'a pas d'identite : il n'appelle jamais GetId. On en
			// derive une pour le releve seulement — elle sert a comparer deux
			// releves, jamais a piloter une interaction.
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Text, ctx.GetId(s), s, r,
						static_cast<uint16>(ctx.IsDisabled() ? NK_GUI_STATE_DISABLED : 0));
		}

		// Découpe `text` en lignes tenant dans `ww` : coupe aux ESPACES (mots), avec
		// repli au CARACTÈRE si un mot dépasse, et respecte les '\n' explicites. Remplit
		// outB/outE (début/fin de chaque ligne, sans les espaces de coupure) ; retourne
		// le nombre de lignes (≤ maxLines).
		static int32 WrapTextLines(const NkFont *face, const char *text, float32 ww, const char **outB,
								   const char **outE, int32 maxLines) noexcept {
			int32 n = 0;
			const char *end = text;
			while (*end)
				++end;
			const char *lineBegin = text;
			const char *lastFit = text; // fin du contenu qui tient sur la ligne
			const char *p = text;
			auto push = [&](const char *b, const char *e) {
				if (n < maxLines && e >= b) {
					outB[n] = b;
					outE[n] = e;
					++n;
				}
			};
			while (p < end) {
				if (*p == '\n') {
					push(lineBegin, p);
					++p;
					lineBegin = p;
					lastFit = p;
					continue;
				}

				if (*p == ' ' && p == lineBegin) {
					++p;
					lineBegin = p;
					lastFit = p;
					continue;
				} // espaces de début

				const char *ws = p; // début de mot
				while (p < end && *p != ' ' && *p != '\n')
					++p; // mot [ws, p)
				const char *we = p;
				if (face->CalcTextSizeX(lineBegin, we) > ww && lineBegin != ws) {
					push(lineBegin, lastFit); // ne tient pas → couper avant le mot
					lineBegin = ws;
				}

				if (face->CalcTextSizeX(lineBegin, we) > ww && lineBegin == ws) {
					const char *q = ws; // mot seul trop long → coupe caractère
					while (q < we) {
						const char *qs = q;
						NkFontDecodeUTF8(&q, we);

						if (face->CalcTextSizeX(lineBegin, q) > ww && lineBegin != qs) {
							push(lineBegin, qs);
							lineBegin = qs;
						}
					}
				}

				lastFit = we;
				while (p < end && *p == ' ')
					++p; // sauter les espaces séparateurs
			}

			if (lastFit > lineBegin || n == 0)
				push(lineBegin, lastFit);
			return n;
		}

		void TextWrapped(NkGuiContext &ctx, const char *text, float32 wrapWidth) noexcept {
			if (!text || !*text || !ctx.font || !ctx.font->Valid())
				return;
			const NkFont *face = ctx.font->Face();
			const float32 lineH = ctx.font->LineHeight();
			float32 ww = (wrapWidth > 0.f) ? wrapWidth : ctx.ContentWidth();
			if (ww < 8.f)
				ww = 8.f;

			const char *lb[256];
			const char *le[256];
			const int32 n = WrapTextLines(face, text, ww, lb, le, 256);

			const NkRect r = ctx.NextItemRect(ww, (n > 0 ? n : 1) * lineH);
			const NkColor col = ctx.IsDisabled() ? ctx.theme.textDisabled : ctx.theme.text;
			// Meme raison que Text : un libelle n'a pas d'identite propre, on en
			// derive une pour comparer deux releves. Le releve porte le texte
			// ENTIER, pas les lignes coupees -- c'est lui qu'un banc compare.
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Text, ctx.GetId(text), text, r,
						static_cast<uint16>(ctx.IsDisabled() ? NK_GUI_STATE_DISABLED : 0));
			for (int32 i = 0; i < n; ++i) {
				const float32 baseY = r.y + i * lineH + ctx.font->Ascent();
				ctx.DL().AddTextRange(face, ctx.font->TexId(), {r.x, baseY}, lb[i], le[i], col);
			}
		}

		bool Button(NkGuiContext &ctx, const char *label) noexcept {
			const float32 tw = (ctx.font && ctx.font->Valid()) ? ctx.font->MeasureWidth(label, LabelEnd(label)) : 40.f;
			const NkRect r = ctx.NextItemRect(tw + ctx.theme.framePadX * 2.f + 6.f, ctx.ItemHeight());
			return Button(ctx, label, r);
		}

		// Cœur commun (binaire + tri-état) : dessine la case selon `state` et
		// retourne true si cliquée (l'appelant décide de la nouvelle valeur).
		static bool CheckboxCore(NkGuiContext &ctx, const char *label, NkGuiCheck state) noexcept {
			const float32 h = ctx.ItemHeight();
			const float32 box = h - 8.f;
			const float32 tw = (ctx.font && ctx.font->Valid()) ? ctx.font->MeasureWidth(label, LabelEnd(label)) : 0.f;
			const NkRect r = ctx.NextItemRect(box + 8.f + tw, h);
			const NkGuiId id = ctx.GetId(label);

			bool hov = false, held = false;
			const bool pressed =
				ctx.ButtonBehavior(id, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);

			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Checkbox, id, label, r,
						static_cast<uint16>((ctx.IsDisabled() ? NK_GUI_STATE_DISABLED : 0) |
											(state == NkGuiCheck::NK_GuiCheck_On ? NK_GUI_STATE_CHECKED : 0) |
											(state == NkGuiCheck::NK_GuiCheck_Mixed ? NK_GUI_STATE_MIXED : 0) |
											(hov ? NK_GUI_STATE_HOVERED : 0) | (held ? NK_GUI_STATE_PRESSED : 0)));

			const NkRect boxR = {r.x, r.y + (r.h - box) * 0.5f, box, box};
			// Hook de style : l'app peut redessiner la case (boîte + coche).
			if (!StyleDraw(ctx, NkGuiStyleKind::NK_GuiStyleKind_Check_Mark, boxR, id, label, hov, held,
						   state == NkGuiCheck::NK_GuiCheck_On, ctx.IsDisabled())) {
				ctx.DL().AddRectFilled(boxR, hov ? ctx.theme.buttonHover : ctx.theme.button, 3.f);
				ctx.DL().AddRect(boxR, ctx.theme.border, 1.f, 3.f);

				if (state == NkGuiCheck::NK_GuiCheck_On) {
					ctx.DL().AddRectFilled({boxR.x + 4.f, boxR.y + 4.f, boxR.w - 8.f, boxR.h - 8.f}, ctx.theme.accent,
										   2.f);
				} else if (state == NkGuiCheck::NK_GuiCheck_Mixed) {
					// Tiret central = état indéterminé.
					ctx.DL().AddRectFilled({boxR.x + 4.f, boxR.y + boxR.h * 0.5f - 2.f, boxR.w - 8.f, 4.f},
										   ctx.theme.accent, 1.f);
				}
			}

			if (ctx.font && ctx.font->Valid()) {
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {boxR.x + box + 8.f, CenteredBaseline(ctx, r)},
								 label, ctx.theme.text, -1.f, 0.f, LabelEnd(label));
			}

			return pressed;
		}

		bool Checkbox(NkGuiContext &ctx, const char *label, bool &value) noexcept {
			const bool pressed =
				CheckboxCore(ctx, label, value ? NkGuiCheck::NK_GuiCheck_On : NkGuiCheck::NK_GuiCheck_Off);
			if (pressed)
				value = !value;
			return pressed;
		}

		bool CheckboxTristate(NkGuiContext &ctx, const char *label, NkGuiCheck &state) noexcept {
			const bool pressed = CheckboxCore(ctx, label, state);
			if (pressed)
				state =
					(state == NkGuiCheck::NK_GuiCheck_On) ? NkGuiCheck::NK_GuiCheck_Off : NkGuiCheck::NK_GuiCheck_On;
			return pressed;
		}

		bool CheckBox3(NkGuiContext &ctx, const char *idStr, NkGuiCheck &state) noexcept {
			const float32 h = ctx.ItemHeight();
			const float32 box = h - 8.f;
			const NkRect r = ctx.NextItemRect(box + 6.f, h); // petite cellule (sans libellé)
			const NkGuiId id = ctx.GetId(idStr);

			bool hov = false, held = false;
			const bool pressed =
				ctx.ButtonBehavior(id, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);

			const NkRect boxR = {r.x, r.y + (r.h - box) * 0.5f, box, box};
			ctx.DL().AddRectFilled(boxR, hov ? ctx.theme.buttonHover : ctx.theme.button, 3.f);
			ctx.DL().AddRect(boxR, ctx.theme.border, 1.f, 3.f);

			if (state == NkGuiCheck::NK_GuiCheck_On) {
				ctx.DL().AddRectFilled({boxR.x + 4.f, boxR.y + 4.f, boxR.w - 8.f, boxR.h - 8.f}, ctx.theme.accent, 2.f);
			} else if (state == NkGuiCheck::NK_GuiCheck_Mixed) {
				ctx.DL().AddRectFilled({boxR.x + 4.f, boxR.y + boxR.h * 0.5f - 2.f, boxR.w - 8.f, 4.f},
									   ctx.theme.accent, 1.f);
			}

			if (pressed)
				state =
					(state == NkGuiCheck::NK_GuiCheck_On) ? NkGuiCheck::NK_GuiCheck_Off : NkGuiCheck::NK_GuiCheck_On;
			return pressed;
		}

		// ── Helpers OPTIONNELS de sélection hiérarchique (façon hybride) ──────
		// L'app possède `states[]` (1 NkGuiCheck/nœud) + `parent[]` (index du parent
		// ou -1). Les widgets ne stockent rien : ces utilitaires appliquent la
		// cascade / l'agrégation sur les données de l'app, quand elle le décide.
		void NkGuiTreeCascade(NkGuiCheck *states, const int32 *parent, int32 count, int32 node,
							  NkGuiCheck value) noexcept {
			if (!states || !parent || node < 0 || node >= count)
				return;
			if (value == NkGuiCheck::NK_GuiCheck_Mixed)
				value = NkGuiCheck::NK_GuiCheck_On;
			states[node] = value;
			for (int32 i = 0; i < count; ++i) { // tout descendant de `node`
				int32 p = parent[i], guard = 0;
				while (p >= 0 && guard++ < count) {
					if (p == node) {
						states[i] = value;
						break;
					}

					p = parent[p];
				}
			}
		}

		void NkGuiTreeRecomputeMixed(NkGuiCheck *states, const int32 *parent, int32 count) noexcept {
			if (!states || !parent || count <= 0)
				return;
			// Plusieurs passes (max = profondeur) → converge bottom-up sans tri.
			for (int32 pass = 0; pass < count; ++pass) {
				bool changed = false;
				for (int32 i = 0; i < count; ++i) {
					bool hasChild = false, anyOn = false, anyOff = false, anyMixed = false;
					for (int32 j = 0; j < count; ++j) {
						if (parent[j] != i)
							continue;
						hasChild = true;
						if (states[j] == NkGuiCheck::NK_GuiCheck_On)
							anyOn = true;
						else if (states[j] == NkGuiCheck::NK_GuiCheck_Off)
							anyOff = true;
						else
							anyMixed = true;
					}

					if (!hasChild)
						continue; // feuille : on n'y touche pas
					const NkGuiCheck ns = (anyMixed || (anyOn && anyOff)) ? NkGuiCheck::NK_GuiCheck_Mixed
										  : anyOn						  ? NkGuiCheck::NK_GuiCheck_On
																		  : NkGuiCheck::NK_GuiCheck_Off;
					if (states[i] != ns) {
						states[i] = ns;
						changed = true;
					}
				}

				if (!changed)
					break;
			}
		}

