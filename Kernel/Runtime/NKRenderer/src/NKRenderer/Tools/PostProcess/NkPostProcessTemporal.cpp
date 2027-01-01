/**
 * @file NkPostProcessTemporal.cpp
 * @brief NkPostProcessStack : anticrénelage temporel (TAA, TAAU), résolution et netteté.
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
		// Phase L : TAA (Temporal Anti-Aliasing, 2026-07-30)
		// =====================================================================
		// Active par la config (postProcess.taa) ou l'override NK_TAA (A/B sans
		// recompiler, meme motif que NK_AUTOEXP / NK_HDR_CLAMP).
		static bool NkTAAEnabledEnv(bool fromConfig) {
			static int sInit = 0;
			static bool sHasEnv = false;
			static bool sEnv = false;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_TAA");
				if (v && v[0]) {
					sHasEnv = true;
					sEnv = (v[0] != '0');
				}
			}
			return sHasEnv ? sEnv : fromConfig;
		}

		// Poids de l'historique : plus il est haut, plus l'image est lisse mais
		// plus les objets mobiles trainent. 0.9 = compromis courant (10 % de
		// nouveau par frame -> convergence en ~20 frames).
		static float32 NkTAABlend() {
			static int sInit = 0;
			static float32 sVal = 0.9f;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_TAA_BLEND");
				if (v && v[0])
					sVal = (float32)atof(v);
			}
			return sVal;
		}

		bool NkPostProcessStack::IsTAAEnabled() const {
			// Depend du SHADER et non du pipeline : le graph appelle cette methode au
			// moment ou il se construit, donc AVANT que le pipeline (lazy, RP-compatible
			// avec le framebuffer de la passe) ne puisse exister.
			if (!mShaderTAA.IsValid())
				return false;
			return NkTAAEnabledEnv(mCfg.taa);
		}

		// (02/12/2026) LE TAA DU FEUILLAGE (une demande de Noge, voir l'en-tete) : le bit
		// 8192 des variantes, lu comme RunTAAInPass les lit (la variable posee l'emporte sur la configuration).
		bool NkPostProcessStack::TAAFoliageMask() const {
			if (!IsTAAEnabled() || !NkTAAVersion2())
				return false;
			return NkTaaFoliageMask(NkTaaVariantBits(env::GetEnvVar("NK_TAA_VARIANTE"), mCfg.taaVariants));
		}

		// le pipeline de PP_TAAF : celui de PP_TAA (meme disposition, memes 112 octets), son nuanceur charge a la
		// premiere demande ; un echec (nuanceur absent ou invalide) rend faux et RunTAAInPass garde PP_TAA (jamais un
		// trou)
		bool NkPostProcessStack::EnsureTAAFPipeline(NkRenderPassHandle rp) {
			if (mPipeTAAF.IsValid())
				return true;
			if (!mShaderTAAFEssaye) {
				mShaderTAAFEssaye = true;
				if (mShaderLib) {
					auto prog = mShaderLib->LoadOrCompileVF("PP_TAAF", "", "");
					if (prog.IsValid())
						mShaderTAAF = mShaderLib->GetRHIHandle(prog);
				}
				logger.Info("[NkPostProcessStack] TAA du feuillage (PP_TAAF) : nuanceur valid={0}\n",
							mShaderTAAF.IsValid() ? 1 : 0);
			}
			if (!mShaderTAAF.IsValid() || !mDevice)
				return false;
			NkGraphicsPipelineDesc pd;
			pd.shader = mShaderTAAF;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "PP_TAAF";
			pd.renderPass = rp;
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 112);
			if (mTAALayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mTAALayout);
			mPipeTAAF = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[NkPostProcessStack] TAA du feuillage : pipeline valid={0}\n", mPipeTAAF.IsValid() ? 1 : 0);
			return mPipeTAAF.IsValid();
		}

		bool NkPostProcessStack::EnsureTAAPipeline(NkRenderPassHandle rp) {
			if (mPipeTAA.IsValid())
				return true;
			if (!mShaderTAA.IsValid() || !mDevice)
				return false;

			NkGraphicsPipelineDesc pd;
			pd.shader = mShaderTAA;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "PP_TAA";
			pd.renderPass = rp; // RP de la passe du graph (cf. GetPassRenderPass)
			// 112 octets : mat4 reproj (64) + vec4 p0 + vec4 p1 + vec4 p2 (48).
			// Sous la garantie Vulkan (128) et sous les root constants DX12
			// (32 DWORDs = 128). Il reste donc UN vec4 de marge, pas deux.
			// p1 existe pour DISSOCIER yFlipUV (VS) de ndcYSign (FS) : ces deux
			// valeurs divergent par backend, les confondre cassait GL et DX.
			// p2 porte le signe Y des VECTEURS DE MOUVEMENT, qui est une TROISIEME
			// convention Y, distincte des deux autres -- la cible de mouvement suit
			// le NDC du dorsal sans retournement, ce qui ne coincide ni avec l'UV
			// d'echantillonnage ni avec le NDC reconstruit.
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 112);
			if (mTAALayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mTAALayout);
			mPipeTAA = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[NkPostProcessStack] TAA pipeline (lazy) : valid={0}\n", mPipeTAA.IsValid() ? 1 : 0);
			return mPipeTAA.IsValid();
		}

		bool NkPostProcessStack::RunResolveMSInPass(NkICommandBuffer *cmd, NkTextureHandle colorMS,
													NkTextureHandle depthMS, uint32 samples, NkRenderPassHandle rp) {
			if (!cmd || !mDevice || !colorMS.IsValid() || !depthMS.IsValid() || samples < 2)
				return false;
			if (!mShaderResolveMS.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("PP_ResolveMS", "", "");
				if (prog.IsValid())
					mShaderResolveMS = mShaderLib->GetRHIHandle(prog);
				logger.Info("[NkPostProcessStack] ResolveMS shader : valid={0}\n", mShaderResolveMS.IsValid() ? 1 : 0);
			}
			if (!mShaderResolveMS.IsValid() || !mResolveMSLayout.IsValid())
				return false;
			// le pipeline suit la passe du graphe (son RP change quand le graphe se reconstruit)
			if (mPipeResolveMS.IsValid() && mPipeResolveMSRP.id != rp.id) {
				mDevice->DestroyPipeline(mPipeResolveMS);
				mPipeResolveMS = {};
			}
			if (!mPipeResolveMS.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderResolveMS;
				// la profondeur s'ECRIT (gl_FragDepth) sans test : la cible 1x est effacee juste avant
				pd.depthStencil = NkDepthStencilDesc::Default();
				pd.depthStencil.depthTestEnable = true;
				pd.depthStencil.depthWriteEnable = true;
				pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Always;
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_ResolveMS";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				pd.descriptorSetLayouts.PushBack(mResolveMSLayout);
				mPipeResolveMS = mDevice->CreateGraphicsPipeline(pd);
				mPipeResolveMSRP = rp;
				logger.Info("[NkPostProcessStack] ResolveMS pipeline : valid={0}\n", mPipeResolveMS.IsValid() ? 1 : 0);
			}
			if (!mPipeResolveMS.IsValid())
				return false;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return false;
			NkDescSetHandle set = mResolveMSSets[mResolveMSSetCursor % kResolveMSDescSets];
			mResolveMSSetCursor++;
			if (!set.IsValid())
				return false;
			mDevice->BindTextureSampler(set, 0, colorMS, samp);
			mDevice->BindTextureSampler(set, 1, depthMS, samp);
			cmd->BindGraphicsPipeline(mPipeResolveMS);
			cmd->BindDescriptorSet(set, 0);
			const float32 pc[4] = {(float32)samples, 0.f, 0.f, 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), pc);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		void NkPostProcessStack::RunMotionDebugInPass(NkICommandBuffer *cmd, NkTextureHandle motion,
													  float32 amplification, NkRenderPassHandle rp) {
			if (!cmd || !motion.IsValid() || !mShaderMotionDbg.IsValid() || !mDevice)
				return;
			if (!mPipeMotionDbg.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderMotionDbg;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "MotionDbg";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				if (mMotionDbgLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mMotionDbgLayout);
				mPipeMotionDbg = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkPostProcessStack] MotionDbg pipeline (lazy) : valid={0}\n",
							mPipeMotionDbg.IsValid() ? 1 : 0);
			}
			if (!mPipeMotionDbg.IsValid())
				return;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;
			NkDescSetHandle set = mMotionDbgSets[mMotionDbgSetCursor % kMotionDbgDescSets];
			mMotionDbgSetCursor++;
			if (!set.IsValid())
				return;
			mDevice->BindTextureSampler(set, 0, motion, samp);
			cmd->BindGraphicsPipeline(mPipeMotionDbg);
			cmd->BindDescriptorSet(set, 0);

			struct PC {
					float32 amp, yFlipUV, pad0, pad1;
			} pc;

			pc.amp = amplification;
			// Meme convention que le TAA et que le FXAA : ce qui compte est
			// l'orientation de la TEXTURE LUE, et c'est un transient du graphe,
			// exactement comme ToneLDR. VK retourne, les autres non.
			const NkGraphicsApi api = mDevice ? mDevice->GetApi() : NkGraphicsApi::NK_GraphicsApi_OpenGL;
			pc.yFlipUV = (api == NkGraphicsApi::NK_GraphicsApi_Vulkan || api == NkGraphicsApi::NK_GraphicsApi_Metal)
							 ? -1.f
							 : 1.f;
			// (18/11/2026) 1 = la cible est rangee comme la profondeur (GL, pragma « @gl-flip-y ») :
			// lue a (x, 1 - y), comme dans le TAA, pour que la carte reste a l'endroit. Un exe d'avant pousse 0.
			pc.pad0 = (api == NkGraphicsApi::NK_GraphicsApi_OpenGL && NkMotionLikeGeometryGL()) ? 1.f : 0.f;
			pc.pad1 = 0.f;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		void NkPostProcessStack::RunTAAInPass(NkICommandBuffer *cmd, NkTextureHandle ldrIn, NkTextureHandle histIn,
											  NkTextureHandle depth, const NkMat4f &reproj, bool useHistory,
											  NkRenderPassHandle rp, NkTextureHandle motion) {
			if (!cmd || !ldrIn.IsValid() || !IsTAAEnabled())
				return;
			if (!EnsureTAAPipeline(rp))
				return;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;

			NkDescSetHandle set = mTAASets[mTAASetCursor % kTAADescSets];
			mTAASetCursor++;
			if (!set.IsValid())
				return;
			const bool histOk = useHistory && histIn.IsValid();
			mDevice->BindTextureSampler(set, 0, ldrIn, samp);
			mDevice->BindTextureSampler(set, 1, histOk ? histIn : ldrIn, samp);
			// Profondeur absente (config sans depth) : on binde le LDR pour ne pas
			// laisser un slot non initialise ; le shader verra depth >= 0.9999 comme
			// du ciel et retombera sur l'image courante (donc pas d'accumulation).
			mDevice->BindTextureSampler(set, 2, depth.IsValid() ? depth : ldrIn, samp);
			// binding 3 : les vecteurs de mouvement. Absents, on lie la PROFONDEUR
			// plutot que de laisser le slot vide -- un slot non initialise est un
			// comportement indefini, et sur certains dorsaux une lecture de memoire
			// recyclee. La profondeur relue dans les canaux .rg donne des valeurs
			// proches de 1, tres au-dessus du seuil du nuanceur... c'est pourquoi le
			// nuanceur ne LIT la cible que si `motionOn` vaut 1. Le repli de liaison
			// protege le pipeline, le drapeau protege le calcul : les deux sont
			// necessaires, et aucun ne remplace l'autre.
			const bool motionOk = motion.IsValid();
			mDevice->BindTextureSampler(set, 3, motionOk ? motion : (depth.IsValid() ? depth : ldrIn), samp);

			// (02/12/2026) LE TAA DU FEUILLAGE : les bits des variantes, et leurs deux reglages sous le masque
			// (NkTaaFoliageBits : sans le bit 8192, les bits tels quels). PP_TAAF seulement si la cible du mouvement
			// existe (elle porte alors le masque : NkRendererImpl la cree en RGBA16F sous TAAFoliageMask) et si son
			// pipeline se cree ; sinon PP_TAA, qui ignore le bit 8192 (le TAA d'avant).
			// const int32 bitsTAA = NkTaaFoliageBits(NkTaaVariantBits(...), ...); (01/01/2027) avant la vue immobile
			const char *variantText = env::GetEnvVar("NK_TAA_VARIANTE");
			const bool stillView = NkStillView() && !(variantText && variantText[0]);
			const int32 bitsTAA = NkTaaFoliageBits(
				NkTaaVariantBits(variantText, mCfg.taaVariants) | (stillView ? kNkStillViewTaaBits : 0),
				env::GetEnvVar("NK_TAA_FEUILLAGE_GAMMA"), env::GetEnvVar("NK_TAA_FEUILLAGE_MELANGE"));
			const bool taaFoliage =
				NkTaaFoliageMask(bitsTAA) && motionOk && NkTAAVersion2() && EnsureTAAFPipeline(rp);
			// cmd->BindGraphicsPipeline(mPipeTAA); //
			cmd->BindGraphicsPipeline(taaFoliage ? mPipeTAAF : mPipeTAA);
			cmd->BindDescriptorSet(set, 0);

			struct PC {
					float32 reproj[16];
					float32 blend, yFlipUV, invResW, invResH;		   // p0
					float32 ndcYSign, clampOn, debugMode, motionOn;	   // p1
					float32 motionYSign, motionUVFlip, version, gamma; // p2
			} pc;

			memcpy(pc.reproj, &reproj, sizeof(pc.reproj));
			pc.blend = (histOk && depth.IsValid()) ? NkTAABlend() : 0.f;

			// ── Conventions Y PAR BACKEND ─────────────────────────────────────────
			// Ce sont DEUX quantites distinctes, et les confondre (un seul slot p0.y
			// pour les deux) etait le bug qui cassait l'echantillonnage :
			//   yFlipUV  (VS) : faut-il retourner l'UV pour echantillonner la cible
			//                   LDR ? VK oui, GL et DX non.
			//   ndcYSign (FS) : signe qui relie vUV.y au NDC Y de la frame courante,
			//                   pour reconstruire la position ecran depuis la
			//                   profondeur. DX +1, GL et VK -1.
			//                   (23/12/2026 : PERIME pour DX, -1 ; voir pc.ndcYSign plus bas)
			//
			// ⚠️ yFlipUV suit ExecuteFXAA (`isVK ? -1 : +1`) et NON le deferred
			// lighting, bien que le deferred resolve un probleme voisin : ce qui
			// compte est l'orientation de la TEXTURE LUE, et le FXAA lit exactement
			// la meme (le transient ToneLDR ecrit par la passe PostProcess). Avoir
			// extrapole depuis le deferred donnait -1 sur DX, MESURE FAUX : luminance
			// 97,8 au lieu de 89,2 sur DX11 (image retournee), contre 88,7 avec +1.
			// Verifie sur trois backends : GL +1 / VK -1 / DX +1.
			const NkGraphicsApi api = mDevice ? mDevice->GetApi() : NkGraphicsApi::NK_GraphicsApi_OpenGL;
			const bool isDX = (api == NkGraphicsApi::NK_GraphicsApi_DX11 || api == NkGraphicsApi::NK_GraphicsApi_DX12);
			// ── CE SITE PORTE L'ANCIENNE FORME, ET SA VALEUR EST POURTANT JUSTE ──
			// (17/09/2026). Il ressemble aux quatre autres `isVK ? -1 : +1` du
			// fichier, calibres au temps ou le generateur HLSL niait Y en sortie du
			// nuanceur de sommets. Y appliquer la regle ecrite une fois
			// (`NkOffscreenStoredIsBottomUp`, donc -1 sur DX) a ete ESSAYE, et
			// MESURE : l'accumulation du TAA s'effondre.
			//
			//   rapport d'attenuation, DX11, scene immobile :
			//       yFlipUV = +1 (ici)          -> 0,0567   convergence excellente
			//       yFlipUV = -1 (la regle)     -> 0,744    ne converge plus
			//       OpenGL : 0,0563 dans les deux cas (les deux regles y coincident)
			//
			// POURQUOI. Ce `vUV` ne sert pas a UNE texture mais a TROIS -- `uCurrent`
			// (ToneLDR, ecrit par une passe plein ecran), `uHistory` (ecrit par
			// `ExecuteBlitToRT`, donc avec `isVulkan ? -1 : +1`, soit +1 sur DX) et
			// `uDepth`. Un seul signe pour trois orientations est un COMPROMIS : a
			// +1 la correspondance courant/historique est exacte -- c'est elle qui
			// fait converger -- au prix d'une orientation absolue retournee, que le
			// blit de presentation rattrape.
			//
			// ⚠️ NE PAS « HARMONISER » CE SITE AVEC LES AUTRES SANS DEMELER LE
			// TRIPLET. La bonne correction n'est pas une ligne : c'est d'aligner
			// d'abord les orientations de `uCurrent` et `uHistory`, puis de reprendre
			// ce signe. Une correction en bloc des cinq sites casserait le TAA sur
			// DX11, et la mesure ci-dessus est la pour le prouver a qui essaiera.
			// NK_TAA_YFLIP permet de la refaire en une commande.
			const bool isVK = (api == NkGraphicsApi::NK_GraphicsApi_Vulkan ||
							   api == NkGraphicsApi::NK_GraphicsApi_Metal); // Metal = conventions VK
			pc.yFlipUV = isVK ? -1.f : 1.f;
			// (18/11/2026, temps-reel-realiste) SOUS OPENGL, LA PROFONDEUR EST LUE RETOURNEE (voir plus bas, UVGeo du
			// nuanceur) ET ndcYSign VAUT +1. Le -1 n'avait ete eprouve qu'en mouvement HORIZONTAL, ou ce signe est sans
			// effet. Banc du TAA, mouvement VERTICAL (NK_BANC_TAA_VERTICAL=1), GL, profondeur retournee : ndcYSign -1
			// -> 27,26 dB (FXAA 30,32) ; +1 -> 31,63 dB, C1 a C5 verts (Vulkan 32,44). NK_TAA_GEO_FLIP=0 rend les deux
			// anciens reglages (la contre-epreuve).
			bool flippedGeo = (api == NkGraphicsApi::NK_GraphicsApi_OpenGL);
			if (const char *v = getenv("NK_TAA_GEO_FLIP"))
				if (v[0] == '0')
					flippedGeo = false;
			// pc.ndcYSign = (isDX || flippedGeo) ? 1.f : -1.f; // (avant le 23/12/2026)
			// (23/12/2026) ndcYSign = -1 SOUS DX AUSSI : la meme cause que la SSAO (le meme jour,
			// DrawSSAOPass). Le +1 de DX date du generateur HLSL qui niait Y ; la profondeur DX est rangee origine en
			// HAUT, comme sous Vulkan, et +1 reconstruisait le monde en MIROIR. Immobile, la reprojection est
			// l'identite et le miroir ne change rien (M R M = R) ; en mouvement VERTICAL, le decalage s'appliquait a
			// l'envers. Mesure, banc du TAA (renderdemo --demo=BancTAA, NK_BANC_TAA_VERTICAL=1), DX11 WARP, 480x270,
			// contre la reference sans anticrenelage reduite x2 :
			//   TAA v1 sans clamp (la reprojection seule) : +1 -> 20,54 dB en mouvement ; -1 -> 23,77
			//   TAA v2 (le reglage livre)                  : +1 -> 26,19 dB, papillotement 2,691 ; -1 -> 26,82, 2,456
			//   mouvement HORIZONTAL (le temoin)           : +1 et -1 identiques (M R M = R)
			// NK_TAA_NDCY=1 rend l'ancien DX (la contre-epreuve). OpenGL (flippedGeo) : +1 et Vulkan : -1, inchanges.
			pc.ndcYSign = flippedGeo ? 1.f : -1.f;
			(void)isDX;
			// Overrides de diagnostic : ces deux signes ne se VOIENT pas separement a
			// l'oeil (le clamp de voisinage borne l'erreur), il faut pouvoir les
			// mesurer en A/B. Servent surtout a valider un nouveau backend sans
			// recompiler. Absents = valeurs ci-dessus.
			if (const char *v = getenv("NK_TAA_YFLIP"))
				if (v[0])
					pc.yFlipUV = (float32)atof(v);
			if (const char *v = getenv("NK_TAA_NDCY"))
				if (v[0])
					pc.ndcYSign = (float32)atof(v);
			// Clamp de voisinage : actif par defaut (c'est lui qui tue le ghosting).
			// NK_TAA_CLAMP=0 le desarme, ce qui EXPOSE les erreurs de reprojection
			// qu'il masque autrement -> seul moyen de mesurer les conventions Y.
			pc.clampOn = 1.f;
			if (const char *v = getenv("NK_TAA_CLAMP"))
				if (v[0] && v[0] == '0')
					pc.clampOn = 0.f;
			// Sondes de diagnostic (cf. pp_taa.frag.nksl) : 1 = historique brut
			// reprojete, 2 = historique a l'UV courant, 3 = amplitude du decalage.
			pc.debugMode = 0.f;
			if (const char *v = getenv("NK_TAA_DEBUG"))
				if (v[0])
					pc.debugMode = (float32)atof(v);
			// ── LES VECTEURS DE MOUVEMENT ────────────────────────────────────────
			// `motionOn` n'est vrai que si la cible EXISTE : sans elle, le nuanceur
			// ne doit surtout pas lire le slot de repli (cf. la liaison plus haut).
			pc.motionOn = motionOk ? 1.f : 0.f;
			// (18/11/2026) 2 = la cible est rangee COMME LA PROFONDEUR (sous OpenGL, la passe des
			// vecteurs est desormais retournee comme Geometry : pragma « @gl-flip-y ») ; le nuanceur la lit alors a
			// (x, 1 - y). Un exe d'avant pousse 1 et garde sa lecture. NK_MOTION_GL_FLIP=0 : 1, la contre-epreuve.
			const bool motionLikeGeo =
				motionOk && api == NkGraphicsApi::NK_GraphicsApi_OpenGL && NkMotionLikeGeometryGL();
			if (motionLikeGeo)
				pc.motionOn = 2.f;
			// ── LA TROISIEME CONVENTION Y, ET ELLE SUIT CELLE DES TEXTURES ───────
			// Le vecteur est lu dans une TEXTURE -- la cible `MotionVec`, un
			// transient du graphe comme ToneLDR. Il suit donc la convention
			// d'ECHANTILLONNAGE de cette passe, `yFlipUV`, et NON celle du NDC
			// reconstruit depuis la profondeur.
			//
			// ⚠️ J'AVAIS D'ABORD ECRIT `= ndcYSign`, ET LA MESURE M'A CONTREDIT.
			// Mouvement VERTICAL, clamp desarme, erreur sur l'objet contre une
			// reference sans TAA (17/09) :
			//   OpenGL  : sans vecteurs 1 431 209 | YSIGN=+1 -> 1 334 962 (-6,7 %)
			//                                     | YSIGN=-1 -> 1 430 199 (rien)
			//   DX11 redresse (NK_TAA_YFLIP=-1) :
			//             sans vecteurs 1 831 766 | YSIGN=-1 -> 1 559 882 (-14,8 %)
			//                                     | YSIGN=+1 -> 2 059 030 (pire)
			// Le bon signe vaut +1 la ou `yFlipUV` vaut +1 (GL) et -1 la ou il vaut
			// -1 (DX redresse). C'est `yFlipUV`, pas `ndcYSign`.
			//
			// ⚠️ ET CE CORRECTIF EST BRIDE PAR UN DEFAUT QUI N'EST PAS LE SIEN.
			// Avec la valeur que ce fichier pose aujourd'hui sur DX (`yFlipUV = +1`,
			// mesuree FAUSSE sur cible hors ecran, cf. le canal rendu-temporel R2
			// section 2.5), le mouvement vertical n'est pas corrige sur DX11 : il y
			// est meme legerement degrade. Le benefice vertical des vecteurs y
			// depend donc du reglement du retournement, qui est un autre chantier.
			// NK_TAA_MOTION_YSIGN reste le levier pour refuter tout ceci.
			// La regle mesuree est celle du BLIT VERS L'ECRAN -- `+1 sur OpenGL, -1
			// partout ailleurs` -- et non `yFlipUV` ni `ndcYSign`. Elle se derive :
			// la cible de mouvement est ecrite par une passe GEOMETRIQUE, donc elle
			// porte l'orientation du framebuffer de rendu, celle-la meme que le blit
			// vers l'ecran doit compenser sur DX.
			// (18/11/2026, temps-reel-realiste) LA PROFONDEUR, ELLE, EST RETOURNEE SOUS OPENGL. Par rapport a ToneLDR,
			// a l'historique et aux vecteurs : la sonde 5 du TAA (image 90 du banc) lisait la profondeur des fils du
			// haut en bas et le sol comme du ciel, 4,8 % de pixels reprojetes par leur vecteur contre 49,6 % sous
			// Vulkan et DX11 ; d'ou l'historique en blocs en mouvement. Le nuanceur lit donc uDepth a (x, 1 - y) sous
			// GL (UVGeo, drapeau = signe NEGATIF de p2.y ; NK_TAA_GEO_FLIP=0 = la contre-epreuve). uMotion est a
			// l'endroit (NK_MOTION_DEBUG) : sa lecture, et donc la mesure du signe ci-dessus, ne changent pas (le
			// vertical le confirme : +1 -> 31,63 dB, -1 -> 29,04). Sur GL comme sur Vulkan, motionYSign = ndcYSign.
			// (flippedGeo : pose plus haut.)
			pc.motionYSign = (api == NkGraphicsApi::NK_GraphicsApi_OpenGL) ? 1.f : -1.f;
			// (18/11/2026) le retournement de la passe ne change pas la VALEUR des vecteurs (calculee avant lui)
			// : le signe reste +1 sous GL. La contre-epreuve NK_MOTION_GL_FLIP=0 nie Y dans les matrices de la passe :
			// -1 la rend.
			if (api == NkGraphicsApi::NK_GraphicsApi_OpenGL && !NkMotionLikeGeometryGL())
				pc.motionYSign = -1.f;
			if (const char *v = getenv("NK_TAA_MOTION_YSIGN"))
				if (v[0])
					pc.motionYSign = (float32)atof(v);
			pc.motionUVFlip = 1.f; // libre : cf. la note du nuanceur (hypothese refutee)
			// (17/11/2026) le TAA v2 y lit ses VARIANTES de reglage : 1 + bits (NK_TAA_VARIANTE, outil de mesure ; 1 =
			// aucune) (02/12/2026, D1) la variable posee l'emporte, sinon NkPostConfig::taaVariants
			// (NkPostChoice.h) ; avant :
			//   if (const char *v = getenv("NK_TAA_VARIANTE")) if (v[0]) pc.motionUVFlip = 1.f + (float32)atoi(v);
			// pc.motionUVFlip = 1.f + (float32)NkTaaVariantBits(env::GetEnvVar("NK_TAA_VARIANTE"), mCfg.taaVariants);
			// //
			pc.motionUVFlip =
				1.f + (float32)bitsTAA; // les memes bits, et les reglages du feuillage sous le bit 8192
			if (flippedGeo)
				pc.motionUVFlip = -pc.motionUVFlip;
			// (17/11/2026, temps-reel-realiste) LA VERSION DU TAA (NkTAAVersion.h) : 1 = v2 (boite de variance YCoCg,
			// Catmull-Rom, voisin le plus proche, ciel reprojete, melange pondere ; historique RGBA16F pose par
			// NkRendererImpl.cpp), 0 = v1 (NK_TAA_V1=1, la contre-epreuve). Un exe d'avant pousse 0 ici (ancien _pad1).
			pc.version = NkTAAVersion2() ? 1.f : 0.f;
			// gamma de la boite de variance (0 = le defaut du nuanceur, 1,25) ; NK_TAA_GAMMA pour la regler en A/B
			pc.gamma = 0.f;
			if (const char *v = getenv("NK_TAA_GAMMA"))
				if (v[0])
					pc.gamma = (float32)atof(v);
			pc.invResW = mW > 0 ? 1.f / (float32)mW : 0.f;
			pc.invResH = mH > 0 ? 1.f / (float32)mH : 0.f;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);

			// Trace de demarrage : de quoi verifier d'un coup d'oeil, sur un nouveau
			// backend, que l'historique est bien branche et quelles conventions Y
			// s'appliquent. Les handles distincts confirment que les trois entrees
			// ne pointent pas sur la meme cible.
			//
			// ⚠️ LES CINQ PREMIERES IMAGES, ET NON LA PREMIERE SEULE (17/09/2026).
			// En one-shot, cette trace ne pouvait imprimer QUE `useHistory=0
			// blend=0` : a la premiere image `mTAAHasPrev` est faux PAR
			// CONSTRUCTION, l'accumulation n'ayant pas encore d'image -1. Elle
			// disait donc toujours la meme chose, quel que soit l'etat du moteur,
			// et ne pouvait PAS repondre a la seule question qui compte : « le
			// melange demarre-t-il a l'image suivante ? ». Un instrument qui ne
			// peut rendre qu'une valeur ne distingue rien.
			static int sDiag = 0;
			if (sDiag < 5) {
				sDiag++;
				logger.Info("[TAA] image={7} useHistory={0} blend={1} yFlip={2} ndcY={3} motionOn={8} motionY={9} "
							"geoRetourne={10} | ids ldr={4} hist={5} "
							"depth={6}\n",
							histOk ? 1 : 0, pc.blend, pc.yFlipUV, pc.ndcYSign, (uint32)ldrIn.id, (uint32)histIn.id,
							(uint32)depth.id, sDiag, pc.motionOn, pc.motionYSign, pc.motionUVFlip < 0.f ? 1 : 0);
			}
		}

		// ── (25/11/2026) E1, L'AGRANDISSEMENT TEMPOREL ─────────────────────────────────────
		// Le nuanceur PP_TAAU (Resources/NKRenderer/Shaders/PP_TAAU) ; voir son en-tete pour l'algorithme. Rien de ceci
		// ne s'execute sans NK_AGRANDIR : le TAA natif (RunTAAInPass, PP_TAA) reste le chemin par defaut, intact.
		bool NkPostProcessStack::EnsureTAAUShader() {
			if (mShaderTAAU.IsValid())
				return true;
			if (mShaderTAAUEssaye || !mShaderLib)
				return false;
			mShaderTAAUEssaye = true;
			auto prog = mShaderLib->LoadOrCompileVF("PP_TAAU", "", "");
			if (prog.IsValid())
				mShaderTAAU = mShaderLib->GetRHIHandle(prog);
			logger.Info("[E1] nuanceur PP_TAAU : valid={0}\n", mShaderTAAU.IsValid() ? 1 : 0);
			return mShaderTAAU.IsValid();
		}

		bool NkPostProcessStack::EnsureTAAUPipeline(NkRenderPassHandle rp) {
			if (mPipeTAAU.IsValid())
				return true;
			if (!mShaderTAAU.IsValid() || !mDevice)
				return false;
			NkGraphicsPipelineDesc pd;
			pd.shader = mShaderTAAU;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "PP_TAAU";
			pd.renderPass = rp;
			// 128 octets : mat4 reproj (64) + p0, p1, p2, p3 (64) -- la garantie Vulkan et les 32 DWORDs de DX12,
			// pleins
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 128);
			if (mTAALayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mTAALayout);
			mPipeTAAU = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[E1] pipeline PP_TAAU (lazy) : valid={0}\n", mPipeTAAU.IsValid() ? 1 : 0);
			return mPipeTAAU.IsValid();
		}

		void NkPostProcessStack::RunTAAUInPass(NkICommandBuffer *cmd, NkTextureHandle ldrIn, NkTextureHandle histIn,
											   NkTextureHandle depth, const NkMat4f &reproj, bool useHistory,
											   NkRenderPassHandle rp, NkTextureHandle motion, uint32 renderW,
											   uint32 renderH, float32 gigueNdcX, float32 gigueNdcY) {
			if (!cmd || !ldrIn.IsValid() || !IsTAAEnabled() || renderW == 0u || renderH == 0u)
				return;
			if (!EnsureTAAUShader() || !EnsureTAAUPipeline(rp))
				return;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;
			NkDescSetHandle set = mTAASets[mTAASetCursor % kTAADescSets];
			mTAASetCursor++;
			if (!set.IsValid())
				return;
			const bool histOk = useHistory && histIn.IsValid();
			const bool motionOk = motion.IsValid();
			// les memes liaisons, et les memes replis, que RunTAAInPass
			mDevice->BindTextureSampler(set, 0, ldrIn, samp);
			mDevice->BindTextureSampler(set, 1, histOk ? histIn : ldrIn, samp);
			mDevice->BindTextureSampler(set, 2, depth.IsValid() ? depth : ldrIn, samp);
			mDevice->BindTextureSampler(set, 3, motionOk ? motion : (depth.IsValid() ? depth : ldrIn), samp);
			cmd->BindGraphicsPipeline(mPipeTAAU);
			cmd->BindDescriptorSet(set, 0);

			struct PC {
					float32 reproj[16];
					float32 blend, yFlipUV, invOutputW, invOutputH; // p0
					float32 ndcYSign, rejetOn, kernel, motionOn;	// p1
					float32 motionYSign, variants, free, gamma;		// p2
					float32 invRenderW, invRenderH, gigueU, gigueV; // p3
			} pc;

			static_assert(sizeof(PC) == 128, "E1 : 128 octets de constantes poussees");
			// (02/12/2026) CETTE FONCTION SANS LA BIBLIOTHEQUE C : memory::NkMemCopy au lieu de memcpy ;
			// env::GetEnvVar au lieu de getenv ; NkReadSignedReal (NkReadReal.h, au bit comme atof sur un texte bien
			// forme ; banc banc_lire_reel.cpp) au lieu de atof et atoi. Un texte qui n'est pas un reel laisse la valeur
			// par defaut (atof rendait 0). Les lignes d'avant sont gardees en commentaire a cote de chaque
			// remplacement.
			//   memcpy(pc.reproj, &reproj, sizeof(pc.reproj));
			::nkentseu::memory::NkMemCopy(pc.reproj, &reproj, sizeof(pc.reproj));
			pc.blend = (histOk && depth.IsValid()) ? NkTAABlend() : 0.f;
			// ── LES CONVENTIONS Y : LES VALEURS DE RunTAAInPass, MESUREES LA (voir ses commentaires) ─────────────
			// Les memes entrees (ToneLDR, l'historique recopie par TAA_Store, la profondeur, les vecteurs), donc les
			// memes regles ; toute correction de l'un de ces signes se fait AUX DEUX SITES.
			const NkGraphicsApi api = mDevice ? mDevice->GetApi() : NkGraphicsApi::NK_GraphicsApi_OpenGL;
			const bool isDX = (api == NkGraphicsApi::NK_GraphicsApi_DX11 || api == NkGraphicsApi::NK_GraphicsApi_DX12);
			const bool isVK =
				(api == NkGraphicsApi::NK_GraphicsApi_Vulkan || api == NkGraphicsApi::NK_GraphicsApi_Metal);
			const bool isGL = (api == NkGraphicsApi::NK_GraphicsApi_OpenGL);
			pc.yFlipUV = isVK ? -1.f : 1.f;
			bool flippedGeo = isGL;
			if (const char *v = env::GetEnvVar("NK_TAA_GEO_FLIP")) // avant : getenv
				if (v[0] == '0')
					flippedGeo = false;
			// pc.ndcYSign = (isDX || flippedGeo) ? 1.f : -1.f; // (avant le 23/12/2026)
			// (23/12/2026) -1 sous DX aussi, comme RunTAAInPass (la raison y est ecrite). Ici le signe
			// porte AUSSI la gigue Y (jitterSignY, plus bas) : sous DX, +1 decalait l'echantillon de la gigue a
			// l'envers. Mesure, banc du TAA, NK_AGRANDIR=0,6667 (320x180 calcules, 480x270 affiches), DX11 WARP,
			// vertical :
			//   immobile : +1 -> 25,53 dB ; -1 -> 30,21 | mouvement : 24,45 -> 25,26 | papillotement : 3,116 -> 2,630
			// NK_TAA_NDCY=1 rend l'ancien DX (la contre-epreuve).
			pc.ndcYSign = flippedGeo ? 1.f : -1.f;
			(void)isDX;
			// avant : if (const char *v = getenv("NK_TAA_YFLIP")) if (v[0]) pc.yFlipUV = (float32)atof(v);
			NkReadSignedReal(env::GetEnvVar("NK_TAA_YFLIP"), pc.yFlipUV);
			// avant : if (const char *v = getenv("NK_TAA_NDCY")) if (v[0]) pc.ndcYSign = (float32)atof(v);
			NkReadSignedReal(env::GetEnvVar("NK_TAA_NDCY"), pc.ndcYSign);
			// le rejet par le voisinage : NK_AGRANDIR_SANS_REJET=1 (ou NK_TAA_CLAMP=0) le retire -- la contre-epreuve
			pc.rejetOn = NkUpscaleNoRejection() ? 0.f : 1.f;
			if (const char *v = env::GetEnvVar("NK_TAA_CLAMP")) // avant : getenv
				if (v[0] == '0')
					pc.rejetOn = 0.f;
			pc.kernel = NkUpscaleKernel();
			pc.motionOn = motionOk ? ((isGL && NkMotionLikeGeometryGL()) ? 2.f : 1.f) : 0.f;
			pc.motionYSign = isGL ? 1.f : -1.f;
			if (isGL && !NkMotionLikeGeometryGL())
				pc.motionYSign = -1.f;
			// avant : if (const char *v = getenv("NK_TAA_MOTION_YSIGN")) if (v[0]) pc.motionYSign = (float32)atof(v);
			NkReadSignedReal(env::GetEnvVar("NK_TAA_MOTION_YSIGN"), pc.motionYSign);
			pc.variants = 1.f;
			// avant : if (const char *v = getenv("NK_TAA_VARIANTE")) if (v[0]) pc.variantes = 1.f + (float32)atoi(v);
			// (la partie entiere, comme atoi : « 2,7 » donne 2)
			// (02/12/2026, D1) la variable posee l'emporte, sinon NkPostConfig::taaVariants (NkPostChoice.h) ;
			// avant :
			//   float32 variante = 0.f;
			//   if (NkReadSignedReal(env::GetEnvVar("NK_TAA_VARIANTE"), variante)) pc.variantes = 1.f +
			//   (float32)(int32)variante;
			pc.variants = 1.f + (float32)NkTaaVariantBits(env::GetEnvVar("NK_TAA_VARIANTE"), mCfg.taaVariants);
			if (flippedGeo)
				pc.variants = -pc.variants;
			pc.free = 1.f;
			pc.gamma = 0.f;
			// avant : if (const char *v = getenv("NK_TAA_GAMMA")) if (v[0]) pc.gamma = (float32)atof(v);
			NkReadSignedReal(env::GetEnvVar("NK_TAA_GAMMA"), pc.gamma);
			pc.invOutputW = mW > 0 ? 1.f / (float32)mW : 0.f;
			pc.invOutputH = mH > 0 ? 1.f / (float32)mH : 0.f;
			pc.invRenderW = 1.f / (float32)renderW;
			pc.invRenderH = 1.f / (float32)renderH;
			// LA GIGUE EN UV : le moteur translate le NDC de (gx, gy) ; en UV de cette passe, x : gx / 2 ; y : le NDC
			// se relie a vUV.y par ndcYSign (comme la reprojection du nuanceur), donc ndcYSign x gy / 2.
			// NK_AGRANDIR_GIGUE_Y=-1 inverse ce signe (le levier pour le refuter sur un dorsal neuf).
			float32 jitterSignY = pc.ndcYSign;
			if (const char *v = env::GetEnvVar("NK_AGRANDIR_GIGUE_Y")) // avant : getenv
				if (v[0] == '-')
					jitterSignY = -jitterSignY;
			pc.gigueU = 0.5f * gigueNdcX;
			pc.gigueV = 0.5f * jitterSignY * gigueNdcY;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);

			static int sDiag = 0;
			if (sDiag < 3) {
				sDiag++;
				logger.Info(
					"[E1] image={0} historique={1} rendu {2}x{3} -> affiche {4}x{5} gigue uv ({6}, {7}) noyau {8} "
					"rejet {9} motionOn {10}\n",
					sDiag, histOk ? 1 : 0, renderW, renderH, mW, mH, pc.gigueU, pc.gigueV, pc.kernel, pc.rejetOn,
					pc.motionOn);
			}
		}

		bool NkPostProcessStack::RunSharpenInPass(NkICommandBuffer *cmd, NkTextureHandle src, NkBlitTarget target,
												  NkRenderPassHandle rp, float32 force) {
			if (!cmd || !src.IsValid() || !mDevice)
				return false;
			if (!mSharpenShader.IsValid() && !mSharpenShaderTried && mShaderLib) {
				mSharpenShaderTried = true;
				auto prog = mShaderLib->LoadOrCompileVF("PP_Nettete", "", "");
				if (prog.IsValid())
					mSharpenShader = mShaderLib->GetRHIHandle(prog);
				logger.Info("[E1] nuanceur PP_Nettete : valid={0}\n", mSharpenShader.IsValid() ? 1 : 0);
			}
			if (!mSharpenShader.IsValid() || !mTAALayout.IsValid())
				return false;
			if (!mSharpenPipeline.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mSharpenShader;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_Nettete";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				// la disposition du TAA (quatre echantillonneurs) : la passe n'en lit qu'un, les autres sont lies a la
				// meme source (aucun emplacement laisse vide)
				pd.descriptorSetLayouts.PushBack(mTAALayout);
				mSharpenPipeline = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[E1] pipeline PP_Nettete (lazy) : valid={0}\n", mSharpenPipeline.IsValid() ? 1 : 0);
				if (!mSharpenPipeline.IsValid())
					return false;
			}
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return false;
			NkDescSetHandle set = mTAASets[mTAASetCursor % kTAADescSets];
			mTAASetCursor++;
			if (!set.IsValid())
				return false;
			for (uint32 b = 0; b < 4u; ++b)
				mDevice->BindTextureSampler(set, b, src, samp);
			cmd->BindGraphicsPipeline(mSharpenPipeline);
			cmd->BindDescriptorSet(set, 0);
			// L'ORIENTATION : la regle d'ExecuteBlit, a l'identique (voir son commentaire, « LA REGLE DES DEUX
			// DESTINATIONS ») ; toute correction se fait AUX DEUX SITES.
			const bool toScreen = (target == NkBlitTarget::NK_BlitTarget_Screen);
			const bool pasOpenGL = mDevice->GetApi() != NkGraphicsApi::NK_GraphicsApi_OpenGL;
			const bool isVulkan = (mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Vulkan ||
								   mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Metal);

			struct PC {
					float32 invResW, invResH, yFlipUV, force;
			} pc;

			pc.invResW = 1.0f / (float32)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float32)(mH > 0 ? mH : 1);
			pc.yFlipUV = toScreen ? (pasOpenGL ? -1.f : +1.f) : (isVulkan ? -1.f : +1.f);
			pc.force = force;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}
	} // namespace renderer
} // namespace nkentseu
