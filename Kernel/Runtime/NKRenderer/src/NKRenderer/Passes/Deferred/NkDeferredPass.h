/**
 * @file NkDeferredPass.h
 * @brief La passe de rendu différé : remplissage du G-buffer, puis accumulation de l'éclairage en HDR.
 * @details NKRenderer v4.0  (Passes/Deferred/)
 *
 *          Passe de rendu différé (Deferred Shading).
 *          Pipeline : Geometry pass (G-buffer fill) → Lighting pass (accumulation HDR).
 *
 *          G-buffer layout :
 *            RT0 : Albedo.rgb  + Metallic.a         (RGBA8_UNORM)
 *            RT1 : Normal.xyz  + Roughness.a        (RGBA16F)
 *            RT2 : Emissive.rgb + AO.a              (RGBA16F)
 *            RT3 : Velocity.rg                      (RG16F), TAA / motion blur
 *            DS  : Depth 32F + Stencil 8            (D32_FLOAT_S8)
 *            Out : LightAccum.rgba (HDR)            (RGBA16F)
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKDEFERREDPASS_H__
#define __NKENTSEU_NKRENDERER_NKDEFERREDPASS_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkRendererConfig.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Core/NkDescs.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace renderer {

		class NkTextureLibrary;

		// =========================================================================
		// Configuration
		// =========================================================================
		/// @brief La configuration du rendu différé.
		struct NkDeferredConfig {
				uint32 maxLights = 1024; ///< Nombre maximal de lampes.
				uint32 tileSize = 16; ///< Côté d'une tuile, en pixels.
				bool tiledLighting = true; ///< Vrai pour l'éclairage par tuiles.
				bool clusteredLighting = false; ///< Vrai pour l'éclairage par amas.
				uint32 clusterSlicesZ = 24; ///< Nombre de tranches de profondeur des amas.
				bool ibl = true; ///< Vrai pour l'éclairage par image.
				bool ssao = true; ///< Vrai pour l'occlusion en espace écran.
				bool ssr = false; ///< Vrai pour les reflets en espace écran.
				bool outputVelocity = true; ///< Vrai pour écrire les vecteurs de mouvement.
				float32 emissiveScale = 1.f; ///< Échelle de l'émission.
		};

		// =========================================================================
		// G-buffer : handles renderer vers les render targets
		// =========================================================================
		/// @brief Les textures du tampon de géométrie.
		struct NkGBuffer {
				NkTexHandle albedoMetallic;	 ///< RT0 RGBA8
				NkTexHandle normalRoughness; ///< RT1 RGBA16F
				NkTexHandle emissiveAO;		 ///< RT2 RGBA16F
				NkTexHandle velocity;		 ///< RT3 RG16F
				NkTexHandle depth;			 ///< DS  D32S8
				NkTexHandle lightAccum;		 ///< Out RGBA16F (résultat HDR)

				/// @brief Dit si le tampon est créé.
				/// @return Vrai si oui.
				bool IsValid() const noexcept {
					return albedoMetallic.IsValid() && normalRoughness.IsValid() && emissiveAO.IsValid() &&
						   depth.IsValid() && lightAccum.IsValid();
				}
		};

		// =========================================================================
		// NkDeferredPass
		// =========================================================================
		/// @brief La passe de rendu différé.
		class NkDeferredPass {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkDeferredPass() = default;
				/// @brief Libère la passe.
				~NkDeferredPass();

				/// @brief Initialise la passe.
				/// @param device Périphérique.
				/// @param graph Graphe de rendu.
				/// @param texLib Bibliothèque de textures.
				/// @param width Largeur.
				/// @param height Hauteur.
				/// @param cfg Configuration.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkRenderGraph *graph, NkTextureLibrary *texLib, uint32 width,
						  uint32 height, const NkDeferredConfig &cfg = {});
				/// @brief Libère les ressources.
				void Shutdown();

				/// @brief Inscrit les passes Geometry + Lighting dans le NkRenderGraph
				void RegisterToRenderGraph();

				// ── Par frame ─────────────────────────────────────────────────────────
				/// @brief Fixe la caméra.
				/// @param cam Caméra.
				/// @param viewProj Matrice vue-projection.
				void SetCamera(const NkCamera3DData &cam, const NkMat4f &viewProj);

				/// @brief Commence le remplissage du tampon de géométrie.
				/// @param cmd Liste de commandes.
				void BeginGeometry(NkICommandBuffer *cmd);
				/// @brief Termine ce remplissage.
				/// @param cmd Liste de commandes.
				void EndGeometry(NkICommandBuffer *cmd);

				/// @brief Soumet une lampe.
				/// @param light La lampe.
				void SubmitLight(const NkLightDesc &light);
				/// @brief Soumet des lampes.
				/// @param lights Les lampes.
				/// @param count Leur nombre.
				void SubmitLights(const NkLightDesc *lights, uint32 count);
				/// @brief Oublie les lampes soumises.
				void ClearLights();

				/// @brief Commence l'éclairage.
				/// @param cmd Liste de commandes.
				void BeginLighting(NkICommandBuffer *cmd);
				/// @brief Termine l'éclairage.
				/// @param cmd Liste de commandes.
				void EndLighting(NkICommandBuffer *cmd);

				/// @brief Adapte les textures à une taille.
				/// @param newWidth Largeur.
				/// @param newHeight Hauteur.
				/// @return Faux en cas d'échec.
				bool Resize(uint32 newWidth, uint32 newHeight);

				// ── Accès ─────────────────────────────────────────────────────────────
				/// @brief Le tampon de géométrie.
				/// @return La valeur.
				const NkGBuffer &GetGBuffer() const {
					return mGBuffer;
				}

				/// @brief La texture d'éclairement accumulé.
				/// @return La valeur.
				NkTexHandle GetLightAccum() const {
					return mGBuffer.lightAccum;
				}

				/// @brief La configuration.
				/// @return La valeur.
				const NkDeferredConfig &GetConfig() const {
					return mCfg;
				}

				/// @brief La largeur.
				/// @return La valeur.
				uint32 GetWidth() const {
					return mWidth;
				}

				/// @brief La hauteur.
				/// @return La valeur.
				uint32 GetHeight() const {
					return mHeight;
				}

				/// @brief Le nombre de lampes soumises.
				/// @return La valeur.
				uint32 GetSubmittedLights() const {
					return (uint32)mLights.Size();
				}

			private:
				NkIDevice *mDevice = nullptr;
				NkRenderGraph *mGraph = nullptr;
				NkTextureLibrary *mTexLib = nullptr;
				NkDeferredConfig mCfg;
				uint32 mWidth = 0;
				uint32 mHeight = 0;
				bool mReady = false;

				NkGBuffer mGBuffer;
				NkGraphResId mResAlbedo = NK_INVALID_RES_ID;
				NkGraphResId mResNormal = NK_INVALID_RES_ID;
				NkGraphResId mResEmissive = NK_INVALID_RES_ID;
				NkGraphResId mResVelocity = NK_INVALID_RES_ID;
				NkGraphResId mResDepth = NK_INVALID_RES_ID;
				NkGraphResId mResAccum = NK_INVALID_RES_ID;

				NkVector<NkLightDesc> mLights;

				NkMat4f mView = NkMat4f(1.f);
				NkMat4f mProj = NkMat4f(1.f);
				NkMat4f mViewProj = NkMat4f(1.f);
				NkVec3f mCamPos = {};

				NkBufferHandle mLightDataBuf;
				NkBufferHandle mLightGridBuf;
				NkBufferHandle mLightListBuf;

				bool CreateGBufferTextures();
				void DestroyGBufferTextures();
				void BuildLightGrid(NkICommandBuffer *cmd);
				NkTextureDesc MakeGBufDesc(uint32 w, uint32 h, NkGPUFormat fmt, bool isDepth = false) const;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKDEFERREDPASS_H__
