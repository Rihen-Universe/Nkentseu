/**
 * @file NkRain.cpp
 * @brief La pluie : réglages, eau au sol, abri vu d'en haut, gouttes et voile (voir l'en-tête).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/Environment/NkRain.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace renderer {

		namespace {

			/// Demi-hauteur du volume de l'abri, le long de la chute, en mètres.
			constexpr float32 kShelterReach = 300.f;
			/// Plus grande vitesse de caméra qui penche les traînées ; au-delà, c'est un changement de plan.
			constexpr float32 kCameraSpeed = 90.f;

			float32 Dot(const NkVec3f &a, const NkVec3f &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			NkVec3f Cross(const NkVec3f &a, const NkVec3f &b) {
				return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
			}

			NkVec3f Unit(const NkVec3f &v) {
				const float32 n = math::NkSqrt(Dot(v, v));
				return n > 1e-6f ? NkVec3f{v.x / n, v.y / n, v.z / n} : NkVec3f{0.f, -1.f, 0.f};
			}

			float32 Clamp01(float32 v) {
				return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			}

			/// Deux axes de travers pour une direction, main droite : `side` x `across` regarde vers l'observateur.
			void Frame(const NkVec3f &along, NkVec3f &side, NkVec3f &across) {
				const NkVec3f ref = (along.z > 0.9f || along.z < -0.9f) ? NkVec3f{1.f, 0.f, 0.f} : NkVec3f{0.f, 0.f, 1.f};
				side = Unit(Cross(along, ref));
				across = Cross(side, along);
			}

			/// Une valeur qui va vers sa cible à vitesse constante : toute la course en `seconds`.
			float32 Toward(float32 value, float32 target, float32 elapsed, float32 seconds) {
				if (seconds <= 0.f)
					return target;
				const float32 step = elapsed / seconds;
				return value < target ? math::NkMin(target, value + step) : math::NkMax(target, value - step);
			}

			/// Vitesse de chute d'une goutte courante, en mètres par seconde : fine 4, orage 9.
			float32 FallSpeed(float32 intensity) {
				return 4.f + 5.f * math::NkSqrt(Clamp01(intensity));
			}

		} // namespace

		NkRainWeather NkRainPresetWeather(NkRainPreset preset) {
			NkRainWeather w;
			switch (preset) {
				case NkRainPreset::NK_RainPreset_Light:
					w.intensity = 0.25f;
					w.wetness = 0.75f;
					w.puddles = 0.25f;
					w.veil = 0.0008f;
					w.windShare = 0.35f;
					break;
				case NkRainPreset::NK_RainPreset_Heavy:
					w.intensity = 0.6f;
					w.wetness = 1.f;
					w.puddles = 0.55f;
					w.veil = 0.0025f;
					w.windShare = 0.45f;
					break;
				case NkRainPreset::NK_RainPreset_Storm:
					w.intensity = 1.f;
					w.wetness = 1.f;
					w.puddles = 0.85f;
					w.veil = 0.006f;
					w.windShare = 0.7f;
					w.fillSeconds = 30.f;
					break;
				default:
					break;
			}
			return w;
		}

		NkRainPreset NkRainPresetOf(const NkRainWeather &weather) {
			if (!weather.Active())
				return NkRainPreset::NK_RainPreset_None;
			for (int32 i = 1; i < static_cast<int32>(NkRainPreset::NK_RainPreset_Count); ++i) {
				const NkRainWeather p = NkRainPresetWeather(static_cast<NkRainPreset>(i));
				if (p.intensity == weather.intensity && p.wetness == weather.wetness && p.puddles == weather.puddles &&
					p.veil == weather.veil && p.windShare == weather.windShare &&
					p.fillSeconds == weather.fillSeconds && p.drySeconds == weather.drySeconds)
					return static_cast<NkRainPreset>(i);
			}
			return NkRainPreset::NK_RainPreset_Count;
		}

		NkRainWeather &NkSceneRain() {
			static NkRainWeather sRain;
			return sRain;
		}

		void NkRainGround::Advance(const NkRainWeather &weather, float32 seconds) {
			const bool falling = weather.Active();
			const float32 delay = falling ? weather.fillSeconds : weather.drySeconds;
			const float32 elapsed = seconds > 0.f ? seconds : 0.f;
			// Une surface est mouillée bien avant que les creux soient pleins ; elle sèche aussi la première.
			wetness = Toward(wetness, falling ? Clamp01(weather.wetness) : 0.f, elapsed, delay * 0.25f);
			puddles = Toward(puddles, falling ? Clamp01(weather.puddles) : 0.f, elapsed, delay);
		}

		void NkRain::Init(NkIDevice *device, NkShaderLibrary *shaders, NkResources *resources) {
			mDevice = device;
			mShaders = shaders;
			mResources = resources;
		}

		void NkRain::Shutdown() {
			if (!mDevice)
				return;
			if (mPipeline.IsValid())
				mDevice->DestroyPipeline(mPipeline);
			for (uint32 i = 0; i < kRing; ++i) {
				if (mSets[i].IsValid())
					mDevice->FreeDescriptorSet(mSets[i]);
				if (mBuffers[i].IsValid())
					mDevice->DestroyBuffer(mBuffers[i]);
				mSets[i] = {};
				mBuffers[i] = {};
			}
			if (mLayout.IsValid())
				mDevice->DestroyDescriptorSetLayout(mLayout);
			if (mShelterFrame.IsValid())
				mDevice->DestroyFramebuffer(mShelterFrame);
			if (mShelter.IsValid())
				mDevice->DestroyTexture(mShelter);
			mPipeline = {};
			mLayout = {};
			mShelterFrame = {};
			mShelter = {};
			mShader = {};
			mKnown = false;
			mPresent = false;
			mDevice = nullptr;
		}

		void NkRain::ResetPipeline() {
			if (mDevice && mPipeline.IsValid())
				mDevice->DestroyPipeline(mPipeline);
			mPipeline = {};
		}

		void NkRain::Prepare(const NkRainWeather &weather, const View &view) {
			const float32 elapsed = mKnown ? view.time - mPreviousTime : 0.f;
			mGround.Advance(weather, elapsed);
			NkVec3f &camera = mCameraSpeed;
			if (mKnown && (elapsed > 1e-4f || elapsed < -1e-4f)) {
				camera = {(view.eye.x - mPreviousEye.x) / elapsed, (view.eye.y - mPreviousEye.y) / elapsed,
						  (view.eye.z - mPreviousEye.z) / elapsed};
				if (Dot(camera, camera) > kCameraSpeed * kCameraSpeed)
					camera = {0.f, 0.f, 0.f};
			}
			mPreviousEye = view.eye;
			mPreviousTime = view.time;
			mKnown = true;
			mWeather = weather;
			mPresent = weather.Active() || mGround.Wet();
			if (!mPresent) {
				mSurface = Surface{};
				return;
			}

			// L'abri suit la chute vraie ; les traînées suivent la chute vue de la caméra.
			const float32 speed = FallSpeed(weather.intensity);
			const NkVec3f rain = {view.wind.x * weather.windShare, -speed, view.wind.z * weather.windShare};
			const NkVec3f along = Unit(rain);
			NkVec3f side;
			NkVec3f across;
			Frame(along, side, across);
			// Le carré avance d'un texel entier à la fois : ses bords ne scintillent pas.
			const float32 texel = kShelterSpan / static_cast<float32>(kShelterSize);
			const float32 cx = math::NkFloor(Dot(view.eye, side) / texel) * texel;
			const float32 cy = math::NkFloor(Dot(view.eye, across) / texel) * texel;
			const float32 cz = Dot(view.eye, along);
			const float32 k = 2.f / kShelterSpan;
			const float32 d = 0.5f / kShelterReach;
			NkMat4f m = NkMat4f::Identity();
			const float32 axis[3][3] = {{side.x, side.y, side.z}, {across.x, across.y, across.z}, {along.x, along.y, along.z}};
			for (uint32 c = 0; c < 3u; ++c) {
				m[c][0] = axis[0][c] * k;
				m[c][1] = axis[1][c] * k;
				m[c][2] = axis[2][c] * d;
			}
			m[3][0] = -cx * k;
			m[3][1] = -cy * k;
			m[3][2] = 0.5f - cz * d;
			mShelterRender = m;
			// La ligne 0 d'une texture est en haut ou en bas selon le dorsal (même règle que l'atlas des ombres).
			const auto api = mDevice ? mDevice->GetApi() : ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL;
			const bool flipped = api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX11 ||
								 api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX12;
			NkMat4f uv = NkMat4f::Identity();
			uv[0][0] = 0.5f;
			uv[1][1] = flipped ? -0.5f : 0.5f;
			uv[3][0] = 0.5f;
			uv[3][1] = 0.5f;
			mSurface.shelter = uv * m;
			const float32 clock = view.time - 600.f * math::NkFloor(view.time / 600.f);
			mSurface.state = {mGround.wetness, mGround.puddles, Clamp01(weather.intensity), clock};

			const NkVec3f seen = {rain.x - camera.x, rain.y - camera.y, rain.z - camera.z};
			const float32 seenSpeed = math::NkSqrt(Dot(seen, seen));
			const NkVec3f fall = seenSpeed > 0.5f ? Unit(seen) : along;
			Frame(fall, side, across);
			mTravel += seenSpeed * math::NkMin(math::NkMax(elapsed, 0.f), 0.1f);
			if (mTravel > 32768.f)
				mTravel -= 32768.f;
			static const float32 kLayers[static_cast<int32>(NkRainQuality::NK_RainQuality_Count)] = {3.f, 5.f, 8.f};
			int32 q = static_cast<int32>(weather.quality);
			q = q < 0 ? 0 : (q > 2 ? 2 : q);
			mBlock.fall = {fall.x, fall.y, fall.z, mTravel};
			mBlock.side = {side.x, side.y, side.z, Clamp01(weather.intensity)};
			mBlock.across = {across.x, across.y, across.z, kLayers[q]};
			// Un oeil mêle environ un trentième de seconde : la goutte devient un trait de cette longueur.
			mBlock.light = {view.light.x, view.light.y, view.light.z, math::NkMin(seenSpeed / 30.f, 1.2f)};
			mBlock.eye = {view.eye.x, view.eye.y, view.eye.z, clock};
			mBlock.splash = {q > 0 ? 1.f : 0.f, 0.f, 0.f, 0.f};
			mBlock.shelter = mSurface.shelter;

			const NkMat4f &v = view.view;
			const float32 tanX = 1.f / view.proj[0][0];
			const float32 tanY = 1.f / view.proj[1][1];
			mBlock.rayX = {v[0][0] * tanX, v[1][0] * tanX, v[2][0] * tanX, 0.f};
			mBlock.rayY = {v[0][1] * tanY * view.yFlip, v[1][1] * tanY * view.yFlip, v[2][1] * tanY * view.yFlip, 0.f};
			mBlock.rayZ = {-v[0][2], -v[1][2], -v[2][2], tanY};
			const float32 a = view.proj[2][2];
			const float32 b = view.proj[3][2];
			mBlock.air = {weather.Active() ? weather.veil : 0.f, view.ceiling, b / (a - 1.f), b / (a + 1.f)};
		}

		NkTextureHandle NkRain::ShelterMap() {
			if (!mShelter.IsValid() && mDevice && !mFailed) {
				NkTextureDesc d =
					NkTextureDesc::DepthStencil(kShelterSize, kShelterSize, NkGPUFormat::NK_GPUFormat_D32_Float);
				d.debugName = "RainShelter";
				mShelter = mDevice->CreateTexture(d);
				NkFramebufferDesc fd;
				fd.width = kShelterSize;
				fd.height = kShelterSize;
				fd.depthAttachment = mShelter;
				fd.debugName = "RainShelter";
				if (mShelter.IsValid())
					mShelterFrame = mDevice->CreateFramebuffer(fd);
				mFailed = !mShelterFrame.IsValid();
				if (mFailed)
					logger.Error("[NkRain] carte de l'abri impossible : la pluie tombera aussi sous les toits\n");
			}
			return mFailed ? NkTextureHandle{} : mShelter;
		}

		void NkRain::CastShelter(NkICommandBuffer *cmd, NkRender3D &scene) {
			if (!cmd || !mPresent || !ShelterMap().IsValid())
				return;
			const int32 size = static_cast<int32>(kShelterSize);
			const NkRect2D area(0, 0, size, size);
			cmd->SetClearDepth(1.f, 0);
			cmd->BeginRenderPass(NkRenderPassHandle{}, mShelterFrame, area);
			cmd->SetViewport(NkViewport{0.f, 0.f, static_cast<float32>(size), static_cast<float32>(size), 0.f, 1.f, false});
			cmd->SetScissor(area);
			scene.RenderShadowPass(cmd, mShelterRender);
			cmd->EndRenderPass();
			cmd->TextureBarrier(mShelter, NkResourceState::NK_ResourceState_Depth_Write,
								NkResourceState::NK_ResourceState_Shader_Read,
								NkPipelineStage::NK_PipelineStage_Late_Fragment,
								NkPipelineStage::NK_PipelineStage_Fragment_Shader);
		}

		bool NkRain::EnsurePipeline(NkRenderPassHandle renderPass) {
			if (mPipeline.IsValid())
				return true;
			if (!mDevice || !mShaders || !mResources || mFailed)
				return false;
			const auto program = mShaders->LoadOrCompileVF("Rain", "", "");
			if (program.IsValid())
				mShader = mShaders->GetRHIHandle(program);
			if (mShader.IsValid() && !mLayout.IsValid()) {
				NkDescriptorSetLayoutDesc dl;
				dl.Add(0, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				for (uint32 i = 1; i <= 2u; ++i)
					dl.Add(i, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mLayout = mDevice->CreateDescriptorSetLayout(dl);
				for (uint32 i = 0; i < kRing && mLayout.IsValid(); ++i) {
					mSets[i] = mDevice->AllocateDescriptorSet(mLayout);
					mBuffers[i] = mDevice->CreateBuffer(NkBufferDesc::Uniform(sizeof(Block)));
					if (mSets[i].IsValid() && mBuffers[i].IsValid())
						mDevice->BindUniformBuffer(mSets[i], 0, mBuffers[i]);
				}
			}
			if (mLayout.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShader;
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.debugName = "Rain";
				pd.renderPass = renderPass;
				pd.descriptorSetLayouts.PushBack(mLayout);
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.blend = NkBlendDesc::Opaque();
				// couleur = gouttes et voile + scène x part qui passe ; l'alpha de la scène reste le sien.
				NkBlendAttachment &a = pd.blend.attachments[0];
				a.blendEnable = true;
				a.srcColor = NkBlendFactor::NK_BlendFactor_One;
				a.dstColor = NkBlendFactor::NK_BlendFactor_Src_Alpha;
				a.srcAlpha = NkBlendFactor::NK_BlendFactor_Zero;
				a.dstAlpha = NkBlendFactor::NK_BlendFactor_One;
				mPipeline = mDevice->CreateGraphicsPipeline(pd);
			}
			mFailed = !mPipeline.IsValid();
			logger.Info("[NkRain] pipeline des gouttes : valide={0}\n", mFailed ? 0 : 1);
			return !mFailed;
		}

		void NkRain::Draw(NkICommandBuffer *cmd, NkTextureHandle depth, uint32 width, uint32 height,
						  NkRenderPassHandle renderPass) {
			if (!cmd || !mWeather.Active() || !mPresent || !depth.IsValid() || !EnsurePipeline(renderPass))
				return;
			const uint32 k = mCursor % kRing;
			++mCursor;
			if (!mSets[k].IsValid() || !mBuffers[k].IsValid())
				return;
			mBlock.rayX.w = static_cast<float32>(width);
			mBlock.rayY.w = static_cast<float32>(height);
			Block block = mBlock;
			block.rayZ.w = 2.f * mBlock.rayZ.w / static_cast<float32>(height > 0u ? height : 1u);
			mDevice->WriteBuffer(mBuffers[k], &block, sizeof(Block));
			const NkTextureHandle shelter = ShelterMap();
			const NkSamplerHandle nearest = mResources->GetSamplerNearestClamp();
			mDevice->BindTextureSampler(mSets[k], 1, depth, nearest);
			mDevice->BindTextureSampler(mSets[k], 2, shelter.IsValid() ? shelter : mResources->GetWhiteTex(), nearest);
			cmd->BindGraphicsPipeline(mPipeline);
			cmd->BindDescriptorSet(mSets[k], 0);
			cmd->Draw(3, 1, 0, 0);
		}

	} // namespace renderer
} // namespace nkentseu
