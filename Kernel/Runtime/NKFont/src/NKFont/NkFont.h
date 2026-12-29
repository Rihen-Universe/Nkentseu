// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFont.h
// =============================================================================
// Description :
//   API publique NKFont V2.1
//
// Nouveautés V2.1 :
//   - sdfMode / sdfSpread : mode SDF pour rendu net à toute taille
//   - Support WOFF / OTF-CFF via NkFontParser
//   - kNkFontFragSDF : shader GLSL pour rendu SDF
//   - GetGlyphOutlinePoints : extraction des contours vectoriels pour mesh 3D
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @defgroup NKFont NKFont
 * @brief Polices de caractères : lire un TTF, OTF ou WOFF, rasteriser ses glyphes dans un atlas (alpha ou SDF),
 *        mesurer un texte, extruder des glyphes en 3D.
 */

/**
 * @file NkFont.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'atlas de polices (NkFontAtlas), la police à une taille (NkFont), leur configuration, l'UTF-8 et les
 *        shaders de rendu.
 * @ingroup NKFont
 */

#pragma once

#ifndef NK_NKFONT_NKFONT_H
#define NK_NKFONT_NKFONT_H

#include "Core/NkFontTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKFont/Core/NkFontParser.h"

namespace nkentseu {

	struct NkFontAtlas;
	struct NkFont;
	struct NkFontConfig;
	struct NkFontGlyph;

	// ============================================================
	// NkFontGlyph
	// ============================================================

	/**
	 * @struct NkFontGlyph
	 * @brief Un glyphe rasterisé dans l'atlas : son avance, son rectangle à l'écran et ses coordonnées de texture.
	 * @note Rempli par NkFontAtlas::Build. Le rectangle est en pixels écran, relatif au curseur posé sur la ligne de
	 *       base, y vers le bas (y0 est négatif pour une lettre qui monte au-dessus de la ligne).
	 * @ingroup NKFont
	 */
	struct NkFontGlyph {
			/** @brief Le caractère Unicode. */
			NkFontCodepoint codepoint = 0;
			/** @brief De combien avancer le curseur après ce glyphe, en pixels. */
			nkft_float32 advanceX = 0.f;
			/** @brief Position quad (pixels écran, relative au curseur) : coin haut gauche (x0, y0), bas droit (x1,
			 * y1). */
			nkft_float32 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
			/** @brief UV dans l'atlas [0..1], des mêmes coins. */
			nkft_float32 u0 = 0, v0 = 0, u1 = 0, v1 = 0;
			/** @brief false pour un glyphe sans pixel (espace) : rien à dessiner, seulement l'avance. */
			bool visible = true;
	};

	// ============================================================
	// NkFontConfig
	// ============================================================

