/**
 * @file NkPostProcessPasses.cpp
 * @brief NkPostProcessStack : enchaînement des passes, tonemap, FXAA, recopies, film et étalonnage.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkPostProcessStack.h"
#include "NKCore/Text/NkSnprintf.h"
#include <cstdlib>
#include <cstdio>
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h" // NkOffscreenStoredIsBottomUp : la regle de stockage
#include "NKRenderer/Tools/PostProcess/NkTAAVersion.h"	  // (17/11/2026) TAA v2 / v1 (NK_TAA_V1)
#include "NKPlatform/NkEnv.h" // (24/12/2026) NK_FUITE_REDIM, la contre-epreuve de la liberation au redimensionnement
#include "NKRenderer/Tools/PostProcess/NkReadReal.h"   // (02/12/2026) RunTAAUInPass sans atof ni atoi
#include "NKRenderer/Tools/PostProcess/NkPostChoice.h" // (02/12/2026) D1 et D2 : configuration contre variable
#include "NKMemory/NkUtils.h" // (02/12/2026) memory::NkMemCopy (RunTAAUInPass, sans memcpy)
#include "NKRenderer/Tools/PostProcess/NkColorGrading.h"		// (15/12/2026, A1-bis) kNkOutputGammaSrgb
#include "NKRenderer/Tools/PostProcess/NkRenderFilm.h"		// (19/11/2026) l'exposition automatique du mode film
#include "NKRenderer/Tools/PathTracer/NkIrradianceProbes.h" // NkSdToHalf : la table de l'etalonnage en RGBA16F
#include "NKPlatform/NkEnv.h"

#include "NKLogger/NkLog.h"

namespace nkentseu {
	namespace renderer {

		// (23/11/2026) LA FINITION DU TRACEUR (NkTracerPostFinish, voir l'en-tete) : 0 = celle d'avant.
		// p3.w (pp_tonemap) : contraste + 10 x round((chaleur + 1) x 100) ; l'aspect, le nuanceur le lit dans la taille
		// de uHDR.
		namespace {
			float32 gTracerVignetteTan = 0.f, gTracerFinishPacket = 1000.f + 1.f; // chaleur 0, contraste 1

			float32 TracerVignetteTan() {
				return gTracerVignetteTan > 0.f ? gTracerVignetteTan : 0.f;
			}

			float32 TracerFinishPacket() {
				return gTracerVignetteTan > 0.f ? gTracerFinishPacket : 0.f;
			}

			// (01/01/2027) La balance des blancs avant la courbe de tons (NkPostWhiteBalance) : inerte par défaut.
			float32 gWhiteBalance[3] = {1.f, 1.f, 1.f};
			bool gWhiteBalanceOn = false;

			/// @brief Le drapeau de la balance, ajouté à la force de la table (p1.y) : 10 quand les gains agissent.
			float32 WhiteBalanceFlag() {
				return gWhiteBalanceOn ? 10.f : 0.f;
			}
		} // namespace

		void NkPostWhiteBalance(const float32 *gains) {
			gWhiteBalanceOn = false;
			for (int32 k = 0; k < 3; ++k) {
				const float32 g = (gains && gains[k] > 0.f) ? gains[k] : 1.f;
				gWhiteBalance[k] = g;
				if (g != 1.f)
					gWhiteBalanceOn = true;
			}
		}

		void NkTracerPostFinish(float32 tanHalfV, float32 contraste, float32 chaleur) {
			gTracerVignetteTan = tanHalfV;
			const float32 c = contraste < 0.1f ? 0.1f : (contraste > 9.9f ? 9.9f : contraste);
			const float32 h = chaleur < -1.f ? -1.f : (chaleur > 8.f ? 8.f : chaleur);
			gTracerFinishPacket = 10.f * (float32)(int32)((h + 1.f) * 100.f + 0.5f) + c;
		}

		void NkTracerPostVignette(float32 tanHalfV, float32 aspect) {
			(void)aspect; // (23/11) lu par le nuanceur dans la taille de uHDR
			NkTracerPostFinish(tanHalfV, 1.f, 0.f);
		}

		// Défini avec l'auto-exposition (NkPostProcessExposure.cpp), utilisé ici par ExecuteRHI.
		float32 NkAutoExpStrength(float32 fromConfig);

		NkTexHandle NkPostProcessStack::Execute(NkICommandBuffer *cmd, NkTexHandle hdrIn, NkTexHandle depth,
												NkTexHandle velocity) {
			(void)velocity;
			NkTexHandle cur = hdrIn;
			if (mCfg.ssao)
				cur = RunSSAO(cmd, depth, NkTexHandle::Null());
			if (mCfg.bloom)
				cur = RunBloom(cmd, cur);
			if (mCfg.toneMapping)
				cur = RunTonemap(cmd, cur);
			if (mCfg.fxaa)
				cur = RunFXAA(cmd, cur);
			return cur;
		}

		// ── Helper : draw fullscreen quad sampling 'src' into current target ─────
		void NkPostProcessStack::DrawFullscreen(NkICommandBuffer *cmd, NkPipelineHandle pipe, NkTexHandle src,
												const void *pushConst, uint32 pcSize) {
			if (!cmd || !pipe.IsValid() || !mMesh)
				return;
			cmd->BindGraphicsPipeline(pipe);

			// Bind l'input texture au descriptor set (binding 0). On utilise le
			// sampler linear-clamp de NkResources (typique pour les passes PP).
			if (mInputTexSet.IsValid() && src.IsValid() && mTex && mResources) {
				NkTextureHandle rhi = mTex->GetRHIHandle(src);
				NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				if (rhi.IsValid() && samp.IsValid()) {
					mDevice->BindTextureSampler(mInputTexSet, 0, rhi, samp);
					cmd->BindDescriptorSet(mInputTexSet, 0);
				}
			}

			if (pushConst && pcSize > 0) {
				// PP shaders : VS ET FS lisent le push constant (VS lit yFlipUV,
				// FS lit exposure/gamma/etc). Le pipeline declare la range avec
				// NK_SLStage_All_Graphics (cf. AddPushConstant lors de CreateGraphicsPipeline).
				// Le push DOIT matcher exactement le stageFlags de la range sinon
				// VUID-vkCmdPushConstants-offset-01796 (push stages doit inclure
				// toutes les stages de la range overlappante).
				cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, pcSize, pushConst);
			}
			// Fullscreen triangle : 3 verts sans VBO.
			cmd->Draw(3, 1, 0, 0);
		}

		NkTexHandle NkPostProcessStack::RunSSAO(NkICommandBuffer *cmd, NkTexHandle depth, NkTexHandle normal) {
			struct PC {
					float invResW, invResH, radius, bias;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			pc.radius = mCfg.ssaoRadius;
			pc.bias = mCfg.ssaoBias;
			DrawFullscreen(cmd, mPipeSSAO, depth, &pc, sizeof(pc));
			(void)normal;
			return mSSAOTex;
		}

		NkTexHandle NkPostProcessStack::RunBloom(NkICommandBuffer *cmd, NkTexHandle hdr) {
			// Phase H.2 : RunBloom() legacy n'est plus le path actif. Le bloom
			// multi-pass est maintenant orchestre par NkRendererImpl::BuildDefault-
			// RenderGraph qui ajoute les passes Bloom_Down[0..4] + Bloom_Up[0..4]
			// au RG avec transients RGBA16F, puis appelle DrawBloomDownPass /
			// DrawBloomUpPass dans chaque pass.
			// Cette methode reste pour compat avec Execute() (legacy non-RG path).
			(void)cmd;
			(void)hdr;
			return NkTexHandle::Null();
		}

		// (02/12/2026) |p1.z| du rendu des tons : 1 + grain + 4 x round(100 x nettete) (grain et nettete bornes
		// a [0, 1] ; NkPostConfig::filmGrain, filmGrainStr, nettete). 1 : ni l'un ni l'autre, la valeur d'avant. Le
		// nuanceur relit q = floor((|p1.z| - 1) / 4), puis grain = |p1.z| - 1 - 4 q (le grain < 4 ne deborde jamais sur
		// q).
		static float32 NkGrainSharpenPack(const NkPostConfig &c) {
			float32 g = c.filmGrain ? c.filmGrainStr : 0.f;
			g = g > 0.f ? (g < 1.f ? g : 1.f) : 0.f;
			float32 n = c.sharpness > 0.f ? (c.sharpness < 1.f ? c.sharpness : 1.f) : 0.f;
			// (02/12/2026) LA CONTRE-EPREUVE DU BANC DU GRAIN ET DE LA NETTETE (grain_nettete.py, serie_g27) :
			// NK_GRAIN_NETTETE_MUTATION=1 envoie la MOITIE de chaque force au nuanceur ; le banc, qui attend la force
			// demandee, doit alors tomber ROUGE. Absente : rien ne change (la valeur demandee, bornee).
			static const bool sMutation = env::GetEnvVar("NK_GRAIN_NETTETE_MUTATION") != nullptr;
			if (sMutation) {
				g *= 0.5f;
				n *= 0.5f;
			}
			const float32 q = (float32)(int32)(n * 100.f + 0.5f);
			return 1.f + g + 4.f * q;
		}

		NkTexHandle NkPostProcessStack::RunTonemap(NkICommandBuffer *cmd, NkTexHandle hdr) {
			// PC[0]=(exposure,gamma,vignette,sat) PC[1]=(bloomStr,bloomThr,invW,invH)
			struct PC {
					float exposure, gamma, vignetteIntensity, saturation;
					float bloomStr, bloomThr, invW, invH;
			} pc;

			pc.exposure = mCfg.exposure;
			// Gamma basé sur le format swapchain (sRGB→1.0, UNORM→manuel), cf. ExecuteRHI.
			pc.gamma = OutputGamma(); // (15/12/2026) avant : 1 si la chaine est sRGB, sinon mCfg.gamma
			pc.vignetteIntensity = mCfg.vignette ? mCfg.vignetteIntensity : 0.0f;
			pc.saturation = mCfg.colorGrading ? mCfg.saturation : 1.0f;
			pc.bloomStr = mCfg.bloom ? mCfg.bloomStrength : 0.0f;
			pc.bloomThr = mCfg.bloom ? mCfg.bloomThreshold : 1.0f;
			pc.invW = mW > 0 ? 1.0f / (float)mW : 0.f;
			pc.invH = mH > 0 ? 1.0f / (float)mH : 0.f;
			DrawFullscreen(cmd, mPipeTone, hdr, &pc, sizeof(pc));
			return mToneTex;
		}

		void NkPostProcessStack::ExecuteRHI(NkICommandBuffer *cmd, NkTextureHandle hdrIn, NkTextureHandle bloomTex,
											NkTextureHandle ssaoTex) {
			if (!cmd || !mPipeTone.IsValid() || !mToneSet.IsValid() || !hdrIn.IsValid())
				return;

			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;

			// (18/11/2026) L'EXPOSITION LOCALE prend la variante PP_TonemapLE (son jeu a une liaison de plus, la
			// grille) seulement si elle est demandee, prete, et la grille ecrite par la passe AutoExposure ; sinon le
			// chemin d'origine, inchange (contre-epreuve au bit).
			const bool expoLoc = mExpoLocHautes > 0.f && mLocalExposureGridWritten && mPipeToneLE.IsValid() &&
								 mToneLESet.IsValid() && mExpoLocRT.IsValid() && mLumaWrite >= 0;
			const NkDescSetHandle toneSet = expoLoc ? mToneLESet : mToneSet;
			if (expoLoc)
				mDevice->BindTextureSampler(toneSet, 5, mTex->GetRHIHandle(mExpoLocRT.GetColorHandle()), samp);
			// Phase H.2/H.3 : bind 3 textures au tonemap (uHDR=0 + uBloom=1 + uSSAO=2)
			mDevice->BindTextureSampler(toneSet, 0, hdrIn, samp);
			if (bloomTex.IsValid()) {
				mDevice->BindTextureSampler(toneSet, 1, bloomTex, samp);
			} else {
				// Fallback : pas de bloom, bind l'HDR au binding=1 (shader avec
				// bloomStrength=0 ignore le sample).
				mDevice->BindTextureSampler(toneSet, 1, hdrIn, samp);
			}
			if (ssaoTex.IsValid()) {
				mDevice->BindTextureSampler(toneSet, 2, ssaoTex, samp);
			} else {
				// Fallback : pas de SSAO, BLANC 1x1, PAS l'HDR. Le shader
				// multiplie INCONDITIONNELLEMENT par le canal rouge de ce
				// binding (`hdr *= ao`) : avec l'HDR en repli, l'image etait
				// multipliee par elle-meme : SSAO coupee ASSOMBRISSAIT quand
				// meme, et le bouton Actif du panneau semblait sans effet
				// (constate par Rihen le 9 aout). Blanc = 1.0 = vraie identite.
				NkTextureHandle white = mResources ? mResources->GetWhiteTex() : NkTextureHandle{};
				mDevice->BindTextureSampler(toneSet, 2, white.IsValid() ? white : hdrIn, samp);
			}
			// Phase L : bind le LUT 3D (sampler3D au binding=3). Si pas alloue ou
			// strength=0 le shader skip. Fallback : bind l'HDR pour eviter undefined.
			if (mLUTTex.IsValid()) {
				mDevice->BindTextureSampler(toneSet, 3, mLUTTex, samp);
			} else {
				mDevice->BindTextureSampler(toneSet, 3, hdrIn, samp);
			}
			// Auto-exposure V1 : cible 1x1 de luminance moyenne au binding 4. Si la
			// passe n'a pas tourne (auto-exposure off), on binde le HDR : le shader
			// ignore ce slot des que autoExpStrength vaut 0.
			{
				NkTextureHandle lumaTex = GetAvgLumaTexRHI();
				mDevice->BindTextureSampler(toneSet, 4, lumaTex.IsValid() ? lumaTex : hdrIn, samp);
			}
			cmd->BindGraphicsPipeline(expoLoc ? mPipeToneLE : mPipeTone);
			cmd->BindDescriptorSet(toneSet, 0);

			// Layout PC : 32 bytes
			//   PC[0] = (exposure, gamma, vignetteIntensity, saturation)
			//   PC[1] = (bloomStrength, lutStrength, yFlipUV, lutSize)
			// Phase L : lutStrength remplace bloomThreshold (inutilise apres le 1er
			// downsample). lutSize en p1.w pour le bias texel correct cote shader.
			// Gamma : si le swapchain encode déjà le sRGB (gamma auto à la présentation),
			// pc.gamma=1.0 ; sinon (UNORM) on applique le gamma manuel. Basé sur le FORMAT
			// swapchain (réglage global NkSwapchainFormat), PAS sur le backend : sinon VK en
			// UNORM resterait trop sombre (pas de gamma) vs GL.
			// const bool swapchainSrgb = mDevice && mDevice->IsSwapchainSrgb(); // (15/12/2026) dans OutputGamma()
			// Garde-fou HDR (cf. NkPostConfig::hdrSafetyClamp). Override runtime via
			// NK_HDR_CLAMP (valeur en float ; "0" ou negatif = desactive). Lu une fois.
			float32 hdrClamp = mCfg.hdrSafetyClamp;
			{
				static int sInit = 0;
				static float32 sEnv = 0.f;
				static bool sHasEnv = false;
				if (!sInit) {
					sInit = 1;
					const char *v = getenv("NK_HDR_CLAMP");
					if (v && v[0]) {
						sHasEnv = true;
						sEnv = (float32)atof(v);
					}
				}
				if (sHasEnv)
					hdrClamp = sEnv;
			}
			// <= 0 -> desactive : on passe une borne enorme que le shader traite comme "off".
			const float32 hdrClampValue = (hdrClamp > 0.f) ? hdrClamp : 0.f;
			// Exposure de base : override runtime NK_EXPOSURE (sert a prouver l'effet de
			// l'auto-exposure : une base volontairement fausse doit etre corrigee par
			// la mesure ; cf. bloc de test dans la ROADMAP Phase L).
			float32 baseExposure = mCfg.exposure;
			{
				static int sInit = 0;
				static bool sHasEnv = false;
				static float32 sEnv = 1.f;
				if (!sInit) {
					sInit = 1;
					const char *v = getenv("NK_EXPOSURE");
					if (v && v[0]) {
						sHasEnv = true;
						sEnv = (float32)atof(v);
					}
				}
				if (sHasEnv)
					baseExposure = sEnv;
			}
			// (07/12/2026) LE STYLE DE RENDU, empaquete sans agrandir les 64 octets : p0.y = gamma + 10 x
			// code (0 ACES : le Realiste, la valeur d'avant au bit ; 1 neutre, 2 Reinhard, 3 aucune : le Personnalise ;
			// 4 : le Dessine, couleur brute) ; p0.w = saturation + 10 x round(100 x contraste) quand le Personnalise
			// demande un contraste different de 1 (sinon la saturation seule). NK_RD2_MUTATION=courbe_ignoree (code
			// toujours 0) et contraste_ignore : contre-epreuves du banc NkRenduDessineProbe.
			const float32 gammaPc = OutputGamma(); // (15/12/2026) avant : swapchainSrgb ? 1.0f : mCfg.gamma
			float32 codeStyle = 0.f;
			float32 saturationPc = mCfg.colorGrading ? mCfg.saturation : 1.f;
			{
				static const char *sMut2 = getenv("NK_RD2_MUTATION");
				auto equal = [](const char *a, const char *b) {
					if (!a)
						return false;
					while (*a && *a == *b) {
						++a;
						++b;
					}
					return *a == *b;
				};
				const bool ignoredCurve = equal(sMut2, "courbe_ignoree");
				const bool contrasteIgnore = equal(sMut2, "contraste_ignore");
				if (mCfg.renderLook == NkRenderLook::NK_RenderLook_Drawn)
					codeStyle = 4.f;
				else if (mCfg.renderLook == NkRenderLook::NK_RenderLook_Custom) {
					const uint32 c = (uint32)mCfg.curve;
					codeStyle = (c <= 3u) ? (float32)c : 0.f;
					saturationPc = mCfg.saturation < 0.f ? 0.f : (mCfg.saturation > 9.99f ? 9.99f : mCfg.saturation);
					const float32 ct = mCfg.contrast < 0.01f ? 0.01f : (mCfg.contrast > 5.f ? 5.f : mCfg.contrast);
					const float32 q = (float32)(int32)(ct * 100.f + 0.5f);
					if (q != 100.f && !contrasteIgnore)
						saturationPc += 10.f * q;
				}
				if (ignoredCurve)
					codeStyle = 0.f;
			}
			float32 pc[20] = {
				// p0 = (exposure, gamma, vignetteIntensity, saturation)
				baseExposure, gammaPc + 10.f * codeStyle, mCfg.vignette ? mCfg.vignetteIntensity : 0.f, saturationPc,
				// p1 = (bloomStrength, lutStrength, yFlipUV, lutSize)
				mCfg.bloom ? mCfg.bloomStrength : 0.f, (mCfg.colorGrading ? mCfg.lutStrength : 0.f) + WhiteBalanceFlag(),
				// yFlipUV = -1 dans les deux backends : le HDR transient (FBO
				// custom) est stocke en convention Y-down dans VK ET GL (le RHI
				// OpenGL flip son viewport pour les FBO custom afin de matcher
				// la convention storage Vulkan). Le top screen rendu = ligne 0
				// du storage -> UV.y = 0 pour sampler -> flip via VS.
				// p1.w < 0 : la table de l'etalonnage, indexee par la racine carree de la couleur
				// (02/12/2026) p1.z = -(1 + grain + 4 x round(100 x nettete)) : le VS ne lit que le
				// signe ; -1 (le defaut : ni grain ni nettete) est la valeur d'avant, au bit.
				-NkGrainSharpenPack(mCfg), mRootLUT ? -float32(mLUTSize) : float32(mLUTSize),
				// p2 = (autoExposureStrength, autoExposureKey, bloomYFlip, hdrClamp)
				// Force effective = config OU override NK_AUTOEXP, et 0 si la
				// passe de mesure n'a pas tourne (sinon le shader lirait le HDR
				// bindé en repli au binding 4 et calculerait une exposition folle).
				(mLumaWrite >= 0) ? NkAutoExpStrength(mCfg.autoExposureStrength) : 0.f, mCfg.autoExposureKey,
				// bloomYFlip : 1 sur DX (bloom/SSAO stockés Y-up vs HDR Y-down → V opposé),
				// 0 sur VK/GL (bloom/SSAO et HDR partagent la même convention V). Corrige le
				// glow "ghost" miroir vertical sur DX.
				// ⚠️ INCHANGE, ET C'EST UNE MESURE. Je l'avais classe
				// « compensation de la negation » et mis a 0 : le halo sortait
				// a 344.1 sur DX au lieu de 322.9. Rendu a sa valeur, il
				// revient a 322.9 sur les QUATRE. C'est une CONVENTION VRAIE,
				// comme shadowYFlip -- deuxieme classement de mon recensement
				// que la mesure corrige.
				((mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_DX11 ||
							  mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_DX12))
					 ? 1.f
					 : 0.f),
				// p2.w = garde-fou HDR (0 = desactive). Le tonemap clampe le HDR avant ACES.
				hdrClampValue,
				// p3 = (exposureMin, exposureMax, _, _) : bornes de l'exposure
				// calculee par l'auto-exposure (key / luminance mesuree).
				mCfg.autoExposureMinExp, mCfg.autoExposureMaxExp,
				// p3.zw (18/11) : l'exposition locale (hautes lumieres, ombres) ; 0 = eteinte
				// (23/11/2026) sans elle (pp_tonemap), p3.z < 0 : la VIGNETTE DU TRACEUR (- tan du demi-champ
				// vertical ; p3.w : contraste et chaleur empaquetes ; NkTracerPostFinish) ; 0 : la finition d avant
				expoLoc ? mExpoLocHautes : (TracerVignetteTan() > 0.f ? -TracerVignetteTan() : 0.f),
				expoLoc ? mLocalExposureShadows : TracerFinishPacket(),
				// p4 = (gains linéaires de la balance des blancs, _) : lu seulement si p1.y porte le drapeau
				gWhiteBalance[0], gWhiteBalance[1], gWhiteBalance[2], 0.f};
			// Push avec NK_SLStage_All_Graphics pour matcher la range pipeline (cf. fix
			// VUID-vkCmdPushConstants-offset-01796 : VS lit yFlipUV au slot PC[1].z).
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), pc);

			// Fullscreen triangle : 3 verts sans VBO.
			cmd->Draw(3, 1, 0, 0);
		}

		// Phase L FXAA wirage RenderGraph : version "ExecuteFXAA" sans alloc
		// texture intermediate. Le RG bind deja le swapchain comme RT, on lit
		// ldrIn (mToneTex via texture handle) au binding=0, draw fullscreen.
		void NkPostProcessStack::ExecuteFXAA(NkICommandBuffer *cmd, NkTextureHandle ldrIn) {
			if (!cmd || !mPipeFXAA.IsValid() || !ldrIn.IsValid())
				return;

			// Bind input texture (mToneTex sample) au binding=0 du PP_FXAA.
			if (mInputTexSet.IsValid() && mResources) {
				NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				mDevice->BindTextureSampler(mInputTexSet, 0, ldrIn, samp);
			}
			cmd->BindGraphicsPipeline(mPipeFXAA);
			// Le shader d'anticrénelage rapide lit set=0 binding=0 (cf. pp_fxaa.frag.vk.glsl).
			if (mInputTexSet.IsValid())
				cmd->BindDescriptorSet(mInputTexSet, 0);

			// Push 16 bytes : (invResW, invResH, yFlipUV, _pad). Stage ALL_GRAPHICS
			// pour matcher la range pipeline.
			//
			// yFlipUV DERIVE DE LA REGLE DE STOCKAGE, ecrite une seule fois
			// (NkOffscreenStoredIsBottomUp, NkOffscreenTarget.h). Recalibrage du 11/09.
			// Le nuanceur (pp_fxaa.vert.nksl) pose uvBase.y = 0 en BAS du clip, sur
			// les trois dorsaux : GL et DX nativement, Vulkan par son viewport a
			// hauteur negative. L'entree ToneLDR a sa rangee 0 en HAUT sur VK et DX,
			// en BAS sur GL. Il faut donc retourner l'UV partout ou le stockage n'est
			// pas bas->haut : VK ET DX.
			// ⚠️ L'ANCIENNE REGLE ETAIT `isVK ? -1 : +1`. Son +1 DX avait ete cale
			// quand le generateur HLSL niait Y en sortie du nuanceur de sommets --
			// la negation jouait alors, sur DX, le role du viewport retourne de
			// Vulkan. fe4329ee a retire la negation ; ses cinq temoins tournaient
			// FXAA ETEINTE (le banc la coupe a la creation) et la marque d'ecran est
			// dessinee APRES FXAA_Final (Overlay2D) : aucun temoin ne traversait
			// cette passe. Mesure qui l'a demasque, marque ET cube dans la meme
			// course : FXAA allumee, dx11 et dx12 cube a 549.1 RETOURNE, marque 23.5 ;
			// FXAA eteinte, cube 169.9 ; vulkan et opengl 169.9 dans les deux cas.
			const bool storageBottomTop = mDevice && NkOffscreenStoredIsBottomUp(mDevice->GetApi());

			struct PC {
					float invResW, invResH, yFlipUV, _pad;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			pc.yFlipUV = storageBottomTop ? +1.f : -1.f;
			// SONDE NK_RG_ETENDUE : ce que FXAA recoit VRAIMENT -- mW/mH (d'ou vient invRes)
			// et le signe. Sous surtaille, mW/mH suit-il la chaine d'echange ou la cible ?
			if (std::getenv("NK_RG_ETENDUE")) {
				static uint32 lw = 0, lh = 0;
				static float lf = 0.f;
				if (lw != mW || lh != mH || lf != pc.yFlipUV) {
					lw = mW;
					lh = mH;
					lf = pc.yFlipUV;
					std::printf("[fxaa-recoit] mW x mH = %ux%u  invRes = (%.6f, %.6f)  yFlipUV = %+.0f\n", mW, mH,
								pc.invResW, pc.invResH, pc.yFlipUV);
					std::fflush(stdout);
				}
			}
			pc._pad = 0.f;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		void NkPostProcessStack::ExecuteBlit(NkICommandBuffer *cmd, NkTextureHandle src, NkBlitTarget target) {
			if (!cmd || !mPipeBlit.IsValid() || !src.IsValid())
				return;

			// Bind la texture source au binding=0 sur le set DEDIE (cf. header :
			// mInputTexSet est ecrase au Submit sur les backends differes).
			if (mBlitTexSet.IsValid() && mResources) {
				NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				mDevice->BindTextureSampler(mBlitTexSet, 0, src, samp);
			}
			cmd->BindGraphicsPipeline(mPipeBlit);
			if (mBlitTexSet.IsValid())
				cmd->BindDescriptorSet(mBlitTexSet, 0);

			// Flip UV pour la sortie ECRAN : la source est un RT offscreen ecrit
			// par le pipeline 3D. Sur DX11/DX12 (RT Y-down, VS HLSL Y-negate) et
			// VK, l'affichage direct vers le swapchain est inverse -> flip.
			// Sur GL (origine bas-gauche partout) l'UV directe est correcte.
			// (Confirme a l'ecran par Rihen : DX11 inverse sans ce flip.)
			// ── LA REGLE DES DEUX DESTINATIONS, ECRITE ICI ET NULLE PART AILLEURS ─
			// VERS L'ECRAN : la swapchain est inversee sur tout ce qui n'est pas
			//   OpenGL, il faut donc retourner l'UV. (La variable s'appelait `isVK`
			//   et valait en realite `api != OPENGL` -- un nom qui mentait, et qui a
			//   failli faire accuser quatre sites corrects lors du recensement du
			//   17/09.)
			// VERS UNE CIBLE HORS ECRAN : il n'y a AUCUNE inversion a compenser, et
			//   compenser quand meme RETOURNE l'image. C'est le defaut qui frappait
			//   cinq dorsaux des qu'une application redirigeait sa sortie, donc dans
			//   tout viseur d'editeur. Le signe est alors celui d'`ExecuteBlitToRT`,
			//   dont le commentaire porte deja la mesure : `isVulkan ? -1 : +1`.
			//
			// ⚠️ J'AI D'ABORD ECRIT ICI `NkOffscreenStoredIsBottomUp`, EN CROYANT
			// REUTILISER « la regle ecrite une fois ». C'EST UNE TROISIEME REGLE,
			// distincte des deux autres, et elle donne -1 sur OpenGL la ou il faut
			// +1. Mon propre attendu l'a attrape : j'avais ecrit avant la course que
			// les deux branches doivent coincider sur OpenGL, et l'image GL a change.
			// Sans cet attendu, le correctif serait parti en cassant OpenGL pour
			// reparer DX11.
			const bool toScreen = (target == NkBlitTarget::NK_BlitTarget_Screen);
			const bool pasOpenGL = mDevice && mDevice->GetApi() != NkGraphicsApi::NK_GraphicsApi_OpenGL;
			const bool isVulkan = mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Vulkan ||
											  mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Metal);

			struct PC {
					float invResW, invResH, yFlipUV, _pad;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			pc.yFlipUV = toScreen ? (pasOpenGL ? -1.f : +1.f) : (isVulkan ? -1.f : +1.f);
			// Mutation de mesure : force la mauvaise branche. Lue UNE FOIS, inerte
			// sans la variable. Elle doit RETOURNER l'image -- sinon le parametre
			// n'est pas lu, et la parade ne serait qu'un commentaire.
			{
				static int sMutInit = 0;
				static int sMut = 0;
				if (!sMutInit) {
					sMutInit = 1;
					const char *v = std::getenv("NK_BLIT_CIBLE_INVERSE");
					sMut = (v && v[0] && v[0] != '0') ? 1 : 0;
				}
				if (sMut)
					pc.yFlipUV = toScreen ? (isVulkan ? -1.f : +1.f) : (pasOpenGL ? -1.f : +1.f);
			}
			pc._pad = 0.f;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		// Copie vers une cible off-screen du graph (passe TAA_Store) : meme shader
		// et meme convention de flip qu'ExecuteBlit, mais pipeline RP-compatible
		// avec le framebuffer transient et descriptor set distinct (deux blits
		// coexistent dans la frame : ecran + historique).
		void NkPostProcessStack::ExecuteBlitToRT(NkICommandBuffer *cmd, NkTextureHandle src, NkRenderPassHandle rp) {
			if (!cmd || !src.IsValid() || !mShaderBlit.IsValid() || !mDevice)
				return;
			if (!mPipeBlitRT.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderBlit;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "Blit_RT";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				if (mInputTexLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				mPipeBlitRT = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkPostProcessStack] Blit_RT pipeline (lazy) : valid={0}\n",
							mPipeBlitRT.IsValid() ? 1 : 0);
			}
			if (!mPipeBlitRT.IsValid())
				return;
			if (!mBlitRTSet.IsValid() && mInputTexLayout.IsValid())
				mBlitRTSet = mDevice->AllocateDescriptorSet(mInputTexLayout);
			if (mBlitRTSet.IsValid() && mResources)
				mDevice->BindTextureSampler(mBlitRTSet, 0, src, mResources->GetSamplerLinearClamp());
			cmd->BindGraphicsPipeline(mPipeBlitRT);
			if (mBlitRTSet.IsValid())
				cmd->BindDescriptorSet(mBlitRTSet, 0);

			struct PC {
					float invResW, invResH, yFlipUV, _pad;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			// ⚠️ Cette copie doit PRESERVER l'orientation : l'historique est relu par
			// la passe TAA avec la meme convention qu'elle applique au LDR, donc les
			// deux doivent etre orientes pareil. La regle est celle de la LECTURE
			// d'une cible off-screen (`isVK ? -1 : +1`), et NON celle du blit vers
			// l'ECRAN (`api != GL ? -1 : +1`) : sur DX les deux divergent, et avoir
			// pris la seconde inversait l'historique. Symptome mesure, instructif car
			// silencieux : luminance correcte a 0,6 % pres (le clamp de voisinage
			// ramenait l'historique inverse dans la plage locale) mais AUCUN
			// antialiasing : l'indicateur d'escalier montait a 51,9 % au lieu de
			// descendre a ~42 %, soit exactement le niveau du jitter sans accumulation.
			pc.yFlipUV = (mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Vulkan ||
						  mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Metal)
							 ? -1.f
							 : +1.f;
			// (17/11/2026) TAA v2 : la copie GARDE l'alpha (le nombre d'images accumulees, cf. pp_taa.frag.nksl) ;
			// v1 : alpha 1, comme avant. Seule TAA_Store appelle cette fonction.
			pc._pad = NkTAAVersion2() ? 1.f : 0.f;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		// (19/11/2026) LE MODE FILM : la moyenne cumulee (FilmAccum) et sa recopie (FilmStore). Le
		// nuanceur PP_Film (deux textures : courant, moyenne ; constantes de Blit : invRes, yFlipUV, poids).
		// L'orientation suit ExecuteBlitToRT (une copie hors ecran -> hors ecran la PRESERVE) : la moyenne garde celle
		// de la scene HDR.
		bool NkPostProcessStack::RunFilmInPass(NkICommandBuffer *cmd, NkTextureHandle current, NkTextureHandle mean,
											   float32 weights, NkRenderPassHandle rp, bool copy) {
			if (!cmd || !mDevice || !current.IsValid() || !mResources)
				return false;
			if (!mShaderFilm.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("PP_Film", "", "");
				if (prog.IsValid())
					mShaderFilm = mShaderLib->GetRHIHandle(prog);
				logger.Info("[NkPostProcessStack] PP_Film shader : valid={0}\n", mShaderFilm.IsValid() ? 1 : 0);
			}
			if (!mShaderFilm.IsValid())
				return false;
			if (!mFilmLayout.IsValid()) {
				NkDescriptorSetLayoutDesc fl;
				fl.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				fl.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mFilmLayout = mDevice->CreateDescriptorSetLayout(fl);
				for (int i = 0; i < kFilmDescSets; i++)
					mFilmSets[i] =
						mFilmLayout.IsValid() ? mDevice->AllocateDescriptorSet(mFilmLayout) : NkDescSetHandle{};
			}
			NkPipelineHandle &pipe = copy ? mPipeFilmCopy : mPipeFilm;
			if (!pipe.IsValid() && mFilmLayout.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderFilm;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = copy ? "PP_FilmStore" : "PP_FilmAccum";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				pd.descriptorSetLayouts.PushBack(mFilmLayout);
				pipe = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkPostProcessStack] {0} pipeline (lazy) : valid={1}\n", pd.debugName,
							pipe.IsValid() ? 1 : 0);
			}
			if (!pipe.IsValid())
				return false;
			NkDescSetHandle set = mFilmSets[mFilmSetCursor % kFilmDescSets];
			mFilmSetCursor++;
			if (!set.IsValid())
				return false;
			const NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
			mDevice->BindTextureSampler(set, 0, current, samp);
			mDevice->BindTextureSampler(set, 1, mean.IsValid() ? mean : current, samp);
			cmd->BindGraphicsPipeline(pipe);
			cmd->BindDescriptorSet(set, 0);

			struct PC {
					float invResW, invResH, yFlipUV, weights;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			pc.yFlipUV = (mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Vulkan ||
						  mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Metal)
							 ? -1.f
							 : +1.f;
			// la copie : poids 1 sur le courant (la moyenne passee en `courant`) ; sans moyenne valide : la moyenne
			// repart
			pc.weights = (copy || !mean.IsValid()) ? 1.f : weights;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		// Phase L : upload LUT 3D utilisateur (cf. header pour le layout voxel).
		// Recree la texture si la taille change ; le bind au binding=3 du tonemap
		// est refait chaque ExecuteRHI -> la nouvelle texture est prise en compte
		// a la frame suivante sans autre plomberie.
		bool NkPostProcessStack::SetColorGradingLUT(const uint8 *rgba, uint32 size) {
			if (!mDevice || !rgba || size < 2 || size > 64)
				return false;
			// || mLUTFloats : la table de l'etalonnage (RGBA16F) est remplacee par une texture 8 bits
			if (mLUTTex.IsValid() && (mLUTSize != size || mLUTFloats)) {
				// La LUT courante peut etre referencee par une frame en vol :
				// operation de setup rare -> WaitIdle avant destruction.
				mDevice->WaitIdle();
				mDevice->DestroyTexture(mLUTTex);
				mLUTTex = {};
			}
			if (!mLUTTex.IsValid()) {
				auto td = NkTextureDesc::Tex3D(size, size, size, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm);
				td.debugName = "ColorGradingLUT_User";
				mLUTTex = mDevice->CreateTexture(td);
				if (!mLUTTex.IsValid())
					return false;
			}
			mLUTSize = size;
			mCfg.lutSize = size;
			mLUTFloats = false;
			mRootLUT = false;
			mDevice->WriteTextureRegion(mLUTTex, rgba, 0, 0, 0, size, size, size, 0, 0, 0);
			return true;
		}

		// (02/12/2026) la table de l'etalonnage en reels (voir l'en-tete) : les reels deviennent des
		// demi-flottants (NkSdToHalf, arrondi au plus pres), dans une texture RGBA16F recreee si la taille ou le format
		// change.
		bool NkPostProcessStack::SetColorGradingLUTFloats(const float32 *rgba, uint32 size, bool rootIndex) {
			if (!mDevice || !rgba || size < 2 || size > 64)
				return false;
			const usize n = (usize)size * size * size * 4u;
			NkVector<uint16> half;
			half.Resize(n);
			for (usize i = 0; i < n; ++i)
				half[i] = NkSdToHalf(rgba[i]);
			if (mLUTTex.IsValid() && (mLUTSize != size || !mLUTFloats)) {
				mDevice->WaitIdle(); // la table courante peut etre lue par une image en vol
				mDevice->DestroyTexture(mLUTTex);
				mLUTTex = {};
			}
			if (!mLUTTex.IsValid()) {
				auto td = NkTextureDesc::Tex3D(size, size, size, NkGPUFormat::NK_GPUFormat_RGBA16_Float);
				td.debugName = "ColorGradingLUT_Etalonnage";
				mLUTTex = mDevice->CreateTexture(td);
				if (!mLUTTex.IsValid()) {
					// la texture d'avant est detruite : une table d'identite 8 bits la remplace (jamais de liaison
					// vide)
					NkVector<uint8> id;
					id.Resize((usize)16 * 16 * 16 * 4u);
					for (uint32 k = 0; k < 16u; ++k)
						for (uint32 j = 0; j < 16u; ++j)
							for (uint32 i = 0; i < 16u; ++i) {
								uint8 *p = id.Data() + ((usize)(k * 16u + j) * 16u + i) * 4u;
								p[0] = uint8((i * 255u) / 15u);
								p[1] = uint8((j * 255u) / 15u);
								p[2] = uint8((k * 255u) / 15u);
								p[3] = 255;
							}
					mLUTFloats = false;
					(void)SetColorGradingLUT(id.Data(), 16u);
					return false;
				}
			}
			mLUTSize = size;
			mCfg.lutSize = size;
			mLUTFloats = true;
			mRootLUT = rootIndex;
			mDevice->WriteTextureRegion(mLUTTex, half.Data(), 0, 0, 0, size, size, size, 0, 0, 0);
			return true;
		}

		float32 NkPostProcessStack::ColorGammaLUT() const {
			// la regle de ExecuteRHI (p0.y) et de pp_tonemap (pow seulement si gamma > 1,01)
			const float32 g = OutputGamma();
			return g > 1.01f ? g : 1.f;
		}

		float32 NkPostProcessStack::OutputGamma() const {
			if (mDevice && mDevice->IsSwapchainSrgb())
				return 1.0f;
			// (15/12/2026, A1-bis) x^(1/2,2) n'est pas le sRGB : a 0,01 de lumiere il ecrit 31 au lieu de 25 (sur 255),
			// et le traceur, lui, ecrit la vraie courbe. ALLUMEE PAR DEFAUT depuis le 15/12/2026 au soir, apres un
			// avant/apres regarde de PV3DE et de NkAnimaEditor : la piece d'essai passe de dE 1,57 a 1,15 contre le
			// traceur. CONTRE-EPREUVE : NK_SORTIE_SRGB=0 rend l'ancienne image au pixel (a poser pour comparer a une
			// reference d'avant). Un gamma choisi par l'application (autre que 2,2) reste une puissance.
			static const bool sSrgb = [] {
				const bool kByDefault = true;
				const char *v = env::GetEnvVar("NK_SORTIE_SRGB");
				return v && v[0] ? v[0] == '1' : kByDefault;
			}();
			const bool currentGamma = mCfg.gamma > 2.19f && mCfg.gamma < 2.21f;
			return sSrgb && currentGamma ? kNkOutputGammaSrgb : mCfg.gamma;
		}

		NkTexHandle NkPostProcessStack::RunFXAA(NkICommandBuffer *cmd, NkTexHandle ldr) {
			// Phase L : push 16 bytes (invResW, invResH, yFlipUV, _pad) pour matcher
			// le pipeline range NK_SLStage_All_Graphics du VS+FS (cf. pp_fxaa.{vert,frag}.vk.glsl).
			struct PC {
					float invResW, invResH, yFlipUV, _pad;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			pc.yFlipUV = -1.f; // FBO custom : Y-flip pour matcher la convention
			pc._pad = 0.f;
			DrawFullscreen(cmd, mPipeFXAA, ldr, &pc, sizeof(pc));
			return mFinalTex;
		}
	} // namespace renderer
} // namespace nkentseu
