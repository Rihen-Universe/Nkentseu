/**
 * @file NkAudio.h
 * @brief En-tête principal de NKAudio : les types du son (échantillons, formats, voix, sources 3D), le chargeur, le
 *        générateur, le mixeur, l'analyseur, le moteur temps réel (NkAudioEngine) et la fabrique des dorsaux.
 * @details Header principal du module audio Nkentseu - STL-free, AAA-grade.
 *
 *          VERSION: 2.0.0
 *          NOTES: Zero STL. Utilise NkVector, NkFunction, NkAllocator de la fondation.
 *                 Conçu pour des applications AAA (DAW, moteurs de jeu, SFX temps réel).
 * @ingroup AudioModule
 * @note Les effets sont dans NkAudioEffects.h, les dorsaux natifs dans NkAudioBackends.h, le flux en continu dans
 *       Streaming/, la capture du micro dans NkAudioCapture.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NKENTSEU_NKAUDIO_SRC_NKAUDIO_NKAUDIO_H
#define NKENTSEU_NKAUDIO_SRC_NKAUDIO_NKAUDIO_H

/**
 * @defgroup AudioModule Module NKAudio
 * @brief Le son de Nkentseu sans bibliothèque standard : chargement (WAV, AIFF, MP3, OGG, FLAC, Opus), génération,
 *        mixage, effets, son 3D, lecture en continu, capture, et sortie sur chaque plateforme.
 */
/** @defgroup AudioCore Cœur audio : types, chargeur, générateur, mixeur, analyseur, moteur @ingroup AudioModule */
/** @defgroup AudioEffects Effets audio (délai, réverbération, compresseur, filtres...) @ingroup AudioModule */
/** @defgroup AudioBackends Dorsaux de sortie (WASAPI, CoreAudio, ALSA, AAudio, WebAudio, nul...) @ingroup AudioModule
 */
/** @defgroup AudioCodecs Décodeurs (FLAC, MP3, Ogg Vorbis, Opus) @ingroup AudioModule */
/** @defgroup AudioStreaming Lecture en continu (flux, lecteur, conteneurs vidéo) @ingroup AudioModule */
/** @defgroup AudioCapture Capture du micro et traitements d'entrée (débruitage) @ingroup AudioModule */

// ============================================================
// INCLUDES FONDATION (STL MAISON)
// ============================================================

#include "NKCore/NkTypes.h"
#include "NKCore/NkMacros.h"
#include "NKPlatform/NkPlatformInline.h"
#include "NKAudio/NkAudioApi.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMemory/NkAllocator.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKCore/NkAtomic.h"

// ============================================================
// FORWARD DECLARATIONS
// ============================================================

namespace nkentseu {
	namespace audio {

		class NkAudioEngine;
		class NkIAudioBackend;
		class NkIAudioEffect;
		class NkAudioBus;
		struct NkAudioSample;
		struct NkAudioHandle;
		struct NkAudioSource3D;
		struct NkAudioListener3D;

	} // namespace audio
} // namespace nkentseu

// ============================================================
// CONSTANTES GLOBALES AUDIO
// ============================================================

namespace nkentseu {
	namespace audio {

		/// @brief Fréquence d'échantillonnage par défaut (qualité CD)
		constexpr int32 AUDIO_DEFAULT_SAMPLE_RATE = 48000;

		/// @brief Nombre de canaux par défaut (stéréo)
		constexpr int32 AUDIO_DEFAULT_CHANNELS = 2;

		/// @brief Taille du buffer audio (frames) - compromis latence/stabilité AAA
		constexpr int32 AUDIO_DEFAULT_BUFFER_SIZE = 256;

		/// @brief Nombre maximal de sources simultanées (AAA : 256 voix)
		constexpr int32 AUDIO_MAX_VOICES = 256;

		/// @brief Nombre maximal d'effets par voix
		constexpr int32 AUDIO_MAX_EFFECTS_PER_VOICE = 8;

		/// @brief Nombre maximal d'effets sur le bus master
		constexpr int32 AUDIO_MAX_MASTER_EFFECTS = 16;

		/// @brief Taille de la FFT par défaut
		constexpr int32 AUDIO_DEFAULT_FFT_SIZE = 2048;

		/// @brief Vitesse du son dans l'air (m/s) pour effet Doppler
		constexpr float32 AUDIO_SPEED_OF_SOUND = 343.0f;

		/// @brief Valeur d'identifiant invalide pour NkAudioHandle
		constexpr uint32 AUDIO_INVALID_ID = 0u;

	} // namespace audio
} // namespace nkentseu

// ============================================================
// ENUMERATIONS
// ============================================================

namespace nkentseu {
	namespace audio {

		/**
		 * @enum NkAudioFormat
		 * @brief Format de conteneur audio supporté
		 * @ingroup AudioCore
		 */
		enum class NkAudioFormat {
			NK_AudioFormat_Unknown = 0, ///< Format non reconnu, ou échantillon vide.
			NK_AudioFormat_WAV,	 ///< PCM non compressé, chargement natif complet
			NK_AudioFormat_MP3,	 ///< MPEG Layer-3 (décodeur interne NkMP3Codec, port de minimp3)
			NK_AudioFormat_OGG,	 ///< Vorbis (décodeur interne NkOGGVorbisCodec, port de stb_vorbis)
			NK_AudioFormat_FLAC, ///< Free Lossless Audio Codec
			NK_AudioFormat_Opus, ///< Codec moderne (streaming, VoIP)
			NK_AudioFormat_Aiff, ///< Audio Interchange File Format (Apple)
			NK_AudioFormat_Raw	 ///< PCM brut, format spécifié manuellement
		};

		/**
		 * @enum NkSampleFormat
		 * @brief Format des échantillons (représentation binaire)
		 * @ingroup AudioCore
		 */
		enum class NkSampleFormat {
			NK_SampleFormat_Unknown = 0, ///< Format d'échantillon non reconnu.
			NK_SampleFormat_Int_8,	  ///< Entier signé 8 bits
			NK_SampleFormat_Int_16,	  ///< Entier signé 16 bits (standard CD)
			NK_SampleFormat_Int_24,	  ///< Entier signé 24 bits (studio)
			NK_SampleFormat_Int_32,	  ///< Entier signé 32 bits
			NK_SampleFormat_Float_32, ///< Virgule flottante 32 bits (traitement DSP)
			NK_SampleFormat_Float_64  ///< Virgule flottante 64 bits (précision maximale)
		};

		/**
		 * @enum NkAudioBackendType
		 * @brief Backend audio bas niveau
		 * @ingroup AudioBackends
		 */
		enum class NkAudioBackendType {
			NK_AudioBackendType_Auto = 0,	  ///< Sélection automatique selon la plateforme
			NK_AudioBackendType_Direct_Sound, ///< Windows XP/7 (legacy)
			NK_AudioBackendType_Wasapi,		  ///< Windows Vista+ (recommandé Windows)
			NK_AudioBackendType_Core_Audio,	  ///< macOS / iOS
			NK_AudioBackendType_Alsa,		  ///< Linux (bas niveau)
			NK_AudioBackendType_Pulse_Audio,  ///< Linux (haut niveau)
			NK_AudioBackendType_Open_Sl_ES,	  ///< Android legacy
			NK_AudioBackendType_Aaudio,		  ///< Android 8.0+ (recommandé Android)
			NK_AudioBackendType_Web_Audio,	  ///< Emscripten / WebAssembly
			NK_AudioBackendType_Custom,		  ///< Backend utilisateur (plugin)
			NK_AudioBackendType_Null_Output	  ///< Aucune sortie (tests, serveurs)
		};

		/**
		 * @enum NkWaveformType
		 * @brief Type de forme d'onde pour synthèse
		 * @ingroup AudioCore
		 */
		enum class NkWaveformType {
			NK_WaveformType_Sine = 0,	 ///< Sinus - son pur
			NK_WaveformType_Square,		 ///< Carré - riche en harmoniques impaires
			NK_WaveformType_Triangle,	 ///< Triangle - harmoniques impaires plus douces
			NK_WaveformType_Sawtooth,	 ///< Dent de scie - toutes harmoniques (synthés leads)
			NK_WaveformType_Noise_White, ///< Bruit blanc (toutes fréquences égales)
			NK_WaveformType_Noise_Pink,	 ///< Bruit rose (1/f, plus naturel)
			NK_WaveformType_Pulse		 ///< Impulsion avec largeur variable (pulse-width)
		};

		/**
		 * @enum NkAudioEffectType
		 * @brief Type d'effet audio
		 * @ingroup AudioEffects
		 */
		enum class NkAudioEffectType {
			NK_AudioEffectType_None = 0, ///< Aucun effet.
			NK_AudioEffectType_Reverb,		  ///< Réverbération (Schroeder/FDN)
			NK_AudioEffectType_Echo,		  ///< Écho simple
			NK_AudioEffectType_Delay,		  ///< Délai multi-tap
			NK_AudioEffectType_Chorus,		  ///< Chorus (modulation de délai)
			NK_AudioEffectType_Flanger,		  ///< Flanger (chorus court avec feedback)
			NK_AudioEffectType_Phaser,		  ///< Phaser (all-pass filters en cascade)
			NK_AudioEffectType_Distortion,	  ///< Distortion / Overdrive / Fuzz
			NK_AudioEffectType_Compressor,	  ///< Compression dynamique
			NK_AudioEffectType_Limiter,		  ///< Limitation hard/soft
			NK_AudioEffectType_Gate,		  ///< Noise gate
			NK_AudioEffectType_Eq_3_Band,	  ///< Égaliseur 3 bandes (grave/médium/aigu)
			NK_AudioEffectType_Eq_Parametric, ///< Égaliseur paramétrique N bandes
			NK_AudioEffectType_Low_Pass,	  ///< Filtre passe-bas (Butterworth / Biquad)
			NK_AudioEffectType_High_Pass,	  ///< Filtre passe-haut
			NK_AudioEffectType_Band_Pass,	  ///< Filtre passe-bande
			NK_AudioEffectType_Notch,		  ///< Filtre coupe-bande
			NK_AudioEffectType_Pitch_Shift,	  ///< Décalage de pitch (algorithme overlap-add)
			NK_AudioEffectType_Time_Stretch,  ///< Étirement temporel sans altération pitch
			NK_AudioEffectType_Autopan,		  ///< Panoramique automatique
			NK_AudioEffectType_Tremolo,		  ///< Trémolo (modulation d'amplitude)
			NK_AudioEffectType_Vibrato		  ///< Vibrato (modulation de pitch)
		};

		/**
		 * @enum NkVoiceState
		 * @brief État d'une voix audio
		 * @ingroup AudioCore
		 */
		enum class NkVoiceState {
			NK_VoiceState_Free = 0, ///< Voix disponible (pool)
			NK_VoiceState_Playing,	///< Lecture en cours
			NK_VoiceState_Paused,	///< En pause
			NK_VoiceState_Stopping, ///< En cours d'arrêt (fade-out)
			NK_VoiceState_Finished	///< Terminée, sera recyclée
		};

		/**
		 * @enum NkAttenuationModel
		 * @brief Algorithme de distance 3D
		 * @ingroup AudioCore
		 */
		enum class NkAttenuationModel {
			NK_AttenuationModel_None = 0,	///< Pas d'atténuation
			NK_AttenuationModel_Inverse,	///< Loi inverse (1/distance)
			NK_AttenuationModel_Linear,		///< Linéaire
			NK_AttenuationModel_Exponential ///< Exponentielle
		};

