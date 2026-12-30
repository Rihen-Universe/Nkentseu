// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkAviWriter.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Écriture d'un fichier AVI (RIFF) à partir d'images déjà encodées, avec un flux audio PCM facultatif.
 * @ingroup MediaModule
 * @note Les images arrivent déjà encodées (BGR brut en DIB, JPEG pour MJPEG, ou un autre codec) avec le FourCC de
 *       leur codec. Le muxer écrit l'en-tête RIFF (hdrl, strl), la liste movi, l'index idx1, et réécrit les tailles
 *       à la fermeture. Référence : spécification AVI/RIFF (Microsoft) et OpenDML.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAVIWRITER_H__
#define __NKENTSEU_NKMEDIA_NKAVIWRITER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace media {

		/**
		 * @fn NkFourCC
		 * @brief Empaquette quatre caractères ASCII en un FourCC, petit-boutiste ('M','J','P','G' donne 'GPJM' en
		 * mémoire).
		 * @param a Premier caractère (octet de poids faible).
		 * @param b Deuxième caractère.
		 * @param c Troisième caractère.
		 * @param d Quatrième caractère (octet de poids fort).
		 * @return Le FourCC sur 32 bits.
		 */
		constexpr uint32 NkFourCC(char a, char b, char c, char d) {
			return (uint32)(uint8)a | ((uint32)(uint8)b << 8) | ((uint32)(uint8)c << 16) | ((uint32)(uint8)d << 24);
		}

		// biCompression courants.
		constexpr uint32 kAviCompressionRGB = 0; // BI_RGB (BGR brut, bas-en-haut)

		/**
		 * @fn NkAviCompressionMJPG
		 * @brief Donne la valeur biCompression de MJPEG (le FourCC 'MJPG').
		 * @return NkFourCC('M', 'J', 'P', 'G').
		 */
		inline uint32 NkAviCompressionMJPG() {
			return NkFourCC('M', 'J', 'P', 'G');
		}

		/**
		 * @struct NkAviWriter
		 * @brief Écrit un fichier .avi : un flux vidéo d'images déjà encodées, et un flux audio PCM 16 bits facultatif.
		 * @ingroup MediaModule
		 * @note Un seul fil à la fois. L'ordre des données dans le fichier est l'ordre des appels.
		 */
		struct NkAviWriter {
			public:
				/**
				 * @fn SetAudio
				 * @brief Déclare un second flux, audio PCM 16 bits (WAVE_FORMAT_PCM, blocs '01wb').
				 * @param sampleRate Fréquence d'échantillonnage, en hertz ; 0 pour aucun audio.
				 * @param channels Nombre de canaux entrelacés ; 0 pour aucun audio.
				 * @note À appeler AVANT Open : l'en-tête déclare les flux.
				 */
				void SetAudio(int32 sampleRate, int32 channels);

				/**
				 * @fn Open
				 * @brief Ouvre (ou crée) le fichier et écrit l'en-tête AVI.
				 * @param path Chemin du fichier ; un fichier existant est vidé puis réécrit.
				 * @param width Largeur des images, en pixels (strictement positive).
				 * @param height Hauteur des images, en pixels (strictement positive).
				 * @param fpsNum Numérateur de la cadence (images par seconde = fpsNum / fpsDen).
				 * @param fpsDen Dénominateur de la cadence (strictement positif).
				 * @param fourccHandler FourCC du codec du flux vidéo (0 pour du brut DIB, NkAviCompressionMJPG() pour
				 * MJPEG).
				 * @param biCompression Valeur biCompression de l'en-tête d'image (kAviCompressionRGB ou le FourCC du
				 * codec).
				 * @param bitCount Bits par pixel (24 pour du BGR brut ou du MJPEG).
				 * @return Faux si width, height ou fpsDen n'est pas strictement positif, ou si le fichier ne s'ouvre
				 * pas ; vrai sinon.
				 */
				bool Open(const char *path, int32 width, int32 height, int32 fpsNum, int32 fpsDen, uint32 fourccHandler,
						  uint32 biCompression, int32 bitCount);

				/**
				 * @fn WriteFrame
				 * @brief Écrit une image déjà encodée, dans un bloc '00dc' (compressé) ou '00db' (brut DIB).
				 * @param data Les octets de l'image ; l'appelant garde la mémoire.
				 * @param size Nombre d'octets de data.
				 * @param keyframe Vrai pour une image-clé (toutes le sont en MJPEG et en brut).
				 * @return Faux si le fichier n'est pas ouvert ou si data est nul ; vrai sinon.
				 */
				bool WriteFrame(const uint8 *data, uint32 size, bool keyframe);

				/**
				 * @fn WriteAudio
				 * @brief Écrit un bloc audio '01wb' : PCM 16 bits entrelacé, octets bruts déjà petit-boutistes.
				 * @param data Les octets PCM ; l'appelant garde la mémoire.
				 * @param size Nombre d'octets de data.
				 * @return Faux si le fichier n'est pas ouvert, si data est nul, si size vaut 0, ou si SetAudio n'a pas
				 * été appelé avant Open ; vrai sinon.
				 * @note S'entrelace avec WriteFrame : l'ordre des appels est l'ordre du fichier.
				 */
				bool WriteAudio(const uint8 *data, uint32 size);

				/**
				 * @fn Close
				 * @brief Écrit l'index idx1, réécrit toutes les tailles de l'en-tête, puis ferme le fichier.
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
				 * @return Le nombre d'appels réussis à WriteFrame.
				 */
				int32 FrameCount() const {
					return mFrameCount;
				}

			private:
				struct IndexEntry {
						uint32 ckid;
						uint32 flags;
						uint32 offset; // relatif au FourCC 'movi'
						uint32 length;
				};

				NkFile mFile;
				NkVector<IndexEntry> mIndex;
				int32 mWidth = 0, mHeight = 0;
				int32 mFrameCount = 0;
				uint32 mMaxChunk = 0;
				uint32 mChunkId = 0;

				// Flux audio PCM optionnel (chunks '01wb').
				int32 mAudioRate = 0; // 0 = pas d'audio
				int32 mAudioChannels = 0;
				uint32 mAudioChunkId = 0;
				uint64 mAudioBytes = 0; // total d'octets PCM écrits
				uint32 mAudioMaxChunk = 0;
				int32 mAudioChunkCount = 0;

				// Positions à rapiécer.
				nk_int64 mRiffSizePos = 0;
				nk_int64 mAvihTotalFramesPos = 0;
				nk_int64 mAvihBufSizePos = 0;
				nk_int64 mStrhLengthPos = 0;
				nk_int64 mStrhBufSizePos = 0;
				nk_int64 mAudioStrhLengthPos = 0;
				nk_int64 mAudioStrhBufSizePos = 0;
				nk_int64 mMoviListSizePos = 0;
				nk_int64 mMoviBasePos = 0; // position du FourCC 'movi'

				void PutU32(uint32 v);
				void PutU16(uint16 v);
				void PutBytes(const void *p, usize n);
				void PatchU32(nk_int64 pos, uint32 v);
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAVIWRITER_H__
