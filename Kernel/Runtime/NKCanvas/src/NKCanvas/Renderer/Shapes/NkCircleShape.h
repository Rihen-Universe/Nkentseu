/**
 * @file NkCircleShape.h
 * @brief Un cercle dessiné comme un polygone régulier (comme sf::CircleShape).
 * @details Cercle 2D approxime par polygone regulier (style SFML)
 *
 *          Genere `segments` sommets sur un cercle de rayon `radius` centre en (0, 0).
 *          Plus le nombre de segments est eleve, plus le cercle parait lisse (defaut 32).
 *
 *            NkCircleShape c(50.f);
 *            c.SetPointCount(64);          // plus lisse
 *            c.SetPosition({400, 300});
 *            c.SetFillColor(NkColor2D::Cyan);
 *            target.Draw(c);
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKCIRCLESHAPE_H__
#define __NKENTSEU_NKCANVAS_NKCIRCLESHAPE_H__

#include "NkShape.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @class NkCircleShape
		 * @brief Un cercle dessiné comme un polygone régulier de mSegments sommets (32 par défaut). Son centre est en
		 *        (rayon, rayon) : la boîte locale commence en (0, 0), comme NkRectangleShape ; SetOrigin({r, r}) le
		 *        centre.
		 * @ingroup CanvasModule
		 */
		class NkCircleShape : public NkShape {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkCircleShape() noexcept = default;

				/// @brief Construit un cercle de rayon `radius` avec `segments` côtés.
				explicit NkCircleShape(float32 radius, uint32 segments = 32) noexcept
					: mRadius(radius), mSegments(segments) {
				}

				/**
				 * @fn SetRadius
				 * @brief Change le rayon ; la géométrie est relue au prochain Draw.
				 * @param r Rayon, en unités locales.
				 */
				void SetRadius(float32 r) noexcept {
					mRadius = r;
				}

				/**
				 * @fn GetRadius
				 * @brief Le rayon actuel.
				 * @return Le rayon.
				 */
				float32 GetRadius() const noexcept {
					return mRadius;
				}

				/**
				 * @fn SetPointCount
				 * @brief Nombre de segments (vertices du polygone). 30+ pour visuellement
				 * lisse a taille moyenne ; 64 pour grand cercle.
				 * @param n Nombre de sommets ; 0 ramène tous les points en (0, 0).
				 */
				void SetPointCount(uint32 n) noexcept {
					mSegments = n;
				}

				/// @brief Rend le nombre de points du contour.
				uint32 GetPointCount() const override {
					return mSegments;
				}

				/// @brief Rend le point d'indice donné, en coordonnées locales.
				NkVec2f GetPoint(uint32 index) const override {
					if (mSegments == 0)
						return {0.f, 0.f};
					const float32 angle =
						(2.f * math::NK_PI_F * static_cast<float32>(index)) / static_cast<float32>(mSegments);
					const float32 c = math::NkCos(angle);
					const float32 s = math::NkSin(angle);
					// Centre du cercle a (radius, radius) pour que la bbox locale
					// commence a (0,0) : coherent avec NkRectangleShape (origin
					// facile a regler avec SetOrigin({r, r}) pour centrer).
					return {mRadius + mRadius * c, mRadius + mRadius * s};
				}

			private:
				float32 mRadius{0.f};
				uint32 mSegments{32};
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKCIRCLESHAPE_H__
