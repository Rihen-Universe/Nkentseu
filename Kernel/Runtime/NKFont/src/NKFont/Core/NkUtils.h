// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkUtils.h
// =============================================================================
// Description :
//   Outils de forme vectorielle : un glyphe en segments (NkShape), sa
//   couverture, son champ de distance, une dilatation.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once

/**
 * @file NkUtils.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Outils de forme vectorielle : un glyphe en segments (NkShape), sa couverture, son champ de distance, une
 * dilatation.
 * @note Au 24/12/2026, aucun code de NKFont ne les appelle (NkFontAtlas.cpp inclut l'en-tête sans s'en servir), et
 *       NkShape garde ses segments dans un std::vector, contraire à la règle du projet : à passer en NkVector.
 * @ingroup NKFont
 */

#ifndef NK_NKFONT_UTILS_H
#define NK_NKFONT_UTILS_H

#include <vector>
#include <cmath>
#include <cstdint>

#include "NkFontTypes.h"
#include "NkFontParser.h"

namespace nkentseu {

	/**
	 * @struct NkEdge
	 * @brief Un segment de droite d'un contour, de p0 à p1 (en pixels, après l'échelle).
	 * @ingroup NKFont
	 */
	struct NkEdge {
			/** @brief Début du segment. */
			math::NkVec2f p0;
			/** @brief Fin du segment. */
			math::NkVec2f p1;
	};

	/**
	 * @struct NkShape
	 * @brief Une forme fermée faite de segments, que lisent NkRasterizer, NkMSDFGenerator et NkBuildShapeFromGlyph.
	 * @ingroup NKFont
	 */
	struct NkShape {
			/** @brief Les segments de tous les contours, dans l'ordre du tracé. */
			std::vector<NkEdge> edges;
	};

	// ============================================================
	// Rasterizer analytique (coverage)
	// ============================================================

	/**
	 * @class NkRasterizer
	 * @brief Rasteriseur simple par échantillons : la couverture de chaque pixel d'une NkShape.
	 * @ingroup NKFont
	 */
	class NkRasterizer {
		public:
			// Rasterization coverage classique (AA)
			/**
			 * @fn RasterizeCoverage
			 * @brief Écrit dans out la couverture de chaque pixel, de 0 (dehors) à 255 (entièrement dedans).
			 * @param shape La forme à remplir (règle du nombre d'enroulements non nul).
			 * @param out Image de sortie, un octet par pixel ; l'appelant la possède et la dimensionne.
			 * @param width Largeur de l'image en pixels.
			 * @param height Hauteur de l'image en pixels.
			 * @param stride Nombre d'octets entre le début de deux lignes de out.
			 * @param subSample Échantillons par côté de pixel : subSample x subSample points par pixel (4 par défaut).
			 * @note Coût en width x height x subSample² x nombre de segments : réservé aux petites formes.
			 */
			static void RasterizeCoverage(const NkShape &shape, uint8_t *out, int width, int height, int stride,
										  int subSample = 4 // 4x4 par défaut
			);

			// Test point inside (non-zero winding)
			/**
			 * @fn PointInShape
			 * @brief Dit si un point est dans la forme (règle du nombre d'enroulements non nul).
			 * @param shape La forme.
			 * @param x Abscisse du point, dans le repère des segments.
			 * @param y Ordonnée du point, dans le repère des segments.
			 * @return true si le nombre d'enroulements autour du point n'est pas nul.
			 */
			static bool PointInShape(const NkShape &shape, float x, float y);

		private:
			static float EdgeFunction(const math::NkVec2f &a, const math::NkVec2f &b, float x, float y);
	};

	/**
	 * @struct NkMSDFPixel
	 * @brief Un pixel de champ de distance à trois canaux (rouge, vert, bleu), chacun de 0 à 1.
	 * @ingroup NKFont
	 */
	struct NkMSDFPixel {
			/** @brief Les trois canaux : rouge, vert, bleu. */
			float r, g, b;
	};

	/**
	 * @class NkMSDFGenerator
	 * @brief Générateur de champ de distance signée d'une NkShape.
	 * @ingroup NKFont
	 */
	class NkMSDFGenerator {
		public:
			/**
			 * @fn GenerateMSDF
			 * @brief Écrit le champ de distance signée de la forme : 0,5 sur le bord, plus haut dedans, plus bas
			 * dehors.
			 * @param shape La forme.
			 * @param out Image de sortie de width x height pixels, lignes contiguës ; l'appelant la possède.
			 * @param width Largeur en pixels.
			 * @param height Hauteur en pixels.
			 * @param range Distance en pixels qui va du bord (0,5) à la saturation (0 ou 1).
			 * @note Version simple : les trois canaux portent la même valeur (pas encore de coloration des arêtes).
			 */
			static void GenerateMSDF(const NkShape &shape, NkMSDFPixel *out, int width, int height, float range);

		private:
			static float DistanceToEdge(const NkEdge &e, float x, float y);
			static float SignedDistance(const NkShape &shape, float x, float y);
	};

	/**
	 * @class NkDilation
	 * @brief Dilatation d'une image d'un octet par pixel : chaque pixel prend le maximum de ses 8 voisins.
	 * @ingroup NKFont
	 */
	class NkDilation {
		public:
			/**
			 * @fn Apply
			 * @brief Dilate l'image sur place, iterations fois ; les pixels du bord ne changent pas.
			 * @param pixels L'image, modifiée sur place.
			 * @param width Largeur en pixels.
			 * @param height Hauteur en pixels.
			 * @param stride Nombre d'octets entre le début de deux lignes.
			 * @param iterations Nombre de passes.
			 * @note La copie de travail fait width x height octets : avec stride plus grand que width, la lecture
			 *       sort de cette copie. N'appelle Apply qu'avec stride égal à width.
			 */
			static void Apply(uint8_t *pixels, int width, int height, int stride, int iterations);
	};

	namespace nkfont {

		// ============================================================
		// BuildShapeFromGlyph
		// ============================================================

		/**
		 * @fn NkBuildShapeFromGlyph
		 * @brief Construit un NkShape à partir d'un glyphe (TTF/CFF)
		 *
		 * - Décode les vertices via GetGlyphShape
		 * - Convertit les courbes en segments linéaires
		 * - Produit une liste d'edges utilisable pour raster/SDF/MSDF
		 * @param face La police ouverte (NkInitFontFace).
		 * @param glyph Index du glyphe dans la police.
		 * @param outShape Forme de sortie : ses segments sont remplacés.
		 * @param scale Facteur appliqué aux coordonnées de la police (unités de dessin vers pixels).
		 * @return false si le glyphe n'a pas de contour (espace) ou ne se lit pas.
		 */
		bool NkBuildShapeFromGlyph(const NkFontFaceInfo &face, NkGlyphId glyph, NkShape &outShape, float scale = 1.0f);

	} // namespace nkfont
} // namespace nkentseu

#endif
