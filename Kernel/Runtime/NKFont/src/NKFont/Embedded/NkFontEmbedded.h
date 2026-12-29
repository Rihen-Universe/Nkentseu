// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFontEmbedded.h
// =============================================================================
// Description :
//   Polices intégrées dans le binaire (pas de fichier externe requis).
//
// Architecture :
//   - Les données TTF sont compressées avec deflate (zlib) et encodées en C array.
//   - Elles sont décompressées à la demande lors du premier accès.
//   - NkFontAtlas::AddFontEmbedded() décompresse et charge la fonte.
//
// Pour ajouter une nouvelle police :
//   1. Lancez le script Tools/EmbedFont.py sur votre TTF.
//   2. Copiez le fichier _data.h généré dans ce dossier.
//   3. Déclarez la fonte dans NkEmbeddedFontId.
//   4. Ajoutez l'entrée dans sEmbeddedFontRegistry[].
//
// Polices incluses :
//   - ProggyClean    : bitmap monospace 13px (MIT License)
//   - DroidSans      : vectorielle sans-serif (Apache 2)
//   - Cousine        : vectorielle monospace (Apache 2)
//   - Karla          : vectorielle sans-serif compact (OFL)
//
// Note : Pour inclure les vraies données, copiez vos TTF dans Tools/
//        et exécutez : python Tools/EmbedFont.py Resources/Fonts/MyFont.ttf
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkFontEmbedded.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les dix polices compressées dans le binaire (NkFontEmbedded), et l'outil qui en écrit une (NkFontEmbedder).
 * @note À jour le 24/12/2026 : les dix polices de NkEmbeddedFontId ont leurs données (les huit premières dans
 *       NkFontEmbedded.cpp, DejaVuSansMono et Inter dans leurs fichiers _data.h) ; la fonction qui charge est
 *       NkFontEmbedded::AddToAtlas (pas NkFontAtlas::AddFontEmbedded) ; le registre s'appelle sRegistry ; le script
 *       s'appelle EmbedFont.py et vit à la racine du dépôt (son usage et les _data.h disent encore Tools/).
 * @note Exemple compilé : Docs/exemples/Runtime/NKFont/premier_atlas.cpp
 * @ingroup NKFont
 */

#pragma once

#ifndef NK_NKFONT_EMBEDDED_NKFONTEMBEDDED_H
#define NK_NKFONT_EMBEDDED_NKFONTEMBEDDED_H

// ============================================================
// INCLUDES
// ============================================================

#include "NKFont/Core/NkFontTypes.h"
#include "NKFont/Core/NkFontDetect.h"
#include "NKFont/Core/NkFontParser.h"
#include "NKFont/NkFont.h"

namespace nkentseu {

	// ============================================================
	// NkEmbeddedFontId — identifiants des polices intégrées
	// ============================================================

	/**
	 * @enum NkEmbeddedFontId
	 * @brief Identifiant d'une police embarquée dans le binaire.
	 * @ingroup NKFont
	 */
	enum class NkEmbeddedFontId : nkft_uint32 {
		// ── Polices bitmap ────────────────────────────────────────────────────
		/** @brief Bitmap monospace 13px — idéal pour debug/console. */
		NK_EmbeddedFontId_Proggy_Clean = 0,
		/** @brief Bitmap monospace 10px — très petite. */
		NK_EmbeddedFontId_Proggy_Tiny = 1,

		// ── Polices vectorielles sans-serif ───────────────────────────────────
		/** @brief Sans-serif généraliste (Android UI). */
		NK_EmbeddedFontId_Droid_Sans = 2,
		/** @brief Sans-serif compact, excellente lisibilité. */
		NK_EmbeddedFontId_Karla = 3,
		/** @brief Google Material Design. */
		NK_EmbeddedFontId_Roboto = 4,

		// ── Polices vectorielles monospace ────────────────────────────────────
		/** @brief Monospace vectorielle (Code/Console). */
		NK_EmbeddedFontId_Cousine = 5,
		/** @brief Adobe Source Code Pro. */
		NK_EmbeddedFontId_Source_Code_Pro = 6,

