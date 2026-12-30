/**
 * @file NkGuiWidgetsDocking.inl
 * @brief Widgets immédiats, l'ancrage : l'arbre des nœuds (séparation ou feuille), l'espace d'ancrage, le
 *        constructeur d'ancrage et les onglets des fenêtres ancrées.
 * @note Morceau de NkGuiWidgets.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ── DOCKING : arbre de nœuds (split/feuille) ────────────────────────────
		namespace {
			int32 DockNew(NkGuiContext &ctx, uint8 kind) noexcept {
				NkGuiDockNode n;
				n.kind = kind;
				ctx.dockNodes.PushBack(n);
				return static_cast<int32>(ctx.dockNodes.Size()) - 1;
			}

			void DockComputeRects(NkGuiContext &ctx, int32 ni, const NkRect &r) noexcept {
				if (ni < 0 || ni >= static_cast<int32>(ctx.dockNodes.Size()))
					return;
				ctx.dockNodes[ni].rect = r;
				if (ctx.dockNodes[ni].kind != 1)
					return;
				const bool green = ctx.dockNodes[ni].vertical;
				const float32 ratio = ctx.dockNodes[ni].ratio;
				const int32 c0 = ctx.dockNodes[ni].child0, c1 = ctx.dockNodes[ni].child1;
				const float32 sp = ctx.dockGap > 0.f ? ctx.dockGap : 4.f; // (01/10) îlots : écart réglable
				if (green) {
					const float32 w0 = (r.w - sp) * ratio;
					DockComputeRects(ctx, c0, {r.x, r.y, w0, r.h});
					DockComputeRects(ctx, c1, {r.x + w0 + sp, r.y, r.w - w0 - sp, r.h});
				} else {
					const float32 h0 = (r.h - sp) * ratio;
					DockComputeRects(ctx, c0, {r.x, r.y, r.w, h0});
					DockComputeRects(ctx, c1, {r.x, r.y + h0 + sp, r.w, r.h - h0 - sp});
				}
			}

			int32 DockLeafAt(NkGuiContext &ctx, int32 ni, NkVec2 p) noexcept {
				if (ni < 0)
					return -1;
				const NkGuiDockNode &n = ctx.dockNodes[ni];
				if (!NkGuiRectContains(n.rect, p))
					return -1;
				if (n.kind == 1) {
					const int32 a = DockLeafAt(ctx, n.child0, p);
					return a >= 0 ? a : DockLeafAt(ctx, n.child1, p);
				}

				return ni;
			}

			// (05/10) Contre-epreuves du banc des ilots de NKCode (NK_DOCK_MUTATION) :
			// « orphelins » = l'ancien repli (les noeuds sortis de l'arbre gardent genre,
			// fenetres et rectangle) ; « retard » = l'arbre ne se recalcule qu'a la
			// prochaine image (la suite de l'image voit l'ancienne disposition).
			int32 DockMutation() noexcept {
				static int32 sMut = -1;
				if (sMut < 0) {
					const char *v = getenv("NK_DOCK_MUTATION");
					sMut = !v ? 0 : (v[0] == 'o' ? 1 : (v[0] == 'r' ? 2 : 0));
				}

				return sMut;
			}

			// L'arbre principal se recalcule DANS LA MEME IMAGE qu'un changement de
			// disposition (repli, ancrage) : le reste de l'image -- fenetres, ilots,
			// rectangles de decoupe -- voit deja la nouvelle disposition.
			void DockRelayout(NkGuiContext &ctx) noexcept {
				if (DockMutation() != 0)
					return;
				if (ctx.dockSpaceRect.w > 0.f && ctx.dockRoot >= 0 &&
					ctx.dockRoot < static_cast<int32>(ctx.dockNodes.Size()))
					DockComputeRects(ctx, ctx.dockRoot, ctx.dockSpaceRect);
			}

			void DockCollapseLeaf(NkGuiContext &ctx, int32 leaf) noexcept {
				const int32 p = ctx.dockNodes[leaf].parent;
				if (p < 0)
					return; // racine vide : on la garde
				const int32 sib = (ctx.dockNodes[p].child0 == leaf) ? ctx.dockNodes[p].child1 : ctx.dockNodes[p].child0;
				const int32 savedParent = ctx.dockNodes[p].parent;
				ctx.dockNodes[p] = ctx.dockNodes[sib]; // p devient le frère
				ctx.dockNodes[p].parent = savedParent;
				if (ctx.dockNodes[p].kind == 1) {
					ctx.dockNodes[ctx.dockNodes[p].child0].parent = p;
					ctx.dockNodes[ctx.dockNodes[p].child1].parent = p;
				} else {
					for (int32 i = 0; i < ctx.dockNodes[p].winCount; ++i) {
						int32 wmi;
						NkGuiWindowMeta *wm = WinFind(ctx, ctx.dockNodes[p].windows[i], wmi);
						if (wm)
							wm->dockNode = p;
					}
				}

				// (05/10) LES ORPHELINS SE VIDENT : `sib` (copie dans p) et `leaf` ne sont
				// plus dans l'arbre, mais gardaient leur genre, leurs fenetres et leur
				// ANCIEN rectangle -- qui parcourait le tableau des noeuds (ilots de la
				// Synthese, pistes de defilement collees au bord) dessinait un ilot
				// perime. Et l'arbre se recalcule DANS LA MEME IMAGE que le repli :
				// la suite de l'image voit deja la nouvelle disposition.
				if (DockMutation() != 1) {
					ctx.dockNodes[sib] = NkGuiDockNode{};
					ctx.dockNodes[leaf] = NkGuiDockNode{};
				}

				DockRelayout(ctx);
			}

			// Détache `winId` de SA feuille actuelle (sans effet de bord de drag) : retire des
			// onglets, recale activeTab, collapse la feuille si vide. À appeler AVANT de ré-ancrer
			// ailleurs, SINON la fenêtre reste listée dans 2 feuilles → onglet fantôme + contenu
			// invisible (fond repeint sur 2 couches selon l'ordre de rendu).
			void DockDetachFromLeaf(NkGuiContext &ctx, NkGuiId winId) noexcept {
				int32 wmi;
				NkGuiWindowMeta *wm = WinFind(ctx, winId, wmi);
				if (!wm || wm->dockNode < 0)
					return;
				const int32 leaf = wm->dockNode;
				if (leaf >= static_cast<int32>(ctx.dockNodes.Size())) {
					wm->dockNode = -1;
					return;
				}

				NkGuiDockNode &L = ctx.dockNodes[leaf];
				int32 idx = -1;
				for (int32 i = 0; i < L.winCount; ++i)
					if (L.windows[i] == winId)
						idx = i;
				if (idx < 0) {
					wm->dockNode = -1;
					return;
				}

				for (int32 j = idx; j < L.winCount - 1; ++j)
					L.windows[j] = L.windows[j + 1];
				--L.winCount;
				if (L.activeTab >= L.winCount)
					L.activeTab = L.winCount > 0 ? L.winCount - 1 : 0;
				wm->dockNode = -1;
				wm->dockHost = NKGUI_ID_NONE;
				if (L.winCount == 0)
					DockCollapseLeaf(ctx, leaf);
			}

			void UndockWindow(NkGuiContext &ctx, NkGuiId winId) noexcept {
				int32 wmi;
				NkGuiWindowMeta *wm = WinFind(ctx, winId, wmi);
				if (!wm || wm->dockNode < 0)
					return;
				const int32 leaf = wm->dockNode;
				NkGuiDockNode &L = ctx.dockNodes[leaf];
				int32 idx = -1;
				for (int32 i = 0; i < L.winCount; ++i)
					if (L.windows[i] == winId)
						idx = i;
				if (idx < 0)
					return;
				for (int32 j = idx; j < L.winCount - 1; ++j)
					L.windows[j] = L.windows[j + 1];
				--L.winCount;
				if (L.activeTab >= L.winCount)
					L.activeTab = L.winCount > 0 ? L.winCount - 1 : 0;
				wm->dockNode = -1;
				wm->dockHost = NKGUI_ID_NONE; // redevient flottante
				wm->rect = {ctx.input.mousePos.x - 60.f, ctx.input.mousePos.y - 10.f, wm->floatRect.w, wm->floatRect.h};
				wm->zOrder = ++ctx.windowZTop;
				ctx.activeId = winId ^ 0x3333u; // continue en glissement flottant
				ctx.winDragOff = {60.f, 10.f};
				ctx.movingWindowId = winId;
				// TRANSFERT D'HÔTE : si on désancre la fenêtre qui EST l'hôte de son arbre, le
				// rôle d'hôte (hostRoot + hostRect) passe à une autre fenêtre encore dans l'arbre.
				// Sinon l'ancien hôte reste « hôte fantôme » (rend le chrome mais dockNode=-1 →
				// son contenu part en couche de fond, invisible). Cause du bug vidéo (Calque C).
				if (wm->hostRoot >= 0) {
					const int32 oldRoot = wm->hostRoot;
					const NkRect hrect = wm->hostRect;
					wm->hostRoot = -1; // l'ancien hôte flotte désormais
					int32 hi = -1;
					for (uint32 k = 0; k < ctx.windowMeta.Size(); ++k) {
						const NkGuiWindowMeta &w2 = ctx.windowMeta[k];
						if (w2.id != winId && w2.dockNode >= 0 && DockRootOf(ctx, w2.dockNode) == oldRoot) {
							hi = static_cast<int32>(k);
							break;
						}
					}

					if (hi >= 0) {
						const NkGuiId heir = ctx.windowMeta[hi].id;
						ctx.windowMeta[hi].hostRoot = oldRoot; // le nouvel hôte porte le chrome
						ctx.windowMeta[hi].hostRect = hrect;
						for (uint32 k = 0; k < ctx.windowMeta.Size(); ++k) { // réaffecte dockHost de l'arbre
							NkGuiWindowMeta &w2 = ctx.windowMeta[k];
							if (w2.dockNode >= 0 && DockRootOf(ctx, w2.dockNode) == oldRoot)
								w2.dockHost =
									(w2.id == heir) ? NKGUI_ID_NONE : heir; // l'hôte lui-même n'a pas de dockHost
						}
					}
				}

				if (L.winCount == 0)
					DockCollapseLeaf(ctx, leaf);
			}

			void DockWindow(NkGuiContext &ctx, NkGuiId winId, int32 leaf, int32 zone) noexcept {
				int32 wmi;
				NkGuiWindowMeta *wm = WinFind(ctx, winId, wmi);
				if (!wm)
					return;
				// Déjà ancrée AILLEURS ? On la retire d'abord de son ancienne feuille (sinon
				// double appartenance → onglet fantôme + contenu invisible). DockNodes ne
				// réalloue pas ici → l'index `leaf` cible reste valide.
				if (wm->dockNode >= 0 && wm->dockNode != leaf) {
					DockDetachFromLeaf(ctx, winId);
					wm = WinFind(ctx, winId, wmi);
					if (!wm)
						return;
				}

				wm->floatRect = wm->rect;
				wm->dockHost = NKGUI_ID_NONE; // central par défaut ; DockWindowIntoHost le repositionne après
				if (ctx.dockNodes[leaf].winCount == 0)
					zone = 0; // feuille vide → onglet
				if (zone == 0) {
					NkGuiDockNode &L = ctx.dockNodes[leaf];
					L.kind = 2;

					if (L.winCount < 8) {
						L.windows[L.winCount++] = winId;
						L.activeTab = L.winCount - 1;
					}

					wm->dockNode = leaf;
					wm->dockActiveTab = true;
					return;
				}

				const NkGuiDockNode old = ctx.dockNodes[leaf]; // contenu existant
				const int32 keep = DockNew(ctx, 2);
				const int32 fresh = DockNew(ctx, 2); // (PushBack → ré-accès par index)
				ctx.dockNodes[keep] = old;
				ctx.dockNodes[keep].kind = 2;
				ctx.dockNodes[keep].parent = leaf;
				NkGuiDockNode f;
				f.kind = 2;
				f.parent = leaf;
				f.windows[0] = winId;
				f.winCount = 1;
				f.activeTab = 0;
				ctx.dockNodes[fresh] = f;

				for (int32 i = 0; i < ctx.dockNodes[keep].winCount; ++i) {
					int32 ki;
					NkGuiWindowMeta *kw = WinFind(ctx, ctx.dockNodes[keep].windows[i], ki);
					if (kw)
						kw->dockNode = keep;
				}

				wm = WinFind(ctx, winId, wmi);
				if (wm) {
					wm->dockNode = fresh;
					wm->dockActiveTab = true;
				}

				NkGuiDockNode &S = ctx.dockNodes[leaf];
				S.kind = 1;
				S.winCount = 0;
				S.vertical = (zone == 1 || zone == 2);
				const bool firstIsNew = (zone == 1 || zone == 3); // gauche/haut → nouvelle feuille en 1er
				S.child0 = firstIsNew ? fresh : keep;
				S.child1 = firstIsNew ? keep : fresh;
				S.ratio = 0.5f;
				DockRelayout(ctx); // (05/10) la nouvelle feuille a son rectangle des cette image
			}

			// #3 : ancre `winId` dans la fenêtre flottante `hostId` → `hostId` devient un
			// HÔTE de dock (onglets/splits flottants). Crée l'hôte (feuille [host]) au besoin.
			void DockWindowIntoHost(NkGuiContext &ctx, NkGuiId hostId, NkGuiId winId, int32 zone) noexcept {
				if (hostId == winId)
					return;
				int32 hmi;
				NkGuiWindowMeta *H = WinFind(ctx, hostId, hmi);
				int32 peer;
				NkGuiWindowMeta *A = WinFind(ctx, winId, peer);
				if (!H || !A)
					return;
				if (H->hostRoot < 0) { // crée l'hôte (feuille = [host])
					const int32 leaf = DockNew(ctx, 2);
					H = WinFind(ctx, hostId, hmi); // (PushBack → ré-accès)
					NkGuiDockNode &L = ctx.dockNodes[leaf];
					L.kind = 2;
					L.parent = -1;
					L.windows[0] = hostId;
					L.winCount = 1;
					L.activeTab = 0;
					H->hostRoot = leaf;
					H->dockNode = leaf;
					H->dockActiveTab = true;
					H->dockHost = NKGUI_ID_NONE;
					H->hostRect = H->rect;
				}

				DockWindow(ctx, winId, H->dockNode, zone); // onglet (0) ou split dans l'arbre de l'hôte
				int32 ai;
				NkGuiWindowMeta *A2 = WinFind(ctx, winId, ai);
				if (A2)
					A2->dockHost = hostId; // marque : ancrée dans cet hôte flottant
			}

			// Split GLOBAL : enveloppe TOUT l'arbre dans un nouveau split, la fenêtre
			// occupant une bande pleine hauteur/largeur d'un côté du DockSpace. side 1G,2D,3H,4B.
			void DockWindowRootEdge(NkGuiContext &ctx, NkGuiId winId, int32 side, int32 *rootRef) noexcept {
				if (!rootRef || *rootRef < 0)
					return;
				int32 mid;
				NkGuiWindowMeta *wm = WinFind(ctx, winId, mid);
				if (!wm)
					return;
				wm->floatRect = wm->rect;
				const int32 oldRoot = *rootRef;
				const int32 fresh = DockNew(ctx, 2);
				const int32 split = DockNew(ctx, 1); // (PushBack → ré-accès par index)
				NkGuiDockNode f;
				f.kind = 2;
				f.parent = split;
				f.windows[0] = winId;
				f.winCount = 1;
				f.activeTab = 0;
				ctx.dockNodes[fresh] = f;
				ctx.dockNodes[oldRoot].parent = split;
				NkGuiDockNode &S = ctx.dockNodes[split];
				S.kind = 1;
				S.parent = -1;
				S.winCount = 0;
				S.vertical = (side == 1 || side == 2);
				const bool firstIsNew = (side == 1 || side == 3);
				S.child0 = firstIsNew ? fresh : oldRoot;
				S.child1 = firstIsNew ? oldRoot : fresh;
				S.ratio = firstIsNew ? 0.25f : 0.75f; // la bande ≈ 1/4
				*rootRef = split;
				wm = WinFind(ctx, winId, mid);
				if (wm) {
					wm->dockNode = fresh;
					wm->dockActiveTab = true;
				}
			}

			void DockRenderNode(NkGuiContext &ctx, int32 ni) noexcept {
				if (ni < 0)
					return;
				const NkGuiDockNode node = ctx.dockNodes[ni]; // copie (sécurité)
				if (node.kind == 2) {
					const NkRect r = node.rect;
					// Masque la barre d'onglets d'un nœud à 1 seul panneau UNIQUEMENT si sa
					// fenêtre est marquée (l'éditeur central : il a ses onglets de fichiers).
					// Terminal/Sortie/sidebars gardent leur barre même seuls (façon VSCode).
					bool hideBar = false;
					if (ctx.dockHideSingleTab && node.winCount == 1) {
						int32 hmi;
						NkGuiWindowMeta *hw = WinFind(ctx, node.windows[0], hmi);
						hideBar = hw && hw->hideSingleTab;
					}

					const float32 th = hideBar ? 0.f : ctx.ItemHeight();
					if (node.winCount == 0) {
						ctx.DL().AddRectFilled(r, ctx.theme.bgPrimary, 0.f);
						ctx.DL().AddRect(r, ctx.theme.border, 1.f);
						return;
					}

					int32 active = node.activeTab;
					if (active >= node.winCount)
						active = node.winCount - 1;
					if (th > 0.f) {
						ctx.DL().AddRectFilled({r.x, r.y, r.w, th}, ctx.theme.tabBar, 0.f); // fond barre (≠ onglets)
						// Réserve à DROITE : bouton « + » (si activé) + « ▾ » overflow (si débordement).
						const float32 addW = ctx.dockTabAddButton ? th : 0.f;
						float32 totalTabW = 4.f;

						for (int32 i = 0; i < node.winCount; ++i) {
							int32 wmi;
							NkGuiWindowMeta *wm = WinFind(ctx, node.windows[i], wmi);
							totalTabW += ((ctx.font && ctx.font->Valid()) ? ctx.font->MeasureWidth(wm ? wm->title : "?")
																		  : 40.f) +
										 22.f + ((wm && wm->closableTab) ? th : 0.f); // (08/11) + la place de la croix
						}

						const bool overflow = (totalTabW > r.w - addW);
						const float32 availW = r.w - addW - (overflow ? th : 0.f);
						ctx.DL().PushClipRect({r.x, r.y, availW, th}, true); // onglets clippés (réserve à droite)
						int32 draggedIdx = -1, targetIdx = -1;
						float32 tx = r.x + 2.f;

						for (int32 i = 0; i < node.winCount; ++i) {
							int32 wmi;
							NkGuiWindowMeta *wm = WinFind(ctx, node.windows[i], wmi);
							const char *title = wm ? wm->title : "?";
							// (08/11) LA CROIX D'ONGLET (opt-in : DockWindowClosableTab). Rodolf, NKCode 1.5.8 : « je
							// ne vois pas comment fermer l'onglet mobile ». Sa place est reservee a droite du titre,
							// que la croix soit dessinee ou non (rien ne bouge au survol) ; le corps de l'onglet et la
							// croix sont deux boutons DISJOINTS.
							const float32 cw = (wm && wm->closableTab) ? th : 0.f;
							const float32 tw =
								((ctx.font && ctx.font->Valid()) ? ctx.font->MeasureWidth(title) : 40.f) + 22.f + cw;
							const NkRect tab = {tx, r.y, tw, th};
							const NkGuiId tid = node.windows[i] ^ 0xDA8u;
							bool hov = false, hd = false;
							const bool clicked =
								ctx.ButtonBehavior(tid, {tab.x, tab.y, tab.w - cw, tab.h},
												   NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &hd);
							bool crossHov = false, crossClick = false;
							NkRect crossR = {0.f, 0.f, 0.f, 0.f};

							if (cw > 0.f) {
								crossR = {tab.x + tab.w - cw + 1.f, r.y + 4.f, cw - 6.f, th - 8.f};
								bool cd = false;
								crossClick = ctx.ButtonBehavior(node.windows[i] ^ 0xC105Eu, crossR,
																NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
																&crossHov, &cd);
							}

							const bool isActive = (i == active);
							const bool hover = hov || crossHov;
							ctx.DL().AddRectFilled(
								tab, isActive ? ctx.theme.tabActive : (hover ? ctx.theme.tabHover : ctx.theme.tab),
								0.f);
							if (cw > 0.f &&
								(isActive || hover)) { // l'onglet actif, et les autres au survol (facon VS Code)
								if (crossHov)
									ctx.DL().AddRectFilled(crossR, ctx.theme.border, 3.f);
								const float32 cx = crossR.x + crossR.w * 0.5f, cy = crossR.y + crossR.h * 0.5f,
											  a = 3.5f;
								const NkColor cc = crossHov ? ctx.theme.text : ctx.theme.textDisabled;
								ctx.DL().AddLine({cx - a, cy - a}, {cx + a, cy + a}, cc, 1.4f);
								ctx.DL().AddLine({cx - a, cy + a}, {cx + a, cy - a}, cc, 1.4f);
								wm->tabCloseRect = crossR;
								wm->tabCloseSeen = true;
							}

							if (crossClick)
								ctx.dockTabCloseWin = node.windows[i];
							if (isActive)
								ctx.DL().AddRectFilled({tab.x, r.y + th - 2.f, tab.w, 2.f}, ctx.theme.accent);
							// Séparateur vertical entre onglets (distingue les en-têtes adjacents).
							if (i < node.winCount - 1)
								ctx.DL().AddRectFilled({tab.x + tw - 1.f, r.y + 4.f, 1.f, th - 8.f}, ctx.theme.border);
							if (ctx.font && ctx.font->Valid())
								ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(),
												 {tab.x + 6.f, CenteredBaseline(ctx, tab)}, title, ctx.theme.text,
												 tw - 10.f - cw);
							if (clicked)
								ctx.dockNodes[ni].activeTab = i;
							// Onglet tenu : tiré vers le BAS = désancre ; sinon = réordonne (horizontal).
							if (ctx.activeId == tid) {
								if (ctx.input.mousePos.y > r.y + th + 22.f) {
									ctx.DL().PopClipRect();
									UndockWindow(ctx, node.windows[i]);
									return;
								}

								draggedIdx = i;
							}

							if (ctx.input.mousePos.x >= tab.x && ctx.input.mousePos.x < tab.x + tw &&
								ctx.input.mousePos.y >= r.y && ctx.input.mousePos.y < r.y + th)
								targetIdx = i;
							tx += tw;
						}

						ctx.DL().PopClipRect();
						if (draggedIdx >= 0 && targetIdx >= 0 && targetIdx != draggedIdx) { // réordonne en direct
							NkGuiDockNode &L = ctx.dockNodes[ni];
							const NkGuiId moved = L.windows[draggedIdx];
							if (targetIdx > draggedIdx)
								for (int32 j = draggedIdx; j < targetIdx; ++j)
									L.windows[j] = L.windows[j + 1];
							else
								for (int32 j = draggedIdx; j > targetIdx; --j)
									L.windows[j] = L.windows[j - 1];
							L.windows[targetIdx] = moved;
							L.activeTab = targetIdx;
						}

						// « ▾ » overflow : ouvre un popup listant TOUS les onglets (dont les cachés).
						if (overflow) {
							const NkRect ovR = {r.x + availW, r.y, th, th};
							const NkGuiId ovId = static_cast<NkGuiId>(0x0FF00000u) + static_cast<NkGuiId>(ni);
							bool oh = false, od = false;

							if (ctx.ButtonBehavior(ovId, ovR, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &oh,
												   &od)) {
								ctx.dockOverflowNode = ni;
								ctx.dockOverflowPopup = ovId ^ 0x9999u;
								ctx.dockOverflowPos = {ovR.x - 150.f + th, ovR.y + th};
								ctx.OpenPopupAt(ctx.dockOverflowPopup, ctx.dockOverflowPos);
							}

							ctx.DL().AddRectFilled(ovR, oh ? ctx.theme.tabHover : ctx.theme.tabBar, 0.f);
							const float32 cx = ovR.x + th * 0.5f, cy = ovR.y + th * 0.5f, a = 4.f;
							ctx.DL().AddTriangleFilled({cx - a, cy - a * 0.5f}, {cx + a, cy - a * 0.5f},
													   {cx, cy + a * 0.7f}, ctx.theme.text);
						}

						// « + » : ajoute un onglet (opt-in via ctx.dockTabAddButton).
						if (ctx.dockTabAddButton) {
							const NkRect addR = {r.x + r.w - addW, r.y, addW, th};
							const NkGuiId addId = static_cast<NkGuiId>(0x0ADD0000u) + static_cast<NkGuiId>(ni);
							bool ah = false, ad = false;
							if (ctx.ButtonBehavior(addId, addR, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
												   &ah, &ad))
								ctx.dockTabAddNode = ni;
							ctx.DL().AddRectFilled(addR, ah ? ctx.theme.tabHover : ctx.theme.tabBar, 0.f);
							const float32 cx = addR.x + addW * 0.5f, cy = addR.y + th * 0.5f, a = 5.f;
							ctx.DL().AddRectFilled({cx - a, cy - 1.f, 2.f * a, 2.f}, ctx.theme.text);
							ctx.DL().AddRectFilled({cx - 1.f, cy - a, 2.f, 2.f * a}, ctx.theme.text);
						}

						// Hook : actions du panneau actif sur la barre d'onglets (à droite).
						if (ctx.dockHeaderFn)
							ctx.dockHeaderFn(ctx, {r.x, r.y, r.w, th}, node.windows[active], ctx.dockHeaderUser);
					} // fin barre d'onglets (masquee si th == 0 -> 1 seul panneau)

					const NkRect content = {r.x, r.y + th, r.w, r.h - th};
					ctx.DL().AddRectFilled(content, ctx.theme.panel, 0.f);
					ctx.DL().AddRect(r, ctx.theme.border, 1.f);

					for (int32 i = 0; i < node.winCount; ++i) {
						int32 wmi;
						NkGuiWindowMeta *wm = WinFind(ctx, node.windows[i], wmi);
						// dockDL = la draw-list où l'on vient de peindre le FOND : le contenu de
						// l'onglet DOIT s'y dessiner (sinon fond et texte divergent de couche).
						if (wm) {
							wm->dockNode = ni;
							wm->dockActiveTab = (i == active);
							wm->dockRect = content;
							wm->dockDL = ctx.curWindow;
						}
					}
				} else if (node.kind == 1) {
					DockRenderNode(ctx, node.child0);
					DockRenderNode(ctx, node.child1);
					const NkRect c0 = ctx.dockNodes[node.child0].rect;
					const NkGuiId sid = static_cast<NkGuiId>(0x5D000000u) + static_cast<NkGuiId>(ni);
					// La largeur VISUELLE vient de `NkGuiSplitterWidth` : elle
					// etait ecrite ici, et la poignee des tiroirs ancres en
					// avait une AUTRE (1 px). Un seul nombre desormais.
					const float32 sw = NkGuiSplitterWidth();
					// (01/10) îlots : le trait est CENTRÉ dans l'écart, et la poignée le
					// couvre en entier ; avec l'écart historique (4 px) rien ne bouge.
					const float32 gap = ctx.dockGap > 0.f ? ctx.dockGap : 4.f;
					const float32 dec = gap > 4.f ? (gap - sw) * 0.5f : 0.f;
					const float32 deb = gap > 4.f ? (gap - sw) * 0.5f : 0.f;
					NkRect sbVis, sbHit; // zone de PRÉHENSION élargie (facile à attraper)
					if (node.vertical) {
						sbVis = {c0.x + c0.w + dec, node.rect.y, sw, node.rect.h};
						sbHit = {c0.x + c0.w - 3.f, node.rect.y, sw + 6.f + 2.f * deb, node.rect.h};
					} else {
						sbVis = {node.rect.x, c0.y + c0.h + dec, node.rect.w, sw};
						sbHit = {node.rect.x, c0.y + c0.h - 3.f, node.rect.w, sw + 6.f + 2.f * deb};
					}

					bool hov = false, hd = false;
					ctx.ButtonBehavior(sid, sbHit, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &hd);
					const bool act = (ctx.activeId == sid);
					if (hov || act)
						ctx.wantCursor =
							node.vertical ? NkGuiCursor::NK_GuiCursor_Resize_Ew : NkGuiCursor::NK_GuiCursor_Resize_Ns;
					// ═══════════════════════════════════════════════════════
					//  🔴 LE SEPARATEUR CONSOMME L'APPUI QU'IL PREND
					// ═══════════════════════════════════════════════════════
					//  Rodolf, 28/09 : « en general les separateurs laissent
					//  traverser les evenements, pourtant ils ne devraient pas ».
					//
					//  `ButtonBehavior` pose bien `activeId` : ce qui suffit aux
					//  WIDGETS NKGui, qui le consultent. Mais la TOILE, elle, lit
					//  l'entree BRUTE (`ctx.input.mouseClicked[0]`) : elle ne sait
					//  rien d'`activeId`. Tirer un separateur au-dessus d'elle
					//  deselectionnait donc au passage.
					//
					//  ⚠️ C'EST EXACTEMENT LE GESTE QUE `PoigneesTiroirs` FAIT
					//     DEJA pour les tiroirs (« l'appui est a la poignee, pas a
					//     la toile », 21/09). Le separateur du dock, lui, ne l'avait
					//     jamais fait : deux poignees, deux comportements.
					//
					//  ⚠️ SURVOL COMPRIS, PAS SEULEMENT PENDANT LE GLISSER : le
					//     tout PREMIER appui est celui qui arme le glisser. Ne
					//     consommer que `act` laisserait passer celui-la : c'est-a-
					//     dire precisement le clic qui deselectionne.
					if (hov || act)
						ctx.input.mouseClicked[0] = false;
					if (act) { // glisser → redimensionne les 2 zones (chacune dans sa part)
						if (node.vertical) {
							// Split HORIZONTAL (panneaux latéraux) : largeur MINIMALE en pixels pour que
							// les deux côtés restent utilisables (combos/onglets lisibles). Sinon un
							// panneau latéral pouvait être réduit à ~80 px. 380px était TROP genereux
							// (empêchait de rétrécir l'Explorateur/l'IA à une largeur raisonnable,
							// retour Rihen) : 220px suffit à garder les combos/onglets lisibles.
							const float32 minPx = 220.f;
							float32 minR = node.rect.w > 1.f ? minPx / node.rect.w : 0.08f;
							if (minR > 0.45f)
								minR = 0.45f; // garde-fou petits écrans
							const float32 ratio = (ctx.input.mousePos.x - node.rect.x) / node.rect.w;
							ctx.dockNodes[ni].ratio = math::NkClamp(ratio, minR, 1.f - minR);
						} else {
							const float32 ratio = (ctx.input.mousePos.y - node.rect.y) / node.rect.h;
							ctx.dockNodes[ni].ratio = math::NkClamp(ratio, 0.08f, 0.92f);
						}
					}

					if (hov || act || ctx.dockSeparatorVisible)
						ctx.DL().AddRectFilled(sbVis, (hov || act) ? ctx.theme.accent : ctx.theme.border, 0.f);
				}
			}

			// Boussole + DROP sur un arbre de dock (central OU hôte). `rootRef` = variable
			// racine (MAJ au split global) ; `hostId` = hôte flottant (NONE = central → pose dockHost).
			void DockDragTargets(NkGuiContext &ctx, int32 *rootRef, const NkRect &rect, NkGuiId hostId) noexcept {
				if (ctx.movingWindowId == NKGUI_ID_NONE || ctx.movingWindowId == hostId)
					return;
				if (!rootRef || *rootRef < 0 || !NkGuiRectContains(rect, ctx.input.mousePos))
					return;
				const NkVec2 mouse = ctx.input.mousePos;
				const float32 ps = 26.f, th = ctx.ItemHeight();
				const NkColor pillBg{58, 64, 80, 235}, band{96, 165, 250, 80};
				const int32 leaf = DockLeafAt(ctx, *rootRef, mouse);
				int32 zone = -1, edge = -1;
				const bool overTabBar = (leaf >= 0 && ctx.dockNodes[leaf].winCount > 0 &&
										 NkGuiRectContains({ctx.dockNodes[leaf].rect.x, ctx.dockNodes[leaf].rect.y,
															ctx.dockNodes[leaf].rect.w, th},
														   mouse));
				if (overTabBar) { // (1) barre d'onglets → onglet
					const NkRect lr = ctx.dockNodes[leaf].rect;
					ctx.dlOverlay.AddRectFilled({lr.x, lr.y, lr.w, th}, NkColor{96, 165, 250, 110}, 0.f);
					ctx.dlOverlay.AddRect({lr.x, lr.y, lr.w, th}, ctx.theme.accent, 2.f);
					zone = 0;
				} else {
					const float32 em = 32.f; // (2) bord = split global (ligne)
					const float32 dL = mouse.x - rect.x, dR = rect.x + rect.w - mouse.x;
					const float32 dT = mouse.y - rect.y, dB = rect.y + rect.h - mouse.y;
					float32 mn = em;

					if (dL < mn) {
						mn = dL;
						edge = 1;
					}

					if (dR < mn) {
						mn = dR;
						edge = 2;
					}

					if (dT < mn) {
						mn = dT;
						edge = 3;
					}

					if (dB < mn) {
						mn = dB;
						edge = 4;
					}

					if (edge >= 1) {
						NkRect prev = rect, bar;
						const float32 bw = 6.f;

						if (edge == 1) {
							prev.w *= 0.25f;
							bar = {rect.x, rect.y, bw, rect.h};
						} else if (edge == 2) {
							prev.x += rect.w * 0.75f;
							prev.w *= 0.25f;
							bar = {rect.x + rect.w - bw, rect.y, bw, rect.h};
						} else if (edge == 3) {
							prev.h *= 0.25f;
							bar = {rect.x, rect.y, rect.w, bw};
						} else {
							prev.y += rect.h * 0.75f;
							prev.h *= 0.25f;
							bar = {rect.x, rect.y + rect.h - bw, rect.w, bw};
						}

						ctx.dlOverlay.AddRectFilled(prev, band, 0.f);
						ctx.dlOverlay.AddRect(prev, ctx.theme.accent, 2.f);
						if (!StyleDrawDockTarget(ctx, bar, true, 5))
							ctx.dlOverlay.AddRectFilled(bar, ctx.theme.accent, 0.f);
					} else if (leaf >= 0) { // (3) boussole de feuille (cluster centré)
						const NkRect lr = ctx.dockNodes[leaf].rect;
						const NkRect ct = {lr.x, lr.y + th, lr.w, lr.h - th};
						const NkVec2 c = {ct.x + ct.w * 0.5f, ct.y + ct.h * 0.5f};
						const float32 g = 34.f;
						const NkVec2 pos[5] = {c, {c.x - g, c.y}, {c.x + g, c.y}, {c.x, c.y - g}, {c.x, c.y + g}};

						for (int32 d = 0; d < 5; ++d) {
							const NkRect pr = {pos[d].x - ps * 0.5f, pos[d].y - ps * 0.5f, ps, ps};
							if (NkGuiRectContains(pr, mouse))
								zone = d;
						}

						if (zone >= 0) {
							NkRect prev = lr;
							if (zone == 1)
								prev.w *= 0.5f;
							else if (zone == 2) {
								prev.x += lr.w * 0.5f;
								prev.w *= 0.5f;
							} else if (zone == 3)
								prev.h *= 0.5f;
							else if (zone == 4) {
								prev.y += lr.h * 0.5f;
								prev.h *= 0.5f;
							}

							ctx.dlOverlay.AddRectFilled(prev, band, 0.f);
							ctx.dlOverlay.AddRect(prev, ctx.theme.accent, 2.f);
						}

						for (int32 d = 0; d < 5; ++d) {
							const NkRect pr = {pos[d].x - ps * 0.5f, pos[d].y - ps * 0.5f, ps, ps};
							const bool on = (zone == d);
							if (StyleDrawDockTarget(ctx, pr, on, d))
								continue;
							ctx.dlOverlay.AddRectFilled(pr, on ? ctx.theme.accent : pillBg, 4.f);
							ctx.dlOverlay.AddRect(pr, ctx.theme.border, 1.f, 4.f);
							const NkColor ic = on ? NkColor{20, 24, 30, 255} : ctx.theme.text;
							const float32 cx = pos[d].x, cy = pos[d].y, a = 5.f;
							if (d == 0)
								ctx.dlOverlay.AddRectFilled({cx - a, cy - a, 2.f * a, 2.f * a}, ic, 1.f);
							else if (d == 1)
								ctx.dlOverlay.AddTriangleFilled({cx - a, cy}, {cx + a * 0.5f, cy - a},
																{cx + a * 0.5f, cy + a}, ic);
							else if (d == 2)
								ctx.dlOverlay.AddTriangleFilled({cx + a, cy}, {cx - a * 0.5f, cy - a},
																{cx - a * 0.5f, cy + a}, ic);
							else if (d == 3)
								ctx.dlOverlay.AddTriangleFilled({cx, cy - a}, {cx - a, cy + a * 0.5f},
																{cx + a, cy + a * 0.5f}, ic);
							else
								ctx.dlOverlay.AddTriangleFilled({cx, cy + a}, {cx - a, cy - a * 0.5f},
																{cx + a, cy - a * 0.5f}, ic);
						}
					}
				}

				ctx.dockTargetNode = leaf;
				ctx.dockTargetZone = (edge >= 1 ? edge : zone);

				if (ctx.input.mouseReleased[0]) {
					NkGuiId dropped = ctx.movingWindowId;
					if (edge >= 1)
						DockWindowRootEdge(ctx, dropped, edge, rootRef);
					else if (leaf >= 0 && zone >= 0)
						DockWindow(ctx, dropped, leaf, zone);
					else
						dropped = NKGUI_ID_NONE;
					if (dropped != NKGUI_ID_NONE) {
						if (hostId != NKGUI_ID_NONE) {
							int32 di;
							NkGuiWindowMeta *dm = WinFind(ctx, dropped, di);
							if (dm)
								dm->dockHost = hostId;
						}

						DockComputeRects(ctx, *rootRef, rect);
						ctx.activeId = NKGUI_ID_NONE;
					}

					ctx.movingWindowId = NKGUI_ID_NONE;
					ctx.dockTargetNode = -1;
				}
			}
		} // namespace

		void DockSpace(NkGuiContext &ctx, const char *idStr, const NkRect &rect) noexcept {
			ctx.dockSpaceId = ctx.GetId(idStr);
			ctx.dockSpaceRect = rect;

			if (ctx.dockRoot < 0) {
				NkGuiDockNode n;
				n.kind = 2;
				ctx.dockNodes.PushBack(n);
				ctx.dockRoot = static_cast<int32>(ctx.dockNodes.Size()) - 1;
			}

			ctx.dockTabAddNode = -1; // (re)posé par un clic « + » cette frame
			DockComputeRects(ctx, ctx.dockRoot, rect);
			ctx.DL().AddRectFilled(rect, ctx.dockBackground.a ? ctx.dockBackground : ctx.theme.bgPrimary, 0.f);
			DockRenderNode(ctx, ctx.dockRoot);

			// Popup OVERFLOW : liste des onglets de la feuille (clic = active l'onglet).
			if (ctx.dockOverflowNode >= 0 && ctx.dockOverflowNode < static_cast<int32>(ctx.dockNodes.Size()) &&
				ctx.IsPopupOpen(ctx.dockOverflowPopup)) {
				const NkGuiDockNode &nd = ctx.dockNodes[ctx.dockOverflowNode];
				const float32 ih = ctx.ItemHeight();
				const NkRect pr = {ctx.dockOverflowPos.x, ctx.dockOverflowPos.y, 160.f,
								   nd.winCount * (ih + 2.f) + 12.f};
				if (BeginPopupLevel(ctx, ctx.dockOverflowPopup, 0, pr, {pr.x, pr.y - ih, pr.w, ih})) {
					for (int32 i = 0; i < nd.winCount; ++i) {
						int32 wmi;
						NkGuiWindowMeta *wm = WinFind(ctx, nd.windows[i], wmi);

						if (Selectable(ctx, wm ? wm->title : "?", i == nd.activeTab)) {
							ctx.dockNodes[ctx.dockOverflowNode].activeTab = i;
							ctx.ClosePopup();
						}
					}

					EndPopup(ctx);
				}
			}

			// Boussole + drop sur l'arbre central (centre/4 splits/onglet/bord) : partagé.
			DockDragTargets(ctx, &ctx.dockRoot, rect, NKGUI_ID_NONE);
		}

		void DockBuilderDock(NkGuiContext &ctx, const char *windowTitle, int32 zone) noexcept {
			const NkGuiId wid = ctx.GetId(windowTitle);
			if (ctx.dockRoot < 0) {
				NkGuiDockNode n;
				n.kind = 2;
				ctx.dockNodes.PushBack(n);
				ctx.dockRoot = static_cast<int32>(ctx.dockNodes.Size()) - 1;
			}

			int32 mid;
			NkGuiWindowMeta *m = WinFind(ctx, wid, mid);

			if (!m) {
				NkGuiWindowMeta nm;
				nm.id = wid;
				ctx.windowMeta.PushBack(nm);
				mid = static_cast<int32>(ctx.windowMeta.Size()) - 1;
				m = &ctx.windowMeta[mid];
			}

			if (m->dockNode >= 0)
				return; // déjà ancrée

			const bool rootEmpty = (ctx.dockNodes[ctx.dockRoot].kind == 2 && ctx.dockNodes[ctx.dockRoot].winCount == 0);
			if (zone == 0 || rootEmpty) { // onglet : descend vers une feuille
				int32 leaf = ctx.dockRoot;
				while (ctx.dockNodes[leaf].kind == 1)
					leaf = ctx.dockNodes[leaf].child0;
				DockWindow(ctx, wid, leaf, zone);
				return;
			}

			// Bord EXTERNE : on enveloppe TOUTE la racine -> le panneau occupe le bord
			// entier (pleine largeur en haut/bas, pleine hauteur à gauche/droite).
			const int32 panel = DockNew(ctx, 2); // (PushBack peut réallouer)
			const int32 split = DockNew(ctx, 1); // -> accès par index ensuite
			const int32 oldRoot = ctx.dockRoot;
			{
				NkGuiDockNode &P = ctx.dockNodes[panel];
				P.kind = 2;
				P.windows[0] = wid;
				P.winCount = 1;
				P.activeTab = 0;
				P.parent = split;
			}

			{
				NkGuiDockNode &S = ctx.dockNodes[split];
				S.kind = 1;
				S.vertical = (zone == 1 || zone == 2);			  // gauche/droite = split vertical
				const bool firstIsNew = (zone == 1 || zone == 3); // gauche/haut -> panneau en 1er
				S.child0 = firstIsNew ? panel : oldRoot;
				S.child1 = firstIsNew ? oldRoot : panel;
				S.ratio = firstIsNew ? 0.22f : 0.78f; // le panneau de bord ≈ 22%
				S.parent = -1;
			}

			ctx.dockNodes[oldRoot].parent = split;
			ctx.dockRoot = split;
			int32 mid2;
			NkGuiWindowMeta *wm = WinFind(ctx, wid, mid2);

			if (wm) {
				wm->dockNode = panel;
				wm->dockActiveTab = true;
			}

			DockRelayout(ctx); // (05/10) le panneau de bord a son rectangle des cette image
		}

		// Ancre `windowTitle` en ONGLET dans le nœud qui contient `targetTitle`
		// (même barre d'onglets). Si la cible n'est pas encore ancrée, repli sur un
		// dock bas. Sert à regrouper Terminal + Sortie sur une seule barre.
		void DockBuilderDockTab(NkGuiContext &ctx, const char *windowTitle, const char *targetTitle) noexcept {
			const NkGuiId wid = ctx.GetId(windowTitle);
			int32 mid;
			NkGuiWindowMeta *m = WinFind(ctx, wid, mid);

			if (!m) {
				NkGuiWindowMeta nm;
				nm.id = wid;
				ctx.windowMeta.PushBack(nm);
				mid = static_cast<int32>(ctx.windowMeta.Size()) - 1;
				m = &ctx.windowMeta[mid];
			}

			if (m->dockNode >= 0)
				return; // déjà ancrée
			const NkGuiId tid = ctx.GetId(targetTitle);
			int32 ti;
			NkGuiWindowMeta *t = WinFind(ctx, tid, ti);

			if (t && t->dockNode >= 0) {
				DockWindow(ctx, wid, t->dockNode, 0);
				return;
			} // onglet dans la cible

			DockBuilderDock(ctx, windowTitle, 4); // cible non ancrée -> dock bas
		}

		void DockBuilderDockSplit(NkGuiContext &ctx, const char *windowTitle, const char *targetTitle,
								  int32 zone) noexcept {
			// ⚠️ MÊME PRÉAMBULE QUE `DockBuilderDockTab`, ET C'EST VOULU : une
			//    fenêtre doit exister dans `windowMeta` avant d'être ancrée, sinon
			//    `DockWindow` sort sans rien faire et le panneau n'apparaît jamais.
			const NkGuiId wid = ctx.GetId(windowTitle);
			int32 mid;
			NkGuiWindowMeta *m = WinFind(ctx, wid, mid);

			if (!m) {
				NkGuiWindowMeta nm;
				nm.id = wid;
				ctx.windowMeta.PushBack(nm);
				mid = static_cast<int32>(ctx.windowMeta.Size()) - 1;
				m = &ctx.windowMeta[mid];
			}

			if (m->dockNode >= 0)
				return; // déjà ancrée : on ne déplace pas ce que l'utilisateur a rangé
			const NkGuiId tid = ctx.GetId(targetTitle);
			int32 ti;
			NkGuiWindowMeta *t = WinFind(ctx, tid, ti);

			if (t && t->dockNode >= 0) {
				DockWindow(ctx, wid, t->dockNode, zone);
				return;
			}

			// Cible non ancrée : mieux vaut un panneau mal placé qu'un panneau absent.
			DockBuilderDock(ctx, windowTitle, zone);
		}

		bool DockFocusWindow(NkGuiContext &ctx, const char *windowTitle) noexcept {
			const NkGuiId wid = ctx.GetId(windowTitle);
			int32 mid;
			NkGuiWindowMeta *m = WinFind(ctx, wid, mid);
			if (!m || m->dockNode < 0 || m->dockNode >= static_cast<int32>(ctx.dockNodes.Size()))
				return false;
			NkGuiDockNode &L = ctx.dockNodes[m->dockNode];
			for (int32 i = 0; i < L.winCount; ++i)
				if (L.windows[i] == wid) {
					L.activeTab = i;
					for (int32 k = 0; k < L.winCount; ++k) { // maj des drapeaux « onglet actif »
						int32 wi;
						NkGuiWindowMeta *w = WinFind(ctx, L.windows[k], wi);
						if (w)
							w->dockActiveTab = (k == i);
					}

					return true;
				}
			return false;
		}

		bool DockIsWindowDocked(NkGuiContext &ctx, const char *windowTitle) noexcept {
			const NkGuiId wid = ctx.GetId(windowTitle);
			int32 mid;
			NkGuiWindowMeta *m = WinFind(ctx, wid, mid);
			return m && m->dockNode >= 0 && m->dockNode < static_cast<int32>(ctx.dockNodes.Size());
		}

		int32 DockWindowNode(NkGuiContext &ctx, const char *windowTitle) noexcept {
			const NkGuiId wid = ctx.GetId(windowTitle);
			int32 mid;
			NkGuiWindowMeta *m = WinFind(ctx, wid, mid);
			return (m && m->dockNode >= 0 && m->dockNode < static_cast<int32>(ctx.dockNodes.Size())) ? m->dockNode : -1;
		}

		void DockDetachWindow(NkGuiContext &ctx, const char *windowTitle) noexcept {
			DockDetachFromLeaf(ctx, ctx.GetId(windowTitle));
		}

		int32 DockPruneEmpty(NkGuiContext &ctx) noexcept {
			// Une passe par feuille elaguee : `DockCollapseLeaf` REMPLACE le parent par
			// le frere, donc les indices bougent sous nos pieds. On recommence tant
			// qu'on trouve quelque chose -- c'est la seule facon sure de parcourir un
			// arbre qu'on modifie, et l'arbre d'un dock compte quelques dizaines de
			// noeuds, pas des milliers.
			// ⚠️ ON NE CHERCHE QUE DANS CE QUI EST ATTEIGNABLE DEPUIS LA RACINE, et
			//    le banc a paye cette ligne comptant. `DockCollapseLeaf` recopie le
			//    FRERE dans le parent : le noeud de la feuille elaguee reste dans le
			//    tableau, orphelin, avec toujours `kind == 2`, `winCount == 0` et un
			//    `parent >= 0` perime. Une recherche lineaire sur le tableau le
			//    retrouvait indefiniment -- premiere version : 257 elagages sur UNE
			//    feuille vide, c'est-a-dire le garde-fou, c'est-a-dire une boucle sans
			//    fin. Le tableau n'est pas l'arbre.
			int32 pruned = 0;
			for (;;) {
				// Descente depuis la racine, pile explicite (zero-STL, et une
				// recursion sur un arbre relu d'un fichier n'a pas de fond garanti).
				int32 stack[256];
				int32 top = 0, target = -1;
				if (ctx.dockRoot >= 0 && ctx.dockRoot < (int32)ctx.dockNodes.Size())
					stack[top++] = ctx.dockRoot;
				while (top > 0 && target < 0) {
					const int32 i = stack[--top];
					if (i < 0 || i >= (int32)ctx.dockNodes.Size())
						continue;
					const NkGuiDockNode &n = ctx.dockNodes[i];
					if (n.kind == 1) { // separation : on descend
						if (top + 2 <= 256) {
							stack[top++] = n.child0;
							stack[top++] = n.child1;
						}

						continue;
					}

					// FEUILLE sans fenetre, et qui a un parent : la racine vide se
					// garde -- `DockCollapseLeaf` le dit deja, on ne duplique pas
					// cette regle et on ne la contredit pas non plus.
					if (n.kind == 2 && n.winCount == 0 && n.parent >= 0)
						target = i;
				}

				if (target < 0)
					break;
				DockCollapseLeaf(ctx, target);
				++pruned;
				if (pruned > 256)
					break; // garde-fou : un arbre incoherent ne doit pas tourner sans fin
			}

			return pruned;
		}

		void DockWindowHideSingleTab(NkGuiContext &ctx, const char *windowTitle, bool hide) noexcept {
			const NkGuiId wid = ctx.GetId(windowTitle);
			int32 mid;
			NkGuiWindowMeta *m = WinFind(ctx, wid, mid);

			if (!m) {
				NkGuiWindowMeta nm;
				nm.id = wid;
				int32 k = 0;
				for (; windowTitle[k] && k < 47; ++k)
					nm.title[k] = windowTitle[k];
				nm.title[k] = 0;
				ctx.windowMeta.PushBack(nm);
				m = &ctx.windowMeta[ctx.windowMeta.Size() - 1];
			}

			m->hideSingleTab = hide;
		}

		// (08/11) LA CROIX D'ONGLET (voir NkGuiWidgets.h). La meta se cree au besoin, comme pour
		// DockWindowHideSingleTab.
		void DockWindowClosableTab(NkGuiContext &ctx, const char *windowTitle, bool closable) noexcept {
			const NkGuiId wid = ctx.GetId(windowTitle);
			int32 mid;
			NkGuiWindowMeta *m = WinFind(ctx, wid, mid);

			if (!m) {
				NkGuiWindowMeta nm;
				nm.id = wid;
				int32 k = 0;
				for (; windowTitle[k] && k < 47; ++k)
					nm.title[k] = windowTitle[k];
				nm.title[k] = 0;
				ctx.windowMeta.PushBack(nm);
				m = &ctx.windowMeta[ctx.windowMeta.Size() - 1];
			}

			m->closableTab = closable;
		}

		bool DockWindowTabCloseRect(NkGuiContext &ctx, const char *windowTitle, NkRect &out) noexcept {
			int32 mid;
			NkGuiWindowMeta *m = WinFind(ctx, ctx.GetId(windowTitle), mid);
			if (!m || !m->tabCloseSeen)
				return false;
			out = m->tabCloseRect;
			m->tabCloseSeen = false;
			return true;
		}

		bool DockWindowTabBarShown(NkGuiContext &ctx, const char *windowTitle) noexcept {
			const NkGuiId wid = ctx.GetId(windowTitle);
			int32 mid;
			const NkGuiWindowMeta *m = WinFind(ctx, wid, mid);
			if (!m)
				return false;
			// La feuille qui PORTE la fenetre, lue dans l'arbre (comme DockRenderNode) : `m->dockNode` peut avoir une
			// image de retard quand l'app vient de deplacer la fenetre (mesure du 08/11 : la croix de l'en-tete de
			// NKCode apparaissait une fraction de seconde au demarrage, barre d'onglets pourtant dessinee).
			for (usize ni = 0; ni < ctx.dockNodes.Size(); ++ni) {
				const NkGuiDockNode &n = ctx.dockNodes[ni];
				if (n.kind != 2)
					continue;
				for (int32 k = 0; k < n.winCount; ++k)
					if (n.windows[k] == wid)
						return n.winCount > 1 || !(ctx.dockHideSingleTab && m->hideSingleTab);
			}

			return false;
		}

		void DockWindowIntoWindow(NkGuiContext &ctx, const char *hostTitle, const char *winTitle) noexcept {
			const NkGuiId h = ctx.GetId(hostTitle), w = ctx.GetId(winTitle);
			int32 i;

			if (!WinFind(ctx, h, i)) {
				NkGuiWindowMeta nm;
				nm.id = h;
				ctx.windowMeta.PushBack(nm);
			}

			if (!WinFind(ctx, w, i)) {
				NkGuiWindowMeta nm;
				nm.id = w;
				ctx.windowMeta.PushBack(nm);
			}

			int32 wi;
			NkGuiWindowMeta *wm = WinFind(ctx, w, wi);
			if (wm && wm->dockNode >= 0)
				return; // déjà ancrée
			DockWindowIntoHost(ctx, h, w, 0);
		}

		int32 DockTabAddRequest(NkGuiContext &ctx) noexcept {
			return ctx.dockTabAddNode;
		}

		void DockAddTab(NkGuiContext &ctx, const char *windowTitle, int32 node) noexcept {
			if (node < 0 || node >= static_cast<int32>(ctx.dockNodes.Size()) || ctx.dockNodes[node].kind != 2)
				return;
			const NkGuiId wid = ctx.GetId(windowTitle);
			int32 mid;
			NkGuiWindowMeta *m = WinFind(ctx, wid, mid);

			if (!m) {
				NkGuiWindowMeta nm;
				nm.id = wid;
				ctx.windowMeta.PushBack(nm);
				mid = static_cast<int32>(ctx.windowMeta.Size()) - 1;
				m = &ctx.windowMeta[mid];
			}

			if (m->dockNode >= 0)
				return;					   // déjà ancrée
			DockWindow(ctx, wid, node, 0); // onglet
		}

		void DockSpaceOverViewport(NkGuiContext &ctx, float32 topMargin) noexcept {
			DockSpace(ctx, "##Viewport",
					  {0.f, topMargin, static_cast<float32>(ctx.viewW), static_cast<float32>(ctx.viewH) - topMargin});
		}

