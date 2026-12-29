// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKIRENDERER2D_H__
#define __NKENTSEU_NKCANVAS_NKIRENDERER2D_H__
/**
 * @file NkIRenderer2D.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'interface des moteurs de rendu 2D, et celle des objets de l'ancienne voie (NkIDrawable2D).
 * @ingroup CanvasModule
 */
// =============================================================================
// NkIRenderer2D.h — Abstract 2D renderer interface (SFML-like)
//
// Usage pattern:
//   auto* renderer = NkRenderer2DFactory::Create(graphicsCtx);
//   renderer->Begin();
//       renderer->Draw(sprite);
//       renderer->Draw(text);
//       renderer->DrawRect(...);
//   renderer->End();
//
// All backends share this interface. Implementations live in:
//   Backends/Software/NkSoftwareRenderer2D
//   Backends/OpenGL/NkOpenGLRenderer2D
//   Backends/Vulkan/NkVulkanRenderer2D
//   Backends/DirectX/NkDX11Renderer2D
//   Backends/DirectX/NkDX12Renderer2D
// =============================================================================
#include "NkRenderer2DTypes.h"
#include "NKMemory/NkUniquePtr.h"

namespace nkentseu {

	class NkIGraphicsContext;

	namespace renderer {

		// Forward declarations
		class NkTexture;
		class NkSprite;
		class NkText;

		// =========================================================================
		// NkIDrawable2D — anything that can be drawn by the renderer
		// =========================================================================
		/**
		 * @class NkIDrawable2D
		 * @brief Ce qui sait se dessiner soi-même par un NkIRenderer2D (ancienne voie ; NkDrawable est celle des cibles
		 *        de rendu).
		 * @ingroup CanvasModule
		 */
		class NkIDrawable2D {
			public:
				virtual ~NkIDrawable2D() = default;
				/**
				 * @fn Draw
				 * @brief Dessine l'objet par ce moteur de rendu.
				 * @param renderer Le moteur de rendu 2D.
				 */
				virtual void Draw(class NkIRenderer2D &renderer) const = 0;
		};

		// =========================================================================
		// NkIRenderer2D — main 2D renderer interface
		// =========================================================================
		/**
		 * @class NkIRenderer2D
		 * @brief L'interface des moteurs de rendu 2D, implémentée par NkBatchRenderer2D (puis par les moteurs
		 *        logiciel, OpenGL, Vulkan, Direct3D 11, Direct3D 12 et Metal) : image (Begin, End, Flush, Clear), vue,
		 *        zone d'affichage et politique de redimensionnement, découpe, mode de mélange, primitives, sommets,
		 *        rectangles texturés, statistiques et passage pixel <-> monde. Le code client passe par la façade
		 *        NkRenderer2D.
		 * @ingroup CanvasModule
		 */
		class NkIRenderer2D {
			public:
				virtual ~NkIRenderer2D() = default;

				// ── Lifecycle ─────────────────────────────────────────────────────────
				// Initialize from an existing graphics context (shares device/queue).
				/**
				 * @fn Initialize
				 * @brief Prépare le moteur sur un contexte graphique existant, dont il partage le périphérique et les
				 *        files. Une implémentation installe aussi ses tables de NkTexture, NkShader et NkRenderTexture.
				 * @param ctx Le contexte graphique (non nul, d'une API que le moteur sait servir).
				 * @return Vrai si le moteur est prêt à dessiner.
				 */
				virtual bool Initialize(NkIGraphicsContext *ctx) = 0;
				/**
				 * @fn Shutdown
				 * @brief Libère les ressources du moteur ; il n'est plus valide ensuite.
				 */
				virtual void Shutdown() = 0;
				/**
				 * @fn IsValid
				 * @brief Dit si le moteur est prêt à dessiner.
				 * @return Vrai entre un Initialize réussi et Shutdown.
				 */
				virtual bool IsValid() const = 0;

				// ── Frame management ──────────────────────────────────────────────────
				// Call Begin() before any Draw calls, End() to flush and submit.
				// Internally manages batching — you don't need to flush manually.
				/**
				 * @fn Begin
				 * @brief Ouvre une image : les dessins qui suivent sont regroupés jusqu'à End. Dans NkBatchRenderer2D,
				 *        la pile de rognage est vidée à chaque Begin.
				 * @return Vrai si l'image est ouverte ; faux si une image l'était déjà (NkBatchRenderer2D écrit alors
				 *         un avertissement).
				 */
				virtual bool Begin() = 0;
				/**
				 * @fn End
				 * @brief Ferme l'image : envoie les lots en attente (Flush) puis termine l'image du dorsal. Rien si
				 *        aucune image n'est ouverte.
				 */
				virtual void End() = 0;