		// ── Polices vectorielles avec serif ───────────────────────────────────
		/** @brief Serif classique. */
		NK_EmbeddedFontId_Droid_Serif = 7,

		// ── Monospace large couverture Unicode ────────────────────────────────
		/** @brief Monospace + box-drawing + grec/cyrillique (Bitstream Vera). */
		NK_EmbeddedFontId_DejaVu_Sans_Mono = 8,

		// ── Interface (proportionnelle, moderne) ──────────────────────────────
		/** @brief Sans-serif d'interface (OFL) — proche de Segoe UI. */
		NK_EmbeddedFontId_Inter = 9,

		/** @brief Nombre de polices (pas une police). */
		NK_EmbeddedFontId_Count = 10,
		/** @brief Police par défaut du système (ProggyClean). */
		NK_EmbeddedFontId_Default = NK_EmbeddedFontId_Proggy_Clean,
	};

	// ============================================================
	// NkEmbeddedFontData — données compressées d'une police
	// ============================================================

	/**
	 * @struct NkEmbeddedFontData
	 * @brief Entrée du registre des polices intégrées.
	 * @ingroup NKFont
	 */
	struct NkEmbeddedFontData {
			/** @brief Nom lisible (ex: "ProggyClean"). */
			const char *name;
			/** @brief Données TTF compressées (deflate, avec ou sans en-tête zlib). */
			const nkft_uint8 *compressedData;
			/** @brief Taille compressée en octets. */
			nkft_uint32 compressedSize;
			/** @brief Taille originale TTF en octets. */
			nkft_uint32 originalSize;
			/** @brief Bitmap ou vectoriel. */
			NkFontKind kind;
			/** @brief Taille native (0 si vectoriel). */
			nkft_float32 nativeSizePx;
			/** @brief Résumé de la licence. */
			const char *license;
	};

	// ============================================================
	// NkFontEmbedded — gestionnaire des polices intégrées
	// ============================================================

	/**
	 * @class NkFontEmbedded
	 * @brief Gestionnaire centralisé des polices embarquées dans le binaire.
	 * @note Exemple compilé : Docs/exemples/Runtime/NKFont/premier_atlas.cpp (l'exemple qui était ici est gardé
	 *       dans Docs/reference/fr/NKFont/NkFontEmbedded.md).
	 * @ingroup NKFont
	 */
	class NkFontEmbedded {
		public:
			/**
			 * @fn IsAvailable
			 * @brief Vérifie si une police est disponible dans ce build.
			 *
			 * Certaines polices peuvent être absentes si leurs données n'ont pas
			 * été intégrées (données TTF non incluses pour raisons de taille).
			 * @param id La police.
			 * @return true si ses données compressées sont dans le binaire.
			 */
			static bool IsAvailable(NkEmbeddedFontId id);

			/**
			 * @fn GetData
			 * @brief Retourne les informations d'une police intégrée.
			 * @return nullptr si la police n'est pas disponible.
			 * @param id La police.
			 */
			static const NkEmbeddedFontData *GetData(NkEmbeddedFontId id);

			/**
			 * @fn AddToAtlas
			 * @brief Décompresse et ajoute une police intégrée à l'atlas.
			 *
			 * @param atlas   Atlas cible ; il prend possession des octets décompressés.
			 * @param id      Identifiant de la police.
			 * @param sizePx  Taille de rendu (0 = taille native pour bitmap, 18 px pour une vectorielle).
			 * @param cfg     Config supplémentaire (oversampleH est géré automatiquement).
			 * @return NkFont* créée, ou nullptr si la police n'est pas disponible.
			 * @note oversampleH vient du détecteur, sauf avec subpixelH (garde le tien) ou sharp (devient 1).
			 */
			static NkFont *AddToAtlas(NkFontAtlas &atlas, NkEmbeddedFontId id, nkft_float32 sizePx = 0.f,
									  const NkFontConfig *cfg = nullptr);

			/**
			 * @fn AddDefaultFont
			 * @brief Ajoute la police par défaut (ProggyClean 13px) à l'atlas.
			 * Équivalent de AddToAtlas(atlas, NkEmbeddedFontId::NK_EmbeddedFontId_Default, 13.f).
			 * @param atlas L'atlas cible.
			 * @param cfg Configuration de départ, ou nullptr.
			 * @return La police ajoutée, ou nullptr en cas d'échec.
			 */
			static NkFont *AddDefaultFont(NkFontAtlas &atlas, const NkFontConfig *cfg = nullptr);

