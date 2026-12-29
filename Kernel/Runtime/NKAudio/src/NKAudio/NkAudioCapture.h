// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkAudioCapture.h
// =============================================================================
// Description :
// ENREGISTREMENT / CAPTURE audio (entrée microphone) — miroir de la sortie.
// Format normalisé : Float32 interleaved (comme tout NKAudio). Deux modes de
// consommation : PULL (`Read` depuis un ring buffer) ou PUSH (callback appelé
// depuis le thread de capture). Backends : WASAPI capture (Windows), Null
// (autres plateformes / fallback ; ALSA/CoreAudio/AAudio à venir).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKAudio/NkAudioExport.h"

namespace nkentseu {
	namespace audio {

		// Un périphérique d'entrée (microphone).
		/**
		 * @struct NkCaptureDeviceInfo
		 * @brief Un périphérique d'entrée (microphone) tel que le système le décrit : identifiant, nom lisible, défaut.
		 * @ingroup AudioCapture
		 */
		struct NkCaptureDeviceInfo {
				NkString id;			// identifiant OS (vide = défaut)
				NkString name;			// nom lisible
				bool isDefault = false; // périphérique d'entrée par défaut
		};

		// Configuration d'une session de capture.
		/**
		 * @struct NkCaptureConfig
		 * @brief Réglages d'une session de capture : taux, canaux, durée du tampon circulaire, périphérique.
		 * @ingroup AudioCapture
		 * @note Le taux est une demande : sous WASAPI la capture se fait au taux natif du périphérique, que
		 *       NkAudioCapture::SampleRate() rend après Open(). deviceId n'est lu que par le dorsal ALSA ; les autres
		 *       prennent le périphérique par défaut.
		 */
		struct NkCaptureConfig {
				int32 sampleRate = 48000; // Hz
				int32 channels = 1;		  // 1 = mono (voix), 2 = stéréo
				int32 ringSeconds = 4;	  // capacité du ring buffer (secondes)
				NkString deviceId;		  // "" = périphérique par défaut
		};

		// Callback appelé DEPUIS le thread de capture (temps réel) : ne pas bloquer ni allouer.
		/**
		 * @typedef NkAudioInCallback
		 * @brief Rappel qui reçoit chaque bloc capturé : échantillons float32 entrelacés, nombre de trames, canaux.
		 * @ingroup AudioCapture
		 * @note Appelé depuis le fil de capture, en temps réel : ne pas bloquer ni allouer dedans.
		 */
		using NkAudioInCallback = NkFunction<void(const float32 *interleaved, int32 frames, int32 channels)>;

		// Capture audio (une session = un périphérique à la fois).
		/**
		 * @class NkAudioCapture
		 * @brief Capture du micro, un périphérique par session : les blocs arrivent en float32 entrelacé, à lire par
		 *        Read() depuis un tampon circulaire ou à recevoir par un rappel (SetCallback()).
		 * @ingroup AudioCapture
		 * @note Dorsaux : WASAPI (Windows), ALSA (Linux), AAudio (Android), OHAudio (HarmonyOS), getUserMedia (Web) ;
		 *       ailleurs « Null », où Open() échoue.
		 */
		class NKENTSEU_AUDIO_API NkAudioCapture {
			public:
				NkAudioCapture();
				~NkAudioCapture();
				NkAudioCapture(const NkAudioCapture &) = delete;
				NkAudioCapture &operator=(const NkAudioCapture &) = delete;

				// Liste les périphériques d'entrée disponibles.
				/**
				 * @fn EnumerateDevices
				 * @brief Liste les périphériques d'entrée que le système annonce.
				 * @return La liste, vide si le dorsal ne sait pas énumérer (Null) ou si aucun micro n'est branché.
				 */
				static NkVector<NkCaptureDeviceInfo> EnumerateDevices();

