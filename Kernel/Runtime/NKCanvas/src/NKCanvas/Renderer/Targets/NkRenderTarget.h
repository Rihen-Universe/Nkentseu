#pragma once
// =============================================================================
// NkRenderTarget.h — Cible de rendu 2D abstraite (style SFML)
//
// Equivalent de sf::RenderTarget. Surface generique sur laquelle on peut
// rendre des NkDrawable. Deux implementations concretes :
//   - NkRenderWindow  : rend dans la surface d'une NkWindow (back buffer)
//   - NkRenderTexture : rend dans une texture offscreen (post-process, mini-map, …)
//
// HIERARCHIE
//   NkRenderTarget (abstract)
//     ├── NkRenderWindow   (concrete : wrappe NkWindow + NkIGraphicsContext + NkIRenderer2D)
//     └── NkRenderTexture  (concrete : framebuffer offscreen ; livre en stub pour l'instant)
//
// USAGE
//   NkRenderWindow target(window);
//   target.Clear({30, 30, 30, 255});
//     NkSprite sprite(myTexture);
//     sprite.SetPosition({100, 100});
//     target.Draw(sprite);
//
//     NkVertexArray va(NkPrimitiveType::NK_TRIANGLES, 3);
//     va[0] = NkVertex{ 0,  0, 0, 0, 255,0,0,255};
//     va[1] = NkVertex{50,  0, 0, 0, 0,255,0,255};
//     va[2] = NkVertex{25, 50, 0, 0, 0,0,255,255};
//     target.Draw(va);
//   target.Display();
//
// DUAL-INTERFACE DRAWABLE
//   En attendant la migration NkSprite/NkText (etape A.8), NkRenderTarget
//   expose des overloads pour les deux interfaces :
//     - Draw(const NkDrawable&, NkRenderStates) — nouveau pattern
//     - Draw(const NkIDrawable2D&)              — ancien pattern (delegue au renderer interne)
// =============================================================================

#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h"
#include "NKCanvas/Renderer/Core/NkRenderStates.h"
#include "NKCanvas/Renderer/Core/NkDrawable.h"

namespace nkentseu {
	namespace renderer {

		class NkIRenderer2D;
		class NkIDrawable2D;
		class NkVertexArray;
		class NkRenderer2D;

		class NkRenderTarget {
			public:
				virtual ~NkRenderTarget() noexcept = default;

				// ── Frame lifecycle ────────────────────────────────────────────

				/**
				 * @brief Vide le framebuffer avec la couleur indiquee.
				 * @param color À ÉCRIRE
				 */
				virtual void Clear(const NkColor2D &color = NkColor2D::Black) = 0;

				/**
				 * @brief Presente le rendu (swap buffers pour RenderWindow, finalise
				 * pour RenderTexture). A appeler en fin de frame.
				 */
				virtual void Display() = 0;

				// ── Camera (view) ──────────────────────────────────────────────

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
				 * @brief Revient a la vue par defaut et reprend le suivi automatique du
				 * redimensionnement, que SetView avait suspendu.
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

				// ── Viewport (sous-region pixel ou est rendu le view) ──────────

				/**
				 * @brief À ÉCRIRE
				 * @param viewport À ÉCRIRE
				 */
				virtual void SetViewport(NkRect2i viewport) = 0;
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkRect2i GetViewport() const = 0;

				// ── Politique de redimensionnement ─────────────────────────────
				// Ce que devient l'image quand la cible change de taille : suivre la
				// fenetre, etirer, ajuster avec bandes, ajuster en rognant, echelle
				// entiere, ou ne rien faire. Voir NkResizePolicy.
				//
				// designSize est la resolution de reference des ajustements ; a zero,
				// on reprend la taille de la vue courante.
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
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkVec2f GetDesignSize() const {
					return NkVec2f{0.f, 0.f};
				}

				// ── Dimensions du target en pixels ─────────────────────────────

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual math::NkVec2u GetSize() const = 0;

				// ── API Draw — nouvelle interface NkDrawable ───────────────────

				/**
				 * @brief Dessine un NkDrawable avec un etat compose donne. Le drawable
				 * est responsable de l'appel a target.Draw(vertices, …).
				 * @param drawable À ÉCRIRE
				 * @param states À ÉCRIRE
				 */
				void Draw(const NkDrawable &drawable, const NkRenderStates &states = NkRenderStates::Default()) {
					drawable.Draw(*this, states);
				}

				/**
				 * @brief Dessine un NkVertexArray (raccourci : delegue au submit raw vertices).
				 * @param va À ÉCRIRE
				 * @param states À ÉCRIRE
				 */
				void Draw(const NkVertexArray &va, const NkRenderStates &states = NkRenderStates::Default());

				/**
				 * @brief Submit raw : envoie un tableau de vertices au backend, en
				 * appliquant le primitive + l'etat indique. C'est le point
				 * d'entree bas niveau qu'utilisent NkDrawable::Draw().
				 * @param vertices À ÉCRIRE
				 * @param count À ÉCRIRE
				 * @param primitive À ÉCRIRE
				 * @param states À ÉCRIRE
				 */
				virtual void Draw(const NkVertex *vertices, uint32 count, NkPrimitiveType primitive,
								  const NkRenderStates &states = NkRenderStates::Default()) = 0;

				// ── API Draw — compat ancienne interface NkIDrawable2D ─────────

				/**
				 * @brief Compat : un drawable ancien style (NkIDrawable2D::Draw(NkIRenderer2D&)).
				 * Delegue au renderer interne. Sera retire quand NkSprite/NkText
				 * auront migre vers NkDrawable (etape A.8).
				 * @param drawable À ÉCRIRE
				 */
				void Draw(const NkIDrawable2D &drawable);

				// ── Mapping pixel <-> coords monde ─────────────────────────────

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

				// ── Acces au renderer bas niveau (avance / interop backends) ───

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual NkIRenderer2D *GetRenderer() noexcept = 0;
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual const NkIRenderer2D *GetRenderer() const noexcept = 0;

				/**
				 * @brief Acces a la facade user-facing NkRenderer2D (api SFML-friendly,
				 * inclut Draw(NkDrawable&) avec dispatch correct vers *this).
				 * @return À ÉCRIRE
				 */
				virtual NkRenderer2D &GetRenderer2D() noexcept = 0;
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual const NkRenderer2D &GetRenderer2D() const noexcept = 0;

				// ── Capture d'ecran (readback GPU -> fichier image) ─────────────
				/**
				 * @brief Lit le contenu rendu de la cible et l'enregistre dans `path`. Le
				 * format est deduit de l'extension (.png/.jpg/.bmp/.tga/... via
				 * NkImage). A appeler APRES Display() (la frame doit etre presentee).
				 * Defaut : non supporte (false) ; surcharge par cible/backend.
				 * Sert au debug par capture et a l'export d'image cote utilisateur.
				 * @param path À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				virtual bool Capture(const char *path) const {
					return false;
				}
		};

	} // namespace renderer
} // namespace nkentseu
