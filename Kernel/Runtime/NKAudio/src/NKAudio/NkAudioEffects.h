/**
 * @file NkAudioEffects.h
 * @brief Effets DSP AAA : Delay, Reverb, Compressor, Filters, EQ, etc.
 *        Implémentations concrètes de NkIAudioEffect, STL-free.
 * @details VERSION: 2.0.0
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NKENTSEU_NKAUDIO_SRC_NKAUDIO_NKAUDIOEFFECTS_H
#define NKENTSEU_NKAUDIO_SRC_NKAUDIO_NKAUDIOEFFECTS_H

#include "NkAudio.h"
#include "NKMemory/NkAllocator.h"

namespace nkentseu {
	namespace audio {

		// ====================================================================
		// DELAY EFFECT (Délai multi-tap avec feedback)
		// ====================================================================

		/**
		 * @class NkDelayEffect
		 * @brief Délai stéréo avec feedback et wet/dry mix
		 *
		 * Implémente un délai à lecture circulaire, stéréo.
		 * Utile pour echo, slapback, ping-pong.
		 *
		 * @example
		 * @code
		 * NkDelayEffect* delay = new NkDelayEffect(0.25f, 0.4f, 0.5f, 48000);
		 * engine.AddEffect(handle, delay);
		 * @endcode
		 * @ingroup AudioEffects
		 */
		class NKENTSEU_AUDIO_API NkDelayEffect : public NkIAudioEffect {
			public:
				/**
				 * @param delayTime Temps de délai en secondes
				 * @param feedback  Feedback [0, 0.99] (éviter ≥1 : feedback infini)
				 * @param wet       Mix effet [0, 1]
				 * @param sampleRate Fréquence d'échantillonnage
				 * @param allocator Allocateur pour le buffer de délai
				 */
				/// @brief Construit un délai.
				NkDelayEffect(float32 delayTime, float32 feedback, float32 wet, int32 sampleRate,
							  memory::NkAllocator *allocator = nullptr);

				/// @brief Libère le tampon de délai.
				~NkDelayEffect() override;

				/// @brief Traite un bloc d'audio en place (délai).
				/// @copydetails NkIAudioEffect::Process
				void Process(float32 *buffer, int32 frameCount, int32 channels) override;
				/// @brief Remet l'état interne à zéro (délai).
				/// @copydetails NkIAudioEffect::Reset
				void Reset() override;
				/// @brief Recalcule l'effet pour un nouveau taux d'échantillonnage (délai).
				/// @copydetails NkIAudioEffect::OnSampleRateChanged
				void OnSampleRateChanged(int32 sampleRate) override;

				/// @brief Type de cet effet.
				/// @return NK_AudioEffectType_Delay.
				NkAudioEffectType GetType() const override {
					return NkAudioEffectType::NK_AudioEffectType_Delay;
				}

				/**
				 * @fn SetDelayTime
				 * @brief Change le temps de délai ; la ligne de délai est réallouée à la nouvelle taille.
				 * @param delaySeconds Nouveau délai, en secondes.
				 * @note Alloue : à appeler hors du fil audio.
				 */
				void SetDelayTime(float32 delaySeconds);
				/**
				 * @fn SetFeedback
				 * @brief Change la part du signal retardé réinjectée dans la ligne de délai.
				 * @param feedback Réinjection, ramenée entre 0 et 0,99.
				 */
				void SetFeedback(float32 feedback);

			private:
				float32 *mBuffer = nullptr;
				usize mBufferSize = 0;
				usize mWritePos = 0;
				float32 mDelayTime;
				float32 mFeedback;
				int32 mSampleRate;
				memory::NkAllocator *mAllocator;

				void ReallocBuffer();
		};

		// ====================================================================
		// REVERB EFFECT (Schroeder FDN simplifié)
		// ====================================================================

		/**
		 * @class NkReverbEffect
		 * @brief Réverbération basée sur Feedback Delay Network (FDN)
		 *
		 * Simule l'acoustique d'une salle en parallélisant plusieurs
		 * lignes de délai avec un réseau de feedback.
		 * Qualité suffisante pour jeux AAA sans algorithme convolution.
		 * @ingroup AudioEffects
		 */
		class NKENTSEU_AUDIO_API NkReverbEffect : public NkIAudioEffect {
			public:
				/**
				 * @struct Params
				 * @brief Réglages de la réverbération : taille de salle, amortissement des aigus, mélange, pré-délai,
				 *        diffusion.
				 */
				struct Params {
						float32 roomSize = 0.7f;  ///< Taille de la salle [0,1]
						float32 damping = 0.5f;	  ///< Amortissement HF [0,1]
						float32 wet = 0.3f;		  ///< Mix réverbéré [0,1]
						float32 preDelay = 0.02f; ///< Pré-délai (s)
						float32 diffusion = 0.8f; ///< Diffusion [0,1]
				};

				/// @brief Construit une réverbération aux réglages par défaut, à 48 000 Hz.
				NkReverbEffect() : NkReverbEffect(Params(), 48000, nullptr) {
				}

				/// @brief Construit une réverbération.
				/// @param params Réglages (taille de salle, amortissement, mélange, pré-délai, diffusion).
				/// @param sampleRate Taux d'échantillonnage (Hz).
				/// @param allocator Allocateur des lignes de délai ; nullptr : l'allocateur global.
				explicit NkReverbEffect(const Params &params, int32 sampleRate = 48000,
										memory::NkAllocator *allocator = nullptr);
				/// @brief Libère les lignes de délai.
				~NkReverbEffect() override;

				/// @brief Traite un bloc d'audio en place (réverbération).
				/// @copydetails NkIAudioEffect::Process
				void Process(float32 *buffer, int32 frameCount, int32 channels) override;
				/// @brief Remet l'état interne à zéro (réverbération).
				/// @copydetails NkIAudioEffect::Reset
				void Reset() override;
				/// @brief Recalcule l'effet pour un nouveau taux d'échantillonnage (réverbération).
				/// @copydetails NkIAudioEffect::OnSampleRateChanged
				void OnSampleRateChanged(int32 sampleRate) override;

				/// @brief Type de cet effet.
				/// @return NK_AudioEffectType_Reverb.
				NkAudioEffectType GetType() const override {
					return NkAudioEffectType::NK_AudioEffectType_Reverb;
				}

				/**
				 * @fn SetParams
				 * @brief Remplace les réglages et reconstruit les lignes de délai internes.
				 * @param params Nouveaux réglages ; diffusion n'est pas relue (le champ reste sans effet).
				 * @note Alloue : à appeler hors du fil audio.
				 */
				void SetParams(const Params &params);

			private:
				static const int32 NUM_COMBS = 8;
				static const int32 NUM_ALLPASS = 4;

				struct CombFilter {
						float32 *buffer = nullptr;
						usize size = 0;
						usize pos = 0;
						float32 store = 0.0f; // Feedback state
				};

				struct AllpassFilter {
						float32 *buffer = nullptr;
						usize size = 0;
						usize pos = 0;
				};

				CombFilter mCombL[NUM_COMBS];
				CombFilter mCombR[NUM_COMBS];
				AllpassFilter mAllpassL[NUM_ALLPASS];
				AllpassFilter mAllpassR[NUM_ALLPASS];

				float32 mDamping;
				float32 mRoomSize;
				float32 mPreDelay;
				int32 mSampleRate;
				memory::NkAllocator *mAllocator;

				// Pre-delay buffer (stéréo)
				float32 *mPreDelayBuf = nullptr;
				usize mPreDelaySize = 0;
				usize mPreDelayPos = 0;

				void InitBuffers(int32 sampleRate);
				void FreeBuffers();
				float32 ProcessComb(CombFilter &comb, float32 input);
				float32 ProcessAllpass(AllpassFilter &ap, float32 input);
		};

		// ====================================================================
		// COMPRESSOR / LIMITER
		// ====================================================================

		/**
		 * @class NkCompressorEffect
		 * @brief Compresseur dynamique (RMS detection + gain computation)
		 *
		 * Réduit la plage dynamique pour un son plus "punchy" et constant.
		 * Utilisé massivement en production musicale, podcasts, effets.
		 * @ingroup AudioEffects
		 */
		class NKENTSEU_AUDIO_API NkCompressorEffect : public NkIAudioEffect {
			public:
				/**
				 * @struct Params
				 * @brief Réglages du compresseur : seuil, rapport, attaque, relâche, gain de compensation, genou doux.
				 */
				struct Params {
						float32 threshold = -12.0f; ///< Seuil en dBFS
						float32 ratio = 4.0f;		///< Ratio de compression (ex: 4:1)
						float32 attackMs = 5.0f;	///< Attaque (ms)
						float32 releaseMs = 100.0f; ///< Relâche (ms)
						float32 makeupGain = 0.0f;	///< Gain de compensation (dB)
						bool softKnee = true;		///< Transition douce autour du threshold
				};

				/// @brief Construit un compresseur aux réglages par défaut, à 48 000 Hz.
				NkCompressorEffect() : NkCompressorEffect(Params(), 48000) {
				}

				/// @brief Construit un compresseur.
				/// @param params Réglages du compresseur.
				/// @param sampleRate Taux d'échantillonnage (Hz).
				explicit NkCompressorEffect(const Params &params, int32 sampleRate = 48000);

				/// @brief Traite un bloc d'audio en place (compresseur).
				/// @copydetails NkIAudioEffect::Process
				void Process(float32 *buffer, int32 frameCount, int32 channels) override;
				/// @brief Remet l'état interne à zéro (compresseur).
				/// @copydetails NkIAudioEffect::Reset
				void Reset() override;
				/// @brief Recalcule l'effet pour un nouveau taux d'échantillonnage (compresseur).
				/// @copydetails NkIAudioEffect::OnSampleRateChanged
				void OnSampleRateChanged(int32 sampleRate) override;

				/// @brief Type de cet effet.
				/// @return NK_AudioEffectType_Compressor.
				NkAudioEffectType GetType() const override {
					return NkAudioEffectType::NK_AudioEffectType_Compressor;
				}

				/**
				 * @fn SetParams
				 * @brief Remplace les réglages et recalcule les coefficients d'attaque et de relâche.
				 * @param params Nouveaux réglages.
				 */
				void SetParams(const Params &params);

				/**
				 * @fn GetCurrentGainReduction
				 * @brief Réduction de gain appliquée au dernier échantillon traité (pour un vumètre).
				 * @return La réduction en dB, positive ou nulle (0 sous le seuil).
				 */
				float32 GetCurrentGainReduction() const {
					return mGainReductionDb;
				}

			private:
				Params mParams;
				int32 mSampleRate;
				float32 mEnvelope; // Enveloppe RMS courante
				float32 mGainDb;   // Gain appliqué courant
				float32 mGainReductionDb;
				float32 mAttackCoeff;
				float32 mReleaseCoeff;

				void ComputeCoeffs();
				static float32 LinearToDb(float32 linear);
				static float32 DbToLinear(float32 db);
		};

		// ====================================================================
		// LIMITER (Brick-wall, anti-clipping)
		// ====================================================================

		/**
		 * @class NkLimiterEffect
		 * @brief Limiter brick-wall : clamp les pics au-dessus du threshold.
		 *
		 * Empêche le clipping en attenuant rapidement les peaks qui depassent
		 * le seuil (typiquement -0.5 dB pour le bus Master). Plus simple et
		 * plus rapide qu'un compressor (pas de ratio mathematique).
		 *
		 * Algorithme : tracking peak envelope avec attack ultra-rapide
		 * (~0.1ms) et release moderee (~50ms). Si peak > threshold,
		 * applique un gain reduction pour ramener au threshold.
		 *
		 * @usage
		 * @code
		 * auto* limiter = new NkLimiterEffect();          // threshold -0.5 dB par defaut
		 * engine.AddMasterEffect(limiter);              // appliqué au mix final
		 * @endcode
		 * @note NkAudioEngine::Initialize en pose déjà un sur le mix final quand config.enableMasterLimiter est vrai
		 *       (valeur par défaut). Ne pas passer par GetMasterBus()->AddEffect : le moteur n'appelle jamais
		 *       NkAudioBus::ProcessChain, un effet de bus reste donc inaudible.
		 * @ingroup AudioEffects
		 */
		class NKENTSEU_AUDIO_API NkLimiterEffect : public NkIAudioEffect {
			public:
				/**
				 * @struct Params
				 * @brief Réglages du limiteur : plafond, attaque, relâche.
				 */
				struct Params {
						float32 thresholdDb = -0.5f; ///< Plafond en dBFS (typique -0.5 a -1.0)
						float32 attackMs = 0.1f;	 ///< Attaque ultra-rapide
						float32 releaseMs = 50.0f;	 ///< Release moderee
				};

				/// @brief Construit un limiteur aux réglages par défaut, à 48 000 Hz.
				NkLimiterEffect() : NkLimiterEffect(Params(), 48000) {
				}

				/// @brief Construit un limiteur.
				/// @param params Réglages du limiteur.
				/// @param sampleRate Taux d'échantillonnage (Hz).
				explicit NkLimiterEffect(const Params &params, int32 sampleRate = 48000);

				/// @brief Traite un bloc d'audio en place (limiteur).
				/// @copydetails NkIAudioEffect::Process
				void Process(float32 *buffer, int32 frameCount, int32 channels) override;
				/// @brief Remet l'état interne à zéro (limiteur).
				/// @copydetails NkIAudioEffect::Reset
				void Reset() override;
				/// @brief Recalcule l'effet pour un nouveau taux d'échantillonnage (limiteur).
				/// @copydetails NkIAudioEffect::OnSampleRateChanged
				void OnSampleRateChanged(int32 sampleRate) override;

				/// @brief Type de cet effet.
				/// @return NK_AudioEffectType_Limiter.
				NkAudioEffectType GetType() const override {
					return NkAudioEffectType::NK_AudioEffectType_Compressor;
				}

				/**
				 * @fn SetParams
				 * @brief Remplace les réglages et recalcule le plafond linéaire et les coefficients.
				 * @param params Nouveaux réglages.
				 */
				void SetParams(const Params &params) noexcept;

				/**
				 * @fn GetParams
				 * @brief Réglages courants du limiteur.
				 * @return Une référence en lecture seule, valable tant que le limiteur existe.
				 */
				const Params &GetParams() const noexcept {
					return mParams;
				}

				/**
				 * @fn GetCurrentGainReductionDb
				 * @brief Reduction de gain courante en dB (info debug / VU meter).
				 * @return La réduction en dB, NÉGATIVE ou nulle (20·log10 du gain appliqué ; 0 sous le plafond),
				 *         à l'inverse du signe de NkCompressorEffect::GetCurrentGainReduction().
				 */
				float32 GetCurrentGainReductionDb() const noexcept {
					return mGainReductionDb;
				}

			private:
				Params mParams;
				int32 mSampleRate;
				float32 mEnvelope;		  ///< Peak envelope courante (lineaire)
				float32 mGainReductionDb; ///< Reduction courante (dB, negatif)
				float32 mAttackCoeff;
				float32 mReleaseCoeff;
				float32 mThresholdLin; ///< threshold converti en lineaire

				void ComputeCoeffs();
		};

		// ====================================================================
		// BIQUAD FILTER (Low-pass, High-pass, Band-pass, Notch, Peak EQ)
		// ====================================================================

		/**
		 * @class NkBiquadFilter
		 * @brief Filtre biquad polyvalent (transposed direct form II)
		 *
		 * Implémente tous les filtres standard avec une seule structure.
		 * Base de tout égaliseur paramétrique professionnel.
		 *
		 * @note Stable numériquement grâce à la forme transposée.
		 * @ingroup AudioEffects
		 */
		class NKENTSEU_AUDIO_API NkBiquadFilter : public NkIAudioEffect {
			public:
				/**
				 * @enum FilterType
				 * @brief Forme du filtre biquad : passe-bas, passe-haut, passe-bande, coupe-bande, cloche, étagères
				 * basse et haute, passe-tout.
				 */
				enum class FilterType {
					NK_FilterType_Low_Pass, ///< Passe-bas : garde ce qui est sous la fréquence de coupure.
					NK_FilterType_High_Pass, ///< Passe-haut : garde ce qui est au-dessus de la fréquence de coupure.
					NK_FilterType_Band_Pass, ///< Passe-bande autour de la fréquence centrale.
					NK_FilterType_Notch, ///< Coupe-bande étroit autour de la fréquence centrale.
					NK_FilterType_Peak_Eq, ///< Boost/Cut paramétrique
					NK_FilterType_Low_Shelf, ///< Étagère basse : monte ou baisse ce qui est sous la fréquence.
					NK_FilterType_High_Shelf, ///< Étagère haute : monte ou baisse ce qui est au-dessus de la fréquence.
					NK_FilterType_All_Pass ///< Passe-tout : change la phase, pas le niveau.
				};

				/**
				 * @param type      Type de filtre
				 * @param cutoffHz  Fréquence de coupure/centrale (Hz)
				 * @param qFactor   Facteur Q (largeur de bande)
				 * @param gainDb    Gain (uniquement pour NK_FilterType_Peak_Eq, NK_FilterType_Low_Shelf,
				 * NK_FilterType_High_Shelf)
				 * @param sampleRate Fréquence d'échantillonnage
				 */
				/// @brief Construit un filtre biquad.
				NkBiquadFilter(FilterType type, float32 cutoffHz, float32 qFactor = 0.707f, float32 gainDb = 0.0f,
							   int32 sampleRate = 48000);

				/// @brief Traite un bloc d'audio en place (filtre biquad).
				/// @copydetails NkIAudioEffect::Process
				void Process(float32 *buffer, int32 frameCount, int32 channels) override;
				/// @brief Remet l'état interne à zéro (filtre biquad).
				/// @copydetails NkIAudioEffect::Reset
				void Reset() override;
				/// @brief Recalcule l'effet pour un nouveau taux d'échantillonnage (filtre biquad).
				/// @copydetails NkIAudioEffect::OnSampleRateChanged
				void OnSampleRateChanged(int32 sampleRate) override;
				/// @brief Type de cet effet.
				/// @copydetails NkIAudioEffect::GetType
				NkAudioEffectType GetType() const override;

				/**
				 * @fn SetCutoff
				 * @brief Change la fréquence de coupure (ou centrale) et recalcule les coefficients.
				 * @param cutoffHz Fréquence en Hz.
				 */
				void SetCutoff(float32 cutoffHz);
				/**
				 * @fn SetQ
				 * @brief Change le facteur de qualité (largeur de bande) et recalcule les coefficients.
				 * @param q Facteur de qualité, sans unité (0,707 : réponse la plus plate).
				 */
				void SetQ(float32 q);
				/**
				 * @fn SetGain
				 * @brief Change le gain et recalcule les coefficients ; seuls NK_FilterType_Peak_Eq,
				 * NK_FilterType_Low_Shelf et NK_FilterType_High_Shelf s'en servent.
				 * @param gainDb Gain en dB (positif : accentuer, négatif : atténuer).
				 */
				void SetGain(float32 gainDb);
				/**
				 * @fn SetType
				 * @brief Change la forme du filtre et recalcule les coefficients.
				 * @param type Nouvelle forme.
				 */
				void SetType(FilterType type);

			private:
				FilterType mType;
				float32 mCutoffHz;
				float32 mQ;
				float32 mGainDb;
				int32 mSampleRate;

				// Coefficients biquad
				float32 mB0, mB1, mB2; // numérateur
				float32 mA1, mA2;	   // dénominateur (a0 normalisé à 1)

				// États (stéréo max : 2 canaux)
				float32 mZ1[2], mZ2[2]; // délais internes

				void ComputeCoefficients();
		};

		// ====================================================================
		// EQ 3 BANDES (Grave / Médium / Aigu)
		// ====================================================================

		/**
		 * @class NkEq3BandEffect
		 * @brief Égaliseur 3 bandes classic (shelves + peak)
		 *
		 * Simule un EQ hardware analogique 3 bandes.
		 * Fréquences fixes : 100 Hz / 1 kHz / 10 kHz.
		 * @ingroup AudioEffects
		 */
		class NKENTSEU_AUDIO_API NkEq3BandEffect : public NkIAudioEffect {
			public:
				/**
				 * @struct Params
				 * @brief Réglages de l'égaliseur : gain et fréquence de chaque bande, largeur de la bande médium.
				 */
				struct Params {
						float32 lowGainDb = 0.0f;	 ///< Gain grave (dB)
						float32 midGainDb = 0.0f;	 ///< Gain médium (dB)
						float32 highGainDb = 0.0f;	 ///< Gain aigu (dB)
						float32 lowFreq = 100.0f;	 ///< Fréquence basse (Hz)
						float32 midFreq = 1000.0f;	 ///< Fréquence médium (Hz)
						float32 highFreq = 10000.0f; ///< Fréquence haute (Hz)
						float32 midQ = 1.0f;		 ///< Q du band-mid
				};

				/// @brief Construit un égaliseur à trois bandes aux réglages par défaut, à 48 000 Hz.
				NkEq3BandEffect() : NkEq3BandEffect(Params(), 48000) {
				}

				/// @brief Construit un égaliseur à trois bandes.
				/// @param params Réglages des trois bandes.
				/// @param sampleRate Taux d'échantillonnage (Hz).
				explicit NkEq3BandEffect(const Params &params, int32 sampleRate = 48000);

				/// @brief Traite un bloc d'audio en place (égaliseur à trois bandes).
				/// @copydetails NkIAudioEffect::Process
				void Process(float32 *buffer, int32 frameCount, int32 channels) override;
				/// @brief Remet l'état interne à zéro (égaliseur à trois bandes).
				/// @copydetails NkIAudioEffect::Reset
				void Reset() override;
				/// @brief Recalcule l'effet pour un nouveau taux d'échantillonnage (égaliseur à trois bandes).
				/// @copydetails NkIAudioEffect::OnSampleRateChanged
				void OnSampleRateChanged(int32 sampleRate) override;

				/// @brief Type de cet effet.
				/// @return NK_AudioEffectType_Equalizer.
				NkAudioEffectType GetType() const override {
					return NkAudioEffectType::NK_AudioEffectType_Eq_3_Band;
				}

				/**
				 * @fn SetParams
				 * @brief Reporte les réglages sur les trois filtres internes (étagère basse, cloche médium, étagère
				 * haute).
				 * @param params Nouveaux réglages.
				 */
				void SetParams(const Params &params);

			private:
				NkBiquadFilter mLowShelf;
				NkBiquadFilter mMidPeak;
				NkBiquadFilter mHighShelf;
		};

		// ====================================================================
		// DISTORTION / OVERDRIVE
		// ====================================================================

		/**
		 * @class NkDistortionEffect
		 * @brief Distortion avec algorithme de clipping (soft/hard)
		 *
		 * Implémente plusieurs courbes de clipping :
		 * - Soft (tube) : tanh
		 * - Hard (transistor) : clamp brutal
		 * - Fuzz : clipping asymétrique
		 * @ingroup AudioEffects
		 */
		class NKENTSEU_AUDIO_API NkDistortionEffect : public NkIAudioEffect {
			public:
				/**
				 * @enum DistortionType
				 * @brief Courbe de saturation : douce (tanh), dure (écrêtage), fuzz (asymétrique), overdrive (cubique).
				 */
				enum class DistortionType {
					NK_DistortionType_Soft, ///< Saturation douce (tangente hyperbolique).
					NK_DistortionType_Hard, ///< Écrêtage dur.
					NK_DistortionType_Fuzz, ///< Fuzz : saturation asymétrique.
					NK_DistortionType_Overdrive ///< Overdrive : courbe cubique.
				};

				/// @brief Construit une distorsion.
				/// @param type Courbe de saturation.
				/// @param drive Gain appliqué avant la saturation.
				/// @param output Niveau de sortie après la saturation.
				NkDistortionEffect(DistortionType type = DistortionType::NK_DistortionType_Soft, float32 drive = 5.0f,
								   float32 output = 0.5f);

				/// @brief Traite un bloc d'audio en place (distorsion).
				/// @copydetails NkIAudioEffect::Process
				void Process(float32 *buffer, int32 frameCount, int32 channels) override;

				/// @brief Ne fait rien : la distorsion n'a pas d'état interne.
				void Reset() override {
				}

				/// @brief Ne fait rien : la distorsion ne dépend pas du taux d'échantillonnage.
				void OnSampleRateChanged(int32) override {
				}

				/// @brief Type de cet effet.
				/// @return NK_AudioEffectType_Distortion.
				NkAudioEffectType GetType() const override {
					return NkAudioEffectType::NK_AudioEffectType_Distortion;
				}

				/**
				 * @fn SetDrive
				 * @brief Change le gain d'entrée appliqué avant la courbe de saturation.
				 * @param drive Gain linéaire d'entrée (plus il est grand, plus le son sature).
				 */
				void SetDrive(float32 drive);
				/**
				 * @fn SetOutput
				 * @brief Change le gain de sortie appliqué après la courbe de saturation.
				 * @param output Gain linéaire de sortie.
				 */
				void SetOutput(float32 output);

			private:
				DistortionType mType;
				float32 mDrive;
				float32 mOutput;

				float32 Clip(float32 x) const;
		};

		// ====================================================================
		// CHORUS EFFECT
		// ====================================================================

		/**
		 * @class NkChorusEffect
		 * @brief Chorus : délai modulé par un LFO
		 *
		 * Crée l'illusion de plusieurs instruments légèrement désaccordés.
		 * Classique en synthèse polyphonique et cordes.
		 * @ingroup AudioEffects
		 */
		class NKENTSEU_AUDIO_API NkChorusEffect : public NkIAudioEffect {
			public:
				/// @brief Construit un chorus.
				/// @param rate Fréquence de l'oscillateur de modulation (Hz).
				/// @param depth Profondeur de la modulation du délai (s).
				/// @param feedback Part de la sortie réinjectée.
				/// @param wet Part du signal traité dans la sortie [0, 1].
				/// @param sampleRate Taux d'échantillonnage (Hz).
				/// @param allocator Allocateur du tampon de délai ; nullptr : l'allocateur global.
				NkChorusEffect(float32 rate = 0.5f, float32 depth = 0.003f, float32 feedback = 0.3f, float32 wet = 0.5f,
							   int32 sampleRate = 48000, memory::NkAllocator *allocator = nullptr);

				/// @brief Libère le tampon de délai.
				~NkChorusEffect() override;

				/// @brief Traite un bloc d'audio en place (chorus).
				/// @copydetails NkIAudioEffect::Process
				void Process(float32 *buffer, int32 frameCount, int32 channels) override;
				/// @brief Remet l'état interne à zéro (chorus).
				/// @copydetails NkIAudioEffect::Reset
				void Reset() override;
				/// @brief Recalcule l'effet pour un nouveau taux d'échantillonnage (chorus).
				/// @copydetails NkIAudioEffect::OnSampleRateChanged
				void OnSampleRateChanged(int32 sampleRate) override;

				/// @brief Type de cet effet.
				/// @return NK_AudioEffectType_Chorus.
				NkAudioEffectType GetType() const override {
					return NkAudioEffectType::NK_AudioEffectType_Chorus;
				}

			private:
				static const int32 MAX_DELAY_SAMPLES = 4800; // 100ms @48kHz

				float32 *mDelayBuffer = nullptr;
				usize mDelaySize = 0;
				usize mWritePos = 0;
				float32 mRate;
				float32 mDepth; // Profondeur en secondes
				float32 mFeedback;
				float32 mLfoPhase;
				int32 mSampleRate;
				memory::NkAllocator *mAllocator;

				float32 ReadInterpolated(float32 delaySamples) const;
		};

	} // namespace audio
} // namespace nkentseu

#endif // NKENTSEU_NKAUDIO_SRC_NKAUDIO_NKAUDIOEFFECTS_H
