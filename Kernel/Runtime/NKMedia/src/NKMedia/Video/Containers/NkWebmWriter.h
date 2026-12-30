// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkWebmWriter.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Écriture d'un fichier WebM (EBML, Matroska) : une piste vidéo VP8 ou VP9 et une piste audio Opus facultative.
 * @ingroup MediaModule
 * @note Le muxer n'encode rien : il empaquette les paquets reçus. Structure : en-tête EBML (DocType « webm »), puis
 *       Segment avec Info (échelle de temps 1 ms, durée), Tracks (V_VP8 ou V_VP9, et A_OPUS) et des Clusters
 *       (horodatage et SimpleBlock). Un nouveau Cluster commence à chaque image-clé vidéo, ou quand l'horodatage
 *       relatif (16 bits) déborde. La taille du Segment est réservée puis réécrite à la fermeture ; chaque Cluster est
 *       gardé en mémoire (un seul à la fois) puis écrit avec sa taille exacte. Le démultiplexeur EBML correspondant est
 *       dans NkVideoReader. Référence : spécification Matroska/WebM.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKWEBMWRITER_H__
#define __NKENTSEU_NKMEDIA_NKWEBMWRITER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace media {

		/**
		 * @enum NkWebmVideoCodec
		 * @brief Le codec de la piste vidéo d'un WebM.
		 * @ingroup MediaModule
		 */
		enum class NkWebmVideoCodec { NK_WebmVideoCodec_None, NK_WebmVideoCodec_VP8, NK_WebmVideoCodec_VP9 };

		/**
		 * @enum NkWebmAudioCodec
		 * @brief Le codec de la piste audio d'un WebM (aucune, ou Opus).
		 * @ingroup MediaModule
		 */
		enum class NkWebmAudioCodec { NK_WebmAudioCodec_None, NK_WebmAudioCodec_Opus };

		/**
		 * @struct NkWebmConfig
		 * @brief Les réglages passés à NkWebmWriter::Open : la piste vidéo (obligatoire) et la piste audio Opus
		 * (facultative).
		 * @ingroup MediaModule
		 * @note audioCodecPrivate n'est lu que pendant Open : il peut être libéré ensuite.
		 */
		struct NkWebmConfig {
				// --- Vidéo (obligatoire) ---
				NkWebmVideoCodec videoCodec = NkWebmVideoCodec::NK_WebmVideoCodec_VP9;
				int32 width = 0;
				int32 height = 0;

				// --- Audio Opus (optionnel) ---
				NkWebmAudioCodec audioCodec = NkWebmAudioCodec::NK_WebmAudioCodec_None;
				int32 audioSampleRate = 48000;
				int32 audioChannels = 2;
				// CodecPrivate = en-tête « OpusHead » (magic "OpusHead" + version +
				// canaux + pre-skip + samplerate + gain + mapping). Requis si Opus.
				const uint8 *audioCodecPrivate = nullptr;
				usize audioCodecPrivateSize = 0;
		};

		/**
		 * @struct NkWebmWriter
		 * @brief Écrit un .webm à partir de paquets déjà encodés (VP8 ou VP9, et Opus).
		 * @ingroup MediaModule
		 * @note Un seul fil à la fois. Les paquets s'ajoutent dans l'ordre croissant de leurs horodatages.
		 */
		struct NkWebmWriter {
			public:
				/**
				 * @fn Open
				 * @brief Ouvre (ou crée) le fichier et écrit l'en-tête EBML, le début du Segment, Info et Tracks.
				 * @param path Chemin du fichier ; un fichier existant est vidé puis réécrit.
				 * @param config Les pistes : codec vidéo (pas NONE) et dimensions strictement positives ; pour Opus, un
				 *        en-tête OpusHead d'au moins 8 octets dans audioCodecPrivate.
				 * @return Faux si la configuration est invalide ou si le fichier ne s'ouvre pas ; vrai sinon.
				 */
				bool Open(const char *path, const NkWebmConfig &config);

				/**
				 * @fn AddVideoFrame
				 * @brief Ajoute un paquet vidéo déjà encodé (un SimpleBlock de la piste 1).
				 * @param data Les octets du paquet ; copiés dans le Cluster courant.
				 * @param size Nombre d'octets de data (non nul).
				 * @param timestampMs Horodatage de présentation, en millisecondes, croissant d'un paquet à l'autre.
				 * @param isKeyframe Vrai pour une image-clé VP8 ou VP9 : elle ouvre un nouveau Cluster.
				 * @return Faux si le fichier n'est pas ouvert, si data est nul ou si size vaut 0 ; vrai sinon.
				 */
				bool AddVideoFrame(const uint8 *data, usize size, int64 timestampMs, bool isKeyframe);

				/**
				 * @fn AddAudioFrame
				 * @brief Ajoute un paquet audio Opus déjà encodé (une trame de 2,5 à 60 ms), toujours marqué image-clé.
				 * @param data Les octets du paquet ; copiés dans le Cluster courant.
				 * @param size Nombre d'octets de data (non nul).
				 * @param timestampMs Horodatage de présentation, en millisecondes.
				 * @return Faux si la configuration n'a pas de piste Opus, si le fichier n'est pas ouvert, si data est
				 * nul ou si size vaut 0 ; vrai sinon.
				 */
				bool AddAudioFrame(const uint8 *data, usize size, int64 timestampMs);

				/**
				 * @fn Finalize
				 * @brief Écrit le dernier Cluster, réécrit la durée et la taille du Segment, puis ferme le fichier.
				 * @return Faux si le fichier n'était pas ouvert ; vrai sinon.
				 */
				bool Finalize();

				/**
				 * @fn IsOpen
				 * @brief Dit si un fichier est ouvert en écriture.
				 * @return Vrai entre un Open réussi et Finalize.
				 */
				bool IsOpen() const {
					return mFile.IsOpen();
				}

				/**
				 * @fn VideoFrameCount
				 * @brief Donne le nombre de paquets vidéo ajoutés depuis Open.
				 * @return Le nombre d'appels réussis à AddVideoFrame.
				 */
				int32 VideoFrameCount() const {
					return mVideoFrames;
				}

				/**
				 * @fn AudioFrameCount
				 * @brief Donne le nombre de paquets audio ajoutés depuis Open.
				 * @return Le nombre d'appels réussis à AddAudioFrame.
				 */
				int32 AudioFrameCount() const {
					return mAudioFrames;
				}

				/**
				 * @fn SelfTest
				 * @brief Banc du module : écrit un WebM de deux paquets VP9 factices, relit ses octets et vérifie sa
				 *        structure EBML (en-tête, Segment, Info, Tracks, Cluster et SimpleBlock, numéro de piste,
				 * image-clé).
				 * @return Vrai si tout est conforme.
				 */
				static bool SelfTest();

			private:
				NkFile mFile;
				NkWebmConfig mConfig;

				int32 mVideoFrames = 0;
				int32 mAudioFrames = 0;
				int64 mMaxEndTsMs = 0; // pour Duration (dernier horodatage rencontré)

				// Numéros de piste fixes : vidéo = 1, audio = 2.
				static constexpr uint64 kVideoTrack = 1;
				static constexpr uint64 kAudioTrack = 2;

				// Cluster courant bufferisé (contenu : Timestamp + SimpleBlocks).
				NkVector<uint8> mCluster;
				int64 mClusterBaseTs = 0;
				bool mClusterOpen = false;

				// Positions à rapiécer dans le fichier.
				nk_int64 mSegmentSizePos = 0;	// les 8 octets de taille du Segment
				nk_int64 mSegmentDataStart = 0; // 1er octet du contenu du Segment
				nk_int64 mDurationPos = 0;		// les 8 octets du double Duration

				void StartCluster(int64 tsMs);
				void FlushCluster();
				bool AddBlock(uint64 trackNum, const uint8 *data, usize size, int64 timestampMs, bool keyframe);
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKWEBMWRITER_H__
