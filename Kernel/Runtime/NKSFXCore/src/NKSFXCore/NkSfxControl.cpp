/**
 * @file NkSfxControl.cpp
 * @brief Le calcul des points de contrôle d'une couche (voir NkSfxControl.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSFXCore/NkSfxControl.h"

#include "NKMath/NkFunctions.h"
#include "NKSFXCore/NkSfxRandom.h"

namespace nkentseu {
	namespace sfx {

		namespace {

			constexpr float64 TWO_PI = 6.283185307179586;

			/// Vrai si deux noms terminés par un zéro sont égaux.
			bool SameName(const char *a, const char *b) noexcept {
				while (*a != '\0' && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// Un tirage dans [-1, 1[ par son rang, sans suite à dérouler.
			float32 ValueAt(uint64 seed, uint64 rank) noexcept {
				NkSfxRandom random(NkSfxCombine(seed, rank));
				return random.Signed();
			}

			/// Une ondulation à un instant, entre -depth et +depth. `cycles` est le nombre de tours de la couche
			/// entière.
			float32 Oscillate(const NkSfxOscillation &wave, uint64 seed, float64 relative, float64 cycles,
							  bool loop) noexcept {
				const float64 turn = relative * cycles;
				if (wave.shape == NkSfxWobble::NK_SfxWobble_Sine) {
					return wave.depth * static_cast<float32>(math::NkSin(TWO_PI * (turn + ValueAt(seed, 0u) * 0.5)));
				}
				// Des valeurs au hasard posées à chaque tour, reliées par une transition douce ; en boucle, la valeur
				// du dernier tour est celle du premier.
				const float64 whole = math::NkFloor(turn);
				const float32 fraction = static_cast<float32>(turn - whole);
				uint64 left = static_cast<uint64>(whole);
				uint64 right = left + 1u;
				if (loop) {
					const uint64 count = static_cast<uint64>(cycles + 0.5);
					left %= count;
					right %= count;
				}
				const float32 blend = fraction * fraction * (3.f - 2.f * fraction);
				const float32 a = ValueAt(seed, left);
				const float32 b = ValueAt(seed, right);
				return wave.depth * (a + (b - a) * blend);
			}

			/// Passe de l'unité d'une cible à son multiplicateur, dans des bornes qui gardent tout calcul fini.
			float32 ToMultiplier(NkSfxTarget target, float32 value) noexcept {
				if (target == NkSfxTarget::NK_SfxTarget_Volume) {
					const float32 decibels = value < -160.f ? -160.f : (value > 60.f ? 60.f : value);
					return math::NkPow(10.f, decibels / 20.f);
				}
				const float32 octaves = target == NkSfxTarget::NK_SfxTarget_Pitch ? value / 12.f : value;
				return math::NkPow(2.f, octaves < -12.f ? -12.f : (octaves > 12.f ? 12.f : octaves));
			}

		} // namespace

		void NkSfxControl::Build(const NkSfxRenderContext &context, const NkSfxLayer &layer, uint64 seed, uint32 start,
								 uint32 frames) {
			mFrames = frames;
			const uint32 nodeCount = (frames + NK_SFX_CONTROL_STEP - 1u) / NK_SFX_CONTROL_STEP + 1u;
			const float64 seconds = static_cast<float64>(frames) / context.sampleRate;

			// Le hasard borné se tire une fois, pour la vie de la couche.
			NkSfxRandom random(NkSfxCombine(seed, 0x6A09u));
			float32 constant[NK_SFX_TARGET_COUNT] = {};
			constant[0] = context.commonPitch + layer.jitter.pitch * random.Signed();
			constant[1] = context.commonVolume + layer.jitter.volume * random.Signed();
			constant[2] = layer.jitter.filter * random.Signed();
			constant[3] = layer.jitter.rate * random.Signed();

			// Chaque lien avec le jeu trouve son paramètre une fois ; la validation garantit qu'il existe.
			uint32 parameterOf[NK_SFX_DRIVERS_MAX] = {};
			for (uint32 d = 0u; d < layer.driverCount; ++d) {
				for (uint32 p = 0u; p < context.recipe->parameterCount; ++p) {
					if (SameName(context.recipe->parameters[p].name, layer.drivers[d].parameter)) {
						parameterOf[d] = p;
					}
				}
			}

			// En boucle, une ondulation fait un nombre entier de tours, un au moins.
			float64 cycles[NK_SFX_WAVES_MAX] = {};
			for (uint32 w = 0u; w < layer.oscillationCount; ++w) {
				cycles[w] = layer.oscillations[w].frequency * seconds;
				if (context.loop) {
					cycles[w] = math::NkFloor(cycles[w] + 0.5);
					cycles[w] = cycles[w] < 1. ? 1. : cycles[w];
				}
			}

			for (uint32 t = 0u; t < NK_SFX_TARGET_COUNT; ++t) {
				const NkSfxTarget target = static_cast<NkSfxTarget>(t);
				mNodes[t].Clear();
				mNodes[t].Resize(nodeCount);
				mMoves[t] = false;
				for (uint32 n = 0u; n < nodeCount; ++n) {
					const uint32 wanted = n * NK_SFX_CONTROL_STEP;
					const uint32 frame = wanted < frames ? wanted : frames;
					const float64 relative = static_cast<float64>(frame) / frames;
					const float32 progress = static_cast<float32>(static_cast<float64>(start + frame) / context.frames);
					float32 value = constant[t];
					for (uint32 c = 0u; c < layer.curveCount; ++c) {
						if (layer.curves[c].target == target) {
							value += NkSfxEvaluate(layer.curves[c].curve, static_cast<float32>(relative));
						}
					}
					for (uint32 w = 0u; w < layer.oscillationCount; ++w) {
						if (layer.oscillations[w].target == target) {
							value += Oscillate(layer.oscillations[w], NkSfxCombine(seed, 0xBB67u + w), relative,
											   cycles[w], context.loop);
						}
					}
					for (uint32 d = 0u; d < layer.driverCount; ++d) {
						if (layer.drivers[d].target == target) {
							const NkSfxParameterRamp &ramp = context.ramps[parameterOf[d]];
							value +=
								NkSfxEvaluate(layer.drivers[d].curve, ramp.from + (ramp.to - ramp.from) * progress);
						}
					}
					mNodes[t][n] = ToMultiplier(target, value);
					mMoves[t] = mMoves[t] || mNodes[t][n] != mNodes[t][0];
				}
			}
		}

		float32 NkSfxControl::At(NkSfxTarget target, uint32 frame) const noexcept {
			const NkVector<float32> &nodes = mNodes[static_cast<uint32>(target)];
			const uint32 left = frame / NK_SFX_CONTROL_STEP;
			const uint32 begin = left * NK_SFX_CONTROL_STEP;
			// Le dernier pas d'une couche peut être plus court : son point final est à la fin exacte.
			const uint32 rest = mFrames - begin;
			const uint32 step = rest < NK_SFX_CONTROL_STEP ? rest : NK_SFX_CONTROL_STEP;
			const float32 fraction = static_cast<float32>(frame - begin) / static_cast<float32>(step);
			return nodes[left] + (nodes[left + 1u] - nodes[left]) * fraction;
		}

		bool NkSfxControl::Moves(NkSfxTarget target) const noexcept {
			return mMoves[static_cast<uint32>(target)];
		}

	} // namespace sfx
} // namespace nkentseu
