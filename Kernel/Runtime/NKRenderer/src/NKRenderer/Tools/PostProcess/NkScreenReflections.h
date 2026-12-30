#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSCREENREFLECTIONS_H__
#define __NKENTSEU_NKRENDERER_NKSCREENREFLECTIONS_H__
/**
 * @file NkScreenReflections.h
 * @brief Les passes de préparation des reflets en espace écran (SSR), dont le rayon est marché dans le
 *        nuanceur PBR contre l'image précédente.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkScreenReflections.h — (20/11/2026) LES REFLETS DANS L'ECRAN (SSR) : les passes de
// preparation. Le rendu est en avant : le rayon du reflet se marche, DANS le nuanceur PBR (variante PBRSsr,
// Include/NkSsr.glsli), contre l'IMAGE PRECEDENTE ; ces passes la preparent, apres la passe Geometry :
//   SsrPrep  : la scene HDR et sa profondeur materielle -> SsrCouleur (rgb = radiance, a = profondeur lineaire)
//   SsrNiv1-3: 4 x 4 texels du niveau d'en dessous -> un texel (rgb = moyenne, a = profondeur MINIMALE)
// Les quatre cibles sont des cibles du graphe, gardees d'une image a l'autre comme l'historique du TAA ;
// NkRendererImpl les declare, NkRender3D les lie aux bindings 32 a 35 du jeu global.
// (20/11/2026) LA PASSE A PART (le chemin par defaut de NK_SSR=1 ; NK_SSR_ANCIEN=1 garde la
// marche du -15 dans le nuanceur en avant) : la marche ne se fait plus dans le rendu, mais ici, apres la preparation :
//   SsrTrace  : DEMI-resolution ; la normale et la rugosite de la pre-passe SsrGeo (NkRender3D::FlushSsrGeo), la
//               position de la profondeur ; la marche Hi-Z de NkSsr.glsli dans l'image COURANTE -> SsrTrace
//   SsrResolve: pleine resolution ; reconstruction bilaterale (profondeur, normale) + historique borne -> SsrRes
//   SsrStore  : SsrRes -> SsrHist (le meme nuanceur, en copie), lu par le rendu de l'image SUIVANTE (NkSsrLire.glsli)
// Un bloc d'uniformes commun (PassBlock = Include/NkSsrPasse.glsli), un jeu et un tampon par appel (anneau).
// =============================================================================
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKRHI/Core/NkIDevice.h"

namespace nkentseu {
	namespace renderer {
		class NkShaderLibrary;
		class NkResources;

		class NkScreenReflections {
			public:
				bool Init(NkIDevice *device, NkShaderLibrary *shaders, NkResources *resources);
				void Shutdown();

				// la preparation : scene HDR + profondeur -> la cible de la passe `rp` (SsrCouleur) ;
				// A = proj[2][2], B = proj[3][2] de la projection reellement utilisee (w = B / (d + A))
				bool RunPrepInPass(NkICommandBuffer *cmd, NkTextureHandle scene, NkTextureHandle depth, float32 A,
								   float32 B, NkRenderPassHandle rp);
				// un niveau : la source (largeur x hauteur) -> la cible de la passe `rp` (taille / 4, arrondie
				// au-dessus)
				bool RunNivInPass(NkICommandBuffer *cmd, NkTextureHandle source, uint32 width, uint32 height,
								  NkRenderPassHandle rp);

				// la taille d'un niveau (n = 0 : l'image) : la meme formule que Include/NkSsr.glsli
				static uint32 LevelSize(uint32 t, uint32 n) {
					for (uint32 i = 0; i < n; ++i)
						t = (t + 3u) / 4u;
					return t > 0u ? t : 1u;
				}

				// le bloc d'uniformes des passes SsrTrace / SsrResolve / SsrStore : std140, champ pour champ
				// celui d'Include/NkSsrPasse.glsli (les significations y sont ecrites)
				struct PassBlock {
						NkMat4f ssrPrevViewProj;
						NkMat4f invViewProj;
						NkMat4f vpBefore;
						NkVec4f ssrParams;
						NkVec4f ssrParams2;
						float32 viewport[2];
						float32 half[2];
						NkVec4f camPos;
						NkVec4f passe;
						NkVec4f passe2;
				};

				// la marche (demi-resolution) : couleur = SsrCouleur, niv = SsrNiv1-3, geo = SsrGeo -> la cible de `rp`
				bool RunTraceInPass(NkICommandBuffer *cmd, const PassBlock &block, NkTextureHandle color,
									const NkTextureHandle niv[3], NkTextureHandle geo, NkRenderPassHandle rp);
				// la reconstruction (bloc.passe2.z = 0) ou la copie (= 1 : la sortie = `trace` lu au pixel) -> la cible
				// de `rp`
				bool RunResolveInPass(NkICommandBuffer *cmd, const PassBlock &block, NkTextureHandle color,
									  NkTextureHandle trace, NkTextureHandle hist, NkTextureHandle geo,
									  NkRenderPassHandle rp);

				// la taille de la cible de la marche (la moitie, arrondie au-dessus)
				static uint32 HalfSize(uint32 t) {
					const uint32 d = (t + 1u) / 2u;
					return d > 0u ? d : 1u;
				}

			private:
				bool Pipeline(bool prep, NkRenderPassHandle rp);
				NkDescSetHandle NextSet(bool prep);
				// le pipeline de la marche (trace = true) ou de la reconstruction ; la disposition commune et
				// l'anneau des jeux (chacun avec son tampon d'uniformes)
				bool PipelinePasse(bool trace, NkRenderPassHandle rp);
				bool PreparerPasse(NkICommandBuffer *cmd, bool trace, const PassBlock &block,
								   const NkTextureHandle tex[5], NkRenderPassHandle rp);

				NkIDevice *mDevice = nullptr;
				NkShaderLibrary *mShaders = nullptr;
				NkResources *mResources = nullptr;
				::nkentseu::NkShaderHandle mShaderPrep, mShaderNiv;
				NkPipelineHandle mPipePrep, mPipeNiv;
				NkDescSetHandle mLayoutPrep, mLayoutNiv;
				// les jeux tournent : quatre ecritures par image, trois images en vol au plus
				static constexpr int kSets = 16;
				NkDescSetHandle mPrepSets[kSets];
				NkDescSetHandle mLevelSets[kSets];
				uint32 mCurseurPrep = 0, mCurseurNiv = 0;
				bool mFailureReported = false;
				// la passe a part : trois appels par image (marche, reconstruction, copie), trois images en vol
				::nkentseu::NkShaderHandle mShaderTrace, mShaderResolve;
				NkPipelineHandle mPipeTrace, mPipeResolve;
				NkDescSetHandle mLayoutPasse;
				NkDescSetHandle mPassSets[kSets];
				NkBufferHandle mUboPasse[kSets];
				uint32 mCurseurPasse = 0;
				bool mPassFailureReported = false;
		};
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSCREENREFLECTIONS_H__
