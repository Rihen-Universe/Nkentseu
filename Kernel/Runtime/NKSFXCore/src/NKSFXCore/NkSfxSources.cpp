/**
 * @file NkSfxSources.cpp
 * @brief Le calcul des cinq sources d'une couche (voir NkSfxSources.h).
 * @details NKAudio a un générateur de tons et de bruits, mais ses bruits ont une graine fixe et son évaluateur de
 * formes d'onde est privé : les variantes et les boucles demandent ces sources-ci. Les fichiers, eux, se lisent par
 *          NkAudioLoader.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSFXCore/NkSfxSources.h"

#include "NKAudio/NkAudio.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"
#include "NKSFXCore/NkSfxRandom.h"

namespace nkentseu {
	namespace sfx {

		namespace {

			constexpr float64 TWO_PI = 6.283185307179586;

			/// Le sinus d'une phase en tours. La phase reste dans [0, 1[ : le float32 garde toute sa finesse.
			float32 SineOfTurn(float64 turn) noexcept {
				return math::NkSin(static_cast<float32>(TWO_PI * turn));
			}

			/// La partie fractionnaire d'une phase positive ou nulle.
			float64 Wrap(float64 turn) noexcept {
				return turn - math::NkFloor(turn);
			}

			/// Un gain en décibels, en linéaire.
			float32 FromDecibels(float32 decibels) noexcept {
				return math::NkPow(10.f, decibels / 20.f);
			}

			/// Ajoute une valeur à un échantillon, sur un canal ou deux.
			void Add(const NkSfxSourceTarget &target, uint32 frame, float32 value, float32 left,
					 float32 right) noexcept {
				if (target.context->channels == 1u) {
					target.samples[frame] += value;
					return;
				}
				target.samples[static_cast<usize>(frame) * 2u] += value * left;
				target.samples[static_cast<usize>(frame) * 2u + 1u] += value * right;
			}

			// -----------------------------------------------------------------
			// Le ton
			// -----------------------------------------------------------------

			/// Arrondit un saut de dent de scie ou d'impulsion sur deux échantillons (PolyBLEP) : sans cela, les
			/// harmoniques au-delà de la moitié de la fréquence d'échantillonnage reviennent en sifflements faux.
			float32 SmoothStep(float64 turn, float64 increment) noexcept {
				if (turn < increment) {
					const float32 x = static_cast<float32>(turn / increment);
					return x + x - x * x - 1.f;
				}
				if (turn > 1. - increment) {
					const float32 x = static_cast<float32>((turn - 1.) / increment);
					return x * x + x + x + 1.f;
				}
				return 0.f;
			}

			/// La valeur d'une forme d'onde à une phase dans [0, 1[.
			float32 WaveAt(const NkSfxTone &tone, float64 turn, float64 increment) noexcept {
				switch (tone.wave) {
					case NkSfxWave::NK_SfxWave_Sine:
						return SineOfTurn(turn);
					case NkSfxWave::NK_SfxWave_Triangle: {
						const float32 shifted = static_cast<float32>(Wrap(turn + 0.25));
						return shifted < 0.5f ? 4.f * shifted - 1.f : 3.f - 4.f * shifted;
					}
					case NkSfxWave::NK_SfxWave_Saw:
						return 2.f * static_cast<float32>(turn) - 1.f - SmoothStep(turn, increment);
					case NkSfxWave::NK_SfxWave_Pulse: {
						const float32 level = turn < tone.pulseWidth ? 1.f : -1.f;
						const float64 fall = Wrap(turn + 1. - tone.pulseWidth);
						return level + SmoothStep(turn, increment) - SmoothStep(fall, increment);
					}
				}
				return 0.f;
			}

			/// Un oscillateur. En boucle, sa fréquence est ajustée (d'un rien) pour finir un nombre entier de tours.
			void FillTone(const NkSfxTone &tone, const NkSfxSourceTarget &target) noexcept {
				const float64 base = tone.frequency / target.context->sampleRate;
				float64 scale = 1.;
				float64 ratio = tone.fmRatio;
				if (target.context->loop) {
					float64 total = 0.;
					for (uint32 i = 0u; i < target.frames; ++i) {
						total += base * target.control->At(NkSfxTarget::NK_SfxTarget_Pitch, i);
					}
					const float64 rounded = math::NkFloor(total + 0.5);
					const float64 turns = rounded < 1. ? 1. : rounded;
					scale = turns / total;
					// Le modulant aussi finit un nombre entier de tours.
					const float64 modulatorTurns = math::NkFloor(ratio * turns + 0.5);
					ratio = (modulatorTurns < 1. ? 1. : modulatorTurns) / turns;
				}
				float64 phase = 0.;
				for (uint32 i = 0u; i < target.frames; ++i) {
					float64 turn = phase + tone.phase;
					if (tone.fmIndex > 0.f) {
						turn += tone.fmIndex / TWO_PI * SineOfTurn(Wrap(phase * ratio));
						turn += 8.; // la modulation peut reculer : la phase reste positive
					}
					const float64 increment = base * scale * target.control->At(NkSfxTarget::NK_SfxTarget_Pitch, i);
					// Au-delà d'un demi-tour par échantillon, il n'y a plus de son juste : silence.
					if (increment < 0.5) {
						Add(target, i, WaveAt(tone, Wrap(turn), increment), 1.f, 1.f);
					}
					phase += increment;
				}
			}

			// -----------------------------------------------------------------
			// Le bruit
			// -----------------------------------------------------------------

			/// Colore un bruit blanc. L'état suit un canal d'un bout à l'autre.
			struct NkNoiseFilter {
					float32 state[7] = {};

					/// Rose : la somme de filtres du premier ordre de Paul Kellet, -3 dB par octave à 0,05 dB près.
					float32 Pink(float32 white) noexcept {
						state[0] = 0.99886f * state[0] + white * 0.0555179f;
						state[1] = 0.99332f * state[1] + white * 0.0750759f;
						state[2] = 0.96900f * state[2] + white * 0.1538520f;
						state[3] = 0.86650f * state[3] + white * 0.3104856f;
						state[4] = 0.55000f * state[4] + white * 0.5329522f;
						state[5] = -0.7616f * state[5] - white * 0.0168980f;
						float32 pink = white * 0.5362f + state[6];
						for (uint32 i = 0u; i < 6u; ++i) {
							pink += state[i];
						}
						state[6] = white * 0.115926f;
						return pink * 0.17f;
					}

					/// Brun : une somme qui oublie lentement, -6 dB par octave.
					float32 Brown(float32 white) noexcept {
						state[0] = 0.997f * state[0] + white * 0.045f;
						return state[0];
					}
			};

			/// Un souffle. Les deux canaux partagent une part du bruit, selon la largeur de la couche.
			void FillNoise(const NkSfxLayer &layer, const NkSfxSourceTarget &target) noexcept {
				const uint32 channels = target.context->channels;
				NkSfxRandom shared(NkSfxCombine(target.seed, 0x3C6Eu));
				NkSfxRandom own(NkSfxCombine(target.seed, 0xA54Fu));
				const float32 width = layer.width;
				const float32 norm = 1.f / math::NkSqrt((1.f - width) * (1.f - width) + width * width);
				for (uint32 i = 0u; i < target.frames; ++i) {
					const float32 common = shared.Signed();
					target.samples[static_cast<usize>(i) * channels] = common;
					if (channels == 2u) {
						target.samples[static_cast<usize>(i) * 2u + 1u] =
							(common * (1.f - width) + own.Signed() * width) * norm;
					}
				}
				if (layer.noise.color == NkSfxNoiseColor::NK_SfxNoiseColor_White) {
					return;
				}
				// En boucle, un premier tour à vide met le filtre dans l'état où la fin du tour le laissera.
				for (uint32 c = 0u; c < channels; ++c) {
					NkNoiseFilter filter;
					const bool pink = layer.noise.color == NkSfxNoiseColor::NK_SfxNoiseColor_Pink;
					if (target.context->loop) {
						for (uint32 i = 0u; i < target.frames; ++i) {
							const float32 white = target.samples[static_cast<usize>(i) * channels + c];
							(void)(pink ? filter.Pink(white) : filter.Brown(white));
						}
					}
					for (uint32 i = 0u; i < target.frames; ++i) {
						float32 &sample = target.samples[static_cast<usize>(i) * channels + c];
						sample = pink ? filter.Pink(sample) : filter.Brown(sample);
					}
				}
			}

			// -----------------------------------------------------------------
			// Les grains
			// -----------------------------------------------------------------

			/// Un grain prêt à être peint.
			struct NkGrain {
					float64 position = 0.;	 ///< son départ, en échantillons, fraction comprise
					float32 frequency = 0.f; ///< en tours par échantillon
					float32 decay = 1.f;	 ///< en échantillons
					float32 attack = 0.f;	 ///< en échantillons
					float32 amplitude = 1.f; ///< le gain
					float32 noise = 0.f;	 ///< la part de souffle
					float32 sweep = 0.f;	 ///< en octaves
					float32 pan = 0.f;		 ///< la position
					uint64 seed = 0u;		 ///< le souffle du grain
			};

			/// Peint un grain ; en boucle, ce qui dépasse la fin revient au début.
			void PaintGrain(const NkSfxSourceTarget &target, const NkGrain &grain) noexcept {
				float32 left = 1.f;
				float32 right = 1.f;
				NkSfxPanGains(grain.pan, left, right);
				NkSfxRandom random(grain.seed);
				const uint32 first = static_cast<uint32>(math::NkCeil(grain.position));
				const float32 offset = static_cast<float32>(first - grain.position);
				const float32 length = grain.attack + 7.f * grain.decay;
				const float32 tail = length * 0.1f;
				const float32 fall = math::NkExp(-1.f / grain.decay);
				float32 level = grain.amplitude;
				float64 turn = static_cast<float64>(offset) * grain.frequency;
				uint32 frame = first;
				for (float32 age = offset; age < length; age += 1.f) {
					if (frame >= target.frames) {
						if (!target.context->loop) {
							return;
						}
						frame %= target.frames;
					}
					float32 shape = level;
					if (age < grain.attack) {
						shape *= age / grain.attack;
					} else {
						level *= fall;
					}
					if (length - age < tail) {
						shape *= (length - age) / tail;
					}
					float32 value = (1.f - grain.noise) * SineOfTurn(turn);
					if (grain.noise > 0.f) {
						value += grain.noise * random.Signed();
					}
					Add(target, frame, value * shape, left, right);
					float32 speed = grain.frequency;
					if (grain.sweep != 0.f) {
						const float32 progress = age / (3.f * grain.decay);
						speed *= math::NkPow(2.f, grain.sweep * (progress < 1.f ? progress : 1.f));
					}
					turn = Wrap(turn + speed);
					++frame;
				}
			}

			/// Le temps jusqu'au grain suivant, en grains : 1 pour un métronome, au hasard (Poisson) pour la pluie.
			float64 NextInterval(NkSfxRandom &random, float32 regularity) noexcept {
				const float32 drawn = -math::NkLog(1.f - random.Unit());
				return static_cast<float64>(regularity) + (1.f - regularity) * static_cast<float64>(drawn);
			}

			/// Les grains par échantillon à cet instant, un demi au plus.
			float64 GrainRate(const NkSfxGrains &grains, const NkSfxSourceTarget &target, uint32 frame) noexcept {
				const float64 rate = static_cast<float64>(grains.rate) / target.context->sampleRate *
									 target.control->At(NkSfxTarget::NK_SfxTarget_Rate, frame);
				return rate < 0.5 ? rate : 0.5;
			}

			/// Une suite de grains. Chacun tire ses réglages de son rang : ajouter du débit ne change pas les premiers.
			void FillGrains(const NkSfxLayer &layer, const NkSfxSourceTarget &target) noexcept {
				const NkSfxGrains &grains = layer.grains;
				const float32 sampleRate = target.context->sampleRate;
				const uint64 timeSeed = NkSfxCombine(target.seed, 0x510Eu);
				const uint64 grainSeed = NkSfxCombine(target.seed, 0x9B05u);

				// En boucle : un nombre entier de grains (et de tours de moteur), et des écarts ramenés à ce total.
				float64 rateScale = 1.;
				float64 intervalScale = 1.;
				uint64 loopCount = 0u;
				if (target.context->loop) {
					float64 total = 0.;
					for (uint32 i = 0u; i < target.frames; ++i) {
						total += GrainRate(grains, target, i);
					}
					const float64 rounds = math::NkFloor(total / grains.cycle + 0.5);
					loopCount = static_cast<uint64>(rounds < 1. ? 1. : rounds) * grains.cycle;
					rateScale = static_cast<float64>(loopCount) / total;
					NkSfxRandom random(timeSeed);
					float64 sum = 0.;
					for (uint64 k = 0u; k < loopCount; ++k) {
						sum += NextInterval(random, grains.regularity);
					}
					intervalScale = static_cast<float64>(loopCount) / sum;
				}

				NkSfxRandom times(timeSeed);
				const float32 frequencySpan = math::NkLog(grains.maxFrequency / grains.minFrequency);
				const float32 decaySpan = math::NkLog(grains.maxDecay / grains.minDecay);
				float64 due = target.context->loop ? 0. : (1. - grains.regularity) * NextInterval(times, 0.f);
				float64 elapsed = 0.;
				uint64 rank = 0u;
				for (uint32 i = 0u; i < target.frames; ++i) {
					const float64 step = GrainRate(grains, target, i) * rateScale;
					while (due < elapsed + step) {
						if (target.context->loop && rank >= loopCount) {
							return;
						}
						NkSfxRandom random(NkSfxCombine(grainSeed, rank));
						NkSfxRandom shape(NkSfxCombine(target.shapeSeed, rank % grains.cycle));
						const float32 uneven = grains.cycle > 1u ? grains.cycleSpread * shape.Signed() : 0.f;
						NkGrain grain;
						grain.position = i + (due > elapsed ? (due - elapsed) / step : 0.);
						grain.frequency = grains.minFrequency * math::NkExp(frequencySpan * random.Unit()) /
										  sampleRate * target.control->At(NkSfxTarget::NK_SfxTarget_Pitch, i) *
										  (1.f + 0.08f * uneven);
						grain.frequency = grain.frequency < 0.45f ? grain.frequency : 0.45f;
						grain.decay = grains.minDecay * math::NkExp(decaySpan * random.Unit()) * sampleRate;
						grain.decay = grain.decay < 1.f ? 1.f : grain.decay;
						grain.attack = grains.attack * sampleRate;
						grain.amplitude = FromDecibels(-grains.levelSpread * random.Unit()) * (1.f + 0.7f * uneven);
						grain.noise = grains.noise;
						grain.sweep = grains.sweep / 12.f;
						grain.pan = layer.width * random.Signed();
						grain.seed = random.Next();
						PaintGrain(target, grain);
						++rank;
						due += NextInterval(times, grains.regularity) * intervalScale;
					}
					elapsed += step;
				}
			}

			// -----------------------------------------------------------------
			// Les modes
			// -----------------------------------------------------------------

			/// Un objet frappé. La forme (les rapports et les niveaux) vient de la recette : toutes les variantes sont
			/// le même objet ; le désaccord, lui, change à chaque rendu.
			void FillModes(const NkSfxLayer &layer, const NkSfxSourceTarget &target) noexcept {
				const NkSfxModes &modes = layer.modes;
				const float32 sampleRate = target.context->sampleRate;
				float32 ratios[NK_SFX_MODES_MAX] = {};
				float32 levels[NK_SFX_MODES_MAX] = {};
				float32 pans[NK_SFX_MODES_MAX] = {};
				float32 energy = 0.f;
				const uint32 count = modes.count < NK_SFX_MODES_MAX ? modes.count : NK_SFX_MODES_MAX;
				for (uint32 m = 0u; m < count; ++m) {
					NkSfxRandom shape(NkSfxCombine(target.shapeSeed, 0x1F83u + m));
					float32 octaves = 0.f;
					if (m < modes.ratioCount) {
						octaves = math::NkLog(modes.ratios[m]) / 0.6931472f;
					} else if (m > 0u) {
						octaves =
							modes.span * (static_cast<float32>(m) + 0.9f * shape.Unit()) / static_cast<float32>(count);
					}
					ratios[m] = math::NkPow(2.f, octaves);
					// Des modes donnés à la main gardent leur niveau ; des modes tirés sont inégaux, comme une vraie
					// tôle.
					const float32 uneven = m < modes.ratioCount ? 0.f : 4.f * shape.Signed();
					levels[m] = FromDecibels(modes.slope * octaves + uneven);
					pans[m] = layer.width * shape.Signed();
					energy += levels[m] * levels[m];
				}
				const float32 norm = 1.f / math::NkSqrt(energy);
				const float32 attack = modes.attack * sampleRate;

				for (uint32 m = 0u; m < count; ++m) {
					NkSfxRandom variant(NkSfxCombine(target.seed, 0x5BE0u + m));
					const float32 detune = math::NkPow(2.f, modes.detune * variant.Signed() / 12.f);
					const float64 frequency = static_cast<float64>(modes.frequency) * ratios[m] * detune / sampleRate;
					const float32 decay = modes.decay * math::NkPow(ratios[m], -modes.decaySlope) * sampleRate;
					const float32 fall = math::NkExp(-1.f / (decay < 1.f ? 1.f : decay));
					float32 left = 1.f;
					float32 right = 1.f;
					NkSfxPanGains(pans[m], left, right);
					float32 level = levels[m] * norm;
					const float32 silence = level * 0.0003f;
					float64 turn = 0.;
					uint32 frame = 0u;
					for (uint64 age = 0u; level > silence; ++age) {
						if (frame >= target.frames) {
							if (!target.context->loop) {
								break;
							}
							frame = 0u;
						}
						const float64 increment =
							frequency * target.control->At(NkSfxTarget::NK_SfxTarget_Pitch, frame);
						const float32 rise =
							static_cast<float32>(age) < attack ? static_cast<float32>(age) / attack : 1.f;
						if (increment < 0.45) {
							Add(target, frame, SineOfTurn(turn) * level * rise, left, right);
						}
						if (rise >= 1.f) {
							level *= fall;
						}
						turn = Wrap(turn + increment);
						++frame;
					}
				}
			}

			// -----------------------------------------------------------------
			// L'échantillon
			// -----------------------------------------------------------------

			/// La valeur d'un enregistrement entre deux échantillons (courbe d'Hermite, quatre voisins) ; 0 au-delà.
			float32 ReadSample(const audio::NkAudioSample &source, float64 position, uint32 channel) noexcept {
				const float64 whole = math::NkFloor(position);
				const int64 index = static_cast<int64>(whole);
				const float32 t = static_cast<float32>(position - whole);
				float32 p[4] = {};
				for (int64 k = 0; k < 4; ++k) {
					const int64 at = index + k - 1;
					if (at >= 0 && at < static_cast<int64>(source.frameCount)) {
						p[k] = source.data[static_cast<usize>(at) * static_cast<usize>(source.channels) + channel];
					}
				}
				const float32 c1 = 0.5f * (p[2] - p[0]);
				const float32 c2 = p[0] - 2.5f * p[1] + 2.f * p[2] - 0.5f * p[3];
				const float32 c3 = 0.5f * (p[3] - p[0]) + 1.5f * (p[1] - p[2]);
				return ((c3 * t + c2) * t + c1) * t + p[1];
			}

			/// Un enregistrement, à sa vitesse et à sa hauteur. En boucle, sa fin se fond dans son début.
			bool FillSample(const NkSfxLayer &layer, const NkSfxSourceTarget &target, char *reason) {
				char path[NK_SFX_PATH_MAX + 512u];
				const char *directory = target.context->directory;
				const bool hasDirectory = directory != nullptr && directory[0] != '\0';
				NkSnprintf(path, sizeof(path), "%s%s%s", hasDirectory ? directory : "", hasDirectory ? "/" : "",
						   layer.sample.path);
				audio::NkAudioSample source = audio::NkAudioLoader::Load(path);
				if (!source.IsValid()) {
					NkSnprintf(reason, 192u, "couche « %s » : l'enregistrement « %s » ne se lit pas", layer.name,
							   layer.sample.path);
					audio::NkAudioLoader::Free(source);
					return false;
				}
				const uint32 channels = target.context->channels;
				const uint32 sourceChannels = static_cast<uint32>(source.channels);
				const float64 base =
					static_cast<float64>(layer.sample.speed) * source.sampleRate / target.context->sampleRate;
				// La fin du tour se fond dans ce qui précède le début du tour, sur un dixième de la durée au plus.
				const uint32 fade = target.context->loop ? target.frames / 10u : 0u;
				float64 position = 0.;
				for (uint32 i = 0u; i < target.frames + fade; ++i) {
					const uint32 frame = i < target.frames ? i : i - target.frames;
					float32 gain = 1.f;
					if (i < fade) {
						gain = static_cast<float32>(i) / static_cast<float32>(fade);
					} else if (i >= target.frames) {
						gain = 1.f - static_cast<float32>(frame) / static_cast<float32>(fade);
					}
					const float64 at = target.context->loop
										   ? math::NkFmod(position, static_cast<float64>(source.frameCount))
										   : position;
					const float32 first = ReadSample(source, at, 0u);
					const float32 second = sourceChannels > 1u ? ReadSample(source, at, 1u) : first;
					if (channels == 1u) {
						target.samples[frame] += gain * 0.5f * (first + second);
					} else {
						target.samples[static_cast<usize>(frame) * 2u] += gain * first;
						target.samples[static_cast<usize>(frame) * 2u + 1u] += gain * second;
					}
					position += base * target.control->At(NkSfxTarget::NK_SfxTarget_Pitch, frame);
				}
				audio::NkAudioLoader::Free(source);
				return true;
			}

		} // namespace

		void NkSfxPanGains(float32 pan, float32 &left, float32 &right) noexcept {
			const float32 bounded = pan < -1.f ? -1.f : (pan > 1.f ? 1.f : pan);
			if (bounded == 0.f) {
				left = 1.f;
				right = 1.f;
				return;
			}
			const float32 angle = (bounded + 1.f) * 0.78539816f;
			left = math::NkCos(angle) * 1.41421356f;
			right = math::NkSin(angle) * 1.41421356f;
		}

		bool NkSfxFillSource(const NkSfxLayer &layer, const NkSfxSourceTarget &target, char *reason) {
			switch (layer.source) {
				case NkSfxSource::NK_SfxSource_Tone:
					FillTone(layer.tone, target);
					return true;
				case NkSfxSource::NK_SfxSource_Noise:
					FillNoise(layer, target);
					return true;
				case NkSfxSource::NK_SfxSource_Grains:
					FillGrains(layer, target);
					return true;
				case NkSfxSource::NK_SfxSource_Modes:
					FillModes(layer, target);
					return true;
				case NkSfxSource::NK_SfxSource_Sample:
					return FillSample(layer, target, reason);
			}
			NkSnprintf(reason, 192u, "couche « %s » : source inconnue", layer.name);
			return false;
		}

	} // namespace sfx
} // namespace nkentseu
