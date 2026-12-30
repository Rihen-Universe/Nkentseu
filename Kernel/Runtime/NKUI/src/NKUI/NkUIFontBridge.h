/**
 * @file NkUIFontBridge.h
 * @brief Pont entre les polices de NKUI et NKFont : remplit un atlas et une NkUIFont depuis un fichier, un tampon,
 *        ou des fonctions fournies par l'application.
 * @ingroup NKUI
 * @note Les deux chemins et un exemple : Docs/site/fr/nkentseu/manuel/runtime/nkui-polices.md (l'ancien
 *       commentaire, périmé, est gardé dans Docs/exemples/Runtime/NKUI/a_compiler/NkUIFontBridge.md).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIFONTBRIDGE_H__
#define __NKENTSEU_NKUI_NKUIFONTBRIDGE_H__

#include "NKUI/NkUIFont.h"			  // NkUIFontAtlas, NkUIGlyph, NkUIFontMetrics
#include "NKFont/Core/NkFontParser.h" // NKFont backend

namespace nkentseu {
	namespace nkui {

		// ─────────────────────────────────────────────────────────────────────────────
		// Callbacks : interface pour un système de police tiers
		// ─────────────────────────────────────────────────────────────────────────────

		/**
		 * @typedef NkUIFontLoadFn
		 * @brief Fonction de rappel qui charge une police.
		 * @param path     Chemin vers le fichier TTF/OTF (peut être nullptr si data fournie).
		 * @param data     Buffer mémoire de la police (nullptr si path fourni).
		 * @param dataSize Taille du buffer (0 si path fourni).
		 * @param sizePx   Taille en pixels.
		 * @param userData Données utilisateur passées au loader.
		 * @param outHandle [out] Handle opaque vers la police chargée.
		 * @return true si succès.
		 */
		using NkUIFontLoadFn = bool (*)(const char *path, const nkft_uint8 *data, nkft_size dataSize,
										nkft_float32 sizePx, void *userData, void **outHandle);

		/**
		 * @typedef NkUIFontGetGlyphFn
		 * @brief Fonction de rappel qui fournit un glyphe.
		 * @param handle   Handle retourné par LoadFont.
		 * @param cp       Codepoint Unicode.
		 * @param atlasPixels Buffer de l'atlas (Gray8, largeur atlasW).
		 * @param atlasW   Largeur de l'atlas.
		 * @param atlasX   Coordonnée X allouée dans l'atlas pour ce glyphe.
		 * @param atlasY   Coordonnée Y allouée dans l'atlas pour ce glyphe.
		 * @param userData Données utilisateur.
		 * @param outGlyph [out] Métriques du glyphe.
		 * @return true si le glyphe existe.
		 */
		using NkUIFontGetGlyphFn = bool (*)(void *handle, nkft_uint32 cp, nkft_uint8 *atlasPixels, nkft_int32 atlasW,
											nkft_int32 atlasX, nkft_int32 atlasY, nkft_int32 glyphW, nkft_int32 glyphH,
											void *userData, NkUIGlyph *outGlyph);

		/**
		 * @typedef NkUIFontGetMetricsFn
		 * @brief Fonction de rappel qui fournit les métriques de la police.
		 * @param handle   Handle retourné par LoadFont.
		 * @param userData Données utilisateur.
		 * @param outMetrics [out] Métriques de la police.
		 */
		using NkUIFontGetMetricsFn = void (*)(void *handle, void *userData, NkUIFontMetrics *outMetrics);

		/**
		 * @typedef NkUIFontGetBBoxFn
		 * @brief Fonction de rappel qui fournit la boîte englobante d'un glyphe (pour lui réserver sa place dans
		 * l'atlas).
		 * @param handle   Handle retourné par LoadFont.
		 * @param cp       Codepoint Unicode.
		 * @param userData Données utilisateur.
		 * @param outW     [out] Largeur du glyphe en pixels.
		 * @param outH     [out] Hauteur du glyphe en pixels.
		 * @return true si le glyphe existe.
		 */
		using NkUIFontGetBBoxFn = bool (*)(void *handle, nkft_uint32 cp, void *userData, nkft_int32 *outW,
										   nkft_int32 *outH);

		/**
		 * @typedef NkUIFontDestroyFn
		 * @brief Fonction de rappel qui libère la police chargée.
		 * @param handle   Handle à libérer.
		 * @param userData Données utilisateur.
		 */
		using NkUIFontDestroyFn = void (*)(void *handle, void *userData);

		// ─────────────────────────────────────────────────────────────────────────────
		// Descripteur complet d'un loader custom
		// ─────────────────────────────────────────────────────────────────────────────

		/**
		 * @struct NkUIFontLoaderDesc
		 * @brief Les cinq fonctions d'un chargeur de polices fourni par l'application, et le userData qui leur est
		 *        rendu.
		 */
		struct NkUIFontLoaderDesc {
				NkUIFontLoadFn LoadFont = nullptr;		   ///< Charge la police
				NkUIFontGetGlyphFn GetGlyph = nullptr;	   ///< Rastérise un glyphe dans l'atlas
				NkUIFontGetBBoxFn GetBBox = nullptr;	   ///< Donne la taille d'un glyphe
				NkUIFontGetMetricsFn GetMetrics = nullptr; ///< Retourne les métriques globales
				NkUIFontDestroyFn Destroy = nullptr;	   ///< Libère la police
				void *userData = nullptr;				   ///< Données utilisateur

				/**
				 * @fn IsValid
				 * @brief Dit si le descripteur est complet.
				 * @return Vrai si les cinq fonctions (LoadFont, GetGlyph, GetBBox, GetMetrics, Destroy) sont posées ;
				 *        userData peut rester nul.
				 */
				bool IsValid() const {
					return LoadFont && GetGlyph && GetBBox && GetMetrics && Destroy;
				}
		};

		// ─────────────────────────────────────────────────────────────────────────────
		// NkUIFontBridge : pont NKUIFont ↔ NKFont (ou backend custom)
		// ─────────────────────────────────────────────────────────────────────────────

		/**
		 * @struct NkUIFontBridge
		 * @brief Charge une police dans un NkUIFontAtlas, par NKFont ou par un chargeur de l'application.
		 *
		 * Ce bridge remplit automatiquement un NkUIFontAtlas à partir d'une police
		 * TTF/OTF, en utilisant NKFont comme backend par défaut.
		 *
		 * Il génère automatiquement le NkUIFont associé avec les bonnes métriques.
		 */
		struct NkUIFontBridge {
				// ── État ──────────────────────────────────────────────────────────────
				NkUIFontAtlas *atlas = nullptr; ///< atlas rempli par le pont
				NkUIFont *font = nullptr;	   ///< Police NkUI résultante
				void *fontHandle = nullptr;	   ///< Handle opaque (NKFont ou custom)
				bool useNKFont = true;		   ///< true = backend NKFont intégré
				NkUIFontLoaderDesc customDesc; ///< Loader custom (si useNKFont=false)

				// Backend NKFont interne
				nkfont::NkFontFaceInfo nkfontFace; ///< Face NKFont (si useNKFont=true)
				nkft_uint8 *nkfontData = nullptr;  ///< Données TTF allouées
				nkft_size nkfontSize = 0; ///< taille des données de police, en octets

				// ── Init avec NKFont (backend par défaut) ─────────────────────────────

				/**
				 * @fn InitFromFile
				 * @brief Prépare le pont avec NKFont, depuis un fichier.
				 * @param atlas     Atlas à remplir.
				 * @param fontOut   Police NkUI à configurer.
				 * @param path      Chemin vers le fichier TTF/OTF/WOFF.
				 * @param sizePx    Taille en pixels.
				 * @param ranges    Plages Unicode à rastériser (nullptr = ASCII+Latin-1).
				 * @return true si succès.
				 */
				bool InitFromFile(NkUIFontAtlas *atlas, NkUIFont *fontOut, const char *path, nkft_float32 sizePx,
								  const nkft_uint32 *ranges = nullptr);

				/**
				 * @fn InitFromMemory
				 * @brief Prépare le pont avec NKFont, depuis un tampon en mémoire.
				 * @param atlas Atlas à remplir (non nul).
				 * @param fontOut Police NkUI à configurer (non nulle).
				 * @param data Contenu du fichier de police ; il est COPIÉ dans un tampon du pont, l'appelant peut
				 *            libérer le sien au retour.
				 * @param dataSize Taille de data en octets (0 fait échouer).
				 * @param sizePx Taille de la police en pixels.
				 * @param ranges Plages de points de code par paires (début, fin) terminées par 0 ; nullptr prend
				 *              RangesDefault().
				 * @return Vrai si la face est lue et l'atlas construit ; faux si un argument est nul, si la copie ou la
				 *        lecture échoue.
				 */
				bool InitFromMemory(NkUIFontAtlas *atlas, NkUIFont *fontOut, const nkft_uint8 *data, nkft_size dataSize,
									nkft_float32 sizePx, const nkft_uint32 *ranges = nullptr);

				// ── Init avec un backend custom ────────────────────────────────────────

				/**
				 * @fn InitCustom
				 * @brief Prépare le pont avec un chargeur fourni par l'application.
				 * @param atlas     Atlas à remplir.
				 * @param fontOut   Police NkUI à configurer.
				 * @param path      Chemin (passé tel quel au loader).
				 * @param sizePx    Taille en pixels.
				 * @param desc      Descripteur du loader custom.
				 * @param ranges    Plages Unicode à rastériser.
				 * @return true si succès.
				 */
				bool InitCustom(NkUIFontAtlas *atlas, NkUIFont *fontOut, const char *path, nkft_float32 sizePx,
								const NkUIFontLoaderDesc &desc, const nkft_uint32 *ranges = nullptr);

				// ── Destruction ────────────────────────────────────────────────────────

				/**
				 * @fn Destroy
				 * @brief Libère la face NKFont et sa copie des données (ou appelle customDesc.Destroy pour un chargeur
				 *       maison), puis oublie l'atlas et la police.
				 */
				void Destroy();

				// ── Plages Unicode prédéfinies ─────────────────────────────────────────
				/**
				 * @fn RangesASCII
				 * @brief Plage ASCII imprimable (0x20 à 0x7E).
				 * @return Un tableau statique { 0x20, 0x7E, 0 }, à ne pas libérer.
				 */
				static const nkft_uint32 *RangesASCII();
				/**
				 * @fn RangesLatinExtended
				 * @brief Plages ASCII et Latin-1 imprimables (0x20 à 0x7E, 0xA0 à 0xFF).
				 * @return Un tableau statique { 0x20, 0x7E, 0xA0, 0xFF, 0 }, à ne pas libérer.
				 */
				static const nkft_uint32 *RangesLatinExtended();
				/**
				 * @fn RangesDefault
				 * @brief Plages prises quand ranges vaut nullptr : les mêmes que RangesLatinExtended().
				 * @return Le tableau statique de RangesLatinExtended(), à ne pas libérer.
				 */
				static const nkft_uint32 *RangesDefault(); ///< ASCII + Latin-1 supplement

			private:
				bool BuildAtlas(const nkft_uint32 *ranges, nkft_float32 sizePx);
				bool BuildAtlasCustom(const nkft_uint32 *ranges, nkft_float32 sizePx);
		};

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIFONTBRIDGE_H__
