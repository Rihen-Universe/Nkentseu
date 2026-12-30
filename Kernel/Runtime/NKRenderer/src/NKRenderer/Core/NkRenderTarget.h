/**
 * @file NkRenderTarget.h
 * @brief Le rendu dans une texture (NkRenderTarget), une enveloppe de haut niveau sur NkOffscreenTarget.
 * @details NKRenderer v4.0  (Core/)
 *
 *          Usage typique : planar reflection :
 *
 *            // Init (une fois)
 *            NkRenderTarget reflRT;
 *            reflRT.Init(device, texLib, {.width=512, .height=512, .name="Reflection"});
 *
 *            // Par frame :
 *            NkCamera3D mirrorCam = NkRenderTarget::ReflectCamera(mainCam, {0,1,0,0});
 *            NkSceneContext rtCtx = ctx;
 *            rtCtx.camera = mirrorCam;
 *            r3d->BeginScene(rtCtx);
 *            r3d->Submit(dc1); ...
 *            reflRT.BeginRender(cmd);
 *            reflRT.FlushScene(cmd, r3d);
 *            reflRT.EndRender(cmd);
 *
 *            // Binder le résultat sur le sol :
 *            floorMat->SetTexture("reflection", reflRT.GetColorHandle());
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRENDERTARGET_H__
#define __NKENTSEU_NKRENDERER_NKRENDERTARGET_H__
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Core/NkCamera.h"

namespace nkentseu {
	namespace renderer {

		class NkRender3D;

		/// @brief La description d'une cible de rendu hors écran.
		struct NkRenderTargetDesc {
				uint32 width = 512; ///< Largeur en pixels.
				uint32 height = 512; ///< Hauteur en pixels.
				bool hdr = false; ///< true = RGBA16F, false = RGBA8 (override par colorFmt si != UNDEFINED)
				bool depth = true; ///< Vrai pour créer un tampon de profondeur.
				NkString name = "RT"; ///< Nom de la cible.
				/// @brief Phase H.3 : format color explicite (override hdr). Permet de
				/// creer des RTs R8_UNORM (SSAO) ou autres formats specialises.
				/// NK_UNDEFINED -> utilise hdr (retro-compat).
				NkGPUFormat colorFmt = NkGPUFormat::NK_GPUFormat_Undefined;
		};

		// =====================================================================
		/// @brief Une cible de rendu hors écran : textures de couleur et de profondeur, et leur passe.
		class NkRenderTarget {
			public:
				/// @brief Crée les textures et la passe.
				/// @param dev Le périphérique.
				/// @param texLib La bibliothèque de textures.
				/// @param desc La description.
				/// @return Faux si la création échoue.
				bool Init(NkIDevice *dev, NkTextureLibrary *texLib, const NkRenderTargetDesc &desc);
				/// @brief Libère les ressources.
				void Shutdown();

				/// @brief Dit si la cible est prête.
				/// @return Vrai après une initialisation réussie.
				bool IsValid() const {
					return mOffscreen.IsValid();
				}

				/// @brief Ouvre le render pass du target.
				/// Doit être appelé AVANT r3d->Flush(cmd, rt.GetRenderPass()).
				/// Retourne le RenderPass pour EnsurePBRPipeline (compat Vulkan).
				NkRenderPassHandle BeginRender(NkICommandBuffer *cmd, NkVec4f clearColor = {0.f, 0.f, 0.f, 1.f},
											   bool clearDepth = true);
				/// @brief Termine la passe de rendu de la cible.
				/// @param cmd Le tampon de commandes.
				void EndRender(NkICommandBuffer *cmd);

				/// @brief Flush NkRender3D dans ce target.
				/// Appelle r3d->Flush(cmd, GetRenderPass()).
				/// Prérequis : r3d->BeginScene() + Submit() avant, BeginRender() avant.
				void FlushScene(NkICommandBuffer *cmd, NkRender3D *r3d);

				/// @brief Change la taille de la cible.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @return Faux si la recréation échoue.
				bool Resize(uint32 w, uint32 h);

				/// @brief La texture de couleur.
				/// @return Sa poignée.
				NkTexHandle GetColorHandle() const {
					return mOffscreen.GetColorResult();
				}

				/// @brief La texture de profondeur.
				/// @return Sa poignée.
				NkTexHandle GetDepthHandle() const {
					return mOffscreen.GetDepthResult();
				}

				/// @brief La passe de rendu de la cible.
				/// @return Sa poignée.
				NkRenderPassHandle GetRenderPass() const {
					return mOffscreen.GetRP();
				}

				/// @brief La largeur.
				/// @return En pixels.
				uint32 GetWidth() const {
					return mOffscreen.GetWidth();
				}

				/// @brief La hauteur.
				/// @return En pixels.
				uint32 GetHeight() const {
					return mOffscreen.GetHeight();
				}

				// ── Utilitaires réflexion planaire ────────────────────────────────
				/// @brief plane = {nx, ny, nz, d} : nx·x + ny·y + nz·z + d = 0  (normalisé).
				/// Exemple : sol Y=0  →  {0, 1, 0, 0}.
				///           sol Y=1  →  {0, 1, 0,-1}.
				///
				/// Attention : la caméra miroir inverse le winding des triangles.
				/// Utiliser NkCullMode::NK_CullMode_Front (ou NoCull) pour les passes dans ce RT.
				static NkCamera3D ReflectCamera(const NkCamera3D &cam, NkVec4f plane);

				/// @brief Projection oblique : aligne le near clip sur le plan de réflexion.
				/// Évite les artefacts de fragments sous le plan.
				/// proj = projection non-modifiée ; view = view de la caméra miroir.
				/// worldPlane en espace monde (même convention que ReflectCamera).
				static NkMat4f ObliqueProjection(NkMat4f proj, const NkMat4f &view, NkVec4f worldPlane);

			private:
				NkOffscreenTarget mOffscreen;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRENDERTARGET_H__
