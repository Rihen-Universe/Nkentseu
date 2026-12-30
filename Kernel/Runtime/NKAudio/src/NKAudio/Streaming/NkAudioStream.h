/**
 * @file NkAudioStream.h
 * @brief Streaming audio long (musique de fond, ambient) sans charger tout en RAM.
 * @architecture NkIAudioStream est une interface "pull" : le caller demande N frames, le stream
 *                les fournit. Implementations :
 *                 - NkWavStream     : streaming chunked depuis un fichier WAV (faible RAM).
 *                 - FlacStream    : decode complet en RAM via NkFLACCodec puis lecture chunked.
 *                                   (refacto vers streaming reel possible plus tard si besoin)
 *                 - NkMemoryStream  : wrapper d'un NkAudioSample existant (utile pour SFX en
 *                                   boucle long).
 *
 *                En production, on utilise un NkAudioStreamPlayer qui :
 *                 - Lance un thread worker qui lit le stream et remplit un ring buffer.
 *                 - Le mixer/backend consomme depuis le ring buffer (thread audio, lock-free
 *                   en lecture).
 *                 - Crossfade automatique a la fin du stream pour transition douce, et
 *                   support du loop (re-seek a frame 0 et continue).
 *
 *               @Usage_minimal
 *                 NkIAudioStream* s = OpenAudioStream("music.flac");
 *                 if (s) {
 *                     NkAudioStreamPlayer player;
 *                     player.Init();
 *                     player.Play(s, /\*loop=*\/true);
 *                     // ... player.ReadFrames(...) appele depuis le thread audio
 *                     player.Shutdown();
 *                 }
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#include "NKAudio/NkAudio.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace audio {

		// ── Interface ────────────────────────────────────────────────────────

		/**
		 * @class NkIAudioStream
		 * @brief Source de son lue par morceaux : on demande des trames float32 entrelacées au fil de la lecture, sans
		 *        tenir tout le fichier décodé en mémoire.
		 * @ingroup AudioStreaming
		 * @note Lu par NkAudioStreamPlayer sur son fil de décodage ; une instance ne se partage pas entre deux fils.
		 */
		class NKENTSEU_AUDIO_API NkIAudioStream {
			public:
				/// @brief Détruit le flux par son type réel.
				virtual ~NkIAudioStream() = default;

				/**
				 * @fn ReadFrames
				 * @brief Lit jusqu'à maxFrames trames float32 entrelacées dans outBuf, à partir de la position
				 * courante.
				 * @param outBuf    Tampon de sortie, d'au moins maxFrames * GetChannels() valeurs.
				 * @param maxFrames Nombre de trames demandées.
				 * @return Le nombre de trames écrites ; 0 à la fin du flux ou en cas d'erreur (IsEOF() les distingue).
				 */
				virtual int32 ReadFrames(float32 *outBuf, int32 maxFrames) noexcept = 0;

				/**
				 * @fn Seek
				 * @brief Place la lecture sur une trame donnée (0 = début).
				 * @param frameIdx Indice de la trame visée.
				 * @return true si la position a été prise, false sinon.
				 */
				virtual bool Seek(nk_int64 frameIdx) noexcept = 0;

				/**
				 * @fn GetFrameCount
				 * @brief Nombre total de trames du flux.
				 * @return Le nombre de trames ; -1 si inconnu (flux sans fin).
				 */
				virtual nk_int64 GetFrameCount() const noexcept = 0;

				/**
				 * @fn GetSampleRate
				 * @brief Taux d'échantillonnage du flux.
				 * @return Le taux en Hz.
				 */
				virtual int32 GetSampleRate() const noexcept = 0;
				/**
				 * @fn GetChannels
				 * @brief Nombre de canaux entrelacés dans chaque trame.
				 * @return Le nombre de canaux (1 mono, 2 stéréo...).
				 */
				virtual int32 GetChannels() const noexcept = 0;
				/**
				 * @fn IsEOF
				 * @brief Dit si la lecture a atteint la fin du flux.
				 * @return true quand toutes les trames ont été lues.
				 */
				virtual bool IsEOF() const noexcept = 0;
		};

		// ── Factory ──────────────────────────────────────────────────────────
		// Detecte le format depuis le path ou la signature et retourne l'NkIAudioStream
		// adequat. Le stream est alloue via NKMemory : le caller doit le liberer via
		// nkentseu::memory::NkGetDefaultAllocator().Delete(stream) (PAS `delete`).
		// Retourne nullptr en cas d'echec.
		/**
		 * @fn OpenAudioStream
		 * @brief Ouvre le flux qui convient à un fichier, choisi d'après son extension : WAV et AIFF lus en continu,
		 *        conteneurs vidéo (mp4, m4a, m4v, mov, webm, mkv, 3gp, 3g2) par NkContainerAudioStream, FLAC, MP3 (et
		 *        .mpga) et OGG décodés en entier dans un NkMemoryStream.
		 * @param path Chemin du fichier (chaîne C terminée par zéro).
		 * @return Le flux, alloué par l'allocateur par défaut de NKMemory : le libérer par
		 *         memory::NkGetDefaultAllocator().Delete(stream), jamais par delete ; nullptr en cas d'échec.
		 */
		NKENTSEU_AUDIO_API NkIAudioStream *OpenAudioStream(const char *path) noexcept;

		// ── Concrete : NkWavStream ────────────────────────────────────────────
		// Lecture chunked d'un WAV depuis le fichier (FILE*). Faible memoire.

		/**
		 * @class NkWavStream
		 * @brief Flux WAV lu par morceaux dans le fichier (peu de mémoire) ; PCM entier ou flottant converti en
		 * float32.
		 * @ingroup AudioStreaming
		 * @note Passe par NkFile, qui lit aussi les fichiers rangés dans les ressources d'un APK Android.
		 */
		class NKENTSEU_AUDIO_API NkWavStream : public NkIAudioStream {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkWavStream() = default;
				/// @brief Ferme le fichier s'il est encore ouvert.
				~NkWavStream() override;

				/**
				 * @fn Open
				 * @brief Ouvre un fichier WAV et lit son en-tête (format, canaux, taux, début des données).
				 * @param path Chemin du fichier (chaîne C terminée par zéro).
				 * @return true si le fichier est prêt à être lu, false s'il est absent ou mal formé.
				 */
				bool Open(const char *path) noexcept;

				/// @brief Lit des trames float32 entrelacées à partir de la position courante (flux WAV).
				/// @copydetails NkIAudioStream::ReadFrames
				int32 ReadFrames(float32 *outBuf, int32 maxFrames) noexcept override;
				/// @brief Place la lecture sur une trame donnée (flux WAV).
				/// @copydetails NkIAudioStream::Seek
				bool Seek(nk_int64 frameIdx) noexcept override;

				/// @brief Nombre total de trames du flux (flux WAV).
				/// @copydetails NkIAudioStream::GetFrameCount
				nk_int64 GetFrameCount() const noexcept override {
					return mFrameCount;
				}

				/// @brief Taux d'échantillonnage du flux (flux WAV).
				/// @copydetails NkIAudioStream::GetSampleRate
				int32 GetSampleRate() const noexcept override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux entrelacés dans chaque trame (flux WAV).
				/// @copydetails NkIAudioStream::GetChannels
				int32 GetChannels() const noexcept override {
					return mChannels;
				}

				/// @brief Dit si la lecture a atteint la fin du flux (flux WAV).
				/// @copydetails NkIAudioStream::IsEOF
				bool IsEOF() const noexcept override {
					return mEOF;
				}

			private:
				NkFile mFile;			 ///< NkFile gere Android AAssetManager automatiquement
				nk_int64 mDataStart = 0; ///< Offset du premier octet PCM
				nk_int64 mDataSize = 0;
				nk_int64 mFrameCount = 0;
				int32 mSampleRate = 0;
				int32 mChannels = 0;
				int32 mBitsPerSamp = 0;
				int32 mFormat = 0; ///< 1=PCM, 3=Float
				bool mEOF = false;
				nk_int64 mCurFrame = 0;
		};

		// ── Concrete : NkAiffStream ────────────────────────────────────────────
		// Lecture chunked d'un AIFF (Apple, IFF/big-endian) depuis le fichier. Miroir de
		// NkWavStream (même pattern chunked+conversion float32) mais : entête "FORM"..."AIFF",
		// tailles de chunk BIG-ENDIAN, chunk 'COMM' (pas 'fmt ') avec sampleRate en flottant
		// étendu IEEE 80-bit, chunk 'SSND' (pas 'data') avec échantillons PCM BIG-ENDIAN
		// ⚠️ le 8-bit AIFF est SIGNÉ (contrairement au 8-bit WAV qui est non signé).

		/**
		 * @class NkAiffStream
		 * @brief Flux AIFF (Apple, gros-boutiste) lu par morceaux dans le fichier, converti en float32.
		 * @ingroup AudioStreaming
		 * @note Le PCM 8 bits d'un AIFF est signé, contrairement à celui d'un WAV. L'AIFC compressé est refusé par
		 * Open().
		 */
		class NKENTSEU_AUDIO_API NkAiffStream : public NkIAudioStream {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkAiffStream() = default;
				/// @brief Ferme le fichier s'il est encore ouvert.
				~NkAiffStream() override;

				/**
				 * @fn Open
				 * @brief Ouvre un fichier AIFF et lit ses blocs COMM et SSND (canaux, taux, début des données).
				 * @param path Chemin du fichier (chaîne C terminée par zéro).
				 * @return true si le fichier est prêt à être lu, false s'il est absent, mal formé ou compressé.
				 */
				bool Open(const char *path) noexcept;

				/// @brief Lit des trames float32 entrelacées à partir de la position courante (flux AIFF).
				/// @copydetails NkIAudioStream::ReadFrames
				int32 ReadFrames(float32 *outBuf, int32 maxFrames) noexcept override;
				/// @brief Place la lecture sur une trame donnée (flux AIFF).
				/// @copydetails NkIAudioStream::Seek
				bool Seek(nk_int64 frameIdx) noexcept override;

				/// @brief Nombre total de trames du flux (flux AIFF).
				/// @copydetails NkIAudioStream::GetFrameCount
				nk_int64 GetFrameCount() const noexcept override {
					return mFrameCount;
				}

				/// @brief Taux d'échantillonnage du flux (flux AIFF).
				/// @copydetails NkIAudioStream::GetSampleRate
				int32 GetSampleRate() const noexcept override {
					return mSampleRate;
				}

				/// @brief Nombre de canaux entrelacés dans chaque trame (flux AIFF).
				/// @copydetails NkIAudioStream::GetChannels
				int32 GetChannels() const noexcept override {
					return mChannels;
				}

				/// @brief Dit si la lecture a atteint la fin du flux (flux AIFF).
				/// @copydetails NkIAudioStream::IsEOF
				bool IsEOF() const noexcept override {
					return mEOF;
				}

			private:
				NkFile mFile;
				nk_int64 mDataStart = 0; ///< Offset du premier octet PCM (après offset/blockSize de SSND)
				nk_int64 mDataSize = 0;
				nk_int64 mFrameCount = 0;
				int32 mSampleRate = 0;
				int32 mChannels = 0;
				int32 mBitsPerSamp = 0;
				bool mEOF = false;
				nk_int64 mCurFrame = 0;
		};

		// ── Concrete : NkMemoryStream (wrapper NkAudioSample) ───────────────────
		// Utile pour FLAC/MP3/OGG : decode le fichier entier puis stream depuis
		// la memoire. Plus simple que d'instrumenter chaque decodeur en streaming.

		/**
		 * @class NkMemoryStream
		 * @brief Flux sur un NkAudioSample déjà décodé en mémoire (FLAC, MP3, OGG décodés en entier).
		 * @ingroup AudioStreaming
		 * @note Prend possession de l'NkAudioSample reçu et le libère à sa destruction.
		 */
		class NKENTSEU_AUDIO_API NkMemoryStream : public NkIAudioStream {
			public:
				/// @brief Prend possession du NkAudioSample (liberera via mAllocator a la destruction).
				explicit NkMemoryStream(NkAudioSample sample) noexcept;
				/// @brief Libère l'échantillon dont le flux a pris possession (NkAudioLoader::Free).
				~NkMemoryStream() override;

				/// @brief Lit des trames float32 entrelacées à partir de la position courante (flux mémoire).
				/// @copydetails NkIAudioStream::ReadFrames
				int32 ReadFrames(float32 *outBuf, int32 maxFrames) noexcept override;
				/// @brief Place la lecture sur une trame donnée (flux mémoire).
				/// @copydetails NkIAudioStream::Seek
				bool Seek(nk_int64 frameIdx) noexcept override;

				/// @brief Nombre total de trames du flux (flux mémoire).
				/// @copydetails NkIAudioStream::GetFrameCount
				nk_int64 GetFrameCount() const noexcept override {
					return nk_int64(mSample.frameCount);
				}

				/// @brief Taux d'échantillonnage du flux (flux mémoire).
				/// @copydetails NkIAudioStream::GetSampleRate
				int32 GetSampleRate() const noexcept override {
					return mSample.sampleRate;
				}

				/// @brief Nombre de canaux entrelacés dans chaque trame (flux mémoire).
				/// @copydetails NkIAudioStream::GetChannels
				int32 GetChannels() const noexcept override {
					return mSample.channels;
				}

				/// @brief Dit si la lecture a atteint la fin du flux (flux mémoire).
				/// @copydetails NkIAudioStream::IsEOF
				bool IsEOF() const noexcept override {
					return mCurFrame >= nk_int64(mSample.frameCount);
				}

			private:
				NkAudioSample mSample{};
				nk_int64 mCurFrame = 0;
		};

	} // namespace audio
} // namespace nkentseu
