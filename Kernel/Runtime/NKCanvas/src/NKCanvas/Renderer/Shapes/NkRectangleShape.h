/**
 * @file NkRectangleShape.h
 * @brief Un rectangle (comme sf::RectangleShape).
 * @details Rectangle 2D (style SFML)
 *
 *          4 sommets (top-left, top-right, bottom-right, bottom-left) en coords locales,
 *          dimensionne par SetSize(NkVec2f). Combine avec NkTransformable : la position
 *          finale = position du transform + origin (typiquement (0,0) ou centre).
 *
 *            NkRectangleShape r({100, 50});
 *            r.SetPosition({200, 200});
 *            r.SetFillColor({255, 128, 0, 255});
 *            r.SetOutlineColor(NkColor2D::White);
 *            r.SetOutlineThickness(2.f);
 *            target.Draw(r);
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKRECTANGLESHAPE_H__
#define __NKENTSEU_NKCANVAS_NKRECTANGLESHAPE_H__

#include "NkShape.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @class NkRectangleShape
		 * @brief Un rectangle dont le coin haut gauche est à l'origine locale (0, 0) ; ses quatre sommets suivent le
		 *        sens (0, 0), (L, 0), (L, H), (0, H).
		 * @ingroup CanvasModule
		 */
		class NkRectangleShape : public NkShape {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkRectangleShape() noexcept = default;

				/// @brief Construit un rectangle de la taille donnée.
				explicit NkRectangleShape(NkVec2f size) noexcept : mSize(size) {
				}

				/**
				 * @fn SetSize
				 * @brief Change la taille ; la géométrie est relue au prochain Draw.
				 * @param size Largeur et hauteur.
				 */
				void SetSize(NkVec2f size) noexcept {
					mSize = size;
				}

				/**
				 * @fn GetSize
				 * @brief La taille actuelle.
				 * @return Largeur et hauteur.
				 */
				NkVec2f GetSize() const noexcept {
					return mSize;
				}

				/// @brief Rend le nombre de points du contour.
				uint32 GetPointCount() const override {
					return 4;
				}

				/// @brief Rend le point d'indice `index` du contour, en coordonnées locales.
				NkVec2f GetPoint(uint32 index) const override {
					switch (index) {
						case 0:
							return {0.f, 0.f};
						case 1:
							return {mSize.x, 0.f};
						case 2:
							return {mSize.x, mSize.y};
						case 3:
							return {0.f, mSize.y};
						default:
							return {0.f, 0.f};
					}
				}

			private:
				NkVec2f mSize{0.f, 0.f};
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKRECTANGLESHAPE_H__