				// true si une frame est ouverte (entre Begin() et End()). Permet aux
				// cibles offscreen (NkRenderTexture) de savoir si elles sont utilisees
				// EN NESTED dans une frame deja ouverte (bind/unbind du render target
				// dans le meme command buffer) plutot qu'en frame autonome.
				/**
				 * @fn IsInFrame
				 * @brief Dit si une image est ouverte (entre Begin et End) ; une cible hors écran (NkRenderTexture)
				 *        s'en sert pour savoir si elle dessine dans une image déjà ouverte.
				 * @return Vrai entre Begin et End.
				 */
				virtual bool IsInFrame() const = 0;

				// Explicit flush: submit current batch, reset accumulators.
				// Called automatically by End(). Call manually when switching views.
				/**
				 * @fn Flush
				 * @brief Envoie tout de suite les lots en attente et vide les accumulateurs ; End l'appelle, et le
				 *        moteur aussi quand la vue, le rognage ou les tampons l'exigent.
				 */
				virtual void Flush() = 0;

				// ── Clear ─────────────────────────────────────────────────────────────
				/**
				 * @fn Clear
				 * @brief Efface la cible avec une couleur.
				 * @param color La couleur d'effacement (noir par défaut).
				 */
				virtual void Clear(const NkColor2D &color = NkColor2D::Black) = 0;

				// ── View (camera) ─────────────────────────────────────────────────────
				// SetView pose une vue CUSTOM : a partir de la, le redimensionnement ne
				// la recale plus tout seul. ResetView revient a la vue par defaut ET
				// rend la main au suivi automatique.
				//
				// ⚠️ Avant le 2026-09-05, « suis-je sur la vue par defaut ? » se decidait
				// en comparant les champs en egalite FLOTTANTE EXACTE. Deux pieges
				// silencieux : SetView(GetDefaultView()), geste parfaitement raisonnable,
				// n'etait pas vu comme une vue custom ; et une camera qui valait par
				// hasard la vue par defaut, ce qui arrive tout le temps au demarrage,
				// se faisait confisquer au premier redimensionnement. C'est un drapeau
				// explicite maintenant.
				/**
				 * @fn SetView
				 * @brief Pose une vue « custom » : à partir de là, un redimensionnement ne la recale plus de lui-même
				 *        (ResetView rend la main au suivi automatique).
				 * @param view La vue (centre, taille, rotation) en unités du monde.
				 */
				virtual void SetView(const NkView2D &view) = 0;
				/**
				 * @fn GetView
				 * @brief Donne la vue en vigueur.
				 * @return La vue courante.
				 */
				virtual NkView2D GetView() const = 0;
				/**
				 * @fn GetDefaultView
				 * @brief Donne la vue par défaut, celle qui suit la taille de la cible.
				 * @return La vue par défaut.
				 */
				virtual NkView2D GetDefaultView() const = 0;

				/**
				 * @fn ResetView
				 * @brief Revient a la vue par defaut et reprend le suivi automatique.
				 */
				virtual void ResetView() {
					SetView(GetDefaultView());
				}

				/**
				 * @fn IsViewCustom
				 * @brief Vrai si une vue a ete posee par SetView depuis le dernier ResetView.
				 * @return Vrai si une vue a été posée par SetView depuis le dernier ResetView ; faux dans cette
				 *         implémentation par défaut.
				 */
				virtual bool IsViewCustom() const {
					return false;
				}

				// ── Viewport ──────────────────────────────────────────────────────────
				/**
				 * @fn SetViewport
				 * @brief Choisit la zone de la cible où l'image est dessinée, en pixels.
				 * @param viewport Le rectangle en pixels (origine en haut à gauche).
				 */
				virtual void SetViewport(const NkRect2i &viewport) = 0;
				/**
				 * @fn GetViewport
				 * @brief Donne la zone de dessin en vigueur.
				 * @return Le rectangle en pixels.
				 */
				virtual NkRect2i GetViewport() const = 0;