	/**
	 * @struct NkFontConfig
	 * @brief Comment rasteriser une police dans l'atlas : taille, suréchantillonnage, plages de caractères, netteté.
	 * @note Les valeurs par défaut donnent l'atlas d'avant chaque option, à l'identique. L'histoire et l'effet mesuré
	 *       de subpixelH, contourPx, coverageGamma, sharp, verticalSnapping, stemSnapping et coverageContrast :
	 *       Docs/reference/fr/NKFont/NkFontConfig.md
	 * @ingroup NKFont
	 */
	struct NkFontConfig {
			/** @brief Les octets de la police ; posé par NkFontAtlas::AddFontFrom*, qui remplace ce que tu y mets. */
			const nkft_uint8 *fontData = nullptr;
			/** @brief Leur taille en octets ; posée par l'atlas. */
			nkft_size fontDataSize = 0u;
			/** @brief Posé à true par l'atlas, qui possède alors les octets (Clear les libère). */
			bool fontDataOwned = false;
			/** @brief Indice de la face dans une collection TTC, 0 sinon. */
			nkft_int32 fontIndex = 0;
			/** @brief Hauteur de l'ascendant au descendant, en pixels ; remplacée par le sizePixels de AddFontFrom*. */
			nkft_float32 sizePixels = 13.f;
			/** @brief Texels par pixel à l'horizontale (moins de 1 devient 2). */
			nkft_int32 oversampleH = 2;
			/** @brief Texels par pixel à la verticale (moins de 1 devient 1). */
			nkft_int32 oversampleV = 1;
			/** @brief Arrondit chaque avance au pixel entier. */
			bool pixelSnapH = false;
			/** @brief Décalage ajouté au rectangle de chaque glyphe, en pixels. */
			math::NkVec2f glyphOffset = {0.f, 0.f};
			/** @brief Avance minimale d'un glyphe, en pixels. */
			nkft_float32 glyphMinAdvanceX = 0.f;
			/** @brief Avance maximale d'un glyphe, en pixels. */
			nkft_float32 glyphMaxAdvanceX = 1e9f;
			/** @brief Espace ajouté à chaque avance, en pixels. */
			nkft_float32 glyphExtraSpacing = 0.f;
			/**
			 * @brief Les plages de caractères à rasteriser : des paires (premier, dernier) terminées par 0.
			 * @note nullptr : NkFontAtlas::GetGlyphRangesDefault (U+0020 à U+00FF). Le tableau doit vivre jusqu'au
			 * Build.
			 */
			const nkft_uint32 *glyphRanges = nullptr;
			/** @brief Le glyphe montré pour un caractère absent ('?' par défaut, qui sert aussi de second repli). */
			NkFontCodepoint glyphFallback = 0x003Fu;
			/**
			 * @brief Ajoute les glyphes de cette police à la police non fusionnée qui la précède dans l'atlas.
			 * @note AddFontFrom* rend alors cette police de base. Un caractère déjà présent garde le glyphe de la base.
			 */
			bool mergeMode = false;
			/** @brief Multiplie la couverture de chaque texel (1 : sans effet). */
			nkft_float32 rasterizerMultiply = 1.f;
			/** @brief Un nom libre ; NKFont ne le lit pas. */
			char name[40] = {};
			/**
			 * @brief Position sous le pixel : rasterise à oversampleH fois la résolution puis filtre sur un pixel
			 * écran.
			 * @note Exige oversampleH >= 2. Faux (défaut) : l'atlas d'avant. Détail : NkFontConfig.md.
			 */
			bool subpixelH = false;
			/**
			 * @brief Contour par distance : > 0, chaque glyphe est dilaté de contourPx pixels écran (son cadre aussi).
			 * @note 0 (défaut) : le glyphe lui-même. Détail : NkFontConfig.md.
			 */
			nkft_float32 contourPx = 0.f;
			/**
			 * @brief Courbe de couverture : chaque texel a devient 255 (a / 255)^(1 / coverageGamma) ; > 1 épaissit le
			 * bord.
			 * @note 1 (défaut) : l'atlas d'avant. Détail : NkFontConfig.md.
			 */
			nkft_float32 coverageGamma = 1.f;
			/**
			 * @brief Texte net : un texel par pixel, que NkFontDetector::ApplyOptimalConfig ne remplace pas.
			 * @note Sans effet avec subpixelH. Faux (défaut) : l'atlas d'avant. Détail : NkFontConfig.md.
			 */
			bool sharp = false;
			/**
			 * @brief Calage vertical : ligne de base, hauteur d'x, capitales, montantes et descendantes tombent sur des
			 *        rangées entières de texels.
			 * @note Sans effet avec contourPx ou en SDF. Les avances ne changent pas. Détail : NkFontConfig.md.
			 */
			bool verticalSnapping = false;
			/**
			 * @brief Hampes sur la grille : les fûts verticaux tombent sur des colonnes entières, d'une largeur
			 * entière.
			 * @note Seulement à un texel par pixel (oversampleH = 1, sans subpixelH), sans contour ni SDF ; les avances
			 *       deviennent entières. Détail : NkFontConfig.md.
			 */
			bool stemSnapping = false;
			/**
			 * @brief Contraste de couverture k dans [0, 1] : chaque texel c devient (1 - k) c + k c^2 (3 - 2 c).
			 * @note 0 (défaut) : aucun. Détail : NkFontConfig.md.
			 */
			nkft_float32 coverageContrast = 0.f;
	};

	// ============================================================
	// NkFontAtlasCustomRect
	// ============================================================

	/**
	 * @struct NkFontAtlasCustomRect
	 * @brief Un rectangle réservé dans la texture de l'atlas pour tes propres pixels (icônes, curseurs).
	 * @note Demandé par NkFontAtlas::AddCustomRect ; sa place (x, y, UV) est connue après Build.
	 * @ingroup NKFont
	 */
	struct NkFontAtlasCustomRect {
			/** @brief Taille demandée (width, height) et place dans la texture (x, y), en texels. */
			nkft_uint16 width = 0, height = 0, x = 0, y = 0;
			/** @brief Coordonnées de texture [0..1] des coins. */
			nkft_float32 u0 = 0, v0 = 0, u1 = 0, v1 = 0;
			/** @brief true quand Build lui a trouvé une place. */
			bool isPacked = false;
	};

	// ============================================================
	// NkFontAtlas
	// ============================================================
	//
	// DOCTRINE — NkFontAtlas / NkFont n'implementent PAS NKIResource (NKStream/NKIResource.h) : le texte
	// (decision du 29/05/2026) est dans Docs/reference/fr/NKFont/NkFontAtlas.md, « Pourquoi l'atlas n'est
	// pas une NKIResource ».
	//
	// ============================================================

