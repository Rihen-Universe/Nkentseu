// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFontDetect.h
// =============================================================================
// Description :
//   Détection automatique du type de fonte (bitmap vs vectorielle)
//   et configuration optimale automatique.
//
// Permet de déterminer sans intervention manuelle :
//   - Si une police est bitmap (ProggyClean, Terminus…) ou vectorielle (Roboto…)
//   - Le oversampleH optimal
//   - Le filtre de sampler GPU optimal (NEAREST vs LINEAR)
//   - La taille native recommandée
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkFontDetect.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkFontDetector : reconnaître une police à pixels ou vectorielle, et en tirer les réglages de l'atlas.
 * @note Exemple compilé : Docs/exemples/Runtime/NKFont/premier_atlas.cpp
 * @ingroup NKFont
 */

#pragma once

#ifndef NK_NKFONT_CORE_NKFONTDETECT_H
#define NK_NKFONT_CORE_NKFONTDETECT_H

// ============================================================
// INCLUDES
// ============================================================

#include "NkFontTypes.h"
#include "NkFontParser.h"
#include "NKFont/NkFont.h"

namespace nkentseu {

	// ============================================================
	// NkFontKind — Classification du type de fonte
	// ============================================================

	/**
	 * @enum NkFontKind
	 * @brief Classification du type de fonte détectée.
	 * @ingroup NKFont
	 */
	enum class NkFontKind : nkft_uint8 {
		/** @brief Inconnu (non analysé). */
		NK_FontKind_Unknown = 0,
		/** @brief Police bitmap (ex: ProggyClean, Terminus, Fixedsys) : moins de 10 % des glyphes testés ont une
		   courbe. */
		NK_FontKind_Bitmap = 1,
		/** @brief Police vectorielle TrueType avec courbes (ex: Roboto). */
		NK_FontKind_Vector = 2,
		/**
		 * @brief Police vectorielle OTF/CFF Type 2.
		 * @note L'ancienne limite (callsubr et callgsubr non exécutés) n'est plus vraie depuis le 06/10/2026 :
		 *       NkFontCff.h lit les subroutines locales et globales. Texte d'origine : voir
		 *       Docs/reference/fr/NKFont/NkFontDetector.md.
		 */
		NK_FontKind_Vector_CFF = 3,
	};

	// ============================================================
	// NkFontProfile — Profil détecté d'une fonte
	// ============================================================

	/**
	 * @struct NkFontProfile
	 * @brief Résultat de l'analyse automatique d'une fonte.
	 *
	 * Contient les réglages optimaux à utiliser dans NkFontConfig.
	 * @ingroup NKFont
	 */
	struct NkFontProfile {
			/** @brief Le type reconnu ; NK_FontKind_Unknown si l'analyse n'a pas pu se faire. */
			NkFontKind kind = NkFontKind::NK_FontKind_Unknown;

			// ── Réglages recommandés ──────────────────────────────────────────────
			/** @brief Texels par pixel en largeur : 1 pour bitmap, 2 pour vectoriel. */
			nkft_int32 oversampleH = 2;
			/** @brief Texels par pixel en hauteur : 1. */
			nkft_int32 oversampleV = 1;
			/** @brief true pour bitmap : les glyphes se posent sur des pixels entiers. */
			bool pixelSnapH = false;
			/** @brief true pour bitmap pur : filtrer la texture au plus proche voisin. */
			bool useNearestFilter = false;

			// ── Taille native (surtout utile pour les bitmaps) ────────────────────
			/** @brief Taille native détectée en pixels (0 = non détectée, toujours 0 pour une police vectorielle). */
			nkft_float32 nativeSizePx = 0.f;
			/** @brief Plus petite taille conseillée en pixels. */
			nkft_float32 recommendedMinSizePx = 8.f;
			/** @brief Plus grande taille conseillée en pixels (4 fois la taille native pour une bitmap). */
			nkft_float32 recommendedMaxSizePx = 72.f;

			// ── Statistiques utilisées pour la détection ──────────────────────────
			/** @brief Nombre de caractères testés présents dans la police. */
			nkft_int32 sampleGlyphCount = 0;
			/** @brief Glyphes avec au moins 1 courbe Bézier. */
			nkft_int32 curveGlyphCount = 0;
			/** @brief curveGlyphCount / sampleGlyphCount (0 si aucun glyphe testé). */
			nkft_float32 curveRatio = 0.f;

			// ── Capacités ─────────────────────────────────────────────────────────
			/** @brief true si OTF/CFF. */
			bool isCFF = false;
			/**
			 * @brief Prévu pour dire qu'une table EBDT/CBDT est présente.
			 * @note Jamais rempli à ce jour : vaut toujours false.
			 */
			bool hasBitmapStrikes = false;
	};

