// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkMP3Codec.h
// =============================================================================
// Description :
//   Decodeur MP3 (MPEG-1/2 Layer 3) from scratch, sans dependance.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once
/**
 * @File    NkMP3Codec.h
 *
 * @Reference
 *  ISO/IEC 11172-3 (MPEG-1 audio), ISO/IEC 13818-3 (MPEG-2 audio).
 *  Implementation totalement autonome - aucune dependance externe
 *  (pas de minimp3, pas de libmp3lame, etc.).
 *
 * @Support
 *  - MPEG-1 Layer 3 : sample rates 32/44.1/48 kHz, bitrates 32-320 kbps
 *  - MPEG-2 Layer 3 : sample rates 16/22.05/24 kHz, bitrates 8-160 kbps
 *  - Modes : Mono, Stereo, Joint Stereo (intensity + mid/side), Dual Channel
 *  - Variable Bit Rate (VBR) : supporté (chaque frame independante)
 *  - ID3v1 (debut) et ID3v2 (fin) : detectes et skippes
 *
 * @Output
 *  NkAudioSample float32 normalise dans [-1.0, 1.0] (interleaved par frame).
 *
 * @Status
 *  v1.2 : decodeur Layer 3 complet (port minimp3 CC0, scalaire portable).
 *  Tables Huffman, IMDCT 12/36 + window switching, polyphase synthesis
 *  filter bank et bit reservoir cross-frame sont livres.
 *  Limites connues : MPEG Layer 1 et Layer 2 silencieusement skippes,
 *  pas de SIMD, pas de streaming incremental (buffer complet en RAM),
 *  pas d'API de seek (SeekToFrame / SeekToTime).
 */

#include "NKAudio/NkAudio.h"

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkMP3Codec
		 * @brief Décodeur MP3 (MPEG-1 et MPEG-2 Layer 3) sans dépendance : un fichier MP3 entier en mémoire devient un
		 *        NkAudioSample float32 entrelacé.
		 * @ingroup AudioCodecs
		 * @note Classe sans état : seulement des fonctions statiques. Appelée par NkAudioLoader pour
		 * NkAudioFormat::NK_AudioFormat_MP3.
		 */
		class NKENTSEU_AUDIO_API NkMP3Codec {
			public:
				/**
				 * @fn Decode
				 * @brief Decode un buffer MP3 complet en NkAudioSample (float32 interleaved).
				 * @param data       Pointeur vers le buffer MP3 (peut commencer par ID3v2).
				 * @param size       Taille du buffer en octets.
				 * @param allocator  Allocateur a utiliser pour la sortie.
				 * @return  NkAudioSample valide si OK, vide sinon.
				 */
				static NkAudioSample Decode(const uint8 *data, usize size,
											memory::NkAllocator *allocator = nullptr) noexcept;
		};

	} // namespace audio
} // namespace nkentseu