			/**
			 * @fn GetName
			 * @brief Retourne le nom lisible d'une police.
			 * @param id La police.
			 * @return Son nom (texte statique), "Unknown" si id est hors de la liste.
			 */
			static const char *GetName(NkEmbeddedFontId id);

			/**
			 * @fn GetAll
			 * @brief Retourne la liste de toutes les polices disponibles.
			 * @param outCount  Reçoit le nombre d'entrées (NkEmbeddedFontId::NK_EmbeddedFontId_Count) ; facultatif.
			 * @return Le registre complet, dans l'ordre de NkEmbeddedFontId (une entrée sans données n'est pas sautée).
			 */
			static const NkEmbeddedFontData *GetAll(nkft_int32 *outCount);

			/**
			 * @fn DecompressData
			 * @brief Décompresse une police et rend ses octets TTF.
			 * @param data L'entrée du registre (GetData ou GetAll).
			 * @param outSize Reçoit la taille décompressée en octets ; facultatif.
			 * @return Les octets, à rendre par FreeDecompressedData ; nullptr si la décompression échoue.
			 */
			static nkft_uint8 *DecompressData(const NkEmbeddedFontData &data, nkft_uint32 *outSize = nullptr);
			/**
			 * @fn FreeDecompressedData
			 * @brief Libère des octets rendus par DecompressData.
			 * @param ptr Les octets (nullptr accepté).
			 */
			static void FreeDecompressedData(nkft_uint8 *ptr);

		private:
			static nkft_uint8 *Decompress(const NkEmbeddedFontData &data);
			static void DecompressFree(nkft_uint8 *ptr);
	};

	// ============================================================
	// NkFontEmbedder — outil de création d'une police embarquée
	// (usage développeur uniquement, pas en production)
	// ============================================================

	/**
	 * @class NkFontEmbedder
	 * @brief Utilitaire pour générer le code C d'une police embarquée.
	 *
	 * Génère un fichier .h contenant les données compressées d'un TTF,
	 * prêt à être inclus dans NkFontEmbedded.cpp.
	 * @note En réalité, GenerateHeader écrit les octets NON compressés, et Compress ne compresse pas (il rend
	 *       nullptr) : le fichier produit ne suit pas le registre, qui attend du deflate. Exemple d'origine :
	 *       Docs/reference/fr/NKFont/NkFontEmbedded.md
	 * @ingroup NKFont
	 */
	class NkFontEmbedder {
		public:
			/**
			 * @fn GenerateHeader
			 * @brief Génère un fichier .h avec les données compressées du TTF.
			 *
			 * Le fichier généré contient un tableau C de bytes compressés
			 * utilisable directement avec NkFontEmbedded.
			 *
			 * @param inputPath   Chemin vers le fichier TTF source.
			 * @param fontName    Nom symbolique (ex: "Roboto", "ProggyClean").
			 * @param outputPath  Chemin du fichier .h généré.
			 * @return true si la génération a réussi.
			 * @note Les octets écrits sont ceux du TTF, sans compression (voir la classe).
			 */
			static bool GenerateHeader(const char *inputPath, const char *fontName, const char *outputPath);

			/**
			 * @fn Compress
			 * @brief Calcule les données compressées d'un buffer TTF.
			 * Les données retournées doivent être libérées avec nkentseu::memory::NkFree().
			 * @param data Les octets du TTF.
			 * @param size Leur taille.
			 * @param outCompressedSize Reçoit la taille compressée (0 aujourd'hui) ; facultatif.
			 * @return nullptr aujourd'hui : la compression n'est pas écrite (fonction d'attente).
			 */
			static nkft_uint8 *Compress(const nkft_uint8 *data, nkft_size size, nkft_uint32 *outCompressedSize);
	};

} // namespace nkentseu

#endif // NK_NKFONT_EMBEDDED_NKFONTEMBEDDED_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
// Tous droits réservés.
// ============================================================
