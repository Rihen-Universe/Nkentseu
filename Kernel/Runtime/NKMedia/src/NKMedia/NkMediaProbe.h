// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkMediaProbe.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Brique 1 de NKMedia : reconnaître le conteneur d'un fichier et lister ses pistes, sans rien décoder.
 * @ingroup MediaModule
 * @note Conteneurs reconnus : MP4 (ISOBMFF), WebM (Matroska, EBML), WAV, OGG, MP3, FLAC. Les boîtes ISOBMFF et les
 *       éléments EBML sont lus par des analyseurs écrits ici, sans bibliothèque externe. Feuille de route : ROADMAP.md.
 */

/**
 * @defgroup MediaModule Module NKMedia
 * @brief Conteneurs et codecs audio, vidéo et documents (PDF, EPUB, LaTeX, pages web), écrits sans bibliothèque
 *        externe ni bibliothèque standard.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKMEDIAPROBE_H__
#define __NKENTSEU_NKMEDIA_NKMEDIAPROBE_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace media {

		/**
		 * @enum NkMediaContainer
		 * @brief Le format de conteneur d'un fichier multimédia, reconnu par ses premiers octets.
		 * @ingroup MediaModule
		 */
		enum class NkMediaContainer {
			NK_MediaContainer_Unknown,
			NK_MediaContainer_MP4,	// ISOBMFF (mp4/m4a/mov)
			NK_MediaContainer_WebM, // Matroska/WebM (EBML)
			NK_MediaContainer_WAV,
			NK_MediaContainer_OGG,
			NK_MediaContainer_MP3,
			NK_MediaContainer_FLAC
		};

		/**
		 * @enum NkMediaTrackType
		 * @brief La nature d'une piste : audio, vidéo, ou inconnue.
		 * @ingroup MediaModule
		 */
		enum class NkMediaTrackType { NK_MediaTrackType_Unknown, NK_MediaTrackType_Audio, NK_MediaTrackType_Video };

		/**
		 * @struct NkMediaTrack
		 * @brief Une piste (audio ou vidéo) telle que l'en-tête du conteneur la décrit : codec et paramètres.
		 * @ingroup MediaModule
		 * @note Les champs audio (sampleRate, channels) et vidéo (width, height) restent à 0 quand ils ne s'appliquent
		 *       pas à la piste.
		 */
		struct NkMediaTrack {
				NkMediaTrackType type = NkMediaTrackType::NK_MediaTrackType_Unknown;
				NkString codec;		  // "aac","opus","vorbis","vp8","vp9","h264","pcm","mp3",...
				int32 sampleRate = 0; // audio (Hz)
				int32 channels = 0;	  // audio
				int32 width = 0;	  // vidéo
				int32 height = 0;	  // vidéo
				// PCM (codec=="pcm", fourcc twos/sowt/lpcm) uniquement : profondeur (8/16/24/32) et
				// boutisme des échantillons. "twos" = big-endian, "sowt"/"lpcm" = little-endian.
				int32 bitsPerSample = 0;
				bool pcmBigEndian = false;
				// EBML (Matroska/WebM) : CodecPrivate de la piste, tel quel. Pour l'Opus c'est la
				// structure OpusHead (RFC 7845 §5.1 : magic + version + canaux + PRE-SKIP + taux
				// d'origine + gain) — indispensable au pre-skip exact du décodage.
				NkVector<nk_uint8> codecPrivate;
		};

		/**
		 * @struct NkMediaInfo
		 * @brief Ce que NkMediaProbe a trouvé dans un fichier : son conteneur et ses pistes.
		 * @ingroup MediaModule
		 */
		struct NkMediaInfo {
				NkMediaContainer container = NkMediaContainer::NK_MediaContainer_Unknown;
				NkVector<NkMediaTrack> tracks;

				/**
				 * @fn ContainerName
				 * @brief Donne le nom lisible du conteneur (« MP4 », « WebM », ...).
				 * @return Une chaîne constante, statique : l'appelant ne la libère pas.
				 */
				const char *ContainerName() const;

				/**
				 * @fn FirstAudio
				 * @brief Cherche la première piste audio.
				 * @return Un pointeur dans tracks, valable tant que tracks ne change pas ; nullptr s'il n'y en a
				 * aucune.
				 */
				const NkMediaTrack *FirstAudio() const;

				/**
				 * @fn FirstVideo
				 * @brief Cherche la première piste vidéo.
				 * @return Un pointeur dans tracks, valable tant que tracks ne change pas ; nullptr s'il n'y en a
				 * aucune.
				 */
				const NkMediaTrack *FirstVideo() const;
		};

		/**
		 * @struct NkMediaProbe
		 * @brief Reconnaît le conteneur d'un fichier multimédia et en décrit les pistes (fonctions statiques).
		 * @ingroup MediaModule
		 */
		struct NkMediaProbe {
			public:
				/**
				 * @fn Probe
				 * @brief Analyse un contenu déjà en mémoire : conteneur, puis pistes.
				 * @param data Les octets du fichier ; l'en-tête suffit, le fichier entier donne plus de pistes.
				 * @param size Nombre d'octets de data.
				 * @param out Reçoit le conteneur et les pistes (la liste est vidée d'abord).
				 * @return Faux si le conteneur n'est pas reconnu ; vrai sinon, même quand aucune piste n'a été lue (MP3
				 * et FLAC n'ont pas encore de lecture détaillée).
				 */
				static bool Probe(const uint8 *data, usize size, NkMediaInfo &out);

				/**
				 * @fn ProbeFile
				 * @brief Lit un fichier en entier (NKFileSystem), puis l'analyse comme Probe.
				 * @param path Chemin du fichier.
				 * @param out Reçoit le conteneur et les pistes.
				 * @return Faux si le fichier est vide ou illisible, ou si son conteneur n'est pas reconnu ; vrai sinon.
				 */
				static bool ProbeFile(const char *path, NkMediaInfo &out);

				/**
				 * @fn DetectContainer
				 * @brief Reconnaît le conteneur à ses octets magiques, sans lire les pistes.
				 * @param data Les premiers octets du fichier.
				 * @param size Nombre d'octets de data.
				 * @return Le conteneur reconnu, ou NkMediaContainer::NK_MediaContainer_Unknown.
				 */
				static NkMediaContainer DetectContainer(const uint8 *data, usize size);

				/**
				 * @fn SelfTest
				 * @brief Banc du module, sans fenêtre : octets magiques des conteneurs et entiers variables EBML.
				 * @return Vrai si tout est conforme.
				 */
				static bool SelfTest();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKMEDIAPROBE_H__
