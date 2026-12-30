// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkVideoRecorder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Enregistreur audio et vidéo du rendu du moteur, encodé sur un fil de fond (MP4 H.264 et LPCM, ou MJPEG).
 * @ingroup MediaModule
 * @note La boucle de rendu pousse les images capturées dans une file, ce qui est rapide ; un fil de fond les encode,
 *       et l'application reste fluide malgré le coût de l'encodeur H.264. Sert à toute application NKCanvas
 *       (CaptureToImage) ou NKRHI et NKRenderer (NkOffscreenTarget::ReadbackPixels). Boucle type : Begin, puis
 *       AddAudio ; à chaque image, PushVideo et PushAudio ; enfin End, qui vide la file et finalise le fichier.
 *       Le retournement vertical des tampons d'OpenGL (bas en haut) est pris en charge.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKVIDEORECORDER_H__
#define __NKENTSEU_NKMEDIA_NKVIDEORECORDER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMedia/Video/NkVideoTypes.h" // NkVideoInputFormat
#include "NKMedia/Codecs/Video/H264/NkH264Encoder.h"
#include "NKMedia/Video/NkVideoWriter.h" // chemin MJPEG (codec=MJPEG)
#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkSemaphore.h"
#include "NKTime/NkChrono.h" // horloge monotone (fps d'encodage effectif)

namespace nkentseu {
	namespace media {

		/**
		 * @enum NkRecorderCodec
		 * @brief Le codec vidéo de l'enregistreur.
		 * @ingroup MediaModule
		 * @note H264 (par défaut) : MP4 H.264 avec pistes audio et sous-titres. MJPEG : chaque image en JPEG (codec de
		 *       NKImage), sans artefact entre images et bien moins cher à encoder (hautes cadences) ; conteneur MOV,
		 *       ou AVI quand le chemin finit par « .avi » (07/10) ; vidéo seule, l'audio et les sous-titres sont
		 *       refusés.
		 */
		enum class NkRecorderCodec { NK_RecorderCodec_H264, NK_RecorderCodec_MJPEG };

		/**
		 * @struct NkVideoRecorder
		 * @brief Capture des images et du son dans un fichier vidéo ; l'encodage se fait sur un fil de fond.
		 * @ingroup MediaModule
		 * @note PushVideo, PushAudio et AddSubtitle sont pensés pour un seul fil producteur (le compteur de FrameCount
		 *       n'est pas protégé) ; QueueDepth, DroppedFrames et EncodeFps se lisent sans risque pendant
		 *       l'enregistrement.
		 */
		struct NkVideoRecorder {
			public:
				/**
				 * @fn Begin
				 * @brief Ouvre le fichier et lance le fil d'encodage.
				 * @param path Chemin du fichier ; en MJPEG, « .avi » choisit le conteneur AVI, tout autre nom un MOV.
				 * @param width Largeur des images poussées, en pixels.
				 * @param height Hauteur des images poussées, en pixels.
				 * @param fpsNum Numérateur des images par seconde.
				 * @param fpsDen Dénominateur des images par seconde.
				 * @param qp Paramètre de quantification H.264 (plus petit : meilleure qualité, fichier plus gros).
				 * @param maxQueuedFrames Borne de la file vidéo (32 si 0 ou moins) : quand l'encodeur prend du retard,
				 *        les nouvelles images sont abandonnées plutôt que de gonfler la mémoire (voir DroppedFrames).
				 * @param codec H.264 ou MJPEG.
				 * @param mjpegQuality Qualité JPEG du mode MJPEG, ramenée entre 1 et 100.
				 * @param gop Intervalle des images IDR en H.264 (60 si 0 ou moins) (23/10).
				 * @return Faux si un enregistrement est déjà en cours, ou si l'encodeur H.264 (NkH264Encoder::Open)
				 *         ou l'écrivain MJPEG (NkVideoWriter::Open) refuse de s'ouvrir ; vrai sinon.
				 */
				bool Begin(const char *path, int32 width, int32 height, int32 fpsNum = 60, int32 fpsDen = 1,
						   int32 qp = 20, int32 maxQueuedFrames = 32,
						   NkRecorderCodec codec = NkRecorderCodec::NK_RecorderCodec_H264, int32 mjpegQuality = 90,
						   int32 gop = 60); // (23/10) intervalle des images IDR (H.264)

				/**
				 * @fn AddAudio
				 * @brief Ajoute une piste audio PCM ; plusieurs pistes servent au choix de la langue. À appeler juste
				 *        après Begin, avant les images.
				 * @param sampleRate Fréquence d'échantillonnage, en Hz.
				 * @param channels Nombre de canaux.
				 * @param lang3 Code de langue sur trois lettres (« fre ») ; nul si non précisé.
				 * @return L'indice de la piste, à passer à PushAudio ; -1 si rien n'est ouvert, en mode MJPEG, ou si
				 *         l'encodeur refuse la piste.
				 */
				int32 AddAudio(int32 sampleRate, int32 channels, const char *lang3 = nullptr);
				/**
				 * @fn AddSubtitleTrack
				 * @brief Ajoute une piste de sous-titres. À appeler juste après Begin.
				 * @param lang3 Code de langue sur trois lettres ; nul si non précisé.
				 * @return L'indice de la piste, à passer à AddSubtitle ; -1 si rien n'est ouvert ou en mode MJPEG.
				 */
				int32 AddSubtitleTrack(const char *lang3 = nullptr);

