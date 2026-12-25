// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkRefletsEcran.cpp — (20/11/2026, temps-reel-realiste-15) les passes de preparation des reflets dans l'ecran.
// Voir NkRefletsEcran.h et Include/NkSsr.glsli. Le motif est celui du mode film (NkPostProcessStack::RunFilmInPass) :
// un triangle plein ecran, un jeu de descripteurs a soi, des constantes poussees, un pipeline cree a la demande.
// =============================================================================
#include "NkRefletsEcran.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKLogger/NkLog.h"

namespace nkentseu {
	namespace renderer {

		bool NkRefletsEcran::Init(NkIDevice *device, NkShaderLibrary *shaders, NkResources *resources) {
			mDevice = device;
			mShaders = shaders;
			mResources = resources;
			return mDevice && mShaders && mResources;
		}

		void NkRefletsEcran::Shutdown() {
			if (!mDevice)
				return;
			if (mPipePrep.IsValid())
				mDevice->DestroyPipeline(mPipePrep);
			if (mPipeNiv.IsValid())
				mDevice->DestroyPipeline(mPipeNiv);
			mPipePrep = {};
			mPipeNiv = {};
			for (int i = 0; i < kJeux; i++) {
				if (mJeuxPrep[i].IsValid())
					mDevice->FreeDescriptorSet(mJeuxPrep[i]);
				if (mJeuxNiv[i].IsValid())
					mDevice->FreeDescriptorSet(mJeuxNiv[i]);
				mJeuxPrep[i] = {};
				mJeuxNiv[i] = {};
			}
			if (mLayoutPrep.IsValid())
				mDevice->DestroyDescriptorSetLayout(mLayoutPrep);
			if (mLayoutNiv.IsValid())
				mDevice->DestroyDescriptorSetLayout(mLayoutNiv);
			mLayoutPrep = {};
			mLayoutNiv = {};
			// (trr16) la passe a part
			if (mPipeTrace.IsValid())
				mDevice->DestroyPipeline(mPipeTrace);
			if (mPipeResolve.IsValid())
				mDevice->DestroyPipeline(mPipeResolve);
			mPipeTrace = {};
			mPipeResolve = {};
			for (int i = 0; i < kJeux; i++) {
				if (mJeuxPasse[i].IsValid())
					mDevice->FreeDescriptorSet(mJeuxPasse[i]);
				if (mUboPasse[i].IsValid())
					mDevice->DestroyBuffer(mUboPasse[i]);
				mJeuxPasse[i] = {};
				mUboPasse[i] = {};
			}
			if (mLayoutPasse.IsValid())
				mDevice->DestroyDescriptorSetLayout(mLayoutPasse);
			mLayoutPasse = {};
			mDevice = nullptr;
		}

