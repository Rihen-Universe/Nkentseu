/**
 * @file NkImage.h
 * @brief NkImage : chargement/sauvegarde/manipulation d'images, sans dépendance externe.
 *        Algorithmes inflate/deflate adaptés de stb_image v2.16 (public domain, Sean Barrett).
 * @ingroup NKImage
 *
 *          `NkImage` est un TYPE VALEUR : les fabriques rendent l'image par valeur (INVALIDE en cas d'échec, jamais
 *          nullptr), les méthodes d'instance rendent bool. Les pixels se libèrent seuls ; les tampons ENCODÉS (EncodePNG...)
 *          se rendent avec nkentseu::memory::NkFree, jamais free ni delete[].
 * @note Philosophie de l'API, règle de mémoire, disposition des pixels, fils : Docs/reference/fr/NKImage/NkImage.md
 * @note Exemple compilé : Docs/exemples/Runtime/NKImage/premiere_image.cpp
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKIMAGE_H__
#define __NKENTSEU_NKIMAGE_NKIMAGE_H__

#include "NkImageExport.h"
#include "NKMath/NKMath.h"		  // math::NkColor, math::NkIntRect
#include "NKStream/NkIResource.h" // interface ressource CPU commune
#include <cstdio>

namespace nkentseu {

	// ─────────────────────────────────────────────────────────────────────────────
	//  Formats pixel supportés
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @enum NkImagePixelFormat
	 * @brief Format d'un pixel en mémoire CPU : nombre de canaux, type et taille de chaque canal.
	 *
	 * LDR (Low Dynamic Range, entiers 8 bits par canal) :
	 *   NK_ImagePixelFormat_Gray_8 : 1 octet/pixel  : luminance
	 *   NK_ImagePixelFormat_Gray_A16 : 2 octets/pixel : luminance + alpha
	 *   NK_ImagePixelFormat_RGB24 : 3 octets/pixel : rouge, vert, bleu
	 *   NK_ImagePixelFormat_RGBA32 : 4 octets/pixel : rouge, vert, bleu, alpha
	 *
	 * HDR (High Dynamic Range, flottants 32 bits par canal) :
	 *   NK_ImagePixelFormat_RGB96_F : 12 octets/pixel : RGB flottant
	 *   NK_ImagePixelFormat_RGBA128_F : 16 octets/pixel : RGBA flottant
	 */
	enum class NkImagePixelFormat : uint8 {
		NK_ImagePixelFormat_Unknown = 0, ///< Format inconnu ou image vide
		NK_ImagePixelFormat_Gray_8 = 1, ///< Gris, 1 octet par pixel
		NK_ImagePixelFormat_Gray_A16 = 2, ///< Gris et alpha, 2 octets par pixel
		NK_ImagePixelFormat_RGB24 = 3, ///< Rouge, vert, bleu, 3 octets par pixel
		NK_ImagePixelFormat_RGBA32 = 4, ///< Rouge, vert, bleu, alpha, 4 octets par pixel
		NK_ImagePixelFormat_RGBA128_F = 5, ///< Rouge, vert, bleu, alpha en réels 32 bits, 16 octets par pixel
		NK_ImagePixelFormat_RGB96_F = 6, ///< Rouge, vert, bleu en réels 32 bits, 12 octets par pixel
	};

	/**
	 * @fn ChannelsOf
	 * @brief Donne le nombre de canaux d'un format de pixel (gris 1, gris et alpha 2, RGB 3, RGBA 4).
	 * @param f Format de pixel à interroger.
	 * @return Le nombre de canaux, de 1 à 4 ; 0 pour NK_ImagePixelFormat_Unknown ou une valeur inconnue.
	 * @note Évaluable à la compilation (constexpr) ; sans état, utilisable depuis n'importe quel fil.
	 */
	NKIMG_INLINE constexpr int32 ChannelsOf(NkImagePixelFormat f) noexcept {
		switch (f) {
			case NkImagePixelFormat::NK_ImagePixelFormat_Gray_8:
				return 1;
			case NkImagePixelFormat::NK_ImagePixelFormat_Gray_A16:
				return 2;
			case NkImagePixelFormat::NK_ImagePixelFormat_RGB24:
				return 3;
			case NkImagePixelFormat::NK_ImagePixelFormat_RGBA32:
				return 4;
			case NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F:
				return 4;
			case NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F:
				return 3;
			default:
				return 0;
		}
	}

	/**
	 * @fn BytesPerPixelOf
	 * @brief Donne la taille en octets d'un pixel complet (tous ses canaux) pour un format donné.
	 * @param f Format de pixel à interroger.
	 * @return La taille en octets : 1, 2, 3 ou 4 pour les formats 8 bits, 12 (RGB96F) ou 16 (RGBA128F) pour les
	 *         formats flottants ; 0 pour un format inconnu.
	 * @note Évaluable à la compilation (constexpr) ; sans état, utilisable depuis n'importe quel fil.
	 */
	NKIMG_INLINE constexpr int32 BytesPerPixelOf(NkImagePixelFormat f) noexcept {
		switch (f) {
			case NkImagePixelFormat::NK_ImagePixelFormat_Gray_8:
				return 1;
			case NkImagePixelFormat::NK_ImagePixelFormat_Gray_A16:
				return 2;
			case NkImagePixelFormat::NK_ImagePixelFormat_RGB24:
				return 3;
			case NkImagePixelFormat::NK_ImagePixelFormat_RGBA32:
				return 4;
			case NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F:
				return 16;
			case NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F:
				return 12;
			default:
				return 0;
		}
	}

	// ─────────────────────────────────────────────────────────────────────────────
	//  Formats de fichier supportés
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @enum NkImageFormat
	 * @brief Format de fichier d'une image (conteneur et compression), reconnu par sa signature binaire.
	 *
	 * NkImage::DetectFormat() le déduit des premiers octets du fichier (les « nombres magiques »), pas de
	 * l'extension du nom.
	 */
	enum class NkImageFormat : uint8 {
		NK_ImageFormat_Unknown = 0, ///< Format non reconnu
		NK_ImageFormat_PNG,	 ///< Portable Network Graphics (.png)
		NK_ImageFormat_JPEG, ///< JPEG (.jpg, .jpeg)
		NK_ImageFormat_BMP,	 ///< Windows Bitmap (.bmp)
		NK_ImageFormat_TGA,	 ///< Truevision TGA (.tga)
		NK_ImageFormat_HDR,	 ///< Radiance HDR (.hdr) : RGB96F
		NK_ImageFormat_PPM,	 ///< Portable Pixmap (.ppm)
		NK_ImageFormat_PGM,	 ///< Portable Graymap (.pgm)
		NK_ImageFormat_PBM,	 ///< Portable Bitmap (.pbm)
		NK_ImageFormat_QOI,	 ///< Quite OK Image (.qoi)
		NK_ImageFormat_GIF,	 ///< Graphics Interchange Format (.gif)
		NK_ImageFormat_ICO,	 ///< Windows Icon (.ico)
		NK_ImageFormat_SVG,	 ///< Scalable Vector Graphics (.svg) : rastérisé via NkSVGCodec
		NK_ImageFormat_EXR,	 ///< OpenEXR (.exr) : RGB96F / RGBA128F via NkEXRCodec
		NK_ImageFormat_WebP, ///< WebP (.webp), avec ou sans pertes, transparence comprise
	};

	// ─────────────────────────────────────────────────────────────────────────────
	//  Filtres de redimensionnement
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @enum NkResizeFilter
	 * @brief Filtre d'interpolation utilisé par NkImage::Resize() pour calculer les pixels de l'image redimensionnée.
	 *
	 *   NK_ResizeFilter_Nearest : plus proche voisin (rapide, effet pixelisé)
	 *   NK_ResizeFilter_Bilinear : bilinéaire (bon compromis qualité/vitesse, défaut)
	 *   NK_ResizeFilter_Bicubic : bicubique (meilleure qualité, plus lent)
	 *   NK_ResizeFilter_Lanczos_3 : Lanczos-3 (qualité maximale, lent)
	 *   NK_ResizeFilter_Area : moyenne par cellule, pondérée par l'alpha (réduction sans crénelage,
	 *                  sans halo de la couleur du fond sur les bords transparents)
	 */
	enum class NkResizeFilter : uint8 {
		NK_ResizeFilter_Nearest, ///< Plus proche voisin
		NK_ResizeFilter_Bilinear, ///< Bilinéaire
		NK_ResizeFilter_Bicubic, ///< Bicubique
		NK_ResizeFilter_Lanczos_3, ///< Lanczos à 3 lobes
		NK_ResizeFilter_Area, ///< Moyenne par cellule
	};

	// ─────────────────────────────────────────────────────────────────────────────
	//  NkImage
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @class NkImage
	 * @brief Image en mémoire CPU, type valeur : elle possède ses pixels et les libère à la fin de sa portée.
	 *
	 * PROPRIÉTÉ :
	 *   Par défaut (mOwning=true), NkImage possède son buffer pixel et le libère
	 *   dans le destructeur.  Les images créées via Wrap() sont non-owning
	 *   (mOwning=false) : elles n'appellent jamais free sur les pixels.
	 *
	 * COPIE :
	 *   La copie par valeur est désactivée (= delete) pour éviter les doubles-free
	 *   accidentels.  Utiliser Copy() (deep clone) ou le move constructor.
	 *
	 * STRIDE :
	 *   Le stride (bytes par ligne) est aligné sur 4 octets : stride = (w*bpp+3)&~3.
	 *   Utiliser RowPtr(y) pour accéder à la ligne y de façon portable.
	 */
	class NKENTSEU_IMAGE_API NkImage : public NkIResource {
		public:
			// ── Cycle de vie ──────────────────────────────────────────────────────────

			/**
			 * @brief Construit une image vide et invalide (pas de pixels, largeur et hauteur nulles).
			 */
			NkImage() noexcept = default;

			/**
			 * @brief Détruit l'image et libère ses pixels si elle les possède (pas pour une vue Wrap()).
			 * Virtuel (hérité de NkIResource). C'est le SEUL chemin de libération des
			 * pixels avec Unload() : il n'y a plus de Free() ni d'instance du tas.
			 */
			~NkImage() noexcept override;

			/**
			 * @brief Copie interdite, pour éviter qu'un même tampon soit libéré deux fois ; utiliser Copy().
			 */
			NkImage(const NkImage &) = delete;
			/**
			 * @brief Affectation par copie interdite ; utiliser Copy() ou le déplacement.
			 */
			NkImage &operator=(const NkImage &) = delete;

			/**
			 * @brief Construit l'image en reprenant le tampon de `other`, sans copie ni allocation.
			 * @param other Image dont on reprend les pixels ; elle reste vide et INVALIDE après l'appel.
			 */
			NkImage(NkImage &&other) noexcept;

			/**
			 * @fn operator=
			 * @brief Affectation par déplacement : libère les pixels actuels puis reprend ceux de `other`, sans copie.
			 * L'auto-affectation est sans effet (this == &other est testé).
			 * @param other Image dont on reprend les pixels ; elle reste vide et INVALIDE après l'appel.
			 * @return *this.
			 */
			NkImage &operator=(NkImage &&other) noexcept;

			// ── API INSTANCE : Create / Load, opèrent sur *this, retournent bool ────
			//    Ces méthodes libèrent automatiquement le buffer précédent avant
			//    d'initialiser *this.  Elles sont pensées pour une utilisation en valeur
			//    (NkImage img; img.Load("foo.png")).

			/**
			 * @fn Create
			 * @brief Crée une image de dimensions (width × height) en mémoire, remplie avec
			 * la couleur `color` (composantes RGBA dans math::NkColor).
			 *
			 * @param width            Largeur en pixels (> 0).
			 * @param height           Hauteur en pixels (> 0).
			 * @param color            Couleur de remplissage (RGBA).
			 * @param desiredChannels  Nombre de canaux souhaité (1–4, défaut 4 → RGBA32).
			 * @return true si l'allocation a réussi et *this est valide.
			 */
			bool Create(uint32 width, uint32 height, math::NkColor color, int32 desiredChannels = 4) noexcept;

			// ── NkIResource : surcharges « minces » (signatures EXACTES de
			//    l'interface). Elles délèguent aux versions riches ci-dessous.
			//    Important : les versions riches n'ont PLUS de paramètre par
			//    défaut, afin que LoadFromMemory(data, size) (2 args) résolve
			//    sans ambiguïté vers l'override d'interface et non vers la
			//    version à 3 arguments (sinon name-hiding + classe abstraite).

			/**
			 * @brief Charge un fichier image en gardant ses canaux natifs (interface NkIResource ; appelle Load(path,
			 * 0)).
			 * @param path Chemin UTF-8 du fichier.
			 * @return true si le chargement et le décodage ont réussi.
			 */
			bool LoadFromFile(const char *path) override {
				return Load(path, 0);
			}

			/**
			 * @brief Charge une image encodée depuis un tampon mémoire, canaux natifs (interface NkIResource).
			 * @param data Données encodées, lues pendant l'appel seulement.
			 * @param size Taille de `data` en octets.
			 * @return true si le décodage a réussi.
			 */
			bool LoadFromMemory(const void *data, usize size) override {
				return LoadFromMemory(data, size, 0);
			}

			/**
			 * @brief Charge une image depuis un flux : revient au début, lit tout le flux puis le décode (interface
			 * NkIResource).
			 * @param stream Flux à lire ; sa position change.
			 * @return true si au moins 4 octets ont été lus et que le décodage a réussi.
			 */
			bool LoadFromStream(NkStream &stream) override;

			/**
			 * @fn Load
			 * @brief Charge une image depuis un fichier sur disque.
			 * Sur Android, tente automatiquement l'AAssetManager si fopen échoue.
			 *
			 * @param path             Chemin UTF-8 vers le fichier image.
			 * @param desiredChannels  0 = canaux natifs du fichier, 1–4 = conversion forcée.
			 * @return true si le chargement et le décodage ont réussi.
			 */
			bool Load(const char *path, int32 desiredChannels = 0) noexcept;

			/**
			 * @fn LoadFromMemory
			 * @brief Charge une image encodée (PNG, JPEG...) depuis un tampon d'octets, en gardant ses canaux natifs.
			 * Évite un static_cast côté appelant tout en conservant un chemin direct.
			 * @param data Données encodées ; elles restent à l'appelant et ne sont lues que pendant l'appel.
			 * @param size Taille de `data` en octets.
			 * @return true si le décodage a réussi et que *this est valide.
			 */
			bool LoadFromMemory(const uint8 *data, usize size) noexcept {
				return LoadFromMemory(data, size, 0);
			}

			/**
			 * @fn LoadFromMemory
			 * @brief Charge une image depuis un buffer mémoire brut (void*), canaux explicites.
			 * Surcharge pratique pour les APIs C qui manipulent void* (ex: fread).
			 * Délègue vers la surcharge const uint8* après un static_cast sécurisé.
			 *
			 * @param data             Pointeur vers les données encodées (PNG, JPEG, …).
			 * @param size             Taille du buffer en octets.
			 * @param desiredChannels  0 = canaux natifs, 1–4 = conversion forcée.
			 * @return true si le chargement et le décodage ont réussi.
			 */
			bool LoadFromMemory(const void *data, usize size, int32 desiredChannels) noexcept;

			/**
			 * @fn LoadFromMemory
			 * @brief Charge une image depuis un buffer mémoire typé uint8*, canaux explicites.
			 * C'est l'implémentation réelle ; la surcharge void* délègue ici.
			 *
			 * @param data             Pointeur vers les données encodées.
			 * @param size             Taille du buffer en octets (>= 4).
			 * @param desiredChannels  0 = canaux natifs, 1–4 = conversion forcée.
			 * @return true si le chargement et le décodage ont réussi.
			 */
			bool LoadFromMemory(const uint8 *data, usize size, int32 desiredChannels) noexcept;

			// ── FABRIQUES : retournent une NkImage PAR VALEUR ─────────────────────────
			//    Le resultat se detruit tout seul. En cas d'echec il est INVALIDE
			//    (IsValid()==false) : il n'y a pas de nullptr a tester.

			/**
			 * @fn Create
			 * @brief Fabrique une image remplie d'une couleur RGBA tassée dans un entier, rendue par valeur.
			 *
			 * @param width            Largeur en pixels.
			 * @param height           Hauteur en pixels.
			 * @param desiredChannels  0 ou 4 → RGBA32, 1 → Gray8, 2 → Gray_A16, 3 → RGB24.
			 * @param color            Couleur RGBA packed big-endian : 0xRRGGBBAA.
			 *                         0x00000000 = transparent black (buffer zero-fill).
			 * @return La nouvelle image, ou une image INVALIDE en cas d'échec.
			 */
			static NkImage Create(uint32 width, uint32 height, int32 desiredChannels = 0, uint32 color = 0) noexcept;

			/**
			 * @fn Create
			 * @brief Fabrique une image d'un format de pixel donné, remplie d'une couleur, rendue par valeur.
			 * Plus précise que la version par canaux quand on connaît le format exact (formats flottants compris).
			 *
			 * @param width  Largeur en pixels.
			 * @param height Hauteur en pixels.
			 * @param fmt    Format de pixel de l'image.
			 * @param color  Couleur RGBA tassée, octet fort en premier (0xRRGGBBAA) ; 0 = noir transparent.
			 * @return La nouvelle image, ou une image INVALIDE en cas d'échec (taille nulle, format inconnu, mémoire).
			 */
			static NkImage Create(uint32 width, uint32 height, NkImagePixelFormat fmt, uint32 color = 0) noexcept;

			// ── NkIResource : surcharges Save « minces » (signatures exactes) ───────────
			//    Délèguent aux variantes riches. SaveToMemory encode en PNG par défaut
			//    (lossless universel) ; `out` est alloué via NkAlloc → NkFree (voir
			//    EncodePNG). Le format de SaveToFile/Stream est PNG si l'extension
			//    n'est pas explicite (SaveToStream) ou déduit de l'extension (SaveToFile).

			/**
			 * @brief Sauvegarde l'image dans le format déduit de l'extension, qualité JPEG 90 (interface NkIResource).
			 * @param path Chemin du fichier à écrire.
			 * @return true si l'écriture a réussi (voir Save()).
			 */
			bool SaveToFile(const char *path) const override {
				return Save(path, 90);
			}

			/**
			 * @brief Encode l'image en PNG dans un tampon mémoire (interface NkIResource).
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param size Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi.
			 */
			bool SaveToMemory(uint8 *&out, usize &size) const override {
				return EncodePNG(out, size);
			}

			/**
			 * @brief Encode l'image en PNG et écrit le résultat dans le flux (interface NkIResource).
			 * @param stream Flux de destination.
			 * @return true si l'image est valide, l'encodage a réussi et tous les octets ont été écrits.
			 */
			bool SaveToStream(NkStream &stream) const override;

			// ── Sauvegarde sur disque ──────────────────────────────────────────────────

			/**
			 * @fn Save
			 * @brief Sauvegarde l'image dans le format déduit de l'extension du chemin.
			 * Extensions reconnues : png, jpg/jpeg, bmp, tga, ppm/pgm, hdr, exr, qoi, gif, webp (WebP sans perte).
			 *
			 * @param path    Chemin de sortie (l'extension détermine le format).
			 * @param quality Qualité JPEG [1–100], ignoré pour les autres formats.
			 * @return true si l'écriture a réussi ; false si l'extension n'est pas reconnue ou si l'encodage ou
			 *         l'écriture échoue.
			 */
			bool Save(const char *path, int32 quality = 90) const noexcept;
			/**
			 * @fn SavePNG
			 * @brief Encode l'image en PNG (sans perte) et l'écrit dans un fichier.
			 * @param path Chemin du fichier à écrire (remplacé s'il existe).
			 * @return true si l'encodage et l'écriture ont réussi.
			 */
			bool SavePNG(const char *path) const noexcept;
			/**
			 * @fn SaveJPEG
			 * @brief Encode l'image en JPEG (avec perte) et l'écrit dans un fichier.
			 * @param path Chemin du fichier à écrire (remplacé s'il existe).
			 * @param quality Qualité JPEG de 1 (fichier le plus petit) à 100 (meilleure image).
			 * @return true si l'encodage et l'écriture ont réussi.
			 */
			bool SaveJPEG(const char *path, int32 quality = 90) const noexcept;
			/**
			 * @fn SaveBMP
			 * @brief Encode l'image en BMP (Windows Bitmap, non compressé) et l'écrit dans un fichier.
			 * @param path Chemin du fichier à écrire (remplacé s'il existe).
			 * @return true si l'encodage et l'écriture ont réussi.
			 */
			bool SaveBMP(const char *path) const noexcept;
			/**
			 * @fn SaveTGA
			 * @brief Encode l'image en TGA (Truevision) et l'écrit dans un fichier.
			 * @param path Chemin du fichier à écrire (remplacé s'il existe).
			 * @return true si l'encodage et l'écriture ont réussi.
			 */
			bool SaveTGA(const char *path) const noexcept;
			/**
			 * @fn SavePPM
			 * @brief Écrit l'image en Netpbm binaire : PGM (P5) pour une image grise, PPM (P6) sinon.
			 * @param path Chemin du fichier à écrire (remplacé s'il existe).
			 * @return true si l'écriture a réussi.
			 */
			bool SavePPM(const char *path) const noexcept;
			/**
			 * @fn SaveHDR
			 * @brief Écrit l'image en Radiance HDR (RGBE, plage dynamique étendue).
			 * @param path Chemin du fichier à écrire (remplacé s'il existe).
			 * @return true si l'écriture a réussi.
			 */
			bool SaveHDR(const char *path) const noexcept;
			/**
			 * @fn SaveEXR
			 * @brief Encode l'image en OpenEXR (lignes en flottants 32 bits, sans compression) et l'écrit dans un
			 * fichier.
			 * @param path Chemin du fichier à écrire (remplacé s'il existe).
			 * @return true si l'encodage et l'écriture ont réussi.
			 */
			bool SaveEXR(const char *path) const noexcept;
			/**
			 * @fn SaveQOI
			 * @brief Encode l'image en QOI (Quite OK Image, sans perte) et l'écrit dans un fichier.
			 * @param path Chemin du fichier à écrire (remplacé s'il existe).
			 * @return true si l'encodage et l'écriture ont réussi.
			 */
			bool SaveQOI(const char *path) const noexcept;
			/**
			 * @fn SaveGIF
			 * @brief Encode l'image en GIF (palette de 256 couleurs par coupe médiane, compression LZW) et l'écrit.
			 * @param path Chemin du fichier à écrire (remplacé s'il existe).
			 * @return true si l'encodage et l'écriture ont réussi.
			 */
			bool SaveGIF(const char *path) const noexcept;
			/**
			 * @fn SaveWebP
			 * @brief Encode l'image en WebP et l'écrit dans un fichier ; l'écriture est toujours SANS PERTE.
			 * @param path Chemin du fichier à écrire (remplacé s'il existe).
			 * @param lossless Réservé : l'écriture avec pertes n'existe pas encore, la valeur est ignorée.
			 * @param quality Réservé à l'écriture avec pertes (1 à 100), ignoré pour l'instant.
			 * @return true si l'encodage et l'écriture ont réussi.
			 */
			bool SaveWebP(const char *path, bool lossless = true, int32 quality = 90) const noexcept;
			/**
			 * @fn SaveSVG
			 * @brief Écriture SVG d'une image matricielle : non implémentée (il faudrait la vectoriser).
			 * @param path Ignoré.
			 * @return Toujours false.
			 */
			bool SaveSVG(const char *path) const noexcept;

			// ── Encodage en mémoire ────────────────────────────────────────────────────
			//
			//    `out` est alloué via NkAlloc (allocateur NKMemory).
			//    L'appelant DOIT libérer avec : nkentseu::memory::NkFree(out)
			//    NE PAS utiliser std::free / delete[] : incompatible avec NkAlloc
			//    et provoque une corruption du heap sur Windows (exception c0000374).

			/**
			 * @fn EncodePNG
			 * @brief Encode l'image en PNG dans un tampon mémoire.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param size Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi.
			 */
			bool EncodePNG(uint8 *&out, usize &size) const noexcept;
			/**
			 * @fn EncodeJPEG
			 * @brief Encode l'image en JPEG dans un tampon mémoire.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param size Reçoit la taille du tampon en octets.
			 * @param quality Qualité JPEG de 1 (fichier le plus petit) à 100 (meilleure image).
			 * @return true si l'encodage a réussi.
			 */
			bool EncodeJPEG(uint8 *&out, usize &size, int32 quality = 90) const noexcept;
			/**
			 * @fn EncodeBMP
			 * @brief Encode l'image en BMP dans un tampon mémoire.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param size Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi.
			 */
			bool EncodeBMP(uint8 *&out, usize &size) const noexcept;
			/**
			 * @fn EncodeTGA
			 * @brief Encode l'image en TGA dans un tampon mémoire.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param size Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi.
			 */
			bool EncodeTGA(uint8 *&out, usize &size) const noexcept;
			/**
			 * @fn EncodeQOI
			 * @brief Encode l'image en QOI dans un tampon mémoire.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param size Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi.
			 */
			bool EncodeQOI(uint8 *&out, usize &size) const noexcept;

			// ── Manipulation in-place ──────────────────────────────────────────────────

			/**
			 * @fn FlipVertical
			 * @brief Retourne l'image verticalement (flip autour de l'axe horizontal).
			 */
			void FlipVertical() noexcept;

			/**
			 * @fn FlipHorizontal
			 * @brief Retourne l'image horizontalement (flip autour de l'axe vertical).
			 */
			void FlipHorizontal() noexcept;

			/**
			 * @fn PremultiplyAlpha
			 * @brief Pré-multiplie les canaux RGB par l'alpha.
			 * Opération destructrice : ne s'applique qu'aux images NK_ImagePixelFormat_RGBA32.
			 * Utile avant l'upload GPU pour le blending correct.
			 */
			void PremultiplyAlpha() noexcept;

			/**
			 * @fn Convert
			 * @brief Convertit l'image vers un nouveau format pixel.
			 * Rend la nouvelle image PAR VALEUR ; *this n'est pas modifiée.
			 * Si newFmt == mFormat, fait un clone pur.
			 * Conversions HDR↔LDR supportées : un flottant est borné à [0, 1] puis arrondi sur 0..255, un octet
			 * devient sa valeur sur 255.
			 * @note Avant le 25/12/2026, les flottants étaient lus comme des octets, et vers un format flottant
			 *       le pas de ligne annoncé dépassait le tampon alloué.
			 * @param newFmt Format de pixel de l'image rendue.
			 * @return La nouvelle image, ou une image INVALIDE si *this l'est ou si la conversion échoue.
			 */
			NkImage Convert(NkImagePixelFormat newFmt) const noexcept;

			/**
			 * @fn Resize
			 * @brief Redimensionne l'image à (nw × nh) pixels.
			 * Rend la nouvelle image PAR VALEUR ; *this n'est pas modifiée.
			 *
			 * @param nw Nouvelle largeur en pixels (> 0).
			 * @param nh Nouvelle hauteur en pixels (> 0).
			 * @param f  Filtre d'interpolation (défaut : NK_ResizeFilter_Bilinear).
			 * @return L'image redimensionnée, ou une image INVALIDE si *this l'est ou si nw ou nh n'est pas positif.
			 */
			NkImage Resize(int32 nw, int32 nh,
						   NkResizeFilter f = NkResizeFilter::NK_ResizeFilter_Bilinear) const noexcept;

			/**
			 * @fn ReduceHalf
			 * @brief Reduit l'image d'un facteur EXACTEMENT 2 par moyenne de blocs 2x2.
			 * Rend la nouvelle image PAR VALEUR ; *this n'est pas modifiee.
			 *
			 * C'est le niveau de mipmap suivant, et pas un `Resize(w/2, h/2)` :
			 * `Resize` interpole en bilineaire (deux echantillons par axe), ce qui
			 * n'est PAS la moyenne des quatre pixels d'origine. Un niveau de mipmap
			 * se juge sur cette moyenne : c'est aussi ce que produit le GPU quand il
			 * genere la chaine lui-meme, donc precalculer avec ce filtre ne change
			 * pas l'image, seulement le moment ou elle est calculee.
			 *
			 * Dimensions impaires : la regle usuelle des mipmaps, `max(1, n / 2)`.
			 * La colonne (ou la ligne) surnumeraire est repliee sur la derniere,
			 * ce qui evite d'oublier le bord.
			 *
			 * @return L'image reduite, ou une image INVALIDE si *this l'est ou si
			 *         elle mesure deja 1x1 (il n'y a pas de niveau suivant).
			 */
			NkImage ReduceHalf() const noexcept;

			/**
			 * @fn Blit
			 * @brief Copie (blit) l'image `src` entière dans *this à la position (dstX, dstY).
			 * Les deux images doivent avoir le même format pixel.
			 * Les débordements sont clippés silencieusement.
			 *
			 * @param src   Image source (image entière).
			 * @param dstX  Colonne de destination dans *this.
			 * @param dstY  Ligne de destination dans *this.
			 */
			void Blit(const NkImage &src, int32 dstX, int32 dstY) noexcept;

			/**
			 * @fn BlitRegion
			 * @brief Copie (blit) une sous-région de `src` dans une sous-région de *this,
			 * avec redimensionnement optionnel par interpolation bilinéaire.
			 *
			 * Cette méthode est la version la plus générale du blit :
			 *
			 *   - Si srcRegion est vide (width==0 && height==0), toute l'image src est utilisée.
			 *   - Si dstRegion est vide (width==0 && height==0), les pixels sont copiés
			 *     à partir de (dstRegion.left, dstRegion.top) sans redimensionnement
			 *     (équivalent à Blit avec région source).
			 *   - Si srcRegion et dstRegion ont des dimensions différentes, la région
			 *     source est redimensionnée par interpolation bilinéaire pour s'adapter
			 *     exactement à la région de destination.  Cela permet de faire du scaling
			 *     ciblé sur une zone précise sans créer d'image intermédiaire.
			 *
			 * Pré-conditions :
			 *   - *this et src doivent être valides (IsValid()==true).
			 *   - *this et src doivent avoir le même format pixel.
			 *
			 * Comportement des débordements :
			 *   - Les régions source et destination sont clippées aux bornes de leurs
			 *     images respectives avant toute opération.
			 *   - Si après clipping il ne reste rien à copier, la méthode retourne true
			 *     sans effectuer de travail (pas une erreur).
			 *
			 * Exemple d'utilisation :
			 * @code
			 *   // Colle le sprite src[10,20,64,64] dans atlas[100,200,128,128]
			 *   // en l'étirant (scale 1:2 sur chaque axe) :
			 *   atlas.BlitRegion(sprite,
			 *       math::NkIntRect{10, 20, 64, 64},   // srcRegion
			 *       math::NkIntRect{100, 200, 128, 128} // dstRegion
			 *   );
			 * @endcode
			 *
			 * @param src        Image source.
			 * @param srcRegion  Sous-région rectangulaire à lire dans src.
			 *                   Si width==0 && height==0 : toute l'image src.
			 * @param dstRegion  Sous-région rectangulaire de destination dans *this.
			 *                   Si width==0 && height==0 : copie sans redimensionnement
			 *                   à partir de (dstRegion.left, dstRegion.top).
			 * @return true si l'opération s'est terminée sans erreur.
			 *         false si les images sont invalides ou si les formats diffèrent.
			 */
			bool BlitRegion(const NkImage &src, const math::NkIntRect &srcRegion,
							const math::NkIntRect &dstRegion) noexcept;

			/**
			 * @fn BlitRegion
			 * @brief Copie une sous-région de `src` dans une sous-région de *this en choisissant le filtre de mise à
			 * l'échelle.
			 *
			 * Filtres honorés : NK_ResizeFilter_Nearest ; NK_ResizeFilter_Area (images 8 bits, moyenne pondérée par
			 * l'alpha) ; NK_ResizeFilter_Lanczos_3 (images 8 bits) ; tout autre cas, Bicubic compris, en bilinéaire.
			 *
			 * @param src       Image source, de même format de pixel que *this.
			 * @param srcRegion Région à lire dans src ; largeur ou hauteur nulle = toute l'image src.
			 * @param dstRegion Région à écrire dans *this ; largeur ou hauteur nulle = tout *this.
			 * @param filter    Filtre d'interpolation quand les deux régions n'ont pas la même taille.
			 * @return true si l'opération s'est terminée (rien à copier après découpe compris) ; false si une image est
			 *         invalide ou si les formats diffèrent.
			 */
			bool BlitRegion(const NkImage &src, const math::NkIntRect &srcRegion, const math::NkIntRect &dstRegion,
							NkResizeFilter filter) noexcept;

			/**
			 * @fn Crop
			 * @brief Rend une sous-région comme nouvelle image, PAR VALEUR ; *this intacte.
			 * Les coordonnées doivent être entièrement dans les bornes.
			 *
			 * @param x Colonne du coin supérieur gauche de la région, en pixels (>= 0).
			 * @param y Ligne du coin supérieur gauche de la région, en pixels (>= 0).
			 * @param w Largeur de la région en pixels (> 0).
			 * @param h Hauteur de la région en pixels (> 0).
			 * @return La sous-région, ou une image INVALIDE si *this l'est ou si la région sort des bornes.
			 */
			NkImage Crop(int32 x, int32 y, int32 w, int32 h) const noexcept;

			// ── Copies ────────────────────────────────────────────────────────────────

			/**
			 * @fn Copy
			 * @brief Clone profond, rendu PAR VALEUR : mêmes pixels, même format.
			 * Ne touche pas à *this ; le clone est rendu PAR VALEUR.
			 *
			 * @return Le clone, ou une image INVALIDE si *this l'est.
			 */
			NkImage Copy() const noexcept;

			/**
			 * @fn Copy
			 * @brief Copie une région de `src` dans *this à la position (dstX, dstY).
			 * API instance : opère sur *this, ne fait aucune allocation.
			 *
			 * Pré-conditions :
			 *   - *this et src doivent être valides (IsValid()==true).
			 *   - *this et src doivent avoir le même format pixel.
			 *   - *this doit être suffisamment grand pour accueillir la région.
			 *
			 * @param src   Image source.
			 * @param dstX  Colonne de destination dans *this.
			 * @param dstY  Ligne de destination dans *this.
			 * @param area  Région rectangulaire à copier dans src (NkIntRect).
			 *              Si area.width==0 && area.height==0, copie l'image entière.
			 * @param clip  true  → les débordements sont clippés silencieusement.
			 *              false → retourne false si quoi que ce soit sort des bornes.
			 * @return true si la copie a réussi (ou n'avait rien à faire après clip).
			 */
			bool Copy(const NkImage &src, int32 dstX, int32 dstY, const math::NkIntRect &area,
					  bool clip = true) noexcept;

			/**
			 * @fn CopyTo
			 * @brief Copie *this dans une image existante `dst` sans allocation.
			 * Exige : même format ET mêmes dimensions.  Ne modifie pas dst en cas d'échec.
			 *
			 * @param dst Image de destination, déjà créée, de même format et de mêmes dimensions que *this.
			 * @return true si la copie a réussi.
			 */
			bool CopyTo(NkImage &dst) const noexcept;

			/**
			 * @fn CopyAs
			 * @brief Retourne un clone éventuellement converti vers `fmt`.
			 * Si fmt == mFormat, équivalent à Copy() (pas de conversion inutile).
			 * Ne touche pas à *this ; le clone est rendu PAR VALEUR.
			 *
			 * @param fmt Format de pixel du clone.
			 * @return Le clone converti, ou une image INVALIDE si *this l'est ou fmt inconnu.
			 */
			NkImage CopyAs(NkImagePixelFormat fmt) const noexcept;

			// ── Accès aux métadonnées ─────────────────────────────────────────────────

			/**
			 * @fn Pixels
			 * @brief Donne accès en écriture au premier octet des pixels (ligne 0, colonne 0).
			 * @return Pointeur vers les pixels, ou nullptr si l'image est invalide. Il reste à l'image : ne pas le
			 *         libérer ; il devient invalide après Unload(), un déplacement ou la destruction de l'image.
			 * @note Les lignes sont espacées de Stride() octets, pas de Width() × BytesPerPixel().
			 */
			NKIMG_INLINE uint8 *Pixels() noexcept {
				return mPixels;
			}

			/**
			 * @fn Pixels
			 * @brief Donne accès en lecture au premier octet des pixels (ligne 0, colonne 0).
			 * @return Pointeur vers les pixels, ou nullptr si l'image est invalide ; il reste à l'image.
			 */
			NKIMG_INLINE const uint8 *Pixels() const noexcept {
				return mPixels;
			}

			/**
			 * @fn Width
			 * @brief Donne la largeur de l'image.
			 * @return La largeur en pixels ; 0 pour une image vide (construite par défaut ou après Unload()).
			 */
			NKIMG_INLINE int32 Width() const noexcept {
				return mWidth;
			}

			/**
			 * @fn Height
			 * @brief Donne la hauteur de l'image.
			 * @return La hauteur en pixels ; 0 pour une image vide (construite par défaut ou après Unload()).
			 */
			NKIMG_INLINE int32 Height() const noexcept {
				return mHeight;
			}

			/**
			 * @fn Channels
			 * @brief Donne le nombre de canaux du format de pixel de l'image (voir ChannelsOf).
			 * @return Le nombre de canaux, de 1 à 4 ; 0 si le format est inconnu.
			 */
			NKIMG_INLINE int32 Channels() const noexcept {
				return ChannelsOf(mFormat);
			}

			/**
			 * @fn BytesPP
			 * @brief Donne la taille d'un pixel de l'image en octets (voir BytesPerPixelOf).
			 * @return La taille d'un pixel en octets ; 0 si le format est inconnu.
			 */
			NKIMG_INLINE int32 BytesPP() const noexcept {
				return BytesPerPixelOf(mFormat);
			}

			/**
			 * @fn Stride
			 * @brief Donne le pas entre deux lignes de pixels, aligné sur 4 octets pour une image allouée par NKImage.
			 * @return Le nombre d'octets entre le début d'une ligne et le début de la suivante.
			 */
			NKIMG_INLINE int32 Stride() const noexcept {
				return mStride;
			}

			/**
			 * @fn Format
			 * @brief Donne le format de pixel de l'image en mémoire.
			 * @return Le format de pixel ; NK_ImagePixelFormat_Unknown pour une image vide.
			 */
			NKIMG_INLINE NkImagePixelFormat Format() const noexcept {
				return mFormat;
			}

			/**
			 * @fn SourceFormat
			 * @brief Donne le format du fichier dont l'image a été décodée.
			 * @return Le format de fichier d'origine ; NK_ImageFormat_Unknown si l'image n'a pas été chargée.
			 */
			NKIMG_INLINE NkImageFormat SourceFormat() const noexcept {
				return mSrcFmt;
			}

			/**
			 * @brief Dit si l'image contient des pixels utilisables (interface NkIResource).
			 * @return true si les pixels existent et que la largeur et la hauteur sont positives.
			 */
			NKIMG_INLINE bool IsValid() const noexcept override {
				return mPixels && mWidth > 0 && mHeight > 0;
			}

			/**
			 * @fn IsHDR
			 * @brief Dit si le format de pixel est flottant (HDR : RGB96F ou RGBA128F).
			 * @return true pour un format flottant 32 bits par canal.
			 */
			NKIMG_INLINE bool IsHDR() const noexcept {
				return mFormat == NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F ||
					   mFormat == NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F;
			}

			/**
			 * @fn TotalBytes
			 * @brief Donne la taille totale du tampon de pixels (Stride() × Height()).
			 * @return La taille en octets, bourrage de fin de ligne compris.
			 */
			NKIMG_INLINE usize TotalBytes() const noexcept {
				return usize(mStride) * mHeight;
			}

			/**
			 * @fn RowPtr
			 * @brief Donne le début de la ligne y, en tenant compte du pas entre lignes.
			 * @param y Indice de ligne, de 0 (en haut) à Height() - 1. N'est PAS vérifié.
			 * @return Pointeur vers le premier pixel de la ligne ; il reste à l'image.
			 */
			NKIMG_INLINE uint8 *RowPtr(int32 y) noexcept {
				return mPixels + usize(y) * mStride;
			}

			/**
			 * @fn RowPtr
			 * @brief Donne le début de la ligne y en lecture seule.
			 * @param y Indice de ligne, de 0 (en haut) à Height() - 1. N'est PAS vérifié.
			 * @return Pointeur constant vers le premier pixel de la ligne ; il reste à l'image.
			 */
			NKIMG_INLINE const uint8 *RowPtr(int32 y) const noexcept {
				return mPixels + usize(y) * mStride;
			}

			// ── Dessin CPU (rasterisation logicielle dans le buffer pixel) ────────────
			//    Formats LDR 8-bit (RGBA/RGB/RG/R). No-op si image invalide, hors
			//    bornes, ou HDR. Couleur = math::NkColor (= NkColor2D). SetPixel ECRASE
			//    (pas de blending) ; BlendPixel fait un src-over alpha.

			/**
			 * @fn SetPixel
			 * @brief Écrit un pixel en remplaçant l'ancien (sans mélange) ; sans effet hors de l'image, sur une image
			 * invalide ou HDR.
			 * @param x Colonne en pixels.
			 * @param y Ligne en pixels (0 en haut).
			 * @param c Couleur RGBA 8 bits ; seuls les canaux présents dans le format sont écrits.
			 */
			NKIMG_INLINE void SetPixel(int32 x, int32 y, const math::NkColor &c) noexcept {
				if (!mPixels || x < 0 || y < 0 || x >= mWidth || y >= mHeight || IsHDR())
					return;
				uint8 *p = RowPtr(y) + usize(x) * BytesPP();
				const int32 ch = Channels();
				if (ch >= 1)
					p[0] = c.r;
				if (ch >= 2)
					p[1] = c.g;
				if (ch >= 3)
					p[2] = c.b;
				if (ch >= 4)
					p[3] = c.a;
			}

			/**
			 * @fn GetPixel
			 * @brief Lit un pixel d'une image 8 bits.
			 * @param x Colonne en pixels.
			 * @param y Ligne en pixels (0 en haut).
			 * @return La couleur RGBA : un gris est recopié sur R, G et B ; alpha vaut 255 sans canal alpha ;
			 *         (0, 0, 0, 0) hors de l'image, sur une image invalide ou HDR.
			 */
			NKIMG_INLINE math::NkColor GetPixel(int32 x, int32 y) const noexcept {
				if (!mPixels || x < 0 || y < 0 || x >= mWidth || y >= mHeight || IsHDR())
					return math::NkColor(0, 0, 0, 0);
				const uint8 *p = RowPtr(y) + usize(x) * BytesPP();
				const int32 ch = Channels();
				const uint8 r = ch >= 1 ? p[0] : uint8(0);
				const uint8 g = ch >= 2 ? p[1] : r;
				const uint8 b = ch >= 3 ? p[2] : r;
				const uint8 a = ch >= 4 ? p[3] : uint8(255);
				return math::NkColor(r, g, b, a);
			}

			/**
			 * @fn BlendPixel
			 * @brief Mélange une couleur sur le pixel existant selon son alpha (« source par-dessus »).
			 * @param x Colonne en pixels.
			 * @param y Ligne en pixels (0 en haut).
			 * @param c Couleur à poser ; alpha 255 remplace le pixel, alpha 0 ne change rien.
			 */
			NKIMG_INLINE void BlendPixel(int32 x, int32 y, const math::NkColor &c) noexcept {
				if (c.a == 255) {
					SetPixel(x, y, c);
					return;
				}
				if (c.a == 0)
					return;
				const math::NkColor d = GetPixel(x, y);
				const uint32 a = c.a, ia = 255u - a;
				SetPixel(x, y,
						 math::NkColor(uint8((c.r * a + d.r * ia) / 255u), uint8((c.g * a + d.g * ia) / 255u),
									   uint8((c.b * a + d.b * ia) / 255u), uint8(a + d.a * ia / 255u)));
			}

			/**
			 * @fn Fill
			 * @brief Remplit toute l'image avec une couleur (remplacement, sans mélange ; sans effet sur une image
			 * HDR).
			 * @param c Couleur de remplissage.
			 */
			NKIMG_INLINE void Fill(const math::NkColor &c) noexcept {
				for (int32 y = 0; y < mHeight; ++y)
					for (int32 x = 0; x < mWidth; ++x)
						SetPixel(x, y, c);
			}

			/**
			 * @fn DrawHLine
			 * @brief Trace une ligne horizontale de x0 à x1 inclus à la ligne y (les pixels hors image sont ignorés).
			 * @param x0 Première colonne (l'ordre de x0 et x1 est indifférent).
			 * @param x1 Dernière colonne, incluse.
			 * @param y Ligne en pixels.
			 * @param c Couleur, écrite sans mélange.
			 */
			NKIMG_INLINE void DrawHLine(int32 x0, int32 x1, int32 y, const math::NkColor &c) noexcept {
				if (x0 > x1) {
					const int32 t = x0;
					x0 = x1;
					x1 = t;
				}
				for (int32 x = x0; x <= x1; ++x)
					SetPixel(x, y, c);
			}

			/**
			 * @fn DrawVLine
			 * @brief Trace une ligne verticale de y0 à y1 inclus à la colonne x (les pixels hors image sont ignorés).
			 * @param x Colonne en pixels.
			 * @param y0 Première ligne (l'ordre de y0 et y1 est indifférent).
			 * @param y1 Dernière ligne, incluse.
			 * @param c Couleur, écrite sans mélange.
			 */
			NKIMG_INLINE void DrawVLine(int32 x, int32 y0, int32 y1, const math::NkColor &c) noexcept {
				if (y0 > y1) {
					const int32 t = y0;
					y0 = y1;
					y1 = t;
				}
				for (int32 y = y0; y <= y1; ++y)
					SetPixel(x, y, c);
			}

			/**
			 * @fn DrawLine
			 * @brief Trace un segment entre deux points, extrémités comprises (algorithme de Bresenham, sans lissage).
			 * @param x0 Colonne du premier point.
			 * @param y0 Ligne du premier point.
			 * @param x1 Colonne du second point.
			 * @param y1 Ligne du second point.
			 * @param c Couleur, écrite sans mélange ; les pixels hors image sont ignorés.
			 */
			NKIMG_INLINE void DrawLine(int32 x0, int32 y0, int32 x1, int32 y1, const math::NkColor &c) noexcept {
				const int32 dx = x1 > x0 ? x1 - x0 : x0 - x1;
				const int32 dy = y1 > y0 ? y1 - y0 : y0 - y1;
				const int32 sx = x0 < x1 ? 1 : -1;
				const int32 sy = y0 < y1 ? 1 : -1;
				int32 err = dx - dy;
				for (;;) {
					SetPixel(x0, y0, c);
					if (x0 == x1 && y0 == y1)
						break;
					const int32 e2 = err << 1;
					if (e2 > -dy) {
						err -= dy;
						x0 += sx;
					}
					if (e2 < dx) {
						err += dx;
						y0 += sy;
					}
				}
			}

			/**
			 * @fn DrawRect
			 * @brief Trace le contour d'un rectangle, épais d'un pixel ; rien si w ou h n'est pas positif.
			 * @param x Colonne du coin supérieur gauche.
			 * @param y Ligne du coin supérieur gauche.
			 * @param w Largeur en pixels.
			 * @param h Hauteur en pixels.
			 * @param c Couleur, écrite sans mélange.
			 */
			NKIMG_INLINE void DrawRect(int32 x, int32 y, int32 w, int32 h, const math::NkColor &c) noexcept {
				if (w <= 0 || h <= 0)
					return;
				DrawHLine(x, x + w - 1, y, c);
				DrawHLine(x, x + w - 1, y + h - 1, c);
				DrawVLine(x, y, y + h - 1, c);
				DrawVLine(x + w - 1, y, y + h - 1, c);
			}

			/**
			 * @fn FillRect
			 * @brief Remplit un rectangle ; la partie hors image est ignorée.
			 * @param x Colonne du coin supérieur gauche.
			 * @param y Ligne du coin supérieur gauche.
			 * @param w Largeur en pixels.
			 * @param h Hauteur en pixels.
			 * @param c Couleur, écrite sans mélange.
			 */
			NKIMG_INLINE void FillRect(int32 x, int32 y, int32 w, int32 h, const math::NkColor &c) noexcept {
				for (int32 j = 0; j < h; ++j)
					DrawHLine(x, x + w - 1, y + j, c);
			}

			/**
			 * @fn DrawCircle
			 * @brief Trace le contour d'un cercle (algorithme du point milieu) ; rien si r est négatif.
			 * @param cx Colonne du centre.
			 * @param cy Ligne du centre.
			 * @param r Rayon en pixels.
			 * @param c Couleur, écrite sans mélange ; les pixels hors image sont ignorés.
			 */
			NKIMG_INLINE void DrawCircle(int32 cx, int32 cy, int32 r, const math::NkColor &c) noexcept {
				if (r < 0)
					return;
				int32 x = r, y = 0, err = 1 - r;
				while (x >= y) {
					SetPixel(cx + x, cy + y, c);
					SetPixel(cx + y, cy + x, c);
					SetPixel(cx - y, cy + x, c);
					SetPixel(cx - x, cy + y, c);
					SetPixel(cx - x, cy - y, c);
					SetPixel(cx - y, cy - x, c);
					SetPixel(cx + y, cy - x, c);
					SetPixel(cx + x, cy - y, c);
					++y;
					if (err < 0) {
						err += 2 * y + 1;
					} else {
						--x;
						err += 2 * (y - x) + 1;
					}
				}
			}

			/**
			 * @fn FillCircle
			 * @brief Remplit un disque, ligne par ligne ; rien si r est négatif.
			 * @param cx Colonne du centre.
			 * @param cy Ligne du centre.
			 * @param r Rayon en pixels.
			 * @param c Couleur, écrite sans mélange ; les pixels hors image sont ignorés.
			 */
			NKIMG_INLINE void FillCircle(int32 cx, int32 cy, int32 r, const math::NkColor &c) noexcept {
				if (r < 0)
					return;
				for (int32 dy = -r; dy <= r; ++dy) {
					const int32 dx = int32(math::NkSqrt(float32(r * r - dy * dy)));
					DrawHLine(cx - dx, cx + dx, cy + dy, c);
				}
			}

			/**
			 * @fn DrawEllipse
			 * @brief Trace le contour d'une ellipse alignée sur les axes, par une suite de segments ; rien si rx ou ry
			 * n'est pas positif.
			 * @param cx Colonne du centre.
			 * @param cy Ligne du centre.
			 * @param rx Demi-axe horizontal en pixels.
			 * @param ry Demi-axe vertical en pixels.
			 * @param c Couleur, écrite sans mélange ; les pixels hors image sont ignorés.
			 */
			NKIMG_INLINE void DrawEllipse(int32 cx, int32 cy, int32 rx, int32 ry, const math::NkColor &c) noexcept {
				if (rx <= 0 || ry <= 0)
					return;
				const int32 steps = (rx + ry) < 8 ? 16 : (rx + ry) * 2;
				int32 px = cx + rx, py = cy;
				for (int32 i = 1; i <= steps; ++i) {
					const float32 a = (float32(i) / float32(steps)) * 6.28318530718f;
					const int32 nx = cx + int32(float32(rx) * math::NkCos(a));
					const int32 ny = cy + int32(float32(ry) * math::NkSin(a));
					DrawLine(px, py, nx, ny, c);
					px = nx;
					py = ny;
				}
			}

			/**
			 * @fn FillEllipse
			 * @brief Remplit une ellipse alignée sur les axes, ligne par ligne ; rien si rx ou ry n'est pas positif.
			 * @param cx Colonne du centre.
			 * @param cy Ligne du centre.
			 * @param rx Demi-axe horizontal en pixels.
			 * @param ry Demi-axe vertical en pixels.
			 * @param c Couleur, écrite sans mélange ; les pixels hors image sont ignorés.
			 */
			NKIMG_INLINE void FillEllipse(int32 cx, int32 cy, int32 rx, int32 ry, const math::NkColor &c) noexcept {
				if (rx <= 0 || ry <= 0)
					return;
				for (int32 dy = -ry; dy <= ry; ++dy) {
					const float32 t = 1.0f - (float32(dy * dy) / float32(ry * ry));
					if (t < 0.0f)
						continue;
					const int32 dx = int32(float32(rx) * math::NkSqrt(t));
					DrawHLine(cx - dx, cx + dx, cy + dy, c);
				}
			}

			// ── Gestion mémoire ───────────────────────────────────────────────────────

			/**
			 * @brief Libère les pixels (s'ils appartiennent à l'image) et remet *this à l'état « image vide »
			 * (interface NkIResource).
			 * L'image reste réutilisable : un Load() ultérieur repart proprement. Une vue créée par Wrap() ne libère
			 * rien, elle oublie seulement le tampon.
			 */
			void Unload() noexcept override;

			// ── Fabriques bas niveau (usage interne / codecs) ─────────────────────────

			/**
			 * @fn Alloc
			 * @brief Alloue une image vide (pixels zeroed) de dimensions (w × h) et de format fmt.
			 * Utilisé par les codecs pour construire leur résultat.
			 * Le résultat est rendu par valeur et se détruit tout seul.
			 * @param w Largeur en pixels (> 0).
			 * @param h Hauteur en pixels (> 0).
			 * @param fmt Format de pixel ; les lignes sont alignées sur 4 octets.
			 * @return L'image aux pixels mis à zéro, ou une image INVALIDE si w ou h n'est pas positif, si le format
			 *         est inconnu ou si la mémoire manque.
			 */
			static NkImage Alloc(int32 w, int32 h, NkImagePixelFormat fmt) noexcept;

			/**
			 * @fn Wrap
			 * @brief Crée une vue non-owning sur un buffer pixel externe.
			 * Le buffer n'est PAS libéré par le destructeur (vue non-owning).
			 * L'appelant reste responsable de la durée de vie du buffer.
			 *
			 * @param pixels  Pointeur vers les données pixel ; il doit vivre plus longtemps que la vue.
			 * @param w       Largeur en pixels.
			 * @param h       Hauteur en pixels.
			 * @param fmt     Format pixel.
			 * @param stride  Pas entre deux lignes en octets ; 0 = w × taille d'un pixel, sans alignement.
			 * @return La vue ; elle n'est valide (IsValid()) que si pixels n'est pas nul et w, h sont positifs. Aucune
			 *         vérification n'est faite sur la taille réelle du tampon.
			 */
			static NkImage Wrap(uint8 *pixels, int32 w, int32 h, NkImagePixelFormat fmt, int32 stride = 0) noexcept;

			/**
			 * @fn ConvertToTexture
			 * @brief Tone-mapping d'une image HDR (RGB96F/RGBA128F) vers RGBA32 LDR.
			 * Applique : pixel_ldr = pow(clamp(pixel_hdr * exposure), 1/gamma) * 255.
			 *
			 * @param hdrImage  Image source HDR (doit être IsHDR()==true).
			 * @param exposure  Facteur d'exposition (défaut 1.0).
			 * @param gamma     Gamma de correction (défaut 2.2, sRGB standard).
			 * @return L'image RGBA32, ou une image INVALIDE si hdrImage l'est.
			 */
			static NkImage ConvertToTexture(const NkImage &hdrImage, float exposure = 1.0f,
											float gamma = 2.2f) noexcept;

		private:
			// ── Données membres ───────────────────────────────────────────────────────

			uint8 *mPixels = nullptr; ///< Buffer pixel.
			int32 mWidth = 0;		  ///< Largeur en pixels.
			int32 mHeight = 0;		  ///< Hauteur en pixels.
			int32 mStride = 0;		  ///< Bytes par ligne (aligné 4).
			NkImagePixelFormat mFormat = NkImagePixelFormat::NK_ImagePixelFormat_Unknown; ///< Format pixel.
			NkImageFormat mSrcFmt = NkImageFormat::NK_ImageFormat_Unknown;				  ///< Format du fichier source.
			bool mOwning = true; ///< Si false, le destructeur ne libère pas mPixels.

			// ── Helpers privés ────────────────────────────────────────────────────────

			/**
			 * Détecte le format du fichier image depuis les magic bytes.
			 * Inspecte les premiers octets du buffer pour identifier PNG, JPEG, BMP, etc.
			 * Retourne NK_UNKNOWN si non reconnu.
			 */
			static NkImageFormat DetectFormat(const uint8 *data, usize size) noexcept;

			/**
			 * Dispatch vers le codec approprié selon le format détecté.
			 * Si `desired` > 0 et différent du format natif, convertit après décodage.
			 */
			static NkImage Dispatch(const uint8 *data, usize size, int32 desired, NkImageFormat fmt) noexcept;

			/**
			 * Conversion bas niveau de canaux pour des données pixel brutes.
			 * Gère toutes les combinaisons (1→4, 4→1, 3→4, etc.) via luminance perceptuelle.
			 * Alloue le buffer de destination (aligné 4 octets par ligne).
			 *
			 * @param src       Buffer source.
			 * @param w, h      Dimensions de l'image.
			 * @param srcCh     Nombre de canaux sources.
			 * @param dstCh     Nombre de canaux cibles.
			 * @param srcStride Stride source en octets.
			 * @return Buffer destination alloué via NkImageAllocZero, ou nullptr en cas d'échec.
			 */
			static uint8 *ConvertChannels(const uint8 *src, int32 w, int32 h, int32 srcCh, int32 dstCh,
										  int32 srcStride) noexcept;

			/**
			 * Helper interne partagé par Load() et LoadFromMemory() (API instance).
			 * Charge depuis un buffer mémoire déjà lu, stocke le résultat dans *this.
			 * Libère l'ancien buffer avant de remplir *this.
			 */
			bool LoadFromMemoryImpl(const uint8 *data, usize size, int32 desiredChannels) noexcept;

			/**
			 * Noyau interne de BlitRegion : copie une sous-région de src (déjà validée
			 * et clippée) dans *this sans redimensionnement.
			 * Appelé par BlitRegion quand les dimensions src et dst sont identiques.
			 *
			 * @param src    Image source.
			 * @param sx,sy  Coin supérieur gauche dans src (déjà clippé, >= 0).
			 * @param sw,sh  Dimensions à copier (déjà clippées, > 0).
			 * @param dx,dy  Coin supérieur gauche dans *this (déjà clippé, >= 0).
			 */
			void BlitRegionDirect(const NkImage &src, int32 sx, int32 sy, int32 sw, int32 sh, int32 dx,
								  int32 dy) noexcept;

			/**
			 * Noyau interne de BlitRegion : copie une sous-région de src dans une
			 * sous-région de *this avec redimensionnement bilinéaire.
			 * Appelé par BlitRegion quand les dimensions src et dst diffèrent.
			 *
			 * @param src         Image source.
			 * @param sx,sy,sw,sh Région source (clippée, > 0).
			 * @param dx,dy,dw,dh Région de destination (clippée, > 0).
			 */
			void BlitRegionScaled(const NkImage &src, int32 sx, int32 sy, int32 sw, int32 sh, int32 dx, int32 dy,
								  int32 dw, int32 dh) noexcept;

			// ── Accès ami pour les codecs ─────────────────────────────────────────────
			// Les codecs accèdent aux membres privés (mPixels, mFormat, etc.)
			// pour construire leur résultat via Alloc() et affecter mSrcFmt.

			friend class NkPNGCodec;
			friend class NkJPEGCodec;
			friend class NkBMPCodec;
			friend class NkTGACodec;
			friend class NkHDRCodec;
			friend class NkPPMCodec;
			friend class NkQOICodec;
			friend class NkGIFCodec;
			friend class NkICOCodec;
			friend class NkEXRCodec;
	};

	// ─────────────────────────────────────────────────────────────────────────────
	//  NkImageStream
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @class NkImageStream
	 * @brief Tampon binaire de lecture ou d'écriture utilisé par les codecs d'images.
	 *
	 * MODE LECTURE :
	 *   Construit avec (data, size), expose Read*, Skip, Seek.
	 *   Les lectures hors bornes positionnent mError=true et retournent 0/zéro.
	 *
	 * MODE ÉCRITURE :
	 *   Construit sans arguments, expose Write*.
	 *   Croît dynamiquement via NkImageRealloc (doublage de capacité).
	 *   Appeler TakeBuffer() pour récupérer le buffer final.
	 *
	 * ENDIANNESS :
	 *   - BE (Big Endian)   : PNG, JPEG (réseau)
	 *   - LE (Little Endian): BMP, TGA, QOI, EXR
	 *
	 * MÉMOIRE :
	 *   Le buffer d'écriture est alloué via NkAlloc.
	 *   Après TakeBuffer(), l'appelant est responsable de le libérer avec NkFree.
	 *   Sans TakeBuffer(), le destructeur le libère (25/12/2026) ; le flux ne se copie pas.
	 *
	 * FILS : aucune synchronisation ; un flux s'utilise depuis un seul fil à la fois.
	 */
	class NKENTSEU_IMAGE_API NkImageStream {
		public:
			/**
			 * @brief Construit un flux de LECTURE sur un tampon existant, sans le copier ni le posséder.
			 * @param data Tampon à lire ; il doit vivre plus longtemps que le flux.
			 * @param size Taille du tampon en octets.
			 */
			NkImageStream(const uint8 *data, usize size) noexcept : mRdData(data), mRdSize(size) {
			}

			/**
			 * @brief Construit un flux d'ÉCRITURE, au tampon vide qui grandit à chaque écriture.
			 */
			NkImageStream() noexcept {
			}

			/**
			 * @brief Détruit le flux et libère le tampon d'écriture qui n'a pas été pris par TakeBuffer().
			 * @note Avant le 25/12/2026, ce tampon fuyait (le destructeur ne faisait rien).
			 */
			~NkImageStream() noexcept;
			// ~NkImageStream() noexcept {	// avant le 25/12 : ne libérait rien, le tampon fuyait sans TakeBuffer()
			// }

			/// @brief Interdit : le flux possède son tampon d'écriture ; une copie le libérerait deux fois.
			NkImageStream(const NkImageStream &) = delete;
			/// @brief Interdit : le flux possède son tampon d'écriture ; une copie le libérerait deux fois.
			NkImageStream &operator=(const NkImageStream &) = delete;

			// ── Lecture ───────────────────────────────────────────────────────────────

			/**
			 * @fn ReadU8
			 * @brief Lit un octet non signé et avance le curseur.
			 * @return L'octet lu ; 0 en fin de tampon, avec l'erreur levée (HasError()).
			 */
			uint8 ReadU8() noexcept;
			/**
			 * @fn ReadU16BE
			 * @brief Lit un entier non signé de 2 octets, octet fort en premier (big-endian).
			 * @return La valeur lue ; 0 si le tampon est trop court, avec l'erreur levée.
			 */
			uint16 ReadU16BE() noexcept;
			/**
			 * @fn ReadU16LE
			 * @brief Lit un entier non signé de 2 octets, octet faible en premier (little-endian).
			 * @return La valeur lue ; 0 si le tampon est trop court, avec l'erreur levée.
			 */
			uint16 ReadU16LE() noexcept;
			/**
			 * @fn ReadU32BE
			 * @brief Lit un entier non signé de 4 octets, octet fort en premier (big-endian).
			 * @return La valeur lue ; 0 si le tampon est trop court, avec l'erreur levée.
			 */
			uint32 ReadU32BE() noexcept;
			/**
			 * @fn ReadU32LE
			 * @brief Lit un entier non signé de 4 octets, octet faible en premier (little-endian).
			 * @return La valeur lue ; 0 si le tampon est trop court, avec l'erreur levée.
			 */
			uint32 ReadU32LE() noexcept;
			/**
			 * @fn ReadI16BE
			 * @brief Lit un entier signé de 2 octets, octet fort en premier (big-endian).
			 * @return La valeur lue ; 0 si le tampon est trop court, avec l'erreur levée.
			 */
			int16 ReadI16BE() noexcept;
			/**
			 * @fn ReadI32LE
			 * @brief Lit un entier signé de 4 octets, octet faible en premier (little-endian).
			 * @return La valeur lue ; 0 si le tampon est trop court, avec l'erreur levée.
			 */
			int32 ReadI32LE() noexcept;

			/**
			 * @fn ReadBytes
			 * @brief Copie `n` octets du tampon vers `dst` et avance le curseur d'autant.
			 * @param dst Destination d'au moins `n` octets, ou nullptr pour seulement avancer le curseur.
			 * @param n Nombre d'octets demandés.
			 * @return Le nombre d'octets réellement lus : moins que `n` si la fin arrive avant (erreur levée).
			 */
			usize ReadBytes(uint8 *dst, usize n) noexcept;

			/**
			 * @fn Skip
			 * @brief Avance le curseur de `n` octets sans rien copier.
			 * @param n Nombre d'octets à sauter ; au-delà de la fin, le curseur se place à la fin et l'erreur est
			 * levée.
			 */
			void Skip(usize n) noexcept;

			/**
			 * @fn Seek
			 * @brief Place le curseur à une position absolue depuis le début du tampon.
			 * @param pos Position en octets ; au-delà de la taille, le curseur se place à la fin et l'erreur est levée.
			 */
			void Seek(usize pos) noexcept;

			// ── Accesseurs lecture ────────────────────────────────────────────────────

			/**
			 * @fn Tell
			 * @brief Donne la position du curseur de lecture.
			 * @return La position en octets depuis le début du tampon.
			 */
			usize Tell() const noexcept {
				return mRdPos;
			}

			/**
			 * @fn Size
			 * @brief Donne la taille du tampon de lecture.
			 * @return La taille en octets (0 pour un flux d'écriture).
			 */
			usize Size() const noexcept {
				return mRdSize;
			}

			/**
			 * @fn IsEOF
			 * @brief Dit si le curseur de lecture a atteint la fin du tampon.
			 * @return true quand il ne reste plus d'octet à lire.
			 */
			bool IsEOF() const noexcept {
				return mRdPos >= mRdSize;
			}

			/**
			 * @fn HasBytes
			 * @brief Dit s'il reste au moins `n` octets à lire après le curseur.
			 * @param n Nombre d'octets voulus.
			 * @return true si la lecture de `n` octets ne dépasserait pas la fin.
			 */
			bool HasBytes(usize n) const noexcept {
				return mRdPos + n <= mRdSize;
			}

			/**
			 * @fn HasError
			 * @brief Dit si une lecture, un saut ou un placement a dépassé la fin du tampon.
			 * @return true dès qu'un dépassement a eu lieu ; l'erreur ne se remet jamais à false.
			 */
			bool HasError() const noexcept {
				return mError;
			}

			/**
			 * @fn Ptr
			 * @brief Pointeur vers la position de lecture courante.
			 * @return Adresse de l'octet sous le curseur, dans le tampon de l'appelant (non possédé par le flux).
			 */
			const uint8 *Ptr() const noexcept {
				return mRdData + mRdPos;
			}

			// ── Écriture ──────────────────────────────────────────────────────────────

			/**
			 * @fn WriteU8
			 * @brief Ajoute un octet à la fin du tampon d'écriture.
			 * @param v Octet à écrire.
			 * @return false si le tampon n'a pas pu grandir (mémoire), true sinon.
			 */
			bool WriteU8(uint8 v) noexcept;
			/**
			 * @fn WriteU16BE
			 * @brief Ajoute un entier de 2 octets, octet fort en premier (big-endian).
			 * @param v Valeur à écrire.
			 * @return false si le tampon n'a pas pu grandir (mémoire), true sinon.
			 */
			bool WriteU16BE(uint16 v) noexcept;
			/**
			 * @fn WriteU16LE
			 * @brief Ajoute un entier de 2 octets, octet faible en premier (little-endian).
			 * @param v Valeur à écrire.
			 * @return false si le tampon n'a pas pu grandir (mémoire), true sinon.
			 */
			bool WriteU16LE(uint16 v) noexcept;
			/**
			 * @fn WriteU32BE
			 * @brief Ajoute un entier de 4 octets, octet fort en premier (big-endian).
			 * @param v Valeur à écrire.
			 * @return false si le tampon n'a pas pu grandir (mémoire), true sinon.
			 */
			bool WriteU32BE(uint32 v) noexcept;
			/**
			 * @fn WriteU32LE
			 * @brief Ajoute un entier de 4 octets, octet faible en premier (little-endian).
			 * @param v Valeur à écrire.
			 * @return false si le tampon n'a pas pu grandir (mémoire), true sinon.
			 */
			bool WriteU32LE(uint32 v) noexcept;
			/**
			 * @fn WriteI32LE
			 * @brief Ajoute un entier signé de 4 octets, octet faible en premier (little-endian).
			 * @param v Valeur à écrire.
			 * @return false si le tampon n'a pas pu grandir (mémoire), true sinon.
			 */
			bool WriteI32LE(int32 v) noexcept;
			/**
			 * @fn WriteBytes
			 * @brief Ajoute `n` octets à la fin du tampon d'écriture.
			 * @param src Octets à copier (au moins `n`), lus pendant l'appel seulement.
			 * @param n Nombre d'octets.
			 * @return false si le tampon n'a pas pu grandir (mémoire), true sinon.
			 */
			bool WriteBytes(const uint8 *src, usize n) noexcept;

			/**
			 * @fn TakeBuffer
			 * @brief Transfère la propriété du buffer d'écriture vers l'appelant.
			 * Après l'appel, le stream ne possède plus le buffer (mWrBuf=null).
			 * L'appelant DOIT libérer outData avec NkFree.
			 *
			 * @param outData  Reçoit le pointeur vers les données écrites.
			 * @param outSize  Reçoit la taille en octets.
			 * @return true si le buffer était non-null.
			 * @note Sans TakeBuffer(), le destructeur du flux libère le tampon (depuis le 25/12/2026 ; avant, il
			 *       fuyait).
			 */
			bool TakeBuffer(uint8 *&outData, usize &outSize) noexcept {
				outData = mWrBuf;
				outSize = mWrSize;
				mWrBuf = nullptr;
				mWrSize = 0;
				mWrCap = 0;
				return outData != nullptr;
			}

			/**
			 * @fn WriteSize
			 * @brief Taille actuelle du buffer d'écriture en octets.
			 * @return Le nombre d'octets écrits depuis la création du flux ou le dernier TakeBuffer().
			 */
			usize WriteSize() const noexcept {
				return mWrSize;
			}

		private:
			// Lecture
			const uint8 *mRdData = nullptr; ///< Buffer source (non owning).
			usize mRdSize = 0;				///< Taille du buffer source.
			usize mRdPos = 0;				///< Curseur de lecture.
			bool mError = false;			///< true si une lecture hors bornes s'est produite.

			// Écriture
			uint8 *mWrBuf = nullptr; ///< Buffer dynamique (owning, alloué via NkAlloc).
			usize mWrSize = 0;		 ///< Octets effectivement écrits.
			usize mWrCap = 0;		 ///< Capacité totale du buffer.

			/**
			 * Croît le buffer d'écriture pour accueillir `needed` octets supplémentaires.
			 * Stratégie : doublage de capacité à partir de 4096 octets.
			 * @return true si le realloc a réussi.
			 */
			bool Grow(usize needed) noexcept;
	};

	// ─────────────────────────────────────────────────────────────────────────────
	//  NkDeflate : inflate / deflate (adapté de stb_image v2.16, public domain)
	// ─────────────────────────────────────────────────────────────────────────────

	/**
	 * @class NkDeflate
	 * @brief Décompression DEFLATE (RFC 1951) et zlib (RFC 1950), et compression zlib RÉELLE (un bloc Huffman FIXE,
	 * BTYPE=01, + LZ77), pour lire et écrire des PNG valides.
	 *
	 * Fonctions statiques sans état partagé : utilisables depuis plusieurs fils en même temps.
	 *
	 * @note Lecture des bits (LSB d'abord), correctif de l'en-tête zlib (FDICT dans FLG), mesures de compression et
	 *       histoire d'une documentation qui mentait : Docs/reference/fr/NKImage/NkDeflate.md
	 */
	class NKENTSEU_IMAGE_API NkDeflate {
		public:
			/**
			 * @fn Decompress
			 * @brief Décompresse un flux zlib RFC 1950 (en-tête CMF/FLG lu ; la somme Adler-32 de fin n'est pas
			 * vérifiée). Utilisé pour décoder les blocs IDAT des PNG.
			 *
			 * @param in      Buffer compressé.
			 * @param inSz    Taille du buffer compressé.
			 * @param out     Buffer de sortie pré-alloué.
			 * @param outCap  Capacité du buffer de sortie.
			 * @param written Nombre d'octets effectivement écrits dans out.
			 * @return true si la décompression a réussi sans erreur.
			 * @note Tolérante exprès : les lecteurs PDF (NKMedia) et FBX (NKRenderer) l'appellent sur des flux qui
			 *       peuvent finir sans leur somme. Les formats qui l'exigent (PNG, EXR) appellent DecompressVerified.
			 */
			static bool Decompress(const uint8 *in, usize inSz, uint8 *out, usize outCap, usize &written) noexcept;

			/**
			 * @fn DecompressVerified
			 * @brief Comme Decompress, puis vérifie la somme Adler-32 de fin (RFC 1950) contre les octets rendus.
			 * @param in      Flux zlib complet, somme de fin comprise.
			 * @param inSz    Taille du flux en octets.
			 * @param out     Tampon de sortie pré-alloué.
			 * @param outCap  Capacité du tampon de sortie.
			 * @param written Reçoit le nombre d'octets écrits ; 0 en cas d'échec.
			 * @return false si la décompression échoue, si la somme manque ou si elle ne correspond pas.
			 * @note Ajoutée le 25/12/2026 pour PNG et EXR, comme libpng et OpenEXR (zlib) le font.
			 */
			static bool DecompressVerified(const uint8 *in, usize inSz, uint8 *out, usize outCap,
										   usize &written) noexcept;

			/**
			 * @fn DecompressRaw
			 * @brief Décompresse un flux DEFLATE brut RFC 1951 (sans en-tête zlib ni checksum).
			 * Utilisé pour les formats qui embarquent du DEFLATE brut (ex: ZIP, gzip).
			 * @param in      Données compressées, lues pendant l'appel seulement.
			 * @param inSz    Taille des données compressées en octets.
			 * @param out     Tampon de sortie fourni par l'appelant.
			 * @param outCap  Capacité de `out` en octets.
			 * @param written Reçoit le nombre d'octets décompressés écrits dans `out`.
			 * @return true si le flux a été décodé sans erreur ni débordement de `out`.
			 */
			static bool DecompressRaw(const uint8 *in, usize inSz, uint8 *out, usize outCap, usize &written) noexcept;

			/**
			 * @fn Compress
			 * @brief Compresse les données en zlib RFC 1950, par UN bloc Huffman FIXE
			 * (BTYPE=01) + LZ77. Produit un flux zlib valide lisible par tout
			 * décompresseur standard, et il COMPRESSE VRAIMENT : la description
			 * « stored blocks, ratio 1:1 » qui tenait ici était périmée et a induit
			 * en erreur (cf. l'avertissement sur la classe).
			 *
			 * @param in      Données à compresser.
			 * @param inSz    Taille des données.
			 * @param out     Reçoit le buffer zlib alloué (NkAlloc).  L'appelant doit NkFree.
			 * @param outSz   Reçoit la taille du buffer de sortie.
			 * @param level   Niveau demandé : IGNORÉ : la table de Huffman est fixe,
			 *                il n'y a pas de niveaux. Gardé pour la forme d'appel.
			 * @return true si l'encodage a réussi.
			 */
			static bool Compress(const uint8 *in, usize inSz, uint8 *&out, usize &outSz, int32 level = 6) noexcept;

		private:
			// ── Table Huffman (stb_image stbi__zhuffman) ──────────────────────────────
			/**
			 * Structure d'une table de décodage Huffman canonique.
			 * Combinaison d'une LUT rapide (FAST=9 bits, O(1) pour 99% des codes)
			 * et d'un slow path basé sur un tableau maxcode[] pré-shifté.
			 */
			struct ZHuff {
					static constexpr int32 FAST = 9; ///< Taille de la fast table (bits).
					uint16 fast[1 << FAST];			 ///< fast[idx] = (longueur<<9)|symbole, 0=non utilisé.
					uint16 firstcode[16];			 ///< Premier code canonique pour chaque longueur.
					int32 maxcode[17];				 ///< Limite supérieure (pré-shiftée 16-l) pour chaque longueur.
					uint16 firstsym[16];			 ///< Premier symbole pour chaque longueur dans sizes[]/values[].
					uint8 sizes[288];				 ///< Longueur de code pour chaque symbole (trié par code).
					uint16 values[288];				 ///< Symbole correspondant (trié par code).
			};

			// ── Contexte inflate ──────────────────────────────────────────────────────
			/**
			 * État complet d'un décodage inflate en cours.
			 * Stocke le registre de bits, le buffer de sortie et la position courante.
			 */
			struct ZBuf {
					const uint8 *data; ///< Buffer compressé.
					usize size;		   ///< Taille du buffer compressé.
					usize pos;		   ///< Position de lecture courante (octets).
					uint32 bits;	   ///< Registre de bits accumulés (LSB-first).
					int32 nbits;	   ///< Nombre de bits valides dans `bits`.
					bool err;		   ///< true si une erreur irrécouvrable s'est produite.
					uint8 *out;		   ///< Buffer de sortie (pré-alloué par l'appelant).
					usize outCap;	   ///< Capacité du buffer de sortie.
					usize outPos;	   ///< Position d'écriture courante dans le buffer de sortie.
					int32 eofZeros;	   ///< Octets de zéros injectés après la fin du flux (voir zFill).
			};

			// ── Primitives inflate ────────────────────────────────────────────────────

			/** Remplit le registre de bits depuis le flux compressé (au moins 25 bits). */
			static void zFill(ZBuf &z) noexcept;

			/** Extrait et consomme `n` bits depuis le registre (LSB-first). */
			static uint32 zBits(ZBuf &z, int32 n) noexcept;

			/**
			 * Construit une table Huffman depuis une liste de longueurs de codes.
			 * Gère la fast table (bit-reverse du code pour l'indexation directe)
			 * et la slow table (firstcode, maxcode, firstsym, sizes, values).
			 *
			 * @param h      Table à construire.
			 * @param szList Liste des longueurs de codes (une par symbole).
			 * @param num    Nombre de symboles.
			 * @return false si la liste est invalide (longueurs incohérentes).
			 */
			static bool zBuildH(ZHuff &h, const uint8 *szList, int32 num) noexcept;

			/**
			 * Décode un symbole Huffman depuis le registre de bits.
			 * Fast path O(1) pour les codes <= FAST bits.
			 * Slow path O(longueur) pour les codes plus longs.
			 * @return Symbole décodé, ou -1 si erreur.
			 */
			static int32 zDecode(ZBuf &z, const ZHuff &h) noexcept;

			/** Entrée principale inflate : parse l'en-tête zlib si hdr==true, puis les blocs. */
			static bool zInflate(ZBuf &z, bool parseHdr) noexcept;

			/** Décode un bloc DEFLATE : lit BFINAL et BTYPE, dispatch vers le type. */
			static bool zBlock(ZBuf &z, bool &last) noexcept;

			/** Décode un bloc Huffman (types 1 fixed et 2 dynamic). */
			static bool zHuffBlock(ZBuf &z, const ZHuff &zl, const ZHuff &zd) noexcept;

			/** Décode un bloc non-compressé (BTYPE=00) : copie len octets verbatim. */
			static bool zStored(ZBuf &z) noexcept;

			/** Décode un bloc à codes fixes (BTYPE=01, tables RFC 1951 hardcodées). */
			static bool zFixed(ZBuf &z) noexcept;

			/** Décode un bloc à codes dynamiques (BTYPE=10, tables encodées dans le flux). */
			static bool zDynamic(ZBuf &z) noexcept;

			/**
			 * Calcule le checksum Adler-32.
			 * @param prev  Checksum initial (1 pour un nouveau calcul).
			 * @return Checksum Adler-32 mis à jour.
			 */
			static uint32 Adler32(const uint8 *data, usize size, uint32 prev = 1) noexcept;

			// ── Tables statiques DEFLATE (RFC 1951) ───────────────────────────────────

			static const uint16 kLenBase[29];  ///< Longueur de base pour les codes 257–285.
			static const uint8 kLenExtra[29];  ///< Bits extra pour les codes de longueur.
			static const uint16 kDistBase[30]; ///< Distance de base pour les codes 0–29.
			static const uint8 kDistExtra[30]; ///< Bits extra pour les codes de distance.
			static const uint8 kCLOrder[19];   ///< Ordre de lecture des longueurs CL (dynamic).
			static const uint8 kZDefLen[288];  ///< Longueurs des codes litéraux/longueur fixes.
			static const uint8 kZDefDist[32];  ///< Longueurs des codes de distance fixes.
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKIMAGE_H__
