/**
 * @file NkShape.h
 * @brief La base des formes 2D : remplissage, contour, texture (comme sf::Shape).
 * @details Base abstraite pour les formes geometriques 2D (style SFML)
 *
 *          Equivalent de sf::Shape. Toute forme (rectangle, cercle, polygone convexe,
 *          segment epais) herite de NkShape et expose juste GetPointCount/GetPoint.
 *          NkShape s'occupe :
 *            - de l'heritage NkTransformable (position/rotation/scale/origin)
 *            - de l'heritage NkDrawable (signature Draw(NkRenderTarget&, NkRenderStates))
 *            - du remplissage : triangulation en fan (convex only) avec fillColor
 *            - du contour (outline) en lignes paire-a-paire avec outlineColor
 *            - de la texture optionnelle + textureRect (UV mapping)
 *
 *          CONTRAT POUR LES SOUS-CLASSES
 *            - GetPointCount() retourne le nombre de sommets du contour (>= 3 pour avoir
 *              une aire, 2 pour un segment).
 *            - GetPoint(i) retourne la position du i-eme sommet en coords LOCALES (avant
 *              le transform). L'origine et la rotation sont appliquees via le transform
 *              herite de NkTransformable.
 *
 *          LIMITES (premiere passe)
 *            - Triangulation en fan : valide UNIQUEMENT pour polygones convexes. Les
 *              formes concaves doivent etre pre-triangulees par l'appelant ou decoupees
 *              en plusieurs NkConvexShape.
 *            - Outline : un ruban de triangles (NK_PrimitiveType_Triangles) d'epaisseur reelle, joint
 *              en onglet a chaque coin (depuis le 2026-09-05, NkShape.cpp). Pas de
 *              joints arrondis ni biseautes.
 *            - Pas encore d'antialiasing dedie ; depend du MSAA du contexte.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKSHAPE_H__
#define __NKENTSEU_NKCANVAS_NKSHAPE_H__

#include "NKCanvas/Renderer/Core/NkDrawable.h"
#include "NKCanvas/Renderer/Core/NkTransformable.h"
#include "NKCanvas/Renderer/Core/NkRenderStates.h"
#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h"

namespace nkentseu {
	namespace renderer {

		class NkRenderTarget;
		class NkTexture;

		/**
		 * @class NkShape
		 * @brief La base des formes 2D (comme sf::Shape) : une sous-classe donne ses sommets en coordonnées locales
		 *        (GetPointCount, GetPoint), et NkShape s'occupe de la transformation (NkTransformable), du remplissage
		 *        en éventail de triangles (juste pour une forme convexe), du contour (un ruban de triangles centré sur
		 *        le bord, en onglet aux coins), de la texture et de ses coordonnées. Rien n'est dessiné sous 2 sommets
		 *        ; le remplissage demande au moins 3 sommets.
		 * @ingroup CanvasModule
		 */
		class NkShape : public NkTransformable, public NkDrawable {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkShape() noexcept = default;
				/// @brief Détruit l'objet et libère ses ressources.
				~NkShape() noexcept override = default;

				// ── Couleurs / contour ─────────────────────────────────────────
				/**
				 * @fn SetFillColor
				 * @brief Change la couleur de remplissage.
				 * @param c La nouvelle couleur de remplissage.
				 */
				void SetFillColor(const NkColor2D &c) noexcept {
					mFillColor = c;
				}

				/**
				 * @fn GetFillColor
				 * @brief La couleur de remplissage.
				 * @return La couleur de remplissage (blanc par défaut).
				 */
				NkColor2D GetFillColor() const noexcept {
					return mFillColor;
				}

				/**
				 * @fn SetOutlineColor
				 * @brief Change la couleur du contour.
				 * @param c La nouvelle couleur du contour.
				 */
				void SetOutlineColor(const NkColor2D &c) noexcept {
					mOutlineColor = c;
				}

				/**
				 * @fn GetOutlineColor
				 * @brief La couleur du contour.
				 * @return La couleur du contour (noir par défaut).
				 */
				NkColor2D GetOutlineColor() const noexcept {
					return mOutlineColor;
				}

				/**
				 * @fn SetOutlineThickness
				 * @brief Change l'épaisseur du contour.
				 * @param t L'épaisseur, en unités locales, à moitié dedans et à moitié dehors ; 0 ou moins : pas de
				 *          contour.
				 */
				void SetOutlineThickness(float32 t) noexcept {
					mOutlineThickness = t;
				}

				/**
				 * @fn GetOutlineThickness
				 * @brief L'épaisseur du contour.
				 * @return L'épaisseur du contour (0 par défaut : pas de contour).
				 */
				float32 GetOutlineThickness() const noexcept {
					return mOutlineThickness;
				}

				// ── Texture ────────────────────────────────────────────────────
				/**
				 * @fn SetTexture
				 * @brief Pose la texture du remplissage ; le contour n'est jamais texturé. La forme n'en devient pas
				 *        propriétaire.
				 * @param tex La texture, qui doit vivre tant que la forme la dessine ; nullptr laisse la texture des
				 *            états reçus par Draw.
				 */
				void SetTexture(const NkTexture *tex) noexcept {
					mTexture = tex;
				}

				/**
				 * @fn GetTexture
				 * @brief La texture du remplissage.
				 * @return La texture, ou nullptr.
				 */
				const NkTexture *GetTexture() const noexcept {
					return mTexture;
				}

				/**
				 * @fn SetTextureRect
				 * @brief Pose la partie de la texture à plaquer sur la forme ; à partir de là, les coordonnées de
				 *        texture vont de ce rectangle et non plus de toute la texture.
				 * @param r Le rectangle, en coordonnées de texture normalisées (0 à 1), pas en pixels.
				 */
				void SetTextureRect(const NkRect2f &r) noexcept {
					mTextureRect = r;
					mHasTextureRect = true;
				}

				/**
				 * @fn GetTextureRect
				 * @brief La partie de la texture plaquée.
				 * @return Le rectangle posé par SetTextureRect ; un rectangle nul si aucun ne l'a été.
				 */
				NkRect2f GetTextureRect() const noexcept {
					return mTextureRect;
				}

				// ── Points (a override par les sous-classes) ───────────────────
				/**
				 * @fn GetPointCount
				 * @brief Le nombre de sommets du contour de la forme, donné par la sous-classe.
				 * @return Le nombre de sommets : au moins 3 pour une aire, 2 pour un segment.
				 */
				virtual uint32 GetPointCount() const = 0;
				/**
				 * @fn GetPoint
				 * @brief Le sommet d'indice index, donné par la sous-classe.
				 * @param index L'indice du sommet, de 0 à GetPointCount() - 1.
				 * @return La position du sommet en coordonnées locales, avant la transformation.
				 */
				virtual NkVec2f GetPoint(uint32 index) const = 0;

				/**
				 * @fn GetPointUV
				 * @brief Retourne l'UV (texture coord) du point i, dans l'espace
				 * normalise [0..1]^2. Comportement par defaut :
				 *   - Si mTextureRect a ete defini par l'utilisateur, l'UV
				 *     est interpole entre les bornes du rect (en pixels
				 *     normalises 0..1 sur la texture).
				 *   - Sinon, l'UV est l'auto-mapping classique : point local
				 *     normalise sur la bounding box locale [0..1]^2.
				 * Les sous-classes peuvent override pour des mappings custom
				 * (ex. polaires, cylindriques, etc.).
				 * @param index L'indice du sommet.
				 * @param localBounds Le rectangle englobant local de la forme (GetLocalBounds), qui sert de repère.
				 * @return Les coordonnées de texture du sommet : sa place dans le rectangle englobant, ramenée à 0..1,
				 *         puis portée dans le rectangle de texture s'il a été posé. 0 sur un axe où le rectangle
				 *         englobant est plat.
				 */
				virtual NkVec2f GetPointUV(uint32 index, const NkRect2f &localBounds) const noexcept {
					const NkVec2f p = GetPoint(index);
					if (mHasTextureRect) {
						// Map local point [bounds] -> [textureRect].
						const float32 invW = localBounds.width > 0.f ? 1.f / localBounds.width : 0.f;
						const float32 invH = localBounds.height > 0.f ? 1.f / localBounds.height : 0.f;
						const float32 tx = (p.x - localBounds.left) * invW;
						const float32 ty = (p.y - localBounds.top) * invH;
						return NkVec2f(mTextureRect.left + tx * mTextureRect.width,
									   mTextureRect.top + ty * mTextureRect.height);
					}
					const float32 invW = localBounds.width > 0.f ? 1.f / localBounds.width : 0.f;
					const float32 invH = localBounds.height > 0.f ? 1.f / localBounds.height : 0.f;
					return NkVec2f((p.x - localBounds.left) * invW, (p.y - localBounds.top) * invH);
				}

				// ── Bounding box locale (avant transform) ──────────────────────
				/**
				 * @fn GetLocalBounds
				 * @brief Le plus petit rectangle qui contient les sommets, en coordonnées locales.
				 * @return Le rectangle (x, y, largeur, hauteur) ; (0, 0, 0, 0) sans sommet.
				 */
				NkRect2f GetLocalBounds() const noexcept {
					const uint32 n = GetPointCount();
					if (n == 0)
						return NkRect2f(0.f, 0.f, 0.f, 0.f);
					NkVec2f p0 = GetPoint(0);
					float32 minX = p0.x, maxX = p0.x;
					float32 minY = p0.y, maxY = p0.y;
					for (uint32 i = 1; i < n; ++i) {
						const NkVec2f p = GetPoint(i);
						if (p.x < minX)
							minX = p.x;
						else if (p.x > maxX)
							maxX = p.x;
						if (p.y < minY)
							minY = p.y;
						else if (p.y > maxY)
							maxY = p.y;
					}
					return NkRect2f(minX, minY, maxX - minX, maxY - minY);
				}

				/**
				 * @fn GetGlobalBounds
				 * @brief Bounding box dans l'espace monde apres application du transform.
				 * @return Le rectangle englobant aligné sur les axes du monde, après la transformation de la forme.
				 */
				NkRect2f GetGlobalBounds() const noexcept {
					return GetTransform().TransformRect(GetLocalBounds());
				}

				// ── Draw (impl dans .cpp pour le dispatch target) ──────────────
				/// @brief Dessine l'objet sur la cible.
				void Draw(NkRenderTarget &target, const NkRenderStates &states) const override;

			protected:
				NkColor2D mFillColor{NkColor2D::White};
				NkColor2D mOutlineColor{NkColor2D::Black};
				float32 mOutlineThickness{0.f};
				const NkTexture *mTexture{nullptr};
				NkRect2f mTextureRect{};
				bool mHasTextureRect{false};
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKSHAPE_H__
