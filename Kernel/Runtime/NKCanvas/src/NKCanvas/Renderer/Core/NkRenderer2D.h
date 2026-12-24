#pragma once
// =============================================================================
// NkRenderer2D.h — Facade concrete user-facing pour le moteur 2D de NKCanvas
//
// ROLE
//   NkIRenderer2D est l'interface abstraite implementee par les 5 backends
//   (Software, OpenGL, Vulkan, DX11, DX12). C'est un detail d'implementation.
//   NkRenderer2D (cette classe) est la facade publique, concrete, que les
//   utilisateurs manipulent — c'est ce nom-la qui apparait dans le code
//   client (« preferer NkRenderer2D a NkIRenderer2D », decision archi 2026-05-29).
//
// HIERARCHIE
//   NkRenderer2D (concrete, facade)
//        │ wraps
//        ▼
//   NkIRenderer2D* (interface backend, non-owning)
//        │ implemente par
//        ▼
//   NkSoftwareRenderer2D / NkOpenGLRenderer2D / NkVulkanRenderer2D / NkDX11Renderer2D / NkDX12Renderer2D
//
// USAGE
//   NkRenderWindow target(window, desc);
//   NkRenderer2D& r = target.GetRenderer2D();    // facade exposee par le target
//
//   r.Clear(NkColor2D::Black);
//   r.DrawLine({10, 10}, {200, 50}, NkColor2D::Red, 2.f);
//   r.DrawFilledRect({50, 50, 100, 100}, NkColor2D::Blue);
//   r.Draw(sprite);                              // NkDrawable nouveau style
//   r.Draw(spriteOld);                           // NkIDrawable2D compat
//
// PROPRIETE
//   NkRenderer2D ne POSSEDE pas son backend NkIRenderer2D* — le NkRenderTarget
//   qui le contient est proprietaire (typiquement via memory::NkUniquePtr).
//   Le NkRenderer2D est juste une projection. La duree de vie suit celle du
//   NkRenderTarget englobant.
//
// EVOLUTION
//   La facade ajoute par-dessus NkIRenderer2D :
//     - Draw(NkDrawable&, NkRenderStates) — nouveau pattern target.Draw
//     - Acces a NkRenderTarget* pour les drawables qui ont besoin d'y
//       repasser (ex. composition parent-enfant)
//   Aucun cout de virtualisation supplementaire : tous les appels sont
//   forwardes inline a mBackend.
// =============================================================================

#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h"
#include "NKCanvas/Renderer/Core/NkIRenderer2D.h" // delegation : on a besoin du type complet
#include "NKCanvas/Renderer/Core/NkRenderStates.h"
#include "NKCanvas/Renderer/Core/NkDrawable.h"
#include "NKCanvas/Renderer/Resources/NkTexture.h" // surcharge DrawTexturedRect en pixels (GetTexCoords)

namespace nkentseu {
	namespace renderer {

		class NkRenderTarget;
		class NkVertexArray;

		class NkRenderer2D {
			public:
				/// Construit la facade dans un etat invalide (backend/target nuls).
				/// Utile pour la composition en valeur dans NkRenderTarget concret
				/// (Bind() ensuite quand le backend est cree).
				NkRenderer2D() noexcept = default;

				/// Construit la facade sur un backend existant + son target.
				/// Aucun des deux pointeurs n'est possede ; ils doivent rester
				/// vivants au moins le temps de vie de cette NkRenderer2D
				/// (typiquement : NkRenderer2D vit a l'interieur d'un
				/// NkRenderTarget qui possede son backend).
				NkRenderer2D(NkIRenderer2D *backend, NkRenderTarget *target) noexcept
					: mBackend(backend), mTarget(target) {
				}

				/**
				 * @brief Rebind a posteriori (utile pour les NkRenderTarget dont le
				 * backend est cree en plusieurs etapes dans le constructeur).
				 * @param backend À ÉCRIRE
				 * @param target À ÉCRIRE
				 */
				void Bind(NkIRenderer2D *backend, NkRenderTarget *target) noexcept {
					mBackend = backend;
					mTarget = target;
				}