		/**
		 * @enum NkResamplingQuality
		 * @brief Qualite du resampling (interpolation samples) pendant la lecture
		 *        quand pitch != 1.0 ou source sample rate != engine sample rate.
		 *
		 * NK_ResamplingQuality_Linear : 2 taps, le plus rapide. Aliasing audible sur sons aigus.
		 * NK_ResamplingQuality_Sinc_4 : 8 taps (Lanczos a=4). Qualite pro, ~10x plus cher.
		 * NK_ResamplingQuality_Sinc_8 : 16 taps (Lanczos a=8). Qualite mastering, ~20x plus cher.
		 * @ingroup AudioCore
		 */
		enum class NkResamplingQuality {
			/// @brief Interpolation linéaire à 2 points : la plus rapide, repliement audible dans les aigus.
			NK_ResamplingQuality_Linear = 0,
			/// @brief Sinus cardinal fenêtré à 8 points (Lanczos a=4), environ 10 fois plus coûteux.
			NK_ResamplingQuality_Sinc_4,
			/// @brief Sinus cardinal fenêtré à 16 points (Lanczos a=8), environ 20 fois plus coûteux.
			NK_ResamplingQuality_Sinc_8
		};

	} // namespace audio
} // namespace nkentseu

// ============================================================
// STRUCTURES DE DONNÉES
// ============================================================

namespace nkentseu {
	namespace audio {

		/**
		 * @struct NkAudioHandle
		 * @brief Handle opaque vers une voix audio active
		 *
		 * Identifiant léger (4 bytes) permettant de contrôler
		 * une source audio en cours de lecture. Inspiré du
		 * pattern Handle/Id des moteurs AAA (Frostbite, UE5).
		 *
		 * @note Invalide si id == AUDIO_INVALID_ID
		 * @ingroup AudioCore
		 */
		struct NKENTSEU_AUDIO_API NkAudioHandle {
				uint32 id = AUDIO_INVALID_ID; ///< Identifiant de la voix ; AUDIO_INVALID_ID pour une poignée invalide.

				/**
				 * @fn IsValid
				 * @brief Dit si la poignée désigne une voix (id différent de AUDIO_INVALID_ID).
				 * @return true pour une poignée rendue par une lecture réussie ; la voix peut toutefois être finie
				 *         depuis (NkAudioEngine::IsPlaying() le dit).
				 */
				NKENTSEU_INLINE bool IsValid() const {
					return id != AUDIO_INVALID_ID;
				}

				/// @brief Vaut IsValid() : permet d'écrire if (handle).
				/// @return true si la poignée désigne une voix.
				NKENTSEU_INLINE operator bool() const {
					return IsValid();
				}

				/**
				 * @fn operator==
				 * @brief Compare deux poignées par leur identifiant.
				 * @param other Poignée comparée.
				 * @return true si les deux désignent la même voix.
				 */
				NKENTSEU_INLINE bool operator==(const NkAudioHandle &other) const {
					return id == other.id;
				}

				/**
				 * @fn operator!=
				 * @brief Compare deux poignées par leur identifiant.
				 * @param other Poignée comparée.
				 * @return true si les identifiants diffèrent.
				 */
				NKENTSEU_INLINE bool operator!=(const NkAudioHandle &other) const {
					return id != other.id;
				}
		};

		/// @brief Handle invalide pré-construit
		constexpr NkAudioHandle AUDIO_HANDLE_INVALID = {AUDIO_INVALID_ID};

		// ----------------------------------------------------------------

		/**
		 * @struct NkAudioSample
		 * @brief Données PCM d'un échantillon audio chargé
		 *
		 * Stocke les données brutes en mémoire avec les métadonnées
		 * nécessaires au mixeur. Ownership explicite : les données
		 * sont gérées par l'allocateur du framework.
		 *
		 * @note Format interne normalisé : Float32 interleaved, avec le nombre de canaux de la source
		 *       (les générateurs rendent du mono). La conversion est faite au chargement.
		 * @ingroup AudioCore
		 */
		struct NKENTSEU_AUDIO_API NkAudioSample {
				// ── Données PCM ──────────────────────────────────────────────
				float32 *data = nullptr; ///< Samples Float32 (interleaved)
				usize frameCount = 0;	 ///< Nombre de frames (samples/channels)

				// ── Métadonnées ──────────────────────────────────────────────
				int32 sampleRate = 48000; ///< Fréquence d'échantillonnage (Hz)
				int32 channels = 2;		  ///< Nombre de canaux
				/// @brief Format du fichier d'où vient l'échantillon ; NK_AudioFormat_Unknown s'il a été fabriqué en mémoire.
				NkAudioFormat format = NkAudioFormat::NK_AudioFormat_Unknown;

				// ── Durée calculée ───────────────────────────────────────────
				/**
				 * @fn GetDuration
				 * @brief Durée du son.
				 * @return La durée en secondes (frameCount / sampleRate) ; 0 si sampleRate n'est pas positif.
				 */
				NKENTSEU_INLINE float32 GetDuration() const {
					return (sampleRate > 0) ? (float32)frameCount / (float32)sampleRate : 0.0f;
				}

				/**
				 * @fn GetSampleCount
				 * @brief Nombre total de valeurs float32 dans data (toutes voies confondues).
				 * @return frameCount * channels.
				 */
				NKENTSEU_INLINE usize GetSampleCount() const {
					return frameCount * (usize)channels;
				}

				/**
				 * @fn IsValid
				 * @brief Dit si l'échantillon contient du son utilisable.
				 * @return true si data n'est pas nul et si frameCount, sampleRate et channels sont positifs.
				 */
				NKENTSEU_INLINE bool IsValid() const {
					return data != nullptr && frameCount > 0 && sampleRate > 0 && channels > 0;
				}

				// ── Allocateur ───────────────────────────────────────────────
				memory::NkAllocator *Allocator = nullptr; ///< Allocateur responsable (nullptr = allocateur global, ce
														   ///< que rendent les générateurs appelés sans allocateur)
		};

		// ----------------------------------------------------------------

		/**
		 * @struct NkAudioSource3D
		 * @brief Source audio 3D (position, mouvement, direction ; le cône n'est pas encore appliqué)
		 *
		 * Paramètres spatiaux attachés à une voix.
		 * Compatible HRTF (Head-Related Transfer Function).
		 * @ingroup AudioCore
		 */
		struct NKENTSEU_AUDIO_API NkAudioSource3D {
				float32 position[3] = {0.0f, 0.0f, 0.0f};	///< Position monde
				float32 velocity[3] = {0.0f, 0.0f, 0.0f};	///< Vitesse (Doppler)
				float32 direction[3] = {0.0f, 0.0f, -1.0f}; ///< Direction de visée

				float32 minDistance = 1.0f;	  ///< Distance sans atténuation
				float32 maxDistance = 100.0f; ///< Distance silence total
				float32 rolloffFactor = 1.0f; ///< Facteur de chute

				float32 coneInnerAngle = 360.0f; ///< Cône intérieur (volume plein) en degrés
				float32 coneOuterAngle = 360.0f; ///< Cône extérieur en degrés
				float32 coneOuterGain = 0.0f;	 ///< Gain hors du cône

				/// @brief Loi d'atténuation avec la distance.
				NkAttenuationModel attenuationModel = NkAttenuationModel::NK_AttenuationModel_Inverse;
				bool positional = false; ///< Active le mode 3D
				bool useDoppler = true;	 ///< Active l'effet Doppler

				/// @brief Occlusion [0..1] : 0 = aucun obstacle, 1 = totalement occlus.
				/// L'application fait le raycast et fournit cette valeur.
				/// Atténue le volume + lowpass filter (frequences hautes coupees).
				float32 occlusion = 0.0f;

				/// @brief Active l'air absorption : lowpass filter croissant avec distance
				/// (simule l'attenuation des hautes frequences par l'atmosphere).
				bool airAbsorption = false;

				/// @brief Active la spatialisation HRTF (convolution avec HRIR pre-mesures).
				/// Requiert un dataset HRTF charge via LoadHrtfDataset.
				/// Necessite positional=true. Recommande pour casque audio / VR.
				bool useHrtf = false;
		};

		// ----------------------------------------------------------------

		/**
		 * @struct NkAudioListener3D
		 * @brief Listener 3D (oreilles du joueur / microphone)
		 * @ingroup AudioCore
		 */
		struct NKENTSEU_AUDIO_API NkAudioListener3D {
				float32 position[3] = {0.0f, 0.0f, 0.0f}; ///< Position de l'auditeur (x, y, z).
				/// @brief Vitesse de l'auditeur (x, y, z), projetée sur la direction de chaque source pour l'effet Doppler.
				float32 velocity[3] = {0.0f, 0.0f, 0.0f};
				/// @brief Direction du regard ; avec up, donne le côté droit de l'auditeur pour le panoramique.
				float32 forward[3] = {0.0f, 0.0f, -1.0f};
				float32 up[3] = {0.0f, 1.0f, 0.0f}; ///< Direction du haut de l'auditeur.
		};

		// ----------------------------------------------------------------

		/**
		 * @struct NkVoiceParams
		 * @brief Paramètres de lecture d'une voix
		 * @ingroup AudioCore
		 */
		struct NKENTSEU_AUDIO_API NkVoiceParams {
				float32 volume = 1.0f;		///< Volume [0, 1+]
				float32 pitch = 1.0f;		///< Pitch multiplicateur
				float32 pan = 0.0f;			///< Panoramique [-1, 1]
				bool looping = false;		///< Lecture en boucle
				float32 loopStart = 0.0f;	///< Début de la boucle (s)
				float32 loopEnd = -1.0f;	///< Fin de boucle (-1 = fin)
				float32 fadeInTime = 0.0f;	///< Fondu entrant (s)
				float32 startOffset = 0.0f; ///< Offset de départ (s)
				int32 priority = 128;		///< Priorité de voix [0-255]
				NkAudioSource3D source3d;	///< Paramètres spatiaux
				const char *bus = "SFX";	///< Bus de routage (SFX/Music/Voice/UI)
		};

		// ----------------------------------------------------------------

		/**
		 * @struct NkAdsrEnvelope
		 * @brief Envelope ADSR pour synthèse et modulation
		 * @ingroup AudioCore
		 */
		struct NKENTSEU_AUDIO_API NkAdsrEnvelope {
				float32 attackTime = 0.01f;	 ///< Attaque (s)
				float32 decayTime = 0.1f;	 ///< Déclin (s)
				float32 sustainLevel = 0.7f; ///< Niveau soutien [0,1]
				float32 releaseTime = 0.3f;	 ///< Relâche (s)
		};

		// ----------------------------------------------------------------

		/**
		 * @struct NkFftResult
		 * @brief Résultat retourné par NkAudioAnalyzer::ComputeFFT
		 * @ingroup AudioCore
		 */
		struct NKENTSEU_AUDIO_API NkFftResult {
				NkVector<float32> magnitudes; ///< Magnitudes par bin
				NkVector<float32> phases;	  ///< Phases par bin (radians)
				int32 fftSize = 0; ///< Taille de la transformée demandée, en points.
				/// @brief Taux d'échantillonnage de l'échantillon analysé (Hz), pour convertir un indice de bande en fréquence.
				int32 sampleRate = 0;

