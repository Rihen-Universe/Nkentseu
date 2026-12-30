// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkDeferredPass.cpp  — NKRenderer v4.0
// =============================================================================
#include "NkDeferredPass.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include <cstring>

namespace nkentseu {
	namespace renderer {

		NkDeferredPass::~NkDeferredPass() {
			Shutdown();
		}

		bool NkDeferredPass::Init(NkIDevice *device, NkRenderGraph *graph, NkTextureLibrary *texLib, uint32 width,
								  uint32 height, const NkDeferredConfig &cfg) {
			mDevice = device;
			mGraph = graph;
			mTexLib = texLib;
			mWidth = width;
			mHeight = height;
			mCfg = cfg;

			if (!CreateGBufferTextures())
				return false;

			// Créer les buffers GPU pour la light-grid
			uint32 tileX = (width + cfg.tileSize - 1) / cfg.tileSize;
			uint32 tileY = (height + cfg.tileSize - 1) / cfg.tileSize;
			uint32 gridCells = tileX * tileY;

			NkBufferDesc lightData;
			lightData.sizeBytes = sizeof(NkLightDesc) * cfg.maxLights;
			lightData.type = NkBufferType::NK_BufferType_Storage;
			lightData.usage = NkResourceUsage::NK_ResourceUsage_Upload;
			mLightDataBuf = mDevice->CreateBuffer(lightData);

			NkBufferDesc gridDesc;
			gridDesc.sizeBytes = gridCells * cfg.maxLights * sizeof(uint32); // index list
			gridDesc.type = NkBufferType::NK_BufferType_Storage;
			gridDesc.usage = NkResourceUsage::NK_ResourceUsage_Default;
			mLightGridBuf = mDevice->CreateBuffer(gridDesc);

			NkBufferDesc listDesc;
			listDesc.sizeBytes = cfg.maxLights * sizeof(uint32);
			listDesc.type = NkBufferType::NK_BufferType_Storage;
			listDesc.usage = NkResourceUsage::NK_ResourceUsage_Default;
			mLightListBuf = mDevice->CreateBuffer(listDesc);

			mReady = true;
			return true;
		}

		void NkDeferredPass::Shutdown() {
			if (!mReady)
				return;
			DestroyGBufferTextures();
			if (mLightDataBuf.IsValid())
				mDevice->DestroyBuffer(mLightDataBuf);
			if (mLightGridBuf.IsValid())
				mDevice->DestroyBuffer(mLightGridBuf);
			if (mLightListBuf.IsValid())
				mDevice->DestroyBuffer(mLightListBuf);
			mReady = false;
		}

		void NkDeferredPass::RegisterToRenderGraph() {
			if (!mReady || !mGraph)
				return;

			mResAlbedo = mGraph->ImportTexture("GBuf_Albedo", mTexLib->GetRHIHandle(mGBuffer.albedoMetallic),
											   NkResourceState::NK_ResourceState_Render_Target);
			mResNormal = mGraph->ImportTexture("GBuf_Normal", mTexLib->GetRHIHandle(mGBuffer.normalRoughness),
											   NkResourceState::NK_ResourceState_Render_Target);
			mResEmissive = mGraph->ImportTexture("GBuf_Emissive", mTexLib->GetRHIHandle(mGBuffer.emissiveAO),
												 NkResourceState::NK_ResourceState_Render_Target);
			if (mCfg.outputVelocity)
				mResVelocity = mGraph->ImportTexture("GBuf_Velocity", mTexLib->GetRHIHandle(mGBuffer.velocity),
													 NkResourceState::NK_ResourceState_Render_Target);
			mResDepth = mGraph->ImportTexture("GBuf_Depth", mTexLib->GetRHIHandle(mGBuffer.depth),
											  NkResourceState::NK_ResourceState_Depth_Write);
			mResAccum = mGraph->ImportTexture("LightAccum", mTexLib->GetRHIHandle(mGBuffer.lightAccum),
											  NkResourceState::NK_ResourceState_Render_Target);

			// Passe géométrie
			NkPassBuilder &geom = mGraph->AddPass("Deferred_Geometry", NkPassType::NK_PassType_Geometry);
			geom.Writes(mResAlbedo, mResNormal, mResEmissive)
				.Writes(mResDepth)
				.ClearWith(NkColorF(0.f, 0.f, 0.f, 1.0f));

			// Passe éclairage (compute tiled)
			NkPassBuilder &light = mGraph->AddComputePass("Deferred_Lighting");
			light.Reads(mResAlbedo, mResNormal).Reads(mResEmissive).Reads(mResDepth).Writes(mResAccum);
		}

		void NkDeferredPass::SetCamera(const NkCamera3DData &cam, const NkMat4f &viewProj) {
			mCamPos = cam.position;
			mViewProj = viewProj;
		}

