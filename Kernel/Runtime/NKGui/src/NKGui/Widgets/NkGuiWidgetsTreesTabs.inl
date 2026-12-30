/**
 * @file NkGuiWidgetsTreesTabs.inl
 * @brief Widgets immédiats de structure : en-têtes repliables, nœuds d'arbre, éléments sélectionnables et
 *        renommables, barres d'onglets.
 * @note Morceau de NkGuiWidgets.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// En-tête repliable (accordéon) : barre pleine largeur cliquable, état persistant.
		// Renvoie true si la section est ouverte (l'app dessine alors son contenu).
		bool CollapsingHeader(NkGuiContext &ctx, const char *label) noexcept {
			return CollapsingHeaderEx(ctx, label, label);
		}

		bool CollapsingHeaderEx(NkGuiContext &ctx, const char *idStr, const char *label) noexcept {
			const float32 h = ctx.ItemHeight();
			const NkRect r = ctx.NextItemRect(0.f, h);
			// MEME RAISON QUE `TreeNodeEx` : l'identite vient de `idStr`, le texte de
			// `label`. Voir la declaration dans l'en-tete.
			const char *key = (idStr && *idStr) ? idStr : label;
			const NkGuiId id = ctx.GetId(key);
			bool open = ctx.IsNodeOpen(id);
			bool hov = false, held = false;

			if (ctx.ButtonBehavior(id, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held)) {
				open = !open;
				ctx.SetNodeOpen(id, open);
			}

			// ⚠️ `ouvert` est l'etat INTERMEDIAIRE d'une section, comme pour
			//    un menu : c'est lui qui prouve qu'un corps de section est
			//    reellement dessine -- l'inspecteur en a eu besoin le 29/08.
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Section, id, label, r,
						static_cast<uint16>((open ? NK_GUI_STATE_OPEN : NK_GUI_STATE_COLLAPSED) |
											(hov ? NK_GUI_STATE_HOVERED : 0)));
			ctx.DL().AddRectFilled(r, hov ? ctx.theme.buttonHover : ctx.theme.header, ctx.theme.rounding);
			const float32 a = h * 0.22f;
			const NkVec2 cc = {r.x + 12.f, r.y + h * 0.5f};
			if (open)
				ctx.DL().AddTriangleFilled({cc.x - a, cc.y - a * 0.6f}, {cc.x + a, cc.y - a * 0.6f},
										   {cc.x, cc.y + a * 0.7f}, ctx.theme.text);
			else
				ctx.DL().AddTriangleFilled({cc.x - a * 0.6f, cc.y - a}, {cc.x - a * 0.6f, cc.y + a}, {cc.x + a, cc.y},
										   ctx.theme.text);
			if (ctx.font && ctx.font->Valid())
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 28.f, CenteredBaseline(ctx, r)}, label,
								 ctx.theme.text, -1.f, 0.f, LabelEnd(label));
			return open;
		}

		bool TreeNode(NkGuiContext &ctx, const char *label) noexcept {
			// L'ANCIENNE FORME PASSE PAR LA NEUVE, avec le libelle comme identifiant.
			// ⚠️ UN SEUL CORPS, ET C'ETAIT LE POINT. Dupliquer le dessin pour ajouter
			//    un parametre aurait donne deux arbres qui divergent a la premiere
			//    retouche de la fleche ou de l'indentation.
			return TreeNodeEx(ctx, label, label);
		}

		bool TreeNodeEx(NkGuiContext &ctx, const char *idStr, const char *label) noexcept {
			const float32 h = ctx.ItemHeight();
			const NkRect r = ctx.NextItemRect(0.f, h);
			// 🔴 L'IDENTITE VIENT DE `idStr`, LE TEXTE DE `label`, ET LES DEUX NE SONT
			//    PLUS LA MEME CHOSE. `TreeNode(ctx, label)` fabriquait son identite a
			//    partir du TEXTE AFFICHE : avec un libelle traduit et une bascule de
			//    langue A CHAUD, cette identite changeait EN PLEINE SESSION -- toutes
			//    les sections repliees se rouvraient au moment ou l'utilisateur
			//    changeait de langue.
			//
			//    Le patron existait deja dans le kit : `TreeNodeEditable` prend un
			//    `idStr` separe depuis toujours. Il manquait ici.
			//
			// ⚠️ `idStr` NUL OU VIDE RETOMBE SUR `label`, et ce n'est pas de la
			//    complaisance : c'est ce qui rend l'ancienne forme EXACTEMENT
			//    equivalente a ce qu'elle etait. Un appelant qui ne sait pas quoi
			//    passer obtient le comportement d'avant, pas un arbre sans identite.
			const char *key = (idStr && *idStr) ? idStr : label;
			const NkGuiId id = ctx.GetId(key);
			bool open = ctx.IsNodeOpen(id);

			bool hov = false, held = false;
			if (ctx.ButtonBehavior(id, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held)) {
				open = !open;
				ctx.SetNodeOpen(id, open);
			}

			if (hov || held)
				ctx.DL().AddRectFilled(r, ctx.theme.header, 3.f);

			// Flèche : pointe vers le bas (ouvert) ou vers la droite (fermé).
			const float32 a = h * 0.22f;
			const NkVec2 cc = {r.x + 9.f, r.y + h * 0.5f};

			if (open) {
				ctx.DL().AddTriangleFilled({cc.x - a, cc.y - a * 0.6f}, {cc.x + a, cc.y - a * 0.6f},
										   {cc.x, cc.y + a * 0.8f}, ctx.theme.text);
			} else {
				ctx.DL().AddTriangleFilled({cc.x - a * 0.6f, cc.y - a}, {cc.x - a * 0.6f, cc.y + a},
										   {cc.x + a * 0.8f, cc.y}, ctx.theme.text);
			}

			if (ctx.font && ctx.font->Valid()) {
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 24.f, CenteredBaseline(ctx, r)}, label,
								 ctx.theme.text, -1.f, 0.f, LabelEnd(label));
			}

			if (open)
				ctx.Indent(18.f);
			return open;
		}

		void TreePop(NkGuiContext &ctx) noexcept {
			ctx.Indent(-18.f);
		}

		// Dessine le chevron d'un nœud (bas = ouvert, droite = fermé).
		static void DrawTreeArrow(NkGuiContext &ctx, const NkRect &r, float32 h, bool open) noexcept {
			const float32 a = h * 0.22f;
			const NkVec2 cc = {r.x + 9.f, r.y + h * 0.5f};
			if (open)
				ctx.DL().AddTriangleFilled({cc.x - a, cc.y - a * 0.6f}, {cc.x + a, cc.y - a * 0.6f},
										   {cc.x, cc.y + a * 0.8f}, ctx.theme.text);
			else
				ctx.DL().AddTriangleFilled({cc.x - a * 0.6f, cc.y - a}, {cc.x - a * 0.6f, cc.y + a},
										   {cc.x + a * 0.8f, cc.y}, ctx.theme.text);
		}

		// Nœud d'arbre RENOMMABLE : clic = ouvrir/fermer, double-clic (ou Maj+Entrée)
		// = édition inline du libellé (dans `label`, tampon mutable). `idStr` = id
		// STABLE. Entrée valide, Échap annule. Retourne l'état ouvert.
		bool TreeNodeEditable(NkGuiContext &ctx, const char *idStr, char *label, int32 bufSize,
							  bool allowRename) noexcept {
			if (!label || bufSize <= 1)
				return false;
			const float32 h = ctx.ItemHeight();
			const NkRect r = ctx.NextItemRect(0.f, h);
			const NkGuiId id = ctx.GetId(idStr);
			bool open = ctx.IsNodeOpen(id);
			const NkRect editR = {r.x + 22.f, r.y, r.w - 22.f, r.h}; // après le chevron

			// ── Mode renommage ────────────────────────────────────────────────
			if (ctx.renameId == id) {
				const bool clickAway = ctx.input.mouseClicked[0] && !NkGuiRectContains(editR, ctx.input.mousePos);
				ctx.inputId = id;
				ctx.inputClickConsumed = true;
				const bool submitted = TextEditField(ctx, editR, label, bufSize, true);

				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Escape)) {
					int32 n = 0;
					while (n < bufSize - 1 && ctx.renameBackup[n]) {
						label[n] = ctx.renameBackup[n];
						++n;
					}

					label[n] = '\0';
					ctx.renameId = NKGUI_ID_NONE;
					ctx.inputId = NKGUI_ID_NONE;
				} else if (submitted || clickAway) {
					ctx.renameId = NKGUI_ID_NONE;
					ctx.inputId = NKGUI_ID_NONE;
				}

				DrawTreeArrow(ctx, r, h, open);
				if (open)
					ctx.Indent(18.f);
				return open;
			}

			bool hov = false, held = false;
			const bool clicked =
				ctx.ButtonBehavior(id, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);

			if (clicked) {
				open = !open;
				ctx.SetNodeOpen(id, open);
			}

			// Double-clic → renommer (sauf allowRename=false), et on annule la
			// bascule du 1er clic qui a précédé.
			const bool startRename = (hov && ctx.input.mouseDoubleClicked[0]) ||
									 (hov && ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Enter) && ctx.input.shiftDown);
			if (startRename && allowRename && !ctx.IsDisabled()) {
				open = !open;
				ctx.SetNodeOpen(id, open); // restaure l'état d'avant le double-clic
				ctx.renameId = id;
				ctx.inputId = id;
				int32 l = 0;
				while (l < bufSize - 1 && label[l])
					++l;
				ctx.inputCaret = l;
				ctx.inputScroll = 0.f;
				int32 n = 0;

				while (n < 127 && label[n]) {
					ctx.renameBackup[n] = label[n];
					++n;
				}

				ctx.renameBackup[n] = '\0';
			}

			if (hov || held)
				ctx.DL().AddRectFilled(r, ctx.theme.header, 3.f);
			DrawTreeArrow(ctx, r, h, open);
			if (ctx.font && ctx.font->Valid()) {
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 24.f, CenteredBaseline(ctx, r)}, label,
								 ctx.theme.text, -1.f, 0.f, LabelEnd(label));
			}

			if (open)
				ctx.Indent(18.f);
			return open;
		}

		bool Selectable(NkGuiContext &ctx, const char *label, bool selected) noexcept {
			const float32 h = ctx.ItemHeight();
			const NkRect r = ctx.NextItemRect(0.f, h); // ligne pleine largeur
			const NkGuiId id = ctx.GetId(label);

			bool hov = false, held = false;
			const bool clicked =
				ctx.ButtonBehavior(id, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);

			// Avant le hook, meme raison que pour ButtonEx : `StyleDraw` sort.
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Element, id, label, r,
						static_cast<uint16>((ctx.IsDisabled() ? NK_GUI_STATE_DISABLED : 0) |
											(selected ? NK_GUI_STATE_SELECTED : 0) | (hov ? NK_GUI_STATE_HOVERED : 0) |
											(held ? NK_GUI_STATE_PRESSED : 0)));

			// Hook de style (re-skin total de la ligne).
			if (StyleDraw(ctx, NkGuiStyleKind::NK_GuiStyleKind_Selectable, r, id, label, hov, held, selected,
						  ctx.IsDisabled()))
				return clicked;

			if (selected)
				ctx.DL().AddRectFilled(r, ctx.theme.selection, 3.f);
			else if (hov)
				ctx.DL().AddRectFilled(r, ctx.theme.header, 3.f);

			const NkColor lc = ctx.IsDisabled() ? ctx.theme.textDisabled
							   : selected		? NkColor{255, 255, 255, 255}
												: ctx.theme.text;
			if (ctx.font && ctx.font->Valid()) {
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 6.f, CenteredBaseline(ctx, r)}, label, lc,
								 -1.f, 0.f, LabelEnd(label));
			}

			return clicked;
		}

		bool SelectableEditable(NkGuiContext &ctx, const char *idStr, char *label, int32 bufSize, bool selected,
								bool allowRename) noexcept {
			if (!label || bufSize <= 1)
				return false;
			const float32 h = ctx.ItemHeight();
			const NkRect r = ctx.NextItemRect(0.f, h);
			const NkGuiId id = ctx.GetId(idStr); // id STABLE (≠ libellé édité)

			// ── Mode renommage : éditeur inline à la place ────────────────────
			if (ctx.renameId == id) {
				const bool clickAway = ctx.input.mouseClicked[0] && !NkGuiRectContains(r, ctx.input.mousePos);
				ctx.inputId = id;
				ctx.inputClickConsumed = true;
				const bool submitted = TextEditField(ctx, r, label, bufSize, true);

				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Escape)) {
					int32 n = 0;
					while (n < bufSize - 1 && ctx.renameBackup[n]) {
						label[n] = ctx.renameBackup[n];
						++n;
					}

					label[n] = '\0';
					ctx.renameId = NKGUI_ID_NONE;
					ctx.inputId = NKGUI_ID_NONE;
				} else if (submitted || clickAway) {
					ctx.renameId = NKGUI_ID_NONE;
					ctx.inputId = NKGUI_ID_NONE;
				}

				return false;
			}

			bool hov = false, held = false;
			const bool clicked =
				ctx.ButtonBehavior(id, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);

			// Double-clic (ou Maj+Entrée pendant survol) → renommer — sauf si
			// l'appelant refuse le renommage de cet élément (allowRename=false).
			const bool startRename = (hov && ctx.input.mouseDoubleClicked[0]) ||
									 (hov && ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Enter) && ctx.input.shiftDown);
			if (startRename && allowRename && !ctx.IsDisabled()) {
				ctx.renameId = id;
				ctx.inputId = id;
				int32 l = 0;
				while (l < bufSize - 1 && label[l])
					++l;
				ctx.inputCaret = l;
				ctx.inputScroll = 0.f;
				int32 n = 0;

				while (n < 127 && label[n]) {
					ctx.renameBackup[n] = label[n];
					++n;
				}

				ctx.renameBackup[n] = '\0';
			}

			if (selected)
				ctx.DL().AddRectFilled(r, ctx.theme.selection, 3.f);
			else if (hov)
				ctx.DL().AddRectFilled(r, ctx.theme.header, 3.f);

			const NkColor lc = ctx.IsDisabled() ? ctx.theme.textDisabled
							   : selected		? NkColor{255, 255, 255, 255}
												: ctx.theme.text;
			if (ctx.font && ctx.font->Valid()) {
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 6.f, CenteredBaseline(ctx, r)}, label, lc,
								 -1.f, 0.f, LabelEnd(label));
			}

			return clicked;
		}

		bool SelectItem(NkGuiContext &ctx, const char *label) noexcept {
			const int32 idx = ctx.selIdx++;
			const float32 h = ctx.ItemHeight();
			const NkRect r = ctx.NextItemRect(0.f, h);
			const NkGuiId id = ctx.GetId(label);

			bool hov = false, held = false;
			const bool clicked =
				ctx.ButtonBehavior(id, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
			if (clicked)
				ctx.ApplySelectClick(idx);

			const bool selected = ctx.selMask && idx >= 0 && idx < ctx.selCount && ctx.selMask[idx];
			const bool focused = (ctx.activeSelList == ctx.curSelList) && (idx == ctx.selFocus);

			if (selected)
				ctx.DL().AddRectFilled(r, ctx.theme.selection, 3.f);
			else if (hov)
				ctx.DL().AddRectFilled(r, ctx.theme.header, 3.f);
			if (focused)
				ctx.DL().AddRect(r, ctx.theme.accent, 1.5f, 3.f); // liseré de focus clavier

			const NkColor lc = ctx.IsDisabled() ? ctx.theme.textDisabled
							   : selected		? NkColor{255, 255, 255, 255}
												: ctx.theme.text;
			if (ctx.font && ctx.font->Valid()) {
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 8.f, CenteredBaseline(ctx, r)}, label, lc,
								 -1.f, 0.f, LabelEnd(label));
			}

			return clicked;
		}

		// Élément sélectionnable RENOMMABLE (double-clic / F2 → édition inline).
		// `idStr` = identifiant STABLE (ne change pas quand on édite le libellé).
		// `label` = tampon mutable (le rename écrit dedans). Entrée valide,
		// Échap annule (restaure la sauvegarde). Retourne true au clic de sélection.
		bool SelectItemEditable(NkGuiContext &ctx, const char *idStr, char *label, int32 bufSize,
								bool allowRename) noexcept {
			if (!label || bufSize <= 1)
				return false;
			const int32 idx = ctx.selIdx++;
			const float32 h = ctx.ItemHeight();
			const NkRect r = ctx.NextItemRect(0.f, h);
			const NkGuiId id = ctx.GetId(idStr);

			// ── Mode renommage : on dessine l'éditeur de texte à la place ─────
			if (ctx.renameId == id) {
				const bool clickAway = ctx.input.mouseClicked[0] && !NkGuiRectContains(r, ctx.input.mousePos);
				ctx.inputId = id;			   // garde le focus sur l'éditeur
				ctx.inputClickConsumed = true; // empêche EndFrame de défocaliser
				const bool submitted = TextEditField(ctx, r, label, bufSize, true);
				if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Escape)) {
					int32 n = 0;
					while (n < bufSize - 1 && ctx.renameBackup[n]) {
						label[n] = ctx.renameBackup[n];
						++n;
					}

					label[n] = '\0';
					ctx.renameId = NKGUI_ID_NONE;
					ctx.inputId = NKGUI_ID_NONE;
				} else if (submitted || clickAway) { // Entrée / clic ailleurs = valide
					ctx.renameId = NKGUI_ID_NONE;
					ctx.inputId = NKGUI_ID_NONE;
				}

				return false;
			}

			bool hov = false, held = false;
			const bool clicked =
				ctx.ButtonBehavior(id, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
			if (clicked)
				ctx.ApplySelectClick(idx);

			const bool selected = ctx.selMask && idx >= 0 && idx < ctx.selCount && ctx.selMask[idx];
			const bool focused = (ctx.activeSelList == ctx.curSelList) && (idx == ctx.selFocus);

			// Double-clic OU Maj+Entrée sur l'item focalisé → entrer en renommage
			// (sauf si l'appelant refuse via allowRename=false).
			const bool startRename =
				(hov && ctx.input.mouseDoubleClicked[0]) ||
				(focused && ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Enter) && ctx.input.shiftDown);
			if (startRename && allowRename && !ctx.IsDisabled()) {
				ctx.renameId = id;
				ctx.inputId = id;
				int32 len = 0;
				while (len < bufSize - 1 && label[len])
					++len;
				ctx.inputCaret = len;
				ctx.inputScroll = 0.f;
				int32 n = 0;

				while (n < 127 && label[n]) {
					ctx.renameBackup[n] = label[n];
					++n;
				}

				ctx.renameBackup[n] = '\0';
			}

			if (selected)
				ctx.DL().AddRectFilled(r, ctx.theme.selection, 3.f);
			else if (hov)
				ctx.DL().AddRectFilled(r, ctx.theme.header, 3.f);
			if (focused)
				ctx.DL().AddRect(r, ctx.theme.accent, 1.5f, 3.f);

			const NkColor lc = ctx.IsDisabled() ? ctx.theme.textDisabled
							   : selected		? NkColor{255, 255, 255, 255}
												: ctx.theme.text;
			if (ctx.font && ctx.font->Valid()) {
				ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 8.f, CenteredBaseline(ctx, r)}, label, lc,
								 -1.f, 0.f, LabelEnd(label));
			}

			return clicked;
		}

		int32 TabBarEx(NkGuiContext &ctx, const char *id, const char *const *labels, int32 count,
					   const bool *enabled) noexcept {
			return TabBarOriented(ctx, id, labels, count, enabled, false);
		}

		// ═══════════════════════════════════════════════════════════════════
		//  UNE SEULE BARRE, DEUX ORIENTATIONS (2026-09-28)
		// ═══════════════════════════════════════════════════════════════════
		//  Rodolf : « on a déjà des onglets horizontaux, on doit aussi avoir des
		//  onglets verticaux ».
		//
		//  🔴 UNE OPTION, PAS UNE SECONDE FONCTION. Écrire `TabBarVertical` à
		//     côté aurait donné deux dessins d'onglet, deux gestions de sélection
		//     et deux jeux de couleurs — et le jour où l'onglet actif change
		//     d'apparence, une seule des deux suivrait. C'est la faute que ce
		//     dépôt nomme : *deux chemins qui peignent le même widget*.
		//
		//  ⚠️ CE QUI CHANGE EST LA GÉOMÉTRIE ET LE LISERÉ, RIEN D'AUTRE :
		//     · horizontal → largeur = texte, liseré EN BAS ;
		//     · vertical   → largeur = celle de la région, liseré À GAUCHE.
		//     Le liseré d'un onglet vertical posé en bas se lirait comme une
		//     séparation entre deux onglets, pas comme un état.
		//
		//  ⚠️ ET LE COMPORTEMENT NE BOUGE PAS D'UNE LIGNE : même `ButtonBehavior`,
		//     même `GetTabIndex`/`SetTabIndex`, mêmes jetons de thème. Un onglet
		//     vertical est un onglet.
		// ═══════════════════════════════════════════════════════════════════
		//  LA BARRE D'ONGLETS COMPLETE -- `TabBar`, `TabBarEx` et
		//  `TabBarOriented` ne sont que des portes vers celle-ci.
		// ═══════════════════════════════════════════════════════════════════
		//  Rodolf, 28/09 : « ce tiroir est aussi un ensemble de fenetres, dont
		//  les onglets verticaux ont ete remplaces par les pastilles ».
		//
		//  🔴 ET LE RAIL LE PROUVAIT A SA MANIERE : il refaisait a la main la
		//     geometrie, le survol, la selection et l'infobulle d'une barre
		//     d'onglets -- sans jamais rien emettre dans le releve. Les
		//     pastilles n'etaient donc mesurables par PERSONNE : ni leur etat,
		//     ni leur place, ni laquelle etait ouverte.
		//
		//  ⚠️ TROIS CHOSES MANQUAIENT A LA BARRE pour pouvoir etre le rail, et
		//     aucune n'est du confort : la PASTILLE (un carre dont l'appelant
		//     peint le contenu), le REFERMABLE (cliquer l'actif deselectionne
		//     -- un tiroir se referme par sa propre pastille) et la SELECTION
		//     DETENUE PAR L'APPELANT (la coquille possede deja `mRailOuvert` et
		//     le sauvegarde ; une seconde verite aurait diverge au premier
		//     rechargement).
		int32 TabBarOpt(NkGuiContext &ctx, const char *id, const char *const *labels, int32 count, const bool *enabled,
						const NkGuiTabBarOptions &opt) noexcept {
			if (count <= 0)
				return opt.closable ? -1 : 0;
			const NkGuiId bar = ctx.GetId(id);
			const bool badge = (opt.side > 0.f);

			// ⚠️ LA SELECTION A DEUX PROPRIETAIRES POSSIBLES, ET UN SEUL A LA
			//    FOIS. Quand l'appelant l'impose, la barre ne la memorise PAS :
			//    elle lirait sa propre copie perimee a l'image suivante.
			int32 sel;
			if (opt.forcedSelection != -2) {
				sel = opt.forcedSelection;
			} else {
				sel = ctx.GetTabIndex(bar);
				if (sel < 0 || sel >= count) {
					if (opt.closable) {
						sel = -1;
					} else {
						sel = 0;
						ctx.SetTabIndex(bar, 0);
					}
				}
			}

			const float32 h = badge ? opt.side : ctx.ItemHeight();
			const float32 gap = (opt.gap > 0.f) ? opt.gap : 4.f;

			for (int32 i = 0; i < count; ++i) {
				const bool en = (enabled == nullptr) || enabled[i];
				const char *lib = labels ? labels[i] : "";
				const float32 tw =
					badge ? opt.side
						  : (((ctx.font && ctx.font->Valid()) ? ctx.font->MeasureWidth(lib, LabelEnd(lib)) : 40.f) +
							 22.f);
				if (!opt.vertical && i > 0)
					ctx.SameLine(gap);
				// En vertical on ne pose PAS de `SameLine` : chaque onglet prend
				// sa ligne. Sa largeur est celle de la region (-1.f) pour que la
				// colonne soit droite -- sauf en PASTILLE, ou elle est carree.
				const NkRect r = (opt.vertical && !badge) ? ctx.NextItemRect(-1.f, h) : ctx.NextItemRect(tw, h);
				const NkGuiId tid = NkGuiHashStr(lib && *lib ? lib : id, bar + (NkGuiId)(i + 1));

				bool hov = false, held = false;
				if (en) {
					if (ctx.ButtonBehavior(tid, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held)) {
						// ⚠️ REFERMABLE : cliquer l'onglet ACTIF le deselectionne.
						//    Sans ce test, une pastille ouverte se rouvrirait a
						//    chaque clic et le tiroir ne se fermerait jamais.
						const bool alreadyActive = (sel == i);
						sel = (opt.closable && alreadyActive) ? -1 : i;
						if (opt.forcedSelection == -2)
							ctx.SetTabIndex(bar, sel);
					}
				}

				const bool selected = (i == sel);
				if (badge) {
					// Fond d'ETAT seulement : le contenu vient de l'appelant.
					if (selected) {
						NkColor veil = ctx.theme.accent;
						veil.a = 34; // ~13 %, la pilule de la maquette
						ctx.DL().AddRectFilled(r, veil, 4.f);
					} else if (en && hov) {
						ctx.DL().AddRectFilled(r, ctx.theme.buttonHover, 4.f);
					}
				} else {
					const NkColor bg = selected
										   ? (ctx.theme.tabActiveIsWindowBg ? ctx.theme.bgPrimary : ctx.theme.panel)
									   : (en && hov) ? ctx.theme.buttonHover
													 : ctx.theme.button;
					ctx.DL().AddRectFilled(r, bg, 4.f);
					if (selected) {
						if (opt.vertical)
							ctx.DL().AddRectFilled({r.x, r.y, 3.f, r.h}, ctx.theme.accent);
						else
							ctx.DL().AddRectFilled({r.x, r.y + r.h - 3.f, r.w, 3.f}, ctx.theme.accent);
					} else {
						ctx.DL().AddRect(r, ctx.theme.border, 1.f, 4.f);
					}
				}

				// 🔴 L'ONGLET SE NOTE, ET IL NE SE NOTAIT PAS. Mesure du 28/09 :
				//    une sonde qui cherchait les onglets d'une `TabBar` montee
				//    depuis un document en trouvait **ZERO** -- la nature
				//    `Onglet` existait dans l'enumeration du releve et **aucune
				//    ligne ne l'emettait**. Un widget absent du releve ne peut
				//    etre mesure par personne : ni son orientation, ni son etat,
				//    ni sa place. Les pastilles du rail en heritent aujourd'hui.
				// ⚠️ L'ETAT COMPLET, PAS SEULEMENT LA SELECTION : un onglet grise
				//    et un onglet non selectionne se ressemblent au compteur, et
				//    c'est justement la difference qu'un critere doit pouvoir
				//    lire.
				NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Tab, tid, lib, r,
							static_cast<uint16>((selected ? NK_GUI_STATE_SELECTED : 0) |
												(en ? 0 : NK_GUI_STATE_DISABLED) | (hov ? NK_GUI_STATE_HOVERED : 0)));
				if (opt.icon) {
					opt.icon(ctx, r, i, selected, en && hov, opt.iconUser);
				} else {
					const NkColor lc = !en		  ? ctx.theme.textDisabled
									   : selected ? ctx.theme.text
												  : NkColor{180, 185, 196, 255};
					// ⚠️ EN COLONNE LE LIBELLE EST A GAUCHE, PAS CENTRE : une
					//    colonne de libelles centres ne s'aligne sur rien et se
					//    lit mal des que les longueurs different. Il laisse la
					//    place du lisere.
					if (opt.vertical && ctx.font && ctx.font->Valid())
						ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 10.f, CenteredBaseline(ctx, r)},
										 lib, lc, r.w - 14.f, 0.f, LabelEnd(lib));
					else
						DrawCenteredLabel(ctx, r, lib, lc);
				}

				// L'infobulle, quand l'appelant en fournit une.
				if (opt.tooltips && opt.tooltips[i] && *opt.tooltips[i] && hov)
					SetTooltip(ctx, opt.tooltips[i]);
			}

			return sel;
		}

		// La porte « orientation » : elle ne fait plus que remplir les options.
		int32 TabBarOriented(NkGuiContext &ctx, const char *id, const char *const *labels, int32 count,
							 const bool *enabled, bool vertical) noexcept {
			NkGuiTabBarOptions opt;
			opt.vertical = vertical;
			return TabBarOpt(ctx, id, labels, count, enabled, opt);
		}

		int32 TabBar(NkGuiContext &ctx, const char *id, const char *const *labels, int32 count) noexcept {
			return TabBarEx(ctx, id, labels, count, nullptr);
		}

		int32 TabBarEditable(NkGuiContext &ctx, const char *id, char *const *labels, int32 count, int32 labelBufSize,
							 const bool *enabled, const bool *allowRename) noexcept {
			if (count <= 0 || labelBufSize <= 1)
				return 0;
			const NkGuiId bar = ctx.GetId(id);
			int32 sel = ctx.GetTabIndex(bar);

			if (sel < 0 || sel >= count) {
				sel = 0;
				ctx.SetTabIndex(bar, 0);
			}

			const float32 h = ctx.ItemHeight();

			for (int32 i = 0; i < count; ++i) {
				const bool en = (enabled == nullptr) || enabled[i];
				const bool canRn = (allowRename == nullptr) || allowRename[i];
				// ID STABLE par index (≠ libellé, qui change au renommage).
				NkGuiId tid = bar ^ static_cast<uint32>(i + 1);
				tid *= 16777619u;
				if (!tid)
					tid = 1u;
				const float32 labW =
					(ctx.font && ctx.font->Valid()) ? ctx.font->MeasureWidth(labels[i], LabelEnd(labels[i])) : 40.f;
				const float32 tw = labW + 22.f;
				if (i > 0)
					ctx.SameLine(4.f);

				// ── Onglet en cours de renommage : éditeur inline ─────────────
				if (ctx.renameId == tid) {
					const float32 ew = (tw > 90.f) ? tw : 90.f;
					const NkRect r = ctx.NextItemRect(ew, h);
					const bool clickAway = ctx.input.mouseClicked[0] && !NkGuiRectContains(r, ctx.input.mousePos);
					ctx.inputId = tid;
					ctx.inputClickConsumed = true;
					const bool submitted = TextEditField(ctx, r, labels[i], labelBufSize, true);

					if (ctx.input.KeyPressed(NkGuiKey::NK_GuiKey_Escape)) {
						int32 n = 0;
						while (n < labelBufSize - 1 && ctx.renameBackup[n]) {
							labels[i][n] = ctx.renameBackup[n];
							++n;
						}

						labels[i][n] = '\0';
						ctx.renameId = NKGUI_ID_NONE;
						ctx.inputId = NKGUI_ID_NONE;
					} else if (submitted || clickAway) {
						ctx.renameId = NKGUI_ID_NONE;
						ctx.inputId = NKGUI_ID_NONE;
					}

					continue;
				}

				const NkRect r = ctx.NextItemRect(tw, h);
				bool hov = false, held = false;

				if (en) {
					if (ctx.ButtonBehavior(tid, r, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held)) {
						sel = i;
						ctx.SetTabIndex(bar, i);
					}
				}

				// Double-clic → renommer (sauf refus).
				if (en && canRn && hov && ctx.input.mouseDoubleClicked[0]) {
					ctx.renameId = tid;
					ctx.inputId = tid;
					int32 l = 0;
					while (l < labelBufSize - 1 && labels[i][l])
						++l;
					ctx.inputCaret = l;
					ctx.inputScroll = 0.f;
					int32 n = 0;

					while (n < 127 && labels[i][n]) {
						ctx.renameBackup[n] = labels[i][n];
						++n;
					}

					ctx.renameBackup[n] = '\0';
				}

				const bool selected = (i == sel);
				const NkColor bg = selected ? (ctx.theme.tabActiveIsWindowBg ? ctx.theme.bgPrimary : ctx.theme.panel)
								   : (en && hov) ? ctx.theme.buttonHover
												 : ctx.theme.button;
				ctx.DL().AddRectFilled(r, bg, 4.f);
				if (selected)
					ctx.DL().AddRectFilled({r.x, r.y + r.h - 3.f, r.w, 3.f}, ctx.theme.accent);
				else
					ctx.DL().AddRect(r, ctx.theme.border, 1.f, 4.f);
				const NkColor lc = !en		  ? ctx.theme.textDisabled
								   : selected ? ctx.theme.text
											  : NkColor{180, 185, 196, 255};
				DrawCenteredLabel(ctx, r, labels[i], lc);
			}

			return sel;
		}

