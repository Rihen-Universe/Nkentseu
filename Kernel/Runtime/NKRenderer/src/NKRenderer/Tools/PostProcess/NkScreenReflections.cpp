// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkScreenReflections.cpp — (20/11/2026) les passes de preparation des reflets dans l'ecran.
// Voir NkScreenReflections.h et Include/NkSsr.glsli. Le motif est celui du mode film
// (NkPostProcessStack::RunFilmInPass) : un triangle plein ecran, un jeu de descripteurs a soi, des constantes poussees,
// un pipeline cree a la demande.
// =============================================================================
#include "NkScreenReflections.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKLogger/NkLog.h"

namespace nkentseu {
	namespace renderer {

		bool NkScreenReflections::Init(NkIDevice *device, NkShaderLibrary *shaders, NkResources *resources) {
			mDevice = device;
			mShaders = shaders;
			mResources = resources;
			return mDevice && mShaders && mResources;
		}

		void NkScreenReflections::Shutdown() {
			if (!mDevice)
				return;
			if (mPipePrep.IsValid())
				mDevice->DestroyPipeline(mPipePrep);
			if (mPipeNiv.IsValid())
				mDevice->DestroyPipeline(mPipeNiv);
			mPipePrep = {};
			mPipeNiv = {};
			for (int i = 0; i < kSets; i++) {
				if (mPrepSets[i].IsValid())
					mDevice->FreeDescriptorSet(mPrepSets[i]);
				if (mLevelSets[i].IsValid())
					mDevice->FreeDescriptorSet(mLevelSets[i]);
				mPrepSets[i] = {};
				mLevelSets[i] = {};
			}
			if (mLayoutPrep.IsValid())
				mDevice->DestroyDescriptorSetLayout(mLayoutPrep);
			if (mLayoutNiv.IsValid())
				mDevice->DestroyDescriptorSetLayout(mLayoutNiv);
			mLayoutPrep = {};
			mLayoutNiv = {};
			// la passe a part
			if (mPipeTrace.IsValid())
				mDevice->DestroyPipeline(mPipeTrace);
			if (mPipeResolve.IsValid())
				mDevice->DestroyPipeline(mPipeResolve);
			mPipeTrace = {};
			mPipeResolve = {};
			for (int i = 0; i < kSets; i++) {
				if (mPassSets[i].IsValid())
					mDevice->FreeDescriptorSet(mPassSets[i]);
				if (mUboPasse[i].IsValid())
					mDevice->DestroyBuffer(mUboPasse[i]);
				mPassSets[i] = {};
				mUboPasse[i] = {};
			}
			if (mLayoutPasse.IsValid())
				mDevice->DestroyDescriptorSetLayout(mLayoutPasse);
			mLayoutPasse = {};
			mDevice = nullptr;
		}