	/**
	 * @brief Nombre de polices (configurations) que tient un atlas.
	 * @ingroup NKFont
	 */
	static constexpr nkft_uint32 NK_FONT_ATLAS_MAX_FONTS = 16u;
	/**
	 * @brief Nombre de rectangles réservés que tient un atlas.
	 * @ingroup NKFont
	 */
	static constexpr nkft_uint32 NK_FONT_ATLAS_MAX_CUSTOM_RECTS = 64u;

	/**
	 * @struct NkFontAtlas
	 * @brief Une texture qui réunit les glyphes de plusieurs polices et tailles : on ajoute les polices, puis Build
	 *        rasterise tout.
	 * @note Copie interdite. NkFontAtlas n'est pas une NKIResource (plusieurs polices par texture) :
	 *       Docs/reference/fr/NKFont/NkFontAtlas.md
	 * @ingroup NKFont
	 */
	struct NkFontAtlas {
			// ── Texture GPU ───────────────────────────────────────────────────────
			/** @brief Poignée libre pour le moteur de rendu (sa texture) ; NKFont ne la lit ni ne l'écrit. */
			void *texID = nullptr;
			/** @brief Taille de la texture en texels, après Build. */
			nkft_int32 texWidth = 0, texHeight = 0;
			/** @brief Les texels, un octet de couverture (ou de distance en SDF) chacun ; possédés par l'atlas. */
			nkft_uint8 *texPixels = nullptr;
			/** @brief true après un Build réussi ; tout ajout le remet à false. */
			bool texReady = false;

			// ── Paramètres ────────────────────────────────────────────────────────
			/** @brief Largeur voulue de la texture ; 0 : une puissance de 2, de 512 à 4096, selon la place des glyphes.
			 */
			nkft_int32 texDesiredWidth = 0;
			/** @brief Padding recommandé ≥ 2 pour éviter le bleeding (texels entre deux glyphes). */
			nkft_int32 texGlyphPadding = 2;
			/**
			 * @brief Vrai : la texture n'a que la hauteur des rangées utilisées (au lieu d'un carré). Les glyphes
			 *        sont les mêmes, seule la place inutilisée disparaît.
			 * @note Faux (défaut) : le carré d'avant, à l'identique. Pourquoi (09/12/2026) : NkFontAtlas.md.
			 */
			bool texAdjustedHeight = false;

			// ── Mode SDF ──────────────────────────────────────────────────────────
			/** @brief Vrai : la texture porte une distance signée au contour (shader kNkFontFragSDF) au lieu d'une
			 * couverture. */
			bool sdfMode = false;
			/** @brief Rayon SDF en pixels (4-8 typique). */
			nkft_int32 sdfSpread = 6;

			// ── Fontes ────────────────────────────────────────────────────────────
			/** @brief La police de chaque configuration ; une police fusionnée (mergeMode) répète le pointeur de sa
			 * base. */
			NkFont *fonts[NK_FONT_ATLAS_MAX_FONTS] = {};
			/** @brief La configuration de chaque police ajoutée. */
			NkFontConfig configs[NK_FONT_ATLAS_MAX_FONTS];
			/** @brief Les octets de chaque police, possédés par l'atlas et libérés par Clear. */
			nkft_uint8 *fontDataBufs[NK_FONT_ATLAS_MAX_FONTS] = {};
			/** @brief Nombre de configurations ajoutées. */
			nkft_uint32 fontCount = 0u;

			// ── Rects custom ─────────────────────────────────────────────────────
			/** @brief Les rectangles réservés. */
			NkFontAtlasCustomRect customRects[NK_FONT_ATLAS_MAX_CUSTOM_RECTS];
			/** @brief Nombre de rectangles réservés. */
			nkft_uint32 customRectCount = 0u;

			/**
			 * @brief Un atlas vide ; les configurations gardent leurs valeurs par défaut.
			 */
			NkFontAtlas();
			/**
			 * @brief Libère tout (Clear).
			 */
			~NkFontAtlas();
			/** @brief Copie interdite : l'atlas possède ses polices et sa texture. */
			NkFontAtlas(const NkFontAtlas &) = delete;
			/** @brief Copie interdite. */
			NkFontAtlas &operator=(const NkFontAtlas &) = delete;

			// ── API ──────────────────────────────────────────────────────────────