		// le pipeline (et, la premiere fois, le nuanceur, la disposition et les jeux) de la passe de preparation
		// (prep) ou d'un niveau ; les trois niveaux ecrivent le meme format : leurs passes sont compatibles
		bool NkRefletsEcran::Pipeline(bool prep, NkRenderPassHandle rp) {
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
				dl.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				if (prep)
					dl.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				layout = mDevice->CreateDescriptorSetLayout(dl);
				NkDescSetHandle *jeux = prep ? mJeuxPrep : mJeuxNiv;
				for (int i = 0; i < kJeux; i++)
					jeux[i] = layout.IsValid() ? mDevice->AllocateDescriptorSet(layout) : NkDescSetHandle{};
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

		NkDescSetHandle NkRefletsEcran::JeuSuivant(bool prep) {
			uint32 &curseur = prep ? mCurseurPrep : mCurseurNiv;
			const NkDescSetHandle jeu = (prep ? mJeuxPrep : mJeuxNiv)[curseur % (uint32)kJeux];
			curseur++;
			return jeu;
		}

		bool NkRefletsEcran::RunPrepInPass(NkICommandBuffer *cmd, NkTextureHandle scene, NkTextureHandle profondeur,
										   float32 A, float32 B, NkRenderPassHandle rp) {
			if (!cmd || !scene.IsValid() || !profondeur.IsValid() || !Pipeline(true, rp)) {
				if (!mEchecSignale)
					logger.Error("[NkRefletsEcran] preparation impossible (nuanceur, pipeline ou cibles)\n");
				mEchecSignale = true;
				return false;
			}
			const NkDescSetHandle jeu = JeuSuivant(true);
			if (!jeu.IsValid())
				return false;
			const NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
			mDevice->BindTextureSampler(jeu, 0, scene, samp);
			mDevice->BindTextureSampler(jeu, 1, profondeur, samp);
			cmd->BindGraphicsPipeline(mPipePrep);
			cmd->BindDescriptorSet(jeu, 0);
			const float32 pc[8] = {A, B, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), pc);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		bool NkRefletsEcran::RunNivInPass(NkICommandBuffer *cmd, NkTextureHandle source, uint32 largeur, uint32 hauteur,
										  NkRenderPassHandle rp) {
			if (!cmd || !source.IsValid() || !Pipeline(false, rp)) {
				if (!mEchecSignale)
					logger.Error("[NkRefletsEcran] niveau impossible (nuanceur, pipeline ou cible)\n");
				mEchecSignale = true;
				return false;
			}
			const NkDescSetHandle jeu = JeuSuivant(false);
			if (!jeu.IsValid())
				return false;
			mDevice->BindTextureSampler(jeu, 0, source, mResources->GetSamplerLinearClamp());
			cmd->BindGraphicsPipeline(mPipeNiv);
			cmd->BindDescriptorSet(jeu, 0);
			const float32 pc[8] = {(float32)largeur, (float32)hauteur, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), pc);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		// ── (20/11/2026, temps-reel-realiste-16) LA PASSE A PART ─────────────────────────────────────────────────────
		// Le bloc C++ doit etre celui du nuanceur, octet pour octet (std140 : trois mat4, deux vec4, deux vec2, trois vec4).
		static_assert(sizeof(NkRefletsEcran::BlocPasse) == 288, "BlocPasse : std140 de Include/NkSsrPasse.glsli");

		// le pipeline de la marche (trace) ou de la reconstruction ; la premiere fois, la disposition commune (cinq
		// textures, un tampon d'uniformes) et l'anneau des jeux, chacun lie a SON tampon une fois pour toutes
		bool NkRefletsEcran::PipelinePasse(bool trace, NkRenderPassHandle rp) {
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
					dl.Add(b, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				dl.Add(5, NkDescriptorType::NK_DescriptorType_Uniform_Buffer, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mLayoutPasse = mDevice->CreateDescriptorSetLayout(dl);
				for (int i = 0; i < kJeux && mLayoutPasse.IsValid(); i++) {
					mJeuxPasse[i] = mDevice->AllocateDescriptorSet(mLayoutPasse);
					mUboPasse[i] = mDevice->CreateBuffer(NkBufferDesc::Uniform(sizeof(BlocPasse)));
					if (mJeuxPasse[i].IsValid() && mUboPasse[i].IsValid())
						mDevice->BindUniformBuffer(mJeuxPasse[i], 5, mUboPasse[i]);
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
		bool NkRefletsEcran::PreparerPasse(NkICommandBuffer *cmd, bool trace, const BlocPasse &bloc,
										   const NkTextureHandle tex[5], NkRenderPassHandle rp) {
			bool ok = cmd && PipelinePasse(trace, rp);
			for (uint32 i = 0; i < 5u && ok; ++i)
				ok = tex[i].IsValid();
			if (!ok) {
				if (!mEchecPasseSignale)
					logger.Error("[NkRefletsEcran] passe {0} impossible (nuanceur, pipeline ou cibles)\n",
								 trace ? "SsrTrace" : "SsrResolve");
				mEchecPasseSignale = true;
				return false;
			}
			const uint32 k = mCurseurPasse % (uint32)kJeux;
			mCurseurPasse++;
			if (!mJeuxPasse[k].IsValid() || !mUboPasse[k].IsValid())
				return false;
			mDevice->WriteBuffer(mUboPasse[k], &bloc, sizeof(BlocPasse), 0);
			const NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
			for (uint32 i = 0; i < 5u; ++i)
				mDevice->BindTextureSampler(mJeuxPasse[k], i, tex[i], samp);
			cmd->BindGraphicsPipeline(trace ? mPipeTrace : mPipeResolve);
			cmd->BindDescriptorSet(mJeuxPasse[k], 0);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		bool NkRefletsEcran::RunTraceInPass(NkICommandBuffer *cmd, const BlocPasse &bloc, NkTextureHandle couleur,
											const NkTextureHandle niv[3], NkTextureHandle geo, NkRenderPassHandle rp) {
			const NkTextureHandle tex[5] = {couleur, niv[0], niv[1], niv[2], geo};
			return PreparerPasse(cmd, true, bloc, tex, rp);
		}

		bool NkRefletsEcran::RunResolveInPass(NkICommandBuffer *cmd, const BlocPasse &bloc, NkTextureHandle couleur,
											  NkTextureHandle trace, NkTextureHandle hist, NkTextureHandle geo,
											  NkRenderPassHandle rp) {
			// binding 3 : libre (le nuanceur ne le lit pas) ; une texture valide quand meme
			const NkTextureHandle tex[5] = {couleur, trace, hist, couleur, geo};
			return PreparerPasse(cmd, false, bloc, tex, rp);
		}

	} // namespace renderer
} // namespace nkentseu
