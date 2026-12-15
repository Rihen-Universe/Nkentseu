#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkPhotoImport.h — une image venue du DEHORS devient une image sûre
//
// Une photo choisie par le joueur n'est pas une ressource du jeu : elle peut être tronquée, mentir sur son
// extension, peser un milliard de pixels, être couchée par son étiquette EXIF et porter l'adresse de la maison.
// Ici elle est examinée AVANT d'être décodée, décodée, redressée, réduite, puis réécrite NEUVE : le fichier écrit
// ne contient que des pixels (ni GPS, ni date, ni marque du téléphone).
//
// Un refus porte toujours un nom (NkPhotoError). Aucune de ces fonctions ne plante ni ne rend une demi-image.
// =============================================================================

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/// Pourquoi une image est refusée. Les noms textuels (NkPhotoErrorToken) sont aussi ceux que les ponts Java et
	/// ArkTS écrivent : les trois langages partagent ce vocabulaire.
	enum class NkPhotoError : uint32 {
		NK_PHOTO_ERROR_NONE = 0,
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

	const char *NkPhotoErrorToken(NkPhotoError error) noexcept;
	NkPhotoError NkPhotoErrorFromToken(const NkString &token) noexcept;

	enum class NkPhotoFormat : uint32 {
		NK_PHOTO_FORMAT_UNKNOWN = 0,
		NK_PHOTO_FORMAT_PNG,
		NK_PHOTO_FORMAT_JPEG,
		NK_PHOTO_FORMAT_GIF,
		NK_PHOTO_FORMAT_BMP,
		NK_PHOTO_FORMAT_WEBP,
		NK_PHOTO_FORMAT_HEIF, ///< HEIC et AVIF : reconnus, décodés par le système du téléphone seulement
		NK_PHOTO_FORMAT_TIFF,
	};

	/// Ce que dit l'en-tête, lu SANS décoder ni allouer un seul pixel.
	struct NkPhotoProbeResult {
			NkPhotoFormat format = NkPhotoFormat::NK_PHOTO_FORMAT_UNKNOWN;
			uint64 width = 0;
			uint64 height = 0;
			int32 orientation = 1; ///< étiquette EXIF d'un JPEG (1 à 8) ; 1 = droite
			bool complete = false; ///< la structure du fichier va jusqu'à sa marque de fin
	};

	NkPhotoProbeResult NkPhotoProbe(const uint8 *data, usize size) noexcept;

	struct NkPhotoImportOptions {
			uint32 maxSide = 1024;						 ///< grand côté de l'image gardée (0 = taille d'origine)
			uint64 maxSourceBytes = 64ull * 1024 * 1024; ///< poids maximal du fichier lu
			uint64 maxSourcePixels = 64ull * 1000000;	 ///< dimensions maximales décodées (64 millions de pixels)
	};

	struct NkPhotoImportResult {
			NkPhotoError error = NkPhotoError::NK_PHOTO_ERROR_UNREADABLE;
			NkPhotoFormat format = NkPhotoFormat::NK_PHOTO_FORMAT_UNKNOWN;
			NkImage image; ///< RGBA8, droite, réduite ; vide si error != NONE
			uint32 sourceWidth = 0;
			uint32 sourceHeight = 0;

			bool Ok() const noexcept {
				return error == NkPhotoError::NK_PHOTO_ERROR_NONE;
			}
	};

	bool NkPhotoImportMemory(const uint8 *data, usize size, const NkPhotoImportOptions &options,
							 NkPhotoImportResult &out) noexcept;
	bool NkPhotoImportFile(const NkString &path, const NkPhotoImportOptions &options, NkPhotoImportResult &out) noexcept;

	/// Écriture d'une image NEUVE (aucune métadonnée). `maxBytes` : poids maximal ; l'image est d'abord recompressée
	/// (JPEG), puis réduite, jusqu'à tenir. Écriture atomique : l'ancienne image reste entière si l'écriture échoue.
	struct NkPhotoSaveOptions {
			bool jpeg = false; ///< faux : PNG, au pixel près et avec transparence
			int32 quality = 90;
			uint64 maxBytes = 0; ///< 0 = sans limite
	};

	NkPhotoError NkPhotoSave(const NkImage &image, const NkString &path, const NkPhotoSaveOptions &options = {}) noexcept;

	/// Tourne une image RGBA8 dans le sens horaire (0, 90, 180, 270), PUIS la retourne en miroir si demandé.
	NkImage NkPhotoOrient(const NkImage &source, int32 clockwise, bool mirror) noexcept;

	/// Recadrage : le rectangle (en pixels de la source, borné à elle) est ramené à outW x outH. `round` rend
	/// transparent ce qui sort du disque inscrit, avec un bord adouci d'un pixel.
	struct NkPhotoCropRect {
			float32 x = 0.f;
			float32 y = 0.f;
			float32 width = 0.f;
			float32 height = 0.f;
	};

	NkImage NkPhotoCrop(const NkImage &source, const NkPhotoCropRect &rect, uint32 outW, uint32 outH,
						bool round = false) noexcept;

	/// Le plus grand rectangle centré de la source qui a le rapport demandé (largeur / hauteur) : sert au recadrage
	/// de départ et à la vue en direct, pour remplir un cadre SANS étirer l'image.
	NkPhotoCropRect NkPhotoCoverRect(uint32 sourceW, uint32 sourceH, float32 aspect) noexcept;

} // namespace nkentseu