			/**
			 * @fn AddFontFromFile
			 * @brief Lit une police depuis un fichier (ou un asset Android et HarmonyOS, par NkFile) et l'ajoute.
			 * @param path Chemin du fichier TTF, OTF ou WOFF.
			 * @param sizePixels Hauteur de l'ascendant au descendant, en pixels.
			 * @param cfg Configuration, ou nullptr pour les valeurs par défaut.
			 * @return La police (prête après Build), nullptr si le fichier ne se lit pas ou si l'atlas est plein.
			 * @note Le fichier n'est pas analysé ici : une police illisible fait échouer Build. Atlas plein : les
			 * octets lus ne sont pas libérés (fuite, au 24/12/2026).
			 */
			NkFont *AddFontFromFile(const char *path, nkft_float32 sizePixels, const NkFontConfig *cfg = nullptr);
			/**
			 * @fn AddFontFromMemory
			 * @brief Ajoute une police depuis des octets en mémoire, que l'atlas copie.
			 * @param data Les octets ; tu les gardes, tu peux les libérer après l'appel.
			 * @param dataSize Leur taille.
			 * @param sizePixels Hauteur de l'ascendant au descendant, en pixels.
			 * @param cfg Configuration, ou nullptr.
			 * @return La police, nullptr si la copie échoue ou si l'atlas est plein.
			 * @note Atlas plein (16 polices) : la copie n'est pas libérée (fuite, au 24/12/2026).
			 */
			NkFont *AddFontFromMemory(const nkft_uint8 *data, nkft_size dataSize, nkft_float32 sizePixels,
									  const NkFontConfig *cfg = nullptr);
			/**
			 * @fn AddFontFromMemoryOwned
			 * @brief Ajoute une police dont l'atlas prend les octets (alloués par NkAlloc, libérés par Clear).
			 * @param data Les octets, alloués par memory::NkAlloc.
			 * @param dataSize Leur taille.
			 * @param sizePixels Hauteur de l'ascendant au descendant, en pixels.
			 * @param cfg Configuration, ou nullptr.
			 * @return La police ; avec cfg->mergeMode, la police de base qui reçoit ces glyphes ; nullptr si l'atlas a
			 *         déjà 16 polices.
			 * @note Quand l'atlas est plein, les octets restent à toi (ils ne sont pas libérés).
			 */
			NkFont *AddFontFromMemoryOwned(nkft_uint8 *data, nkft_size dataSize, nkft_float32 sizePixels,
										   const NkFontConfig *cfg = nullptr);

			/**
			 * @fn AddCustomRect
			 * @brief Réserve un rectangle dans la texture, placé par le prochain Build.
			 * @param w Largeur en texels.
			 * @param h Hauteur en texels.
			 * @return Son indice (pour GetCustomRect), -1 si les 64 places sont prises.
			 */
			nkft_int32 AddCustomRect(nkft_uint16 w, nkft_uint16 h);
			/**
			 * @fn GetCustomRect
			 * @brief Un rectangle réservé.
			 * @param idx L'indice rendu par AddCustomRect.
			 * @return Le rectangle, nullptr si l'indice est hors des rectangles réservés.
			 */
			const NkFontAtlasCustomRect *GetCustomRect(nkft_int32 idx) const;

			/**
			 * @fn GetGlyphRangesDefault
			 * @brief Latin de base et Latin-1 : U+0020 à U+00FF.
			 * @return Les plages, terminées par 0 (tableau statique).
			 */
			static const nkft_uint32 *GetGlyphRangesDefault();
			/**
			 * @fn GetGlyphRangesLatinExtA
			 * @brief Latin étendu A et B : U+0100 à U+024F (sans le Latin de base).
			 * @return Les plages, terminées par 0.
			 */
			static const nkft_uint32 *GetGlyphRangesLatinExtA();
			/**
			 * @fn GetGlyphRangesCyrillic
			 * @brief Latin de base et Cyrillique (U+0400 à U+052F, U+2DE0 à U+2DFF, U+A640 à U+A69F).
			 * @return Les plages, terminées par 0.
			 */
			static const nkft_uint32 *GetGlyphRangesCyrillic();
			/**
			 * @fn GetGlyphRangesGreek
			 * @brief Latin de base et Grec (U+0370 à U+03FF).
			 * @return Les plages, terminées par 0.
			 */
			static const nkft_uint32 *GetGlyphRangesGreek();
			/**
			 * @fn GetGlyphRangesChineseFull
			 * @brief Latin de base, ponctuation, kana, pleine chasse et idéogrammes unifiés (U+4E00 à U+9FAF).
			 * @return Les plages, terminées par 0.
			 * @note Environ 21 000 caractères : une NkFont n'en garde que 4096 (AddGlyph ignore les suivants).
			 */
			static const nkft_uint32 *GetGlyphRangesChineseFull();

			/**
			 * @fn Build
			 * @brief Lit chaque police, rasterise ses glyphes et les range dans une texture.
			 * @return false si l'atlas n'a aucune police, si une police ne se lit pas ou si les glyphes ne tiennent
			 * pas.
			 * @note Prend NkFontLock. Les NkFont gardent un pointeur vers les faces lues ici, rangées dans un tableau
			 *       statique commun à tous les atlas : le Build d'un autre atlas les remplace (au 24/12/2026).
			 */
			bool Build();

