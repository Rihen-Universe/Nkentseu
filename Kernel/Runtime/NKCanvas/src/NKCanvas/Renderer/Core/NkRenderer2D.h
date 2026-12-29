/**
 * @file NkRenderer2D.h
 * @brief La façade de dessin 2D d'une cible de rendu, qui transmet chaque appel à son moteur (NkIRenderer2D).
 * @details Facade concrete user-facing pour le moteur 2D de NKCanvas
 *
 *          ROLE
 *            NkIRenderer2D est l'interface abstraite implementee par les 5 backends
 *            (Software, OpenGL, Vulkan, DX11, DX12). C'est un detail d'implementation.
 *            NkRenderer2D (cette classe) est la facade publique, concrete, que les
 *            utilisateurs manipulent — c'est ce nom-la qui apparait dans le code
 *            client (« preferer NkRenderer2D a NkIRenderer2D », decision archi 2026-05-29).
 *
 *          HIERARCHIE
 *            NkRenderer2D (concrete, facade)
 *                 │ wraps
 *                 ▼
 *            NkIRenderer2D* (interface backend, non-owning)
 *                 │ implemente par
 *                 ▼
 *            NkSoftwareRenderer2D / NkOpenGLRenderer2D / NkVulkanRenderer2D / NkDX11Renderer2D / NkDX12Renderer2D
 *
 *          USAGE
 *            NkRenderWindow target(window, desc);
 *            NkRenderer2D& r = target.GetRenderer2D();    // facade exposee par le target
 *
 *            r.Clear(NkColor2D::Black);
 *            r.DrawLine({10, 10}, {200, 50}, NkColor2D::Red, 2.f);
 *            r.DrawFilledRect({50, 50, 100, 100}, NkColor2D::Blue);
 *            r.Draw(sprite);                              // NkDrawable nouveau style
 *            r.Draw(spriteOld);                           // NkIDrawable2D compat
 *
 *          PROPRIETE
 *            NkRenderer2D ne POSSEDE pas son backend NkIRenderer2D* — le NkRenderTarget
 *            qui le contient est proprietaire (typiquement via memory::NkUniquePtr).
 *            Le NkRenderer2D est juste une projection. La duree de vie suit celle du
 *            NkRenderTarget englobant.
 *
 *          EVOLUTION
 *            La facade ajoute par-dessus NkIRenderer2D :
 *              - Draw(NkDrawable&, NkRenderStates) — nouveau pattern target.Draw
 *              - Acces a NkRenderTarget* pour les drawables qui ont besoin d'y
 *                repasser (ex. composition parent-enfant)
 *            Aucun cout de virtualisation supplementaire : tous les appels sont
 *            forwardes inline a mBackend.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKRENDERER2D_H__
#define __NKENTSEU_NKCANVAS_NKRENDERER2D_H__

#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h"
#include "NKCanvas/Renderer/Core/NkIRenderer2D.h" // delegation : on a besoin du type complet
#include "NKCanvas/Renderer/Core/NkRenderStates.h"
#include "NKCanvas/Renderer/Core/NkDrawable.h"
#include "NKCanvas/Renderer/Resources/NkTexture.h" // surcharge DrawTexturedRect en pixels (GetTexCoords)

namespace nkentseu {
	namespace renderer {

		class NkRenderTarget;
		class NkVertexArray;

		/**
		 * @class NkRenderer2D
		 * @brief La façade de dessin 2D que manipule le code client (préférée à NkIRenderer2D) : chaque appel est
		 *        transmis en ligne au moteur lié, sans coût virtuel ajouté ; Draw(NkDrawable) repasse par la cible
		 *        englobante. Elle ne possède ni son moteur ni sa cible : sa durée de vie suit celle du NkRenderTarget
		 *        qui la contient (NkRenderTarget::GetRenderer2D).
		 * @ingroup CanvasModule
		 */
		class NkRenderer2D {
			public:
				/**
				 * @brief Construit la facade dans un etat invalide (backend/target nuls).
				 * Utile pour la composition en valeur dans NkRenderTarget concret
				 * (Bind() ensuite quand le backend est cree).
				 */
				NkRenderer2D() noexcept = default;

				/**
				 * @brief Construit la facade sur un backend existant + son target.
				 * Aucun des deux pointeurs n'est possede ; ils doivent rester
				 * vivants au moins le temps de vie de cette NkRenderer2D
				 * (typiquement : NkRenderer2D vit a l'interieur d'un
				 * NkRenderTarget qui possede son backend).
				 * @param backend Le moteur de rendu à servir (non possédé).
				 * @param target La cible englobante (non possédée), passée à NkDrawable::Draw.
				 */
				NkRenderer2D(NkIRenderer2D *backend, NkRenderTarget *target) noexcept
					: mBackend(backend), mTarget(target) {
				}

				/**
				 * @fn Bind
				 * @brief Relie la façade à un moteur et à une cible (non possédés), après coup : utile pour les
				 * NkRenderTarget dont le backend est cree en plusieurs etapes dans le constructeur.
				 * @param backend Le moteur de rendu à servir (non possédé ; nullptr rend la façade invalide).
				 * @param target La cible englobante (non possédée), passée à NkDrawable::Draw.
				 */
				void Bind(NkIRenderer2D *backend, NkRenderTarget *target) noexcept {
					mBackend = backend;
					mTarget = target;
				}

				// ── Etat / validite ─────────────────────────────────────────────
				/**
				 * @fn IsValid
				 * @brief Dit si la façade peut dessiner.
				 * @return Vrai si un moteur est lié et qu'il est prêt (NkIRenderer2D::IsValid).
				 */
				bool IsValid() const noexcept {
					return mBackend && mBackend->IsValid();
				}

				// ── Frame management (forwardes au backend) ────────────────────
				/**
				 * @fn Begin
				 * @brief Ouvre une image sur le moteur lié (NkIRenderer2D::Begin).
				 * @return La réponse du moteur ; faux si aucun moteur n'est lié.
				 */
				bool Begin() {
					return mBackend ? mBackend->Begin() : false;
				}

				/**
				 * @fn End
				 * @brief Ferme l'image du moteur lié (NkIRenderer2D::End) ; rien si aucun moteur n'est lié.
				 */
				void End() {
					if (mBackend)
						mBackend->End();
				}

				/**
				 * @fn Flush
				 * @brief Envoie tout de suite les lots en attente du moteur lié (NkIRenderer2D::Flush).
				 */
				void Flush() {
					if (mBackend)
						mBackend->Flush();
				}

				/**
				 * @fn Clear
				 * @brief Efface la cible par le moteur lié (NkIRenderer2D::Clear).
				 * @param c La couleur d'effacement (noir par défaut).
				 */
				void Clear(const NkColor2D &c = NkColor2D::Black) {
					if (mBackend)
						mBackend->Clear(c);
				}

				// ── View / Viewport ────────────────────────────────────────────
				/**
				 * @fn SetView
				 * @brief Pose une vue « custom » sur le moteur lié (NkIRenderer2D::SetView).
				 * @param v La vue (centre, taille, rotation) en unités du monde.
				 */
				void SetView(const NkView2D &v) {
					if (mBackend)
						mBackend->SetView(v);
				}

				/**
				 * @fn GetView
				 * @brief Donne la vue en vigueur du moteur lié.
				 * @return La vue courante ; une NkView2D par défaut si aucun moteur n'est lié.
				 */
				NkView2D GetView() const {
					return mBackend ? mBackend->GetView() : NkView2D{};
				}

				/**
				 * @fn GetDefaultView
				 * @brief Donne la vue par défaut du moteur lié, celle qui suit la taille de la cible.
				 * @return La vue par défaut ; une NkView2D par défaut si aucun moteur n'est lié.
				 */
				NkView2D GetDefaultView() const {
					return mBackend ? mBackend->GetDefaultView() : NkView2D{};
				}

				/**
				 * @fn ResetView
				 * @brief Revient a la vue par defaut et reprend le suivi automatique.
				 */
				void ResetView() {
					if (mBackend)
						mBackend->ResetView();
				}

				/**
				 * @fn IsViewCustom
				 * @brief Dit si une vue a été posée par SetView depuis le dernier ResetView.
				 * @return La réponse du moteur ; faux si aucun moteur n'est lié.
				 */
				bool IsViewCustom() const {
					return mBackend ? mBackend->IsViewCustom() : false;
				}

				/**
				 * @fn SetViewport
				 * @brief Choisit la zone de la cible où l'image est dessinée (NkIRenderer2D::SetViewport).
				 * @param v Le rectangle en pixels (origine en haut à gauche).
				 */
				void SetViewport(NkRect2i v) {
					if (mBackend)
						mBackend->SetViewport(v);
				}

				/**
				 * @fn GetViewport
				 * @brief Donne la zone de dessin en vigueur du moteur lié.
				 * @return Le rectangle en pixels ; un rectangle vide si aucun moteur n'est lié.
				 */
				NkRect2i GetViewport() const {
					return mBackend ? mBackend->GetViewport() : NkRect2i{};
				}

				// ── Politique de redimensionnement ─────────────────────────────
				/**
				 * @fn SetResizePolicy
				 * @brief Choisit ce que devient l'image quand la cible change de taille
				 *        (NkIRenderer2D::SetResizePolicy).
				 * @param p La politique de redimensionnement.
				 * @param designSize La résolution de référence des politiques d'ajustement ; (0, 0) par défaut reprend
				 *                   la taille de la vue courante.
				 */
				void SetResizePolicy(NkResizePolicy p, NkVec2f designSize = NkVec2f{0.f, 0.f}) {
					if (mBackend)
						mBackend->SetResizePolicy(p, designSize);
				}

				/**
				 * @fn GetResizePolicy
				 * @brief Donne la politique de redimensionnement du moteur lié.
				 * @return La politique ; NkResizePolicy::NK_ResizePolicy_Follow_Window si aucun moteur n'est lié.
				 */
				NkResizePolicy GetResizePolicy() const {
					return mBackend ? mBackend->GetResizePolicy() : NkResizePolicy::NK_ResizePolicy_Follow_Window;
				}

				/**
				 * @fn GetDesignSize
				 * @brief Donne la résolution de référence du moteur lié.
				 * @return La résolution de référence ; (0, 0) si aucun moteur n'est lié.
				 */
				NkVec2f GetDesignSize() const {
					return mBackend ? mBackend->GetDesignSize() : NkVec2f{0.f, 0.f};
				}

				// ── Clip / Scissor (pixels, origine haut-gauche) ───────────────
				/**
				 * @fn SetClip
				 * @brief Empile un rectangle de rognage sur le moteur lié (NkIRenderer2D::SetClip).
				 * @param r Le rectangle en pixels, origine en haut à gauche de la cible.
				 */
				void SetClip(const NkRect2i &r) {
					if (mBackend)
						mBackend->SetClip(r);
				}

				/**
				 * @fn PopClip
				 * @brief Dépile le dernier rectangle de rognage du moteur lié.
				 */
				void PopClip() {
					if (mBackend)
						mBackend->PopClip();
				}

				/**
				 * @fn ResetClip
				 * @brief Vide la pile de rognage du moteur lié.
				 */
				void ResetClip() {
					if (mBackend)
						mBackend->ResetClip();
				}

				/**
				 * @fn HasClip
				 * @brief Dit si un rognage est en vigueur.
				 * @return La réponse du moteur ; faux si aucun moteur n'est lié.
				 */
				bool HasClip() const {
					return mBackend ? mBackend->HasClip() : false;
				}

				/**
				 * @fn GetClip
				 * @brief Donne le rectangle de rognage en vigueur.
				 * @return Le rectangle en pixels ; un rectangle vide si aucun moteur n'est lié.
				 */
				NkRect2i GetClip() const {
					return mBackend ? mBackend->GetClip() : NkRect2i{};
				}

				// ── Blend mode ─────────────────────────────────────────────────
				/**
				 * @fn SetBlendMode
				 * @brief Change le mode de mélange des dessins qui suivent (NkIRenderer2D::SetBlendMode).
				 * @param m Le mode de mélange.
				 */
				void SetBlendMode(NkBlendMode m) {
					if (mBackend)
						mBackend->SetBlendMode(m);
				}

				/**
				 * @fn GetBlendMode
				 * @brief Donne le mode de mélange en vigueur.
				 * @return Le mode du moteur ; NkBlendMode::NK_BlendMode_Alpha si aucun moteur n'est lié.
				 */
				NkBlendMode GetBlendMode() const {
					return mBackend ? mBackend->GetBlendMode() : NkBlendMode::NK_BlendMode_Alpha;
				}

				// ── Draw — nouveau pattern NkDrawable ──────────────────────────

				/**
				 * @fn Draw
				 * @brief Dessine un NkDrawable avec un etat compose, en utilisant le
				 * NkRenderTarget englobant comme target effectif ; rien si aucune cible n'est liée.
				 * @param drawable L'objet à dessiner.
				 * @param states L'état de rendu composé (transformation, texture, mode de mélange) ;
				 *               NkRenderStates::Default() par défaut.
				 */
				void Draw(const NkDrawable &drawable, const NkRenderStates &states = NkRenderStates::Default()) {
					if (mTarget)
						drawable.Draw(*mTarget, states);
				}

				// ── Draw — compat ancien NkIDrawable2D ─────────────────────────

				/**
				 * @fn Draw
				 * @brief Dessine un objet de l'ancienne voie par son propre Draw (NkIRenderer2D::Draw).
				 * @param drawable L'objet à dessiner.
				 */
				void Draw(const NkIDrawable2D &drawable) {
					if (mBackend)
						mBackend->Draw(drawable);
				}

				// ── Draw — convenience primitives (forwardes au backend) ───────

				/**
				 * @fn DrawPoint
				 * @brief Dessine un point, un carré plein centré sur pos (NkIRenderer2D::DrawPoint).
				 * @param pos Le centre du point.
				 * @param color La couleur (blanc par défaut).
				 * @param size Le côté du carré (1 par défaut).
				 */
				void DrawPoint(NkVec2f pos, const NkColor2D &color = NkColor2D::White, float32 size = 1.f) {
					if (mBackend)
						mBackend->DrawPoint(pos, color, size);
				}

				/**
				 * @fn DrawLine
				 * @brief Dessine un segment épais (NkIRenderer2D::DrawLine).
				 * @param a Le début du segment.
				 * @param b La fin du segment.
				 * @param color La couleur (blanc par défaut).
				 * @param thickness L'épaisseur (1 par défaut).
				 */
				void DrawLine(NkVec2f a, NkVec2f b, const NkColor2D &color = NkColor2D::White,
							  float32 thickness = 1.f) {
					if (mBackend)
						mBackend->DrawLine(a, b, color, thickness);
				}

				/**
				 * @fn DrawRect
				 * @brief Dessine un rectangle plein, et son contour à l'extérieur si outline est positif
				 *        (NkIRenderer2D::DrawRect).
				 * @param rect Le rectangle (gauche, haut, largeur, hauteur).
				 * @param color La couleur de remplissage (blanc par défaut).
				 * @param outline L'épaisseur du contour, posée à l'extérieur du rectangle (0 par défaut : pas de
				 *                contour).
				 * @param outlineColor La couleur du contour (noir par défaut).
				 */
				void DrawRect(NkRect2f rect, const NkColor2D &color = NkColor2D::White, float32 outline = 0.f,
							  const NkColor2D &outlineColor = NkColor2D::Black) {
					if (mBackend)
						mBackend->DrawRect(rect, color, outline, outlineColor);
				}

				/**
				 * @fn DrawFilledRect
				 * @brief Dessine un rectangle plein (NkIRenderer2D::DrawFilledRect).
				 * @param rect Le rectangle (gauche, haut, largeur, hauteur).
				 * @param color La couleur (blanc par défaut).
				 */
				void DrawFilledRect(NkRect2f rect, const NkColor2D &color = NkColor2D::White) {
					if (mBackend)
						mBackend->DrawFilledRect(rect, color);
				}

				/**
				 * @fn DrawCircle
				 * @brief Dessine un disque, et une couronne autour si outline est positif (NkIRenderer2D::DrawCircle).
				 * @param center Le centre.
				 * @param radius Le rayon.
				 * @param color La couleur de remplissage (blanc par défaut).
				 * @param segments Le nombre de côtés du polygone (32 par défaut).
				 * @param outline L'épaisseur de la couronne, posée à l'extérieur du rayon (0 par défaut : pas de
				 *                contour).
				 * @param outlineColor La couleur de la couronne (noir par défaut).
				 */
				void DrawCircle(NkVec2f center, float32 radius, const NkColor2D &color = NkColor2D::White,
								uint32 segments = 32, float32 outline = 0.f,
								const NkColor2D &outlineColor = NkColor2D::Black) {
					if (mBackend)
						mBackend->DrawCircle(center, radius, color, segments, outline, outlineColor);
				}

				/**
				 * @fn DrawFilledCircle
				 * @brief Dessine un disque plein (NkIRenderer2D::DrawFilledCircle).
				 * @param center Le centre.
				 * @param radius Le rayon.
				 * @param color La couleur (blanc par défaut).
				 * @param segments Le nombre de côtés du polygone (32 par défaut).
				 */
				void DrawFilledCircle(NkVec2f center, float32 radius, const NkColor2D &color = NkColor2D::White,
									  uint32 segments = 32) {
					if (mBackend)
						mBackend->DrawFilledCircle(center, radius, color, segments);
				}

				/**
				 * @fn DrawTriangle
				 * @brief Dessine un triangle plein, et ses trois côtés si outline est positif
				 *        (NkIRenderer2D::DrawTriangle).
				 * @param a Premier sommet.
				 * @param b Deuxième sommet.
				 * @param c Troisième sommet.
				 * @param color La couleur de remplissage (blanc par défaut).
				 * @param outline L'épaisseur des côtés (0 par défaut : pas de contour).
				 * @param outlineColor La couleur des côtés (noir par défaut).
				 */
				void DrawTriangle(NkVec2f a, NkVec2f b, NkVec2f c, const NkColor2D &color = NkColor2D::White,
								  float32 outline = 0.f, const NkColor2D &outlineColor = NkColor2D::Black) {
					if (mBackend)
						mBackend->DrawTriangle(a, b, c, color, outline, outlineColor);
				}

				/**
				 * @fn DrawFilledTriangle
				 * @brief Dessine un triangle plein (NkIRenderer2D::DrawFilledTriangle).
				 * @param a Premier sommet.
				 * @param b Deuxième sommet.
				 * @param c Troisième sommet.
				 * @param color La couleur (blanc par défaut).
				 */
				void DrawFilledTriangle(NkVec2f a, NkVec2f b, NkVec2f c, const NkColor2D &color = NkColor2D::White) {
					if (mBackend)
						mBackend->DrawFilledTriangle(a, b, c, color);
				}

				/**
				 * @fn DrawRectOutline
				 * @brief Dessine le seul contour d'un rectangle, à l'extérieur (NkIRenderer2D::DrawRectOutline).
				 * @param rect Le rectangle entouré.
				 * @param color La couleur du contour.
				 * @param thickness L'épaisseur, posée à l'extérieur (1 par défaut).
				 */
				void DrawRectOutline(NkRect2f rect, const NkColor2D &color, float32 thickness = 1.f) {
					if (mBackend)
						mBackend->DrawRectOutline(rect, color, thickness);
				}

				/**
				 * @fn DrawCircleOutline
				 * @brief Dessine le seul contour d'un cercle (NkIRenderer2D::DrawCircleOutline).
				 * @param center Le centre.
				 * @param radius Le rayon (le milieu du trait).
				 * @param color La couleur.
				 * @param thickness L'épaisseur du trait (1 par défaut).
				 * @param segments Le nombre de segments (32 par défaut).
				 */
				void DrawCircleOutline(NkVec2f center, float32 radius, const NkColor2D &color, float32 thickness = 1.f,
									   uint32 segments = 32) {
					if (mBackend)
						mBackend->DrawCircleOutline(center, radius, color, thickness, segments);
				}

				/**
				 * @fn DrawVertices
				 * @brief Ajoute des triangles quelconques au lot du moteur lié (NkIRenderer2D::DrawVertices) ; avancé.
				 * @param vertices Les sommets (position, coordonnées de texture, couleur).
				 * @param vertexCount Le nombre de sommets.
				 * @param indices Les indices des triangles, trois par triangle, dans vertices.
				 * @param indexCount Le nombre d'indices.
				 * @param texture La texture des triangles, ou nullptr (par défaut) pour la couleur seule.
				 */
				void DrawVertices(const NkVertex *vertices, uint32 vertexCount, const uint32 *indices,
								  uint32 indexCount, const NkTexture *texture = nullptr) {
					if (mBackend)
						mBackend->DrawVertices(vertices, vertexCount, indices, indexCount, texture);
				}

				/**
				 * @fn DrawTexturedRect
				 * @brief Dessine une texture sur un rectangle (modulee par color, UV
				 * normalisee = texture entiere par defaut). Pratique sprites/UI.
				 * @param rect Le rectangle de destination.
				 * @param texture La texture (nulle : le moteur ne dessine rien).
				 * @param color La teinte (blanc par défaut : la texture telle quelle).
				 * @param uv La partie de la texture, en coordonnées normalisées (0, 0, 1, 1 par défaut : la texture
				 *           entière).
				 */
				void DrawTexturedRect(NkRect2f rect, const NkTexture *texture,
									  const NkColor2D &color = NkColor2D::White,
									  NkRect2f uv = NkRect2f{0.f, 0.f, 1.f, 1.f}) {
					if (mBackend)
						mBackend->DrawTexturedRect(rect, texture, color, uv);
				}

				/**
				 * @fn DrawTexturedRect
				 * @brief Surcharge : sous-region exprimee en PIXELS (texels) de la
				 * texture. On normalise nous-meme en [0..1] via la taille de la
				 * texture (NkTexture::GetTexCoords) : pratique pour piocher dans
				 * un atlas/spritesheet sans calculer les ratios a la main.
				 * @param rect Le rectangle de destination.
				 * @param texture La texture (nulle : rien n'est dessiné).
				 * @param sourcePixels La partie de la texture, en pixels (texels), convertie par
				 *                     NkTexture::GetTexCoords.
				 * @param color La teinte (blanc par défaut : la texture telle quelle).
				 */
				void DrawTexturedRect(NkRect2f rect, const NkTexture *texture, NkRect2i sourcePixels,
									  const NkColor2D &color = NkColor2D::White) {
					if (mBackend && texture) {
						mBackend->DrawTexturedRect(rect, texture, color, texture->GetTexCoords(sourcePixels));
					}
				}

				// ── Sprite / Text (forwardes — anciens drawables) ──────────────
				/**
				 * @fn Draw
				 * @brief Dessine un sprite par le moteur lié (NkIRenderer2D::Draw).
				 * @param sprite Le sprite.
				 */
				void Draw(const NkSprite &sprite) {
					if (mBackend)
						mBackend->Draw(sprite);
				}

				/**
				 * @fn Draw
				 * @brief Dessine un texte par le moteur lié (NkIRenderer2D::Draw).
				 * @param text Le texte.
				 */
				void Draw(const NkText &text) {
					if (mBackend)
						mBackend->Draw(text);
				}

				// ── Stats ──────────────────────────────────────────────────────
				/**
				 * @fn GetStats
				 * @brief Donne les compteurs de dessin du moteur lié (appels, lots, sommets...).
				 * @return Les compteurs depuis le dernier ResetStats ; des compteurs à zéro si aucun moteur n'est lié.
				 */
				NkRenderStats2D GetStats() const {
					return mBackend ? mBackend->GetStats() : NkRenderStats2D{};
				}

				/**
				 * @fn ResetStats
				 * @brief Remet à zéro les compteurs de dessin du moteur lié.
				 */
				void ResetStats() {
					if (mBackend)
						mBackend->ResetStats();
				}

				// ── Coord mapping ──────────────────────────────────────────────
				/**
				 * @fn MapPixelToCoords
				 * @brief Convertit un pixel de la cible en coordonnées du monde (NkIRenderer2D::MapPixelToCoords, dont
				 *        il garde les limites).
				 * @param pixel Le pixel, origine en haut à gauche.
				 * @return Le point du monde ; (0, 0) si aucun moteur n'est lié.
				 */
				NkVec2f MapPixelToCoords(NkVec2i pixel) const {
					return mBackend ? mBackend->MapPixelToCoords(pixel) : NkVec2f{0.f, 0.f};
				}

				/**
				 * @fn MapCoordsToPixel
				 * @brief Convertit un point du monde en pixel de la cible (NkIRenderer2D::MapCoordsToPixel, dont il
				 *        garde les limites).
				 * @param point Le point du monde.
				 * @return Le pixel ; (0, 0) si aucun moteur n'est lié.
				 */
				NkVec2i MapCoordsToPixel(NkVec2f point) const {
					return mBackend ? mBackend->MapCoordsToPixel(point) : NkVec2i{0, 0};
				}

				// ── Acces interne (advanced) ───────────────────────────────────
				/**
				 * @fn GetBackend
				 * @brief Donne le moteur lié, pour un usage avancé.
				 * @return Le moteur (non possédé), ou nullptr.
				 */
				NkIRenderer2D *GetBackend() noexcept {
					return mBackend;
				}

				/**
				 * @fn GetBackend
				 * @brief Donne le moteur lié, en lecture seule.
				 * @return Le moteur (non possédé), ou nullptr.
				 */
				const NkIRenderer2D *GetBackend() const noexcept {
					return mBackend;
				}

				/**
				 * @fn GetTarget
				 * @brief Donne la cible englobante liée.
				 * @return La cible (non possédée), ou nullptr.
				 */
				NkRenderTarget *GetTarget() noexcept {
					return mTarget;
				}

				/**
				 * @fn GetTarget
				 * @brief Donne la cible englobante liée, en lecture seule.
				 * @return La cible (non possédée), ou nullptr.
				 */
				const NkRenderTarget *GetTarget() const noexcept {
					return mTarget;
				}

			private:
				NkIRenderer2D *mBackend{nullptr}; ///< non-owning
				NkRenderTarget *mTarget{nullptr}; ///< non-owning
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKRENDERER2D_H__
