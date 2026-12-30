/**
 * @file NkTransformable.h
 * @brief La base des objets 2D qu'on place, tourne et met à l'échelle (comme sf::Transformable).
 * @details Base class fournissant position/rotation/scale/origin
 *
 *          Equivalent fonctionnel de sf::Transformable (SFML) avec nomenclature
 *          Nkentseu. Toute classe drawable qui veut etre positionnable/anime herite de
 *          NkTransformable et appelle GetTransform() pour obtenir une NkTransform a
 *          composer avec son geometry.
 *
 *          MODELE
 *            - position : translation finale dans le monde
 *            - rotation : angle (radians) autour de `origin` (pivot)
 *            - scale    : facteurs d'echelle autour de `origin`
 *            - origin   : pivot local (en coords du drawable, ex. son centre pour une
 *                         rotation autour du centre)
 *
 *          COMPOSITION : T = Translate(position) * Rotate(rotation) * Scale(scale) * Translate(-origin)
 *            Applique a un point local p :
 *              world = position + Rotate(scale * (p - origin))
 *
 *          CACHE
 *            La NkTransform est recalculee uniquement quand un setter/mutator marque
 *            l'etat sale (mDirty/mInverseDirty). Acces GetTransform() ulterieurs en
 *            O(1) sans recalcul. Les fields sont `mutable` pour permettre const-correctness.
 *
 *          USAGE
 *            class NkSprite : public NkTransformable, public NkDrawable {
 *                void Draw(NkRenderTarget& target, NkRenderStates states) const override {
 *                    states.transform *= GetTransform();
 *                    target.Draw(mVertices, states);
 *                }
 *            };
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKTRANSFORMABLE_H__
#define __NKENTSEU_NKCANVAS_NKTRANSFORMABLE_H__

#include "NKCanvas/Renderer/Core/NkTransform.h"
#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h" // NkVec2f
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @class NkTransformable
		 * @brief La base des objets 2D qu'on place, tourne et met à l'échelle (comme sf::Transformable) : position,
		 *        rotation, échelle et pivot (origin), d'où elle tire une NkTransform gardée en cache, T =
		 *        translation(position) x rotation x échelle x translation(-origin), et son inverse, recalculées
		 *        seulement après un changement.
		 * @ingroup CanvasModule
		 */
		class NkTransformable {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkTransformable() noexcept = default;
				/// @brief Détruit l'objet et libère ses ressources.
				virtual ~NkTransformable() noexcept = default;

				/// @brief Copie par défaut.
				NkTransformable(const NkTransformable &) = default;
				/// @brief Déplacement par défaut.
				NkTransformable(NkTransformable &&) noexcept = default;
				/**
				 * @fn operator=
				 * @brief Copie la position, la rotation, l'échelle, le pivot et les caches.
				 */
				NkTransformable &operator=(const NkTransformable &) = default;
				/**
				 * @fn operator=
				 * @brief Déplace la position, la rotation, l'échelle, le pivot et les caches.
				 */
				NkTransformable &operator=(NkTransformable &&) noexcept = default;

				// ── Setters ─────────────────────────────────────────────────────

				/**
				 * @fn SetPosition
				 * @brief Place le drawable a la position monde (x, y).
				 * @param position La position du pivot dans le monde.
				 */
				void SetPosition(const NkVec2f &position) noexcept {
					mPosition = position;
					mDirty = true;
					mInverseDirty = true;
				}

				/**
				 * @fn SetPosition
				 * @brief Place l'objet à la position (x, y) du monde.
				 * @param x La coordonnée x, dans le monde.
				 * @param y La coordonnée y, dans le monde.
				 */
				void SetPosition(float32 x, float32 y) noexcept {
					SetPosition({x, y});
				}

				/**
				 * @fn SetRotation
				 * @brief Fixe l'angle de rotation autour de `origin`.
				 *
				 * L'angle est un math::NkAngle, PAS un flottant : c'est le type qui
				 * porte l'unite, et non une convention a retenir. `NkAngle(90.f)`
				 * vaut quatre-vingt-dix degres, `NkAngle::FromRad(k)` des radians,
				 * et le compilateur refuse de confondre les deux.
				 *
				 * C'est deja la convention des rotations 3D du moteur
				 * `NkQuatf::RotateZ`, `NkMat4f::Rotation` prennent un NkAngle. La
				 * couche 2D etait la seule a prendre un flottant nu, et elle en
				 * prenait DEUX unites : radians pour NkShape, degres pour NkSprite
				 * et NkText. Quatre auteurs sur quatre annotaient l'unite en
				 * commentaire de fin de ligne, ce qui etait le symptome. Unifie le
				 * 2026-09-05.
				 * @param angle L'angle de rotation ; NkAngle(90.f) vaut 90 degrés, NkAngle::FromRad(k) des radians.
				 */
				void SetRotation(const math::NkAngle &angle) noexcept {
					mRotation = angle.Rad();
					mDirty = true;
					mInverseDirty = true;
				}

				/**
				 * @fn SetScale
				 * @brief Fixe les facteurs d'echelle autour de `origin`.
				 * @param scale Les facteurs d'échelle en x et en y ; (1, 1) par défaut.
				 */
				void SetScale(const NkVec2f &scale) noexcept {
					mScale = scale;
					mDirty = true;
					mInverseDirty = true;
				}

				/**
				 * @fn SetScale
				 * @brief Fixe les facteurs d'échelle autour du pivot.
				 * @param sx Le facteur d'échelle en x.
				 * @param sy Le facteur d'échelle en y.
				 */
				void SetScale(float32 sx, float32 sy) noexcept {
					SetScale({sx, sy});
				}

				/**
				 * @fn SetOrigin
				 * @brief Fixe le pivot local (rotation et scale se font autour).
				 * Exemple : pour un sprite 64x64 que tu veux faire tourner
				 * autour de son centre, SetOrigin({32, 32}).
				 * @param origin Le pivot, en coordonnées locales de l'objet ; (0, 0) par défaut.
				 */
				void SetOrigin(const NkVec2f &origin) noexcept {
					mOrigin = origin;
					mDirty = true;
					mInverseDirty = true;
				}

				/**
				 * @fn SetOrigin
				 * @brief Fixe le pivot local (rotation et échelle se font autour).
				 * @param x La coordonnée x du pivot, en coordonnées locales.
				 * @param y La coordonnée y du pivot, en coordonnées locales.
				 */
				void SetOrigin(float32 x, float32 y) noexcept {
					SetOrigin({x, y});
				}

				// ── Getters ─────────────────────────────────────────────────────

				/**
				 * @fn GetPosition
				 * @brief La position du pivot dans le monde.
				 * @return La position, (0, 0) par défaut.
				 */
				NkVec2f GetPosition() const noexcept {
					return mPosition;
				}

				/**
				 * @fn GetRotation
				 * @brief L'angle courant. Il est RAMENE dans (-180, 180] par NkAngle : un
				 * objet qui a fait dix tours rend l'angle equivalent, pas le cumul.
				 * Un jeu qui a besoin du nombre de tours le compte lui-meme.
				 * @return L'angle de rotation, ramené par NkAngle.
				 */
				math::NkAngle GetRotation() const noexcept {
					return math::NkAngle::FromRad(mRotation);
				}

				/**
				 * @fn GetScale
				 * @brief Les facteurs d'échelle.
				 * @return Les facteurs d'échelle, (1, 1) par défaut.
				 */
				NkVec2f GetScale() const noexcept {
					return mScale;
				}

				/**
				 * @fn GetOrigin
				 * @brief Le pivot local.
				 * @return Le pivot, en coordonnées locales.
				 */
				NkVec2f GetOrigin() const noexcept {
					return mOrigin;
				}

				// ── Mutators incrementaux ───────────────────────────────────────

				/**
				 * @fn Move
				 * @brief Translation : position += offset.
				 * @param offset Le décalage ajouté à la position, dans le monde.
				 */
				void Move(const NkVec2f &offset) noexcept {
					mPosition.x += offset.x;
					mPosition.y += offset.y;
					mDirty = true;
					mInverseDirty = true;
				}

				/**
				 * @fn Move
				 * @brief Déplace l'objet : position += (dx, dy).
				 * @param dx Le décalage en x.
				 * @param dy Le décalage en y.
				 */
				void Move(float32 dx, float32 dy) noexcept {
					Move({dx, dy});
				}

				/**
				 * @fn Rotate
				 * @brief Rotation cumulative : rotation += delta.
				 * Le cumul se fait en interne SANS ramener l'angle dans un
				 * intervalle : mille petits pas restent exacts. C'est seulement
				 * GetRotation() qui ramene le resultat.
				 * @param delta L'angle ajouté à la rotation actuelle.
				 */
				void Rotate(const math::NkAngle &delta) noexcept {
					mRotation += delta.Rad();
					mDirty = true;
					mInverseDirty = true;
				}

				/**
				 * @fn Scale
				 * @brief Scale cumulatif (multiplicatif) : scale *= factors.
				 * @param factors Les facteurs qui multiplient l'échelle actuelle, axe par axe.
				 */
				void Scale(const NkVec2f &factors) noexcept {
					mScale.x *= factors.x;
					mScale.y *= factors.y;
					mDirty = true;
					mInverseDirty = true;
				}

				/**
				 * @fn Scale
				 * @brief Multiplie l'échelle : scale *= (sx, sy).
				 * @param sx Le facteur appliqué en x.
				 * @param sy Le facteur appliqué en y.
				 */
				void Scale(float32 sx, float32 sy) noexcept {
					Scale({sx, sy});
				}

				// ── Acces a la transformation calculee (avec cache) ─────────────

				/**
				 * @fn GetTransform
				 * @brief Retourne la NkTransform combinee, recalculee si necessaire.
				 *
				 * Matrice cible (SFML-style) :
				 *   T = Translate(position) * Rotate(rotation) * Scale(scale) * Translate(-origin)
				 *
				 * Forme 3x3 affine developpee :
				 *   | sx*cos   -sy*sin   px - ox*sx*cos + oy*sy*sin |
				 *   | sx*sin    sy*cos   py - ox*sx*sin - oy*sy*cos |
				 *   |   0         0                  1                |
				 *
				 * Le ctor NkTransform prend (a00, a01, a02, a10, a11, a12) :
				 *   a00 = sx*cos = sxc
				 *   a01 = -sy*sin = -sys     ← fix 2026-05-30 : etait -syc (FAUX, dégénerait)
				 *   a02 = tx
				 *   a10 = sx*sin = sxs
				 *   a11 = sy*cos = syc       ← fix 2026-05-30 : etait sys (FAUX, dégénerait)
				 *   a12 = ty
				 *
				 * Bug d'origine : avec rotation=0, scale=(1,1) on obtenait sys=0
				 * et syc=1, et le code mettait m01=-syc=-1, m11=sys=0 → matrice
				 * dégénérée transformant tout en ligne Y=ty. Conséquence :
				 * paddles NkRectangleShape invisibles (vertices alignés en ligne),
				 * même symptôme sur ball/dashes/circles. Les scores marchent car
				 * DrawFilledRect ne passe PAS par NkTransformable.
				 * @return La transformation de l'objet, par référence au cache de l'objet : elle vit autant que lui, et
				 *         sa valeur suit ses changements au prochain appel.
				 */
				const NkTransform &GetTransform() const noexcept {
					if (mDirty) {
						const float32 c = math::NkCos(mRotation);
						const float32 s = math::NkSin(mRotation);
						const float32 sxc = mScale.x * c;
						const float32 sxs = mScale.x * s;
						const float32 syc = mScale.y * c;
						const float32 sys = mScale.y * s;
						const float32 tx = -mOrigin.x * sxc + mOrigin.y * sys + mPosition.x;
						const float32 ty = -mOrigin.x * sxs - mOrigin.y * syc + mPosition.y;
						mCachedTransform = NkTransform(sxc, -sys, tx, sxs, syc, ty);
						mDirty = false;
					}
					return mCachedTransform;
				}

				/**
				 * @fn GetInverseTransform
				 * @brief Retourne l'inverse de la transformation (utile pour mapper
				 * des coords ecran vers local). Cache distinct.
				 * @return L'inverse de la transformation, pour ramener un point du monde en coordonnées locales.
				 */
				const NkTransform &GetInverseTransform() const noexcept {
					if (mInverseDirty) {
						mCachedInverse = GetTransform().GetInverse();
						mInverseDirty = false;
					}
					return mCachedInverse;
				}

			private:
				NkVec2f mPosition{0.f, 0.f};
				float32 mRotation{0.f}; ///< radians
				NkVec2f mScale{1.f, 1.f};
				NkVec2f mOrigin{0.f, 0.f};

				mutable NkTransform mCachedTransform;
				mutable NkTransform mCachedInverse;
				mutable bool mDirty{true};
				mutable bool mInverseDirty{true};
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKTRANSFORMABLE_H__
