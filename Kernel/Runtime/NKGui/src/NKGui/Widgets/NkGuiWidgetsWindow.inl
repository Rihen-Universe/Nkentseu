/**
 * @file NkGuiWidgetsWindow.inl
 * @brief Widgets immédiats, les panneaux et les fenêtres : Begin et EndWindow, bordures, déplacement,
 *        redimensionnement.
 * @note Morceau de NkGuiWidgets.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		bool BeginPanel(NkGuiContext &ctx, const char *title, const NkRect &r) noexcept {
			ctx.DL().AddRectFilled(r, ctx.theme.panel, ctx.theme.rounding); // fond

			float32 top = r.y;
			if (title && *title) {
				const float32 th = ctx.ItemHeight();
				ctx.DL().AddRectFilled({r.x, r.y, r.w, th}, ctx.theme.header, ctx.theme.rounding);
				ctx.DL().AddRectFilled({r.x, r.y + th - 1.f, r.w, 1.f}, ctx.theme.border); // séparateur sous l'en-tête
				if (ctx.font && ctx.font->Valid()) {
					ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(),
									 {r.x + 10.f, r.y + (th - ctx.font->LineHeight()) * 0.5f + ctx.font->Ascent()},
									 title, ctx.theme.text);
				}

				top = r.y + th;
			}

			// Bordure EN DERNIER → entoure tout le panneau (en-tête inclus), n'est
			// plus recouverte par le fond de la barre de titre.
			ctx.DL().AddRect(r, ctx.theme.border, 1.f, ctx.theme.rounding);

			// Le contenu (sous l'en-tête) est une ZONE DÉFILABLE : si les widgets
			// dépassent la hauteur visible, une scrollbar apparaît automatiquement
			// (comme une fenêtre). Pas de débordement → aucune scrollbar (identique
			// à avant). Id dérivé du titre (titres de panneaux supposés distincts).
			const NkRect content = {r.x, top, r.w, r.y + r.h - top};
			const NkGuiId id = ctx.GetId((title && *title) ? title : "##panel");
			// ⚠️ ON NOTE LE RECTANGLE DU PANNEAU, PAS CELUI DE SON CONTENU.
			//    C'est lui qui repond a « ce panneau est-il a l'ecran, et ou ».
			//    Un panneau cache derriere un onglet arrive ici avec un rectangle
			//    degenere : il est note quand meme, et marque `vide` — la
			//    difference avec « absent du releve » est tout l'interet (C2).
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Panel, id, (title && *title) ? title : "", r, NK_GUI_STATE_NONE);
			return BeginScrollFrame(ctx, id, content, false);
		}

		void EndPanel(NkGuiContext &ctx) noexcept {
			EndScrollFrame(ctx);
		}

		// ── Fenêtres flottantes ─────────────────────────────────────────────────
		namespace {
			// Forward-decls des helpers de dock (définis plus bas, même namespace anonyme)
			// pour le mode HÔTE de Begin (#3).
			void DockComputeRects(NkGuiContext &, int32, const NkRect &) noexcept;
			void DockRenderNode(NkGuiContext &, int32) noexcept;
			void DockWindowIntoHost(NkGuiContext &, NkGuiId hostId, NkGuiId winId, int32 zone) noexcept;
			void DockDragTargets(NkGuiContext &, int32 *rootRef, const NkRect &rect, NkGuiId hostId) noexcept;

			NkGuiWindowMeta *WinFind(NkGuiContext &ctx, NkGuiId id, int32 &outIdx) noexcept {
				for (uint32 i = 0; i < ctx.windowMeta.Size(); ++i)
					if (ctx.windowMeta[i].id == id) {
						outIdx = static_cast<int32>(i);
						return &ctx.windowMeta[i];
					}
				return nullptr;
			}

			// Redim multi-bords : 4 coins + 4 bords. Ancres = wr0 (positions figées de la
			// frame) ; met à jour `wr`. Bits de masque : G=1 D=2 H=4 B=8.
			void WindowBorders(NkGuiContext &ctx, NkGuiId id, NkRect &wr, const NkRect &wr0, float32 minW,
							   float32 minH) noexcept {
				const float32 b = 6.f, cs = 14.f;
				const float32 x = wr0.x, y = wr0.y, w = wr0.w, h = wr0.h;

				struct Z {
						NkRect r;
						uint8 m;
						bool ns;
				};

				const Z z[8] = {
					{{x - b, y - b, cs, cs}, 0x5, false},					  // coin HG
					{{x + w - cs + b, y - b, cs, cs}, 0x6, false},			  // coin HD
					{{x - b, y + h - cs + b, cs, cs}, 0x9, false},			  // coin BG
					{{x + w - cs + b, y + h - cs + b, cs, cs}, 0xA, false},	  // coin BD
					{{x - b, y + cs, 2.f * b, h - 2.f * cs}, 0x1, false},	  // bord G
					{{x + w - b, y + cs, 2.f * b, h - 2.f * cs}, 0x2, false}, // bord D
					{{x + cs, y - b, w - 2.f * cs, 2.f * b}, 0x4, true},	  // bord H
					{{x + cs, y + h - b, w - 2.f * cs, 2.f * b}, 0x8, true},  // bord B
				};

				for (int32 i = 0; i < 8; ++i) {
					const NkGuiId zid = id ^ (0x51000000u + static_cast<NkGuiId>(i));
					bool hv = false, hd = false;
					ctx.ButtonBehavior(zid, z[i].r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hv, &hd);
					if (hv || ctx.activeId == zid)
						ctx.wantCursor =
							z[i].ns ? NkGuiCursor::NK_GuiCursor_Resize_Ns : NkGuiCursor::NK_GuiCursor_Resize_Ew;
					if (ctx.activeId == zid) {
						const uint8 m = z[i].m;
						if (m & 0x2)
							wr.w = math::NkMax(minW, ctx.PositionGesture().x - x);
						if (m & 0x8)
							wr.h = math::NkMax(minH, ctx.PositionGesture().y - y);
						if (m & 0x1) {
							const float32 right = x + w;
							float32 nx = ctx.input.mousePos.x;
							if (nx > right - minW)
								nx = right - minW;
							wr.x = nx;
							wr.w = right - nx;
						}

						if (m & 0x4) {
							const float32 bot = y + h;
							float32 ny = ctx.input.mousePos.y;
							if (ny > bot - minH)
								ny = bot - minH;
							wr.y = ny;
							wr.h = bot - ny;
						}
					}
				}
			}

			// #3 : dessine le CHROME + l'arbre d'un hôte de dock flottant — UNE SEULE FOIS
			// par frame (à la 1re des {hôte, ses onglets} rencontrée → ordre-indépendant :
			// le contenu des onglets se dessine APRÈS, donc au-dessus du fond de l'hôte).
			// Alloue (ou réutilise) le slot winDL de l'hôte cette frame → l'hôte vit sur
			// la MÊME couche que les fenêtres flottantes (z-order correct).
			int32 EnsureHostSlot(NkGuiContext &ctx, NkGuiWindowMeta *m, int32 mid) noexcept {
				if (m->frameDL >= 0)
					return m->frameDL;
				if (ctx.winCount >= NkGuiContext::WinMax)
					return -1;
				const int32 k = ctx.winCount++;
				ctx.winDL[k].Reset();
				ctx.winMeta[k] = mid;
				ctx.winZ[k] = m->zOrder;
				m->frameDL = k;
				return k;
			}

			void EnsureHostRendered(NkGuiContext &ctx, NkGuiWindowMeta *m, int32 mid, NkGuiId hostId) noexcept {
				if (m->hostRendered)
					return;
				m->hostRendered = true;
				const int32 slot = EnsureHostSlot(ctx, m, mid);
				const int32 saveWin = ctx.curWindow;
				const NkGuiId saveId = ctx.curWindowId;
				ctx.curWindow = slot;
				ctx.curWindowId = hostId; // dessine + interagit dans le winDL de l'hôte
				NkRect &hr = m->hostRect;
				const float32 tt = ctx.ItemHeight();
				const NkRect wr0 = hr;
				const float32 minW = 200.f, minH = tt + 90.f;
				if (ctx.input.mouseClicked[0] && ctx.hoveredWindowId == hostId)
					m->zOrder = ++ctx.windowZTop; // passage devant
				if (slot >= 0)
					ctx.winZ[slot] = m->zOrder;
				const NkRect titleR0 = {wr0.x, wr0.y, wr0.w, tt};
				{
					bool hv = false, hd = false; // déplacement (barre de titre)
					ctx.ButtonBehavior(hostId ^ 0x70571u, titleR0, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
									   &hv, &hd);
					if (ctx.activeId == (hostId ^ 0x70571u)) {
						if (ctx.input.mouseClicked[0])
							ctx.winDragOff = {ctx.input.mousePos.x - wr0.x, ctx.input.mousePos.y - wr0.y};
						hr.x = ctx.PositionGesture().x - ctx.winDragOff.x;
						hr.y = ctx.PositionGesture().y - ctx.winDragOff.y;
					}
				}

				WindowBorders(ctx, hostId ^ 0x80571u, hr, wr0, minW, minH);
				if (hr.w < minW)
					hr.w = minW;
				if (hr.h < minH)
					hr.h = minH;
				ctx.DL().AddRectFilled(hr, ctx.theme.panel, ctx.theme.rounding);
				const NkRect titleR = {hr.x, hr.y, hr.w, tt};
				ctx.DL().AddRectFilled(titleR, ctx.theme.header, ctx.theme.rounding);
				for (int32 g = 0; g < 3; ++g) // poignée (3 points) = « déplacer »
					ctx.DL().AddRectFilled({hr.x + 8.f + g * 5.f, hr.y + tt * 0.5f - 1.f, 2.f, 2.f},
										   ctx.theme.textDisabled);
				ctx.DL().AddRect(hr, ctx.theme.border, 1.f, ctx.theme.rounding);
				const NkRect treeR = {hr.x, hr.y + tt, hr.w, hr.h - tt};
				DockComputeRects(ctx, m->hostRoot, treeR);
				DockRenderNode(ctx, m->hostRoot); // tab bars + fond contenu + pose dockRect/dockActiveTab
				ctx.DL().AddLine({hr.x + hr.w - 3.f, hr.y + hr.h - 12.f}, {hr.x + hr.w - 12.f, hr.y + hr.h - 3.f},
								 ctx.theme.border, 1.5f);
				DockDragTargets(ctx, &m->hostRoot, treeR, hostId); // boussole complète (ajout 3e+ fenêtre)
				m->rect = m->hostRect;							   // sync (survol EndFrame + revert flottant)
				ctx.curWindow = saveWin;
				ctx.curWindowId = saveId;
			}

			// Ouvre le contenu de l'onglet `m` ancré. `dlSlot` = winDL de l'hôte (-1 =
			// couche fond du DockSpace central) ; `hostWinId` = id de l'hôte (occlusion).
			bool BeginDockedTabContent(NkGuiContext &ctx, NkGuiWindowMeta *m, NkGuiId id, int32 dlSlot,
									   NkGuiId hostWinId, bool withoutBar = false) noexcept {
				ctx.curWindow = dlSlot;
				ctx.curWindowId = (dlSlot >= 0) ? hostWinId : NKGUI_ID_NONE;
				ctx.curWindowDocked = false;
				if (!m->dockActiveTab)
					return false; // onglet inactif → contenu caché
				ctx.curWindowDocked = true;
				ctx.winSavedLayout = ctx.layout;
				BeginScrollFrame(ctx, id ^ 0x5555u, m->dockRect, /*horizontal=*/true, /*fillWidth=*/true, withoutBar);
				return true;
			}

			// Racine de l'arbre contenant `leaf` (remonte les parents).
			int32 DockRootOf(NkGuiContext &ctx, int32 leaf) noexcept {
				int32 n = leaf, guard = 0;
				while (n >= 0 && ctx.dockNodes[n].parent >= 0 && guard++ < 512)
					n = ctx.dockNodes[n].parent;
				return n;
			}

			// Fenêtre-HÔTE dont hostRoot == `root` (NONE = central ou aucune). Vérité = l'arbre,
			// PAS le champ dockHost (qui se désynchronise lors des splits) → resync chaque frame.
			NkGuiId DockHostOfRoot(NkGuiContext &ctx, int32 root) noexcept {
				if (root < 0 || root == ctx.dockRoot)
					return NKGUI_ID_NONE;
				for (uint32 i = 0; i < ctx.windowMeta.Size(); ++i)
					if (ctx.windowMeta[i].hostRoot == root)
						return ctx.windowMeta[i].id;
				return NKGUI_ID_NONE;
			}
		} // namespace

		// Position/taille appliquées à la CRÉATION de la prochaine fenêtre (FirstUseEver) :
		// l'utilisateur peut ensuite la déplacer/redimensionner librement.
		void SetNextWindowPos(NkGuiContext &ctx, float32 x, float32 y) noexcept {
			ctx.hasNextPos = true;
			ctx.nextPos = {x, y};
		}

		void SetNextWindowSize(NkGuiContext &ctx, float32 w, float32 h) noexcept {
			ctx.hasNextSize = true;
			ctx.nextSize = {w, h};
		}

		bool Begin(NkGuiContext &ctx, const char *title, bool *open, NkGuiWindowFlags flags) noexcept {
			if (open && !*open)
				return false; // fermée → non affichée
			const NkGuiId id = ctx.GetId(title);
			int32 mid = -1;
			NkGuiWindowMeta *m = WinFind(ctx, id, mid);

			if (!m) {
				NkGuiWindowMeta nm;
				nm.id = id;
				const float32 off = static_cast<float32>(ctx.windowMeta.Size() % 8) * 28.f;
				nm.rect = {90.f + off, 80.f + off, 320.f, 210.f};

				if (ctx.hasNextPos) {
					nm.rect.x = ctx.nextPos.x;
					nm.rect.y = ctx.nextPos.y;
				} // SetNextWindowPos

				if (ctx.hasNextSize) {
					nm.rect.w = ctx.nextSize.x;
					nm.rect.h = ctx.nextSize.y;
				} // SetNextWindowSize

				nm.zOrder = ++ctx.windowZTop;
				ctx.windowMeta.PushBack(nm);
				mid = static_cast<int32>(ctx.windowMeta.Size()) - 1;
				m = &ctx.windowMeta[mid];
			}

			ctx.hasNextPos = ctx.hasNextSize = false; // consommés (s'appliquent à la création)
			// Mémorise le titre (les onglets de dock en ont besoin avant ce Begin).
			{
				int32 n = 0;
				while (n < 47 && title[n]) {
					m->title[n] = title[n];
					++n;
				}

				m->title[n] = '\0';
			}

			// ── #3 : HÔTE de dock flottant ? (priorité : un hôte est AUSSI un onglet) ──
			if (m->hostRoot >= 0) {
				// Hôte dégénéré (≤1 onglet restant) → redevient une fenêtre flottante.
				if (ctx.dockNodes[m->hostRoot].kind == 2 && ctx.dockNodes[m->hostRoot].winCount <= 1) {
					m->hostRoot = -1;
					m->dockNode = -1;
					m->dockHost = NKGUI_ID_NONE;
					m->dockActiveTab = false;
					m->rect = m->hostRect;
				} else {
					EnsureHostRendered(ctx, m, mid, id); // dessine chrome+arbre (1×/frame, winDL → pose dockDL)
					m = &ctx.windowMeta[mid];
					return BeginDockedTabContent(
						ctx, m, id, m->dockDL, id,
						NkGuiHasWinFlag(
							flags, NkGuiWindowFlags::NK_GuiWindowFlags_No_Scrollbar)); // l'onglet de l'hôte lui-même
				}
			}

			// ── ANCRÉE ? rendu dans la zone de dock (central OU hôte flottant) ──
			if (m->dockNode >= 0) {
				// ROBUSTESSE : la fenêtre est-elle VRAIMENT dans sa feuille ? (sinon nœud
				// périmé après transitions central↔hôte → on redevient flottante au lieu
				// de DISPARAÎTRE).
				bool inLeaf = false;
				if (m->dockNode < static_cast<int32>(ctx.dockNodes.Size())) {
					const NkGuiDockNode &L = ctx.dockNodes[m->dockNode];
					for (int32 i = 0; i < L.winCount && !inLeaf; ++i)
						if (L.windows[i] == id)
							inLeaf = true;
				}

				if (!inLeaf) {
					m->dockNode = -1;
					m->dockHost = NKGUI_ID_NONE;
					m->dockActiveTab = false;
				} else {
					// VÉRITÉ = l'ARBRE (pas le champ dockHost, qui se désynchronise aux splits) :
					// on remonte à la racine de la feuille, on retrouve l'hôte propriétaire, on le
					// rend (→ pose dockDL) et on RESYNC dockHost. Élimine l'onglet fantôme + le
					// doublon flottant (fenêtre listée dans un hôte mais rendue à part).
					const int32 root = DockRootOf(ctx, m->dockNode);
					const NkGuiId hostId = DockHostOfRoot(ctx, root); // NONE = central
					if (hostId != NKGUI_ID_NONE) {
						int32 hmi;
						NkGuiWindowMeta *H = WinFind(ctx, hostId, hmi);
						if (H && H->hostRoot >= 0)
							EnsureHostRendered(ctx, H, hmi, hostId);
						m = &ctx.windowMeta[mid];
						m->dockHost = hostId; // resync depuis l'arbre
					} else if (root != ctx.dockRoot) {
						// racine ni centrale ni hôte → feuille DÉTACHÉE → flottante.
						m = &ctx.windowMeta[mid];
						m->dockNode = -1;
						m->dockHost = NKGUI_ID_NONE;
						m->dockActiveTab = false;
					} else {
						m = &ctx.windowMeta[mid];
						m->dockHost = NKGUI_ID_NONE; // central
					}

					// Filet : si malgré tout le fond n'a pas été peint cette frame (dockDL==-2),
					// la feuille n'a pas été rendue → flottante (jamais de contenu sans cadre).
					if (m->dockNode >= 0 && m->dockDL == -2) {
						m->dockNode = -1;
						m->dockHost = NKGUI_ID_NONE;
						m->dockActiveTab = false;
					} else if (m->dockNode >= 0) {
						// dockDL = LA draw-list où le FOND a été peint → le contenu la suit.
						return BeginDockedTabContent(
							ctx, m, id, m->dockDL, m->dockHost,
							NkGuiHasWinFlag(flags, NkGuiWindowFlags::NK_GuiWindowFlags_No_Scrollbar));
					}
				}
			}

			if (ctx.winCount >= NkGuiContext::WinMax)
				return false;
			const int32 k = ctx.winCount++;
			ctx.winDL[k].Reset();
			ctx.winMeta[k] = mid;
			ctx.curWindow = k;
			ctx.curWindowId = id;
			ctx.winSavedLayout = ctx.layout;
			// Passage devant : clic dans la fenêtre du dessus → z max.
			if (ctx.input.mouseClicked[0] && ctx.hoveredWindowId == id)
				m->zOrder = ++ctx.windowZTop;
			ctx.winZ[k] = m->zOrder;

			const bool hasTitle = !NkGuiHasWinFlag(flags, NkGuiWindowFlags::NK_GuiWindowFlags_No_Title_Bar);
			const bool canMove = hasTitle && !NkGuiHasWinFlag(flags, NkGuiWindowFlags::NK_GuiWindowFlags_No_Move);
			const bool canResize = !NkGuiHasWinFlag(flags, NkGuiWindowFlags::NK_GuiWindowFlags_No_Resize);
			const bool canCol = hasTitle && !NkGuiHasWinFlag(flags, NkGuiWindowFlags::NK_GuiWindowFlags_No_Collapse);
			const bool canClose =
				hasTitle && open && !NkGuiHasWinFlag(flags, NkGuiWindowFlags::NK_GuiWindowFlags_No_Close);
			const float32 th = hasTitle ? ctx.ItemHeight() : 0.f;
			NkRect &wr = m->rect;
			const NkRect wr0 = wr; // ancres figées (préhension)
			const float32 minW = 140.f, minH = th + 50.f;

			// ── PHASE 1 : INTERACTIONS — mettent à jour `wr` AVANT le dessin (sinon le
			//    contenu, dessiné à la nouvelle position, « court après » le chrome). ──
			bool closeHov = false;
			if (hasTitle) {
				if (canCol) {
					const NkRect cr = {wr0.x + 2.f, wr0.y, th, th};
					bool hv = false, hd = false;
					if (ctx.ButtonBehavior(id ^ 0x1111u, cr, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hv,
										   &hd))
						m->collapsed = !m->collapsed;
				}

				if (canClose) {
					const NkRect xr = {wr0.x + wr0.w - th, wr0.y, th, th};
					bool hd = false;
					if (ctx.ButtonBehavior(id ^ 0x2222u, xr, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
										   &closeHov, &hd) &&
						open)
						*open = false;
				}

				if (canMove) {
					const float32 lp = canCol ? th : 0.f, rp = canClose ? th : 0.f;
					const NkRect drag = {wr0.x + lp, wr0.y, wr0.w - lp - rp, th};
					bool hv = false, hd = false;
					ctx.ButtonBehavior(id ^ 0x3333u, drag, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hv,
									   &hd);

					if (ctx.activeId == (id ^ 0x3333u)) {
						if (ctx.input.mouseClicked[0])
							ctx.winDragOff = {ctx.input.mousePos.x - wr0.x, ctx.input.mousePos.y - wr0.y};
						wr.x = ctx.input.mousePos.x - ctx.winDragOff.x;
						wr.y = ctx.input.mousePos.y - ctx.winDragOff.y;
						ctx.movingWindowId = id; // → le DockSpace propose l'ancrage
					}
				}
			}

			if (canResize && !m->collapsed)
				WindowBorders(ctx, id, wr, wr0, minW, minH);
			if (wr.w < minW)
				wr.w = minW;
			if (wr.h < minH)
				wr.h = minH;

			// ── PHASE 2 : DESSIN à la position FINALE ──
			const float32 bodyH = m->collapsed ? th : wr.h;
			const NkRect winR = {wr.x, wr.y, wr.w, bodyH};
			ctx.DL().AddRectFilled(winR, ctx.theme.panel, ctx.theme.rounding);

			if (hasTitle) {
				const NkRect tb = {wr.x, wr.y, wr.w, th};
				ctx.DL().AddRectFilled(tb, ctx.theme.header, ctx.theme.rounding);
				float32 textX = wr.x + 10.f;

				if (canCol) {
					const float32 a = th * 0.15f, cx = wr.x + 2.f + th * 0.5f, cy = wr.y + th * 0.5f;
					if (m->collapsed)
						ctx.DL().AddTriangleFilled({cx - a * 0.6f, cy - a}, {cx - a * 0.6f, cy + a}, {cx + a, cy},
												   ctx.theme.text);
					else
						ctx.DL().AddTriangleFilled({cx - a, cy - a * 0.6f}, {cx + a, cy - a * 0.6f}, {cx, cy + a},
												   ctx.theme.text);
					textX = wr.x + 2.f + th;
				}

				if (ctx.font && ctx.font->Valid())
					ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {textX, CenteredBaseline(ctx, tb)}, title,
									 ctx.theme.text);
				if (canClose) {
					const NkColor xcol = closeHov ? NkColor{230, 90, 90, 255} : ctx.theme.text;
					const float32 cx = wr.x + wr.w - th * 0.5f, cy = wr.y + th * 0.5f, s = th * 0.17f;
					ctx.DL().AddLine({cx - s, cy - s}, {cx + s, cy + s}, xcol, 1.6f);
					ctx.DL().AddLine({cx - s, cy + s}, {cx + s, cy - s}, xcol, 1.6f);
				}
			}

			ctx.DL().AddRect(winR, ctx.theme.border, 1.f, ctx.theme.rounding);
			if (canResize && !m->collapsed) { // grip du coin bas-droit (indice visuel)
				ctx.DL().AddLine({wr.x + wr.w - 3.f, wr.y + wr.h - 13.f}, {wr.x + wr.w - 13.f, wr.y + wr.h - 3.f},
								 ctx.theme.border, 1.5f);
				ctx.DL().AddLine({wr.x + wr.w - 3.f, wr.y + wr.h - 8.f}, {wr.x + wr.w - 8.f, wr.y + wr.h - 3.f},
								 ctx.theme.border, 1.5f);
			}

			if (m->collapsed) {
				ctx.curWindow = -1;
				ctx.curWindowId = NKGUI_ID_NONE;
				return false;
			}

			// ── #3 (opt-in) : une AUTRE fenêtre flottante draggée sur celle-ci → BOUSSOLE
			//    complète (centre = onglet, ◄►▲▼ = split) ; lâcher = fusionne en hôte. ──
			if (ctx.windowDockingEnabled && ctx.movingWindowId != NKGUI_ID_NONE && ctx.movingWindowId != id &&
				NkGuiRectContains({wr.x, wr.y + th, wr.w, wr.h - th}, ctx.input.mousePos)) {
				const NkRect cr = {wr.x, wr.y + th, wr.w, wr.h - th};
				const NkVec2 c = {cr.x + cr.w * 0.5f, cr.y + cr.h * 0.5f};
				const float32 g = 34.f, ps = 26.f;
				const NkVec2 pos[5] = {c, {c.x - g, c.y}, {c.x + g, c.y}, {c.x, c.y - g}, {c.x, c.y + g}};
				int32 zone = -1;

				for (int32 d = 0; d < 5; ++d) {
					const NkRect pr = {pos[d].x - ps * 0.5f, pos[d].y - ps * 0.5f, ps, ps};
					if (NkGuiRectContains(pr, ctx.input.mousePos))
						zone = d;
				}

				if (zone >= 0) {
					NkRect prev = winR;
					if (zone == 1)
						prev.w *= 0.5f;
					else if (zone == 2) {
						prev.x += winR.w * 0.5f;
						prev.w *= 0.5f;
					} else if (zone == 3)
						prev.h *= 0.5f;
					else if (zone == 4) {
						prev.y += winR.h * 0.5f;
						prev.h *= 0.5f;
					}

					ctx.dlOverlay.AddRectFilled(prev, NkColor{96, 165, 250, 70}, ctx.theme.rounding);
					ctx.dlOverlay.AddRect(prev, ctx.theme.accent, 2.f, ctx.theme.rounding);
				}

				for (int32 d = 0; d < 5; ++d) {
					const NkRect pr = {pos[d].x - ps * 0.5f, pos[d].y - ps * 0.5f, ps, ps};
					const bool on = (zone == d);
					if (StyleDrawDockTarget(ctx, pr, on, d))
						continue;
					ctx.dlOverlay.AddRectFilled(pr, on ? ctx.theme.accent : NkColor{58, 64, 80, 235}, 4.f);
					ctx.dlOverlay.AddRect(pr, ctx.theme.border, 1.f, 4.f);
					const NkColor ic = on ? NkColor{20, 24, 30, 255} : ctx.theme.text;
					const float32 cx = pos[d].x, cy = pos[d].y, a = 5.f;
					if (d == 0)
						ctx.dlOverlay.AddRectFilled({cx - a, cy - a, 2.f * a, 2.f * a}, ic, 1.f);
					else if (d == 1)
						ctx.dlOverlay.AddTriangleFilled({cx - a, cy}, {cx + a * 0.5f, cy - a}, {cx + a * 0.5f, cy + a},
														ic);
					else if (d == 2)
						ctx.dlOverlay.AddTriangleFilled({cx + a, cy}, {cx - a * 0.5f, cy - a}, {cx - a * 0.5f, cy + a},
														ic);
					else if (d == 3)
						ctx.dlOverlay.AddTriangleFilled({cx, cy - a}, {cx - a, cy + a * 0.5f}, {cx + a, cy + a * 0.5f},
														ic);
					else
						ctx.dlOverlay.AddTriangleFilled({cx, cy + a}, {cx - a, cy - a * 0.5f}, {cx + a, cy - a * 0.5f},
														ic);
				}

				if (zone >= 0 && ctx.input.mouseReleased[0]) {
					DockWindowIntoHost(ctx, id, ctx.movingWindowId, zone);
					ctx.movingWindowId = NKGUI_ID_NONE;
					ctx.activeId = NKGUI_ID_NONE;
				}
			}

			// ── Contenu DÉFILABLE V + H : si ça déborde la fenêtre → scrollbars. `fillWidth`
			//    → l'auto-largeur remplit la fenêtre ; le scroll H n'apparaît que si un
			//    contenu (large explicite, image, SameLine…) DÉPASSE vraiment. ──
			const NkRect content = {wr.x, wr.y + th, wr.w, wr.h - th};
			BeginScrollFrame(ctx, id ^ 0x5555u, content, /*horizontal=*/true, /*fillWidth=*/true,
							 NkGuiHasWinFlag(flags, NkGuiWindowFlags::NK_GuiWindowFlags_No_Scrollbar));
			return true;
		}

		void EndWindow(NkGuiContext &ctx) noexcept {
			if (ctx.curWindowDocked) {
				EndScrollFrame(ctx);
				ctx.curWindowDocked = false;
				ctx.curWindow = -1;
				ctx.curWindowId = NKGUI_ID_NONE;
				return;
			}

			if (ctx.curWindow < 0)
				return;
			EndScrollFrame(ctx); // ferme la zone défilable (restaure clip + layout)
			ctx.curWindow = -1;
			ctx.curWindowId = NKGUI_ID_NONE;
		}

