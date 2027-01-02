/**
 * @file NkCloudField.cpp
 * @brief Les nuages en volume marchés sur le processeur (voir l'en-tête).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/Environment/NkCloudField.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace renderer {

		namespace {
			constexpr float32 kPi = 3.14159265f;
			constexpr float32 kEarth = 6360000.f;
			constexpr float32 kFar = 48000.f;
			constexpr float32 kHaze = 42000.f;
			constexpr float32 kRelief = 0.55f;

			/// Les bruits gardés : deux octets par texel, la forme au niveau 1 (64 au cube pour une forme de 128).
			struct KeptNoise {
					uint32 shapeSize = 0;
					uint32 weatherSize = 0;
					NkVector<uint8> shape;
					NkVector<uint8> weather;
			};

			KeptNoise &Kept() {
				static KeptNoise sKept;
				return sKept;
			}

			float32 Clamp(float32 v, float32 a, float32 b) {
				return v < a ? a : (v > b ? b : v);
			}

			float32 Mix(float32 a, float32 b, float32 t) {
				return a + (b - a) * t;
			}

			float32 Smooth(float32 a, float32 b, float32 x) {
				const float32 t = Clamp((x - a) / (b - a), 0.f, 1.f);
				return t * t * (3.f - 2.f * t);
			}

			float32 Gray(const NkVec3f &c) {
				return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z;
			}

			/// Le texel de gauche et la part du suivant, pour une coordonnée qui se répète (taille : puissance de deux).
			void Split(float32 u, uint32 size, uint32 &a, uint32 &b, float32 &t) {
				const float32 x = (u - math::NkFloor(u)) * static_cast<float32>(size) - 0.5f + static_cast<float32>(size);
				const float32 whole = math::NkFloor(x);
				t = x - whole;
				a = static_cast<uint32>(whole) & (size - 1u);
				b = (a + 1u) & (size - 1u);
			}

			NkVec2f ReadWeather(float32 u, float32 v) {
				const KeptNoise &n = Kept();
				uint32 x0, x1, y0, y1;
				float32 tx, ty;
				Split(u, n.weatherSize, x0, x1, tx);
				Split(v, n.weatherSize, y0, y1, ty);
				const uint8 *p = n.weather.Data();
				float32 r[2];
				for (uint32 c = 0; c < 2u; ++c) {
					const float32 low = Mix(p[(y0 * n.weatherSize + x0) * 2u + c], p[(y0 * n.weatherSize + x1) * 2u + c], tx);
					const float32 high =
						Mix(p[(y1 * n.weatherSize + x0) * 2u + c], p[(y1 * n.weatherSize + x1) * 2u + c], tx);
					r[c] = Mix(low, high, ty) / 255.f;
				}
				return {r[0], r[1]};
			}

			NkVec2f ReadShape(float32 u, float32 v, float32 w) {
				const KeptNoise &n = Kept();
				const uint32 s = n.shapeSize;
				uint32 x0, x1, y0, y1, z0, z1;
				float32 tx, ty, tz;
				Split(u, s, x0, x1, tx);
				Split(v, s, y0, y1, ty);
				Split(w, s, z0, z1, tz);
				const uint8 *p = n.shape.Data();
				float32 r[2];
				for (uint32 c = 0; c < 2u; ++c) {
					float32 plane[2];
					for (uint32 k = 0; k < 2u; ++k) {
						const uint32 z = (k == 0u ? z0 : z1) * s;
						const float32 low = Mix(p[((z + y0) * s + x0) * 2u + c], p[((z + y0) * s + x1) * 2u + c], tx);
						const float32 high = Mix(p[((z + y1) * s + x0) * 2u + c], p[((z + y1) * s + x1) * 2u + c], tx);
						plane[k] = Mix(low, high, ty);
					}
					r[c] = Mix(plane[0], plane[1], tz) / 255.f;
				}
				return {r[0], r[1]};
			}

			float32 Phase(float32 g, float32 c) {
				const float32 k = 1.f + g * g - 2.f * g * c;
				return (1.f - g * g) / (4.f * kPi * k * math::NkSqrt(k));
			}

		} // namespace

		NkCloudSceneLight &NkSceneCloudLight() {
			static NkCloudSceneLight sLight;
			return sLight;
		}

		void NkCloudField::KeepNoise(const NkCloudNoiseVolume &shape, const NkVector<uint8> &weather,
									 uint32 weatherSize) {
			KeptNoise &n = Kept();
			if (n.shapeSize > 0u || shape.levels < 2u)
				return; // les bruits ne changent jamais : la première copie est la bonne
			const uint32 size = shape.size >> 1u;
			const uint8 *src = shape.texels.Data() + shape.offset[1];
			n.shape.Resize(size * size * size * 2u);
			for (uint32 i = 0; i < size * size * size; ++i) {
				n.shape[i * 2u] = src[i * 4u];
				n.shape[i * 2u + 1u] = src[i * 4u + 1u];
			}
			n.weather.Resize(weatherSize * weatherSize * 2u);
			for (uint32 i = 0; i < weatherSize * weatherSize; ++i) {
				n.weather[i * 2u] = weather[i * 4u];
				n.weather[i * 2u + 1u] = weather[i * 4u + 1u];
			}
			n.weatherSize = weatherSize;
			n.shapeSize = size;
		}

		bool NkCloudField::Ready() {
			return Kept().shapeSize > 0u;
		}

		void NkCloudField::Prepare(const NkCloudVolume &volume, const NkSkyParams &sky, float32 time,
								   const NkVec3f &eye) {
			NkVolumetricClouds::View view;
			view.view = NkMat4f::Identity();
			view.proj = NkMat4f::Identity();
			// L'ambiance est celle du sol : une caméra montée dans la couche n'y change rien.
			view.eye = {eye.x, 2.f, eye.z};
			view.time = time;
			NkCloudVolume medium = volume;
			medium.quality = NkCloudQuality::NK_CloudQuality_Low;
			medium.diagnosticDepth = 0.f;
			mSource.FillBlock(medium, sky, view, 1u, 1u, mBlock);
			mClosed = Smooth(0.80f, 1.f, mBlock.layer.w);
		}

		float32 NkCloudField::Height(const NkVec3f &fromEye) const {
			return mBlock.eye.y + fromEye.y + (fromEye.x * fromEye.x + fromEye.z * fromEye.z) / (2.f * kEarth);
		}

		float32 NkCloudField::Reach(float32 dirY, float32 target) const {
			const float32 a = (1.f - dirY * dirY) / (2.f * kEarth);
			const float32 c = mBlock.eye.y - target;
			const float32 inside = dirY * dirY - 4.f * a * c;
			const float32 root = math::NkSqrt(inside > 0.f ? inside : 0.f);
			const float32 bottom = -(dirY + root);
			return 2.f * c / (bottom < -1e-9f ? bottom : -1e-9f);
		}

		NkVec2f NkCloudField::Density(const NkVec3f &p, float32 hf) const {
			const NkVolumetricClouds::Block &b = mBlock;
			const float32 sx = p.x - b.weatherShift.z * hf;
			const float32 sz = p.z - b.weatherShift.w * hf;
			const NkVec2f weather = ReadWeather(sx * b.frequency.z + b.weatherShift.x, sz * b.frequency.z + b.weatherShift.y);
			const float32 cover = b.layer.w;
			const float32 present = Clamp((weather.x - 1.f + cover * 1.35f) / 0.35f, 0.f, 1.f);
			float32 top = Mix(0.28f, 1.f, present * Mix(0.45f, 1.f, weather.y));
			top = Mix(top, top > 0.72f ? top : 0.72f, Smooth(0.85f, 1.f, cover));
			if (present <= 0.f || hf >= top)
				return {0.f, top};
			const float32 f = b.frequency.x;
			const NkVec2f shape =
				ReadShape(sx * f + b.shapeShift.x, p.y * f + b.shapeShift.y, sz * f + b.shapeShift.z);
			const float32 rise = hf / top;
			const float32 fill = present * Mix(0.72f, 1.25f, Smooth(0.6f, 1.f, cover)) * (1.f - rise * rise * 0.85f);
			float32 d = Clamp((shape.x - 1.f + fill) / 0.40f, 0.f, 1.f);
			const float32 floorAt = Mix(0.13f * (1.f - shape.y), 0.16f * (1.f - shape.x), mClosed);
			d *= Smooth(floorAt, floorAt + Mix(0.06f, 0.14f, mClosed), hf) * (1.f - Smooth(0.85f, 1.f, rise));
			const float32 bite = (1.f - shape.y) * Mix(0.45f, 0.12f, mClosed) * (1.f - d * 0.6f);
			d = Clamp((d - bite) / (1.f - bite), 0.f, 1.f);
			if (d > 0.f) // le relief moyen : les cellules fines à leur valeur centrale
				d = Clamp((d - 0.5f * kRelief * (1.f - 0.6f * mClosed)) * 2.6f, 0.f, 1.f);
			return {d * Mix(0.55f, 1.25f, rise), top};
		}

		float32 NkCloudField::SunDepth(const NkVec3f &p) const {
			const NkVolumetricClouds::Block &b = mBlock;
			float32 sum = 0.f;
			float32 at = 0.f;
			float32 stride = 90.f;
			for (int32 k = 0; k < 3; ++k) {
				const float32 s = at + stride * 0.5f;
				const NkVec3f q = {p.x + b.toSun.x * s, p.y + b.toSun.y * s, p.z + b.toSun.z * s};
				const float32 hf = (q.y - b.layer.x) / b.layer.y;
				if (hf >= 1.f)
					break;
				if (hf > 0.f)
					sum += Density(q, hf).x * stride;
				at += stride;
				stride *= 2.4f;
			}
			const float32 sunY = b.toSun.y > 0.05f ? b.toSun.y : 0.05f;
			const float32 rest = (b.layer.x + b.layer.y - p.y) / sunY - at;
			if (rest > 0.f && at > 0.f) {
				const float32 mean = sum / at * b.layer.w * b.layer.w;
				const float32 least = 0.4f * mClosed;
				sum += (mean > least ? mean : least) * (rest < 20000.f ? rest : 20000.f);
			}
			return sum * b.layer.z;
		}

		NkVec4f NkCloudField::March(const NkVec3f &dir) const {
			const NkVolumetricClouds::Block &b = mBlock;
			if (dir.y <= 0.f)
				return {0.f, 0.f, 0.f, 1.f};
			const float32 base = b.layer.x;
			const float32 thickness = b.layer.y;
			const float32 enter = Reach(dir.y, base);
			const float32 exit = Reach(dir.y, base + thickness);
			const float32 leave = exit < kFar ? exit : kFar;
			NkVec3f light = {0.f, 0.f, 0.f};
			float32 through = 1.f;
			float32 meanSum = 0.f;
			float32 meanWeight = 0.f;
			const float32 sunUp = Clamp(b.toSun.y * 0.8f + 0.30f, 0.12f, 1.f);
			const NkVec3f sun = {b.sunLight.x, b.sunLight.y, b.sunLight.z};
			const NkVec3f above0 = {b.zenith.x * 0.6f + b.horizon.x * 0.4f, b.zenith.y * 0.6f + b.horizon.y * 0.4f,
									b.zenith.z * 0.6f + b.horizon.z * 0.4f};
			if (enter < leave) {
				const float32 cosine = dir.x * b.toSun.x + dir.y * b.toSun.y + dir.z * b.toSun.z;
				const float32 phase0 = Mix(Phase(0.80f, cosine), Phase(-0.25f, cosine), 0.35f);
				const float32 phase1 = Mix(Phase(0.45f, cosine), Phase(-0.12f, cosine), 0.35f);
				const float32 fine = thickness / (b.frequency.w * 0.62f);
				float32 t = enter + 0.5f * fine;
				for (int32 i = 0; i < 80 && t < leave && through >= 0.008f; ++i) {
					const float32 stepLength = fine > t * 0.03f ? fine : t * 0.03f;
					const NkVec3f rel = {dir.x * t, dir.y * t, dir.z * t};
					const NkVec3f p = {b.eye.x + rel.x, Height(rel), b.eye.z + rel.z};
					const float32 hf = (p.y - base) / thickness;
					const NkVec2f sampled = Density(p, hf);
					if (sampled.x <= 0.f) {
						t += stepLength;
						continue;
					}
					const float32 sigma = sampled.x * b.layer.z;
					const float32 depth = SunDepth(p);
					float32 scatter = math::NkExp(-depth) * phase0 + 0.5f * math::NkExp(-depth * 0.35f) * phase1;
					scatter += 0.17f * sunUp / (1.f + 0.115f * depth);
					const float32 least = 0.55f * mClosed;
					const float32 over = b.layer.z * (sampled.x > least ? sampled.x : least);
					const float32 headroom = sampled.y - hf > 0.f ? sampled.y - hf : 0.f;
					const float32 fromTop = 0.5f / (1.f + 0.16f * over * headroom * thickness * 0.6f);
					const float32 fromGround = 0.5f / (1.f + 0.16f * sigma * hf * thickness * 0.6f);
					NkVec3f ambient = {above0.x * fromTop + b.ground.x * fromGround,
									   above0.y * fromTop + b.ground.y * fromGround,
									   above0.z * fromTop + b.ground.z * fromGround};
					const float32 gray = Gray(ambient);
					ambient = {Mix(ambient.x, gray, 0.6f * mClosed), Mix(ambient.y, gray, 0.6f * mClosed),
							   Mix(ambient.z, gray, 0.6f * mClosed)};
					const float32 passing = math::NkExp(-sigma * stepLength);
					const float32 taken = through * (1.f - passing);
					light.x += (sun.x * scatter + ambient.x) * b.tint.x * taken;
					light.y += (sun.y * scatter + ambient.y) * b.tint.y * taken;
					light.z += (sun.z * scatter + ambient.z) * b.tint.z * taken;
					meanSum += t * taken;
					meanWeight += taken;
					through *= passing;
					t += stepLength;
				}
			}
			through = through < 0.01f ? 0.f : through;
			const float32 mean = meanWeight > 1e-5f ? meanSum / meanWeight : 0.f;
			const float32 clear = math::NkExp(-mean / Mix(kHaze, 15000.f, mClosed)) *
								  (1.f - Smooth(0.55f * kFar, 0.95f * kFar, mean));
			through = 1.f - (1.f - through) * clear;
			light = {light.x * clear, light.y * clear, light.z * clear};
			if (mClosed > 0.f) {
				// Ciel fermé : l'air rend la lumière tamisée par la couche (clouds.frag.nksl, « veil »).
				const float32 veil = mClosed * through * (1.f - (meanWeight <= 0.98f ? 1.f : 0.f) * (1.f - mClosed));
				const float32 column = b.layer.z * thickness * 0.5f;
				const float32 sunY = b.toSun.y > 0.1f ? b.toSun.y : 0.1f;
				const float32 bySun = 0.17f * sunUp / (1.f + 0.115f * column / sunY);
				const float32 bySky = 0.5f / (1.f + 0.10f * column);
				NkVec3f filtered = {sun.x * bySun + above0.x * bySky + b.ground.x * 0.5f,
									sun.y * bySun + above0.y * bySky + b.ground.y * 0.5f,
									sun.z * bySun + above0.z * bySky + b.ground.z * 0.5f};
				const float32 gray = Gray(filtered);
				light.x += Mix(filtered.x, gray, 0.6f * mClosed) * 1.5f * veil;
				light.y += Mix(filtered.y, gray, 0.6f * mClosed) * 1.5f * veil;
				light.z += Mix(filtered.z, gray, 0.6f * mClosed) * 1.5f * veil;
				through -= veil;
			}
			return {light.x, light.y, light.z, through};
		}

		float32 NkCloudField::SunPass() const {
			const NkVolumetricClouds::Block &b = mBlock;
			if (b.toSun.y <= 0.f)
				return 1.f;
			const float32 sunY = b.toSun.y > 0.05f ? b.toSun.y : 0.05f;
			const int32 kSide = 12;
			const int32 kSteps = 20;
			const float32 stride = b.layer.y / (sunY * static_cast<float32>(kSteps));
			float32 sum = 0.f;
			for (int32 j = 0; j < kSide; ++j)
				for (int32 i = 0; i < kSide; ++i) {
					const float32 gx = b.eye.x + ((static_cast<float32>(i) + 0.5f) / kSide - 0.5f) * 6000.f;
					const float32 gz = b.eye.z + ((static_cast<float32>(j) + 0.5f) / kSide - 0.5f) * 6000.f;
					float32 depth = 0.f;
					for (int32 k = 0; k < kSteps; ++k) {
						const float32 s = b.layer.x / sunY + stride * (static_cast<float32>(k) + 0.5f);
						const float32 hf = (static_cast<float32>(k) + 0.5f) / static_cast<float32>(kSteps);
						const NkVec3f p = {gx + b.toSun.x * s, b.layer.x + hf * b.layer.y, gz + b.toSun.z * s};
						depth += Density(p, hf).x * stride;
					}
					sum += math::NkExp(-depth * b.layer.z);
				}
			return sum / static_cast<float32>(kSide * kSide);
		}

		float32 NkCloudField::SunOnGround() const {
			const NkVec3f sun = {mBlock.sunLight.x, mBlock.sunLight.y, mBlock.sunLight.z};
			return Gray(sun) * (mBlock.toSun.y > 0.f ? mBlock.toSun.y : 0.f);
		}

	} // namespace renderer
} // namespace nkentseu