			/**
			 * @fn GetTexDataAsAlpha8
			 * @brief La texture, un octet par texel.
			 * @param op Reçoit l'adresse des texels (possédés par l'atlas) ; nullptr si l'atlas n'est pas prêt.
			 * @param ow Reçoit la largeur (facultatif).
			 * @param oh Reçoit la hauteur (facultatif).
			 * @param ob Reçoit les octets par texel, 1 (facultatif).
			 */
			void GetTexDataAsAlpha8(nkft_uint8 **op, nkft_int32 *ow, nkft_int32 *oh, nkft_int32 *ob = nullptr);
			/**
			 * @fn GetTexDataAsRGBA32
			 * @brief La texture en RGBA, blanc (255, 255, 255) et la couverture dans l'alpha.
			 * @param op Reçoit l'adresse des texels, dans une copie que l'atlas garde et libère.
			 * @param ow Reçoit la largeur (facultatif).
			 * @param oh Reçoit la hauteur (facultatif).
			 * @param ob Reçoit les octets par texel, 4 (facultatif).
			 * @note Sans texture, seul op est écrit (nullptr) : ow et oh gardent leur valeur.
			 */
			void GetTexDataAsRGBA32(nkft_uint8 **op, nkft_int32 *ow, nkft_int32 *oh, nkft_int32 *ob = nullptr);

			/**
			 * @fn ClearTexData
			 * @brief Libère les texels (alpha et RGBA) une fois la texture envoyée à la carte ; garde les polices.
			 * @note L'atlas n'est plus prêt (texReady = false), mais les glyphes et leurs UV restent valables.
			 */
			void ClearTexData();
			/**
			 * @fn Clear
			 * @brief Retire tout : texture, polices (chaque NkFont détruite une seule fois), octets, rectangles
			 * réservés.
			 */
			void Clear();

			/**
			 * @fn IsBuilt
			 * @brief Dit si le dernier Build a réussi et si rien n'a été ajouté depuis.
			 * @return texReady.
			 */
			bool IsBuilt() const {
				return texReady;
			}

		private:
			// La copie RGBA de GetTexDataAsRGBA32, libérée par ClearTexData.
			nkft_uint8 *mTexPixelsRGBA = nullptr;
	};

	// ============================================================
	// NkFont
	// ============================================================

	/**
	 * @brief Nombre de glyphes que tient une NkFont.
	 * @ingroup NKFont
	 */
	static constexpr nkft_uint32 NK_FONT_MAX_GLYPHS = 4096u;
	/**
	 * @brief Taille de la table d'accès direct (les caractères sous U+0100).
	 * @ingroup NKFont
	 */
	static constexpr nkft_uint32 NK_FONT_INDEX_SIZE = 256u;

	/**
	 * @struct NkFontOutlineVertex
	 * @brief Sommet de contour vectoriel d'un glyphe.
	 * @ingroup NKFont
	 */
	struct NkFontOutlineVertex {
			/** @brief Position du sommet (en pixels écran, échelle appliquée, y vers le bas). */
			nkft_float32 x, y;
			/** @brief true si ce sommet termine un contour fermé. */
			nkft_bool isEndOfContour;
	};

	// ============================================================
	// NkFontGlyph3DVertex — Vertex pour mesh 3D extrudé
	// ============================================================

	/**
	 * @struct NkFontGlyph3DVertex
	 * @brief Un sommet d'un glyphe extrudé en 3D.
	 * @ingroup NKFont
	 */
	struct NkFontGlyph3DVertex {
			/** @brief Position 3D monde (la matrice monde appliquée). */
			math::NkVec3f position;
			/** @brief Normale unitaire. */
			math::NkVec3f normal;
			/** @brief UV dans l'atlas (pour shader texturé). */
			math::NkVec2f uv;
			/** @brief Couleur vertex (RGBA). */
			math::NkVec4f color;
			/** @brief Le glyphe : son caractère Unicode. */
			nkft_uint32 glyphIndex;
			/** @brief La face : 0 = avant, 1 = arrière, 2 = latérale. */
			nkft_uint32 faceType;
	};

	// ============================================================
	// NkFontGlyphMesh3D — Mesh complet pour un glyphe extrudé
	// ============================================================

	/**
	 * @struct NkFontGlyphMesh3D
	 * @brief Le maillage d'un glyphe (ou d'un texte) extrudé : des triangles, trois sommets chacun.
	 * @ingroup NKFont
	 */
	struct NkFontGlyphMesh3D {
			/** @brief Les sommets, trois par triangle. */
			NkVector<NkFontGlyph3DVertex> vertices;
			/** @brief Prévu pour un tampon d'indices ; jamais rempli (au 24/12/2026). */
			NkVector<nkft_uint16> indices;
			/** @brief Advance pour positionnement suivant (l'avance fois l'échelle). */
			nkft_float32 advanceX;
			/** @brief Métriques verticales de la police, en pixels (sans l'échelle). */
			nkft_float32 ascent, descent;
	};

