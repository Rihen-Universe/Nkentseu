// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkVideoWriter.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Création d'une vidéo à partir d'images RGB ou RGBA : encodage puis mise en conteneur, sans dépendance externe.
 * @ingroup MediaModule
 * @note Les images rendues deviennent un fichier lisible par les lecteurs courants (VLC, navigateurs). Codecs : BGR
 *       brut, MJPEG (le JPEG de NKImage), MPEG-1. Conteneurs : AVI, MOV ou MP4, ou flux élémentaire (.m1v).
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKVIDEOWRITER_H__
#define __NKENTSEU_NKMEDIA_NKVIDEOWRITER_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Video/NkVideoTypes.h"
#include "NKMedia/Video/Containers/NkAviWriter.h"
#include "NKMedia/Video/Containers/NkMovWriter.h"
#include "NKMedia/Codecs/Video/Mpeg1/NkMpeg1Encoder.h"

namespace nkentseu {
	namespace media {

		/**
		 * @enum NkVideoCodec
		 * @brief Le codec des images écrites par NkVideoWriter.
		 * @ingroup MediaModule
		 */
		enum class NkVideoCodec {
			NK_VideoCodec_Raw_BGR, // non compressé (DIB) — gros fichiers, qualité parfaite
			NK_VideoCodec_MJPEG,   // Motion-JPEG (chaque trame = JPEG, via NKImage) — compressé, universel
			NK_VideoCodec_MPEG1,   // MPEG-1 Video (vrai codec DCT, I-frames) → flux élémentaire .m1v
		};

		/**
		 * @enum NkVideoContainer
		 * @brief Le conteneur du fichier écrit par NkVideoWriter.
		 * @ingroup MediaModule
		 */
		enum class NkVideoContainer {
			NK_VideoContainer_AVI,		  // RIFF — implémenté (RAW + MJPEG)
			NK_VideoContainer_MOV,		  // QuickTime/MP4 (ISOBMFF) — implémenté (MJPEG)
			NK_VideoContainer_Elementary, // flux élémentaire brut (MPEG-1 → .m1v)
		};

		// (NkVideoInputFormat est défini dans NkVideoTypes.h.)

		/**
		 * @struct NkVideoConfig
		 * @brief Les réglages de NkVideoWriter::Open : dimensions, cadence, codec, conteneur, qualité, audio
		 * facultatif.
		 * @ingroup MediaModule
		 */
		struct NkVideoConfig {
				int32 width = 0;
				int32 height = 0;
				int32 fpsNum = 30; // fps = fpsNum / fpsDen
				int32 fpsDen = 1;
				NkVideoCodec codec = NkVideoCodec::NK_VideoCodec_MJPEG;
				NkVideoContainer container = NkVideoContainer::NK_VideoContainer_AVI;
				int32 quality = 90; // qualité MJPEG (1..100)

				// Piste audio PCM s16 entrelacé (optionnelle) — 0 = vidéo muette.
				// Supportée par AVI (flux '01wb' WAVE_FORMAT_PCM) et MOV/MP4 ('sowt').
				// Non supportée par NK_VideoContainer_Elementary/MPEG1 (Open échoue si demandée).
				int32 audioSampleRate = 0;
				int32 audioChannels = 0;
		};

		/**
		 * @class NkVideoWriter
		 * @brief Écrit une vidéo image par image : chaque image est encodée puis placée dans le conteneur choisi.
		 * @ingroup MediaModule
		 * @note Un seul fil à la fois. Un objet ne sert qu'à un fichier à la fois (Open échoue s'il est déjà ouvert).
		 */
		class NkVideoWriter {
			public:
				/**
				 * @fn Open
				 * @brief Ouvre le fichier de sortie et écrit ses en-têtes.
				 * @param path Chemin du fichier ; un fichier existant est remplacé.
				 * @param cfg Les réglages : dimensions strictement positives, codec, conteneur, qualité, audio.
				 * @return Faux si l'objet est déjà ouvert, si une dimension n'est pas strictement positive, si de
				 * l'audio est demandé en MPEG-1 ou en flux élémentaire, ou si le fichier ne s'ouvre pas ; vrai sinon.
				 */
				bool Open(const char *path, const NkVideoConfig &cfg);

				/**
				 * @fn WriteFrame
				 * @brief Encode une image et l'écrit dans le conteneur.
				 * @param pixels width x height pixels, lignes de haut en bas, dans la disposition fmt ; l'appelant
				 * garde la mémoire.
				 * @param fmt La disposition des pixels (NK_VideoInputFormat_RGB24, NK_VideoInputFormat_RGBA32 ou
				 * NK_VideoInputFormat_BGR24).
				 * @return Faux si l'objet n'est pas ouvert, si pixels est nul, ou si l'encodage ou l'écriture échoue ;
				 * vrai sinon.
				 */
				bool WriteFrame(const uint8 *pixels, NkVideoInputFormat fmt);

				/**
				 * @fn AddAudioSamples
				 * @brief Ajoute des échantillons audio PCM 16 bits entrelacés.
				 * @param interleaved Les échantillons, canaux entrelacés ; l'appelant garde la mémoire.
				 * @param frameCount Nombre de trames (une trame = audioChannels échantillons).
				 * @return Faux si l'objet n'est pas ouvert, si interleaved est nul, si frameCount vaut 0, ou si la
				 *         configuration d'Open n'avait pas d'audio ; vrai sinon.
				 * @note S'appelle en flux, entre les WriteFrame (en général une image, puis sampleRate / fps trames
				 * audio).
				 */
				bool AddAudioSamples(const int16 *interleaved, usize frameCount);

				/**
				 * @fn Close
				 * @brief Termine le fichier (index et tailles) et le ferme.
				 * @return Faux si l'objet n'était pas ouvert ; vrai sinon.
				 */
				bool Close();

				/**
				 * @fn IsOpen
				 * @brief Dit si un fichier est ouvert en écriture.
				 * @return Vrai entre un Open réussi et Close.
				 */
				bool IsOpen() const {
					return mOpen;
				}

				/**
				 * @fn FrameCount
				 * @brief Donne le nombre d'images écrites depuis Open.
				 * @return Le compte du codec ou du conteneur actif (MPEG-1, MOV ou AVI).
				 */
				int32 FrameCount() const {
					if (mCfg.codec == NkVideoCodec::NK_VideoCodec_MPEG1)
						return mMpeg1.FrameCount();
					return (mCfg.container == NkVideoContainer::NK_VideoContainer_MOV) ? mMov.FrameCount()
																					   : mAvi.FrameCount();
				}

			private:
				NkAviWriter mAvi;
				NkMovWriter mMov;
				NkMpeg1Encoder mMpeg1;
				NkVideoConfig mCfg;
				bool mOpen = false;

				// Écrit une trame déjà encodée vers le conteneur actif.
				bool WriteEncoded(const uint8 *data, uint32 size, uint32 chunkKind);

				// Buffers de travail réutilisés entre trames (évite les alloc par frame).
				uint8 *mScratch = nullptr; // conversion BGR / bottom-up
				usize mScratchCap = 0;

				bool EnsureScratch(usize n);
				bool WriteFrameRaw(const uint8 *pixels, NkVideoInputFormat fmt);
				bool WriteFrameMjpeg(const uint8 *pixels, NkVideoInputFormat fmt);
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKVIDEOWRITER_H__
