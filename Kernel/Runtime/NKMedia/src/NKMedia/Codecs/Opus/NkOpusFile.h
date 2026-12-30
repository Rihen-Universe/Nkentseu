// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE (racine)
// =============================================================================

/**
 * @file NkOpusFile.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La lecture complète d'un fichier .opus (Ogg, RFC 7845) en PCM int16 à 48 kHz.
 * @ingroup MediaModule
 * @note Démultiplexage Ogg (NkMediaDemux), en-tête OpusHead (canaux, pre-skip, gain), décodage paquet par paquet
 *       (NkOpusDecoder), retrait du pre-skip, coupe à la granule finale, gain. L'ancien en-tête annonçait des
 *       « limites v1 » (mono seulement, hybride non décodé) : périmé au 24/12/2026, la stéréo est acceptée et le
 *       décodeur traite l'hybride ; seul le multicanal (plus de 2) est refusé.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKOPUSFILE_H__
#define __NKENTSEU_NKMEDIA_NKOPUSFILE_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkOpusFile
		 * @brief La détection et le décodage complet des fichiers Ogg Opus.
		 * @ingroup MediaModule
		 */
		struct NkOpusFile {
				// Détection rapide : buffer Ogg dont le premier flux est Opus.
				/**
				 * @fn Probe
				 * @brief Dit si un tampon est un Ogg dont le premier flux est Opus.
				 * @param data Le tampon.
				 * @param size Sa taille en octets.
				 * @return true si la première page porte un en-tête OpusHead.
				 */
				static bool Probe(const uint8 *data, usize size);

				// Décode un fichier .opus complet (buffer mémoire) → PCM int16
				// 48 kHz. outChannels = canaux décodés (1 ou 2, entrelacé), outSampleRate =
				// 48000. Renvoie false (et remplit outError si fourni) sur
				// format invalide / stéréo / flux non-Opus.
				/**
				 * @fn Decode
				 * @brief Décode un fichier .opus complet, en mémoire, en PCM int16 à 48 kHz.
				 * @param data Le contenu du fichier.
				 * @param size Sa taille en octets.
				 * @param outPcm Les échantillons, entrelacés en stéréo.
				 * @param outChannels Le nombre de canaux (1 ou 2).
				 * @param outSampleRate La fréquence (48000).
				 * @param outError Si non nul, reçoit la raison d'un échec.
				 * @return false si ce n'est pas un Ogg, s'il n'a aucun paquet, si le premier flux n'est pas Opus, si la
				 *         version d'OpusHead est incompatible, s'il a plus de 2 canaux, si rien n'est décodé ou si le
				 *         pre-skip couvre tout le flux.
				 * @note Le commentaire ci-dessus cite la stéréo parmi les refus : périmé, elle est acceptée.
				 */
				static bool Decode(const uint8 *data, usize size, NkVector<int16> &outPcm, int32 &outChannels,
								   int32 &outSampleRate, NkString *outError = nullptr);

				// Variante fichier (lecture via NKFileSystem).
				/**
				 * @fn DecodeFile
				 * @brief Lit un fichier .opus sur le disque puis le décode comme Decode.
				 * @param path Le chemin du fichier.
				 * @param outPcm Les échantillons, entrelacés en stéréo.
				 * @param outChannels Le nombre de canaux (1 ou 2).
				 * @param outSampleRate La fréquence (48000).
				 * @param outError Si non nul, reçoit la raison d'un échec.
				 * @return false si le fichier ne se lit pas, ou dans les cas de Decode.
				 */
				static bool DecodeFile(const char *path, NkVector<int16> &outPcm, int32 &outChannels,
									   int32 &outSampleRate, NkString *outError = nullptr);

				// Auto-test headless : forge un flux Ogg-Opus minimal en mémoire
				// (OpusHead + OpusTags + 2 trames CELT silence) et vérifie le
				// décodage (960 échantillons après pre-skip + trim granule).
				/**
				 * @fn SelfTest
				 * @brief Forge un Ogg Opus minimal en mémoire (OpusHead, OpusTags, deux trames CELT de silence) et
				 *        vérifie le décodage.
				 * @return true si l'on obtient 960 échantillons après pre-skip et coupe à la granule.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKOPUSFILE_H__