				// ── Politique de redimensionnement ────────────────────────────────────
				// Ce que devient l'image quand la cible change de taille. Voir
				// NkResizePolicy pour les six reponses possibles.
				//
				// designSize est la resolution de reference des politiques d'ajustement.
				// A zero, on reprend la taille de la vue courante, ce qui est presque
				// toujours ce que l'on veut : on regle la politique une fois la scene
				// cadree. Le changement s'applique IMMEDIATEMENT a la taille courante,
				// sans attendre un redimensionnement.
				/**
				 * @fn SetResizePolicy
				 * @brief Choisit ce que devient l'image quand la cible change de taille (voir NkResizePolicy). Le
				 *        changement s'applique tout de suite à la taille courante. Ici, rien : l'implémentation par
				 *        défaut ignore la politique.
				 * @param policy La politique de redimensionnement.
				 * @param designSize La résolution de référence des politiques d'ajustement ; (0, 0) reprend la taille
				 *                   de la vue courante.
				 */
				virtual void SetResizePolicy(NkResizePolicy policy, NkVec2f designSize = NkVec2f{0.f, 0.f}) {
					(void)policy;
					(void)designSize;
				}

				/**
				 * @fn GetResizePolicy
				 * @brief Donne la politique de redimensionnement.
				 * @return NkResizePolicy::NK_ResizePolicy_Follow_Window dans cette implémentation par défaut.
				 */
				virtual NkResizePolicy GetResizePolicy() const {
					return NkResizePolicy::NK_ResizePolicy_Follow_Window;
				}

				/**
				 * @fn GetDesignSize
				 * @brief Resolution de reference des politiques d'ajustement.
				 * @return La résolution de référence ; (0, 0) dans cette implémentation par défaut.
				 */
				virtual NkVec2f GetDesignSize() const {
					return NkVec2f{0.f, 0.f};
				}

				// ── Resize (cible) ────────────────────────────────────────────────────
				// Notifie le renderer de la nouvelle taille de framebuffer. Ce qu'il en
				// fait depend de la politique (cf. SetResizePolicy) ; par defaut la vue
				// suit la fenetre, une vue custom reste intacte, et le viewport passe
				// plein-cadre. Defaut vide pour les implementeurs sans vue.
				/**
				 * @fn OnResize
				 * @brief Prévient le moteur que la cible a changé de taille. Selon la politique, la vue suit, s'ajuste
				 *        ou reste (une vue « custom » reste intacte), et la zone de dessin passe à toute la cible. Ici,
				 *        rien.
				 * @param width Nouvelle largeur de la cible, en pixels.
				 * @param height Nouvelle hauteur de la cible, en pixels.
				 */
				virtual void OnResize(uint32 width, uint32 height) noexcept {
					(void)width;
					(void)height;
				}

				// ── Clip / Scissor ────────────────────────────────────────────────────
				// Restreint le rendu a un rectangle (scissor test GPU), en pixels,
				// origine haut-gauche de la surface. Tout ce qui sort du rect est
				// ecarte. Utile pour les panneaux UI scrollables, le masquage, etc.
				//
				// Pile : SetClip empile le rect (intersecte avec le clip courant) ;
				// PopClip depile. ResetClip vide la pile (plus aucune restriction).
				// Implementation backend : glScissor (GL), VkRect2D dynamique
				// (Vulkan), RSSetScissorRects (DX11/12), clamp CPU (Software).
				//
				// Defaut : no-op (backend qui ne gere pas encore le clip rend tout).
				/**
				 * @fn SetClip
				 * @brief Empile un rectangle de rognage, intersecté avec le rognage courant : ce qui en sort n'est pas
				 *        dessiné. Ici, rien : un moteur qui ne sait pas rogner dessine tout.
				 * @param rectPixels Le rectangle en pixels, origine en haut à gauche de la cible.
				 */
				virtual void SetClip(const NkRect2i &rectPixels) {
					(void)rectPixels;
				}

				/**
				 * @fn PopClip
				 * @brief Dépile le dernier rectangle de rognage. Ici, rien.
				 */
				virtual void PopClip() {
				}

				/**
				 * @fn ResetClip
				 * @brief Vide la pile de rognage : plus aucune restriction. Ici, rien.
				 */
				virtual void ResetClip() {
				}

				/**
				 * @fn HasClip
				 * @brief Dit si un rognage est en vigueur.
				 * @return Faux dans cette implémentation par défaut.
				 */
				virtual bool HasClip() const {
					return false;
				}

				/**
				 * @fn GetClip
				 * @brief Donne le rectangle de rognage en vigueur.
				 * @return Un rectangle vide dans cette implémentation par défaut.
				 */
				virtual NkRect2i GetClip() const {
					return NkRect2i{};
				}