	// ============================================================
	// Callback pour extraction vertex-par-vertex
	// ============================================================

	/**
	 * @typedef NkFont3DVertexCallback
	 * @brief Reçoit des sommets d'un glyphe extrudé, au fil de leur production.
	 * @note Paramètres : les sommets, leur nombre (3 pour un triangle, 6 pour deux), la donnée de l'appelant.
	 * @ingroup NKFont
	 */
	using NkFont3DVertexCallback = void (*)(const NkFontGlyph3DVertex *vertex, usize vertexCount, void *userData);

	/**
	 * @struct NkFont
	 * @brief Une police à une taille, dans un atlas : ses glyphes, ses mesures, la mesure d'un texte, l'extrusion 3D.
	 * @note Créée et possédée par un NkFontAtlas (AddFontFrom*), remplie par son Build.
	 * @ingroup NKFont
	 */
	struct NkFont {
			/** @brief L'atlas qui possède cette police. */
			NkFontAtlas *containerAtlas = nullptr;
			/** @brief Sa configuration (celle de la police de base pour une police fusionnée). */
			NkFontConfig config;
			/**
			 * @brief Mesures en pixels : la taille demandée, l'ascendant, le descendant (négatif), l'avance d'une
			 *        ligne (interligne compris), et le facteur unités de dessin vers pixels.
			 */
			nkft_float32 fontSize = 0, ascent = 0, descent = 0, lineAdvance = 0, scale = 1;
			/** @brief Les glyphes, dans l'ordre de leur rasterisation. */
			NkFontGlyph glyphs[NK_FONT_MAX_GLYPHS];
			/** @brief Nombre de glyphes. */
			nkft_uint32 glyphCount = 0u;
			/** @brief Accès direct pour les caractères sous U+0100 : l'indice dans glyphs, 0xFFFF si absent. */
			nkft_uint16 indexLookup[NK_FONT_INDEX_SIZE];
			/** @brief Le glyphe de repli (glyphFallback, sinon '?'), nullptr si aucun. */
			const NkFontGlyph *fallbackGlyph = nullptr;
			/** @brief L'avance d'un caractère sans glyphe. */
			nkft_float32 fallbackAdvanceX = 0;

			// ── Stockage interne pour le parser (utilisé par GetGlyphOutlinePoints) ─────
			/**
			 * @brief La face lue par Build, pour les contours.
			 * @note Pointe dans un tableau statique de NkFontAtlas::Build, commun à tous les atlas : le Build d'un
			 * autre atlas la remplace (au 24/12/2026).
			 */
			struct nkfont::NkFontFaceInfo *m_FaceInfo = nullptr;

			/**
			 * @brief Une police vide : aucun glyphe, table d'accès direct à 0xFFFF.
			 */
			NkFont();
			/**
			 * @brief Rien à libérer : l'atlas possède les octets et la face.
			 */
			~NkFont() = default;

			/**
			 * @fn FindGlyph
			 * @brief Le glyphe d'un caractère, ou un glyphe de repli.
			 * @param c Le caractère Unicode.
			 * @return Le glyphe ; sinon fallbackGlyph ; sinon celui de '?' ; nullptr si rien de tout cela.
			 */
			const NkFontGlyph *FindGlyph(NkFontCodepoint c) const;
			/**
			 * @fn FindGlyphNoFallback
			 * @brief Le glyphe d'un caractère, sans repli.
			 * @param c Le caractère Unicode.
			 * @return Le glyphe, nullptr si la police ne l'a pas.
			 */
			const NkFontGlyph *FindGlyphNoFallback(NkFontCodepoint c) const;

			/**
			 * @fn GetCharAdvance
			 * @brief L'avance d'un caractère (celle du repli s'il manque).
			 * @param c Le caractère Unicode.
			 * @return L'avance en pixels.
			 */
			nkft_float32 GetCharAdvance(NkFontCodepoint c) const {
				const NkFontGlyph *g = FindGlyph(c);
				return g ? g->advanceX : fallbackAdvanceX;
			}

			/**
			 * @fn CalcTextSizeX
			 * @brief La largeur d'un texte UTF-8 sur une ligne : la somme des avances.
			 * @param text Le texte.
			 * @param textEnd La fin (exclue), ou nullptr pour un texte terminé par zéro.
			 * @return La largeur en pixels.
			 * @note Ni crénage ni retour à la ligne : '\n' compte comme un caractère (le repli s'il n'a pas de glyphe).
			 * @note Exemple compilé : Docs/exemples/Runtime/NKFont/premier_atlas.cpp
			 */
			nkft_float32 CalcTextSizeX(const char *text, const char *textEnd = nullptr) const;
			/**
			 * @fn DecodeUTF8
			 * @brief Décode un caractère UTF-8 et avance le curseur (NkFontDecodeUTF8).
			 * @param text Le curseur, avancé après le caractère.
			 * @param textEnd La fin, ou nullptr.
			 * @return Le caractère ; 0 en fin de texte ; U+FFFD sur une suite d'octets fausse.
			 */
			static NkFontCodepoint DecodeUTF8(const char **text, const char *textEnd);

