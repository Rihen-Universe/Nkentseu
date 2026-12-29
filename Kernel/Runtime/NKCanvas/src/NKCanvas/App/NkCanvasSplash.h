/**
 * @file NkCanvasSplash.h
 * @brief L'écran d'ouverture, identique d'un jeu à l'autre : le volet du moteur, et le nom du jeu dessous.
 * @details ⚠️ LA REGLE QUI COMMANDE CE FICHIER (Rodolf, 2026-09-01)
 *            « Je veux que les splash screen soient identiques d'un jeu a l'autre, et que
 *              la seule chose qui differe soit celle liee au jeu en question. »
 *
 *            Donc : DEUX volets, toujours les memes, toujours dans le meme ordre, avec la
 *            meme charte, les memes durees et la meme mise en page. Le nom du jeu est la
 *            SEULE variable — il n'y a pas d'autre reglage, et c'est deliberé : offrir
 *            des couleurs ou des durees par jeu, c'est garantir qu'ils divergeront.
 *
 *          LE MODELE EST CELUI DE GEMCRUSH, ET IL N'EST PAS INVENTE ICI
 *            `Applications/Gemcrush/src/Gemcrush/Ui/NkGemSplash.cpp`, lui-meme calque sur
 *            `Applications/Pong/src/Pong/UI/Scenes/NogeIntroScene.cpp`. On en reprend la
 *            structure exacte :
 *              volet 1  fond petrole degrade, mot RIHEN, filet orange qui SE TRACE
 *                       pendant le fondu, « RIHEN UNIVERSE » dessous ;
 *              volet 2  fond sombre degrade, mot NKENTSEU, les modules employes, la
 *                       signature du moteur — et le nom du jeu.
 *
 *            La charte vient du `CLAUDE.md` de Rihen : petrole #0A555F, orange #F79A28.
 *
 *            ⚠️ ET LE LOGO EST LE VRAI. Il n'est pas dessine a la main : c'est le SVG
 *            officiel `rihen-mark.svg`, EMBARQUE dans `NkRihenBrand.h` (514 octets) et
 *            rasterise au demarrage. On ne fabrique pas une marque, on affiche la sienne
 *            — en fabriquer une serait une invention.
 *
 *          ⚠️ POURQUOI IL VIT ICI ET NON DANS CHAQUE JEU
 *            Il en existait DEJA DEUX, ecrits separement (Pong, GemCrush). Trois jeux de
 *            plus en auraient fait CINQ, et la correction faite sur l'un ne serait jamais
 *            parvenue aux autres. Quand la couche du dessous ne porte pas la chose, on la
 *            fait grossir LA. Toute application batie sur NkCanvasApp en herite.
 *
 *          ⚠️ EN-TETE SEUL, ET C'EST DELIBERE
 *            Un `.cpp` dans un module du noyau cree une dependance DURE pour tous ses
 *            dependants — c'est le mecanisme qui a fait lier NKUI, module deprecie, a des
 *            applications qui ne l'utilisaient pas. Ce fichier ne fait que dessiner.
 *
 *          ⚠️ AUCUN FICHIER A LIVRER — et c'est different de « aucune texture »
 *            Le symbole EST une texture : le SVG embarque est rasterise en RGBA au
 *            demarrage, puis televerse par `NkCanvasGuiApp` comme le sont les atlas de
 *            police. Mais il n'y a AUCUN fichier a copier : pas de `dependfiles`, pas
 *            d'`androidassets`, pas de preload Web, pas de bundle iOS. L'ouverture est
 *            donc identique sur les sept plateformes sans chaine d'assets — la propriete
 *            que GemCrush a explicitement voulue, conservee.
 *
 *            Le reste — fonds, filet, jetons, trait de progression — est en primitives.
 *
 *          ⚠️ IL EST TOUJOURS SAUTABLE
 *            Un ecran d'ouverture qu'on ne peut pas passer est une taxe payee a chaque
 *            lancement, y compris par celui qui teste le jeu vingt fois par heure.
 *
 *          POINT D'EXTENSION
 *            Le logo COMPLET (le mot RIHEN dessine, pas seulement le symbole) vit a
 *            `Resources/Pong/Textures/logo.svg` — 27,7 Ko, 1920x562. Pour l'employer :
 *            soit l'embarquer comme le symbole, en acceptant 27,7 Ko dans chaque binaire,
 *            soit ouvrir la chaine d'assets et le charger. Le second choix se paie sur
 *            sept plateformes, pas sur une. Le changement se fait ICI, et les cinq
 *            applications le recoivent le meme jour.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKCANVASSPLASH_H__
#define __NKENTSEU_NKCANVAS_NKCANVASSPLASH_H__

#include "NKCanvas/App/NkCanvasText.h"
#include "NKCore/NkTypes.h"
#include "NKGui/Core/NkGuiDrawList.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @class NkCanvasSplash
		 * @brief L'ecran d'ouverture, commun a toutes les applications NkCanvasApp.
		 *
		 * Emploi, et il tient en trois lignes :
		 * ```
		 * bool OnGuiInit() override { mSplash.SetGame("Ludo"); ... }
		 * void OnTick(float32 dt) override { if (mSplash.Avancer(dt)) return; ... }
		 * void OnDraw(NkGuiDrawList &dl) override {
		 *     if (!mSplash.Termine()) { mSplash.Dessiner(dl, titre, corps, petite, ecran); return; }
		 *     ...
		 * }
		 * bool OnPointer(const NkPointer &p) override {
		 *     if (!mSplash.Termine()) { if (p.phase == UP) mSplash.Sauter(); return true; }
		 *     ...
		 * }
		 * ```
		 * @ingroup CanvasModule
		 */
		class NkCanvasSplash {
			public:
				// ── Le SEUL reglage ──────────────────────────────────────────
				/**
				 * @fn SetGame
				 * @brief Le nom du jeu, unique element qui differe d'une application a
				 * l'autre.
				 *
				 * ⚠️ La chaine n'est PAS copiee : elle doit survivre au splash.
				 * Un litteral convient ; une NkString temporaire, non. Copier
				 * obligerait a allouer dans un en-tete de dessin.
				 * @param gameName Le nom du jeu, affiché sous le volet du moteur ; nullptr vaut une chaîne vide (aucun
				 *                 nom). Poser un nom relance l'ouverture (Reprendre).
				 */
				void SetGame(const char *gameName) noexcept {
					mName = (gameName != nullptr) ? gameName : "";
					Resume();
				}

				// ── Deroulement ──────────────────────────────────────────────
				/**
				 * @fn Advance
				 * @brief Avance d'une trame. Rend `true` tant que l'ouverture tient
				 * l'ecran — l'appelant s'arrete la.
				 * @param deltaTime Le temps écoulé depuis la trame précédente, en secondes ; il est ramené entre 0 et
				 *                  0,1 s.
				 * @return Vrai tant que l'ouverture occupe l'écran ; faux une fois les deux volets passés ou
				 *         l'ouverture sautée.
				 */
				bool Advance(float32 deltaTime) noexcept {
					if (mFinished) {
						return false;
					}
					// ⚠️ Le pas de temps est PLAFONNE. Au retour de veille, ou a
					// la premiere image sur le Web, l'horloge rend parfois
					// plusieurs secondes d'un coup : sans plafond, l'ouverture
					// entiere serait sautee sans qu'on l'ait vue, et le defaut
					// se lirait comme « le splash ne s'affiche pas ».
					const float32 dt = (deltaTime > 0.1f) ? 0.1f : ((deltaTime < 0.f) ? 0.f : deltaTime);
					mTime += dt;
					if (mTime >= kPaneDuration) {
						mTime = 0.f;
						++mPane;
						if (mPane >= kPaneCount) {
							mFinished = true;
							return false;
						}
					}
					return true;
				}

				/**
				 * @fn Skip
				 * @brief Termine l'ouverture tout de suite (au toucher, par exemple) : Termine rend vrai et Dessiner ne
				 *        peint plus rien.
				 */
				void Skip() noexcept {
					mFinished = true;
					mPane = kPaneCount;
					mTime = 0.f;
				}

				/**
				 * @fn Resume
				 * @brief Relance l'ouverture depuis le premier volet, au temps zéro.
				 */
				void Resume() noexcept {
					mFinished = false;
					mPane = 0;
					mTime = 0.f;
				}

				/**
				 * @fn Finished
				 * @brief Dit si l'ouverture est finie (passée ou sautée).
				 * @return Vrai si l'ouverture est finie.
				 */
				bool Finished() const noexcept {
					return mFinished;
				}

				// ── Dessin ───────────────────────────────────────────────────
				/**
				 * @fn Draw
				 * @brief Peint le volet courant dans `ecran`.
				 *
				 * Trois polices, parce que les trois tailles portent trois
				 * niveaux de lecture. Elles peuvent etre identiques : on ne
				 * suppose pas que l'appelant en a trois.
				 * `logoTexId` est le symbole Rihen rasterise -- 0 si absent.
				 *
				 * ⚠️ ZERO N'EST PAS UNE PANNE : le volet se dessine alors avec un
				 * anneau trace en primitives. Un splash qui refuserait de
				 * s'afficher parce qu'un decodage SVG a echoue transformerait un
				 * defaut cosmetique en application morte.
				 * `fullLogoTexId` est le LOGO COMPLET — le mot RIHEN dessine.
				 * Zero n'est pas une panne non plus : le volet retombe alors sur
				 * le symbole et le mot ecrit avec la police, c'est-a-dire sur ce
				 * qui existait avant le 13 septembre 2026.
				 * @param dl La liste de dessin de NKGui où peindre.
				 * @param title La police du grand titre (RIHEN, NKENTSEU) ; peut être la même que les deux autres.
				 * @param body La police du corps (la ligne des modules et le nom du jeu).
				 * @param isSmall La petite police (RIHEN UNIVERSE, la signature, l'invite « toucher pour passer »).
				 * @param screen Le rectangle de l'écran entier, en pixels ; les tailles sont mises à l'échelle de son
				 *              petit côté (720 px de référence, échelle bornée entre 0,55 et 2,2).
				 * @param logoTexId L'identifiant de texture du symbole Rihen rastérisé ; 0 dessine un anneau orange à
				 *                  sa place.
				 * @param fullLogoTexId L'identifiant de texture du logo complet (le mot RIHEN dessiné) ; 0 retombe
				 *                         sur le symbole et le mot écrit avec la police du titre.
				 */
				void Draw(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *title, nkgui::NkGuiFont *body,
						  nkgui::NkGuiFont *isSmall, const nkgui::NkRect &screen, uint32 logoTexId = 0u,
						  uint32 fullLogoTexId = 0u) const noexcept {
					if (mFinished) {
						return;
					}
					const float32 a = Opacity();
					if (mPane == 0) {
						DrawRihen(dl, title, isSmall, screen, a, logoTexId, fullLogoTexId);
					} else {
						DrawEngine(dl, title, body, isSmall, screen, a);
					}
					Invite(dl, isSmall, screen, a);
				}

			private:
				// ── La charte Rihen ──────────────────────────────────────────
				// #0A555F petrole, #F79A28 orange. Elles viennent du CLAUDE.md de
				// Rihen ; on ne les choisit pas ici, on les applique.
				static nkgui::NkColor Teal(float32 a) noexcept {
					return Alpha(nkgui::NkColor{10, 85, 95, 255}, a);
				}

				static nkgui::NkColor DarkTeal(float32 a) noexcept {
					return Alpha(nkgui::NkColor{5, 48, 55, 255}, a);
				}

				static nkgui::NkColor Orange(float32 a) noexcept {
					return Alpha(nkgui::NkColor{247, 154, 40, 255}, a);
				}

				static nkgui::NkColor Alpha(const nkgui::NkColor &c, float32 a) noexcept {
					const float32 f = (a < 0.f) ? 0.f : ((a > 1.f) ? 1.f : a);
					return nkgui::NkColor{c.r, c.g, c.b, static_cast<uint8>(static_cast<float32>(c.a) * f + 0.5f)};
				}

				// ── Volet 1 : RIHEN. Rigoureusement identique partout. ───────
				void DrawRihen(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *title, nkgui::NkGuiFont *isSmall,
							   const nkgui::NkRect &screen, float32 a, uint32 logoTexId,
							   uint32 fullLogoTexId = 0u) const noexcept {
					// Fond petrole PLEIN ECRAN, encoche comprise : un fond de
					// marque qui s'arreterait a la zone sure laisserait des
					// bandes noires sur un telephone a encoche.
					dl.AddRectFilledMultiColor(screen, Teal(a), Teal(a), DarkTeal(a), DarkTeal(a));

					const float32 cx = screen.x + screen.w * 0.5f;
					const float32 cy = screen.y + screen.h * 0.5f;
					const float32 s = Scale(screen);

					const float32 hTitle = NkTextLineHeight(title, 34.f * s);
					float32 yTitle = cy + 8.f * s;
					const float32 pulse = 0.5f + 0.5f * math::NkSin(mTime * 2.2f);

					if (fullLogoTexId != 0u) {
						// ── LE LOGO COMPLET ─────────────────────────────────
						// Le mot RIHEN est DESSINE, pas ecrit avec une police :
						// c'est le fichier officiel, celui que Pong affiche
						// depuis le disque, embarque ici (NkRihenLogo.h).
						//
						// Rodolf, le 13 septembre 2026 : « sur ces jeux le logo
						// de Rihen est deteriore contrairement a Pong ». Il
						// l'etait : le symbole seul, rasterise a 256 px et
						// agrandi, a cote d'un mot rendu par une fonte.
						//
						// Il RESPIRE de la meme pulsation qu'avant, pour que
						// l'ouverture ne soit pas une image fixe pendant deux
						// secondes.
						const float32 lMaxi = (screen.w * 0.62f < 620.f * s) ? screen.w * 0.62f : 620.f * s;
						const float32 l = lMaxi * (0.99f + pulse * 0.02f);
						const float32 h = l / 3.416f; // 1920 / 562 : le rapport du fichier
						const float32 x = cx - l * 0.5f;
						const float32 y = cy - 40.f * s - h * 0.5f;
						dl.AddImage(fullLogoTexId, nkgui::NkRect{x, y, l, h}, math::NkVec2f(0.f, 0.f),
									math::NkVec2f(1.f, 1.f), Alpha(nkgui::NkColor{255, 255, 255, 255}, a));
						yTitle = y + h + 10.f * s;
					} else {
						// ── LE SYMBOLE SEUL, le comportement d'avant ────────
						// Tenu comme repli : si la rasterisation du logo complet
						// echoue, l'ouverture reste celle qu'on connait plutot
						// que de disparaitre.
						{
							const float32 r = (52.f + pulse * 4.f) * s;
							const math::NkVec2f c(cx, cy - 86.f * s);
							if (logoTexId != 0u) {
								dl.AddImage(logoTexId, nkgui::NkRect{c.x - r, c.y - r, r * 2.f, r * 2.f},
											math::NkVec2f(0.f, 0.f), math::NkVec2f(1.f, 1.f),
											Alpha(nkgui::NkColor{255, 255, 255, 255}, a));
							} else {
								// ⚠️ REPLI ASSUME, ET IL SE VOIT COMME UN REPLI :
								// un anneau, pas une contrefacon du symbole.
								// Dessiner une approximation ferait croire que le
								// logo est la.
								dl.AddCircle(c, r, Orange(a), 3.f * s);
								dl.AddCircleFilled(c, r * 0.30f, Orange(a * 0.85f));
							}
						}
						NkTextCentered(dl, title, cx, yTitle, "RIHEN", Alpha(nkgui::NkColor{255, 255, 255, 255}, a));
					}

					// ⚠️ LE FILET SE TRACE PENDANT LE FONDU, il n'apparait pas
					// d'un coup. C'est ce qui donne a l'ouverture son mouvement
					// sans aucune animation a piloter.
					{
						const float32 push = math::NkClamp(mTime / (kInput * 1.6f), 0.f, 1.f);
						const float32 lMax = (screen.w * 0.42f < 240.f * s) ? screen.w * 0.42f : 240.f * s;
						const float32 l = lMax * push;
						dl.AddRectFilled(nkgui::NkRect{cx - l * 0.5f, yTitle + hTitle * 1.02f, l, 3.f * s}, Orange(a),
										 2.f);
					}

					NkTextCentered(dl, isSmall, cx, yTitle + hTitle * 1.02f + 14.f * s, "RIHEN UNIVERSE",
								   Alpha(nkgui::NkColor{200, 226, 230, 255}, a * 0.85f));
				}

				// ── Volet 2 : NKENTSEU. Identique, SAUF le nom du jeu. ───────
				void DrawEngine(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *title, nkgui::NkGuiFont *body,
								nkgui::NkGuiFont *isSmall, const nkgui::NkRect &screen, float32 a) const noexcept {
					dl.AddRectFilledMultiColor(
						screen, Alpha(nkgui::NkColor{22, 27, 38, 255}, a), Alpha(nkgui::NkColor{22, 27, 38, 255}, a),
						Alpha(nkgui::NkColor{10, 12, 17, 255}, a), Alpha(nkgui::NkColor{10, 12, 17, 255}, a));

					const float32 cx = screen.x + screen.w * 0.5f;
					const float32 cy = screen.y + screen.h * 0.5f;
					const float32 s = Scale(screen);

					// Cinq jetons en arc, qui ARRIVENT L'UN APRES L'AUTRE pendant
					// le fondu. Meme role que les six gemmes de GemCrush : montrer
					// que le moteur dessine, plutot que de l'ecrire.
					for (int32 i = 0; i < 5; ++i) {
						const float32 t = static_cast<float32>(i) / 4.f;
						const float32 arrival = math::NkClamp((mTime - t * 0.10f) / kInput, 0.f, 1.f);
						if (arrival <= 0.f) {
							continue;
						}
						const float32 angle = math::NK_PI_F * (0.18f + 0.64f * t);
						const float32 radiusMax = (screen.w * 0.30f < 150.f * s) ? screen.w * 0.30f : 150.f * s;
						const math::NkVec2f c(cx - math::NkCos(angle) * radiusMax,
											  cy - 92.f * s - math::NkSin(angle) * radiusMax * 0.42f);
						const nkgui::NkColor tints[5] = {
							nkgui::NkColor{247, 154, 40, 255}, nkgui::NkColor{90, 200, 255, 255},
							nkgui::NkColor{90, 220, 140, 255}, nkgui::NkColor{235, 90, 110, 255},
							nkgui::NkColor{200, 160, 255, 255}};
						dl.AddCircleFilled(c, 17.f * s * arrival, Alpha(tints[i], a * arrival));
					}

					float32 y = cy - 24.f * s;
					const float32 hTitle = NkTextLineHeight(title, 34.f * s);
					NkTextCentered(dl, title, cx, y, "NKENTSEU", Alpha(nkgui::NkColor{90, 200, 255, 255}, a));
					y += hTitle + 10.f * s;

					// Les modules REELLEMENT employes par ces jeux, pas une liste
					// d'apparat : NKCanvas rend, NKGui dessine, NKEvent ecoute.
					NkTextCentered(dl, body, cx, y, "NKCANVAS   NKGUI   NKEVENT",
								   Alpha(nkgui::NkColor{130, 190, 210, 255}, a * 0.95f));
					y += NkTextLineHeight(body, 18.f * s) + 18.f * s;

					NkTextCentered(dl, isSmall, cx, y, "MOTEUR C++ SANS BIBLIOTHEQUE STANDARD",
								   Alpha(nkgui::NkColor{140, 150, 170, 255}, a * 0.8f));
					y += NkTextLineHeight(isSmall, 14.f * s) + 26.f * s;

					// ── LA SEULE CHOSE QUI DIFFERE D'UN JEU A L'AUTRE ────────
					if (mName != nullptr && mName[0] != '\0') {
						const float32 lStroke = (screen.w * 0.30f < 180.f * s) ? screen.w * 0.30f : 180.f * s;
						dl.AddRectFilled(nkgui::NkRect{cx - lStroke * 0.5f, y, lStroke, 2.f * s}, Orange(a * 0.7f),
										 1.f);
						y += 16.f * s;
						NkTextCentered(dl, body, cx, y, mName, Alpha(nkgui::NkColor{255, 255, 255, 255}, a));
					}
				}

				// ── L'invite, commune aux deux volets ────────────────────────
				void Invite(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *isSmall, const nkgui::NkRect &screen,
							float32 a) const noexcept {
					// Elle n'apparait qu'apres le fondu d'entree, pour ne pas
					// clignoter au demarrage.
					if (mTime <= kInput) {
						return;
					}
					const float32 s = Scale(screen);
					const float32 h = NkTextLineHeight(isSmall, 14.f * s);
					NkTextCentered(dl, isSmall, screen.x + screen.w * 0.5f, screen.y + screen.h - h * 2.4f,
								   "toucher pour passer", Alpha(nkgui::NkColor{150, 170, 180, 255}, a * 0.75f));

					// Le trait de progression : il DIT qu'il y a une suite, et
					// combien il en reste. Sans lui, une ouverture de 4 s
					// ressemble a un programme fige.
					const float32 l = screen.w * 0.22f;
					const nkgui::NkRect background{screen.x + screen.w * 0.5f - l * 0.5f,
												   screen.y + screen.h - h * 1.1f, l, 3.f * s};
					dl.AddRectFilled(background, Alpha(nkgui::NkColor{255, 255, 255, 60}, a), 1.5f);
					const float32 advance =
						(static_cast<float32>(mPane) + mTime / kPaneDuration) / static_cast<float32>(kPaneCount);
					dl.AddRectFilled(nkgui::NkRect{background.x, background.y, background.w * advance, background.h},
									 Orange(a), 1.5f);
				}

				/**
				 * L'echelle : tout est dimensionne pour une hauteur de reference
				 * de 720 px, puis mis a l'echelle. Sans cela, le meme splash
				 * serait minuscule sur un ecran de bureau et illisible sur un
				 * telephone — deux defauts qui ne se voient jamais ensemble.
				 */
				static float32 Scale(const nkgui::NkRect &screen) noexcept {
					const float32 shortSide = (screen.w < screen.h) ? screen.w : screen.h;
					const float32 s = shortSide / 720.f;
					return (s < 0.55f) ? 0.55f : ((s > 2.2f) ? 2.2f : s);
				}

				/**
				 * Fondu d'entree, plateau, fondu de sortie.
				 */
				float32 Opacity() const noexcept {
					if (mTime < kInput) {
						return mTime / kInput;
					}
					if (mTime < kInput + kHold) {
						return 1.f;
					}
					const float32 t = (mTime - kInput - kHold) / kOutput;
					return (t >= 1.f) ? 0.f : (1.f - t);
				}

				// Durees d'un volet. Deux volets => ~4,1 s, comme GemCrush.
				static constexpr float32 kInput = 0.45f;
				static constexpr float32 kHold = 1.20f;
				static constexpr float32 kOutput = 0.40f;
				static constexpr float32 kPaneDuration = kInput + kHold + kOutput;
				static constexpr int32 kPaneCount = 2;

				const char *mName = "";
				int32 mPane = 0;
				float32 mTime = 0.f;
				bool mFinished = false;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKCANVASSPLASH_H__
