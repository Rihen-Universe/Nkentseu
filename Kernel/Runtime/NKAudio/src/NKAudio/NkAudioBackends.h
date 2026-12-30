/**
 * @file NkAudioBackends.h
 * @brief Backends audio natifs (WASAPI, CoreAudio, ALSA, Null)
 *        Stubs complets prêts à connecter aux API système
 *        VERSION: 2.0.0
 *        NOTES: Chaque backend est enregistré automatiquement via NK_REGISTER_AUDIO_BACKEND
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NKENTSEU_NKAUDIO_SRC_NKAUDIO_NKAUDIOBACKENDS_H
#define NKENTSEU_NKAUDIO_SRC_NKAUDIO_NKAUDIOBACKENDS_H

#include "NkAudio.h"
#include "NKCore/NkPlatform.h"

namespace nkentseu {
	namespace audio {

		/**
		 * @fn EnsureBackendsRegistered
		 * @brief Enregistre les backends natifs dans NkAudioBackendFactory.
		 * Appele EXPLICITEMENT par NkAudioEngine::Initialize() pour garantir
		 * que les backends sont disponibles meme quand NKAudio est en lib
		 * statique (le linker peut stripper les static initializers).
		 * Idempotent : appels multiples sont no-op.
		 */
		NKENTSEU_AUDIO_API void EnsureBackendsRegistered();

		// ====================================================================
		// NULL BACKEND (Test, no output : toutes plateformes)
		// ====================================================================

		/**
		 * @class NkNullAudioBackend
		 * @brief Backend silencieux pour tests et serveurs sans sortie audio
		 *
		 * Génère des "ticks" périodiques simulant le timing hardware
		 * via un thread C (POSIX/WinAPI). Idéal pour tests unitaires
		 * du moteur audio sans matériel.
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API NkNullAudioBackend : public NkIAudioBackend {
			public:
				/// @brief Construit le dorsal muet ; rien ne tourne avant Initialize.
				NkNullAudioBackend();
				/// @brief Arrête le dorsal muet s'il tourne encore (Shutdown).
				~NkNullAudioBackend() override;

				/// @brief Initialise le backend avec la configuration donnée (dorsal muet).
				/// @copydetails NkIAudioBackend::Initialize
				bool Initialize(int32 sampleRate, int32 channels, int32 bufferSize) override;
				/// @brief Libère toutes les ressources du backend (dorsal muet).
				/// @copydetails NkIAudioBackend::Shutdown
				void Shutdown() override;
				/// @brief Enregistre le callback de remplissage du buffer (dorsal muet).
				/// @copydetails NkIAudioBackend::SetCallback
				void SetCallback(AudioCallback callback) override;
				/// @brief Démarre le thread audio / streaming (dorsal muet).
				/// @copydetails NkIAudioBackend::Start
				void Start() override;
				/// @brief Arrête le thread audio (dorsal muet).
				/// @copydetails NkIAudioBackend::Stop
				void Stop() override;
				/// @brief Suspend le flux audio (garde les ressources) (dorsal muet).
				/// @copydetails NkIAudioBackend::Pause
				void Pause() override;
				/// @brief Reprend après une pause (dorsal muet).
				/// @copydetails NkIAudioBackend::Resume
				void Resume() override;

				/// @brief Taux d'échantillonnage réellement utilisé par le dorsal (dorsal muet).
				/// @copydetails NkIAudioBackend::GetSampleRate
				int32 GetSampleRate() const override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux réellement utilisés par le dorsal (dorsal muet).
				/// @copydetails NkIAudioBackend::GetChannels
				int32 GetChannels() const override {
					return mChannels;
				}

				/// @brief Taille de bloc réellement utilisée par le dorsal (dorsal muet).
				/// @copydetails NkIAudioBackend::GetBufferSize
				int32 GetBufferSize() const override {
					return mBufferSize;
				}

				/// @brief Latence totale estimée en millisecondes (dorsal muet).
				/// @copydetails NkIAudioBackend::GetLatencyMs
				float32 GetLatencyMs() const override {
					return (float32)mBufferSize / (float32)mSampleRate * 1000.0f;
				}

				/// @brief Indique si le dorsal joue (entre Start et Stop) (dorsal muet).
				/// @copydetails NkIAudioBackend::IsRunning
				bool IsRunning() const override {
					return mRunning;
				}

				/// @brief Nom lisible du backend (ex: "WASAPI", "CoreAudio") (dorsal muet).
				/// @copydetails NkIAudioBackend::GetName
				const char *GetName() const override {
					return "Null";
				}

			private:
				int32 mSampleRate = 48000;
				int32 mChannels = 2;
				int32 mBufferSize = 256;
				bool mRunning = false;
				bool mPaused = false;
				AudioCallback mCallback;
				float32 *mBuffer = nullptr;

				// Thread de tick simulé
				struct ThreadHandle;
				ThreadHandle *mThread = nullptr;

				static void ThreadFunc(void *userData);
		};

		// ====================================================================
		// WASAPI BACKEND (Windows Vista+)
		// ====================================================================

#if defined(NKENTSEU_PLATFORM_WINDOWS)

		/**
		 * @class NkWasapiAudioBackend
		 * @brief Backend WASAPI (Windows Audio Session API)
		 *
		 * Mode exclusif ou partagé. Mode exclusif = latence minimale (~5ms).
		 * Mode partagé = latence variable (~20-50ms) mais compatible.
		 *
		 * Connexion réelle :
		 *   #include <mmdeviceapi.h>
		 *   #include <audioclient.h>
		 *   CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API NkWasapiAudioBackend : public NkIAudioBackend {
			public:
				/// @brief Construit le dorsal WASAPI et alloue son état interne ; aucun périphérique n'est ouvert avant Initialize.
				NkWasapiAudioBackend();
				/// @brief Arrête le dorsal WASAPI s'il tourne encore (Shutdown), puis libère son état interne.
				~NkWasapiAudioBackend() override;

				/// @brief Initialise le backend avec la configuration donnée (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::Initialize
				bool Initialize(int32 sampleRate, int32 channels, int32 bufferSize) override;
				/// @brief Libère toutes les ressources du backend (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::Shutdown
				void Shutdown() override;
				/// @brief Enregistre le callback de remplissage du buffer (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::SetCallback
				void SetCallback(AudioCallback callback) override;
				/// @brief Démarre le thread audio / streaming (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::Start
				void Start() override;
				/// @brief Arrête le thread audio (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::Stop
				void Stop() override;
				/// @brief Suspend le flux audio (garde les ressources) (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::Pause
				void Pause() override;
				/// @brief Reprend après une pause (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::Resume
				void Resume() override;

				/// @brief Taux d'échantillonnage réellement utilisé par le dorsal (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::GetSampleRate
				int32 GetSampleRate() const override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux réellement utilisés par le dorsal (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::GetChannels
				int32 GetChannels() const override {
					return mChannels;
				}

				/// @brief Taille de bloc réellement utilisée par le dorsal (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::GetBufferSize
				int32 GetBufferSize() const override {
					return mBufferSize;
				}

				/// @brief Latence totale estimée en millisecondes (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::GetLatencyMs
				float32 GetLatencyMs() const override {
					return mLatencyMs;
				}

				/// @brief Indique si le dorsal joue (entre Start et Stop) (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::IsRunning
				bool IsRunning() const override {
					return mRunning;
				}

				/// @brief Nom lisible du backend (ex: "WASAPI", "CoreAudio") (dorsal WASAPI).
				/// @copydetails NkIAudioBackend::GetName
				const char *GetName() const override {
					return "WASAPI";
				}

				// ── Accesseurs pour le thread audio (WasapiThreadProc) ─────────
				// Le thread est un std::function defini dans le .cpp ; il a besoin
				// d'acceder a quelques membres prives. On expose proprement.
				struct WasapiImpl;

				/**
				 * @fn GetImpl
				 * @brief Donne l'état natif WASAPI (client, rendu, événement, fil) au fil audio du .cpp.
				 * @return Le pointeur interne, alloué par le constructeur et libéré par le destructeur : ne pas le
				 * libérer.
				 */
				WasapiImpl *GetImpl() noexcept {
					return mImpl;
				}

				/**
				 * @fn GetCallback
				 * @brief Donne le rappel qui remplit chaque tampon, tel que SetCallback() l'a reçu.
				 * @return Le rappel en lecture seule ; vide tant que SetCallback() n'a pas été appelé.
				 */
				const AudioCallback &GetCallback() const noexcept {
					return mCallback;
				}

				/**
				 * @fn IsPaused
				 * @brief Dit si le dorsal est en pause (Pause() appelé, Resume() pas encore).
				 * @return true en pause : le fil audio attend sans remplir de tampon.
				 */
				bool IsPaused() const noexcept {
					return mPaused;
				}

			private:
				int32 mSampleRate = 48000;
				int32 mChannels = 2;
				int32 mBufferSize = 256;
				float32 mLatencyMs = 10.0f;
				bool mRunning = false;
				bool mPaused = false;
				AudioCallback mCallback;

				// Handles WASAPI (opaque pour éviter windows.h dans le header)
				WasapiImpl *mImpl = nullptr;
		};

		/**
		 * @class NkDirectSoundAudioBackend
		 * @brief Backend DirectSound (Windows XP/7 legacy)
		 *
		 * Latence plus élevée que WASAPI (~40-80ms) mais compatible
		 * XP/Vista sans AudioClient. Utilisé comme fallback.
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API NkDirectSoundAudioBackend : public NkIAudioBackend {
			public:
				/// @brief Initialise le backend avec la configuration donnée (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::Initialize
				bool Initialize(int32 sampleRate, int32 channels, int32 bufferSize) override;
				/// @brief Libère toutes les ressources du backend (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::Shutdown
				void Shutdown() override;
				/// @brief Enregistre le callback de remplissage du buffer (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::SetCallback
				void SetCallback(AudioCallback callback) override;
				/// @brief Démarre le thread audio / streaming (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::Start
				void Start() override;
				/// @brief Arrête le thread audio (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::Stop
				void Stop() override;
				/// @brief Suspend le flux audio (garde les ressources) (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::Pause
				void Pause() override;
				/// @brief Reprend après une pause (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::Resume
				void Resume() override;

				/// @brief Taux d'échantillonnage réellement utilisé par le dorsal (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::GetSampleRate
				int32 GetSampleRate() const override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux réellement utilisés par le dorsal (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::GetChannels
				int32 GetChannels() const override {
					return mChannels;
				}

				/// @brief Taille de bloc réellement utilisée par le dorsal (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::GetBufferSize
				int32 GetBufferSize() const override {
					return mBufferSize;
				}

				/// @brief Latence totale estimée en millisecondes (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::GetLatencyMs
				float32 GetLatencyMs() const override {
					return 40.0f;
				}

				/// @brief Indique si le dorsal joue (entre Start et Stop) (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::IsRunning
				bool IsRunning() const override {
					return mRunning;
				}

				/// @brief Nom lisible du backend (ex: "WASAPI", "CoreAudio") (dorsal DirectSound).
				/// @copydetails NkIAudioBackend::GetName
				const char *GetName() const override {
					return "DirectSound";
				}

			private:
				int32 mSampleRate = 44100;
				int32 mChannels = 2;
				int32 mBufferSize = 512;
				bool mRunning = false;
				AudioCallback mCallback;

				struct DsImpl;
				DsImpl *mImpl = nullptr;
		};

#endif // NKENTSEU_PLATFORM_WINDOWS

		// ====================================================================
		// CORE AUDIO BACKEND (macOS / iOS)
		// ====================================================================

#if defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_IOS)

		/**
		 * @brief Backend CoreAudio (macOS 10.6+ / iOS 2.0+)
		 *
		 * Connexion via AudioUnit / AUGraph.
		 * Latence native ~5-10ms sur macOS, ~20ms sur iOS.
		 *
		 * Connexion réelle :
		 *   #include <AudioToolbox/AudioToolbox.h>
		 *   #include <CoreAudio/CoreAudio.h>
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API NkCoreAudioBackend : public NkIAudioBackend {
			public:
				/// @brief Construit le dorsal CoreAudio et alloue son état interne ; aucun périphérique n'est ouvert avant Initialize.
				NkCoreAudioBackend();
				/// @brief Arrête le dorsal CoreAudio s'il tourne encore (Shutdown), puis libère son état interne.
				~NkCoreAudioBackend() override;

				/// @brief Initialise le backend avec la configuration donnée (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::Initialize
				bool Initialize(int32 sampleRate, int32 channels, int32 bufferSize) override;
				/// @brief Libère toutes les ressources du backend (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::Shutdown
				void Shutdown() override;
				/// @brief Enregistre le callback de remplissage du buffer (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::SetCallback
				void SetCallback(AudioCallback callback) override;
				/// @brief Démarre le thread audio / streaming (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::Start
				void Start() override;
				/// @brief Arrête le thread audio (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::Stop
				void Stop() override;
				/// @brief Suspend le flux audio (garde les ressources) (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::Pause
				void Pause() override;
				/// @brief Reprend après une pause (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::Resume
				void Resume() override;

				/// @brief Taux d'échantillonnage réellement utilisé par le dorsal (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::GetSampleRate
				int32 GetSampleRate() const override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux réellement utilisés par le dorsal (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::GetChannels
				int32 GetChannels() const override {
					return mChannels;
				}

				/// @brief Taille de bloc réellement utilisée par le dorsal (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::GetBufferSize
				int32 GetBufferSize() const override {
					return mBufferSize;
				}

				/// @brief Latence totale estimée en millisecondes (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::GetLatencyMs
				float32 GetLatencyMs() const override {
					return mLatencyMs;
				}

				/// @brief Indique si le dorsal joue (entre Start et Stop) (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::IsRunning
				bool IsRunning() const override {
					return mRunning;
				}

				/// @brief Nom lisible du backend (ex: "WASAPI", "CoreAudio") (dorsal CoreAudio).
				/// @copydetails NkIAudioBackend::GetName
				const char *GetName() const override {
					return "CoreAudio";
				}

				/// @brief Accesseurs pour le callback CoreAudio.
				const AudioCallback &GetCallback() const noexcept {
					return mCallback;
				}

				/// @brief Dit si le flux est en pause (entre Pause et Resume).
				/// @return true pendant la pause.
				bool IsPaused() const noexcept {
					return mPaused;
				}

			private:
				int32 mSampleRate = 48000;
				int32 mChannels = 2;
				int32 mBufferSize = 256;
				float32 mLatencyMs = 8.0f;
				bool mRunning = false;
				bool mPaused = false;
				AudioCallback mCallback;

				struct CoreAudioImpl;
				CoreAudioImpl *mImpl = nullptr;
		};

#endif // NKENTSEU_PLATFORM_MACOS || NKENTSEU_PLATFORM_IOS

		// ====================================================================
		// ALSA BACKEND (Linux)
		// ====================================================================

#if defined(NKENTSEU_PLATFORM_LINUX)

		/**
		 * @brief Backend ALSA (Advanced Linux Sound Architecture)
		 *
		 * Accès direct au matériel. Latence ~10-20ms.
		 * Connexion réelle :
		 *   #include <alsa/asoundlib.h>
		 *   snd_pcm_open(&mPcm, "default", SND_PCM_STREAM_PLAYBACK, 0);
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API NkAlsaAudioBackend : public NkIAudioBackend {
			public:
				/// @brief Construit le dorsal ALSA ; aucun périphérique n'est ouvert avant Initialize.
				NkAlsaAudioBackend();
				/// @brief Arrête le dorsal ALSA s'il tourne encore (Shutdown).
				~NkAlsaAudioBackend() override;

				/// @brief Initialise le backend avec la configuration donnée (dorsal ALSA).
				/// @copydetails NkIAudioBackend::Initialize
				bool Initialize(int32 sampleRate, int32 channels, int32 bufferSize) override;
				/// @brief Libère toutes les ressources du backend (dorsal ALSA).
				/// @copydetails NkIAudioBackend::Shutdown
				void Shutdown() override;
				/// @brief Enregistre le callback de remplissage du buffer (dorsal ALSA).
				/// @copydetails NkIAudioBackend::SetCallback
				void SetCallback(AudioCallback callback) override;
				/// @brief Démarre le thread audio / streaming (dorsal ALSA).
				/// @copydetails NkIAudioBackend::Start
				void Start() override;
				/// @brief Arrête le thread audio (dorsal ALSA).
				/// @copydetails NkIAudioBackend::Stop
				void Stop() override;
				/// @brief Suspend le flux audio (garde les ressources) (dorsal ALSA).
				/// @copydetails NkIAudioBackend::Pause
				void Pause() override;
				/// @brief Reprend après une pause (dorsal ALSA).
				/// @copydetails NkIAudioBackend::Resume
				void Resume() override;

				/// @brief Taux d'échantillonnage réellement utilisé par le dorsal (dorsal ALSA).
				/// @copydetails NkIAudioBackend::GetSampleRate
				int32 GetSampleRate() const override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux réellement utilisés par le dorsal (dorsal ALSA).
				/// @copydetails NkIAudioBackend::GetChannels
				int32 GetChannels() const override {
					return mChannels;
				}

				/// @brief Taille de bloc réellement utilisée par le dorsal (dorsal ALSA).
				/// @copydetails NkIAudioBackend::GetBufferSize
				int32 GetBufferSize() const override {
					return mBufferSize;
				}

				/// @brief Latence totale estimée en millisecondes (dorsal ALSA).
				/// @copydetails NkIAudioBackend::GetLatencyMs
				float32 GetLatencyMs() const override {
					return mLatencyMs;
				}

				/// @brief Indique si le dorsal joue (entre Start et Stop) (dorsal ALSA).
				/// @copydetails NkIAudioBackend::IsRunning
				bool IsRunning() const override {
					return mRunning;
				}

				/// @brief Nom lisible du backend (ex: "WASAPI", "CoreAudio") (dorsal ALSA).
				/// @copydetails NkIAudioBackend::GetName
				const char *GetName() const override {
					return "ALSA";
				}

			private:
				int32 mSampleRate = 48000;
				int32 mChannels = 2;
				int32 mBufferSize = 256;
				float32 mLatencyMs = 15.0f;
				bool mRunning = false;
				bool mPaused = false;
				AudioCallback mCallback;

				// Handle snd_pcm_t* (opaque)
				void *mPcm = nullptr;
				float32 *mBuffer = nullptr;

				struct ThreadHandle;
				ThreadHandle *mThread = nullptr;

				static void ThreadFunc(void *userData);
		};

#endif // NKENTSEU_PLATFORM_LINUX

		// ====================================================================
		// OHAUDIO BACKEND (HarmonyOS)
		// ====================================================================

#if defined(NKENTSEU_PLATFORM_HARMONYOS)

		/**
		 * @brief Backend OHAudio (HarmonyOS / OpenHarmony)
		 *
		 * Miroir d'AAudio (l'API OHAudio en est un quasi-clone) :
		 * OH_AudioRenderer + write-data callback, format F32LE : le même
		 * couple que la capture (NkAudioCapture, OH_AudioCapturer) déjà
		 * en service. Attention : le callback OHAudio livre une taille en
		 * OCTETS, pas en frames comme AAudio.
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API NkOHAudioBackend : public NkIAudioBackend {
			public:
				/// @brief Initialise le backend avec la configuration donnée (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::Initialize
				bool Initialize(int32 sampleRate, int32 channels, int32 bufferSize) override;
				/// @brief Libère toutes les ressources du backend (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::Shutdown
				void Shutdown() override;
				/// @brief Enregistre le callback de remplissage du buffer (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::SetCallback
				void SetCallback(AudioCallback callback) override;
				/// @brief Démarre le thread audio / streaming (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::Start
				void Start() override;
				/// @brief Arrête le thread audio (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::Stop
				void Stop() override;
				/// @brief Suspend le flux audio (garde les ressources) (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::Pause
				void Pause() override;
				/// @brief Reprend après une pause (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::Resume
				void Resume() override;

				/// @brief Taux d'échantillonnage réellement utilisé par le dorsal (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::GetSampleRate
				int32 GetSampleRate() const override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux réellement utilisés par le dorsal (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::GetChannels
				int32 GetChannels() const override {
					return mChannels;
				}

				/// @brief Taille de bloc réellement utilisée par le dorsal (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::GetBufferSize
				int32 GetBufferSize() const override {
					return mBufferSize;
				}

				/// @brief Latence totale estimée en millisecondes (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::GetLatencyMs
				float32 GetLatencyMs() const override {
					return (float32)mBufferSize / (float32)mSampleRate * 1000.0f;
				}

				/// @brief Indique si le dorsal joue (entre Start et Stop) (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::IsRunning
				bool IsRunning() const override {
					return mRunning;
				}

				/// @brief Nom lisible du backend (ex: "WASAPI", "CoreAudio") (dorsal OHAudio).
				/// @copydetails NkIAudioBackend::GetName
				const char *GetName() const override {
					return "OHAudio";
				}

				/// @brief Accesseurs pour le callback OHAudio (defini en C, hors classe).
				const AudioCallback &GetCallback() const noexcept {
					return mCallback;
				}

				/// @brief Dit si le flux est en pause (entre Pause et Resume).
				/// @return true pendant la pause.
				bool IsPaused() const noexcept {
					return mPaused;
				}

				/// @brief Mode S16LE : l'emulateur NEXT refuse F32LE (« Unsupported
				/// audio parameter ») : le mixeur produit du float32, converti
				/// vers int16 dans le callback via un scratch buffer.
				bool UsesS16() const noexcept {
					return mUseS16;
				}

				/// @brief Rend un tampon de travail d'au moins floatCount flottants, agrandi seulement quand il est trop petit.
				/// @param floatCount Nombre de flottants voulus.
				/// @return Le tampon, gardé par le dorsal (ne pas le libérer) ; nullptr si floatCount <= 0 ou si la mémoire manque.
				float32 *EnsureScratch(int32 floatCount) noexcept;

			private:
				bool _CreateStream(bool useS16);

				int32 mSampleRate = 48000;
				int32 mChannels = 2;
				int32 mBufferSize = 256;
				bool mRunning = false;
				bool mPaused = false;
				bool mUseS16 = false;
				AudioCallback mCallback;
				float32 *mScratch = nullptr;
				int32 mScratchFloats = 0;

				struct OHImpl;
				OHImpl *mImpl = nullptr;
		};

#endif // NKENTSEU_PLATFORM_HARMONYOS

		// ====================================================================
		// AAUDIO BACKEND (Android 8.0+)
		// ====================================================================

#if defined(NKENTSEU_PLATFORM_ANDROID)

		/**
		 * @brief Backend AAudio (Android 8.0+)
		 *
		 * Latence ultra-faible ~5ms sur hardware compatible.
		 * Connexion réelle :
		 *   #include <aaudio/AAudio.h>
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API AAudioBackend : public NkIAudioBackend {
			public:
				/// @brief Initialise le backend avec la configuration donnée (dorsal AAudio).
				/// @copydetails NkIAudioBackend::Initialize
				bool Initialize(int32 sampleRate, int32 channels, int32 bufferSize) override;
				/// @brief Libère toutes les ressources du backend (dorsal AAudio).
				/// @copydetails NkIAudioBackend::Shutdown
				void Shutdown() override;
				/// @brief Enregistre le callback de remplissage du buffer (dorsal AAudio).
				/// @copydetails NkIAudioBackend::SetCallback
				void SetCallback(AudioCallback callback) override;
				/// @brief Démarre le thread audio / streaming (dorsal AAudio).
				/// @copydetails NkIAudioBackend::Start
				void Start() override;
				/// @brief Arrête le thread audio (dorsal AAudio).
				/// @copydetails NkIAudioBackend::Stop
				void Stop() override;
				/// @brief Suspend le flux audio (garde les ressources) (dorsal AAudio).
				/// @copydetails NkIAudioBackend::Pause
				void Pause() override;
				/// @brief Reprend après une pause (dorsal AAudio).
				/// @copydetails NkIAudioBackend::Resume
				void Resume() override;

				/// @brief Taux d'échantillonnage réellement utilisé par le dorsal (dorsal AAudio).
				/// @copydetails NkIAudioBackend::GetSampleRate
				int32 GetSampleRate() const override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux réellement utilisés par le dorsal (dorsal AAudio).
				/// @copydetails NkIAudioBackend::GetChannels
				int32 GetChannels() const override {
					return mChannels;
				}

				/// @brief Taille de bloc réellement utilisée par le dorsal (dorsal AAudio).
				/// @copydetails NkIAudioBackend::GetBufferSize
				int32 GetBufferSize() const override {
					return mBufferSize;
				}

				/// @brief Latence totale estimée en millisecondes (dorsal AAudio).
				/// @copydetails NkIAudioBackend::GetLatencyMs
				float32 GetLatencyMs() const override {
					return 5.0f;
				}

				/// @brief Indique si le dorsal joue (entre Start et Stop) (dorsal AAudio).
				/// @copydetails NkIAudioBackend::IsRunning
				bool IsRunning() const override {
					return mRunning;
				}

				/// @brief Nom lisible du backend (ex: "WASAPI", "CoreAudio") (dorsal AAudio).
				/// @copydetails NkIAudioBackend::GetName
				const char *GetName() const override {
					return "AAudio";
				}

				/// @brief Accesseurs pour le callback AAudio (defini en C, hors classe).
				const AudioCallback &GetCallback() const noexcept {
					return mCallback;
				}

				/// @brief Dit si le flux est en pause (entre Pause et Resume).
				/// @return true pendant la pause.
				bool IsPaused() const noexcept {
					return mPaused;
				}

			private:
				int32 mSampleRate = 48000;
				int32 mChannels = 2;
				int32 mBufferSize = 128;
				bool mRunning = false;
				bool mPaused = false;
				AudioCallback mCallback;

				struct AAudioImpl;
				AAudioImpl *mImpl = nullptr;
		};

		/**
		 * @brief Backend OpenSL ES (Android 4.0+) : fallback pour Android 24-25.
		 *
		 * AAudio n'est dispo qu'a partir d'Android 26. Pour la compatibilite
		 * Android 7.x (Nougat, API 24-25), on utilise OpenSL ES, l'API audio
		 * native legacy d'Android (similaire a l'AAL d'iOS). Latence ~30ms
		 * (vs ~5ms AAudio) mais marche depuis Android 4.0.
		 *
		 * Architecture :
		 *  - Engine + OutputMix + AudioPlayer (Khronos OpenSL ES spec)
		 *  - BufferQueue avec 2 buffers (double-buffering) pour latence basse
		 *  - Format : int16 PCM (OpenSL ES ne supporte pas float32 nativement)
		 *  - Conversion float32 -> int16 dans le callback
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API NkOpenSLESAudioBackend : public NkIAudioBackend {
			public:
				/// @brief Construit le dorsal OpenSL ES ; aucun périphérique n'est ouvert avant Initialize.
				NkOpenSLESAudioBackend();
				/// @brief Arrête le dorsal OpenSL ES s'il tourne encore (Shutdown).
				~NkOpenSLESAudioBackend() override;

				/// @brief Initialise le backend avec la configuration donnée (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::Initialize
				bool Initialize(int32 sampleRate, int32 channels, int32 bufferSize) override;
				/// @brief Libère toutes les ressources du backend (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::Shutdown
				void Shutdown() override;
				/// @brief Enregistre le callback de remplissage du buffer (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::SetCallback
				void SetCallback(AudioCallback callback) override;
				/// @brief Démarre le thread audio / streaming (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::Start
				void Start() override;
				/// @brief Arrête le thread audio (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::Stop
				void Stop() override;
				/// @brief Suspend le flux audio (garde les ressources) (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::Pause
				void Pause() override;
				/// @brief Reprend après une pause (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::Resume
				void Resume() override;

				/// @brief Taux d'échantillonnage réellement utilisé par le dorsal (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::GetSampleRate
				int32 GetSampleRate() const override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux réellement utilisés par le dorsal (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::GetChannels
				int32 GetChannels() const override {
					return mChannels;
				}

				/// @brief Taille de bloc réellement utilisée par le dorsal (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::GetBufferSize
				int32 GetBufferSize() const override {
					return mBufferSize;
				}

				/// @brief Latence totale estimée en millisecondes (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::GetLatencyMs
				float32 GetLatencyMs() const override {
					return 30.0f;
				}

				/// @brief Indique si le dorsal joue (entre Start et Stop) (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::IsRunning
				bool IsRunning() const override {
					return mRunning;
				}

				/// @brief Nom lisible du backend (ex: "WASAPI", "CoreAudio") (dorsal OpenSL ES).
				/// @copydetails NkIAudioBackend::GetName
				const char *GetName() const override {
					return "OpenSLES";
				}

				// Accesseurs pour le callback C-style (BufferQueue).
				struct SLImpl;

				/// @brief Rend le rappel de remplissage enregistré par SetCallback, pour le rappel C de la file de tampons.
				/// @return Le rappel ; vide si SetCallback n'a pas été appelé.
				const AudioCallback &GetCallback() const noexcept {
					return mCallback;
				}

				/// @brief Dit si le flux est en pause (entre Pause et Resume).
				/// @return true pendant la pause.
				bool IsPaused() const noexcept {
					return mPaused;
				}

				/// @brief Rend l'état interne du dorsal, pour le rappel C de la file de tampons.
				/// @return L'état ; nullptr avant Initialize ou après Shutdown.
				SLImpl *GetImpl() noexcept {
					return mImpl;
				}

			private:
				int32 mSampleRate = 48000;
				int32 mChannels = 2;
				int32 mBufferSize = 256;
				bool mRunning = false;
				bool mPaused = false;
				AudioCallback mCallback;

				SLImpl *mImpl = nullptr;
		};

#endif // NKENTSEU_PLATFORM_ANDROID

		// ====================================================================
		// WEB AUDIO BACKEND (Emscripten / WebAssembly)
		// ====================================================================

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)

		/**
		 * @brief Backend WebAudio via Emscripten.
		 *
		 * Cree un AudioContext + ScriptProcessorNode (legacy mais marche
		 * partout) cote JavaScript via EM_JS. Le ScriptProcessor reveille
		 * un callback C exporte qui appelle mCallback puis transfere le
		 * buffer float32 a JS.
		 *
		 * Latence ~50-150ms selon le navigateur (Chrome/Firefox).
		 * Alternative future : AudioWorklet (latence ~5ms) mais necessite
		 * cross-origin isolation (COOP/COEP headers) qui limite l'hosting.
		 * @ingroup AudioBackends
		 */
		class NKENTSEU_AUDIO_API NkWebAudioBackend : public NkIAudioBackend {
			public:
				/// @brief Construit le dorsal Web Audio ; rien n'est ouvert avant Initialize.
				NkWebAudioBackend();
				/// @brief Arrête le dorsal Web Audio s'il tourne encore (Shutdown).
				~NkWebAudioBackend() override;

				/// @brief Initialise le backend avec la configuration donnée (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::Initialize
				bool Initialize(int32 sampleRate, int32 channels, int32 bufferSize) override;
				/// @brief Libère toutes les ressources du backend (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::Shutdown
				void Shutdown() override;
				/// @brief Enregistre le callback de remplissage du buffer (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::SetCallback
				void SetCallback(AudioCallback callback) override;
				/// @brief Démarre le thread audio / streaming (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::Start
				void Start() override;
				/// @brief Arrête le thread audio (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::Stop
				void Stop() override;
				/// @brief Suspend le flux audio (garde les ressources) (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::Pause
				void Pause() override;
				/// @brief Reprend après une pause (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::Resume
				void Resume() override;

				/// @brief Taux d'échantillonnage réellement utilisé par le dorsal (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::GetSampleRate
				int32 GetSampleRate() const override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux réellement utilisés par le dorsal (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::GetChannels
				int32 GetChannels() const override {
					return mChannels;
				}

				/// @brief Taille de bloc réellement utilisée par le dorsal (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::GetBufferSize
				int32 GetBufferSize() const override {
					return mBufferSize;
				}

				/// @brief Latence totale estimée en millisecondes (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::GetLatencyMs
				float32 GetLatencyMs() const override {
					return 80.0f;
				}

				/// @brief Indique si le dorsal joue (entre Start et Stop) (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::IsRunning
				bool IsRunning() const override {
					return mRunning;
				}

				/// @brief Nom lisible du backend (ex: "WASAPI", "CoreAudio") (dorsal Web Audio).
				/// @copydetails NkIAudioBackend::GetName
				const char *GetName() const override {
					return "WebAudio";
				}

				/// @brief Accesseurs pour le bridge C/JS.
				const AudioCallback &GetCallback() const noexcept {
					return mCallback;
				}

				/// @brief Dit si le flux est en pause (entre Pause et Resume).
				/// @return true pendant la pause.
				bool IsPaused() const noexcept {
					return mPaused;
				}

			private:
				int32 mSampleRate = 48000;
				int32 mChannels = 2;
				int32 mBufferSize = 1024; // WebAudio buffers larger
				bool mRunning = false;
				bool mPaused = false;
				AudioCallback mCallback;
				// Buffer interleaved float32 transmis a JS via Module.HEAPF32.
				float32 *mInterleavedBuf = nullptr;
				// Buffer planaire (ch0[0..N], ch1[0..N], ...) attendu par WebAudio.
				float32 *mPlanarBuf = nullptr;
		};

#endif // NKENTSEU_PLATFORM_EMSCRIPTEN

	} // namespace audio
} // namespace nkentseu

#endif // NKENTSEU_NKAUDIO_SRC_NKAUDIO_NKAUDIOBACKENDS_H
