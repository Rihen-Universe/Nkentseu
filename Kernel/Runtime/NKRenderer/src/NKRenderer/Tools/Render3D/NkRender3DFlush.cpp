/**
 * @file NkRender3DFlush.cpp
 * @brief NkRender3D : vidage des files (différé, direct, mouvement, reflets) et réglages du rendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkRender3D.h"
#include "../Shadow/NkShadowSystem.h"
#include "../Shadow/NkVirtualShadowMaps.h"
#include "../Environment/NkEnvironmentSystem.h"
#include "../VoxelAO/NkVoxelAOSystem.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Core/NkRendererConfig.h" // NkUnits() pour triplanar
#include "NKRenderer/Core/NkLightLaw.h"		  // ce qu'une lampe envoie : la meme loi que le rebond
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Materials/NkMatcapLibrary.h"
#include "NKFileSystem/NkFile.h" // tables LTC (Resources/NKRenderer/LUT)
#include "NKRenderer/Core/NkRendererResourcePath.h"
#include "NkRender3D_PBRShaders.inl"
#include "NkDepthSort.h"							   // (sim-cabine, 12/11) le tri stable des dessins
#include "NKRenderer/Tools/PostProcess/NkTAAVersion.h" // (18/11/2026) NkMotionLikeGeometryGL (NK_MOTION_GL_FLIP)
#include "NKRenderer/Tools/PostProcess/NkRenderFilm.h" // (19/11/2026) la gigue des sous-images du mode film
#include "NKRenderer/Tools/PostProcess/NkReadReal.h"   // (23/12/2026) NK_DEFLIGHT_NDCY, sans atof
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h" // les compteurs de la passe miroir, sur la sortie
#include "NKLogger/NkLog.h"
#include <cstring>
#include <algorithm>
#include "NkRender3DInternal.h"

namespace nkentseu {
	namespace renderer {

		// ── Flush ────────────────────────────────────────────────────────────────
		// =====================================================================
		// DEFERRED v1 : G-buffer fill + lighting fullscreen + reste forward.
		// Sequence par frame (RebuildRenderGraph, branche cfg.deferred) :
		//   DeferredGeom -> DeferredLight -> ForwardRest.
		// =====================================================================
		void NkRender3D::FlushDeferredGeometry(NkICommandBuffer *cmd) {
			if (!mInScene || !cmd)
				return;
			if (mDevice && mFramesInFlight > 0)
				mFrameSlot = mDevice->GetFrameIndex() % mFramesInFlight;
			SortDrawCalls();
			UploadUBOs(cmd);

			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("DeferredGeom");
			if (!EnsureDeferredGeomPipeline(rp))
				return;

			cmd->BindGraphicsPipeline(mDeferredGeomPipeline);
			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);

			// Meme ObjBlock 224B que FlushOpaque/RenderShadowPass (linker GL).
			struct ObjBlock {
					NkMat4f model;
					NkMat4f normalMatrix;
					NkVec4f tint;
					float32 metallic;
					float32 roughness;
					float32 aoStrength;
					float32 emissiveStrength;
					float32 normalStrength;
					float32 clearcoat;
					float32 clearcoatRough;
					float32 subsurface;
					NkVec4f subsurfaceColor;
					NkVec4f shadowOverrides;
					NkVec4f triplanarParams;
					// MOUILLAGE (2026-09-06) : Lagarde, « Water drop 3b ». DEUX scalaires
					// suffisent a TOUT l'effet, et c'est un resultat algebrique, pas un
					// raccourci : la formule ne depend de la porosite et du mouillage que
					// par leur PRODUIT (cf. NkWetnessMap.h, temoin (w2)).
					//   .x = wetK   = mouillage x porosite  -> albedo x (1 - 0.8 wetK)
					//                                          rugosite x (1 - 0.4 wetK)
					//   .y = waterK = mouillage x waterLayer -> F0 vers celui de l'eau
					//   .z, .w = reserve (et ce mot est verifie : rien ne les lit)
					// A ZERO la formule est l'IDENTITE EXACTE : une passe qui ne remplit
					// pas ce champ rend exactement l'image d'avant. On se trompe du cote
					// qui laisse voir.
					NkVec4f wetParams;
			};

			static_assert(sizeof(ObjBlock) == 240, "ObjBlock std140 deferred");

			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;

			for (auto &sdc : mOpaque) {
				auto &dc = sdc.dc;
				// PAS de re-cull ici : mOpaque est DEJA culle au Submit. Un double
				// cull avec l'etat camera du moment faisait DISPARAITRE des objets
				// valides selon l'angle de vue (bug panneau, constate DX11).
				if (!AvailableObjects(1u)) {
					logger.Errorf("[NkRender3D] ObjectUBO pool overflow (deferred)\n");
					break;
				}
				NkMaterialInstance *matInst = nullptr;
				if (dc.material.IsValid() && mMat)
					matInst = mMat->GetInstance(dc.material);
				if (!matInst && mMat) {
					if (!mFallbackMatInst.IsValid()) {
						auto *inst = mMat->CreateInstance(mMat->DefaultPBR());
						if (inst)
							mFallbackMatInst = inst->GetHandle();
					}
					matInst = mMat->GetInstance(mFallbackMatInst);
				}

				ObjBlock ob{};
				ob.model = dc.transform;
				ob.normalMatrix = dc.transform.Inverse().Transpose();
				ob.tint = {dc.tint.x, dc.tint.y, dc.tint.z, 1.f};
				ob.metallic = dc.metallic;
				ob.roughness = dc.roughness;
				ob.aoStrength = dc.aoStrength;
				// MOUILLAGE : le drawcall parle en mouillage/porosite/pellicule ;
				// le bloc uniforme ne transporte que les DEUX produits dont la
				// formule depend. Le pincement est ici, une seule fois, du cote
				// ou l'on peut le prouver -- pas dans le nuanceur.
				{
					const float32 w = NkClamp(dc.wetness, 0.f, 1.f);
					ob.wetParams = NkVec4f{w * NkClamp(dc.wetPorosity, 0.f, 1.f), w * NkClamp(dc.waterLayer, 0.f, 1.f),
										   // (09/11/2026) le micro-relief tuile : .z repetitions par unite
										   // d'UV, .w force (0 = rien, le rendu d'avant au pixel pres)
										   dc.detailTiling > 0.f ? dc.detailTiling : 0.f,
										   dc.detailStrength > 0.f ? dc.detailStrength : 0.f};
				}
				// MOUILLAGE : le drawcall parle en mouillage/porosite/pellicule ;
				// le bloc uniforme ne transporte que les DEUX produits dont la
				// formule depend. Le pincement est ici, une seule fois, du cote
				// ou l'on peut le prouver -- pas dans le nuanceur.
				{
					const float32 w = NkClamp(dc.wetness, 0.f, 1.f);
					ob.wetParams = NkVec4f{w * NkClamp(dc.wetPorosity, 0.f, 1.f), w * NkClamp(dc.waterLayer, 0.f, 1.f),
										   // (09/11/2026) le micro-relief tuile : .z repetitions par unite
										   // d'UV, .w force (0 = rien, le rendu d'avant au pixel pres)
										   dc.detailTiling > 0.f ? dc.detailTiling : 0.f,
										   dc.detailStrength > 0.f ? dc.detailStrength : 0.f};
				}
				// MOUILLAGE : le drawcall parle en mouillage/porosite/pellicule ;
				// le bloc uniforme ne transporte que les DEUX produits dont la
				// formule depend. Le pincement est ici, une seule fois, du cote
				// ou l'on peut le prouver -- pas dans le nuanceur.
				{
					const float32 w = NkClamp(dc.wetness, 0.f, 1.f);
					ob.wetParams = NkVec4f{w * NkClamp(dc.wetPorosity, 0.f, 1.f), w * NkClamp(dc.waterLayer, 0.f, 1.f),
										   // (09/11/2026) le micro-relief tuile : .z repetitions par unite
										   // d'UV, .w force (0 = rien, le rendu d'avant au pixel pres)
										   dc.detailTiling > 0.f ? dc.detailTiling : 0.f,
										   dc.detailStrength > 0.f ? dc.detailStrength : 0.f};
				}
				ob.emissiveStrength = 0.f;				 // emissive via materiau (v1)
				ob.normalStrength = matInst ? 1.f : 0.f; // normal map si materiau
				// Meme alimentation que le chemin forward : les deux chemins doivent
				// montrer la meme matiere.
				ob.clearcoat = dc.clearcoat;
				ob.clearcoatRough = dc.clearcoatRough;
				ob.subsurface = dc.subsurface;
				ob.subsurfaceColor = NkVec4f{dc.subsurfaceColor.x, dc.subsurfaceColor.y, dc.subsurfaceColor.z, 1.f};
				ob.shadowOverrides = NkVec4f{1.f, 0.f, 1.f, 0.f};

				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (matInst && matInst->GetDescSet().IsValid()) {
					// Upload UBO/textures de l'instance si dirty : on ne passe PAS
					// par BindInstance (pipeline unique G-buffer) : sans ca les
					// textures ne sont jamais ecrites (albedo blanc, bug panneau).
					mMat->UpdateInstanceDescriptors(matInst);
					cmd->BindDescriptorSet(matInst->GetDescSet(), 2);
				}
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				mObjectDrawIdx++;
			}
			// mInScene reste VRAI : FlushForwardRest termine la frame.
		}

		void NkRender3D::RenderDeferredLighting(NkICommandBuffer *cmd, ::nkentseu::NkTextureHandle texA,
												::nkentseu::NkTextureHandle texN, ::nkentseu::NkTextureHandle texE,
												::nkentseu::NkTextureHandle texD) {
			if (!cmd)
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("DeferredLight");
			if (!EnsureDeferredLightPipeline(rp))
				return;

			// Ecrit les 4 textures du G-buffer dans le set (refait chaque frame,
			// pattern mToneSet du post-process).
			if (mGBufSet.IsValid() && mResources) {
				NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				mDevice->BindTextureSampler(mGBufSet, 0, texA, samp);
				mDevice->BindTextureSampler(mGBufSet, 1, texN, samp);
				mDevice->BindTextureSampler(mGBufSet, 2, texE, samp);
				mDevice->BindTextureSampler(mGBufSet, 3, texD, samp);
			}

			cmd->BindGraphicsPipeline(mDeferredLightPipeline);
			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);
			if (mGBufSet.IsValid())
				cmd->BindDescriptorSet(mGBufSet, 1);

			struct PC {
					float32 invResW, invResH, yFlipUV, _pad;
			} pc;

			// Conventions PAR BACKEND (validees capture) :
			//   GL : sample sans flip, NDC Y = -(uv*2-1) (VS 3D negate + flip codegen)
			//   VK : sample sans flip, NDC Y = +(uv*2-1) (pas de negate VS en SPIRV)
			//   DX : sample FLIPPE,   NDC Y = -(uv*2-1) (VS HLSL negate Y)
			const NkGraphicsApi dApi = mDevice ? mDevice->GetApi() : NkGraphicsApi::NK_GraphicsApi_OpenGL;
			// Metal = Vulkan : memes shaders (meme SPIR-V), memes conventions
			// (viewport reproduit par NkMetalCommandBuffer, 2026-09-30).
			const bool dIsVK =
				(dApi == NkGraphicsApi::NK_GraphicsApi_Vulkan || dApi == NkGraphicsApi::NK_GraphicsApi_Metal);
			const bool dIsDX =
				(dApi == NkGraphicsApi::NK_GraphicsApi_DX11) || (dApi == NkGraphicsApi::NK_GraphicsApi_DX12);
			// VK valide capture : memes conventions que DX (sample flippe +
			// ndcY negatif) : l'essai sample direct donnait l'image inversee.
			// ndcYSign PAR BACKEND (consomme par le shader, pc.invResolution.x) :
			// le VS flippe vUV sur DX pour echantillonner le G-buffer -> le signe
			// NDC s'inverse pour retrouver la position ECRAN. -1 fixe donnait un
			// worldPos MIROITE sur DX -> rayons parasites du spot cookie.
			// pc.invResW = dIsDX ? 1.f : -1.f; // = ndcYSign
			// (23/12/2026) ndcYSign = -1 SOUS DX AUSSI, comme la SSAO (s33b) et le TAA (s34b) de
			// NkPostProcessStack.cpp. Le +1 de DX (23/07, commit 62ff26aac) etait JUSTE a sa date : le generateur HLSL
			// niait alors Y dans les nuanceurs de sommets 3D a attributs (le G-buffer DX etait stocke origine en BAS),
			// et jamais dans ce nuanceur plein ecran. La negation est retiree depuis le 07/09 (NkSLCodeGenHLSL.cpp,
			// « LA NEGATION EST RETIREE ») : le G-buffer DX est stocke origine en HAUT, comme sous Vulkan, et +1
			// reconstruit le MIROIR du monde (reflechi par le plan horizontal de la camera). L'image reste a l'endroit
			// (l'echantillonnage du G-buffer ne depend pas de la negation) : seules les POSITIONS sont fausses, donc
			// les lampes ponctuelles et les projecteurs, les ombres, le speculaire. Calcul hors moteur :
			// outils/simuler_35.py (avant le 07/09 : +1 exact, la mesure du 23/07 ; apres : +1 erreur moyenne 2,14 m,
			// -1 exact). Les conventions ecrites plus haut (« VS HLSL negate Y ») et le commentaire du nuanceur
			// (deferredlight.frag.nksl, « +1 sur DX ») sont PERIMES de la meme facon. Vulkan, Metal et OpenGL : -1,
			// inchanges. NK_DEFLIGHT_NDCY : le signe impose (mesure, contre-epreuve ; NK_DEFLIGHT_NDCY=1 rend
			// l'ancien DX). Absente ou illisible : -1.
			(void)dIsDX;
			static float32 sForcedSign = 0.f;
			static bool sReadSign = false;
			if (!sReadSign) {
				sReadSign = true;
				float32 s = 0.f;
				if (NkReadSignedReal(env::GetEnvVar("NK_DEFLIGHT_NDCY"), s) && s != 0.f)
					sForcedSign = s;
			}
			pc.invResW = (sForcedSign != 0.f) ? sForcedSign : -1.f; // = ndcYSign
			pc.invResH = 0.f;
			pc.yFlipUV = (dIsDX || dIsVK) ? -1.f : 1.f;
			static int sDbg = -1;
			if (sDbg < 0) {
				const char *v = getenv("NK_DEFLIGHT_DEBUG");
				sDbg = (v && v[0]) ? atoi(v) : 0;
			}
			pc._pad = (float32)sDbg; // 1=N, 2=worldPos, 3=albedo (diag)
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		void NkRender3D::FlushForwardRest(NkICommandBuffer *cmd) {
			if (!mInScene || !cmd)
				return;
			NkRenderPassHandle currentRP{};
			if (mGraph)
				currentRP = mGraph->GetPassRenderPass("ForwardRest");

			if (!mSkinned.Empty())
				EnsureSkinPipeline(currentRP);
			if (mDrawSkybox) {
				EnsureSkyboxPipeline(currentRP);
				DrawSkybox(cmd);
				DrawClouds(cmd, currentRP);
			}
			if (mMat)
				mMat->UpdateRenderPass(currentRP);
			if (mPBRPipeline.IsValid())
				cmd->BindGraphicsPipeline(mPBRPipeline);
			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);
			FlushInstanced(cmd);
			FlushSkinned(cmd);
			if (mDrawGrid) {
				EnsureGridPipeline(currentRP);
				DrawGrid(cmd);
				if (gs.IsValid())
					cmd->BindDescriptorSet(gs, 0);
			}
			FlushTransparent(cmd);
			// Overlays : emis ICI seulement si l'ancien chemin est demande. Par defaut
			// ils partent dans la passe Overlay3D, apres le post-process, pour ne pas
			// etre bloomes (cf. SetOverlayAfterPost).
			if (!mPendingMirrorActive && !mOverlayAfterPost)
				FlushDebug(cmd, currentRP, gs);
			mInScene = false;
		}

		// Emet les overlays 3D dans la passe dediee. Le RP est celui d'« Overlay3D » :
		// les pipelines d'overlay sont caches PAR RENDER PASS, il faut donc les creer
		// pour cette passe : c'est ce que font les Ensure*Pipeline appelees par
		// FlushDebug. Sur OpenGL le RP vaut {} et le backend l'ignore, comme ailleurs.
		// =====================================================================
		// VECTEURS DE MOUVEMENT PAR PIXEL (17/09/2026)
		// =====================================================================
		// Voir la declaration dans le .h pour le POURQUOI d'une passe dediee.
		// Ici, trois choses meritent d'etre lues avant de modifier quoi que ce soit.
		//
		// 1. LE PIPELINE EST PARESSEUX, comme celui du PBR et celui du TAA, et pour
		//    la meme raison : Vulkan et DX12 exigent qu'un pipeline soit compatible
		//    avec le render pass de sa cible, et ce render pass n'existe qu'au
		//    PREMIER Execute de la passe -- donc apres Init.
		//
		// 2. RIEN N'EST DESSINE A LA PREMIERE IMAGE. `mHasPrevRenderViewProj` est
		//    faux tant qu'aucune image -1 n'existe. Dessiner quand meme donnerait
		//    un vecteur calcule contre une matrice identite : un deplacement
		//    gigantesque et faux sur tout l'ecran, que le consommateur avalerait
		//    sans aucun moyen de le detecter. La cible reste alors a sa valeur
		//    d'effacement, qui est zero -- c'est-a-dire « rien n'a bouge », le seul
		//    mensonge sur : il est conservateur.
		//
		// 3. LES DEUX MATRICES SONT DE-JITTREES. Un vecteur de mouvement decrit le
		//    deplacement de la GEOMETRIE, pas celui de la grille d'echantillonnage.
		//    Y laisser le jitter ajouterait a chaque vecteur l'ecart entre deux
		//    phases de Halton -- exactement le defaut qui empechait l'accumulation
		//    du TAA de converger, mesure le 17/09 (rapport 0,915 au lieu de 0,126).
		void NkRender3D::FlushMotionVectors(NkICommandBuffer *cmd, NkRenderPassHandle rp, bool foliageMask) {
			if (!cmd || !mDevice || !mMesh)
				return;
			if (!mHasPrevRenderViewProj)
				return; // pas d'image -1 : voir le point 2 ci-dessus

			// (02/12/2026) LE MASQUE DU FEUILLAGE (foliageMask, voir l'en-tete) : deux nuanceurs de
			// plus, MotionMasque (.b = 0) et MotionFeuillage (.b = 1), sur la cible RGBA16F ; les memes matrices, le
			// meme test de profondeur, les memes dessins, le meme vecteur. Sans lui : le chemin d'avant, intact. Un
			// echec (nuanceur ou pipeline) laisse la cible effacee, « rien n'a bouge » (le repli honnete de cette
			// passe).
			if (foliageMask) {
				if (!mMotionMaskTried && mShaderLib) {
					mMotionMaskTried = true;
					const char *names[2] = {"MotionMasque", "MotionFeuillage"};
					for (int32 k = 0; k < 2; ++k) {
						auto prog = mShaderLib->LoadOrCompileVF(names[k], "", "");
						if (prog.IsValid())
							mMotionMaskShader[k] = mShaderLib->GetRHIHandle(prog);
					}
					logger.Info("[NkRender3D] masque du feuillage : nuanceurs valid={0} {1}\n",
								mMotionMaskShader[0].IsValid() ? 1 : 0, mMotionMaskShader[1].IsValid() ? 1 : 0);
				}
				for (int32 k = 0; k < 2; ++k) {
					if (mMotionMaskPipeline[k].IsValid() || !mMotionMaskShader[k].IsValid())
						continue;
					// le pipeline de Motion (voir plus bas, chaque reglage y est justifie), avec le nuanceur du masque
					NkGraphicsPipelineDesc pd;
					pd.shader = mMotionMaskShader[k];
					pd.depthStencil = NkDepthStencilDesc::ReadOnly();
					pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
					pd.rasterizer = NkRasterizerDesc::NoCull();
					pd.blend = NkBlendDesc::Opaque();
					pd.debugName = k ? "MotionFeuillage" : "MotionMasque";
					pd.renderPass = rp;
					pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 128);
					pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
						.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0);
					mMotionMaskPipeline[k] = mDevice->CreateGraphicsPipeline(pd);
					logger.Info("[NkRender3D] masque du feuillage : pipeline {0} valid={1}\n", k,
								mMotionMaskPipeline[k].IsValid() ? 1 : 0);
				}
				if (!mMotionMaskPipeline[0].IsValid() || !mMotionMaskPipeline[1].IsValid())
					return;
			}

			// sans le masque seulement : le nuanceur et le pipeline de Motion (les lignes d'avant, sous ce
			// drapeau) if (!mMotionShader.IsValid() && mShaderLib) { //
			if (!foliageMask && !mMotionShader.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("Motion", "", "");
				if (prog.IsValid())
					mMotionShader = mShaderLib->GetRHIHandle(prog);
				logger.Info("[NkRender3D] Motion shader compile: valid={0}\n", mMotionShader.IsValid() ? 1 : 0);
			}
			// if (!mMotionShader.IsValid()) //
			if (!foliageMask && !mMotionShader.IsValid())
				return;

			// if (!mMotionPipeline.IsValid()) { //
			if (!foliageMask && !mMotionPipeline.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mMotionShader;
				// Profondeur LUE mais pas ECRITE : la passe s'appuie sur le tampon de
				// profondeur deja rempli par Geometry, donc seuls les pixels
				// reellement visibles ecrivent leur vecteur. Sans ce test, une face
				// arriere ecraserait le vecteur de la face avant.
				// `ReadOnly()` dit exactement l'intention et existe deja : test actif,
				// ecriture coupee. La reecrire a la main serait dupliquer une regle.
				pd.depthStencil = NkDepthStencilDesc::ReadOnly();
				// LESS_EQUAL et non LESS : cette passe REDESSINE la meme geometrie
				// avec les MEMES matrices que `Geometry`, donc chaque pixel retombe
				// EXACTEMENT sur la profondeur deja ecrite. Avec un LESS strict, le
				// test echouerait partout et la cible resterait vide -- un zero
				// parfaitement silencieux, et indiscernable de « rien ne bouge ».
				pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
				pd.rasterizer = NkRasterizerDesc::NoCull();
				// (18/11/2026) SOUS OPENGL CE TEST MARCHE, MAIS LA PASSE ETAIT RETOURNEE. On avait
				// ecrit ici (le 18/11, -4) « sous OpenGL ce test ne fait rien » : la cible etait identique avec
				// LESS_EQUAL et avec ALWAYS. Sonde de l'etat GL reel (retiree) : FBO avec la profondeur de Geometry,
				// test actif, LEQUAL, plage 0..1, profondeur remplie. La vraie cause : motion.vert.nksl n'a que des
				// constantes poussees, et le generateur GLSL ne retourne pas (gl_Position.y = -gl_Position.y) un tel
				// nuanceur (heuristique « 2D pur ») : la passe etait rasterisee A L'ENVERS de Geometry, la boite se
				// comparait au ciel (LESS : 15 103 pixels, EQUAL : 0), puis le sol, compare lui aussi au ciel, ecrasait
				// ses vecteurs. D'ou le fantome GL (C7 11,3 %). Correctif : le pragma « @gl-flip-y » dans
				// motion.vert.nksl. NK_MOTION_GL_FLIP=0 : la contre-epreuve, plus bas.
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "MotionVectors";
				pd.renderPass = rp;
				// 128 octets : deux mat4 deja composees cote CPU. Exactement la
				// garantie Vulkan, exactement les root constants DX12 (32 DWORDs).
				// Trois matrices separees en feraient 192 et ne passeraient pas.
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 128);
				pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
					.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0);
				mMotionPipeline = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRender3D] Motion pipeline create: valid={0}\n", mMotionPipeline.IsValid() ? 1 : 0);
			}
			// if (!mMotionPipeline.IsValid()) //
			if (!foliageMask && !mMotionPipeline.IsValid())
				return;

			// cmd->BindGraphicsPipeline(mMotionPipeline); //
			if (!foliageMask)
				cmd->BindGraphicsPipeline(mMotionPipeline);
			int32 boundMask = -1; // le pipeline du masque lie (0, 1), -1 : aucun

			// (17/11/2026) LE JITTER, DANS LES DEUX MATRICES. Le point 3 ci-dessus est vrai pour
			// le VECTEUR, faux pour la RASTERISATION : Geometry a ecrit la profondeur AVEC le jitter, et cette passe la
			// teste en LESS_EQUAL. Dessinee sans jitter, la meme face tombait un sous-pixel a cote, sur une profondeur
			// un peu differente : selon la phase et la pente de la face, le test echouait sur environ la moitie des
			// faces d'un objet mobile (mesure, banc BancTAA camera fixe : boite marquee 15 500 pixels une image, 6 400
			// la suivante ; face et dessus en opposition). Le vecteur restait a zero -- « immobile ».
			// Desormais : courante = la matrice JITTEE (la profondeur de Geometry, exactement) ; precedente = le MEME
			// jitter compose avec la precedente de-jittee. Le jitter est une translation en NDC, la meme des deux
			// cotes : il s'annule dans la difference, le vecteur reste celui de la geometrie (point 3 tenu).
			// NK_MOTION_SANS_JITTER=1 : l'ancien chemin (la contre-epreuve).
			static int sMotionWithoutJitter = -1;
			if (sMotionWithoutJitter < 0) {
				const char *v = getenv("NK_MOTION_SANS_JITTER");
				sMotionWithoutJitter = (v && v[0] == '1') ? 1 : 0;
			}
			NkMat4f vpCur = sMotionWithoutJitter ? mRenderViewProjNoJitter : mRenderViewProj;
			NkMat4f vpPrev =
				sMotionWithoutJitter ? mPrevRenderViewProjNoJitter : mRenderJitter * mPrevRenderViewProjNoJitter;
			// (18/11/2026) LA CONTRE-EPREUVE DU RETOURNEMENT GL (NK_MOTION_GL_FLIP=0) : le nuanceur
			// retourne gl_Position.y sous GL (pragma « @gl-flip-y ») ; Y nie dans les DEUX matrices, la passe retombe a
			// son orientation d'avant, et le vecteur a son Y nie, que le TAA rend en poussant motionYSign = -1
			// (NkPostProcessStack). Chemin d'avant exact, dans le meme binaire. Sans effet hors GL et par defaut.
			if (!NkMotionLikeGeometryGL() && mDevice &&
				mDevice->GetApi() == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL) {
				NkMat4f nieY = NkMat4f::Identity();
				nieY[1][1] = -1.f;
				vpCur = nieY * vpCur;
				vpPrev = nieY * vpPrev;
			}

			uint32 drawn = 0;
			for (const auto &sd : mOpaque) {
				const NkDrawCall3D &dc = sd.dc;
				if (!dc.visible || !dc.mesh.IsValid())
					continue;
				// La pose precedente vient de l'appelant. Absente, l'objet est
				// STATIQUE et son vecteur ne porte que le mouvement de la camera --
				// ce qui est exact, et c'est le cas dominant.
				const NkMat4f &modelPrev = dc.hasPrevTransform ? dc.prevTransform : dc.transform;

				struct PC {
						float32 mvpCur[16];
						float32 mvpPrev[16];
				} pc;

				const NkMat4f mvpCur = vpCur * dc.transform;
				const NkMat4f mvpPrev = vpPrev * modelPrev;
				std::memcpy(pc.mvpCur, &mvpCur, sizeof(pc.mvpCur));
				std::memcpy(pc.mvpPrev, &mvpPrev, sizeof(pc.mvpPrev));
				// (02/12/2026) LE MASQUE DU FEUILLAGE : le gabarit de chaque sous-maillage, choisi comme
				// FlushOpaque et FlushSsrGeo le choisissent (l'emplacement du sous-maillage, sinon le materiau du
				// dessin) ; Foliage -> MotionFeuillage (.b = 1), tout autre -> MotionMasque (.b = 0). Les constantes
				// poussees apres chaque liaison.
				if (foliageMask) {
					NkMaterialInstance *mi = (mMat && dc.material.IsValid()) ? mMat->GetInstance(dc.material) : nullptr;
					auto isLeaf = [this](NkMaterialInstance *x) -> bool {
						return x && mMat &&
							   mMat->GetTemplateType(x->GetTemplate()) == NkMaterialType::NK_MaterialType_Foliage;
					};
					auto bind = [&](int32 k) {
						if (k != boundMask) {
							cmd->BindGraphicsPipeline(mMotionMaskPipeline[k]);
							boundMask = k;
						}
						cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
					};
					mMesh->BindMesh(cmd, dc.mesh);
					if (dc.subMeshIdx == 0xFFFFFFFFu && !dc.materialSlots.Empty() && mMat) {
						const uint32 nSubs = mMesh->GetSubMeshCount(dc.mesh);
						for (uint32 si = 0; si < nSubs; si++) {
							NkMaterialInstance *s = mi;
							if (si < dc.materialSlots.Size() && dc.materialSlots[si].IsValid()) {
								if (NkMaterialInstance *c = mMat->GetInstance(dc.materialSlots[si]))
									s = c;
							}
							bind(isLeaf(s) ? 1 : 0);
							mMesh->DrawSubMesh(cmd, dc.mesh, si);
						}
					} else {
						bind(isLeaf(mi) ? 1 : 0);
						if (dc.subMeshIdx == 0xFFFFFFFFu)
							mMesh->DrawAll(cmd, dc.mesh);
						else
							mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
					}
					drawn++;
					continue;
				}
				cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				drawn++;
			}

			// Trace de demarrage, sur les cinq premieres images et non la premiere
			// seule : a la premiere, cette fonction sort avant d'arriver ici, donc
			// une trace one-shot n'aurait jamais rien imprime du cas nominal.
			static int sDiag = 0;
			if (sDiag < 5) {
				sDiag++;
				logger.Info("[Motion] image={0} opaques={1} dessines={2}\n", sDiag, (uint32)mOpaque.Size(), drawn);
			}
		}

		// =====================================================================
		// (20/11/2026) LA PRE-PASSE DES REFLETS DANS L'ECRAN (voir la declaration)
		// =====================================================================
		// Un dessin est CANDIDAT si le rendu peut lui donner un reflet : un gabarit qui dessine avec le nuanceur PBR
		// (PBR metallique, archviz : la variante PBRSsrP ; les autres n'ont pas la lecture du reflet), et une rugosite
		// qui peut descendre sous 0,8 (le rendu coupe le reflet au-dessus) : celle du dessin (uObj.roughness) ou une
		// carte ORM qui la module (rog = orm.g x uObj.roughness). Les autres gardent l'effacement de la cible : « pas
		// de reflet ».
		void NkRender3D::SetSsrMrt(bool active) {
			mSsrMrt = active;
			if (mMat)
				mMat->SetSsrMrt(active);
		}

		// (02/12/2026) voir la declaration. Les pipelines detruits ici sont tous PARESSEUX (leur Ensure* les
		// recree contre la passe courante : la passe Geometry neuve a une ou deux sorties selon les reflets) ; ceux des
		// ombres, des vecteurs de mouvement, de la selection et des surimpressions vivent dans des passes que la
		// bascule ne change pas.
		void NkRender3D::RebuildForSsr(bool mrt) {
			if (!mDevice)
				return;
			NkPipelineHandle *pipelines[] = {&mPBRPipeline,			 &mPBRBlendPipeline,	  &mPBRBlendBackPipeline,
											 &mSsrGeoPipeline,		 &mSkinPipeline,		  &mInstancePipeline,
											 &mSkyboxPipeline,		 &mGridPipeline,		  &mToonOutlinePipeline,
											 &mDeferredGeomPipeline, &mDeferredLightPipeline, &mSkyboxMiroirPipeline};
			for (NkPipelineHandle *pl : pipelines) {
				if (pl->IsValid())
					mDevice->DestroyPipeline(*pl);
				*pl = {};
			}
			// la variante « PBR » vient d'etre posee ou retiree par NkRendererImpl : le meme appel qu'Init la relit (le
			// cache de la bibliotheque rend le nuanceur deja compile, sans recompiler)
			if (mShaderLib) {
				auto progHandle = mShaderLib->LoadOrCompileVF("PBR", kPBR_VS, kPBR_FS);
				if (progHandle.IsValid())
					mPBRShader = mShaderLib->GetRHIHandle(progHandle);
			}
			mClouds.ResetComposePipeline();
			mRain.ResetPipeline();
			SetSsrMrt(mrt);
			if (mMat)
				mMat->ResetPipelines();
			// les cibles liees a chaque jeu du cycle : a relier (le graphe neuf les recree)
			for (uint32 j = 0; j < kSsrMaxSets; ++j)
				for (uint32 i = 0; i < 4u; ++i)
					mSsrBound[j][i] = {};
			for (uint32 i = 0; i < 4u; ++i)
				mSsrTargets[i] = {};
			mSsrActive = false;
			mSsrGeoActive = false;
			// (02/12/2026) LES LIAISONS 32 A 35 REVIENNENT A LA TEXTURE PAR DEFAUT (celle d'Init), AVANT que le
			// graphe neuf ne detruise les cibles des reflets : NKRHI DX11 garde dans ses jeux emules le pointeur brut
			// de la vue (NkDirectX11Device::UpdateDescriptorSets) ; reflets eteints, plus personne ne les reliait, et
			// le jeu global lie a chaque dessin portait des vues liberees (c22_dx11_b21 s'arretait). Allumes, Flush les
			// relie a l'image suivante (mSsrBound vient d'etre vide).
			if (mSsrBindingsCreated && mResources) {
				const NkTextureHandle white = mResources->GetWhiteTex();
				const NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				if (white.IsValid() && samp.IsValid()) {
					for (uint32 i = 0; i < mGlobalSetRing.Size(); ++i)
						if (mGlobalSetRing[i].IsValid())
							for (uint32 b = 32u; b <= 35u; ++b)
								mDevice->BindTextureSampler(mGlobalSetRing[i], b, white, samp);
					for (uint32 i = 0; i < mGlobalSetMirrorRing.Size(); ++i)
						if (mGlobalSetMirrorRing[i].IsValid())
							for (uint32 b = 32u; b <= 35u; ++b)
								mDevice->BindTextureSampler(mGlobalSetMirrorRing[i], b, white, samp);
				}
			}
		}

		// (Une fonction membre : NkRender3D est l'amie de NkMaterialInstance, qui garde ses parametres prives.)
		void NkRender3D::FlushSsrGeo(NkICommandBuffer *cmd, NkRenderPassHandle rp) {
			if (!cmd || !mDevice || !mMesh || !mMat || !mShaderLib || mWireframe)
				return;
			auto NkSsrGeoCandidat = [](const NkDrawCall3D &dc, NkMaterialInstance *inst,
									   NkMaterialSystem *mat) -> bool {
				if (!inst || !mat)
					return dc.roughness < 0.8f;
				const NkMaterialType t = mat->GetTemplateType(inst->GetTemplate());
				if (t != NkMaterialType::NK_MaterialType_PBR_Metallic && t != NkMaterialType::NK_MaterialType_Archiviz)
					return false;
				if (dc.roughness < 0.8f)
					return true;
				for (const auto &p : inst->mParams)
					if (p.kind == NkMaterialInstance::Param::Kind::NK_Param_Tex && p.name == "orm")
						return true;
				return false;
			};
			// les jeux d'objets de CETTE image (FlushOpaque) : sinon rien (la cible reste « pas de reflet »)
			if (mSsrGeoObjects.Size() != mOpaque.Size() || mOpaque.Empty())
				return;
			if (!mSsrGeoShader.IsValid() && !mSsrGeoFailed) {
				auto prog = mShaderLib->LoadOrCompileVF("PBRSsrGeo", "", "");
				if (prog.IsValid())
					mSsrGeoShader = mShaderLib->GetRHIHandle(prog);
				mSsrGeoFailed = !mSsrGeoShader.IsValid();
				logger.Info("[NkRender3D] pre-passe des reflets, nuanceur PBRSsrGeo : valide={0}\n",
							mSsrGeoShader.IsValid() ? 1 : 0);
			}
			if (!mSsrGeoShader.IsValid())
				return;
			if (!mSsrGeoPipeline.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mSsrGeoShader;
				// la profondeur de Geometry, LUE : le meme nuanceur de sommets la retrouve au bit (LESS_EQUAL), seuls
				// les pixels visibles ecrivent (comme MotionVectors)
				pd.depthStencil = NkDepthStencilDesc::ReadOnly();
				pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PBR_SsrGeo";
				pd.renderPass = rp;
				pd.descriptorSetLayouts.PushBack(mGlobalLayout);
				pd.descriptorSetLayouts.PushBack(mObjectLayout);
				if (mMat->GetInstanceLayout().IsValid())
					pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());
				pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
					.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
					.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
					.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
					.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
					.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
					.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);
				mSsrGeoPipeline = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRender3D] pre-passe des reflets, pipeline : valide={0}\n",
							mSsrGeoPipeline.IsValid() ? 1 : 0);
			}
			if (!mSsrGeoPipeline.IsValid())
				return;
			const NkDescSetHandle gs =
				(mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (!gs.IsValid())
				return;
			cmd->BindGraphicsPipeline(mSsrGeoPipeline);
			cmd->BindDescriptorSet(gs, 0);
			uint32 draws = 0, candidats = 0;
			for (uint32 k = 0; k < mOpaque.Size(); ++k) {
				const NkDescSetHandle os = mSsrGeoObjects[k];
				const NkDrawCall3D &dc = mOpaque[k].dc;
				if (!os.IsValid() || !dc.visible || !dc.mesh.IsValid())
					continue;
				draws++;
				// l'instance comme FlushOpaque la choisit (le repli PBR pour un dessin sans materiau)
				NkMaterialInstance *matInst = dc.material.IsValid() ? mMat->GetInstance(dc.material) : nullptr;
				if (!matInst && mFallbackMatInst.IsValid())
					matInst = mMat->GetInstance(mFallbackMatInst);
				bool boundObject = false, boundMesh = false;
				if (!dc.materialSlots.Empty()) {
					const uint32 nSubs = mMesh->GetSubMeshCount(dc.mesh);
					for (uint32 si = 0; si < nSubs; si++) {
						NkMaterialInstance *sInst = matInst;
						if (si < dc.materialSlots.Size() && dc.materialSlots[si].IsValid()) {
							if (NkMaterialInstance *cand = mMat->GetInstance(dc.materialSlots[si]))
								sInst = cand;
						}
						if (!NkSsrGeoCandidat(dc, sInst, mMat) || !sInst || !mMat->BindInstanceSetOnly(cmd, sInst))
							continue;
						if (!boundObject) {
							cmd->BindDescriptorSet(os, 1);
							boundObject = true;
						}
						if (!boundMesh) {
							mMesh->BindMesh(cmd, dc.mesh);
							boundMesh = true;
						}
						mMesh->DrawSubMesh(cmd, dc.mesh, si);
					}
				} else if (matInst && NkSsrGeoCandidat(dc, matInst, mMat) && mMat->BindInstanceSetOnly(cmd, matInst)) {
					cmd->BindDescriptorSet(os, 1);
					boundObject = true;
					mMesh->BindMesh(cmd, dc.mesh);
					if (dc.subMeshIdx == 0xFFFFFFFFu)
						mMesh->DrawAll(cmd, dc.mesh);
					else
						mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				}
				if (boundObject)
					candidats++;
			}
			// les 5 premieres images (le demarrage), puis une image sur 300 (la scene chargee)
			static uint32 sDiagSsrGeo = 0;
			sDiagSsrGeo++;
			if (sDiagSsrGeo <= 5u || (sDiagSsrGeo % 300u) == 0u)
				logger.Info("[SsrGeo] image={0} opaques={1} dessines={2} candidats={3}\n", sDiagSsrGeo,
							(uint32)mOpaque.Size(), draws, candidats);
		}

		void NkRender3D::FlushOverlay3D(NkICommandBuffer *cmd) {
			if (!mOverlayAfterPost)
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("Overlay3D");
			const NkDescSetHandle gs =
				(mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			// (17/11/2026, temps-reel-realiste) PLUS DE LIAISON DU JEU 0 ICI, AVANT TOUT PIPELINE. Elle prenait la
			// disposition du DERNIER pipeline lie dans le tampon de commandes, celui d'une autre passe. Tant que
			// c'etait le PBR (jeu 0 declare), elle passait par chance ; avec la passe des vecteurs de mouvement juste
			// avant (son pipeline n'a AUCUN jeu), Vulkan plantait : « vkCmdBindDescriptorSets(): firstSet (0) plus
			// descriptorSetCount (1) is greater than setLayoutCount (0) » (couche de validation, 17/11). Elle etait
			// aussi inutile : FlushDebug relie `gs` apres CHAQUE BindGraphicsPipeline.
			FlushDebug(cmd, rp, gs);
		}

		void NkRender3D::Flush(NkICommandBuffer *cmd) {
			if (!mInScene)
				return;
			// CORRECTIF flicker Vulkan : le slot de ring DOIT etre l'index de frame
			// REEL du device (protege par sa fence inFlightFence), pas un compteur
			// independant. Sinon le CPU ecrit (memcpy mappe) un slot d'UBO encore lu
			// par le GPU (frame in-flight) -> uObj.model corrompu -> gl_Position a
			// l'infini -> gros quad noir intermittent. Le device garantit que la
			// frame qui a utilise GetFrameIndex() precedemment est terminee.
			if (mDevice && mFramesInFlight > 0)
				mFrameSlot = mDevice->GetFrameIndex() % mFramesInFlight;
			// (20/11/2026) LES REFLETS DANS L'ECRAN : les cibles de l'image precedente aux bindings 32 a 35 du
			// jeu global du cycle courant, AVANT que le jeu ne soit lie (le ciel, plus bas) ; seulement si elles ont
			// change (une reconstruction du graphe), et jamais dans la passe miroir (son jeu garde la texture par
			// defaut).
			if (mSsrActive && !mPendingMirrorActive && mFrameSlot < mGlobalSetRing.Size() && mFrameSlot < kSsrMaxSets &&
				mResources) {
				const NkDescSetHandle gsSsr = mGlobalSetRing[mFrameSlot];
				for (uint32 i = 0; i < 4u && gsSsr.IsValid(); ++i) {
					if (mSsrBound[mFrameSlot][i].id == mSsrTargets[i].id)
						continue;
					mDevice->BindTextureSampler(gsSsr, 32u + i, mSsrTargets[i], mResources->GetSamplerLinearClamp());
					mSsrBound[mFrameSlot][i] = mSsrTargets[i];
				}
			}
			SortDrawCalls();
			UploadUBOs(cmd);

			// Lazy create du pipeline PBR maintenant qu'on est dans la pass
			// Geometry (RP cible connu via le RenderGraph). Sur OpenGL, le RP
			// retourne {} : pas grave, le backend l'ignore. Sur Vulkan/DX12 il
			// permet la creation d'un pipeline RP-compatible.
			NkRenderPassHandle currentRP{};
			if (mGraph)
				currentRP = mGraph->GetPassRenderPass("Geometry");
			// Override par la passe RT si fournie (planar reflection) : permet
			// de compiler les pipelines materiaux pour le RP du RT avant que
			// Geometry FB existe (1re frame). Si rt_rp et Geometry_rp ont memes
			// formats, les pipelines restent valides pour les deux passes.
			if (!currentRP.IsValid() && mPendingRP.IsValid())
				currentRP = mPendingRP;

			// ── DEBUG triangle minimal (isolation bug PBR Vulkan) ────────────
			// Mode 1 = non-indexed Draw(3). Mode 2 = indexed DrawIndexed(3).
			// Si visible -> pipeline VK basique fonctionne, ajouter UBO/sets.
			if constexpr (kDebugTriangleMode != 0) {
				if (EnsureDebugTriangle(currentRP)) {
					if constexpr (kDebugTriangleMode == 1)
						DebugDrawTriangleNoIdx(cmd);
					else
						DebugDrawTriangleIdx(cmd);
				}
				mInScene = false;
				mFrameSlot = (mFrameSlot + 1) % mFramesInFlight;
				return;
			}

			EnsurePBRPipeline(currentRP);
			// Skinning : cree (lazy) le pipeline skin compatible avec ce RP.
			// No-op si aucun shader skin (build sans assets) ou deja cree.
			if (!mSkinned.Empty())
				EnsureSkinPipeline(currentRP);

			// Instancing GPU 1-draw : EXPÉRIMENTAL (opt-in STRICT NK_INSTANCING_GPU_1DRAW).
			// Le pipeline + shaders compilent sur les 5 backends (pipeline_valid=1) mais
			// la livraison du buffer d'instances (set objet binding 2) ne rend visible
			// que sur Vulkan ; GL/DX n'affichent pas les cubes (binding descriptor à
			// creuser, cf. RenderDoc). Tant que ce n'est pas résolu, le DÉFAUT reste
			// l'expansion object-UBO (N draws) dans FlushInstanced : CORRECTE + éclairée
			// sur tous les backends. NK_INSTANCING_GPU (ancien flag) ne suffit plus pour
			// éviter d'activer le chemin cassé par mégarde.
			{
				static int gpuInst = -1;
				if (gpuInst == -1) {
					const char *v = getenv("NK_INSTANCING_GPU_1DRAW");
					gpuInst = (v && v[0] && v[0] != '0') ? 1 : 0;
				}
				if (gpuInst && !mInstanced.Empty())
					EnsureInstancePipeline(currentRP);
			}

			// Phase N v0.5 : Background HDR skybox. Cree paresseusement le
			// pipeline (RP-compatible) puis draw 1 triangle fullscreen. Doit
			// etre fait AVANT FlushOpaque pour que les objets opaques puissent
			// ecrire leur depth correctement par dessus la skybox (qui a
			// depthWrite=false). Le globalSet du slot frame est bind a
			// l'interieur de DrawSkybox.
			if (mDrawSkybox) {
				EnsureSkyboxPipeline(currentRP);
				DrawSkybox(cmd);
				DrawClouds(cmd, currentRP);
			}

			// Notifie le material system du RP courant (Vulkan compat).
			// UpdateRenderPass invalide les pipelines material si le RP a change
			// (ex: resize swapchain). Idempotent si le RP est identique.
			if (mMat)
				mMat->UpdateRenderPass(currentRP);

			// Le pipeline est desormais lie par draw dans FlushOpaque (multi-materiau).
			// On bind d'abord le pipeline PBR par defaut pour les draws sans materiau.
			// BindGraphicsPipeline doit preceder BindDescriptorSet sur OpenGL (change le VAO).
			if (mPBRPipeline.IsValid())
				cmd->BindGraphicsPipeline(mPBRPipeline);

			// Bind per-frame descriptor set du slot courant. Phase Planar Reflection
			// fix : en mirror pass, bind le ring mirror dedie (UBO Camera mirror
			// avec view + reflectionFlags=1) au lieu du ring main.
			NkDescSetHandle gs;
			if (mPendingMirrorActive) {
				gs = (mFrameSlot < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[mFrameSlot] : NkDescSetHandle{};
			} else {
				gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			}
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);

			// Mode d'affichage wireframe : propage au material system (c'est lui qui binde
			// le pipeline final par BindInstance -> il doit choisir la variante fil-de-fer).
			if (mMat)
				mMat->SetWireframe(mWireframe && !mNgonWire);
			// WIREFRAME N-GON : les maillages ne sont PAS rasterises (ni pleins, ni en fil
			// de fer triangulaire) ; seul le batch d'aretes n-gon est dessine (cf.
			// FlushDebug). C'est la seule facon d'obtenir un fil de fer SANS diagonale :
			// le rasteriseur, lui, ne connait que des triangles.
			// DIAG (NK_WIRE_DRAWDIAG=1) : que reste-t-il RASTERISE en mode fil de fer ?
			{
				static int32 diag = -1;
				if (diag == -1) {
					const char *dv = getenv("NK_WIRE_DRAWDIAG");
					diag = (dv && dv[0] && dv[0] != '0') ? 1 : 0;
				}
				if (diag) {
					static uint32 nD = 0;
					if (nD < 40u)
						logger.Info("[WireRaster] n={0} ngonWire={1} opaque={2} instanced={3} skinned={4} "
									"transparent={5}\n",
									(int32)nD, mNgonWire ? 1 : 0, (int32)mOpaque.Size(), (int32)mInstanced.Size(),
									(int32)mSkinned.Size(), (int32)mTransparent.Size());
					nD++;
				}
			}
			if (!mNgonWire) {
				// CONTOUR TOON : PASSE ECRITE, PAS ENCORE ACTIVE (12 aout).
				// L'idee : la coque est plus grande que l'objet, donc l'objet la
				// recouvre et seul le debordement forme le trait. En pratique le
				// cube ressort MORCELE (captures 110/111) : d'abord parce que ses
				// sommets sont dupliques par face (corrige par l'extrusion
				// radiale), puis pour une raison de PROFONDEUR/winding qui reste a
				// isoler : la coque masque l'objet au lieu de se cacher derriere.
				// A reprendre avec un test simple : coque sans ecriture de
				// profondeur, puis verification du sens de cull sur ce backend.
				// Laisse INACTIF pour ne pas livrer une regression visible.
				// (14/10/2026) ACTIVE, mais seulement pour les instances qui ont
				// DEMANDE un contour (SetOutline : styles cartoon et « Rihen »,
				// NkRenderStyle) -- aucune scene existante ne l'appelle, donc
				// aucune ne change. Mesure : scene « planche » du banc
				// NkRenduLivresProbe, sur spheres (sommets soudes).
				FlushToonOutline(cmd, currentRP, gs);
				if (mPBRPipeline.IsValid())
					cmd->BindGraphicsPipeline(mPBRPipeline);
				if (gs.IsValid())
					cmd->BindDescriptorSet(gs, 0);
				FlushOpaque(cmd);
				FlushInstanced(cmd);
				FlushSkinned(cmd);
			}
			// Grille infinie : APRÈS l'opaque (occlusion correcte par les objets),
			// AVANT le transparent (le transparent se blend par-dessus la grille).
			if (mDrawGrid) {
				EnsureGridPipeline(currentRP);
				DrawGrid(cmd);
				// Le grid a re-bindé son pipeline/PC ; on rétablit le set global 0
				// pour les passes suivantes (transparent/debug le rebindent au besoin).
				if (gs.IsValid())
					cmd->BindDescriptorSet(gs, 0);
			}
			FlushTransparent(cmd);
			// Overlays debug/édition : PAS dans la passe miroir (ce sont des
			// aides d'éditeur, pas du contenu de scène : un reflet ne doit pas
			// les montrer). Accessoirement, FlushDebug décrémente la vie des
			// primitives one-frame et les purge : s'il tournait dans la passe
			// miroir (rendue AVANT la vue principale), il les CONSOMMAIT et la
			// vue principale ne les affichait jamais (bug « cercle vert visible
			// seulement dans le miroir », Demo4/5 surlignage matériau actif).
			// Overlays : emis ICI seulement si l'ancien chemin est demande. Par defaut
			// ils partent dans la passe Overlay3D, apres le post-process, pour ne pas
			// etre bloomes (cf. SetOverlayAfterPost).
			if (!mPendingMirrorActive && !mOverlayAfterPost)
				FlushDebug(cmd, currentRP, gs);
			mInScene = false;

			// NOTE : plus d'auto-avance de mFrameSlot ici. Il est desormais derive
			// de mDevice->GetFrameIndex() au DEBUT de Flush (sync avec la fence du
			// device), ce qui corrige le flicker Vulkan (ecriture d'un slot in-flight).
		}

		void NkRender3D::Flush(NkICommandBuffer *cmd, NkRenderPassHandle renderPass) {
			// Render-to-texture : expose le RP du RT a Flush(cmd) via mPendingRP.
			// Il sera utilise UNIQUEMENT si le Geometry RP du RenderGraph n'est
			// pas encore disponible (FB lazy, 1re frame). Le RT doit avoir des
			// formats compatibles avec Geometry pass (HDR R16G16B16A16 + D32_FLOAT)
			// pour que le pipeline reste utilisable a la 2e passe sans recompile.
			mPendingRP = renderPass;
			Flush(cmd);
			mPendingRP = {};
		}

		// (09/12/2026) la table (A, B) que le traceur integre (NkEnvironmentSystem::SetTracerBrdfTable)
		void NkRender3D::SetTracerBrdfTable(bool tracer) {
			if (mEnv)
				mEnv->SetTracerBrdfTable(tracer);
		}

		void NkRender3D::SetMaterialCollection(NkMaterialCollection *mpc) {
			if (!mpc)
				return;
			const NkBufferHandle ubo = mpc->GetUBO();
			if (!ubo.IsValid())
				return;
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				NkDescSetHandle gs = (i < mGlobalSetRing.Size()) ? mGlobalSetRing[i] : NkDescSetHandle{};
				if (gs.IsValid())
					mDevice->BindUniformBuffer(gs, NkMaterialCollection::kBinding, ubo);
				// Phase Planar Reflection fix 2026-05-24 : aussi bind sur le
				// ring mirror sinon globalTint=undefined -> Layered noir sur VK.
				NkDescSetHandle gsm = (i < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[i] : NkDescSetHandle{};
				if (gsm.IsValid())
					mDevice->BindUniformBuffer(gsm, NkMaterialCollection::kBinding, ubo);
			}
			logger.Info("[NkRender3D] MaterialCollection UBO bind a set=0 binding={0}\n",
						NkMaterialCollection::kBinding);
		}

		// Phase H.6 : bind la texture 3D voxel au binding=27 sur tous les
		// sets du ring. Appele apres Init de Render3D (le pre-bind du Init
		// skip ce binding car mVoxelAO=nullptr a ce moment).
		void NkRender3D::SetVoxelAO(NkVoxelAOSystem *vao) {
			mVoxelAO = vao;
			if (!mVoxelAO)
				return;
			NkTextureHandle tex = mVoxelAO->GetVoxelTexture();
			NkSamplerHandle samp = mVoxelAO->GetVoxelSampler();
			if (!tex.IsValid() || !samp.IsValid())
				return;
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				NkDescSetHandle gs = (i < mGlobalSetRing.Size()) ? mGlobalSetRing[i] : NkDescSetHandle{};
				if (gs.IsValid())
					mDevice->BindTextureSampler(gs, 27, tex, samp);
				// Phase Planar Reflection fix 2026-05-24 : aussi bind sur le
				// ring mirror sinon sample voxel=undefined sur VK.
				NkDescSetHandle gsm = (i < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[i] : NkDescSetHandle{};
				if (gsm.IsValid())
					mDevice->BindTextureSampler(gsm, 27, tex, samp);
			}
			logger.Info("[NkRender3D] VoxelAO texture bind a set=0 binding=27\n");
		}

		// (10/11/2026) LES SONDES D'IRRADIANCE au binding 1 (voir NkRender3D.h), a cote de la grille
		// voxel (27) : les deux vivent ensemble. Une texture invalide les eteint (le volume vide).
		void NkRender3D::SetSondes(NkTextureHandle tex, NkSamplerHandle samp, const NkVec4f &first,
								   const NkVec4f &lastOne, float32 cardSlices, float32 reflets) {
			const bool active = tex.IsValid() && samp.IsValid();
			mActiveProbes = active;
			mProbesCard = active ? cardSlices : 0.f;
			mSondesReflets = active ? reflets : 0.f;
			mSondesTex = active ? tex : NkTextureHandle{};
			mSondesSamp = active ? samp : NkSamplerHandle{};
			mFirstProbe = first;
			mProbesLast = lastOne;
			const NkTextureHandle t1 = active ? tex : mProbesEmpty;
			const NkSamplerHandle s1 = active ? samp : mProbesEmptySamp;
			if (!t1.IsValid() || !s1.IsValid())
				return;
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				NkDescSetHandle gs = (i < mGlobalSetRing.Size()) ? mGlobalSetRing[i] : NkDescSetHandle{};
				if (gs.IsValid())
					mDevice->BindTextureSampler(gs, 1, t1, s1);
				NkDescSetHandle gsm = (i < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[i] : NkDescSetHandle{};
				if (gsm.IsValid())
					mDevice->BindTextureSampler(gsm, 1, t1, s1);
			}
			logger.Info("[NkRender3D] sondes d'irradiance {0} au binding 1\n", active ? "liees" : "deliees");
		}

		// (20/11/2026) LES REFLETS DANS L'ECRAN : retenus ici, lies au debut de Flush (le jeu du cycle courant),
		// ecrits dans l'UBO camera par UploadUBOs. Une cible invalide coupe le reflet (le nuanceur retombe sur les
		// sondes).
		void NkRender3D::SetSsr(const NkTextureHandle targets[4], const NkMat4f &prevViewProj, const NkVec4f &params,
								const NkVec4f &params2) {
			// (01/12/2026) les dorsaux ou les bindings 32 a 35 existent (NkSsrDorsalPossible) ; avant : Vulkan
			// seul
			//   bool ok = mDevice && mDevice->GetApi() == NK_GraphicsApi_Vulkan;
			bool ok =
				mDevice && NkSsrGlobalBindings(mDevice->GetApi(), mSsrBindingsRequested); // la garde du jeu global
			for (uint32 i = 0; i < 4u; ++i) {
				mSsrTargets[i] = targets[i];
				ok = ok && targets[i].IsValid();
			}
			mSsrActive = ok;
			mSsrPrevViewProj = prevViewProj;
			mSsrParams = params;
			mSsrParams2 = params2;
		}

		// (01/12/2026) voir NkRender3D.h : la premiere ligne de pixels en haut (+1) ou en bas (-1, OpenGL)
		float32 NkRender3D::ScreenYSign() const noexcept {
			const auto api = mDevice ? mDevice->GetApi() : ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL;
			const bool originAtTop = (api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Vulkan ||
									  api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Metal ||
									  api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX11 ||
									  api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX12);
			return originAtTop ? +1.f : -1.f;
		}

		// Remplace À CHAUD la boule matcap (binding 28). Permet à l'utilisateur de charger
		// sa propre texture matcap (.exr/.png décodé) et de la changer au runtime.
		void NkRender3D::SetMatcapTexture(NkTextureHandle tex) {
			// Une texture utilisateur est une boule SEULE, pas un atlas 6x5 : le shader
			// doit cesser d'appliquer la transformation de tuile, sinon il n'en lirait
			// qu'un trentieme. C'est le role de mMatcapCustom (-> uCam.viewOpts.x).
			mMatcapCustom = tex.IsValid();
			NkTextureHandle bind = tex.IsValid() ? tex : mMatcapTex; // fallback = atlas genere
			if (!bind.IsValid() || !mResources)
				return;
			NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
			if (!samp.IsValid())
				return;
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				if (i < mGlobalSetRing.Size() && mGlobalSetRing[i].IsValid())
					mDevice->BindTextureSampler(mGlobalSetRing[i], 28, bind, samp);
				if (i < mGlobalSetMirrorRing.Size() && mGlobalSetMirrorRing[i].IsValid())
					mDevice->BindTextureSampler(mGlobalSetMirrorRing[i], 28, bind, samp);
			}
		}

		void NkRender3D::FlushIntoRT(NkICommandBuffer *cmd, NkRenderPassHandle rp, const NkMat4f &mirrorMat,
									 const NkMat4f &mirrorViewProj, const NkVec4f &clipPlane, bool planPbr) {
			if (!mInScene)
				return;
			mPendingMirrorPlan = planPbr; // lu par FlushOpaque, remis a faux plus bas

			// Sauve l'etat de scene pour permettre le Flush principal apres.
			// mObjectDrawIdx avance dans le pool ; on le rewind PAS pour que
			// les UBO de la passe miroir et celle principale ne se chevauchent.
			const bool savedInScene = mInScene;
			const uint32 savedSlot = mFrameSlot;
			const uint32 savedDrawIdx = mObjectDrawIdx;

			// Active le mode mirror : FlushOpaque/Skinned/etc. pre-multiplie chaque
			// transform par mPendingMirror. mPendingMirrorViewProj est upload au
			// CameraUBO pour permettre aux shaders qui en ont besoin (ReflFloor
			// par exemple) de connaitre la projection miroir : mais durant la
			// PASSE MIROIR elle-meme, le sol ne devrait pas etre present.
			mPendingMirror = mirrorMat;
			mPendingMirrorActive = true;
			mPendingMirrorViewProj = mirrorViewProj;
			mPendingClipPlane = clipPlane;
			mPendingRP = rp;

			sDrawMirror = 0; // les compteurs de cette passe
			sMiroirEcartes = 0;
			Flush(cmd);
			// dits une fois, a la premiere passe de cible PBR qui en voit
			static bool sMirrorReported = false;
			if (planPbr && !sMirrorReported && sDrawMirror > 0) {
				sMirrorReported = true;
				NkPrintfOutput("[NkRender3D] PASSE MIROIR : %u dessin(s) ecarte(s) hors du miroir sur %u%s\n",
							   sMiroirEcartes, sDrawMirror,
							   MirrorWithoutCull() ? " (NK_MIROIR_SANS_CULL : aucun)" : "");
			}

			mPendingRP = {};
			mPendingMirror = NkMat4f::Identity();
			mPendingMirrorActive = false;
			mPendingMirrorViewProj = NkMat4f::Identity();
			mPendingClipPlane = {0.f, 0.f, 0.f, 0.f};
			mPendingMirrorPlan = false;

			// Restore l'etat de scene pour que le Flush principal puisse continuer.
			// On garde mObjectDrawIdx avance pour que les UBOs deja ecrits par la
			// passe miroir ne soient pas overwrites par la passe principale (qui
			// est encore en flight cote GPU).
			mInScene = savedInScene;
			mFrameSlot = savedSlot;
			// mObjectDrawIdx reste avance volontairement (cf. ci-dessus).
			(void)savedDrawIdx;
		}
	} // namespace renderer
} // namespace nkentseu
