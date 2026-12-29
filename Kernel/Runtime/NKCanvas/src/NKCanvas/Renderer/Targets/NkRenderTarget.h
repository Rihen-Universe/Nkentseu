// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKRENDERTARGET_H__
#define __NKENTSEU_NKCANVAS_NKRENDERTARGET_H__
/**
 * @file NkRenderTarget.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La cible de rendu 2D abstraite (comme sf::RenderTarget).
 * @ingroup CanvasModule
 */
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
//     └── NkRenderTexture  (concrete : framebuffer offscreen ; non prise en charge en Metal seulement)
//
// USAGE
//   NkRenderWindow target(window);
//   target.Clear({30, 30, 30, 255});
//     NkSprite sprite(myTexture);
//     sprite.SetPosition({100, 100});
//     target.Draw(sprite);
//
//     NkVertexArray va(NkPrimitiveType::NK_PrimitiveType_Triangles, 3);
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

		/**
		 * @class NkRenderTarget
		 * @brief La cible de rendu 2D abstraite (comme sf::RenderTarget) : vider, présenter, vue et zone
		 *        d'affichage, politique de redimensionnement, dessin d'objets et de sommets, passage pixel <-> monde,
		 *        capture. Implémentée par NkRenderWindow et NkRenderTexture.
		 * @ingroup CanvasModule
		 */
		class NkRenderTarget {
			public:
				virtual ~NkRenderTarget() noexcept = default;

				// ── Frame lifecycle ────────────────────────────────────────────

				/**
				 * @fn Clear
				 * @brief Vide le framebuffer avec la couleur indiquee.
				 * @param color La couleur de fond ; noir par défaut.
				 */
				virtual void Clear(const NkColor2D &color = NkColor2D::Black) = 0;

				/**
				 * @fn Display
				 * @brief Presente le rendu (swap buffers pour RenderWindow, finalise
				 * pour RenderTexture). A appeler en fin de frame.
				 */
				virtual void Display() = 0;

				// ── Camera (view) ──────────────────────────────────────────────

				/**
				 * @fn SetView
				 * @brief Pose la caméra 2D de la cible : la zone du monde montrée. Sur NkRenderWindow, une vue posée
				 *        ainsi suspend le suivi automatique du redimensionnement jusqu'à ResetView.
				 * @param view La vue à poser.
				 */
				virtual void SetView(const NkView2D &view) = 0;
				/**
				 * @fn GetView
				 * @brief La vue courante.
				 * @return La vue en vigueur.
				 */
				virtual NkView2D GetView() const = 0;
				/**
				 * @fn GetDefaultView
				 * @brief La vue par défaut : toute la cible, à l'échelle 1.
				 * @return La vue qui couvre la taille actuelle de la cible.
				 */
				virtual NkView2D GetDefaultView() const = 0;

				/**
				 * @fn ResetView
				 * @brief Revient a la vue par defaut et reprend le suivi automatique du
				 * redimensionnement, que SetView avait suspendu.
				 */
				virtual void ResetView() {
					SetView(GetDefaultView());
				}

				/**
				 * @fn IsViewCustom
				 * @brief Vrai si une vue a ete posee par SetView depuis le dernier ResetView.
				 * @return Vrai si une vue posée par SetView est en vigueur ; faux par défaut (une cible qui ne suit pas
				 *         cet état rend toujours faux).
				 */
				virtual bool IsViewCustom() const {
					return false;
				}

				// ── Viewport (sous-region pixel ou est rendu le view) ──────────

				/**
				 * @fn SetViewport
				 * @brief Pose la zone de pixels de la cible où la vue est rendue.
				 * @param viewport Le rectangle en pixels de la cible.
				 */
				virtual void SetViewport(NkRect2i viewport) = 0;
				/**
				 * @fn GetViewport
				 * @brief La zone de pixels où la vue est rendue.
				 * @return Le rectangle en pixels.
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
				 * @fn SetResizePolicy
				 * @brief Choisit ce que devient l'image quand la cible change de taille (voir NkResizePolicy).
				 *        L'implémentation de base ne fait rien ; NkRenderWindow la prend en charge.
				 * @param policy La politique voulue.
				 * @param designSize La résolution de référence des politiques d'ajustement ; (0, 0) reprend la taille
				 *                   de la vue courante.
				 */
				virtual void SetResizePolicy(NkResizePolicy policy, NkVec2f designSize = NkVec2f{0.f, 0.f}) {
					(void)policy;
					(void)designSize;
				}

				/**
				 * @fn GetResizePolicy
				 * @brief La politique de redimensionnement en vigueur.
				 * @return La politique ; NK_ResizePolicy_Follow_Window dans l'implémentation de base.
				 */
				virtual NkResizePolicy GetResizePolicy() const {
					return NkResizePolicy::NK_ResizePolicy_Follow_Window;
				}

				/**
				 * @fn GetDesignSize
				 * @brief La résolution de référence des politiques d'ajustement.
				 * @return La taille de référence ; (0, 0) dans l'implémentation de base.
				 */
				virtual NkVec2f GetDesignSize() const {
					return NkVec2f{0.f, 0.f};
				}

				// ── Dimensions du target en pixels ─────────────────────────────

				/**
				 * @fn GetSize
				 * @brief La taille de la cible.
				 * @return La largeur et la hauteur, en pixels.
				 */
				virtual math::NkVec2u GetSize() const = 0;

				// ── API Draw — nouvelle interface NkDrawable ───────────────────

				/**
				 * @fn Draw
				 * @brief Dessine un NkDrawable avec un etat compose donne. Le drawable
				 * est responsable de l'appel a target.Draw(vertices, …).
				 * @param drawable L'objet à dessiner.
				 * @param states Les états du parent (transformation, texture, mélange) composés avec ceux de l'objet.
				 */
				void Draw(const NkDrawable &drawable, const NkRenderStates &states = NkRenderStates::Default()) {
					drawable.Draw(*this, states);
				}

				/**
				 * @fn Draw
				 * @brief Dessine un NkVertexArray (raccourci : delegue au submit raw vertices).
				 * @param va Le tableau de sommets ; vide, rien n'est dessiné.
				 * @param states Les états de rendu.
				 */
				void Draw(const NkVertexArray &va, const NkRenderStates &states = NkRenderStates::Default());

				/**
				 * @fn Draw
				 * @brief Submit raw : envoie un tableau de vertices au backend, en
				 * appliquant le primitive + l'etat indique. C'est le point
				 * d'entree bas niveau qu'utilisent NkDrawable::Draw().
				 * @param vertices Les sommets à dessiner.
				 * @param count Le nombre de sommets.
				 * @param primitive La façon d'assembler les sommets.
				 * @param states Les états de rendu (transformation, texture, mélange).
				 */
				virtual void Draw(const NkVertex *vertices, uint32 count, NkPrimitiveType primitive,
								  const NkRenderStates &states = NkRenderStates::Default()) = 0;

				// ── API Draw — compat ancienne interface NkIDrawable2D ─────────

				/**
				 * @fn Draw
				 * @brief Compat : un drawable ancien style (NkIDrawable2D::Draw(NkIRenderer2D&)).
				 * Delegue au renderer interne. Sera retire quand NkSprite/NkText
				 * auront migre vers NkDrawable (etape A.8).
				 * @param drawable L'objet de l'ancienne interface ; il reçoit le moteur 2D de la cible, rien n'est fait
				 *                 si la cible n'en a pas.
				 */
				void Draw(const NkIDrawable2D &drawable);

				// ── Mapping pixel <-> coords monde ─────────────────────────────

				/**
				 * @fn MapPixelToCoords
				 * @brief Change un pixel de la cible en point du monde, selon la vue courante.
				 * @param pixel La position en pixels de la cible.
				 * @return Le point du monde ; NkRenderWindow rend (0, 0) sans moteur.
				 */
				virtual NkVec2f MapPixelToCoords(NkVec2i pixel) const = 0;
				/**
				 * @fn MapCoordsToPixel
				 * @brief Change un point du monde en pixel de la cible, selon la vue courante.
				 * @param point Le point du monde.
				 * @return La position en pixels ; NkRenderWindow rend (0, 0) sans moteur.
				 */
				virtual NkVec2i MapCoordsToPixel(NkVec2f point) const = 0;

				// ── Acces au renderer bas niveau (avance / interop backends) ───

				/**
				 * @fn GetRenderer
				 * @brief Le moteur 2D bas niveau de la cible.
				 * @return Le moteur, ou nullptr si la cible n'en a pas.
				 */
				virtual NkIRenderer2D *GetRenderer() noexcept = 0;
				/**
				 * @fn GetRenderer
				 * @brief Le moteur 2D bas niveau de la cible, en lecture.
				 * @return Le moteur, ou nullptr.
				 */
				virtual const NkIRenderer2D *GetRenderer() const noexcept = 0;

				/**
				 * @fn GetRenderer2D
				 * @brief Acces a la facade user-facing NkRenderer2D (api SFML-friendly,
				 * inclut Draw(NkDrawable&) avec dispatch correct vers *this).
				 * @return La façade NkRenderer2D, liée à cette cible.
				 */
				virtual NkRenderer2D &GetRenderer2D() noexcept = 0;
				/**
				 * @fn GetRenderer2D
				 * @brief La façade NkRenderer2D de la cible, en lecture.
				 * @return La façade, liée à cette cible.
				 */
				virtual const NkRenderer2D &GetRenderer2D() const noexcept = 0;

				// ── Capture d'ecran (readback GPU -> fichier image) ─────────────
				/**
				 * @fn Capture
				 * @brief Lit le contenu rendu de la cible et l'enregistre dans `path`. Le
				 * format est deduit de l'extension (.png/.jpg/.bmp/.tga/... via
				 * NkImage). A appeler APRES Display() (la frame doit etre presentee).
				 * Defaut : non supporte (false) ; surcharge par cible/backend.
				 * Sert au debug par capture et a l'export d'image cote utilisateur.
				 * @param path Le chemin du fichier ; le format vient de l'extension.
				 * @return Vrai si l'image est lue et enregistrée ; toujours faux dans l'implémentation de base.
				 */
				virtual bool Capture(const char *path) const {
					return false;
				}
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKRENDERTARGET_H__