				/**
				 * @fn BinToFrequency
				 * @brief Fréquence d'un bin donné
				 * @param bin Rang du bin, de 0 à fftSize / 2.
				 * @return La fréquence centrale du bin en Hz (bin * sampleRate / fftSize) ; 0 si fftSize ou sampleRate
				 *         n'est pas positif.
				 */
				NKENTSEU_INLINE float32 BinToFrequency(int32 bin) const {
					if (fftSize <= 0 || sampleRate <= 0)
						return 0.0f;
					return (float32)bin * (float32)sampleRate / (float32)fftSize;
				}
		};

		// ----------------------------------------------------------------

		/**
		 * @struct NkAudioEngineConfig
		 * @brief Paramètres d'initialisation du moteur audio
		 * @ingroup AudioCore
		 */
		struct NKENTSEU_AUDIO_API NkAudioEngineConfig {
				/// @brief Dorsal demandé ; NK_AudioBackendType_Auto laisse le moteur choisir celui de la plateforme.
				NkAudioBackendType backend = NkAudioBackendType::NK_AudioBackendType_Auto;
				/// @brief Taux d'échantillonnage demandé (Hz) ; le dorsal peut en retenir un autre.
				int32 sampleRate = AUDIO_DEFAULT_SAMPLE_RATE;
				int32 channels = AUDIO_DEFAULT_CHANNELS; ///< Nombre de canaux de sortie demandé.
				int32 bufferSize = AUDIO_DEFAULT_BUFFER_SIZE; ///< Taille de bloc demandée, en trames.
				int32 maxVoices = AUDIO_MAX_VOICES; ///< Nombre de voix jouées en même temps, au plus.
				bool enableHrtf = false; ///< Active le rendu binaurall
				bool enableDoppler = true; ///< Active l'effet Doppler pour les sources qui le demandent.
				float32 masterVolume = 1.0f; ///< Volume général, linéaire (1 : inchangé).
				memory::NkAllocator *allocator = nullptr; ///< nullptr = allocateur global

				/// @brief Active automatiquement un limiter brick-wall sur le bus Master
				/// pour eviter le clipping. Threshold typique -0.5 dB.
				bool enableMasterLimiter = true;
				/// @brief Seuil du limiteur du bus principal (dB), quand enableMasterLimiter est vrai.
				float32 masterLimiterThresholdDb = -0.5f;

				/// @brief Qualite du resampling global (NK_ResamplingQuality_Linear par defaut,
				///        NK_ResamplingQuality_Sinc_4 =
				/// AAA).
				NkResamplingQuality resamplingQuality = NkResamplingQuality::NK_ResamplingQuality_Linear;
		};

	} // namespace audio
} // namespace nkentseu

// ============================================================
// INTERFACE EFFET AUDIO
// ============================================================

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkIAudioEffect
		 * @brief Interface de base pour tous les effets audio DSP
		 *
		 * Implémente le pattern Strategy pour le traitement DSP.
		 * Les effets sont appliqués en chaîne (FX chain) sur chaque voix
		 * et/ou sur le bus master. Traitement en Float32 interleaved.
		 *
		 * @note Process() est appelé depuis le thread audio (temps réel).
		 *       NE PAS allouer de mémoire dans Process() !
		 *
		 * @see NkAudioEffectType
		 * @ingroup AudioEffects
		 */
		class NKENTSEU_AUDIO_API NkIAudioEffect {
			public:
				/// @brief Détruit l'effet par son type réel.
				virtual ~NkIAudioEffect() = default;

				/**
				 * @fn Process
				 * @brief Traite un bloc d'audio en place (Float32 interleaved)
				 *
				 * @param buffer Buffer d'entrée/sortie (interleaved, Float32)
				 * @param frameCount Nombre de frames dans le buffer
				 * @param channels Nombre de canaux
				 *
				 * @note TEMPS RÉEL : zéro allocation, zéro lock
				 * @note buffer != nullptr, frameCount > 0, channels > 0
				 */
				virtual void Process(float32 *buffer, int32 frameCount, int32 channels) = 0;

				/**
				 * @fn Reset
				 * @brief Remet l'état interne à zéro (buffers de délai, etc.)
				 */
				virtual void Reset() = 0;

				/**
				 * @fn OnSampleRateChanged
				 * @brief Informe l'effet d'un changement de sample rate
				 *
				 * @param sampleRate Nouveau taux d'échantillonnage
				 */
				virtual void OnSampleRateChanged(int32 sampleRate) = 0;

				/**
				 * @fn GetType
				 * @brief Type de cet effet
				 * @return La valeur d'NkAudioEffectType qui décrit l'effet (NK_AudioEffectType_Reverb,
				 * NK_AudioEffectType_Delay...).
				 */
				virtual NkAudioEffectType GetType() const = 0;

				/**
				 * @fn IsEnabled
				 * @brief Permet de désactiver temporairement sans retirer de la chaîne
				 * @return true si l'effet s'applique (valeur par défaut) ; le moteur saute un effet désactivé.
				 */
				virtual bool IsEnabled() const {
					return mEnabled;
				}

				/**
				 * @fn SetEnabled
				 * @brief Active ou désactive l'effet sans le retirer de sa chaîne.
				 * @param enabled true : l'effet s'applique ; false : le son passe sans lui.
				 */
				virtual void SetEnabled(bool enabled) {
					mEnabled = enabled;
				}

				/**
				 * @fn GetWetMix
				 * @brief Gain de sortie de l'effet [0, 1+]
				 * @return La part du signal traité dans la sortie (1.0 par défaut) ; chaque effet la lit à sa façon
				 *         (le délai et la réverbération mélangent sec et traité selon cette part).
				 */
				virtual float32 GetWetMix() const {
					return mWetMix;
				}

				/**
				 * @fn SetWetMix
				 * @brief Règle la part du signal traité dans la sortie.
				 * @param mix Part du signal traité, de 0 (sec) à 1 (tout traité).
				 */
				virtual void SetWetMix(float32 mix) {
					mWetMix = mix;
				}

			protected:
				bool mEnabled = true;
				float32 mWetMix = 1.0f;
		};

	} // namespace audio
} // namespace nkentseu

// ============================================================
// INTERFACE BACKEND AUDIO
// ============================================================

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkIAudioBackend
		 * @brief Interface bas niveau vers le pilote audio de la plateforme
		 *
		 * Chaque plateforme (Windows/WASAPI, macOS/CoreAudio, Linux/ALSA, etc.)
		 * fournit une implémentation concrète. Le callback audio est appelé
		 * par le thread audio natif à fréquence fixe.
		 *
		 * @note Toutes les méthodes sauf SetCallback() sont thread-safe.
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API NkIAudioBackend {
			public:
				/// @brief Détruit le dorsal par son type réel.
				virtual ~NkIAudioBackend() = default;

				/**
				 * @typedef AudioCallback
				 * @brief Type du callback audio (appelé depuis le thread RT)
				 *
				 * @param buffer   Buffer de sortie Float32 interleaved
				 * @param frames   Nombre de frames à remplir
				 * @param channels Nombre de canaux
				 */
				using AudioCallback = NkFunction<void(float32 *buffer, int32 frames, int32 channels)>;

				/**
				 * @fn Initialize
				 * @brief Initialise le backend avec la configuration donnée
				 * @param sampleRate Taux d'échantillonnage demandé, en Hz.
				 * @param channels   Nombre de canaux de sortie.
				 * @param bufferSize Taille de bloc souhaitée, en trames (le pilote peut en choisir une autre).
				 * @return true si le dorsal est prêt à démarrer, false si le pilote a refusé.
				 */
				virtual bool Initialize(int32 sampleRate, int32 channels, int32 bufferSize) = 0;

				/**
				 * @fn Shutdown
				 * @brief Libère toutes les ressources du backend
				 */
				virtual void Shutdown() = 0;

				/**
				 * @fn SetCallback
				 * @brief Enregistre le callback de remplissage du buffer
				 * @param callback Rappel appelé par le fil audio du dorsal pour chaque bloc à remplir.
				 */
				virtual void SetCallback(AudioCallback callback) = 0;

				/**
				 * @fn Start
				 * @brief Démarre le thread audio / streaming
				 */
				virtual void Start() = 0;

				/**
				 * @fn Stop
				 * @brief Arrête le thread audio
				 */
				virtual void Stop() = 0;

				/**
				 * @fn Pause
				 * @brief Suspend le flux audio (garde les ressources)
				 */
				virtual void Pause() = 0;

				/**
				 * @fn Resume
				 * @brief Reprend après une pause
				 */
				virtual void Resume() = 0;

				/**
				 * @fn GetSampleRate
				 * @brief Taux d'échantillonnage réellement utilisé par le dorsal.
				 * @return Le taux en Hz, retenu par Initialize (il peut différer de celui demandé).
				 */
				virtual int32 GetSampleRate() const = 0;
				/**
				 * @fn GetChannels
				 * @brief Nombre de canaux réellement utilisés par le dorsal.
				 * @return Le nombre de canaux de sortie.
				 */
				virtual int32 GetChannels() const = 0;
				/**
				 * @fn GetBufferSize
				 * @brief Taille de bloc réellement utilisée par le dorsal.
				 * @return La taille d'un bloc, en trames.
				 */
				virtual int32 GetBufferSize() const = 0;

				/**
				 * @fn GetLatencyMs
				 * @brief Latence totale estimée en millisecondes
				 * @note Chaque dorsal l'estime à sa façon : le dorsal muet la tire de la taille de bloc,
				 *       WASAPI la mesure à l'initialisation, d'autres rendent une valeur fixe.
				 * @return La latence estimée, en millisecondes.
				 */
				virtual float32 GetLatencyMs() const = 0;

				/**
				 * @fn IsRunning
				 * @brief Indique si le dorsal joue (entre Start et Stop).
				 * @return true si le flux de sortie tourne.
				 */
				virtual bool IsRunning() const = 0;

				/**
				 * @fn GetName
				 * @brief Nom lisible du backend (ex: "WASAPI", "CoreAudio")
				 * @return Une chaîne constante, valable toute la vie du programme (par exemple "Null" ou "WASAPI").
				 */
				virtual const char *GetName() const = 0;
		};

	} // namespace audio
} // namespace nkentseu

