// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkCeltDecoder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le décodeur de trames CELT (celt_decoder.c, celt_decode_with_ec) : il assemble toutes les briques CELT
 *        jusqu'au PCM.
 * @ingroup MediaModule
 * @note Chaîne : silence, énergie grossière et fine, tf_decode, étalement, plafonds, dynalloc, allocation,
 *       quant_all_bands, anti-effondrement, dénormalisation, IMDCT, recouvrement, désaccentuation. Algorithmes de la
 *       RFC 6716, réécrits. L'ancien en-tête disait « chemin complet mono » : au 24/12/2026 l'allocation décode aussi
 *       la stéréo (intensité, stéréo double) et NkOpusDecoder s'en sert en stéréo.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKCELTDECODER_H__
#define __NKENTSEU_NKMEDIA_NKCELTDECODER_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Opus/NkOpusRange.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkCeltDecoder
		 * @brief Le décodeur CELT d'un flux, avec son état d'une trame à l'autre : énergies précédentes, historique
		 *        de l'anti-effondrement, tampon de synthèse, mémoire de désaccentuation, graine, post-filtre.
		 * @ingroup MediaModule
		 */
		struct NkCeltDecoder {
			public:
				static constexpr int32 kNumBands = 21;
				static constexpr int32 kShortMdctSize = 120; // à 48 kHz
				static constexpr int32 kOverlap = 120;
				static constexpr int32 kMaxChannels = 2;
				static constexpr int32 kDecBufSize = 2048; // tampon de synthèse par canal (overlap-add MDCT)

				// Résultat du décodage d'une trame.
				/**
				 * @struct NkFrameFlags
				 * @brief Ce que le décodage d'une trame signale : silence, transitoire, trame intra.
				 */
				struct NkFrameFlags {
						bool silence = false;
						bool transient = false;
						bool intra = false;
				};

				// (Ré)initialise l'état pour `C` canaux.
				/**
				 * @fn Init
				 * @brief Remet l'état à zéro.
				 * @param C Le nombre de canaux (1 ou 2).
				 */
				void Init(int32 C);

				// Décode UNE trame CELT (données range-codées `data/len`, facteur `LM`) → `pcm` (N*C samples
				// interleaved, N = (1<<LM)*shortMdctSize). Renvoie true si OK. Met à jour l'état interne.
				// `endBand` = dernière bande codée selon la bande passante du TOC (CELT-only :
				// NB→13, WB→17, SWB→19, FB→21 — opus_decoder.c). Décoder 21 bandes sur un
				// paquet WB désynchronise tout le bitstream (bits lus en trop).
				/**
				 * @fn DecodeFrame
				 * @brief Décode une trame CELT seule en PCM et met à jour l'état.
				 * @param data Les données codées de la trame.
				 * @param len Leur taille en octets.
				 * @param LM Le facteur de longueur (0 à 3).
				 * @param pcm N x C échantillons entrelacés, avec N = (1 << LM) x 120.
				 * @param outFlags Si non nul, reçoit les drapeaux de la trame.
				 * @param endBand La dernière bande codée selon la bande passante du TOC (13 en NB, 17 en WB, 19 en
				 *        SWB, 21 en FB) ; hors de 1..21, 21. Décoder 21 bandes sur un paquet WB désynchronise le flux.
				 * @return false si data est nul, si len n'est pas positif, si pcm est nul ou si LM sort de 0..3.
				 */
				bool DecodeFrame(const uint8 *data, int32 len, int32 LM, float32 *pcm, NkFrameFlags *outFlags,
								 int32 endBand = 21);

				// Décode depuis un range decoder PARTAGÉ (mode HYBRIDE : CELT continue
				// après SILK dans le même flux), sur les bandes [start, end). Si accum,
				// AJOUTE au pcm (bande haute par-dessus SILK) au lieu d'écraser.
				// Le silence + post-filtre ne sont lus que si start == 0 (CELT-only).
				/**
				 * @fn DecodeShared
				 * @brief Décode les bandes [start, end) depuis un décodeur à plage partagé (mode hybride : CELT
				 *        continue après SILK dans le même flux).
				 * @param dec Le décodeur à plage, déjà avancé.
				 * @param len La taille de la trame en octets.
				 * @param LM Le facteur de longueur (0 à 3).
				 * @param start La première bande ; le silence et le post-filtre ne sont lus que si elle vaut 0.
				 * @param end La bande qui suit la dernière.
				 * @param pcm N x C échantillons entrelacés.
				 * @param accum true pour ajouter au contenu de pcm (bande haute par-dessus SILK) au lieu de l'écraser.
				 * @param outFlags Si non nul, reçoit les drapeaux de la trame.
				 * @return false si pcm est nul ou si LM sort de 0..3.
				 */
				bool DecodeShared(NkOpusRangeDecoder &dec, int32 len, int32 LM, int32 start, int32 end, float32 *pcm,
								  bool accum, NkFrameFlags *outFlags);

				/**
				 * @fn SelfTest
				 * @brief Code puis décode une trame de silence et vérifie la sortie.
				 * @return true si le décodage donne le résultat attendu.
				 */
				static bool SelfTest();

			private:
				int32 mC = 1;
				float32 mOldEBands[kNumBands * kMaxChannels];				 // énergie (coarse+fine) trame précédente
				float32 mOldLogE[kNumBands * kMaxChannels];					 // historique énergie (anti-collapse)
				float32 mOldLogE2[kNumBands * kMaxChannels];				 // historique énergie -2 (anti-collapse)
				float32 mPreemphMem[kMaxChannels];							 // état deemphasis
				float32 mDecodeMem[(kDecBufSize + kOverlap) * kMaxChannels]; // buffer glissant de synthèse
				uint32 mRng = 0;											 // graine LCG (folding + anti-collapse)
				// État du post-filtre (comb filter CELT), conservé entre trames. La trame N applique
				// les params de la trame N-1 (…Old) sur le 1er sous-bloc puis fond vers les params
				// courants (crossfade). Décodés seulement en CELT-only (start==0).
				int32 mPostfilterPeriod = 0;
				int32 mPostfilterPeriodOld = 0;
				float32 mPostfilterGain = 0.0f;
				float32 mPostfilterGainOld = 0.0f;
				int32 mPostfilterTapset = 0;
				int32 mPostfilterTapsetOld = 0;
				bool mInit = false;
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKCELTDECODER_H__
