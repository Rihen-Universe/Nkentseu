/**
 * @file NkGuiWidgetsScrollTables.inl
 * @brief Widgets immédiats, les zones défilables, les zones enfants, les bandes fixes, les listes et les
 *        tableaux (colonnes, en-têtes, tri).
 * @note Morceau de NkGuiWidgets.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ── Zones défilables (frame de scroll empilée) ───────────────────────
		static NkGuiScrollState ScrollGet(NkGuiContext &ctx, NkGuiId id) noexcept {
			for (uint32 i = 0; i < ctx.scrollKeys.Size(); ++i)
				if (ctx.scrollKeys[i] == id)
					return ctx.scrollVals[i];
			return {};
		}

		static void ScrollSet(NkGuiContext &ctx, NkGuiId id, const NkGuiScrollState &s) noexcept {
			for (uint32 i = 0; i < ctx.scrollKeys.Size(); ++i)
				if (ctx.scrollKeys[i] == id) {
					ctx.scrollVals[i] = s;
					return;
				}
			ctx.scrollKeys.PushBack(id);
			ctx.scrollVals.PushBack(s);
		}

		static constexpr float32 kScrollBarW = 12.f;

		// Ouvre une zone défilable sur `area` (le fond/bordure/en-tête sont déjà
		// dessinés par l'appelant). Réserve les gouttières selon les barres de la
		// FRAME PRÉCÉDENTE (anti-oscillation). Empile une frame (imbrication OK).
		static bool BeginScrollFrame(NkGuiContext &ctx, NkGuiId id, const NkRect &area, bool horizontal, bool fillWidth,
									 bool withoutBar) noexcept {
			if (ctx.childDepth >= NkGuiContext::ChildMax)
				return false;
			NkGuiScrollState st = ScrollGet(ctx, id);

			if (NkGuiRectContains(area, ctx.input.mousePos)) {
				bool modHeld = false;
				switch (ctx.hscrollMod) {
					case NkGuiKeyMod::NK_GuiKeyMod_None:
						modHeld = true;
						break;
					case NkGuiKeyMod::NK_GuiKeyMod_Shift:
						modHeld = ctx.input.shiftDown;
						break;
					case NkGuiKeyMod::NK_GuiKeyMod_Ctrl:
						modHeld = ctx.input.ctrlDown;
						break;
					case NkGuiKeyMod::NK_GuiKeyMod_Alt:
						modHeld = ctx.input.altDown;
						break;
				}

				if (horizontal && (modHeld || ctx.input.wheelH != 0.f))
					st.x -= (ctx.input.wheelH != 0.f ? ctx.input.wheelH : ctx.input.wheel) * 36.f;
				else
					st.y -= ctx.input.wheel * 36.f;
			}

			// Bornage par les MAX de la frame précédente → empêche l'overscroll (sinon
			// 1 frame de contenu décalé puis re-clamp à End = clignotement en butée).
			if (st.x < 0.f)
				st.x = 0.f;
			if (st.x > st.maxX)
				st.x = st.maxX;
			if (st.y < 0.f)
				st.y = 0.f;
			if (st.y > st.maxY)
				st.y = st.maxY;

			const float32 gV = st.barV ? kScrollBarW : 0.f; // gouttières (frame préc.)
			const float32 gH = (horizontal && st.barH) ? kScrollBarW : 0.f;
			const NkRect inner = {area.x, area.y, area.w - gV, area.h - gH};

			NkGuiChildFrame &f = ctx.childStack[ctx.childDepth++];
			f.id = id;
			f.area = area;
			f.horizontal = horizontal;
			f.noBar = withoutBar;
			f.scrollX = st.x;
			f.scrollY = st.y;
			f.contentTop = area.y - st.y;
			f.contentLeft = inner.x - st.x;
			f.savedLayout = ctx.layout;

			ctx.DL().PushClipRect(inner, true);
			// `fillWidth` : auto-largeur = largeur visible (le scroll H n'apparaît que sur
			// débordement réel) ; sinon largeur « infinie » (contenu naturellement large).
			const float32 regionW = (horizontal && !fillWidth) ? 1.0e6f : inner.w;
			ctx.BeginLayout({f.contentLeft, f.contentTop, regionW, 1.0e6f});
			return true;
		}

		static void EndScrollFrame(NkGuiContext &ctx) noexcept {
			if (ctx.childDepth <= 0)
				return;
			const NkGuiChildFrame f = ctx.childStack[--ctx.childDepth];
			const bool horiz = f.horizontal;
			const NkGuiScrollState prev = ScrollGet(ctx, f.id);
			const float32 gV = prev.barV ? kScrollBarW : 0.f;
			const float32 gH = (horiz && prev.barH) ? kScrollBarW : 0.f;
			const float32 viewH = f.area.h - gH;
			const float32 viewW = f.area.w - gV;

			const float32 contentH = ctx.layout.cursor.y - f.contentTop;
			const float32 contentW = ctx.layout.maxX - f.contentLeft;
			float32 maxY = contentH - viewH;
			if (maxY < 0.f)
				maxY = 0.f;
			float32 maxX = horiz ? (contentW - viewW) : 0.f;
			if (maxX < 0.f)
				maxX = 0.f;
			float32 sx = f.scrollX;
			if (sx > maxX)
				sx = maxX;
			float32 sy = f.scrollY;
			if (sy > maxY)
				sy = maxY;

			ctx.DL().PopClipRect();

			// `sansBarre` (NoScrollbar) : le defilement et son bornage restent,
			// la barre ne se DESSINE pas (et ne reserve plus sa gouttiere).
			const bool barV = maxY > 0.f && !f.noBar;
			const bool barH = horiz && maxX > 0.f && !f.noBar;
			// Scrollbar UNIFORME (identique aux panneaux code/sortie/terminal) : piste
			// subtile theme-aware, pouce contraste, + fleches aux extremites.
			const bool sbLight =
				((int32)ctx.theme.bgPrimary.r + (int32)ctx.theme.bgPrimary.g + (int32)ctx.theme.bgPrimary.b) > 384;
			const NkColor sbTrk = sbLight ? NkColor{0, 0, 0, 20} : NkColor{255, 255, 255, 16};
			const NkColor sbThb = sbLight ? NkColor{168, 176, 185, 255} : NkColor{80, 88, 98, 255};
			const NkColor sbThbH = sbLight ? NkColor{130, 138, 148, 255} : NkColor{120, 130, 142, 255};
			const float32 sbStep = ((ctx.font && ctx.font->Valid()) ? ctx.font->LineHeight() : 16.f) * 3.f;

			if (barV) {
				const NkRect full = {f.area.x + f.area.w - kScrollBarW, f.area.y, kScrollBarW, f.area.h - gH};
				ctx.DL().AddRectFilled(full, sbTrk, 0.f);
				const bool arr = full.h > kScrollBarW * 3.f; // place pour 2 fleches + pouce
				if (arr) {
					const NkRect up = {full.x, full.y, kScrollBarW, kScrollBarW};
					const NkRect dn = {full.x, full.y + full.h - kScrollBarW, kScrollBarW, kScrollBarW};
					bool uh = false, dhh = false, hld = false;
					if (ctx.ButtonBehavior(f.id ^ 0x11111111u, up, NkGuiButtonFlags::NK_GuiButtonFlags_Repeat, 0.35f,
										   0.05f, &uh, &hld))
						sy -= sbStep;
					if (ctx.ButtonBehavior(f.id ^ 0x22222222u, dn, NkGuiButtonFlags::NK_GuiButtonFlags_Repeat, 0.35f,
										   0.05f, &dhh, &hld))
						sy += sbStep;
					if (sy < 0.f)
						sy = 0.f;
					if (sy > maxY)
						sy = maxY;
					const float32 a = 3.f;
					{
						const float32 cx = up.x + kScrollBarW * 0.5f, cy = up.y + kScrollBarW * 0.5f;
						ctx.DL().AddTriangleFilled({cx, cy - a}, {cx - a, cy + a}, {cx + a, cy + a},
												   uh ? sbThbH : sbThb);
					}

					{
						const float32 cx = dn.x + kScrollBarW * 0.5f, cy = dn.y + kScrollBarW * 0.5f;
						ctx.DL().AddTriangleFilled({cx - a, cy - a}, {cx + a, cy - a}, {cx, cy + a},
												   dhh ? sbThbH : sbThb);
					}
				}

				const NkRect track =
					arr ? NkRect{full.x, full.y + kScrollBarW, kScrollBarW, full.h - 2.f * kScrollBarW} : full;
				float32 thumbH = track.h * ((f.area.h - gH) / contentH);
				if (thumbH < 24.f)
					thumbH = 24.f;
				if (thumbH > track.h)
					thumbH = track.h;
				const float32 thumbY = track.y + (maxY > 0.f ? (sy / maxY) : 0.f) * (track.h - thumbH);
				const NkRect thumb = {track.x + 2.f, thumbY, kScrollBarW - 4.f, thumbH};
				bool hov = false, held = false;
				ctx.ButtonBehavior(f.id ^ 0x5C12AB37u, thumb, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
								   &hov, &held);

				if (ctx.activeId == (f.id ^ 0x5C12AB37u) && (track.h - thumbH) > 0.f) {
					sy = ((ctx.input.mousePos.y - track.y - thumbH * 0.5f) / (track.h - thumbH)) * maxY;
					if (sy < 0.f)
						sy = 0.f;
					if (sy > maxY)
						sy = maxY;
				}

				ctx.DL().AddRectFilled(thumb, (hov || ctx.activeId == (f.id ^ 0x5C12AB37u)) ? sbThbH : sbThb, 3.f);
			}

			if (barH) {
				const NkRect full = {f.area.x, f.area.y + f.area.h - kScrollBarW, f.area.w - gV, kScrollBarW};
				ctx.DL().AddRectFilled(full, sbTrk, 0.f);
				const bool arr = full.w > kScrollBarW * 3.f;

				if (arr) {
					const NkRect lf = {full.x, full.y, kScrollBarW, kScrollBarW};
					const NkRect rg = {full.x + full.w - kScrollBarW, full.y, kScrollBarW, kScrollBarW};
					bool lh = false, rh = false, hld = false;
					if (ctx.ButtonBehavior(f.id ^ 0x33333333u, lf, NkGuiButtonFlags::NK_GuiButtonFlags_Repeat, 0.35f,
										   0.05f, &lh, &hld))
						sx -= sbStep;
					if (ctx.ButtonBehavior(f.id ^ 0x44444444u, rg, NkGuiButtonFlags::NK_GuiButtonFlags_Repeat, 0.35f,
										   0.05f, &rh, &hld))
						sx += sbStep;
					if (sx < 0.f)
						sx = 0.f;
					if (sx > maxX)
						sx = maxX;
					const float32 a = 3.f;
					{
						const float32 cx = lf.x + kScrollBarW * 0.5f, cy = lf.y + kScrollBarW * 0.5f;
						ctx.DL().AddTriangleFilled({cx - a, cy}, {cx + a, cy - a}, {cx + a, cy + a},
												   lh ? sbThbH : sbThb);
					}

					{
						const float32 cx = rg.x + kScrollBarW * 0.5f, cy = rg.y + kScrollBarW * 0.5f;
						ctx.DL().AddTriangleFilled({cx - a, cy - a}, {cx + a, cy}, {cx - a, cy + a},
												   rh ? sbThbH : sbThb);
					}
				}

				const NkRect track =
					arr ? NkRect{full.x + kScrollBarW, full.y, full.w - 2.f * kScrollBarW, kScrollBarW} : full;
				float32 thumbW = track.w * ((f.area.w - gV) / contentW);
				if (thumbW < 24.f)
					thumbW = 24.f;
				if (thumbW > track.w)
					thumbW = track.w;
				const float32 thumbX = track.x + (maxX > 0.f ? (sx / maxX) : 0.f) * (track.w - thumbW);
				const NkRect thumb = {thumbX, track.y + 2.f, thumbW, kScrollBarW - 4.f};
				bool hov = false, held = false;
				ctx.ButtonBehavior(f.id ^ 0x37AB125Cu, thumb, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
								   &hov, &held);

				if (ctx.activeId == (f.id ^ 0x37AB125Cu) && (track.w - thumbW) > 0.f) {
					sx = ((ctx.input.mousePos.x - track.x - thumbW * 0.5f) / (track.w - thumbW)) * maxX;
					if (sx < 0.f)
						sx = 0.f;
					if (sx > maxX)
						sx = maxX;
				}

				ctx.DL().AddRectFilled(thumb, (hov || ctx.activeId == (f.id ^ 0x37AB125Cu)) ? sbThbH : sbThb, 3.f);
			}

			NkGuiScrollState ns;
			ns.x = sx;
			ns.y = sy;
			ns.maxX = maxX;
			ns.maxY = maxY;
			ns.barV = barV;
			ns.barH = barH;
			ScrollSet(ctx, f.id, ns);
			ctx.layout = f.savedLayout;
		}

		bool BeginChild(NkGuiContext &ctx, const char *idStr, const NkRect &rect, bool border,
						bool horizontal) noexcept {
			const NkGuiId id = ctx.GetId(idStr);
			if (border) {
				ctx.DL().AddRectFilled(rect, ctx.theme.track, ctx.theme.rounding);
				ctx.DL().AddRect(rect, ctx.theme.border, 1.f, ctx.theme.rounding);
			}

			return BeginScrollFrame(ctx, id, rect, horizontal);
		}

		void EndChild(NkGuiContext &ctx) noexcept {
			EndScrollFrame(ctx);
		}

		// ═══════════════════════════════════════════════════════════════════
		//  LE BAS D'UNE ZONE DEFILABLE -- EN COORDONNEES DE CONTENU (28/09)
		// ═══════════════════════════════════════════════════════════════════
		//  Un panneau qui partage sa hauteur (« la liste prend tout ce qui
		//  reste ») doit savoir ou s'arreter. La reponse naive est le bas de
		//  la zone a l'ECRAN : `area.y + area.h`.
		//
		//  🔴 ET C'EST UNE BOUCLE. Dans un cadre de defilement, le contenu
		//     commence a `area.y - S` : le curseur remonte quand on descend.
		//     « bas ecran - curseur » grandit donc de S, la hauteur restante
		//     grandit de S, le contenu mesure `vue + S`, et la borne de
		//     defilement vaut S. LA LIMITE DEVIENT EGALE AU DEFILEMENT, donc
		//     elle ne l'arrete jamais : chaque cran en autorise un de plus.
		//
		//     Mesure (banc b21, (d4)) : borne 40 px au depart, 640 px apres
		//     quinze crans -- une derive de 600 px, exactement le defilement.
		//
		//  ⚠️ IL FAUT ENCORE UNE AMORCE pour que la boucle s'ouvre : tant que
		//     la borne vaut 0, la molette est ramenee a 0 avant la
		//     disposition. C'est le contenu dessine APRES la zone qui remplit
		//     (un etat vide, un pied) qui donne le premier pixel a defiler.
		//     Le banc (d2), sans cette suite, reste vert sur le code fautif.
		//
		//  LA REPONSE JUSTE est le bas en coordonnees de CONTENU :
		//  `contentTop + area.h`. Il descend avec le curseur, donc la hauteur
		//  restante ne depend plus du defilement, et le contenu mesure
		//  exactement la vue.
		//
		//  ⚠️ PAS DE SENTINELLE. Sans cadre de defilement, il n'y a pas de bas
		//     visible -- et un chiffre plausible rendrait le montage
		//     indetectable. On rend `false` ; l'appelant decide quoi en dire.
		// Voir l'en-tete : un bord redimensionnable se voit sur CETTE largeur,
		// partout. Le dock et les poignees de tiroir la lisent tous les deux.
		float32 NkGuiSplitterWidth() noexcept {
			return 4.f;
		}

		// ═══════════════════════════════════════════════════════════════════
		//  UNE BANDE FIXE EN HAUT D'UNE ZONE DEFILABLE (28/09)
		// ═══════════════════════════════════════════════════════════════════
		//  Rodolf, 28/09 : « le panneau n'a pas de header ». Il en avait un --
		//  le bandeau de 34 px « Hierarchie » + oeil + loupe -- mais il etait
		//  dessine avec `NextItemRect`, donc DANS le cadre de defilement : il
		//  partait avec le contenu des qu'on descendait, et sortait de l'ecran.
		//
		//  ⚠️ UNE FENETRE GARDE SON ENTETE. C'est ce qui la rend saisissable,
		//     donc detachable ; un entete qui defile n'est plus une poignee,
		//     c'est du contenu qui lui ressemble.
		//
		//  ⚠️ DEUX APPELS, PAS UN, ET C'EST DELIBERE. La bande se peint AVEC SON
		//     PROPRE DECOUPAGE : le cadre de defilement en a deja pousse un qui,
		//     une fois la zone retrecie, EXCLURAIT la bande. Une fonction unique
		//     aurait du deviner quand l'appelant a fini de peindre -- elle ne
		//     peut pas. On ouvre, on peint, on ferme :
		//
		//       NkRect bande;
		//       if (NkGuiFixedBandStart(ctx, 34.f, bande)) {
		//           ... peindre dans `bande` ...
		//           NkGuiFixedBandEnd(ctx);
		//       }
		//
		//  ⚠️ A APPELER JUSTE APRES `Begin` / `BeginChild`, avant tout widget :
		//     la fin remet la disposition en haut du contenu, et ce qui aurait
		//     ete pose entre les deux se retrouverait recouvert.
		bool NkGuiFixedBandStart(NkGuiContext &ctx, float32 height, NkRect &bandOut) noexcept {
			if (ctx.childDepth <= 0 || height <= 0.f)
				return false;
			NkGuiChildFrame &f = ctx.childStack[ctx.childDepth - 1];
			// Une bande plus haute que la zone ne laisserait aucun contenu : on
			// refuse, plutot que de rendre une zone de hauteur negative.
			if (height >= f.area.h)
				return false;
			bandOut = {f.area.x, f.area.y, f.area.w, height};
			f.highBand = height;
			// La marge que la disposition a posee d'elle-meme avant le premier
			// element : on la RETIENT pour la remettre en bas de bande. Sans
			// elle, la premiere ligne se collerait a l'en-tete alors qu'elle
			// respire partout ailleurs -- et coder ce chiffre ici en ferait une
			// seconde verite, fausse au premier changement de marge.
			f.bandMargin = ctx.layout.cursor.y - f.contentTop;
			if (f.bandMargin < 0.f)
				f.bandMargin = 0.f;
			// Le decoupage du contenu cede la place a celui de la bande.
			ctx.DL().PopClipRect();
			ctx.DL().PushClipRect(bandOut, true);
			return true;
		}

		void NkGuiFixedBandEnd(NkGuiContext &ctx) noexcept {
			if (ctx.childDepth <= 0)
				return;
			NkGuiChildFrame &f = ctx.childStack[ctx.childDepth - 1];
			if (f.highBand <= 0.f)
				return;
			const float32 h = f.highBand;
			f.highBand = 0.f;

			// La zone defilable commence SOUS la bande, et le haut du contenu la
			// suit -- en gardant le decalage de defilement deja applique.
			f.area.y += h;
			f.area.h -= h;
			f.contentTop += h;

			const NkGuiScrollState st = ScrollGet(ctx, f.id);
			const float32 gV = st.barV ? kScrollBarW : 0.f;
			const float32 gH = (f.horizontal && st.barH) ? kScrollBarW : 0.f;
			ctx.DL().PopClipRect(); // celui de la bande
			ctx.DL().PushClipRect({f.area.x, f.area.y, f.area.w - gV, f.area.h - gH}, true);

			// La disposition repart en haut du CONTENU. ⚠️ DE `contentTop`, PAS
			// DE `area.y` : c'est `contentTop` qui porte le defilement, et
			// repartir de la zone ecrirait toujours la premiere ligne en haut de
			// l'ecran -- un contenu qui ne defilerait plus.
			ctx.layout.cursor.y = f.contentTop + f.bandMargin;
			ctx.layout.cursor.x = f.contentLeft;
			ctx.layout.lineStartX = ctx.layout.cursor.x;
			ctx.layout.curLineH = 0.f;
			ctx.layout.maxX = ctx.layout.cursor.x;
		}

		bool NkGuiBottomVisible(NkGuiContext &ctx, float32 &bottomOut) noexcept {
			if (ctx.childDepth <= 0)
				return false;
			const NkGuiChildFrame &f = ctx.childStack[ctx.childDepth - 1];
			bottomOut = f.contentTop + f.area.h;
			return true;
		}

		bool BeginListBox(NkGuiContext &ctx, const char *idStr, const NkRect &rect) noexcept {
			return BeginChild(ctx, idStr, rect, true, false);
		}

		void EndListBox(NkGuiContext &ctx) noexcept {
			EndChild(ctx);
		}

		// ── Table ─────────────────────────────────────────────────────────────
		// Largeurs persistantes (resize) par table.
		static NkGuiTableW *TableWidthsFind(NkGuiContext &ctx, NkGuiId id) noexcept {
			for (uint32 i = 0; i < ctx.tblKeys.Size(); ++i)
				if (ctx.tblKeys[i] == id)
					return &ctx.tblWidths[i];
			return nullptr;
		}

		// Résout les largeurs (fixe / étirable / resize utilisateur) → bornes tblColX.
		// Idempotent : ne recalcule qu'une fois par frame (tblXComputed).
		static void TableEnsureLayout(NkGuiContext &ctx) noexcept {
			if (ctx.tblXComputed)
				return;
			const int32 n = ctx.tblCols;
			float32 fixedTotal = 0.f;
			int32 stretchN = 0;

			for (int32 c = 0; c < n; ++c) {
				const float32 w =
					ctx.tblUserW[c] > 0.f ? ctx.tblUserW[c] : (ctx.tblSetupW[c] > 0.f ? ctx.tblSetupW[c] : -1.f);
				if (w > 0.f)
					fixedTotal += w;
				else
					++stretchN;
			}

			float32 stretchW = stretchN > 0 ? (ctx.tblWidth - fixedTotal) / static_cast<float32>(stretchN) : 0.f;
			if (stretchW < 28.f)
				stretchW = 28.f; // largeur minimale d'une colonne étirable
			float32 x = ctx.tblX;
			for (int32 c = 0; c < n; ++c) {
				ctx.tblColX[c] = x;
				const float32 w =
					ctx.tblUserW[c] > 0.f ? ctx.tblUserW[c] : (ctx.tblSetupW[c] > 0.f ? ctx.tblSetupW[c] : stretchW);
				x += w;
			}

			ctx.tblColX[n] = x;
			ctx.tblXComputed = true;
		}

		// Referme le clip de la cellule courante (si actif).
		static void TableEndCell(NkGuiContext &ctx) noexcept {
			if (ctx.tblCellClip) {
				ctx.DL().PopClipRect();
				ctx.tblCellClip = false;
			}
		}

		bool BeginTable(NkGuiContext &ctx, const char *idStr, int32 columns, NkGuiTableFlags flags) noexcept {
			if (columns < 1)
				return false;
			if (columns > NkGuiTableMaxCols)
				columns = NkGuiTableMaxCols;
			const NkGuiId id = ctx.GetId(idStr);
			ctx.tblId = id;
			ctx.tblFlags = static_cast<uint32>(flags);
			ctx.tblCols = columns;
			ctx.tblSetup = 0;
			ctx.tblCurCol = -1;
			ctx.tblRowIdx = -1;
			ctx.tblCellClip = false;
			ctx.tblXComputed = false;
			ctx.tblRowH = ctx.ItemHeight();
			ctx.tblAvailW = ctx.ContentWidth();
			ctx.tblX = ctx.layout.cursor.x;
			ctx.tblY = ctx.layout.cursor.y;
			ctx.tblSavedLayout = ctx.layout;
			const NkGuiTableW *tw = TableWidthsFind(ctx, id);
			// Largeur globale : override persisté (ResizableOuter) borné à [120, dispo], sinon auto-remplir.
			const float32 ovr = tw ? tw->total : 0.f;
			ctx.tblWidth = (ovr >= 120.f && ovr <= ctx.tblAvailW) ? ovr : ctx.tblAvailW;
			ctx.tblSortCol = tw ? tw->sortCol : -1; // tri persisté (Sortable)
			ctx.tblSortAsc = tw ? tw->sortAsc : true;
			for (int32 c = 0; c < columns; ++c) {
				ctx.tblSetupW[c] = 0.f;
				ctx.tblUserW[c] = tw ? tw->w[c] : 0.f;
				ctx.tblColLbl[c] = nullptr;
			}

			return true;
		}

		void TableSetupColumn(NkGuiContext &ctx, const char *label, float32 width) noexcept {
			if (ctx.tblId == NKGUI_ID_NONE || ctx.tblSetup >= ctx.tblCols)
				return;
			const int32 i = ctx.tblSetup++;
			ctx.tblColLbl[i] = label;
			ctx.tblSetupW[i] = width; // >0 = px fixe ; <=0 = étirable
		}

		void TableHeadersRow(NkGuiContext &ctx) noexcept {
			if (ctx.tblId == NKGUI_ID_NONE)
				return;
			TableEnsureLayout(ctx);
			const int32 n = ctx.tblCols;
			const float32 h = ctx.tblRowH;
			const bool borders = (ctx.tblFlags & static_cast<uint32>(NkGuiTableFlags::NK_GuiTableFlags_Borders)) != 0;
			const bool resize = (ctx.tblFlags & static_cast<uint32>(NkGuiTableFlags::NK_GuiTableFlags_Resizable)) != 0;
			const bool sortable = (ctx.tblFlags & static_cast<uint32>(NkGuiTableFlags::NK_GuiTableFlags_Sortable)) != 0;
			const NkRect hdr = {ctx.tblX, ctx.tblY, ctx.tblColX[n] - ctx.tblX, h};
			ctx.DL().AddRectFilled(hdr, ctx.theme.header, 0.f);

			for (int32 c = 0; c < n; ++c) {
				const NkRect cell = {ctx.tblColX[c], ctx.tblY, ctx.tblColX[c + 1] - ctx.tblColX[c], h};
				// En-tête CLIQUABLE (tri) : clic → cycle de la colonne (asc↔desc).
				if (sortable) {
					bool hh = false, hd = false;
					const NkGuiId hid = ctx.tblId ^ (0x540F0000u + static_cast<NkGuiId>(c));
					const bool clicked =
						ctx.ButtonBehavior(hid, cell, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hh, &hd);
					if (hh)
						ctx.DL().AddRectFilled(cell, ctx.theme.buttonHover, 0.f); // survol
					if (clicked) {
						if (ctx.tblSortCol == c)
							ctx.tblSortAsc = !ctx.tblSortAsc;
						else {
							ctx.tblSortCol = c;
							ctx.tblSortAsc = true;
						}
					}
				}

				if (ctx.tblColLbl[c] && ctx.font && ctx.font->Valid()) {
					ctx.DL().PushClipRect({cell.x, cell.y, cell.w - 4.f, cell.h}, true);
					ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {cell.x + 6.f, CenteredBaseline(ctx, cell)},
									 ctx.tblColLbl[c], ctx.theme.text, cell.w - 22.f);
					ctx.DL().PopClipRect();
				}

				// Flèche de tri sur la colonne active (triangle, pas de glyphe police).
				if (sortable && c == ctx.tblSortCol) {
					const float32 cx = cell.x + cell.w - 11.f;
					const float32 cy = cell.y + cell.h * 0.5f;
					if (ctx.tblSortAsc)
						ctx.DL().AddTriangleFilled({cx, cy - 4.f}, {cx - 4.f, cy + 3.f}, {cx + 4.f, cy + 3.f},
												   ctx.theme.accent);
					else
						ctx.DL().AddTriangleFilled({cx - 4.f, cy - 3.f}, {cx + 4.f, cy - 3.f}, {cx, cy + 4.f},
												   ctx.theme.accent);
				}

				if (borders && c > 0)
					ctx.DL().AddRectFilled({ctx.tblColX[c], ctx.tblY, 1.f, h}, ctx.theme.border);
			}

			// Redimensionnement : zone de préhension sur chaque séparateur interne.
			if (resize) {
				for (int32 c = 1; c < n; ++c) {
					const float32 bx = ctx.tblColX[c];
					const NkRect grab = {bx - 3.f, ctx.tblY, 6.f, h};
					const NkGuiId gid = ctx.tblId ^ (0x7AB10000u + static_cast<NkGuiId>(c));
					bool hov = false, held = false;
					ctx.ButtonBehavior(gid, grab, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
					if (hov || ctx.activeId == gid)
						ctx.wantCursor = NkGuiCursor::NK_GuiCursor_Resize_Ew;
					if (ctx.activeId == gid) {
						// Redistribue ENTRE les deux colonnes voisines : la frontière
						// bouge, mais les bords c-1 (gauche) et c+1 (droite) restent
						// fixes → la largeur GLOBALE du tableau ne change pas. La somme
						// (col c-1 + col c) est constante → colonnes étirables intactes.
						float32 nb = ctx.input.mousePos.x;
						const float32 lo = ctx.tblColX[c - 1] + 28.f; // largeur mini gauche
						const float32 hi = ctx.tblColX[c + 1] - 28.f; // largeur mini droite
						if (hi >= lo) {
							if (nb < lo)
								nb = lo;
							if (nb > hi)
								nb = hi;
							ctx.tblUserW[c - 1] = nb - ctx.tblColX[c - 1];
							ctx.tblUserW[c] = ctx.tblColX[c + 1] - nb; // compense
						}

						ctx.DL().AddRectFilled({bx - 1.f, ctx.tblY, 2.f, h}, ctx.theme.accent);
					}
				}
			}

			if (borders) // séparateur sous l'en-tête
				ctx.DL().AddRectFilled({hdr.x, ctx.tblY + h - 1.f, hdr.w, 1.f}, ctx.theme.border);
			ctx.tblY += h;
		}

		void TableNextRow(NkGuiContext &ctx, float32 minHeight) noexcept {
			if (ctx.tblId == NKGUI_ID_NONE)
				return;
			TableEnsureLayout(ctx);
			TableEndCell(ctx);
			const bool borders = (ctx.tblFlags & static_cast<uint32>(NkGuiTableFlags::NK_GuiTableFlags_Borders)) != 0;

			if (ctx.tblRowIdx >= 0) {
				ctx.tblY += ctx.tblRowH; // après la ligne précédente
				if (borders)
					ctx.DL().AddRectFilled({ctx.tblX, ctx.tblY, ctx.tblColX[ctx.tblCols] - ctx.tblX, 1.f},
										   ctx.theme.border);
			}

			++ctx.tblRowIdx;
			ctx.tblCurCol = -1;
			const float32 base = ctx.ItemHeight();
			ctx.tblRowH = (minHeight > base) ? minHeight : base;
			// Zébrures : fond alterné (RowBg).
			if ((ctx.tblFlags & static_cast<uint32>(NkGuiTableFlags::NK_GuiTableFlags_Row_Bg)) != 0) {
				const NkColor &a = ctx.theme.panel;
				const NkColor b = {static_cast<uint8>(a.r + 10 > 255 ? 255 : a.r + 10),
								   static_cast<uint8>(a.g + 10 > 255 ? 255 : a.g + 10),
								   static_cast<uint8>(a.b + 10 > 255 ? 255 : a.b + 10), 255};
				const NkRect row = {ctx.tblX, ctx.tblY, ctx.tblColX[ctx.tblCols] - ctx.tblX, ctx.tblRowH};
				ctx.DL().AddRectFilled(row, (ctx.tblRowIdx & 1) ? b : a, 0.f);
			}
		}

		bool TableSetColumnIndex(NkGuiContext &ctx, int32 n) noexcept {
			if (ctx.tblId == NKGUI_ID_NONE || n < 0 || n >= ctx.tblCols)
				return false;
			TableEndCell(ctx);
			ctx.tblCurCol = n;
			const bool borders = (ctx.tblFlags & static_cast<uint32>(NkGuiTableFlags::NK_GuiTableFlags_Borders)) != 0;
			if (borders && n > 0)
				ctx.DL().AddRectFilled({ctx.tblColX[n], ctx.tblY, 1.f, ctx.tblRowH}, ctx.theme.border);
			const NkRect cell = {ctx.tblColX[n], ctx.tblY, ctx.tblColX[n + 1] - ctx.tblColX[n], ctx.tblRowH};
			ctx.DL().PushClipRect({cell.x, cell.y, cell.w - 1.f, cell.h}, true);
			ctx.tblCellClip = true;
			// Layout sur la cellule (petit padding) : les widgets remplissent la cellule.
			ctx.layout.padding = 4.f;
			ctx.BeginLayout(cell);
			return true;
		}

		bool TableNextColumn(NkGuiContext &ctx) noexcept {
			if (ctx.tblId == NKGUI_ID_NONE)
				return false;
			int32 c = ctx.tblCurCol + 1;
			if (c >= ctx.tblCols) {
				TableNextRow(ctx, 0.f);
				c = 0;
			}

			return TableSetColumnIndex(ctx, c);
		}

		void EndTable(NkGuiContext &ctx) noexcept {
			if (ctx.tblId == NKGUI_ID_NONE)
				return;
			TableEndCell(ctx);
			const int32 n = ctx.tblCols;
			const bool borders = (ctx.tblFlags & static_cast<uint32>(NkGuiTableFlags::NK_GuiTableFlags_Borders)) != 0;
			const float32 top = ctx.tblSavedLayout.cursor.y;
			const float32 bottom = (ctx.tblRowIdx >= 0) ? ctx.tblY + ctx.tblRowH : ctx.tblY;
			const NkRect outer = {ctx.tblX, top, ctx.tblColX[n] - ctx.tblX, bottom - top};
			if (borders)
				ctx.DL().AddRect(outer, ctx.theme.border, 1.f);

			// Persiste les largeurs (resize) pour la frame suivante.
			NkGuiTableW *tw = TableWidthsFind(ctx, ctx.tblId);
			if (!tw) {
				ctx.tblKeys.PushBack(ctx.tblId);
				ctx.tblWidths.PushBack(NkGuiTableW{});
				tw = &ctx.tblWidths[ctx.tblWidths.Size() - 1];
			}

			for (int32 c = 0; c < n; ++c)
				tw->w[c] = ctx.tblUserW[c];

			// ── Resize du BORD EXTERNE (opt-in) → change la largeur GLOBALE ────
			// Poignée sur le bord droit du tableau ; on override tblWidth (les colonnes
			// étirables absorbent le delta). Borné à [120, largeur dispo].
			float32 newTotal = tw->total;
			if ((ctx.tblFlags & static_cast<uint32>(NkGuiTableFlags::NK_GuiTableFlags_Resizable_Outer)) != 0) {
				const NkRect grab = {ctx.tblColX[n] - 3.f, top, 6.f, bottom - top};
				const NkGuiId gid = ctx.tblId ^ 0x7AB1FFFFu;
				bool hov = false, held = false;
				ctx.ButtonBehavior(gid, grab, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
				if (hov || ctx.activeId == gid)
					ctx.wantCursor = NkGuiCursor::NK_GuiCursor_Resize_Ew;
				if (ctx.activeId == gid) {
					float32 nt = ctx.input.mousePos.x - ctx.tblX;
					if (nt < 120.f)
						nt = 120.f;
					if (nt > ctx.tblAvailW)
						nt = ctx.tblAvailW;
					newTotal = nt; // appliqué la frame suivante
					ctx.DL().AddRectFilled({ctx.tblColX[n] - 1.f, top, 2.f, bottom - top}, ctx.theme.accent);
				}
			}

			tw->total = newTotal;
			tw->sortCol = ctx.tblSortCol; // persiste le tri
			tw->sortAsc = ctx.tblSortAsc;

			// Restaure le layout externe + avance le curseur sous la table.
			ctx.layout = ctx.tblSavedLayout;
			ctx.layout.cursor.x = ctx.layout.lineStartX;
			ctx.layout.cursor.y = bottom + ctx.layout.itemSpacingY;
			if (outer.x + outer.w > ctx.layout.maxX)
				ctx.layout.maxX = outer.x + outer.w;
			ctx.tblId = NKGUI_ID_NONE;
		}

		bool TableGetSortColumn(NkGuiContext &ctx, int32 *outCol, bool *outAscending) noexcept {
			if (outCol)
				*outCol = ctx.tblSortCol;
			if (outAscending)
				*outAscending = ctx.tblSortAsc;
			return ctx.tblSortCol >= 0;
		}

