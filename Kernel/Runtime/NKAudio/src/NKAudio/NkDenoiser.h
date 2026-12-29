// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkDenoiser.h
// =============================================================================
// Description :
// DÉBRUITAGE + NORMALISATION hors-ligne (from-scratch, zero-STL). Chaîne :
//   passe-haut (DC/rumble) → SOUSTRACTION SPECTRALE (STFT + FFT maison, profil de
//   bruit estimé sur le début) → noise gate (résidu dans les silences) →
//   NORMALISATION crête (auto-gain vers un niveau cible : corrige « volume trop bas »).
// Conçu pour nettoyer un enregistrement micro (NkAudioCapture → WAV). Traite chaque
// canal indépendamment. Pas de temps réel (buffer complet) — usage outil/offline.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKAudio/NkAudioExport.h"

namespace nkentseu {
	namespace audio {

		// Paramètres de débruitage/normalisation.
		/**
		 * @struct NkDenoiseOptions
		 * @brief Réglages du nettoyage : passe-haut, soustraction spectrale, porte de bruit et normalisation de crête,
		 *        chaque étape activable à part.
		 * @ingroup AudioCapture
		 * @note Les durées sont en millisecondes, les niveaux en dB (dBFS pour les seuils et la crête cible).
		 */
		struct NkDenoiseOptions {
				// Passe-haut (DC blocker) : coupe le continu et le rumble basse fréquence.
				bool highPass = true;
				float32 highPassHz = 80.0f;

				// Soustraction spectrale.
				bool spectral = true;
				float32 noiseMs = 400.0f;		// durée initiale supposée « bruit seul » → profil
				float32 overSubtraction = 1.8f; // facteur de sur-soustraction (agressivité)
				float32 spectralFloor = 0.06f;	// plancher (0..1) anti « musical noise »

				// Noise gate (post) : atténue sous un seuil d'enveloppe.
				bool gate = true;
				float32 gateThreshDb = -50.0f; // seuil (dBFS)
				float32 gateFloorDb = -24.0f;  // atténuation appliquée sous le seuil (dB, négatif)
				float32 attackMs = 5.0f;
				float32 releaseMs = 80.0f;

				// Normalisation crête finale (auto-gain) : corrige un volume trop bas.
				bool normalize = true;
				float32 targetPeakDb = -1.0f; // crête cible (dBFS)
				float32 maxGainDb = 30.0f;	  // gain max autorisé (évite d'exploser le bruit résiduel)
		};

		/**
		 * @struct NkDenoiser
		 * @brief Débruite et normalise un enregistrement complet, hors temps réel (par exemple un WAV pris au micro).
		 * @ingroup AudioCapture
		 * @note Seulement des fonctions statiques. Chaque canal est traité indépendamment ; le profil de bruit est pris
		 *       sur le début du signal (NkDenoiseOptions::noiseMs).
		 */
		struct NKENTSEU_AUDIO_API NkDenoiser {
			public:
				// Traite un signal MONO. `out` reçoit `frames` échantillons nettoyés.
				/**
				 * @fn ProcessMono
				 * @brief Nettoie un signal mono : copie l'entrée dans out, puis applique les étapes activées dans opt.
				 * @param in         Échantillons d'entrée (frames valeurs) ; non modifiés.
				 * @param frames     Nombre d'échantillons.
				 * @param sampleRate Taux d'échantillonnage en Hz.
				 * @param out        Reçoit frames échantillons nettoyés (redimensionné par la fonction).
				 * @param opt        Étapes et réglages du nettoyage.
				 * @return false si in est nul, ou si frames ou sampleRate n'est pas positif ; true sinon.
				 */
				static bool ProcessMono(const float32 *in, int32 frames, int32 sampleRate, NkVector<float32> &out,
										const NkDenoiseOptions &opt = NkDenoiseOptions{});

				// Traite un signal INTERLEAVED (channels canaux), canal par canal.
				/**
				 * @fn Process
				 * @brief Nettoie un signal entrelacé, canal par canal, avec ProcessMono().
				 * @param interleaved Échantillons entrelacés (frames * channels valeurs) ; non modifiés.
				 * @param frames      Nombre de trames (un échantillon par canal).
				 * @param channels    Nombre de canaux.
				 * @param sampleRate  Taux d'échantillonnage en Hz.
				 * @param out         Reçoit frames * channels échantillons entrelacés nettoyés.
				 * @param opt         Étapes et réglages du nettoyage, les mêmes pour chaque canal.
				 * @return false si une entrée est invalide ou si un canal échoue ; true sinon.
				 */
				static bool Process(const float32 *interleaved, int32 frames, int32 channels, int32 sampleRate,
									NkVector<float32> &out, const NkDenoiseOptions &opt = NkDenoiseOptions{});

				// Auto-test headless : bruit blanc + sinus → le plancher de bruit chute, le sinus survit.
				/**
				 * @fn SelfTest
				 * @brief Auto-test sans fenêtre : un sinus noyé dans un bruit blanc garde son sinus et perd son bruit,
				 * et un signal faible est remonté par la normalisation.
				 * @return true si les trois mesures passent (niveau efficace du bruit de queue baissé de plus de 30 %,
				 *         celui du sinus gardé à plus de 50 %, crête remontée au-dessus de 0,5).
				 */
				static bool SelfTest();
		};

	} // namespace audio
} // namespace nkentseu
