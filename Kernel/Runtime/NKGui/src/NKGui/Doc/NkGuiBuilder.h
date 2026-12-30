/**
 * @file NkGuiBuilder.h
 * @brief Le monteur : monter un document `.nkgui` lu en widgets immédiats, image après image.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-monteur.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIBUILDER_H__
#define __NKENTSEU_NKGUI_NKGUIBUILDER_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKGui/Core/NkGuiContext.h"
#include "NKGui/Core/NkGuiFont.h"  // ctx.font->Valid(), Face(), Ascent() : le contexte ne fait que la déclarer
#include "NKGui/Core/NkGuiIcons.h" // P12 : `icon`, dessine par le jeu que l'hote pose
#include "NKGui/Widgets/NkGuiWidgets.h"
#include "NKGui/Doc/NkGuiTargets.h"		 // P27 : `platform`, le design par plateforme
#include "NKGui/Doc/NkGuiLayouts.h" // P10 : `layout`, APPLIQUE par `DockSpace`
#include "NKGui/Doc/NkGuiListeners.h"	 // la table des ecouteurs, remplie par l'hote
#include "NKGui/Doc/NkGuiLanguages.h"		 // `@t:cle` -> le texte dans la langue courante
#include "NKGui/Doc/NkGuiImages.h"		 // le registre nom -> texId, televerse une fois
#include "NKGui/Doc/NkGuiTokens.h"		 // P1 : la table des jetons, lue par NkGuiColor
#include "NKSerialization/NkGui/NkGuiArchive.h"
#include <cstdlib> // getenv : la mutation de banc `sansmarqueur` de la zone hote

namespace nkentseu {
	namespace nkgui {

#include "NKGui/Doc/NkGuiRoles.inl"		   // les rôles et leurs noms
#include "NKGui/Doc/NkGuiMountReport.inl"  // le compte rendu et l'état du montage
#include "NKGui/Doc/NkGuiBlockReaders.inl" // la lecture des clés d'un bloc
#include "NKGui/Doc/NkGuiPlacement.inl"	   // placement, taille relative, drapeaux, couleur, apparence au repos
#include "NKGui/Doc/NkGuiMountHooks.inl"   // la vue et les crochets de l'hôte

		// =====================================================================
		//  LE MONTEUR
		// =====================================================================
		/**
		 * @class NkGuiBuilder
		 * @brief Le monteur : monte un document .nkgui dans un contexte NKGui, en deux phases (recenser, puis
		 * monter).
		 */
		class NkGuiBuilder {
			public:
				/**
				 * @fn Prepare
				 * @brief Phase 1 : recenser les cles d'etat de tout le document. A appeler
				 * AVANT `Monter` -- voir l'avertissement de `NkGuiMountState`.
				 * @param doc Le document .nkgui lu.
				 * @param state L'état persistant, complété des clés et des dispositions.
				 */
				static void Prepare(const NkArchive &doc, NkGuiMountState &state) noexcept {
					// ── P10 : LES DISPOSITIONS, LUES ICI ET NULLE PART AILLEURS ──
					// Une seule lecture par document, avant le montage : `DockSpace` les
					// consulte ensuite sans relire l'archive. Les lire dans le `case`
					// aurait reparse la section `layout` a chaque image.
					state.layouts.Clear();
					state.layoutReport = NkGuiLayoutsReport();
					(void)NkGuiReadLayouts(doc, state.layouts, state.layoutReport);
					const NkArchiveNode *body = NkGMountBody(doc);
					if (!body)
						return;
					for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
						if (!body->array[i].IsObject() || !body->array[i].object)
							continue;
						const NkArchive &sec = *body->array[i].object;
						if (!NkGWordEqual(NkGuiArchive::TypeOf(sec), "widgets"))
							continue;
						PrepareBody(sec, state);
					}
				}

				/**
				 * @fn Mount
				 * @brief Phase 2 : monter le document dans `ctx`, au curseur courant.
				 * L'appelant a deja fait `ctx.BeginLayout(region)`.
				 * @param ctx Le contexte NKGui.
				 * @param doc Le document.
				 * @param state L'état persistant, préparé.
				 * @param report Le rapport du montage.
				 * @param hooks Les crochets de l'hôte ; nul : aucun.
				 */
				static void Mount(NkGuiContext &ctx, const NkArchive &doc, NkGuiMountState &state,
								  NkGuiMountReport &report, NkGuiMountHooks *hooks = nullptr) noexcept {
					const NkArchiveNode *body = NkGMountBody(doc);
					if (!body)
						return;
					// ⚠️ LES CALQUES D'ABORD, QUEL QUE SOIT L'ORDRE DU FICHIER. Le
					//    document 2 §1 appelle `geometry` « les calques du canvas » : un
					//    calque qui passerait devant les widgets ne serait plus un calque.
					//    Une PASSE SEPAREE le garantit ; le peindre dans la boucle d'apres
					//    aurait rendu l'ordre de peinture dependant de l'ordre d'ecriture.
					for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
						if (!body->array[i].IsObject() || !body->array[i].object)
							continue;
						// ⚠️ LA PASSE `geometry` NE RECOIT PAS LE CROCHET, ET C'EST MOTIVE.
						//    Une `shape` est un CALQUE : ni role, ni etat, ni evenement. Le
						//    crochet sert a desactiver un widget, a lui choisir la couleur de
						//    son etat et a pousser sa donnee liee -- une forme n'a aucune des
						//    trois. L'appeler ici ferait courir `Avant`/`Apres` sur un objet
						//    qui n'est pas un widget, et fausserait les compteurs par etat.
						if (NkGWordEqual(NkGuiArchive::TypeOf(*body->array[i].object), "geometry"))
							MountGeometry(ctx, *body->array[i].object, report);
					}
					for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
						if (!body->array[i].IsObject() || !body->array[i].object)
							continue;
						const NkArchive &sec = *body->array[i].object;
						const NkStringView name = NkGuiArchive::TypeOf(sec);
						++report.sections;
						report.sectionNames.PushBack(NkString(name));
						if (NkGWordEqual(name, "behavior")) {
							++report.behaviors;
							continue;
						}
						if (NkGWordEqual(name, "animation")) {
							++report.animations;
							continue;
						}
						if (!NkGWordEqual(name, "widgets"))
							continue; // geometry, controller, callback, fonts, include
						// ⚠️ LA RACINE PORTE LA POLITIQUE QUAND L'HOTE A OUVERT LA BANDE.
						//    Le cas est reel et c'est celui de NKUIDesign : la barre
						//    appartient a la COQUILLE (`BuildMenuBar`), le document n'a
						//    donc aucun noeud `MenuBar` ou accrocher `maxMenus`. Sans
						//    cette lecture, un document monte dans une bande d'hote ne
						//    pourrait DECLARER son plafond -- il faudrait une ligne de
						//    C++ par application, exactement ce que Rodolf refuse
						//    (28/09 : « pense toujours aux utilisateurs autres que nous »).
						//    Hors bande ouverte, les deux cles sont ignorees : elles ne
						//    veulent rien dire ailleurs.
						if (ctx.menuBarOpen) {
							const float32 reserved = NkGCount(sec, "reserveDroite", 0.f);
							const float32 maxM = NkGCount(sec, "maxMenus", -1.f);
							if (reserved > 0.f || maxM >= 0.f)
								NkGuiMenuBarPolicy(ctx,
												   reserved > 0.f ? (ctx.menuBarRect.x + ctx.menuBarRect.w - reserved)
																  : ctx.menuBarLimit,
												   maxM >= 0.f ? (int32)maxM : -1);
						}
						// La racine de `widgets` est ABSOLUE par nature : rien ne la contient,
						// donc aucun conteneur ne peut y declarer son mode -- et le corpus
						// l'atteste (`03` pose son `Window` a la racine depuis le premier jour).
						MountBody(ctx, sec, state, report, 0u, false, /*parentAbsolute=*/true, hooks);
					}
				}

				// =====================================================================
				//  MONTER UNE RACINE NOMMEE : un document, plusieurs regions
				// =====================================================================
				/**
				 * @fn Mount
				 * @brief Monte UNIQUEMENT la partie du document que `racine` nomme, au curseur
				 * courant. Rend vrai si la racine a ete trouvee.
				 *
				 * 🔴 LE MANQUE QUE TROIS APPLICATIONS PAYAIENT DEJA. `Monter` monte
				 *    TOUTES les sections `widgets` d'un document, dans l'ordre du
				 *    fichier, au curseur courant : et `MountBody` est privee. Or une
				 *    coquille d'editeur pose la barre de menu, la barre d'outils, la
				 *    barre d'etat et ses panneaux a des INSTANTS et dans des REGIONS
				 *    differents : un seul document ne pouvait donc pas les servir tous.
				 *
				 *    Le prix se comptait en fichiers : NkAntenne a **25 documents la ou
				 *    5 auraient suffi**, NkAnimaEditor en a quatre, NKUIDesign deux.
				 *    L'agent de NkAntenne l'a nomme dans son rapport comme « la raison
				 *    premiere » de son eparpillement, et l'exemplaire de NkAnimaEditor
				 *    portait deja la phrase : « **il manque
				 *    `Monter(ctx, doc, "racine")`** ». La voici.
				 *
				 * ⚠️ DEUX FACONS DE NOMMER UNE RACINE, ET L'ORDRE EST ECRIT. On cherche
				 *    d'abord une SECTION `widgets "nom" { ... }`, puis, a defaut, un
				 *    WIDGET de premier niveau portant cet identifiant. Les deux sont de
				 *    vraies racines : la premiere regroupe plusieurs widgets, la seconde
				 *    en designe un (avec sa descendance). Chercher le widget d'abord
				 *    aurait rendu impossible d'avoir une section et un widget du meme
				 *    nom : et c'est la section qui est le cas general.
				 *
				 * ⚠️ ET UNE RACINE INTROUVABLE NE SE TAIT PAS. Rendre faux ne suffit
				 *    pas : un appelant qui ignore le retour monterait une region VIDE,
				 *    sans erreur, et chercherait a la main pourquoi sa barre a disparu.
				 *    `missingRoots` est compte ET le nom demande est garde, parce
				 *    qu'un compteur sans le nom dit qu'il manque quelque chose sans dire
				 *    quoi. C'est la faute de frappe la plus probable de tout ce lot.
				 *
				 * ⚠️ ELLE NE MONTE PAS LES CALQUES `geometry`. `Monter` les peint en
				 *    passe separee, AVANT tout, pour qu'un calque ne passe jamais devant
				 *    un widget ; les repeindre a chaque racine nommee les empilerait
				 *    autant de fois qu'il y a de bandes. Un document qui a des calques
				 *    ET des racines nommees passe donc par `Monter` pour ses calques.
				 * @param ctx Le contexte NKGui.
				 * @param doc Le document.
				 * @param root Le nom de la racine.
				 * @param state L'état persistant, préparé.
				 * @param report Le rapport ; une racine introuvable y est comptée et nommée.
				 * @param hooks Les crochets de l'hôte ; nul : aucun.
				 * @return Faux si la racine est nulle ou introuvable.
				 */
				static bool Mount(NkGuiContext &ctx, const NkArchive &doc, const char *root, NkGuiMountState &state,
								  NkGuiMountReport &report, NkGuiMountHooks *hooks = nullptr) noexcept {
					const NkArchiveNode *body = NkGMountBody(doc);
					if (!body || !root) {
						++report.missingRoots;
						if (root)
							report.lastMissingRoot = NkString(root);
						return false;
					}
					// ── 1. une SECTION `widgets "nom"` ──────────────────────────
					for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
						if (!body->array[i].IsObject() || !body->array[i].object)
							continue;
						const NkArchive &sec = *body->array[i].object;
						if (!NkGWordEqual(NkGuiArchive::TypeOf(sec), "widgets"))
							continue;
						const NkString id(NkGuiArchive::IdOf(sec));
						if (id.Size() == 0u || !NkGWordEqual(NkStringView(id.CStr()), root))
							continue;
						++report.sections;
						report.sectionNames.PushBack(NkString("widgets"));
						++report.mountedRoots;
						// Meme raison qu'en haut : la racine d'un `widgets` est ABSOLUE,
						// rien ne la contient.
						MountBody(ctx, sec, state, report, 0u, false, /*parentAbsolute=*/true, hooks);
						return true;
					}
					// ── 2. a defaut, un WIDGET de premier niveau ────────────────
					for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
						if (!body->array[i].IsObject() || !body->array[i].object)
							continue;
						const NkArchive &sec = *body->array[i].object;
						if (!NkGWordEqual(NkGuiArchive::TypeOf(sec), "widgets"))
							continue;
						const NkArchiveNode *cw = NkGMountBody(sec);
						if (!cw)
							continue;
						for (uint32 k = 0; k < (uint32)cw->array.Size(); ++k) {
							if (!cw->array[k].IsObject() || !cw->array[k].object)
								continue;
							const NkArchive &w = *cw->array[k].object;
							const NkString id(NkGuiArchive::IdOf(w));
							if (id.Size() == 0u || !NkGWordEqual(NkStringView(id.CStr()), root))
								continue;
							++report.mountedRoots;
							MountBlock(ctx, w, state, report, 0u, false, /*parentAbsolute=*/true, hooks);
							return true;
						}
					}
					++report.missingRoots;
					report.lastMissingRoot = NkString(root);
					return false;
				}

				// ═══════════════════════════════════════════════════════════════
				//  MONTER UN BLOC ISOLE, hors de toute section (2026-09-28)
				// ═══════════════════════════════════════════════════════════════
				//  C'est la porte dont `NkGuiMountPattern` a besoin : instancier un
				//  patron a l'execution, c'est monter UN bloc qui ne vient d'aucune
				//  section `widgets` du document.
				//
				//  ⚠️ ELLE N'OUVRE RIEN DE NEUF : `MountBody` est exactement ce
				//     que `Monter` appelle pour chaque section. La rendre
				//     accessible ne change aucun chemin existant -- c'est une porte
				//     de plus sur la meme piece, pas une seconde piece.
				//
				//  ⚠️ `parentAbsolute = false` PAR DEFAUT, et c'est l'inverse du choix
				//     des sections. Une section `widgets` est absolue « par nature :
				//     rien ne la contient ». Un patron, lui, est monte DANS quelque
				//     chose -- une zone hote, un menu deja ouvert : il suit le flux
				//     de son hote, sinon il se poserait a l'origine de l'ecran.
				/**
				 * @fn MountBlock
				 * @brief Monte un seul bloc qui ne vient d'aucune section `widgets` (porte de NkGuiMountPattern).
				 * @param ctx Le contexte NKGui.
				 * @param block Le bloc.
				 * @param state L'état persistant.
				 * @param report Le rapport du montage.
				 * @param hooks Les crochets de l'hôte ; nul : aucun.
				 * @param depth La profondeur d'imbrication.
				 * @param horizontal Vrai si le parent range ses enfants en ligne.
				 * @param parentAbsolute Faux par défaut : le bloc suit le flux de son hôte.
				 */
				static void MountBlock(NkGuiContext &ctx, const NkArchive &block, NkGuiMountState &state,
									   NkGuiMountReport &report, NkGuiMountHooks *hooks = nullptr, uint32 depth = 0u,
									   bool horizontal = false, bool parentAbsolute = false) noexcept {
					MountBody(ctx, block, state, report, depth, horizontal, parentAbsolute, hooks);
				}

			private:
				// ── phase 1 ──────────────────────────────────────────────────
				// ── LES CALQUES (`geometry`) ─────────────────────────
				// Une forme ne touche NI le curseur NI la region : elle n'est dans aucun
				// flux, elle EST son rectangle. C'est ce qui la distingue d'un widget
				// pose -- un widget garde un role, un etat, un evenement ; un calque n'en
				// a aucun (document 3, a propos de `geometry` : « ce qui en ferait un
				// calque et non un widget, donc sans role, sans etat, sans evenement »).
				static void MountGeometry(NkGuiContext &ctx, const NkArchive &sec, NkGuiMountReport &report) noexcept {
					const NkArchiveNode *c = NkGMountBody(sec);
					if (!c)
						return;
					for (uint32 k = 0; k < (uint32)c->array.Size(); ++k) {
						if (!c->array[k].IsObject() || !c->array[k].object)
							continue;
						const NkArchive &fo = *c->array[k].object;
						if (!NkGWordEqual(NkGuiArchive::TypeOf(fo), "shape"))
							continue; // la validation le signale ; le monteur ne devine pas
						++report.shapes;
						float32 v[4];
						NkRect r{0.f, 0.f, 0.f, 0.f};
						const NkArchiveNode *np = fo.FindNode(NkStringView("pos"));
						const NkArchiveNode *ns = fo.FindNode(NkStringView("size"));
						if (np && NkGNumbersInLexeme(np->Lexeme(), v, 4u) >= 2u) {
							r.x = v[0];
							r.y = v[1];
						}
						if (ns && NkGNumbersInLexeme(ns->Lexeme(), v, 4u) >= 2u) {
							r.w = v[0];
							r.h = v[1];
						}
						const NkString nature = NkGText(fo, "kind", "rect");
						const NkString id(NkGuiArchive::IdOf(fo));
						// La couleur : un JETON NU `#RRGGBB`. Faute de couleur ecrite, on prend
						// l'encre du THEME -- jamais un noir invente, invisible sur fond sombre.
						NkColor col = ctx.theme.text;
						const NkArchiveNode *nc = fo.FindNode(NkStringView("color"));
						if (nc)
							(void)NkGuiColor(nc->Lexeme(), col);
						bool painted = true;
						if (NkGWordEqual(NkStringView(nature), "rect")) {
							ctx.DL().AddRectFilled(r, col, NkGCount(fo, "radius", 0.f));
						} else if (NkGWordEqual(NkStringView(nature), "ellipse")) {
							ctx.DL().AddEllipseFilled({r.x + r.w * 0.5f, r.y + r.h * 0.5f}, r.w * 0.5f, r.h * 0.5f,
													  col);
						} else if (NkGWordEqual(NkStringView(nature), "text")) {
							const NkString txt = NkGText(fo, "text", "");
							if (txt.Size() > 0 && ctx.font && ctx.font->Valid())
								ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {r.x, r.y + ctx.font->Ascent()},
												 txt.CStr(), col);
							else
								painted = false;
						} else {
							// `image`, `path`, `frame` : la nature est CONNUE du format et ce
							// monteur ne sait pas la peindre (une image demande une texture, un
							// trace demande ses points). Comptee, jamais devinee.
							painted = false;
						}
						if (painted)
							++report.paintedShapes;
						else
							++report.unpaintedShapes;
						Note(ctx, report, id, NkStringView("shape"), r, 0u, false, false);
					}
				}

				static void PrepareBody(const NkArchive &block, NkGuiMountState &state) noexcept {
					const NkArchiveNode *c = NkGMountBody(block);
					if (!c)
						return;
					for (uint32 k = 0; k < (uint32)c->array.Size(); ++k) {
						if (!c->array[k].IsObject() || !c->array[k].object)
							continue;
						const NkArchive &w = *c->array[k].object;
						const NkStringView t = NkGuiArchive::TypeOf(w);
						if (NkGIsAppearance(t))
							continue;
						state.Declare(NkStringView(StateKey(w)));
						PrepareBody(w, state);
					}
				}

				/// La cle d'etat d'un widget : son `bind` s'il en a un, sinon son id.
				/// Le `bind` d'abord, parce que deux widgets lies a la meme donnee
				/// doivent partager la valeur -- c'est ce que `bind` veut dire.
				static NkString StateKey(const NkArchive &w) noexcept {
					const NkArchiveNode *b = w.FindNode(NkStringView("bind"));
					if (b)
						return NkString(b->Lexeme());
					return NkString(NkGuiArchive::IdOf(w));
				}

				// ── phase 2 ──────────────────────────────────────────────────
				static void MountBody(NkGuiContext &ctx, const NkArchive &block, NkGuiMountState &state,
									  NkGuiMountReport &report, uint32 depth, bool horizontal, bool parentAbsolute,
									  NkGuiMountHooks *hooks) noexcept {
					const NkArchiveNode *c = NkGMountBody(block);
					if (!c)
						return;
					for (uint32 k = 0; k < (uint32)c->array.Size(); ++k) {
						if (!c->array[k].IsObject() || !c->array[k].object)
							continue;
						MountBlock(ctx, *c->array[k].object, state, report, depth, horizontal, parentAbsolute, hooks);
					}
				}

				/// LES DEUX ENFANTS D'UN SEPARATEUR, chacun dans SA moitie.
				///
				/// ⚠️ ELLE EXISTE POUR UN SEUL APPELANT, ET C'EST ASSUME. `MountBody` monte
				///    tous les enfants dans la MEME region ; un separateur en donne une
				///    DIFFERENTE a chacun de ses deux premiers enfants. Plutot que d'ajouter
				///    un parametre a `MountBody` -- que ses six autres appelants auraient
				///    du passer a vide -- on ecrit la boucle qui fait autre chose.
				/// Les enfants au-dela du deuxieme sont montes dans la seconde moitie : un
				/// document qui en met trois n'en perd aucun, et le releve le montrera.
				static void MountClampedBody(NkGuiContext &ctx, const NkArchive &block, NkGuiMountState &state,
											 NkGuiMountReport &report, uint32 depth, NkGuiMountHooks *hooks,
											 const NkRect &regionA, const NkRect &regionB) noexcept {
					const NkArchiveNode *c = NkGMountBody(block);
					if (!c)
						return;
					uint32 rank = 0;
					for (uint32 k = 0; k < (uint32)c->array.Size(); ++k) {
						if (!c->array[k].IsObject() || !c->array[k].object)
							continue;
						const NkGuiLayout saved = ctx.layout;
						ctx.BeginLayout(rank == 0u ? regionA : regionB);
						MountBlock(ctx, *c->array[k].object, state, report, depth, false, false, hooks);
						ctx.layout = saved;
						++rank;
					}
				}

				/// Appariement du crochet par objet de PILE : `Apres` part meme quand
				/// le `switch` de `MountBlock` sort par un `return` (les conteneurs le
				/// font tous). Voir l'avertissement de `NkGuiMountHooks`.
				struct Guard {
						NkGuiMountHooks *h = nullptr;
						NkGuiContext *ctx = nullptr;
						const NkArchive *w = nullptr;
						NkStringView role;
						NkGuiMountState::Entry *e = nullptr;

						Guard(NkGuiMountHooks *hooks, NkGuiContext &c, const NkArchive &block, NkStringView r,
							  NkGuiMountState::Entry *ent) noexcept
							: h(hooks), ctx(&c), w(&block), role(r), e(ent) {
							if (h)
								h->Before(*ctx, *w, role, e);
						}

						~Guard() {
							if (h)
								h->After(*ctx, *w, role, e);
						}
				};

				static void MountBlock(NkGuiContext &ctx, const NkArchive &w, NkGuiMountState &state,
									   NkGuiMountReport &report, uint32 depth, bool horizontal, bool parentAbsolute,
									   NkGuiMountHooks *hooks) noexcept {
					const NkStringView t = NkGuiArchive::TypeOf(w);

					// L'apparence n'est pas un widget : on la compte, on ne la monte pas.
					if (NkGIsAppearance(t)) {
						if (NkGWordEqual(t, "appearance")) {
							++report.readAppearances;
							if (NkGuiArchive::StateOf(w).Size() > 0 && !StateIsRest(NkGuiArchive::StateOf(w)))
								++report.unappliedStates;
						}
						return;
					}

					const NkGuiRole role = NkGuiRoleFromName(t);
					if (role == NkGuiRole::NK_GuiRole_Unknown) {
						++report.unknownRoles;
						// ⚠️ IL NE DOIT PLUS EMPORTER SES ENFANTS. Le `return` sec qui
						//    vivait ici jetait le SOUS-ARBRE ENTIER, pas seulement le
						//    conteneur inconnu. Mesure du 17/09, deux documents qui ne
						//    different QUE par le role du conteneur :
						//      Panel > Scroll { 3 widgets } + 1  ->  2 montes, 1 utile
						//      Panel > Group  { 3 widgets } + 1  ->  6 montes, 4 utiles
						//    Quatre widgets sur six disparaissaient, et le format, lui,
						//    ACCEPTE le document (`Scroll` est au vocabulaire du
						//    validateur). 17 des 41 roles du format sont dans ce cas.
						//
						//    Perdre le contenu est le PIRE des deux echecs : le document
						//    ne se presente pas comme une erreur, il se presente comme un
						//    document plus pauvre -- et personne ne va chercher ce qui
						//    n'est plus la. On monte donc le sous-arbre dans le flux du
						//    parent, faute de savoir ce que le conteneur imposait.
						//
						// ⚠️ ET LE REPLI N'EST PAS MUET : `unknownRoles` compte toujours,
						//    donc le verdict d'un document qui nomme l'inconnaissable
						//    reste REFUSE. Ce correctif change ce qu'on PERD, jamais ce
						//    qu'on ANNONCE.
						MountBody(ctx, w, state, report, depth + 1u, horizontal, parentAbsolute, hooks);
						return;
					}
					++report.widgets;

					// ── LE PLACEMENT ─────────────────────────────────
					// `pos` n'est LU que si le parent est absolu. Sous un conteneur en flux,
					// des coordonnees ne sont pas ignorees en silence : le VALIDATEUR les
					// refuse (`E-PLACEMENT`). Le monteur n'a pas a deviner ce que le format
					// interdit -- il monte ce qui est juste.
					const bool isContainer =
						(role == NkGuiRole::NK_GuiRole_Window || role == NkGuiRole::NK_GuiRole_Panel ||
						 role == NkGuiRole::NK_GuiRole_Group || role == NkGuiRole::NK_GuiRole_V_Box ||
						 role == NkGuiRole::NK_GuiRole_H_Box
						 // La barre de menus est une BANDE : si le document la
						 // pose, c'est un rectangle de conteneur qu'il pose, pas
						 // la place d'un widget dans un flux.
						 || role == NkGuiRole::NK_GuiRole_Menu_Bar);
					NkGuiPlacement pl;
					if (parentAbsolute)
						pl = NkGuiReadPlacement(w, ctx.layout.region, ctx.ItemHeight(), isContainer);
					if (pl.placed)
						++report.placedWidgets;
					// Ce que CE conteneur impose a SES enfants -- independant de ce que son
					// propre parent lui impose. Confondre les deux rendrait l'absolu contagieux
					// vers le bas, et un dialogue pose enfermerait toute sa descendance dans un
					// mode qu'elle n'a pas demande.
					const bool childrenAbsolute = NkGuiIsAbsolute(w);
					// ⚠️ UNE FEUILLE POSEE PASSE PAR LA PORTE QUE NKGUI A DEJA.
					//    `SetNextItemRect` vaut pour LE PROCHAIN widget auto-place, et le
					//    curseur ne bouge pas. Un conteneur, lui, ouvre une REGION (plus bas) :
					//    ce n'est pas le meme geste, parce qu'un conteneur doit emporter ses
					//    enfants avec lui.
					// 🔴 L'ARMEMENT A CHANGE DE PLACE A LA FUSION, ET CE N'EST PAS COSMETIQUE.
					//    Il vivait ICI, avant que `e` ne soit lu. Depuis que le crochet
					//    d'execution existe, `Avant()` s'execute ENTRE ce point et le widget :
					//    tout ce qu'un crochet ferait qui consomme `NextItemRect` mangerait le
					//    rectangle a la place du widget qui l'attend.
					//    Mesure faite AVANT de deplacer : le seul `Avant()` du depot appelle
					//    `BeginDisabled`, qui ne fait qu'empiler un booleen -- **aujourd'hui**
					//    les deux places donnent le meme resultat. Un crochet est justement
					//    l'endroit ou quelqu'un d'autre ecrira du code demain. On arme donc
					//    AU PLUS PRES DU CONSOMMATEUR, juste avant le `switch`.

					const NkString id(NkGuiArchive::IdOf(w));
					const char *lbl = id.CStr();
					NkGuiMountState::Entry *e = state.Get(NkStringView(StateKey(w)));

					// ═════════════════════════════════════════════════════════
					//  `visible` : ET PERSONNE NE LE LISAIT (27/09)
					// ═════════════════════════════════════════════════════════
					//  🔴 `visible` EST AU VOCABULAIRE UNIVERSEL DU FORMAT DEPUIS
					//     TOUJOURS. Mesure du 27/09 : aucune lecture, nulle part.
					//     Un document qui ecrivait `visible = false` montait son
					//     widget exactement comme les autres. Cinquieme membre de la
					//     meme famille que `tooltip` et la couleur illisible : *le
					//     document declare, personne ne lit, et rien ne le dit.*
					//
					//  ⚠️ DEUX SOURCES, ET L'ORDRE EST CELUI DE `enabled` : le
					//     DOCUMENT pose l'etat de depart, un COMPORTEMENT le change
					//     ensuite (`show` / `hide` / `toggle`). Le second l'emporte,
					//     sinon l'instruction n'aurait aucun effet.
					//
					//  ⚠️ ET UN WIDGET CACHE NE SE MONTE PAS DU TOUT. Le dessiner
					//     transparent le laisserait cliquable ; ne pas l'appeler est
					//     la seule facon de le rendre absent. Il est COMPTE : un
					//     document dont la moitie disparait doit pouvoir se lire dans
					//     le releve.
					// ── P27 : LA CIBLE, AVANT TOUT LE RESTE ───────────────────────
					// Rodolf, 27/09 : « des design specifiques par plateforme […] web,
					// mobile et PC ».
					//
					// ⚠️ ELLE SE LIT AVANT `visible`, ET L'ORDRE EST UN CHOIX. Un widget
					//    ecarte par la plateforme n'est pas « invisible » : il n'existe
					//    pas sur cette cible. Les confondre aurait melange dans un meme
					//    compteur « le document cache ceci » et « ceci n'est pas pour
					//    cette plateforme » : deux causes, deux remedes.
					//
					// ⚠️ ET UN ATTRIBUT SUFFIT PARCE QUE LE MONTEUR NE DESCEND PAS DANS CE
					//    QU'IL NE MONTE PAS. `platform = Mobile` sur une `VBox` ecarte la
					//    boite ET sa descendance, sans une ligne de plus.
					if (NkGA(w, "platform")) {
						NkVector<NkString> targets;
						uint32 nC = NkGStringList(w, "platform", targets);
						// 🔴 UN LECTEUR DE LISTE N'EST PAS UN LECTEUR DE VALEUR, et je
						//    l'avais suppose. Mesure du 27/09 : `platform = [Mobile, Web]`
						//    etait lu, `platform = Mobile` rendait ZERO entree : donc
						//    aucune cible lue, donc aucun ecart et aucune faute comptee.
						//    Le cas SIMPLE, celui que tout document ecrira, ne faisait
						//    rien du tout, et la seule chose qui marchait etait la forme
						//    rare. Trois criteres l'ont dit d'un coup ; un seul, pose sur
						//    la liste, aurait ete vert.
						if (nC == 0u) {
							const NkString one = NkGText(w, "platform", "");
							if (one.Size() > 0u) {
								targets.PushBack(one);
								nC = 1u;
							}
						}
						const NkGuiTarget current = NkGuiCurrentTarget();
						bool correspond = false;
						bool atMinusOneRead = false;
						for (uint32 i = 0; i < nC; ++i) {
							NkGuiTarget c = NkGuiTarget::NK_GuiTarget_All;
							if (!NkGuiTargetFromName(targets[i].CStr(), (uint32)targets[i].Size(), c)) {
								// ⚠️ UN NOM INCONNU N'ECARTE PAS, IL SE COMPTE. `platform =
								//    Mobil` ne doit pas faire disparaitre un panneau en
								//    silence : ce serait un document juste qui perd une
								//    partie de lui-meme sans qu'aucun chiffre ne le dise.
								//    C'est la politique INVERSE de celle d'un ROLE inconnu,
								//    qui fait refuser le document entier : et la difference
								//    se justifie : un role inconnu rend le document
								//    inmontable, une cible inconnue laisse un document
								//    parfaitement montable dont une intention est perdue.
								++report.unknownTargets;
								continue;
							}
							atMinusOneRead = true;
							if (c == NkGuiTarget::NK_GuiTarget_All || c == current)
								correspond = true;
						}
						if (atMinusOneRead && !correspond) {
							++report.discardedByPlatform;
							return;
						}
					}
					{
						const bool visibleDoc = NkGBoolean(w, "visible", true);
						const bool visible = (e && e->namedVisibility) ? e->visible : visibleDoc;
						// ⚠️ LA VISIBILITE EFFECTIVE EST ECRITE DANS L'ETAT, et ce
						//    n'est pas une commodite : c'est ce que `x.visible` lit
						//    dans un comportement. Sans cette ligne, un widget cache
						//    PAR LE DOCUMENT se disait visible : son entree gardait
						//    son defaut, faute d'avoir jamais ete montee. Trouve par
						//    le temoin, qui lisait `true` sur un widget absent de
						//    l'image.
						if (e)
							e->visible = visible;
						if (!visible) {
							++report.invisible;
							return;
						}
					}

					// Le crochet encadre TOUT ce qui suit, sorties anticipees comprises.
					Guard guard(hooks, ctx, w, t, e);
					// ── L'ARMEMENT, AU PLUS PRES DU CONSOMMATEUR ──────────────────
					// `SetNextItemRect` ne vaut que pour le PROCHAIN widget auto-place. Rien
					// ne doit s'intercaler entre cette ligne et le `switch` -- surtout pas
					// un crochet, qui est du code ecrit par quelqu'un d'autre.
					if (pl.placed && !isContainer)
						ctx.SetNextItemRect(pl.rect);
					// ── L'APPARENCE AU REPOS ──────────────────────────────────────
					// Elle etait COMPTEE et jamais appliquee : une demande de vert pur rendait
					// 0 pixel vert sur 700 000 lus (mesure du 17/09, decodeur PNG independant).
					// On la lit ici, une fois, et chaque role la rend a SA maniere.
					//
					// ⚠️ PAS DE SURCHARGE GLOBALE DU THEME. Un conteneur vert dont le theme
					//    resterait surcharge pendant le montage de ses enfants TEINDRAIT ses
					//    enfants. La surcharge ne vaut que pour les roles SANS enfants ; un
					//    conteneur, lui, peint son rectangle et rend la main.
					const NkGuiRestAppearance app = NkGuiReadRestAppearance(w);
					report.unpaintedAppearances += app.notRendered;
					// LA COULEUR RECLAMEE SE NOTE ICI, ou la lecture a deja eu lieu.
					// L'ecrire ailleurs aurait fait un second analyseur du meme texte,
					// et deux analyseurs du meme texte divergent toujours.
					if (app.aBackground) {
						if (app.background.a == 255u)
							report.NoteRequestedColor(app.background.r, app.background.g, app.background.b);
						else
							++report.translucentColors;
					}

					// ═════════════════════════════════════════════════════════
					//  `fill` PEINT PARTOUT (26/09) : on RESERVE, puis on peint
					//  DESSOUS, puis le widget se dessine par-dessus
					// ═════════════════════════════════════════════════════════
					//  AVANT : seuls quatre roles avaient « une surface a remplir »
					//  (Button, RepeatButton, Panel, Window) ; partout ailleurs le
					//  `fill` etait COMPTE et jamais tenu. Rodolf, le 26/09 : « il
					//  doit peindre partout ».
					//
					//  LE PROBLEME ETAIT REEL, ET IL EST D'ORDRE IMMEDIAT : en mode
					//  immediat, le rectangle d'un widget n'est connu QU'APRES son
					//  dessin. Peindre un fond apres lui le RECOUVRIRAIT.
					//
					//  LA SORTIE EXISTAIT DEJA DANS NKGui, et on ne l'avait pas
					//  employee : `NextItemRect(w, h)` RESERVE la place et avance le
					//  curseur ; `SetNextItemRect(r)` IMPOSE ce rectangle au widget
					//  suivant, pour UN seul appel. On reserve donc, on peint le
					//  fond, puis le widget prend exactement la place reservee.
					//
					//  ⚠️ ON NE LE FAIT QUE POUR LES FEUILLES. Un conteneur peint son
					//     fond a SA region, avant ses enfants -- chaque `case` le
					//     fait ou le comptera. Reserver une hauteur d'item pour une
					//     `VBox` lui imposerait une taille qu'elle n'a pas, et la
					//     mise en page entiere se replierait sur une ligne.
					//
					//  ⚠️ ET LA HAUTEUR RESERVEE EST CELLE DU THEME, pas une
					//     invention. Une feuille de hauteur non standard -- un `Text`
					//     qui s'enroule, un `Chart` qui porte `height` -- recevrait
					//     une place trop courte. Ces deux-la sont donc EXCLUS et
					//     restent comptes : mieux vaut un fond absent et compte
					//     qu'une mise en page fausse.
					const bool isContainerBackground =
						(role == NkGuiRole::NK_GuiRole_Window || role == NkGuiRole::NK_GuiRole_Panel ||
						 role == NkGuiRole::NK_GuiRole_Group || role == NkGuiRole::NK_GuiRole_V_Box ||
						 role == NkGuiRole::NK_GuiRole_H_Box || role == NkGuiRole::NK_GuiRole_Grid ||
						 role == NkGuiRole::NK_GuiRole_Flow || role == NkGuiRole::NK_GuiRole_Scroll ||
						 role == NkGuiRole::NK_GuiRole_Splitter || role == NkGuiRole::NK_GuiRole_Dock_Space ||
						 role == NkGuiRole::NK_GuiRole_Menu_Bar || role == NkGuiRole::NK_GuiRole_Menu ||
						 role == NkGuiRole::NK_GuiRole_Expander || role == NkGuiRole::NK_GuiRole_Tab_Bar);
					// Ces deux-la ont une hauteur que le document decide, pas le theme.
					const bool heightFree =
						(role == NkGuiRole::NK_GuiRole_Chart || role == NkGuiRole::NK_GuiRole_Host ||
						 role == NkGuiRole::NK_GuiRole_Image ||
						 (role == NkGuiRole::NK_GuiRole_Text && NkGBoolean(w, "wrap", false)));
					bool backgroundPaintedHere = false;
					// P11 : vrai des que le motif a ete pose sur un rectangle connu,
					// pour que le bloc generique d'apres le `switch` ne le repose pas
					// sur `prevItem` -- deux motifs superposes doubleraient le compte
					// et epaissiraient le trait sans que personne l'ait demande.
					bool hatchesPainted = false;
					if (app.aBackground && !isContainerBackground && !heightFree && !pl.placed) {
						const NkRect rBackground = ctx.NextItemRect(-1.f, ctx.ItemHeight());
						ctx.DL().AddRectFilled(rBackground, app.background,
											   app.radius >= 0.f ? app.radius : ctx.theme.rounding);
						ctx.SetNextItemRect(rBackground);
						++report.paintedAppearances;
						backgroundPaintedHere = true;
						// P11 : le motif suit le fond, sur le MEME rectangle.
						if (app.aHatches) {
							NkGuiHatch(ctx.DL(), rBackground, ctx.theme.textMuted);
							++report.paintedAppearances;
							hatchesPainted = true;
						}
					}

					// ── LE FOND D'UN CONTENEUR POSE (26/09) ──────────────────
					//  Un conteneur ne peut pas reserver sa place comme une
					//  feuille : sa hauteur depend de ses enfants. Mais quand il
					//  est POSE -- `pos` ecrit, parent absolu -- son rectangle est
					//  connu AVANT de monter son contenu, et rien n'empeche alors
					//  de peindre son fond dessous.
					//
					//  ⚠️ C'EST LE CAS DE TOUS LES CONTENEURS D'UN DESIGN EXPORTE.
					//     NKUIDesign ecrit en absolu : sur son document d'essai,
					//     22 conteneurs sur 22 sont poses. Les 17 apparences
					//     comptees non peintes etaient donc peignables.
					//
					//  ⚠️ `Window` ET `Panel` SONT EXCLUS : leur `case` peint deja
					//     leur fond, APRES `PanelBackground` pour que l'ombre et le
					//     contour de la primitive restent dessous. Peindre ici EN
					//     PLUS donnerait deux couches et compterait deux fois.
					//
					//  ⚠️ ET UN CONTENEUR EN FLUX RESTE COMPTE. Son rectangle
					//     (`BlockConsumed`) n'existe qu'APRES ses enfants : peindre
					//     a ce moment-la les recouvrirait. Mieux vaut un fond
					//     absent et compte qu'un contenu efface.
					//  ⚠️ ET LA CONDITION EST `pl.pose`, PAS « conteneur pose ».
					//     Premiere version de ce bloc : elle ne visait que les
					//     conteneurs, et les 17 apparences comptees n'ont pas
					//     bouge -- parce que ce n'etaient PAS des conteneurs.
					//     C'etaient des FEUILLES POSEES : dans un document venu de
					//     NKUIDesign, tout porte `pos`, donc la branche « feuille
					//     en flux » plus haut (qui exige `!pl.pose`) les sautait,
					//     et la branche « conteneur » aussi. Elles tombaient entre
					//     les deux.
					//
					//     Or un widget POSE a son rectangle connu d'avance, qu'il
					//     soit conteneur ou feuille. C'est la meme raison, donc
					//     c'est la meme branche.
					//  ⚠️ MUTATION DE BANC, `NK_GUI_MUTATION_FOND_POSE=1` : le fond
					//     d'un widget pose n'est PAS peint, et se compte comme
					//     avant. Meme mecanique que `NK_TAILLE_MUTATION` pour
					//     `sizeRel`. Elle existe parce que ce correctif a d'abord
					//     semble ne DEPLACER AUCUNE MESURE -- `contenu` valait
					//     53 239 avant comme apres -- et qu'un correctif
					//     indiscernable d'un placebo doit pouvoir etre eteint pour
					//     qu'on voie ce qu'il change.
					static const bool mutationWithoutBackground = []() {
						const char *v = getenv("NK_GUI_MUTATION_FOND_POSE");
						return v && v[0] && v[0] != '0';
					}();
					if (app.aBackground && pl.placed && !backgroundPaintedHere && !mutationWithoutBackground &&
						role != NkGuiRole::NK_GuiRole_Window && role != NkGuiRole::NK_GuiRole_Panel) {
						ctx.DL().AddRectFilled(pl.rect, app.background,
											   app.radius >= 0.f ? app.radius : ctx.theme.rounding);
						++report.paintedAppearances;
						backgroundPaintedHere = true;
						// P11 : le motif suit le fond, sur le MEME rectangle.
						if (app.aHatches) {
							NkGuiHatch(ctx.DL(), pl.rect, ctx.theme.textMuted);
							++report.paintedAppearances;
							hatchesPainted = true;
						}
					}

					// ⚠️ ET TOUT CE QUI N'EST PAS PEINT SE COMPTE ICI, SANS EXCEPTION.
					//    Premiere version de ce bloc (26/09) : les conteneurs autres que
					//    `Window` et `Panel` n'etaient NI peints NI comptes -- un `fill`
					//    sur une `VBox` disparaissait en silence. C'est la faute exacte
					//    que tout ce fichier sert a rendre impossible : *un document
					//    rendu autrement que demande n'a pas l'air casse, il a l'air
					//    normal*.
					//
					//    La condition est donc ecrite a l'envers : on ne liste plus ce
					//    qu'on compte, on liste les QUATRE roles qui peignent leur fond
					//    EUX-MEMES dans leur `case` (et incrementent alors
					//    `paintedAppearances` de leur cote). Tout le reste tombe dans le
					//    compteur. Ajouter un role a l'avenir le fera compter par
					//    defaut, jamais disparaitre.
					const bool backgroundHeldElsewhere =
						(role == NkGuiRole::NK_GuiRole_Window || role == NkGuiRole::NK_GuiRole_Panel ||
						 role == NkGuiRole::NK_GuiRole_Button || role == NkGuiRole::NK_GuiRole_Repeat_Button);
					if (app.aBackground && !backgroundPaintedHere && !backgroundHeldElsewhere)
						++report.unpaintedAppearances;

					// ═════════════════════════════════════════════════════════
					//  L'ENCRE DU DOCUMENT : UNE SEULE PORTE POUR TOUS LES ROLES
					// ═════════════════════════════════════════════════════════
					//  🔴 CE QUI SE PASSAIT AVANT (26/09). `text { color }` etait honore
					//     par le `case Text` et par PERSONNE D'AUTRE. Un `Button`, une
					//     `CheckBox`, un `Selectable` recevaient l'encre du theme quoi que
					//     le document ecrive -- et le bouton orange de NkAnimaEditor
					//     rendait **0 pixel** de l'encre qu'il demande. *Deux roles, un
					//     seul des deux lisait le meme attribut du meme document.*
					//
					//  ⚠️ LA SURCHARGE NE VAUT QUE POUR LES ROLES SANS ENFANTS, et cette
					//     regle est deja ecrite plus haut dans ce fichier : un conteneur
					//     dont le theme resterait surcharge pendant le montage de ses
					//     enfants TEINDRAIT ses enfants. Un conteneur qui demande une
					//     encre est donc COMPTE, pas honore.
					//
					//  ⚠️ ET LA RESTAURATION PASSE PAR UN OBJET DE PILE, pas par de la
					//     discipline : le `switch` qui suit compte des dizaines de
					//     `return`, et ce fichier a deja paye la meme lecon sur
					//     `BeginDisabled`.
					struct DocumentInk {
							NkGuiContext *c;
							NkColor saved;
							bool placed;

							DocumentInk(NkGuiContext &cx, const NkGuiRestAppearance &a, bool container,
										NkGuiMountReport &r) noexcept
								: c(&cx), saved(cx.theme.text), placed(false) {
								if (!a.hasInk)
									return;
								if (container) {
									++r.unpaintedAppearances;
									return;
								}
								cx.theme.text = a.ink;
								++r.paintedAppearances;
								placed = true;
							}

							~DocumentInk() {
								if (placed)
									c->theme.text = saved;
							}
					};

					DocumentInk ink(ctx, app, isContainerBackground, report);

					bool aDrawn = true;
					float32 valueMounted = 0.f;
					bool aValueMounted = false;
					bool fieldEmptyMounted = false;

					switch (role) {
#include "NKGui/Doc/NkGuiBuilderContainerCases.inl" // les conteneurs
#include "NKGui/Doc/NkGuiBuilderWidgetCases.inl"	// les feuilles : textes, boutons, champs, images
#include "NKGui/Doc/NkGuiBuilderLayoutCases.inl"	// ancrage, listes, arbres, onglets, mises en page
#include "NKGui/Doc/NkGuiBuilderMenuCases.inl"		// menus, champ de courbe, toile, zone de l'hôte
						default:
							aDrawn = false;
							break;
					}

					// ⚠️ UN RECTANGLE POSE QUI N'A PAS ETE CONSOMME EST DESARME ICI.
					//    `SetNextItemRect` vaut pour le prochain widget AUTO-PLACE ; un role
					//    qui ne passe pas par `NextItemRect` le laisserait arme pour le
					//    SUIVANT, qui partirait aux coordonnees d'un autre. On le retire et on
					//    le COMPTE : un placement qui n'a pas pris doit se voir dans le releve,
					//    pas contaminer son voisin.
					// ⚠️ LE DENOMINATEUR N'EST PAS `poses`, ET C'EST UNE MESURE DU
					//    26/09. `poses` compte TOUT widget qui ecrit `pos`,
					//    conteneurs compris ; `posesHonores` n'est incremente que
					//    pour les FEUILLES, parce qu'un conteneur pose son rectangle
					//    dans son propre `case` et ne passe pas par `NextItemRect`.
					//    Comparer l'un a l'autre donnait « 18 honores sur 40
					//    demandes » sur un document dont AUCUNE feuille n'etait mal
					//    placee -- verifie : le releve du premier desaccord est reste
					//    VIDE. Le placement etait juste ; c'est le rapport qui
					//    comparait un sous-ensemble a un total.
					//
					//    `leafSets` donne le denominateur qui a un sens. Sans
					//    lui, on aurait « corrige » un placement qui marche.
					if (pl.placed && !isContainer) {
						++report.leafSets;
						if (ctx.nextItemRectSet) {
							ctx.nextItemRectSet = false;
							++report.unconsumedSets;
						} else {
							const NkRect &pv = ctx.layout.prevItem;
							const float32 dx = pv.x - pl.rect.x, dy = pv.y - pl.rect.y;
							if ((dx > -0.5f && dx < 0.5f) && (dy > -0.5f && dy < 0.5f))
								++report.honoredPlacements;
							// ⚠️ LE PREMIER DESACCORD GARDE SES CHIFFRES (26/09).
							//    `posesHonores` disait « 18 sur 40 » sans dire OU ni
							//    DE COMBIEN -- et un compteur qui rougit peut rougir
							//    parce que le placement est faux, ou parce que le
							//    CONTROLE compare la mauvaise chose. Sans les deux
							//    rectangles, on ne peut pas trancher, et « corriger »
							//    un placement juste aurait casse ce qui marche.
							else if (!report.hasMismatchSet) {
								report.hasMismatchSet = true;
								report.mismatchId = NkString(id);
								report.mismatchRequested = pl.rect;
								report.mismatchMounted = pv;
							}
						}
					}
					if (aDrawn)
						++report.mounted;

					// ═════════════════════════════════════════════════════════
					//  L'INFOBULLE ET LE RACCOURCI : `tooltip`, et P8
					// ═════════════════════════════════════════════════════════
					//  🔴 `tooltip` EST UNE PROPRIETE UNIVERSELLE DU FORMAT QUE
					//     PERSONNE NE LISAIT. Mesure du 27/09 : ZERO occurrence de
					//     « tooltip » dans tout ce fichier. Chaque infobulle de
					//     chaque document -- et les specifications d'interface en
					//     ecrivent des centaines -- tombait en silence, alors que
					//     `SetTooltip` existe dans NKGui depuis toujours.
					//
					//  ⚠️ P8, LE `shortcut` UNIVERSEL, ENTRE PAR LA MEME PORTE, et
					//     c'est ce que la specification demande : « sens :
					//     AFFICHAGE SEULEMENT. La verite des raccourcis reste dans
					//     l'application (sinon deux sources). » Il s'affiche donc
					//     DANS l'infobulle -- « Deplacer (W) » -- et ne declare
					//     aucune touche a personne.
					// ═════════════════════════════════════════════════════════
					//  LES HACHURES (P11) : par-dessus le fond, sous l'icône
					// ═════════════════════════════════════════════════════════
					//  ⚠️ ELLES SE POSENT SUR LE RECTANGLE MONTÉ, pas sur celui que
					//     le fond a peint : un widget dont le fond est tenu par son
					//     `case` (un `Button`, une `Window`) n'a pas de rectangle
					//     réservé ici. `prevItem` est le seul que tous partagent.
					if (app.aHatches && !hatchesPainted) {
						const NkRect rh = ctx.layout.prevItem;
						if (rh.w > 0.f && rh.h > 0.f) {
							NkGuiHatch(ctx.DL(), rh, ctx.theme.textMuted);
							++report.paintedAppearances;
						} else {
							++report.unpaintedAppearances;
						}
					}

					// ═════════════════════════════════════════════════════════
					//  L'ICÔNE (P12) : dessinée par le jeu que l'hôte a posé
					// ═════════════════════════════════════════════════════════
					//  ⚠️ ELLE SE POSE SUR LE RECTANGLE DÉJÀ MONTÉ, et c'est une
					//     limite assumée : les primitives de NKGui ne prennent pas
					//     d'icône, donc le monteur ne peut pas la faire entrer DANS
					//     la mise en page du bouton. Elle occupe le carré de gauche
					//     de l'élément. Un libellé long peut donc passer dessous.
					//     *Le dire vaut mieux que de découvrir un chevauchement.*
					//
					//  ⚠️ ET UNE ICÔNE MANQUANTE SE COMPTE. `AddIcon` distingue le
					//     glyphe demandé du glyphe de SECOURS : sans ce compteur, un
					//     carré muet passerait pour l'icône qu'on voulait.
					{
						// ⚠️ L'ETAT PRIME SUR LE DOCUMENT, exactement comme pour
						//    `visible` et `enabled` plus haut. Sans cette ligne,
						//    `set x.icon = "chevron-down"` ecrirait dans l'etat une
						//    valeur que PERSONNE ne lirait : le document garderait la
						//    main, le chevron ne tournerait jamais, et rien ne s'en
						//    plaindrait. C'est la forme exacte du defaut que ce depot
						//    a paye sur `size` en flux.
						NkString icon = NkGText(w, "icon", "");
						if (e && e->namedIcon)
							icon = NkString(e->icon);
						if (icon.Size() > 0u) {
							++report.requestedIcons;
							const NkGuiIconSet *set = NkGuiIconsSet();
							const NkRect ri = ctx.layout.prevItem;
							if (!set || ri.h <= 0.f) {
								++report.missingIcons;
							} else {
								const float32 side = ri.h * 0.7f;
								const NkRect square{ri.x + (ri.h - side) * 0.5f, ri.y + (ri.h - side) * 0.5f, side,
													side};
								const NkGuiIconDraw done =
									AddIcon(ctx.DL(), *set, set->Find(icon.CStr()), square, ctx.theme.text);
								if (done != NkGuiIconDraw::NK_GuiIconDraw_Glyph)
									++report.missingIcons;
							}
						}
					}

					{
						const NkString bubble = NkGText(w, "tooltip", "");
						const NkString shortcutAbbr = NkGText(w, "shortcut", "");
						if (shortcutAbbr.Size() > 0u)
							++report.shownShortcuts;
						if ((bubble.Size() > 0u || shortcutAbbr.Size() > 0u) && ctx.IsItemHovered()) {
							NkString text = bubble;
							if (shortcutAbbr.Size() > 0u) {
								text.Append(text.Size() > 0u ? " (" : "(");
								text.Append(shortcutAbbr.CStr());
								text.Append(")");
							}
							SetTooltip(ctx, text.CStr());
							++report.tooltipsSet;
						}
					}

					Note(ctx, report, id, t, ctx.layout.prevItem, depth, false, horizontal, &ctx.layout.region);
					if (report.items.Size() > 0) {
						NkGuiMountItem &last = report.items[(uint32)report.items.Size() - 1u];
						last.value = valueMounted;
						last.aValue = aValueMounted;
						last.emptyField = fieldEmptyMounted;
					}
					// Un widget feuille peut porter une apparence : elle se compte.
					CountAppearances(w, report);
				}

				/// Le bloc qu'un CONTENEUR a consomme : du curseur d'avant celui
				/// d'apres. Un conteneur n'appelle pas `NextItemRect` pour lui-meme --
				/// il empile un sous-flux -- donc ni `prevItem` ni `lastItemRect` ne
				/// parlent de lui. Le curseur, si.
				static NkRect BlockConsumed(const NkGuiContext &ctx, const NkVec2 &c0) noexcept {
					NkRect r;
					r.x = c0.x;
					r.y = c0.y;
					r.w = ctx.layout.region.w;
					r.h = ctx.layout.cursor.y - c0.y;
					if (r.h < 0.f)
						r.h = 0.f;
					return r;
				}

				/// ⚠️ UNE SEULE LECTURE DE « LE REPOS » DANS TOUT LE FICHIER. Elle vit
				///    desormais en fonction libre (`NkGuiStateIsRest`) parce que le lecteur
				///    d'apparence, ecrit hors de cette classe, en a besoin lui aussi. Deux
				///    copies auraient fini par ne plus etre d'accord sur ce qu'est le repos,
				///    et le desaccord se serait vu en PIXELS, jamais dans un compteur.
				static bool StateIsRest(NkStringView lexeme) noexcept {
					return NkGuiStateIsRest(lexeme);
				}

				static void CountAppearances(const NkArchive &w, NkGuiMountReport &report) noexcept {
					const NkArchiveNode *c = NkGMountBody(w);
					if (!c)
						return;
					for (uint32 k = 0; k < (uint32)c->array.Size(); ++k) {
						if (!c->array[k].IsObject() || !c->array[k].object)
							continue;
						const NkArchive &a = *c->array[k].object;
						if (!NkGWordEqual(NkGuiArchive::TypeOf(a), "appearance"))
							continue;
						++report.readAppearances;
						const NkStringView st = NkGuiArchive::StateOf(a);
						if (st.Size() > 0 && !StateIsRest(st))
							++report.unappliedStates;
					}
				}

				/// Une zone d'ancrage que PERSONNE ne fournit : contour, hachures, et SON
				/// NOM ecrit dedans.
				///
				/// ⚠️ ELLE EST UNE FONCTION PARCE QU'IL Y A DEUX CHEMINS DE PLACEMENT
				///    (les fractions horizontales, et la disposition `layout` depuis le
				///    27/09). Recopier le marquage dans le second aurait fait deux facons
				///    de signaler le meme manque, et le jour ou l'une change l'autre
				///    ment. Le nom est ECRIT parce que c'est celui que l'application doit
				///    servir : sans lui, l'hote cherche a l'aveugle.
				static void MarkEmptyZone(NkGuiContext &ctx, const NkRect &r, const char *name) noexcept {
					NkGuiDrawList &dl = ctx.DL();
					const NkColor line = ctx.theme.textMuted;
					dl.AddRect(r, line, 1.f);
					for (float32 dd = 0.f; dd < r.w + r.h; dd += 12.f) {
						float32 x0 = r.x + dd, y0 = r.y;
						float32 x1 = r.x, y1 = r.y + dd;
						if (x0 > r.x + r.w) {
							y0 += x0 - (r.x + r.w);
							x0 = r.x + r.w;
						}
						if (y1 > r.y + r.h) {
							x1 += y1 - (r.y + r.h);
							y1 = r.y + r.h;
						}
						if (y0 <= r.y + r.h && x1 <= r.x + r.w)
							dl.AddLine({x0, y0}, {x1, y1}, line, 1.f);
					}
					if (ctx.font && ctx.font->Valid())
						// `AddText` prend la LIGNE DE BASE, pas le haut : sans
						// l'ascendante, le nom sortait par le haut de la fenetre -- la
						// capture l'a montre coupe en deux.
						dl.AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 6.f, r.y + 4.f + ctx.font->Ascent()},
								   name, line);
				}

				// =====================================================================
				//  P10 : LES AMARRAGES DU DOCUMENT, APPLIQUES AU `DockSpace`
				// =====================================================================
				/// Place les zones d'un `DockSpace` d'apres la disposition active du
				/// document. Rend faux quand AUCUNE zone n'est amarree : l'appelant garde
				/// alors son partage par fractions horizontales, inchange.
				///
				/// ⚠️ STRICTEMENT ADDITIF, ET C'EST CE `return false` QUI LE GARANTIT. Les
				///    documents sans section `layout` : c'est-a-dire tout le corpus
				///    d'avant : passent par le meme code qu'hier, au pixel.
				///
				/// ⚠️ LA FRACTION SE RAPPORTE A LA ZONE ENTIERE, PAS AU RESTE. Deux
				///    raisons, et la seconde est la vraie : la disposition de NKCraft
				///    est deja ecrite ainsi (`NkLayout::Compute(W, H, fLeft = 0.16f,
				///    fRight = 0.29f)`), et surtout une fraction du RESTE dependrait de
				///    l'ORDRE d'ecriture des amarrages : `left 0.2` puis `right 0.2` ne
				///    donneraient pas la meme largeur que l'inverse. Une TAILLE qui depend
				///    de l'ordre est une taille qu'on ne peut pas relire.
				///
				/// ⚠️ LA FORME, ELLE, DEPEND DE L'ORDRE : ET C'EST VRAI DE TOUT DOCK. Le
				///    premier cote amarre traverse la zone entiere ; les suivants ne
				///    traversent que ce qui reste. `left` puis `top` donne une colonne
				///    pleine hauteur et une barre courte ; l'inverse donne une barre pleine
				///    largeur. Mesure (b15) : `outils` sort en 80 x 300 et `barre` en
				///    220 x 30. Ce n'est pas une imprecision a corriger, c'est ce que
				///    l'ordre du document VEUT DIRE : mais il ne faut pas confondre les
				///    deux affirmations, et la premiere version de ce commentaire les
				///    confondait.
				/// @param state État du montage.
				/// @param cd Noeud des ancrages, ou nul.
				/// @param zone Zone à répartir.
				/// @param out Reçoit le résultat.
				/// @param report Bilan, mis à jour.
				static bool PlaceByDocking(const NkGuiMountState &state, const NkArchiveNode *cd, const NkRect &zone,
										   NkVector<NkRect> &out, NkGuiMountReport &report) noexcept {
					if (!cd || !state.ActiveLayout())
						return false;
					out.Clear();
					NkRect rest = zone;
					uint32 docked = 0u;
					// Passe 1 : les cotes decoupent. Les centres et les zones que la
					// disposition ne nomme pas attendent la passe 2.
					for (uint32 k = 0; k < (uint32)cd->array.Size(); ++k) {
						if (!cd->array[k].IsObject() || !cd->array[k].object)
							continue;
						const NkString name(NkGuiArchive::IdOf(*cd->array[k].object));
						NkGuiSide side = NkGuiSide::NK_GuiSide_Center;
						float32 frac = 0.f;
						NkRect r{0.f, 0.f, 0.f, 0.f};
						if (state.Docking(name.CStr(), side, frac) && side != NkGuiSide::NK_GuiSide_Center) {
							float32 d = 0.f;
							switch (side) {
								case NkGuiSide::NK_GuiSide_Left:
								case NkGuiSide::NK_GuiSide_Right:
									d = zone.w * frac;
									if (d > rest.w)
										d = rest.w;
									break;
								default:
									d = zone.h * frac;
									if (d > rest.h)
										d = rest.h;
									break;
							}
							if (side == NkGuiSide::NK_GuiSide_Left) {
								r = {rest.x, rest.y, d, rest.h};
								rest.x += d;
								rest.w -= d;
							} else if (side == NkGuiSide::NK_GuiSide_Right) {
								r = {rest.x + rest.w - d, rest.y, d, rest.h};
								rest.w -= d;
							} else if (side == NkGuiSide::NK_GuiSide_Top) {
								r = {rest.x, rest.y, rest.w, d};
								rest.y += d;
								rest.h -= d;
							} else {
								r = {rest.x, rest.y + rest.h - d, rest.w, d};
								rest.h -= d;
							}
							++docked;
						}
						out.PushBack(r);
					}
					if (docked == 0u)
						return false; // rien d'amarre : l'appelant garde son chemin
					// Passe 2 : ce qui RESTE se partage entre les zones non amarrees. Sans
					// elle, une zone que la disposition ne nomme pas serait un rectangle
					// nul, c'est-a-dire un panneau que l'hote fournit et qu'on n'affiche
					// pas -- exactement le « trou qui ressemble a un fond » que ce `case`
					// combat deja par ses hachures.
					uint32 nCenters = 0u, seen = 0u;
					for (uint32 k = 0; k < (uint32)cd->array.Size(); ++k) {
						if (!cd->array[k].IsObject() || !cd->array[k].object)
							continue;
						if (out[seen].w <= 0.f && out[seen].h <= 0.f)
							++nCenters;
						++seen;
					}
					if (nCenters > 0u) {
						const float32 part = rest.w / (float32)nCenters;
						float32 x = rest.x;
						uint32 place = 0u;
						seen = 0u;
						for (uint32 k = 0; k < (uint32)cd->array.Size(); ++k) {
							if (!cd->array[k].IsObject() || !cd->array[k].object)
								continue;
							if (out[seen].w <= 0.f && out[seen].h <= 0.f) {
								++place;
								// Le DERNIER centre absorbe l'arrondi jusqu'au bord : des
								// divisions flottantes ne retombent pas sur le pixel, et un
								// dock qui laisse une bande noire n'est pas un dock.
								const float32 width = (place == nCenters) ? (rest.x + rest.w - x) : part;
								out[seen] = {x, rest.y, width, rest.h};
								x += width;
							}
							++seen;
						}
					}
					report.dockedZones += docked;
					return true;
				}

				/// `size` SUR UN CONTENEUR EN FLUX : decoupe son rectangle dans le flux
				/// du parent. Rend faux quand le document ne dit pas de taille : alors
				/// le conteneur prend « tout ce qui reste », et l'appelant le COMPTE.
				///
				/// ⚠️ UN SEUL SITE POUR CETTE REGLE, ET C'EST TOUT LE POINT. Six roles
				///    de conteneur en ont besoin (`Window`, `Panel`, `VBox`, `HBox`,
				///    `Group`, `Stack`). Ecrire le calcul dans chacun aurait fait six
				///    verites sur « ou commence le frere suivant », et ce depot connait
				///    la suite : *le meme calcul a deux sites finit garde a un seul*.
				///    La garde qui manquait, ce jour-la, etait a dix lignes de l'autre.
				///
				/// ⚠️ ET ELLE PASSE PAR `NextItemRect`, PAS PAR UNE SOUSTRACTION A NOUS.
				///    C'est elle qui sait avancer le curseur en X dans une `HBox` et en
				///    Y ailleurs : le seul endroit du fichier qui connaisse l'axe du
				///    flux courant.
				/// @param ctx Le contexte NKGui.
				/// @param w Le bloc du widget.
				/// @param out Reçoit le résultat.
				static bool FlowSize(NkGuiContext &ctx, const NkArchive &w, NkRect &out) noexcept {
					if (NkGuiFlowSizeIgnored())
						return false; // mutation de banc : le defaut, a la demande
					float32 sW = 0.f, sH = 0.f;
					if (!ReadVec2(w, "size", sW, sH))
						return false;
					if (sW <= 0.f && sH <= 0.f)
						return false; // `size = (0, 0)` ne contraint rien
					out = ctx.NextItemRect(sW > 0.f ? sW : -1.f, sH > 0.f ? sH : ctx.ItemHeight());
					return true;
				}

				/// Monte `corps` DANS le rectangle que `size` decoupe, et repose la mise
				/// en page du parent. Rend faux quand il n'y a pas de taille a honorer
				/// l'appelant garde alors son chemin d'avant, inchange.
				///
				/// ⚠️ `BeginLayout` N'A PAS DE PILE : on sauve `ctx.layout` par valeur et
				///    on le repose, exactement comme NKGui le fait pour ses popups. Et la
				///    sauvegarde se prend APRES `FlowSize`, donc apres que
				///    `NextItemRect` a avance le curseur : c'est ce qui fait que le frere
				///    suivant part SOUS ce conteneur et non par-dessus.
				/// @param ctx Le contexte NKGui.
				/// @param w Le bloc du widget.
				/// @param pl Placement demandé.
				/// @param report Bilan, mis à jour.
				/// @param rOut Reçoit le rectangle obtenu.
				/// @param body Code qui monte le contenu.
				template <typename F>
				static bool MountInSize(NkGuiContext &ctx, const NkArchive &w, const NkGuiPlacement &pl,
										NkGuiMountReport &report, NkRect &rOut, F body) noexcept {
					if (pl.placed)
						return false;
					NkRect r;
					if (!FlowSize(ctx, w, r))
						return false;
					const NkGuiLayout saved = ctx.layout;
					ctx.BeginLayout(r);
					body();
					ctx.layout = saved;
					++report.containersFlowSize;
					rOut = r;
					return true;
				}

				/// La region que prend un conteneur de premier plan : son `pos`/`size`
				/// s'il les ecrit, sinon ce qui reste de la region courante.
				///
				/// 🔴 SA BRANCHE `pos`+`size` EST MORTE, ET ELLE L'A TOUJOURS ETE. Elle
				///    n'est appelee que depuis `!pl.pose`, et `NkGuiReadPlacement` ne rend
				///    `pose` faux que s'il n'y a PAS de `pos` : le `ReadVec2(w, "pos", …)`
				///    ci-dessous echoue donc a chaque fois. C'est ce qui faisait que
				///    `size` en flux n'etait lu par personne, et que deux `Panel` freres
				///    se repeignaient l'un l'autre. On la laisse : la retirer changerait
				///    le sens d'une fonction que six `case` appellent : mais on ecrit ici
				///    qu'elle ne rend, en pratique, QUE la region courante.
				/// @param ctx Le contexte NKGui.
				/// @param w Le bloc du widget.
				static NkRect CurrentRegion(NkGuiContext &ctx, const NkArchive &w) noexcept {
					NkRect r = ctx.layout.region;
					float32 x = 0.f, y = 0.f, cw = 0.f, ch = 0.f;
					if (ReadVec2(w, "pos", x, y) && ReadVec2(w, "size", cw, ch)) {
						r.x = x;
						r.y = y;
						r.w = cw;
						r.h = ch;
					}
					return r;
				}

#include "NKGui/Doc/NkGuiBuilderPainting.inl" // image, grille, exposition d'un widget, notes
		};

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUIBUILDER_H__
