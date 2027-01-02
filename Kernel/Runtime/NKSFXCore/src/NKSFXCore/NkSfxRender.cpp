/**
 * @file NkSfxRender.cpp
 * @brief Le rendu hors ligne d'une recette (voir NkSfxRender.h).
 * @details Une couche après l'autre : source, saturation, filtres, contour, volume, mélange. Puis les effets de la
 *          recette, un coupe-grave à 20 Hz (rien d'audible, et aucun décalage de la membrane), les bords et le plafond.
 *          Filtres, saturation, effets et contour sont ceux de NKAudio.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSFXCore/NkSfxRender.h"

#include "NKAudio/NkAudioEffects.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkFunction.h"
#include "NKSFXCore/NkSfxControl.h"
#include "NKSFXCore/NkSfxFormat.h"
#include "NKSFXCore/NkSfxMutation.h"
#include "NKSFXCore/NkSfxRandom.h"
#include "NKSFXCore/NkSfxSources.h"

namespace nkentseu {
	namespace sfx {

		namespace {

			constexpr float32 HALF_TURN = 3.14159265f;
			constexpr float32 EDGE_IN_SECONDS = 0.0005f;   ///< le bord d'entrée : il ne mange pas l'attaque d'un choc
			constexpr float32 EDGE_OUT_SECONDS = 0.008f;   ///< le bord de sortie
			constexpr float32 FILTER_MEMORY_SECONDS = 1.f; ///< ce qu'un filtre met au plus à oublier son départ
			/// NkReverbEffect rend son signal traité très bas (ses huit peignes sont multipliés par 0,015) : ce gain
			/// ramène « niveau=1 » à peu près au niveau du son direct.
			constexpr float32 REVERB_GAIN = 12.f;

			/// Un gain en décibels, en linéaire.
			float32 FromDecibels(float32 decibels) noexcept {
				return math::NkPow(10.f, decibels / 20.f);
			}

			/// Un gain linéaire, en décibels ; -200 pour le silence.
			float32 ToDecibels(float32 linear) noexcept {
				return linear > 1e-10f ? 20.f * math::NkLog(linear) / 2.30258509f : -200.f;
			}

			/// La plus grande valeur absolue ; négative si une valeur n'est pas finie.
			float32 PeakOf(const NkVector<float32> &samples) noexcept {
				float32 peak = 0.f;
				for (usize i = 0u; i < samples.Size(); ++i) {
					const float32 value = samples[i] < 0.f ? -samples[i] : samples[i];
					if (!(value < 1e30f)) {
						return -1.f;
					}
					peak = value > peak ? value : peak;
				}
				return peak;
			}

			/// Les tours à vide avant le tour gardé, pour qu'un effet ait oublié son départ. Zéro hors d'une boucle.
			uint32 WarmupTurns(const NkSfxRenderContext &context, float32 memorySeconds) noexcept {
				if (!context.loop || NkSfxMutationRequested("sfx-boucle-sans-prechauffe")) {
					return 0u;
				}
				const float32 turns =
					math::NkCeil(memorySeconds * context.sampleRate / static_cast<float32>(context.frames));
				return (turns < 1.f ? 1u : static_cast<uint32>(turns)) + context.extraWarmup;
			}

			/// Fait passer un tampon dans un effet de NKAudio, en place. En boucle, le tampon tourne d'abord à vide :
			/// le tour gardé commence dans l'état où il finit.
			void RunEffect(audio::NkIAudioEffect &effect, const NkSfxRenderContext &context, NkVector<float32> &samples,
						   float32 memorySeconds) {
				const int32 frames = static_cast<int32>(context.frames);
				const int32 channels = static_cast<int32>(context.channels);
				const uint32 turns = WarmupTurns(context, memorySeconds);
				if (turns > 0u) {
					NkVector<float32> scratch;
					for (uint32 t = 0u; t < turns; ++t) {
						scratch = samples;
						effect.Process(scratch.Data(), frames, channels);
					}
				}
				effect.Process(samples.Data(), frames, channels);
			}

			/// Un filtre de couche, dont la fréquence peut bouger.
			void RunFilter(const NkSfxFilter &filter, bool follows, const NkSfxRenderContext &context,
						   const NkSfxControl &control, NkVector<float32> &samples, uint32 frames) {
				using Kind = audio::NkBiquadFilter::FilterType;
				static const Kind kKinds[] = {Kind::NK_FilterType_Low_Pass,	 Kind::NK_FilterType_High_Pass,
											  Kind::NK_FilterType_Band_Pass, Kind::NK_FilterType_Notch,
											  Kind::NK_FilterType_Peak_Eq,	 Kind::NK_FilterType_Low_Shelf,
											  Kind::NK_FilterType_High_Shelf};
				const float32 highest = context.sampleRate * 0.45f;
				const auto cutoffAt = [&](uint32 frame) -> float32 {
					const float32 moved = follows
											  ? filter.frequency * control.At(NkSfxTarget::NK_SfxTarget_Filter, frame)
											  : filter.frequency;
					return moved < 10.f ? 10.f : (moved > highest ? highest : moved);
				};
				audio::NkBiquadFilter biquad(kKinds[static_cast<uint32>(filter.kind)], cutoffAt(0u), filter.q,
											 filter.gain, static_cast<int32>(context.sampleRate));
				const bool moves = follows && control.Moves(NkSfxTarget::NK_SfxTarget_Filter);
				const uint32 turns = WarmupTurns(context, FILTER_MEMORY_SECONDS);
				NkVector<float32> scratch;
				for (uint32 t = 0u; t <= turns; ++t) {
					const bool kept = t == turns;
					if (!kept) {
						scratch = samples;
					}
					float32 *data = kept ? samples.Data() : scratch.Data();
					for (uint32 at = 0u; at < frames; at += NK_SFX_CONTROL_STEP) {
						if (moves) {
							biquad.SetCutoff(cutoffAt(at));
						}
						const uint32 rest = frames - at;
						const uint32 step = rest < NK_SFX_CONTROL_STEP ? rest : NK_SFX_CONTROL_STEP;
						biquad.Process(data + static_cast<usize>(at) * context.channels, static_cast<int32>(step),
									   static_cast<int32>(context.channels));
					}
				}
			}

			/// Une saturation de NKAudio (sans mémoire : aucune préchauffe).
			void RunDistortion(const NkSfxDistortion &distortion, const NkSfxRenderContext &context,
							   NkVector<float32> &samples, uint32 frames) {
				using Kind = audio::NkDistortionEffect::DistortionType;
				static const Kind kKinds[] = {Kind::NK_DistortionType_Soft, Kind::NK_DistortionType_Hard,
											  Kind::NK_DistortionType_Fuzz, Kind::NK_DistortionType_Overdrive};
				audio::NkDistortionEffect effect(kKinds[static_cast<uint32>(distortion.kind)], distortion.drive,
												 distortion.output);
				effect.Process(samples.Data(), static_cast<int32>(frames), static_cast<int32>(context.channels));
			}

			/// Une couche entière, ajoutée au mélange.
			bool MixLayer(const NkSfxRenderContext &context, const NkSfxLayer &layer, uint64 seed, uint64 shapeSeed,
						  NkVector<float32> &mix, char *reason) {
				uint32 start = 0u;
				uint32 frames = context.frames;
				const bool whole = context.recipe->loop; // une boucle, ou un passage tiré d'une boucle
				if (!whole) {
					NkSfxRandom random(NkSfxCombine(seed, 0xCBBBu));
					const float32 delay = layer.start + layer.jitter.start * random.Unit();
					start = static_cast<uint32>(delay * context.sampleRate + 0.5f);
					if (start >= context.frames) {
						return true;
					}
					const uint32 wanted = static_cast<uint32>(layer.duration * context.sampleRate + 0.5f);
					const uint32 room = context.frames - start;
					frames = wanted < room ? wanted : room;
					if (frames == 0u) {
						return true;
					}
				}

				NkSfxControl control;
				control.Build(context, layer, seed, start, frames);
				NkVector<float32> samples;
				samples.Resize(static_cast<usize>(frames) * context.channels);
				memory::NkZero(samples.Data(), samples.Size() * sizeof(float32));

				NkSfxSourceTarget target;
				target.context = &context;
				target.control = &control;
				target.samples = samples.Data();
				target.frames = frames;
				target.seed = seed;
				target.shapeSeed = shapeSeed;
				if (!NkSfxFillSource(layer, target, reason)) {
					return false;
				}
				if (layer.distortion.present) {
					RunDistortion(layer.distortion, context, samples, frames);
				}
				for (uint32 f = 0u; f < layer.filterCount; ++f) {
					RunFilter(layer.filters[f], f == 0u, context, control, samples, frames);
				}

				if (!context.loop) {
					// Le contour de NKAudio travaille en place : ce NkAudioSample ne fait que désigner le tampon.
					audio::NkAudioSample view;
					view.data = samples.Data();
					view.frameCount = frames;
					view.sampleRate = static_cast<int32>(context.sampleRate);
					view.channels = static_cast<int32>(context.channels);
					audio::NkAdsrEnvelope envelope;
					envelope.attackTime = layer.envelope.attack;
					envelope.decayTime = layer.envelope.decay;
					envelope.sustainLevel = layer.envelope.sustain;
					envelope.releaseTime = layer.envelope.release;
					audio::NkAudioGenerator::ApplyEnvelope(view, envelope);
				}

				const float32 gain = FromDecibels(layer.volume);
				float32 sides[2] = {1.f, 1.f};
				if (context.channels == 2u) {
					NkSfxPanGains(layer.pan, sides[0], sides[1]);
				}
				for (uint32 i = 0u; i < frames; ++i) {
					const float32 level = gain * control.At(NkSfxTarget::NK_SfxTarget_Volume, i);
					for (uint32 c = 0u; c < context.channels; ++c) {
						mix[static_cast<usize>(start + i) * context.channels + c] +=
							samples[static_cast<usize>(i) * context.channels + c] * level * sides[c];
					}
				}
				return true;
			}

			/// Retire ce qui passe sous 20 Hz, qu'on n'entend pas et qui pousse la membrane. Calculé en 64 bits : si
			/// bas, le filtre de NKAudio, en 32 bits, laisse un fond d'arrondi vers -66 dB, différent à chaque tour de
			/// boucle.
			void RemoveRumble(const NkSfxRenderContext &context, NkVector<float32> &mix) noexcept {
				const float64 angle = 2.0 * static_cast<float64>(HALF_TURN) * 20.0 / context.sampleRate;
				// Le cosinus par son développement : à cet angle, le terme suivant est sous la précision du calcul.
				const float64 square = angle * angle;
				const float64 cosine = 1.0 - square * 0.5 + square * square / 24.0;
				const float64 sine = angle - angle * square / 6.0 + angle * square * square / 120.0;
				const float64 alpha = sine * 0.70710678;
				const float64 scale = 1.0 / (1.0 + alpha);
				const float64 b0 = (1.0 + cosine) * 0.5 * scale;
				const float64 b1 = -2.0 * b0;
				const float64 a1 = -2.0 * cosine * scale;
				const float64 a2 = (1.0 - alpha) * scale;
				const uint32 turns = WarmupTurns(context, FILTER_MEMORY_SECONDS);
				for (uint32 c = 0u; c < context.channels; ++c) {
					float64 first = 0.0;
					float64 second = 0.0;
					for (uint32 t = 0u; t <= turns; ++t) {
						for (uint32 i = 0u; i < context.frames; ++i) {
							float32 &sample = mix[static_cast<usize>(i) * context.channels + c];
							const float64 in = static_cast<float64>(sample);
							const float64 out = b0 * in + first;
							first = b1 * in - a1 * out + second;
							second = b0 * in - a2 * out;
							if (t == turns) {
								sample = static_cast<float32>(out);
							}
						}
					}
				}
			}

			/// Les effets de la recette, dans l'ordre du texte.
			void ApplyEffects(const NkSfxRenderContext &context, NkVector<float32> &mix) {
				const NkSfxRecipe &recipe = *context.recipe;
				const int32 sampleRate = static_cast<int32>(context.sampleRate);
				if (recipe.distortion.present) {
					RunDistortion(recipe.distortion, context, mix, context.frames);
				}
				if (recipe.equalizer.present) {
					audio::NkEq3BandEffect::Params params;
					params.lowGainDb = recipe.equalizer.lowGain;
					params.midGainDb = recipe.equalizer.midGain;
					params.highGainDb = recipe.equalizer.highGain;
					params.lowFreq = recipe.equalizer.lowFrequency;
					params.midFreq = recipe.equalizer.midFrequency;
					params.highFreq = recipe.equalizer.highFrequency;
					params.midQ = recipe.equalizer.midQ;
					audio::NkEq3BandEffect effect(params, sampleRate);
					RunEffect(effect, context, mix, FILTER_MEMORY_SECONDS);
				}
				if (recipe.chorus.present) {
					float32 rate = recipe.chorus.rate;
					if (context.loop) {
						const float32 seconds = static_cast<float32>(context.frames) / context.sampleRate;
						const float32 turns = math::NkFloor(rate * seconds + 0.5f);
						rate = (turns < 1.f ? 1.f : turns) / seconds;
					}
					audio::NkChorusEffect effect(rate, recipe.chorus.depth, recipe.chorus.feedback, recipe.chorus.mix,
												 sampleRate);
					RunEffect(effect, context, mix, 1.f);
				}
				if (recipe.echo.present) {
					audio::NkDelayEffect effect(recipe.echo.time, recipe.echo.feedback, recipe.echo.mix, sampleRate);
					// Un écho s'oublie à -104 dB : autant de retours qu'il en faut pour y descendre.
					const float32 feedback = recipe.echo.feedback < 0.01f ? 0.01f : recipe.echo.feedback;
					RunEffect(effect, context, mix, recipe.echo.time * (1.f - 12.f / math::NkLog(feedback)));
				}
				if (recipe.compressor.present) {
					audio::NkCompressorEffect::Params params;
					params.threshold = recipe.compressor.threshold;
					params.ratio = recipe.compressor.ratio;
					params.attackMs = recipe.compressor.attack;
					params.releaseMs = recipe.compressor.release;
					params.makeupGain = recipe.compressor.makeup;
					audio::NkCompressorEffect effect(params, sampleRate);
					RunEffect(effect, context, mix, recipe.compressor.release * 0.01f);
				}
				if (recipe.reverb.present) {
					audio::NkReverbEffect::Params params;
					params.roomSize = recipe.reverb.room;
					params.damping = recipe.reverb.damping;
					params.preDelay = recipe.reverb.preDelay;
					params.wet = 1.f;
					audio::NkReverbEffect effect(params, sampleRate);
					NkVector<float32> wet = mix;
					// Le plus long peigne dure 67 ms et perd (1 - salle) à chaque tour : même calcul que l'écho.
					const float32 room = recipe.reverb.room < 0.01f ? 0.01f : recipe.reverb.room;
					RunEffect(effect, context, wet, 0.07f * (1.f - 12.f / math::NkLog(room)) + recipe.reverb.preDelay);
					const float32 level = recipe.reverb.level * REVERB_GAIN;
					for (usize i = 0u; i < mix.Size(); ++i) {
						mix[i] += wet[i] * level;
					}
				}
				RemoveRumble(context, mix);
			}

			/// Le début part de zéro, la fin y revient : aucun claquement, quoi que la recette ait laissé là.
			void SoftenEdges(const NkSfxRenderContext &context, NkVector<float32> &mix) noexcept {
				if (context.loop || NkSfxMutationRequested("sfx-bords-bruts")) {
					return;
				}
				const uint32 wantedIn = static_cast<uint32>(EDGE_IN_SECONDS * context.sampleRate);
				const uint32 wantedOut = static_cast<uint32>(EDGE_OUT_SECONDS * context.sampleRate);
				const uint32 half = context.frames / 2u;
				const uint32 in = wantedIn < half ? wantedIn : half;
				const uint32 out = wantedOut < half ? wantedOut : half;
				for (uint32 i = 0u; i < in; ++i) {
					const float32 gain =
						0.5f - 0.5f * math::NkCos(HALF_TURN * static_cast<float32>(i) / static_cast<float32>(in));
					for (uint32 c = 0u; c < context.channels; ++c) {
						mix[static_cast<usize>(i) * context.channels + c] *= gain;
					}
				}
				for (uint32 i = 0u; i < out; ++i) {
					const float32 gain =
						0.5f - 0.5f * math::NkCos(HALF_TURN * static_cast<float32>(i) / static_cast<float32>(out));
					const usize frame = context.frames - 1u - i;
					for (uint32 c = 0u; c < context.channels; ++c) {
						mix[frame * context.channels + c] *= gain;
					}
				}
			}

			/// Vrai si deux noms terminés par un zéro sont égaux.
			bool SameName(const char *a, const char *b) noexcept {
				while (*a != '\0' && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// Les paramètres du jeu : le défaut de chacun, puis les valeurs réglées, ramenées dans leurs bornes.
			bool SetParameters(const NkSfxRecipe &recipe, const NkSfxRenderSettings &settings,
							   NkSfxRenderContext &context, char *reason) noexcept {
				for (uint32 p = 0u; p < recipe.parameterCount; ++p) {
					context.ramps[p].from = recipe.parameters[p].defaultValue;
					context.ramps[p].to = recipe.parameters[p].defaultValue;
				}
				if (settings.parameterCount > 0u && settings.parameters == nullptr) {
					NkSnprintf(reason, 192u, "paramètres annoncés mais absents");
					return false;
				}
				for (uint32 v = 0u; v < settings.parameterCount; ++v) {
					const NkSfxParameterValue &asked = settings.parameters[v];
					uint32 p = 0u;
					while (p < recipe.parameterCount && !SameName(recipe.parameters[p].name, asked.name)) {
						++p;
					}
					if (p == recipe.parameterCount) {
						NkSnprintf(reason, 192u, "la recette n'a pas de paramètre « %s »", asked.name);
						return false;
					}
					const NkSfxParameter &known = recipe.parameters[p];
					const auto bounded = [&known](float32 x) -> float32 {
						// Un NaN rend le minimum.
						return !(x > known.minimum) ? known.minimum : (x > known.maximum ? known.maximum : x);
					};
					context.ramps[p].from = bounded(asked.value);
					context.ramps[p].to = bounded(asked.endValue);
				}
				return true;
			}

		} // namespace

		bool NkSfxRender(const NkSfxRecipe &recipe, const NkSfxRenderSettings &settings, audio::NkAudioSample &output,
						 NkSfxRenderReport *report) {
			NkSfxRenderReport local;
			NkSfxRenderReport &said = report != nullptr ? *report : local;
			said = NkSfxRenderReport();
			output = audio::NkAudioSample();

			NkSfxFormatError error;
			if (!NkSfxValidate(recipe, &error)) {
				NkSnprintf(said.reason, sizeof(said.reason), "recette refusée : %.160s", error.reason);
				return false;
			}

			NkSfxRenderContext context;
			context.recipe = &recipe;
			context.directory = settings.directory;
			context.sampleRate = static_cast<float32>(recipe.sampleRate);
			context.channels = recipe.channels;
			context.extraWarmup = settings.extraWarmup < 16u ? settings.extraWarmup : 16u;
			const bool passage = settings.passageDuration > 0.f;
			if (passage && (!recipe.loop || settings.passageDuration > 120.f)) {
				NkSnprintf(said.reason, sizeof(said.reason),
						   "un passage se tire d'une recette en boucle, de 120 s au plus");
				return false;
			}
			context.loop = recipe.loop && !passage;
			const float32 seconds = passage ? settings.passageDuration : recipe.duration;
			context.frames = static_cast<uint32>(seconds * context.sampleRate + 0.5f);
			context.frames = context.frames < 16u ? 16u : context.frames;
			if (!SetParameters(recipe, settings, context, said.reason)) {
				return false;
			}
			for (uint32 p = 0u; context.loop && p < recipe.parameterCount; ++p) {
				if (context.ramps[p].from != context.ramps[p].to) {
					NkSnprintf(said.reason, sizeof(said.reason), "« %s » ne peut pas changer pendant une boucle",
							   recipe.parameters[p].name);
					return false;
				}
			}

			const uint32 seed = NkSfxMutationRequested("sfx-graine-ignoree") ? 1u : settings.seed;
			uint64 variant = NkSfxCombine(seed, recipe.seed);
			if (NkSfxMutationRequested("sfx-hasard-sans-graine")) {
				static uint64 sDrift = 0u; // contre-épreuve : un état qui survit d'un rendu à l'autre
				++sDrift;
				variant = NkSfxCombine(variant, sDrift);
			}
			NkSfxRandom common(NkSfxCombine(variant, 0x428Au));
			context.commonPitch = recipe.variation.pitch * common.Signed();
			context.commonVolume = recipe.variation.volume * common.Signed();

			NkVector<float32> mix;
			mix.Resize(static_cast<usize>(context.frames) * context.channels);
			memory::NkZero(mix.Data(), mix.Size() * sizeof(float32));
			for (uint32 l = 0u; l < recipe.layerCount; ++l) {
				const uint64 own = NkSfxCombine(recipe.layers[l].seed, l);
				const uint64 shapeSeed = NkSfxCombine(recipe.seed, own);
				if (!MixLayer(context, recipe.layers[l], NkSfxCombine(variant, own), shapeSeed, mix, said.reason)) {
					return false;
				}
			}
			ApplyEffects(context, mix);
			SoftenEdges(context, mix);

			// Le plafond baisse le son entier : la forme de l'onde reste intacte, donc aucune saturation.
			const float32 gain = FromDecibels(recipe.gain);
			const float32 peak = PeakOf(mix) * gain;
			if (peak < 0.f) {
				NkSnprintf(said.reason, sizeof(said.reason), "le calcul a divergé (un filtre trop fin, sans doute)");
				return false;
			}
			said.mixPeakDb = ToDecibels(peak);
			const float32 ceiling = FromDecibels(recipe.ceiling - 0.01f); // 0,01 dB de marge pour l'arrondi sur 16 bits
			const bool capped = peak > ceiling && !NkSfxMutationRequested("sfx-sans-plafond");
			const float32 finalGain = capped ? gain * ceiling / peak : gain;
			said.reductionDb = capped ? said.mixPeakDb - ToDecibels(ceiling) : 0.f;

			output.data = static_cast<float32 *>(
				memory::NkAlloc(mix.Size() * sizeof(float32), settings.allocator, sizeof(float32)));
			if (output.data == nullptr) {
				NkSnprintf(said.reason, sizeof(said.reason), "mémoire insuffisante");
				return false;
			}
			for (usize i = 0u; i < mix.Size(); ++i) {
				output.data[i] = mix[i] * finalGain;
			}
			output.frameCount = context.frames;
			output.sampleRate = static_cast<int32>(recipe.sampleRate);
			output.channels = static_cast<int32>(context.channels);
			output.format = audio::NkAudioFormat::NK_AudioFormat_Raw;
			output.Allocator = settings.allocator;
			return true;
		}

	} // namespace sfx
} // namespace nkentseu
