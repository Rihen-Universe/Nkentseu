/**
 * @file NkGuiBuilderLayoutCases.inl
 * @brief Le monteur, les rôles de structure : espace d'ancrage, liste, élément, élément d'arbre, séparation,
 *        repliable, barre d'onglets, marge, proportion, surcouche, centrage, flux, grille.
 * @note Morceau de NkGuiBuilder.h (découpé le 30/12/2026), inclus à sa place dans le switch des rôles de NkGuiBuilder::MountBlock ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

						// ── L'ANCRAGE : le document dit QUELLES ZONES, pas l'arbre ─
						// ⚠️ LA FRONTIERE, ET ELLE EST LE RESULTAT D'UNE MESURE, PAS D'UN GOUT.
						//    La coquille ecrit DEJA un arbre d'ancrage complet -- `dockroot=`,
						//    `node=k|kind|vertical|ratio|c0|c1|activeTab`, `nwin=`, `float=` --
						//    et elle le RELIT (`NkEditorShell::LoadUiState`). Le document n'a
						//    donc AUCUN arbre a decrire : il dirait une seconde verite, et la
						//    premiere fois que l'utilisateur tirerait un separateur, les deux
						//    divergeraient.
						//      le document   : QUELLES zones, leur cote, leurs proportions PAR DEFAUT
						//      la coquille   : l'arbre que l'utilisateur a OBTENU
						//    *Le document dit le defaut, le geste vit a cote* -- la meme frontiere
						//    que pour le separateur, un cran plus haut.
						//
						// ⚠️ ET UNE ZONE SE NOMME PAR L'IDENTIFIANT DU PANNEAU, jamais par son
						//    libelle affiche. Un document qui ecrirait « Propriétés » lierait la
						//    disposition a du texte traduisible -- mesure du 17/09 : renommer
						//    perdait la disposition en silence. L'identifiant existe depuis.
						//
						// ⚠️ LE MONTEUR NE RESOUT AUCUN PANNEAU : il DEMANDE a l'hote. NKGui ne
						//    sait pas quels panneaux une application fournit, et inventer une
						//    table ici en ferait une seconde autorite.
						case NkGuiRole::NK_GuiRole_Dock_Space: {
							static const bool kMutedMask = []() {
								const char *v = getenv("NK_DOCK_MUTATION"); // =muet : pas de marqueur
								return v && v[0] == 'm';
							}();
							const NkGuiRelSize relD = NkGuiReadRelativeSize(w, ctx.layout.region);
							NkRect zone = pl.placed ? pl.rect : ctx.layout.region;
							if (relD.aW)
								zone.w = relD.w;
							if (relD.aH)
								zone.h = relD.h;
							// Les zones filles, cote a cote dans l'ordre du document. Chacune
							// prend sa fraction si elle en declare une, sinon une part egale.
							const NkArchiveNode *cd = NkGMountBody(w);
							uint32 nZones = 0;
							if (cd)
								for (uint32 k = 0; k < (uint32)cd->array.Size(); ++k)
									if (cd->array[k].IsObject() && cd->array[k].object)
										++nZones;
							// ── P10 : LA DISPOSITION DU DOCUMENT, SI ELLE EXISTE ────────
							NkVector<NkRect> placed;
							const bool parDocking = PlaceByDocking(state, cd, zone, placed, report);
							if (cd && nZones > 0u && parDocking) {
								uint32 seenA = 0u;
								for (uint32 k = 0; k < (uint32)cd->array.Size(); ++k) {
									if (!cd->array[k].IsObject() || !cd->array[k].object)
										continue;
									const NkArchive &z = *cd->array[k].object;
									const NkString name(NkGuiArchive::IdOf(z));
									const NkRect r = placed[seenA++];
									++report.zones;
									const bool served = hooks && hooks->AnchoredZone(name.CStr(), r);
									if (!served)
										++report.zonesWithoutPanel;
									// ⚠️ LA MARQUE D'UNE ZONE NON SERVIE PASSE PAR LE MEME
									//    CODE QUE L'AUTRE CHEMIN. L'ecrire une seconde fois
									//    ici aurait fait deux facons de signaler le meme
									//    manque, et elles auraient fini par differer.
									if (!served && !kMutedMask)
										MarkEmptyZone(ctx, r, name.CStr());
									Note(ctx, report, name, NkGuiArchive::TypeOf(z), r, depth + 1u, true, true);
								}
								Note(ctx, report, id, t, zone, depth, true, horizontal, &ctx.layout.region);
								++report.mounted;
								return;
							}
							if (cd && nZones > 0u) {
								// ⚠️ LE RESTE, ET NON UNE PART EGALE. Une zone qui ne declare pas
								//    sa fraction prend ce qui RESTE apres les fractions declarees,
								//    partage entre celles qui sont dans son cas. La regle « part
								//    egale » laissait une bande orpheline -- 197 px noirs a droite
								//    sur la capture du 17/09, alors que les onze criteres de
								//    l'epoque etaient verts. Un dock qui laisse un trou n'est pas
								//    un dock : les zones couvrent TOUT.
								float32 sumDeclared = 0.f;
								uint32 nImplicit = 0u;
								for (uint32 k = 0; k < (uint32)cd->array.Size(); ++k) {
									if (!cd->array[k].IsObject() || !cd->array[k].object)
										continue;
									const NkGuiRelSize rk = NkGuiReadRelativeSize(*cd->array[k].object, zone);
									if (rk.aW)
										sumDeclared += rk.w;
									else
										++nImplicit;
								}
								float32 rest = zone.w - sumDeclared;
								if (rest < 0.f)
									rest = 0.f; // le document sur-declare : on ne rend pas negatif
								const float32 partRest = nImplicit > 0u ? rest / (float32)nImplicit : 0.f;
								float32 x = zone.x;
								uint32 views = 0u;
								for (uint32 k = 0; k < (uint32)cd->array.Size(); ++k) {
									if (!cd->array[k].IsObject() || !cd->array[k].object)
										continue;
									const NkArchive &z = *cd->array[k].object;
									const NkString name(NkGuiArchive::IdOf(z));
									const NkGuiRelSize rz = NkGuiReadRelativeSize(z, zone);
									++views;
									float32 width = rz.aW ? rz.w : partRest;
									// La DERNIERE zone absorbe l'arrondi jusqu'au bord : trois
									// divisions flottantes ne retombent pas sur le pixel.
									if (views == nZones && sumDeclared + partRest * (float32)nImplicit <= zone.w + 0.5f)
										width = zone.x + zone.w - x;
									const NkRect r = {x, zone.y, width, zone.h};
									x += width;
									++report.zones;
									// L'HOTE DIT s'il fournit un panneau de ce nom.
									const bool served = hooks && hooks->AnchoredZone(name.CStr(), r);
									if (!served) {
										// ⚠️ UNE ZONE QUE PERSONNE NE FOURNIT NE DOIT PAS ETRE UN
										//    TROU QUI RESSEMBLE A UN FOND. Elle se signale, et elle
										//    ECRIT SON NOM : c'est le nom que l'application doit
										//    servir, et sans lui l'hote cherche a l'aveugle.
										++report.zonesWithoutPanel;
										if (!kMutedMask)
											MarkEmptyZone(ctx, r, name.CStr());
									}
									Note(ctx, report, name, NkGuiArchive::TypeOf(z), r, depth + 1u, true, true);
								}
							}
							Note(ctx, report, id, t, zone, depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						// ── LA HIERARCHIE : liste, arbre, element ────────────
						// ⚠️ LA QUESTION DU CONTENU, TRANCHEE ICI. Le format sait dire les
						//    elements de DEUX facons, et elles ne sont pas de meme nature :
						//      1. en les ECRIVANT (`items = [...]`, ou des enfants `Item` /
						//         `TreeItem`) -- c'est une liste STATIQUE, donc un widget,
						//         et le document la dit entierement ;
						//      2. en NOMMANT une source (`bind = ui.scene`) -- et la, RIEN
						//         ne peut la fournir : `NkGuiMountState::Entree` ne porte
						//         qu'un booleen, un flottant et un texte. **Il n'existe
						//         aucun type liste dans l'etat du montage.**
						//    C'est EXACTEMENT la frontiere de la zone hote : la hierarchie
						//    d'une scene est une DONNEE de l'application, pas une
						//    disposition. On ne l'invente pas dans le document -- on la
						//    nomme, et une liste liee que personne ne remplit SE SIGNALE.
						case NkGuiRole::NK_GuiRole_List_Box: {
							static const bool kMutedFem = []() {
								const char *v = getenv("NK_LISTE_MUTATION"); // =muette : pas de marqueur
								return v && v[0] == 'm';
							}();
							const NkGuiRelSize relL = NkGuiReadRelativeSize(w, ctx.layout.region);
							const NkRect zone =
								ctx.NextItemRect(relL.aW ? relL.w : -1.f, relL.aH ? relL.h : ctx.ItemHeight() * 5.f);
							NkVector<NkString> written;
							const uint32 nWritten = NkGStringList(w, "items", written);
							const uint32 mountedBefore = report.mounted;
							if (BeginListBox(ctx, lbl, zone)) {
								for (uint32 k = 0; k < nWritten; ++k)
									(void)SelectItem(ctx, written[k].CStr());
								MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
								EndListBox(ctx);
							}
							const bool filled = (nWritten > 0u) || (report.mounted > mountedBefore);
							const NkString key = NkGText(w, "bind", "");
							if (!filled && key.Size() > 0u) {
								// LIEE, ET JAMAIS REMPLIE. Sans ce marqueur, un arbre vide se
								// fait prendre pour un arbre sans elements, et le document a
								// l'air monte alors qu'il manque sa moitie.
								++report.unfilledLists;
								if (!kMutedFem) {
									NkGuiDrawList &dl = ctx.DL();
									const NkColor line = ctx.theme.textMuted;
									const float32 step = 12.f;
									for (float32 dd = 0.f; dd < zone.w + zone.h; dd += step) {
										float32 x0 = zone.x + dd, y0 = zone.y;
										float32 x1 = zone.x, y1 = zone.y + dd;
										if (x0 > zone.x + zone.w) {
											y0 += x0 - (zone.x + zone.w);
											x0 = zone.x + zone.w;
										}
										if (y1 > zone.y + zone.h) {
											x1 += y1 - (zone.y + zone.h);
											y1 = zone.y + zone.h;
										}
										if (y0 <= zone.y + zone.h && x1 <= zone.x + zone.w)
											dl.AddLine({x0, y0}, {x1, y1}, line, 1.f);
									}
									// LE CHEMIN DE LA CLE, et pas « liste vide » : l'hote doit
									// savoir QUOI servir, pas seulement qu'il manque quelque chose.
									if (ctx.font && ctx.font->Valid())
										dl.AddText(ctx.font->Face(), ctx.font->TexId(), {zone.x + 6.f, zone.y + 4.f},
												   key.CStr(), line);
								}
							}
							Note(ctx, report, id, t, zone, depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Item: {
							(void)SelectItem(ctx, NkGText(w, "label", lbl).CStr());
							break;
						}
						case NkGuiRole::NK_GuiRole_Tree_Item: {
							// MEME FAUTE, MEME CORRECTIF QUE `Expander` : `expanded` est un
							// etat INITIAL. Le reposer a chaque image refermait la branche
							// sous le doigt de qui vient de l'ouvrir.
							const NkString title = NkGLabel(w, id);
							if (e && !e->initialized) {
								e->b = NkGBoolean(w, "expanded", false);
								e->initialized = true;
							}
							// 🔴 L'IDENTITE VIENT DE L'IDENTIFIANT, LE TEXTE DU LIBELLE.
							//    Les deux lignes DOIVENT employer la meme cle : ranger
							//    l'etat sous une cle et interroger le widget sous une
							//    autre donnerait un arbre qui se referme tout seul --
							//    pire que l'instabilite qu'on corrige.
							ctx.SetNodeOpen(ctx.GetId(id.CStr()), e ? e->b : NkGBoolean(w, "expanded", false));
							const bool open = TreeNodeEx(ctx, id.CStr(), title.CStr());
							if (e)
								e->b = open;
							if (open) {
								MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
								TreePop(ctx);
							}
							break;
						}
						// ── LE SEPARATEUR : il ne se dessine pas, il PARTAGE ─
						// ⚠️ CE QUI FAIT UN SEPARATEUR N'EST PAS SON TRAIT. Un trait gris de
						//    quatre pixels se dessine sans rien separer. C'est qu'il DEPLACE
						//    la frontiere et que les DEUX voisins se recalculent -- et c'est
						//    pour cela qu'il est un CONTENEUR DE DEUX ENFANTS ici : ses
						//    voisins sont ses enfants, donc « les deux se recalculent » se
						//    mesure sans aller fouiller la fratrie, mecanisme que ce monteur
						//    n'a nulle part ailleurs.
						//
						// ⚠️ LE DOCUMENT POSE LE DEFAUT, LE GESTE VIT A COTE, et le depot
						//    avait deja le mecanisme : `NkGuiMountState::Entree::initialise`
						//    -- « sans lui, chaque trame ecraserait ce que l'utilisateur a
						//    change ». Le ratio tire par l'utilisateur vit dans l'ETAT du
						//    montage, pour la duree de la session ; **rien n'est reecrit dans
						//    le `.nkgui`**, et c'est ce qui garde le fichier partageable.
						//    Le ratio plutot que des pixels : `SplitterRatio` le dit
						//    lui-meme, « un ratio survit au redimensionnement de la fenetre ».
						case NkGuiRole::NK_GuiRole_Splitter: {
							// MUTATION DE BANC, NK_SEPARATEUR_MUTATION=fige : le ratio de
							// l'etat est ignore et le defaut du document repris a chaque
							// image. Le geste n'a alors plus d'effet -- c'est ce que le
							// critere du deplacement doit voir.
							static const bool kFrozen = []() {
								const char *v = getenv("NK_SEPARATEUR_MUTATION");
								return v && v[0] == 'f';
							}();
							const float32 fallback = NkGCount(w, "ratio", 0.5f);
							const float32 rmin = NkGCount(w, "min", 0.1f);
							const float32 rmax = NkGCount(w, "max", 0.9f);
							const bool vertical =
								!NkGWordEqual(NkStringView(NkGText(w, "orientation", "Vertical").CStr()), "Horizontal");
							if (e && !e->initialized) {
								e->f = fallback;
								e->initialized = true;
							}
							float32 ratio = (e && !kFrozen) ? e->f : fallback;
							if (ratio < rmin)
								ratio = rmin;
							if (ratio > rmax)
								ratio = rmax;
							const NkRect zone = pl.placed ? pl.rect : ctx.layout.region;
							const float32 thickness = 4.f;
							NkRect visual{}, taken{};
							SplitterRects(zone, vertical, ratio, thickness, 12.f, &visual, &taken);
							// La poignee, et le geste : `SplitterRatio` ecrit dans `ratio`.
							(void)SplitterRatio(ctx, lbl, zone, vertical, &ratio, rmin, rmax, thickness, 12.f);
							if (e && !kFrozen)
								e->f = ratio; // LE GESTE, garde dans l'etat -- jamais dans le document
							// Les deux enfants, chacun dans SA moitie. C'est ici que « les
							// deux voisins se recalculent » se produit.
							NkRect a = zone, b = zone;
							if (vertical) {
								a.w = visual.x - zone.x;
								b.x = visual.x + thickness;
								b.w = (zone.x + zone.w) - b.x;
							} else {
								a.h = visual.y - zone.y;
								b.y = visual.y + thickness;
								b.h = (zone.y + zone.h) - b.y;
							}
							MountClampedBody(ctx, w, state, report, depth + 1u, hooks, a, b);
							Note(ctx, report, id, t, zone, depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						// ── L'EN-TETE REPLIABLE (l'inspecteur du modeleur) ───
						// ⚠️ CE QUI FAIT UN PLIABLE N'EST PAS SON TRIANGLE, C'EST CE QU'IL
						//    CACHE. Un bloc replie ne monte PAS ses enfants : c'est le seul
						//    critere qui distingue un pliable d'un simple titre, et c'est
						//    celui que le banc mesure (l'enfant absent du releve).
						// ⚠️ `expanded` VIENT DU DOCUMENT, et il faut le poser AVANT d'appeler
						//    `CollapsingHeader` : le widget garde son etat par identifiant, et
						//    sans cette ligne le document ne commanderait rien -- la propriete
						//    serait un decor, exactement ce que ce fichier reproche ailleurs.
						case NkGuiRole::NK_GuiRole_Expander: {
							// MUTATION DE BANC, NK_PLIABLE_MUTATION=toujours : tout est ouvert.
							// Elle prouve que le critere de l'enfant cache teste quelque chose.
							static const bool kAlways = []() {
								const char *v = getenv("NK_PLIABLE_MUTATION");
								return v && v[0] == 't';
							}();
							// 🔴 ET UNE SECONDE, `=fige`, QUI REMET LE DEFAUT DU 26/09. Elle
							//    reprend la valeur du document A CHAQUE IMAGE, comme le faisait
							//    ce `case` : l'accordeon se refermait alors sous le doigt, parce
							//    que le pli suivant ecrasait le geste. `NkGuiMountState::Entree`
							//    porte pourtant `initialise` DEPUIS SA CREATION, et son
							//    commentaire dit exactement ca -- « chaque trame ecraserait ce
							//    que l'utilisateur a change ». Le `Splitter`, dix lignes plus
							//    haut, applique la regle ; le pliable ne l'appliquait pas.
							//    *Une regle ecrite dans le champ qui la porte n'est pas une
							//    regle appliquee.*
							static const bool kFrozen = []() {
								const char *v = getenv("NK_PLIABLE_MUTATION");
								return v && v[0] == 'f';
							}();
							const NkString title = NkGLabel(w, id);
							// LE DOCUMENT DONNE L'ETAT INITIAL, PAS UN ORDRE PERMANENT.
							if (e && !e->initialized) {
								e->b = NkGBoolean(w, "expanded", false);
								e->initialized = true;
							}
							const bool wanted =
								kAlways ? true : ((e && !kFrozen) ? e->b : NkGBoolean(w, "expanded", false));
							// L'identifiant fait foi, pas le libelle -- meme raison qu'au
							// `TreeItem` plus haut, et les deux lignes emploient la meme
							// cle.
							ctx.SetNodeOpen(ctx.GetId(id.CStr()), wanted);
							// 🔴 ET SON RECTANGLE RELEVE ETAIT CELUI DE SON ENFANT. Avec un
							//    `break`, le `Noter` generique enregistrait `BlockConsumed` pris
							//    APRES l'en-tete : sur un accordeon d'un seul bouton, le releve
							//    donnait exactement le rectangle du bouton. Qui vise « le milieu
							//    de l'accordeon » cliquait donc DANS son contenu -- c'est ce qui
							//    a fait rougir deux criteres sur un correctif juste. Le bloc est
							//    donc pris AVANT l'en-tete : le releve couvre l'en-tete ET le
							//    contenu, et sa premiere rangee EST la barre cliquable.
							const NkVec2 cExp = ctx.layout.cursor;
							const bool open = CollapsingHeaderEx(ctx, id.CStr(), title.CStr());
							// LE GESTE, garde dans l'etat -- jamais reecrit dans le document.
							if (e && !kAlways && !kFrozen)
								e->b = open;
							if (open)
								MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
							Note(ctx, report, id, t, BlockConsumed(ctx, cExp), depth, true, horizontal,
								 &ctx.layout.region);
							++report.mounted;
							return;
						}
						// ── LA BANDE D'ONGLETS ───────────────────────────────
						// ⚠️ LE FORMAT DIT `tabs`, PAS `items`. Le schema du role
						//    (`NkGuiValidate.h`) porte `tabs, bind, editable, closable` :
						//    un document qui ecrirait `items` se fait refuser, et c'est le
						//    negatif de ce lot.
						// ⚠️ ET ON N'ECRIT PAS DE WIDGET : `TabBar` existe dans NKGui depuis
						//    toujours. Le monteur appelle ce qui est la, comme pour les
						//    quatorze autres roles.
						case NkGuiRole::NK_GuiRole_Tab_Bar: {
							// MUTATION DE BANC, NK_ONGLETS_MUTATION=vide : la liste est
							// ignoree. Elle prouve que le critere de l'image teste quelque
							// chose ; sans la variable, rien ne change.
							static const bool kEmpty = []() {
								const char *v = getenv("NK_ONGLETS_MUTATION");
								return v && v[0] == 'v';
							}();
							NkVector<NkString> labels;
							const uint32 n = kEmpty ? 0u : NkGStringList(w, "tabs", labels);
							if (n == 0u) {
								// Une bande sans onglet ne peint rien : il n'y a rien a
								// selectionner, donc rien a souligner. On le COMPTE.
								aDrawn = false;
								break;
							}
							// `TabBar` attend un tableau de `const char *` : on le construit
							// ici, sur la pile, borne par le plafond du kit.
							const char *ptr[32];
							uint32 m = n > 32u ? 32u : n;
							for (uint32 k = 0; k < m; ++k)
								ptr[k] = labels[k].CStr();
							// ⚠️ L'ORIENTATION SE DECLARE, ET LE DEFAUT NE BOUGE PAS.
							//    Rodolf, 28/09 : « on a deja des onglets horizontaux,
							//    on doit aussi avoir des onglets verticaux ». Un
							//    document ecrit avant aujourd'hui n'a pas la cle et
							//    reste horizontal, au pixel pres.
							//    `orientation = "verticale"` (ou `"vertical"`) suffit.
							const NkString orient = NkGText(w, "orientation", "");
							const bool vertical =
								orient.Size() > 0u && (orient.Data()[0] == 'v' || orient.Data()[0] == 'V');
							(void)TabBarOriented(ctx, lbl, ptr, (int32)m, nullptr, vertical);
							break;
						}
						// ═══════════════════════════════════════════════════════════
						//  LA ZONE HOTE -- le document dit OU, l'application peint QUOI
						// ═══════════════════════════════════════════════════════════
						//  C'est la frontiere du format, et elle est ici. Un viseur 3D, une
						//  toile, un editeur de texte ne sont pas des widgets : ce sont des
						//  RECTANGLES que l'hote remplit. Sans ce role, aucun document ne
						//  pourra jamais decrire une application reelle.
						//
						//  ⚠️ UNE ZONE QUE PERSONNE NE REMPLIT NE DISPARAIT PAS EN SILENCE,
						//     ET NE PEINT PAS DE FAUX CONTENU. Elle se signale : des hachures
						//     et son nom -- ce qu'aucun contenu plausible ne ressemble -- et
						//     elle se COMPTE (`unfilledHosts`). Un manque muet se fait
						//     prendre pour un fond ; un manque qui se voit se repare.
						// ═══════════════════════════════════════════════════
						//  DEUX CONTENEURS DE PLUS -- ET DEUX SEULEMENT
						// ═══════════════════════════════════════════════════
						// ── QUATRE CONTENEURS DE PLUS (27/09) ───────────────
						case NkGuiRole::NK_GuiRole_Padding: {
							// `padding = 12` ou `padding = (gauche, haut, droite, bas)`.
							// Le plus simple des quatre, et le plus demande : il n'existe
							// aucune facon d'ecrire « rentre ceci » avec les roles existants.
							float32 m[4] = {0.f, 0.f, 0.f, 0.f};
							const NkArchiveNode *np = w.FindNode(NkStringView("padding"));
							if (np) {
								const uint32 c = NkGNumbersInLexeme(np->Lexeme(), m, 4u);
								if (c == 1u)
									m[1] = m[2] = m[3] = m[0]; // un seul nombre = les quatre cotes
								else if (c == 2u) {
									m[2] = m[0];
									m[3] = m[1]; // deux = horizontal, vertical
								} else if (c != 4u) {
									// ⚠️ NI UN, NI DEUX, NI QUATRE : on ne devine pas. Trois
									//    nombres pourraient vouloir dire n'importe quoi, et
									//    choisir a la place du document rendrait une marge que
									//    personne n'a ecrite.
									++report.unhonoredAttributes;
									m[0] = m[1] = m[2] = m[3] = 0.f;
								}
							}
							NkRect rP = pl.placed ? pl.rect : ctx.layout.region;
							if (!pl.placed) {
								rP.w -= (ctx.layout.cursor.x - rP.x);
								rP.h -= (ctx.layout.cursor.y - rP.y);
								rP.x = ctx.layout.cursor.x;
								rP.y = ctx.layout.cursor.y;
							}
							NkRect rSizeP;
							if (!pl.placed && FlowSize(ctx, w, rSizeP))
								rP = rSizeP;
							NkRect inside{rP.x + m[0], rP.y + m[1], rP.w - m[0] - m[2], rP.h - m[1] - m[3]};
							if (inside.w < 0.f)
								inside.w = 0.f;
							if (inside.h < 0.f)
								inside.h = 0.f;
							{
								const NkGuiLayout savedP = ctx.layout;
								ctx.BeginLayout(inside);
								// 🔴 LE CURSEUR SE FORCE, ET LA MESURE L'A EXIGE. `BeginLayout`
								//    pose `cursor = region + layout.padding` : ma marge
								//    s'AJOUTAIT a celle du theme, et `padding = 20` decalait de
								//    30. Un conteneur dont le seul metier est de dire une marge
								//    exacte ne peut pas en rendre une autre — c'est la
								//    definition meme d'un attribut non honore.
								ctx.layout.cursor = {inside.x, inside.y};
								ctx.layout.lineStartX = inside.x;
								ctx.layout.prevItem = {inside.x, inside.y, 0.f, 0.f};
								MountBody(ctx, w, state, report, depth + 1u, horizontal, false, hooks);
								ctx.layout = savedP;
							}
							Note(ctx, report, id, t, rP, depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Aspect: {
							// `ratio = 1.777` — la largeur du flux decide, la hauteur suit.
							// C'est ce qu'un apercu de camera, une vignette ou une zone de
							// rendu demandent, et aucun role existant ne sait le dire.
							const float32 ratio = NkGCount(w, "ratio", 1.f);
							if (ratio <= 0.f) {
								// ⚠️ UN RAPPORT NUL OU NEGATIF NE SE CORRIGE PAS EN SILENCE :
								//    il donnerait une hauteur absurde ou une division par zero.
								//    On le compte et on monte le contenu EN FLUX, sans imposer
								//    de rectangle — le document garde ce qu'il a ecrit ailleurs.
								++report.unhonoredAttributes;
								const NkVec2 cA0 = ctx.layout.cursor;
								MountBody(ctx, w, state, report, depth + 1u, horizontal, false, hooks);
								Note(ctx, report, id, t, BlockConsumed(ctx, cA0), depth, true, horizontal,
									 &ctx.layout.region);
								++report.mounted;
								return;
							}
							float32 width = ctx.layout.region.w - (ctx.layout.cursor.x - ctx.layout.region.x);
							float32 sW = 0.f, sH = 0.f;
							if (ReadVec2(w, "size", sW, sH) && sW > 0.f)
								width = sW;
							const NkRect rA = ctx.NextItemRect(width, width / ratio);
							{
								const NkGuiLayout savedA = ctx.layout;
								ctx.BeginLayout(rA);
								MountBody(ctx, w, state, report, depth + 1u, horizontal, false, hooks);
								ctx.layout = savedA;
							}
							Note(ctx, report, id, t, rA, depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Overlay: {
							// ⚠️ LA BRIQUE EXISTE DEJA : `PushOverlay`/`PopOverlay`. Ce role
							//    ne fait que l'ouvrir au format — et c'est precisement ce qui
							//    manquait, puisque le monteur n'avait aucune facon de dire
							//    « ceci se peint par-dessus » alors que NKGui le sait faire.
							//
							// ⚠️ ET LA SURIMPRESSION N'EST PAS UNE REGION : elle ne deplace
							//    rien, elle change la COUCHE. Le contenu garde donc le flux
							//    courant, et le rectangle note est ce qu'il a consomme.
							const NkVec2 cO = ctx.layout.cursor;
							PushOverlay(ctx);
							MountBody(ctx, w, state, report, depth + 1u, horizontal, false, hooks);
							PopOverlay(ctx);
							++report.overlays;
							Note(ctx, report, id, t, BlockConsumed(ctx, cO), depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Center: {
							// ⚠️ CENTRER DEMANDE DE CONNAITRE LA TAILLE AVANT DE PLACER, ET
							//    UNE INTERFACE IMMEDIATE NE LA CONNAIT QU'APRES. C'est la
							//    vraie difficulte de ce role, et elle ne se contourne pas
							//    sans mentir. Deux issues honnetes existaient :
							//
							//      (a) mesurer a l'image N et centrer a l'image N+1 — le
							//          contenu saute une fois a l'ouverture, et il faut
							//          garder un etat par widget ;
							//      (b) centrer ce que le document DECLARE, c'est-a-dire la
							//          somme des `size` de ses enfants.
							//
							//    (b) est retenue : elle est exacte quand le document dit sa
							//    taille — ce que `size` en flux permet depuis ce matin — et
							//    elle ne fabrique rien quand il ne la dit pas.
							//
							// ⚠️ UN ENFANT SANS `size` N'EST PAS CENTRE, ET C'EST COMPTE. Le
							//    faux confort aurait ete de centrer sur une taille devinee :
							//    le contenu se serait pose a un endroit que personne n'a
							//    demande, et aucun chiffre ne l'aurait dit.
							NkRect rC = pl.placed ? pl.rect : ctx.layout.region;
							if (!pl.placed) {
								rC.w -= (ctx.layout.cursor.x - rC.x);
								rC.h -= (ctx.layout.cursor.y - rC.y);
								rC.x = ctx.layout.cursor.x;
								rC.y = ctx.layout.cursor.y;
							}
							NkRect rSizeC;
							if (!pl.placed && FlowSize(ctx, w, rSizeC))
								rC = rSizeC;
							// La taille DECLAREE du contenu : somme en hauteur, maximum en
							// largeur (l'axe du flux interieur est vertical par defaut).
							float32 totalH = 0.f, maxW = 0.f;
							uint32 withoutSize = 0u;
							const NkArchiveNode *cc = NkGMountBody(w);
							if (cc) {
								for (uint32 k = 0; k < (uint32)cc->array.Size(); ++k) {
									if (!cc->array[k].IsObject() || !cc->array[k].object)
										continue;
									float32 ew = 0.f, eh = 0.f;
									if (ReadVec2(*cc->array[k].object, "size", ew, eh) && (ew > 0.f || eh > 0.f)) {
										totalH += (eh > 0.f) ? eh : ctx.ItemHeight();
										if (ew > maxW)
											maxW = ew;
									} else {
										++withoutSize;
									}
								}
							}
							NkRect insideC = rC;
							if (withoutSize == 0u && totalH > 0.f) {
								const float32 dy = (rC.h - totalH) * 0.5f;
								const float32 dx = (maxW > 0.f) ? (rC.w - maxW) * 0.5f : 0.f;
								insideC.x = rC.x + (dx > 0.f ? dx : 0.f);
								insideC.y = rC.y + (dy > 0.f ? dy : 0.f);
								insideC.w = rC.w - (dx > 0.f ? dx : 0.f);
								insideC.h = rC.h - (dy > 0.f ? dy : 0.f);
								++report.centerings;
							} else if (withoutSize > 0u) {
								report.impossibleCenterings += withoutSize;
							}
							{
								const NkGuiLayout savedC = ctx.layout;
								ctx.BeginLayout(insideC);
								// Meme raison que pour `Padding` : `BeginLayout` ajouterait la
								// marge du theme au point calcule, et les quatre marges du
								// centrage ne seraient plus egales. Mesure : 110/90 contre
								// 90/70, soit l'ecart d'exactement deux marges.
								ctx.layout.cursor = {insideC.x, insideC.y};
								ctx.layout.lineStartX = insideC.x;
								ctx.layout.prevItem = {insideC.x, insideC.y, 0.f, 0.f};
								MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
								ctx.layout = savedC;
							}
							Note(ctx, report, id, t, rC, depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Flow: {
							// Horizontal AVEC retour a la ligne : c'est la seule difference avec
							// une `HBox`, et NKGui la porte deja (`BeginFlow`).
							const float32 gapF = NkGA(w, "gap") ? NkGCount(w, "gap", -1.f) : -1.f;
							const NkVec2 cF = ctx.layout.cursor;
							BeginFlow(ctx, gapF);
							MountBody(ctx, w, state, report, depth + 1u, true, false, hooks);
							EndFlow(ctx);
							Note(ctx, report, id, t, BlockConsumed(ctx, cF), depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
						case NkGuiRole::NK_GuiRole_Grid: {
							// `columns` est le seul attribut que NKGui demande. Un document qui ne
							// le donne pas decrit une grille d'UNE colonne -- ce qui est une
							// colonne, pas une erreur.
							const int32 columns = (int32)NkGCount(w, "columns", 1.f);
							const float32 gapG = NkGA(w, "gap") ? NkGCount(w, "gap", -1.f) : -1.f;
							// ⚠️ `sizes` EST ECRIT PAR LE FORMAT ET NKGui NE LE PREND PAS.
							//    `BeginGrid` n'a que le NOMBRE de colonnes. On le COMPTE plutot
							//    que de le jeter en silence : le document obtiendrait des colonnes
							//    EGALES la ou il demande des largeurs, et rien ne le dirait. Un
							//    document rendu AUTREMENT que demande est plus couteux qu'un
							//    document refuse.
							if (NkGA(w, "sizes"))
								++report.unhonoredAttributes;
							const NkVec2 cG = ctx.layout.cursor;
							BeginGrid(ctx, columns < 1 ? 1 : columns, gapG);
							MountBody(ctx, w, state, report, depth + 1u, false, false, hooks);
							EndGrid(ctx);
							Note(ctx, report, id, t, BlockConsumed(ctx, cG), depth, true, horizontal, &ctx.layout.region);
							++report.mounted;
							return;
						}
