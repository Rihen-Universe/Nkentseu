#pragma once
/**
 * @file NkRefletsEcran.h
 * @brief Les passes de préparation des reflets en espace écran (SSR), dont le rayon est marché dans le
 *        nuanceur PBR contre l'image précédente.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkRefletsEcran.h — (20/11/2026, temps-reel-realiste-15) LES REFLETS DANS L'ECRAN (SSR) : les passes de
// preparation. Le rendu est en avant : le rayon du reflet se marche, DANS le nuanceur PBR (variante PBRSsr,
// Include/NkSsr.glsli), contre l'IMAGE PRECEDENTE ; ces passes la preparent, apres la passe Geometry :
//   SsrPrep  : la scene HDR et sa profondeur materielle -> SsrCouleur (rgb = radiance, a = profondeur lineaire)
//   SsrNiv1-3: 4 x 4 texels du niveau d'en dessous -> un texel (rgb = moyenne, a = profondeur MINIMALE)
// Les quatre cibles sont des cibles du graphe, gardees d'une image a l'autre comme l'historique du TAA ;
// NkRendererImpl les declare, NkRender3D les lie aux bindings 32 a 35 du jeu global.
// (20/11/2026, temps-reel-realiste-16) LA PASSE A PART (le chemin par defaut de NK_SSR=1 ; NK_SSR_ANCIEN=1 garde la
// marche du -15 dans le nuanceur en avant) : la marche ne se fait plus dans le rendu, mais ici, apres la preparation :
//   SsrTrace  : DEMI-resolution ; la normale et la rugosite de la pre-passe SsrGeo (NkRender3D::FlushSsrGeo), la
//               position de la profondeur ; la marche Hi-Z de NkSsr.glsli dans l'image COURANTE -> SsrTrace
//   SsrResolve: pleine resolution ; reconstruction bilaterale (profondeur, normale) + historique borne -> SsrRes
//   SsrStore  : SsrRes -> SsrHist (le meme nuanceur, en copie), lu par le rendu de l'image SUIVANTE (NkSsrLire.glsli)
// Un bloc d'uniformes commun (BlocPasse = Include/NkSsrPasse.glsli), un jeu et un tampon par appel (anneau).
// =============================================================================
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKRHI/Core/NkIDevice.h"

namespace nkentseu {
	namespace renderer {
		class NkShaderLibrary;
		class NkResources;

		class NkRefletsEcran {
			public:
				bool Init(NkIDevice *device, NkShaderLibrary *shaders, NkResources *resources);
				void Shutdown();

				// la preparation : scene HDR + profondeur -> la cible de la passe `rp` (SsrCouleur) ;
				// A = proj[2][2], B = proj[3][2] de la projection reellement utilisee (w = B / (d + A))
				bool RunPrepInPass(NkICommandBuffer *cmd, NkTextureHandle scene, NkTextureHandle profondeur, float32 A,
								   float32 B, NkRenderPassHandle rp);
				// un niveau : la source (largeur x hauteur) -> la cible de la passe `rp` (taille / 4, arrondie au-dessus)
				bool RunNivInPass(NkICommandBuffer *cmd, NkTextureHandle source, uint32 largeur, uint32 hauteur,
								  NkRenderPassHandle rp);

				// la taille d'un niveau (n = 0 : l'image) : la meme formule que Include/NkSsr.glsli
				static uint32 TailleNiveau(uint32 t, uint32 n) {
					for (uint32 i = 0; i < n; ++i)
						t = (t + 3u) / 4u;
					return t > 0u ? t : 1u;
				}

				// (trr16) le bloc d'uniformes des passes SsrTrace / SsrResolve / SsrStore : std140, champ pour champ celui
				// d'Include/NkSsrPasse.glsli (les significations y sont ecrites)
				struct BlocPasse {
						NkMat4f ssrPrevViewProj;
						NkMat4f invViewProj;
						NkMat4f vpAvant;
						NkVec4f ssrParams;
						NkVec4f ssrParams2;
						float32 viewport[2];
						float32 demi[2];
						NkVec4f camPos;
						NkVec4f passe;
						NkVec4f passe2;
				};
				// la marche (demi-resolution) : couleur = SsrCouleur, niv = SsrNiv1-3, geo = SsrGeo -> la cible de `rp`
				bool RunTraceInPass(NkICommandBuffer *cmd, const BlocPasse &bloc, NkTextureHandle couleur,
									const NkTextureHandle niv[3], NkTextureHandle geo, NkRenderPassHandle rp);
				// la reconstruction (bloc.passe2.z = 0) ou la copie (= 1 : la sortie = `trace` lu au pixel) -> la cible de `rp`
				bool RunResolveInPass(NkICommandBuffer *cmd, const BlocPasse &bloc, NkTextureHandle couleur,
									  NkTextureHandle trace, NkTextureHandle hist, NkTextureHandle geo, NkRenderPassHandle rp);
				// la taille de la cible de la marche (la moitie, arrondie au-dessus)
				static uint32 TailleDemi(uint32 t) {
					const uint32 d = (t + 1u) / 2u;
					return d > 0u ? d : 1u;
				}

			private:
				bool Pipeline(bool prep, NkRenderPassHandle rp);
				NkDescSetHandle JeuSuivant(bool prep);
				// (trr16) le pipeline de la marche (trace = true) ou de la reconstruction ; la disposition commune et
				// l'anneau des jeux (chacun avec son tampon d'uniformes)
				bool PipelinePasse(bool trace, NkRenderPassHandle rp);
				bool PreparerPasse(NkICommandBuffer *cmd, bool trace, const BlocPasse &bloc, const NkTextureHandle tex[5],
								   NkRenderPassHandle rp);

				NkIDevice *mDevice = nullptr;
				NkShaderLibrary *mShaders = nullptr;
				NkResources *mResources = nullptr;
				::nkentseu::NkShaderHandle mShaderPrep, mShaderNiv;
				NkPipelineHandle mPipePrep, mPipeNiv;
				NkDescSetHandle mLayoutPrep, mLayoutNiv;
				// les jeux tournent : quatre ecritures par image, trois images en vol au plus
				static constexpr int kJeux = 16;
				NkDescSetHandle mJeuxPrep[kJeux];
				NkDescSetHandle mJeuxNiv[kJeux];
				uint32 mCurseurPrep = 0, mCurseurNiv = 0;
				bool mEchecSignale = false;
				// (trr16) la passe a part : trois appels par image (marche, reconstruction, copie), trois images en vol
				::nkentseu::NkShaderHandle mShaderTrace, mShaderResolve;
				NkPipelineHandle mPipeTrace, mPipeResolve;
				NkDescSetHandle mLayoutPasse;
				NkDescSetHandle mJeuxPasse[kJeux];
				NkBufferHandle mUboPasse[kJeux];
				uint32 mCurseurPasse = 0;
				bool mEchecPasseSignale = false;
		};
	} // namespace renderer
} // namespace nkentseu