// ============================================================
// AUDIO LOADER
// ============================================================

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkAudioLoader
		 * @brief Chargeur / décodeur de fichiers audio
		 *
		 * Décode WAV, et par les décodeurs internes du module (aucune bibliothèque liée) :
		 * MP3 (NkMP3Codec, port de minimp3), OGG Vorbis (NkOGGVorbisCodec, port de stb_vorbis),
		 * FLAC (NkFLACCodec), Opus (NkOpusCodec).
		 * Toutes les sorties sont normalisées en Float32 interleaved.
		 *
		 * @note Zéro dépendance STL : utilise NkAllocator pour les buffers.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKAudio/son_hors_ligne.cpp (reconnaissance du format).
		 * @ingroup AudioCore
		 */
		class NKENTSEU_AUDIO_API NkAudioLoader {
			public:
				/**
				 * @fn DetectFormat
				 * @brief Détecte le format depuis les magic bytes
				 * @param data Début du fichier (au moins 2 octets ; 12 pour reconnaître WAV et AIFF).
				 * @param size Nombre d'octets lisibles dans data.
				 * @return NK_AudioFormat_WAV, NK_AudioFormat_MP3, NK_AudioFormat_OGG, NK_AudioFormat_Opus (page Ogg qui
				 *         commence par "OpusHead"), NK_AudioFormat_FLAC, NK_AudioFormat_Aiff,
				 *         ou NK_AudioFormat_Unknown si rien ne correspond ou si data est nul.
				 */
				static NkAudioFormat DetectFormat(const uint8 *data, usize size);

				/**
				 * @fn DetectFormatFromPath
				 * @brief Détecte depuis l'extension du chemin (ASCII uniquement)
				 * @param path Chemin du fichier ; seule la dernière extension compte, sans tenir compte de la casse.
				 * @return NK_AudioFormat_WAV (wav, wave), NK_AudioFormat_MP3, NK_AudioFormat_OGG (ogg, oga),
				 *         NK_AudioFormat_FLAC, NK_AudioFormat_Opus, NK_AudioFormat_Aiff (aif, aiff), sinon
				 *         NK_AudioFormat_Unknown.
				 */
				static NkAudioFormat DetectFormatFromPath(const char *path);

				/**
				 * @fn Load
				 * @brief Charge un fichier audio depuis le disque
				 *
				 * @param path      Chemin vers le fichier (ASCII/UTF-8)
				 * @param allocator Allocateur pour les données PCM (nullptr = global)
				 * @return          Sample valide ou IsValid() == false si échec
				 */
				static NkAudioSample Load(const char *path, memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn LoadFromMemory
				 * @brief Décode depuis un buffer mémoire déjà chargé
				 *
				 * @param data      Données brutes du fichier (non-PCM)
				 * @param size      Taille des données
				 * @param format    Format (NK_AudioFormat_Unknown = auto-détection)
				 * @param allocator Allocateur pour les données PCM
				 * @return Le sample décodé en Float32 entrelacé, ou un sample dont IsValid() vaut false
				 *         (données vides, format inconnu ou décodage raté).
				 * @note WAV, MP3, OGG, FLAC et OPUS se décodent ici ; AIFF est reconnu par DetectFormat
				 *       mais ne se décode pas ici (le flux NkAiffStream le lit).
				 */
				static NkAudioSample LoadFromMemory(const uint8 *data, usize size,
													NkAudioFormat format = NkAudioFormat::NK_AudioFormat_Unknown,
													memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn SaveWAV
				 * @brief Exporte un sample en fichier WAV sur le disque
				 *
				 * @param path   Chemin de sortie
				 * @param sample Sample à exporter (doit être IsValid())
				 * @return       true si succès
				 */
				static bool SaveWAV(const char *path, const NkAudioSample &sample);

				/**
				 * @fn Free
				 * @brief Libère les données PCM d'un sample
				 *
				 * @note Le sample garde l'allocateur qui l'a créé et Free le rend à celui-là ;
				 *       sans allocateur, la mémoire retourne à l'allocateur global. Sans effet si data est nul.
				 * @param sample Sample à vider ; data, frameCount et l'allocateur sont remis à zéro.
				 */
				static void Free(NkAudioSample &sample);

				// ── Conversions DSP ──────────────────────────────────────────

				/**
				 * @fn ConvertSampleFormat
				 * @brief Convertit vers un autre NkSampleFormat (in-place)
				 *
				 * @note Sans effet aujourd'hui : les données internes sont toujours en Float32,
				 *       la conversion se fait au chargement.
				 * @param sample Sample visé (laissé tel quel).
				 * @param target Format voulu (ignoré).
				 */
				static void ConvertSampleFormat(NkAudioSample &sample, NkSampleFormat target);

				/**
				 * @fn Resample
				 * @brief Resample (interpolation linéaire ou Sinc)
				 *
				 * @param sample           Sample à resampler
				 * @param targetSampleRate Fréquence cible
				 * @param highQuality      true demande le Sinc ; il n'est pas encore écrit et retombe sur le linéaire.
				 * @note Sans effet si le sample est invalide ou déjà à la fréquence cible.
				 */
				static void Resample(NkAudioSample &sample, int32 targetSampleRate, bool highQuality = true);

				/**
				 * @fn ConvertChannels
				 * @brief Conversion mono <-> stéréo / downmix / upmix
				 *
				 * @param sample         Sample source
				 * @param targetChannels Nombre de canaux cibles.
				 * @note Mono vers stéréo copie le canal ; stéréo vers mono fait la moyenne des deux ;
				 *       les autres cas copient les canaux communs et mettent les autres à zéro.
				 */
				static void ConvertChannels(NkAudioSample &sample, int32 targetChannels);

			private:
				// ── Loaders internes ─────────────────────────────────────────
				static NkAudioSample LoadWAV(const uint8 *data, usize size, memory::NkAllocator *alloc);
				static NkAudioSample LoadMP3(const uint8 *data, usize size, memory::NkAllocator *alloc);
				static NkAudioSample LoadOGG(const uint8 *data, usize size, memory::NkAllocator *alloc);
				static NkAudioSample LoadFLAC(const uint8 *data, usize size, memory::NkAllocator *alloc);
				static NkAudioSample LoadOPUS(const uint8 *data, usize size, memory::NkAllocator *alloc);

				/// Resampler Sinc (Kaiser-windowed)
				static void ResampleSinc(NkAudioSample &sample, int32 targetSampleRate);

				/// Resampler linéaire (rapide, acceptable pour jeux)
				static void ResampleLinear(NkAudioSample &sample, int32 targetSampleRate);
		};

	} // namespace audio
} // namespace nkentseu