				// ── Blend mode ────────────────────────────────────────────────────────
				/**
				 * @fn SetBlendMode
				 * @brief Change le mode de mélange des dessins qui suivent.
				 * @param mode Le mode de mélange.
				 */
				virtual void SetBlendMode(NkBlendMode mode) = 0;
				/**
				 * @fn GetBlendMode
				 * @brief Donne le mode de mélange en vigueur.
				 * @return Le mode de mélange.
				 */
				virtual NkBlendMode GetBlendMode() const = 0;

				// ── Draw primitives ───────────────────────────────────────────────────

				// Drawables (sprites, text, shapes)
				/**
				 * @fn Draw
				 * @brief Dessine un objet par son propre Draw (NkIDrawable2D::Draw).
				 * @param drawable L'objet à dessiner.
				 */
				virtual void Draw(const NkIDrawable2D &drawable) {
					drawable.Draw(*this);
				}

				// Sprites (textured quads with transform)
				/**
				 * @fn Draw
				 * @brief Dessine un sprite : quad texturé, transformé par sa NkTransformable, teinté et retourné selon
				 *        ses réglages.
				 * @param sprite Le sprite.
				 */
				virtual void Draw(const NkSprite &sprite) = 0;

				// Text
				/**
				 * @fn Draw
				 * @brief Dessine un texte : un quad par glyphe, tiré de la page d'atlas de sa police.
				 * @param text Le texte.
				 */
				virtual void Draw(const NkText &text) = 0;

				// Geometry primitives
				/**
				 * @fn DrawPoint
				 * @brief Dessine un point comme un carré plein centré sur pos.
				 * @param pos Le centre du point.
				 * @param color La couleur (blanc par défaut).
				 * @param size Le côté du carré (1 par défaut).
				 */
				virtual void DrawPoint(NkVec2f pos, const NkColor2D &color = NkColor2D::White, float32 size = 1.f) = 0;

				/**
				 * @fn DrawLine
				 * @brief Dessine un segment épais (un quad) ; rien si les deux extrémités sont confondues.
				 * @param a Le début du segment.
				 * @param b La fin du segment.
				 * @param color La couleur (blanc par défaut).
				 * @param thickness L'épaisseur (1 par défaut).
				 */
				virtual void DrawLine(NkVec2f a, NkVec2f b, const NkColor2D &color = NkColor2D::White,
									  float32 thickness = 1.f) = 0;

				/**
				 * @fn DrawRect
				 * @brief Dessine un rectangle plein, et son contour à l'extérieur si outline est positif.
				 * @param rect Le rectangle (gauche, haut, largeur, hauteur).
				 * @param color La couleur de remplissage (blanc par défaut).
				 * @param outline L'épaisseur du contour, posée à l'extérieur du rectangle (0 par défaut : pas de
				 *                contour).
				 * @param outlineColor La couleur du contour (noir par défaut).
				 */
				virtual void DrawRect(NkRect2f rect, const NkColor2D &color = NkColor2D::White, float32 outline = 0.f,
									  const NkColor2D &outlineColor = NkColor2D::Black) = 0;

				/**
				 * @fn DrawFilledRect
				 * @brief Dessine un rectangle plein.
				 * @param rect Le rectangle (gauche, haut, largeur, hauteur).
				 * @param color La couleur (blanc par défaut).
				 */
				virtual void DrawFilledRect(NkRect2f rect, const NkColor2D &color = NkColor2D::White) = 0;

				/**
				 * @fn DrawCircle
				 * @brief Dessine un disque, et une couronne autour si outline est positif.
				 * @param center Le centre.
				 * @param radius Le rayon.
				 * @param color La couleur de remplissage (blanc par défaut).
				 * @param segments Le nombre de côtés du polygone (32 par défaut, 3 au moins).
				 * @param outline L'épaisseur de la couronne, posée à l'extérieur du rayon (0 par défaut : pas de
				 *                contour).
				 * @param outlineColor La couleur de la couronne (noir par défaut).
				 */
				virtual void DrawCircle(NkVec2f center, float32 radius, const NkColor2D &color = NkColor2D::White,
										uint32 segments = 32, float32 outline = 0.f,
										const NkColor2D &outlineColor = NkColor2D::Black) = 0;

