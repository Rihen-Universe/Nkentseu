// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkPhotoImport.h : une image venue du DEHORS devient une image sûre (examinée, décodée, redressée, réduite, réécrite).

/**
 * @file NkPhotoImport.h
 * @brief L'import d'une photo choisie par le joueur : examen de l'en-tête sans décoder, décodage borné, redressement
 *        EXIF, réduction, puis écriture d'une image NEUVE ; et les outils de cadrage (orienter, recadrer, couvrir).
 * @defgroup PhotoImport Import et écriture d'une photo
 * @ingroup NKCamera
 *
 * Une photo choisie par le joueur n'est pas une ressource du jeu : elle peut être tronquée, mentir sur son
 * extension, peser un milliard de pixels, être couchée par son étiquette EXIF et porter l'adresse de la maison.
 * Ici elle est examinée AVANT d'être décodée, décodée, redressée, réduite, puis réécrite NEUVE : le fichier écrit
 * ne contient que des pixels (ni GPS, ni date, ni marque du téléphone).
 *
 * Un refus porte toujours un nom (NkPhotoError). Aucune de ces fonctions ne plante ni ne rend une demi-image.
 *
 * @note Le détail (ordre des contrôles, limites, fichiers abîmés) : Docs/reference/fr/NKCamera/NkPhotoImportResult.md.
 */