				// ── Etat / validite ─────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool IsValid() const noexcept {
					return mBackend && mBackend->IsValid();
				}

				// ── Frame management (forwardes au backend) ────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool Begin() {
					return mBackend ? mBackend->Begin() : false;
				}

				/**
				 * @brief À ÉCRIRE
				 */
				void End() {
					if (mBackend)
						mBackend->End();
				}

				/**
				 * @brief À ÉCRIRE
				 */
				void Flush() {
					if (mBackend)
						mBackend->Flush();
				}

				/**
				 * @brief À ÉCRIRE
				 * @param c À ÉCRIRE
				 */
				void Clear(const NkColor2D &c = NkColor2D::Black) {
					if (mBackend)
						mBackend->Clear(c);
				}

				// ── View / Viewport ────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param v À ÉCRIRE
				 */
				void SetView(const NkView2D &v) {
					if (mBackend)
						mBackend->SetView(v);
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkView2D GetView() const {
					return mBackend ? mBackend->GetView() : NkView2D{};
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkView2D GetDefaultView() const {
					return mBackend ? mBackend->GetDefaultView() : NkView2D{};
				}

				/**
				 * @brief Revient a la vue par defaut et reprend le suivi automatique.
				 */
				void ResetView() {
					if (mBackend)
						mBackend->ResetView();
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool IsViewCustom() const {
					return mBackend ? mBackend->IsViewCustom() : false;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param v À ÉCRIRE
				 */
				void SetViewport(NkRect2i v) {
					if (mBackend)
						mBackend->SetViewport(v);
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkRect2i GetViewport() const {
					return mBackend ? mBackend->GetViewport() : NkRect2i{};
				}

				// ── Politique de redimensionnement ─────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param p À ÉCRIRE
				 * @param designSize À ÉCRIRE
				 */
				void SetResizePolicy(NkResizePolicy p, NkVec2f designSize = NkVec2f{0.f, 0.f}) {
					if (mBackend)
						mBackend->SetResizePolicy(p, designSize);
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkResizePolicy GetResizePolicy() const {
					return mBackend ? mBackend->GetResizePolicy() : NkResizePolicy::NK_FOLLOW_WINDOW;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkVec2f GetDesignSize() const {
					return mBackend ? mBackend->GetDesignSize() : NkVec2f{0.f, 0.f};
				}

				// ── Clip / Scissor (pixels, origine haut-gauche) ───────────────
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 */
				void SetClip(const NkRect2i &r) {
					if (mBackend)
						mBackend->SetClip(r);
				}

				/**
				 * @brief À ÉCRIRE
				 */
				void PopClip() {
					if (mBackend)
						mBackend->PopClip();
				}

				/**
				 * @brief À ÉCRIRE
				 */
				void ResetClip() {
					if (mBackend)
						mBackend->ResetClip();
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool HasClip() const {
					return mBackend ? mBackend->HasClip() : false;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkRect2i GetClip() const {
					return mBackend ? mBackend->GetClip() : NkRect2i{};
				}

				// ── Blend mode ─────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param m À ÉCRIRE
				 */
				void SetBlendMode(NkBlendMode m) {
					if (mBackend)
						mBackend->SetBlendMode(m);
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkBlendMode GetBlendMode() const {
					return mBackend ? mBackend->GetBlendMode() : NkBlendMode::NK_ALPHA;
				}

				// ── Draw — nouveau pattern NkDrawable ──────────────────────────

				/**
				 * @brief Dessine un NkDrawable avec un etat compose, en utilisant le
				 * NkRenderTarget englobant comme target effectif.
				 * @param drawable À ÉCRIRE
				 * @param states À ÉCRIRE
				 */
				void Draw(const NkDrawable &drawable, const NkRenderStates &states = NkRenderStates::Default()) {
					if (mTarget)
						drawable.Draw(*mTarget, states);
				}

				// ── Draw — compat ancien NkIDrawable2D ─────────────────────────

				/**
				 * @brief À ÉCRIRE
				 * @param drawable À ÉCRIRE
				 */
				void Draw(const NkIDrawable2D &drawable) {
					if (mBackend)
						mBackend->Draw(drawable);
				}

				// ── Draw — convenience primitives (forwardes au backend) ───────

				/**
				 * @brief À ÉCRIRE
				 * @param pos À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param size À ÉCRIRE
				 */
				void DrawPoint(NkVec2f pos, const NkColor2D &color = NkColor2D::White, float32 size = 1.f) {
					if (mBackend)
						mBackend->DrawPoint(pos, color, size);
				}

				/**
				 * @brief À ÉCRIRE
				 * @param a À ÉCRIRE
				 * @param b À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 */
				void DrawLine(NkVec2f a, NkVec2f b, const NkColor2D &color = NkColor2D::White,
							  float32 thickness = 1.f) {
					if (mBackend)
						mBackend->DrawLine(a, b, color, thickness);
				}

				/**
				 * @brief À ÉCRIRE
				 * @param rect À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param outline À ÉCRIRE
				 * @param outlineColor À ÉCRIRE
				 */
				void DrawRect(NkRect2f rect, const NkColor2D &color = NkColor2D::White, float32 outline = 0.f,
							  const NkColor2D &outlineColor = NkColor2D::Black) {
					if (mBackend)
						mBackend->DrawRect(rect, color, outline, outlineColor);
				}

				/**
				 * @brief À ÉCRIRE
				 * @param rect À ÉCRIRE
				 * @param color À ÉCRIRE
				 */
				void DrawFilledRect(NkRect2f rect, const NkColor2D &color = NkColor2D::White) {
					if (mBackend)
						mBackend->DrawFilledRect(rect, color);
				}

				/**
				 * @brief À ÉCRIRE
				 * @param center À ÉCRIRE
				 * @param radius À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param segments À ÉCRIRE
				 * @param outline À ÉCRIRE
				 * @param outlineColor À ÉCRIRE
				 */
				void DrawCircle(NkVec2f center, float32 radius, const NkColor2D &color = NkColor2D::White,
								uint32 segments = 32, float32 outline = 0.f,
								const NkColor2D &outlineColor = NkColor2D::Black) {
					if (mBackend)
						mBackend->DrawCircle(center, radius, color, segments, outline, outlineColor);
				}

				/**
				 * @brief À ÉCRIRE
				 * @param center À ÉCRIRE
				 * @param radius À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param segments À ÉCRIRE
				 */
				void DrawFilledCircle(NkVec2f center, float32 radius, const NkColor2D &color = NkColor2D::White,
									  uint32 segments = 32) {
					if (mBackend)
						mBackend->DrawFilledCircle(center, radius, color, segments);
				}

				/**
				 * @brief À ÉCRIRE
				 * @param a À ÉCRIRE
				 * @param b À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param outline À ÉCRIRE
				 * @param outlineColor À ÉCRIRE
				 */
				void DrawTriangle(NkVec2f a, NkVec2f b, NkVec2f c, const NkColor2D &color = NkColor2D::White,
								  float32 outline = 0.f, const NkColor2D &outlineColor = NkColor2D::Black) {
					if (mBackend)
						mBackend->DrawTriangle(a, b, c, color, outline, outlineColor);
				}

				/**
				 * @brief À ÉCRIRE
				 * @param a À ÉCRIRE
				 * @param b À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param color À ÉCRIRE
				 */
				void DrawFilledTriangle(NkVec2f a, NkVec2f b, NkVec2f c, const NkColor2D &color = NkColor2D::White) {
					if (mBackend)
						mBackend->DrawFilledTriangle(a, b, c, color);
				}

				/**
				 * @brief Contour seul (sans remplissage) — style SFML.
				 * @param rect À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 */
				void DrawRectOutline(NkRect2f rect, const NkColor2D &color, float32 thickness = 1.f) {
					if (mBackend)
						mBackend->DrawRectOutline(rect, color, thickness);
				}

				/**
				 * @brief À ÉCRIRE
				 * @param center À ÉCRIRE
				 * @param radius À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 * @param segments À ÉCRIRE
				 */
				void DrawCircleOutline(NkVec2f center, float32 radius, const NkColor2D &color, float32 thickness = 1.f,
									   uint32 segments = 32) {
					if (mBackend)
						mBackend->DrawCircleOutline(center, radius, color, thickness, segments);
				}

				/**
				 * @brief Submit raw vertex batch (advanced).
				 * @param vertices À ÉCRIRE
				 * @param vertexCount À ÉCRIRE
				 * @param indices À ÉCRIRE
				 * @param indexCount À ÉCRIRE
				 * @param texture À ÉCRIRE
				 */
				void DrawVertices(const NkVertex *vertices, uint32 vertexCount, const uint32 *indices,
								  uint32 indexCount, const NkTexture *texture = nullptr) {
					if (mBackend)
						mBackend->DrawVertices(vertices, vertexCount, indices, indexCount, texture);
				}

				/**
				 * @brief Dessine une texture sur un rectangle (modulee par color, UV
				 * normalisee = texture entiere par defaut). Pratique sprites/UI.
				 * @param rect À ÉCRIRE
				 * @param texture À ÉCRIRE
				 * @param color À ÉCRIRE
				 * @param uv À ÉCRIRE
				 */
				void DrawTexturedRect(NkRect2f rect, const NkTexture *texture,
									  const NkColor2D &color = NkColor2D::White,
									  NkRect2f uv = NkRect2f{0.f, 0.f, 1.f, 1.f}) {
					if (mBackend)
						mBackend->DrawTexturedRect(rect, texture, color, uv);
				}

				/**
				 * @brief Surcharge : sous-region exprimee en PIXELS (texels) de la
				 * texture. On normalise nous-meme en [0..1] via la taille de la
				 * texture (NkTexture::GetTexCoords) — pratique pour piocher dans
				 * un atlas/spritesheet sans calculer les ratios a la main.
				 * @param rect À ÉCRIRE
				 * @param texture À ÉCRIRE
				 * @param sourcePixels À ÉCRIRE
				 * @param color À ÉCRIRE
				 */
				void DrawTexturedRect(NkRect2f rect, const NkTexture *texture, NkRect2i sourcePixels,
									  const NkColor2D &color = NkColor2D::White) {
					if (mBackend && texture) {
						mBackend->DrawTexturedRect(rect, texture, color, texture->GetTexCoords(sourcePixels));
					}
				}

				// ── Sprite / Text (forwardes — anciens drawables) ──────────────
				/**
				 * @brief À ÉCRIRE
				 * @param sprite À ÉCRIRE
				 */
				void Draw(const NkSprite &sprite) {
					if (mBackend)
						mBackend->Draw(sprite);
				}

				/**
				 * @brief À ÉCRIRE
				 * @param text À ÉCRIRE
				 */
				void Draw(const NkText &text) {
					if (mBackend)
						mBackend->Draw(text);
				}

				// ── Stats ──────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkRenderStats2D GetStats() const {
					return mBackend ? mBackend->GetStats() : NkRenderStats2D{};
				}

				/**
				 * @brief À ÉCRIRE
				 */
				void ResetStats() {
					if (mBackend)
						mBackend->ResetStats();
				}

				// ── Coord mapping ──────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param pixel À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkVec2f MapPixelToCoords(NkVec2i pixel) const {
					return mBackend ? mBackend->MapPixelToCoords(pixel) : NkVec2f{0.f, 0.f};
				}

				/**
				 * @brief À ÉCRIRE
				 * @param point À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkVec2i MapCoordsToPixel(NkVec2f point) const {
					return mBackend ? mBackend->MapCoordsToPixel(point) : NkVec2i{0, 0};
				}

				// ── Acces interne (advanced) ───────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkIRenderer2D *GetBackend() noexcept {
					return mBackend;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				const NkIRenderer2D *GetBackend() const noexcept {
					return mBackend;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkRenderTarget *GetTarget() noexcept {
					return mTarget;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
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
