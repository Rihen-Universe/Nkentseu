// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkMp4H264Writer.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Écriture d'un fichier MP4 (ISOBMFF) : une piste vidéo H.264, des pistes audio PCM et des sous-titres.
 * @ingroup MediaModule
 * @note Le fichier contient ftyp (isom, avc1), mdat (des NAL préfixées par leur longueur sur 4 octets) et moov :
 *       l'entrée d'échantillon 'avc1', la boîte 'avcC' (SPS et PPS) et les tables stbl (stsd, stts, stsc, stsz, stco,
 *       stss). Boîtes gros-boutistes ; le fichier se lit dans VLC, QuickTime et les navigateurs.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKMP4H264WRITER_H__
#define __NKENTSEU_NKMEDIA_NKMP4H264WRITER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkMp4H264Writer
		 * @brief Écrit un .mp4 : une piste vidéo H.264 (avc1), des pistes audio PCM (une par langue) et des pistes de
		 *        sous-titres texte 3GPP.
		 * @ingroup MediaModule
		 * @note Un seul fil à la fois. L'audio et les sous-titres sont gardés en mémoire et écrits à Close.
		 */
		struct NkMp4H264Writer {
			public:
				/**
				 * @fn Open
				 * @brief Ouvre (ou crée) le fichier et écrit ftyp puis le début de mdat.
				 * @param path Chemin du fichier (.mp4 ou .mov) ; un fichier existant est vidé puis réécrit.
				 * @param width Largeur des images, en pixels (strictement positive).
				 * @param height Hauteur des images, en pixels (strictement positive).
				 * @param fpsNum Numérateur de la cadence (images par seconde = fpsNum / fpsDen), strictement positif.
				 * @param fpsDen Dénominateur de la cadence, strictement positif.
				 * @return Faux si une dimension ou un terme de la cadence n'est pas strictement positif, ou si le
				 * fichier ne s'ouvre pas ; vrai sinon.
				 */
				bool Open(const char *path, int32 width, int32 height, int32 fpsNum, int32 fpsDen);

				/**
				 * @fn SetSps
				 * @brief Donne le SPS de la boîte avcC.
				 * @param data Les octets du NAL SPS, en-tête de NAL compris, SANS code de début ; copiés.
				 * @param size Nombre d'octets de data (au moins 4, sinon Close échoue).
				 */
				void SetSps(const uint8 *data, uint32 size);

				/**
				 * @fn SetPps
				 * @brief Donne le PPS de la boîte avcC.
				 * @param data Les octets du NAL PPS, en-tête de NAL compris, SANS code de début ; copiés.
				 * @param size Nombre d'octets de data.
				 */
				void SetPps(const uint8 *data, uint32 size);

				/**
				 * @fn WriteSample
				 * @brief Écrit un échantillon vidéo : des NAL VCL préfixées chacune par sa longueur (4 octets,
				 * gros-boutiste).
				 * @param data Les octets de l'échantillon ; l'appelant garde la mémoire.
				 * @param size Nombre d'octets de data.
				 * @param sync Vrai pour une image-clé (IDR) : elle est listée dans stss.
				 * @return Faux si le fichier n'est pas ouvert ou si data est nul ; vrai sinon.
				 */
				bool WriteSample(const uint8 *data, uint32 size, bool sync);

				/**
				 * @fn AddAudioTrack
				 * @brief Ajoute une piste audio PCM 16 bits petit-boutiste ('sowt').
				 * @param sampleRate Fréquence d'échantillonnage, en hertz (strictement positive).
				 * @param channels Nombre de canaux entrelacés (strictement positif).
				 * @param lang3 Code de langue ISO 639-2 (« fre », « eng », « spa »...) ; nullptr donne « und ».
				 * @return L'indice de la nouvelle piste audio, ou -1 si sampleRate ou channels n'est pas strictement
				 * positif.
				 * @note Plusieurs pistes audio forment un choix de langue (même alternate_group). Leur nombre n'a pas
				 * de borne.
				 */
				int32 AddAudioTrack(int32 sampleRate, int32 channels, const char *lang3);

				/**
				 * @fn AppendAudioPcm
				 * @brief Ajoute des trames PCM entrelacées à une piste audio ; elles sont gardées en mémoire jusqu'à
				 * Close.
				 * @param trackIdx Indice rendu par AddAudioTrack ; un indice hors bornes est ignoré.
				 * @param interleaved Les échantillons, canaux entrelacés ; copiés.
				 * @param frames Nombre de trames (une trame = un échantillon par canal).
				 */
				void AppendAudioPcm(int32 trackIdx, const int16 *interleaved, uint32 frames);

				/**
				 * @fn AddSubtitleTrack
				 * @brief Ajoute une piste de sous-titres texte 3GPP ('tx3g').
				 * @param lang3 Code de langue ISO 639-2 ; nullptr donne « und ».
				 * @return L'indice de la nouvelle piste de sous-titres.
				 */
				int32 AddSubtitleTrack(const char *lang3);

				/**
				 * @fn AddSubtitle
				 * @brief Place un sous-titre sur une piste, de startMs pendant durMs.
				 * @param trackIdx Indice rendu par AddSubtitleTrack ; un indice hors bornes est ignoré.
				 * @param utf8 Le texte, en UTF-8 ; copié. Un pointeur nul est ignoré.
				 * @param startMs Début d'affichage, en millisecondes depuis le début du film.
				 * @param durMs Durée d'affichage, en millisecondes.
				 */
				void AddSubtitle(int32 trackIdx, const char *utf8, uint32 startMs, uint32 durMs);

				/**
				 * @fn Close
				 * @brief Écrit l'audio et les sous-titres gardés en mémoire, puis moov et ses tables, et ferme le
				 * fichier.
				 * @return Faux si le fichier n'était pas ouvert, ou si le SPS (au moins 4 octets) ou le PPS manque ;
				 * vrai sinon.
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
				 * @brief Donne le nombre d'échantillons vidéo écrits depuis Open.
				 * @return Le nombre d'appels réussis à WriteSample.
				 */
				int32 FrameCount() const {
					return (int32)mSizes.Size();
				}

				/**
				 * @fn HasParameterSets
				 * @brief Dit si le SPS et le PPS ont été donnés.
				 * @return Vrai si les deux sont non vides.
				 */
				bool HasParameterSets() const {
					return mSps.Size() > 0 && mPps.Size() > 0;
				}

			private:
				// Piste audio PCM : format + langue + buffer d'échantillons (rempli en cours d'écriture).
				struct AudioTrk {
						int32 rate = 0, channels = 0;
						uint16 lang = 0x55C4;  // code compact mdhd (best-effort ISO-639-2)
						char langStr[24] = {}; // tag BCP-47 complet (elng) — sans restriction
						NkVector<uint8> pcm;
						uint32 offset = 0, frames = 0; // remplis à Close()
				};

				// Piste sous-titres 'tx3g' : échantillons texte (avec trous vides) construits à la volée.
				struct SubTrk {
						uint16 lang = 0x55C4;
						char langStr[24] = {};
						NkVector<uint8> data;	// concat des échantillons [u16 len][texte]
						NkVector<uint32> sizes; // taille de chaque échantillon
						NkVector<uint32> durs;	// durée (ms) de chaque échantillon
						uint32 offset = 0;		// offset du bloc dans mdat (à Close)
						uint32 lastEndMs = 0;	// fin du dernier sous-titre placé
				};

				NkFile mFile;
				NkVector<uint32> mSizes;   // taille de chaque échantillon
				NkVector<uint32> mOffsets; // offset absolu de chaque échantillon
				NkVector<uint8> mSync;	   // 1 = échantillon synchro (IDR)
				NkVector<uint8> mSps, mPps;
				int32 mWidth = 0, mHeight = 0, mFpsNum = 30, mFpsDen = 1;
				nk_int64 mMdatSizePos = 0;
				nk_int64 mMdatStart = 0;
				NkVector<AudioTrk> mAudio; // pistes audio (langues) — nombre illimité
				NkVector<SubTrk> mSubs;	   // pistes sous-titres (langues) — nombre illimité
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKMP4H264WRITER_H__