		// le pipeline (et, la premiere fois, le nuanceur, la disposition et les jeux) de la passe de preparation
		// (prep) ou d'un niveau ; les trois niveaux ecrivent le meme format : leurs passes sont compatibles
		bool NkScreenReflections::Pipeline(bool prep, NkRenderPassHandle rp) {
			if (!mDevice || !mShaders || !mResources)
				return false;
			::nkentseu::NkShaderHandle &sh = prep ? mShaderPrep : mShaderNiv;
			if (!sh.IsValid()) {
				auto prog = mShaders->LoadOrCompileVF(prep ? "PP_SsrPrep" : "PP_SsrNiv", "", "");
				if (prog.IsValid())
					sh = mShaders->GetRHIHandle(prog);
				logger.Info("[NkRefletsEcran] nuanceur {0} : valide={1}\n", prep ? "PP_SsrPrep" : "PP_SsrNiv",
							sh.IsValid() ? 1 : 0);
			}
			if (!sh.IsValid())
				return false;
			NkDescSetHandle &layout = prep ? mLayoutPrep : mLayoutNiv;
			if (!layout.IsValid()) {
				NkDescriptorSetLayoutDesc dl;
				dl.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				if (prep)
					dl.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				layout = mDevice->CreateDescriptorSetLayout(dl);
				NkDescSetHandle *sets = prep ? mPrepSets : mLevelSets;
				for (int i = 0; i < kSets; i++)
					sets[i] = layout.IsValid() ? mDevice->AllocateDescriptorSet(layout) : NkDescSetHandle{};
			}
			if (!layout.IsValid())
				return false;
			NkPipelineHandle &pipe = prep ? mPipePrep : mPipeNiv;
			if (!pipe.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = sh;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = prep ? "PP_SsrPrep" : "PP_SsrNiv";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 32);
				pd.descriptorSetLayouts.PushBack(layout);
				pipe = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRefletsEcran] pipeline {0} : valide={1}\n", pd.debugName, pipe.IsValid() ? 1 : 0);
			}
			return pipe.IsValid();
		}

		NkDescSetHandle NkScreenReflections::NextSet(bool prep) {
			uint32 &curseur = prep ? mCurseurPrep : mCurseurNiv;
			const NkDescSetHandle set = (prep ? mPrepSets : mLevelSets)[curseur % (uint32)kSets];
			curseur++;
			return set;
		}

		bool NkScreenReflections::RunPrepInPass(NkICommandBuffer *cmd, NkTextureHandle scene, NkTextureHandle depth,
												float32 A, float32 B, NkRenderPassHandle rp) {
			if (!cmd || !scene.IsValid() || !depth.IsValid() || !Pipeline(true, rp)) {
				if (!mFailureReported)
					logger.Error("[NkRefletsEcran] preparation impossible (nuanceur, pipeline ou cibles)\n");
				mFailureReported = true;
				return false;
			}
			const NkDescSetHandle set = NextSet(true);
			if (!set.IsValid())
				return false;
			const NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
			mDevice->BindTextureSampler(set, 0, scene, samp);
			mDevice->BindTextureSampler(set, 1, depth, samp);
			cmd->BindGraphicsPipeline(mPipePrep);
			cmd->BindDescriptorSet(set, 0);
			const float32 pc[8] = {A, B, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), pc);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		bool NkScreenReflections::RunNivInPass(NkICommandBuffer *cmd, NkTextureHandle source, uint32 width,
											   uint32 height, NkRenderPassHandle rp) {
			if (!cmd || !source.IsValid() || !Pipeline(false, rp)) {
				if (!mFailureReported)
					logger.Error("[NkRefletsEcran] niveau impossible (nuanceur, pipeline ou cible)\n");
				mFailureReported = true;
				return false;
			}
			const NkDescSetHandle set = NextSet(false);
			if (!set.IsValid())
				return false;
			mDevice->BindTextureSampler(set, 0, source, mResources->GetSamplerLinearClamp());
			cmd->BindGraphicsPipeline(mPipeNiv);
			cmd->BindDescriptorSet(set, 0);
			const float32 pc[8] = {(float32)width, (float32)height, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), pc);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		// ── (20/11/2026) LA PASSE A PART ─────────────────────────────────────────────────────
		// Le bloc C++ doit etre celui du nuanceur, octet pour octet (std140 : trois mat4, deux vec4, deux vec2, trois
		// vec4).
		static_assert(sizeof(NkScreenReflections::PassBlock) == 288, "BlocPasse : std140 de Include/NkSsrPasse.glsli");

		// le pipeline de la marche (trace) ou de la reconstruction ; la premiere fois, la disposition commune (cinq
		// textures, un tampon d'uniformes) et l'anneau des jeux, chacun lie a SON tampon une fois pour toutes
		bool NkScreenReflections::PipelinePasse(bool trace, NkRenderPassHandle rp) {
			if (!mDevice || !mShaders || !mResources)
				return false;
			::nkentseu::NkShaderHandle &sh = trace ? mShaderTrace : mShaderResolve;
			if (!sh.IsValid()) {
				auto prog = mShaders->LoadOrCompileVF(trace ? "PP_SsrTrace" : "PP_SsrResolve", "", "");
				if (prog.IsValid())
					sh = mShaders->GetRHIHandle(prog);
				logger.Info("[NkRefletsEcran] nuanceur {0} : valide={1}\n", trace ? "PP_SsrTrace" : "PP_SsrResolve",
							sh.IsValid() ? 1 : 0);
			}
			if (!sh.IsValid())
				return false;
			if (!mLayoutPasse.IsValid()) {
				NkDescriptorSetLayoutDesc dl;
				for (uint32 b = 0; b < 5u; ++b)
					dl.Add(b, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				dl.Add(5, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mLayoutPasse = mDevice->CreateDescriptorSetLayout(dl);
				for (int i = 0; i < kSets && mLayoutPasse.IsValid(); i++) {
					mPassSets[i] = mDevice->AllocateDescriptorSet(mLayoutPasse);
					mUboPasse[i] = mDevice->CreateBuffer(NkBufferDesc::Uniform(sizeof(PassBlock)));
					if (mPassSets[i].IsValid() && mUboPasse[i].IsValid())
						mDevice->BindUniformBuffer(mPassSets[i], 5, mUboPasse[i]);
				}
			}
			if (!mLayoutPasse.IsValid())
				return false;
			NkPipelineHandle &pipe = trace ? mPipeTrace : mPipeResolve;
			if (!pipe.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = sh;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = trace ? "PP_SsrTrace" : "PP_SsrResolve";
				pd.renderPass = rp;
				pd.descriptorSetLayouts.PushBack(mLayoutPasse);
				pipe = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRefletsEcran] pipeline {0} : valide={1}\n", pd.debugName, pipe.IsValid() ? 1 : 0);
			}
			return pipe.IsValid();
		}

		// le jeu suivant de l'anneau : son tampon recoit le bloc, ses cinq textures sont liees ; puis le dessin
		bool NkScreenReflections::PreparerPasse(NkICommandBuffer *cmd, bool trace, const PassBlock &block,
												const NkTextureHandle tex[5], NkRenderPassHandle rp) {
			bool ok = cmd && PipelinePasse(trace, rp);
			for (uint32 i = 0; i < 5u && ok; ++i)
				ok = tex[i].IsValid();
			if (!ok) {
				if (!mPassFailureReported)
					logger.Error("[NkRefletsEcran] passe {0} impossible (nuanceur, pipeline ou cibles)\n",
								 trace ? "SsrTrace" : "SsrResolve");
				mPassFailureReported = true;
				return false;
			}
			const uint32 k = mCurseurPasse % (uint32)kSets;
			mCurseurPasse++;
			if (!mPassSets[k].IsValid() || !mUboPasse[k].IsValid())
				return false;
			mDevice->WriteBuffer(mUboPasse[k], &block, sizeof(PassBlock), 0);
			const NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
			for (uint32 i = 0; i < 5u; ++i)
				mDevice->BindTextureSampler(mPassSets[k], i, tex[i], samp);
			cmd->BindGraphicsPipeline(trace ? mPipeTrace : mPipeResolve);
			cmd->BindDescriptorSet(mPassSets[k], 0);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		bool NkScreenReflections::RunTraceInPass(NkICommandBuffer *cmd, const PassBlock &block, NkTextureHandle color,
												 const NkTextureHandle niv[3], NkTextureHandle geo,
												 NkRenderPassHandle rp) {
			const NkTextureHandle tex[5] = {color, niv[0], niv[1], niv[2], geo};
			return PreparerPasse(cmd, true, block, tex, rp);
		}

		bool NkScreenReflections::RunResolveInPass(NkICommandBuffer *cmd, const PassBlock &block, NkTextureHandle color,
												   NkTextureHandle trace, NkTextureHandle hist, NkTextureHandle geo,
												   NkRenderPassHandle rp) {
			// binding 3 : libre (le nuanceur ne le lit pas) ; une texture valide quand meme
			const NkTextureHandle tex[5] = {color, trace, hist, color, geo};
			return PreparerPasse(cmd, false, block, tex, rp);
		}

	} // namespace renderer
} // namespace nkentseu
