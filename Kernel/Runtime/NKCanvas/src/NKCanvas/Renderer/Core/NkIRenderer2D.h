#pragma once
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
		 * @brief À ÉCRIRE
		 */
		class NkIDrawable2D {
			public:
				virtual ~NkIDrawable2D() = default;
				/**
				 * @brief À ÉCRIRE
				 * @param renderer À ÉCRIRE
				 */
				virtual void Draw(class NkIRenderer2D &renderer) const = 0;
		};

		// =========================================================================
		// NkIRenderer2D — main 2D renderer interface
		// =========================================================================
		class NkIRenderer2D {
			public:
				virtual ~NkIRenderer2D() = default;

				// ── Lifecycle ─────────────────────────────────────────────────────────
				// Initialize from an existing graphics context (shares device/queue).
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual bool Initialize(NkIGraphicsContext *ctx) = 0;
				/**
				 * @brief À ÉCRIRE
				 */
				virtual void Shutdown() = 0;
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual bool IsValid() const = 0;

				// ── Frame management ──────────────────────────────────────────────────
				// Call Begin() before any Draw calls, End() to flush and submit.
				// Internally manages batching — you don't need to flush manually.
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual bool Begin() = 0;
				/**
				 * @brief À ÉCRIRE
				 */
				virtual void End() = 0;

				// true si une frame est ouverte (entre Begin() et End()). Permet aux
				// cibles offscreen (NkRenderTexture) de savoir si elles sont utilisees
				// EN NESTED dans une frame deja ouverte (bind/unbind du render target
				// dans le meme command buffer) plutot qu'en frame autonome.
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual bool IsInFrame() const = 0;

				// Explicit flush: submit current batch, reset accumulators.
				// Called automatically by End(). Call manually when switching views.
				/**
				 * @brief À ÉCRIRE
				 */
				virtual void Flush() = 0;

				// ── Clear ─────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param color À ÉCRIRE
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
				 * @brief À ÉCRIRE
				 * @param view À ÉCRIRE
				 */
				virtual void SetView(const NkView2D &view) = 0;
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkView2D GetView() const = 0;
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkView2D GetDefaultView() const = 0;

				/**
				 * @brief Revient a la vue par defaut et reprend le suivi automatique.
				 */
				virtual void ResetView() {
					SetView(GetDefaultView());
				}

				/**
				 * @brief Vrai si une vue a ete posee par SetView depuis le dernier ResetView.
				 * @return À ÉCRIRE
				 */
				virtual bool IsViewCustom() const {
					return false;
				}

				// ── Viewport ──────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param viewport À ÉCRIRE
				 */
				virtual void SetViewport(const NkRect2i &viewport) = 0;
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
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
				 * @brief À ÉCRIRE
				 * @param policy À ÉCRIRE
				 * @param designSize À ÉCRIRE
				 */
				virtual void SetResizePolicy(NkResizePolicy policy, NkVec2f designSize = NkVec2f{0.f, 0.f}) {
					(void)policy;
					(void)designSize;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkResizePolicy GetResizePolicy() const {
					return NkResizePolicy::NK_FOLLOW_WINDOW;
				}

				/**
				 * @brief Resolution de reference des politiques d'ajustement.
				 * @return À ÉCRIRE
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
				 * @brief À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @param height À ÉCRIRE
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
				 * @brief À ÉCRIRE
				 * @param rectPixels À ÉCRIRE
				 */
				virtual void SetClip(const NkRect2i &rectPixels) {
					(void)rectPixels;
				}

				/**
				 * @brief À ÉCRIRE
				 */
				virtual void PopClip() {
				}

				/**
				 * @brief À ÉCRIRE
				 */
				virtual void ResetClip() {
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual bool HasClip() const {
					return false;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkRect2i GetClip() const {
					return NkRect2i{};
				}

				// ── Blend mode ────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param mode À ÉCRIRE
				 */
				virtual void SetBlendMode(NkBlendMode mode) = 0;
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkBlendMode GetBlendMode() const = 0;

				// ── Draw primitives ───────────────────────────────────────────────────

				// Drawables (sprites, text, shapes)
				/**
				 * @brief À ÉCRIRE
				 * @param drawable À ÉCRIRE
				 */
				virtual void Draw(const NkIDrawable2D &drawable) {
					drawable.Draw(*this);
				}

				// Sprites (textured quads with transform)
				/**
				 * @brief À ÉCRIRE
				 * @param sprite À ÉCRIRE
				 */
				virtual void Draw(const NkSprite &sprite) = 0;

				// Text
				/**
				 * @brief À ÉCRIRE
				 * @param text À ÉCRIRE
				 */
				virtual void Draw(const NkText &text) = 0;

				// Geometry primitives
				/**
				 * @brief À ÉCRIRE
				 * @param pos À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param size À ÉCRIRE
				 */
				virtual void DrawPoint(NkVec2f pos, const NkColor2D &color = NkColor2D::White, float32 size = 1.f) = 0;

				/**
				 * @brief À ÉCRIRE
				 * @param a À ÉCRIRE
				 * @param b À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 */
				virtual void DrawLine(NkVec2f a, NkVec2f b, const NkColor2D &color = NkColor2D::White,
									  float32 thickness = 1.f) = 0;

				/**
				 * @brief À ÉCRIRE
				 * @param rect À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param outline À ÉCRIRE
				 * @param outlineColor À ÉCRIRE
				 */
				virtual void DrawRect(NkRect2f rect, const NkColor2D &color = NkColor2D::White, float32 outline = 0.f,
									  const NkColor2D &outlineColor = NkColor2D::Black) = 0;

				/**
				 * @brief À ÉCRIRE
				 * @param rect À ÉCRIRE
				 * @param color À ÉCRIRE
				 */
				virtual void DrawFilledRect(NkRect2f rect, const NkColor2D &color = NkColor2D::White) = 0;

				/**
				 * @brief À ÉCRIRE
				 * @param center À ÉCRIRE
				 * @param radius À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param segments À ÉCRIRE
				 * @param outline À ÉCRIRE
				 * @param outlineColor À ÉCRIRE
				 */
				virtual void DrawCircle(NkVec2f center, float32 radius, const NkColor2D &color = NkColor2D::White,
										uint32 segments = 32, float32 outline = 0.f,
										const NkColor2D &outlineColor = NkColor2D::Black) = 0;

				/**
				 * @brief À ÉCRIRE
				 * @param center À ÉCRIRE
				 * @param radius À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param segments À ÉCRIRE
				 */
				virtual void DrawFilledCircle(NkVec2f center, float32 radius, const NkColor2D &color = NkColor2D::White,
											  uint32 segments = 32) = 0;

				/**
				 * @brief À ÉCRIRE
				 * @param a À ÉCRIRE
				 * @param b À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param outline À ÉCRIRE
				 * @param outlineColor À ÉCRIRE
				 */
				virtual void DrawTriangle(NkVec2f a, NkVec2f b, NkVec2f c, const NkColor2D &color = NkColor2D::White,
										  float32 outline = 0.f, const NkColor2D &outlineColor = NkColor2D::Black) = 0;

				/**
				 * @brief À ÉCRIRE
				 * @param a À ÉCRIRE
				 * @param b À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param color À ÉCRIRE
				 */
				virtual void DrawFilledTriangle(NkVec2f a, NkVec2f b, NkVec2f c,
												const NkColor2D &color = NkColor2D::White) = 0;

				// Contour seul (sans remplissage) — pratique style SFML. Impl par
				// defaut composee a partir des primitives existantes (aucun backend
				// a modifier). Geometrie alignee sur l'outline de DrawRect.
				/**
				 * @brief À ÉCRIRE
				 * @param rect À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param thickness À ÉCRIRE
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
				 * @brief À ÉCRIRE
				 * @param center À ÉCRIRE
				 * @param radius À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 * @param segments À ÉCRIRE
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
				 * @brief À ÉCRIRE
				 * @param vertices À ÉCRIRE
				 * @param vertexCount À ÉCRIRE
				 * @param indices À ÉCRIRE
				 * @param indexCount À ÉCRIRE
				 * @param texture À ÉCRIRE
				 */
				virtual void DrawVertices(const NkVertex2D *vertices, uint32 vertexCount, const uint32 *indices,
										  uint32 indexCount, const NkTexture *texture = nullptr) = 0;

				// Dessine une texture sur un rectangle (style SFML), modulee par
				// color. uv = sous-region normalisee [0..1] (defaut = texture
				// entiere). Impl par defaut composee sur DrawVertices (aucun
				// backend a modifier). Pratique pour sprites/logos/icones UI.
				/**
				 * @brief À ÉCRIRE
				 * @param rect À ÉCRIRE
				 * @param texture À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param uv À ÉCRIRE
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
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkRenderStats2D GetStats() const = 0;
				/**
				 * @brief À ÉCRIRE
				 */
				virtual void ResetStats() = 0;

				// ── Coordinate conversion ─────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param pixel À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkVec2f MapPixelToCoords(NkVec2i pixel) const = 0;
				/**
				 * @brief À ÉCRIRE
				 * @param point À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkVec2i MapCoordsToPixel(NkVec2f point) const = 0;
		};

		/**
		 * @brief À ÉCRIRE
		 */
		using NkRenderer2DPtr = memory::NkUniquePtr<NkIRenderer2D>;

	} // namespace renderer
} // namespace nkentseu