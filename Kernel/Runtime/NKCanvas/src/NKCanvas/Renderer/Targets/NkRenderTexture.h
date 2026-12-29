// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKRENDERTEXTURE_H__
#define __NKENTSEU_NKCANVAS_NKRENDERTEXTURE_H__
/**
 * @file NkRenderTexture.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Une cible de rendu hors écran, qui dessine dans une texture.
 * @ingroup CanvasModule
 */
// =============================================================================
// NkRenderTexture.h — NkRenderTarget concret : rendu offscreen vers une texture
//
// Equivalent de sf::RenderTexture. Cree un framebuffer offscreen + une color
// texture attachment via NkRenderTextureBackend (dispatch cross-API). Apres
// Display(), la texture est disponible via GetTexture() / GetGPUId() pour
// sampler en post-process / mini-map / blit UI / etc.
//
// CYCLE DE VIE
//   NkRenderTexture rt;
//   if (rt.Create(target.GetRenderer2D(), 512, 512)) {
//       rt.Clear({0, 0, 0, 255});
//       rt.Draw(scene);                          // dessin offscreen
//       rt.Display();                            // flush + unbind
//       uint32 texId = rt.GetColorTextureGPUId();// utilisable en NkTexture
//   }
//
// SUPPORT BACKEND (2026-05-30)
//   - OpenGL : FBO + color texture attachment GL_RGBA8 ✓ (livre)
//   - Software / Vulkan / DX11 / DX12 : livres depuis (chaque moteur installe sa
//     table par NkRenderTextureSetBackend dans son Initialize).
//   - Metal : table « non prise en charge » (NkRenderTextureInstallUnsupportedBackend) :
//     Create renvoie false (sans message).
//
// API NkRenderTarget complete supportee : Clear/Display/SetView/Draw(...)
// (delegue au NkIRenderer2D du target principal, mais avec le framebuffer
// offscreen actif via Bind/Unbind dispatch).
// =============================================================================

#include "NKCanvas/Renderer/Targets/NkRenderTarget.h"
#include "NKCanvas/Renderer/Targets/NkRenderTextureBackend.h"
#include "NKCanvas/Renderer/Core/NkRenderer2D.h"

namespace nkentseu {
	namespace renderer {

		class NkIRenderer2D;
		class NkTexture;

		/**
		 * @class NkRenderTexture
		 * @brief Une cible de rendu hors écran : un tampon d'image et sa texture de couleur, créés par le
		 *        NkRenderTextureBackend installé par le moteur 2D. On y dessine entre Clear et Display, puis on lit la
		 *        texture (GetColorTextureGPUId) pour un post-traitement, une mini-carte ou un affichage dans
		 *        l'interface. Le dessin passe par le moteur de la cible principale.
		 * @ingroup CanvasModule
		 */
		class NkRenderTexture : public NkRenderTarget {
			public:
				NkRenderTexture() noexcept = default;

				~NkRenderTexture() noexcept override {
					Destroy();
				}

				NkRenderTexture(const NkRenderTexture &) = delete;
				NkRenderTexture &operator=(const NkRenderTexture &) = delete;

				/**
				 * @fn Create
				 * @brief Cree le framebuffer offscreen via le dispatch backend actif.
				 * Le `renderer` du target principal doit avoir ete initialise
				 * (il a installe le NkRenderTextureBackend par son Initialize).
				 * @param renderer Le moteur 2D de la cible principale, déjà initialisé ; la cible garde son adresse
				 *                 sans en devenir propriétaire.
				 * @param width Largeur du tampon, en pixels.
				 * @param height Hauteur du tampon, en pixels.
				 * @return Vrai si le tampon est créé ; faux si aucun backend n'est installé ou si sa création échoue
				 *         (handle 0).
				 */
				bool Create(NkIRenderer2D &renderer, uint32 width, uint32 height);

				/**
				 * @fn Destroy
				 * @brief Libere le framebuffer (idempotent).
				 */
				void Destroy();

				/**
				 * @fn IsValid
				 * @brief Vrai tant que le tampon existe (handle non nul).
				 * @return Vrai si le tampon existe.
				 */
				bool IsValid() const noexcept {
					return mHandle != 0;
				}

				/**
				 * @fn GetHandle
				 * @brief L'identifiant du tampon donné par le backend ; 0 si rien n'est créé.
				 * @return L'identifiant du tampon, ou 0.
				 */
				uint32 GetHandle() const noexcept {
					return mHandle;
				}

				/**
				 * @fn GetColorTextureGPUId
				 * @brief GPU id de la color texture (utilisable par NkTexture::SetGPUId
				 * ou par un shader user qui veut la sampler).
				 * @return L'identifiant GPU de la texture de couleur ; 0 si rien n'est créé ou si le backend ne sait
				 *         pas le donner.
				 */
				uint32 GetColorTextureGPUId() const noexcept;

				// ── NkRenderTarget : implementations ───────────────────────────
				void Clear(const NkColor2D &color = NkColor2D::Black) override;
				void Display() override;

				void SetView(const NkView2D &v) override;
				NkView2D GetView() const override;
				NkView2D GetDefaultView() const override;

				void SetViewport(NkRect2i v) override;
				NkRect2i GetViewport() const override;

				math::NkVec2u GetSize() const override {
					return {mWidth, mHeight};
				}

				// Re-expose les surcharges Draw du parent (cf NkRenderWindow.h).
				using NkRenderTarget::Draw;

				void Draw(const NkVertex *vertices, uint32 count, NkPrimitiveType primitive,
						  const NkRenderStates &states = NkRenderStates::Default()) override;

				NkVec2f MapPixelToCoords(NkVec2i pixel) const override;
				NkVec2i MapCoordsToPixel(NkVec2f point) const override;

				NkIRenderer2D *GetRenderer() noexcept override {
					return mRenderer;
				}

				const NkIRenderer2D *GetRenderer() const noexcept override {
					return mRenderer;
				}

				NkRenderer2D &GetRenderer2D() noexcept override {
					return mFacade;
				}

				const NkRenderer2D &GetRenderer2D() const noexcept override {
					return mFacade;
				}

			private:
				/**
				 * Pose une vue sans la marquer comme choix de l'utilisateur.
				 */
				void SetViewWithoutMarking(const NkView2D &v);
				/**
				 * Rend a la cible principale la camera qu'elle avait avant ce rendu.
				 */
				void RestoreCamera();

				uint32 mHandle{0};
				uint32 mWidth{0};
				uint32 mHeight{0};
				NkIRenderer2D *mRenderer{nullptr}; ///< non-owning, ref vers le renderer principal
				NkRenderer2D mFacade;
				NkView2D mView{};
				NkRect2i mViewport{};
				bool mFrameOpen{false};

				/**
				 * Camera de la cible principale, mise de cote entre Clear et Display.
				 */
				NkView2D mPreviousView{};
				NkRect2i mPreviousViewport{};
				bool mPreviousViewCustom{false};
				bool mSavedCamera{false};
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKRENDERTEXTURE_H__
