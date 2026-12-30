/**
 * @file NkPostProcessExposure.cpp
 * @brief NkPostProcessStack : exposition automatique, exposition locale et relecture.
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

		// =====================================================================
		// Phase L V1 — AUTO-EXPOSURE (2026-07-30)
		// =====================================================================
		// Force d'auto-exposure effective : config, ou override d'environnement
		// NK_AUTOEXP (pratique pour un A/B sans recompiler ni modifier une app —
		// meme motif que NK_HDR_CLAMP dans ExecuteRHI). Lu une seule fois.
		// Sans « static » : NkPostProcessPasses.cpp l'appelle aussi.
		float32 NkAutoExpStrength(float32 fromConfig) {
			static int sInit = 0;
			static bool sHasEnv = false;
			static float32 sEnv = 0.f;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_AUTOEXP");
				if (v && v[0]) {
					sHasEnv = true;
					sEnv = (float32)atof(v);
				}
			}
			return sHasEnv ? sEnv : fromConfig;
		}

		static float32 NkAutoExpSpeed(float32 fromConfig) {
			static int sInit = 0;
			static bool sHasEnv = false;
			static float32 sEnv = 0.f;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_AUTOEXP_SPEED");
				if (v && v[0]) {
					sHasEnv = true;
					sEnv = (float32)atof(v);
				}
			}
			return sHasEnv ? sEnv : fromConfig;
		}

		// (28/11/2026) la tolerance de l'exposition, en IL : config, ou NK_AUTOEXP_TOLERANCE (0 : coupee,
		// la contre-epreuve). Lu une seule fois, meme motif que NK_AUTOEXP_SPEED.
		static float32 NkAutoExpTolerance(float32 fromConfig) {
			static int sInit = 0;
			static bool sHasEnv = false;
			static float32 sEnv = 0.f;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_AUTOEXP_TOLERANCE");
				if (v && v[0]) {
					sHasEnv = true;
					sEnv = (float32)atof(v);
				}
			}
			const float32 t = sHasEnv ? sEnv : fromConfig;
			return t > 0.f ? t : 0.f;
		}

		bool NkPostProcessStack::IsAutoExposureEnabled() const {
			if (!mPipeAutoExp.IsValid() || !mLumaRT[0].IsValid() || !mLumaRT[1].IsValid())
				return false;
			return NkAutoExpStrength(mCfg.autoExposureStrength) > NkPostConfig::kAutoExposureOn;
		}

		NkTextureHandle NkPostProcessStack::GetAvgLumaTexRHI() const {
			if (mLumaWrite < 0 || !mTex)
				return NkTextureHandle{};
			return mTex->GetRHIHandle(mLumaRT[mLumaWrite].GetColorHandle());
		}

		void NkPostProcessStack::RunAutoExposure(NkICommandBuffer *cmd, NkTextureHandle hdrIn, NkTextureHandle bloomIn,
												 float32 bloomStrength, float32 dtSeconds) {
			if (!cmd || !hdrIn.IsValid() || !IsAutoExposureEnabled())
				return;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;

			// dt : mesure interne si l'appelant n'en fournit pas. La premiere frame
			// n'a pas de delta significatif -> 0 (le shader prend alors la cible
			// directement puisque l'etat precedent est nul).
			float32 dt = dtSeconds;
			// (02/12/2026) (E) LE PAS FIXE DES CAPTURES. L'adaptation suit le temps REEL entre deux images ; sa
			// cible (la moyenne de 256 points du HDR) bouge d'une image a l'autre avec la gigue du TAA. Mesure
			// (NogeDemo --capture, OpenGL) : l'image capturee change d'une course a l'autre, AVEC OU SANS variable (exe
			// defaut cef0d3b9 puis aad2c7c9) ; sans l'exposition automatique, ou sans le TAA, elle ne change
			// plus. La variable « sans effet » du -24 n'etait qu'un tirage de plus. NK_AUTOEXP_PAS=<secondes> (> 0) :
			// chaque image avance de ce pas, quel que soit le rythme (une capture, un banc : deux courses au bit) ;
			// absente, le temps reel, comme avant.
			static const float32 sPasFixe = [] {
				float32 p = 0.f;
				const char *v = env::GetEnvVar("NK_AUTOEXP_PAS");
				if (!v || !NkReadSignedReal(v, p) || !(p > 0.f))
					p = 0.f;
				return p;
			}();
			if (dt < 0.f && sPasFixe > 0.f) {
				dt = mAutoExpClockStarted ? sPasFixe : 0.f; // la premiere image : 0, comme le chemin du temps reel
				mAutoExpClockStarted = true;
			}
			if (dt < 0.f) {
				if (!mAutoExpClockStarted) {
					// Premiere frame : on ARME l'horloge, la duree rendue par
					// Reset() ne mesure encore rien -- ecartee explicitement.
					(void)mAutoExpClock.Reset();
					mAutoExpClockStarted = true;
					dt = 0.f;
				} else {
					dt = (float32)mAutoExpClock.Reset().ToSeconds();
					// Garde-fou : un hoquet (chargement, breakpoint) ne doit pas
					// teleporter l'adaptation.
					if (dt > 0.25f)
						dt = 0.25f;
				}
			}

			// Ping-pong : on ECRIT dans l'index libre, on LIT celui de la frame
			// precedente. Premiere execution : la cible de lecture n'a jamais ete
			// rendue, elle vaut 0 -> le shader detecte l'amorcage (prev <= 0).
			const int write = (mLumaWrite < 0) ? 0 : (1 - mLumaWrite);
			const int read = 1 - write;

			NkTextureHandle prevTex = mTex ? mTex->GetRHIHandle(mLumaRT[read].GetColorHandle()) : NkTextureHandle{};

			NkDescSetHandle set = mAutoExpSets[mAutoExpSetCursor % kAutoExpDescSets];
			mAutoExpSetCursor++;
			if (!set.IsValid())
				return;
			mDevice->BindTextureSampler(set, 0, hdrIn, samp);
			// prevTex invalide au premier passage : on binde le HDR pour ne pas
			// laisser un slot non initialise (UB sur certains backends). Le shader
			// ignore la valeur puisqu'elle ne sera pas <= 0 dans ce cas ; d'ou le
			// clear explicite ci-dessous a la premiere frame.
			// (02/12/2026) (E) L'AMORCAGE LIT UN ZERO, PAS UNE CIBLE JAMAIS ECRITE. Au premier passage, prevTex
			// est mLumaRT[read], que personne n'a encore rendu : son contenu est INDEFINI. Mesure (NogeDemo, OpenGL) :
			// une variable d'environnement SANS AUCUN SENS (NK_ZZZ_RIEN=1) rendait une image differente d'une course a
			// l'autre (aad2c7c9, a2095c28 ; le defaut, stable, 0040317c) ; sans l'exposition automatique
			// (NK_NOGE_EXPO=0), la meme variable ne changeait plus rien. Le reste lu partait comme exposition (dt = 0 :
			// k = 0), puis convergeait avec le temps REEL entre deux images : un ecart qui depend du rythme. « Elle
			// vaut 0 » (le commentaire d'avant) etait vrai par chance. Desormais la texture NOIRE des ressources (.r =
			// 0 : le nuanceur prend la cible, l'amorcage voulu) ; NK_AUTOEXP_AMORCAGE_MUTATION=1 : l'ancienne liaison
			// (la contre-epreuve du banc).
			static const bool sAmorcageMutation = env::GetEnvVar("NK_AUTOEXP_AMORCAGE_MUTATION") != nullptr;
			const NkTextureHandle zeroTex = mResources ? mResources->GetBlackTex() : NkTextureHandle{};
			NkTextureHandle prevBound = prevTex.IsValid() ? prevTex : hdrIn;
			if (mLumaWrite < 0 && zeroTex.IsValid() && !sAmorcageMutation)
				prevBound = zeroTex;
			// mDevice->BindTextureSampler(set, 1, prevTex.IsValid() ? prevTex : hdrIn, samp); //
			mDevice->BindTextureSampler(set, 1, prevBound, samp);
			// Le halo. Absent (bloom eteint) : on rebinde le HDR pour ne pas laisser
			// un slot vide, et hasBloom=0 dit au shader de l'ignorer.
			const bool aeHasBloom = bloomIn.IsValid() && bloomStrength > 0.f;
			mDevice->BindTextureSampler(set, 2, aeHasBloom ? bloomIn : hdrIn, samp);

			// La cible 1x1 n'est PAS un transient du RenderGraph : on gere son
			// render pass ici (meme modele que la passe d'ombres).
			// clear a 0 UNIQUEMENT au premier passage : sinon on effacerait l'etat
			// precedent... qui est justement dans l'AUTRE cible, donc le clear est
			// inoffensif — on le garde a 0 pour un demarrage deterministe.
			mLumaRT[write].BeginRender(cmd, NkVec4f{0.f, 0.f, 0.f, 1.f}, false);
			cmd->BindGraphicsPipeline(mPipeAutoExp);
			cmd->BindDescriptorSet(set, 0);

			struct PC {
					float32 dt, speed, minLuma, maxLuma;
					float32 bloomStr, hasBloom, pad0, pad1;
			} pc;

			pc.dt = (mLumaWrite < 0) ? 0.f : dt; // amorcage : saut direct sur la cible
			// (19/11/2026) LE MODE FILM ne depend pas du rythme des images : l'adaptation suivait le
			// temps ECOULE entre deux sous-images (dt), et deux courses du meme film differaient d'un niveau (critere
			// F7-2 du -11 : 5 images sur 81 au bit). En mode film, le SAUT DIRECT sur la cible (k = 1 - exp(-dt x
			// vitesse) = 1 dans PP_AutoExposure ; dt = 0 y FIGERAIT la valeur d'avant, qui depend elle aussi du rythme)
			// : chaque image a l'exposition de sa propre moyenne, la meme d'une course a l'autre. (Avec une
			// description, le mode film a deja l'exposition FIXE de la scene : NKCraft, NkRenduRealiste.)
			// NK_FILM_EXPO_LIBRE=1 : le chemin d'avant (la contre-epreuve).
			static const bool sFilmFreeExpo = env::GetEnvVar("NK_FILM_EXPO_LIBRE") != nullptr;
			if (NkFilm().active && !sFilmFreeExpo) {
				pc.dt = 1.0e4f;
				// (02/12/2026) RETIRE : cette ligne LISAIT pc.speed avant toute ecriture (une lecture non
				// initialisee), et la ligne suivante l'ecrasait toujours : elle ne changeait rien, sauf a lire un reste
				// de la pile. pc.speed = pc.speed > 1.f ? pc.speed : 1.f;
			}
			pc.speed = NkAutoExpSpeed(mCfg.autoExposureSpeed);
			pc.minLuma = mCfg.autoExposureMinLuma > 0.f ? mCfg.autoExposureMinLuma : 0.0001f;
			pc.maxLuma = mCfg.autoExposureMaxLuma > pc.minLuma ? mCfg.autoExposureMaxLuma : 8.f;
			pc.bloomStr = aeHasBloom ? bloomStrength : 0.f;
			pc.hasBloom = aeHasBloom ? 1.f : 0.f;
			// (28/11/2026) la tolerance avec hysteresis (PP_AutoExposure) : 0 = l'adaptation d'avant
			pc.pad0 = NkAutoExpTolerance(mCfg.autoExposureToleranceIL);
			pc.pad1 = pc.pad0 > 0.f ? (mCfg.autoExposureEvStop < pc.pad0 ? mCfg.autoExposureEvStop : pc.pad0) : 0.f;
			// L'AMORCAGE, avec la tolerance seulement : dt = 0 y laissait l'exposition sur la valeur LUE (au premier
			// passage, le texel central du HDR, lie a la place de l'historique absent), puis elle convergeait pendant
			// plusieurs secondes (route du banc : encore en marche apres 64 images de chauffe). dt < 0 dit au nuanceur
			// de sauter sur la cible. Sans tolerance, le chemin d'avant (dt = 0) reste tel quel.
			if (pc.pad0 > 0.f && mLumaWrite < 0)
				pc.dt = -1.f;
			// (24/12/2026) avec la tolerance, PP_AutoExposure adapte en LOGARITHME (le retour apres une vue
			// claire prenait 20 a 80 s en lineaire). NK_AUTOEXP_LINEAIRE=1 : la vitesse passe en negatif, le nuanceur
			// reprend le lineaire d'avant (la contre-epreuve du banc des ombres de Nogee).
			static const bool sAutoExpLineaire = env::GetEnvVar("NK_AUTOEXP_LINEAIRE") != nullptr;
			if (sAutoExpLineaire && pc.pad0 > 0.f)
				pc.speed = -pc.speed;
			// (24/12/2026) ESSAI RETIRÉ (« l'arrêt attend la cible », sans effet mesuré : voir
			// pp_autoexposure.frag.nksl) ; sa contre-épreuve, gardée pour la lecture :
			// static const bool sAutoExpArretAncien = env::GetEnvVar("NK_AUTOEXP_ARRET_ANCIEN") != nullptr;
			// if (sAutoExpArretAncien && pc.pad0 > 0.f && pc.pad1 > 0.f)
			// 	pc.pad1 = -pc.pad1;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
			mLumaRT[write].EndRender(cmd);

			mLumaWrite = write;

			// Le releve suit la mesure : la cible qu'on vient d'ecrire part vers
			// la case courante de l'anneau, on lira celle d'il y a deux frames.
			PumpExposureReadback(cmd);

			// (18/11) l'exposition locale : sa grille de luminance, dans la meme passe (meme lecture du HDR).
			if (mExpoLocHautes > 0.f)
				RunLocalGrid(cmd, hdrIn);
		}

		// ── (18/11/2026) L'EXPOSITION LOCALE ─────────────
		// Une grille de log2 L (~W/32 x H/32, RGBA16F, cible PERSISTANTE hors graphe comme les cibles 1x1 de la mesure)
		// et une variante du rendu des tons qui la lit (PP_TonemapLE, une liaison de plus). Creees au premier usage :
		// une application qui ne la demande pas ne charge rien de plus.
		void NkPostProcessStack::SetExpositionLocale(float32 hautes, float32 shadows) {
			mExpoLocHautes = hautes > 0.f ? (hautes > 1.f ? 1.f : hautes) : 0.f;
			mLocalExposureShadows = shadows > 0.f ? (shadows > 1.f ? 1.f : shadows) : 1.f;
		}

		// (18/11/2026) la force : 0 eteinte, 1 le reglage plein, le contraste lineaire entre les deux
		void NkPostProcessStack::LocalExposureFromStrength(float32 force, float32 *hautes, float32 *shadows) {
			const float32 f = force > 0.f ? (force > 1.f ? 1.f : force) : 0.f;
			if (hautes)
				*hautes = f > 0.f ? 1.f - f * (1.f - kLocalExpoFullHighlights) : 0.f;
			if (shadows)
				*shadows = 1.f - f * (1.f - kLocalExpoFullShadows);
		}

		void NkPostProcessStack::SetExpositionLocaleForce(float32 force) {
			float32 h = 0.f, o = 1.f;
			LocalExposureFromStrength(force, &h, &o);
			SetExpositionLocale(h, o);
		}

		bool NkPostProcessStack::EnsureExpositionLocale() {
			if (mPipeExpoLoc.IsValid() && mPipeToneLE.IsValid())
				return true;
			if (mExpoLocEssayee || !mShaderLib || !mDevice || !mInputTexLayout.IsValid())
				return false;
			mExpoLocEssayee = true;
			// la grille d'abord : son render pass sert au pipeline (RGBA16F sans profondeur, comme les cibles 1x1)
			mExpoLocW = (mW + 16u) / 32u > 0u ? (mW + 16u) / 32u : 1u;
			mExpoLocH = (mH + 16u) / 32u > 0u ? (mH + 16u) / 32u : 1u;
			{
				NkRenderTargetDesc rtd;
				rtd.width = mExpoLocW;
				rtd.height = mExpoLocH;
				rtd.hdr = true;
				rtd.depth = false;
				rtd.name = NkString("ExpoLocaleGrille");
				mExpoLocRT.Init(mDevice, mTex, rtd);
			}
			auto progG = mShaderLib->LoadOrCompileVF("PP_LocalExposure", "", "");
			if (progG.IsValid())
				mShaderExpoLoc = mShaderLib->GetRHIHandle(progG);
			auto progT = mShaderLib->LoadOrCompileVF("PP_TonemapLE", "", "");
			if (progT.IsValid())
				mShaderToneLE = mShaderLib->GetRHIHandle(progT);
			if (mShaderExpoLoc.IsValid() && mExpoLocRT.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderExpoLoc;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_LocalExposure";
				pd.renderPass = mExpoLocRT.GetRenderPass();
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0,
								   16); // (largeur, hauteur, _, _)
				pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				mPipeExpoLoc = mDevice->CreateGraphicsPipeline(pd);
				for (int i = 0; i < kExpoLocDescSets; i++)
					mExpoLocSets[i] = mDevice->AllocateDescriptorSet(mInputTexLayout);
			}
			if (mShaderToneLE.IsValid()) {
				// le jeu du rendu des tons, plus la liaison 5 (la grille)
				NkDescriptorSetLayoutDesc lay;
				for (uint32 b = 0; b < 6; b++)
					lay.Add(b, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
							::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mToneLELayout = mDevice->CreateDescriptorSetLayout(lay);
				mToneLESet = mDevice->AllocateDescriptorSet(mToneLELayout);
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderToneLE;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_ToneLE";
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 64); // comme PP_Tone
				if (mToneLELayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mToneLELayout);
				mPipeToneLE = mDevice->CreateGraphicsPipeline(pd);
			}
			logger.Info(
				"[NkPostProcessStack] EXPOSITION LOCALE : grille {0}x{1}, nuanceurs {2}/{3}, pipelines {4}/{5}\n",
				mExpoLocW, mExpoLocH, mShaderExpoLoc.IsValid() ? 1 : 0, mShaderToneLE.IsValid() ? 1 : 0,
				mPipeExpoLoc.IsValid() ? 1 : 0, mPipeToneLE.IsValid() ? 1 : 0);
			return mPipeExpoLoc.IsValid() && mPipeToneLE.IsValid();
		}

		void NkPostProcessStack::RunLocalGrid(NkICommandBuffer *cmd, NkTextureHandle hdrIn) {
			if (!cmd || !hdrIn.IsValid() || !EnsureExpositionLocale())
				return;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;
			// la taille suit l'image (une case ~32 px) : recreee si elle change (le pipeline reste : meme format)
			const uint32 gw = (mW + 16u) / 32u > 0u ? (mW + 16u) / 32u : 1u;
			const uint32 gh = (mH + 16u) / 32u > 0u ? (mH + 16u) / 32u : 1u;
			if (gw != mExpoLocW || gh != mExpoLocH) {
				NkRenderTargetDesc rtd;
				rtd.width = gw;
				rtd.height = gh;
				rtd.hdr = true;
				rtd.depth = false;
				rtd.name = NkString("ExpoLocaleGrille");
				mExpoLocRT.Shutdown();
				mExpoLocRT.Init(mDevice, mTex, rtd);
				mExpoLocW = gw;
				mExpoLocH = gh;
				mLocalExposureGridWritten = false;
				if (!mExpoLocRT.IsValid())
					return;
			}
			NkDescSetHandle set = mExpoLocSets[mExpoLocSetCursor % kExpoLocDescSets];
			mExpoLocSetCursor++;
			if (!set.IsValid())
				return;
			mDevice->BindTextureSampler(set, 0, hdrIn, samp);
			mExpoLocRT.BeginRender(cmd, NkVec4f{0.f, 0.f, 0.f, 1.f}, false);
			cmd->BindGraphicsPipeline(mPipeExpoLoc);
			cmd->BindDescriptorSet(set, 0);
			const float32 pc[4] = {(float32)gw, (float32)gh, 0.f, 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), pc);
			cmd->Draw(3, 1, 0, 0);
			mExpoLocRT.EndRender(cmd);
			mLocalExposureGridWritten = true;
		}

		// ── ANNEAU DE RELEVE : L'EXPOSITION REELLE REDESCEND VERS LE CPU ─────
		// Demi-flottant -> flottant. La cible de luminance est RGBA16F : la
		// valeur utile est le premier canal, sur 16 bits. Decode ici plutot que
		// d'aller chercher une dependance pour dix lignes.
		static float32 NkHalfToFloat(uint16 h) {
			const uint32 s = (uint32)(h >> 15) & 0x1u;
			const uint32 e = (uint32)(h >> 10) & 0x1Fu;
			const uint32 m = (uint32)h & 0x3FFu;
			uint32 bits;
			if (e == 0) {
				if (m == 0) {
					bits = s << 31; // +/- zero
				} else {
					// Sous-normal : on normalise a la main.
					uint32 ee = 0, mm = m;
					while ((mm & 0x400u) == 0) {
						mm <<= 1;
						ee++;
					}
					mm &= 0x3FFu;
					bits = (s << 31) | ((127 - 15 - ee + 1) << 23) | (mm << 13);
				}
			} else if (e == 31) {
				bits = (s << 31) | 0x7F800000u | (m << 13); // inf / NaN
			} else {
				bits = (s << 31) | ((e + 127 - 15) << 23) | (m << 13);
			}
			float32 f;
			memcpy(&f, &bits, sizeof(f));
			return f;
		}

		void NkPostProcessStack::PumpExposureReadback(NkICommandBuffer *cmd) {
			// CETTE FONCTION NE TOURNE QUE SOUS AUTO ACTIVE, et ce n'est pas une
			// hypothese : son unique appelant est RunAutoExposure, qui retourne
			// avant si !IsAutoExposureEnabled(). Le cas « auto eteinte » est donc
			// traite dans ResolvedExposure(), la ou la question est posee.
			//
			// IL Y AVAIT ICI UNE BRANCHE « auto eteinte », annoncee « deliberee,
			// pas un cas degrade » : elle etait INATTEIGNABLE, et son commentaire
			// est precisement ce qui a dissuade d'aller verifier qui l'appelait.
			// La garde ecrite pour poser l'exposition manuelle etait morte, donc
			// personne ne la posait -- c'est la cause du cas 4.
			if (!cmd || !mDevice || mLumaWrite < 0 || mLumaReadDisabled)
				return;
			NkTextureHandle src = GetAvgLumaTexRHI();
			if (!src.IsValid())
				return;

			// Creation paresseuse des trois cases. 256 octets : un 1x1 RGBA16F
			// tient sur 8, mais les alignements de ligne des dorsales sont plus
			// larges et une case trop juste tronquerait la copie en silence.
			for (int i = 0; i < kLumaReadRing; i++) {
				if (!mLumaReadBuf[i].IsValid()) {
					// NkBufferDesc::Staging, PAS un desc construit a la main : un
					// tampon D3D11 en USAGE_STAGING doit avoir des drapeaux de
					// liaison NULS. Un `NkBufferDesc{}` garde son bind par defaut
					// (0x1) et CreateBuffer rend E_INVALIDARG -- constate par le
					// journal, trois erreurs par frame puis plantage.
					NkBufferDesc bd = NkBufferDesc::Staging(256);
					bd.usage = NkResourceUsage::NK_ResourceUsage_Readback;
					mLumaReadBuf[i] = mDevice->CreateBuffer(bd);
					// Une creation qui echoue ne doit pas etre retentee a chaque
					// frame : on cesse d'essayer et l'affichage reste a « — »,
					// plutot que d'inonder le journal en boucle.
					if (!mLumaReadBuf[i].IsValid()) {
						mLumaReadDisabled = true;
						return;
					}
				}
			}

			const int wr = mLumaReadCursor % kLumaReadRing;
			if (mLumaReadBuf[wr].IsValid()) {
				NkBufferTextureCopyRegion rg{};
				rg.width = 1;
				rg.height = 1;
				cmd->CopyTextureToBuffer(src, mLumaReadBuf[wr], rg);
				if (mLumaReadFilled < kLumaReadRing)
					mLumaReadFilled++;
			}
			mLumaReadCursor = (mLumaReadCursor + 1) % kLumaReadRing;

			// On lit la case ecrite il y a DEUX frames : elle est certainement
			// prete, donc aucun Map bloquant ne peut nous faire attendre. Tant que
			// l'anneau n'est pas rempli, rien a lire -- et surtout rien a inventer.
			if (mLumaReadFilled < kLumaReadRing) {
				mResolvedStaleFrames++;
				return;
			}
			const int rd = mLumaReadCursor % kLumaReadRing;
			if (!mLumaReadBuf[rd].IsValid()) {
				mResolvedStaleFrames++;
				return;
			}
			NkMappedMemory mm = mDevice->MapBuffer(mLumaReadBuf[rd], 0, 8);
			if (!mm.ptr) {
				// La copie peut echouer EN SILENCE cote RHI (garde MSAA). On ne
				// fabrique pas de valeur : on vieillit celle qu'on a.
				mResolvedStaleFrames++;
				return;
			}
			uint16 raw = 0;
			memcpy(&raw, mm.ptr, sizeof(raw));
			mDevice->UnmapBuffer(mLumaReadBuf[rd]);
			const float32 avgLuma = NkHalfToFloat(raw);

			// Meme formule que le tonemap, sinon l'affichage mentirait sur ce que
			// l'image fait reellement.
			float32 expo = mCfg.exposure;
			if (avgLuma > 0.f) {
				const float32 key = mCfg.autoExposureKey;
				float32 autoExp = key / (avgLuma > 0.0001f ? avgLuma : 0.0001f);
				const float32 lo = mCfg.autoExposureMinExp;
				const float32 hi = mCfg.autoExposureMaxExp;
				autoExp = autoExp < lo ? lo : (autoExp > hi ? hi : autoExp);
				float32 k = NkAutoExpStrength(mCfg.autoExposureStrength);
				k = k < 0.f ? 0.f : (k > 1.f ? 1.f : k);
				expo = expo + (autoExp - expo) * k;
			}
			// Jamais 0 : un seuil ancre sur cette valeur partirait a l'infini.
			mResolvedExposure = expo > 0.0001f ? expo : 0.0001f;
			mResolvedValid = true;
			mResolvedStaleFrames = 0;
		}

		bool NkPostProcessStack::ResolvedExposure(float32 *out, bool *stale) const {
			// ── HORS AUTO : LE CPU CONNAIT DEJA LA REPONSE ───────────────────
			// L'exposition effective est celle de la config, immediatement et
			// sans aucun releve. On repond ICI, au point ou la question est
			// POSEE, et non dans le pompage de l'anneau : c'est le seul endroit
			// qui vaut pour TOUS les consommateurs (bright pass, panneau) et a
			// TOUT instant -- y compris a la construction du graphe, qui a lieu
			// hors frame et ne verrait pas une valeur posee par le rendu.
			//
			// CE QUE CE COURT-CIRCUIT CORRIGE, mesure a l'appui (cas 4) : apres
			// extinction de l'auto, mResolvedExposure gardait la derniere valeur
			// relevee (5,1513 sur une scene a ambiance 0,050), mResolvedValid
			// restait vrai, et RIEN ne les rafraichissait ni ne les perimait --
			// mResolvedStaleFrames lui-meme n'est incremente que par le pompage,
			// qui ne tourne plus. Le seuil de bloom s'ancrait donc sur une
			// exposition d'un etat revolu : bloomThr 1,19 au lieu de 6,15, d'ou
			// le cube surexpose et le retour de la bouillie lumineuse.
			if (!IsAutoExposureEnabled()) {
				if (out)
					*out = mCfg.exposure > 0.f ? mCfg.exposure : 1.f;
				// Aucune mesure n'est en vol : il n'y a rien qui puisse perimer.
				if (stale)
					*stale = false;
				return true;
			}
			if (out)
				*out = mResolvedExposure;
			// Deux frames de retard sont NORMALES (c'est l'anneau) ; au-dela, les
			// releves ont cesse d'arriver et l'appelant doit le dire.
			if (stale)
				*stale = mResolvedStaleFrames > kLumaReadRing;
			return mResolvedValid;
		}
	} // namespace renderer
} // namespace nkentseu
