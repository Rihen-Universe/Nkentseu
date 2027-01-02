/**
 * @file NkVolumetricClouds.cpp
 * @brief Les nuages en volume : réglages, lumière qui les éclaire, passe de calcul et composition (voir l'en-tête).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/Environment/NkVolumetricClouds.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Tools/Environment/NkCloudField.h"
#include "NKRenderer/Tools/Environment/NkCloudNoise.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace renderer {

		namespace {

			constexpr float32 kPi = 3.14159265f;
			constexpr float32 kEarthRadius = 6360000.f;
			// Périodes des trois champs à l'échelle 1, en mètres. Elles ne sont pas multiples l'une de l'autre : le
			// motif d'ensemble ne se répète pas quand la forme, elle, se répète.
			constexpr float32 kShapePeriod = 5300.f;
			constexpr float32 kDetailPeriod = 610.f;
			constexpr float32 kWeatherPeriod = 47000.f;
			// Extinction au coeur d'un nuage de densité 1 : 0,03 par mètre, un cumulus de beau temps.
			constexpr float32 kExtinction = 0.03f;
			// Éclairement du soleil hors de l'atmosphère, dans l'unité du ciel (luminance du zénith de référence = 1) :
			// environ 128 000 lux pour un zénith clair de 4 500 cd/m2.
			constexpr float32 kSunToZenith = 28.f;
			constexpr float32 kGroundAlbedo = 0.18f;

			float32 Luminance(const NkVec3f &c) {
				return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z;
			}

			float32 SmoothStep(float32 a, float32 b, float32 x) {
				float32 t = (x - a) / (b - a);
				t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
				return t * t * (3.f - 2.f * t);
			}

			/// La partie fractionnaire en double : un décalage de plusieurs jours de vent garde sa précision.
			float32 Wrap(float64 v) {
				const float64 whole = static_cast<float64>(static_cast<int64>(v));
				const float64 f = v - whole;
				return static_cast<float32>(f < 0.0 ? f + 1.0 : f);
			}

			/// La part de chaque couleur du soleil qui arrive à l'altitude `height` : bleu perdu d'abord, puis vert.
			NkVec3f SunTransmittance(float32 sinElevation, float32 height, float32 turbidity) {
				// Vu de l'altitude h, l'horizon est plus bas : le soleil éclaire encore la couche après son coucher au
				// sol.
				const float32 dip = math::NkSqrt(2.f * height / kEarthRadius);
				const float32 elevation =
					math::NkAsin(sinElevation < -1.f ? -1.f : (sinElevation > 1.f ? 1.f : sinElevation));
				const float32 visible = SmoothStep(-dip - 0.006f, -dip + 0.006f, elevation);
				float32 degrees = (elevation + dip * (1.f - SmoothStep(0.f, 0.15f, elevation))) * 180.f / kPi;
				degrees = degrees < 0.f ? 0.f : degrees;
				const float32 airMass =
					1.f / (math::NkSin(degrees * kPi / 180.f) + 0.50572f * math::NkPow(degrees + 6.07995f, -1.6364f));
				const float32 air = airMass * math::NkExp(-height / 8000.f);
				const float32 haze =
					airMass * math::NkExp(-height / 1200.f) * 0.045f * (turbidity > 1.f ? turbidity - 1.f : 0.f);
				return {visible * math::NkExp(-(0.046f * air + 0.008f * airMass + 0.76f * haze)),
						visible * math::NkExp(-(0.108f * air + 0.027f * airMass + haze)),
						visible * math::NkExp(-(0.265f * air + 0.001f * airMass + 1.34f * haze))};
			}

			struct QualitySteps {
					uint32 divisor;
					float32 steps;
					float32 lightSteps;
			};

			constexpr QualitySteps kQuality[static_cast<int32>(NkCloudQuality::NK_CloudQuality_Count)] = {
				{4u, 40.f, 3.f}, {2u, 72.f, 5.f}, {1u, 112.f, 6.f}};

			const QualitySteps &StepsOf(NkCloudQuality quality) {
				const int32 i = static_cast<int32>(quality);
				const int32 last = static_cast<int32>(NkCloudQuality::NK_CloudQuality_Count) - 1;
				return kQuality[i < 0 ? 0 : (i > last ? last : i)];
			}

		} // namespace

		NkCloudVolume NkCloudPresetVolume(NkCloudPreset preset) {
			NkCloudVolume v;
			switch (preset) {
				case NkCloudPreset::NK_CloudPreset_Clear:
					v.density = 0.8f;
					v.coverage = 0.28f;
					v.altitude = 1400.f;
					v.thickness = 1100.f;
					v.scale = 0.8f;
					v.windSpeed = 8.f;
					break;
				case NkCloudPreset::NK_CloudPreset_Cloudy:
					v.density = 1.f;
					v.coverage = 0.55f;
					v.altitude = 1300.f;
					v.thickness = 2000.f;
					v.scale = 1.1f;
					v.windSpeed = 12.f;
					break;
				case NkCloudPreset::NK_CloudPreset_Overcast:
					v.density = 3.f;
					v.coverage = 1.f;
					v.altitude = 1000.f;
					v.thickness = 2800.f;
					v.scale = 1.4f;
					v.windSpeed = 14.f;
					break;
				default:
					break;
			}
			return v;
		}

		NkCloudPreset NkCloudPresetOf(const NkCloudVolume &volume) {
			if (!volume.Active())
				return NkCloudPreset::NK_CloudPreset_None;
			for (int32 i = 1; i < static_cast<int32>(NkCloudPreset::NK_CloudPreset_Count); ++i) {
				const NkCloudVolume p = NkCloudPresetVolume(static_cast<NkCloudPreset>(i));
				if (p.density == volume.density && p.coverage == volume.coverage && p.altitude == volume.altitude &&
					p.thickness == volume.thickness && p.scale == volume.scale && p.windSpeed == volume.windSpeed &&
					p.windHeading == volume.windHeading)
					return static_cast<NkCloudPreset>(i);
			}
			return NkCloudPreset::NK_CloudPreset_Count;
		}

		NkCloudVolume &NkSceneClouds() {
			static NkCloudVolume sClouds;
			return sClouds;
		}

		uint32 NkCloudTargetDivisor(NkCloudQuality quality) {
			return StepsOf(quality).divisor;
		}

		void NkVolumetricClouds::Init(NkIDevice *device, NkShaderLibrary *shaders, NkResources *resources) {
			mDevice = device;
			mShaders = shaders;
			mResources = resources;
		}

		void NkVolumetricClouds::Shutdown() {
			if (!mDevice)
				return;
			for (NkPipelineHandle &pipeline : mPipelineOf) {
				if (pipeline.IsValid())
					mDevice->DestroyPipeline(pipeline);
				pipeline = {};
			}
			if (mShadowMap.IsValid())
				mDevice->DestroyTexture(mShadowMap);
			mShadowMap = {};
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
			if (mShape.IsValid())
				mDevice->DestroyTexture(mShape);
			if (mDetail.IsValid())
				mDevice->DestroyTexture(mDetail);
			if (mWeather.IsValid())
				mDevice->DestroyTexture(mWeather);
			mLayout = {};
			mShape = {};
			mDetail = {};
			mWeather = {};
			mTarget = {};
			mShadowKnown = false;
			mDevice = nullptr;
		}

		void NkVolumetricClouds::ResetComposePipeline() {
			NkPipelineHandle &pipeline = mPipelineOf[static_cast<uint32>(Pass::Compose)];
			if (mDevice && pipeline.IsValid())
				mDevice->DestroyPipeline(pipeline);
			pipeline = {};
		}

		bool NkVolumetricClouds::EnsureNoise() {
			if (mShape.IsValid() && mDetail.IsValid() && mWeather.IsValid())
				return true;
			if (mNoiseFailed)
				return false;
			auto upload = [this](const NkCloudNoiseVolume &v, const char *name) {
				NkTextureDesc d = NkTextureDesc::Tex3D(v.size, v.size, v.size, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm);
				d.mipLevels = v.levels;
				d.bindFlags = NkBindFlags::NK_BindFlags_Shader_Resource;
				d.debugName = name;
				NkTextureHandle t = mDevice->CreateTexture(d);
				for (uint32 level = 0; level < v.levels && t.IsValid(); ++level) {
					const uint32 s = v.size >> level;
					mDevice->WriteTextureRegion(t, v.texels.Data() + v.offset[level], 0, 0, 0, s, s, s, level);
				}
				return t;
			};
			NkCloudNoiseVolume volume;
			NkCloudBakeShape(128u, volume);
			mShape = upload(volume, "CloudShape");
			const uint32 weatherSize = 512u;
			NkVector<uint8> weather;
			NkCloudBakeWeather(weatherSize, weather);
			NkCloudField::KeepNoise(volume, weather, weatherSize);
			NkCloudBakeDetail(64u, volume);
			mDetail = upload(volume, "CloudDetail");
			NkTextureDesc wd =
				NkTextureDesc::Tex2D(weatherSize, weatherSize, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm, 1u);
			wd.debugName = "CloudWeather";
			mWeather = mDevice->CreateTexture(wd);
			if (mWeather.IsValid())
				mDevice->WriteTexture(mWeather, weather.Data());
			mNoiseFailed = !(mShape.IsValid() && mDetail.IsValid() && mWeather.IsValid());
			logger.Info("[NkVolumetricClouds] bruits : forme {0}, detail {1}, meteo {2}\n", mShape.IsValid() ? 1 : 0,
						mDetail.IsValid() ? 1 : 0, mWeather.IsValid() ? 1 : 0);
			return !mNoiseFailed;
		}

		bool NkVolumetricClouds::EnsureLayout() {
			if (mLayout.IsValid())
				return true;
			NkDescriptorSetLayoutDesc dl;
			dl.Add(0, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
				   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			for (uint32 b = 1; b <= 4u; ++b)
				dl.Add(b, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mLayout = mDevice->CreateDescriptorSetLayout(dl);
			for (uint32 i = 0; i < kRing && mLayout.IsValid(); ++i) {
				mSets[i] = mDevice->AllocateDescriptorSet(mLayout);
				mBuffers[i] = mDevice->CreateBuffer(NkBufferDesc::Uniform(sizeof(Block)));
				if (mSets[i].IsValid() && mBuffers[i].IsValid())
					mDevice->BindUniformBuffer(mSets[i], 0, mBuffers[i]);
			}
			return mLayout.IsValid();
		}

		bool NkVolumetricClouds::EnsurePipeline(Pass pass, NkRenderPassHandle renderPass) {
			static const char *const kShaderName[static_cast<uint32>(Pass::Count)] = {"Clouds", "CloudsComposite",
																						"CloudShadow", "Clouds"};
			NkPipelineHandle &pipeline = mPipelineOf[static_cast<uint32>(pass)];
			if (pipeline.IsValid())
				return true;
			::nkentseu::NkShaderHandle &shader = mShaderOf[static_cast<uint32>(pass)];
			const char *name = kShaderName[static_cast<uint32>(pass)];
			if (!shader.IsValid()) {
				const auto program = mShaders->LoadOrCompileVF(name, "", "");
				if (program.IsValid())
					shader = mShaders->GetRHIHandle(program);
			}
			if (!shader.IsValid())
				return false;
			NkGraphicsPipelineDesc pd;
			pd.shader = shader;
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.debugName = name;
			pd.renderPass = renderPass;
			pd.descriptorSetLayouts.PushBack(mLayout);
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.blend = NkBlendDesc::Opaque();
			if (pass == Pass::Compose || pass == Pass::Mirror) {
				// La profondeur du ciel (1) : rien ne s'écrit devant un objet déjà dessiné.
				pd.depthStencil.depthTestEnable = true;
				pd.depthStencil.depthWriteEnable = false;
				pd.depthStencil.depthCompareOp = ::nkentseu::NkCompareOp::NK_CompareOp_Less_Equal;
				// couleur = nuages + ciel x part qui passe ; l'alpha de la scène reste celui du ciel.
				NkBlendAttachment &a = pd.blend.attachments[0];
				a.blendEnable = true;
				a.srcColor = NkBlendFactor::NK_BlendFactor_One;
				a.dstColor = NkBlendFactor::NK_BlendFactor_Src_Alpha;
				a.srcAlpha = NkBlendFactor::NK_BlendFactor_Zero;
				a.dstAlpha = NkBlendFactor::NK_BlendFactor_One;
			}
			pipeline = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[NkVolumetricClouds] pipeline {0} ({1}) : valide={2}\n", name, static_cast<uint32>(pass),
						pipeline.IsValid() ? 1 : 0);
			return pipeline.IsValid();
		}

		void NkVolumetricClouds::UpdateSkyLight(const NkSkyParams &sky) {
			// Le ciel ne se relit que s'il a changé : le modèle mesuré coûte une interpolation de tables.
			const float32 key[10] = {static_cast<float32>(static_cast<int32>(sky.model)),
									 sky.turbidity,
									 sky.sunIntensity,
									 sky.sunDirection.x,
									 sky.sunDirection.y,
									 sky.sunDirection.z,
									 Luminance(sky.skyTop),
									 Luminance(sky.horizon),
									 Luminance(sky.ground),
									 sky.skyTop.z};
			bool same = mSkyKnown;
			for (uint32 i = 0; i < 10u; ++i) {
				same = same && key[i] == mSkyKey[i];
				mSkyKey[i] = key[i];
			}
			if (same)
				return;
			mSkyKnown = true;
			NkVec3f directions[12];
			uint32 n = 0;
			for (uint32 k = 0; k < 4u; ++k) {
				const float32 a = (static_cast<float32>(k) + 0.5f) * kPi * 0.5f;
				directions[n++] = {0.42f * math::NkCos(a), 0.9075f, 0.42f * math::NkSin(a)};
			}
			for (uint32 k = 0; k < 8u; ++k) {
				const float32 a = (static_cast<float32>(k) + 0.5f) * kPi * 0.25f;
				directions[n++] = {0.9848f * math::NkCos(a), 0.1736f, 0.9848f * math::NkSin(a)};
			}
			NkVec3f radiance[12];
			NkSkyRadianceSamples(sky, directions, n, radiance);
			mZenith = {0.f, 0.f, 0.f};
			mHorizon = {0.f, 0.f, 0.f};
			for (uint32 k = 0; k < n; ++k) {
				NkVec3f &sum = k < 4u ? mZenith : mHorizon;
				const float32 w = k < 4u ? 0.25f : 0.125f;
				sum.x += radiance[k].x * w;
				sum.y += radiance[k].y * w;
				sum.z += radiance[k].z * w;
			}
		}

		void NkVolumetricClouds::FillBlock(const NkCloudVolume &volume, const NkSkyParams &sky, const View &view,
										   uint32 width, uint32 height, Block &block) {
			const QualitySteps &steps = StepsOf(volume.quality);
			const float32 tanX = 1.f / view.proj[0][0];
			const float32 tanY = 1.f / view.proj[1][1];
			// Les lignes de la rotation de la vue sont les axes de la caméra dans le monde.
			const NkMat4f &v = view.view;
			block.rayX = {v[0][0] * tanX, v[1][0] * tanX, v[2][0] * tanX, static_cast<float32>(width)};
			block.rayY = {v[0][1] * tanY * view.yFlip, v[1][1] * tanY * view.yFlip, v[2][1] * tanY * view.yFlip,
						  static_cast<float32>(height)};
			block.rayZ = {-v[0][2], -v[1][2], -v[2][2], 2.f * tanY / static_cast<float32>(height > 0u ? height : 1u)};
			if (view.mirrored) {
				// Le miroir garde la vraie caméra et retourne le monde : ce sont les rayons qu'on retourne ici.
				const NkMat4f &m = view.mirror;
				auto reflect = [&m](NkVec4f &axis) {
					axis = {m[0][0] * axis.x + m[1][0] * axis.y + m[2][0] * axis.z,
							m[0][1] * axis.x + m[1][1] * axis.y + m[2][1] * axis.z,
							m[0][2] * axis.x + m[1][2] * axis.y + m[2][2] * axis.z, axis.w};
				};
				reflect(block.rayX);
				reflect(block.rayY);
				reflect(block.rayZ);
			}
			// Le nombre d'or décale les pas d'une image à l'autre : l'anticrénelage temporel en fait la moyenne.
			block.eye = {view.eye.x, view.eye.y, view.eye.z,
						 Wrap(0.61803398875 * static_cast<float64>(view.frame & 1023u))};
			const float32 thickness = volume.thickness < 50.f ? 50.f : volume.thickness;
			const float32 coverage = volume.coverage < 0.f ? 0.f : (volume.coverage > 1.f ? 1.f : volume.coverage);
			block.layer = {volume.altitude < 50.f ? 50.f : volume.altitude, thickness, volume.density * kExtinction,
						   coverage};
			const float32 scale = volume.scale < 0.1f ? 0.1f : volume.scale;
			const float64 shape = 1.0 / (kShapePeriod * scale);
			const float64 detail = 1.0 / (kDetailPeriod * scale);
			const float64 weather = 1.0 / (kWeatherPeriod * scale);
			block.frequency = {static_cast<float32>(shape), static_cast<float32>(detail), static_cast<float32>(weather),
							   steps.steps};
			const float32 heading = volume.windHeading * kPi / 180.f;
			const float32 windX = math::NkSin(heading);
			const float32 windZ = math::NkCos(heading);
			const float64 time = static_cast<float64>(view.time) + static_cast<float64>(volume.timeOffset);
			const float64 travel = static_cast<float64>(volume.windSpeed) * time;
			// LA TRANSFORMATION : la forme traverse son propre volume de bas en haut et va un peu plus vite que la
			// météo ; un nuage gonfle, se creuse et se défait au lieu de glisser comme une image.
			const float64 rise = time * (1.2 + 0.12 * static_cast<float64>(volume.windSpeed));
			block.shapeShift = {Wrap(-travel * 1.06 * windX * shape), Wrap(-rise * shape),
								Wrap(-travel * 1.06 * windZ * shape), volume.diagnosticDepth};
			block.detailShift = {Wrap(-travel * 1.12 * windX * detail), Wrap(-rise * 2.2 * detail),
								 Wrap(-travel * 1.12 * windZ * detail), steps.lightSteps};
			block.weatherShift = {Wrap(-travel * windX * weather), Wrap(-travel * windZ * weather),
								  windX * thickness * 0.30f, windZ * thickness * 0.30f};
			NkVec3f sun = {-sky.sunDirection.x, -sky.sunDirection.y, -sky.sunDirection.z};
			const float32 length = math::NkSqrt(sun.x * sun.x + sun.y * sun.y + sun.z * sun.z);
			sun = length > 1e-6f ? NkVec3f{sun.x / length, sun.y / length, sun.z / length} : NkVec3f{0.f, 1.f, 0.f};
			block.toSun = {sun.x, sun.y, sun.z, 0.f};

			UpdateSkyLight(sky);
			const float32 g = view.skyIntensity;
			// Un dégradé choisi à la main n'a pas d'unité : son soleil se cale sur son propre zénith.
			const bool measured = sky.model != NkSkyModel::NK_SkyModel_Gradient;
			const float32 reference = (measured ? 1.f : Luminance(mZenith)) * sky.sunIntensity;
			const NkVec3f through = SunTransmittance(sun.y, volume.altitude + thickness * 0.5f, sky.turbidity);
			NkVec3f light = {kSunToZenith * reference * through.x * sky.sunColor.x,
							 kSunToZenith * reference * through.y * sky.sunColor.y,
							 kSunToZenith * reference * through.z * sky.sunColor.z};
			// L'auréole accompagne le soleil : l'air en a dévié une part sans la perdre, de la couleur de l'horizon. Sans
			// elle, les nuages du couchant seraient d'un rouge pur sous un ciel jaune.
			// Plus le soleil est bas, plus l'air traversé est long, et plus cette part grandit.
			const float32 share = 0.35f + 0.27f * (1.f - SmoothStep(0.05f, 0.35f, sun.y));
			const float32 halo = share * Luminance(light) / (Luminance(mHorizon) + 1e-6f);
			light = {light.x * (1.f - share) + mHorizon.x * halo, light.y * (1.f - share) + mHorizon.y * halo,
					 light.z * (1.f - share) + mHorizon.z * halo};
			block.sunLight = {light.x * g, light.y * g, light.z * g, 0.f};
			block.zenith = {mZenith.x * g, mZenith.y * g, mZenith.z * g, 0.f};
			block.horizon = {mHorizon.x * g, mHorizon.y * g, mHorizon.z * g, 0.f};
			// Le sol reçoit le soleil par les trouées et le ciel partout ; il en renvoie une part vers la base des
			// nuages.
			const float32 open = (1.f - 0.85f * coverage) * (sun.y > 0.f ? sun.y : 0.f);
			const float32 bounce = kGroundAlbedo / kPi;
			block.ground = {bounce * (light.x * open + kPi * 0.5f * (mZenith.x + mHorizon.x)) * g,
							bounce * (light.y * open + kPi * 0.5f * (mZenith.y + mHorizon.y)) * 0.96f * g,
							bounce * (light.z * open + kPi * 0.5f * (mZenith.z + mHorizon.z)) * 0.88f * g, 0.f};
			block.tint = {volume.tint.x, volume.tint.y, volume.tint.z, 0.f};
		}

		bool NkVolumetricClouds::Draw(NkICommandBuffer *cmd, Pass pass, NkTextureHandle input, const Block &block) {
			const uint32 k = mCursor % kRing;
			mCursor++;
			if (!mSets[k].IsValid() || !mBuffers[k].IsValid())
				return false;
			mDevice->WriteBuffer(mBuffers[k], &block, sizeof(Block), 0);
			const NkSamplerHandle repeat = mResources->GetSamplerLinearRepeat();
			mDevice->BindTextureSampler(mSets[k], 1, mShape, repeat);
			mDevice->BindTextureSampler(mSets[k], 2, mDetail, repeat);
			mDevice->BindTextureSampler(mSets[k], 3, mWeather, repeat);
			mDevice->BindTextureSampler(mSets[k], 4, input, mResources->GetSamplerLinearClamp());
			cmd->BindGraphicsPipeline(mPipelineOf[static_cast<uint32>(pass)]);
			cmd->BindDescriptorSet(mSets[k], 0);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		bool NkVolumetricClouds::Trace(NkICommandBuffer *cmd, const NkCloudVolume &volume, const NkSkyParams &sky,
									   const View &view, NkTextureHandle target, uint32 width, uint32 height,
									   NkRenderPassHandle renderPass) {
			mTarget = {};
			if (!mDevice || !mShaders || !mResources || !cmd || !target.IsValid() || !volume.Active())
				return false;
			if (!EnsureNoise() || !EnsureLayout() || !EnsurePipeline(Pass::Trace, renderPass)) {
				if (!mFailureReported)
					logger.Error("[NkVolumetricClouds] passe impossible (bruits, nuanceur ou pipeline)\n");
				mFailureReported = true;
				return false;
			}
			FillBlock(volume, sky, view, width, height, mBlock);
			if (!Draw(cmd, Pass::Trace, mWeather, mBlock))
				return false;
			mTarget = target;
			return true;
		}

		void NkVolumetricClouds::Compose(NkICommandBuffer *cmd, uint32 width, uint32 height,
										 NkRenderPassHandle renderPass) {
			if (!mTarget.IsValid() || !cmd || !EnsurePipeline(Pass::Compose, renderPass))
				return;
			// Les deux tailles servent à lire la cible réduite au bon endroit.
			mBlock.rayX.w = static_cast<float32>(width);
			mBlock.rayY.w = static_cast<float32>(height);
			Draw(cmd, Pass::Compose, mTarget, mBlock);
			mTarget = {};
		}

		NkTextureHandle NkVolumetricClouds::ShadowMap() {
			if (!mShadowMap.IsValid() && mDevice) {
				NkTextureDesc d =
					NkTextureDesc::RenderTarget(kShadowSize, kShadowSize, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm);
				d.debugName = "CloudShadow";
				mShadowMap = mDevice->CreateTexture(d);
			}
			return mShadowMap;
		}

		bool NkVolumetricClouds::CastShadow(NkICommandBuffer *cmd, const NkCloudVolume &volume, const NkSkyParams &sky,
											const View &view, const NkVec3f &lightDirection, float32 borderPass,
											NkRenderPassHandle renderPass) {
			if (!mDevice || !mShaders || !mResources || !cmd || !volume.Active())
				return false;
			if (!EnsureNoise() || !EnsureLayout() || !EnsurePipeline(Pass::Shadow, renderPass))
				return false;
			Block block;
			FillBlock(volume, sky, view, kShadowSize, kShadowSize, block);
			// Le repère du nuanceur (NkCloudSunPass, NkShadowAtlas.glsli) : les deux doivent rester d'accord.
			const float32 length = math::NkSqrt(lightDirection.x * lightDirection.x + lightDirection.y * lightDirection.y +
												lightDirection.z * lightDirection.z);
			const float32 inv = 1.f / (length > 1e-6f ? length : 1e-6f);
			const NkVec3f f = {lightDirection.x * inv, lightDirection.y * inv, lightDirection.z * inv};
			const NkVec3f world = (f.y > 0.99f || f.y < -0.99f) ? NkVec3f{1.f, 0.f, 0.f} : NkVec3f{0.f, 1.f, 0.f};
			NkVec3f side = {world.y * f.z - world.z * f.y, world.z * f.x - world.x * f.z,
							world.x * f.y - world.y * f.x};
			const float32 sideInv = 1.f / math::NkSqrt(side.x * side.x + side.y * side.y + side.z * side.z);
			side = {side.x * sideInv, side.y * sideInv, side.z * sideInv};
			const NkVec3f up = {f.y * side.z - f.z * side.y, f.z * side.x - f.x * side.z, f.x * side.y - f.y * side.x};
			block.rayX = {side.x, side.y, side.z, static_cast<float32>(kShadowSize)};
			block.rayY = {up.x, up.y, up.z, kShadowTile};
			block.rayZ = {borderPass, 0.f, 0.f, 0.f};
			block.toSun = {-f.x, -f.y, -f.z, 0.f};
			// En une seconde le vent déplace une ombre de moins d'un texel : une bande par image suffit. Tout se refait
			// quand la carte ne vaut plus rien : premier appel, réglage, soleil, saut dans le temps, caméra partie loin.
			const float32 time = view.time + volume.timeOffset;
			const float32 key[10] = {volume.density, volume.coverage,  volume.altitude,	   volume.thickness, volume.scale,
									 volume.windSpeed, volume.windHeading, f.x, f.y, f.z};
			bool whole = !mShadowKnown || time < mShadowTime || time > mShadowTime + 2.f;
			for (uint32 i = 0; i < 10u; ++i) {
				const float32 change = key[i] - mShadowKey[i];
				whole = whole || (i < 7u ? change != 0.f : (change > 1e-3f || change < -1e-3f));
			}
			const float32 dx = view.eye.x - mShadowEye.x;
			const float32 dz = view.eye.z - mShadowEye.z;
			whole = whole || dx * dx + dz * dz > 800.f * 800.f;
			mShadowTime = time;
			if (whole) {
				for (uint32 i = 0; i < 10u; ++i)
					mShadowKey[i] = key[i];
				mShadowEye = view.eye;
				mShadowBand = 0u;
			} else {
				const int32 size = static_cast<int32>(kShadowSize);
				const int32 band = size / static_cast<int32>(kShadowBands);
				NkRect2D strip{0, static_cast<int32>(mShadowBand) * band, size, band};
				cmd->SetScissor(strip);
				mShadowBand = (mShadowBand + 1u) % kShadowBands;
				if (mShadowBand == 0u)
					mShadowEye = view.eye;
			}
			mShadowKnown = Draw(cmd, Pass::Shadow, mWeather, block);
			return mShadowKnown;
		}

		void NkVolumetricClouds::TraceMirror(NkICommandBuffer *cmd, const NkCloudVolume &volume, const NkSkyParams &sky,
											 const View &view, uint32 width, uint32 height,
											 NkRenderPassHandle renderPass) {
			if (!mDevice || !mShaders || !mResources || !cmd || !volume.Active())
				return;
			if (!EnsureNoise() || !EnsureLayout() || !EnsurePipeline(Pass::Mirror, renderPass))
				return;
			NkCloudVolume light = volume;
			light.quality = NkCloudQuality::NK_CloudQuality_Low;
			Block block;
			FillBlock(light, sky, view, width, height, block);
			Draw(cmd, Pass::Mirror, mWeather, block);
		}

	} // namespace renderer
} // namespace nkentseu