			/**
			 * @fn GetGlyphOutlinePoints
			 * @brief Récupère les contours vectoriels d'un glyphe.
			 *
			 * Les contours sont aplatis en segments de droite (tolérance 0.35 pixel)
			 * et peuvent être utilisés pour générer des maillages 3D extrudés.
			 *
			 * @param cp           Codepoint Unicode.
			 * @param outVertices  Vecteur de sommets (positions + marqueur de fin de contour), vidé d'abord.
			 * @return true si le glyphe existe et ses contours ont été extraits ; false avant Build, pour un caractère
			 *         absent de la police ou un glyphe sans contour.
			 * @note Positions en pixels à l'échelle de la police, origine sur le curseur et la ligne de base, y vers le
			 * bas.
			 */
			bool GetGlyphOutlinePoints(NkFontCodepoint cp, NkVector<NkFontOutlineVertex> &outVertices) const;

		public:
			/**
			 * @fn BuildLookupTable
			 * @brief Reconstruit indexLookup depuis glyphs (appelée par Build).
			 */
			void BuildLookupTable();
			/**
			 * @fn AddGlyph
			 * @brief Ajoute un glyphe et le range dans l'index trié.
			 * @param g Le glyphe.
			 * @note Ignoré si la police est pleine ou si le caractère a déjà un glyphe (le premier est gardé).
			 */
			void AddGlyph(const NkFontGlyph &g);
			/**
			 * @fn AddGlyphSorted
			 * @brief Insère le glyphe à venir (indice glyphCount) dans l'index trié par caractère.
			 * @param g Le glyphe.
			 * @note Appelée par AddGlyph, avant qu'elle n'incrémente glyphCount.
			 */
			void AddGlyphSorted(const NkFontGlyph &g);
			/**
			 * @fn FindGlyphIndex
			 * @brief L'indice du glyphe d'un caractère dans glyphs.
			 * @param c Le caractère Unicode.
			 * @return L'indice, -1 si absent.
			 * @note Sous U+0100, indexLookup (rempli par BuildLookupTable) ; au-delà, recherche dichotomique.
			 */
			nkft_int32 FindGlyphIndex(NkFontCodepoint c) const;
			/** @brief Les caractères, triés, des sortedCount premiers glyphes. */
			NkFontCodepoint glyphSortedCodepoints[NK_FONT_MAX_GLYPHS];
			/** @brief Pour chacun, son indice dans glyphs. */
			nkft_uint16 glyphSortedIndices[NK_FONT_MAX_GLYPHS];
			/** @brief Nombre d'entrées de l'index trié. */
			nkft_uint32 sortedCount = 0u;
			friend struct NkFontAtlas;

		public:
			// --- MÉTHODES 3D EXTRUSION ---

			/**
			 * @fn GenerateGlyphMesh3D
			 * @brief Génère le mesh 3D complet pour un glyphe.
			 * @param cp           Codepoint Unicode.
			 * @param scale        Échelle de transformation (pixels → monde).
			 * @param extrusionDepth Profondeur d'extrusion en unités monde.
			 * @param worldMatrix  Matrice monde pour positionner le glyphe.
			 * @param color        Couleur RGBA appliquée à tous les vertices.
			 * @return NkFontGlyphMesh3D contenant les vertices générés.
			 * @note Faces avant, arrière et latérales. Sans contour lisible, un simple pavé sur le rectangle du glyphe
			 * ; ce repli lit au-delà de ses tableaux de sommets (au 24/12/2026).
			 */
			NkFontGlyphMesh3D GenerateGlyphMesh3D(NkFontCodepoint cp, nkft_float32 scale, nkft_float32 extrusionDepth,
												  const math::NkMat4f &worldMatrix, const math::NkVec4f &color) const;

			/**
			 * @fn GenerateTextMesh3D
			 * @brief Génère le mesh 3D pour une chaîne de texte complète.
			 * @param text         Texte UTF-8 à extruder.
			 * @param scale        Échelle de transformation.
			 * @param extrusionDepth Profondeur d'extrusion.
			 * @param worldMatrix  Matrice monde de base (sera translatée par caractère).
			 * @param color        Couleur RGBA.
			 * @return NkFontGlyphMesh3D contenant tous les vertices concaténés.
			 * @note '\n' ramène x à 0 sans descendre d'une ligne : les lignes se superposent (au 24/12/2026).
			 */
			NkFontGlyphMesh3D GenerateTextMesh3D(const char *text, nkft_float32 scale, nkft_float32 extrusionDepth,
												 const math::NkMat4f &worldMatrix, const math::NkVec4f &color) const;

