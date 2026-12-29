/**
 * @file NkCanvasGuiApp.h
 * @brief La coquille NkCanvasApp avec l'interface NKGui, en en-tête seul (pour ne pas imposer NKGui aux dépendants de
 *        NKCanvas).
 * @details A QUOI SERT CE FICHIER
 *            NkCanvasApp donne la fenetre, la boucle et le cycle de vie. Il ne donne
 *            AUCUN moyen de dessiner un rectangle arrondi ou une ligne de texte. Ce
 *            fichier ajoute cet etage : contexte NKGui, backend, trois polices, et la
 *            liste d'affichage prete a l'emploi a chaque trame.
 *
 *          ⚠️ POURQUOI IL N'A PAS DE .cpp — CE N'EST PAS UN OUBLI
 *            Un `.cpp` dans NKCanvas force TOUS ses dependants a compiler et lier ce
 *            qu'il inclut. Si cet etage avait un `.cpp`, les quatorze dependants de
 *            NKCanvas lieraient NKGui, y compris ceux qui n'en veulent pas.
 *            C'est EXACTEMENT le mecanisme qui a fait que NKCanvas liait NKUI — module
 *            deprecie — pendant des mois : `NkUICanvasBackend.cpp` existait, et sa seule
 *            existence suffisait. `NkGuiCanvasBackend.h`, lui, n'a jamais eu de `.cpp`,
 *            et c'est la seule raison pour laquelle NKGui n'a jamais ete impose.
 *            NE PAS AJOUTER DE .cpp ICI.
 *
 *          CE QU'IL REGLE ET QU'ON OUBLIE TOUJOURS
 *            1. UN texId DISTINCT PAR POLICE. Toute NkGuiFont porte le meme identifiant
 *               par defaut : deux polices qui le gardent partagent le meme atlas cote
 *               backend et s'ecrasent. Piege paye dans Mou, puis dans Gemcrush. Ici il
 *               est impossible de l'oublier.
 *            2. LA TAILLE DE POLICE SUIT L'ECRAN, et se RECHARGE a la rotation : un
 *               atlas construit pour 14 px reste flou affiche a 28 px.
 *            3. LES AIDES DE TEXTE — la vraie dette. `NkGuiDrawList::AddText` ne sait
 *               ecrire qu'a la LIGNE DE BASE : ni centrer, ni caler a droite, ni
 *               mesurer une hauteur de ligne. C'est ce manque qui force chaque
 *               application a reecrire les memes quinze lignes.
 *               Mesure : TROIS copies dans le depot avant ce fichier —
 *                 Labo/Mou/src/Mou/UI/MouDraw.h
 *                 Labo/Nkoung/...
 *                 Applications/Gemcrush/src/Gemcrush/Ui/NkGemHud.cpp  (dette datee du
 *                   2026-08-27, qui nommait deja NKGui comme destination)
 *               Trois jeux de plus en auraient fait six. Elles vivent ici desormais.
 *
 *            📌 LEUR PLACE DEFINITIVE RESTE NKGUI, pas NKCanvas : une application qui
 *            utilise NKGui SANS NKCanvas (NKCode, NKCraft) ne les voit toujours pas.
 *            Le jour ou quelqu'un ouvre NKGui pour autre chose, elles descendent d'un
 *            etage sous le nom NkGuiDrawText.h et cet en-tete les re-exporte. Tant que
 *            ce n'est pas fait, ce fichier evite au moins que le compte monte.
 *
 *          OU AJOUTER LA PROCHAINE CHOSE
 *            - une aide de dessin utile a TOUTE application  -> ici
 *            - une aide propre a un jeu                      -> chez le jeu
 *            - une primitive qui manque a NkGuiDrawList      -> dans NKGui, pas ici
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKCANVASGUIAPP_H__
#define __NKENTSEU_NKCANVAS_NKCANVASGUIAPP_H__

#include "NKCanvas/App/NkCanvasApp.h"
#include "NKCanvas/App/NkCanvasText.h"
#include "NKCanvas/UI/NkGuiCanvasBackend.h"
#include "NKCanvas/App/NkRihenBrand.h"
#include "NKCanvas/App/NkRihenLogo.h"
#include "NKImage/Codecs/SVG/NkSVGCodec.h"
#include "NKGui/Core/NkGuiContext.h"
#include "NKPlatform/NkEnv.h" // (16/12/2026) les contre-epreuves des polices

namespace nkentseu {
	namespace renderer {

		/**
		 * @class NkCanvasGuiApp
		 * @brief La coquille NkCanvasApp avec l'étage NKGui, en en-tête seul (pas de .cpp, pour ne pas imposer NKGui
		 *        aux dépendants de NKCanvas) : contexte NKGui, backend, trois polices à identifiants de texture
		 *        distincts, taille de police qui suit l'écran, liste d'affichage prête à chaque trame.
		 * @ingroup CanvasModule
		 */
		class NkCanvasGuiApp : public NkCanvasApp {
			protected:
				/**
				 * (27/11/2026, scripts-22, la nettete du texte) Les trois polices NETTES (NkGuiFont::nette : un texel
				 * par pixel) et leur courbe de couverture : a poser par l'application AVANT le chargement des polices
				 * (son constructeur). Faux, 1 (defaut) : l'atlas d'avant, a l'identique.
				 */
				bool mSharpFonts = false;
				float32 mFontGamma = 1.f;
				/**
				 * (27/11/2026, scripts-23) Le CALAGE sur la grille des pixels (NkGuiFont::verticalAlignment et
				 * stemAlignment : hauteurs, fûts et barres sur des rangees et des colonnes entieres) et le CONTRASTE de
				 * couverture (NkGuiFont::coverageContrast). Faux, 0 (defaut) : l'atlas d'avant, a l'identique.
				 */
				bool mFontHinting = false;
				float32 mFontContrast = 0.f;

				// --- A remplir par le jeu -------------------------------------

				/**
				 * Dessin de la trame. `dl` est deja ouverte et sera soumise.
				 */
				virtual void OnDraw(nkgui::NkGuiDrawList &dl) {
					(void)dl;
				}

				/**
				 * Appele apres le chargement des polices. Rendre false = abandon.
				 */
				virtual bool OnGuiInit() {
					return true;
				}

				/**
				 * Le pas de temps du jeu. (OnUpdate est deja pris par le relais
				 * interne du delta vers NKGui : le redefinir couperait la trame.)
				 */
				virtual void OnTick(float32 deltaTime) {
					(void)deltaTime;
				}

				/**
				 * La taille du corps de texte, en pixels, pour cette mise en page.
				 * Relue a chaque OnLayout : la police se recharge si elle change
				 * de plus de 1,5 px.
				 *
				 * ⚠️ AJOUTE LE 2026-09-29 POUR LES EDITEURS. Le defaut suit
				 * l'ecran (petit cote x 0,036), ce qui est juste pour un JEU
				 * qu'on lit a bout de bras sur un telephone -- et donne 27 px
				 * sur un bureau de 760 px de haut : bien trop gros pour un
				 * editeur dense (UnkenyEditor veut ~13 px). Le defaut ne change
				 * pas : aucun jeu existant ne bouge tant qu'il ne le redefinit pas.
				 */
				virtual float32 BodyFontSize(const NkLayoutInfo &lay) const noexcept {
					return SuggestedBodyPx(lay);
				}

				// --- Services -------------------------------------------------
				nkgui::NkGuiContext &Gui() noexcept {
					return mGuiContext;
				}

				nkgui::NkGuiFont *FontBody() noexcept {
					return &mFontBody;
				}

				nkgui::NkGuiFont *FontTitle() noexcept {
					return &mFontTitle;
				}

				nkgui::NkGuiFont *FontSmall() noexcept {
					return &mFontSmall;
				}

				/**
				 * L'identifiant de texture du symbole Rihen, ou 0 s'il n'a pas pu
				 * etre rasterise.
				 *
				 * ⚠️ ZERO EST UNE REPONSE, PAS UNE PANNE. L'appelant doit pouvoir
				 * dessiner sans logo — un splash qui refuserait de s'afficher parce
				 * qu'un decodage SVG a echoue transformerait un defaut cosmetique en
				 * application morte.
				 */
				uint32 LogoRihenTexId() const noexcept {
					return mLogoReady ? NkRihenBrandTexId() : 0u;
				}

				/**
				 * Le LOGO COMPLET — le mot RIHEN dessine, pas seulement le
				 * symbole. Zero s'il n'a pas pu etre rasterise.
				 *
				 * Rodolf, le 13 septembre 2026 : « sur ces jeux le logo de
				 * Rihen est deteriore contrairement a Pong ». Pong affichait le
				 * logo reel charge depuis le disque ; l'ouverture commune
				 * n'avait que le symbole a 256 px et ecrivait le mot avec une
				 * police. Zero reste une reponse : l'appelant retombe alors sur
				 * le symbole, comme avant.
				 */
				uint32 FullRihenLogoTexId() const noexcept {
					return mFullLogoReady ? NkRihenLogoTexId() : 0u;
				}

				/**
				 * Televerse une image RGBA (4 octets par pixel, lignes jointives)
				 * sous `texId`, pour AddImage / AddImagePolygon.
				 *
				 * ⚠️ AJOUTE LE 2026-09-29. Le backend est un membre PRIVE : une
				 * application qui voulait dessiner une image devait en creer un
				 * second (Mou le fait) — deux backends, deux jeux de textures.
				 * Rend false avant OnGuiInit (aucun rendu) ou si le rendu refuse.
				 */
				bool UploadImage(uint32 texId, const uint8 *rgba, int32 w, int32 h) noexcept {
					return mGuiReady && mGuiBackend.UploadImageRGBA(texId, rgba, w, h);
				}

				/**
				 * Televerse l'atlas d'une police SUPPLEMENTAIRE (chargee par
				 * l'application) sous son `texId`.
				 *
				 * ⚠️ AJOUTE LE 2026-10-01, POUR LE TERMINAL D'UNKENYEDITOR : il lui
				 * faut une police a chasse fixe, et les trois polices de cette
				 * coquille sont proportionnelles. Meme raison que UploadImage :
				 * le backend est prive, et un second backend ferait un second jeu de
				 * textures. Le `texId` doit etre DISTINCT des trois polices d'ici
				 * (voir l'en-tete du fichier, piege n.1). Rend false avant
				 * OnGuiInit ou si la police n'a pas d'atlas.
				 */
				bool UploadFont(const nkgui::NkGuiFont &f) noexcept {
					return mGuiReady && f.pixels != nullptr && f.atlasW > 0 && f.atlasH > 0 &&
						   mGuiBackend.UploadFontGray8(f.TexId(), f.pixels, f.atlasW, f.atlasH);
				}

				/**
				 * Le meme relais, en fonction LIBRE : `app` est l'application.
				 * C'est la forme qu'attend unkeny::NkTextures2D::Brancher, qui ne
				 * connait pas NKCanvas :
				 *     mTextures.Brancher(&NkCanvasGuiApp::UploadRelay,
				 *                        static_cast<NkCanvasGuiApp *>(this));
				 * ⚠️ Le static_cast n'est pas decoratif : passer `this` d'une classe
				 * derivee a heritage multiple donnerait une adresse decalee, et ce
				 * relais la relirait comme un NkCanvasGuiApp.
				 */
				static bool UploadRelay(void *app, uint32 texId, const uint8 *rgba, int32 w, int32 h) noexcept {
					return app != nullptr && static_cast<NkCanvasGuiApp *>(app)->UploadImage(texId, rgba, w, h);
				}

				// =============================================================
				// (28/11/2026) L'ECHELLE DE RENDU (NkGuiCanvasBackend.h, NkGlyphScale)
				//   L'interface travaille en POINTS : sa taille est celle de la fenetre divisee par k, la souris
				//   aussi (a l'application de la diviser : RenderScale()). Les polices de la coquille sont
				//   rasterisees a leur taille physique puis converties. k = 1 (le defaut) : l'identite.
				// =============================================================
				/**
				 * L'echelle voulue pour cette mise en page (relue a chaque OnLayout). 1 par defaut : aucun jeu,
				 * aucune application existante ne bouge tant qu'elle ne la redefinit pas.
				 */
				virtual float32 DesiredScale(const NkLayoutInfo &lay) const noexcept {
					(void)lay;
					return 1.f;
				}

				float32 RenderScale() const noexcept {
					return mRenderScale;
				}

				float32 LogicalWidth() const noexcept {
					return static_cast<float32>(Layout().width) / mRenderScale;
				}

				float32 LogicalHeight() const noexcept {
					return static_cast<float32>(Layout().height) / mRenderScale;
				}

				/**
				 * Pose k (borne a [1, 4]) : le dorsal, la taille de l'interface en points, les polices rechargees.
				 */
				void ApplyScale(float32 k) noexcept {
					k = k < 1.f ? 1.f : (k > 4.f ? 4.f : k);
					const bool change = k != mRenderScale;
					mRenderScale = k;
					mGuiBackend.SetScale(k);
					if (k != 1.f || change) {
						mGuiContext.viewW = static_cast<int32>(LogicalWidth() + 0.5f);
						mGuiContext.viewH = static_cast<int32>(LogicalHeight() + 0.5f);
					}
					if (change && mGuiReady) {
						LoadFonts(BodyFontSize(Layout()));
					}
				}

				/**
				 * Une police chargee a sa taille PHYSIQUE (taille en points x RenderScale()) : ses metriques passent
				 * en points, puis elle part au GPU. A k = 1 : UploadFont, a l'identique.
				 */
				bool ConvertAndUploadFont(nkgui::NkGuiFont &f) noexcept {
					mGuiBackend.ConvertFont(f);
					return UploadFont(f);
				}

				/**
				 * Pour les bancs : la table de recalage d'une police convertie.
				 */
				const NkScaleTable *ScaleTable(uint32 texId) const noexcept {
					return mGuiBackend.ScaleTable(texId);
				}

				// =============================================================
				// AIDES DE TEXTE — DES RELAIS, plus des implementations.
				//
				// ⚠️ CORRECTION DU 2026-09-01. Elles etaient ecrites ICI, en
				// methodes protegees. Le resultat s'est mesure tout seul : les
				// trois jeux de plateau dessinent depuis des FONCTIONS LIBRES
				// (leur fichier d'ecran ne connait pas la classe d'application),
				// donc aucun des trois n'a pu s'en servir — et les trois les ont
				// RE-ECRITES. Une aide rangee dans une classe n'est disponible
				// que pour ce qui herite de cette classe : c'est une PORTEE, pas
				// un detail de style.
				//
				// Le corps vit desormais dans NkCanvasText.h, en fonctions
				// libres. Ce qui reste ici n'existe que pour les appels deja
				// ecrits — il ne doit plus jamais grossir.
				// =============================================================
				static float32 MeasureW(nkgui::NkGuiFont *f, const char *s) noexcept {
					return NkTextWidth(f, s);
				}

				static float32 LineH(nkgui::NkGuiFont *f, float32 fallback) noexcept {
					return NkTextLineHeight(f, fallback);
				}

				static void Text(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *f, float32 x, float32 topY, const char *s,
								 const nkgui::NkColor &c, float32 maxWidth = -1.f) noexcept {
					NkDrawText(dl, f, x, topY, s, c, maxWidth);
				}

				static void TextCentered(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *f, float32 cx, float32 topY,
										 const char *s, const nkgui::NkColor &c) noexcept {
					NkTextCentered(dl, f, cx, topY, s, c);
				}

				static void TextInBox(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *f, const nkgui::NkRect &box,
									  const char *s, const nkgui::NkColor &c) noexcept {
					NkTextInBox(dl, f, box, s, c);
				}

				static void TextRight(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *f, float32 right, float32 topY,
									  const char *s, const nkgui::NkColor &c) noexcept {
					NkTextRightAligned(dl, f, right, topY, s, c);
				}

				// --- Cycle de vie de la coquille ------------------------------
				bool OnInit() override {
					const NkLayoutInfo &lay = Layout();

					if (!mGuiContext.Init(static_cast<int32>(lay.width), static_cast<int32>(lay.height))) {
						logger.Error("[nkcanvasgui] initialisation de NkGuiContext ECHOUEE");
						return false;
					}
					nkgui::SetCurrentContext(&mGuiContext);

					if (!mGuiBackend.Init(Target().GetRenderer())) {
						logger.Error("[nkcanvasgui] initialisation de NkGuiCanvasBackend ECHOUEE");
						return false;
					}

					ApplyScale(DesiredScale(lay)); // avant les polices : elles la suivent
					LoadFonts(BodyFontSize(lay));
					mGuiContext.font = &mFontBody;
					mGuiReady = true;
					return OnGuiInit();
				}

				void OnUpdate(float32 deltaTime) final {
					// La liste d'affichage reclame le pas de temps a BeginFrame,
					// plus tard dans la trame. On le retient plutot que de le
					// recalculer : deux horloges qui doivent s'accorder finissent
					// toujours par diverger.
					mLastDelta = deltaTime;
					OnTick(deltaTime);
				}

				// (28/11/2026) LA PERTE DU PERIPHERIQUE (NkCanvasApp::ReprendreApresPerte) : les
				// textures de l'interface (polices, images, logo) lachent leurs identifiants de dorsal avant la
				// destruction de la cible, puis sont refaites UNE fois depuis leur copie CPU sur la cible neuve, sous
				// les memes texId : l'application n'a rien a retéléverser. Les deux crochets ci-dessous lui restent.
				void OnDeviceLost() final {
					mGuiBackend.ForgetGPU();
					OnGuiDeviceLost();
				}

				void OnDeviceRecreated() final {
					int32 failures = 0;
					const int32 redone = mGuiBackend.RecreateGPU(Target().GetRenderer(), &failures);
					logger.Info("[nkcanvasgui] reprise : {0} textures refaites depuis leur copie CPU, {1} en echec",
								redone, failures);
					OnGuiDeviceRecreated(redone, failures);
				}

				/**
				 * L'application sauve ce qui doit l'etre (avant la recreation, qui peut echouer).
				 */
				virtual void OnGuiDeviceLost() {
				}

				/**
				 * Les textures sont refaites (`echecs` : celles qui ne l'ont pas ete).
				 */
				virtual void OnGuiDeviceRecreated(int32 redone, int32 failures) {
					(void)redone;
					(void)failures;
				}

				/**
				 * Les textures que l'interface tient (polices + images) : les bancs de longue duree.
				 */
				uint32 InterfaceTextures() const noexcept {
					return mGuiBackend.HeldTextures();
				}

				void OnRender(NkRenderWindow &target) final {
					const math::NkVec2u size = target.GetSize();
					mGuiContext.BeginFrame(mLastDelta);
					// (03/12/2026) LE LISSAGE COUPE l'est aussi pour la frange des traits de NKGui (le
					// pixel art) ; une application qui pose elle-meme smoothLines dans OnDraw garde le dernier mot.
					mGuiContext.dl.smoothLines = Smoothing() != 0;
					mGuiContext.dlOverlay.smoothLines = Smoothing() != 0;
					OnDraw(mGuiContext.dl);
					mGuiContext.EndFrame();
					mGuiBackend.Submit(mGuiContext.dl, size.x, size.y);
					mGuiBackend.Submit(mGuiContext.dlOverlay, size.x, size.y);
				}

				void OnLayout(const NkLayoutInfo &layout) override {
					if (!mGuiReady) {
						return; // OnInit n'a pas encore tourne : rien a recharger
					}
					// l'echelle d'abord : si elle change, les polices se rechargent avec elle.
					const float32 kBefore = mRenderScale;
					ApplyScale(DesiredScale(layout));
					if (mRenderScale != kBefore) {
						return;
					}
					const float32 wanted = BodyFontSize(layout);
					const float32 gap = wanted > mLoadedPx ? wanted - mLoadedPx : mLoadedPx - wanted;
					if (gap < 1.5f) {
						return; // sous ce seuil le rechargement ne se voit pas
					}
					LoadFonts(wanted);
				}

			private:
				static float32 SuggestedBodyPx(const NkLayoutInfo &lay) noexcept {
					// La police suit la plus PETITE dimension : c'est elle qui
					// borne la lecture, en portrait comme en paysage.
					//
					// (16/12/2026) LES BORNES SONT EN POINTS, donc multipliees par la densite de l'ecran.
					// Avant : « px < 11.f ? 11.f : (px > 34.f ? 34.f : px) », en PIXELS. Sur un iPhone 17 Pro Max
					// (1320 pixels de large, 3 par point) la police voulue, 47,5 pixels, etait coupee a 34, soit 11
					// points, pendant que les boutons suivaient l'ecran : les textes ne se lisaient plus (le premier
					// essai sur iPhone). Meme defaut sur tout telephone Android de plus de 944 pixels de large. A
					// densite 1 (un bureau a 100 %), rien ne change. Contre-epreuve :
					// NK_CANVAS_MUTATION=police-bornes-pixels.
					const float32 minSide = static_cast<float32>(lay.width < lay.height ? lay.width : lay.height);
					const float32 px = minSide * 0.036f;
					const float32 d = lay.density > 0.f && !FontMutation("police-bornes-pixels") ? lay.density : 1.f;
					const float32 bottom = 11.f * d;
					const float32 top = 34.f * d;
					return px < bottom ? bottom : (px > top ? top : px);
				}

				/**
				 * Les contre-epreuves des polices de la coquille (la meme variable que NkCanvasApp.cpp).
				 */
				static bool FontMutation(const char *name) noexcept {
					const char *m = env::GetEnvVar("NK_CANVAS_MUTATION");
					return m != nullptr && NkString(m) == name;
				}

				/**
				 * Rasterise le symbole embarque et le televerse. Une seule fois.
				 */
				void LoadRihenLogo() {
					if (mLogoReady) {
						return;
					}
					const char *svg = NkRihenBrandSVG();
					usize n = 0;
					while (svg[n] != '\0') {
						++n;
					}
					const int32 t = NkRihenBrandSize();
					NkImage img = NkSVGCodec::Decode(reinterpret_cast<const uint8 *>(svg), n, t, t);
					if (!img.IsValid() || img.Pixels() == nullptr) {
						// On le DIT plutot que d'echouer en silence : sans cette ligne,
						// un logo absent se chercherait dans le splash, c'est-a-dire
						// loin de sa cause.
						logger.Warn("[nkcanvasgui] symbole Rihen non rasterise — l'ouverture s'affichera sans lui");
						return;
					}
					mLogoReady =
						mGuiBackend.UploadImageRGBA(NkRihenBrandTexId(), img.Pixels(), img.Width(), img.Height());
					if (!mLogoReady) {
						logger.Warn("[nkcanvasgui] televersement du symbole Rihen refuse");
					}
				}

				/**
				 * Rasterise le LOGO COMPLET embarque et le televerse. Une fois.
				 *
				 * Il est rasterise a sa definition d'affichage (1024 de large),
				 * et non a 256 comme le symbole : c'est precisement l'ecart qui
				 * faisait paraitre l'ouverture degradee a cote de Pong.
				 *
				 * Un echec N'EST PAS une panne : l'ouverture retombe sur le
				 * symbole. On le DIT, comme pour le symbole, pour que la cause
				 * ne se cherche pas dans le splash.
				 */
				void LoadFullRihenLogo() {
					if (mFullLogoReady) {
						return;
					}
					const char *svg = NkRihenLogoSVG();
					usize n = 0;
					while (svg[n] != '\0') {
						++n;
					}
					NkImage img = NkSVGCodec::Decode(reinterpret_cast<const uint8 *>(svg), n, NkRihenLogoWidth(),
													 NkRihenLogoHeight());
					if (!img.IsValid() || img.Pixels() == nullptr) {
						logger.Warn("[nkcanvasgui] logo complet non rasterise — l'ouverture gardera le symbole");
						return;
					}
					mFullLogoReady =
						mGuiBackend.UploadImageRGBA(NkRihenLogoTexId(), img.Pixels(), img.Width(), img.Height());
					if (!mFullLogoReady) {
						logger.Warn("[nkcanvasgui] televersement du logo complet refuse");
					}
				}

				/**
				 * (03/12/2026) le texte coupe, transmis au dorsal d'interface (NkGuiCanvasBackend)
				 */
				void PushTextSmoothingOffToBackend() noexcept {
					mGuiBackend.SetTextSmoothingOff(TextSmoothingOffForBackend());
				}

				/**
				 * ChangeTextSmoothingOff en cours de route : les trois polices sont retéléversées
				 * depuis leur atlas (sans les rasteriser de nouveau) ; seuil et filtre suivent.
				 */
				void OnTextSmoothingOffChange() override {
					PushTextSmoothingOffToBackend();
					if (!mGuiReady) {
						return; // OnInit n'a pas encore tourne : LoadFonts le lira
					}
					nkgui::NkGuiFont *fonts[3] = {&mFontBody, &mFontTitle, &mFontSmall};
					for (int32 i = 0; i < 3; ++i) {
						if (fonts[i]->pixels != nullptr && fonts[i]->atlasW > 0 && fonts[i]->atlasH > 0) {
							mGuiBackend.UploadFontGray8(fonts[i]->TexId(), fonts[i]->pixels, fonts[i]->atlasW,
														fonts[i]->atlasH);
						}
					}
					logger.Info("[nkcanvasgui] texte coupe : {0}", mGuiBackend.TextSmoothingOff() ? "oui" : "non");
				}

				void LoadFonts(float32 bodyPx) {
					// ⚠️ texId DISTINCT par police — voir l'en-tete de fichier.
					mFontBody.texId = 0x4E4B4654u;
					mFontTitle.texId = mFontBody.texId + 1u;
					mFontSmall.texId = mFontBody.texId + 2u;
					// (27/11/2026, scripts-22, la nettete du texte) le reglage que l'application a pose (defaut :
					// aucun)
					mFontBody.sharp = mFontTitle.sharp = mFontSmall.sharp = mSharpFonts;
					mFontBody.coverageGamma = mFontTitle.coverageGamma = mFontSmall.coverageGamma = mFontGamma;
					// (scripts-23) le calage et le contraste
					mFontBody.verticalAlignment = mFontTitle.verticalAlignment = mFontSmall.verticalAlignment =
						mFontHinting;
					mFontBody.stemAlignment = mFontTitle.stemAlignment = mFontSmall.stemAlignment = mFontHinting;
					mFontBody.coverageContrast = mFontTitle.coverageContrast = mFontSmall.coverageContrast =
						mFontContrast;
					// (16/12/2026) LA HAUTEUR UTILE, plus un carre : des polices a la taille de l'ecran
					// demandent un atlas plus grand, et le carre de 4096 du titre coutait deja 64 Mo de memoire
					// graphique sur un telephone. Les glyphes ne changent ni de place ni de forme (NkFontAtlas::Build).
					// Contre-epreuve : atlas-carre.
					mFontBody.atlas.texAdjustedHeight = mFontTitle.atlas.texAdjustedHeight =
						mFontSmall.atlas.texAdjustedHeight = !FontMutation("atlas-carre");

					// rasterisees a leur taille PHYSIQUE (x k), puis ramenees en points
					const float32 k = mRenderScale;
					const bool ok =
						mFontBody.LoadEmbedded(NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Sans, bodyPx * k) ||
						mFontBody.LoadEmbedded(NkEmbeddedFontId::NK_EmbeddedFontId_Proggy_Clean, bodyPx * k);
					mFontTitle.LoadEmbedded(NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Sans, bodyPx * 1.85f * k);
					mFontSmall.LoadEmbedded(NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Sans, bodyPx * 0.78f * k);

					nkgui::NkGuiFont *fonts[3] = {&mFontBody, &mFontTitle, &mFontSmall};
					PushTextSmoothingOffToBackend(); // (03/12/2026) avant les televersements
					for (int32 i = 0; i < 3; ++i) {
						mGuiBackend.ConvertFont(*fonts[i]); // sans effet a k = 1
						if (fonts[i]->pixels != nullptr && fonts[i]->atlasW > 0 && fonts[i]->atlasH > 0) {
							mGuiBackend.UploadFontGray8(fonts[i]->TexId(), fonts[i]->pixels, fonts[i]->atlasW,
														fonts[i]->atlasH);
						}
					}
					if (!ok) {
						logger.Warn("[nkcanvasgui] aucune police chargee — les textes seront absents");
					}
					mLoadedPx = bodyPx;
					// (16/12/2026) la taille vraie et l'ecran, au journal : ce que lisent le banc des
					// textes (Tests/agents_14-10/banc_textes_ecran.sh) et l'essai sur iPhone
					// (.github/scripts/essai-ios.sh).
					logger.Info("[nkcanvasgui] polices : corps {0} px, ecran {1} x {2}, densite {3} (atlas {4}x{5}, "
								"{6}x{7}, {8}x{9})",
								bodyPx * k, Layout().width, Layout().height, Layout().density, mFontBody.atlasW,
								mFontBody.atlasH, mFontTitle.atlasW, mFontTitle.atlasH, mFontSmall.atlasW,
								mFontSmall.atlasH);

					// Le logo suit les polices : meme backend, meme instant de
					// disponibilite. Il ne depend PAS de la taille demandee, donc il
					// ne se recharge pas a chaque rotation d'ecran.
					LoadRihenLogo();
					LoadFullRihenLogo();
				}

				nkgui::NkGuiContext mGuiContext;
				NkGuiCanvasBackend mGuiBackend;
				nkgui::NkGuiFont mFontBody, mFontTitle, mFontSmall;
				float32 mLoadedPx = 0.f;
				float32 mRenderScale = 1.f; ///< l'echelle de rendu (ApplyScale)
				float32 mLastDelta = 1.f / 60.f;
				bool mGuiReady = false;
				bool mLogoReady = false;
				bool mFullLogoReady = false;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKCANVASGUIAPP_H__
