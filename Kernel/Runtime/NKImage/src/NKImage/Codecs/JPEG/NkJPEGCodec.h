// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
/**
 * @File    NkJPEGCodec.h
 * @Brief   Codec JPEG — décodage et encodage JFIF/Exif baseline DCT.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 */
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/// Ce que l'appelant de DecodeEx choisit. (15/12/2026, décision de Rodolf : une correction est un choix.)
	struct NkJPEGDecodeOptions {
			bool applyOrientation = true; ///< redresse selon l'étiquette EXIF (1 à 8) ; faux : pixels comme ils sont rangés
			uint64 maxPixels = 0;		  ///< refuse un cadre plus grand, AVANT d'allouer (0 = sans limite)
	};

	/// Ce que DecodeEx a trouvé dans le fichier. Les lignes sont celles du FICHIER, avant tout redressement.
	struct NkJPEGDecodeReport {
			bool damaged = false;	  ///< coupé ou corrompu : au moins une partie de l'image n'a pas pu être lue
			bool progressive = false; ///< SOF2
			bool tooLarge = false;	  ///< refusé : plus grand que maxPixels
			bool endFound = false;	  ///< la marque de fin (EOI) est là ; absente, le fichier est coupé
			int32 orientation = 1;	  ///< étiquette EXIF lue (1 à 8), qu'elle ait été appliquée ou non
			/// Lignes lues depuis le haut. Fichier coupé : compte exact. Donnée corrompue : la lecture ne perd le fil
			/// qu'un peu après l'endroit touché, les dernières lignes comptées peuvent donc être fausses.
			int32 rowsRead = 0;
			int32 rowsTotal = 0;	  ///< hauteur annoncée par le fichier
	};

	class NKENTSEU_IMAGE_API NkJPEGCodec {
		public:
			/**
			 * @Brief Décode TOUT CE QUI SE LIT, et dit l'état du fichier dans `report`.
			 *        Un fichier abîmé rend la partie lue ; le reste est noir (baseline) ou flou (progressif).
			 *        Image INVALIDE si rien n'est lisible (en-tête faux, tables absentes, mémoire).
			 *        Aucun fichier, même fabriqué pour nuire, ne fait lire ni écrire hors de la mémoire allouée.
			 */
			static NkImage DecodeEx(const uint8 *data, usize size, const NkJPEGDecodeOptions &options,
									NkJPEGDecodeReport *report = nullptr) noexcept;

			/**
			 * @Brief Décode un buffer JPEG en mémoire.
			 * @param data  Pointeur vers les données brutes du fichier JPEG.
			 * @param size  Taille en octets.
			 * @return L'image décodée PAR VALEUR, ou une image INVALIDE
			 *         (IsValid()==false) en cas d'échec. Rien à libérer à la main.
			 *         Formats de sortie : NK_GRAY8 (grayscale) ou NK_RGB24 (couleur).
			 *         Supporte baseline (SOF0) ET progressif (SOF2), 4:4:4 / 4:2:2 /
			 *         4:2:0 / 4:1:1 / 4:4:0, restart markers (DRI/RSTn).
			 *         Redresse selon l'EXIF. Un progressif sans marque de fin est refusé ; un baseline abîmé est rendu
			 *         en partie, sans le dire : qui veut le savoir appelle DecodeEx.
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;

			/**
			 * @Brief Encode une NkImage en JPEG vers un buffer mémoire.
			 * @param img      Image source. Convertie en RGB24 ou Gray8 si nécessaire.
			 * @param out      Buffer de sortie alloué via l'allocateur NKMemory
			 *                 (nkentseu::memory::NkAlloc). L'appelant DOIT le
			 *                 libérer avec `nkentseu::memory::NkFree(out)`.
			 *                 NE PAS utiliser `std::free` / `delete[]` :
			 *                 l'allocateur custom n'est pas compatible avec le
			 *                 heap CRT et un free CRT cause une heap corruption
			 *                 (crash c0000374 sur Windows).
			 * @param outSize  Taille du buffer de sortie.
			 * @param quality  Qualité JPEG [1-100], défaut 90.
			 * @return true si succès.
			 */
			static bool Encode(const NkImage &img, uint8 *&out, usize &outSize, int32 quality = 90) noexcept;
	};

} // namespace nkentseu