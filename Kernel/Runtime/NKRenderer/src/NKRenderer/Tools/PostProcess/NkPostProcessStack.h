/**
 * @file NkPostProcessStack.h
 * @brief La pile des effets après le rendu (halo, occlusion ambiante en espace écran...), réglée par
 *        NkPostConfig et exécutée sur l'image HDR.
 * @details NKRenderer v4.0  (Tools/PostProcess/)
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKPOSTPROCESSSTACK_H__
#define __NKENTSEU_NKRENDERER_NKPOSTPROCESSSTACK_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkRendererConfig.h"
#include "NKRenderer/Core/NkRenderTarget.h" // Phase H.2 : bloom mipchain via NkRenderTarget
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKTime/NkChrono.h" // auto-exposure : dt d'adaptation mesure en interne

namespace nkentseu {
	namespace renderer {
		class NkTextureLibrary;
		class NkMeshSystem;
		class NkShaderLibrary;
		class NkResources;

		/// @brief La pile des post-traitements : occlusion, halo, anticrénelage et réduction des hautes lumières.
		class NkPostProcessStack {
			public:
				/// @brief Initialise la pile.
				/// @param d Périphérique.
				/// @param t Textures.
				/// @param m Maillages.
				/// @param sl Shaders.
				/// @param res Ressources.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *d, NkTextureLibrary *t, NkMeshSystem *m, NkShaderLibrary *sl, NkResources *res,
						  uint32 w, uint32 h);
				/// @brief Libère les ressources.
				void Shutdown();
				/// @brief Adapte les cibles à une nouvelle taille.
				/// @param w Largeur.
				/// @param h Hauteur.
				void OnResize(uint32 w, uint32 h);

				/// @brief Change la configuration.
				/// @param c Configuration.
				void SetConfig(const NkPostConfig &c) {
					mCfg = c;
				}

				/// @brief La configuration, modifiable.
				/// @return La configuration.
				NkPostConfig &GetConfig() {
					return mCfg;
				}

				/// @brief Applique les post-traitements à une image.
				/// @param cmd Liste de commandes.
				/// @param hdrIn Image à large plage lumineuse.
				/// @param depth Profondeur.
				/// @param velocity Vecteurs de mouvement.
				/// @return L'image traitée.
				NkTexHandle Execute(NkICommandBuffer *cmd, NkTexHandle hdrIn, NkTexHandle depth,
									NkTexHandle velocity = NkTexHandle::Null());

				/// @brief Variante consommant directement des handles RHI (utilise par
				/// NkRenderGraph qui stocke des NkTextureHandle dans ses transients).
				/// Ne wrappe pas dans NkTextureLibrary : le bind est fait direct
				/// via mDevice->BindTextureSampler dans DrawFullscreen.
				/// Phase H.2 : bloomTex optionnel, si valide, sample au binding=1
				/// du tonemap (= mip 0 du bloom upsample, vrai dual-Kawase).
				/// Si invalide, le shader ignore le bloom (texture noire = 0).
				void ExecuteRHI(NkICommandBuffer *cmd, NkTextureHandle hdrIn,
								NkTextureHandle bloomTex = NkTextureHandle{},
								NkTextureHandle ssaoTex = NkTextureHandle{});

				/// @brief Phase H.2 : sub-passes bloom multi-pass. Le RenderGraph
				/// (NkRendererImpl::BuildDefaultRenderGraph) appelle ces methodes
				/// dans une pass deja ouverte (color attachment = mip cible).
				/// Elles ne font QUE bind pipeline + descriptor + draw quad
				/// (pas de BeginRenderPass : c'est le RG qui s'en charge).
				///
				/// DrawBloomDown : extrait + downsample 2x (13-tap COD style).
				void DrawBloomDownPass(NkICommandBuffer *cmd, NkTextureHandle src, uint32 srcW, uint32 srcH,
									   float threshold);

				/// @brief DrawBloomUp : tent filter 3x3 + blend additif sur la mip courante.
				void DrawBloomUpPass(NkICommandBuffer *cmd, NkTextureHandle src, uint32 srcW, uint32 srcH,
									 float strength);

				/// @brief Phase H.3 / v1 2026-08-09 : la SSAO reconstruit des positions
				/// MONDE depuis la profondeur : il lui faut la caméra de la frame.
				/// invViewProj doit être la matrice RÉELLEMENT utilisée par le rendu
				/// (clipZ01 + jitter compris, cf. NkRender3D::GetRenderInvViewProj) :
				/// recalculée depuis la caméra, elle divergerait en silence.
				struct NkSSAOFrame {
						NkMat4f invViewProj; ///< Inverse de la matrice vue-projection.
						NkVec3f camPos; ///< Position de la caméra.
						float32 focalY = 1.f; ///< P11 du proj (1/tan(fovY/2) ; 1/orthoSize en ortho)
						NkVec3f camFwd; ///< Direction de la caméra.
						float32 aspect = 1.f; ///< Rapport largeur sur hauteur.
						bool ortho = false; ///< Vrai pour une projection orthographique.
				};

				/// @brief Phase H.3 : pass SSAO (depth-only). depthSrc = HDR depth
				/// transient. ssaoW/ssaoH = dimensions du RT cible (typique W/2).
				void DrawSSAOPass(NkICommandBuffer *cmd, NkTextureHandle depthSrc, uint32 ssaoW, uint32 ssaoH,
								  const NkSSAOFrame &frame);

				/// @brief Phase H.5b : blur cross-bilateral / gaussian apres GTAO pour
				/// denoise le noise du random rotation per-pixel.
				void DrawSSAOBlurPass(NkICommandBuffer *cmd, NkTextureHandle aoSrc, uint32 ssaoW, uint32 ssaoH);
				/// @brief (22/12/2026) le meme flou, avec la profondeur (binding 1) : sous l'ombre de contact
				/// (NkPostConfig::contact), un voisin ne compte que s'il est sur la meme surface que le centre
				/// (pp_ssaoblur.frag.nksl). depthSrc invalide, ou sans ombre de contact : le flou d'avant, au bit.
				void DrawSSAOBlurPass(NkICommandBuffer *cmd, NkTextureHandle aoSrc, NkTextureHandle depthSrc,
									  uint32 ssaoW, uint32 ssaoH);

				// ── Phase L : AUTO-EXPOSURE V1 (2026-07-30) ────────────────────────
				/// @brief Mesure la luminance moyenne logarithmique de hdrIn (256 echantillons
				/// ponderes vers le centre) dans une cible 1x1 persistante, avec
				/// adaptation temporelle (ping-pong de deux cibles 1x1 : on lit celle de
				/// la frame precedente, on ecrit l'autre). Le tonemap consomme ensuite
				/// GetAvgLumaTexRHI() au binding 4.
				///
				/// Cette methode gere SON PROPRE render pass (BeginRender/EndRender sur
				/// une cible hors-graph, comme la passe d'ombres) : la passe RenderGraph
				/// correspondante declare Reads(hdr) + SetAlwaysExecute(true) et ne
				/// declare aucun attachement.
				///
				/// dtSeconds <= 0 : le delta est mesure en interne (horloge propre).
				///
				/// bloomIn / bloomStrength : LA MESURE PORTE SUR CE QUI SERA AFFICHE.
				/// Elle ne voyait que la scene brute, jamais le halo : or c'est le
				/// tonemap qui compose scene + halo, et c'est ce halo que l'exposition
				/// amplifie ensuite. Face a une source eblouissante dans un decor
				/// sombre, la mesure s'OUVRAIT au lieu de se fermer (constate par
				/// Rihen, 14 aout : auto ON + bloom ON -> tache blanche geante).
				/// bloomIn invalide ou bloomStrength <= 0 : mesure de la scene seule.
				void RunAutoExposure(NkICommandBuffer *cmd, NkTextureHandle hdrIn, NkTextureHandle bloomIn,
									 float32 bloomStrength, float32 dtSeconds = -1.f);

				/// @brief Handle RHI de la cible 1x1 contenant la luminance adaptee la plus
				/// recente (celle ecrite par le dernier RunAutoExposure). Invalide si
				/// l'auto-exposure n'a pas encore tourne.
				NkTextureHandle GetAvgLumaTexRHI() const;

				/// @brief Vrai si l'auto-exposure doit tourner cette frame (config ou override
				/// d'environnement NK_AUTOEXP). Consulte par le RenderGraph.
				bool IsAutoExposureEnabled() const;

				// ── Phase L : TAA, Temporal Anti-Aliasing (2026-07-30) ────────────
				/// @brief Accumule les frames precedentes pour lisser les bords en escalier.
				/// Fonctionne de pair avec le jitter sub-pixel de la projection
				/// (NkRender3D::SetTAAJitterEnabled) : sans jitter, toutes les frames
				/// echantillonnent au meme endroit et le TAA n'apporte RIEN.
				///
				/// Opere sur le LDR tonemappe (en alternative au FXAA) : evite les
				/// fireflies HDR et la perte de precision d'un historique HDR.
				///
				/// ⚠️ CIBLES POSSEDEES PAR LE RENDERGRAPH (correctif 2026-07-30).
				/// L'historique ping-pong etait initialement possede ICI, et la passe
				/// ouvrait son propre render pass (modele de la passe d'ombres). Cette
				/// forme sortait NOIR : une passe SANS attachement declare ne fait pas
				/// transitionner en SHADER_READ le transient qu'elle lit (ici le LDR
				/// tonemappe) : `Reads(id)` seul ne suffit pas au RenderGraph. Desormais
				/// les deux cibles d'historique sont des ressources DU GRAPH (transients
				/// persistants) et la passe declare un vrai attachement : le graph pose
				/// donc toutes les barrieres. Corollaire : cette fonction ne fait QUE
				/// bind + push-constants + draw, le render pass est deja ouvert par le
				/// graph, et le pipeline est cree en lazy pour etre RP-compatible avec le
				/// framebuffer de la passe (meme pattern que EnsureDeferredLightPipeline).
				///
				/// reproj = prevViewProj * invViewProj(courante) : l'appelant la
				/// construit depuis NkRender3D::GetRenderViewProj/InvViewProj (les
				/// matrices REELLES du rendu, jitter et clip-Z compris) et conserve la
				/// viewProj de la frame precedente.
				///   ldrIn      : LDR tonemappe de cette frame (transient ToneLDR)
				///   histIn     : resultat TAA de la frame -1 (autre moitie du ping-pong)
				///   depth      : profondeur de la frame courante
				///   useHistory : faux a la premiere frame (aucun historique exploitable)
				///   rp         : render pass de la passe appelante (graph), pour le lazy
				void RunTAAInPass(NkICommandBuffer *cmd, NkTextureHandle ldrIn, NkTextureHandle histIn,
								  NkTextureHandle depth, const NkMat4f &reproj, bool useHistory, NkRenderPassHandle rp,
								  NkTextureHandle motion = NkTextureHandle{});

				/// @brief (25/11/2026) E1, L'AGRANDISSEMENT TEMPOREL (NK_AGRANDIR, NkTAAVersion.h) : la
				/// meme passe que RunTAAInPass, avec le nuanceur PP_TAAU. ldrIn, depth et motion sont a la taille
				/// CALCULEE (renderW x renderH), histIn et la cible a la taille affichee (OnResize) ; gigue = la gigue
				/// de l'image en NDC (NkRender3D::GetRenderJitter, [3][0] et [3][1]). EnsureTAAUShader se demande a la
				/// construction du graphe : faux = le nuanceur manque, et le graphe garde le TAA natif (le repli est
				/// ecrit au journal).
				bool EnsureTAAUShader();
				/// @brief Suréchantillonne avec accumulation temporelle dans la passe en cours.
				/// @param cmd Liste de commandes.
				/// @param ldrIn Image courante.
				/// @param histIn Image accumulée.
				/// @param depth Profondeur.
				/// @param reproj Matrice de reprojection.
				/// @param useHistory Vrai pour employer l'historique.
				/// @param rp Passe de rendu.
				/// @param motion Vecteurs de mouvement.
				/// @param renderW Largeur de rendu.
				/// @param renderH Hauteur de rendu.
				/// @param gigueNdcX Gigue en X.
				/// @param gigueNdcY Gigue en Y.
				void RunTAAUInPass(NkICommandBuffer *cmd, NkTextureHandle ldrIn, NkTextureHandle histIn,
								   NkTextureHandle depth, const NkMat4f &reproj, bool useHistory, NkRenderPassHandle rp,
								   NkTextureHandle motion, uint32 renderW, uint32 renderH, float32 gigueNdcX,
								   float32 gigueNdcY);

				/// @brief (12/11/2026) LA RESOLUTION DU MSAA, dans la passe « MSAA_Resolve » du graphe (couleur 1x +
				/// profondeur 1x attachees) : lit la couleur et la profondeur multi-echantillonnees de la passe
				/// Geometry, ecrit leur moyenne ponderee (couleur) et la plus proche (profondeur). Faux si rien n'a ete
				/// fait.
				bool RunResolveMSInPass(NkICommandBuffer *cmd, NkTextureHandle colorMS, NkTextureHandle depthMS,
										uint32 samples, NkRenderPassHandle rp);

				/// @brief Dit si l'anticrénelage temporel est actif.
				/// @return Vrai s'il l'est.
				bool IsTAAEnabled() const;
				/**
				 * @brief (02/12/2026) Le TAA du feuillage est-il demande pour cette image ? Le bit
				 * 8192 des variantes du TAA (NkPostConfig::taaVariantes, ou NK_TAA_VARIANTE qui l'emporte ;
				 * NkPostChoice.h). Vrai : NkRendererImpl range le masque du feuillage dans la cible du mouvement
				 * (RGBA16F, nuanceurs MotionMasque et MotionFeuillage) et RunTAAInPass prend le nuanceur PP_TAAF ; sous
				 * le masque seulement, la boite de variance s'elargit (NK_TAA_FEUILLAGE_GAMMA, 2,0 par defaut) et
				 * l'historique pese plus a faible vitesse (NK_TAA_FEUILLAGE_MELANGE, 0,95 par defaut). Faux (le defaut)
				 * : le TAA d'avant, au bit.
				 * @return Vrai si le TAA est actif et que le bit 8192 est pose.
				 */
				bool TAAFoliageMask() const;

				// ── LA SONDE DES VECTEURS DE MOUVEMENT ───────────────────────────
				/// @brief Encode la cible RG16F dans la cible courante : r = 0,5 + x*amp,
				/// g = 0,5 + y*amp, b = 0,5. Le canal bleu est un TEMOIN, pas une
				/// decoration : il vaut 128/255 partout et toujours, et s'il s'en
				/// ecarte c'est le chemin de LECTURE qui est en cause, pas le vecteur.
				/// Sans lui, un banc ne peut pas distinguer « le moteur ecrit un
				/// mauvais vecteur » de « je lis mal ».
				void RunMotionDebugInPass(NkICommandBuffer *cmd, NkTextureHandle motion, float32 amplification,
										  NkRenderPassHandle rp);
				/// @brief Calcule l'occlusion en espace écran.
				/// @param cmd Liste de commandes.
				/// @param depth Profondeur.
				/// @param normal Normales.
				/// @return La texture d'occlusion.
				NkTexHandle RunSSAO(NkICommandBuffer *cmd, NkTexHandle depth, NkTexHandle normal);
				/// @brief Calcule le halo.
				/// @param cmd Liste de commandes.
				/// @param hdr Image.
				/// @return La texture du halo.
				NkTexHandle RunBloom(NkICommandBuffer *cmd, NkTexHandle hdr);
				/// @brief Réduit les hautes lumières.
				/// @param cmd Liste de commandes.
				/// @param hdr Image.
				/// @return L'image réduite.
				NkTexHandle RunTonemap(NkICommandBuffer *cmd, NkTexHandle hdr);
				/// @brief Applique l'anticrénelage rapide.
				/// @param cmd Liste de commandes.
				/// @param ldr Image.
				/// @return L'image lissée.
				NkTexHandle RunFXAA(NkICommandBuffer *cmd, NkTexHandle ldr);

				/// @brief Vrai si au moins un effet est actif dans la config : utilise par
				/// BuildDefaultRenderGraph pour decider d'activer le path HDR transient.
				bool HasAnyEffect() const noexcept {
					return mCfg.ssao || mCfg.bloom || mCfg.toneMapping || mCfg.fxaa || mCfg.aces;
				}

				/// @brief Phase L FXAA wirage : intermediate LDR target pour split
				/// tonemap (→mToneTex) + FXAA (→swapchain).
				NkTexHandle GetToneTexHandle() const {
					return mToneTex;
				}

				/// @brief Dit si l'anticrénelage rapide est actif.
				/// @return Vrai s'il l'est.
				bool IsFXAAEnabled() const {
					return mCfg.fxaa;
				}

				/// @brief ExecuteFXAA : pass dediee FXAA, lit ldrIn (mToneTex), draw fullscreen
				/// sur le RT courant (swapchain). Appele par RenderGraph FXAA pass.
				void ExecuteFXAA(NkICommandBuffer *cmd, NkTextureHandle ldrIn);

				// ExecuteBlit : recopie 1:1 de src vers le RT courant (fullscreen
				// triangle, shader Blit). Utilise par la passe MirrorPresent :
				// quand la cible finale est redirigee (capture/enregistrement),
				// cette passe garde la FENETRE vivante en recopiant la cible vers
				// le swapchain. Cout : 1 draw plein-ecran.
				// ── LA DESTINATION D'UN BLIT, DECLAREE ET NON DEVINEE (17/09/2026) ──
				// Le signe de retournement d'un blit plein ecran depend de SA
				// DESTINATION, et de rien d'autre :
				//   NK_BlitCible_Ecran     la vraie swapchain -- il faut compenser son
				//                     inversion sur tout ce qui n'est pas OpenGL ;
				//   NK_BlitCible_Cible     une texture hors ecran (`SetFinalColorTarget`,
				//                     donc TOUT viseur d'editeur) -- il n'y a rien a
				//                     compenser, et compenser RETOURNE l'image.
				//
				// ⚠️ POURQUOI L'APPELANT DOIT LE DIRE, et pourquoi `ExecuteBlit` ne
				// peut pas le deviner : sa signature ne lui donne que la SOURCE. Sa
				// destination est celle du render pass ouvert par le graphe, auquel
				// il n'a aucun acces. L'information existe -- `mFinalColorOverride`
				// cote NkRendererImpl, et l'etat d'import de la ressource cote graphe
				// -- mais pas ici.
				//
				// Ce que ce parametre change : avant, chaque appelant choisissait une
				// FONCTION selon sa destination, donc il choisissait un SIGNE sans
				// savoir qu'il le faisait. Maintenant il declare une DESTINATION, et
				// la regle est appliquee au seul endroit qui la connait.
				/// @brief La destination d'une copie d'image.
				enum class NkBlitTarget {
					NK_BlitTarget_Screen, ///< L'écran.
					NK_BlitTarget_Target, ///< Une cible hors écran.
				};
				/// @brief Copie une image vers une destination.
				/// @param cmd Liste de commandes.
				/// @param src Image.
				/// @param target Destination.
				void ExecuteBlit(NkICommandBuffer *cmd, NkTextureHandle src,
								 NkBlitTarget target = NkBlitTarget::NK_BlitTarget_Screen);

				/// @brief Variante d'ExecuteBlit vers une cible OFF-SCREEN (framebuffer du
				/// graph) au lieu du swapchain : sert a recopier le resultat du TAA dans
				/// l'historique. Necessite son propre pipeline (RP-compatible avec le
				/// framebuffer transient) et son propre descriptor set, d'ou une methode
				/// distincte plutot qu'un parametre. rp = render pass de la passe
				/// appelante (cf. NkRenderGraph::GetPassRenderPass).
				void ExecuteBlitToRT(NkICommandBuffer *cmd, NkTextureHandle src, NkRenderPassHandle rp);
				/// @brief (25/11/2026) E1, LA NETTETE DE SORTIE (nuanceur PP_Nettete) : la presentation
				/// de TAA_Present (meme destination, meme orientation qu'ExecuteBlit) avec un lobe negatif adaptatif au
				/// contraste, force 0 a 1. Faux si son nuanceur ou son pipeline manque : l'appelant fait alors le Blit.
				bool RunSharpenInPass(NkICommandBuffer *cmd, NkTextureHandle src, NkBlitTarget target,
									  NkRenderPassHandle rp, float32 force);

				/// @brief (19/11/2026) LE MODE FILM (NkRenderFilm.h) : la moyenne cumulee des sous-images en
				/// lumiere LINEAIRE, avant tout ce qui lit la scene HDR. `copie` faux (FilmAccum) : sortie = moyenne +
				/// (courant - moyenne) x poids (poids 1 : la moyenne repart ; 0 : figee) ; vrai (FilmStore) : la sortie
				/// recopie `courant` (la moyenne gardee pour la sous-image suivante). Pipelines et jeux a eux (cibles
				/// RGBA32F).
				bool RunFilmInPass(NkICommandBuffer *cmd, NkTextureHandle current, NkTextureHandle mean,
								   float32 weights, NkRenderPassHandle rp, bool copy);

				/// @brief Phase L : upload une LUT 3D de color grading utilisateur.
				/// rgba = size^3 voxels RGBA8, voxel (i,j,k) a l'index
				/// ((k*size + j)*size + i)*4 (i=rouge, j=vert, k=bleu : meme
				/// layout que la LUT identite). size dans [2..64]. L'effet
				/// s'active via la config renderer : colorGrading=true +
				/// lutStrength>0 (SetPostConfig). Operation de setup (WaitIdle
				/// interne si recreation) : PAS un appel par-frame. Accessible
				/// par renderer->GetPostProcess()->SetColorGradingLUT(...).
				bool SetColorGradingLUT(const uint8 *rgba, uint32 size);

				/// @brief (02/12/2026) La table de l'ETALONNAGE DES COULEURS (NkColorGrading.h, NkGradingBake)
				/// en REELS : RGBA16F sur la carte (une table 8 bits indexee en lineaire perdait les ombres). Une
				/// operation de reglage, pas un appel par image (WaitIdle interne si la texture est recreee). Un appel
				/// a SetColorGradingLUT (8 bits) reprend ensuite la main, comme avant. L'effet suit la configuration :
				/// colorGrading vrai et lutStrength > 0.
				/// @param rgba size^3 x 4 reels, l'ordre de SetColorGradingLUT ; @param size 2 a 64.
				/// @param rootIndex vrai : la table est indexee par la RACINE CARREE de la couleur (pp_tonemap le lit
				/// au signe de p1.w) ; la cuisson doit le savoir (NkGradingBake, rootIndex).
				/// @return faux si la taille, les donnees, le peripherique ou la texture manquent (la table d'avant
				/// reste).
				bool SetColorGradingLUTFloats(const float32 *rgba, uint32 size, bool rootIndex);

				/// @brief L'encodage de la couleur que lit la table dans pp_tonemap, a donner a NkGradingBake :
				/// 1 (lineaire) si la chaine d'affichage est sRGB ou si NkPostConfig::gamma ne depasse pas 1,01 ; sinon
				/// NkPostConfig::gamma (la couleur y est encodee x^(1/gamma) avant la table).
				float32 ColorGammaLUT() const;

				/// @brief (15/12/2026, A1-bis) LE SEUL ENDROIT qui decide de l'encodage de sortie (p0.y de pp_tonemap).
				/// 1 : la chaine d'affichage est sRGB (la carte encode) ; kNkOutputGammaSrgb : la vraie courbe sRGB, la
				/// meme que le traceur (NK_SORTIE_SRGB=1, et seulement si NkPostConfig::gamma vaut 2,2, son defaut) ;
				/// sinon NkPostConfig::gamma, une puissance (le defaut : les images d'avant, au bit).
				float32 OutputGamma() const;

			private:
				NkIDevice *mDevice = nullptr;
				NkTextureLibrary *mTex = nullptr;
				NkMeshSystem *mMesh = nullptr;
				NkShaderLibrary *mShaderLib = nullptr;
				NkResources *mResources = nullptr;
				NkPostConfig mCfg;
				uint32 mW = 0, mH = 0;
				NkTexHandle mSSAOTex, mToneTex, mFinalTex;

				// Phase L : Color grading 3D LUT. Default = identity (no
				// grading). User upload via SetColorGradingLUT(data, size).
				NkTextureHandle mLUTTex;
				uint32 mLUTSize = 16;	// sync avec mCfg.lutSize
				bool mLUTFloats = false; // la texture est RGBA16F (SetColorGradingLUTFloats), sinon RGBA8
				bool mRootLUT = false;	// la table est indexee par la racine carree (p1.w < 0 pour pp_tonemap)

				// Phase H.2 : bloom mipchain via NkRenderTarget (6 niveaux,
				// W/2..W/64, RGBA16F sans depth). Chaque mip a son render pass
				// pour permettre BeginRender/EndRender pendant RunBloom.
				static constexpr int kBloomMips = 6;
				NkRenderTarget mBloomRT[kBloomMips];

				// Phase H.3 : RT R8_UNORM pour le SSAO (W/2 x H/2). Sert de
				// template de render pass pour mPipeSSAO (compatible avec le
				// transient ssaoTex du RG).
				NkRenderTarget mSSAORT;

				// ── Auto-exposure V1 : ping-pong 1x1 (RGBA16F) ────────────────────
				// Deux cibles PERSISTANTES (jamais recreees a l'OnResize : la valeur
				// adaptee doit survivre a un redimensionnement, sinon l'image
				// clignoterait). mLumaWrite = index ecrit par le dernier
				// RunAutoExposure ; l'autre contient l'etat de la frame precedente.
				NkRenderTarget mLumaRT[2];
				int mLumaWrite = -1; // -1 = jamais execute

				// ── RELEVE DE L'EXPOSITION RESOLUE (anneau, 2026-08-15) ───────────
				// Le panneau doit AFFICHER la valeur effective, et le bright pass
				// doit ancrer son seuil sur le blanc affiche : les deux ont besoin
				// de l'exposition REELLE, qui n'existe que sur le GPU quand
				// l'auto-exposition est active.
				//
				// ANNEAU, pas lecture directe : `MapBuffer` est BLOQUANT (Map sans
				// D3D11_MAP_FLAG_DO_NOT_WAIT) et `mPendingReadbacks` du RHI n'est
				// PAS un anneau -- ce report existe parce qu'un contexte differe
				// DX11 ne peut pas copier en ligne, pas pour liberer l'appelant.
				// On copie donc dans la case du curseur et on lit celle ecrite il y
				// a deux frames, qui est certainement prete : aucune attente.
				// Cf. Kernel/Runtime/NKRHI/ROADMAP.md (le couplage DO_NOT_WAIT).
				//
				// LE RETARD NE PEUT PAS NUIRE, ET C'EST CHIFFRE : 2 frames a 60 ips
				// = 33 ms, contre une constante d'adaptation de ~500 ms
				// (autoExposureSpeed = 2/s). Le releve est 15x plus rapide que la
				// grandeur qu'il suit.
				static constexpr int kLumaReadRing = 3;
				NkBufferHandle mLumaReadBuf[kLumaReadRing];
				int mLumaReadCursor = 0;
				int mLumaReadFilled = 0; // cases ayant deja recu une copie
				// Creation impossible sur cette machine -> on ARRETE d'essayer.
				// Reessayer chaque frame inondait le journal et masquait la cause.
				bool mLumaReadDisabled = false;

				// TROIS ETATS, parce qu'un defaut a 1,0 RESSEMBLERAIT A UNE MESURE.
				// La copie DX11 echoue en silence (garde MSAA : `return` muet), et
				// un nombre plausible affiche indefiniment ne se remarque jamais.
				//   mResolvedValid == false -> AUCUN releve : afficher «, »
				//   mResolvedValid == true  -> la valeur fait foi
				//   mResolvedStaleFrames > seuil -> derniere valeur, PERIMEE
				float32 mResolvedExposure = 1.f; // jamais 0 : un seuil ancre dessus
												 // partirait a l'infini
				bool mResolvedValid = false;
				int mResolvedStaleFrames = 0;

				// Alimente l'anneau. APPELE UNIQUEMENT SOUS AUTO ACTIVE : son seul
				// appelant est RunAutoExposure, qui retourne avant si l'auto est
				// eteinte. Le cas manuel est traite par ResolvedExposure().
				void PumpExposureReadback(NkICommandBuffer *cmd);

			public:
				/// @brief Exposition reellement appliquee a la derniere frame mesuree.
				/// HORS AUTO : rend toujours true, avec l'exposition de la config
				/// -- le CPU la connait, il n'y a rien a attendre ni a perimer.
				/// SOUS AUTO : false tant qu'aucun releve n'est arrive -- l'appelant
				/// doit alors afficher « : » et NON une valeur par defaut.
				/// `stale` : la valeur est la derniere connue, mais les releves ont
				/// cesse d'arriver.
				bool ResolvedExposure(float32 *out, bool *stale) const;

				/// @brief (18/11/2026) EXPOSITION LOCALE, Unreal 5 « Local Exposure » en petit : une grille
				/// de log2 L (~W/32 x H/32, ecrite dans la passe AutoExposure) et, au rendu des tons, une base
				/// bilaterale comprimee au-dela d'un genou (variante PP_TonemapLE). `hautes` / `ombres` : contraste des
				/// hautes lumieres / des ombres (1 = rien) ; `hautes` <= 0 : eteinte, le rendu des tons d'origine AU
				/// BIT.
				/// Exige l'auto-exposition (sans elle, eteinte). Critere : Tests\temps_reel_realiste\listes\
				/// critere_x_exposition_locale.txt.
				void SetExpositionLocale(float32 hautes, float32 shadows);

				/// @brief (18/11/2026) LA FORCE de l'exposition locale, le reglage d'usage. 0 : eteinte
				/// (le rendu des tons d'origine au bit) ; 1 : le reglage plein (contraste des hautes lumieres
				/// kLocalExpoFullHighlights, des ombres kLocalExpoFullShadows) ; entre les deux, le contraste glisse
				/// lineairement : la compression (en EV, au-dela du genou) est proportionnelle a la force. Elle agit
				/// sur toutes les hautes lumieres, la baie ET la tache de soleil (comme Unreal 5). Defaut :
				/// kLocalExpoDefaultStrength (plan RENDU_TEMPS_REEL_PLAN_17-11.md §12).
				static constexpr float32 kLocalExpoFullHighlights = 0.15f;
				/// @brief Part des ombres relevées par l'exposition locale à pleine force.
				static constexpr float32 kLocalExpoFullShadows = 0.85f;
				/// @brief 0,5 (serie_y2) : la tache garde son eclat (L* 94,6, traceur 95,9) ; la baie b* -1,8 (traceur
				///        -1,4)
				static constexpr float32 kLocalExpoDefaultStrength = 0.5f;
				/// @brief Convertit une force d'exposition locale en réglages des hautes lumières et des ombres.
				/// @param force Force.
				/// @param hautes Reçoit le réglage des hautes lumières.
				/// @param shadows Reçoit celui des ombres.
				static void LocalExposureFromStrength(float32 force, float32 *hautes, float32 *shadows);
				/// @brief Fixe la force de l'exposition locale.
				/// @param force Force.
				void SetExpositionLocaleForce(float32 force);

			private:
				// l'exposition locale : creation paresseuse (premier usage), grille recreee si la taille change
				bool EnsureExpositionLocale();
				void RunLocalGrid(NkICommandBuffer *cmd, NkTextureHandle hdrIn);
				float32 mExpoLocHautes = 0.f;
				float32 mLocalExposureShadows = 1.f;
				bool mExpoLocEssayee = false;	   // creation tentee (une fois)
				bool mLocalExposureGridWritten = false; // la grille a ete ecrite au moins une fois
				uint32 mExpoLocW = 0, mExpoLocH = 0;
				NkRenderTarget mExpoLocRT;
				::nkentseu::NkShaderHandle mShaderExpoLoc, mShaderToneLE;
				NkPipelineHandle mPipeExpoLoc, mPipeToneLE;
				NkDescSetHandle mToneLELayout, mToneLESet;
				static constexpr int kExpoLocDescSets = 6;
				NkDescSetHandle mExpoLocSets[kExpoLocDescSets];
				int mExpoLocSetCursor = 0;

				// ── TAA ───────────────────────────────────────────────────────────
				// Les deux cibles d'historique ping-pong appartiennent au RenderGraph
				// (transients persistants declares par BuildDefaultRenderGraph), pas a
				// cette classe : c'est ce qui permet au graph de poser les barrieres
				// (cf. RunTAAInPass). Le pipeline est cree en lazy pour etre
				// RP-compatible avec le framebuffer de la passe du graph.
				bool EnsureTAAPipeline(NkRenderPassHandle rp);
				NkPipelineHandle mPipeTAA;
				::nkentseu::NkShaderHandle mShaderTAA;
				// (02/12/2026) LE TAA DU FEUILLAGE (TAAFoliageMask) : le nuanceur PP_TAAF (charge a la premiere
				// demande, jamais sans le bit 8192) et son pipeline (lazy, la disposition et les 112 octets de PP_TAA)
				bool EnsureTAAFPipeline(NkRenderPassHandle rp);
				NkPipelineHandle mPipeTAAF;
				::nkentseu::NkShaderHandle mShaderTAAF;
				bool mShaderTAAFEssaye = false;
				// (25/11/2026) E1 : le nuanceur PP_TAAU (charge a la premiere demande, jamais sans NK_AGRANDIR)
				// et son pipeline (lazy, comme celui du TAA). Les jeux de descripteurs sont ceux du TAA (meme
				// disposition : quatre echantillonneurs) : les deux passes ne tournent jamais dans la meme image.
				bool EnsureTAAUPipeline(NkRenderPassHandle rp);
				NkPipelineHandle mPipeTAAU;
				::nkentseu::NkShaderHandle mShaderTAAU;
				bool mShaderTAAUEssaye = false;
				// la nettete de sortie de E1 (PP_Nettete), chargee a la premiere demande
				NkPipelineHandle mSharpenPipeline;
				::nkentseu::NkShaderHandle mSharpenShader;
				bool mSharpenShaderTried = false;
				// ── Sonde de lecture des vecteurs de mouvement (17/09/2026) ──────
				// Un seul sampler : la cible RG16F. Elle existe parce que le chemin
				// de relecture eprouve du moteur est RGBA8 et qu'un banc ne peut donc
				// pas lire RG16F -- et un produit que personne ne peut lire ne se
				// prouve pas. Inerte sans NK_MOTION_DEBUG.
				NkDescSetHandle mMotionDbgLayout;
				static constexpr int kMotionDbgDescSets = 4;
				NkDescSetHandle mMotionDbgSets[kMotionDbgDescSets];
				int mMotionDbgSetCursor = 0;
				::nkentseu::NkShaderHandle mShaderMotionDbg;
				NkPipelineHandle mPipeMotionDbg;

				// ── (12/11/2026) LA RESOLUTION DU MSAA (PP_ResolveMS) : 2 echantillonneurs multi-echantillonnes
				// (couleur HDR, profondeur), une passe du graphe qui ecrit la couleur ET la profondeur a 1x ──
				NkDescSetHandle mResolveMSLayout;
				static constexpr int kResolveMSDescSets = 4;
				NkDescSetHandle mResolveMSSets[kResolveMSDescSets];
				int mResolveMSSetCursor = 0;
				::nkentseu::NkShaderHandle mShaderResolveMS;
				NkPipelineHandle mPipeResolveMS;
				NkRenderPassHandle mPipeResolveMSRP;

				NkDescSetHandle mTAALayout; // 3 samplers : courant + historique + depth
				static constexpr int kTAADescSets = 6;
				NkDescSetHandle mTAASets[kTAADescSets];
				int mTAASetCursor = 0;
				// (22/12/2026) le flou de la SSAO : 2 samplers (l'occlusion + la profondeur)
				NkDescSetHandle mSSAOBlurLayout;
				static constexpr int kSSAOBlurDescSets = 6;
				NkDescSetHandle mSSAOBlurSets[kSSAOBlurDescSets];
				int mSSAOBlurSetCursor = 0;
				NkPipelineHandle mPipeAutoExp;
				::nkentseu::NkShaderHandle mShaderAutoExp;
				// Layout 2 samplers (uHDR + uPrevLuma) : distinct de mInputTexLayout.
				NkDescSetHandle mAutoExpLayout;
				// Pool : 2 cibles x 3 frames en vol. Updater un set encore utilise par
				// un draw en vol est un UB Vulkan (meme raison que le pool bloom).
				static constexpr int kAutoExpDescSets = 6;
				NkDescSetHandle mAutoExpSets[kAutoExpDescSets];
				int mAutoExpSetCursor = 0;
				// Horloge propre : le dt de l'adaptation ne doit dependre d'aucun
				// appelant (le renderer n'expose pas de delta de frame).
				NkChrono mAutoExpClock;
				bool mAutoExpClockStarted = false;

				NkPipelineHandle mPipeSSAO, mPipeTone, mPipeFXAA;
				// Phase H.5b : blur post-GTAO pour denoise.
				NkPipelineHandle mPipeSSAOBlur;
				// Phase H.2 : pipelines bloom multi-pass (downsample + upsample).
				NkPipelineHandle mPipeBloomDown;
				NkPipelineHandle mPipeBloomUp;

				// Shaders RHI (handle revoyes par NkShaderLibrary)
				::nkentseu::NkShaderHandle mShaderTone;
				::nkentseu::NkShaderHandle mShaderBloomDown;
				::nkentseu::NkShaderHandle mShaderBloomUp;
				::nkentseu::NkShaderHandle mShaderSSAO;
				::nkentseu::NkShaderHandle mShaderSSAOBlur;
				::nkentseu::NkShaderHandle mShaderFXAA; // Phase L : FXAA 3.11-style
				::nkentseu::NkShaderHandle mShaderBlit; // MirrorPresent : recopie 1:1
				NkPipelineHandle mPipeBlit;				// pipeline du blit (interface PP_FXAA)

				// Descriptor set layout (1 sampler) + set alloue, refresh par Run*.
				// Utilise par ssao, fxaa, et l'ancien tonemap mono-input.
				NkDescSetHandle mInputTexLayout;
				NkDescSetHandle mInputTexSet;
				// Set DEDIE au blit MirrorPresent : NE PAS reutiliser mInputTexSet
				// (les backends a execution differee : GL, appliquent les writes de
				// descriptor au Submit : un set partage serait ecrase par le dernier
				// bind et FXAA lirait la cible du blit -> feedback loop, image noire).
				NkDescSetHandle mBlitTexSet;
				// Set + pipeline DEDIES a la copie vers une cible OFF-SCREEN (passe
				// TAA_Store). Distincts de mBlitTexSet pour la meme raison que ci-dessus
				// (deux blits dans la MEME frame : ecran + historique), et pipeline
				// distinct car il doit etre RP-compatible avec un framebuffer transient
				// et non avec le swapchain.
				NkDescSetHandle mBlitRTSet;
				NkPipelineHandle mPipeBlitRT;
				// (19/11/2026) le mode film (RunFilmInPass)
				::nkentseu::NkShaderHandle mShaderFilm;
				NkPipelineHandle mPipeFilm, mPipeFilmCopy;
				NkDescSetHandle mFilmLayout;
				static constexpr int kFilmDescSets = 8;
				NkDescSetHandle mFilmSets[kFilmDescSets];
				int mFilmSetCursor = 0;

				// Phase H.2 : pool de descriptor sets pour les sub-passes bloom.
				// Vulkan interdit d'updater un descriptor set pendant qu'un draw
				// precedent l'utilise (UB). Chaque sub-pass bloom (6 down + 5 up
				// = 11 max par frame) doit avoir son propre set. Avec triple-
				// buffering (3 frames in flight) il faut 11*3 = 33 sets pour
				// que le set qu'on reutilise apres modulo soit hors-usage GPU.
				static constexpr int kBloomDescSets = 33;
				NkDescSetHandle mBloomSets[kBloomDescSets];
				int mBloomSetCursor = 0; // monotonic, modulo en runtime

				// Phase H.2 : descriptor set dedie au tonemap qui binde 2
				// textures simultanees (uHDR=0, uBloom=1). Layout separe car
				// les autres passes n'utilisent qu'un seul sampler.
				NkDescSetHandle mToneLayout;
				NkDescSetHandle mToneSet;

				NkMeshHandle mQuad;

				void CreateTextures();
				void DrawFullscreen(NkICommandBuffer *cmd, NkPipelineHandle pipe, NkTexHandle src,
									const void *pushConst, uint32 pcSize);

				// Phase H.2 : draw fullscreen vers la mip courante d'un
				// mBloomRT[targetIdx], en samplant mBloomRT[srcIdx] (ou hdr
				// pour le premier downsample). BeginRender / EndRender autour.
				void BloomPass(NkICommandBuffer *cmd, NkPipelineHandle pipe, NkTextureHandle src, int targetIdx,
							   const void *pushConst, uint32 pcSize);
		};

		/// @brief (23/11/2026) LA VIGNETTE DU TRACEUR dans le rendu des tons (pp_tonemap, sans l'exposition
		/// locale) : la loi de NkFinitionImage (1 - v + v cos^4 de l'angle a l'axe, sur la lumiere lineaire avant
		/// ACES), la dose v etant NkPostConfig::vignetteIntens. `tanHalfV` : tangente du demi-champ vertical, `aspect`
		/// : largeur / hauteur. tanHalfV <= 0 : la vignette d'avant (1 - |uv|^2 k apres ACES). Globale : une
		/// application, une loi.
		void NkTracerPostVignette(float32 tanHalfV, float32 aspect);
		/// @brief (23/11/2026) LA FINITION DU TRACEUR entiere (NkFinitionImage) : la vignette ci-dessus PUIS
		/// l'etalonnage -- contraste (log autour de 0,18), saturation (NkPostConfig::saturation), chaleur (rouge x (1 +
		/// 0,1 c), bleu x (1 - 0,1 c))
		/// -- sur la lumiere lineaire exposee, avant ACES ; la saturation d'apres ACES ne s'applique plus. tanHalfV <=
		/// 0 : la finition d'avant. NkTracerPostVignette(t, a) vaut NkTracerPostFinish(t, 1, 0).
		void NkTracerPostFinish(float32 tanHalfV, float32 contraste, float32 chaleur);
		/// @brief (01/01/2027) LA BALANCE DES BLANCS AVANT LA COURBE DE TONS : trois gains linéaires sur la couleur
		/// exposée, là où le traceur pose les siens (un blanc brûlé reste blanc, ce que la table de l'étalonnage, lue
		/// après la courbe, ne sait pas faire). Globale, comme la finition du traceur.
		/// @param gains rouge, vert, bleu ; nul ou (1, 1, 1) : éteinte, l'image d'avant au bit ; un gain <= 0 vaut 1.
		void NkPostWhiteBalance(const float32 *gains);
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKPOSTPROCESSSTACK_H__
