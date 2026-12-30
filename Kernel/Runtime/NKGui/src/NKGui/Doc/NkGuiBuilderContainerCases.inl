/**
 * @file NkGuiBuilderContainerCases.inl
 * @brief Le monteur, les rôles conteneurs : fenêtre, panneau, zone défilable, groupe, boîtes verticale et
 *        horizontale.
 * @note Morceau de NkGuiBuilder.h (découpé le 30/12/2026), inclus à sa place dans le switch des rôles de NkGuiBuilder::MountBlock ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

						// ── CONTENEURS ───────────────────────────────────────
						case NkGuiRole::NK_GuiRole_Window:
						case NkGuiRole::NK_GuiRole_Panel: {
							// Le fond, puis le contenu. `BeginPanel` n'est pas ouvert ici : voir
							// l'en-tete du fichier.
							NkRect r = pl.placed ? pl.rect : CurrentRegion(ctx, w);
							// ⚠️ UN CONTENEUR ABSOLU QUI VIT DANS UN FLUX PART DU CURSEUR, pas du
							//    bord de la region. Sans cette ligne il reprendrait TOUTE la region
							//    de son parent et se peindrait par-dessus ses freres deja poses --
							//    un chevauchement que personne n'a demande. Il ne peut pas, lui,
							//    porter de `pos` : son parent est en flux, et le validateur le
							//    refuse. Le curseur est donc la seule chose qui dise ou il commence.
							if (!pl.placed && childrenAbsolute) {
								r.w = ctx.layout.region.w - (ctx.layout.cursor.x - ctx.layout.region.x);
								r.h = ctx.layout.region.h - (ctx.layout.cursor.y - ctx.layout.region.y);
								r.x = ctx.layout.cursor.x;
								r.y = ctx.layout.cursor.y;
							}
							// ── LA TAILLE RELATIVE : « 16 % de mon parent, au minimum 180 px » ──
							// Un conteneur qui declare `sizeRel` DECOUPE son rectangle dans le flux
							// du parent par la porte que NKGui a deja (`NextItemRect`) : c'est elle
							// qui sait avancer le curseur en X dans une HBox et en Y ailleurs. En
							// ecrire une seconde aurait fait deux verites sur la meme chose.
							const NkGuiRelSize rel = NkGuiReadRelativeSize(w, ctx.layout.region);
							bool splitRel = false;
							if (!pl.placed && (rel.aW || rel.aH)) {
								r = ctx.NextItemRect(rel.aW ? rel.w : -1.f, rel.aH ? rel.h : ctx.AvailHeight());
								splitRel = true;
							}
							// ── `size` SEUL, DANS UN FLUX ────────────────────────────────
							// ⚠️ SEPTIEME ABANDON SILENCIEUX, ET CELUI-CI SE VOYAIT EN PIXELS.
							//    `NkGuiReadPlacement` ne rend `pose` QUE s'il a lu un `pos` ; en
							//    flux il n'y en a pas, donc `CurrentRegion` etait appelee sur un
							//    document sans `pos` -- et sa branche `pos`+`size` ne pouvait
							//    JAMAIS s'executer. Autrement dit `size` sur un conteneur en flux
							//    etait lu par PERSONNE, et deux `Panel { size = ... }` dans une
							//    `VBox` prenaient tous les deux TOUTE la region : le second
							//    repeignait le premier, exactement. C'est le defaut que Rodolf a
							//    demande de corriger le 27/09.
							//
							// ⚠️ ET ON PASSE PAR `NextItemRect`, PAS PAR UNE ARITHMETIQUE A NOUS.
							//    C'est elle qui sait avancer le curseur en X dans une HBox et en Y
							//    ailleurs ; ecrire le calcul ici aurait fait deux verites sur « ou
							//    commence le frere suivant », et elles auraient fini par diverger.
							NkRect rSize;
							if (!pl.placed && !splitRel && !childrenAbsolute && FlowSize(ctx, w, rSize)) {
								r = rSize;
								splitRel = true; // le contenu vit DANS ce rectangle
								++report.containersFlowSize;
							} else if (!pl.placed && !splitRel && !childrenAbsolute) {
								// ⚠️ ON NE CHANGE PAS SA GEOMETRIE, ON LA COMPTE. Un conteneur qui
								//    ne dit ni `size` ni `sizeRel` veut dire « tout ce qui reste » :
								//    c'est un sens legitime pour le DERNIER, et une ambiguite des
								//    qu'il a un frere. Le faire partir du curseur aurait rogne le
								//    `Window` racine de TOUS les documents du corpus (le curseur y
								//    est deja decale de la marge du theme), c'est-a-dire casser dix
								//    fichiers valides pour en reparer un mal ecrit. On NOMME donc le
								//    cas au lieu de deviner : `containersWithoutSize` le rend visible
								//    dans le rapport, et le document se corrige avec un `size`.
								++report.containersWithoutSize;
							}
							// ⚠️ LE VOILE D'UNE MODALE, PEINT AVANT LE FOND.
							//    `modal` etait DECLARE par le format (doc 7 §3.6) et lu par PERSONNE :
							//    ni le monteur, ni le validateur au-dela du type. Une propriete que
							//    rien ne lit est une promesse que le fichier fait et que l'outil ne
							//    tient pas. C'est aussi la reponse a « boite de dialogue » : ce n'est
							//    pas un role a inventer, c'est `Window { modal = true }`, que le
							//    document 7 §4 avait deja tranche (« la modalite est une PROPRIETE »).
							//    ⚠️ LA COULEUR EST CELLE QUE LE KIT A DEJA CHOISIE pour ses dialogues
							//       (`NkEditorModal.h` : `NkColor{0, 0, 0, 120}`). En prendre une autre
							//       aurait donne deux voiles differents pour la meme idee.
							if (NkGBoolean(w, "modal", false)) {
								++report.modals;
								ctx.DL().AddRectFilled(ctx.layout.region, NkColor{0, 0, 0, 120});
							}
							// ═══════════════════════════════════════════════════════
							//  LA FENETRE SE DEPLACE PAR SA BARRE DE TITRE (26/09)
							// ═══════════════════════════════════════════════════════
							//  Rodolf : « des dialog box deplacable, bref la totale ». Le voile
							//  modal existait, le titre se peignait -- et la fenetre etait CLOUEE.
							//
							//  ⚠️ LE DEPLACEMENT VIT DANS L'ETAT DU MONTAGE, PAS DANS LE DOCUMENT.
							//     Meme regle que le `ratio` d'un `Splitter` et que le pli d'un
							//     `Expander` : le fichier donne la position INITIALE, le geste la
							//     deplace, et rien n'est reecrit sur le disque. Un document qui
							//     reimposerait son `pos` a chaque image ramenerait la fenetre sous
							//     le doigt de qui la traine.
							//
							//  ⚠️ IL FAUT UNE PRISE, ET C'EST LA BARRE DE TITRE. Traîner par
							//     n'importe quel point du fond rendrait la fenetre impossible a
							//     utiliser : chaque clic manque sur un widget deviendrait un
							//     deplacement. Une fenetre SANS titre reste donc fixe -- et ce
							//     n'est pas un oubli, c'est qu'elle n'offre aucune prise.
							//
							//  ⚠️ `NoMove` EST MAINTENANT APPLIQUE, donc il ne se compte plus.
							//     Les quatre autres parlent de gestes que ce monteur n'a toujours
							//     pas (fermer, replier, defiler, redimensionner) : eux restent
							//     comptes. *Un drapeau tenu et un drapeau compte ne doivent jamais
							//     tomber dans le meme chiffre.*
							const NkString titleWindow = NkGText(w, "title", "");
							const bool withoutBar = NkGuiFlag(w, "NoTitleBar");
							const bool aBar = !withoutBar && titleWindow.Size() > 0 && ctx.font && ctx.font->Valid();
							const bool movable = pl.placed && aBar && !NkGuiFlag(w, "NoMove");
							if (movable && e) {
								// Le deplacement deja acquis, avant tout dessin : la fenetre se
								// peint LA OU ELLE EST, pas la ou le document l'avait mise.
								r.x += e->move.x;
								r.y += e->move.y;
								const NkRect bar{r.x, r.y, r.w, ctx.ItemHeight()};
								const NkGuiId idWin = ctx.GetId(id.CStr());
								bool hovF = false, heldF = false;
								ctx.ButtonBehavior(idWin, bar, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
												   &hovF, &heldF);
								if (ctx.activeId == idWin) {
									// ⚠️ UN CUMUL DE DELTAS, PAS UNE POSITION ABSOLUE. Le
									//    `Splitter` derive sa valeur de la position absolue parce
									//    qu'un ratio doit suivre le curseur meme si la zone change
									//    de taille. Ici c'est l'inverse : sans la PRISE (l'ecart
									//    entre le curseur et le coin au moment de l'appui), une
									//    position absolue ferait sauter la fenetre pour coller son
									//    coin sous le curseur au premier pixel de geste.
									r.x += ctx.input.mouseDelta.x;
									r.y += ctx.input.mouseDelta.y;
									e->move.x += ctx.input.mouseDelta.x;
									e->move.y += ctx.input.mouseDelta.y;
									++report.movedWindows;
								}
							}
							{
								static const char *kInteraction[] = {"NoResize", "NoClose", "NoCollapse",
																	 "NoScrollbar"};
								for (uint32 fi = 0; fi < 4u; ++fi)
									if (NkGuiFlag(w, kInteraction[fi]))
										++report.unappliedFlags;
								// `NoMove` ne se compte que s'il n'a rien a empecher : sur une
								// fenetre qui n'etait de toute facon pas deplacable, il reste une
								// promesse que personne ne tient.
								if (NkGuiFlag(w, "NoMove") && !(pl.placed && aBar))
									++report.unappliedFlags;
							}
							PanelBackground(ctx, r);
							// ⚠️ PAR-DESSUS, ET AVANT LES ENFANTS. Le fond du theme est peint d'abord
							//    (il porte l'ombre et le contour que la primitive dessine) ; la couleur
							//    du document le recouvre. Peindre a la place aurait fait disparaitre ce
							//    que la primitive ajoute autour.
							if (app.aBackground) {
								ctx.DL().AddRectFilled(r, app.background,
													   app.radius >= 0.f ? app.radius : ctx.theme.rounding);
								++report.paintedAppearances;
							}
							// P11 : SUR LE RECTANGLE DU CONTENEUR, et ici parce que ce
							// `case` REND LA MAIN : le bloc generique d'apres le
							// `switch` ne le verrait jamais. C'est ce qu'une premiere
							// version a mesure : 0 pixel de difference sur un `Panel`
							// hachure, alors que c'est LE cas que la specification
							// demande (« une proposition non appliquee »).
							if (app.aHatches) {
								NkGuiHatch(ctx.DL(), r, ctx.theme.textMuted);
								++report.paintedAppearances;
							}

							// ⚠️ LE `title` DU FICHIER ETAIT PERDU. Le monteur n'ouvre
							//    pas `BeginPanel` (voir l'en-tete du fichier), mais ne
							//    pas ouvrir un conteneur n'est pas une raison de jeter
							//    ce que le document ecrit. Il est peint a la main, au
							//    meme endroit qu'une barre de titre.
							// Le titre et sa barre ont ete lus plus haut : la PRISE du
							// deplacement doit exister avant qu'on peigne quoi que ce soit.
							const NkString &title = titleWindow;
							const bool aTitle = aBar;
							if (aTitle) {
								const NkVec2 corner{r.x + ctx.layout.padding, r.y + ctx.layout.padding * 0.5f};
								(void)TextAt(ctx, corner, title.CStr());
							}
							Note(ctx, report, id, t, r, depth, true, horizontal, &ctx.layout.region);
							// ── OUVRIR UNE REGION, OU NON ─────────────────────────
							// ⚠️ STRICTEMENT ADDITIF, ET C'EST CETTE CONDITION QUI LE GARANTIT. Un
							//    conteneur qui n'est ni POSE ni ABSOLU se comporte EXACTEMENT comme
							//    avant : le contenu reste dans le flux du parent, le titre pousse le
							//    curseur exterieur. C'est ce qui laisse les dix `.nkgui` valides du
							//    corpus rendre le meme pixel qu'hier -- mesure, pas espere.
							//
							// ⚠️ ET `BeginLayout` N'A PAS DE PILE. On sauve `ctx.layout` par valeur et
							//    on le repose : c'est exactement ce que NKGui fait deja pour ses popups
							//    (`popupSaved[PopupMax]`, un `NkGuiLayout` par niveau). On reprend son
							//    procede plutot que d'en inventer un second.
							const bool openRegion = pl.placed || childrenAbsolute || splitRel;
							if (openRegion) {
								const NkGuiLayout saved = ctx.layout;
								ctx.BeginLayout(r);
								if (aTitle)
									ctx.layout.cursor.y += ctx.ItemHeight();
								MountBody(ctx, w, state, report, depth + 1u, false, childrenAbsolute, hooks);
								ctx.layout = saved;
							} else {
								if (aTitle)
									ctx.layout.cursor.y += ctx.ItemHeight();
								MountBody(ctx, w, state, report, depth + 1u, false, childrenAbsolute, hooks);
							}
							++report.mounted;
							return;
						}
						// ── LA ZONE DEFILANTE ────────────────────────────────
						// Le format la connait depuis toujours (`axis`, `always`) ; le monteur,
						// non -- et son contenu etait donc EMPORTE. `BeginChild` est la brique
						// que NKGui a deja : elle rogne son contenu, tient la molette et pose
						// une barre de defilement. On ne reecrit rien.
						//
						// ⚠️ `axis` EST LU, ET IL NE PEUT PAS TOUT DIRE. `BeginChild` defile
						//    TOUJOURS verticalement et prend l'horizontal EN PLUS ; il n'existe
						//    pas de mode « horizontal SEUL ». `axis = Horizontal` active donc
						//    les deux, et ce n'est pas exactement ce que le document demande.
						//    On l'ecrit ici plutot que de laisser croire a une fidelite qu'on
						//    n'a pas -- le jour ou NKGui saura l'horizontal seul, la ligne a
						//    changer est celle-ci.
						//
						// ⚠️ ET SI `BeginChild` REFUSE, ON MONTE QUAND MEME LE CONTENU, en flux.
						//    Un `return` sec ici aurait reintroduit, pour ce seul role, le defaut
						//    que ce lot corrige : perdre le sous-arbre sans le dire.
						case NkGuiRole::NK_GuiRole_Scroll: {
							const NkString ax = NkGText(w, "axis", "Vertical");
							const bool horiz = NkGWordEqual(NkStringView(ax.CStr()), "Horizontal") ||
											   NkGWordEqual(NkStringView(ax.CStr()), "Both");
							NkRect r = pl.placed ? pl.rect : ctx.layout.region;
							if (!pl.placed) {
								// Comme un groupe absolu pose dans un flux : on part du curseur,
								// jamais du bord de la region, sinon la zone recouvre ses aines.
								r.w -= (ctx.layout.cursor.x - r.x);
								r.h -= (ctx.layout.cursor.y - r.y);
								r.x = ctx.layout.cursor.x;
								r.y = ctx.layout.cursor.y;
							}
							if (BeginChild(ctx, lbl, r, true, horiz)) {
								MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
								EndChild(ctx);
							} else {
								MountBody(ctx, w, state, report, depth + 1u, horizontal, parentAbsolute, hooks);
							}
							Note(ctx, report, id, t, r, depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Group: {
							// ⚠️ UN `Group` PEUT DECLARER `placement = absolute` -- c'est l'un des
							//    trois conteneurs NEUTRES (avec `Window` et `Panel`). Une `VBox` ne le
							//    peut pas : son NOM dit deja son agencement.
							if (pl.placed || childrenAbsolute) {
								NkRect r = pl.placed ? pl.rect : ctx.layout.region;
								if (!pl.placed) {
									// Meme raison que pour `Window`/`Panel` : un groupe absolu pose
									// dans un flux part du curseur, jamais du bord de la region.
									r.w -= (ctx.layout.cursor.x - r.x);
									r.h -= (ctx.layout.cursor.y - r.y);
									r.x = ctx.layout.cursor.x;
									r.y = ctx.layout.cursor.y;
								}
								const NkGuiLayout saved = ctx.layout;
								ctx.BeginLayout(r);
								MountBody(ctx, w, state, report, depth + 1u, horizontal, childrenAbsolute, hooks);
								ctx.layout = saved;
								Note(ctx, report, id, t, r, depth, true, horizontal, &ctx.layout.region);
								++report.mounted;
								return;
							}
							// `size` en flux, par la meme porte que les boites.
							NkRect rGT;
							if (MountInSize(ctx, w, pl, report, rGT, [&]() {
									BeginGroup(ctx);
									MountBody(ctx, w, state, report, depth + 1u, horizontal, false, hooks);
									EndGroup(ctx);
								})) {
								Note(ctx, report, id, t, rGT, depth, true, horizontal, &ctx.layout.region);
								++report.mounted;
								return;
							}
							const NkVec2 c0 = ctx.layout.cursor;
							BeginGroup(ctx);
							MountBody(ctx, w, state, report, depth + 1u, horizontal, false, hooks);
							EndGroup(ctx);
							Note(ctx, report, id, t, BlockConsumed(ctx, c0), depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_V_Box: {
							const float32 gap = NkGA(w, "gap") ? NkGCount(w, "gap", -1.f) : -1.f;
							// ⚠️ UNE BOITE SE POSE, MAIS NE DECLARE PAS `placement`. Son NOM dit
							//    deja son agencement, et le validateur refuse `placement` sur elle
							//    (propriete hors schema). Elle se pose quand SON parent est absolu,
							//    et ses enfants a elle restent en FLUX : c'est exactement la toolbox
							//    de Rodolf -- posee dans une fenetre, boutons alignes tout seuls.
							if (pl.placed) {
								const NkGuiLayout saved = ctx.layout;
								ctx.BeginLayout(pl.rect);
								BeginVBox(ctx, gap);
								MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
								EndVBox(ctx);
								ctx.layout = saved;
								Note(ctx, report, id, t, pl.rect, depth, true, horizontal, &ctx.layout.region);
								++report.mounted;
								return;
							}
							// ── `size` EN FLUX : la boite se CONFINE ────────────────────
							// Sans cela, une `VBox { size = (180, 50) }` prenait tout le
							// reste de la region et son frere partait du curseur qu'elle
							// avait laisse : c'est-a-dire ailleurs que sous elle des que le
							// contenu etait plus court que la taille demandee.
							NkRect rVB;
							if (MountInSize(ctx, w, pl, report, rVB, [&]() {
									BeginVBox(ctx, gap);
									MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
									EndVBox(ctx);
								})) {
								Note(ctx, report, id, t, rVB, depth, true, horizontal, &ctx.layout.region);
								++report.mounted;
								return;
							}
							const NkVec2 c0 = ctx.layout.cursor;
							BeginVBox(ctx, gap);
							MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
							EndVBox(ctx);
							Note(ctx, report, id, t, BlockConsumed(ctx, c0), depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_H_Box: {
							const float32 gap = NkGA(w, "gap") ? NkGCount(w, "gap", -1.f) : -1.f;
							// ⚠️ UNE BOITE SE POSE, MAIS NE DECLARE PAS `placement`. Son NOM dit
							//    deja son agencement, et le validateur refuse `placement` sur elle
							//    (propriete hors schema). Elle se pose quand SON parent est absolu,
							//    et ses enfants a elle restent en FLUX : c'est exactement la toolbox
							//    de Rodolf -- posee dans une fenetre, boutons alignes tout seuls.
							if (pl.placed) {
								const NkGuiLayout saved = ctx.layout;
								ctx.BeginLayout(pl.rect);
								BeginHBox(ctx, gap);
								MountBody(ctx, w, state, report, depth + 1u, true, false, hooks);
								EndHBox(ctx);
								ctx.layout = saved;
								Note(ctx, report, id, t, pl.rect, depth, true, horizontal, &ctx.layout.region);
								++report.mounted;
								return;
							}
							// Meme regle que la `VBox`, et par la MEME fonction : une
							// seconde ecriture du calcul aurait pu diverger sur l'axe.
							NkRect rHB;
							if (MountInSize(ctx, w, pl, report, rHB, [&]() {
									BeginHBox(ctx, gap);
									MountBody(ctx, w, state, report, depth + 1u, true, false, hooks);
									EndHBox(ctx);
								})) {
								Note(ctx, report, id, t, rHB, depth, true, horizontal, &ctx.layout.region);
								++report.mounted;
								return;
							}
							const NkVec2 c0 = ctx.layout.cursor;
							BeginHBox(ctx, gap);
							MountBody(ctx, w, state, report, depth + 1u, true, false, hooks);
							EndHBox(ctx);
							Note(ctx, report, id, t, BlockConsumed(ctx, c0), depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}

