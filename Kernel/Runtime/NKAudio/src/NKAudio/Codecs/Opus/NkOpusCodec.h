// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkOpusCodec.h
// =============================================================================
// Description :
//   Decodeur Opus (.opus / Ogg-Opus, RFC 6716 + 7845) pour NKAudio.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once
/**
 * @File    NkOpusCodec.h
 *
 * @Architecture
 *  Fine couche d'adaptation au-dessus du decodeur Opus from-scratch de
 *  NKMedia (media::NkOpusFile) : demux Ogg + OpusHead (pre-skip, gain) +
 *  decodage SILK/CELT paquet-par-paquet -> PCM int16 48 kHz, converti ici
 *  en NkAudioSample float32 normalise (pipeline NKAudio standard).
 *
 * @Limites (V1, heritees du decodeur NKMedia)
 *  - Mono uniquement (un fichier stereo est refuse proprement).
 *  - Mode hybride SILK+CELT (configs TOC 12-15) refuse proprement.
 *
 * @Output
 *  NkAudioSample interleaved float32 normalise, 48 kHz.
 */

#include "NKAudio/NkAudio.h"

namespace nkentseu {
	namespace audio {

		/**
		 * @class NkOpusCodec
		 * @brief Décodeur Opus (fichier .opus, Ogg-Opus) : adapte le décodeur de NKMedia et rend un NkAudioSample
		 * float32 entrelacé à 48 kHz.
		 * @ingroup AudioCodecs
		 * @note Classe sans état : seulement des fonctions statiques. Limites héritées de NKMedia : mono seulement,
		 * mode hybride SILK+CELT refusé.
		 */
		class NKENTSEU_AUDIO_API NkOpusCodec {
			public:
				/**
				 * @fn Decode
				 * @brief Decode un buffer .opus (Ogg-Opus) complet en NkAudioSample.
				 * @param data       Debut du fichier ("OggS" + flux OpusHead).
				 * @param size       Taille du buffer en octets.
				 * @param allocator  Allocateur pour le buffer de sortie
				 *                   (nullptr = allocateur global par defaut).
				 * @return  NkAudioSample valide si decode OK, vide sinon.
				 */
				static NkAudioSample Decode(const uint8 *data, usize size,
											memory::NkAllocator *allocator = nullptr) noexcept;
		};

	} // namespace audio
} // namespace nkentseu