#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/**
	 * @brief Pourquoi une image est refusée. Les noms textuels (NkPhotoErrorToken) sont aussi ceux que les ponts Java et
	 * ArkTS écrivent : les trois langages partagent ce vocabulaire.
	 * @ingroup PhotoImport
	 */
	enum class NkPhotoError : uint32 {
		NK_PHOTO_ERROR_NONE = 0, ///< image acceptée
		NK_PHOTO_ERROR_UNREADABLE,	   ///< fichier absent, vide ou dossier illisible
		NK_PHOTO_ERROR_NOT_AN_IMAGE,   ///< le contenu n'est pas une image connue, quelle que soit l'extension
		NK_PHOTO_ERROR_UNSUPPORTED,	   ///< image reconnue (HEIC, AVIF, TIFF) mais non décodée sur cette plateforme
		NK_PHOTO_ERROR_TRUNCATED,	   ///< fichier coupé avant sa fin
		NK_PHOTO_ERROR_CORRUPT,		   ///< structure entière mais contenu indécodable
		NK_PHOTO_ERROR_TOO_LARGE,	   ///< poids ou dimensions au-delà de la limite
		NK_PHOTO_ERROR_WRITE_FAILED,   ///< le dossier privé refuse l'écriture
		NK_PHOTO_ERROR_NO_PICKER,	   ///< aucun sélecteur sur cet appareil
		NK_PHOTO_ERROR_BUSY,		   ///< un choix est déjà en cours
	};

	/**
	 * @brief Le jeton d'une erreur, partagé avec les ponts Java et ArkTS.
	 * @param error l'erreur
	 * @return « aucune », « illisible », « pas_une_image », « format_non_gere », « tronquee », « abimee », « trop_grande », « ecriture », « sans_selecteur » ou « occupe »
	 * @ingroup PhotoImport
	 */
	const char *NkPhotoErrorToken(NkPhotoError error) noexcept;
	/**
	 * @brief L'erreur d'un jeton venu d'un pont.
	 * @param token le jeton
	 * @return l'erreur ; NK_PHOTO_ERROR_CORRUPT pour un jeton inconnu (jamais un succès)
	 * @ingroup PhotoImport
	 */
	NkPhotoError NkPhotoErrorFromToken(const NkString &token) noexcept;

	/**
	 * @brief Le format d'une image, reconnu par sa signature et non par son extension.
	 * @ingroup PhotoImport
	 */
	enum class NkPhotoFormat : uint32 {
		NK_PHOTO_FORMAT_UNKNOWN = 0, ///< aucun format reconnu
		NK_PHOTO_FORMAT_PNG, ///< PNG
		NK_PHOTO_FORMAT_JPEG, ///< JPEG
		NK_PHOTO_FORMAT_GIF, ///< GIF (87a ou 89a)
		NK_PHOTO_FORMAT_BMP, ///< BMP
		NK_PHOTO_FORMAT_WEBP, ///< WebP
		NK_PHOTO_FORMAT_HEIF, ///< HEIC et AVIF : reconnus, décodés par le système du téléphone seulement
		NK_PHOTO_FORMAT_TIFF, ///< TIFF : reconnu, non décodé
	};

	/**
	 * @brief Ce que dit l'en-tête, lu SANS décoder ni allouer un seul pixel.
	 * @ingroup PhotoImport
	 */
	struct NkPhotoProbeResult {
			NkPhotoFormat format = NkPhotoFormat::NK_PHOTO_FORMAT_UNKNOWN; ///< le format reconnu par sa signature
			uint64 width = 0; ///< largeur annoncée ; 0 si inconnue
			uint64 height = 0; ///< hauteur annoncée ; 0 si inconnue
			int32 orientation = 1; ///< étiquette EXIF d'un JPEG (1 à 8) ; 1 = droite
			bool complete = false; ///< la structure du fichier va jusqu'à sa marque de fin
	};

	/**
	 * @brief Lit l'en-tête d'une image : format, dimensions annoncées, orientation EXIF et présence de la marque de fin, sans décoder.
	 * @param data les octets du fichier
	 * @param size leur nombre ; moins de 12 donne un résultat vide
	 * @return ce que dit l'en-tête ; format NK_PHOTO_FORMAT_UNKNOWN si rien n'est reconnu
	 * @ingroup PhotoImport
	 */
	NkPhotoProbeResult NkPhotoProbe(const uint8 *data, usize size) noexcept;

	/**
	 * @brief Que faire d'une photo coupée ou corrompue.
	 * @ingroup PhotoImport
	 */
	enum class NkPhotoDamaged : uint32 {
		NK_PHOTO_DAMAGED_REFUSE = 0, ///< refuser et prévenir
		NK_PHOTO_DAMAGED_KEEP,		 ///< garder ce qui se lit ; le reste est noir, ou flou (JPEG seulement)
	};

	/**
	 * @brief Chaque correction est un CHOIX du créateur (décision de Rodolf, 15/12/2026), jamais un geste caché. Ce qui n'est
	 * pas un choix : un fichier abîmé ne plante jamais et ne fait jamais lire hors de la mémoire ; et l'image du
	 * joueur n'est jamais modifiée, on travaille sur une copie.
	 * @ingroup PhotoImport
	 */
	struct NkPhotoImportOptions {
			uint32 maxSide = 1024;						 ///< grand côté de l'image gardée (0 = taille d'origine)
			uint64 maxSourceBytes = 64ull * 1024 * 1024; ///< poids maximal du fichier lu
			uint64 maxSourcePixels = 64ull * 1000000;	 ///< dimensions maximales décodées (64 millions de pixels)
			bool applyOrientation = true;				 ///< redresse selon l'EXIF (1 à 8) ; faux : telle qu'elle est rangée
			NkPhotoDamaged damaged = NkPhotoDamaged::NK_PHOTO_DAMAGED_REFUSE; ///< que faire d'un fichier coupé ou corrompu
			/** Vrai : aucune donnée EXIF (lieu GPS, date, appareil) n'est rendue. Faux : `exif` les porte (JPEG). */
			bool stripMetadata = true;
			bool keepOriginal = false; ///< rend aussi les octets d'origine, même si l'image est refusée
	};

	/**
	 * @brief Le résultat d'un import : la cause du refus, le format, l'image gardée, la taille d'origine, l'état du fichier et l'EXIF gardé.
	 * @ingroup PhotoImport
	 */
	struct NkPhotoImportResult {
			NkPhotoError error = NkPhotoError::NK_PHOTO_ERROR_UNREADABLE; ///< la cause du refus ; NK_PHOTO_ERROR_NONE si acceptée
			NkPhotoFormat format = NkPhotoFormat::NK_PHOTO_FORMAT_UNKNOWN; ///< le format reconnu par l'en-tête
			NkImage image; ///< RGBA8, droite et réduite selon les options ; vide si error != NONE
			uint32 sourceWidth = 0; ///< largeur décodée (déjà redressée pour un JPEG), avant réduction
			uint32 sourceHeight = 0; ///< hauteur décodée (déjà redressée pour un JPEG), avant réduction

			/** Toujours rempli, acceptée ou refusée. Les lignes sont celles du fichier (JPEG ; 0 sur 0 ailleurs). */
			bool damaged = false; ///< fichier coupé ou corrompu
			uint32 rowsRead = 0; ///< lignes lues
			uint32 rowsTotal = 0; ///< lignes annoncées
			int32 orientation = 1; ///< étiquette EXIF trouvée, appliquée ou non

			/**
			 * Bloc EXIF (TIFF) gardé si stripMetadata est faux ; son étiquette d'orientation est remise à 1, car les
			 * pixels rendus sont déjà ceux qu'on veut voir. À donner à NkPhotoSave.
			 */
			NkVector<nk_uint8> exif;
			NkVector<nk_uint8> original; ///< octets d'origine si keepOriginal

			/**
			 * @brief Dit si l'image est acceptée.
			 * @return vrai si error vaut NK_PHOTO_ERROR_NONE
			 */
			bool Ok() const noexcept {
				return error == NkPhotoError::NK_PHOTO_ERROR_NONE;
			}
	};

	/**
	 * @brief Importe une image depuis la mémoire : poids, signature, dimensions annoncées, puis décodage, conversion en RGBA8 et réduction.
	 * @param data les octets du fichier
	 * @param size leur nombre
	 * @param options les limites et les choix
	 * @param out reçoit le résultat, toujours réinitialisé
	 * @return vrai si l'image est acceptée ; sinon out.error dit pourquoi
	 * @ingroup PhotoImport
	 */
	bool NkPhotoImportMemory(const uint8 *data, usize size, const NkPhotoImportOptions &options,
							 NkPhotoImportResult &out) noexcept;
	/**
	 * @brief Importe une image depuis un fichier : le poids est jugé AVANT la lecture, puis NkPhotoImportMemory.
	 * @param path le chemin du fichier
	 * @param options les limites et les choix
	 * @param out reçoit le résultat
	 * @return vrai si l'image est acceptée ; NK_PHOTO_ERROR_UNREADABLE pour un chemin vide, un dossier, un fichier absent ou vide
	 * @ingroup PhotoImport
	 */
	bool NkPhotoImportFile(const NkString &path, const NkPhotoImportOptions &options, NkPhotoImportResult &out) noexcept;

	/**
	 * @brief Écriture d'une image NEUVE (aucune métadonnée, sauf `exif` si l'appelant le donne). `maxBytes` : poids maximal ; l'image est d'abord recompressée
	 * (JPEG), puis réduite, jusqu'à tenir. Écriture atomique : l'ancienne image reste entière si l'écriture échoue.
	 * @ingroup PhotoImport
	 */
	struct NkPhotoSaveOptions {
			bool jpeg = false; ///< faux : PNG, au pixel près et avec transparence
			int32 quality = 90; ///< qualité JPEG de départ ; descend de 10 en 10 jusqu'à 60 pour tenir maxBytes
			uint64 maxBytes = 0; ///< 0 = sans limite
			NkVector<nk_uint8> exif = {}; ///< bloc EXIF à réécrire (NkPhotoImportResult::exif) ; vide : aucun
	};

	/**
	 * @brief Écrit une image neuve : encodage, puis recompression ou réduction jusqu'à tenir dans maxBytes, puis écriture par un fichier provisoire renommé.
	 * @param image l'image, RGBA8
	 * @param path le fichier à écrire
	 * @param options le format, la qualité, le poids maximal et l'EXIF à réécrire
	 * @return NK_PHOTO_ERROR_NONE si le fichier est écrit ; NK_PHOTO_ERROR_TOO_LARGE si l'image ne tient pas ; NK_PHOTO_ERROR_WRITE_FAILED sinon
	 * @ingroup PhotoImport
	 */
	NkPhotoError NkPhotoSave(const NkImage &image, const NkString &path, const NkPhotoSaveOptions &options = {}) noexcept;

	/**
	 * @brief Tourne une image RGBA8 dans le sens horaire (0, 90, 180, 270), PUIS la retourne en miroir si demandé.
	 * @param source l'image, RGBA8
	 * @param clockwise l'angle horaire, ramené dans [0, 360) ; un angle autre que 90, 180 ou 270 ne tourne pas
	 * @param mirror vrai pour retourner en miroir après la rotation
	 * @return l'image tournée ; vide si la source n'est pas une image RGBA8 valide
	 * @ingroup PhotoImport
	 */
	NkImage NkPhotoOrient(const NkImage &source, int32 clockwise, bool mirror) noexcept;

	/**
	 * @brief Recadrage : le rectangle (en pixels de la source, borné à elle) est ramené à outW x outH. `round` rend
	 * transparent ce qui sort du disque inscrit, avec un bord adouci d'un pixel.
	 * @ingroup PhotoImport
	 */
	struct NkPhotoCropRect {
			float32 x = 0.f; ///< bord gauche, en pixels de la source
			float32 y = 0.f; ///< bord haut, en pixels de la source
			float32 width = 0.f; ///< largeur, en pixels de la source
			float32 height = 0.f; ///< hauteur, en pixels de la source
	};

	/**
	 * @brief Recadre une image puis la ramène à la taille demandée, en option dans un disque.
	 * @param source l'image, RGBA8
	 * @param rect le rectangle, en pixels de la source ; borné à elle
	 * @param outW la largeur voulue
	 * @param outH la hauteur voulue
	 * @param round vrai pour rendre transparent ce qui sort du disque inscrit
	 * @return l'image recadrée ; vide si la source n'est pas RGBA8 ou si une taille voulue est nulle
	 * @ingroup PhotoImport
	 */
	NkImage NkPhotoCrop(const NkImage &source, const NkPhotoCropRect &rect, uint32 outW, uint32 outH,
						bool round = false) noexcept;

	/**
	 * @brief Le plus grand rectangle centré de la source qui a le rapport demandé (largeur / hauteur) : sert au recadrage
	 * de départ et à la vue en direct, pour remplir un cadre SANS étirer l'image.
	 * @param sourceW la largeur de la source
	 * @param sourceH la hauteur de la source
	 * @param aspect le rapport largeur / hauteur voulu
	 * @return le rectangle centré ; toute la source si une dimension est nulle ou si le rapport n'est pas positif
	 * @ingroup PhotoImport
	 */
	NkPhotoCropRect NkPhotoCoverRect(uint32 sourceW, uint32 sourceH, float32 aspect) noexcept;

} // namespace nkentseu
