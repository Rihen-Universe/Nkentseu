/**
 * @file NkSfxMeasure.cpp
 * @brief Le calcul des mesures d'un son (voir NkSfxMeasure.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSFXCore/NkSfxMeasure.h"

#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace sfx {

		namespace {

			/// La valeur absolue.
			float32 Absolute(float32 x) noexcept {
				return x < 0.f ? -x : x;
			}

			/// Le plus grand des deux.
			float32 Largest(float32 a, float32 b) noexcept {
				return a > b ? a : b;
			}

			/// Un gain linéaire, en décibels ; -200 pour le silence.
			float32 ToDecibels(float64 linear) noexcept {
				return linear > 1e-10 ? static_cast<float32>(20. * math::NkLog(linear) / 2.302585092994046) : -200.f;
			}

			/// Les bits d'un flottant.
			uint32 FloatToBits(float32 x) noexcept {
				union {
						float32 real;
						uint32 bits;
				} pun;

				pun.real = x;
				return pun.bits;
			}

		} // namespace

		NkSfxMeasure NkSfxMeasureSample(const audio::NkAudioSample &sample) noexcept {
			NkSfxMeasure result;
			if (!sample.IsValid()) {
				return result;
			}
			const usize channels = static_cast<usize>(sample.channels);
			const usize frames = sample.frameCount;
			float32 peak = 0.f;
			float64 energy = 0.;
			uint64 crossings = 0u;
			uint64 hash = 0xCBF29CE484222325ull;
			for (usize c = 0u; c < channels; ++c) {
				float64 sum = 0.;
				float32 insideBreak = 0.f;
				float32 seamBreak = 0.f;
				// Les deux derniers échantillons précèdent le premier : la boucle est lue comme un anneau.
				float32 before = sample.data[(frames - 1u) * channels + c];
				float32 beforeThat = frames > 1u ? sample.data[(frames - 2u) * channels + c] : before;
				for (usize i = 0u; i < frames; ++i) {
					const float32 value = sample.data[i * channels + c];
					peak = Largest(peak, Absolute(value));
					sum += value;
					energy += static_cast<float64>(value) * value;
					crossings += i > 0u && (value >= 0.f) != (before >= 0.f) ? 1u : 0u;
					hash = (hash ^ FloatToBits(value)) * 0x100000001B3ull;
					const float32 bend = Absolute(value - 2.f * before + beforeThat);
					if (i < 2u) {
						seamBreak = Largest(seamBreak, bend);
					} else {
						insideBreak = Largest(insideBreak, bend);
					}
					beforeThat = before;
					before = value;
				}
				result.firstSample = Largest(result.firstSample, Absolute(sample.data[c]));
				result.lastSample = Largest(result.lastSample, Absolute(sample.data[(frames - 1u) * channels + c]));
				result.meanOffset =
					Largest(result.meanOffset, Absolute(static_cast<float32>(sum / static_cast<float64>(frames))));
				if (insideBreak > 0.f) {
					result.seamRatio = Largest(result.seamRatio, seamBreak / insideBreak);
				}
			}
			const float64 total = static_cast<float64>(frames) * static_cast<float64>(channels);
			result.peakDb = ToDecibels(peak);
			result.rmsDb = ToDecibels(math::NkSqrt(energy / total));
			result.brightnessHz =
				static_cast<float32>(static_cast<float64>(crossings) * sample.sampleRate / (2. * total));
			result.fingerprint = hash;
			return result;
		}

	} // namespace sfx
} // namespace nkentseu