// ============================================================
// AUDIO GENERATOR (SYNTHÈSE PROCÉDURALE)
// ============================================================

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkAudioGenerator
		 * @brief Générateur de signaux audio et synthèse procédurale
		 *
		 * Fournit les briques de base pour créer des sons sans fichier :
		 * oscillateurs, enveloppes, LFO, synthèse additive.
		 * Indispensable pour DAW/beatmakers AAA.
		 *
		 * @example Créer une note de piano synthétique
		 * @code
		 * NkAdsrEnvelope env;
		 * env.attackTime = 0.005f; env.decayTime = 0.1f;
		 * env.sustainLevel = 0.6f; env.releaseTime = 0.8f;
		 *
		 * NkAudioSample note = NkAudioGenerator::GenerateTone(
		 *     440.0f, 2.0f, NkWaveformType::NK_WaveformType_Sine);
		 * NkAudioGenerator::ApplyEnvelope(note, env);
		 * @endcode
		 * @note Exemple compilé : Docs/exemples/Runtime/NKAudio/son_hors_ligne.cpp (ton et accord).
		 * @ingroup AudioCore
		 */
		class NKENTSEU_AUDIO_API NkAudioGenerator {
			public:
				/**
				 * @fn GenerateTone
				 * @brief Génère un ton périodique (oscillateur)
				 *
				 * @param frequency  Fréquence fondamentale en Hz
				 * @param duration   Durée en secondes
				 * @param waveform   Forme d'onde
				 * @param sampleRate Fréquence d'échantillonnage
				 * @param amplitude  Amplitude normalisée [0, 1]
				 * @param allocator  Allocateur pour le buffer de sortie
				 * @return Un sample mono Float32 (format RAW) à libérer par NkAudioLoader::Free, ou un sample
				 *         invalide si frequency, duration ou sampleRate n'est pas positif.
				 * @note Les formes NK_WaveformType_Noise_White (graine fixe, donc le même bruit à chaque appel) et
				 * NK_WaveformType_Noise_Pink ignorent la fréquence.
				 */
				static NkAudioSample GenerateTone(float32 frequency, float32 duration,
												  NkWaveformType waveform = NkWaveformType::NK_WaveformType_Sine,
												  int32 sampleRate = AUDIO_DEFAULT_SAMPLE_RATE,
												  float32 amplitude = 0.8f, memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn GenerateNoise
				 * @brief Génère un bruit (blanc ou rose)
				 *
				 * @param duration   Durée en secondes
				 * @param type       NK_WaveformType_Noise_White ou NK_WaveformType_Noise_Pink
				 * @param sampleRate Fréquence d'échantillonnage
				 * @param amplitude  Amplitude normalisée [0, 1]
				 * @param allocator  Allocateur pour le buffer de sortie (nullptr = global).
				 * @return Un sample mono Float32 (format RAW), comme GenerateTone qu'il appelle.
				 */
				static NkAudioSample GenerateNoise(float32 duration,
												   NkWaveformType type = NkWaveformType::NK_WaveformType_Noise_White,
												   int32 sampleRate = AUDIO_DEFAULT_SAMPLE_RATE,
												   float32 amplitude = 0.8f, memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn GenerateChirp
				 * @brief Génère un chirp (sweep de fréquence logarithmique)
				 *
				 * Utile pour tests de réponse en fréquence et effets SFX.
				 *
				 * @param startFreq Fréquence de départ (Hz)
				 * @param endFreq   Fréquence de fin (Hz)
				 * @param duration  Durée (s)
				 * @param sampleRate Fréquence d'échantillonnage, en Hz.
				 * @param allocator  Allocateur pour le buffer de sortie (nullptr = global).
				 * @return Un sample mono Float32 (format RAW) d'amplitude 0.8, ou un sample invalide si
				 *         duration ou sampleRate n'est pas positif.
				 */
				static NkAudioSample GenerateChirp(float32 startFreq, float32 endFreq, float32 duration,
												   int32 sampleRate = AUDIO_DEFAULT_SAMPLE_RATE,
												   memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn GenerateChord
				 * @brief Génère un accord (synthèse additive de plusieurs fréquences)
				 *
				 * @param frequencies Tableau de fréquences (Hz)
				 * @param count       Nombre de fréquences
				 * @param duration    Durée (s)
				 * @param amplitudes  Amplitudes individuelles (nullptr = égales)
				 * @param sampleRate  Fréquence d'échantillonnage, en Hz.
				 * @param allocator   Allocateur pour le buffer de sortie (nullptr = global).
				 * @return Un sample mono Float32 (format RAW) ramené à un pic de 0.8, ou un sample invalide
				 *         si frequencies est nul, count, duration ou sampleRate n'est pas positif.
				 */
				static NkAudioSample GenerateChord(const float32 *frequencies, int32 count, float32 duration,
												   const float32 *amplitudes = nullptr,
												   int32 sampleRate = AUDIO_DEFAULT_SAMPLE_RATE,
												   memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn ApplyEnvelope
				 * @brief Applique une enveloppe ADSR à un sample
				 *
				 * @param sample   Sample à modifier (in-place)
				 * @param envelope Paramètres ADSR
				 */
				static void ApplyEnvelope(NkAudioSample &sample, const NkAdsrEnvelope &envelope);

				/**
				 * @fn ApplyLfo
				 * @brief Applique un LFO (oscillateur basse fréquence) sur le volume
				 *
				 * @param sample    Sample à moduler (in-place)
				 * @param rate      Fréquence du LFO (Hz, typiquement 0.1 - 10)
				 * @param depth     Profondeur de modulation [0, 1]
				 * @param waveform  Forme d'onde du LFO
				 */
				static void ApplyLfo(NkAudioSample &sample, float32 rate, float32 depth = 0.5f,
									 NkWaveformType waveform = NkWaveformType::NK_WaveformType_Sine);

				/**
				 * @fn GenerateKick
				 * @brief Génère un kick drum (synthèse FM basique)
				 *
				 * Kick synthétique de type beatmaker/DAW.
				 * Descente de fréquence exponentielle + click transient.
				 *
				 * @param duration    Durée totale (s)
				 * @param startFreq   Fréquence de départ (Hz, typique: 150-200)
				 * @param endFreq     Fréquence de fin (Hz, typique: 40-60)
				 * @param clickAttack Durée du transient de clic (s)
				 * @param sampleRate  Fréquence d'échantillonnage, en Hz.
				 * @param allocator   Allocateur pour le buffer de sortie (nullptr = global).
				 * @return Un sample mono Float32 (format RAW), ou un sample invalide si duration ou
				 *         sampleRate n'est pas positif.
				 */
				static NkAudioSample GenerateKick(float32 duration = 0.5f, float32 startFreq = 180.0f,
												  float32 endFreq = 40.0f, float32 clickAttack = 0.002f,
												  int32 sampleRate = AUDIO_DEFAULT_SAMPLE_RATE,
												  memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn GenerateSnare
				 * @brief Génère un snare drum (bruit + ton)
				 *
				 * @param duration   Durée (s)
				 * @param toneFreq   Fréquence du corps (Hz)
				 * @param noiseMix   Proportion de bruit [0,1]
				 * @param sampleRate Fréquence d'échantillonnage, en Hz.
				 * @param allocator  Allocateur pour le buffer de sortie (nullptr = global).
				 * @return Un sample mono Float32 (format RAW), ou un sample invalide si duration ou
				 *         sampleRate n'est pas positif.
				 */
				static NkAudioSample GenerateSnare(float32 duration = 0.2f, float32 toneFreq = 200.0f,
												   float32 noiseMix = 0.7f,
												   int32 sampleRate = AUDIO_DEFAULT_SAMPLE_RATE,
												   memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn GenerateHihat
				 * @brief Génère une hihat (charleston)
				 *
				 * @param duration   Durée (s)
				 * @param closed     true = fermée, false = ouverte
				 * @param sampleRate Fréquence d'échantillonnage, en Hz.
				 * @param allocator  Allocateur pour le buffer de sortie (nullptr = global).
				 * @return Un sample mono Float32 (format RAW), ou un sample invalide si duration ou
				 *         sampleRate n'est pas positif.
				 */
				static NkAudioSample GenerateHihat(float32 duration = 0.05f, bool closed = true,
												   int32 sampleRate = AUDIO_DEFAULT_SAMPLE_RATE,
												   memory::NkAllocator *allocator = nullptr);

			private:
				/// Évalue un oscillateur de type @p waveform à la phase @p phase
				static float32 EvaluateWaveform(NkWaveformType waveform, float32 phase, float32 pulseWidth = 0.5f);

				/// Générateur de bruit rose (filtre de Voss-McCartney)
				struct PinkNoiseState {
						float32 b[7] = {};
				};

				static float32 GeneratePinkNoiseSample(PinkNoiseState &state);
		};

	} // namespace audio
} // namespace nkentseu

// ============================================================
// AUDIO MIXER
// ============================================================

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkAudioMixer
		 * @brief Mixeur audio hors temps réel (le temps réel passe par NkAudioEngine)
		 *
		 * Opérations de composition : mix, crossfade, normalisation,
		 * fondu, concaténation. Toutes les opérations restituent un
		 * nouveau NkAudioSample alloué via l'allocateur fourni.
		 *
		 * @note Pour le mixage temps réel, utiliser NkAudioEngine.
		 *       Ce mixeur est destiné aux opérations offline (pré-mixage,
		 *       export, édition de pistes type DAW).
		 * @note Exemple compilé : Docs/exemples/Runtime/NKAudio/son_hors_ligne.cpp (Normalize, FadeOut, Concatenate).
		 * @ingroup AudioCore
		 */
		class NKENTSEU_AUDIO_API NkAudioMixer {
			public:
				/**
				 * @brief Construit un mixeur offline
				 *
				 * @param sampleRate Taux d'échantillonnage de travail
				 * @param channels   Nombre de canaux de sortie
				 * @param allocator  Allocateur pour les buffers intermédiaires
				 */
				explicit NkAudioMixer(int32 sampleRate = AUDIO_DEFAULT_SAMPLE_RATE,
									  int32 channels = AUDIO_DEFAULT_CHANNELS,
									  memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn Mix
				 * @brief Mixe plusieurs samples ensemble (sommation)
				 *
				 * @param samples   Tableau de samples sources
				 * @param count     Nombre de samples
				 * @param volumes   Volumes individuels (nullptr = 1.0 pour tous)
				 * @return          Sample résultant
				 */
				NkAudioSample Mix(const NkAudioSample *samples, int32 count, const float32 *volumes = nullptr);

				/**
				 * @fn Crossfade
				 * @brief Fondu enchaîné entre deux samples
				 *
				 * @param a            Piste de départ
				 * @param b            Piste d'arrivée
				 * @param crossfadeLen Durée du crossfade (s)
				 * @return Un sample neuf au taux et aux canaux du mixeur (fondu à puissance constante),
				 *         ou un sample invalide si a ou b l'est.
				 * @note Les sources ne sont pas rééchantillonnées. La durée du fondu doit rester plus courte
				 *       que a : au-delà, le calcul des positions déborde.
				 */
				NkAudioSample Crossfade(const NkAudioSample &a, const NkAudioSample &b, float32 crossfadeLen);

				/**
				 * @fn Concatenate
				 * @brief Concatène des samples bout à bout
				 *
				 * @param samples Tableau de samples
				 * @param count   Nombre de samples
				 * @return Un sample neuf au taux et aux canaux du mixeur ; les samples invalides sont sautés.
				 *         Sample invalide si aucune source n'est valide.
				 */
				NkAudioSample Concatenate(const NkAudioSample *samples, int32 count);

				/**
				 * @fn Normalize
				 * @brief Normalise le peak du signal à @p targetPeak
				 *
				 * @param sample     Sample à normaliser (in-place)
				 * @param targetPeak Peak cible [0, 1]
				 */
				void Normalize(NkAudioSample &sample, float32 targetPeak = 0.95f);

				/**
				 * @fn FadeIn
				 * @brief Fondu entrant (in-place)
				 * @param sample   Sample à modifier (sans effet s'il est invalide).
				 * @param duration Durée du fondu en secondes, ramenée à la longueur du sample (courbe à puissance
				 * constante).
				 */
				void FadeIn(NkAudioSample &sample, float32 duration);

				/**
				 * @fn FadeOut
				 * @brief Fondu sortant (in-place)
				 * @param sample   Sample à modifier (sans effet s'il est invalide).
				 * @param duration Durée du fondu final en secondes, ramenée à la longueur du sample (courbe à puissance
				 * constante).
				 */
				void FadeOut(NkAudioSample &sample, float32 duration);

				/**
				 * @fn ApplyGain
				 * @brief Ajuste le gain d'un sample (in-place)
				 *
				 * @param sample Sample à modifier
				 * @param gain   Gain à appliquer (1.0 = inchangé)
				 */
				void ApplyGain(NkAudioSample &sample, float32 gain);

				/**
				 * @fn Reverse
				 * @brief Reverse le sample (in-place)
				 * @param sample Sample dont l'ordre des trames est inversé (les canaux restent à leur place).
				 */
				void Reverse(NkAudioSample &sample);

				/**
				 * @fn Insert
				 * @brief Insère un sample dans un autre à une position temporelle
				 *
				 * @param target   Sample de destination (modifié)
				 * @param insert   Sample à insérer
				 * @param positionSec Position en secondes
				 * @param mix      true = mix, false = remplacement
				 */
				void Insert(NkAudioSample &target, const NkAudioSample &insert, float32 positionSec, bool mix = true);

			private:
				int32 mSampleRate;
				int32 mChannels;
				memory::NkAllocator *mAllocator;

				/// Alloue et initialise un sample vide
				NkAudioSample AllocateSample(usize frameCount) const;

				/// Garantit que sample est en Float32 / canaux cibles
				void NormalizeSample(NkAudioSample &sample) const;
		};

	} // namespace audio
} // namespace nkentseu

// ============================================================
// AUDIO ANALYZER
// ============================================================

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkAudioAnalyzer
		 * @brief Analyse audio : FFT, spectre, tempo, pitch
		 *
		 * Outils d'analyse DSP pour visualisation en temps réel
		 * (analyseur de spectre type FL Studio), détection de tempo/BPM,
		 * détection de note (pitch tracking), et métrologie (RMS, peak).
		 *
		 * @note ComputeFFT(), ComputeSpectrogram() → allocations offline
		 *       Pour temps réel, utiliser les variantes avec buffer pré-alloué.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKAudio/son_hors_ligne.cpp (crête, RMS, FFT).
		 * @ingroup AudioCore
		 */
		class NKENTSEU_AUDIO_API NkAudioAnalyzer {
			public:
				/**
				 * @fn CalculateRms
				 * @brief Volume RMS (Root Mean Square) d'un sample
				 * @param sample Sample mesuré, tous canaux confondus.
				 * @return La racine de la moyenne des carrés des échantillons, 0 si le sample est invalide.
				 */
				static float32 CalculateRms(const NkAudioSample &sample);

				/**
				 * @fn CalculatePeak
				 * @brief Peak absolu (valeur maximale de |sample|)
				 * @param sample Sample mesuré, tous canaux confondus.
				 * @return La plus grande valeur absolue, 0 si le sample est invalide.
				 */
				static float32 CalculatePeak(const NkAudioSample &sample);

				/**
				 * @fn DetectTempo
				 * @brief Détection du tempo (BPM) par autocorrélation
				 *
				 * @param sample      Sample analysé (≥ 2 secondes recommandé)
				 * @param minBpm      BPM minimum (défaut: 60)
				 * @param maxBpm      BPM maximum (défaut: 240)
				 * @return            BPM détecté, 0 si indétectable
				 */
				static float32 DetectTempo(const NkAudioSample &sample, float32 minBpm = 60.0f,
										   float32 maxBpm = 240.0f);

				/**
				 * @fn DetectPitch
				 * @brief Détection de pitch (fréquence dominante) via autocorrélation YIN
				 *
				 * @param sample   Sample analysé (plusieurs canaux : leur moyenne) ; seules les 4096 premières trames
				 * comptent
				 * @param minFreq  Fréquence minimale (Hz)
				 * @param maxFreq  Fréquence maximale (Hz)
				 * @return         Fréquence fondamentale estimée en Hz, 0 si indétectable
				 * @note Défaut mesuré (24/12/2026) : un la pur à 440 Hz (48 000 Hz) rend 475 Hz. YinPitchDetect prend
				 * le premier retard sous le seuil sans descendre jusqu'au minimum local, et son interpolation «
				 * parabolique » n'emploie pas les valeurs voisines. À corriger dans un lot à part.
				 */
				static float32 DetectPitch(const NkAudioSample &sample, float32 minFreq = 50.0f,
										   float32 maxFreq = 5000.0f);

				/**
				 * @fn ComputeFft
				 * @brief Transformée de Fourier Rapide (FFT) via Cooley-Tukey
				 *
				 * @param sample      Sample analysé (premier canal utilisé)
				 * @param fftSize     Taille FFT (doit être puissance de 2)
				 * @param windowType  0=Rectangle, 1=Hann, 2=Hamming, 3=Blackman
				 * @param allocator   Allocateur pour les résultats
				 * @return            Résultat avec magnitudes et phases
				 */
				static NkFftResult ComputeFft(const NkAudioSample &sample, int32 fftSize = AUDIO_DEFAULT_FFT_SIZE,
											  int32 windowType = 1, memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn ComputeFftRealtime
				 * @brief Calcule la FFT en place sur un buffer temps-réel (non alloué)
				 *
				 * Version temps réel : aucune allocation. Le buffer doit être
				 * pré-alloué de taille @p fftSize en Float32.
				 *
				 * @param inputReal   Buffer d'entrée (real), modifié en sortie
				 * @param outputMag   Magnitudes de sortie (fftSize/2+1 floats)
				 * @param fftSize     Taille (puissance de 2)
				 */
				static void ComputeFftRealtime(const float32 *inputReal, float32 *outputMag, int32 fftSize);

				/**
				 * @fn ComputeSpectrogram
				 * @brief Spectrogramme (STFT - Short-Time Fourier Transform)
				 *
				 * Retourne une matrice [temps][fréquence] de magnitudes.
				 * Utile pour visualisation type FL Studio.
				 *
				 * @param sample     Sample source
				 * @param windowSize Taille de la fenêtre (frames)
				 * @param hopSize    Pas entre fenêtres (frames)
				 * @param allocator  Allocateur
				 * @return Un NkFftResult par fenêtre complète (les trames de fin qui ne remplissent pas une fenêtre
				 *         sont ignorées) ; vide si le sample est invalide ou si windowSize ou hopSize n'est pas
				 * positif.
				 */
				static NkVector<NkFftResult> ComputeSpectrogram(const NkAudioSample &sample, int32 windowSize = 2048,
																int32 hopSize = 512,
																memory::NkAllocator *allocator = nullptr);

				/**
				 * @fn ComputeBandEnergies
				 * @brief Calcule les énergies par bande de fréquence (EQ bands)
				 *
				 * Retourne l'énergie normalisée [0,1] dans N bandes fréquentielles
				 * (grave, bas-médium, médium, aigu, très aigu).
				 * Idéal pour visualisation analyseur à barres en temps réel.
				 *
				 * @param magnitudes  Magnitudes FFT (sortie de ComputeFftRealtime)
				 * @param fftSize     Taille FFT
				 * @param sampleRate  Sample rate
				 * @param bands       Tableau de sortie (N bandes)
				 * @param bandCount   Nombre de bandes
				 */
				static void ComputeBandEnergies(const float32 *magnitudes, int32 fftSize, int32 sampleRate,
												float32 *bands, int32 bandCount);

			private:
				/// FFT Cooley-Tukey itérative (in-place, complex)
				static void Fft(float32 *real, float32 *imag, int32 size);

				/// Applique une fenêtre de pondération
				static void ApplyWindow(float32 *buffer, int32 size, int32 windowType);

				/// Autocorrélation normalisée (YIN)
				static float32 YinPitchDetect(const float32 *data, int32 count, int32 sampleRate, float32 minFreq,
											  float32 maxFreq);
		};

	} // namespace audio
} // namespace nkentseu

// ============================================================
// AUDIO ENGINE
// ============================================================

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkAudioEngine
		 * @brief Moteur audio AAA : singleton thread-safe
		 *
		 * Cœur du module NKAudio. Gère le pool de voix, le mixage temps
		 * réel, les effets, l'audio 3D (HRTF), et le streaming.
		 *
		 * Architecture :
		 *  ┌───────────────────────────────────────────────────┐
		 *  │  NkAudioEngine (API principale, thread-safe)        │
		 *  │  ├── VoicePool (AUDIO_MAX_VOICES voix, lock-free) │
		 *  │  ├── MasterBus (effets globaux, EQ master)        │
		 *  │  ├── NkAudioMixer (mixage Float32, SIMD)            │
		 *  │  ├── SpatialProcessor (3D/HRTF)                   │
		 *  │  └── NkIAudioBackend (WASAPI/CoreAudio/ALSA/…)      │
		 *  └───────────────────────────────────────────────────┘
		 *
		 * @note Initialize() et Shutdown() sont appelés une seule fois
		 *       depuis le thread principal. Toutes les autres méthodes
		 *       sont thread-safe via des atomics et queues lock-free.
		 *
		 * @example Usage minimal
		 * @code
		 * NkAudioEngineConfig cfg;
		 * cfg.sampleRate = 48000;
		 * NkAudioEngine::Instance().Initialize(cfg);
		 *
		 * NkAudioSample sample = NkAudioLoader::Load("kick.wav");
		 * NkAudioHandle h = NkAudioEngine::Instance().Play(sample);
		 *
		 * // Plus tard...
		 * NkAudioEngine::Instance().Stop(h);
		 * NkAudioLoader::Free(sample);
		 * NkAudioEngine::Instance().Shutdown();
		 * @endcode
		 * @ingroup AudioCore
		 */
		class NKENTSEU_AUDIO_API NkAudioEngine {
			public:
				/**
				 * @fn Instance
				 * @brief Accès au singleton
				 * @return Le moteur unique du programme (variable statique locale, créée au premier appel).
				 */
				static NkAudioEngine &Instance();

				// ── Cycle de vie ─────────────────────────────────────────────

				/**
				 * @fn Initialize
				 * @brief Initialise le moteur audio
				 *
				 * @param config Configuration complète
				 * @return true si succès (et aussi si le moteur était déjà initialisé : l'appel ne fait rien)
				 * @note Après l'ouverture du dorsal, le moteur adopte le taux et le nombre de canaux réellement
				 *       négociés par le périphérique ; il crée les bus Master, SFX, Music, Voice et UI, et un
				 *       limiteur sur le maître si config.enableMasterLimiter.
				 *
				 * @post IsInitialized() == true si succès
				 */
				bool Initialize(const NkAudioEngineConfig &config = NkAudioEngineConfig{});

				/**
				 * @fn Shutdown
				 * @brief Arrête proprement le moteur
				 *
				 * Arrête et libère le backend, puis libère toutes les voix sans fondu, le limiteur automatique
				 * du maître, les bus et le buffer de mix. Sans effet si le moteur n'est pas initialisé.
				 *
				 * @post IsInitialized() == false
				 */
				void Shutdown();

				/**
				 * @fn IsInitialized
				 * @brief Indique si Initialize a réussi et si Shutdown n'a pas encore été appelé.
				 * @return true si le moteur est prêt à jouer.
				 */
				bool IsInitialized() const;

				// ── Lecture ──────────────────────────────────────────────────

				/**
				 * @fn Play
				 * @brief Démarre la lecture d'un sample
				 *
				 * @param sample  Sample source (doit rester valide pendant la lecture)
				 * @param params  Paramètres de lecture
				 * @return        Handle de contrôle ; invalide si le moteur n'est pas initialisé, si le sample
				 *                est invalide, ou si toutes les voix sont prises par des voix de priorité plus haute
				 * @note Pool plein : la voix de plus basse priorité (au plus celle demandée) est volée.
				 *       Un nom de bus inconnu laisse la voix sans bus : aucun volume de bus ne s'applique,
				 *       pas même celui de Master.
				 */
				NkAudioHandle Play(const NkAudioSample &sample, const NkVoiceParams &params = NkVoiceParams{});

				/**
				 * @typedef ProceduralCallback
				 * @brief Lecture avec callback procédural (synthèse temps réel)
				 *
				 * Le callback est appelé depuis le thread audio pour remplir
				 * les buffers à la demande. Idéal pour synthétiseur logiciel.
				 *
				 * @param callback Fonction de génération audio
				 * @param params   Paramètres de la voix
				 *
				 * @note TEMPS RÉEL : callback ne doit pas allouer/locker
				 */
				using ProceduralCallback = NkFunction<void(float32 *buffer, int32 frames, int32 channels)>;
				/**
				 * @fn PlayProcedural
				 * @brief Démarre une voix dont le son est produit par un rappel (synthèse temps réel).
				 * @param callback Rappel appelé depuis le fil audio pour remplir chaque bloc ; il ne doit ni allouer ni
				 * verrouiller.
				 * @param params   Paramètres de la voix ; seuls volume, pitch, pan, priority, bus et source3d sont lus.
				 * @return Handle de la voix, invalide si le moteur n'est pas initialisé, si callback est vide ou si
				 * aucune voix n'est libre.
				 */
				NkAudioHandle PlayProcedural(ProceduralCallback callback,
											 const NkVoiceParams &params = NkVoiceParams{});

				// ── Contrôle voix ────────────────────────────────────────────

				/**
				 * @fn Stop
				 * @brief Arrête une voix, tout de suite ou par un fondu.
				 * @param handle      Voix visée (sans effet si elle n'existe plus).
				 * @param fadeOutTime Durée du fondu en secondes ; 0 arrête net. La voix se libère à la fin du fondu.
				 */
				void Stop(NkAudioHandle handle, float32 fadeOutTime = 0.0f);
				/**
				 * @fn Pause
				 * @brief Met en pause une voix qui joue.
				 * @param handle Voix visée (sans effet si elle ne joue pas).
				 */
				void Pause(NkAudioHandle handle);
				/**
				 * @fn Resume
				 * @brief Reprend une voix en pause.
				 * @param handle Voix visée (sans effet si elle n'est pas en pause).
				 */
				void Resume(NkAudioHandle handle);

				/**
				 * @fn IsPlaying
				 * @brief Indique si une voix joue.
				 * @param handle Voix visée.
				 * @return true si la voix existe et joue (false en pause ou une fois libérée).
				 */
				bool IsPlaying(NkAudioHandle handle) const;
				/**
				 * @fn IsPaused
				 * @brief Indique si une voix est en pause.
				 * @param handle Voix visée.
				 * @return true si la voix existe et est en pause.
				 */
				bool IsPaused(NkAudioHandle handle) const;
				/**
				 * @fn IsLooping
				 * @brief Indique si une voix boucle.
				 * @param handle Voix visée.
				 * @return true si la voix existe et boucle.
				 */
				bool IsLooping(NkAudioHandle handle) const;

				/**
				 * @fn SetVolume
				 * @brief Change le volume d'une voix.
				 * @param handle Voix visée (sans effet si elle n'existe plus).
				 * @param volume Gain linéaire (1.0 = inchangé), sans bornage.
				 */
				void SetVolume(NkAudioHandle handle, float32 volume);
				/**
				 * @fn SetPitch
				 * @brief Change la hauteur (vitesse de lecture) d'une voix.
				 * @param handle Voix visée (sans effet si elle n'existe plus).
				 * @param pitch  Multiplicateur de vitesse (1.0 = d'origine, 2.0 = une octave plus haut).
				 */
				void SetPitch(NkAudioHandle handle, float32 pitch);
				/**
				 * @fn SetPan
				 * @brief Change le panoramique d'une voix.
				 * @param handle Voix visée (sans effet si elle n'existe plus).
				 * @param pan    Position de -1 (gauche) à 1 (droite), bornée à cet intervalle.
				 */
				void SetPan(NkAudioHandle handle, float32 pan);
				/**
				 * @fn SetLooping
				 * @brief Active ou coupe la boucle d'une voix.
				 * @param handle  Voix visée (sans effet si elle n'existe plus).
				 * @param looping true : la voix reprend au point de boucle à la fin.
				 */
				void SetLooping(NkAudioHandle handle, bool looping);

				/**
				 * @fn GetVolume
				 * @brief Volume courant d'une voix.
				 * @param handle Voix visée.
				 * @return Le gain linéaire, 0 si la voix n'existe plus.
				 */
				float32 GetVolume(NkAudioHandle handle) const;
				/**
				 * @fn GetPitch
				 * @brief Hauteur courante d'une voix.
				 * @param handle Voix visée.
				 * @return Le multiplicateur de vitesse, 0 si la voix n'existe plus.
				 */
				float32 GetPitch(NkAudioHandle handle) const;
				/**
				 * @fn GetPan
				 * @brief Panoramique courant d'une voix.
				 * @param handle Voix visée.
				 * @return La position de -1 à 1, 0 si la voix n'existe plus.
				 */
				float32 GetPan(NkAudioHandle handle) const;

				/**
				 * @fn GetPlaybackPosition
				 * @brief Obtient / définit la position de lecture en secondes
				 * @param handle Voix visée.
				 * @return La position en secondes au taux du sample, 0 si la voix n'existe plus ou est procédurale.
				 */
				float32 GetPlaybackPosition(NkAudioHandle handle) const;
				/**
				 * @fn SetPlaybackPosition
				 * @brief Déplace la tête de lecture d'une voix.
				 * @param handle  Voix visée (sans effet si elle n'existe plus ou est procédurale).
				 * @param seconds Nouvelle position, en secondes depuis le début du sample.
				 */
				void SetPlaybackPosition(NkAudioHandle handle, float32 seconds);

				// ── Audio 3D ─────────────────────────────────────────────────

				/**
				 * @fn SetSourcePosition
				 * @brief Place une source dans l'espace.
				 * @param handle Voix visée (sans effet si elle n'existe plus).
				 * @param x      Coordonnée x, dans le même repère que la position de l'auditeur.
				 * @param y      Coordonnée y.
				 * @param z      Coordonnée z.
				 * @note Ne compte que si la source est positionnelle (SetSourcePositional).
				 */
				void SetSourcePosition(NkAudioHandle handle, float32 x, float32 y, float32 z);
				/**
				 * @fn SetSourceVelocity
				 * @brief Donne la vitesse d'une source, lue pour l'effet Doppler.
				 * @param handle Voix visée (sans effet si elle n'existe plus).
				 * @param x      Composante x de la vitesse, en unités par seconde.
				 * @param y      Composante y.
				 * @param z      Composante z.
				 */
				void SetSourceVelocity(NkAudioHandle handle, float32 x, float32 y, float32 z);
				/**
				 * @fn SetSourceDirection
				 * @brief Enregistre la direction de visée d'une source.
				 * @param handle Voix visée (sans effet si elle n'existe plus).
				 * @param x      Composante x de la direction.
				 * @param y      Composante y.
				 * @param z      Composante z.
				 * @note Stockée seulement : le mixeur ne l'utilise pas encore (aucun cône de directivité).
				 */
				void SetSourceDirection(NkAudioHandle handle, float32 x, float32 y, float32 z);
				/**
				 * @fn SetSourcePositional
				 * @brief Passe une voix en mode 3D ou la remet en 2D.
				 * @param handle     Voix visée (sans effet si elle n'existe plus).
				 * @param positional true : distance, Doppler et HRTF s'appliquent ; false : seul le panoramique compte.
				 */
				void SetSourcePositional(NkAudioHandle handle, bool positional);
				/**
				 * @fn SetSourceMinDistance
				 * @brief Distance en deçà de laquelle la source n'est pas atténuée.
				 * @param handle Voix visée (sans effet si elle n'existe plus).
				 * @param dist   Distance minimale, dans l'unité de la scène.
				 */
				void SetSourceMinDistance(NkAudioHandle handle, float32 dist);
				/**
				 * @fn SetSourceMaxDistance
				 * @brief Distance maximale du modèle d'atténuation.
				 * @param handle Voix visée (sans effet si elle n'existe plus).
				 * @param dist   Distance maximale, dans l'unité de la scène.
				 * @note NK_AttenuationModel_Inverse : la source se tait au-delà ; NK_AttenuationModel_Linear :
				 *       l'atténuation décroît entre la distance minimale et celle-ci ; NK_AttenuationModel_Exponential
				 *       ne la lit pas.
				 */
				void SetSourceMaxDistance(NkAudioHandle handle, float32 dist);

				/**
				 * @fn SetSourceOcclusion
				 * @brief Occlusion [0..1] (0 = aucun obstacle, 1 = totalement occlus).
				 * Atténue volume + lowpass filter sur frequences hautes.
				 * L'application fait le raycast pour calculer cette valeur.
				 * @param handle    Voix visée (sans effet si elle n'existe plus).
				 * @param occlusion Valeur bornée à [0, 1] ; à 1, le volume perd 70 % et la coupure passe à 10 % de
				 * Nyquist.
				 */
				void SetSourceOcclusion(NkAudioHandle handle, float32 occlusion);

				/**
				 * @fn SetSourceAirAbsorption
				 * @brief Active/désactive l'air absorption (lowpass selon distance).
				 * Simule l'attenuation des hautes frequences par l'atmosphere.
				 * @param handle  Voix visée (sans effet si elle n'existe plus).
				 * @param enabled true : au-delà de 10 unités, la coupure descend jusqu'à 30 % de Nyquist.
				 */
				void SetSourceAirAbsorption(NkAudioHandle handle, bool enabled);

				/**
				 * @fn SetSourceHRTF
				 * @brief Active/desactive le HRTF sur cette voix. Necessite un dataset
				 * charge via LoadHrtfDataset(). Recommande casque audio / VR.
				 * @param handle  Voix visée (sans effet si elle n'existe plus).
				 * @param enabled true : la voix est convoluée par les HRIR si elle est positionnelle,
				 *                qu'un jeu HRTF est chargé et que la sortie a au moins deux canaux.
				 */
				void SetSourceHRTF(NkAudioHandle handle, bool enabled);

				// ── HRTF dataset (spatialisation 3D AAA) ──────────────────────

				/**
				 * @fn LoadHrtfDataset
				 * @brief Charge un dataset HRTF depuis un fichier .nkhrtf.
				 *
				 * Une fois charge, les voix avec source3d.useHrtf=true seront
				 * spatialisees par convolution avec les HRIR du dataset.
				 *
				 * @param path Chemin du fichier .nkhrtf
				 * @return true si chargement reussi.
				 */
				bool LoadHrtfDataset(const char *path);

				/**
				 * @fn GenerateSyntheticHrtf
				 * @brief Genere un dataset HRTF synthetique (modele spherique).
				 *
				 * Aucun fichier requis. Donne une spatialisation 3D fonctionnelle
				 * via ITD/ILD/head shadow approximatifs. Moins precis qu'un
				 * dataset mesure (MIT KEMAR) mais immediat et sans dependance.
				 *
				 * @param irLength    Longueur HRIR (default 128 samples)
				 * @param nAzimuths   Resolution azimut (default 36 = pas 10°)
				 * @param nElevations Resolution elevation (default 9)
				 * @return true si genere avec succes.
				 */
				bool GenerateSyntheticHrtf(int32 irLength = 128, int32 nAzimuths = 36, int32 nElevations = 9);

				/**
				 * @fn UnloadHrtfDataset
				 * @brief Decharge le dataset HRTF courant.
				 */
				void UnloadHrtfDataset();

				/**
				 * @fn IsHrtfLoaded
				 * @brief true si un dataset HRTF est charge.
				 * @return true si un jeu HRTF (chargé ou synthétique) est en mémoire.
				 */
				bool IsHrtfLoaded() const;

				/**
				 * @fn SetListenerPosition
				 * @brief Place l'auditeur dans l'espace.
				 * @param x Coordonnée x, dans le même repère que les sources.
				 * @param y Coordonnée y.
				 * @param z Coordonnée z.
				 */
				void SetListenerPosition(float32 x, float32 y, float32 z);
				/**
				 * @fn SetListenerVelocity
				 * @brief Donne la vitesse de l'auditeur, lue pour l'effet Doppler.
				 * @param x Composante x de la vitesse, en unités par seconde.
				 * @param y Composante y.
				 * @param z Composante z.
				 */
				void SetListenerVelocity(float32 x, float32 y, float32 z);
				/**
				 * @fn SetListenerOrientation
				 * @brief Oriente l'auditeur ; la droite se déduit du produit vectoriel avant × haut.
				 * @param fwdX Composante x du vecteur avant (par défaut 0, 0, -1).
				 * @param fwdY Composante y du vecteur avant.
				 * @param fwdZ Composante z du vecteur avant.
				 * @param upX  Composante x du vecteur haut (par défaut 0, 1, 0).
				 * @param upY  Composante y du vecteur haut.
				 * @param upZ  Composante z du vecteur haut.
				 */
				void SetListenerOrientation(float32 fwdX, float32 fwdY, float32 fwdZ, float32 upX, float32 upY,
											float32 upZ);

				// ── Effets sur voix ──────────────────────────────────────────

				/**
				 * @fn AddEffect
				 * @brief Ajoute un effet à la chaîne d'une voix
				 *
				 * @param handle Handle de la voix
				 * @param effect Pointeur vers l'effet (ownership = appelant)
				 * @return true si ajout réussi (chaîne non pleine)
				 */
				bool AddEffect(NkAudioHandle handle, NkIAudioEffect *effect);
				/**
				 * @fn RemoveEffect
				 * @brief Retire un effet de la chaîne d'une voix.
				 * @param handle Voix visée (sans effet si elle n'existe plus).
				 * @param effect Effet à retirer ; l'appel attend la fin du bloc audio en cours, l'appelant peut
				 *               donc détruire l'effet dès le retour.
				 */
				void RemoveEffect(NkAudioHandle handle, NkIAudioEffect *effect);
				/**
				 * @fn ClearEffects
				 * @brief Vide la chaîne d'effets d'une voix.
				 * @param handle Voix visée (sans effet si elle n'existe plus) ; l'appel attend la fin du bloc audio en
				 * cours.
				 */
				void ClearEffects(NkAudioHandle handle);

				// ── Bus Master ───────────────────────────────────────────────

				/**
				 * @fn AddMasterEffect
				 * @brief Ajoute un effet appliqué au mix final.
				 * @param effect Effet à ajouter (l'appelant le garde et le détruit).
				 * @return true si ajouté, false si la chaîne du maître est pleine (AUDIO_MAX_MASTER_EFFECTS).
				 * @note Le limiteur automatique créé par Initialize occupe déjà une place.
				 */
				bool AddMasterEffect(NkIAudioEffect *effect);
				/**
				 * @fn RemoveMasterEffect
				 * @brief Retire un effet de la chaîne du maître.
				 * @param effect Effet à retirer ; l'appel attend la fin du bloc audio en cours, l'appelant peut
				 *               donc détruire l'effet dès le retour.
				 */
				void RemoveMasterEffect(NkIAudioEffect *effect);
				/**
				 * @fn ClearMasterEffects
				 * @brief Vide la chaîne du maître, limiteur automatique compris ; attend la fin du bloc audio en cours.
				 */
				void ClearMasterEffects();

				// ── Audio Buses hierarchiques (Master -> SFX/Music/Voice/UI) ─

				/**
				 * @fn GetMasterBus
				 * @brief Retourne le bus Master (root de la hierarchie).
				 *
				 * Le bus Master est cree automatiquement a Initialize() avec ses
				 * 4 sous-buses standard : SFX (default), Music, Voice, UI.
				 *
				 * Volume effectif d'une voix = voix.volume * bus.volume *
				 *                              bus.parent.volume * ... * Master.volume.
				 *
				 * @return Bus Master ou nullptr si engine non initialise.
				 */
				NkAudioBus *GetMasterBus();

				/**
				 * @fn GetBus
				 * @brief Cherche un bus par nom, parmi tous les bus du moteur.
				 *
				 * Noms standards crees au Initialize : "Master", "SFX", "Music",
				 * "Voice", "UI".
				 *
				 * @param name Nom du bus
				 * @return Pointeur ou nullptr si introuvable.
				 */
				NkAudioBus *GetBus(const char *name);

				/**
				 * @fn GetOrCreateBus
				 * @brief Cree un nouveau bus, attache au parent (ou Master si null).
				 *        Si un bus du meme nom existe deja, le retourne.
				 *
				 * @param name   Nom du nouveau bus
				 * @param parent Bus parent (nullptr = Master)
				 * @return Bus cree (ou existant) ; nullptr si name est nul ou si les 32 bus sont déjà pris.
				 */
				NkAudioBus *GetOrCreateBus(const char *name, NkAudioBus *parent = nullptr);

				// ── Crossfade musique ────────────────────────────────────────

				/**
				 * @fn PlayMusicCrossfade
				 * @brief Joue une nouvelle musique avec crossfade automatique :
				 *        fade out de la musique courante + fade in de la nouvelle.
				 *
				 * Toutes les voix actuellement sur le bus "Music" sont fade-out
				 * sur fadeTime secondes, puis la nouvelle musique demarre en
				 * fade-in sur fadeTime secondes (routee sur le bus "Music").
				 *
				 * @param newMusic   Sample de la nouvelle musique
				 * @param fadeTime   Duree du crossfade en secondes (defaut 2.0s)
				 * @param params     Parametres additionnels (volume, loop, etc.)
				 * @return Handle de la nouvelle musique (invalide si echec)
				 *
				 * @example
				 * @code
				 * NkAudioSample battleMusic = NkAudioLoader::Load("battle.ogg");
				 * engine.PlayMusicCrossfade(battleMusic, 2.0f);
				 * @endcode
				 */
				NkAudioHandle PlayMusicCrossfade(const NkAudioSample &newMusic, float32 fadeTime = 2.0f,
												 const NkVoiceParams &params = NkVoiceParams{});

				// ── Contrôles globaux ────────────────────────────────────────

				/**
				 * @fn SetMasterVolume
				 * @brief Règle le volume général, appliqué au mix final.
				 * @param volume Gain linéaire, borné à [0, 4].
				 */
				void SetMasterVolume(float32 volume);
				/**
				 * @fn GetMasterVolume
				 * @brief Volume général courant.
				 * @return Le gain linéaire, entre 0 et 4.
				 */
				float32 GetMasterVolume() const;

				/**
				 * @fn StopAll
				 * @brief Arrête net toutes les voix (sans fondu).
				 */
				void StopAll();
				/**
				 * @fn PauseAll
				 * @brief Met en pause toutes les voix qui jouent.
				 */
				void PauseAll();
				/**
				 * @fn ResumeAll
				 * @brief Reprend toutes les voix en pause, y compris celles que l'application avait mises en pause
				 * elle-même.
				 */
				void ResumeAll();

				/**
				 * @fn SuspendOutput
				 * @brief Suspend le flux de sortie du périphérique, sans toucher aux voix.
				 * @note (06/12/2026) SUSPEND LA SORTIE : le flux du peripherique (AAudio, OpenSL ES,
				 * WASAPI...) s'arrete ; les voix gardent leur etat et leur position, ResumeOutput les fait repartir ou
				 * elles etaient. Pour un jeu passe en arriere-plan, un telephone en veille, un appel (Rodolf : « quand
				 * je mets le telephone en veille j'entends toujours le son »). Un volume nul ou PauseAll laissaient le
				 * flux tourner (le systeme le voit actif, la batterie aussi), et ResumeAll relance aussi les voix que
				 * l'application avait mises en pause elle-meme. Sans effet si le moteur n'est pas demarre ; idempotent.
				 */
				void SuspendOutput();
				/**
				 * @fn ResumeOutput
				 * @brief Relance le flux de sortie suspendu par SuspendOutput ; les voix repartent où elles étaient.
				 * @note Sans effet si le moteur n'est pas initialisé ou si la sortie n'est pas suspendue.
				 */
				void ResumeOutput();
				/**
				 * @fn IsOutputSuspended
				 * @brief Indique si la sortie est suspendue par SuspendOutput.
				 * @return true entre SuspendOutput et ResumeOutput (Shutdown remet à false).
				 */
				bool IsOutputSuspended() const;

				/**
				 * @fn RenderToBuffer
				 * @brief Rend `frameCount` frames du mix dans `outputBuffer`.
				 *
				 * Utile pour les tests offline (capture vers WAV), backend custom,
				 * benchmarks. Le buffer doit etre alloue par le caller : taille
				 * minimum = frameCount * channels * sizeof(float32).
				 *
				 * Ne demarre PAS le thread audio. Appel synchrone.
				 *
				 * @param outputBuffer Buffer float32 interleaved
				 * @param frameCount   Nombre de frames a produire
				 * @param channels     Canaux output (typique 2 = stereo)
				 */
				void RenderToBuffer(float32 *outputBuffer, int32 frameCount, int32 channels = 2);

				// ── Informations ─────────────────────────────────────────────

				/**
				 * @fn GetBackendType
				 * @brief Type de dorsal demandé dans la configuration.
				 * @return La valeur de config.backend passée à Initialize (NK_AudioBackendType_Auto reste tel quel ;
				 * GetBackendName dit le choix réel).
				 */
				NkAudioBackendType GetBackendType() const;
				/**
				 * @fn GetBackendName
				 * @brief Nom du dorsal réellement ouvert.
				 * @return Le nom donné par le dorsal (par exemple "WASAPI"), ou "None" sans dorsal.
				 */
				const char *GetBackendName() const;
				/**
				 * @fn GetSampleRate
				 * @brief Taux d'échantillonnage du mix.
				 * @return Le taux en Hz ; après Initialize, celui que le périphérique a réellement négocié.
				 */
				int32 GetSampleRate() const;
				/**
				 * @fn GetChannels
				 * @brief Nombre de canaux du mix.
				 * @return Le nombre de canaux ; après Initialize, celui que le périphérique a réellement négocié.
				 */
				int32 GetChannels() const;
				/**
				 * @fn GetBufferSize
				 * @brief Taille de bloc de la configuration.
				 * @return La taille demandée dans config.bufferSize, en trames (le dorsal peut en utiliser une autre).
				 */
				int32 GetBufferSize() const;
				/**
				 * @fn GetLatencyMs
				 * @brief Latence estimée du dorsal.
				 * @return La latence en millisecondes donnée par le dorsal, 0 sans dorsal.
				 */
				float32 GetLatencyMs() const;
				/**
				 * @fn GetActiveVoices
				 * @brief Nombre de voix occupées.
				 * @return Le compteur de voix prises dans le pool (remis à 0 par Shutdown).
				 */
				int32 GetActiveVoices() const;
				/**
				 * @fn GetMaxVoices
				 * @brief Taille du pool de voix.
				 * @return config.maxVoices, ramené à AUDIO_MAX_VOICES au plus.
				 */
				int32 GetMaxVoices() const;

			private:
				NkAudioEngine();
				~NkAudioEngine();

				NkAudioEngine(const NkAudioEngine &) = delete;
				NkAudioEngine &operator=(const NkAudioEngine &) = delete;

				// Implémentation cachée (PIMPL : compilation rapide)
				struct Impl;
				Impl *mImpl = nullptr;
		};

	} // namespace audio
} // namespace nkentseu