	// ============================================================
	// NkFontDetector — Analyse automatique d'une fonte
	// ============================================================

	/**
	 * @class NkFontDetector
	 * @brief Analyse une fonte pour déterminer son type et ses réglages optimaux.
	 * @note Exemple compilé : Docs/exemples/Runtime/NKFont/premier_atlas.cpp (l'exemple qui était ici citait
	 *       MakeOptimalConfig, qui n'existe pas ; il est gardé dans Docs/reference/fr/NKFont/NkFontDetector.md).
	 * @ingroup NKFont
	 */
	class NkFontDetector {
		public:
			/**
			 * @fn Analyze
			 * @brief Analyse une face de fonte et retourne son profil.
			 *
			 * Examine un échantillon de glyphes pour déterminer si la fonte
			 * utilise des courbes Bézier (vectorielle) ou uniquement des lignes droites (bitmap).
			 *
			 * @param info    Face de fonte déjà initialisée via InitFontFace().
			 * @param testCps Codepoints à tester (nullptr = jeu par défaut ASCII).
			 * @param testCount Nombre de codepoints à tester.
			 * @return Le profil ; un profil par défaut (NK_FontKind_Unknown) si info est nul. Une police CFF est rendue
			 * NK_FontKind_Vector_CFF sans examen des glyphes.
			 * @note Si aucun caractère testé n'est dans la police, le rapport de courbes vaut 0 et la police est
			 *       classée NK_FontKind_Bitmap.
			 */
			static NkFontProfile Analyze(const nkfont::NkFontFaceInfo *info, const NkFontCodepoint *testCps = nullptr,
										 nkft_int32 testCount = 0);

			/**
			 * @fn AnalyzeBuffer
			 * @brief Analyse directement depuis un buffer TTF (initialise en interne).
			 * @param data Les octets de la police ; l'appelant les garde.
			 * @param size Taille de data en octets.
			 * @param faceIndex Indice de la face dans une collection (TTC), 0 sinon.
			 * @return Le profil, ou un profil par défaut (NK_FontKind_Unknown) si la police ne s'ouvre pas.
			 */
			static NkFontProfile AnalyzeBuffer(const nkft_uint8 *data, nkft_size size, nkft_int32 faceIndex = 0);

			/**
			 * @fn AnalyzeFile
			 * @brief Analyse directement depuis un fichier.
			 * @param path Chemin du fichier sur le disque (lu par fopen : pas les assets d'un APK).
			 * @param faceIndex Indice de la face dans une collection (TTC), 0 sinon.
			 * @return Le profil, ou un profil par défaut (NK_FontKind_Unknown) si le fichier ne se lit pas.
			 */
			static NkFontProfile AnalyzeFile(const char *path, nkft_int32 faceIndex = 0);

			/**
			 * @fn ApplyOptimalConfig
			 * @brief Crée un NkFontConfig optimal basé sur le profil détecté.
			 *
			 * @param profile  Profil retourné par Analyze().
			 * @param sizePx   Taille de rendu souhaitée en pixels.
			 * @param outConfig La configuration à régler : seuls oversampleH, oversampleV, pixelSnapH et sizePixels
			 *                  changent (rien si nul).
			 */
			static void ApplyOptimalConfig(const NkFontProfile &profile, nkft_float32 sizePx, NkFontConfig *outConfig);

			/**
			 * @fn RecommendsNearestFilter
			 * @brief Retourne le filtre GPU recommandé pour ce profil.
			 * @return true = NK_NEAREST, false = NK_LINEAR.
			 * @param profile Le profil d'Analyze.
			 */
			static bool RecommendsNearestFilter(const NkFontProfile &profile);

			/**
			 * @fn SnapSize
			 * @brief Retourne la taille d'affichage corrigée.
			 *
			 * Pour les polices bitmap, snap à la taille native la plus proche.
			 * Pour les polices vectorielles, retourne sizePx inchangé.
			 * @param profile Le profil d'Analyze.
			 * @param sizePx La taille voulue en pixels.
			 * @return Pour une bitmap de taille native connue : le multiple entier de cette taille le plus proche (au
			 *         moins une fois) ; sinon sizePx.
			 */
			static nkft_float32 SnapSize(const NkFontProfile &profile, nkft_float32 sizePx);

		private:
			// Codepoints ASCII représentatifs pour l'analyse
			static const NkFontCodepoint sDefaultTestCodepoints[];
			static const nkft_int32 sDefaultTestCount;

			static bool GlyphHasCurves(const nkfont::NkFontFaceInfo *info, NkGlyphId glyph);

			static nkft_float32 DetectNativeSize(const nkfont::NkFontFaceInfo *info);
	};

} // namespace nkentseu

#endif // NK_NKFONT_CORE_NKFONTDETECT_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================
