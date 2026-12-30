/**
 * @file NkGuiBuilderWidgetCases.inl
 * @brief Le monteur, les rôles feuilles : texte, boutons, case à cocher, curseur, champs, liste déroulante, pile,
 *        tableau, badge, tuile, progression, séparateur, espace, image, graphique.
 * @note Morceau de NkGuiBuilder.h (découpé le 30/12/2026), inclus à sa place dans le switch des rôles de NkGuiBuilder::MountBlock ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

						// ── FEUILLES ─────────────────────────────────────────
						case NkGuiRole::NK_GuiRole_Text: {
							const NkString s = NkGText(w, "text", "");
							// ⚠️ UN `Text` N'A PAS DE SURFACE. Son apparence honoree est son ENCRE
							//    (`text { color }`). Un `fill` ecrit sur lui demande un fond que NKGui
							//    ne peint pas pour un texte : on le COMPTE plutot que de l'inventer
							//    -- inventer un rectangle demanderait de mesurer le texte avant de le
							//    dessiner, ce que ce monteur ne fait pas.
							//  L'encre est POSEE PLUS HAUT, par `DocumentInk`, pour tous
							//  les roles a la fois. La poser ici EN PLUS aurait fait deux
							//  ecrivains sur `theme.text` et deux comptes pour un attribut.
							if (NkGBoolean(w, "wrap", false))
								TextWrapped(ctx, s.CStr());
							else
								Text(ctx, s.CStr());
							break;
						}
						case NkGuiRole::NK_GuiRole_Button: {
							const NkString s = NkGLabel(w, id);
							// ⚠️ UNE FEUILLE : la surcharge ne peut fuir vers personne, et elle est
							//    RENDUE juste apres. C'est ce qui la rend sure ici et interdite sur
							//    un conteneur.
							const NkColor saved = ctx.theme.button;
							if (app.aBackground) {
								ctx.theme.button = app.background;
								++report.paintedAppearances;
							}
							// L'encre du libelle vient de `DocumentInk`, pose plus haut.
							(void)Button(ctx, s.CStr());
							ctx.theme.button = saved;
							break;
						}
						case NkGuiRole::NK_GuiRole_Repeat_Button: {
							// Le seul role sans forme auto-placee : on lui donne le
							// rectangle que le layout aurait donne, pas un rectangle
							// invente.
							const NkString s = NkGLabel(w, id);
							const NkRect r = ctx.NextItemRect(0.f, ctx.ItemHeight());
							(void)RepeatButton(ctx, s.CStr(), r, NkGCount(w, "repeatDelay", -1.f),
											   NkGCount(w, "repeatRate", -1.f));
							break;
						}
						case NkGuiRole::NK_GuiRole_Checkbox: {
							const NkString s = NkGLabel(w, id);
							if (e) {
								// 🔴 ELLE NE LISAIT PAS SON `value` (corrige le 27/09).
								//    Tous les autres roles editables posent leur valeur
								//    initiale depuis le document — `Slider`, `TextField`,
								//    `Switch`, `RadioGroup`, `Expander`, `Splitter`… —
								//    et celui-ci partait TOUJOURS decoche. Un document
								//    qui ecrit `value = true` obtenait une case vide, et
								//    rien ne le disait. Trouve par le temoin de `.checked`
								//    du blueprint, qui lisait 0 sur une case declaree
								//    cochee.
								if (!e->initialized) {
									e->b = NkGBoolean(w, "value", false);
									e->initialized = true;
								}
								(void)Checkbox(ctx, s.CStr(), e->b);
								valueMounted = e->b ? 1.f : 0.f;
								aValueMounted = true;
							} else {
								aDrawn = false;
							}
							break;
						}
						case NkGuiRole::NK_GuiRole_Slider: {
							if (e) {
								const float32 vmin = NkGCount(w, "min", 0.f);
								const float32 vmax = NkGCount(w, "max", 1.f);
								// ⚠️ LA VALEUR INITIALE RESPECTE LES BORNES ECRITES. Vu
								//    sur l'image rendue : le curseur de
								//    `01_panneau_reglages` affichait 0.00 alors que le
								//    fichier ecrit `min = 0.5`. Un montage fidele ne
								//    peut pas poser une valeur que le document
								//    interdit -- et `SliderFloat` ne corrige pas une
								//    valeur d'entree hors bornes, il la dessine.
								if (!e->initialized) {
									e->f = NkGCount(w, "value", vmin);
									e->initialized = true;
								}
								if (e->f < vmin)
									e->f = vmin;
								if (e->f > vmax)
									e->f = vmax;
								(void)SliderFloat(ctx, lbl, e->f, vmin, vmax);
								valueMounted = e->f;
								aValueMounted = true;
							} else {
								aDrawn = false;
							}
							break;
						}
						case NkGuiRole::NK_GuiRole_Text_Field: {
							if (e) {
								// ⚠️ LE `placeholder` N'EST PAS UNE VALEUR. La premiere
								//    version le copiait dans le tampon : l'image
								//    montrait « Filtrer... » comme si l'utilisateur
								//    l'avait tape. Un texte d'invite s'affiche quand le
								//    champ est VIDE et disparait des qu'on ecrit.
								//    LIMITE NOMMEE : `InputText` n'a pas de
								//    placeholder ; le champ part donc vide, et
								//    l'invite du fichier n'est pas rendue. La
								//    perdre est moins faux que de la faire passer
								//    pour une saisie.
								if (!e->initialized) {
									const NkString v = NkGText(w, "value", "");
									Copy(e->text, (int32)sizeof(e->text), v);
									e->initialized = true;
								}
								(void)InputText(ctx, lbl, e->text, (int32)sizeof(e->text));
								fieldEmptyMounted = (e->text[0] == '\0');
								aValueMounted = false;
								// ⚠️ L'INVITE EST PEINTE, DANS LA COULEUR DU TEXTE
								//    GRISE. La premiere version la copiait dans le
								//    tampon -- l'image montrait « Filtrer... » comme
								//    si quelqu'un l'avait tape, ce qui est le plus
								//    trompeur des trois defauts : rien ne distinguait
								//    une invite d'une valeur reelle. La deuxieme ne la
								//    peignait plus du tout, et perdait ce que le
								//    fichier ecrit. Elle se peint donc PAR-DESSUS le
								//    champ vide, avec `theme.textDisabled` -- la
								//    couleur qui dit « ceci n'est pas votre saisie ».
								//    `InputText` n'ayant pas de placeholder, c'est le
								//    monteur qui le pose ; le jour ou NKGui en portera
								//    un, ces lignes s'en vont.
								if (fieldEmptyMounted && ctx.font && ctx.font->Valid()) {
									const NkString ph = NkGText(w, "placeholder", "");
									if (ph.Size() > 0) {
										// Le champ occupe la rangee MOINS le libelle,
										// exactement comme `InputTextEx` le calcule.
										const NkRect rank = ctx.layout.prevItem;
										const float32 widthLbl = (lbl && LabelEnd(lbl) != lbl)
																	 ? ctx.font->MeasureWidth(lbl, LabelEnd(lbl)) + 14.f
																	 : 0.f;
										const float32 lh = ctx.font->LineHeight();
										const NkVec2 corner{rank.x + 6.f, rank.y + (rank.h - lh) * 0.5f};
										(void)widthLbl;
										(void)TextAt(ctx, corner, ph.CStr(), ctx.theme.textDisabled);
									}
								}
							} else {
								aDrawn = false;
							}
							break;
						}
						case NkGuiRole::NK_GuiRole_Dropdown: {
							const uint32 n = NkGListCount(w, "items");
							const NkString preview = NkGText(w, "preview", "");
							if (BeginCombo(ctx, lbl, preview.CStr(), (int32)n))
								EndCombo(ctx);
							break;
						}
						// ═════════════════════════════════════════════════════
						//  LES HUIT ROLES QUE LE FORMAT ACCEPTAIT SANS MONTAGE
						// ═════════════════════════════════════════════════════
						//  Rodolf, 27/09 : « reecris donc tout le vocabulaire
						//  manquant une fois ». Ces huit-la sont au schema du format
						//  depuis toujours (`NkGuiValidate.h`) : un document qui les
						//  ecrit est VALIDE, et le monteur les comptait en
						//  `unknownRoles` -- donc le document entier etait REFUSE.
						//  Le format disait oui, le monteur disait non.
						//
						//  ⚠️ CHACUN GARDE SA LIMITE, ECRITE A COTE DE LUI. La note
						//     de refus du 26/09 avait raison sur le fond : aucun de
						//     ces roles ne tombe EXACTEMENT sur une fonction de
						//     NKGui. Ce qui a change, c'est la reponse : au lieu de
						//     refuser le role entier, on monte ce qui correspond et
						//     on COMPTE l'attribut sans equivalent
						//     (`unhonoredAttributes`) -- l'idiome que `Grid.sizes`
						//     emploie deja. *Un document rendu partiellement et
						//     compte vaut mieux qu'un document refuse en entier.*
						case NkGuiRole::NK_GuiRole_Number_Field: {
							// `valueType` decide entier ou flottant ; `step` est le
							// pas des fleches. Le modele ne stocke qu'un `float32` :
							// un entier y tient sans perte jusqu'a 2^24.
							if (!e) {
								aDrawn = false;
								break;
							}
							const float32 vmin = NkGCount(w, "min", 0.f);
							const float32 vmax = NkGCount(w, "max", 0.f);
							const bool clamped = (vmax > vmin);
							if (!e->initialized) {
								e->f = NkGCount(w, "value", clamped ? vmin : 0.f);
								e->initialized = true;
							}
							const NkString type = NkGText(w, "valueType", "Float");
							if (NkGWordEqual(NkStringView(type.CStr()), "Int")) {
								int32 vi = (int32)(e->f + (e->f < 0.f ? -0.5f : 0.5f));
								(void)InputInt(ctx, lbl, vi, (int32)NkGCount(w, "step", 1.f));
								e->f = (float32)vi;
							} else {
								(void)InputFloat(ctx, lbl, e->f, NkGCount(w, "step", 1.f));
							}
							// ⚠️ LES BORNES SONT APPLIQUEES ICI, PAS PAR `InputFloat`.
							//    Il n'en prend pas : sans cette ligne, `min`/`max`
							//    seraient ecrits par le document et ignores en
							//    silence -- exactement le defaut que ce fichier
							//    combat.
							if (clamped) {
								if (e->f < vmin)
									e->f = vmin;
								if (e->f > vmax)
									e->f = vmax;
							}
							valueMounted = e->f;
							aValueMounted = true;
							break;
						}
						case NkGuiRole::NK_GuiRole_Drag: {
							if (!e) {
								aDrawn = false;
								break;
							}
							const float32 vmin = NkGCount(w, "min", 0.f);
							const float32 vmax = NkGCount(w, "max", 0.f);
							const bool clamped = (vmax > vmin);
							if (!e->initialized) {
								e->f = NkGCount(w, "value", clamped ? vmin : 0.f);
								e->initialized = true;
							}
							// ⚠️ `dir` N'A PAS D'EQUIVALENT et se compte. `DragFloat`
							//    glisse horizontalement, point. Le document peut
							//    demander `Vertical` ou `Both` : on ne fait pas
							//    semblant.
							if (NkGA(w, "dir"))
								++report.unhonoredAttributes;
							const NkString typeD = NkGText(w, "valueType", "Float");
							if (NkGWordEqual(NkStringView(typeD.CStr()), "Int")) {
								int32 vi = (int32)(e->f + (e->f < 0.f ? -0.5f : 0.5f));
								(void)DragInt(ctx, lbl, vi, NkGCount(w, "speed", 0.25f), clamped ? (int32)vmin : 0,
											  clamped ? (int32)vmax : 0);
								e->f = (float32)vi;
							} else {
								(void)DragFloat(ctx, lbl, e->f, NkGCount(w, "speed", 0.1f), clamped ? vmin : 0.f,
												clamped ? vmax : 0.f);
							}
							valueMounted = e->f;
							aValueMounted = true;
							break;
						}
						case NkGuiRole::NK_GuiRole_Color_Field: {
							// 🔴 LA RAISON DU REFUS DE 09/26 ETAIT JUSTE, ET ELLE A UNE
							//    SORTIE. « `bind` passe par un modele qui ne stocke
							//    QU'UN `float32` -- une couleur n'y tient pas. » Vrai.
							//    Mais l'entree de magasin porte AUSSI `char texte[256]`,
							//    ou vit deja la saisie d'un `TextField`. Une couleur
							//    s'y ecrit `#RRGGBBAA` : c'est la meme graphie que le
							//    document, donc rien a convertir dans un sens ni dans
							//    l'autre, et la valeur reste LISIBLE dans le magasin.
							if (!e) {
								aDrawn = false;
								break;
							}
							if (!e->initialized) {
								const NkString v = NkGText(w, "value", "#FFFFFFFF");
								Copy(e->text, (int32)sizeof(e->text), v);
								e->initialized = true;
							}
							NkColor c{255, 255, 255, 255};
							(void)NkGuiColor(NkStringView(e->text), c);
							float32 col[4] = {(float32)c.r / 255.f, (float32)c.g / 255.f, (float32)c.b / 255.f,
											  (float32)c.a / 255.f};
							const bool withAlpha = NkGBoolean(w, "alpha", true);
							if (ColorEdit4(ctx, lbl, col,
										   withAlpha ? NkGuiColorFlags::NK_GuiColorFlags_None
													 : NkGuiColorFlags::NK_GuiColorFlags_No_Alpha)) {
								// Reecrit la graphie du document : huit chiffres,
								// majuscules, `#` en tete.
								static const char *kHex = "0123456789ABCDEF";
								const uint8 comp[4] = {(uint8)(col[0] * 255.f + 0.5f), (uint8)(col[1] * 255.f + 0.5f),
													   (uint8)(col[2] * 255.f + 0.5f), (uint8)(col[3] * 255.f + 0.5f)};
								e->text[0] = '#';
								for (uint32 k = 0; k < 4u; ++k) {
									e->text[1u + k * 2u] = kHex[(comp[k] >> 4) & 0xF];
									e->text[2u + k * 2u] = kHex[comp[k] & 0xF];
								}
								e->text[9] = '\0';
							}
							// `mode` (RGB / HSV / Hex) n'a pas d'equivalent : compte.
							if (NkGA(w, "mode"))
								++report.unhonoredAttributes;
							break;
						}
						case NkGuiRole::NK_GuiRole_Switch: {
							// « AUCUNE fonction dans NKGui. Du neuf. » — c'est exact,
							// et c'est peu : un interrupteur est une piste arrondie,
							// un bouton qui glisse, et le comportement d'un bouton.
							//
							// ⚠️ IL N'EST PAS UN `Checkbox` DEGUISE. Les deux disent
							//    « vrai ou faux », mais l'un coche un choix dans une
							//    liste et l'autre ALLUME quelque chose. Les confondre
							//    dans le rendu ferait mentir le document.
							if (!e) {
								aDrawn = false;
								break;
							}
							if (!e->initialized) {
								e->b = NkGBoolean(w, "value", false);
								e->initialized = true;
							}
							const float32 hS = ctx.ItemHeight();
							const NkRect rAll = ctx.NextItemRect(-1.f, hS);
							const float32 widthTrack = hS * 1.8f;
							const NkRect track{rAll.x, rAll.y + hS * 0.2f, widthTrack, hS * 0.6f};
							// L'identifiant, pas le libelle : voir `TreeNodeEx`.
							const NkGuiId idS = ctx.GetId(id.CStr());
							bool hovS = false, heldS = false;
							if (ctx.ButtonBehavior(idS, rAll, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
												   &hovS, &heldS))
								e->b = !e->b;
							ctx.DL().AddRectFilled(track, e->b ? ctx.theme.accent : ctx.theme.border, track.h * 0.5f);
							const float32 r0 = track.h * 0.5f - 2.f;
							const float32 cx = e->b ? (track.x + track.w - r0 - 2.f) : (track.x + r0 + 2.f);
							ctx.DL().AddCircleFilled({cx, track.y + track.h * 0.5f}, r0, ctx.theme.text);
							if (lbl && lbl[0]) {
								const NkVec2 cornerS{rAll.x + widthTrack + 6.f,
													 rAll.y + (rAll.h - ctx.ItemHeight()) * 0.5f};
								(void)TextAt(ctx, cornerS, lbl);
							}
							valueMounted = e->b ? 1.f : 0.f;
							aValueMounted = true;
							break;
						}
						case NkGuiRole::NK_GuiRole_Radio_Group: {
							// Un groupe de choix EXCLUSIFS. `options` porte les
							// libelles ; `bind` porte l'INDICE choisi.
							//
							// ⚠️ L'INDICE, PAS LE LIBELLE. Le magasin ne tient qu'un
							//    `float32` ; y mettre un indice est exact et stable
							//    quand les libelles changent de casse ou de langue.
							if (!e) {
								aDrawn = false;
								break;
							}
							NkVector<NkString> opts;
							NkGStringList(w, "options", opts);
							if (!e->initialized) {
								e->f = NkGCount(w, "value", 0.f);
								e->initialized = true;
							}
							const bool horiz =
								NkGWordEqual(NkStringView(NkGText(w, "orientation", "Vertical").CStr()), "Horizontal");
							const NkVec2 cRG = ctx.layout.cursor;
							if (horiz)
								BeginHBox(ctx, 8.f);
							for (uint32 k = 0; k < (uint32)opts.Size(); ++k) {
								const float32 hR = ctx.ItemHeight();
								const NkRect rR = ctx.NextItemRect(horiz ? 0.f : -1.f, hR);
								// 🔴 L'IDENTIFIANT ET LE RANG, JAMAIS LE TEXTE DE L'OPTION.
								//    Le commentaire du magasin, dix lignes plus haut,
								//    disait deja pourquoi pour la VALEUR : « l'indice est
								//    exact et stable quand les libelles changent de casse
								//    ou de langue ». L'IDENTITE d'interaction avait le
								//    meme besoin et ne l'avait pas : basculer la langue
								//    deplacait le survol d'une option a l'autre.
								NkString idOpt(id);
								idOpt.Append("#");
								{
									char num[12];
									uint32 v = k, nd = 0;
									do {
										num[nd++] = (char)('0' + (v % 10u));
										v /= 10u;
									} while (v);
									for (uint32 q = 0; q < nd; ++q)
										idOpt.Append(NkStringView(&num[nd - 1u - q], 1u));
								}
								const NkGuiId idR = ctx.GetId(idOpt.CStr());
								bool hovR = false, heldR = false;
								if (ctx.ButtonBehavior(idR, rR, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
													   &hovR, &heldR))
									e->f = (float32)k;
								const bool chosen = ((uint32)(e->f + 0.5f) == k);
								const NkVec2 c{rR.x + hR * 0.5f, rR.y + hR * 0.5f};
								ctx.DL().AddCircle(c, hR * 0.32f, ctx.theme.border, 1.f);
								if (chosen)
									ctx.DL().AddCircleFilled(c, hR * 0.18f, ctx.theme.accent);
								(void)TextAt(ctx, {rR.x + hR, rR.y}, opts[k].CStr());
							}
							if (horiz)
								EndHBox(ctx);
							Note(ctx, report, id, t, BlockConsumed(ctx, cRG), depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							valueMounted = e->f;
							aValueMounted = true;
							return;
						}
						case NkGuiRole::NK_GuiRole_Image_Button: {
							// L'IMAGE EST DESSINEE (27/09) -- voir `NkGuiImages.h`. Le
							// bouton garde son comportement et son libellé ; l'image se
							// pose PAR-DESSUS son rectangle.
							//
							// ⚠️ CE QUI NE SE RESOUT PAS RESTE COMPTE, exactement comme
							//    avant. `image` nomme un fichier : il peut manquer, ne
							//    pas se decoder, ou arriver avant que l'hote ait pose son
							//    televerseur. Le registre compte chacun de ces cas
							//    separement -- un compteur unique aurait melange « le
							//    fichier n'existe pas » avec « l'hote n'est pas pret »,
							//    qui ne se corrigent pas du tout de la meme facon.
							// ⚠️ ET L'IMAGE POSEE PAR UN COMPORTEMENT PASSE PAR LA MEME
							//    PORTE : `set x.image = "..."` prime sur le document,
							//    comme `set x.icon`.
							const NkString sIB = NkGLabel(w, id);
							(void)Button(ctx, sIB.CStr());
							{
								NkString src = NkGText(w, "image", "");
								if (src.Empty())
									src = NkGText(w, "source", "");
								if (e && e->namedImage)
									src = NkString(e->image);
								if (!src.Empty())
									PaintImage(ctx, src, ctx.layout.prevItem, report);
							}
							break;
						}
						case NkGuiRole::NK_GuiRole_Stack: {
							// 🔴 LE REFUS DISAIT : « `BeginStack` EXIGE une taille que
							//    le schema (`anchor` seul) ne porte pas -- il faudrait
							//    l'inventer. » Ce n'est plus vrai depuis le 26-27/09 :
							//    un conteneur POSE (`pos`+`size`) ou qui declare
							//    `sizeRel` a son rectangle AVANT ses enfants. La
							//    taille ne s'invente donc plus : elle se lit.
							//
							//    Sans l'une ni l'autre, on ne devine pas : le contenu
							//    est monte EN FLUX et `anchor` est compte.
							{
								const NkGuiRelSize relS = NkGuiReadRelativeSize(w, ctx.layout.region);
								NkRect rS{};
								bool aRectS = false;
								if (pl.placed) {
									rS = pl.rect;
									aRectS = true;
								} else if (relS.aW || relS.aH) {
									rS =
										ctx.NextItemRect(relS.aW ? relS.w : -1.f, relS.aH ? relS.h : ctx.AvailHeight());
									aRectS = true;
								} else if (FlowSize(ctx, w, rS)) {
									// ⚠️ ET `size` SEUL COMPTE AUSSI, DEPUIS LE 27/09.
									//    Le refus ci-dessus disait « il faudrait inventer
									//    la taille » : `size` la DIT, il n'etait
									//    simplement lu par personne en flux. Sans cette
									//    branche, `BeginStack` restait refuse sur le cas
									//    le plus naturel — un empilement de taille fixe.
									aRectS = true;
									++report.containersFlowSize;
								}
								if (NkGA(w, "anchor") && !aRectS)
									++report.unhonoredAttributes;
								if (aRectS) {
									const NkGuiLayout savedS = ctx.layout;
									ctx.BeginLayout(rS);
									// ⚠️ CHAQUE ENFANT REPART DU MEME COIN : c'est ce
									//    qui fait une PILE et non une colonne.
									//
									// 🔴 ET CE COIN EST CELUI QUE `BeginLayout` A CHOISI,
									//    PAS `{rS.x, rS.y}`. Mesure du 27/09, temoin
									//    (b14) : le `Stack` placait son enfant a (0, 0)
									//    de son rectangle quand `VBox`, `HBox` et `Group`
									//    le placaient a (10, 10) — la marge du theme, que
									//    `BeginLayout` venait de poser et que la ligne
									//    d'origine jetait en reecrivant le curseur avec le
									//    coin BRUT. L'intention etait juste, le coin non :
									//    un document ecrit pour une `VBox` ne se relisait
									//    pas dans un `Stack`.
									//
									//    ⚠️ ET LE PREMIER CRITERE NE POUVAIT PAS LE VOIR :
									//       il exigeait un pas « entre 40 et 56 px », et
									//       40 comme 50 y tenaient. Un intervalle assez
									//       large pour accepter les deux ne refute rien.
									const NkVec2 originS = ctx.layout.cursor;
									const NkArchiveNode *csS = NkGMountBody(w);
									if (csS) {
										for (uint32 k = 0; k < (uint32)csS->array.Size(); ++k) {
											if (!csS->array[k].IsObject() || !csS->array[k].object)
												continue;
											ctx.layout.cursor = originS;
											MountBlock(ctx, *csS->array[k].object, state, report, depth + 1u, false, true,
													   hooks);
										}
									}
									ctx.layout = savedS;
									Note(ctx, report, id, t, rS, depth, true, horizontal, &ctx.layout.region);
								} else {
									const NkVec2 c0S = ctx.layout.cursor;
									MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
									Note(ctx, report, id, t, BlockConsumed(ctx, c0S), depth, true, horizontal,
										 &ctx.layout.region);
								}
							}
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Table: {
							// `columns` est une LISTE de noms : son compte donne le
							// nombre de colonnes, et les noms font l'en-tete.
							//
							// ⚠️ LES LIGNES NE VIENNENT PAS DU DOCUMENT. Une table
							//    affiche des DONNEES, que le format ne sait pas
							//    porter. Ce qui se monte ici, c'est la STRUCTURE :
							//    les colonnes, leur en-tete, et les enfants ecrits
							//    dans le document, un par cellule. Une table de
							//    donnees vivantes reste une zone `Host`.
							// ⚠️ `size` N'EST PAS HONORE ICI, ET C'EST DIT. `BeginTable`
							//    tient sa propre mise en page de colonnes et ne prend pas
							//    de rectangle ; lui en imposer un aurait demande de
							//    reecrire la brique. On COMPTE la demande au lieu de
							//    l'ignorer en silence — c'est precisement le defaut que
							//    `Window`/`Panel` portaient jusqu'a ce matin.
							{
								float32 sT0 = 0.f, sT1 = 0.f;
								if (!pl.placed && ReadVec2(w, "size", sT0, sT1) && (sT0 > 0.f || sT1 > 0.f))
									++report.unhonoredSizes;
							}
							NkVector<NkString> cols;
							NkGStringList(w, "columns", cols);
							const int32 nCols = (int32)cols.Size() > 0 ? (int32)cols.Size() : 1;
							const NkVec2 cT = ctx.layout.cursor;
							if (BeginTable(ctx, lbl, nCols)) {
								for (uint32 k = 0; k < (uint32)cols.Size(); ++k) {
									(void)TableNextColumn(ctx);
									Text(ctx, cols[k].CStr());
								}
								MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
								EndTable(ctx);
							}
							if (NkGA(w, "flags"))
								++report.unappliedFlags;
							Note(ctx, report, id, t, BlockConsumed(ctx, cT), depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						// ═════════════════════════════════════════════════════
						//  LES HUIT ROLES PROPOSES (27/09)
						// ═════════════════════════════════════════════════════
						case NkGuiRole::NK_GuiRole_Toggle_Button: {
							// P2. « Un `Checkbox` n'a pas la forme d'un bouton
							// d'outil ; un `Button` n'a pas d'etat. »
							//
							// ⚠️ `group` EST LA RAISON D'ETRE DU ROLE : les boutons
							//    d'un meme groupe sont EXCLUSIFS. L'exclusivite vit
							//    dans le magasin, a la cle du groupe : enfoncer l'un
							//    y ecrit SON identifiant, et chacun se dessine actif
							//    s'il s'y reconnait. Deux gardes-fous en un — pas
							//    deux actifs, et l'etat survit au remontage.
							if (!e) {
								aDrawn = false;
								break;
							}
							const NkString grp = NkGText(w, "group", "");
							const NkString sTB = NkGLabel(w, id);
							NkGuiMountState::Entry *eg =
								grp.Size() > 0u ? state.Get(NkStringView(grp.CStr())) : nullptr;
							if (!e->initialized) {
								e->b = NkGBoolean(w, "value", false);
								e->initialized = true;
								if (e->b && eg)
									Copy(eg->text, (int32)sizeof(eg->text), id);
							}
							const bool active = eg ? (NkGWordEqual(NkStringView(eg->text), id.CStr())) : e->b;
							// L'etat ACTIF est peint avec l'accent, « sauf
							// surcharge » : une `appearance(Active)` du document
							// passe devant, et c'est la couche d'execution qui
							// l'applique. Ici, le defaut.
							const NkColor savedTB = ctx.theme.button;
							if (active && !app.aBackground)
								ctx.theme.button = ctx.theme.accent;
							if (Button(ctx, sTB.CStr())) {
								if (eg) {
									// ⚠️ UN GROUPE N'A PAS D'ETAT « AUCUN » ICI. Un
									//    outil de vue est toujours l'un des six :
									//    re-cliquer l'actif ne le deselectionne pas.
									Copy(eg->text, (int32)sizeof(eg->text), id);
									eg->initialized = true;
								} else {
									e->b = !e->b;
								}
							}
							ctx.theme.button = savedTB;
							if (eg)
								e->b = NkGWordEqual(NkStringView(eg->text), id.CStr());
							valueMounted = e->b ? 1.f : 0.f;
							aValueMounted = true;
							break;
						}
						case NkGuiRole::NK_GuiRole_Badge: {
							// P3. « Non interactif, petite pilule. Un `Text` n'a pas
							// de fond, et `fill` n'est pas peint sur `Text`. »
							//
							// ⚠️ `tone` EST UN NOM DE JETON SANS SON `@` — c'est la
							//    graphie que la specification pose. On le prefixe
							//    ici : le document ecrit `tone: origine.main`, et le
							//    theme resout `@origine.main`. Une pilule dont le
							//    ton est inconnu prend le bord du theme et le
							//    COMPTE, elle ne devient pas invisible.
							const NkString txtB = NkGText(w, "text", "");
							NkColor backgroundB = ctx.theme.border;
							const NkString tone = NkGText(w, "tone", "");
							if (tone.Size() > 0u) {
								NkString withAt("@");
								withAt.Append(tone.CStr());
								if (!NkGuiColor(NkStringView(withAt.CStr()), backgroundB))
									++report.unhonoredAttributes;
							}
							const float32 hB = ctx.ItemHeight();
							const float32 lB = ctx.font && ctx.font->Valid()
												   ? ctx.font->MeasureWidth(txtB.CStr(), nullptr) + hB * 0.6f
												   : hB;
							const NkRect rB = ctx.NextItemRect(lB, hB * 0.8f);
							ctx.DL().AddRectFilled(rB, backgroundB, rB.h * 0.5f);
							if (txtB.Size() > 0u)
								(void)TextAt(ctx, {rB.x + rB.h * 0.3f, rB.y}, txtB.CStr());
							break;
						}
						case NkGuiRole::NK_GuiRole_Tile: {
							// P4. Vignette + libelle + legende, cliquable.
							//
							// ⚠️ LA VIGNETTE EST COMPTEE, PAS INVENTEE — meme raison
							//    que `ImageButton` : `image` nomme une ressource que
							//    le document ne porte pas.
							// La vignette est PEINTE depuis le 27/09, par la meme porte
							// qu'`ImageButton` (`NkGuiImages.h`).
							const NkString sT = NkGLabel(w, id);
							const NkString cap = NkGText(w, "caption", "");
							// La taille par defaut est celle de la specification (96x96) ;
							// `size = (w, h)` se lit par la MEME porte que partout ailleurs.
							float32 tw = 96.f, th = 96.f;
							{
								const NkArchiveNode *nsT = w.FindNode(NkStringView("size"));
								float32 dim[4];
								if (nsT && NkGNumbersInLexeme(nsT->Lexeme(), dim, 4u) >= 2u && dim[0] > 0.f &&
									dim[1] > 0.f) {
									tw = dim[0];
									th = dim[1];
								}
							}
							const NkRect rT = ctx.NextItemRect(tw, th);
							// L'identifiant, pas le libelle : voir `TreeNodeEx`.
							const NkGuiId idT = ctx.GetId(id.CStr());
							bool hovT = false, heldT = false;
							(void)ctx.ButtonBehavior(idT, rT, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
													 &hovT, &heldT);
							ctx.DL().AddRectFilled(rT, hovT ? ctx.theme.buttonHover : ctx.theme.button,
												   ctx.theme.rounding);
							// LA VIGNETTE, sous le cadre et sous les libelles : c'est la
							// tuile qui encadre l'image, pas l'inverse.
							{
								NkString srcT = NkGText(w, "image", "");
								if (e && e->namedImage)
									srcT = NkString(e->image);
								if (!srcT.Empty())
									PaintImage(ctx, srcT, rT, report);
							}
							ctx.DL().AddRect(rT, ctx.theme.border, 1.f, ctx.theme.rounding);
							if (ctx.font && ctx.font->Valid()) {
								(void)TextAt(ctx, {rT.x + 6.f, rT.y + rT.h - ctx.ItemHeight() * 2.f}, sT.CStr());
								if (cap.Size() > 0u)
									(void)TextAt(ctx, {rT.x + 6.f, rT.y + rT.h - ctx.ItemHeight()}, cap.CStr(),
												 ctx.theme.textDisabled);
							}
							break;
						}
						case NkGuiRole::NK_GuiRole_Key_Diamond: {
							// P6. Trois etats : vide (non anime), plein (cle a
							// l'image courante), demi (anime, pas de cle ici).
							//
							// ⚠️ L'ETAT VIENT DU MAGASIN, PAS DU DOCUMENT. Un
							//    document ne sait pas s'il y a une cle a l'image
							//    courante : c'est l'application qui l'ecrit, a la
							//    cle que `bind` designe. 0 = vide, 1 = plein,
							//    0.5 = demi.
							{
								const float32 stateK = e ? e->f : 0.f;
								const float32 hK = ctx.ItemHeight();
								const NkRect rK = ctx.NextItemRect(hK, hK);
								const NkGuiId idK = ctx.GetId(id.CStr());
								bool hovK = false, heldK = false;
								(void)ctx.ButtonBehavior(idK, rK, NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f,
														 &hovK, &heldK);
								const NkVec2 c{rK.x + rK.w * 0.5f, rK.y + rK.h * 0.5f};
								const float32 r0 = hK * 0.3f;
								const NkVec2 top{c.x, c.y - r0}, bottom{c.x, c.y + r0};
								const NkVec2 left{c.x - r0, c.y}, right{c.x + r0, c.y};
								// Le survol le teinte de l'encre « il ecrit ».
								NkColor tint = ctx.theme.text;
								if (hovK)
									(void)NkGuiColor(NkStringView("@info.ecrit"), tint);
								if (stateK >= 0.75f) {
									ctx.DL().AddTriangleFilled(top, right, bottom, tint);
									ctx.DL().AddTriangleFilled(top, left, bottom, tint);
								} else if (stateK >= 0.25f) {
									// Demi : le losange n'est que contour.
									ctx.DL().AddLine(top, right, tint, 1.f);
									ctx.DL().AddLine(right, bottom, tint, 1.f);
									ctx.DL().AddLine(bottom, left, tint, 1.f);
									ctx.DL().AddLine(left, top, tint, 1.f);
								} else {
									const NkColor weak = ctx.theme.textDisabled;
									ctx.DL().AddLine(top, right, weak, 1.f);
									ctx.DL().AddLine(right, bottom, weak, 1.f);
									ctx.DL().AddLine(bottom, left, weak, 1.f);
									ctx.DL().AddLine(left, top, weak, 1.f);
								}
							}
							break;
						}
						case NkGuiRole::NK_GuiRole_Split_Button: {
							// P18. « Le bouton affiche l'outil courant, la fleche la
							// famille. » Deux zones cliquables dans un rectangle.
							//
							// ⚠️ LA LISTE NE S'OUVRE PAS ICI. Ouvrir un popup demande
							//    un `OpenPopupAt` que ce monteur n'a pas a offrir —
							//    meme raison que `ContextMenu`. La fleche se dessine,
							//    se survole, et son clic est COMPTE non servi : le
							//    jour ou un crochet d'ouverture existera, elle le
							//    tirera sans que le document change.
							{
								const NkString sSB = NkGLabel(w, id);
								const uint32 nItems = NkGListCount(w, "items");
								if (nItems > 0u)
									++report.unhonoredAttributes;
								const float32 hSB = ctx.ItemHeight();
								const NkRect rSB = ctx.NextItemRect(-1.f, hSB);
								const float32 widthArrow = hSB;
								const NkRect rPrinc{rSB.x, rSB.y, rSB.w - widthArrow, rSB.h};
								const NkRect rArrow{rSB.x + rSB.w - widthArrow, rSB.y, widthArrow, rSB.h};
								bool hovP = false, heldP = false, hovF = false, heldF = false;
								// ⚠️ DEUX MOITIES, DEUX IDENTITES DERIVEES DE L'IDENTIFIANT --
								//    et surtout PAS la meme. La partie principale prenait
								//    son identite du LIBELLE (instable a la bascule de
								//    langue) ; lui donner simplement `id` l'aurait fait
								//    COLLISIONNER avec la fleche, qui emploie deja `id` :
								//    survoler l'une aurait allume l'autre. La fleche prend
								//    donc un suffixe.
								(void)ctx.ButtonBehavior(ctx.GetId(id.CStr()), rPrinc,
														 NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hovP,
														 &heldP);
								NkString idArrow(id);
								idArrow.Append("#fleche");
								(void)ctx.ButtonBehavior(ctx.GetId(idArrow.CStr()), rArrow,
														 NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hovF,
														 &heldF);
								ctx.DL().AddRectFilled(rPrinc, hovP ? ctx.theme.buttonHover : ctx.theme.button,
													   ctx.theme.rounding);
								ctx.DL().AddRectFilled(rArrow, hovF ? ctx.theme.buttonHover : ctx.theme.button,
													   ctx.theme.rounding);
								ctx.DL().AddLine({rArrow.x, rArrow.y + 2.f}, {rArrow.x, rArrow.y + rArrow.h - 2.f},
												 ctx.theme.border, 1.f);
								const float32 a = hSB * 0.18f;
								const NkVec2 cf{rArrow.x + rArrow.w * 0.5f, rArrow.y + rArrow.h * 0.5f};
								ctx.DL().AddTriangleFilled({cf.x - a, cf.y - a * 0.5f}, {cf.x + a, cf.y - a * 0.5f},
														   {cf.x, cf.y + a * 0.7f}, ctx.theme.text);
								if (ctx.font && ctx.font->Valid())
									(void)TextAt(ctx, {rPrinc.x + 6.f, rPrinc.y}, sSB.CStr());
							}
							break;
						}
						case NkGuiRole::NK_GuiRole_Timecode_Field: {
							// P13. Un temps qui se LIT en heures:minutes:secondes:images.
							//
							// ⚠️ LE `fps` VIENT DU DOCUMENT ET N'EST PAS DEVINE. Sans
							//    lui, 0,5 s ne peut pas s'ecrire en images : 12 a 24
							//    i/s, 15 a 30. Le defaut est 24 — le cinema — et il
							//    est ECRIT ici plutot que suppose ailleurs.
							{
								const float32 fps = NkGCount(w, "fps", 24.f);
								const float32 seconds = e ? e->f : NkGCount(w, "value", 0.f);
								const int32 total = (int32)(seconds * fps + 0.5f);
								const int32 imgs = (int32)fps > 0 ? total % (int32)fps : 0;
								const int32 sec = (int32)fps > 0 ? total / (int32)fps : 0;
								// ⚠️ ECRIT A LA MAIN, SANS `snprintf`. Cette couche est
								//    zero-libc, et ce depot a deja paye un formatage
								//    qui depend de la CULTURE : une virgule decimale
								//    en fr-FR la ou un point etait attendu. Des
								//    chiffres poses un par un ne dependent de rien.
								char tc[32];
								int32 pos = 0;
								const int32 hh = sec / 3600, mm = (sec / 60) % 60, ss = sec % 60;
								PutTwoDigits(tc, pos, hh);
								tc[pos++] = ':';
								PutTwoDigits(tc, pos, mm);
								tc[pos++] = ':';
								PutTwoDigits(tc, pos, ss);
								tc[pos++] = ':';
								PutTwoDigits(tc, pos, imgs);
								tc[pos] = '\0';
								(void)Text(ctx, tc);
							}
							break;
						}
						case NkGuiRole::NK_GuiRole_Vector_Field: {
							// P5. « Le champ X/Y/Z a lisere rouge/vert/bleu est LA
							// signature du panneau Details UE5. La couleur porte
							// l'axe : c'est de l'information. »
							//
							// ⚠️ CHAQUE COMPOSANTE A SA PROPRE CLE DE MAGASIN
							//    (`<bind>.x`, `.y`, `.z`, `.w`) : le magasin ne tient
							//    qu'un `float32` par cle, et trois valeurs dans une
							//    seule en perdraient deux.
							{
								uint32 nComp = (uint32)NkGCount(w, "components", 3.f);
								if (nComp < 2u)
									nComp = 2u;
								if (nComp > 4u)
									nComp = 4u;
								const bool axes = NkGBoolean(w, "axisColors", nComp == 3u);
								const float32 speed = NkGCount(w, "speed", 0.1f);
								const float32 vmin = NkGCount(w, "min", 0.f);
								const float32 vmax = NkGCount(w, "max", 0.f);
								const bool clamped = (vmax > vmin);
								static const char *kSuffix[4] = {".x", ".y", ".z", ".w"};
								static const char *kToken[4] = {"@axe.x", "@axe.y", "@axe.z", ""};
								const NkString key = NkGText(w, "bind", id.CStr());
								const NkVec2 cV = ctx.layout.cursor;
								BeginHBox(ctx, 2.f);
								for (uint32 k = 0; k < nComp; ++k) {
									NkString keyK = key;
									keyK.Append(kSuffix[k]);
									NkGuiMountState::Entry *ek = state.Get(NkStringView(keyK.CStr()));
									float32 v = ek ? ek->f : 0.f;
									const float32 hV = ctx.ItemHeight();
									const NkRect rV = ctx.NextItemRect(0.f, hV);
									ctx.SetNextItemRect(rV);
									(void)DragFloat(ctx, keyK.CStr(), v, speed, clamped ? vmin : 0.f,
													clamped ? vmax : 0.f);
									if (ek)
										ek->f = v;
									// Le lisere d'axe : 2 px a gauche du champ.
									if (axes && k < 3u) {
										NkColor ca{0, 0, 0, 0};
										if (NkGuiColor(NkStringView(kToken[k]), ca))
											ctx.DL().AddRectFilled({rV.x, rV.y, 2.f, rV.h}, ca, 0.f);
										else
											++report.unhonoredAttributes;
									}
								}
								EndHBox(ctx);
								Note(ctx, report, id, t, BlockConsumed(ctx, cV), depth, true, horizontal,
									 &ctx.layout.region);
								++report.mounted;
								return;
							}
						}
						case NkGuiRole::NK_GuiRole_Token_Field: {
							// P23. « `ColorField` choisit une VALEUR ; un jeton est
							// un NOM qui se resout par theme. »
							//
							// ⚠️ IL MONTRE LA PASTILLE ET LE NOM, pas un nuancier :
							//    c'est ce qui le distingue d'un `ColorField`. La
							//    LISTE des jetons ne s'ouvre pas ici (meme raison que
							//    `SplitButton` : pas de popup au repos) ; `families`
							//    est donc compte.
							{
								if (NkGA(w, "families"))
									++report.unhonoredAttributes;
								const NkString nameJ =
									e && e->text[0] ? NkString(e->text) : NkGText(w, "value", "@accent");
								NkColor cJ{0, 0, 0, 0};
								const bool resolved = NkGuiColor(NkStringView(nameJ.CStr()), cJ);
								const float32 hJ = ctx.ItemHeight();
								const NkRect rJ = ctx.NextItemRect(-1.f, hJ);
								const NkRect past{rJ.x + 2.f, rJ.y + 2.f, hJ - 4.f, hJ - 4.f};
								if (resolved)
									ctx.DL().AddRectFilled(past, cJ, 2.f);
								else
									ctx.DL().AddRect(past, ctx.theme.border, 1.f, 2.f);
								ctx.DL().AddRect(rJ, ctx.theme.border, 1.f, ctx.theme.rounding);
								if (ctx.font && ctx.font->Valid())
									(void)TextAt(ctx, {rJ.x + hJ + 4.f, rJ.y}, nameJ.CStr(),
												 resolved ? ctx.theme.text : ctx.theme.textDisabled);
								// ⚠️ UN JETON QUI NE SE RESOUT PAS SE COMPTE. Le champ
								//    reste lisible — son nom s'affiche en grise — mais
								//    le document ne doit pas croire qu'il a ete honore.
								if (!resolved)
									++report.unhonoredAttributes;
							}
							break;
						}
						case NkGuiRole::NK_GuiRole_Progress: {
							const float32 v = e ? e->f : NkGCount(w, "value", 0.f);
							ProgressBar(ctx, v);
							break;
						}
						case NkGuiRole::NK_GuiRole_Separator: {
							Separator(ctx);
							break;
						}
						case NkGuiRole::NK_GuiRole_Spacer: {
							// `size = 12` est UN nombre : c'est l'axe du conteneur qui
							// dit lequel des deux cotes il mesure.
							const float32 s = NkGCount(w, "size", 0.f);
							// 🔴 SANS `size`, EN FLUX HORIZONTAL, NKGUI INVENTAIT 120 PIXELS.
							//    `NextItemRect` porte, pour le flux horizontal, un `if (w <= 0.f)
							//    w = 120.f; // pas de "remplir" en HBox`. Le monteur passait 0 pour
							//    un `Spacer` sans taille ecrite : un bloc INVISIBLE de 120 px
							//    poussait le widget suivant HORS de son panneau (mesure du 17/09 :
							//    un panneau de 280 px, un bouton a (268, 66 de large) -- 44 px
							//    dehors), et le montage restait vert.
							//
							// ⚠️ ON NE TOUCHE PAS AU 120 DE `NextItemRect` : cette valeur sert a
							//    TOUS les appelants de NKGui dans cinq applications, et la changer
							//    deplacerait des interfaces que personne n'a demande de bouger. Le
							//    monteur, lui, SAIT que `Spacer` sans taille veut dire « le reste » :
							//    c'est a lui de le dire.
							//
							// ⚠️ ET IL NE FAIT PAS SEMBLANT DE L'HONORER. Pousser le voisin jusqu'au
							//    bord demanderait de connaitre SA largeur avant de le monter, donc
							//    deux passes. On rend zero -- le voisin reste DEDANS -- et on COMPTE
							//    la demande non tenue, plutot que de la taire ou de l'inventer.
							if (horizontal && !NkGA(w, "size")) {
								++report.flexibleSpaces;
								break;
							}
							Spacer(ctx, horizontal ? s : 0.f, horizontal ? 0.f : s);
							break;
						}
						case NkGuiRole::NK_GuiRole_Image: {
							const float32 iw = NkGCount(w, "width", 64.f);
							const float32 ih = NkGCount(w, "height", 64.f);
							Image(ctx, 0u, iw, ih);
							break;
						}
						case NkGuiRole::NK_GuiRole_Chart: {
							float32 vals[64];
							const uint32 n = NkGNumberList(w, "values", vals, 64u);
							const uint32 m = n < 64u ? n : 64u;
							if (m > 0u) {
								const NkString kind = NkGText(w, "kind", "Lignes");
								if (NkGWordEqual(NkStringView(kind), "Barres"))
									PlotHistogram(ctx, lbl, vals, (int32)m, NkGCount(w, "min", 0.f),
												  NkGCount(w, "max", 0.f), NkGCount(w, "height", 0.f));
								else
									PlotLines(ctx, lbl, vals, (int32)m, NkGCount(w, "min", 0.f),
											  NkGCount(w, "max", 0.f), NkGCount(w, "height", 0.f));
							} else {
								aDrawn = false;
							}
							break;
						}
