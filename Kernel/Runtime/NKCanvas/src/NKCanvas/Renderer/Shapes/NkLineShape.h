/**
 * @file NkLineShape.h
 * @brief Un segment épais dessiné comme un quadrilatère.
 * @details Segment de droite epais represente comme un quad (style SFML)
 *
 *          Equivalent fonctionnel d'un sprite ligne « thickline » : segment AB d'une
 *          certaine epaisseur, transforme en rectangle dont l'axe long suit AB.
 *
 *          USAGE
 *            NkLineShape ln({100, 100}, {300, 200}, 4.f);
 *            ln.SetFillColor(NkColor2D::Yellow);
 *            target.Draw(ln);
 *
 *          IMPLEMENTATION
 *            GetPointCount() = 4. Les 4 coins du quad sont calcules a partir du vecteur
 *            normal a AB (perpendiculaire) etire de thickness/2. La rotation/scale du
 *            transform de NkTransformable s'applique en plus comme d'habitude (utile
 *            pour animer le segment apres sa creation).
 *
 *          REMARQUE
 *            Pour un trait fin sans epaisseur (1 pixel), utiliser NkRenderer2D::DrawLine
 *            directement : plus efficient (1 segment LINE vs 4 vertices TRIANGLE_FAN).
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKLINESHAPE_H__
#define __NKENTSEU_NKCANVAS_NKLINESHAPE_H__

#include "NkShape.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @class NkLineShape
		 * @brief Un segment épais dessiné comme un quadrilatère : les deux extrémités A et B, décalées de la moitié de
		 *        l'épaisseur le long de la normale au segment, donnent les 4 coins. Le remplissage, le contour, la
		 *        texture et la transformation viennent de NkShape. Si A et B sont confondus, les 4 coins valent A et
		 *        rien ne se voit.
		 * @ingroup CanvasModule
		 */
		class NkLineShape : public NkShape {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkLineShape() noexcept = default;

				/// @brief Construit un segment de `a` à `b` d'épaisseur `thickness`.
				NkLineShape(NkVec2f a, NkVec2f b, float32 thickness = 1.f) noexcept
					: mA(a), mB(b), mThickness(thickness) {
					Recompute();
				}

				/**
				 * @fn SetA
				 * @brief Déplace l'extrémité A et recalcule les coins.
				 * @param a La nouvelle extrémité A, en coordonnées locales.
				 */
				void SetA(NkVec2f a) noexcept {
					mA = a;
					Recompute();
				}

				/**
				 * @fn SetB
				 * @brief Déplace l'extrémité B et recalcule les coins.
				 * @param b La nouvelle extrémité B, en coordonnées locales.
				 */
				void SetB(NkVec2f b) noexcept {
					mB = b;
					Recompute();
				}

				/**
				 * @fn SetEndpoints
				 * @brief Pose les deux extrémités à la fois et recalcule les coins une seule fois.
				 * @param a La nouvelle extrémité A, en coordonnées locales.
				 * @param b La nouvelle extrémité B, en coordonnées locales.
				 */
				void SetEndpoints(NkVec2f a, NkVec2f b) noexcept {
					mA = a;
					mB = b;
					Recompute();
				}

				/**
				 * @fn SetThickness
				 * @brief Change l'épaisseur du trait et recalcule les coins.
				 * @param t L'épaisseur, en unités locales (mesurée en travers du segment) ; elle n'est pas bornée.
				 */
				void SetThickness(float32 t) noexcept {
					mThickness = t;
					Recompute();
				}

				/**
				 * @fn GetA
				 * @brief L'extrémité A.
				 * @return L'extrémité A, en coordonnées locales.
				 */
				NkVec2f GetA() const noexcept {
					return mA;
				}

				/**
				 * @fn GetB
				 * @brief L'extrémité B.
				 * @return L'extrémité B, en coordonnées locales.
				 */
				NkVec2f GetB() const noexcept {
					return mB;
				}

				/**
				 * @fn GetThickness
				 * @brief L'épaisseur du trait.
				 * @return L'épaisseur, en unités locales (1 par défaut).
				 */
				float32 GetThickness() const noexcept {
					return mThickness;
				}

				/// @brief Rend le nombre de points du contour.
				uint32 GetPointCount() const override {
					return 4;
				}

				/// @brief Rend le point d'indice donné, en coordonnées locales.
				NkVec2f GetPoint(uint32 index) const override {
					if (index >= 4)
						return {0.f, 0.f};
					return mCorners[index];
				}

			private:
				NkVec2f mA{0.f, 0.f};
				NkVec2f mB{0.f, 0.f};
				float32 mThickness{1.f};
				NkVec2f mCorners[4]{}; ///< quad : (A-n, B-n, B+n, A+n) ou n = normale*thickness/2

				void Recompute() noexcept {
					const NkVec2f dir{mB.x - mA.x, mB.y - mA.y};
					const float32 len2 = dir.x * dir.x + dir.y * dir.y;
					if (len2 <= 0.f) {
						// Degenere (A == B) : place 4 coins identiques pour eviter NaN.
						mCorners[0] = mCorners[1] = mCorners[2] = mCorners[3] = mA;
						return;
					}
					const float32 invLen = 1.f / math::NkSqrt(len2);
					// Normale unitaire (rotation 90 degres du dir).
					const float32 nx = -dir.y * invLen;
					const float32 ny = dir.x * invLen;
					const float32 half = mThickness * 0.5f;
					const NkVec2f off{nx * half, ny * half};
					mCorners[0] = {mA.x - off.x, mA.y - off.y};
					mCorners[1] = {mB.x - off.x, mB.y - off.y};
					mCorners[2] = {mB.x + off.x, mB.y + off.y};
					mCorners[3] = {mA.x + off.x, mA.y + off.y};
				}
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKLINESHAPE_H__
