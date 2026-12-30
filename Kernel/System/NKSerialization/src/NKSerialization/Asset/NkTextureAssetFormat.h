/**
 * @file NkTextureAssetFormat.h
 * @brief Le payload d'un actif texture cuit : formats de pixels, en-tête, niveaux de mips, encodage et décodage.
 * @details Le PAYLOAD d'un actif texture — ce que le four produit et que le moteur
 *          televerse SANS DECODER.
 *
 *          Ce fichier ne definit PAS un nouveau format de fichier. Le conteneur existe
 *          deja et il est bon : `NkAssetFileHeader` (40 o, magie + versions + CRC) suivi
 *          des metadonnees NkNative, puis d'un payload d'octets libres — cf.
 *          `NkAssetMetadata.h` et `CONVENTIONS_FICHIERS.md`. Un `.nktex` est donc un
 *          fichier d'actif ordinaire dont le payload a la forme decrite ici.
 *
 *            .nktex = NkAssetFileHeader(40) + NkAssetMetadata(NkNative) + CE PAYLOAD
 *
 *          Ce que le payload porte :
 *            - un en-tete : magie, version, code de format de pixel, dimensions,
 *              nombre de niveaux de mip, espace colorimetrique, mode d'adressage,
 *              alignement de televersement ;
 *            - une table de niveaux (un par mip x couche) : dimensions, pas de ligne,
 *              position et taille dans les donnees ;
 *            - les octets de pixels, DEJA dans la disposition attendue par le GPU.
 *
 *          ── DEUX REGLES QUI ONT DICTE CETTE FORME ────────────────────────────────────
 *
 *          1. **Le code de format est STABLE, ce n'est PAS l'ordinal d'un enum C++.**
 *             `NkTextureAsset` (NKRenderer) ecrit aujourd'hui `static_cast<nk_uint32>`
 *             d'un `NkGPUFormat` : inserer une valeur dans `NKRHI/Core/NkTypes.h`
 *             changerait en silence la signification de tous les fichiers deja ecrits.
 *             Ici les codes sont des constantes numerotees a la main, jamais reordonnees,
 *             et une nouvelle valeur s'AJOUTE a la fin de sa famille.
 *
 *          2. **ADDITIF : un champ inconnu se relit et se reemet intact.** L'en-tete
 *             porte sa propre taille (`headerSize`) et la table porte la taille d'une
 *             entree (`levelEntrySize`). Un lecteur ancien saute ce qu'il ne connait pas
 *             au lieu de se desynchroniser, `Decode` lui rend ces octets, et `Encode`
 *             les remet — donc un aller-retour par une version ancienne ne DETRUIT pas
 *             ce qu'une version recente avait ecrit.
 *
 *          Tout est encode en petit-boutiste explicite : un actif cuit sur un poste
 *          Windows doit se lire sur Android, iOS et Web sans dependre de la machine qui
 *          l'a produit.
 * @ingroup NKSerialization
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NKENTSEU_SERIALIZATION_ASSET_NKTEXTUREASSETFORMAT_H
#define NKENTSEU_SERIALIZATION_ASSET_NKTEXTUREASSETFORMAT_H

#include "NKSerialization/Asset/NkAssetMetadata.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

#include <cstring>

namespace nkentseu {

	// =========================================================================
	// Codes de format de pixel — STABLES SUR DISQUE
	//
	// Ces nombres sont ecrits dans les fichiers. Ils ne se reordonnent JAMAIS et
	// ne se reutilisent jamais ; une valeur nouvelle s'ajoute a la fin de sa
	// famille. Les familles sont espacees pour que l'ajout d'un format non
	// compresse n'oblige pas a decaler les codes des formats compresses.
	// =========================================================================
	/**
	 * @enum NkTexFormatCode
	 * @brief Codes STABLES des formats de pixel d'une texture cuite : numerotes a la main, jamais reordonnes ni
	 * reutilises (ce ne sont pas les valeurs d'une enumeration du moteur). 1xxx = compresses par blocs.
	 */
	enum NkTexFormatCode : nk_uint32 {
		NK_TexFormatCode_Unknown = 0u, ///< format inconnu

		/// @brief Valeur de DEMANDE, jamais ecrite dans un fichier : « choisis pour moi ».
		NK_TexFormatCode_Auto = 0xFFFFFFFFu,

		// ── 1..99 : non compresses, un octet par canal ──
		NK_TexFormatCode_R8_Unorm = 1u,	   ///< un canal (rouge), 8 bits normalisés
		NK_TexFormatCode_RG8_Unorm = 2u,   ///< deux canaux (rouge, vert), 8 bits normalisés
		NK_TexFormatCode_RGB8_Unorm = 3u,  ///< trois canaux, 8 bits normalisés
		NK_TexFormatCode_RGBA8_Unorm = 4u, ///< quatre canaux, 8 bits normalisés
		NK_TexFormatCode_RGB8_SRGB = 5u,   ///< trois canaux, 8 bits, espace sRGB
		NK_TexFormatCode_RGBA8_SRGB = 6u,  ///< quatre canaux, 8 bits, espace sRGB (alpha linéaire)

		// ── 100..199 : non compresses, flottants ──
		NK_TexFormatCode_RGB32_Float = 100u,  ///< trois canaux, flottants 32 bits
		NK_TexFormatCode_RGBA32_Float = 101u, ///< quatre canaux, flottants 32 bits

		// ── 1000..1999 : compresses par blocs — PALIER SUIVANT, NON LIVRE.
		//    Les codes sont reserves ici pour qu'un fichier ecrit aujourd'hui
		//    n'ait pas a changer de version quand la compression arrivera ; le
		//    four ne les produit pas encore, et le RHI ne sait pas les
		//    televerser (`NkFormatBytesPerPixel` rend 0 pour tous les formats
		//    par blocs — mesure du 2026-09-05).
		NK_TexFormatCode_BC1_RGB_Unorm = 1000u,	  ///< BC1, trois canaux, normalisé (réservé)
		NK_TexFormatCode_BC1_RGB_SRGB = 1001u,	  ///< BC1, trois canaux, sRGB (réservé)
		NK_TexFormatCode_BC3_Unorm = 1002u,		  ///< BC3, quatre canaux, normalisé (réservé)
		NK_TexFormatCode_BC3_SRGB = 1003u,		  ///< BC3, quatre canaux, sRGB (réservé)
		NK_TexFormatCode_BC5_Unorm = 1004u,		  ///< BC5, deux canaux, normalisé (réservé)
		NK_TexFormatCode_BC7_Unorm = 1005u,		  ///< BC7, quatre canaux, normalisé (réservé)
		NK_TexFormatCode_BC7_SRGB = 1006u,		  ///< BC7, quatre canaux, sRGB (réservé)
		NK_TexFormatCode_ETC2_RGB_Unorm = 1100u,  ///< ETC2, trois canaux, normalisé (réservé)
		NK_TexFormatCode_ETC2_RGBA_Unorm = 1101u, ///< ETC2, quatre canaux, normalisé (réservé)
		NK_TexFormatCode_ASTC_4x4_Unorm = 1200u,  ///< ASTC en blocs de 4x4, normalisé (réservé)
		NK_TexFormatCode_ASTC_4x4_SRGB = 1201u,	  ///< ASTC en blocs de 4x4, sRGB (réservé)
	};

	// Octets par pixel d'un format NON compresse. Rend 0 pour un format
	// compresse par blocs ET pour un code inconnu — l'appelant DOIT distinguer
	// les deux par `NkTexFormatIsCompressed`, sinon il calculera une taille
	// nulle sans s'en apercevoir (c'est exactement le defaut mesure dans
	// `NkFormatBytesPerPixel` cote RHI).
	/**
	 * @fn NkTexFormatBytesPerPixel
	 * @brief Octets par pixel d'un format non compresse ; 0 pour un format compresse OU un code inconnu (distinguer par
	 * NkTexFormatIsCompressed).
	 * @param code Code du format de texture.
	 * @return Les octets par pixel, ou 0 pour un format compresse ou inconnu.
	 */
	[[nodiscard]] inline nk_uint32 NkTexFormatBytesPerPixel(nk_uint32 code) noexcept {
		switch (code) {
			case NK_TexFormatCode_R8_Unorm:
				return 1u;
			case NK_TexFormatCode_RG8_Unorm:
				return 2u;
			case NK_TexFormatCode_RGB8_Unorm:
			case NK_TexFormatCode_RGB8_SRGB:
				return 3u;
			case NK_TexFormatCode_RGBA8_Unorm:
			case NK_TexFormatCode_RGBA8_SRGB:
				return 4u;
			case NK_TexFormatCode_RGB32_Float:
				return 12u;
			case NK_TexFormatCode_RGBA32_Float:
				return 16u;
			default:
				return 0u;
		}
	}

	/**
	 * @fn NkTexFormatIsCompressed
	 * @brief true si `code` est un format compresse par blocs.
	 * @param code Code du format de texture.
	 * @return true si le format est compresse par blocs, false sinon.
	 */
	[[nodiscard]] inline bool NkTexFormatIsCompressed(nk_uint32 code) noexcept {
		return code >= 1000u && code < 2000u;
	}

	/**
	 * @fn NkTexFormatIsSrgb
	 * @brief true si `code` est un format dont les couleurs sont en sRGB.
	 * @param code Code du format de texture.
	 * @return true si le format est en sRGB, false sinon.
	 */
	[[nodiscard]] inline bool NkTexFormatIsSrgb(nk_uint32 code) noexcept {
		return code == NK_TexFormatCode_RGB8_SRGB || code == NK_TexFormatCode_RGBA8_SRGB ||
			   code == NK_TexFormatCode_BC1_RGB_SRGB || code == NK_TexFormatCode_BC3_SRGB ||
			   code == NK_TexFormatCode_BC7_SRGB || code == NK_TexFormatCode_ASTC_4x4_SRGB;
	}

	/**
	 * @fn NkTexFormatName
	 * @brief Nom lisible du format `code` (chaine statique, ne pas liberer).
	 * @param code Code du format de texture.
	 * @return Le nom du format (chaine statique).
	 */
	[[nodiscard]] inline const char *NkTexFormatName(nk_uint32 code) noexcept {
		switch (code) {
			case NK_TexFormatCode_R8_Unorm:
				return "R8_UNORM";
			case NK_TexFormatCode_RG8_Unorm:
				return "RG8_UNORM";
			case NK_TexFormatCode_RGB8_Unorm:
				return "RGB8_UNORM";
			case NK_TexFormatCode_RGBA8_Unorm:
				return "RGBA8_UNORM";
			case NK_TexFormatCode_RGB8_SRGB:
				return "RGB8_SRGB";
			case NK_TexFormatCode_RGBA8_SRGB:
				return "RGBA8_SRGB";
			case NK_TexFormatCode_RGB32_Float:
				return "RGB32_FLOAT";
			case NK_TexFormatCode_RGBA32_Float:
				return "RGBA32_FLOAT";
			case NK_TexFormatCode_BC1_RGB_Unorm:
				return "BC1_UNORM";
			case NK_TexFormatCode_BC1_RGB_SRGB:
				return "BC1_SRGB";
			case NK_TexFormatCode_BC3_Unorm:
				return "BC3_UNORM";
			case NK_TexFormatCode_BC3_SRGB:
				return "BC3_SRGB";
			case NK_TexFormatCode_BC5_Unorm:
				return "BC5_UNORM";
			case NK_TexFormatCode_BC7_Unorm:
				return "BC7_UNORM";
			case NK_TexFormatCode_BC7_SRGB:
				return "BC7_SRGB";
			case NK_TexFormatCode_ETC2_RGB_Unorm:
				return "ETC2_RGB";
			case NK_TexFormatCode_ETC2_RGBA_Unorm:
				return "ETC2_RGBA";
			case NK_TexFormatCode_ASTC_4x4_Unorm:
				return "ASTC_4x4_UNORM";
			case NK_TexFormatCode_ASTC_4x4_SRGB:
				return "ASTC_4x4_SRGB";
			default:
				return "inconnu";
		}
	}

	// =========================================================================
	// Drapeaux et modes
	// =========================================================================
	/**
	 * @enum NkTexFlag
	 * @brief Drapeaux d'une texture (combinables par OU binaire).
	 */
	enum NkTexFlag : nk_uint32 {
		NK_TexFlag_None = 0u,				  ///< aucun drapeau
		NK_TexFlag_SRGB = 1u << 0,			  ///< l'echantillonnage doit deliner
		NK_TexFlag_Cubemap = 1u << 1,		  ///< arrayLayers == 6, ordre +X -X +Y -Y +Z -Z
		NK_TexFlag_Alpha_Premult = 1u << 2,	  ///< couleur deja multipliee par alpha
		NK_TexFlag_Precomputed_Mips = 1u << 3 ///< les niveaux > 0 sont dans le fichier
	};

	/**
	 * @enum NkTexAddressMode
	 * @brief Mode d'adressage hors de [0, 1].
	 */
	enum NkTexAddressMode : nk_uint32 {
		NK_TexAddressMode_Repeat = 0u, ///< la texture se répète
		NK_TexAddressMode_Clamp = 1u,  ///< le bord se prolonge
		NK_TexAddressMode_Mirror = 2u, ///< la texture se répète en miroir
	};

	/**
	 * @enum NkTexFilterMode
	 * @brief Mode de filtrage a l'echantillonnage.
	 */
	enum NkTexFilterMode : nk_uint32 {
		NK_TexFilterMode_Linear = 0u,  ///< filtrage linéaire
		NK_TexFilterMode_Nearest = 1u, ///< le texel le plus proche
		NK_TexFilterMode_Aniso = 2u,   ///< filtrage anisotrope
	};

	// =========================================================================
	// Constantes de disposition — ce qui est ECRIT dans le fichier
	// =========================================================================
	/// @brief Version du format de la charge utile d'une texture.
	inline constexpr nk_uint32 kNkTexPayloadVersion = 1u;
	/// @brief Taille de l'en-tête de la version 1, en octets.
	/// @details 8 (magie) + 2 (version) + 2 (headerSize) + 15 x 4 = 72 octets, multiple de 8.
	// ⚠️ Ce nombre et la suite d'ecritures d'`Encode` DOIVENT concorder : la
	// premiere version de ce fichier annoncait 64 en en ecrivant 68, et le
	// decodeur lisait alors la table des niveaux quatre octets trop tot. Le
	// defaut est desormais impossible a laisser passer — `Encode` compte ce
	// qu'il a ecrit et REFUSE si le compte ne tombe pas juste.
	inline constexpr nk_uint32 kNkTexHeaderSizeV1 = 72u;
	/// @brief Taille d'une entrée de la table des niveaux (version 1), en octets.
	inline constexpr nk_uint32 kNkTexLevelEntrySizeV1 = 32u;
	/// @brief Signature de la charge utile : « NKTEXPL1 ».
	inline constexpr char kNkTexMagic[8] = {'N', 'K', 'T', 'E', 'X', 'P', 'L', '1'};

	// =========================================================================
	// Petit-boutiste explicite
	// =========================================================================
	namespace nktexdetail {

		/**
		 * @fn WriteU16
		 * @brief Ecrit `v` sur 2 octets en petit boutiste dans `b`.
		 * @param b Tampon auquel les octets sont ajoutes.
		 * @param v Valeur a ecrire.
		 */
		inline void WriteU16(NkVector<nk_uint8> &b, nk_uint16 v) noexcept {
			b.PushBack(nk_uint8(v & 0xFFu));
			b.PushBack(nk_uint8((v >> 8) & 0xFFu));
		}

		/**
		 * @fn WriteU32
		 * @brief Ecrit `v` sur 4 octets en petit boutiste dans `b`.
		 * @param b Tampon auquel les octets sont ajoutes.
		 * @param v Valeur a ecrire.
		 */
		inline void WriteU32(NkVector<nk_uint8> &b, nk_uint32 v) noexcept {
			b.PushBack(nk_uint8(v & 0xFFu));
			b.PushBack(nk_uint8((v >> 8) & 0xFFu));
			b.PushBack(nk_uint8((v >> 16) & 0xFFu));
			b.PushBack(nk_uint8((v >> 24) & 0xFFu));
		}

		/**
		 * @fn ReadU16
		 * @brief Lit 2 octets petit boutiste depuis `p`.
		 * @param p Adresse des 2 octets a lire.
		 * @return La valeur lue.
		 */
		inline nk_uint16 ReadU16(const nk_uint8 *p) noexcept {
			return nk_uint16(nk_uint16(p[0]) | (nk_uint16(p[1]) << 8));
		}

		/**
		 * @fn ReadU32
		 * @brief Lit 4 octets petit boutiste depuis `p`.
		 * @param p Adresse des 4 octets a lire.
		 * @return La valeur lue.
		 */
		inline nk_uint32 ReadU32(const nk_uint8 *p) noexcept {
			return nk_uint32(p[0]) | (nk_uint32(p[1]) << 8) | (nk_uint32(p[2]) << 16) | (nk_uint32(p[3]) << 24);
		}

	} // namespace nktexdetail

	// =========================================================================
	// Un niveau (mip x couche) — description en ENTREE du four
	// =========================================================================
	/**
	 * @struct NkTexSourceLevel
	 * @brief Un niveau (mip x couche) fourni au four ; `data` pointe vers les pixels, que l'appelant garde.
	 */
	struct NkTexSourceLevel {
			nk_uint32 width = 0u;			///< largeur du niveau, en pixels
			nk_uint32 height = 0u;			///< hauteur du niveau, en pixels
			nk_uint32 depth = 1u;			///< profondeur du niveau (1 pour une texture 2D)
			nk_uint32 rowPitch = 0u;		///< octets par ligne (0 : serré, width * octets par pixel)
			nk_uint32 slicePitch = 0u;		///< octets par tranche (0 : rowPitch * height)
			const nk_uint8 *data = nullptr; ///< les pixels, gardés par l'appelant
			nk_uint32 size = 0u;			///< taille des pixels, en octets
	};

	// Ce que le four assemble.
	/**
	 * @struct NkTexBakeSettings
	 * @brief Tout ce que le four assemble pour une texture : format, dimensions, drapeaux, modes, alignement, niveaux
	 * et octets d'en-tete d'une version plus recente (`unknownHeader`).
	 */
	struct NkTexBakeSettings {
			nk_uint32 formatCode = NK_TexFormatCode_Unknown;  ///< code de format (NkTexFormatCode)
			nk_uint32 width = 0u;							  ///< largeur du niveau 0, en pixels
			nk_uint32 height = 0u;							  ///< hauteur du niveau 0, en pixels
			nk_uint32 depth = 1u;							  ///< profondeur du niveau 0
			nk_uint32 arrayLayers = 1u;						  ///< nombre de couches (6 pour un cubemap)
			nk_uint32 flags = NK_TexFlag_None;				  ///< drapeaux (NkTexFlag, combinés)
			nk_uint32 addressMode = NK_TexAddressMode_Repeat; ///< mode d'adressage (NkTexAddressMode)
			nk_uint32 filterMode = NK_TexFilterMode_Linear;	  ///< mode de filtrage (NkTexFilterMode)
			nk_uint32 rowAlignment = 1u;					  ///< alignement des lignes, en octets
			/// @brief Niveaux, dans l'ordre mip 0..N-1 pour la couche 0, puis couche 1, etc.
			NkVector<NkTexSourceLevel> levels;
			/// @brief Octets d'en-tete qu'une version PLUS RECENTE avait ecrits et que
			// cette version ne comprend pas. Relus tels quels par `Decode`, remis
			// tels quels par `Encode` — c'est la regle additive du depot.
			NkVector<nk_uint8> unknownHeader;
	};

	// =========================================================================
	// Un niveau, vu EN LECTURE : une fenetre sur le tampon, sans copie
	// =========================================================================
	/**
	 * @struct NkTexLevelView
	 * @brief Un niveau vu en lecture : fenetre sur le tampon decode, sans copie (valable tant que le tampon vit).
	 */
	struct NkTexLevelView {
			nk_uint32 width = 0u;			///< largeur du niveau, en pixels
			nk_uint32 height = 0u;			///< hauteur du niveau, en pixels
			nk_uint32 depth = 1u;			///< profondeur du niveau
			nk_uint32 rowPitch = 0u;		///< octets par ligne
			nk_uint32 slicePitch = 0u;		///< octets par tranche
			const nk_uint8 *data = nullptr; ///< les pixels, dans le tampon décodé (non possédés)
			nk_uint32 size = 0u;			///< taille des pixels, en octets
	};

	/**
	 * @struct NkTexView
	 * @brief Une texture decodee : en-tete et un NkTexLevelView par niveau ; ne possede pas les pixels.
	 */
	struct NkTexView {
			nk_uint32 version = 0u;							  ///< version du format lue dans le fichier
			nk_uint32 formatCode = NK_TexFormatCode_Unknown;  ///< code de format (NkTexFormatCode)
			nk_uint32 width = 0u;							  ///< largeur du niveau 0, en pixels
			nk_uint32 height = 0u;							  ///< hauteur du niveau 0, en pixels
			nk_uint32 depth = 1u;							  ///< profondeur du niveau 0
			nk_uint32 arrayLayers = 1u;						  ///< nombre de couches
			nk_uint32 mipCount = 0u;						  ///< nombre de niveaux de mip par couche
			nk_uint32 flags = NK_TexFlag_None;				  ///< drapeaux (NkTexFlag, combinés)
			nk_uint32 addressMode = NK_TexAddressMode_Repeat; ///< mode d'adressage (NkTexAddressMode)
			nk_uint32 filterMode = NK_TexFilterMode_Linear;	  ///< mode de filtrage (NkTexFilterMode)
			nk_uint32 rowAlignment = 1u;					  ///< alignement des lignes, en octets
			NkVector<NkTexLevelView> levels;				  ///< une vue par niveau
			NkVector<nk_uint8> unknownHeader;				  ///< copie des octets d'en-tete non compris

			/**
			 * @fn IsSrgb
			 * @brief true si le drapeau sRGB est pose.
			 * @return true si le drapeau sRGB est pose, false sinon.
			 */
			[[nodiscard]] bool IsSrgb() const noexcept {
				return (flags & NK_TexFlag_SRGB) != 0u;
			}

			/**
			 * @fn IsCubemap
			 * @brief true si le drapeau cubemap est pose (6 couches).
			 * @return true si le drapeau cubemap est pose, false sinon.
			 */
			[[nodiscard]] bool IsCubemap() const noexcept {
				return (flags & NK_TexFlag_Cubemap) != 0u;
			}
	};

	// =========================================================================
	// NkTexturePayload — encodage / decodage du payload
	// =========================================================================
	/**
	 * @class NkTexturePayload
	 * @brief Encodage et decodage du payload d'une texture cuite ; fonctions statiques.
	 */
	class NkTexturePayload {
		public:
			// Nombre de niveaux d'une chaine COMPLETE pour (w, h).
			/**
			 * @fn CountFullMips
			 * @brief Nombre de niveaux d'une chaine de mips complete pour une image `w` x `h` (pixels), jusqu'a 1 x 1.
			 * @param w Largeur de l'image en pixels.
			 * @param h Hauteur de l'image en pixels.
			 * @return Le nombre de niveaux de mips, niveau de base compris.
			 */
			[[nodiscard]] static nk_uint32 CountFullMips(nk_uint32 w, nk_uint32 h) noexcept {
				nk_uint32 n = 1u;
				while (w > 1u || h > 1u) {
					if (w > 1u)
						w >>= 1;
					if (h > 1u)
						h >>= 1;
					++n;
				}
				return n;
			}

			// ── Encodage ─────────────────────────────────────────────────────
			/**
			 * @fn Encode
			 * @brief Encode `src` dans `out` ; rend false et renseigne `err` (s'il n'est pas nul) si `src` est
			 * incoherent (format inconnu, dimensions nulles, niveaux manquants...).
			 * @param src Reglages et pixels de la texture a encoder.
			 * @param out Recoit le payload encode.
			 * @param err Recoit le message d'erreur ; peut etre nul.
			 * @return true si le payload est encode, false si src est incoherent.
			 */
			[[nodiscard]] static nk_bool Encode(const NkTexBakeSettings &src, NkVector<nk_uint8> &out,
												NkString *err = nullptr) noexcept {
				out.Clear();

				if (src.formatCode == NK_TexFormatCode_Unknown)
					return Refuse(err, "format de pixel inconnu");
				if (src.width == 0u || src.height == 0u)
					return Refuse(err, "dimensions nulles");
				if (src.levels.Size() == 0u)
					return Refuse(err, "aucun niveau a ecrire");
				if (src.arrayLayers == 0u)
					return Refuse(err, "arrayLayers nul");

				const nk_uint32 bpp = NkTexFormatBytesPerPixel(src.formatCode);
				if (bpp == 0u && !NkTexFormatIsCompressed(src.formatCode))
					return Refuse(err, "format non compresse sans taille de pixel connue");
				// Les formats par blocs sont ACCEPTES depuis le 2026-09-05 : le
				// RHI sait les televerser (arithmetique de blocs) et le four sait
				// produire du BC1. Ceux qui ne sont pas encore encodables sont
				// refuses par le FOUR, qui seul sait ce qu'il sait faire — pas ici,
				// ou le refus porterait sur un fichier qu'on nous demande d'ecrire
				// et qui pourrait venir d'ailleurs.
				if (NkTexFormatIsCompressed(src.formatCode) && bpp != 0u)
					return Refuse(err, "format par blocs annonce avec un octet-par-pixel : incoherent");

				const nk_size nLevels = src.levels.Size();
				if (nLevels % nk_size(src.arrayLayers) != 0u)
					return Refuse(err, "le nombre de niveaux n'est pas un multiple du nombre de couches");
				const nk_uint32 mipCount = nk_uint32(nLevels / nk_size(src.arrayLayers));

				// ── Disposition ──
				const nk_uint32 headerSize = kNkTexHeaderSizeV1 + nk_uint32(src.unknownHeader.Size());
				const nk_uint32 levelTableOffset = headerSize;
				const nk_uint32 tableSize = kNkTexLevelEntrySizeV1 * nk_uint32(nLevels);
				const nk_uint32 dataOffset = levelTableOffset + tableSize;

				// ── Verification et positions des niveaux ──
				NkVector<nk_uint32> offsets;
				NkVector<nk_uint32> sizes;
				NkVector<nk_uint32> step;
				nk_uint32 cursor = 0u;
				for (nk_size i = 0; i < nLevels; ++i) {
					const NkTexSourceLevel &n = src.levels[i];
					if (n.width == 0u || n.height == 0u || !n.data)
						return Refuse(err, "niveau vide ou sans donnees");
					const nk_uint32 rowPitch = n.rowPitch ? n.rowPitch : (n.width * bpp);
					// Sur un format par blocs, le nombre de RANGEES est celui des
					// blocs : une texture de 4 pixels de haut fait UNE rangee.
					const nk_uint32 rows = NkTexFormatIsCompressed(src.formatCode) ? ((n.height + 3u) / 4u) : n.height;
					const nk_uint32 size = n.size ? n.size : (rowPitch * rows * (n.depth ? n.depth : 1u));
					if (size == 0u)
						return Refuse(err, "taille de niveau nulle");
					step.PushBack(rowPitch);
					offsets.PushBack(cursor);
					sizes.PushBack(size);
					cursor += size;
				}

				out.Reserve(nk_size(dataOffset) + nk_size(cursor));

				// ── En-tete (64 octets + queue inconnue) ──
				for (int i = 0; i < 8; ++i)
					out.PushBack(nk_uint8(kNkTexMagic[i]));
				nktexdetail::WriteU16(out, nk_uint16(kNkTexPayloadVersion));
				nktexdetail::WriteU16(out, nk_uint16(headerSize));
				nktexdetail::WriteU32(out, src.formatCode);
				nktexdetail::WriteU32(out, src.width);
				nktexdetail::WriteU32(out, src.height);
				nktexdetail::WriteU32(out, src.depth ? src.depth : 1u);
				nktexdetail::WriteU32(out, src.arrayLayers);
				nktexdetail::WriteU32(out, mipCount);
				nktexdetail::WriteU32(out, src.flags);
				nktexdetail::WriteU32(out, src.addressMode);
				nktexdetail::WriteU32(out, src.filterMode);
				nktexdetail::WriteU32(out, src.rowAlignment ? src.rowAlignment : 1u);
				nktexdetail::WriteU32(out, kNkTexLevelEntrySizeV1);
				nktexdetail::WriteU32(out, levelTableOffset);
				nktexdetail::WriteU32(out, dataOffset);
				nktexdetail::WriteU32(out, cursor); // octets de pixels
				nktexdetail::WriteU32(out, 0u);		// reserve v1

				// Le compte, verifie et non suppose : si la suite d'ecritures
				// ci-dessus change sans que `kNkTexHeaderSizeV1` suive, on refuse
				// ici plutot que de produire un fichier que le decodeur lira de
				// travers (defaut paye une fois, le 2026-09-05).
				if (out.Size() != nk_size(kNkTexHeaderSizeV1))
					return Refuse(err, "en-tete ecrit d'une taille differente de kNkTexHeaderSizeV1");

				for (nk_size i = 0; i < src.unknownHeader.Size(); ++i)
					out.PushBack(src.unknownHeader[i]);

				// ── Table des niveaux ──
				for (nk_size i = 0; i < nLevels; ++i) {
					const NkTexSourceLevel &n = src.levels[i];
					const nk_uint32 d = n.depth ? n.depth : 1u;
					const nk_uint32 slice = n.slicePitch ? n.slicePitch : (step[i] * n.height);
					nktexdetail::WriteU32(out, n.width);
					nktexdetail::WriteU32(out, n.height);
					nktexdetail::WriteU32(out, d);
					nktexdetail::WriteU32(out, step[i]);
					nktexdetail::WriteU32(out, slice);
					nktexdetail::WriteU32(out, offsets[i]);
					nktexdetail::WriteU32(out, sizes[i]);
					nktexdetail::WriteU32(out, 0u); // reserve
													// 8 * 4 = 32
				}

				// ── Pixels ──
				for (nk_size i = 0; i < nLevels; ++i) {
					const nk_uint8 *p = src.levels[i].data;
					for (nk_uint32 k = 0; k < sizes[i]; ++k)
						out.PushBack(p[k]);
				}
				return true;
			}

			// ── Decodage ─────────────────────────────────────────────────────
			// `data` doit rester vivant tant que `out` est utilise : les niveaux
			// sont des FENETRES, il n'y a aucune copie de pixels.
			/**
			 * @fn Decode
			 * @brief Decode `data` (`size` octets) dans `out` ; les pixels restent dans `data`, qui doit vivre aussi
			 * longtemps que `out`. false et `err` si le payload est tronque ou invalide.
			 * @param data Debut du payload ; il doit vivre aussi longtemps que out.
			 * @param size Taille du payload en octets.
			 * @param out Recoit la vue de la texture (en-tete et niveaux, pointant dans data).
			 * @param err Recoit le message d'erreur ; peut etre nul.
			 * @return true si le payload est valide, false sinon.
			 */
			[[nodiscard]] static nk_bool Decode(const nk_uint8 *data, nk_size size, NkTexView &out,
												NkString *err = nullptr) noexcept {
				out.levels.Clear();
				out.unknownHeader.Clear();

				if (!data)
					return Refuse(err, "payload nul");
				if (size < nk_size(kNkTexHeaderSizeV1))
					return Refuse(err, "payload tronque : en-tete incomplet");
				if (memcmp(data, kNkTexMagic, 8u) != 0)
					return Refuse(err, "magie absente : ce payload n'est pas une texture cuite");

				const nk_uint32 version = nktexdetail::ReadU16(data + 8);
				const nk_uint32 headerSize = nktexdetail::ReadU16(data + 10);
				if (version == 0u)
					return Refuse(err, "version nulle");
				if (headerSize < kNkTexHeaderSizeV1)
					return Refuse(err, "en-tete plus court que la version 1 : illisible");
				if (nk_size(headerSize) > size)
					return Refuse(err, "payload tronque : en-tete annonce plus long que le fichier");

				out.version = version;
				out.formatCode = nktexdetail::ReadU32(data + 12);
				out.width = nktexdetail::ReadU32(data + 16);
				out.height = nktexdetail::ReadU32(data + 20);
				out.depth = nktexdetail::ReadU32(data + 24);
				out.arrayLayers = nktexdetail::ReadU32(data + 28);
				out.mipCount = nktexdetail::ReadU32(data + 32);
				out.flags = nktexdetail::ReadU32(data + 36);
				out.addressMode = nktexdetail::ReadU32(data + 40);
				out.filterMode = nktexdetail::ReadU32(data + 44);
				out.rowAlignment = nktexdetail::ReadU32(data + 48);
				const nk_uint32 levelEntrySize = nktexdetail::ReadU32(data + 52);
				const nk_uint32 levelTableOffset = nktexdetail::ReadU32(data + 56);
				const nk_uint32 dataOffset = nktexdetail::ReadU32(data + 60);

				// La queue d'en-tete que CETTE version ne comprend pas est
				// conservee telle quelle : `Encode` la remettra.
				for (nk_uint32 i = kNkTexHeaderSizeV1; i < headerSize; ++i)
					out.unknownHeader.PushBack(data[i]);

				if (out.width == 0u || out.height == 0u)
					return Refuse(err, "dimensions nulles");
				if (out.mipCount == 0u || out.arrayLayers == 0u)
					return Refuse(err, "aucun niveau annonce");
				if (levelEntrySize < kNkTexLevelEntrySizeV1)
					return Refuse(err, "entree de table plus courte que la version 1 : illisible");

				const nk_uint64 nLevels = nk_uint64(out.mipCount) * nk_uint64(out.arrayLayers);
				const nk_uint64 endTable = nk_uint64(levelTableOffset) + nLevels * nk_uint64(levelEntrySize);
				if (levelTableOffset < headerSize || endTable > nk_uint64(size))
					return Refuse(err, "payload tronque : table des niveaux hors du fichier");
				if (nk_size(dataOffset) > size)
					return Refuse(err, "payload tronque : les pixels commencent hors du fichier");

				for (nk_uint64 i = 0; i < nLevels; ++i) {
					const nk_uint8 *e = data + levelTableOffset + i * levelEntrySize;
					NkTexLevelView n;
					n.width = nktexdetail::ReadU32(e + 0);
					n.height = nktexdetail::ReadU32(e + 4);
					n.depth = nktexdetail::ReadU32(e + 8);
					n.rowPitch = nktexdetail::ReadU32(e + 12);
					n.slicePitch = nktexdetail::ReadU32(e + 16);
					const nk_uint32 off = nktexdetail::ReadU32(e + 20);
					n.size = nktexdetail::ReadU32(e + 24);
					// e + 28 : reserve dans la v1, ignore ici, mais l'entree
					// entiere est sautee par `levelEntrySize` — c'est ce qui rend
					// la table additive.

					const nk_uint64 end = nk_uint64(dataOffset) + nk_uint64(off) + nk_uint64(n.size);
					if (n.size == 0u || end > nk_uint64(size))
						return Refuse(err, "payload tronque : un niveau deborde du fichier");
					n.data = data + dataOffset + off;
					out.levels.PushBack(n);
				}
				return true;
			}

			// Somme des octets de pixels d'une vue — le « combien de Mo » sans
			// avoir a reparcourir le fichier.
			/**
			 * @fn PixelBytes
			 * @brief Somme des octets de pixels de tous les niveaux de `v`.
			 * @param v Vue de la texture.
			 * @return Le total des octets de pixels, tous niveaux compris.
			 */
			[[nodiscard]] static nk_uint64 PixelBytes(const NkTexView &v) noexcept {
				nk_uint64 s = 0u;
				for (nk_size i = 0; i < v.levels.Size(); ++i)
					s += v.levels[i].size;
				return s;
			}

		private:
			static nk_bool Refuse(NkString *err, const char *reason) noexcept {
				if (err)
					*err = NkString(reason);
				return false;
			}
	};

	// =========================================================================
	// Ecrire un actif texture CUIT — conteneur compris
	//
	// Vit ICI et pas dans NKRenderer parce que rien de ce geste n'a besoin d'un
	// GPU : c'est un payload d'octets et un `NkAssetFileHeader`. Le four (un
	// outil de ligne de commande) et le moteur appellent donc la MEME fonction,
	// et `NkTextureAssetIO::SaveBaked` n'est plus qu'un renvoi.
	// =========================================================================
	/**
	 * @fn NkWriteTextureAsset
	 * @brief Ecrit un actif texture cuit (en-tete du conteneur, metadonnees, payload) dans `pathDisk` apres avoir relu
	 * le payload pour le verifier ; `outId` recoit l'identifiant si non nul. false et `err` en cas d'echec.
	 * @param payload Payload de la texture cuite.
	 * @param payloadSize Taille du payload en octets.
	 * @param pathDisk Chemin du fichier ecrit sur le disque.
	 * @param pathLogical Chemin logique de l'actif ; son identifiant en est derive.
	 * @param pathSource Chemin du fichier source, memorise dans les metadonnees ; peut etre vide.
	 * @param outId Recoit l'identifiant de l'actif ; peut etre nul.
	 * @param err Recoit le message d'erreur ; peut etre nul.
	 * @return true si l'actif est ecrit et relu sans faute, false sinon.
	 */
	[[nodiscard]] inline nk_bool NkWriteTextureAsset(const nk_uint8 *payload, nk_size payloadSize, const char *pathDisk,
													 NkStringView pathLogical, NkStringView pathSource = NkStringView(),
													 NkAssetId *outId = nullptr, NkString *err = nullptr) noexcept {
		if (!payload || payloadSize == 0u) {
			if (err)
				*err = NkString("payload vide");
			return false;
		}
		if (!pathDisk) {
			if (err)
				*err = NkString("chemin de sortie nul");
			return false;
		}

		// Relire son propre payload AVANT d'ecrire : refuser ici vaut mieux que
		// produire un fichier que le chargeur refusera loin d'ici.
		NkTexView check;
		if (!NkTexturePayload::Decode(payload, payloadSize, check, err))
			return false;

		NkAssetMetadata meta;
		meta.id = NkAssetId::FromName(pathLogical);
		meta.type = check.IsCubemap() ? NkAssetType::NK_AssetType_Texture_Cube : NkAssetType::NK_AssetType_Texture_2D;
		meta.typeName = NkString(NkAssetTypeName(meta.type));
		meta.assetPath = NkAssetPath(pathLogical);
		meta.assetVersion = 1u;
		meta.AddTag(NkAssetTypeName(meta.type));
		meta.AddTag("cuit");
		// L'original n'est garde que pour proposer une RECUISSON s'il change.
		// Le chargement ne l'ouvre jamais.
		meta.sourceFilePath = NkString(pathSource);

		if (!NkAssetIO::Write(pathDisk, meta, payload, payloadSize, err))
			return false;

		NkAssetRecord rec;
		rec.id = meta.id;
		rec.assetPath = meta.assetPath;
		rec.type = meta.type;
		rec.typeName = meta.typeName;
		rec.diskPath = NkString(pathDisk);
		NkAssetRegistry::Global().Register(rec);
		if (outId)
			*outId = meta.id;
		return true;
	}

} // namespace nkentseu

#endif // NKENTSEU_SERIALIZATION_ASSET_NKTEXTUREASSETFORMAT_H
