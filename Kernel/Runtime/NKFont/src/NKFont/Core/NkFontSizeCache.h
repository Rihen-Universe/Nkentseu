// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFontSizeCache.h
// =============================================================================
// Description :
//   Cache de tailles de fontes — permet de changer la taille
//   dynamiquement sans recréer l'atlas entier.
//
// Stratégie :
//   - L'atlas principal est construit une fois avec toutes les tailles prévues.
//   - Le cache associe (chemin + taille) → NkFont*.
//   - Quand une taille est demandée et absente, elle est ajoutée et l'atlas
//     est reconstruit (rebuild partiel ou complet selon la stratégie choisie).
//
// Alternative sans rebuild : affichage par scale GPU.
//   - On rastérise à une grande taille (ex: 64px) et on scale par matrice.
//   - Résultat net à toutes les tailles inférieures, flou à taille supérieure.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkFontSizeCache.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Une police à plusieurs tailles dans un atlas (NkFontSizeCache), ou une seule taille mise à l'échelle
 * (NkFontScaleRenderer).
 * @ingroup NKFont
 */

#pragma once

#ifndef NK_NKFONT_CORE_NKFONTSIZECACHE_H
#define NK_NKFONT_CORE_NKFONTSIZECACHE_H

// ============================================================
// INCLUDES
// ============================================================

#include "NkFontTypes.h"
#include "NkFontDetect.h"
#include "NKFont/NkFont.h"

namespace nkentseu {

	struct NkFontAtlas;
	struct NkFont;

	// ============================================================
	// NkFontSizeEntry — une entrée du cache
	// ============================================================

	/**
	 * @struct NkFontSizeEntry
	 * @brief Une fonte rastérisée à une taille spécifique dans le cache.
	 * @ingroup NKFont
	 */
	struct NkFontSizeEntry {
			/** @brief Chemin vers le fichier TTF. */
			char fontPath[256] = {};
			/** @brief Taille en pixels. */
			nkft_float32 sizePx = 0.f;
			/** @brief La police dans l'atlas ; l'atlas la possède. */
			NkFont *font = nullptr;
			/** @brief Profil détecté (bitmap/vectoriel). */
			NkFontProfile profile;
			/** @brief Dernière image où la taille a servi, pour l'éviction LRU. */
			nkft_uint64 lastUsedFrame = 0;
			/** @brief true si l'entrée est occupée. */
			bool isValid = false;
	};

	// ============================================================
	// NkFontSizeCache
	// ============================================================

	/**
	 * @class NkFontSizeCache
	 * @brief Gestionnaire de cache de fontes multi-tailles.
	 *
	 * Permet d'obtenir une NkFont* à n'importe quelle taille de façon
	 * transparente. Si la taille n'est pas encore dans le cache, elle
	 * est ajoutée et l'atlas est reconstruit.
	 *
	 * @note Le rebuild de l'atlas invalide toutes les textures GPU.
	 *       L'application doit être notifiée pour re-uploader la texture.
	 * @note L'atlas ne retire jamais une police : après seize tailles ajoutées (NK_FONT_ATLAS_MAX_FONTS), une
	 *       taille nouvelle n'a plus de place, même si le cache en a évincé une. Usage pas à pas :
	 *       Docs/reference/fr/NKFont/NkFontSizeCache.md
	 * @ingroup NKFont
	 */
	class NkFontSizeCache {
		public:
			/** @brief Nombre de tailles gardées au plus ; au-delà, la moins récemment servie est évincée. */
			static constexpr nkft_int32 MAX_CACHED_SIZES = 16;

			/** @brief Cache vide, attaché à rien : appelle Init. */
			NkFontSizeCache() = default;
			/** @brief Ne libère rien : l'atlas garde ses polices. */
			~NkFontSizeCache() = default;

			// Interdiction de copie
			/** @brief Copie interdite. */
			NkFontSizeCache(const NkFontSizeCache &) = delete;
			/** @brief Copie interdite. */
			NkFontSizeCache &operator=(const NkFontSizeCache &) = delete;

			// ─── Initialisation ───────────────────────────────────────────────────

