/**
 * @file NkGuiWidgetsLayout.inl
 * @brief Widgets immédiats de mise en page : séparateur, boîtes verticales et horizontales, grille, groupe, flux,
 *        lignes et colonnes, échelle de l'interface, séparations réglables, pile, espace, surcouche.
 * @note Morceau de NkGuiWidgets.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		void Separator(NkGuiContext &ctx) noexcept {
			// ═══════════════════════════════════════════════════════════════
			//  🔴 UN SEPARATEUR SUIT L'AXE DE SON CONTENEUR
			// ═══════════════════════════════════════════════════════════════
			//  Mesure du 28/09, sur la barre d'outils de NKUIDesign : entre deux
			//  groupes d'icones, `Separator` peignait une REGLE HORIZONTALE de
			//  120 px de long — la largeur que `NextItemRect` invente en flux
			//  horizontal quand personne ne lui en donne. Trois icones, un long
			//  trait couche, trois icones : l'oeil y lit une barre de
			//  progression, pas une separation.
			//
			//  Un separateur separe PERPENDICULAIREMENT a l'axe de lecture : en
			//  colonne il est couche, en ligne il est debout. Ce n'est pas une
			//  preference — couche dans une ligne, il ne separe rien.
			//
			//  ⚠️ LE CAS VERTICAL NE BOUGE PAS D'UN PIXEL, et c'est la condition
			//     pour que ce soit un correctif et non une refonte : tous les
			//     menus deroulants du depot passent par ici, et leur mesure de
			//     hauteur (plus bas) en depend.
			if (ctx.layout.flow == 1) {
				const float32 h = ctx.ItemHeight();
				const NkRect rv = ctx.NextItemRect(1.f, h);
				// Le trait ne monte pas jusqu'aux bords : il respire de 15 %,
				// sinon il touche les boutons voisins et se lit comme la bordure
				// de l'un d'eux.
				const float32 margin = h * 0.15f;
				ctx.DL().AddRectFilled({rv.x, rv.y + margin, 1.f, h - 2.f * margin}, ctx.theme.border);
				NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Separator, NKGUI_ID_NONE, "", rv, NK_GUI_STATE_NONE);
				return;
			}

			const int32 L = ctx.curPopupLevel;
			// (02/10) Le style de menu d'un hote (NkGuiMenuStyle) : un trait de 1 px au
			// milieu d'une bande de `separateur` px, retire de 8 px de chaque cote.
			const NkGuiMenuStyle &ms = ctx.menuStyle;
			const bool style = ms.active && L >= ms.level;
			const float32 sh = style ? ms.separator : 1.f;
			const NkRect r = ctx.NextItemRect(0.f, sh);
			if (style)
				ctx.DL().AddRectFilled({r.x + 8.f, r.y + (sh - 1.f) * 0.5f, r.w - 16.f, 1.f}, ms.line);
			else
				ctx.DL().AddRectFilled({r.x, r.y, r.w, 1.f}, ctx.theme.border);
			// Sans lui, deux groupes d'un menu se lisent comme une liste plate :
			// le releve perdrait le decoupage que l'oeil voit a l'ecran.
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Separator, NKGUI_ID_NONE, "", r, NK_GUI_STATE_NONE);
			// Dans un menu deroulant auto-dimensionne : contribue a la hauteur
			// mesuree — sinon chaque separateur « vole » sa hauteur consommee et
			// le DERNIER item du menu sort du popup (partiellement invisible).
			if (L >= 0 && ctx.menuMeasureId[L] != NKGUI_ID_NONE)
				ctx.menuMeasureH[L] += sh + ctx.layout.itemSpacingY;
		}

		// ════════════════════ CONTENEURS DE LAYOUT ════════════════════
		// VBox/HBox/Grid/Stack/Group : empilent le layout parent, installent un sous-flux
		// au curseur courant, puis (End*) restaurent le parent et l'avancent du bloc consommé.
		// Composables : un HBox dans une cellule de Grid, un VBox dans un HBox, etc.
		namespace {
			void BeginContainer(NkGuiContext &ctx, int32 flow, int32 cols, float32 gap) noexcept {
				if (ctx.containerDepth >= NkGuiContext::ContainerMax)
					return;
				ctx.containerSaved[ctx.containerDepth] = ctx.layout;
				ctx.containerStart[ctx.containerDepth] = ctx.layout.cursor;
				++ctx.containerDepth;
				NkGuiLayout &L = ctx.layout;
				L.lineStartX = L.cursor.x;
				L.maxX = L.cursor.x;
				L.maxY = L.cursor.y;
				L.curLineH = 0.f;
				L.gridIdx = 0;
				L.flow = flow;

				if (gap >= 0.f) {
					L.itemSpacingX = gap;
					L.itemSpacingY = gap;
				}

				if (flow == 2) { // Grid : largeur de colonne
					const int32 c = cols > 0 ? cols : 1;
					L.gridCols = c;
					const float32 avail = (L.region.x + L.region.w - L.padding) - L.cursor.x;
					L.gridColW = (avail - static_cast<float32>(c - 1) * L.itemSpacingX) / static_cast<float32>(c);
					if (L.gridColW < 1.f)
						L.gridColW = 1.f;
				}
			}

			void EndContainer(NkGuiContext &ctx) noexcept {
				if (ctx.containerDepth <= 0)
					return;
				--ctx.containerDepth;
				const NkVec2 start = ctx.containerStart[ctx.containerDepth];
				float32 cw = ctx.layout.maxX - start.x;
				float32 ch = ctx.layout.maxY - start.y;
				if (cw < 0.f)
					cw = 0.f;
				if (ch < 0.f)
					ch = 0.f;
				ctx.layout = ctx.containerSaved[ctx.containerDepth]; // restaure le parent
				if (cw > 0.f || ch > 0.f)
					ctx.NextItemRect(cw, ch); // avance le parent du bloc consommé
			}
		} // namespace

		void BeginVBox(NkGuiContext &ctx, float32 gap) noexcept {
			BeginContainer(ctx, 0, 0, gap);
		}

		void EndVBox(NkGuiContext &ctx) noexcept {
			EndContainer(ctx);
		}

		void BeginHBox(NkGuiContext &ctx, float32 gap) noexcept {
			BeginContainer(ctx, 1, 0, gap);
		}

		void EndHBox(NkGuiContext &ctx) noexcept {
			EndContainer(ctx);
		}

		void BeginGrid(NkGuiContext &ctx, int32 columns, float32 gap) noexcept {
			BeginContainer(ctx, 2, columns, gap);
		}

		void EndGrid(NkGuiContext &ctx) noexcept {
			EndContainer(ctx);
		}

		void BeginGroup(NkGuiContext &ctx) noexcept {
			BeginContainer(ctx, 0, 0, -1.f);
		} // groupe (VBox, espacement inchangé)

		void EndGroup(NkGuiContext &ctx) noexcept {
			EndContainer(ctx);
		}

		void BeginFlow(NkGuiContext &ctx, float32 gap) noexcept {
			BeginContainer(ctx, 4, 0, gap);
		} // wrap auto

		void EndFlow(NkGuiContext &ctx) noexcept {
			EndContainer(ctx);
		}

		// ── FLEX À POIDS (flex-grow / stretch / fill) ──────────────────────────────
		// `sizes[i] > 0` = px FIXES ; `sizes[i] < 0` = POIDS (-1 = poids 1) qui se
		// partagent l'espace RESTANT. Total connu au Begin → calcul exact, single-pass,
		// sans lag. Les fixes (et height/width/totalHeight) sont mis à l'échelle DPI.
		namespace {
			void ComputeFlexSlots(NkGuiContext &ctx, const float32 *sizes, int32 count, float32 avail,
								  float32 gapAxis) noexcept {
				if (count > 12)
					count = 12;
				const float32 s = ctx.scale;
				const float32 worn = avail - static_cast<float32>(count > 0 ? count - 1 : 0) * gapAxis;
				float32 fixed = 0.f, weight = 0.f;

				for (int32 i = 0; i < count; ++i) {
					const float32 v = sizes[i];
					if (v > 0.f)
						fixed += v * s;
					else
						weight += -v;
				}

				float32 free = worn - fixed;
				if (free < 0.f)
					free = 0.f;
				for (int32 i = 0; i < count; ++i) {
					const float32 v = sizes[i];
					ctx.layout.flexSlots[i] = v > 0.f ? v * s : (weight > 0.f ? free * (-v / weight) : 0.f);
				}

				ctx.layout.flexCount = count;
				ctx.layout.flexIdx = 0;
			}
		} // namespace

		void BeginRow(NkGuiContext &ctx, float32 height, const float32 *sizes, int32 count, float32 gap) noexcept {
			BeginContainer(ctx, 5, 0, gap);
			ComputeFlexSlots(ctx, sizes, count, ctx.ContentWidth(), ctx.layout.itemSpacingX);
			ctx.layout.flexCross = height > 0.f ? height * ctx.scale : ctx.ItemHeight();
		}

		void EndRow(NkGuiContext &ctx) noexcept {
			EndContainer(ctx);
		}

		void BeginColumn(NkGuiContext &ctx, float32 width, const float32 *sizes, int32 count, float32 totalHeight,
						 float32 gap) noexcept {
			BeginContainer(ctx, 6, 0, gap);
			const float32 total = totalHeight > 0.f ? totalHeight * ctx.scale : ctx.AvailHeight();
			ComputeFlexSlots(ctx, sizes, count, total, ctx.layout.itemSpacingY);
			ctx.layout.flexCross = width > 0.f ? width * ctx.scale : ctx.ContentWidth();
		}

		void EndColumn(NkGuiContext &ctx) noexcept {
			EndContainer(ctx);
		}

		// ── ÉCHELLE UI (DPI / HiDPI) ───────────────────────────────────────────────
		float32 Scaled(NkGuiContext &ctx, float32 px) noexcept {
			return px * ctx.scale;
		}

		// Applique un facteur d'échelle global : multiplie padding/rounding/espacement (depuis
		// l'échelle COURANTE, donc ré-appelable). À combiner avec une police rechargée par
		// l'app à `tailleBase * scale` (atlas net) — ItemHeight suit alors la police.
		void SetUiScale(NkGuiContext &ctx, float32 s) noexcept {
			if (s <= 0.f)
				return;
			const float32 f = s / (ctx.scale > 0.f ? ctx.scale : 1.f);
			ctx.theme.rounding *= f;
			ctx.theme.framePadX *= f;
			ctx.theme.framePadY *= f;
			ctx.layout.padding *= f;
			ctx.layout.itemSpacingX *= f;
			ctx.layout.itemSpacingY *= f;
			ctx.scale = s;
			// Épaisseurs de traits/bordures à l'échelle écran sur TOUTES les couches.
			ctx.dl.thickScale = s;
			ctx.dlOverlay.thickScale = s;
			for (int32 i = 0; i < NkGuiContext::WinMax; ++i)
				ctx.winDL[i].thickScale = s;
		}

		// Ressort horizontal : pousse les items SUIVANTS vers la droite de la région, en
		// réservant `width` px pour eux (toolbar : [gauche] SpringRight(w) [droite]). Mono-passe.
		void SpringRight(NkGuiContext &ctx, float32 width) noexcept {
			const float32 right = ctx.layout.region.x + ctx.layout.region.w - ctx.layout.padding - width;
			if (right > ctx.layout.cursor.x)
				ctx.layout.cursor.x = right;
		}

		// Poignée de redimensionnement (splitter) : glisse `*value` (px) entre min et max
		// selon l'axe. `vertical`=true → barre verticale, glisse en X. Renvoie true si bougé.
		// ── GEOMETRIE PURE D'UN SEPARATEUR ──────────────────────────────────
		// Sortie du widget pour etre VERIFIABLE sans GPU : deux rectangles,
		// aucune interaction, aucun etat. Dette recuperee de NKUI avant que
		// l'extinction n'efface le fichier.
		void SplitterRects(const NkRect &area, bool vertical, float32 ratio, float32 thickness, float32 grabPx,
						   NkRect *visual, NkRect *grab) noexcept {
			if (ratio < 0.f)
				ratio = 0.f;
			else if (ratio > 1.f)
				ratio = 1.f;
			if (thickness < 1.f)
				thickness = 1.f;
			// La prehension ne peut pas etre plus etroite que ce qu'on voit.
			float32 g = grabPx < thickness ? thickness : grabPx;
			const float32 hv = thickness * 0.5f;
			const float32 hg = g * 0.5f;

			NkRect v = area, k = area;
			if (vertical) { // barre VERTICALE : elle coupe en X
				const float32 cx = area.x + area.w * ratio;
				v.x = cx - hv;
				v.w = thickness;
				k.x = cx - hg;
				k.w = g;
			} else {
				const float32 cy = area.y + area.h * ratio;
				v.y = cy - hv;
				v.h = thickness;
				k.y = cy - hg;
				k.h = g;
			}

			if (visual)
				*visual = v;
			if (grab)
				*grab = k;
		}

		bool SplitterRatio(NkGuiContext &ctx, const char *idStr, const NkRect &area, bool vertical, float32 *ratio,
						   float32 minR, float32 maxR, float32 thickness, float32 grabPx) noexcept {
			if (!ratio || area.w <= 0.f || area.h <= 0.f)
				return false;
			NkRect vis{}, hit{};
			SplitterRects(area, vertical, *ratio, ctx.S(thickness), ctx.S(grabPx), &vis, &hit);

			const NkGuiId id = ctx.GetId(idStr);
			bool hov = false, held = false;
			// L'interaction porte sur la zone ELARGIE, le dessin sur la fine.
			ctx.ButtonBehavior(id, hit, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
			const bool active = (ctx.activeId == id);

			bool changed = false;
			if (active) {
				// Position ABSOLUE de la souris rapportee a la zone : un ratio suit
				// le curseur meme si la fenetre a change de taille entre-temps —
				// c'est ce qu'un deplacement cumule en pixels ne sait pas faire.
				const NkVec2 pg = ctx.PositionGesture(); // une sentinelle n'est pas une position
				const float32 d = vertical ? (pg.x - area.x) / area.w : (pg.y - area.y) / area.h;
				float32 v = d;
				if (v < minR)
					v = minR;
				if (v > maxR)
					v = maxR;
				if (v != *ratio) {
					*ratio = v;
					changed = true;
					SplitterRects(area, vertical, *ratio, ctx.S(thickness), ctx.S(grabPx), &vis, &hit);
				}
			}

			if (hov || active)
				ctx.wantCursor = vertical ? NkGuiCursor::NK_GuiCursor_Resize_Ew : NkGuiCursor::NK_GuiCursor_Resize_Ns;
			ctx.DL().AddRectFilled(vis, (hov || active) ? ctx.theme.accent : ctx.theme.separator, 0.f);
			return changed;
		}

		bool Splitter(NkGuiContext &ctx, const char *idStr, const NkRect &handle, bool vertical, float32 *value,
					  float32 minV, float32 maxV, float32 grabPx) noexcept {
			const NkGuiId id = ctx.GetId(idStr);
			bool hov = false, held = false;
			// Zone de PREHENSION elargie autour du trait visible (dette NKUI) :
			// on dessine fin, on attrape large. grabPx = 0 -> historique exact.
			NkRect hit = handle;
			const float32 g = ctx.S(grabPx);

			if (vertical) {
				if (g > handle.w) {
					hit.x = handle.x + (handle.w - g) * 0.5f;
					hit.w = g;
				}
			} else {
				if (g > handle.h) {
					hit.y = handle.y + (handle.h - g) * 0.5f;
					hit.h = g;
				}
			}

			ctx.ButtonBehavior(id, hit, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
			const bool active = (ctx.activeId == id);
			bool changed = false;

			if (active && value) {
				const float32 d = vertical ? ctx.input.mouseDelta.x : ctx.input.mouseDelta.y;
				if (d != 0.f) {
					float32 v = *value + d;
					if (v < minV)
						v = minV;
					if (v > maxV)
						v = maxV;
					if (v != *value) {
						*value = v;
						changed = true;
					}
				}
			}

			if (hov || active)
				ctx.wantCursor = vertical ? NkGuiCursor::NK_GuiCursor_Resize_Ew : NkGuiCursor::NK_GuiCursor_Resize_Ns;
			ctx.DL().AddRectFilled(handle, (hov || active) ? ctx.theme.buttonHover : ctx.theme.border, 0.f);
			return changed;
		}

		// Stack : enfants SUPERPOSÉS dans une boîte width×height, ancrés via StackAnchor
		// (0=TopLeft … 4=Centre … 8=BasDroite). Badges, overlays, boutons flottants.
		void BeginStack(NkGuiContext &ctx, float32 width, float32 height) noexcept {
			BeginContainer(ctx, 3, 0, -1.f);
			ctx.layout.stackW = width > 0.f ? width : ctx.ContentWidth();
			ctx.layout.stackH = height > 0.f ? height : ctx.ItemHeight();
			ctx.layout.stackAnchor = 0;
		}

		void StackAnchor(NkGuiContext &ctx, int32 anchor) noexcept {
			ctx.layout.stackAnchor = anchor < 0 ? 0 : (anchor > 8 ? 8 : anchor);
		}

		void EndStack(NkGuiContext &ctx) noexcept {
			EndContainer(ctx);
		}

		// Espaceur invisible (pousser/aérer dans un VBox/HBox).
		void Spacer(NkGuiContext &ctx, float32 w, float32 h) noexcept {
			ctx.NextItemRect(w, h);
		}

		// Couche overlay : tout ce qui est dessiné entre Push/Pop passe AU-DESSUS du
		// contenu courant (badges, info-bulles maison, surbrillances).
		void PushOverlay(NkGuiContext &ctx) noexcept {
			++ctx.overlayDepth;
		}

		void PopOverlay(NkGuiContext &ctx) noexcept {
			if (ctx.overlayDepth > 0)
				--ctx.overlayDepth;
		}

