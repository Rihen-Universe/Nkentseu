/**
 * @file NkIDrawable.h
 * @brief L'interface de tout objet qui produit des tracés (Submit), et sa catégorie de visibilité.
 * @details NKRenderer v5.0  (Core/)
 *
 *          Interface UE-style pour tout objet qui produit des draw calls. Le scene
 *          graph itere sur ses NkIDrawable visibles et appelle Submit() : l'objet
 *          decide quoi pousser (3D mesh, sprite, particles, debug lines, etc.).
 *
 *          Decouple le scene graph (qui gere transforms/visibilite/parent) du
 *          renderer (qui gere les sous-systemes : Render2D, Render3D, VFX, ...).
 *          L'editeur futur (Nogee/) iterera sur les NkIDrawable des assets en scene
 *          pour les afficher en preview.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKIDRAWABLE_H__
#define __NKENTSEU_NKRENDERER_NKIDRAWABLE_H__
#include "NkRendererTypes.h"
#include "NkSceneContext.h"

namespace nkentseu {
	namespace renderer {

		class NkRenderer;

		/// @brief Categorie de visibilite : le scene graph filtre par categorie
		/// (ex : geometry passes ne voient que NK_DrawableCategory_Opaque/TRANSPARENT,
		///  shadow pass ne voit que NK_DrawableCategory_Opaque avec castShadow=true,
		///  UI pass ne voit que NK_DRAWABLE_UI).
		enum class NkDrawableCategory : uint8 {
			NK_DrawableCategory_Opaque = 0,		 ///< mesh 3D opaque
			NK_DrawableCategory_Transparent = 1, ///< mesh 3D blend (verre, glass, fog)
			NK_DrawableCategory_VFX = 2,		 ///< particles, trails, beams
			NK_DrawableCategory_2D = 3,			 ///< sprites, formes, UI
			NK_DrawableCategory_Debug = 4,		 ///< gizmos, axes, AABB
		};

		// =====================================================================
		// NkIDrawable
		// =====================================================================
		/// @brief Interface d'un objet dessinable : catégorie, visibilité, boîte englobante et soumission au rendu.
		class NkIDrawable {
			public:
				/// @brief Destructeur virtuel.
				virtual ~NkIDrawable() = default;

				// ── Identification ─────────────────────────────────────────────
				/// @brief La catégorie de l'objet.
				/// @return La catégorie, qui sert au tri des soumissions.
				virtual NkDrawableCategory GetCategory() const noexcept = 0;

				// ── Visibilite / culling ───────────────────────────────────────
				/// @brief Si false, le scene graph skip Submit() pour cet objet.
				virtual bool IsVisible() const noexcept = 0;

				/// @brief AABB monde pour le frustum culling. Si non disponible (drawable
				/// procedural ou fullscreen), retourner NkAABB::Infinite().
				virtual NkAABB GetWorldAABB() const noexcept = 0;

				/// @brief Doit-il projeter une ombre dans la passe shadow ?
				virtual bool CastsShadow() const noexcept {
					return false;
				}

				// ── Submit ─────────────────────────────────────────────────────
				/// @brief Le scene graph appelle Submit() pendant le frame, apres avoir
				/// verifie IsVisible() + frustum culling. L'objet construit ses
				/// NkDrawCall* et les soumet via le bon sous-systeme du renderer
				/// (renderer->GetRender3D()->Submit(...) etc.).
				virtual void Submit(NkRenderer *renderer, const NkSceneContext &ctx) = 0;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKIDRAWABLE_H__