			/**
			 * @fn Init
			 * @brief Attache le cache à un atlas et une police.
			 *
			 * @param atlas      Atlas géré par ce cache ; l'appelant le possède et le garde vivant.
			 * @param fontPath   Chemin vers le fichier TTF (lu par AnalyzeFile pour le profil, puis par l'atlas).
			 * @param preloadSizes  Tailles à préchauffer immédiatement (optionnel).
			 * @param preloadCount  Nombre de tailles à préchauffer.
			 * @note Avec des tailles à préchauffer, Init construit l'atlas aussitôt (BuildAtlasIfNeeded).
			 */
			void Init(NkFontAtlas *atlas, const char *fontPath, const nkft_float32 *preloadSizes = nullptr,
					  nkft_int32 preloadCount = 0);

			// ─── Accès aux fontes ─────────────────────────────────────────────────

			/**
			 * @fn GetFont
			 * @brief Retourne une NkFont* à la taille demandée.
			 *
			 * Si la taille n'est pas dans le cache :
			 *   1. Ajoute la fonte à l'atlas.
			 *   2. Marque l'atlas comme nécessitant un rebuild.
			 *   3. Retourne nullptr jusqu'au prochain appel après BuildAtlasIfNeeded().
			 *
			 * @param sizePx   Taille en pixels (sera snappée si police bitmap).
			 * @param frameIdx Index de frame courant (pour LRU).
			 * @return La police si la taille est déjà dans le cache (à 0,25 px près) ; nullptr si elle vient d'être
			 *         ajoutée, si le cache n'est pas initialisé ou si l'atlas refuse la police.
			 */
			NkFont *GetFont(nkft_float32 sizePx, nkft_uint64 frameIdx = 0);

			/**
			 * @fn BuildAtlasIfNeeded
			 * @brief Construit (ou reconstruit) l'atlas si nécessaire.
			 * @return true si l'atlas a été reconstruit (texture GPU à re-uploader).
			 */
			bool BuildAtlasIfNeeded();

			// ─── État ─────────────────────────────────────────────────────────────

			/**
			 * @fn NeedsGpuUpload
			 * @brief true si l'atlas a été reconstruit depuis le dernier ClearGpuUploadFlag().
			 * @return true tant que la texture reconstruite n'a pas été renvoyée à la carte graphique.
			 */
			bool NeedsGpuUpload() const {
				return mNeedsGpuUpload;
			}

			/**
			 * @fn ClearGpuUploadFlag
			 * @brief À appeler après avoir re-uploadé la texture GPU.
			 */
			void ClearGpuUploadFlag() {
				mNeedsGpuUpload = false;
			}

			/**
			 * @fn GetAtlas
			 * @brief Accède à l'atlas sous-jacent.
			 * @return L'atlas donné à Init (nullptr avant).
			 */
			NkFontAtlas *GetAtlas() const {
				return mAtlas;
			}

			/**
			 * @fn GetCachedCount
			 * @brief Nombre de tailles actuellement en cache.
			 * @return De 0 à MAX_CACHED_SIZES.
			 */
			nkft_int32 GetCachedCount() const {
				return mCount;
			}

			/**
			 * @fn GetProfile
			 * @brief Retourne le profil détecté de la fonte.
			 * @return Le profil lu par Init (un profil NK_FontKind_Unknown si le fichier ne s'est pas lu).
			 */
			const NkFontProfile &GetProfile() const {
				return mProfile;
			}

			/**
			 * @fn ShouldUseNearestFilter
			 * @brief Indique si le filtre GPU doit être NEAREST (pour cette fonte).
			 * Pratique pour configurer le sampler automatiquement.
			 * @return true pour une police à pixels (filtre au plus proche voisin).
			 */
			bool ShouldUseNearestFilter() const {
				return NkFontDetector::RecommendsNearestFilter(mProfile);
			}

		private:
			NkFontAtlas *mAtlas = nullptr;
			char mFontPath[256] = {};
			NkFontProfile mProfile;
			bool mProfileReady = false;
			bool mNeedsRebuild = false;
			bool mNeedsGpuUpload = false;
			nkft_int32 mCount = 0;

			NkFontSizeEntry mEntries[MAX_CACHED_SIZES];

