// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkMediaDemux.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Brique 2 de NKMedia : extraire les paquets encodés de la première piste audio d'un fichier.
 * @ingroup MediaModule
 * @note MP4 (ISOBMFF) : les échantillons se reconstruisent par les tables stbl (stsz, stco, co64, stsc, stts) et
 *       mdhd. WebM (Matroska) : les SimpleBlock et Block des Clusters. OGG : les paquets du premier flux, en-têtes du
 *       codec compris. Les paquets sont l'entrée des décodeurs AAC et Opus.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKMEDIADEMUX_H__
#define __NKENTSEU_NKMEDIA_NKMEDIADEMUX_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMedia/NkMediaProbe.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkMediaPacket
		 * @brief Un paquet encodé : sa place dans le contenu d'origine (sans copie) et son horodatage.
		 * @ingroup MediaModule
		 * @note offset et size désignent des octets du contenu passé à NkMediaDemux : il doit rester vivant tant
		 *       qu'on lit les paquets.
		 */
		struct NkMediaPacket {
				usize offset = 0;			// position dans le buffer source
				usize size = 0;				// taille en octets
				int64 timestampMs = 0;		// horodatage approx (ms depuis le début)
				int64 granule = -1;			// OGG : granulepos de la page où le paquet se termine
											// (dernier paquet complet de la page), -1 sinon
				int64 discardPaddingNs = 0; // WebM : DiscardPadding (0x75A2) du BlockGroup —
											// nanosecondes à JETER en FIN de bloc décodé
											// (padding d'encodeur du dernier paquet Opus)
		};

		/**
		 * @struct NkMediaDemux
		 * @brief Extrait les paquets audio encodés d'un fichier MP4, WebM ou OGG (fonctions statiques).
		 * @ingroup MediaModule
		 */
		struct NkMediaDemux {
			public:
				/**
				 * @fn ExtractAudioPackets
				 * @brief Extrait les paquets de la première piste audio d'un fichier déjà en mémoire.
				 * @param data Le fichier entier ; les paquets rendus désignent ces octets, qui doivent rester vivants.
				 * @param size Nombre d'octets de data.
				 * @param info Le résultat de NkMediaProbe::Probe sur ce même contenu (il donne le conteneur).
				 * @param out Reçoit les paquets, dans l'ordre du fichier.
				 * @return Faux si data est vide, si le conteneur n'est ni MP4, ni WebM, ni OGG (WAV, MP3 et FLAC se
				 * lisent par NKAudio), ou si l'extraction échoue ; vrai sinon.
				 */
				static bool ExtractAudioPackets(const uint8 *data, usize size, const NkMediaInfo &info,
												NkVector<NkMediaPacket> &out);

				/**
				 * @fn ExtractAudioPacketsFile
				 * @brief Lit un fichier, l'analyse (NkMediaProbe::Probe), puis en extrait les paquets audio.
				 * @param path Chemin du fichier.
				 * @param outBytes Reçoit le contenu du fichier ; à garder vivant, les paquets pointent dedans.
				 * @param outInfo Reçoit le conteneur et les pistes.
				 * @param out Reçoit les paquets de la première piste audio.
				 * @return Faux si le fichier est vide ou illisible, si son conteneur n'est pas reconnu ou si
				 * l'extraction échoue ; vrai sinon.
				 */
				static bool ExtractAudioPacketsFile(const char *path, NkVector<nk_uint8> &outBytes,
													NkMediaInfo &outInfo, NkVector<NkMediaPacket> &out);

				/**
				 * @fn SelfTest
				 * @brief Banc du module : lecture des entiers variables EBML et des entiers gros-boutistes de 32 et 64
				 * bits.
				 * @return Vrai si tout est conforme.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKMEDIADEMUX_H__
