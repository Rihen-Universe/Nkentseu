// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkMovWriter.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Écriture d'un fichier QuickTime ou MP4 (ISOBMFF) : une piste vidéo MJPEG et une piste audio PCM facultative.
 * @ingroup MediaModule
 * @note Chaque échantillon vidéo est une image JPEG (codec 'jpeg'). Le fichier contient ftyp, mdat (les données) et
 *       moov (les tables stbl : stsd, stts, stsc, stsz, stco), en boîtes gros-boutistes ; il se lit dans VLC,
 *       QuickTime et les navigateurs. Le démultiplexeur ISOBMFF correspondant est NkMediaDemux.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKMOVWRITER_H__
#define __NKENTSEU_NKMEDIA_NKMOVWRITER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkMovWriter
		 * @brief Écrit un .mov ou un .mp4 : une piste vidéo MJPEG, et une piste audio PCM 16 bits facultative.
		 * @ingroup MediaModule
		 * @note Un seul fil à la fois. Les tables (moov) s'écrivent à Close : un fichier non fermé est illisible.
		 */
		struct NkMovWriter {
			public:
				/**
				 * @fn Open
				 * @brief Ouvre (ou crée) le fichier et écrit ftyp puis le début de mdat.
				 * @param path Chemin du fichier (.mov ou .mp4) ; un fichier existant est vidé puis réécrit.
				 * @param width Largeur des images, en pixels (strictement positive).
				 * @param height Hauteur des images, en pixels (strictement positive).
				 * @param fpsNum Numérateur de la cadence (images par seconde = fpsNum / fpsDen), strictement positif.
				 * @param fpsDen Dénominateur de la cadence, strictement positif.
				 * @return Faux si une dimension ou un terme de la cadence n'est pas strictement positif, ou si le
				 * fichier ne s'ouvre pas ; vrai sinon.
				 */
				bool Open(const char *path, int32 width, int32 height, int32 fpsNum, int32 fpsDen);

				/**
				 * @fn SetAudio
				 * @brief Déclare une piste audio PCM 16 bits petit-boutiste (entrée d'échantillon 'sowt').
				 * @param sampleRate Fréquence d'échantillonnage, en hertz.
				 * @param channels Nombre de canaux entrelacés.
				 * @note À appeler avant le premier WriteAudio, avant ou après Open : la piste n'est décrite qu'à Close.
				 */
				void SetAudio(int32 sampleRate, int32 channels);

				/**
				 * @fn WriteFrame
				 * @brief Écrit une image JPEG déjà encodée comme un échantillon vidéo.
				 * @param data Les octets JPEG ; l'appelant garde la mémoire.
				 * @param size Nombre d'octets de data.
				 * @param keyframe Image-clé (en MJPEG, toutes le sont).
				 * @return Faux si le fichier n'est pas ouvert ou si data est nul ; vrai sinon.
				 */
				bool WriteFrame(const uint8 *data, uint32 size, bool keyframe);

				/**
				 * @fn WriteAudio
				 * @brief Écrit des trames PCM 16 bits entrelacées comme UN bloc audio dans mdat.
				 * @param interleaved Les échantillons, canaux entrelacés ; l'appelant garde la mémoire.
				 * @param frames Nombre de trames (une trame = un échantillon par canal).
				 * @return Faux si le fichier n'est pas ouvert, si interleaved est nul, si frames vaut 0, ou si SetAudio
				 * n'a pas été appelé ; vrai sinon.
				 * @note S'entrelace avec WriteFrame : l'ordre des appels est l'ordre du fichier.
				 */
				bool WriteAudio(const int16 *interleaved, uint32 frames);

				/**
				 * @fn Close
				 * @brief Écrit moov et ses tables, réécrit la taille de mdat, puis ferme le fichier.
				 * @return Faux si le fichier n'était pas ouvert ; vrai sinon.
				 */
				bool Close();

				/**
				 * @fn IsOpen
				 * @brief Dit si un fichier est ouvert en écriture.
				 * @return Vrai entre un Open réussi et Close.
				 */
				bool IsOpen() const {
					return mFile.IsOpen();
				}

				/**
				 * @fn FrameCount
				 * @brief Donne le nombre d'images écrites depuis Open.
				 * @return Le nombre d'échantillons vidéo enregistrés.
				 */
				int32 FrameCount() const {
					return (int32)mSizes.Size();
				}

			private:
				NkFile mFile;
				NkVector<uint32> mSizes;   // taille de chaque échantillon (JPEG)
				NkVector<uint32> mOffsets; // offset absolu de chaque échantillon dans le fichier
				int32 mWidth = 0, mHeight = 0, mFpsNum = 30, mFpsDen = 1;
				nk_int64 mMdatSizePos = 0;
				nk_int64 mMdatStart = 0;

				// Piste audio PCM 'sowt' optionnelle (chunks entrelacés dans mdat).
				int32 mAudioRate = 0; // 0 = pas d'audio
				int32 mAudioChannels = 0;
				NkVector<uint32> mAudioChunkOff;	// offset absolu de chaque chunk audio
				NkVector<uint32> mAudioChunkFrames; // trames PCM par chunk
				uint64 mAudioFrames = 0;			// total de trames PCM
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKMOVWRITER_H__
