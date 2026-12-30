// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkVideoReader.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Lecture d'une vidéo image par image (démultiplexage puis décodage en RGBA8), le pendant de NkVideoWriter.
 * @ingroup MediaModule
 * @note Conteneurs : AVI, MOV et MP4, WebM et Matroska, IVF, TS et M2TS, FLV, Ogg, flux élémentaires MPEG-2 et
 *       HEVC, et un dossier d'images PNG, JPEG ou BMP joué comme une vidéo. Codecs : MJPEG, RGB brut, H.264, HEVC,
 *       VP8, VP9, AV1, MPEG-2, Theora. La couleur suit ce que dit le flux pour H.264 et VP9 (14/12/2026,
 *       unkeny-video, V1). L'ancien en-tête annonçait H.264 « à venir » : il est lu depuis.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKVIDEOREADER_H__
#define __NKENTSEU_NKMEDIA_NKVIDEOREADER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkVideoFrame
		 * @brief Une image décodée : width x height pixels RGBA8, ligne par ligne, de haut en bas.
		 * @ingroup MediaModule
		 * @note timestampMs vient de l'indice et des images par seconde (0 si la cadence est inconnue) ; index vaut -1
		 *       tant que rien n'a été lu.
		 */
		struct NkVideoFrame {
				NkVector<nk_uint8> rgba;
				int32 width = 0;
				int32 height = 0;
				int64 timestampMs = 0;
				int32 index = -1;
		};

		/**
		 * @struct NkVideoReaderInfo
		 * @brief Les métadonnées de la vidéo ouverte : dimensions, nombre d'images (-1 si inconnu), cadence, codec,
		 *        conteneur, et la couleur que dit le flux.
		 * @ingroup MediaModule
		 */
		struct NkVideoReaderInfo {
				int32 width = 0;
				int32 height = 0;
				int32 frameCount = -1; // -1 = inconnu
				double fps = 0.0;
				NkString codec;		// "mjpeg" | "rawrgb" | "h264" | "image"
				NkString container; // "avi" | "mov" | "mp4" | "sequence"
				// (14/12/2026, unkeny-video, V1) LA COULEUR QUE DIT LE FLUX, et que suit la conversion en RGBA (H.264 :
				// VUI matrix_coefficients et video_full_range_flag ; VP9 : color_space et color_range ; les autres
				// codecs : BT.601 plage limitée, comme avant). Connue dès Open pour H.264 (avcC) et VP9.
				const char *matrix =
					"bt601";			///< "bt601" (aussi un flux qui ne dit rien), "bt709", "bt2020", "smpte240"
				bool fullRange = false; ///< vrai : Y de 0 à 255 (JPEG, navigateur) ; faux : de 16 à 235 (télévision)
		};

		/**
		 * @class NkVideoReader
		 * @brief Ouvre un fichier vidéo ou un dossier d'images, et en rend les images décodées une à une.
		 * @ingroup MediaModule
		 * @note Le fichier entier est lu en mémoire à l'ouverture. Un objet ne se copie pas.
		 */
		class NkVideoReader {
			public:
				/**
				 * @brief Crée un lecteur fermé.
				 */
				NkVideoReader();
				/**
				 * @brief Ferme le lecteur et libère sa mémoire.
				 */
				~NkVideoReader();

				/**
				 * @brief Copie interdite : le lecteur possède son état de décodage.
				 */
				NkVideoReader(const NkVideoReader &) = delete;
				/**
				 * @brief Affectation interdite : le lecteur possède son état de décodage.
				 * @return Rien : la fonction est supprimée.
				 */
				NkVideoReader &operator=(const NkVideoReader &) = delete;

				/**
				 * @fn Open
				 * @brief Ouvre un fichier vidéo, ou un dossier joué comme une séquence d'images ; ferme d'abord ce qui
				 *        était ouvert.
				 * @param path Chemin du fichier ou du dossier ; le format se reconnaît à ses premiers octets, pas
				 *        à l'extension.
				 * @return Faux si path est nul, si le fichier fait moins de 12 octets, si aucun format connu n'est
				 *         reconnu, ou si le conteneur ou son codec ne se lit pas ; vrai sinon.
				 */
				bool Open(const char *path);

				/**
				 * @fn IsOpen
				 * @brief Dit si une vidéo est ouverte.
				 * @return Vrai entre un Open réussi et Close.
				 */
				bool IsOpen() const;
				/**
				 * @fn Info
				 * @brief Les métadonnées de la vidéo ouverte.
				 * @return Une référence valable tant que le lecteur vit ; contenu par défaut si rien n'est ouvert.
				 */
				const NkVideoReaderInfo &Info() const;

				/**
				 * @fn ReadFrame
				 * @brief Lit l'image suivante, dans l'ordre d'affichage.
				 * @param out Reçoit l'image, son indice et son horodatage.
				 * @return Faux si rien n'est ouvert, à la fin de la vidéo, ou si le décodage échoue ; vrai sinon.
				 */
				bool ReadFrame(NkVideoFrame &out);

				/**
				 * @fn SeekFrame
				 * @brief Place la lecture sur l'image index.
				 * @param index Indice d'image, de 0 à frameCount - 1.
				 * @return Faux si rien n'est ouvert, si le nombre d'images est inconnu, ou si index est hors bornes ;
				 *         vrai sinon.
				 * @note En H.264 et HEVC, le décodage repart de la dernière image clé d'indice inférieur ou égal : la
				 *       lecture suivante rend cette image clé, et les suivantes jusqu'à index.
				 */
				bool SeekFrame(int32 index);

				/**
				 * @fn CurrentIndex
				 * @brief L'indice de la prochaine image lue (ordre d'affichage en H.264 et HEVC).
				 * @return L'indice ; -1 si le lecteur n'a pas d'état.
				 */
				int32 CurrentIndex() const;
				/**
				 * @fn Close
				 * @brief Ferme la vidéo et remet le lecteur à zéro ; sans effet si rien n'est ouvert.
				 */
				void Close();

				/**
				 * @fn SelfTest
				 * @brief Auto-test sans fenêtre : écrit un petit AVI MJPEG de 8 images 64 x 48 par NkVideoWriter, le
				 *        relit, et vérifie les dimensions, le nombre d'images et que les pixels ne sont pas nuls.
				 * @return Vrai si tout concorde.
				 * @note Laisse nkvideoreader_selftest.avi dans le dossier courant.
				 */
				static bool SelfTest();

				/**
				 * @fn SelfTestH264
				 * @brief Aller-retour H.264 : NkH264Encoder écrit des mp4 à plusieurs tranches (aplat rouge plein
				 *        cadre, carré rouge sur fond sombre, carré qui bouge ; gop 1 puis 30), le lecteur les relit et
				 *        chaque critère est vérifié (10/12/2026).
				 * @param dossier Où écrire les mp4, gardés pour un témoin externe ; nul vaut le dossier courant.
				 * @param rapport Reçoit une ligne par critère, marquée [ OK ] ou [ECHEC].
				 * @return Le nombre de critères en échec ; 0 si tout est vert.
				 */
				static int32 SelfTestH264(const char *dossier, NkString &rapport);

				/**
				 * @fn SelfTestColors
				 * @brief Banc des couleurs : relit les deux mires versionnées de dossier (couleurs_bt709_vp9.webm,
				 * BT.709 pleine plage ; couleurs_bt709_h264.mp4, BT.709 plage limitée) et vérifie la matrice et la
				 * plage lues, le nombre d'images, et le centre des 8 cases à 8 niveaux près (14/12/2026, unkeny-video,
				 * V1).
				 * @param dossier Le dossier des deux mires ; leur origine est écrite dans NkVideoReader.cpp.
				 * @param rapport Reçoit une ligne par critère, marquée [ OK ] ou [ECHEC].
				 * @return Le nombre de critères en échec ; 0 si tout est vert.
				 */
				static int32 SelfTestColors(const char *dossier, NkString &rapport);

				// (14/12/2026, unkeny-video, V1) Contre-épreuves du banc des couleurs : 0 aucune ; 1 « video-bt601 »
				// (la matrice du flux est ignorée : BT.601) ; 2 « video-plage-ignoree » (la plage du flux est
				// ignorée : limitée). Posée par le banc seulement.
				static int32 sColorsMutation;

			private:
				struct Impl;
				Impl *mImpl = nullptr;
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKVIDEOREADER_H__