				/**
				 * @fn PushVideo
				 * @brief Copie une image capturée dans la file ; elle est encodée en fond.
				 * @param pixels width x height pixels dans la disposition fmt ; copiés, l'appelant garde la mémoire.
				 * @param fmt NK_VideoInputFormat_RGBA32 (capture DX11), NK_VideoInputFormat_RGB24 ou
				 * NK_VideoInputFormat_BGR24.
				 * @param flipVertical Vrai pour un tampon rangé de bas en haut (OpenGL) : l'image est retournée.
				 * @param keyFrame Vrai pour que cette image soit une IDR en H.264 (23/10) ; le direct en demande une
				 *        toutes les 2 s d'horloge, quel que soit le nombre d'images jetées par une file pleine.
				 * @return Faux si rien n'est ouvert ou si pixels est nul. Vrai sinon, y compris quand la file est
				 * pleine et l'image abandonnée (comptée par DroppedFrames).
				 */
				bool PushVideo(const uint8 *pixels, NkVideoInputFormat fmt, bool flipVertical = false,
							   bool keyFrame = false);
				/**
				 * @fn PushAudio
				 * @brief Copie des échantillons audio dans la file de la piste trackIdx ; sans effet en mode MJPEG.
				 * @param trackIdx Indice rendu par AddAudio ; un indice inconnu est ignoré.
				 * @param interleaved Échantillons int16, canaux entrelacés ; copiés, l'appelant garde la mémoire.
				 * @param frames Nombre de trames audio (une trame = un échantillon par canal) ; 0 est ignoré.
				 */
				void PushAudio(int32 trackIdx, const int16 *interleaved, uint32 frames);
				/**
				 * @fn AddSubtitle
				 * @brief Met un sous-titre en file ; le fil d'encodage l'applique dans l'ordre. Sans effet en MJPEG.
				 * @param trackIdx Indice rendu par AddSubtitleTrack.
				 * @param utf8 Le texte, en UTF-8, terminé par un zéro ; copié. Nul est ignoré.
				 * @param startMs Début d'affichage, en millisecondes.
				 * @param durMs Durée d'affichage, en millisecondes.
				 */
				void AddSubtitle(int32 trackIdx, const char *utf8, uint32 startMs, uint32 durMs);

				/**
				 * @fn End
				 * @brief Vide la file, encode le reste, finalise le fichier et le ferme ; attend la fin du fil
				 *        d'encodage.
				 * @return Faux si aucun enregistrement n'est en cours ; vrai sinon (l'échec éventuel de la finalisation
				 *         n'est pas rendu).
				 */
				bool End();

				/**
				 * @fn IsRecording
				 * @brief Dit si un enregistrement est en cours.
				 * @return Vrai entre un Begin réussi et End.
				 */
				bool IsRecording() const {
					return mOpen;
				}

				/**
				 * @fn FrameCount
				 * @brief Le nombre d'images mises en file depuis Begin, côté producteur.
				 * @return Le compteur ; les images abandonnées par une file pleine n'y sont pas.
				 */
				int32 FrameCount() const {
					return mPushed; // trames mises en file (compteur côté producteur)
				}

				// ---- Statistiques temps reel (le producteur peut s'auto-reguler) ----------
				/**
				 * @fn QueueDepth
				 * @brief Le nombre d'images vidéo en attente d'encodage.
				 * @return La profondeur courante de la file vidéo.
				 */
				int32 QueueDepth();
				/**
				 * @fn DroppedFrames
				 * @brief Le total des images vidéo abandonnées parce que la file était pleine.
				 * @return Le compteur depuis Begin.
				 */
				uint64 DroppedFrames();
				/**
				 * @fn EncodeFps
				 * @brief La cadence d'encodage mesurée, lissée par moyenne mobile exponentielle (facteur 0,1).
				 * @return Images encodées par seconde ; 0 avant la deuxième image encodée.
				 */
				double EncodeFps();

			private:
				// Un élément de la file d'encodage. type : 0=vidéo, 1=audio, 2=stop, 3=sous-titre.
				struct Item {
						int32 type = 0;
						NkVector<uint8> data; // pixels (vidéo) / pcm (audio) / texte UTF-8 (sous-titre)
						NkVideoInputFormat fmt = NkVideoInputFormat::NK_VideoInputFormat_RGB24;
						int32 track = 0;
						uint32 frames = 0, startMs = 0, durMs = 0;
						bool keyFrame = false; ///< (23/10) cette trame doit etre une image IDR (H.264)
				};

				void WorkerLoop();

				NkH264Encoder mEnc;
				NkVideoWriter mMjpegWriter; // utilisé si codec == MJPEG
				bool mUseMjpeg = false;
				int32 mMjpegQuality = 90;
				int32 mWidth = 0, mHeight = 0, mPushed = 0;
				bool mOpen = false;
				NkVector<int32> mAudioCh; // nb de canaux par piste audio (pour bufferiser le PCM)
				NkVector<Item> mQueue;
				uint64 mHead = 0;
				// File bornee + statistiques (protegees par mMutex).
				int32 mMaxQueuedVideo = 32; // cap de trames video en file (drop-newest au-dela)
				int32 mPendingVideo = 0;	// trames video actuellement en file (memoire tenue)
				uint64 mDropped = 0;		// trames video abandonnees (file pleine)
				uint64 mEncodedVideo = 0;	// trames video effectivement encodees
				double mEncodeFpsEma = 0.0; // cadence d'encodage lissee (EMA)
				int64 mLastEncodeNs = 0;	// horodatage de la derniere trame encodee (ns monotone)
				threading::NkMutex mMutex;
				threading::NkSemaphore mSem;
				threading::NkThread mWorker;
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKVIDEORECORDER_H__
