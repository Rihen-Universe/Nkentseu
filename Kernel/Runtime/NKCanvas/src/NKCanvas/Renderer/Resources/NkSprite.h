/**
 * @file NkSprite.h
 * @brief Les objets dessinables de haut niveau : le sprite (NkSprite) et le texte (NkText).
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKSPRITE_H__
#define __NKENTSEU_NKCANVAS_NKSPRITE_H__
// =============================================================================
// NkSprite.h + NkText.h : High-level 2D drawables (similar to SFML)
//
// UNIFICATION (2026-09-05) : NkSprite et NkText heritent de NkTransformable et
// de NkDrawable, exactement comme NkShape. Trois defauts disparaissent d'un coup.
//
//   1. Ils heritaient AUSSI de NkIDrawable2D, et NkRenderTarget exposant une
//      surcharge pour chacune des deux interfaces, `target.Draw(sprite)` etait
//      AMBIGU et ne compilait pas. Cinq fichiers sur cinq ecrivaient un
//      static_cast, et RihenDefi castait vers une interface pour son texte et
//      vers l'autre pour son sprite, a six lignes d'ecart.
//   2. Leur rotation etait en DEGRES quand celle de NkShape etait en radians.
//      Elle prend maintenant un math::NkAngle, le type qui porte son unite, et
//      qui est deja celui des rotations 3D du moteur.
//   3. Leur Draw(target, states) JETAIT l'etat recu : le parametre etait
//      commente. Un sprite ne pouvait donc pas etre l'enfant d'un objet
//      transforme, alors qu'une forme le pouvait. Il le compose desormais.
//
// L'ancienne voie reste ouverte : NkIRenderer2D::Draw(const NkSprite&) prend le
// sprite par son type concret, donc le code qui l'appelait continue de marcher.
// =============================================================================
#include "NkTexture.h"
#include "NkFont.h"
#include "NKCanvas/Renderer/Core/NkIRenderer2D.h"
#include "NKCanvas/Renderer/Core/NkDrawable.h"
#include "NKCanvas/Renderer/Core/NkRenderStates.h"
#include "NKCanvas/Renderer/Core/NkTransformable.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		class NkRenderTarget;

		// =========================================================================
		// NkSprite : textured, transformable 2D quad
		// Similar to sf::Sprite
		// =========================================================================
		/**
		 * @class NkSprite
		 * @brief Un quad texturé et transformable (comme sf::Sprite) : une texture non possédée, la partie de cette
		 *        texture en pixels, une teinte et deux retournements. Il se dessine par NkRenderTarget::Draw
		 *        (NkDrawable) ou par l'ancienne voie NkIRenderer2D::Draw(const NkSprite&).
		 * @ingroup CanvasModule
		 */
		class NkSprite : public NkTransformable, public NkDrawable {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkSprite() = default;
				/// @brief Construit un sprite qui affiche toute la texture.
				explicit NkSprite(const NkTexture &texture);
				/// @brief Construit un sprite qui affiche le rectangle `textureRect` de la texture.
				NkSprite(const NkTexture &texture, const NkRect2i &textureRect);

				// ── Texture ───────────────────────────────────────────────────────────
				/**
				 * @fn SetTexture
				 * @brief Pose la texture du sprite. Le sprite garde un POINTEUR vers elle, sans la copier : elle doit
				 *        vivre aussi longtemps que lui. Le rectangle de texture est remis à la texture entière si
				 *        resetRect est vrai ou s'il était vide (largeur et hauteur nulles).
				 * @param texture La texture à afficher (gardée par adresse).
				 * @param resetRect Vrai pour remettre le rectangle à la texture entière même s'il était déjà posé.
				 */
				void SetTexture(const NkTexture &texture, bool resetRect = false);
				/**
				 * @fn SetTextureRect
				 * @brief Choisit la partie de la texture à afficher, en pixels ; la taille du sprite en local est celle
				 *        de ce rectangle.
				 * @param rect Le rectangle en pixels de la texture (gauche, haut, largeur, hauteur).
				 */
				void SetTextureRect(const NkRect2i &rect);

				/**
				 * @fn GetTexture
				 * @brief Donne la texture du sprite.
				 * @return La texture posée, ou nullptr si aucune ne l'a été.
				 */
				const NkTexture *GetTexture() const {
					return mTexture;
				}

				/**
				 * @fn GetTextureRect
				 * @brief Donne le rectangle de texture affiché.
				 * @return Le rectangle en pixels (vide tant qu'aucune texture ni aucun rectangle n'a été posé).
				 */
				NkRect2i GetTextureRect() const {
					return mTextureRect;
				}

				// ── Transform ─────────────────────────────────────────────────────────
				// SetPosition, SetRotation, SetScale, SetOrigin, Move, Rotate, Scale,
				// leurs getters et GetTransform() viennent tous de NkTransformable,
				// exactement comme pour NkShape. Rien n'est redefini ici : c'etait la
				// duplication qui creait l'ecart d'unite entre les deux familles.

				// ── Color tint ────────────────────────────────────────────────────────
				/**
				 * @fn SetColor
				 * @brief Change la teinte du sprite : la couleur est écrite dans chacun de ses sommets et multiplie la
				 *        texture.
				 * @param color La nouvelle teinte (blanc par défaut, qui laisse la texture telle quelle).
				 */
				void SetColor(const NkColor2D &color) {
					mColor = color;
				}

				/**
				 * @fn GetColor
				 * @brief Donne la teinte du sprite.
				 * @return La teinte (blanc par défaut).
				 */
				NkColor2D GetColor() const {
					return mColor;
				}

				// ── Flip ──────────────────────────────────────────────────────────────
				/**
				 * @fn SetFlipX
				 * @brief Retourne ou non l'image horizontalement : les coordonnées de texture u sont échangées au
				 *        dessin, la géométrie ne bouge pas.
				 * @param flip Vrai pour retourner l'image de gauche à droite.
				 */
				void SetFlipX(bool flip) {
					mFlipX = flip;
				}

				/**
				 * @fn SetFlipY
				 * @brief Retourne ou non l'image verticalement : les coordonnées de texture v sont échangées au dessin,
				 *        la géométrie ne bouge pas.
				 * @param flip Vrai pour retourner l'image de haut en bas.
				 */
				void SetFlipY(bool flip) {
					mFlipY = flip;
				}

				/**
				 * @fn GetFlipX
				 * @brief Dit si l'image est retournée horizontalement.
				 * @return Vrai si SetFlipX(true) est en vigueur.
				 */
				bool GetFlipX() const;
				/**
				 * @fn GetFlipY
				 * @brief Dit si l'image est retournée verticalement.
				 * @return Vrai si SetFlipY(true) est en vigueur.
				 */
				bool GetFlipY() const;

				// ── Bounds ────────────────────────────────────────────────────────────
				/**
				 * @fn GetLocalBounds
				 * @brief Donne le rectangle du sprite dans son propre repère, avant toute transformation.
				 * @return Le rectangle (0, 0, largeur, hauteur) du rectangle de texture.
				 */
				NkRect2f GetLocalBounds() const;
				/**
				 * @fn GetGlobalBounds
				 * @brief Donne la boîte englobante du sprite transformé, dans le repère du parent : les quatre coins du
				 *        rectangle local passent par GetTransform (origine, échelle, rotation, position comprises).
				 * @return La boîte alignée sur les axes qui contient les quatre coins transformés.
				 */
				NkRect2f GetGlobalBounds() const;

				// ── Voie directe, conservee ───────────────────────────────────────────
				// Prend le sprite par son type concret, donc sans ambiguite. C'est ce
				// que les cinq backends implementent, et ce que le code anterieur
				// appelle par NkIRenderer2D::Draw(sprite).
				/**
				 * @fn Draw
				 * @brief Dessine le sprite par l'ancienne voie : appelle NkIRenderer2D::Draw(const NkSprite&) de ce
				 *        moteur, qui applique lui-même la transformation du sprite.
				 * @param renderer Le moteur de rendu 2D qui dessine le sprite.
				 */
				void Draw(NkIRenderer2D &renderer) const;

				// ── NkDrawable ────────────────────────────────────────────────────────
				/**
				 * @brief Compose sa transformation avec celle reçue, pose sa texture, puis soumet deux triangles
				 *        (six sommets, NK_PrimitiveType_Triangles) à la cible ; rien sans texture.
				 * @param target La cible qui reçoit les sommets.
				 * @param states L'état de rendu reçu, composé avec celui du sprite.
				 */
				void Draw(NkRenderTarget &target, const NkRenderStates &states) const override;

			private:
				const NkTexture *mTexture = nullptr;
				NkRect2i mTextureRect;
				NkColor2D mColor = NkColor2D::White;
				bool mFlipX = false;
				bool mFlipY = false;
		};

		// =========================================================================
		// NkText : UTF-8 text drawable with FreeType-rasterized glyphs
		// Similar to sf::Text
		// =========================================================================
		/**
		 * @class NkText
		 * @brief Un texte UTF-8 transformable (comme sf::Text) : chaque glyphe est un quad pris dans la page
		 *        d'atlas de sa police (NkFont, non possédée) à la taille de caractère demandée. Le contour
		 *        (SetOutlineColor, SetOutlineThickness) est gardé mais pas dessiné ; FindCharacterPos rend toujours 0.
		 * @ingroup CanvasModule
		 */
		class NkText : public NkTransformable, public NkDrawable {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkText() = default;
				/// @brief Construit un texte avec sa police, sa chaîne et sa taille de caractères.
				NkText(const NkFont &font, const char *string, uint32 characterSize = 24);

				// ── Content ───────────────────────────────────────────────────────────
				/**
				 * @fn SetString
				 * @brief Remplace le texte affiché. La chaîne est copiée ; la géométrie sera refaite au prochain
				 *        besoin.
				 * @param utf8String Le texte en UTF-8, terminé par un zéro ; nullptr donne un texte vide.
				 */
				void SetString(const char *utf8String);
				/**
				 * @fn SetFont
				 * @brief Change la police du texte. Le texte garde un POINTEUR vers elle, sans la copier : elle doit
				 *        vivre aussi longtemps que lui.
				 * @param font La police à employer (gardée par adresse).
				 */
				void SetFont(const NkFont &font);
				/**
				 * @fn SetCharacterSize
				 * @brief Change la taille des caractères ; la page d'atlas de cette taille est demandée à la police.
				 * @param size La taille des caractères, en pixels.
				 */
				void SetCharacterSize(uint32 size);
				/**
				 * @fn SetStyle
				 * @brief Change le style du texte. Seul NkTextStyle::NK_TextStyle_Bold est appliqué aujourd'hui
				 *        (glyphes gras demandés à la police) ; NK_TextStyle_Italic, NK_TextStyle_Underlined et
				 *        NK_TextStyle_Strike_Through sont gardés mais ne changent pas le dessin.
				 * @param style Les drapeaux de style, combinables par |.
				 */
				void SetStyle(NkTextStyle style);
				/**
				 * @fn SetLetterSpacing
				 * @brief Change l'espacement des lettres : l'avance de chaque glyphe est multipliée par ce facteur (le
				 *        crénage, lui, ne l'est pas).
				 * @param factor Le facteur d'avance (1 = normal).
				 */
				void SetLetterSpacing(float32 factor); // multiplier on advance (1.0 = normal)
				/**
				 * @fn SetLineSpacing
				 * @brief Change l'interligne : la hauteur de ligne de la police est multipliée par ce facteur à chaque
				 *        retour à la ligne.
				 * @param factor Le facteur d'interligne (1 = normal).
				 */
				void SetLineSpacing(float32 factor); // multiplier on line height

				/**
				 * @fn GetString
				 * @brief Donne le texte affiché.
				 * @return Le texte en UTF-8 terminé par un zéro ; nullptr tant qu'aucune chaîne n'a été posée
				 *         (constructeur par défaut).
				 */
				const char *GetString() const {
					return mString.Data();
				}

				/**
				 * @fn GetCharacterSize
				 * @brief Donne la taille des caractères.
				 * @return La taille en pixels (24 par défaut).
				 */
				uint32 GetCharacterSize() const {
					return mCharacterSize;
				}

				/**
				 * @fn GetStyle
				 * @brief Donne le style du texte.
				 * @return Les drapeaux de style (NkTextStyle::NK_TextStyle_Regular par défaut).
				 */
				NkTextStyle GetStyle() const {
					return mStyle;
				}

				// ── Transform ───────────────────────────────────────────────────────────
				// Tout vient de NkTransformable, comme pour NkSprite et NkShape.
				// Le texte avait ici sa propre copie du bloc, avec les memes degres et
				// le meme pi ecrit en dur, mais SANS Rotate, SANS SetScale(x, y),
				// SANS SetOrigin(x, y) et SANS GetOrigin : l'asymetrie n'etait pas que
				// sur l'unite d'angle. Unifie le 2026-09-05.

				// ── Color ─────────────────────────────────────────────────────────────
				/**
				 * @fn SetFillColor
				 * @brief Change la couleur du texte. Attention : la couleur est écrite dans les sommets quand la
				 *        géométrie est refaite, et cette fonction ne la marque pas à refaire ; un texte déjà dessiné
				 *        garde son ancienne couleur jusqu'au prochain changement de texte, de police, de taille, de
				 *        style ou d'espacement.
				 * @param c La nouvelle couleur du texte.
				 */
				void SetFillColor(const NkColor2D &c) {
					mFillColor = c;
				}

				/**
				 * @fn SetOutlineColor
				 * @brief Change la couleur du contour. Elle est gardée, mais aucun dessin ne l'emploie aujourd'hui (pas
				 *        de contour de texte).
				 * @param c La couleur de contour.
				 */
				void SetOutlineColor(const NkColor2D &c) {
					mOutlineColor = c;
				}

				/**
				 * @fn SetOutlineThickness
				 * @brief Change l'épaisseur du contour. Elle est gardée, mais aucun dessin ne l'emploie aujourd'hui
				 *        (pas de contour de texte).
				 * @param t L'épaisseur, en pixels.
				 */
				void SetOutlineThickness(float32 t) {
					mOutlineThickness = t;
				}

				/**
				 * @fn GetFillColor
				 * @brief Donne la couleur du texte.
				 * @return La couleur du texte (blanc par défaut).
				 */
				NkColor2D GetFillColor() const {
					return mFillColor;
				}

				/**
				 * @fn GetOutlineColor
				 * @brief Donne la couleur du contour gardée.
				 * @return La couleur du contour (noir par défaut).
				 */
				NkColor2D GetOutlineColor() const {
					return mOutlineColor;
				}

				/**
				 * @fn GetOutlineThickness
				 * @brief Donne l'épaisseur du contour gardée.
				 * @return L'épaisseur en pixels (0 par défaut).
				 */
				float32 GetOutlineThickness() const {
					return mOutlineThickness;
				}

				// ── Bounds ────────────────────────────────────────────────────────────
				/**
				 * @fn GetLocalBounds
				 * @brief Donne le rectangle du texte dans son propre repère, après mise à jour de la géométrie : la
				 *        boîte des quads des glyphes visibles (les caractères sans image, comme l'espace, ne l'étendent
				 *        pas).
				 * @return Le rectangle local ; (0, 0, 0, 0) si aucun glyphe n'est visible. Sans police valide, la
				 *         géométrie n'est pas refaite et la dernière boîte est rendue.
				 */
				NkRect2f GetLocalBounds() const;
				/**
				 * @fn GetGlobalBounds
				 * @brief Donne la boîte englobante du texte transformé, dans le repère du parent : les quatre coins de
				 *        GetLocalBounds passent par GetTransform.
				 * @return La boîte alignée sur les axes qui contient les quatre coins transformés.
				 */
				NkRect2f GetGlobalBounds() const;

				// Find the index of the character at a given position
				/**
				 * @fn FindCharacterPos
				 * @brief Devrait donner l'indice du caractère sous un point ; pas encore écrite.
				 * @param point Le point, en coordonnées locales (ignoré aujourd'hui).
				 * @return Toujours 0 aujourd'hui.
				 */
				uint32 FindCharacterPos(NkVec2f point) const;

				// ── Voie directe, conservee ───────────────────────────────────────────
				/**
				 * @fn Draw
				 * @brief Dessine le texte par l'ancienne voie : met la géométrie à jour, transforme chaque sommet par
				 *        GetTransform, puis soumet le tout à NkIRenderer2D::DrawVertices avec la page d'atlas de la
				 *        police.
				 * @param renderer Le moteur de rendu 2D qui dessine le texte.
				 */
				void Draw(NkIRenderer2D &renderer) const;

				// ── NkDrawable ────────────────────────────────────────────────────────
				/**
				 * @brief Compose sa transformation avec celle reçue, prend la page d'atlas de la police à sa taille
				 *        de caractère (NkFont::GetAtlasTexture), puis soumet deux triangles par glyphe à la cible ;
				 *        rien sans police ni glyphe.
				 * @param target La cible qui reçoit les sommets.
				 * @param states L'état de rendu reçu, composé avec celui du texte.
				 */
				void Draw(NkRenderTarget &target, const NkRenderStates &states) const override;

				// Internal: build vertex array for the current string
				/**
				 * @struct GlyphVertex
				 * @brief Les quatre sommets du quad d'un glyphe, en coordonnées locales : haut gauche, haut droit, bas
				 *        droit, bas gauche.
				 */
				struct GlyphVertex {
						NkVertex2D v[4]; ///< les quatre sommets du quad
				};

				/**
				 * @fn GetVertices
				 * @brief Donne les quads des glyphes, après mise à jour de la géométrie si le texte, la police, la
				 *        taille, le style ou l'espacement ont changé.
				 * @return Un quad par glyphe visible, en coordonnées locales ; vide tant qu'aucune police valide n'a
				 *         servi.
				 */
				const NkVector<GlyphVertex> &GetVertices() const;

			private:
				void EnsureGeometryUpdate() const;

				const NkFont *mFont = nullptr;
				NkVector<char> mString;
				uint32 mCharacterSize = 24;
				NkTextStyle mStyle = NkTextStyle::NK_TextStyle_Regular;
				float32 mLetterSpacing = 1.f;
				float32 mLineSpacing = 1.f;
				NkColor2D mFillColor = NkColor2D::White;
				NkColor2D mOutlineColor = NkColor2D::Black;
				float32 mOutlineThickness = 0.f;

				mutable bool mGeometryDirty = true;
				mutable NkVector<GlyphVertex> mVertices;
				mutable NkRect2f mBounds;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKSPRITE_H__
