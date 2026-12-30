/**
 * @file NkGuiWidgetsPopupsMenus.inl
 * @brief Widgets immédiats, les images, les fenêtres surgissantes, les listes déroulantes, les barres de menus,
 *        les menus et leurs éléments, les bulles d'aide.
 * @note Morceau de NkGuiWidgets.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ── Image / Icône ───────────────────────────────────────────────────────
		bool BeginPopupId(NkGuiContext &ctx, NkGuiId id, const NkRect &rect, const NkRect &anchor) noexcept {
			return BeginPopupLevel(ctx, id, 0, rect, anchor);
		}

		bool BeginPopup(NkGuiContext &ctx, const char *idStr, const NkRect &rect, const NkRect &anchor) noexcept {
			// La porte d'entree de `EndPopup`, deja publique : elle n'ajoute aucun
			// comportement, elle EXPOSE `BeginPopupLevel` au niveau 0.
			return BeginPopupLevel(ctx, ctx.GetId(idStr), 0, rect, anchor);
		}

		void Image(NkGuiContext &ctx, uint32 texId, float32 w, float32 h, NkColor tint, NkVec2 uv0,
				   NkVec2 uv1) noexcept {
			const float32 ww = w > 0.f ? w : ctx.ContentWidth();
			const float32 hh = h > 0.f ? h : ww;
			const NkRect r = ctx.NextItemRect(ww, hh);
			ctx.DL().AddImage(texId, r, uv0, uv1, tint);
			ctx.DL().AddRect(r, ctx.theme.border, 1.f);
		}

		bool ImageButton(NkGuiContext &ctx, const char *idStr, uint32 texId, float32 w, float32 h, NkColor tint,
						 NkVec2 uv0, NkVec2 uv1) noexcept {
			const float32 pad = 4.f;
			const float32 ww = (w > 0.f ? w : ctx.ItemHeight()) + 2.f * pad;
			const float32 hh = (h > 0.f ? h : ctx.ItemHeight()) + 2.f * pad;
			const NkRect r = ctx.NextItemRect(ww, hh);
			bool hov = false, held = false;
			const bool clicked = ctx.ButtonBehavior(ctx.GetId(idStr), r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f,
													-1.f, &hov, &held);
			ctx.DL().AddRectFilled(r,
								   held	 ? ctx.theme.buttonActive
								   : hov ? ctx.theme.buttonHover
										 : ctx.theme.button,
								   ctx.theme.rounding);
			ctx.DL().AddImage(texId, {r.x + pad, r.y + pad, r.w - 2.f * pad, r.h - 2.f * pad}, uv0, uv1, tint);
			ctx.DL().AddRect(r, hov ? ctx.theme.accent : ctx.theme.border, 1.f);
			return clicked;
		}

		bool TableCellText(NkGuiContext &ctx, const char *idStr, char *buf, int32 bufSize, bool editable) noexcept {
			if (!buf || bufSize <= 1)
				return false;
			const NkRect field = ctx.layout.region; // = la cellule ouverte par TableNextColumn
			const NkGuiId id = ctx.GetId(idStr);	// id STABLE (≠ texte édité)

			// ── Édition inline (même schéma que SelectableEditable) ───────────
			if (editable && ctx.renameId == id) {
				const bool clickAway = ctx.input.mouseClicked[0] && !NkGuiRectContains(field, ctx.input.mousePos);
				ctx.inputId = id;
				ctx.inputClickConsumed = true;
				const bool submitted = TextEditField(ctx, field, buf, bufSize, true);

				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Escape)) {
					int32 n = 0;
					while (n < bufSize - 1 && ctx.renameBackup[n]) {
						buf[n] = ctx.renameBackup[n];
						++n;
					}

					buf[n] = '\0';
					ctx.renameId = NKGUI_ID_NONE;
					ctx.inputId = NKGUI_ID_NONE;
					return false;
				}

				if (submitted || clickAway) {
					ctx.renameId = NKGUI_ID_NONE;
					ctx.inputId = NKGUI_ID_NONE;
					return true; // édition validée
				}

				return false;
			}

			// ── Affichage (+ amorce d'édition au double-clic si editable) ─────
			bool hov = false, held = false;
			if (editable) {
				ctx.ButtonBehavior(id, field, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
				if (hov)
					ctx.wantCursor = NkGuiCursor::NK_GuiCursor_Text;
				if (hov && ctx.input.mouseDoubleClicked[0] && !ctx.IsDisabled()) {
					ctx.renameId = id;
					ctx.inputId = id;
					int32 l = 0;
					while (l < bufSize - 1 && buf[l])
						++l;
					ctx.inputCaret = l;
					ctx.inputScroll = 0.f;
					int32 n = 0;

					while (n < 127 && buf[n]) {
						ctx.renameBackup[n] = buf[n];
						++n;
					}

					ctx.renameBackup[n] = '\0';
				}

				if (hov)
					ctx.DL().AddRectFilled(field, ctx.theme.header, 0.f); // indice « éditable »
			}

			if (ctx.font && ctx.font->Valid()) {
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {field.x + 5.f, CenteredBaseline(ctx, field)},
								 buf, ctx.IsDisabled() ? ctx.theme.textDisabled : ctx.theme.text, field.w - 9.f);
			}

			return false;
		}

		// ── Popups / overlay (pile, sous-menus imbriqués) ────────────────────
		// Dessine le popup `id` au NIVEAU `level` dans la couche overlay (au-dessus).
		// `anchor` = déclencheur du 1er niveau (ne ferme pas au clic). Sauve/restaure
		// le layout. Retourne true si ce niveau est ouvert pour cet id.
		static bool BeginPopupLevel(NkGuiContext &ctx, NkGuiId id, int32 level, const NkRect &rect,
									const NkRect &anchor) noexcept {
			if (level < 0 || level >= NkGuiContext::PopupMax)
				return false;
			if (level >= ctx.popupDepth || ctx.popupStack[level] != id)
				return false;
			ctx.popupRects[level] = rect;
			if (level == 0)
				ctx.popupAnchor = anchor;
			// (09/11) le popup de niveau 0 note ou il commence dans l'overlay : EndFrame le peindra en dernier
			// (NkGuiContext::popupPlanStart). Un popup ouvert depuis un autre popup est deja dans son etendue.
			if (level == 0 && ctx.curPopupLevel < 0 && !ctx.popupPlanOpen &&
				ctx.popupPlanN < NkGuiContext::PopupPlanMax) {
				ctx.popupPlanStart[ctx.popupPlanN] = static_cast<uint32>(ctx.dlOverlay.idx.Size());
				ctx.popupPlanOpen = true;
			}

			ctx.popupSaved[level] = ctx.layout;
			ctx.curPopupLevel = level; // → ctx.DL() = overlay
			// Clip EN PREMIER, intersect=false : un popup est une surface de PREMIER
			// PLAN ; son clip ne doit PAS être réduit par celui du menu parent (sinon
			// un sous-menu, qui sort du parent vers la droite, serait clippé à zéro).
			// Doit précéder le dessin du fond, sinon le fond reste sous le clip parent.
			// Fond + bordure dessinés HORS clip (clip plein écran temporaire) : un
			// popup est une surface de PREMIER PLAN, il ne doit pas être réduit par le
			// clip du menu parent, ET sa bordure (bords droit/bas) ne doit pas être
			// rognée par un scissor serré == rect. Puis clip serré pour le CONTENU seul.
			ctx.DL().PushClipRect({0.f, 0.f, 1.0e9f, 1.0e9f}, false); // plein écran
			if (ctx.menuStyle.currentColumn) {
				// (02/10) La COLONNE d'un panneau de menus (NkGuiMenuStyle::colonne) : elle
				// est DANS le panneau de l'hote, qui porte deja le fond arrondi et le
				// contour -- ni cadre ni coins propres ; un trait la separe a gauche.
				ctx.menuStyle.currentColumn = false;
				ctx.DL().AddRectFilled(rect, ctx.theme.panel, 0.f);
				ctx.DL().AddRectFilled({rect.x, rect.y, 1.f, rect.h}, ctx.menuStyle.line);
			} else if (ctx.menuStyle.active && level >= ctx.menuStyle.level && ctx.menuStyle.frameRadius > 0.f) {
				// (05/10) LE CADRE DU STYLE de l'hote (NkGuiMenuStyle::frameRadius) : une
				// ombre portee douce, le fond et le contour arrondis -- le cadre des ilots.
				const NkGuiMenuStyle &ms = ctx.menuStyle;
				const float32 R = ms.frameRadius;
				// (07/10) une ombre DOUCE : des couches de plus en plus larges et pales, au lieu
				// d'un rectangle sombre decale dont le bord net se voyait (« grossieres »,
				// Rodolf). La meme recette que editorkit::NkOmbreDouce (le noyau ne voit pas le kit).
				if (ms.shadow.a) {
					const float32 blur = ctx.S(6.f), offset = ctx.S(2.f);
					NkColor c = ms.shadow;
					int32 a = (int32)ms.shadow.a * 5 / (4 * 8);
					c.a = (uint8)(a < 1 ? 1 : a);

					for (int32 i = 8; i >= 1; --i) {
						const float32 e = blur * (float32)i / 8.f;
						ctx.DL().AddRectFilled({rect.x - e, rect.y - e + offset, rect.w + 2.f * e, rect.h + 2.f * e}, c,
											   R + e);
					}
				}

				ctx.DL().AddRectFilled(rect, ms.background.a ? ms.background : ctx.theme.panel, R);
				ctx.DL().AddRect(rect, ms.contour.a ? ms.contour : ctx.theme.border, 1.f, R);
			} else {
				ctx.DL().AddRectFilled(rect, ctx.theme.panel, ctx.theme.rounding);
				ctx.DL().AddRect(rect, ctx.theme.border, 1.f, ctx.theme.rounding);
			}

			ctx.DL().PopClipRect();
			ctx.DL().PushClipRect(rect, false); // contenu
			// (05/10) Le style de l'hote : les entrees bord a bord (leur hauteur est la
			// leur), 6 px de marge -- la mise en page d'avant est rendue a EndPopup.
			if (ctx.menuStyle.active && level >= ctx.menuStyle.level && ctx.menuStyle.frameRadius > 0.f) {
				ctx.layout.padding = 6.f;
				ctx.layout.itemSpacingY = 0.f;
			}

			ctx.BeginLayout(rect);
			// LA MOLETTE APPARTIENT AU POPUP OUVERT (2026-09-05) : il la reserve pour la
			// prochaine image, et lit celle mise de cote pour lui -- son contenu (une
			// liste qui defile) la voit, ce qui est dessous ne la voit pas ; EndPopup
			// la remet a zero pour ce qui suit.
			ctx.input.ReserveWheel();
			if (ctx.input.wheelReserve != 0.f || ctx.input.wheelHReserve != 0.f) {
				ctx.input.wheel = ctx.input.wheelReserve;
				ctx.input.wheelH = ctx.input.wheelHReserve;
			}

			return true;
		}

		void EndPopup(NkGuiContext &ctx) noexcept {
			const int32 level = ctx.curPopupLevel;
			if (level < 0)
				return;
			ctx.input.wheel = 0.f; // la molette du popup ne traverse pas vers ce qui suit
			ctx.input.wheelH = 0.f;
			ctx.DL().PopClipRect();
			ctx.layout = ctx.popupSaved[level];	   // restaure le layout du parent
			ctx.curPopupLevel = level - 1;		   // revient au parent / principale
			if (level == 0 && ctx.popupPlanOpen) { // (09/11) l'etendue du popup s'arrete ici (voir BeginPopupLevel)
				ctx.popupPlanEnd[ctx.popupPlanN] = static_cast<uint32>(ctx.dlOverlay.idx.Size());
				++ctx.popupPlanN;
				ctx.popupPlanOpen = false;
			}
		}

		bool BeginCombo(NkGuiContext &ctx, const char *label, const char *preview, int32 itemCount,
						float32 heightOverride) noexcept {
			const float32 h = heightOverride > 0.f ? heightOverride : ctx.ItemHeight();
			const NkRect rowR = ctx.NextItemRect(0.f, h);
			const NkGuiId id = ctx.GetId(label);

			const float32 labelW = (ctx.font && ctx.font->Valid() && label && LabelEnd(label) != label)
									   ? ctx.font->MeasureWidth(label, LabelEnd(label)) + 14.f
									   : 0.f;
			const NkRect field = {rowR.x, rowR.y, rowR.w - labelW, rowR.h};

			bool hov = false, held = false;
			const bool clicked =
				ctx.ButtonBehavior(id, field, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);

			if (clicked) {
				if (ctx.IsPopupOpen(id))
					ctx.ClosePopup();
				else {
					ctx.OpenPopup(id);
					ctx.comboNav = 0;
					ScrollSet(ctx, id ^ 0xC0FFEEu, NkGuiScrollState{});
				}
			}

			const bool open = ctx.IsPopupOpen(id);
			// Navigation CLAVIER quand le combo est ouvert : ↑/↓ deplacent l'item
			// surligne, Entree le choisit (l'appelant lit ctx.comboNav/comboEnter),
			// Echap ferme.
			if (open) {
				const int32 cn = itemCount < 1 ? 1 : itemCount;
				if (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Down))
					ctx.comboNav = (ctx.comboNav + 1) % cn;
				if (ctx.input.KeyPressedRepeat(NkGuiKey::NK_GuiKey_Up))
					ctx.comboNav = (ctx.comboNav - 1 + cn) % cn;
				ctx.comboEnter = ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Enter);
				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Escape))
					ctx.ClosePopup();
			}

			// Champ (couche principale).
			ctx.DL().AddRectFilled(field, ctx.theme.track, ctx.theme.rounding);
			ctx.DL().AddRect(field, (hov || open) ? ctx.theme.accent : ctx.theme.border, open ? 1.5f : 1.f,
							 ctx.theme.rounding);

			if (ctx.font && ctx.font->Valid() && preview) {
				const NkRect clip = {field.x + 6.f, field.y, field.w - 26.f, field.h};
				ctx.DL().PushClipRect(clip, true);
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {field.x + 8.f, CenteredBaseline(ctx, field)},
								 preview, ctx.theme.text);
				ctx.DL().PopClipRect();
			}

			// Chevron bas.
			const float32 a = h * 0.16f;
			const NkVec2 cc = {field.x + field.w - 13.f, field.y + field.h * 0.5f};
			ctx.DL().AddTriangleFilled({cc.x - a, cc.y - a * 0.5f}, {cc.x + a, cc.y - a * 0.5f},
									   {cc.x, cc.y + a * 0.8f}, ctx.theme.text);
			if (ctx.font && ctx.font->Valid() && label && LabelEnd(label) != label) {
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(),
								 {field.x + field.w + 12.f, CenteredBaseline(ctx, field)}, label, ctx.theme.text, -1.f,
								 0.f, LabelEnd(label));
			}

			if (!open)
				return false;

			// Popup : ouvre VERS LE BAS en priorite ; hauteur PLAFONNEE a l'espace
			// disponible (et a un max) -> au-dela, le contenu DEFILE (scrollbar V).
			const int32 n = itemCount < 1 ? 1 : itemCount;
			const float32 rowH = h + ctx.layout.itemSpacingY;
			const float32 desiredH = n * rowH + 10.f;
			const float32 below = static_cast<float32>(ctx.viewH) - (field.y + field.h + 4.f);
			const float32 above = field.y - 4.f;
			const float32 capMax = 360.f;
			float32 popH = desiredH < capMax ? desiredH : capMax;
			bool up = false;

			if (popH > below && above > below) {
				up = true;
				if (popH > above)
					popH = above;
			} else if (popH > below) {
				popH = below;
			}

			if (popH < rowH)
				popH = rowH;
			NkRect pr = {field.x, up ? (field.y - popH - 2.f) : (field.y + field.h + 2.f), field.w, popH};

			if (!BeginPopupLevel(ctx, id, 0, pr, field))
				return false;
			// Contenu defilant (scrollbar verticale auto quand ca deborde).
			const NkRect inner = {pr.x + 2.f, pr.y + 3.f, pr.w - 4.f, pr.h - 6.f};
			BeginScrollFrame(ctx, id ^ 0xC0FFEEu, inner, /*horizontal=*/false, /*fillWidth=*/true);
			// La molette sur le popup a deja servi a defiler le combo -> on la CONSOMME
			// pour que les panneaux dessous (editeur/explorateur, dessines apres) ne
			// defilent pas en meme temps.
			if (NkGuiRectContains(pr, ctx.input.mousePos)) {
				ctx.input.wheel = 0.f;
				ctx.input.wheelH = 0.f;
			}

			return true;
		}

		void EndCombo(NkGuiContext &ctx) noexcept {
			EndScrollFrame(ctx);
			EndPopup(ctx);
		}

		// ── Menus (barre + sous-menus imbriqués + menu contextuel) ───────────
		// Taille auto-mesurée d'un menu (mesurée une frame, appliquée la suivante).
		static NkVec2 MenuSizeGet(NkGuiContext &ctx, NkGuiId id) noexcept {
			for (uint32 i = 0; i < ctx.menuKeys.Size(); ++i)
				if (ctx.menuKeys[i] == id)
					return ctx.menuSizes[i];
			return {170.f, ctx.ItemHeight() + 10.f}; // défaut (1re frame)
		}

		static void MenuSizeSet(NkGuiContext &ctx, NkGuiId id, NkVec2 s) noexcept {
			for (uint32 i = 0; i < ctx.menuKeys.Size(); ++i)
				if (ctx.menuKeys[i] == id) {
					ctx.menuSizes[i] = s;
					return;
				}
			ctx.menuKeys.PushBack(id);
			ctx.menuSizes.PushBack(s);
		}

		// ── LE PUITS DE DÉPASSEMENT « … » ───────────────────────────────────
		//  Rodolf, 28/09 : « si le menu est touffu à partir d'un niveau ou nombre
		//  de menus on devrait avoir un bouton "…" » — et « ça ne doit jamais se
		//  chevaucher » avec le titre du document.
		//
		//  🔴 LES DEUX DEMANDES N'EN FONT QU'UNE, ET C'EST LA MÊME LIGNE QUI
		//     MANQUAIT. `BeginMenu` avançait `ctx.menuBarX` sans le comparer à
		//     quoi que ce soit : le dixième menu s'écrivait donc là où il tombait,
		//     titre centré compris. Poser un « … » sans borne n'aurait servi à
		//     rien — il n'aurait eu aucun moment où se déclencher.
		//
		//  ⚠️ ET CE N'EST PAS « CACHER LES MENUS QUI DÉPASSENT ». Un menu qui
		//     disparaît est une carte qui se déforme sous les pieds (§5bis.1 : une
		//     entrée qui ne peut rien produire se GRISE, elle ne disparaît pas —
		//     la même raison vaut ici). Les menus versés dans le puits restent
		//     accessibles, avec leurs sous-menus, à une porte près.
		static constexpr float32 kMenuBarOverflowW = 28.f;

		bool BeginMenuBar(NkGuiContext &ctx, const NkRect &rect) noexcept {
			ctx.DL().AddRectFilled(rect, ctx.theme.header, 0.f);
			if (ctx.menuBarBottomLine)
				ctx.DL().AddRectFilled({rect.x, rect.y + rect.h - 1.f, rect.w, 1.f}, ctx.theme.border);
			ctx.menuBarRect = rect;
			ctx.menuBarX = rect.x + 4.f;
			// ⚠️ LA LIMITE CÉDÉE AUX TITRES N'EST PAS LA LARGEUR DE LA BANDE, et la
			//    distinction est tout l'objet : l'hôte peint le fond sur TOUTE la
			//    bande, mais ne cède aux titres que ce qui précède ce qu'il a mis
			//    au centre. Par défaut, pas de centre : toute la bande.
			ctx.menuBarLimit = rect.x + rect.w;
			ctx.menuBarMaxTitles = -1; // la politique se REDÉCLARE à chaque bande :
									   // une politique rémanente s'appliquerait à la
									   // barre d'une autre fenêtre, sans que rien ne
									   // le dise.
			ctx.menuBarPlacedTitles = 0;
			ctx.menuBarTitleCount = 0; // (17/12, W2) les largeurs de cette image se notent a neuf
			ctx.menuBarOpen = true;
			ctx.menuBarOverflows = false;
			ctx.menuBarOverflowOpen = false;
			ctx.menuBarOverflowCount = 0;
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Menu_Bar, ctx.GetId("##barre-menus"), "", rect,
						NK_GUI_STATE_NONE);
			return true;
		}

		void NkGuiMenuBarPolicy(NkGuiContext &ctx, float32 limitTitles, int32 maxTitles) noexcept {
			// 🔴 PAS DE SENTINELLE ICI, ET ELLE M'A DEJA COUTE UN CRITERE.
			//    Ma première version lisait « `limitTitles <= 0` = ne change
			//    rien ». Mais une limite CALCULÉE peut légitimement être négative
			//    — `bande.x + bande.w - reserveDroite` l'est dès que la réserve
			//    dépasse la bande — et elle était alors silencieusement IGNORÉE :
			//    le cas (m6) du banc, réserve 5000 sur une bande de 600, ne
			//    posait aucun « … ». *Une sentinelle n'est pas une position.*
			//    Qui ne veut rien changer passe `ctx.menuBarLimit` elle-même.
			// On ne REMONTE jamais la limite au-delà de la bande : un hôte trop
			// généreux ferait écrire les titres hors du fond qu'il vient de peindre.
			if (limitTitles < ctx.menuBarLimit)
				ctx.menuBarLimit = limitTitles;
			// Et jamais en deçà de quoi poser le puits : une limite trop courte
			// rendrait le « … » lui-même impossible, donc les menus INATTEIGNABLES.
			// C'est la garde qui sépare « serré » d'« inutilisable ».
			const float32 floor = ctx.menuBarRect.x + 4.f + kMenuBarOverflowW;
			if (ctx.menuBarLimit < floor)
				ctx.menuBarLimit = floor;
			// (17/12/2026, W2) UN PLAFOND DE ZÉRO EST DÉSORMAIS VOULU : la maquette validée par Rodolf dit que s'il
			//    tient moins de deux menus, UN menu unique « ☰ » les porte tous. La raison d'avant (« la barre ne
			//    serait plus qu'un « … » muet ») tombe : le puits sans titre devant lui se dessine « ☰ », le signe
			//    connu du menu de l'application. C'est la barre de fenêtre (NkBarreFenetre) qui décide du zéro.
			// ANCIEN : ctx.menuBarMaxTitles = (maxTitles == 0) ? 1 : maxTitles;
			//    Contre-épreuve : NK_BARRE_MUTATION=plafond-un rend cette ligne.
			const char *mut = nkentseu::env::GetEnvVar("NK_BARRE_MUTATION");
			const bool ceilingOne = mut && std::strcmp(mut, "plafond-un") == 0;
			ctx.menuBarMaxTitles = (maxTitles == 0 && ceilingOne) ? 1 : maxTitles;
		}

		bool BeginMenuBar(NkGuiContext &ctx, const NkRect &rect, float32 limitTitles) noexcept {
			if (!BeginMenuBar(ctx, rect))
				return false;
			NkGuiMenuBarPolicy(ctx, limitTitles, -1);
			return true;
		}

		void EndMenuBar(NkGuiContext &ctx) noexcept {
			// Le puits est OUVERT par `BeginMenu` (qui seul sait qu'un titre ne
			// tient plus) et FERMÉ ici (seul endroit qui sait qu'il n'y en a plus).
			//
			// ⚠️ MÊME CLÔTURE QUE `EndMenu`, ET CE N'EST PAS UNE COPIE DÉCORATIVE :
			//    sans le `MenuSizeSet`, le puits garderait la taille de sa toute
			//    première image — celle d'avant toute mesure.
			if (ctx.menuBarOverflowOpen) {
				const int32 L = ctx.curPopupLevel;
				if (L >= 0 && ctx.menuMeasureId[L] != NKGUI_ID_NONE) {
					const float32 w = (ctx.menuMeasureW[L] > 60.f ? ctx.menuMeasureW[L] : 60.f) + 26.f;
					MenuSizeSet(ctx, ctx.menuMeasureId[L], {w, ctx.menuMeasureH[L] + 10.f});
					ctx.menuMeasureId[L] = NKGUI_ID_NONE;
				}

				EndPopup(ctx);
				ctx.menuBarOverflowOpen = false;
			}

			ctx.menuBarOverflows = false;
			ctx.menuBarOpen = false;
		}

		// Ouvre le puits « … » : pose son titre dans la bande, et s'il est déroulé,
		// entre dans son popup (niveau 0) pour que les menus suivants s'y versent
		// en LIGNES DE SOUS-MENU. Rend vrai si le popup est entré.
		static bool MenuBarOpenSink(NkGuiContext &ctx) noexcept {
			ctx.menuBarOverflows = true; // vrai même si le puits reste fermé : à partir
										 // d'ici, plus aucun titre ne retourne dans la
										 // bande — sinon un menu étroit sauterait par
										 // dessus un large, et l'ordre mentirait.
			const NkGuiId id = ctx.GetId("##barre-menus-debord");
			ctx.menuBarOverflowId = id;
			const float32 h = ctx.menuBarRect.h;
			float32 x = ctx.menuBarX;
			if (x + kMenuBarOverflowW > ctx.menuBarLimit)
				x = ctx.menuBarLimit - kMenuBarOverflowW; // il se serre, il ne sort pas
			if (x < ctx.menuBarRect.x)
				x = ctx.menuBarRect.x;
			const NkRect titleR = {x, ctx.menuBarRect.y, kMenuBarOverflowW, h};
			ctx.menuBarX = x + kMenuBarOverflowW;

			bool hov = false, held = false;
			(void)ctx.ButtonBehavior(id, titleR, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
			const bool alreadyOpen = (ctx.popupDepth > 0 && ctx.popupStack[0] == id);
			// MÊME RÈGLE QUE LES TITRES DE LA BANDE : ouverture au PRESS par test
			// géométrique (pas sur le survol résolu de l'image précédente), et le
			// survol bascule quand un autre menu de la bande est déjà déroulé.
			const bool pressInside = ctx.input.mouseClicked[0] && NkGuiRectContains(titleR, ctx.input.mousePos);
			if (pressInside) {
				if (alreadyOpen)
					ctx.ClosePopup();
				else
					ctx.OpenPopupLevel(id, 0);
			} else if (hov && ctx.popupDepth > 0 && ctx.popupStack[0] != id)
				ctx.OpenPopupLevel(id, 0);
			const bool open = (ctx.popupDepth > 0 && ctx.popupStack[0] == id);

			// (17/12/2026, W2) SANS AUCUN TITRE DEVANT LUI, le puits est le MENU UNIQUE de la maquette : il se dit et
			// se dessine « ☰ » (trois traits peints, pas un glyphe : la police de l'hote peut ne pas l'avoir). Avec des
			// titres devant lui, il reste « … ».
			const bool menuUnique = ctx.menuBarPlacedTitles == 0;
			const char *sign = menuUnique ? "\xE2\x98\xB0" : "\xE2\x80\xA6";
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Menu, id, sign, titleR,
						static_cast<uint16>((open ? NK_GUI_STATE_OPEN : NK_GUI_STATE_COLLAPSED) |
											(hov ? NK_GUI_STATE_HOVERED : 0)));
			if (hov || open)
				ctx.DL().AddRectFilled(titleR, ctx.theme.buttonHover, 0.f);
			if (menuUnique) {
				const float32 lw = 12.f, cx = titleR.x + titleR.w * 0.5f, cy = titleR.y + titleR.h * 0.5f;
				for (int32 t = -1; t <= 1; ++t)
					ctx.DL().AddRectFilled({cx - lw * 0.5f, cy + static_cast<float32>(t) * 4.f - 0.5f, lw, 1.5f},
										   ctx.theme.text, 0.f);
			} else {
				DrawCenteredLabel(ctx, titleR, "\xE2\x80\xA6", ctx.theme.text);
			}

			// ANCIEN (avant le menu unique) : NkGuiRecord(..., "\xE2\x80\xA6", ...) et DrawCenteredLabel(..., "…", ...)
			//    toujours, meme sans titre devant.
			if (!open)
				return false;

			const NkVec2 sz = MenuSizeGet(ctx, id);
			NkRect pr = {titleR.x, titleR.y + titleR.h, sz.x, sz.y};
			if (pr.x + pr.w > static_cast<float32>(ctx.viewW))
				pr.x = titleR.x + titleR.w - pr.w; // rabattu à DROITE du « … »
			if (pr.x < 0.f)
				pr.x = 0.f;
			if (pr.y + pr.h > static_cast<float32>(ctx.viewH))
				pr.y = static_cast<float32>(ctx.viewH) - pr.h;
			if (pr.y < 0.f)
				pr.y = 0.f;
			if (!BeginPopupLevel(ctx, id, 0, pr, ctx.menuBarRect))
				return false;
			ctx.menuMeasureId[0] = id;
			ctx.menuMeasureW[0] = 0.f;
			ctx.menuMeasureH[0] = 0.f;
			ctx.menuBarOverflowOpen = true;
			return true;
		}

		// Entrée de menu DÉROULANT — unifiée : dans une MenuBar (curPopupLevel<0 →
		// titre horizontal, popup dessous) OU dans un menu (sous-menu : ligne avec
		// ▶, flyout à droite). Récursif → sous-sous-menus à profondeur arbitraire.
		bool BeginMenu(NkGuiContext &ctx, const char *label) noexcept {
			const int32 level = ctx.curPopupLevel + 1;
			const NkGuiId id = ctx.GetId(label);
			const bool inBar = (ctx.curPopupLevel < 0);
			const float32 tw = (ctx.font && ctx.font->Valid()) ? ctx.font->MeasureWidth(label, LabelEnd(label)) : 40.f;

			// ── LE TITRE TIENT-IL ? DEUX RÈGLES, ET IL DOIT PASSER LES DEUX ──
			//  La LARGEUR (il ne mord pas sur ce que l'hôte a réservé) et le
			//  NOMBRE (`maxMenus`, déclaré par le document ou par l'API). La
			//  seconde n'est pas un doublon de la première : sur un grand écran,
			//  quinze menus TIENNENT et restent illisibles.
			// (17/12/2026, W2) LA LARGEUR DE CHAQUE TITRE DE LA BANDE, verse ou non : l'hote la lit apres EndMenuBar.
			//    Un titre se note UNE fois : dans la bande, ou -- quand le puits est DEROULE -- dans le puits (niveau
			//    0), ou il arrive sans `inBar` (les titres qui suivent celui qui l'a ouvert, et le second tour de
			//    celui-ci). Le premier passage d'un titre qui va faire ce second tour ne se note donc pas.
			const bool titleInSinkOpen = !inBar && ctx.menuBarOpen && ctx.menuBarOverflowOpen && ctx.curPopupLevel == 0;
			if (titleInSinkOpen) {
				if (ctx.menuBarTitleCount < NkGuiContext::kMenuBarMaxWidths)
					ctx.menuBarWidths[ctx.menuBarTitleCount] = tw + 20.f;
				++ctx.menuBarTitleCount;
			}

			if (inBar) {
				const bool tooLarge = ctx.menuBarX + tw + 20.f > ctx.menuBarLimit;
				const bool tooMany = ctx.menuBarMaxTitles >= 0 && ctx.menuBarPlacedTitles >= ctx.menuBarMaxTitles;
				if (!ctx.menuBarOverflows && (tooLarge || tooMany))
					MenuBarOpenSink(ctx);
				if (!(ctx.menuBarOverflows && ctx.menuBarOverflowOpen)) {
					if (ctx.menuBarTitleCount < NkGuiContext::kMenuBarMaxWidths)
						ctx.menuBarWidths[ctx.menuBarTitleCount] = tw + 20.f;
					++ctx.menuBarTitleCount;
				}

				if (ctx.menuBarOverflows) {
					++ctx.menuBarOverflowCount;
					if (!ctx.menuBarOverflowOpen)
						return false; // puits replié : l'appelant saute son EndMenu
					// ⚠️ RÉCURSION D'UN SEUL TOUR, ET ELLE EST BORNÉE PAR
					//    CONSTRUCTION : le puits vient de faire monter
					//    `curPopupLevel` à 0, donc ce second passage voit
					//    `inBar == false` et dessine une LIGNE DE SOUS-MENU.
					//    Aucun troisième tour n'est atteignable.
					return BeginMenu(ctx, label);
				}
			}

			// (02/10) Le style de menu d'un hote (NkGuiMenuStyle) : entree, icone, chevron,
			// et -- depuis le niveau de son panneau -- le sous-menu DANS sa colonne.
			const NkGuiMenuStyle &ms = ctx.menuStyle;
			const bool style = !inBar && ms.active && ctx.curPopupLevel >= ms.level;
			const bool enColumn = style && ctx.curPopupLevel == ms.level && ms.column.w > 0.f;
			const float32 gutter = (style && ms.icon > 0.f) ? ms.icon + ms.gap : 0.f;

			NkRect titleR;
			NkVec2 popupAt;
			NkRect anchor;

			if (inBar) {
				const float32 h = ctx.menuBarRect.h;
				titleR = {ctx.menuBarX, ctx.menuBarRect.y, tw + 20.f, h};
				ctx.menuBarX += tw + 20.f;
				++ctx.menuBarPlacedTitles;				   // ce qui COMPTE pour `maxMenus`, c'est ce
														   // qui est réellement posé dans la bande
				popupAt = {titleR.x, titleR.y + titleR.h}; // popup SOUS le titre
				anchor = ctx.menuBarRect;				   // toute la barre = ancre
			} else {
				const float32 h = style ? ms.height : ctx.ItemHeight();
				titleR = ctx.NextItemRect(0.f, h);
				const int32 L = ctx.curPopupLevel; // mesure dans le menu parent
				if (L >= 0 && ctx.menuMeasureId[L] != NKGUI_ID_NONE) {
					if (tw + 34.f + gutter > ctx.menuMeasureW[L])
						ctx.menuMeasureW[L] = tw + 34.f + gutter;
					ctx.menuMeasureH[L] += h + ctx.layout.itemSpacingY;
				}

				// Flyout au bord DROIT du menu parent (rect réel), sans chevaucher
				// le contenu (évite l'artefact de bordure dans la zone de recouvrement).
				const NkRect &pr0 = ctx.popupRects[ctx.curPopupLevel];
				popupAt = {pr0.x + pr0.w - 1.f, titleR.y - 1.f};
				anchor = ctx.popupAnchor;
			}

			bool hov = false, held = false;
			const bool clicked =
				ctx.ButtonBehavior(id, titleR, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
			const bool curOpen = (ctx.popupDepth > level && ctx.popupStack[level] == id);

			if (inBar) {
				// Ouverture au PRESS via test geometrique direct : ne depend PAS du
				// survol resolu (hotIdPrev) de la frame precedente. Sinon un clic sur
				// un titre jamais survole avant n'ouvrait pas le menu au 1er coup.
				// On N'utilise PAS `clicked` (relachement) ici : sinon press ouvrirait
				// et release refermerait aussitot (double bascule).
				(void)clicked;
				const bool pressInside = ctx.input.mouseClicked[0] && NkGuiRectContains(titleR, ctx.input.mousePos);

				if (pressInside) {
					if (curOpen)
						ctx.ClosePopup();
					else
						ctx.OpenPopupLevel(id, level);
				} else if (hov && ctx.popupDepth > 0 && ctx.popupStack[0] != id)
					ctx.OpenPopupLevel(id, level);
			} else {
				if (hov || clicked)
					ctx.OpenPopupLevel(id, level); // sous-menu : survol ouvre
			}

			const bool open = (ctx.popupDepth > level && ctx.popupStack[level] == id);

			// ⚠️ LE MENU SE NOTE AVEC LE NIVEAU DE SON TITRE, PAS DE SON CONTENU.
			//    `BeginPopupLevel` fait ensuite monter `curPopupLevel` : noter
			//    apres rangerait « Backend graphique » au meme etage que ses six
			//    entrees, et la hierarchie qu'on veut lire disparaitrait.
			// ⚠️ `ouvert` EST UN ETAT INTERMEDIAIRE, et c'est le critere C4 : un
			//    menu deroule n'a rien valide. Sans lui, on ne distingue pas
			//    « rien ne s'est passe » d'« un menu attend un choix » — c'est
			//    exactement ce qui a laisse le sous-menu des backends non prouve
			//    deux tours de suite.
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Menu, id, label, titleR,
						static_cast<uint16>((open ? NK_GUI_STATE_OPEN : NK_GUI_STATE_COLLAPSED) |
											(hov ? NK_GUI_STATE_HOVERED : 0)));

			// Titre / entrée.
			if (style) {
				// (02/10) Style de l'hote : survol doux arrondi, icone dans sa colonne, le
				// libelle garde sa couleur, chevron au trait (celui de la maquette D).
				if (hov || open)
					ctx.DL().AddRectFilled(titleR, ms.hover, ms.radius);
				float32 tx = titleR.x + ms.indent;
				const float32 cy = titleR.y + titleR.h * 0.5f;

				if (gutter > 0.f) {
					NkColor ti = ms.tint;
					const uint32 tex = ms.iconOf ? ms.iconOf(ms.iconUser, label, LabelEnd(label), &ti) : 0u;
					if (tex)
						ctx.DL().AddImage(tex, {tx, cy - ms.icon * 0.5f, ms.icon, ms.icon}, {0.f, 0.f}, {1.f, 1.f}, ti);
					tx += gutter;
				}

				if (ctx.font && ctx.font->Valid())
					ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {tx, CenteredBaseline(ctx, titleR)}, label,
									 ms.text, -1.f, 0.f, LabelEnd(label));
				const float32 a = 3.5f, cx = titleR.x + titleR.w - 12.f;
				ctx.DL().AddLine({cx - a * 0.5f, cy - a}, {cx + a * 0.5f, cy}, ms.discret, 1.4f);
				ctx.DL().AddLine({cx + a * 0.5f, cy}, {cx - a * 0.5f, cy + a}, ms.discret, 1.4f);
			} else {
				if (hov || open)
					ctx.DL().AddRectFilled(titleR, ctx.theme.buttonHover, inBar ? 0.f : 3.f);
				if (inBar) {
					DrawCenteredLabel(ctx, titleR, label, ctx.theme.text);
				} else if (ctx.font && ctx.font->Valid()) {
					ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(),
									 {titleR.x + 8.f, CenteredBaseline(ctx, titleR)}, label, ctx.theme.text, -1.f, 0.f,
									 LabelEnd(label));
					const float32 a = ctx.ItemHeight() * 0.16f; // chevron ▶ (a un sous-menu)
					const NkVec2 cc = {titleR.x + titleR.w - 12.f, titleR.y + titleR.h * 0.5f};
					ctx.DL().AddTriangleFilled({cc.x - a * 0.6f, cc.y - a}, {cc.x - a * 0.6f, cc.y + a},
											   {cc.x + a * 0.8f, cc.y}, ctx.theme.text);
				}
			} // style historique

			if (!open)
				return false;

			// Popup auto-dimensionné, rabattu si débordement.
			const NkVec2 sz = MenuSizeGet(ctx, id);
			NkRect pr = {popupAt.x, popupAt.y, sz.x, sz.y};

			if (enColumn) {
				// (02/10) DANS LA COLONNE DU PANNEAU : jamais un menu surgissant hors de
				// lui. L'ancre reste celle du panneau (un clic dedans ne ferme rien).
				pr = ms.column;
				ctx.menuStyle.currentColumn = true;
			} else {
				if (pr.x + pr.w > static_cast<float32>(ctx.viewW))
					pr.x = (inBar ? (titleR.x + titleR.w - pr.w) : (titleR.x - pr.w + 2.f));
				if (pr.x < 0.f)
					pr.x = 0.f;
				if (pr.y + pr.h > static_cast<float32>(ctx.viewH))
					pr.y = static_cast<float32>(ctx.viewH) - pr.h;
				if (pr.y < 0.f)
					pr.y = 0.f;
			}

			const bool o = BeginPopupLevel(ctx, id, level, pr, anchor);
			ctx.menuStyle.currentColumn = false;

			if (o) {
				ctx.menuMeasureId[level] = id;
				ctx.menuMeasureW[level] = 0.f;
				ctx.menuMeasureH[level] = 0.f;

				if (enColumn) {
					// Le titre de la colonne : le libelle du sous-menu, en capitales
					// (« OUVRIR RÉCENT » dans la maquette), discret.
					if (ctx.font && ctx.font->Valid() && ms.columnTitle > 0.f) {
						char cap[96];
						int32 n = 0;
						const char *end = LabelEnd(label);

						for (const char *c = label; c < end && n + 2 < (int32)sizeof(cap); ++c) {
							unsigned char b = (unsigned char)*c;
							if (b >= 'a' && b <= 'z')
								b = (unsigned char)(b - 32);
							else if (b >= 0xA0 && b <= 0xBE && b != 0xB7 && n > 0 && (unsigned char)cap[n - 1] == 0xC3)
								b = (unsigned char)(b - 0x20); // é è à ç ... -> É È À Ç (UTF-8, bloc Latin-1)
							cap[n++] = (char)b;
						}

						cap[n] = 0;
						const NkRect tr = {pr.x + 14.f, pr.y + 4.f, pr.w - 20.f, ms.columnTitle - 6.f};
						ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {tr.x, CenteredBaseline(ctx, tr)}, cap,
										 ms.discret);
					}

					// Les entrees de la colonne : bord a bord, comme celles du panneau.
					ctx.layout.itemSpacingY = 0.f;
					ctx.layout.padding = 6.f;
					ctx.BeginLayout({pr.x, pr.y + ms.columnTitle, pr.w, pr.h - ms.columnTitle});
				}
			}

			return o;
		}

		void EndMenu(NkGuiContext &ctx) noexcept {
			const int32 L = ctx.curPopupLevel;
			if (L >= 0 && ctx.menuMeasureId[L] != NKGUI_ID_NONE) {
				const float32 w = (ctx.menuMeasureW[L] > 60.f ? ctx.menuMeasureW[L] : 60.f) + 26.f;
				MenuSizeSet(ctx, ctx.menuMeasureId[L], {w, ctx.menuMeasureH[L] + 10.f});
				ctx.menuMeasureId[L] = NKGUI_ID_NONE;
			}

			EndPopup(ctx);
		}

		bool MenuItem(NkGuiContext &ctx, const char *label, const char *shortcut, bool enabled, bool checked) noexcept {
			const int32 L = ctx.curPopupLevel;
			// (02/10) Le style de menu d'un hote (NkGuiMenuStyle) : inactif, rien ne change.
			const NkGuiMenuStyle &ms = ctx.menuStyle;
			const bool style = ms.active && L >= ms.level;
			const float32 gutter = (style && ms.icon > 0.f) ? ms.icon + ms.gap : 0.f;
			const float32 h = style ? ms.height : ctx.ItemHeight();
			const NkRect r = ctx.NextItemRect(0.f, h);
			const NkGuiId id = ctx.GetId(label);
			ctx.menuLastItem = r;

			// Mesure pour l'auto-dimensionnement du menu courant.
			if (L >= 0 && ctx.menuMeasureId[L] != NKGUI_ID_NONE) {
				const float32 lw =
					(ctx.font && ctx.font->Valid()) ? ctx.font->MeasureWidth(label, LabelEnd(label)) : 40.f;
				const float32 sw =
					(shortcut && ctx.font && ctx.font->Valid()) ? ctx.font->MeasureWidth(shortcut) + 30.f : 12.f;
				if (lw + sw + gutter > ctx.menuMeasureW[L])
					ctx.menuMeasureW[L] = lw + sw + gutter;
				ctx.menuMeasureH[L] += h + ctx.layout.itemSpacingY;
			}

			bool clicked = false, hov = false, held = false;
			if (enabled) {
				clicked = ctx.ButtonBehavior(id, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
				if (hov) {
					if (style)
						ctx.DL().AddRectFilled(r, ms.hover, ms.radius);
					else
						ctx.DL().AddRectFilled(r, ctx.theme.selection, 3.f);
					// Survol d'un item simple → referme tout sous-menu de ce niveau.
					if (ctx.popupDepth > L + 1)
						ctx.popupDepth = L + 1;
				}
			}

			// ⚠️ `enabled` ET `checked` SONT DES PARAMETRES DE L'APPELANT : ils ne
			//    se deduisent d'aucun etat du contexte, et c'est pour ca qu'ils
			//    devaient etre releves ICI et nulle part ailleurs. C'est le
			//    critere C3 — sans eux, le grisage exige par Rodolf sur les menus
			//    des deux applications reste improuvable.
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Menu_Entry, id, label, r,
						static_cast<uint16>((enabled ? 0 : NK_GUI_STATE_DISABLED) |
											(checked ? NK_GUI_STATE_CHECKED : 0) | (hov ? NK_GUI_STATE_HOVERED : 0)),
						shortcut);

			const NkColor lc = style	  ? (enabled ? ms.text : ms.greyed)
							   : !enabled ? ctx.theme.textDisabled
							   : hov	  ? NkColor{255, 255, 255, 255}
										  : ctx.theme.text;
			float32 lx = r.x + 8.f;
			if (style) {
				lx = r.x + ms.indent;
				if (gutter > 0.f) { // l'icone de l'entree (la place reste quand il n'y en a pas)
					NkColor ti = ms.tint;
					const uint32 tex = ms.iconOf ? ms.iconOf(ms.iconUser, label, LabelEnd(label), &ti) : 0u;

					if (tex) {
						if (!enabled) // une entree sans backend : son icone s'eteint avec elle
							ti.a = (uint8)(ti.a * 0.45f);
						ctx.DL().AddImage(tex, {lx, r.y + (r.h - ms.icon) * 0.5f, ms.icon, ms.icon}, {0.f, 0.f},
										  {1.f, 1.f}, ti);
					}

					lx += gutter;
				}
			}

			if (ctx.font && ctx.font->Valid()) {
				// (07/10) LE LIBELLE S'ARRETE AVANT SON RACCOURCI. Dans une colonne plus
				// etroite que son entree la plus longue, il passait dessous et les deux
				// s'ecrivaient l'un sur l'autre (capture de NKCode : « Ajouter
				// l'occurrenceCtrl+Shift+D »). Il est coupe a la limite, jamais superpose.
				const float32 sw = shortcut ? ctx.font->MeasureWidth(shortcut) : 0.f;
				const float32 limit = shortcut ? (r.x + r.w - sw - 10.f - 12.f) : (r.x + r.w - 6.f);
				const bool cut = limit > lx;
				if (cut)
					ctx.DL().PushClipRect({lx, r.y, limit - lx, r.h}, true);
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {lx, CenteredBaseline(ctx, r)}, label, lc, -1.f,
								 0.f, LabelEnd(label));
				if (cut)
					ctx.DL().PopClipRect();
				if (shortcut)
					ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(),
									 {r.x + r.w - sw - 10.f, CenteredBaseline(ctx, r)}, shortcut,
									 style ? ms.discret : ctx.theme.textDisabled);
			}

			// ⚠️ LA COCHE EST DESSINEE, PAS ECRITE. Un caractère « ✓ » dépendrait de
			//    la présence du glyphe U+2713 dans l'atlas de la police chargée —
			//    absent, il ne rendrait RIEN et l'état serait muet. Deux segments de
			//    la liste de dessin ne dépendent d'aucune police.
			// ⚠️ ET ELLE EST A DROITE, PAS A GAUCHE : une gouttière de coche à gauche
			//    décalerait le libellé de TOUTES les entrées de TOUTES les
			//    applications, y compris celles qui n'ont aucun état à montrer.
			if (checked) {
				const NkColor cc = enabled ? lc : ctx.theme.textDisabled;
				const float32 s2 = h * 0.22f;
				const float32 cx = r.x + r.w - 14.f, cy = r.y + r.h * 0.5f;
				ctx.DL().AddLine({cx - s2, cy}, {cx - s2 * 0.3f, cy + s2 * 0.7f}, cc, 1.6f);
				ctx.DL().AddLine({cx - s2 * 0.3f, cy + s2 * 0.7f}, {cx + s2, cy - s2 * 0.8f}, cc, 1.6f);
			}

			if (clicked)
				ctx.ClosePopup(); // valider ferme toute la chaîne
			return clicked;
		}

		// Menu CONTEXTUEL : popup de niveau 0 ancré à ctx.popupPos (clic droit).
		// L'app l'ouvre via ctx.OpenPopupAt(ctx.GetId(idStr), mousePos).
		bool BeginPopupMenu(NkGuiContext &ctx, const char *idStr) noexcept {
			const NkGuiId id = ctx.GetId(idStr);
			if (!(ctx.popupDepth > 0 && ctx.popupStack[0] == id))
				return false;
			const NkVec2 sz = MenuSizeGet(ctx, id);
			NkRect pr = {ctx.popupPos.x, ctx.popupPos.y, sz.x, sz.y};
			if (pr.x + pr.w > static_cast<float32>(ctx.viewW))
				pr.x = static_cast<float32>(ctx.viewW) - pr.w;
			if (pr.y + pr.h > static_cast<float32>(ctx.viewH))
				pr.y = static_cast<float32>(ctx.viewH) - pr.h;
			const NkRect anchor = {ctx.popupPos.x, ctx.popupPos.y, 1.f, 1.f};
			const bool o = BeginPopupLevel(ctx, id, 0, pr, anchor);

			if (o) {
				ctx.menuMeasureId[0] = id;
				ctx.menuMeasureW[0] = 0.f;
				ctx.menuMeasureH[0] = 0.f;
			}

			return o;
		}

		void EndPopupMenu(NkGuiContext &ctx) noexcept {
			EndMenu(ctx);
		}

		// (06/12/2026) declares ici, utilises aussi par NkGuiContext.cpp (EndFrame), sans en-tete.
		float32 NkGuiBubbleMaxWidth(float32 widthWindow) noexcept;
		void NkGuiBubbleSplit(const NkGuiFont *font, const char *text, const char *end, float32 widthMax,
							  const char **starts, const char **ends, int32 maxLines, int32 &n,
							  float32 &width) noexcept;

		// (06/12/2026) LA LARGEUR MAXIMALE D'UNE BULLE : 420 points, jamais plus que la fenetre
		// moins 8 (une fenetre etroite replie plus tot).
		float32 NkGuiBubbleMaxWidth(float32 widthWindow) noexcept {
			float32 l = 420.f;
			if (widthWindow > 0.f && l > widthWindow - 8.f)
				l = widthWindow - 8.f;
			return l < 60.f ? 60.f : l;
		}

		// (06/12/2026) LES LIGNES D'UNE BULLE : [text, fin) replie aux espaces a `widthMax` ;
		// un mot plus large que la ligne se coupe entre deux caracteres (jamais au milieu d'un caractere UTF-8).
		// `debuts`/`fins` (facultatifs, `maxLines` places) recoivent les lignes ; `n` leur nombre, `largeur` la plus
		// large. LE MEME decoupage pour la taille (SetTooltip) et pour le dessin (NkGuiContext::EndFrame).
		void NkGuiBubbleSplit(const NkGuiFont *font, const char *text, const char *end, float32 widthMax,
							  const char **starts, const char **ends, int32 maxLines, int32 &n,
							  float32 &width) noexcept {
			n = 0;
			width = 0.f;
			if (font == nullptr || text == nullptr)
				return;
			if (end == nullptr) {
				end = text;
				while (*end)
					++end;
			}

			const char *p = text;
			while (p < end) {
				while (p < end && *p == ' ')
					++p; // pas d'espace en tete d'une ligne repliee
				if (p >= end)
					break;
				const char *start = p, *cut = nullptr, *q = p;
				// avance tant que [debut, q) tient ; retient la derniere coupure possible (un espace)
				while (q < end && *q != '\n') {
					const char *next = q + 1;
					while (next < end && (static_cast<unsigned char>(*next) & 0xC0u) == 0x80u)
						++next;
					if (font->MeasureWidth(start, next) > widthMax && q > start)
						break;
					if (*q == ' ')
						cut = q;
					q = next;
				}

				const char *endLine = q;
				if (q < end && *q != '\n' && cut != nullptr && cut > start)
					endLine = cut; // replie au dernier espace
				const char *fl = endLine;
				while (fl > start && fl[-1] == ' ')
					--fl;
				const float32 w = font->MeasureWidth(start, fl);
				if (w > width)
					width = w;
				if (starts != nullptr && ends != nullptr && n < maxLines) {
					starts[n] = start;
					ends[n] = fl;
				}

				++n;
				p = endLine;
				if (p < end && *p == '\n')
					++p;
			}
		}

		// ── Tooltip (infobulle au survol) ────────────────────────────────────
		// Dessine une bulle à la position souris, dans la couche OVERLAY (au-dessus
		// de TOUT, popups inclus). À appeler quand un widget est survolé, typiquement
		// `if (Button(...)) ...; if (ctx.IsItemHovered()) SetTooltip(ctx, "...");`.
		void SetTooltip(NkGuiContext &ctx, const char *text) noexcept {
			if (!text || !*text || !ctx.font || !ctx.font->Valid())
				return;
			const float32 padX = 9.f, padY = 6.f;
			// (03/12) LE RACCOURCI A DROITE : « Enregistrer\tCtrl+S ». Ce qui suit la PREMIERE
			// tabulation est le raccourci, peint a droite et plus pale par `EndFrame`. Sans
			// tabulation, la largeur est celle d'avant, au pixel pres.
			const char *tab = text;
			while (*tab && *tab != '\t')
				++tab;
			const float32 gap = 18.f;
			// (06/12/2026) LA BULLE PRES DE L'ELEMENT, GARDEE DANS LA FENETRE, SUR PLUSIEURS
			// LIGNES. Rodolf : « les infos bulle ne sont pas toujour placer au bon endroit. et c'est seulement sur une
			// ligne ca pose probleme si le text est long ». Avant : une ligne, au curseur + (14, 18), remontee de 20 px
			// si elle debordait en bas, puis rognee a 0 (un texte plus large que la fenetre en sortait a droite, et une
			// bulle trop haute couvrait l'element). Le code d'avant, garde :
			//   const float32 tw = *tab ? ctx.font->MeasureWidth(text, tab) + ecart + ctx.font->MeasureWidth(tab + 1)
			//                           : ctx.font->MeasureWidth(text);
			//   const float32 th = ctx.font->LineHeight();
			//   const NkVec2 m = ctx.input.mousePos;
			//   NkRect r = {m.x + 14.f, m.y + 18.f, tw + padX * 2.f, th + padY * 2.f};
			//   if (r.x + r.w > viewW) r.x = viewW - r.w;   if (r.x < 0) r.x = 0;
			//   if (r.y + r.h > viewH) r.y = m.y - r.h - 20.f; // (07/10) 20 px et non 6 (capture de Rodolf)
			//   if (r.y < 0) r.y = 0;
			// Desormais : le texte (avant la tabulation) se replie aux espaces a NkGuiBubbleMaxWidth ; la bulle se
			// pose SOUS l'element survole (lastItemRect, s'il contient le curseur et reste une ligne d'interface),
			// sinon sous le curseur ; elle se RETOURNE au-dessus si elle deborde en bas, a gauche si elle deborde a
			// droite, et reste a 4 px des bords. Contre-epreuve : NK_BULLE_MUTATION=une-ligne (le placement d'avant).
			const float32 W = static_cast<float32>(ctx.viewW), H = static_cast<float32>(ctx.viewH);
			static const bool kOneLine = []() {
				const char *v = nkentseu::env::GetEnvVar("NK_BULLE_MUTATION");
				return v != nullptr && v[0] == 'u';
			}();
			const NkVec2 m = ctx.input.mousePos;
			NkRect r{0.f, 0.f, 0.f, 0.f};

			if (kOneLine) {
				const float32 tw = *tab ? ctx.font->MeasureWidth(text, tab) + gap + ctx.font->MeasureWidth(tab + 1)
										: ctx.font->MeasureWidth(text);
				const float32 th = ctx.font->LineHeight();
				r = NkRect{m.x + 14.f, m.y + 18.f, tw + padX * 2.f, th + padY * 2.f};
				if (r.x + r.w > W)
					r.x = W - r.w;
				if (r.x < 0.f)
					r.x = 0.f;
				if (r.y + r.h > H)
					r.y = m.y - r.h - 20.f;
				if (r.y < 0.f)
					r.y = 0.f;
			} else {
				const float32 margin = 4.f;
				const float32 rw = *tab ? ctx.font->MeasureWidth(tab + 1) : 0.f;
				float32 widthMax = NkGuiBubbleMaxWidth(W) - padX * 2.f;
				if (*tab && widthMax > 2.f * (rw + gap))
					widthMax -= rw + gap; // le raccourci tient a droite de la premiere ligne
				int32 n = 0;
				float32 tw = 0.f;
				const char *d0[1] = {text}, *f0[1] = {text};
				NkGuiBubbleSplit(ctx.font, text, tab, widthMax, d0, f0, 1, n, tw);

				if (*tab) { // le raccourci a droite de la premiere ligne (EndFrame)
					const float32 first = ctx.font->MeasureWidth(d0[0], f0[0]) + gap + rw;
					if (first > tw)
						tw = first;
				}

				const float32 th = ctx.font->LineHeight() * static_cast<float32>(n > 0 ? n : 1);
				r = NkRect{0.f, 0.f, tw + padX * 2.f, th + padY * 2.f};
				// L'ancre : l'element survole (une ligne d'interface qui contient le curseur), sinon le curseur.
				const NkRect &it = ctx.lastItemRect;
				const bool onElement = ctx.lastItemHovered && it.w > 0.f && it.h > 0.f && it.h <= 64.f && m.x >= it.x &&
									   m.x <= it.x + it.w && m.y >= it.y && m.y <= it.y + it.h;
				const float32 top = onElement ? it.y : m.y - 2.f;
				const float32 bottom = onElement ? it.y + it.h : m.y + 18.f;
				r.x = m.x + 2.f;
				r.y = bottom + 6.f;
				if (r.y + r.h > H - margin) // retournee au-dessus de l'element
					r.y = top - r.h - 6.f;
				if (r.y < margin) { // ni dessous ni dessus : du cote qui a le plus de place, dans la fenetre
					r.y = (H - bottom) >= top ? H - margin - r.h : margin;
					if (r.y < margin)
						r.y = margin;
				}

				if (r.x + r.w > W - margin) // retournee a gauche du curseur
					r.x = m.x - r.w - 2.f;
				if (r.x < margin)
					r.x = margin;
			}

			// (21/09, Q8) L'INFOBULLE EST PEINTE EN DERNIER, PAS ICI. Peinte a
			// l'appel, dans l'overlay, elle passait SOUS tout ce qui s'y peignait
			// ensuite -- le tiroir du rail droit recouvrait l'infobulle de sa propre
			// pastille (Rodolf : « les infobulles doivent toujours etre au premier
			// plan »). Elle est retenue, et `EndFrame` la pose au sommet.
			ctx.tooltipPose = true;
			ctx.tooltipRect = r;
			// la ligne de base de la PREMIERE ligne (sur une ligne : la meme que
			// CenteredBaseline).
			ctx.tooltipBase = kOneLine ? CenteredBaseline(ctx, r) : r.y + padY + ctx.font->Ascent();
			ctx.tooltipPadX = padX;
			int32 n = 0;
			for (; text[n] && n + 1 < (int32)sizeof(ctx.tooltipText); ++n)
				ctx.tooltipText[n] = text[n];
			ctx.tooltipText[n] = 0;
		}

