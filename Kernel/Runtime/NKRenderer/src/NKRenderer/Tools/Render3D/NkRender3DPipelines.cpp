/**
 * @file NkRender3DPipelines.cpp
 * @brief NkRender3D : les pipelines créés à la demande, le ciel, la grille, le détourage de sélection, le masque et l'encre.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkRender3D.h"
#include "../Shadow/NkShadowSystem.h"
#include "../Shadow/NkVirtualShadowMaps.h"
#include "../Environment/NkEnvironmentSystem.h"
#include "../Environment/NkCloudField.h"
#include "../Environment/NkHorizonHaze.h"
#include "../VoxelAO/NkVoxelAOSystem.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Core/NkRendererConfig.h" // NkUnits() pour triplanar
#include "NKRenderer/Core/NkLightLaw.h"		  // ce qu'une lampe envoie : la meme loi que le rebond
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Materials/NkMatcapLibrary.h"
#include "NKFileSystem/NkFile.h" // tables LTC (Resources/NKRenderer/LUT)
#include "NKRenderer/Core/NkRendererResourcePath.h"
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

		// ── Lazy create du pipeline PBR (Bug fix Vulkan : RP compat) ────────────
		bool NkRender3D::EnsurePBRPipeline(NkRenderPassHandle currentRP) {
			if (!mPBRShader.IsValid())
				return false;

			// Si le pipeline existe deja et est compatible avec le RP courant
			// (meme handle, donc meme format/layout), rien a faire. Cas typique :
			// 2eme frame et plus, le fb cache du graph reutilise le meme RP.
			// Si pipeline existe deja, on le reutilise tel quel. Le projet garantit
			// que tous les RPs ou le PBR est dessine partagent les memes formats
			// (HDR R16G16B16A16 + D32_FLOAT) : Vulkan "render pass compatibility"
			// accepte un pipeline cree pour rt_rp utilise dans Geometry_rp et
			// inversement. Detruire+recreer a chaque changement de RP invalide
			// le cmd buffer en cours (vkCmdPipelineBarrier suivants rejetes →
			// EndCapture ne transitionne plus l'image RT → reflet noir).
			if (mPBRPipeline.IsValid())
				return true;

			NkGraphicsPipelineDesc pd;
			pd.shader = mPBRShader;
			pd.depthStencil = NkDepthStencilDesc::Default(); // depth test enabled
			// D.1 : NoCull tant que les meshes primitifs n'ont pas de winding
			// CCW garanti (le plane par exemple a un winding inverse).
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			// (20/11/2026) la cible des reflets dans l'ecran, ecrite (SetSsrMrt) ; les variantes blendees
			// ci-dessous repartent d'une seule cible (le dorsal complete sans ecriture)
			if (mSsrMrt)
				pd.blend.attachments.PushBack(NkBlendAttachment::Opaque());
			pd.debugName = "PBR_Opaque";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			// set=2 = layout per-instance materiau (UBO + albedo/normal/orm/emissive).
			// Le shader PBR canonical sample tAlbedo dans set=2 binding=3 depuis
			// la migration set=0 -> set=2. Sans ce layout, Vulkan voit le set=2
			// comme non declare -> validation spam + chute FPS massive (mesuree
			// 500 -> 150 fps avant ce fix). mMat->GetInstanceLayout() expose le
			// meme layout que celui utilise par BindInstance().
			if (mMat && mMat->GetInstanceLayout().IsValid())
				pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());

			// Vertex layout : NkVertex3D : pos(vec3), normal(vec3), tangent(vec3),
			//   uv(vec2), uv2(vec2), color(uint32 RGBA8)
			//   Stride = 12+12+12+8+8+4 = 56 bytes
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
				.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
				.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);

			mPBRPipeline = mDevice->CreateGraphicsPipeline(pd);
			// Variante BLENDEE pour les transparents : meme shader/layouts,
			// fusion alpha + profondeur en LECTURE SEULE (ils se placent
			// derriere les opaques sans s'exclure entre eux).
			{
				NkGraphicsPipelineDesc pb = pd;
				pb.blend = NkBlendDesc::Alpha();
				pb.depthStencil = NkDepthStencilDesc::ReadOnly();
				// DEUX PASSES POUR UN OBJET TRANSPARENT : d'abord ce qui est
				// LOIN de l'oeil (faces arriere, cull FRONT), puis ce qui est
				// PRES (faces avant, cull BACK). Sans cet ordre, le NoCull
				// melangeait les faces dans l'ordre arbitraire du buffer
				// d'indices : sur un cube en verre, seule la face avant
				// paraissait exister (« ya que la premiere face qui est
				// invisible... les faces internes non », Rihen, 11 aout).
				// C'est le remede canonique pour un volume convexe.
				pb.rasterizer.cullMode = ::nkentseu::NkCullMode::NK_CullMode_Front;
				pb.debugName = "PBR_BlendBack";
				mPBRBlendBackPipeline = mDevice->CreateGraphicsPipeline(pb);
				pb.rasterizer.cullMode = ::nkentseu::NkCullMode::NK_CullMode_Back;
				pb.debugName = "PBR_Blend";
				mPBRBlendPipeline = mDevice->CreateGraphicsPipeline(pb);
			}
			mPBRPipelineRP = currentRP;
			logger.Info("[NkRender3D] PBR pipeline (lazy) create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mPBRShader.IsValid() ? 1 : 0, mPBRPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mPBRPipeline.IsValid();
		}

		// ── DEFERRED v1 : pipeline G-buffer fill (lazy, RP-compatible) ────────
		// Calque d'EnsurePBRPipeline avec le shader DeferredGeom (MRT 3 cibles).
		// Le blend desc unique s'applique a toutes les cibles (opaque partout).
		bool NkRender3D::EnsureDeferredGeomPipeline(NkRenderPassHandle currentRP) {
			if (mDeferredGeomPipeline.IsValid())
				return true;
			if (!mDeferredGeomShader.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("DeferredGeom", "", "");
				if (prog.IsValid())
					mDeferredGeomShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mDeferredGeomShader.IsValid())
				return false;

			NkGraphicsPipelineDesc pd;
			pd.shader = mDeferredGeomShader;
			pd.depthStencil = NkDepthStencilDesc::Default();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			// MRT : Vulkan (et DX12) exigent UN blend state PAR attachement
			// couleur : avec 1 seul, les cibles 1..2 sont indefinies (VK sombre,
			// DX12 blanc). 3 cibles => 3 blends opaques.
			while (pd.blend.attachments.Size() < 3)
				pd.blend.attachments.PushBack(NkBlendAttachment::Opaque());
			pd.debugName = "Deferred_GBuffer";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			if (mMat && mMat->GetInstanceLayout().IsValid())
				pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
				.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
				.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);
			mDeferredGeomPipeline = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[NkRender3D] DeferredGeom pipeline: shader={0} pipeline={1}\n",
						mDeferredGeomShader.IsValid() ? 1 : 0, mDeferredGeomPipeline.IsValid() ? 1 : 0);
			return mDeferredGeomPipeline.IsValid();
		}

		// ── DEFERRED v1 : pipeline lighting fullscreen (lazy) ─────────────────
		// Layouts [global, gbuf]. Le set gbuf (4 samplers) est alloue ICI
		// (lazy) et re-ecrit chaque frame dans RenderDeferredLighting.
		bool NkRender3D::EnsureDeferredLightPipeline(NkRenderPassHandle currentRP) {
			if (mDeferredLightPipeline.IsValid())
				return true;
			if (!mDeferredLightShader.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("DeferredLight", "", "");
				if (prog.IsValid())
					mDeferredLightShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mDeferredLightShader.IsValid())
				return false;

			if (!mGBufLayout.IsValid()) {
				using RHIStage = ::nkentseu::NkShaderStage;
				NkDescriptorSetLayoutDesc gl;
				gl.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, RHIStage::NK_SLStage_All_Graphics)
					.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						 RHIStage::NK_SLStage_All_Graphics)
					.Add(2, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						 RHIStage::NK_SLStage_All_Graphics)
					.Add(3, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						 RHIStage::NK_SLStage_All_Graphics);
				mGBufLayout = mDevice->CreateDescriptorSetLayout(gl);
				mGBufSet = mDevice->AllocateDescriptorSet(mGBufLayout);
			}

			NkGraphicsPipelineDesc pd;
			pd.shader = mDeferredLightShader;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "Deferred_Lighting";
			pd.renderPass = currentRP;
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mGBufLayout);
			// Fullscreen triangle via gl_VertexID : aucun vertex input.
			mDeferredLightPipeline = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[NkRender3D] DeferredLight pipeline: shader={0} pipeline={1}\n",
						mDeferredLightShader.IsValid() ? 1 : 0, mDeferredLightPipeline.IsValid() ? 1 : 0);
			return mDeferredLightPipeline.IsValid();
		}

		// ── Lazy create du pipeline de skinning GPU ──────────────────────────
		// Calque sur EnsurePBRPipeline mais avec le vertex layout NkVertexSkinned
		// (ajout de aBoneIdx/aBoneWeight) et le shader "Skin". L'UBO de bones
		// est deja lie au set objet (set=1, binding=2) a Init. Memes set layouts
		// que le PBR (global/object/material) -> compatible avec les binds du
		// FlushSkinned (set global + set objet + set materiau fallback).
		bool NkRender3D::EnsureSkinPipeline(NkRenderPassHandle currentRP) {
			if (!mSkinShader.IsValid())
				return false;
			if (mSkinPipeline.IsValid())
				return true;

			NkGraphicsPipelineDesc pd;
			pd.shader = mSkinShader;
			pd.depthStencil = NkDepthStencilDesc::Default();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "Skin_Opaque";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			if (mMat && mMat->GetInstanceLayout().IsValid())
				pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());

			// Vertex layout NkVertexSkinned : NkVertex3D (56o) + boneIdx(vec4,16o)
			//   + boneWeight(vec4,16o). Stride = 88. Les indices sont en float
			//   (RGBA32_FLOAT) pour rester portables cross-backend (cf. struct).
			pd.vertexLayout.AddBinding(0, sizeof(NkVertexSkinned), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
				.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
				.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0)
				// boneIdx/boneWeight : semantiques DX = TEXCOORD2 / TEXCOORD3 (PAS
				// BLENDINDICES/BLENDWEIGHT). Le generateur NkSL->HLSL mappe les inputs
				// @location(6)/@location(7) en TEXCOORD avec index sequentiel apres
				// les uv (uv=TEXCOORD0, uv2=TEXCOORD1, boneIdx=TEXCOORD2, boneWeight=
				// TEXCOORD3). Avec BLENDINDICES/BLENDWEIGHT : DX12 rejette l'input
				// layout (signature VS attend TEXCOORD2/3 -> CreateInputLayout echoue
				// -> modele invisible) et DX11 cree le layout mais lie du vide -> poids
				// de bones = 0 -> wsum~0 -> bind pose (modele NON skinne). VK/GL
				// utilisent les locations, les chaines de semantique sont ignorees.
				.AddAttribute(6, 0, NkVertexFormat::NK_GPUFormat_RGBA32_Float, 56, "TEXCOORD", 2)
				.AddAttribute(7, 0, NkVertexFormat::NK_GPUFormat_RGBA32_Float, 72, "TEXCOORD", 3);

			mSkinPipeline = mDevice->CreateGraphicsPipeline(pd);
			mSkinPipelineRP = currentRP;
			logger.Info("[NkRender3D] Skin pipeline (lazy) create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mSkinShader.IsValid() ? 1 : 0, mSkinPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mSkinPipeline.IsValid();
		}

		// ── Lazy create du pipeline d'instancing GPU ─────────────────────────
		// Calque sur EnsureSkinPipeline mais avec le vertex layout STANDARD
		// (NkVertex3D, sans bones) et le shader "Instanced". Le buffer d'instances
		// est lié au set objet (binding 2). Mêmes set layouts que le PBR/skin.
		bool NkRender3D::EnsureInstancePipeline(NkRenderPassHandle currentRP) {
			if (!mInstanceShader.IsValid())
				return false;
			if (mInstancePipeline.IsValid())
				return true;

			NkGraphicsPipelineDesc pd;
			pd.shader = mInstanceShader;
			pd.depthStencil = NkDepthStencilDesc::Default();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "Instanced_Opaque";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			if (mMat && mMat->GetInstanceLayout().IsValid())
				pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());

			// Vertex layout STANDARD NkVertex3D (56 octets) : identique au PBR.
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
				.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
				.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);

			mInstancePipeline = mDevice->CreateGraphicsPipeline(pd);
			mInstancePipelineRP = currentRP;
			logger.Info(
				"[NkRender3D] Instanced pipeline (lazy) create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
				mInstanceShader.IsValid() ? 1 : 0, mInstancePipeline.IsValid() ? 1 : 0, currentRP.id);
			return mInstancePipeline.IsValid();
		}

		// ── Phase N v0.5 : EnsureSkyboxPipeline (lazy, RP-compatible) ───────
		// Pipeline minimal : pas de VBO (gl_VertexIndex pour 3 verts fullscreen),
		// depth test LEQUAL + depthWrite=false (les objets dessines apres
		// peuvent occlure la skybox sans qu'elle leur barre la route).
		bool NkRender3D::EnsureSkyboxPipeline(NkRenderPassHandle currentRP) {
			if (!mSkyboxShader.IsValid())
				return false;
			// (14/12/2026, rendu-tr-socle, D4) la variante de la passe miroir d'un plan PBR : les memes etats, plus le
			// jeu objet (set 1, ObjectUBO : le plan du dessin). Creee dans la passe miroir (sa passe de rendu), une
			// fois.
			if (mPendingMirrorActive && mPendingMirrorPlan && mSkyboxMiroirShader.IsValid() &&
				!mSkyboxMiroirPipeline.IsValid()) {
				NkGraphicsPipelineDesc pm;
				pm.shader = mSkyboxMiroirShader;
				NkDepthStencilDesc dsm;
				dsm.depthTestEnable = true;
				dsm.depthWriteEnable = false;
				dsm.depthCompareOp = ::nkentseu::NkCompareOp::NK_CompareOp_Less_Equal;
				pm.depthStencil = dsm;
				pm.rasterizer = NkRasterizerDesc::NoCull();
				pm.blend = NkBlendDesc::Opaque();
				pm.debugName = "SkyboxMiroir";
				pm.renderPass = currentRP;
				pm.descriptorSetLayouts.PushBack(mGlobalLayout);
				pm.descriptorSetLayouts.PushBack(mObjectLayout);
				mSkyboxMiroirPipeline = mDevice->CreateGraphicsPipeline(pm);
				logger.Info("[NkRender3D] SkyboxMiroir pipeline create: pipeline_valid={0} rp.id={1}\n",
							mSkyboxMiroirPipeline.IsValid() ? 1 : 0, currentRP.id);
			}
			if (mSkyboxPipeline.IsValid())
				return true;

			NkGraphicsPipelineDesc pd;
			pd.shader = mSkyboxShader;
			// Depth : test LEQUAL pour passer le clear=1.0 du depth buffer,
			// mais pas d'ecriture - les objets opaques garderont leur depth.
			{
				NkDepthStencilDesc ds;
				ds.depthTestEnable = true;
				ds.depthWriteEnable = false;
				ds.depthCompareOp = ::nkentseu::NkCompareOp::NK_CompareOp_Less_Equal;
				pd.depthStencil = ds;
			}
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "Skybox";
			pd.renderPass = currentRP;
			// Set 0 = jeu global (CameraUBO @0 et tEnvPrefilter @9 réutilisés tels quels).
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			// Pas de vertex layout (gl_VertexIndex only dans le vert shader).

			mSkyboxPipeline = mDevice->CreateGraphicsPipeline(pd);
			mSkyboxPipelineRP = currentRP;
			logger.Info("[NkRender3D] Skybox pipeline create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mSkyboxShader.IsValid() ? 1 : 0, mSkyboxPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mSkyboxPipeline.IsValid();
		}

		// Draw 1 triangle fullscreen avec le pipeline Skybox. Doit etre appele
		// dans la passe Geometry, AVANT les drawcalls opaques (pour que le
		// depth=1.0 ecrit par la skybox ne masque pas les objets : bien que
		// depthWrite=false ait neutralise ce risque, garder l'ordre logique).
		void NkRender3D::DrawSkybox(NkICommandBuffer *cmd) {
			if (!mDrawSkybox || !cmd)
				return;
			if (!mSkyboxPipeline.IsValid())
				return;

			// (14/12/2026, rendu-tr-socle, D4) LE CIEL DE LA CIBLE MIROIR D'UN PLAN PBR. Le ciel retourne en Y n'est
			// juste que pour un sol : la cible du marbre du hall (-x 4,31) montrait, derriere les fenetres, le sol du
			// modele de ciel (haut du marbre 0,577 du traceur). La variante SkyboxMiroir retourne la direction par le
			// plan de CE dessin, pose dans un ObjectUBO du pool (colonne 3 de normalMatrix, comme FlushOpaque) : le
			// bloc camera miroir, un par image, ne peut pas porter un plan par cible. NK_MIROIR_CIEL_AVANT=1 : le
			// pipeline d'avant (la contre-epreuve, au bit).
			static const bool sSkyBefore = env::GetEnvVar("NK_MIROIR_CIEL_AVANT") != nullptr;
			const bool cielPlan = mPendingMirrorActive && mPendingMirrorPlan && !sSkyBefore &&
								  mSkyboxMiroirPipeline.IsValid() && mFrameSlot < mUBOObjectPool.Size() &&
								  mFrameSlot < mObjectSetPool.Size() && AvailableObjects(1u);
			// Bind pipeline + global set (CameraUBO + prefilter cubemap).
			// Phase Planar Reflection fix : bind le ring mirror si en mirror pass.
			// cmd->BindGraphicsPipeline(mSkyboxPipeline);
			cmd->BindGraphicsPipeline(cielPlan ? mSkyboxMiroirPipeline : mSkyboxPipeline);
			NkDescSetHandle gs;
			if (mPendingMirrorActive) {
				gs = (mFrameSlot < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[mFrameSlot] : NkDescSetHandle{};
			} else {
				gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			}
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);
			if (cielPlan) {
				// Le bloc objet COMPLET (240 o, comme les autres passes) ; seule la colonne 3 de normalMatrix est lue.
				struct ObjBlockSky {
						NkMat4f model;
						NkMat4f normalMatrix;
						NkVec4f remaining[7];
				};

				static_assert(sizeof(ObjBlockSky) == 240, "ObjBlock std140 du ciel miroir");
				ObjBlockSky ob{};
				ob.model = NkMat4f::Identity();
				ob.normalMatrix = NkMat4f::Identity();
				ob.normalMatrix[3][0] = mPendingClipPlane.x;
				ob.normalMatrix[3][1] = mPendingClipPlane.y;
				ob.normalMatrix[3][2] = mPendingClipPlane.z;
				ob.normalMatrix[3][3] = mPendingClipPlane.w;
				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				mObjectDrawIdx++;
			}

			// 3 vertices, 1 instance (fullscreen triangle sans VBO)
			cmd->Draw(3, 1, 0, 0);
		}

		// ── Nuages en volume ────────────────────────────────────────────────────
		void NkRender3D::TraceClouds(NkICommandBuffer *cmd, NkTextureHandle target, uint32 width, uint32 height,
									 NkRenderPassHandle renderPass) {
			if (!mInScene || !mDrawSkybox || mSkyFromCubemap)
				return;
			NkVolumetricClouds::View view = CloudView();
			view.frame = mTAAJitter ? mCloudFrame++ : 0u; // sans anticrénelage temporel, un décalage fixe : pas de scintillement
			mClouds.Trace(cmd, NkSceneClouds(), mSkyParams, view, target, width, height, renderPass);
		}

		NkVolumetricClouds::View NkRender3D::CloudView() const {
			NkVolumetricClouds::View view;
			view.view = mCtx.camera.GetView();
			view.proj = mCtx.camera.GetProj();
			view.eye = mCtx.camera.GetPosition();
			view.yFlip = ScreenYSign();
			view.time = mCtx.time;
			view.skyIntensity = mSkyIntensity;
			return view;
		}

		void NkRender3D::FollowClouds() {
			const bool shown = mDrawSkybox && !mSkyFromCubemap;
			NkCloudVolume volume = NkSceneClouds();
			if (!shown)
				volume.density = 0.f;
			if (mEnv)
				mEnv->FollowClouds(volume, mCtx.time, mCtx.camera.GetPosition());
			// Le soleil : la plus forte des directionnelles qui descendent. Les autres sont des lumières d'appoint.
			mCloudLight = -1;
			if (!mCloudShadowBound || !volume.Active())
				return;
			float32 strongest = 0.f;
			for (usize i = 0; i < mCtx.lights.Size() && i < 32u; ++i) {
				const NkLightDesc &l = mCtx.lights[i];
				const float32 force = l.intensity * (l.color.x + l.color.y + l.color.z);
				if (l.type == NkLightType::NK_LightType_Directional && l.direction.y < 0.f && l.cookieIdx < 0 &&
					force > strongest) {
					strongest = force;
					mCloudLight = static_cast<int32>(i);
				}
			}
		}

		NkTextureHandle NkRender3D::AcquireCloudShadow() {
			if (mCookie7Used)
				return {};
			const NkTextureHandle map = mClouds.ShadowMap();
			if (map.IsValid() && !mCloudShadowBound) {
				BindCookie(kMaxCookies3D - 1u, map);
				mCloudShadowBound = true;
			}
			return map;
		}

		void NkRender3D::ReleaseCloudShadow() {
			if (mCloudShadowBound)
				BindCookie(kMaxCookies3D - 1u, {});
			mCloudShadowBound = false;
			mCloudLight = -1;
		}

		void NkRender3D::CastCloudShadow(NkICommandBuffer *cmd, NkRenderPassHandle renderPass) {
			if (!mInScene || mCloudLight < 0 || mCloudLight >= static_cast<int32>(mCtx.lights.Size()))
				return;
			const NkCloudSceneLight &light = NkSceneCloudLight();
			mClouds.CastShadow(cmd, NkSceneClouds(), mSkyParams, CloudView(),
							   mCtx.lights[static_cast<usize>(mCloudLight)].direction, light.known ? light.sunPass : 1.f,
							   renderPass);
		}

		void NkRender3D::FollowRain() {
			static const NkRainWeather kDry;
			const NkRainWeather &weather = mRainEnabled ? NkSceneRain() : kDry;
			NkRain::View view;
			view.time = weather.clock >= 0.f ? weather.clock : mCtx.time;
			view.eye = mCtx.camera.GetPosition();
			if (RainPresent()) {
				view.view = mCtx.camera.GetView();
				view.proj = mCtx.camera.GetProj();
				view.yFlip = ScreenYSign();
				const NkCloudVolume &clouds = NkSceneClouds();
				const float32 heading = clouds.windHeading * 0.01745329252f;
				view.wind = {math::NkSin(heading) * clouds.windSpeed, 0.f, math::NkCos(heading) * clouds.windSpeed};
				const NkVec3f horizon = NkFogHorizonColor(mSkyParams);
				view.light = {horizon.x * mSkyIntensity, horizon.y * mSkyIntensity, horizon.z * mSkyIntensity};
			}
			mRain.Prepare(weather, view);
		}

		void NkRender3D::BindRainShelter(bool wanted) {
			if (mCookie6Used || wanted == mRainShelterBound)
				return;
			const NkTextureHandle map = wanted ? mRain.ShelterMap() : NkTextureHandle{};
			BindCookie(kMaxCookies3D - 2u, map, map.IsValid());
			mRainShelterBound = map.IsValid();
		}

		void NkRender3D::CastRainShelter(NkICommandBuffer *cmd) {
			if (mInScene)
				mRain.CastShelter(cmd, *this);
		}

		void NkRender3D::DrawRain(NkICommandBuffer *cmd, NkTextureHandle depth, uint32 width, uint32 height,
								  NkRenderPassHandle renderPass) {
			// La scène est déjà refermée par la géométrie : NkRain garde ce que BeginScene lui a donné.
			mRain.Draw(cmd, depth, width, height, renderPass);
		}

		void NkRender3D::DrawClouds(NkICommandBuffer *cmd, NkRenderPassHandle currentRP) {
			if (mPendingMirrorActive && mPendingRP.IsValid() && !mSkyFromCubemap && NkSceneClouds().Active()) {
				// Un miroir plan garde la caméra et retourne le monde : les nuages s'y marchent à part, sans cible.
				NkVolumetricClouds::View view = CloudView();
				const NkMat4f &m = mPendingMirror;
				const NkVec3f e = view.eye;
				view.mirrored = true;
				view.mirror = m;
				view.eye = {m[0][0] * e.x + m[1][0] * e.y + m[2][0] * e.z + m[3][0],
							m[0][1] * e.x + m[1][1] * e.y + m[2][1] * e.z + m[3][1],
							m[0][2] * e.x + m[1][2] * e.y + m[2][2] * e.z + m[3][2]};
				mClouds.TraceMirror(cmd, NkSceneClouds(), mSkyParams, view, mW, mH, currentRP);
				return;
			}
			// Pas dans une autre vue hors écran : sa caméra n'est pas celle du calcul.
			if (mPendingMirrorActive || mPendingRP.IsValid())
				return;
			mClouds.Compose(cmd, mRenderW > 0u ? mRenderW : mW, mRenderH > 0u ? mRenderH : mH, currentRP);
		}

		// ── Grille infinie style Blender (plan y=0) ─────────────────────────────
		bool NkRender3D::EnsureGridPipeline(NkRenderPassHandle currentRP) {
			if (!mGridShader.IsValid())
				return false;
			if (mGridPipeline.IsValid() && mGridPipelineRP == currentRP)
				return true;
			if (mGridPipeline.IsValid()) {
				mDevice->DestroyPipeline(mGridPipeline);
				mGridPipeline = {};
			}

			NkGraphicsPipelineDesc pd;
			pd.shader = mGridShader;
			// Depth : test LEQUAL (la grille au sol s'affiche sur/à hauteur du sol),
			// pas d'écriture (overlay qui respecte la profondeur des objets opaques).
			{
				NkDepthStencilDesc ds;
				ds.depthTestEnable = true;
				ds.depthWriteEnable = false;
				ds.depthCompareOp = ::nkentseu::NkCompareOp::NK_CompareOp_Less_Equal;
				pd.depthStencil = ds;
			}
			pd.rasterizer = NkRasterizerDesc::NoCull(); // triangle plein-écran, pas de cull
			// MÊME TECHNIQUE QUE LES LIGNES DEBUG (cf. EnsureDebugLinePipeline) :
			// biais négatif, qui tire la grille vers la caméra. Sans lui, une grille
			// à la MÊME hauteur qu'un sol solide (tous deux à y=0, ce qui est le cas
			// exact voulu) se faisait recouvrir par le sol dessiné après elle. On
			// réglait cela en remontant la grille d'un centimètre : mais déplacer la
			// géométrie pour un problème d'affichage fausse le zéro de la scène :
			// les objets posés au sol s'y enfonçaient, et les ombres tombaient sous
			// la surface censée les recevoir.
			pd.rasterizer.depthBiasConst = -1.5f;
			pd.rasterizer.depthBiasSlope = -1.5f;
			// Meme clamp que les lignes debug, meme raison : vue au ras du sol, le
			// gradient de profondeur du quad explose et le terme de pente avec lui.
			pd.rasterizer.depthBiasClamp = -0.001f;
			pd.blend = NkBlendDesc::Alpha(); // fondu de l'intérieur + lignes
			pd.debugName = "InfiniteGrid";
			pd.renderPass = currentRP;
			// Push constant = 6 vec4 (lineColor, cellColor, axisX, axisZ, params, extra).
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkVec4f) * 6);
			pd.descriptorSetLayouts.PushBack(mGlobalLayout); // set 0 = CameraUBO
			// Pas de vertex layout (le quad est généré via gl_VertexID).

			mGridPipeline = mDevice->CreateGraphicsPipeline(pd);
			mGridPipelineRP = currentRP;
			logger.Info("[NkRender3D] Grid pipeline create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mGridShader.IsValid() ? 1 : 0, mGridPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mGridPipeline.IsValid();
		}

		void NkRender3D::DrawGrid(NkICommandBuffer *cmd) {
			if (!mDrawGrid || !cmd || !mGridPipeline.IsValid())
				return;
			cmd->BindGraphicsPipeline(mGridPipeline);

			// Push constant : doit matcher le bloc PC des shaders infinitegrid.*.nksl.
			struct GridPC {
					NkVec4f lineColor;
					NkVec4f cellColor;
					NkVec4f axisXColor;
					NkVec4f axisZColor;
					NkVec4f params; // .x=cellSize .y=majorEvery .z=extent .w=fadeEnd
					NkVec4f extra;	// .x=planeY ; .yzw réservés
			} pc;

			pc.lineColor = mGridParams.lineColor;
			pc.cellColor = mGridParams.cellColor;
			pc.axisXColor = mGridParams.axisXColor;
			pc.axisZColor = mGridParams.axisZColor;
			pc.params = NkVec4f{mGridParams.cellSize, mGridParams.majorEvery, mGridParams.extent, mGridParams.fadeEnd};
			pc.extra = NkVec4f{mGridParams.planeY, mGridParams.showMinor ? 1.f : 0.f, mGridParams.showMajor ? 1.f : 0.f,
							   mGridParams.showAxes ? 1.f : 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(GridPC), &pc);

			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);

			cmd->Draw(3, 1, 0, 0); // 1 triangle plein-écran (reconstruction de rayon)
		}

		// ═════════════════════════════════════════════════════════════════════════
		// Sélection « outline silhouette » façon Blender (post-process edge-detect).
		// Passe 1 (RenderSelectionMask) : objets sélectionnés rendus SEULS en blanc
		//   dans une cible offscreen R8 -> silhouette pleine.
		// Passe 2 (CompositeSelectionOutline) : plein écran, dilatation-différence du
		//   masque -> fin liseré orange composité par-dessus l'image finale.
		// ═════════════════════════════════════════════════════════════════════════
		void NkRender3D::SetSelectionOutline(bool enabled, NkVec4f color, float32 thicknessPx) {
			if (enabled != mSelOutline)
				mSelOutlineGraphDirty = true; // (dé)active les passes -> rebuild du graph
			mSelOutline = enabled;
			mSelOutlineColor = color;
			mSelOutlineThickness = (thicknessPx > 0.f) ? thicknessPx : 1.f;
			if (mSelOutlineThickness > 8.f)
				mSelOutlineThickness = 8.f; // borne raisonnable (rayon de recherche en px)
		}

		void NkRender3D::SubmitSelection(const NkDrawCall3D &dc, bool isActive) {
			if (!dc.mesh.IsValid())
				return;
			mSelection.PushBack(dc);
			// Niveau ecrit dans le masque : 1.0 = ACTIF, 0.5 = selectionne. C'est ce
			// niveau qui permet au shader de contour de distinguer les deux, comme
			// Blender le fait. Un masque binaire ne pouvait pas porter l'information.
			mSelectionActive.PushBack(isActive ? (uint8)1 : (uint8)0);
		}

		// Pipeline MASQUE : shader trivial (VS = viewProj*model, FS = blanc), sans
		// depth (silhouette pleine), NoCull (les deux faces -> masque plein). Set 0 =
		// CameraUBO (même UBO que la scène -> alignement exact) ; model en push const.
		bool NkRender3D::EnsureSelMaskPipeline(NkRenderPassHandle currentRP) {
			if (mSelMaskPipeline.IsValid() && mSelMaskPipelineRP == currentRP)
				return true;
			if (!mShaderLib)
				return false;
			if (!mSelMaskShader.IsValid()) {
				auto prog = mShaderLib->LoadOrCompileVF("SelMask", "", "");
				if (!prog.IsValid()) {
					logger.Errorf("[NkR3D::SelMask] shader compile FAIL\n");
					return false;
				}
				mSelMaskShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mSelMaskShader.IsValid())
				return false;
			if (mSelMaskPipeline.IsValid()) {
				mDevice->DestroyPipeline(mSelMaskPipeline);
				mSelMaskPipeline = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mSelMaskShader;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "SelMask";
			pd.renderPass = currentRP;
			// model (mat4) + level (vec4). La plage DOIT couvrir les deux : declaree a
			// sizeof(NkMat4f) seul, le niveau pousse au-dela de la plage etait rejete et
			// le masque ressortait VIDE : plus aucun lisere, sans le moindre message
			// d'erreur. Toute evolution du push-constant d'un shader doit etre reportee
			// ICI, sous peine d'une disparition silencieuse.
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0,
							   (uint32)(sizeof(NkMat4f) + sizeof(NkVec4f)));
			pd.descriptorSetLayouts.PushBack(mGlobalLayout); // set 0 = CameraUBO
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0);
			mSelMaskPipeline = mDevice->CreateGraphicsPipeline(pd);
			mSelMaskPipelineRP = currentRP;
			logger.Info("[NkRender3D] SelMask pipeline create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mSelMaskShader.IsValid() ? 1 : 0, mSelMaskPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mSelMaskPipeline.IsValid();
		}

		void NkRender3D::RenderSelectionMask(NkICommandBuffer *cmd) {
			if (!cmd || !mSelOutline || mSelection.Empty() || !mMesh)
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("SelectionMask");
			if (!EnsureSelMaskPipeline(rp))
				return;
			cmd->BindGraphicsPipeline(mSelMaskPipeline);
			// set 0 = per-frame (CameraUBO). Même slot que le Flush principal (déjà
			// uploadé cette frame) -> viewProj identique -> masque aligné pixel-exact.
			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);
			for (auto &dc : mSelection) {
				if (!dc.mesh.IsValid())
					continue;

				struct MaskPC {
						NkMat4f model;
						NkVec4f level; // .x = 1.0 (actif) ou 0.5 (selectionne)
				} mpc;

				mpc.model = dc.transform;
				const uint32 di = (uint32)(&dc - mSelection.Data());
				const bool act = (di < (uint32)mSelectionActive.Size()) && mSelectionActive[di] != 0;
				mpc.level = {act ? 1.f : 0.5f, 0.f, 0.f, 0.f};
				cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(mpc), &mpc);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
			}
		}

		// Pipeline OUTLINE : fullscreen triangle (comme Blit/FXAA), lit le masque au
		// binding 0, alpha-blend du liseré sur la cible finale. Layout+set du sampler
		// créés paresseusement ici (dédiés : pas de partage -> pas d'écrasement au
		// Submit sur les backends à commandes différées, cf. NkPostProcessStack).
		bool NkRender3D::EnsureSelOutlinePipeline(NkRenderPassHandle currentRP) {
			if (mSelOutlinePipeline.IsValid() && mSelOutlinePipelineRP == currentRP)
				return true;
			if (!mShaderLib)
				return false;
			if (!mSelOutlineShader.IsValid()) {
				auto prog = mShaderLib->LoadOrCompileVF("SelOutline", "", "");
				if (!prog.IsValid()) {
					logger.Errorf("[NkR3D::SelOutline] shader compile FAIL\n");
					return false;
				}
				mSelOutlineShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mSelOutlineShader.IsValid())
				return false;
			if (!mSelTexLayout.IsValid()) {
				NkDescriptorSetLayoutDesc layout;
				layout.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mSelTexLayout = mDevice->CreateDescriptorSetLayout(layout);
				mSelTexSet = mDevice->AllocateDescriptorSet(mSelTexLayout);
			}
			if (mSelOutlinePipeline.IsValid()) {
				mDevice->DestroyPipeline(mSelOutlinePipeline);
				mSelOutlinePipeline = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mSelOutlineShader;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Alpha(); // liseré composité par dessus l'image finale
			pd.debugName = "SelOutline";
			pd.renderPass = currentRP;
			// params + color : DEUX vec4, pas plus. Sur le chemin OpenGL, au-dela de
			// cette taille les valeurs ne sont pas livrees de facon fiable : le shader
			// derive donc lui-meme la teinte de l'objet actif.
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkVec4f) * 2);
			if (mSelTexLayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mSelTexLayout);
			// Pas de vertex layout (triangle plein-écran généré via gl_VertexID).
			mSelOutlinePipeline = mDevice->CreateGraphicsPipeline(pd);
			mSelOutlinePipelineRP = currentRP;
			logger.Info("[NkRender3D] SelOutline pipeline create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mSelOutlineShader.IsValid() ? 1 : 0, mSelOutlinePipeline.IsValid() ? 1 : 0, currentRP.id);
			return mSelOutlinePipeline.IsValid();
		}

		void NkRender3D::CompositeSelectionOutline(NkICommandBuffer *cmd, NkTextureHandle maskTex) {
			if (!cmd || !mSelOutline || !maskTex.IsValid())
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("SelectionOutline");
			if (!EnsureSelOutlinePipeline(rp))
				return;
			// Filet de sécurité : si aucune propagation de taille n'a eu lieu (mW/mH
			// à 0), l'edge-detect diviserait par 1 -> offsets d'échantillonnage à
			// l'échelle de tout l'écran -> liseré invisible. On retombe alors sur la
			// taille swapchain (== taille de rendu hors mode SetRenderSizeOverride).
			if ((mW == 0 || mH == 0) && mDevice) {
				uint32 sw = mDevice->GetSwapchainWidth();
				uint32 sh = mDevice->GetSwapchainHeight();
				if (sw > 0 && sh > 0) {
					mW = sw;
					mH = sh;
				}
			}
			if (mSelTexSet.IsValid() && mResources) {
				NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				if (samp.IsValid())
					mDevice->BindTextureSampler(mSelTexSet, 0, maskTex, samp);
			}
			cmd->BindGraphicsPipeline(mSelOutlinePipeline);
			if (mSelTexSet.IsValid())
				cmd->BindDescriptorSet(mSelTexSet, 0);

			// yFlipUV : le masque et la cible finale sont des offscreens de MÊME
			// orientation. Sur GL (origine bas-gauche partout) l'UV direct aligne le
			// masque sur la scène ; VK/DX rendent la cible Y-flippée -> flip vertical.
			const bool isGL = mDevice && mDevice->GetApi() == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL;

			struct OutlinePC {
					NkVec4f params; // .x=invResW .y=invResH .z=thicknessPx .w=yFlipUV
					NkVec4f color;	// teinte de base ; le shader en derive l'actif
			} pc;

			pc.params = {1.f / (float32)(mW > 0 ? mW : 1), 1.f / (float32)(mH > 0 ? mH : 1), mSelOutlineThickness,
						 isGL ? 1.f : -1.f};
			pc.color = mSelOutlineColor;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		// ── RENDU DESSINE : L'ENCRE D'ECRAN (07/12/2026) ────────
		// Pourquoi une passe d'ecran et pas la coque inversee (FlushToonOutline) :
		//   1. la coque ne suit pas un bord DECOUPE par alpha : elle extrude la plaque
		//      entiere, le trait dessine le rectangle de la plaque, pas la feuille ;
		//   2. la bibliotheque l'a mesuree a 1-2 px sur des feuilles vues par la
		//      tranche (bord d'encre 0,69 a 0,87, arbre_cartoon.py contour_2d) ;
		//   3. son extrusion RADIALE depuis l'origine du maillage (indispensable aux
		//      cubes) rentre sous un dome dont l'origine est au pied de l'arbre.
		// Le masque ne garde que les pixels VISIBLES des objets a encre (profondeur
		// principale en lecture) : un objet devant coupe le trait comme il le doit.
		bool NkRender3D::EnsureMaskDrawPipeline(NkRenderPassHandle currentRP) {
			if (mMaskDrawPipeline.IsValid() && mMaskDrawRP == currentRP)
				return true;
			if (!mShaderLib || !mMat)
				return false;
			if (!mMaskDrawShader.IsValid()) {
				auto prog = mShaderLib->LoadOrCompileVF("DessinMasque", "", "");
				if (!prog.IsValid()) {
					logger.Errorf("[NkR3D::DessinMasque] shader compile FAIL\n");
					return false;
				}
				mMaskDrawShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mMaskDrawShader.IsValid())
				return false;
			if (mMaskDrawPipeline.IsValid()) {
				mDevice->DestroyPipeline(mMaskDrawPipeline);
				mMaskDrawPipeline = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mMaskDrawShader;
			// Profondeur PRINCIPALE en lecture (comme MotionVectors) : LEQUAL, sans
			// ecriture ; le sommet est tire d'un epsilon vers la camera (dessinmasque.vert).
			pd.depthStencil = NkDepthStencilDesc::ReadOnly();
			pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
			// Sans cull : les gabarits Toon sont sans cull (NkMaterialSystem, reg) et une
			// plaque de feuilles se voit des deux cotes.
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "DessinMasque";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout()); // jeu 2 du Toon (ToonUBO, tAlbedo)
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0);
			mMaskDrawPipeline = mDevice->CreateGraphicsPipeline(pd);
			mMaskDrawRP = currentRP;
			logger.Info("[NkRender3D] DessinMasque pipeline create: shader_valid={0} pipeline_valid={1}\n",
						mMaskDrawShader.IsValid() ? 1 : 0, mMaskDrawPipeline.IsValid() ? 1 : 0);
			return mMaskDrawPipeline.IsValid();
		}

		void NkRender3D::RenderDrawingMask(NkICommandBuffer *cmd) {
			if (!cmd || !mDrawingActive || !mMat || !mMesh || mOpaque.Empty())
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("DessinMasque");
			if (!EnsureMaskDrawPipeline(rp))
				return;
			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;
			cmd->BindGraphicsPipeline(mMaskDrawPipeline);
			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);
			for (auto &sdc : mOpaque) {
				auto &dc = sdc.dc;
				NkMaterialInstance *mi = dc.material.IsValid() ? mMat->GetInstance(dc.material) : nullptr;
				if (!mi || mMat->InstanceInkPx(mi) <= 0.f || !mi->GetDescSet().IsValid())
					continue;
				if (!AvailableObjects(1u))
					break;

				// Le bloc objet COMPLET (240 o, comme les autres passes) : seuls model et
				// normalMatrix sont lus, le reste est ecrit a zero plutot que laisse a
				// l'appreciation d'une mise a jour partielle de tampon constant.
				struct ObjBlockDrawing {
						NkMat4f model;
						NkMat4f normalMatrix;
						NkVec4f remaining[7];
				};

				static_assert(sizeof(ObjBlockDrawing) == 240, "ObjBlock std140 masque d'encre");
				ObjBlockDrawing ob{};
				ob.model = dc.transform;
				ob.normalMatrix = dc.transform.Inverse().Transpose();
				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				cmd->BindDescriptorSet(mi->GetDescSet(), 2);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				mObjectDrawIdx++;
			}
		}

		bool NkRender3D::EnsureInkDrawPipeline(NkRenderPassHandle currentRP) {
			if (mInkDrawPipeline.IsValid() && mInkDrawRP == currentRP)
				return true;
			if (!mShaderLib)
				return false;
			if (!mInkDrawShader.IsValid()) {
				auto prog = mShaderLib->LoadOrCompileVF("DessinEncre", "", "");
				if (!prog.IsValid()) {
					logger.Errorf("[NkR3D::DessinEncre] shader compile FAIL\n");
					return false;
				}
				mInkDrawShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mInkDrawShader.IsValid())
				return false;
			if (!mDrawTexLayout.IsValid()) {
				NkDescriptorSetLayoutDesc layout;
				layout.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mDrawTexLayout = mDevice->CreateDescriptorSetLayout(layout);
				mDrawTexSet = mDevice->AllocateDescriptorSet(mDrawTexLayout);
			}
			if (mInkDrawPipeline.IsValid()) {
				mDevice->DestroyPipeline(mInkDrawPipeline);
				mInkDrawPipeline = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mInkDrawShader;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			// Le trait REMPLACE le pixel (aplat d'encre) ; hors trait, le fragment est ecarte.
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "DessinEncre";
			pd.renderPass = currentRP;
			// DEUX vec4, pas plus (cf. SelOutline : au-dela, OpenGL ne les livre pas surement).
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkVec4f) * 2);
			if (mDrawTexLayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mDrawTexLayout);
			mInkDrawPipeline = mDevice->CreateGraphicsPipeline(pd);
			mInkDrawRP = currentRP;
			logger.Info("[NkRender3D] DessinEncre pipeline create: shader_valid={0} pipeline_valid={1}\n",
						mInkDrawShader.IsValid() ? 1 : 0, mInkDrawPipeline.IsValid() ? 1 : 0);
			return mInkDrawPipeline.IsValid();
		}

		void NkRender3D::CompositeInkDraw(NkICommandBuffer *cmd, NkTextureHandle maskTex, uint32 w, uint32 h) {
			if (!cmd || !mDrawingActive || !maskTex.IsValid() || mDrawingRadiusPx <= 0.f || w == 0 || h == 0)
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("DessinEncre");
			if (!EnsureInkDrawPipeline(rp))
				return;
			if (mDrawTexSet.IsValid() && mResources) {
				NkSamplerHandle samp = mResources->GetSamplerNearestClamp();
				if (samp.IsValid())
					mDevice->BindTextureSampler(mDrawTexSet, 0, maskTex, samp);
			}
			cmd->BindGraphicsPipeline(mInkDrawPipeline);
			if (mDrawTexSet.IsValid())
				cmd->BindDescriptorSet(mDrawTexSet, 0);

			// Rayons bornes a 4 px : la boucle du nuanceur couvre un carre de 9 x 9.
			// Traits interieurs : la marche de profondeur se compare a la TAILLE D'UN
			// PIXEL a cette profondeur (empreinte), pas a la distance. P11 = 1/tan(fov/2)
			// en perspective (taille = profondeur x 2/(P11 H)), 1/demi-hauteur en
			// ortho (taille constante 2/(P11 H)). k = 6 : une pente reguliere ne trace
			// qu'au-dela de atan(6) = 80,5 degres du regard, contre la silhouette.
			// (Premiere version : 5 % de la distance ; a 30 m, il fallait une marche
			// de 1,5 m, presque aucun trait interieur ne sortait. Mesure du 07/12.)
			struct InkPC {
					NkVec4f p0;
					NkVec4f p1;
			} pc;

			const float32 R = mDrawingRadiusPx < 4.f ? mDrawingRadiusPx : 4.f;
			const float32 Ri = mDrawingInnerPx < 4.f ? mDrawingInnerPx : 4.f;
			float32 p11 = mCtx.camera.GetProj()[1][1];
			if (p11 < 0.f)
				p11 = -p11;
			if (p11 < 1.0e-6f)
				p11 = 1.0e-6f;
			const float32 size = 2.f / (p11 * (float32)h);
			const bool ortho = mCtx.camera.IsOrtho();
			// pc.p0 = {R, Ri, 0.05f, 0.f};   // ancien seuil relatif (voir plus haut)
			pc.p0 = {R, Ri, ortho ? 0.f : size, ortho ? size : 0.f};
			pc.p1 = {(float32)w, (float32)h, 6.f, 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}
	} // namespace renderer
} // namespace nkentseu
