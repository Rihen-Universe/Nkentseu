// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkAudioStreamPlayer.h
// =============================================================================
// Description :
//   Player audio streame : decoder thread + ring buffer + crossfade + loop.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once
/**
 * @File    NkAudioStreamPlayer.h
 *
 * @Architecture
 *  Le NkAudioStreamPlayer maintient :
 *   - Un NkIAudioStream actif (la source audio).
 *   - Un ring buffer SPSC (Single Producer Single Consumer) float32.
 *   - Un thread worker qui appelle stream->ReadFrames() et ecrit dans le buffer.
 *   - Une methode ReadFrames() appelable depuis le thread audio (lock-free en
 *     lecture) qui pompe le buffer.
 *
 *  Le buffer fait typiquement 1-2 secondes audio (~88200 frames * 2 ch * 4 bytes
 *  = ~700 Ko pour stereo 44.1 kHz). Suffisant pour absorber les jitters du
 *  thread worker (decode CPU peut prendre plusieurs ms par chunk).
 *
 * @Usage
 *   NkAudioStreamPlayer player;
 *   player.Init(48000, 2, 88200); // sampleRate, channels, ring buffer frames
 *   NkIAudioStream* s = OpenAudioStream("music.flac");
 *   player.Play(s, true); // loop = true
 *   // ... dans le thread audio :
 *   player.ReadFrames(outBuf, nFrames);
 *   // ... a la fin :
 *   player.Stop();
 *   player.Shutdown();
 */