// ============================================================
// BACKEND FACTORY
// ============================================================

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkAudioBackendFactory
		 * @brief Factory pour créer et enregistrer des backends audio
		 *
		 * Permet d'ajouter des backends custom (plugin audio, hardware
		 * propriétaire) sans modifier le moteur principal.
		 *
		 * @example Enregistrer un backend custom
		 * @code
		 * NkAudioBackendFactory::Register("MyHardware", []() -> NkIAudioBackend* {
		 *     return nkentseu::memory::NkGetDefaultAllocator().New<MyHardwareBackend>();
		 * });
		 * @endcode
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API NkAudioBackendFactory {
			public:
				/**
				 * @typedef CreatorFunc
				 * @brief Fonction qui fabrique un dorsal neuf, alloué par NkGetDefaultAllocator().New.
				 */
				using CreatorFunc = NkFunction<NkIAudioBackend *()>;

				/**
				 * @fn Register
				 * @brief Enregistre un backend sous un nom
				 * @param name    Nom d'enregistrement, non nul (63 caractères gardés au plus).
				 * @param creator Fabrique appelée par Create.
				 * @note Le registre tient 32 entrées ; au-delà, l'appel est ignoré. Un nom déjà pris ajoute une
				 *       seconde entrée que Create ne trouvera pas (la première l'emporte).
				 */
				static void Register(const char *name, CreatorFunc creator);

				/**
				 * @fn Create
				 * @brief Crée un backend par nom (nullptr si non trouvé)
				 * @param name Nom exact, sensible à la casse (par exemple "WASAPI", "Null").
				 * @return Le dorsal neuf, à détruire par NkGetDefaultAllocator().Delete, ou nullptr si le nom est
				 * inconnu.
				 */
				static NkIAudioBackend *Create(const char *name);

				/**
				 * @fn CreateDefault
				 * @brief Crée le backend par défaut selon la plateforme
				 * @return Le même résultat que CreateByType(NkAudioBackendType::NK_AudioBackendType_Auto).
				 */
				static NkIAudioBackend *CreateDefault();

				/**
				 * @fn CreateByType
				 * @brief Crée un backend par type enum
				 * @param type Type voulu ; NK_AudioBackendType_Auto choisit WASAPI (Windows), CoreAudio (macOS, iOS),
				 * AAudio puis OpenSLES (Android), OHAudio (HarmonyOS), ALSA (Linux), WebAudio (navigateur).
				 * @return Le dorsal neuf, à détruire par NkGetDefaultAllocator().Delete ; s'il n'est pas enregistré,
				 *         le dorsal muet "Null" à sa place.
				 */
				static NkIAudioBackend *CreateByType(NkAudioBackendType type);
		};

	} // namespace audio
} // namespace nkentseu

// ============================================================
// MACROS UTILITAIRES
// ============================================================

/**
 * @brief Enregistre un backend audio custom au démarrage
 *
 * @param BackendClass Classe du backend
 * @param Name         Nom d'enregistrement (const char*)
 */
#define NK_REGISTER_AUDIO_BACKEND(BackendClass, Name)                                                                  \
	namespace {                                                                                                        \
		struct BackendClass##_AutoRegister {                                                                           \
				BackendClass##_AutoRegister() {                                                                        \
					nkentseu::audio::NkAudioBackendFactory::Register(                                                  \
						Name, []() -> nkentseu::audio::NkIAudioBackend * {                                             \
							return nkentseu::memory::NkGetDefaultAllocator().New<BackendClass>();                      \
						});                                                                                            \
				}                                                                                                      \
		};                                                                                                             \
		static BackendClass##_AutoRegister g_##BackendClass##_Registrar;                                               \
	}

#endif // NKENTSEU_NKAUDIO_SRC_NKAUDIO_NKAUDIO_H