				// Ouvre le périphérique (négocie le format) ; false si échec / pas de backend.
				/**
				 * @fn Open
				 * @brief Ouvre le périphérique, négocie le format et alloue le tampon circulaire (ferme d'abord une
				 *        session ouverte).
				 * @param config Réglages demandés ; un taux ou un nombre de canaux non positif prend 48000 Hz ou 1
				 * canal.
				 * @return true si la session est prête pour Start() ; false sans micro, en cas d'erreur du système, ou
				 *         sur le dorsal Null.
				 */
				bool Open(const NkCaptureConfig &config);
				/**
				 * @fn Close
				 * @brief Arrête la capture et rend le périphérique et le tampon ; sans effet si rien n'est ouvert.
				 */
				void Close();

				// Démarre / arrête la capture (le ring buffer se remplit ; le callback est appelé).
				/**
				 * @fn Start
				 * @brief Lance le fil de capture : le tampon se remplit et le rappel, s'il existe, est appelé.
				 * @return false si la session n'est pas ouverte, capture déjà, ou si le fil n'a pu démarrer ; true
				 * sinon.
				 */
				bool Start();
				/**
				 * @fn Stop
				 * @brief Arrête le fil de capture ; la session reste ouverte et peut repartir par Start().
				 */
				void Stop();
				/**
				 * @fn IsCapturing
				 * @brief Dit si le fil de capture tourne.
				 * @return true entre un Start() réussi et Stop() ou Close().
				 */
				bool IsCapturing() const;

				// PULL : copie jusqu'à `maxFrames` frames (interleaved Float32) dans `out`.
				// Retourne le nombre de frames réellement lues. `out` doit tenir maxFrames*channels floats.
				/**
				 * @fn Read
				 * @brief Copie dans out les trames capturées en attente, au plus maxFrames, et les retire du tampon.
				 * @param out       Tampon de sortie d'au moins maxFrames * Channels() valeurs float32 entrelacées.
				 * @param maxFrames Nombre maximal de trames à copier.
				 * @return Le nombre de trames copiées ; 0 si out est nul, si maxFrames n'est pas positif ou si rien
				 *         n'attend.
				 */
				int32 Read(float32 *out, int32 maxFrames);
				// Frames disponibles à lire dans le ring buffer.
				/**
				 * @fn Available
				 * @brief Nombre de trames capturées qui attendent d'être lues par Read().
				 * @return Le nombre de trames entières dans le tampon circulaire.
				 */
				int32 Available() const;

				// PUSH : callback alternatif au pull (appelé depuis le thread de capture).
				/**
				 * @fn SetCallback
				 * @brief Pose le rappel appelé pour chaque bloc capturé, à côté du tampon que lit Read().
				 * @param cb Rappel appelé depuis le fil de capture (voir NkAudioInCallback).
				 */
				void SetCallback(NkAudioInCallback cb);

				/**
				 * @fn SampleRate
				 * @brief Taux d'échantillonnage de la capture.
				 * @return Le taux en Hz ; après Open(), celui que le dorsal a réellement pris.
				 */
				int32 SampleRate() const;
				/**
				 * @fn Channels
				 * @brief Nombre de canaux de chaque trame capturée.
				 * @return Le nombre de canaux de la session.
				 */
				int32 Channels() const;
				/**
				 * @fn BackendName
				 * @brief Nom du dorsal de capture en service.
				 * @return « WASAPI », « ALSA », « AAudio », « OHAudio », « getUserMedia » ou « Null » ; chaîne
				 * statique.
				 */
				const char *BackendName() const;

				// Auto-test headless du ring buffer (aucun périphérique requis).
				/**
				 * @fn SelfTest
				 * @brief Auto-test du tampon circulaire, sans périphérique ni fenêtre.
				 * @return true si les écritures et lectures du tampon rendent les valeurs attendues.
				 */
				static bool SelfTest();

				struct Impl; // opaque (défini dans le .cpp) — public pour le backend natif

			private:
				Impl *mImpl = nullptr;
		};

	} // namespace audio
} // namespace nkentseu
