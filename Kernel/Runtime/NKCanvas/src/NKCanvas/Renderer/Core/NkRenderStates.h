/**
 * @file NkRenderStates.h
 * @brief L'état d'un dessin : transformation, mode de mélange, texture, nuanceur (comme sf::RenderStates).
 * @details Etat de rendu compose passe au draw (style SFML)
 *
 *          Equivalent de sf::RenderStates : conteneur POD-ish des 4 etats qui pilotent
 *          un draw call dans NKCanvas :
 *            - transform : matrice 2D affine appliquee aux vertices avant projection.
 *                          Permet la composition parent->enfant (parent_state.transform
 *                          multipliee par self.GetTransform()).
 *            - blendMode : mode de blending (alpha, additive, multiply, none).
 *            - texture   : texture courante (nullptr = couleur vertex uniquement).
 *            - shader    : shader courant (nullptr = pipeline 2D par defaut du backend).
 *
 *          USAGE
 *            NkRenderStates states;
 *            states.transform = parentTransform;
 *            states.texture   = &mTexture;
 *            target.Draw(va, states);
 *
 *            Par defaut, NkRenderStates() construit l'etat « pas de transform, alpha
 *            blend, pas de texture, pas de shader ». Recuperable via
 *            NkRenderStates::Default().
 *
 *          FUTURS AJOUTS
 *            - NkShader (systeme pas encore livre dans NKCanvas) : pour l'instant
 *              forward-declare ; quand le module sera la, il suffira d'inclure son
 *              header dans le .cpp consommateur.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKRENDERSTATES_H__
#define __NKENTSEU_NKCANVAS_NKRENDERSTATES_H__

#include "NkTransform.h"
#include "NkRenderer2DTypes.h" // NkBlendMode

namespace nkentseu {
	namespace renderer {

		class NkTexture; // NKCanvas/Renderer/Resources/NkTexture.h
		class NkShader;	 // pas encore implemente dans NKCanvas : placeholder

		/**
		 * @struct NkRenderStates
		 * @brief L'état d'un dessin, à la manière de sf::RenderStates : transformation 2D, mode de mélange
		 *        (NK_BlendMode_Alpha par défaut), texture et shader (nullptr par défaut : couleur des sommets, pipeline
		 *        2D du backend).
		 * @ingroup CanvasModule
		 */
		struct NkRenderStates {
				NkTransform transform; ///< Transformation appliquée aux sommets.
				NkBlendMode blendMode = NkBlendMode::NK_BlendMode_Alpha; ///< Mode de mélange.
				const NkTexture *texture = nullptr; ///< Texture, ou nul.
				const NkShader *shader = nullptr; ///< Nuanceur, ou nul.

				/**
				 * @brief Constructeur par defaut : tout aux valeurs neutres.
				 */
				NkRenderStates() noexcept = default;

				/**
				 * @brief Construction depuis une transform seule (sucre courant).
				 */
				explicit NkRenderStates(const NkTransform &t) noexcept : transform(t) {
				}

				/**
				 * @brief Construction depuis une texture seule (cas drawables textures).
				 */
				explicit NkRenderStates(const NkTexture *tex) noexcept : texture(tex) {
				}

				/**
				 * @brief Construction depuis un blend mode seul.
				 */
				explicit NkRenderStates(NkBlendMode bm) noexcept : blendMode(bm) {
				}

				/**
				 * @brief Construction depuis un shader seul.
				 */
				explicit NkRenderStates(const NkShader *sh) noexcept : shader(sh) {
				}

				/**
				 * @fn Default
				 * @brief Etat par defaut (factory accessible en const&).
				 * @return Une instance statique construite par défaut, partagée.
				 */
				static const NkRenderStates &Default() noexcept {
					static const NkRenderStates kDefault;
					return kDefault;
				}
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKRENDERSTATES_H__