		void NkDeferredPass::BeginGeometry(NkICommandBuffer *cmd) {
			if (!mReady)
				return;
			// Transition G-buffer attachments to render target
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mGBuffer.albedoMetallic),
								NkResourceState::NK_ResourceState_Shader_Read,
								NkResourceState::NK_ResourceState_Render_Target);
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mGBuffer.normalRoughness),
								NkResourceState::NK_ResourceState_Shader_Read,
								NkResourceState::NK_ResourceState_Render_Target);
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mGBuffer.emissiveAO),
								NkResourceState::NK_ResourceState_Shader_Read,
								NkResourceState::NK_ResourceState_Render_Target);
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mGBuffer.depth), NkResourceState::NK_ResourceState_Shader_Read,
								NkResourceState::NK_ResourceState_Depth_Write);
			cmd->SetViewport(NkViewport(0.f, 0.f, (float32)mWidth, (float32)mHeight));
			cmd->SetScissor(NkRect2D(0, 0, (int32)mWidth, (int32)mHeight));
		}

		void NkDeferredPass::EndGeometry(NkICommandBuffer *cmd) {
			if (!mReady)
				return;
			// Transition G-buffer to shader read for lighting pass
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mGBuffer.albedoMetallic),
								NkResourceState::NK_ResourceState_Render_Target,
								NkResourceState::NK_ResourceState_Shader_Read);
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mGBuffer.normalRoughness),
								NkResourceState::NK_ResourceState_Render_Target,
								NkResourceState::NK_ResourceState_Shader_Read);
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mGBuffer.emissiveAO),
								NkResourceState::NK_ResourceState_Render_Target,
								NkResourceState::NK_ResourceState_Shader_Read);
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mGBuffer.depth), NkResourceState::NK_ResourceState_Depth_Write,
								NkResourceState::NK_ResourceState_Shader_Read);
		}

		void NkDeferredPass::SubmitLight(const NkLightDesc &light) {
			if (mLights.Size() < mCfg.maxLights)
				mLights.PushBack(light);
		}

		void NkDeferredPass::SubmitLights(const NkLightDesc *lights, uint32 count) {
			for (uint32 i = 0; i < count && mLights.Size() < mCfg.maxLights; ++i)
				mLights.PushBack(lights[i]);
		}

		void NkDeferredPass::ClearLights() {
			mLights.Clear();
		}

		void NkDeferredPass::BeginLighting(NkICommandBuffer *cmd) {
			if (!mReady)
				return;
			BuildLightGrid(cmd);
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mGBuffer.lightAccum),
								NkResourceState::NK_ResourceState_Shader_Read,
								NkResourceState::NK_ResourceState_Render_Target);
		}

		void NkDeferredPass::EndLighting(NkICommandBuffer *cmd) {
			if (!mReady)
				return;
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mGBuffer.lightAccum),
								NkResourceState::NK_ResourceState_Render_Target,
								NkResourceState::NK_ResourceState_Shader_Read);
		}

		bool NkDeferredPass::Resize(uint32 w, uint32 h) {
			if (w == mWidth && h == mHeight)
				return true;
			DestroyGBufferTextures();
			mWidth = w;
			mHeight = h;
			return CreateGBufferTextures();
		}

		// ── Private ──────────────────────────────────────────────────────────────

		bool NkDeferredPass::CreateGBufferTextures() {
			mGBuffer.albedoMetallic = mTexLib->CreateRenderTarget(
				mWidth, mHeight, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm, false, true, "GBuf_Albedo");
			mGBuffer.normalRoughness = mTexLib->CreateRenderTarget(
				mWidth, mHeight, NkGPUFormat::NK_GPUFormat_RGBA16_Float, false, true, "GBuf_Normal");
			mGBuffer.emissiveAO = mTexLib->CreateRenderTarget(mWidth, mHeight, NkGPUFormat::NK_GPUFormat_RGBA16_Float,
															  false, true, "GBuf_Emissive");
			mGBuffer.depth = mTexLib->CreateRenderTarget(mWidth, mHeight, NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint,
														 true, true, "GBuf_Depth");
			mGBuffer.lightAccum = mTexLib->CreateRenderTarget(mWidth, mHeight, NkGPUFormat::NK_GPUFormat_RGBA16_Float,
															  false, true, "LightAccum");

			if (mCfg.outputVelocity)
				mGBuffer.velocity = mTexLib->CreateRenderTarget(mWidth, mHeight, NkGPUFormat::NK_GPUFormat_RG16_Float,
																false, true, "GBuf_Velocity");

			return mGBuffer.IsValid();
		}

		void NkDeferredPass::DestroyGBufferTextures() {
			if (mGBuffer.albedoMetallic.IsValid())
				mTexLib->Release(mGBuffer.albedoMetallic);
			if (mGBuffer.normalRoughness.IsValid())
				mTexLib->Release(mGBuffer.normalRoughness);
			if (mGBuffer.emissiveAO.IsValid())
				mTexLib->Release(mGBuffer.emissiveAO);
			if (mGBuffer.depth.IsValid())
				mTexLib->Release(mGBuffer.depth);
			if (mGBuffer.lightAccum.IsValid())
				mTexLib->Release(mGBuffer.lightAccum);
			if (mGBuffer.velocity.IsValid())
				mTexLib->Release(mGBuffer.velocity);
			mGBuffer = {};
		}

		void NkDeferredPass::BuildLightGrid(NkICommandBuffer * /*cmd*/) {
			if (!mLightDataBuf.IsValid() || mLights.Empty())
				return;
			// Upload light data to GPU
			NkMappedMemory mapped = mDevice->MapBuffer(mLightDataBuf);
			if (mapped.IsValid()) {
				memcpy(mapped.ptr, mLights.Data(), mLights.Size() * sizeof(NkLightDesc));
				mDevice->UnmapBuffer(mLightDataBuf);
			}
			// Tiled light grid dispatch would be done here via a compute pipeline
		}

		NkTextureDesc NkDeferredPass::MakeGBufDesc(uint32 w, uint32 h, NkGPUFormat fmt, bool isDepth) const {
			NkTextureDesc d;
			d.type = NkTextureType::NK_TextureType_Tex_2D;
			d.format = fmt;
			d.width = w;
			d.height = h;
			d.mipLevels = 1;
			d.bindFlags = isDepth ? NkBindFlags::NK_BindFlags_Depth_Stencil | NkBindFlags::NK_BindFlags_Shader_Resource
								  : NkBindFlags::NK_BindFlags_Render_Target | NkBindFlags::NK_BindFlags_Shader_Resource;
			return d;
		}

	} // namespace renderer
} // namespace nkentseu