#include "NKAudio/Streaming/NkAudioStream.h"
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkAudioStreamPlayer
		 * @brief Lecteur en continu : un fil de décodage remplit un tampon circulaire depuis un NkIAudioStream, et le
		 * fil audio y puise ses trames par ReadFrames(), sans verrou.
		 * @ingroup AudioStreaming
		 * @note Un seul producteur (le fil de décodage) et un seul consommateur (le fil audio). Play() prend possession
		 *       du flux reçu.
		 */
		class NKENTSEU_AUDIO_API NkAudioStreamPlayer {
			public:
				NkAudioStreamPlayer() = default;
				~NkAudioStreamPlayer();

				/**
				 * @fn Init
				 * @brief Initialise le player avec la config sortie.
				 * @param sampleRate      Sample rate cible (= celui du backend audio).
				 * @param channels        Canaux sortie (1 ou 2).
				 * @param ringBufferFrames  Taille du ring buffer en frames (typiquement 88200 pour ~2s).
				 * @return true si le lecteur tourne (ou tournait déjà) ; false si un argument n'est pas positif ou si
				 *         le tampon n'a pu être alloué.
				 */
				bool Init(int32 sampleRate, int32 channels, int32 ringBufferFrames = 88200) noexcept;

				/**
				 * @fn Shutdown
				 * @brief Stop, join le thread worker, libere les ressources.
				 */
				void Shutdown() noexcept;

				/**
				 * @fn Play
				 * @brief Démarre la lecture d'un flux, qui remplace (et libère) le flux en cours s'il y en a un.
				 * @param stream Flux à lire, alloué par l'allocateur par défaut de NKMemory (comme le rend
				 *               OpenAudioStream()) : le lecteur en prend possession et le libère par
				 *               memory::NkGetDefaultAllocator().Delete() à Stop(), Shutdown() ou au Play() suivant.
				 * @param loop   true : reprendre au début à la fin du flux, sans fin.
				 * @return false si Init() n'a pas réussi ou si stream est nul (le flux n'est alors pas pris) ; true
				 * sinon.
				 */
				bool Play(NkIAudioStream *stream, bool loop = false) noexcept;

				/**
				 * @fn Stop
				 * @brief Arrete la lecture, libere le stream actuel.
				 */
				void Stop() noexcept;

				/**
				 * @fn Pause
				 * @brief Pause / resume (le thread worker tourne toujours mais ne decode plus).
				 */
				void Pause() noexcept {
					mPaused = true;
				}

				/**
				 * @fn Resume
				 * @brief Reprend la lecture après Pause(), là où elle s'était arrêtée.
				 */
				void Resume() noexcept {
					mPaused = false;
				}

				/**
				 * @fn ReadFrames
				 * @brief Lit jusqu'a maxFrames frames depuis le ring buffer.
				 * Appel attendu depuis le thread audio - lock-free en lecture.
				 * Retourne le nombre de frames effectivement ecrites.
				 * @param outBuf    Tampon de sortie de maxFrames * canaux valeurs, entrelacées ; le volume y est
				 * appliqué et ce qui manque est complété par du silence.
				 * @param maxFrames Nombre de trames demandées par le dorsal.
				 * @return Le nombre de trames réellement tirées du tampon ; 0 en pause, avant Init() ou tampon vide.
				 */
				int32 ReadFrames(float32 *outBuf, int32 maxFrames) noexcept;

				/**
				 * @fn IsPlaying
				 * @brief True si stream actif et pas EOF + en lecture (non-pause).
				 * @return true si un flux est en cours de décodage et que le lecteur n'est pas en pause.
				 */
				bool IsPlaying() const noexcept {
					return mActive && !mPaused;
				}

				/**
				 * @fn SetVolume
				 * @brief Volume scalaire applique a la sortie (1.0 = neutre).
				 * @param v Gain linéaire appliqué par ReadFrames() (1.0 : inchangé, 0 : silence).
				 */
				void SetVolume(float32 v) noexcept {
					mVolume = v;
				}

				/**
				 * @fn GetVolume
				 * @brief Gain appliqué à la sortie.
				 * @return Le gain linéaire donné à SetVolume() (1.0 par défaut).
				 */
				float32 GetVolume() const noexcept {
					return mVolume;
				}

				/**
				 * @fn SetSpeed
				 * @brief Vitesse de lecture (1.0 = normale). Multiplie le ratio de reechantillonnage
				 * cote PRODUCTEUR (thread worker) : un changement prend effet une fois le ring
				 * buffer draine (~1-2s) SAUF si on force un flush (voir SeekContent/FlushRing).
				 * @param speed Facteur de vitesse (1.0 : normale) ; une valeur sous 0,01 est ramenée à 0,01.
				 */
				void SetSpeed(float32 speed) noexcept {
					mSpeed.store(speed > 0.01f ? speed : 0.01f, std::memory_order_relaxed);
				}

				/**
				 * @fn GetSpeed
				 * @brief Vitesse de lecture courante.
				 * @return Le facteur de vitesse (1.0 : normale), déjà borné à 0,01 au minimum.
				 */
				float32 GetSpeed() const noexcept {
					return mSpeed.load(std::memory_order_relaxed);
				}

				/**
				 * @fn GetPositionSeconds
				 * @brief Position de lecture en SECONDES DE CONTENU (pas le temps mixeur/ring look-ahead).
				 * Avancee par le thread AUDIO (cote consommateur, dans ReadFrames) au rythme de
				 * l'horloge reelle du backend x la vitesse courante -> utilisable comme horloge
				 * maitresse (ex. synchronisation video), contrairement a NkAudioEngine::
				 * GetPlaybackPosition qui renvoie toujours 0 pour une voix PlayProcedural.
				 * @return La position dans le contenu, en secondes (remise à 0 par Play()).
				 */
				float64 GetPositionSeconds() const noexcept {
					return (float64)mContentMicros.load(std::memory_order_acquire) / 1000000.0;
				}

				/**
				 * @fn SeekContent
				 * @brief Repositionne le CONTENU (stream + horloge de position) ; vide le ring buffer
				 * (les donnees deja decodees a l'ancienne position/vitesse sont invalidees).
				 * Thread-safe (verrouille comme Play/Stop) ; sans effet si aucun stream actif.
				 * @param seconds Position visée dans le contenu, en secondes depuis le début.
				 */
				void SeekContent(float32 seconds) noexcept;

				/**
				 * @fn FlushRing
				 * @brief Vide le ring buffer SANS changer la position du stream sous-jacent (utile pour
				 * appliquer un changement de vitesse "immediatement" plutot qu'apres ~1-2s).
				 */
				void FlushRing() noexcept;

				/**
				 * @fn IsActive
				 * @brief True si le thread PRODUCTEUR est associe a un stream et n'a pas encore atteint
				 * sa fin (EOF sans boucle) OU si Stop() n'a pas ete appele. ⚠️ Passe a false DES
				 * que le decodage source est termine, MEME S'IL RESTE DU CONTENU DEJA DECODE
				 * dans le ring buffer (jusqu'a ~2s, le producteur decodant plus vite que le temps
				 * reel) : ne PAS l'utiliser seul pour decider "il n'y a plus rien a entendre" (ca
				 * coupe le son ~2s trop tot) : voir IsFinished() pour cette question-la.
				 * @return true tant que le fil de décodage a un flux à lire.
				 */
				bool IsActive() const noexcept {
					return mActive.load(std::memory_order_relaxed);
				}

				/**
				 * @fn IsFinished
				 * @brief True uniquement quand il n'y a VRAIMENT plus rien a jouer : producteur termine
				 * (IsActive()==false) ET ring buffer vide (aucune frame deja decodee en attente).
				 * C'est la bonne question pour une horloge de synchronisation externe (ex. video) :
				 * "puis-je encore faire confiance a GetPositionSeconds() ?" -> !IsFinished().
				 * @return true quand le décodage est fini et que le tampon circulaire est vide.
				 */
				bool IsFinished() const noexcept {
					if (mActive.load(std::memory_order_relaxed))
						return false;
					const int32 wPos = mWritePos.load(std::memory_order_acquire);
					const int32 rPos = mReadPos.load(std::memory_order_relaxed);
					return (wPos - rPos) <= 0;
				}

			private:
				void DecoderThreadProc();

				// Sortie config
				int32 mSampleRate = 0;
				int32 mChannels = 0;

				// Ring buffer SPSC
				float32 *mRingBuf = nullptr;
				int32 mRingFrames = 0;			 ///< Capacite en frames
				std::atomic<int32> mWritePos{0}; ///< Index frame producteur
				std::atomic<int32> mReadPos{0};	 ///< Index frame consommateur

				// Thread worker
				std::thread mThread;
				std::atomic<bool> mRunning{false};
				std::mutex mStreamMutex;	 ///< Protege mStream/mLoop changes
				std::condition_variable mCV; ///< Notifie quand le buffer a de la place

				// Stream actif
				NkIAudioStream *mStream = nullptr;
				bool mLoop = false;
				std::atomic<bool> mActive{false};
				std::atomic<bool> mPaused{false};

				// Volume
				std::atomic<float32> mVolume{1.0f};

				// Vitesse (multiplie le ratio de reechantillonnage cote producteur).
				std::atomic<float32> mSpeed{1.0f};

				// Position de CONTENU en microsecondes. Ecrivain UNIQUE = le thread audio
				// (dans ReadFrames) -> store/load simples suffisent (pas de CAS necessaire,
				// un seul thread modifie jamais cette valeur), lu par le thread appelant
				// (ex. la boucle video) via GetPositionSeconds().
				std::atomic<nk_int64> mContentMicros{0};
		};

	} // namespace audio
} // namespace nkentseu