			/**
			 * @fn ForEachGlyph3DVertex
			 * @brief Version callback : appelle une fonction pour chaque vertex généré.
			 *        Idéal pour streaming vers GPU sans allocation intermédiaire.
			 * @param cp           Codepoint Unicode.
			 * @param scale        Échelle de transformation.
			 * @param extrusionDepth Profondeur d'extrusion.
			 * @param worldMatrix  Matrice monde.
			 * @param color        Couleur RGBA.
			 * @param callback     Fonction appelée par lot de sommets (un triangle, ou deux).
			 * @param userData     Donnée utilisateur passée au callback.
			 */
			void ForEachGlyph3DVertex(NkFontCodepoint cp, nkft_float32 scale, nkft_float32 extrusionDepth,
									  const math::NkMat4f &worldMatrix, const math::NkVec4f &color,
									  NkFont3DVertexCallback callback, void *userData) const;

			/**
			 * @fn ForEachText3DVertex
			 * @brief Version callback pour texte complet.
			 * @param text Texte UTF-8 à extruder.
			 * @param scale Échelle de transformation (pixels vers monde).
			 * @param extrusionDepth Profondeur d'extrusion.
			 * @param worldMatrix Matrice monde de base (translatée par caractère).
			 * @param color Couleur RGBA.
			 * @param callback Fonction appelée par lot de sommets.
			 * @param userData Donnée utilisateur passée au callback.
			 * @note '\n' ramène x à 0 sans descendre d'une ligne, comme GenerateTextMesh3D.
			 */
			void ForEachText3DVertex(const char *text, nkft_float32 scale, nkft_float32 extrusionDepth,
									 const math::NkMat4f &worldMatrix, const math::NkVec4f &color,
									 NkFont3DVertexCallback callback, void *userData) const;
	};

	// ============================================================
	// UTF-8
	// ============================================================

	/**
	 * @fn NkFontDecodeUTF8
	 * @brief Décode un caractère UTF-8 et avance le curseur.
	 * @param str Le curseur, avancé après le caractère (ou arrêté sur l'octet fautif).
	 * @param end La fin (exclue), ou nullptr pour un texte terminé par zéro.
	 * @return Le caractère ; 0 en fin de texte ; U+FFFD sur une suite tronquée ou invalide, une forme trop longue,
	 *         un demi-codet ou une valeur au-delà de U+10FFFF.
	 * @ingroup NKFont
	 */
	NkFontCodepoint NkFontDecodeUTF8(const char **str, const char *end);
	/**
	 * @fn NkFontEncodeUTF8
	 * @brief Encode un caractère en UTF-8.
	 * @param c Le caractère Unicode.
	 * @param out Le tampon de sortie (pas de zéro final ajouté).
	 * @param outSize Sa taille en octets.
	 * @return Le nombre d'octets écrits (1 à 4) ; 0 si la place manque ou si c dépasse U+10FFFF.
	 * @ingroup NKFont
	 */
	nkft_int32 NkFontEncodeUTF8(NkFontCodepoint c, char *out, nkft_int32 outSize);

	// ============================================================
	// Shaders GLSL prédéfinis
	// ============================================================

	/**
	 * @brief Fragment shader pour rendu normal (atlas alpha 8 bits ou RGBA).
	 * Utilisez le canal .a pour RGBA32.
	 * @ingroup NKFont
	 */
	static constexpr const char *kNkFontFragNormal = R"GLSL(
#version 460 core
in vec2 vUV;
in vec4 vColor;
out vec4 fragColor;
layout(binding=0) uniform sampler2D uAtlas;
void main() {
    float alpha = texture(uAtlas, vUV).a;
    if (alpha < 0.01) discard;
    fragColor = vec4(vColor.rgb, vColor.a * alpha);
}
)GLSL";

	/**
	 * @brief Fragment shader SDF pour rendu net à toute taille.
	 *
	 * Utiliser avec un atlas généré en mode sdfMode=true.
	 * Le paramètre uSmoothing contrôle l'antialiasing (typ. 0.1 / fontSize).
	 * @ingroup NKFont
	 */
	static constexpr const char *kNkFontFragSDF = R"GLSL(
#version 460 core
in vec2 vUV;
in vec4 vColor;
out vec4 fragColor;

layout(binding=0) uniform sampler2D uAtlas;
layout(binding=1) uniform float uSmoothing; // typ. 0.1/fontSize

void main() {
    float dist = texture(uAtlas, vUV).r;
    float alpha = smoothstep(0.5 - uSmoothing, 0.5 + uSmoothing, dist);
    if (alpha < 0.01) discard;
    fragColor = vec4(vColor.rgb, alpha * vColor.a);
}
)GLSL";

} // namespace nkentseu

#endif // NK_NKFONT_NKFONT_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
// Tous droits réservés.
// ============================================================
