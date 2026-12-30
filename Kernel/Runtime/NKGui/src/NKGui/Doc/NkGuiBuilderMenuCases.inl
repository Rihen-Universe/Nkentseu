/**
 * @file NkGuiBuilderMenuCases.inl
 * @brief Le monteur, les rôles de menu et les zones dessinées : barre de menus, menu, menu contextuel, élément
 *        de menu, champ de courbe, toile et zone de l'hôte.
 * @note Morceau de NkGuiBuilder.h (découpé le 30/12/2026), inclus à sa place dans le switch des rôles de NkGuiBuilder::MountBlock ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

						// ═════════════════════════════════════════════════════
						//  LES MENUS -- ON APPELLE NKGui, ON NE REDESSINE RIEN
						// ═════════════════════════════════════════════════════
						//  Les trois cas qui suivent ne contiennent PAS UNE SEULE
						//  primitive de dessin, et c'est le point : `BeginMenuBar`,
						//  `BeginMenu` et `MenuItem` existaient. On relie, on n'ecrit pas.
						case NkGuiRole::NK_GuiRole_Menu_Bar: {
							// La bande prend la largeur de sa region et la hauteur d'un
							// item, sauf si le document pose sa taille. `BeginMenuBar` se
							// sert de `rect.h` pour la hauteur des titres : une bande
							// degeneree donnerait des titres invisibles, et le compteur
							// `menuBars` reste alors a zero pour le dire.
							const NkGuiRelSize relB = NkGuiReadRelativeSize(w, ctx.layout.region);
							NkRect band = pl.placed ? pl.rect : ctx.layout.region;
							if (!pl.placed) {
								band.h = relB.aH ? relB.h : ctx.ItemHeight();
								if (relB.aW)
									band.w = relB.w;
							}
							if (!BeginMenuBar(ctx, band))
								break;
							// ═══════════════════════════════════════════════════
							//  LE DEPASSEMENT SE DECLARE, IL NE SE PROGRAMME PAS
							// ═══════════════════════════════════════════════════
							//  Rodolf, 28/09 : « si c'est en C++ comment les
							//  utilisateurs peuvent reproduire ce comportement sur
							//  leurs applications ? pense toujours aux utilisateurs
							//  autres que nous ».
							//
							//  Deux cles sur le noeud `MenuBar`, et rien a ecrire :
							//    `maxMenus`      = nombre de titres toleres dans la
							//                      bande ; au-dela, « … ».
							//    `reserveDroite` = pixels gardes libres a droite --
							//                      la place d'un titre de document
							//                      centre, d'un champ de recherche,
							//                      de ce que l'hote y met.
							//
							//  ⚠️ `reserveDroite` PLUTOT QU'UN `x` ABSOLU, et c'est
							//     delibere : un document ne connait pas la largeur de
							//     la fenetre ou il sera monte. Une abscisse ecrite en
							//     dur serait juste sur l'ecran de l'auteur et fausse
							//     sur celui de l'utilisateur. La reserve se mesure
							//     depuis le bord, donc elle voyage.
							//
							//  ⚠️ ABSENTES = ANCIEN COMPORTEMENT A L'IDENTIQUE.
							//     `maxMenus` vaut -1 (pas de plafond) et la reserve
							//     0 : un document ecrit avant aujourd'hui monte
							//     exactement comme avant. C'est la condition pour que
							//     ce soit un ajout et non une rupture de format.
							{
								const float32 reserved = NkGCount(w, "reserveDroite", 0.f);
								const float32 maxM = NkGCount(w, "maxMenus", -1.f);
								// ⚠️ « NE CHANGE RIEN » S'ECRIT AVEC LA VALEUR COURANTE,
								//    jamais avec un zero : une limite calculee peut
								//    valoir zero ou moins, et un zero-sentinelle
								//    l'aurait alors avalee en silence.
								if (reserved > 0.f || maxM >= 0.f)
									NkGuiMenuBarPolicy(ctx,
													   reserved > 0.f ? (band.x + band.w - reserved) : ctx.menuBarLimit,
													   maxM >= 0.f ? (int32)maxM : -1);
							}
							++report.menuBars;
							// Les titres se posent horizontalement, et c'est `menuBarX`
							// qui les avance -- pas le curseur de mise en page.
							MountBody(ctx, w, state, report, depth + 1u, true, false, hooks);
							EndMenuBar(ctx);
							Note(ctx, report, id, t, band, depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Menu: {
							const NkString lbl = NkGLabel(w, id);
							++report.menus;
							// ⚠️ LE CONTENU D'UN MENU FERME NE SE MONTE PAS, et ce n'est pas
							//    une perte : NKGui ne dessine ses entrees que dans le popup
							//    ouvert. Mais un document dont aucun menu n'est deroule
							//    serait alors indiscernable d'un document dont les menus
							//    sont VIDES -- d'ou `openMenus`, qui separe les deux.
							if (BeginMenu(ctx, lbl.CStr())) {
								++report.openMenus;
								MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
								EndMenu(ctx);
							}
							Note(ctx, report, id, t, ctx.layout.prevItem, depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						// ── P7 : LA COURBE EDITABLE ──────────────────────────
						case NkGuiRole::NK_GuiRole_Curve_Field: {
							const NkString link = NkGText(w, "bind", "");
							const float32 vmin = NkGCount(w, "min", 0.f);
							const float32 vmax = NkGCount(w, "max", 1.f);
							const float32 top = NkGCount(w, "height", 72.f);
							const NkString xLab = NkGText(w, "xLabel", "");
							const NkString yLab = NkGText(w, "yLabel", "");
							const NkRect frame = ctx.NextItemRect(-1.f, top);
							++report.curves;
							NkGuiDrawList &dlC = ctx.DL();
							// Le cadre et la grille d'abord : ils existent meme sans courbe,
							// et c'est ce qui rend une courbe ABSENTE reperable.
							// `track` est le fond que le theme donne deja aux curseurs : un
							// champ de courbe est de la meme famille, et en inventer un
							// second aurait fait deux fonds pour une meme idee.
							dlC.AddRectFilled(frame, ctx.theme.track, ctx.theme.rounding);
							dlC.AddRect(frame, ctx.theme.border, 1.f, ctx.theme.rounding);
							for (uint32 g = 1; g < 4u; ++g) {
								const float32 gy = frame.y + frame.h * ((float32)g / 4.f);
								dlC.AddLine({frame.x + 1.f, gy}, {frame.x + frame.w - 1.f, gy}, ctx.theme.border, 1.f);
							}
							NkVec2 pts[NkGuiMountHooks::kCurvePointsMax];
							uint32 nPts = 0u;
							const bool served = hooks &&
												hooks->BoundCurve(link.Size() > 0 ? link.CStr() : id.CStr(), pts,
																  NkGuiMountHooks::kCurvePointsMax, nPts) &&
												nPts >= 2u;
							if (!served) {
								// ⚠️ MEME POLITIQUE QU'UNE ZONE `Host` NON SERVIE : on ne
								//    dessine pas une courbe inventee, on DIT qu'il n'y en a
								//    pas. Une droite de repli aurait ete indiscernable d'une
								//    vraie courbe plate : c'est-a-dire un reglage faux qui a
								//    l'air juste.
								++report.curvesWithoutHost;
								MarkEmptyZone(ctx, frame, link.Size() > 0 ? link.CStr() : id.CStr());
								Note(ctx, report, id, t, frame, depth, false, horizontal, &ctx.layout.region);
								++report.mounted;
								return;
							}
							// ── LES POINTS EN PIXELS ────────────────────────────
							// ⚠️ UNE PLAGE NULLE NE DIVISE PAS. `min == max` est un document
							//    fautif, pas un plantage : on le compte et on aplatit.
							const float32 range = (vmax - vmin);
							const bool rangeNull = (range <= 0.f && range >= 0.f);
							if (rangeNull)
								++report.unhonoredAttributes;
							NkVec2 screen[NkGuiMountHooks::kCurvePointsMax];
							const float32 margin = 4.f;
							const float32 x0 = frame.x + margin, width = frame.w - 2.f * margin;
							const float32 y0 = frame.y + margin, hUseful = frame.h - 2.f * margin;
							for (uint32 i = 0; i < nPts; ++i) {
								float32 fx = pts[i].x;
								if (fx < 0.f)
									fx = 0.f;
								if (fx > 1.f)
									fx = 1.f;
								float32 fy = rangeNull ? 0.5f : (pts[i].y - vmin) / range;
								if (fy < 0.f)
									fy = 0.f;
								if (fy > 1.f)
									fy = 1.f;
								// L'axe des ordonnees monte : `y = max` en HAUT de l'ecran.
								screen[i] = {x0 + width * fx, y0 + hUseful * (1.f - fy)};
							}
							dlC.AddPolyline(screen, (int32)nPts, ctx.theme.accent, 2.f);
							// ── LE GESTE : ON TIRE UN POINT EN Y ────────────────
							// ⚠️ EN Y SEULEMENT, ET C'EST ECRIT PARCE QUE CA SE VOIT. Tirer
							//    aussi en X voudrait dire REORDONNER les points, donc decider
							//    ce que devient une abscisse qui depasse sa voisine : une
							//    question de conception que le document 09 §P7 ne tranche pas
							//    (« la vitesse LE LONG d'une trajectoire » : l'abscisse est
							//    l'avancement, elle ne se deplace pas). Le jour ou elle sera
							//    tranchee, la ligne a changer est celle-ci.
							bool moves = false;
							for (uint32 i = 0; i < nPts; ++i) {
								const float32 radius = 4.f;
								const NkRect handle{screen[i].x - 6.f, screen[i].y - 6.f, 12.f, 12.f};
								char key[96];
								NkGuiFormatCurveKey(key, sizeof(key), link.Size() > 0 ? link.CStr() : id.CStr(), i);
								bool hoverP = false, held = false;
								(void)ctx.ButtonBehavior(ctx.GetId(key), handle,
														 NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hoverP,
														 &held);
								if (held && !rangeNull && hUseful > 0.f) {
									const NkVec2 g = ctx.PositionGesture();
									float32 f = 1.f - (g.y - y0) / hUseful;
									if (f < 0.f)
										f = 0.f;
									if (f > 1.f)
										f = 1.f;
									const float32 nv = vmin + range * f;
									if (nv > pts[i].y || nv < pts[i].y) {
										pts[i].y = nv;
										moves = true;
									}
								}
								// ⚠️ `onAccent` ET NON UNE NUANCE D'ACCENT. Le theme n'a pas de
								//    `accentHover`, et les candidats proches (`buttonActive` =
								//    96,150,230 contre accent = 96,165,250) sont a quinze
								//    unites l'un de l'autre : un critere en pixels ne les
								//    distinguerait pas, donc le survol serait invisible a la
								//    mesure comme a l'oeil. `onAccent` est le blanc que le
								//    theme destine a ce qui se POSE sur un accent.
								dlC.AddCircleFilled(screen[i], radius,
													(held || hoverP) ? ctx.theme.onAccent : ctx.theme.accent);
							}
							if (moves) {
								++report.movedCurvePoints;
								hooks->ModifiedCurve(link.Size() > 0 ? link.CStr() : id.CStr(), pts, nPts);
							}
							// Les etiquettes, en dernier : elles se lisent PAR-DESSUS.
							if (ctx.font && ctx.font->Valid()) {
								if (xLab.Size() > 0)
									dlC.AddText(ctx.font->Face(), ctx.font->TexId(),
												{frame.x + 6.f, frame.y + frame.h - 4.f}, xLab.CStr(),
												ctx.theme.textMuted);
								if (yLab.Size() > 0)
									dlC.AddText(ctx.font->Face(), ctx.font->TexId(),
												{frame.x + 6.f, frame.y + 4.f + ctx.font->Ascent()}, yLab.CStr(),
												ctx.theme.textMuted);
							}
							Note(ctx, report, id, t, frame, depth, false, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						// ── LE MENU CONTEXTUEL (refus leve le 27/09) ────────
						case NkGuiRole::NK_GuiRole_Context_Menu: {
							// Le crochet decide, et le document dit CE QU'IL Y A DEDANS.
							// C'est le partage que le refus d'origine demandait : l'hote
							// sait QUAND et OU, le fichier sait QUOI.
							NkVec2 pos{0.f, 0.f};
							const bool opens = hooks && hooks->ContextMenuOpen(id.CStr(), pos);
							if (opens)
								ctx.OpenPopupAt(ctx.GetId(id.CStr()), pos);
							if (BeginPopupMenu(ctx, id.CStr())) {
								++report.openContextMenus;
								MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
								EndPopupMenu(ctx);
							} else if (!opens) {
								// ⚠️ LE CHIFFRE QUI EMPECHE UN ROLE INVISIBLE DE SE FAIRE
								//    PASSER POUR MONTE. Un menu que personne n'ouvre est
								//    exactement ce que le refus d'origine redoutait : « il
								//    se compterait parmi les montes, et personne n'irait
								//    chercher pourquoi rien n'apparait ». Ici, il se
								//    compte A PART.
								++report.contextMenusWithoutHost;
							}
							// ⚠️ ET ON NE NOTE PAS `prevItem`. Un menu contextuel ne prend
							//    aucune place dans le flux : le lire donnerait le rectangle
							//    du widget d'AVANT, c'est-a-dire un releve faux qui a l'air
							//    juste. Meme piege que `lastItemRect` en 09/14.
							Note(ctx, report, id, t, NkRect{pos.x, pos.y, 0.f, 0.f}, depth, true, horizontal,
								 &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Menu_Item: {
							// ⚠️ HORS D'UNE CHAINE DE MENUS, ON REFUSE ET ON COMPTE. NKGui
							//    ne sait dessiner une entree que dans un popup ouvert
							//    (`curPopupLevel >= 0`) ; le document, lui, peut en ecrire
							//    une n'importe ou. La poser dans le flux en ferait un faux
							//    bouton -- *un chiffre juste sous un nom faux*, applique a
							//    l'interface. On ne l'approxime donc pas.
							if (ctx.curPopupLevel < 0) {
								++report.menuElementsOutsideMenu;
								aDrawn = false;
								break;
							}
							const NkString lbl = NkGLabel(w, id);
							const NkString shortcut = NkGText(w, "shortcut", "");
							// `checked` vient du document ; si une donnee vivante existe
							// pour cette cle, elle fait foi (meme regle que `Checkbox`).
							const bool checked = e ? e->b : NkGBoolean(w, "checked", false);
							const bool active = NkGBoolean(w, "enabled", true) && !ctx.IsDisabled();
							// L'appui est jete ICI COMME AILLEURS : le format n'a pas
							// d'evenement. Meme manque que `Button`, meme contournement
							// cote hote (l'identifiant nomme l'action).
							(void)MenuItem(ctx, lbl.CStr(), shortcut.Size() > 0u ? shortcut.CStr() : nullptr, active,
										   checked);
							++report.elementsMenu;
							break;
						}
						case NkGuiRole::NK_GuiRole_Canvas: {
							// ── LE RECTANGLE, comme une zone hote ───────────────
							const NkGuiRelSize relC = NkGuiReadRelativeSize(w, ctx.layout.region);
							const NkRect zone =
								ctx.NextItemRect(relC.aW ? relC.w : -1.f, relC.aH ? relC.h : ctx.ItemHeight() * 8.f);
							if (zone.w <= 0.f || zone.h <= 0.f)
								break;
							++report.canvases;

							// ── LE CADRAGE, ET IL SURVIT A L'IMAGE ──────────────
							// ⚠️ IL VIT DANS L'ETAT DU WIDGET, PAS DANS UNE VARIABLE DE
							//    CE `case`. Un cadrage recalcule a chaque image serait
							//    remis a zero soixante fois par seconde : la toile
							//    reviendrait a son origine des qu'on lache la souris.
							//    `deplacement` porte le centre, `f` le zoom -- deux
							//    champs qui existent deja et qu'aucun autre role
							//    n'emploie sur une toile.
							NkGuiView view;
							if (e) {
								if (!e->initialized) {
									// Premier montage : zoom 1, centre a l'origine du monde.
									e->f = 1.f;
									e->move = NkVec2(0.f, 0.f);
									e->initialized = true;
								}
								view.center = e->move;
								view.zoom = e->f > 0.0001f ? e->f : 1.f;
							}

							const NkVec2 mouse = ctx.input.mousePos;
							const bool insideC = (mouse.x >= zone.x && mouse.x <= zone.x + zone.w &&
												  mouse.y >= zone.y && mouse.y <= zone.y + zone.h);

							// ── LE ZOOM, AU CURSEUR ─────────────────────────────
							// 🔴 AU CURSEUR, PAS AU CENTRE, ET C'EST TOUT L'INTERET DE
							//    METTRE CE CALCUL DANS LE FORMAT. Zoomer au centre est
							//    ce qu'on ecrit quand on va vite, et c'est ce qui rend
							//    une toile penible a l'usage : le point qu'on regarde
							//    s'enfuit. La regle tient en trois lignes -- le point du
							//    MONDE sous le curseur ne doit pas bouger -- mais elle ne
							//    s'invente pas, et quatre surfaces de la famille la
							//    voudront.
							if (e && insideC && ctx.input.wheel != 0.f) {
								const NkVec2 before = view.ToWorld(mouse, zone);
								float32 z = view.zoom * (ctx.input.wheel > 0.f ? 1.1f : (1.f / 1.1f));
								// Bornes : un zoom nul rendrait la transformation non
								// inversible, et tout clic tomberait a l'infini.
								if (z < 0.02f)
									z = 0.02f;
								if (z > 64.f)
									z = 64.f;
								view.zoom = z;
								// MUTATION DE BANC, NK_TOILE_MUTATION=centre : le zoom se
								// fait au CENTRE. C'est la version qu'on ecrit quand on va
								// vite, et elle existe ici pour que le critere « le point
								// du monde sous le curseur ne bouge pas » ait quelque
								// chose a refuter. Sans la variable, ce bloc ne change
								// rien du tout.
								static const bool kZoomCenter = []() {
									const char *v = getenv("NK_TOILE_MUTATION");
									return v && v[0] == 'c';
								}();
								if (!kZoomCenter) {
									const NkVec2 after = view.ToWorld(mouse, zone);
									view.center.x += before.x - after.x;
									view.center.y += before.y - after.y;
								}
								++report.zoomedCanvases;
							}

							// ── LE DEPLACEMENT, au bouton du MILIEU ─────────────
							// Le milieu parce que le gauche appartient au contenu
							// (selectionner, tirer une poignee) : le format ne doit pas
							// se servir avant l'application.
							if (e && insideC && ctx.input.mouseDown[2] &&
								(ctx.input.mouseDelta.x != 0.f || ctx.input.mouseDelta.y != 0.f)) {
								const float32 z = view.zoom > 0.0001f ? view.zoom : 1.f;
								view.center.x -= ctx.input.mouseDelta.x / z;
								view.center.y -= ctx.input.mouseDelta.y / z;
								++report.movedCanvases;
							}

							if (e) {
								e->move = view.center;
								e->f = view.zoom;
							}

							// ── LE FOND ET LA GRILLE ────────────────────────────
							NkGuiDrawList &dlC = ctx.DL();
							dlC.AddRectFilled(zone, ctx.theme.bgPrimary, 0.f);
							if (!NkGWordEqual(NkStringView(NkGText(w, "grid", "on").CStr()), "off"))
								PaintGrid(ctx, zone, view);

							// ── LE CONTENU, PAR L'APPLICATION ───────────────────
							const bool painted = hooks && hooks->FillCanvas(ctx, id.CStr(), zone, view);
							if (!painted) {
								// Meme marqueur que la zone hote : visible et NOMME.
								++report.unfilledCanvases;
								MarkEmptyZone(ctx, zone, id.CStr());
							}
							dlC.AddRect(zone, ctx.theme.border, 1.f);
							Note(ctx, report, id, t, zone, depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Host: {
							++report.hosts;
							// Un `pos`/`size` pose a deja arme `SetNextItemRect` avant le switch :
							// `NextItemRect` le rend tel quel. Sinon, la zone lit sa TAILLE RELATIVE
							// (« 60 % de mon parent ») ; a defaut, elle prend la largeur disponible et
							// quatre hauteurs d'item -- assez pour se voir.
							// ═══════════════════════════════════════════════════
							//  🔴 DANS UN MENU, UNE ZONE HOTE NE RESERVE RIEN
							// ═══════════════════════════════════════════════════
							//  Rodolf, 28/09 : « plusieurs menus ou sous-menus sont
							//  mal alignes ». Capture : le sous-menu « Theme »
							//  montrait un grand vide, puis « Sombre » et « Clair »
							//  tout en bas.
							//
							//  LA CAUSE : cette ligne reservait
							//  `ItemHeight() * 4` AVANT d'appeler l'hote -- et les
							//  hotes de menu, eux, dessinent AU FIL (`MenuItem`
							//  prend `NextItemRect`). On obtenait donc quatre
							//  rangees vides, puis les entrees en dessous.
							//
							//  ⚠️ LA RESERVATION RESTE PARTOUT AILLEURS. Un `Host`
							//     de panneau EST une surface que l'hote peint :
							//     c'est le contrat, et `zone` a un sens pour lui.
							//     Dans un popup, il n'y a pas de surface -- il n'y
							//     a qu'un flux d'entrees. Le distinguer par
							//     `curPopupLevel` ne demande aucune cle nouvelle
							//     au document : le monteur SAIT ou il est.
							const bool inMenu = ctx.curPopupLevel >= 0;
							const NkGuiRelSize relH = NkGuiReadRelativeSize(w, ctx.layout.region);
							NkRect zone;
							if (inMenu)
								zone = {ctx.layout.cursor.x, ctx.layout.cursor.y, ctx.layout.region.w, 0.f};
							else
								zone = ctx.NextItemRect(relH.aW ? relH.w : -1.f,
														relH.aH ? relH.h : ctx.ItemHeight() * 4.f);
							const bool filled = hooks && hooks->FillHost(ctx, id.CStr(), zone);
							if (!filled && inMenu) {
								// ⚠️ LE MARQUEUR, LUI, A BESOIN D'UNE PLACE. Une
								//    zone non remplie doit SE VOIR ; sans rect, elle
								//    disparaitrait en silence -- exactement ce que ce
								//    role existe pour empecher.
								zone = ctx.NextItemRect(-1.f, ctx.ItemHeight());
							}
							if (!filled) {
								++report.unfilledHosts;
								// MUTATION DE BANC, NK_HOTE_MUTATION=sansmarqueur : la zone vide ne
								// trace plus rien. Elle sert a prouver que le critere du marqueur
								// teste quelque chose ; sans la variable, rien ne change.
								static const bool kWithoutMarker = []() {
									const char *v = getenv("NK_HOTE_MUTATION");
									return v && v[0] == 's';
								}();
								if (kWithoutMarker)
									break;
								NkGuiDrawList &dl = ctx.DL();
								// 🔴 LA COULEUR DU MARQUEUR EST CELLE DU TEXTE SECONDAIRE, PAS CELLE
								//    DE LA BORDURE. Premiere version : `theme.border`. Le banc
								//    comptait 3 778 pixels traces et passait au VERT -- et l'image
								//    ne montrait RIEN : la bordure est a 9 de luminance de l'aplat du
								//    panneau. Un marqueur qu'aucun oeil ne voit ne signale rien, et
								//    c'est exactement le defaut muet que ce role existe pour empecher.
								//    Le critere du banc compte desormais les pixels dont la LUMINANCE
								//    s'ecarte de l'aplat : la bordure y rougirait.
								const NkColor line = ctx.theme.textMuted;
								dl.AddRect(zone, line, 1.f);
								// LES HACHURES, par la porte unique : elles disent « rien n'est
								// monte ici », et aucun contenu d'application ne leur ressemble.
								NkGuiHatch(dl, zone, line);
								// ET SON NOM : « zone non remplie » sans dire LAQUELLE renverrait
								// l'hote a chercher. Le nom du noeud est la cle qu'il doit servir.
								if (ctx.font && ctx.font->Valid()) {
									const NkString h = NkGText(w, "hint", id.CStr());
									dl.AddText(ctx.font->Face(), ctx.font->TexId(), {zone.x + 6.f, zone.y + 4.f},
											   h.CStr(), ctx.theme.textMuted);
								}
							}
							break;
						}