				/**
				 * @fn DrawFilledCircle
				 * @brief Dessine un disque plein, en éventail de triangles.
				 * @param center Le centre.
				 * @param radius Le rayon.
				 * @param color La couleur (blanc par défaut).
				 * @param segments Le nombre de côtés du polygone (32 par défaut, 3 au moins).
				 */
				virtual void DrawFilledCircle(NkVec2f center, float32 radius, const NkColor2D &color = NkColor2D::White,
											  uint32 segments = 32) = 0;

				/**
				 * @fn DrawTriangle
				 * @brief Dessine un triangle plein, et ses trois côtés comme segments épais si outline est positif.
				 * @param a Premier sommet.
				 * @param b Deuxième sommet.
				 * @param c Troisième sommet.
				 * @param color La couleur de remplissage (blanc par défaut).
				 * @param outline L'épaisseur des côtés (0 par défaut : pas de contour).
				 * @param outlineColor La couleur des côtés (noir par défaut).
				 */
				virtual void DrawTriangle(NkVec2f a, NkVec2f b, NkVec2f c, const NkColor2D &color = NkColor2D::White,
										  float32 outline = 0.f, const NkColor2D &outlineColor = NkColor2D::Black) = 0;

				/**
				 * @fn DrawFilledTriangle
				 * @brief Dessine un triangle plein.
				 * @param a Premier sommet.
				 * @param b Deuxième sommet.
				 * @param c Troisième sommet.
				 * @param color La couleur (blanc par défaut).
				 */
				virtual void DrawFilledTriangle(NkVec2f a, NkVec2f b, NkVec2f c,
												const NkColor2D &color = NkColor2D::White) = 0;

				// Contour seul (sans remplissage) — pratique style SFML. Impl par
				// defaut composee a partir des primitives existantes (aucun backend
				// a modifier). Geometrie alignee sur l'outline de DrawRect.
				/**
				 * @fn DrawRectOutline
				 * @brief Dessine le seul contour d'un rectangle, à l'extérieur, par quatre rectangles pleins (même
				 *        géométrie que le contour de DrawRect) ; rien si thickness n'est pas positive.
				 * @param rect Le rectangle entouré.
				 * @param color La couleur du contour.
				 * @param thickness L'épaisseur, posée à l'extérieur (1 par défaut).
				 */
				virtual void DrawRectOutline(NkRect2f rect, const NkColor2D &color, float32 thickness = 1.f) {
					if (thickness <= 0.f)
						return;
					const float32 t = thickness;
					DrawFilledRect({rect.left - t, rect.top - t, rect.width + 2 * t, t}, color);		   // haut
					DrawFilledRect({rect.left - t, rect.top + rect.height, rect.width + 2 * t, t}, color); // bas
					DrawFilledRect({rect.left - t, rect.top, t, rect.height}, color);					   // gauche
					DrawFilledRect({rect.left + rect.width, rect.top, t, rect.height}, color);			   // droite
				}

				// Anneau (contour de cercle) via segments de ligne.
				/**
				 * @fn DrawCircleOutline
				 * @brief Dessine le seul contour d'un cercle, par segments épais (DrawLine) ; rien si thickness n'est
				 *        pas positive ou s'il y a moins de 3 segments.
				 * @param center Le centre.
				 * @param radius Le rayon (le milieu du trait).
				 * @param color La couleur.
				 * @param thickness L'épaisseur du trait (1 par défaut).
				 * @param segments Le nombre de segments (32 par défaut).
				 */
				virtual void DrawCircleOutline(NkVec2f center, float32 radius, const NkColor2D &color,
											   float32 thickness = 1.f, uint32 segments = 32) {
					if (thickness <= 0.f || segments < 3)
						return;
					NkVec2f prev{center.x + radius, center.y};
					for (uint32 i = 1; i <= segments; ++i) {
						const float32 a = (float32)i / (float32)segments * 6.28318530718f;
						NkVec2f cur{center.x + math::NkCos(a) * radius, center.y + math::NkSin(a) * radius};
						DrawLine(prev, cur, color, thickness);
						prev = cur;
					}
				}

				// Custom vertex batch (advanced usage)
				/**
				 * @fn DrawVertices
				 * @brief Ajoute des triangles quelconques au lot, avec une texture facultative ; les indices sont
				 *        relatifs au tableau donné. Rien si un tableau est nul ou vide.
				 * @param vertices Les sommets (position, coordonnées de texture, couleur).
				 * @param vertexCount Le nombre de sommets.
				 * @param indices Les indices des triangles, trois par triangle, dans vertices.
				 * @param indexCount Le nombre d'indices.
				 * @param texture La texture des triangles, ou nullptr pour la texture blanche du moteur (couleur
				 *                seule).
				 */
				virtual void DrawVertices(const NkVertex2D *vertices, uint32 vertexCount, const uint32 *indices,
										  uint32 indexCount, const NkTexture *texture = nullptr) = 0;