			bool HasSize(nkft_float32 sizePx, nkft_int32 *outIdx = nullptr) const;
			void EvictLRU();
	};

	// ============================================================
	// NkFontScaleRenderer — affichage à taille variable sans rebuild
	// ============================================================

	/**
	 * @struct NkFontScaleRenderer
	 * @brief Utilitaire pour afficher du texte à une taille arbitraire
	 *        sans reconstruire l'atlas.
	 *
	 * Principe : on rastérise à une taille de référence (ex: 64px) et
	 * on applique un facteur d'échelle dans le calcul des quads.
	 * Résultat net pour les réductions (scale < 1), flou pour les agrandissements.
	 *
	 * @note Pour un rendu net à toute taille, l'atlas sait produire un champ de distance (NkFontAtlas::sdfMode,
	 *       shader kNkFontFragSDF). L'exemple qui était ici citait des fonctions qui n'existent pas ; il est gardé
	 *       dans Docs/reference/fr/NKFont/NkFontScaleRenderer.md.
	 * @ingroup NKFont
	 */
	struct NkFontScaleRenderer {
			/**
			 * @fn ComputeScale
			 * @brief Calcule le facteur d'échelle pour afficher une fonte de
			 *        référence à une taille cible.
			 *
			 * @param fontRefSizePx  Taille de la fonte rastérisée (ex: 64.f).
			 * @param targetSizePx   Taille souhaitée à l'écran (ex: 18.f).
			 * @return targetSizePx / fontRefSizePx, ou 1 si fontRefSizePx n'est pas positive.
			 */
			static nkft_float32 ComputeScale(nkft_float32 fontRefSizePx, nkft_float32 targetSizePx) {
				if (fontRefSizePx <= 0.f)
					return 1.f;
				return targetSizePx / fontRefSizePx;
			}

			/**
			 * @fn CalcTextSizeX
			 * @brief Calcule la largeur d'un texte affiché avec scale.
			 * @param font La police de référence.
			 * @param text Le texte UTF-8, terminé par un zéro.
			 * @param scale Le facteur d'échelle (ComputeScale).
			 * @return La largeur en pixels écran, 0 si font ou text est nul.
			 */
			static nkft_float32 CalcTextSizeX(const NkFont *font, const char *text, nkft_float32 scale) {
				if (!font || !text)
					return 0.f;
				return font->CalcTextSizeX(text) * scale;
			}

			/**
			 * @fn GetScaledGlyphQuad
			 * @brief Retourne les dimensions du quad de rendu pour un glyphe scalé.
			 *
			 * @param glyph   Glyphe source (rien n'est écrit s'il est nul).
			 * @param curX    Curseur X courant (en pixels écran).
			 * @param curY    Ligne de base Y (en pixels écran).
			 * @param scale   Facteur d'échelle.
			 * @param outX0 Reçoit le bord gauche du quad (facultatif).
			 * @param outY0 Reçoit le bord haut du quad (facultatif).
			 * @param outX1 Reçoit le bord droit du quad (facultatif).
			 * @param outY1 Reçoit le bord bas du quad (facultatif).
			 * @param outAdvanceX  Avance à ajouter à curX (facultatif).
			 */
			static void GetScaledGlyphQuad(const NkFontGlyph *glyph, nkft_float32 curX, nkft_float32 curY,
										   nkft_float32 scale, nkft_float32 *outX0, nkft_float32 *outY0,
										   nkft_float32 *outX1, nkft_float32 *outY1, nkft_float32 *outAdvanceX) {
				if (!glyph)
					return;
				if (outX0)
					*outX0 = curX + glyph->x0 * scale;
				if (outY0)
					*outY0 = curY + glyph->y0 * scale;
				if (outX1)
					*outX1 = curX + glyph->x1 * scale;
				if (outY1)
					*outY1 = curY + glyph->y1 * scale;
				if (outAdvanceX)
					*outAdvanceX = glyph->advanceX * scale;
			}
	};

} // namespace nkentseu

#endif // NK_NKFONT_CORE_NKFONTSIZECACHE_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
// Tous droits réservés.
// ============================================================
