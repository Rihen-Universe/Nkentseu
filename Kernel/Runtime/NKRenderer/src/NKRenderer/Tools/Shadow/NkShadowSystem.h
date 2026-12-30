/**
 * @file NkShadowSystem.h
 * @brief Les ombres de la lumière directionnelle en cascades (CSM), filtrées selon NkPCFMode et réglées par
 *        NkShadowSystemConfig.
 * @details NKRenderer v4.0  (Tools/Shadow/)
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSHADOWSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKSHADOWSYSTEM_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"

namespace nkentseu {
	namespace renderer {
		class NkMeshSystem;
		class NkMaterialSystem;
		class NkRender3D;

		/// @brief Le filtrage des ombres.
		enum class NkPCFMode : uint8 {
			NK_PCFMode_None = 0, ///< Sans filtrage.
			NK_PCFMode_PCF3_X3, ///< Moyenne sur trois par trois.
			NK_PCFMode_PCF5_X5, ///< Moyenne sur cinq par cinq.
			NK_PCFMode_Poisson, ///< Échantillons répartis au hasard.
			NK_PCFMode_PCSS ///< Pénombre qui grandit avec la distance.
		};

		/// @brief La configuration du système d'ombres.
		struct NkShadowSystemConfig {
				uint32 resolution = 2048; ///< Côté de la carte d'ombre.
				uint32 numCascades = 3; ///< Nombre de cascades.
				/// @brief PCF5x5 par defaut : ombres adoucies + masquage du shadow aliasing.
				/// Remettre a PCF3x3 si performance probleme (GPU bas de gamme).
				NkPCFMode pcfMode = NkPCFMode::NK_PCFMode_PCF5_X5;
				float32 nearPlane = 0.1f; ///< Distance proche.
				float32 farPlane = 200.f; ///< Distance lointaine.
				float32 lambda = 0.75f; ///< Répartition des cascades, entre uniforme et logarithmique.
				/// @brief Bias depth (en NDC [0,1] post-projection) base que le shader scale
				/// ensuite par 1/(N.L) pour adapter aux surfaces rasantes (slope bias).
				/// Avec ce slope bias adaptatif, on peut utiliser un bias de base plus
				/// petit (0.001 au lieu de 0.005) sans creer de shadow acne.
				float32 shadowBias = 0.001f;
				float32 normalBias = 0.005f; ///< Décalage le long de la normale.
				float32 depthBias = 1.5f; ///< legacy slope-scale (non utilise actuellement)
				/// @brief PCSS : taille de la lumiere en UV space. Plus grand = ombres plus
				/// douces (penumbra plus large), au cout de plus de bruit Poisson
				/// dans les samples. 0.02 = compromis visible-mais-clean. 0.01 =
				/// subtil, 0.05+ = tres flou. Reglable live via M/N dans Demo3D.
				/// Softness en UV space sur l'atlas. Pour une scene typique :
				///   0.001 = ~4 texels (PCF 5x5 equivalent, dur)
				///   0.003 = ~12 texels (defaut, moelleux)
				///   0.010 = ~40 texels (tres doux, cinematic)
				///   0.030+ = kernel plus grand que l'ombre -> ombre invisible
				/// Tweak live via N/M dans Demo3D.
				float32 softness = 0.003f;
				/// @brief Rayon de la sphere englobante pour le frustum-fitting orthographique
				/// de la cascade 0 (D.3b minimal). Augmenter pour une scene plus large.
				float32 sceneRadius = 10.f;
				bool stable = true; ///< Vrai pour stabiliser les cascades.
				bool visualize = false; ///< Vrai pour colorer les cascades.
		};

		/// @brief Le système d'ombres en cascades.
		class NkShadowSystem {
			public:
				/// @brief Initialise le système.
				/// @param d Périphérique.
				/// @param m Maillages.
				/// @param mat Matériaux.
				/// @param cfg Configuration.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *d, NkMeshSystem *m, NkMaterialSystem *mat, const NkShadowSystemConfig &cfg = {});
				/// @brief Libère les ressources.
				void Shutdown();

				/// @brief Setter + getters de config : l'UBO shadow est re-uploade a chaque
				/// RenderShadowPasses, donc les changements sont visibles en live
				/// (utile pour un panneau editor ou un debug overlay : tweak du bias,
				/// changement de resolution atlas, etc.).
				/// NB : changer la resolution apres Init n'est pas live (atlas fixe).
				void SetConfig(const NkShadowSystemConfig &c) {
					mCfg = c;
				}

				/// @brief La configuration, modifiable.
				/// @return La valeur.
				NkShadowSystemConfig &GetConfig() noexcept {
					return mCfg;
				}

				/// @brief La configuration.
				/// @return La valeur.
				const NkShadowSystemConfig &GetConfig() const noexcept {
					return mCfg;
				}

				/// @brief Commence la passe d'ombre.
				/// @param cmd Liste de commandes.
				/// @param lightDir Direction de la lumière.
				/// @param mainCam Caméra principale.
				void BeginShadowPass(NkICommandBuffer *cmd, NkVec3f lightDir, const NkCamera3D &mainCam);
				/// @brief Termine la passe d'ombre.
				/// @param cmd Liste de commandes.
				void EndShadowPass(NkICommandBuffer *cmd);
				/// @brief Dessine toutes les passes d'ombre.
				/// @param cmd Liste de commandes.
				void RenderShadowPasses(NkICommandBuffer *cmd);

				/// @brief D.3b : Setter pour wirer le NkRender3D, necessaire pour iterer
				/// les opaques castShadow et utiliser son pipeline shadow. Set par
				/// NkRendererImpl apres init des deux systemes.
				void SetRenderer3D(NkRender3D *r) noexcept {
					mRender3D = r;
				}

				/// @brief Accesseurs RHI pour Render3D (qui binde le ShadowUBO + atlas dans son
				/// descriptor set per-frame). En mode stub (D.3a), atlas = 1x1 depth et
				/// mShadowUBO contient cascadeCount=0 -> le shader PBR retourne shadow=1.0.
				NkTextureHandle GetAtlasTexture() const {
					return mAtlasRhi;
				}

				/// @brief L'échantillonneur de l'atlas.
				/// @return La valeur.
				NkSamplerHandle GetAtlasSampler() const {
					return mShadowSampler;
				}

				/// @brief Sampler non-compare pour le blocker search PCSS (lecture brute
				/// de la profondeur stockee, sans depth-compare).
				NkSamplerHandle GetAtlasRawSampler() const {
					return mShadowRawSampler;
				}

				/// @brief Le bloc de paramètres des ombres.
				/// @return La valeur.
				NkBufferHandle GetShadowUBO() const {
					return mUBOShadow;
				}

				/// @brief RP utilise pour rendre dans l'atlas shadow (depth-only). En VK
				/// c'est le RP auto-cree par CreateFramebuffer ; en GL c'est un
				/// handle null sans signification. Necessaire au pipeline Shadow
				/// pour qu'il soit compatible avec le renderPass courant.
				NkRenderPassHandle GetShadowRenderPass() const {
					return mShadowRP;
				}

				/// @brief Les matrices des cascades.
				/// @param n Reçoit leur nombre.
				/// @return Les matrices.
				const NkMat4f *GetCascadeMats(uint32 *n) const {
					*n = mActiveCascades;
					return mCascadeMats;
				}

			private:
				NkIDevice *mDevice = nullptr;
				NkMeshSystem *mMesh = nullptr;
				NkMaterialSystem *mMat = nullptr;
				NkRender3D *mRender3D = nullptr; // set par SetRenderer3D
				NkShadowSystemConfig mCfg;

				NkTextureHandle mAtlasRhi;		   // depth texture (RHI)
				NkSamplerHandle mShadowSampler;	   // sampler avec compare-mode (PCF)
				NkSamplerHandle mShadowRawSampler; // sampler sans compare (PCSS blocker search)
				NkBufferHandle mUBOShadow;		   // ShadowUBO (cascadeMats + splits + biases + count)
				NkFramebufferHandle mShadowFB;	   // FBO custom avec mAtlasRhi en depth attachment
				NkRenderPassHandle mShadowRP;	   // RP associe au fb (auto-cree par CreateFramebuffer en VK)
				uint32 mTileSize = 1024;		   // taille d'une tile cascade dans l'atlas
				uint32 mAtlasW = 1024;
				uint32 mAtlasH = 1024;
				uint32 mCellsX = 1; // grille atlas : 1x1 ou 2x1 ou 2x2
				uint32 mCellsY = 1;

				NkMat4f mCascadeMats[4] = {};		// T * lightProj * lightView (UBO -> shader sampling)
				NkMat4f mCascadeRenderMats[4] = {}; // lightProj * lightView seul (utilise pour le rendu)
				float32 mCascadeSplits[4] = {};		// far plane en view-space distance
				uint32 mActiveCascades = 0;

				NkPipelineHandle mPipeline;
				bool mInPass = false;

				void UploadShadowUBO();
		};
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSHADOWSYSTEM_H__
