/**
 * @file NkGuiBuilderPainting.inl
 * @brief Le monteur, la peinture et le relevé : image ou marque d'image manquante, lecture d'un couple de
 *        nombres, grille, exposition d'un widget au relevé, notes du compte rendu, copie de texte.
 * @note Morceau de NkGuiBuilder.h (découpé le 30/12/2026), inclus à sa place dans le corps de la classe NkGuiBuilder ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

				/// Peint une image dans `r`, ou signale VISIBLEMENT qu'elle manque.
				///
				/// 🔴 LE MARQUEUR N'EST PAS UN ORNEMENT, ET SA COULEUR A DEJA ETE PAYEE.
				///    Le role `Host` a appris cette lecon en septembre : sa premiere
				///    version tracait son cadre en `theme.border`, le banc comptait
				///    3 778 pixels et passait au VERT alors que l'image ne montrait
				///    RIEN -- la bordure est a neuf de luminance de l'aplat du panneau.
				///    Un marqueur qu'aucun oeil ne voit ne signale rien. On reprend donc
				///    la porte unique : `textMuted` et les hachures, qui disent « rien
				///    n'est monte ici » et qu'aucun contenu d'application n'imite.
				///
				/// ⚠️ ELLE RESPECTE LES PROPORTIONS. Etirer une image pour remplir un
				///    rectangle est un defaut qui ne se voit pas sur un carre et saute
				///    aux yeux sur une photo -- donc qui passerait tous les bancs et
				///    aucune relecture. L'image est CONTENUE et centree.
				static void PaintImage(NkGuiContext &ctx, const NkString &name, const NkRect &r,
									   NkGuiMountReport &report) noexcept {
					if (r.w <= 0.f || r.h <= 0.f)
						return;
					uint32 tex = 0;
					NkVec2 size{0.f, 0.f};
					if (!NkGuiResolveImage(name.CStr(), tex, size) || size.x <= 0.f || size.y <= 0.f) {
						++report.unresolvedImages;
						++report.unhonoredAttributes;
						NkGuiDrawList &dl = ctx.DL();
						const NkColor line = ctx.theme.textMuted;
						dl.AddRect(r, line, 1.f);
						NkGuiHatch(dl, r, line);
						return;
					}
					// MUTATION DE BANC, NK_IMAGE_MUTATION=etire : l'image remplit son
					// rectangle sans egard aux proportions -- la version naive, celle
					// qu'on ecrit en premier. Elle existe pour que le critere C4 de
					// `--sonde-images` ait quelque chose a refuter : un critere
					// qu'aucune mutation ne fait rougir ne prouve rien. Sans la
					// variable, ce bloc ne change absolument rien.
					static const bool kStretched = []() {
						const char *v = getenv("NK_IMAGE_MUTATION");
						return v && v[0] == 'e';
					}();
					// « Contenir » : le plus petit des deux facteurs, jamais le plus grand.
					const float32 fx = r.w / size.x;
					const float32 fy = r.h / size.y;
					const float32 f = fx < fy ? fx : fy;
					const float32 w = kStretched ? r.w : size.x * f;
					const float32 h = kStretched ? r.h : size.y * f;
					const NkRect dst{r.x + (r.w - w) * 0.5f, r.y + (r.h - h) * 0.5f, w, h};
					ctx.DL().AddImage(tex, dst, NkVec2(0.f, 0.f), NkVec2(1.f, 1.f), NkColor(255, 255, 255, 255));
					++report.paintedImages;
				}

				/// `pos = (120, 80)` est un JETON NU : deux nombres entre parentheses.
				static bool ReadVec2(const NkArchive &b, const char *key, float32 &x, float32 &y) noexcept {
					const NkArchiveNode *n = b.FindNode(NkStringView(key));
					if (!n)
						return false;
					float32 v[4];
					const uint32 c = NkGNumbersInLexeme(n->Lexeme(), v, 4u);
					if (c < 2u)
						return false;
					x = v[0];
					y = v[1];
					return true;
				}

				/// ⚠️ LE RECTANGLE D'UN WIDGET SE LIT DANS `layout.prevItem`, PAS DANS
				/// `lastItemRect`. Mesure du 2026-09-14, et elle a coute un releve faux :
				/// `lastItemRect` n'est pose que par `ButtonBehavior` et `BeginDropTarget`,
				/// c'est-a-dire par les widgets INTERACTIFS. Un `Text`, un `Separator`, un
				/// `Spacer` ne l'ecrivent jamais : le relever apres eux rend le rectangle du
				/// dernier BOUTON rencontre. Le premier releve de ce banc annoncait donc
				/// « 4 chevauchements » sur un empilement parfaitement correct.
				/// `layout.prevItem`, lui, est pose par CHAQUE `NextItemRect` -- tous les
				/// widgets auto-places y passent, interactifs ou non.
				/// ⚠️ ELLE PREND LA REGION, ET CE N'EST PAS UN PARAMETRE DE CONFORT :
				///    c'est le seul endroit du fichier par ou passent TOUS les widgets
				///    montes, avec le rectangle qu'ils ont REELLEMENT pris. Compter le
				///    debordement ailleurs aurait voulu dire le compter dans chaque `case`,
				///    c'est-a-dire en oublier.
				/// La grille d'une toile, au pas du MONDE, decoupee sur la zone.
				///
				/// ⚠️ LE PAS S'ADAPTE AU ZOOM, ET SANS CA LA GRILLE EST INUTILISABLE.
				///    Un pas fixe en unites de monde donne, a zoom 0,05, une bouillie de
				///    traits a un pixel d'intervalle -- et a zoom 40, une seule ligne a
				///    l'ecran. On monte donc par puissances de dix jusqu'a ce qu'un pas
				///    fasse au moins huit pixels : la grille garde toujours une densite
				///    lisible, quel que soit le cadrage.
				static void PaintGrid(NkGuiContext &ctx, const NkRect &r, const NkGuiView &view) noexcept {
					const float32 z = view.zoom > 0.0001f ? view.zoom : 1.f;
					float32 step = 10.f;
					while (step * z < 8.f)
						step *= 10.f;
					while (step * z > 160.f)
						step *= 0.1f;
					NkGuiDrawList &dl = ctx.DL();
					const NkColor line = ctx.theme.border;
					const NkVec2 hg = view.ToWorld(NkVec2(r.x, r.y), r);
					const NkVec2 bd = view.ToWorld(NkVec2(r.x + r.w, r.y + r.h), r);
					// On part du premier multiple du pas APRES le bord : sinon la grille
					// glisserait avec le cadrage au lieu d'etre ancree au monde.
					float32 x = (float32)((int64)(hg.x / step) - 1) * step;
					for (; x < bd.x; x += step) {
						const float32 sx = view.ToScreen(NkVec2(x, 0.f), r).x;
						if (sx >= r.x && sx <= r.x + r.w)
							dl.AddLine(NkVec2(sx, r.y), NkVec2(sx, r.y + r.h), line, 1.f);
					}
					float32 y = (float32)((int64)(hg.y / step) - 1) * step;
					for (; y < bd.y; y += step) {
						const float32 sy = view.ToScreen(NkVec2(0.f, y), r).y;
						if (sy >= r.y && sy <= r.y + r.h)
							dl.AddLine(NkVec2(r.x, sy), NkVec2(r.x + r.w, sy), line, 1.f);
					}
				}

				/// Remet a l'ecouteur de `id`, s'il y en a un, ce qui vient de lui arriver.
				///
				/// ⚠️ ELLE SORT TOUT DE SUITE QUAND PERSONNE N'ECOUTE, et ce n'est pas une
				///    micro-optimisation : `Exposer` est appelee pour CHAQUE widget de
				///    CHAQUE image. Sans ce test en tete, un document de mille widgets
				///    paierait mille recherches dans une table vide, soixante fois par
				///    seconde.
				///
				/// ⚠️ ELLE N'INVENTE PAS DE SOURCE POUR CE QUI N'EN A PAS. Seuls les
				///    evenements que `NkGuiInput` porte VRAIMENT partent d'ici : pointeur,
				///    molette, et le focus clavier. La manette, le tactile, la fenetre et
				///    les customs attendent leur acheminement -- et
				///    `NkGuiEventHasSources()` continue de le dire.
				// (28/12/2026) ExposeWidget, et non Expose : X11/X.h definit la macro `Expose` (un numero d'evenement),
				// qui cassait cette declaration sous Linux des que la fenetre etait incluse avant le monteur.
				static void ExposeWidget(NkGuiContext &ctx, NkGuiMountReport &report, const NkString &id,
										 const NkRect &r) noexcept {
					NkGuiListeners *tab = NkGuiListenersSet();
					if (!tab || !tab->HasListeners() || id.Empty() || r.w <= 0.f || r.h <= 0.f)
						return;
					const NkGuiInput &in = ctx.input;
					const NkVec2 p = in.mousePos;
					const bool inside = (p.x >= r.x && p.x <= r.x + r.w && p.y >= r.y && p.y <= r.y + r.h);
					// ⚠️ LE SURVOL DE L'IMAGE PRECEDENTE VIENT DE LA TABLE, PAS DE LA
					//    SOURIS -- et la premiere version s'y est trompee. `NewFrame`
					//    consomme `mousePosPrev` puis l'ECRASE avec la position courante :
					//    apres lui, « la position de l'image d'avant » EST la position
					//    courante, donc `insideBefore` valait toujours `dedans` et
					//    `Entre`/`Sorti` ne partaient jamais. Voir
					//    `NkGuiListeners::WasHovered`, ou la mesure est ecrite.
					const bool insideBefore = tab->WasHovered(id);
					tab->SetHover(id, inside);

					NkGuiEvtDetail e;
					e.zone = id;
					e.rect = r;
					e.screen = p;
					e.local = NkVec2(p.x - r.x, p.y - r.y);
					e.ctrl = in.ctrlDown;
					e.shift = in.shiftDown;
					e.alt = in.altDown;
					e.hovered = inside;
					e.pointer = NkGuiEvtDetail::Device::NK_Device_Mouse;

					if (inside && !insideBefore) {
						e.type = NkGuiEvent::NK_GuiEvent_Pointer_Enter;
						(void)tab->Serve(e);
					} else if (!inside && insideBefore) {
						// ⚠️ LA SORTIE SE REMET MEME SI LE POINTEUR EST LOIN. C'est le
						//    seul evenement qu'on envoie a une zone NON survolee : sans
						//    lui, un widget garderait son etat de survol pour toujours
						//    des que la souris en sort vite.
						e.type = NkGuiEvent::NK_GuiEvent_Pointer_Leave;
						(void)tab->Serve(e);
						++report.exposedEvents;
						return;
					}
					if (!inside)
						return;
					if (in.mouseDelta.x != 0.f || in.mouseDelta.y != 0.f) {
						e.type = NkGuiEvent::NK_GuiEvent_Pointer_Move;
						e.delta = in.mouseDelta;
						(void)tab->Serve(e);
						e.delta = NkVec2(0.f, 0.f);
					}
					for (int32 b = 0; b < 3; ++b) {
						e.button = b;
						if (in.mouseClicked[b]) {
							e.type = NkGuiEvent::NK_GuiEvent_Pointer_Down;
							(void)tab->Serve(e);
						}
						if (in.mouseReleased[b]) {
							e.type = NkGuiEvent::NK_GuiEvent_Pointer_Up;
							(void)tab->Serve(e);
						}
						if (in.mouseDoubleClicked[b]) {
							e.type = NkGuiEvent::NK_GuiEvent_Double_Click;
							(void)tab->Serve(e);
						}
					}
					e.button = -1;
					// ⚠️ LA MOLETTE RESERVEE EST RESPECTEE. `ctx.input.wheel` vaut deja
					//    zero quand un menu ou un popup l'a reservee (regle du 05/09) : la
					//    lire telle quelle suffit, et c'est ce qui empeche une toile de
					//    zoomer « a travers » un menu ouvert.
					if (in.wheel != 0.f || in.wheelH != 0.f) {
						e.type = NkGuiEvent::NK_GuiEvent_Wheel;
						e.delta = NkVec2(in.wheelH, in.wheel);
						(void)tab->Serve(e);
					}
					++report.exposedEvents;
				}

				/// Le releve d'un widget monte -- ET, depuis le 27/09, le seul endroit d'ou
				/// les evenements partent vers l'application.
				///
				/// 🔴 POURQUOI ICI, ET NULLE PART AILLEURS. Son commentaire d'origine le
				///    disait deja pour le debordement : « c'est le seul endroit du fichier
				///    par ou passent TOUS les widgets montes, avec le rectangle qu'ils ont
				///    REELLEMENT pris. Compter le debordement ailleurs aurait voulu dire le
				///    compter dans chaque `case`, c'est-a-dire en oublier. » Exposer les
				///    evenements a exactement le meme besoin : trente-sept `case` moins un,
				///    c'est un widget muet que personne ne remarquera.
				///
				/// ⚠️ `ctx` EST DEVENU SON PREMIER PARAMETRE, et les 37 appels ont ete
				///    changes d'un seul coup. Un parametre ajoute avec une valeur par
				///    defaut aurait compile en laissant la plupart des sites muets -- la
				///    forme exacte de « declarer n'est pas livrer ».
				static void Note(NkGuiContext &ctx, NkGuiMountReport &report, const NkString &id, NkStringView role,
								 const NkRect &r, uint32 depth, bool container, bool axisHorizontal,
								 const NkRect *region = nullptr) noexcept {
					// ═══════════════════════════════════════════════════════
					//  🔴 L'IDENTIFIANT DU DOCUMENT DEVIENT LA CLE DU RELEVE
					// ═══════════════════════════════════════════════════════
					//  Mesure du 28/09 : une sonde qui cherchait
					//  « design.exporter » dans la barre d'outils trouvait SEPT
					//  boutons, tous avec une cle VIDE et un libelle VIDE (ils
					//  portent une icone, pas un texte). Aucun n'etait nommable :
					//  le releve ne montrait que sept rectangles anonymes.
					//
					//  Or la cle stable existe exactement pour ca --
					//  `NkGuiIntrospectKey` : « le libelle CHANGE [...] la cle
					//  stable de l'application ». Un document a DEJA un
					//  identifiant par widget ; il n'arrivait simplement jamais
					//  jusqu'au releve.
					//
					//  ⚠️ SANS ELLE, TOUTE SONDE QUI VISE UN WIDGET MONTE DOIT
					//     LE DEVINER PAR SON RANG. Un rang se decale des qu'on
					//     insere un separateur -- et le banc continue de passer,
					//     en mesurant le voisin.
					//  ⚠️ LES CONTENEURS SONT EXCLUS, ET LA MESURE L'A EXIGE.
					//     `NkGuiIntrospectKey` nomme LA DERNIERE NOTE POSEE
					//     (son contrat le dit). Un `HBox` ne pose aucune note
					//     lui-meme et se `Noter` APRES ses enfants : sa cle
					//     atterrissait donc sur le DERNIER bouton. Mesure :
					//     « bouton 7 : cle = "outils" » -- l'identifiant de la
					//     boite, colle a `design.exporter`. Un widget portait le
					//     nom de son parent, ce qui est pire que pas de nom.
					if (!container && id.Size() > 0u)
						NkGuiIntrospectKey(ctx, id.CStr());
					ExposeWidget(ctx, report, id, r);
					NkGuiMountItem it;
					it.id = id;
					it.role = NkString(role);
					it.rect = r;
					it.depth = depth;
					it.container = container;
					it.horizontalAxis = axisHorizontal;
					// Un demi-pixel de tolerance : les rectangles sont en flottants et un
					// bord qui touche exactement n'est pas un debordement.
					if (region &&
						(r.x + r.w > region->x + region->w + 0.5f || r.y + r.h > region->y + region->h + 0.5f)) {
						++report.overflows;
						it.overflows = true;
					}
					report.items.PushBack(it);
				}

				static void Copy(char *dst, int32 size, const NkString &s) noexcept {
					int32 i = 0;
					for (; i < size - 1 && i < (int32)s.Size(); ++i)
						dst[i] = s.Data()[i];
					dst[i] = '\0';
				}
