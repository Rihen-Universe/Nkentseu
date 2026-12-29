// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKRENDERER2DFACTORY_H__
#define __NKENTSEU_NKCANVAS_NKRENDERER2DFACTORY_H__
/**
 * @file NkRenderer2DFactory.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La fabrique des moteurs de rendu 2D, sur un contexte graphique existant.
 * @ingroup CanvasModule
 */
// =============================================================================
// NkRenderer2DFactory.h — Creates a 2D renderer from an existing graphics context
//
// Usage:
//   NkIGraphicsContext* gfx = NkContextFactory::Create(window, desc);
//   NkIRenderer2D* r2d = NkRenderer2DFactory::Create(gfx);
//   if (!r2d) { /* unsupported API */ }
//
//   // Each frame:
//   r2d->Clear(NkColor2D::Black);
//   r2d->Begin();
//     r2d->DrawFilledRect({100,100,200,50}, NkColor2D::Red);
//     r2d->DrawSprite(sprite);
//     r2d->DrawText(label);
//   r2d->End();
// =============================================================================
#include "NKCanvas/Renderer/Core/NkIRenderer2D.h"
#include "NKPlatform/NkCGXDetect.h"

namespace nkentseu {

	class NkIGraphicsContext;

	namespace renderer {

		/**
		 * @typedef NkGraphicsApi
		 * @brief L'énumération des API graphiques, reprise ici depuis graphics::NkGraphicsApi pour les signatures de la
		 *        fabrique.
		 */
		using NkGraphicsApi = graphics::NkGraphicsApi;

		/**
		 * @class NkRenderer2DFactory
		 * @brief La fabrique des moteurs 2D : elle choisit le moteur qui correspond à l'API d'un contexte graphique
		 *        existant (logiciel, OpenGL, OpenGL ES et WebGL, Vulkan, DirectX 11 et 12 sous Windows, Metal sous
		 *        macOS et iOS), l'alloue par l'allocateur de NKMemory et l'initialise sur ce contexte, sans créer de
		 *        nouveau périphérique.
		 * @ingroup CanvasModule
		 */
		class NkRenderer2DFactory {
			public:
				// Creates and initializes a 2D renderer backed by the given graphics context.
				// The renderer shares the device/command queue — no new GPU device is created.
				// Caller owns the returned pointer : le liberer via Destroy() (jamais `delete`)
				// ou le confier a un NkUniquePtr.
				// Returns nullptr if the API is not supported or initialization fails.
				/**
				 * @fn Create
				 * @brief Crée et initialise le moteur 2D de l'API du contexte. Le pointeur se libère par Destroy,
				 *        jamais par delete (il vient de l'allocateur de NKMemory).
				 * @param ctx Le contexte graphique déjà valide dont le moteur partage le périphérique et la file de
				 *            commandes.
				 * @return Le moteur initialisé, dont l'appelant devient propriétaire ; nullptr si le contexte est nul
				 *         ou invalide, si l'API n'a pas de moteur 2D, ou si l'initialisation échoue. Défaut : sous iOS,
				 *         OpenGL et Vulkan laissent le pointeur nul puis l'initialisent quand même (accès nul).
				 */
				static NkIRenderer2D *Create(NkIGraphicsContext *ctx);

				// Detruit un renderer cree par Create() : Shutdown() + liberation via
				// l'allocateur NKMemory (symetrique de Create). No-op si nullptr.
				// IMPORTANT : ne JAMAIS faire `delete` sur le pointeur (alloue par NKMemory).
				/**
				 * @fn Destroy
				 * @brief Arrête (Shutdown) puis libère un moteur créé par Create, avec le même allocateur. Ne fait rien
				 *        si le pointeur est nul.
				 * @param renderer Le moteur à détruire ; il n'est plus utilisable ensuite.
				 */
				static void Destroy(NkIRenderer2D *renderer);

				// Convenience: create and wrap in a unique pointer.
				/**
				 * @fn CreateUnique
				 * @brief Comme Create, mais le moteur est rendu dans un NkRenderer2DPtr qui le libère avec le bon
				 *        allocateur.
				 * @param ctx Le contexte graphique déjà valide.
				 * @return Le moteur dans son pointeur unique ; vide dans les mêmes cas que Create.
				 */
				static NkRenderer2DPtr CreateUnique(NkIGraphicsContext *ctx);

				// Check if the given API has a 2D renderer implementation.
				/**
				 * @fn IsApiSupported
				 * @brief Dit si l'API a un moteur 2D sur la plateforme compilée.
				 * @param api L'API à tester.
				 * @return Vrai pour le logiciel, OpenGL, OpenGL ES, WebGL et Vulkan partout, DirectX 11 et 12 sous
				 *         Windows, Metal sous macOS et iOS ; faux sinon. Défaut : vrai aussi pour OpenGL et Vulkan sous
				 *         iOS, où ces moteurs ne sont pas compilés.
				 */
				static bool IsApiSupported(NkGraphicsApi api);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKRENDERER2DFACTORY_H__