				// Dessine une texture sur un rectangle (style SFML), modulee par
				// color. uv = sous-region normalisee [0..1] (defaut = texture
				// entiere). Impl par defaut composee sur DrawVertices (aucun
				// backend a modifier). Pratique pour sprites/logos/icones UI.
				/**
				 * @fn DrawTexturedRect
				 * @brief Dessine une texture sur un rectangle, teintée par color, par DrawVertices (deux triangles) ;
				 *        rien si texture est nulle.
				 * @param rect Le rectangle de destination.
				 * @param texture La texture (nul : rien n'est dessiné).
				 * @param color La teinte (blanc par défaut : la texture telle quelle).
				 * @param uv La partie de la texture, en coordonnées normalisées (0, 0, 1, 1 par défaut : la texture
				 *           entière).
				 */
				virtual void DrawTexturedRect(NkRect2f rect, const NkTexture *texture,
											  const NkColor2D &color = NkColor2D::White,
											  NkRect2f uv = NkRect2f{0.f, 0.f, 1.f, 1.f}) {
					if (texture == nullptr)
						return;
					const float32 x0 = rect.left, y0 = rect.top;
					const float32 x1 = rect.left + rect.width, y1 = rect.top + rect.height;
					const float32 u0 = uv.left, t0 = uv.top;
					const float32 u1 = uv.left + uv.width, t1 = uv.top + uv.height;
					NkVertex2D v[4];
					for (int i = 0; i < 4; ++i) {
						v[i].r = color.r;
						v[i].g = color.g;
						v[i].b = color.b;
						v[i].a = color.a;
					}
					v[0].x = x0;
					v[0].y = y0;
					v[0].u = u0;
					v[0].v = t0; // TL
					v[1].x = x1;
					v[1].y = y0;
					v[1].u = u1;
					v[1].v = t0; // TR
					v[2].x = x1;
					v[2].y = y1;
					v[2].u = u1;
					v[2].v = t1; // BR
					v[3].x = x0;
					v[3].y = y1;
					v[3].u = u0;
					v[3].v = t1; // BL
					const uint32 idx[6] = {0, 1, 2, 0, 2, 3};
					DrawVertices(v, 4, idx, 6, texture);
				}

				// ── Stats ─────────────────────────────────────────────────────────────
				/**
				 * @fn GetStats
				 * @brief Donne les compteurs de dessin du moteur (appels, lots, sommets...).
				 * @return Les compteurs depuis le dernier ResetStats.
				 */
				virtual NkRenderStats2D GetStats() const = 0;
				/**
				 * @fn ResetStats
				 * @brief Remet les compteurs de dessin à zéro.
				 */
				virtual void ResetStats() = 0;

				// ── Coordinate conversion ─────────────────────────────────────────────
				/**
				 * @fn MapPixelToCoords
				 * @brief Convertit un pixel de la cible en coordonnées du monde par la vue courante. Dans
				 *        NkBatchRenderer2D le calcul ignore la rotation de la vue et le coin de la zone de dessin, et
				 *        son axe vertical est l'inverse de celui de la projection (Y vers le bas) : le haut de la cible
				 *        donne le bas de la vue.
				 * @param pixel Le pixel, origine en haut à gauche.
				 * @return Le point du monde.
				 */
				virtual NkVec2f MapPixelToCoords(NkVec2i pixel) const = 0;
				/**
				 * @fn MapCoordsToPixel
				 * @brief Convertit un point du monde en pixel de la cible par la vue courante ; mêmes limites que
				 *        MapPixelToCoords (rotation et coin de la zone de dessin ignorés, axe vertical inversé).
				 * @param point Le point du monde.
				 * @return Le pixel.
				 */
				virtual NkVec2i MapCoordsToPixel(NkVec2f point) const = 0;
		};

		/**
		 * @typedef NkRenderer2DPtr
		 * @brief Un moteur de rendu 2D possédé par un pointeur unique (détruit avec lui).
		 */
		using NkRenderer2DPtr = memory::NkUniquePtr<NkIRenderer2D>;

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKIRENDERER2D_H__
