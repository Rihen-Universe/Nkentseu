/**
 * @file NkRenderer2DTypes.h
 * @brief Les types du rendu 2D : couleur, vecteurs, rectangles, vue, sommet, modes de mélange, de redimensionnement et
 *        de primitive, compteurs.
 * @details Shared types for the NKRenderer 2D system
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKRENDERER2DTYPES_H__
#define __NKENTSEU_NKCANVAS_NKRENDERER2DTYPES_H__
#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace renderer {

		// ── Color (RGBA, 0-255) ──────────────────────────────────────────────────
		/**
		 * @typedef NkColor2D
		 * @brief La couleur RGBA du rendu 2D, 8 bits par canal : un alias de math::NkColor.
		 */
		using NkColor2D = math::NkColor;

		// ── 2D integer vector ────────────────────────────────────────────────────
		/**
		 * @typedef NkVec2i
		 * @brief Le vecteur 2D d'entiers (pixels) : un alias de math::NkVec2i.
		 */
		using NkVec2i = math::NkVec2i;

		// ── 2D float vector ──────────────────────────────────────────────────────
		/**
		 * @typedef NkVec2f
		 * @brief Le vecteur 2D de flottants (coordonnées du monde) : un alias de math::NkVec2f.
		 */
		using NkVec2f = math::NkVec2f;

		// ── Rectangles : noms canoniques domicilies dans NKMath, re-exportes ici ──
		// (cf. NKMath/NkRectangle.h : ce sont des types purement math). NkRect2i et
		// NkRect2f restent identiques a math::NkIntRect / NkFloatRect (meme NkRectT).
		/**
		 * @typedef NkRect2i
		 * @brief Le rectangle en entiers 32 bits (découpe, fenêtre d'affichage, interface) : un alias de
		 *        math::NkRect2i.
		 */
		using NkRect2i = math::NkRect2i; // int32 : clip, viewport, UI
		/**
		 * @typedef NkRect2f
		 * @brief Le rectangle en flottants 32 bits (géométrie 2D) : un alias de math::NkRect2f.
		 */
		using NkRect2f = math::NkRect2f; // float32 : geometrie 2D
		/**
		 * @typedef NkRect2u
		 * @brief Le rectangle en entiers non signés 32 bits : un alias de math::NkRect2u.
		 */
		using NkRect2u = math::NkRect2u; // uint32
		/**
		 * @typedef NkRect2d
		 * @brief Le rectangle en flottants 64 bits : un alias de math::NkRect2d.
		 */
		using NkRect2d = math::NkRect2d; // float64

		// ── 2D transform (position, rotation in radians, scale, origin) ──────────
		/**
		 * @struct NkTransform2D
		 * @brief Une transformation 2D simple : position, rotation en radians, échelle et pivot (origin) en coordonnées
		 *        locales.
		 * @ingroup CanvasModule
		 */
		struct NkTransform2D {
				NkVec2f position = {0.f, 0.f}; ///< Position.
				float32 rotation = 0.f; ///< radians
				NkVec2f scale = {1.f, 1.f}; ///< Facteurs d'échelle.
				NkVec2f origin = {0.f, 0.f}; ///< pivot point (local coords)

				// Returns a 4x4 (column-major, but we store as float[16]) matrix
				// compatible with standard OpenGL/Vulkan/DX uniform layouts.
				/**
				 * @fn ToMatrix4
				 * @brief Écrit la matrice 4x4 de la transformation, rangée par colonnes : translation(position) x
				 *        rotation x échelle x translation(-origin).
				 * @param out Le tableau de 16 flottants qui reçoit la matrice (m[colonne * 4 + ligne]).
				 */
				void ToMatrix4(float32 out[16]) const;
		};

		// ── View (2D camera orthographic) ────────────────────────────────────────
		/**
		 * @struct NkView2D
		 * @brief La caméra orthographique 2D : le centre et la taille de la zone visible, en coordonnées du monde, et
		 *        une rotation en radians. L'axe Y descend.
		 * @ingroup CanvasModule
		 */
		struct NkView2D {
				NkVec2f center = {0.f, 0.f};   ///< center of view in world coords
				NkVec2f size = {800.f, 600.f}; ///< visible area
				float32 rotation = 0.f; ///< Angle de rotation de la vue.

				/**
				 * @fn ToProjectionMatrix
				 * @brief Écrit la projection orthographique de la vue, rangée par colonnes : la zone visible va sur
				 *        [-1, 1] en X et en Y, le haut de la vue (center.y - size.y / 2) en haut de l'écran ; la
				 *        rotation tourne les axes de la projection ; Z reste inchangé.
				 * @param out Le tableau de 16 flottants qui reçoit la matrice (m[colonne * 4 + ligne]).
				 */
				void ToProjectionMatrix(float32 out[16]) const;
		};

		// ── Politique de redimensionnement ───────────────────────────────────────
		// Que devient l'image quand la fenetre change de taille ? Il y a cinq
		// reponses possibles, plus le refus de repondre, et le moteur ne doit pas
		// choisir en silence : le choix change le jeu. Suivre la fenetre donne au
		// joueur au grand ecran un champ de vision plus large, ce qui est un
		// avantage deloyal en competitif ; etirer est equitable et laid ; les
		// bandes noires sont equitables et honnetes.
		//
		// Les trois politiques d'ajustement travaillent par rapport a une TAILLE
		// DE REFERENCE (design size) : la resolution pour laquelle le jeu est
		// dessine. Sans elle, il n'y a rien a ajuster.
		/**
		 * @enum NkResizePolicy
		 * @brief Ce que devient l'image quand la fenêtre change de taille : suivre la fenêtre (défaut), étirer, ajuster
		 *        avec bandes, ajuster en rognant, agrandir d'un facteur entier, ou laisser l'application décider. Les
		 *        politiques d'ajustement travaillent par rapport à une taille de référence (design size).
		 * @ingroup CanvasModule
		 */
		enum class NkResizePolicy : uint8 {
			/**
			 * @brief Un pixel reste un pixel : la vue grandit avec la fenetre et l'on
			 * VOIT PLUS DE MONDE. Aucune deformation, aucune bande.
			 * C'est le comportement historique de Nkentseu, et le defaut.
			 */
			NK_ResizePolicy_Follow_Window = 0,

			/**
			 * @brief Le meme rectangle de monde remplit toute la fenetre : l'image
			 * GRANDIT, et se DEFORME si le rapport largeur/hauteur a change.
			 * C'est le defaut de SFML.
			 */
			NK_ResizePolicy_Stretch,

			/**
			 * @brief Rapport conserve, tout le monde de reference reste visible, et
			 * des BANDES apparaissent sur deux cotes. Les bandes prennent la
			 * couleur du dernier Clear, qui couvre tout le framebuffer.
			 */
			NK_ResizePolicy_Fit_Letterbox,

			/**
			 * @brief Rapport conserve, la fenetre est entierement remplie, et l'on
			 * PERD les bords sur l'axe le plus long.
			 */
			NK_ResizePolicy_Fit_Crop,

			/**
			 * @brief Comme NK_ResizePolicy_Fit_Letterbox, mais l'agrandissement est arrondi a
			 * l'entier inferieur : chaque pixel de reference occupe un carre
			 * entier de pixels ecran. Indispensable au pixel art, ou un
			 * agrandissement fractionnaire fait baver les bords.
			 * Si la fenetre est plus petite que la reference, l'entier vaudrait
			 * zero : on retombe alors sur l'ajustement exact, faute de mieux.
			 */
			NK_ResizePolicy_Integer_Scale,

			/**
			 * @brief Le moteur ne touche a rien : ni la vue, ni le viewport. A vous
			 * d'appeler SetView et SetViewport dans votre reponse au
			 * redimensionnement.
			 * ATTENTION : sans viewport a jour, le rendu reste CLIPPE a
			 * l'ancienne zone. C'est le prix du controle total.
			 */
			NK_ResizePolicy_Manual,
		};

		/**
		 * @fn NkResizePolicyName
		 * @brief Nom lisible d'une politique, pour les journaux et les rapports.
		 * @param p La politique à nommer.
		 * @return « FollowWindow », « Stretch », « FitLetterbox », « FitCrop », « IntegerScale » ou « Manual » ; «
		 *         Inconnu » pour une valeur hors de l'énumération. Une chaîne statique.
		 */
		inline const char *NkResizePolicyName(NkResizePolicy p) noexcept {
			switch (p) {
				case NkResizePolicy::NK_ResizePolicy_Follow_Window:
					return "FollowWindow";
				case NkResizePolicy::NK_ResizePolicy_Stretch:
					return "Stretch";
				case NkResizePolicy::NK_ResizePolicy_Fit_Letterbox:
					return "FitLetterbox";
				case NkResizePolicy::NK_ResizePolicy_Fit_Crop:
					return "FitCrop";
				case NkResizePolicy::NK_ResizePolicy_Integer_Scale:
					return "IntegerScale";
				case NkResizePolicy::NK_ResizePolicy_Manual:
					return "Manual";
			}
			return "Inconnu";
		}

		// ── Blending mode ────────────────────────────────────────────────────────
		/**
		 * @enum NkBlendMode
		 * @brief Le mode de mélange d'un dessin : alpha, addition, multiplication, aucun (remplacement), et depuis le
		 *        04/09/2026 écran, assombrir, éclaircir et addition pure, ceux que l'état de mélange du GPU donne sans
		 *        lire la destination. Un backend qui ne connaît pas un mode peint en alpha.
		 * @ingroup CanvasModule
		 */
		enum class NkBlendMode : uint8 {
			NK_BlendMode_Alpha,	   ///< standard alpha blending (premul src, 1-src_alpha dst)
			NK_BlendMode_Add,	   ///< additive (fire, glow effects)
			NK_BlendMode_Multiply, ///< multiply (shadows)
			NK_BlendMode_None,	   ///< no blending (overwrite)
			// ── AJOUT ADDITIF DU 2026-09-04 (modes de fusion de NkUIDesign) : ce que
			//    l'etat de melange du GPU donne EXACTEMENT, sans lire la destination.
			//    Appendus apres NK_BlendMode_None : rien d'existant ne change de numero. Un
			//    dorsal qui ne les connait pas (branche par defaut) peint en alpha.
			NK_BlendMode_Screen,	   ///< 1 - (1-s)(1-d) : ONE / ONE_MINUS_SRC_COLOR
			NK_BlendMode_Darken,	   ///< min(s, d)      : equation MIN
			NK_BlendMode_Lighten,	   ///< max(s, d)      : equation MAX
			NK_BlendMode_Plus_Lighter, ///< s + d          : ONE / ONE
		};

		// ── Primitive type ───────────────────────────────────────────────────────
		// Type de primitive consommee par NkVertexArray et le backend.
		// Calque SFML : POINTS, LINES, LINE_STRIP, TRIANGLES, TRIANGLE_STRIP,
		// TRIANGLE_FAN. Pas de QUADS : les quads sont decomposes en 2 triangles
		// par le batcher (compatible cross-API : Vulkan/DX/Metal n'ont pas de
		// QUADS natif).
		/**
		 * @enum NkPrimitiveType
		 * @brief Le type de primitive d'un tableau de sommets : points, lignes, ligne brisée, triangles, bande de
		 *        triangles, éventail de triangles. Pas de quadrilatères : ils sont découpés en deux triangles.
		 * @ingroup CanvasModule
		 */
		enum class NkPrimitiveType : uint8 {
			NK_PrimitiveType_Points = 0, ///< Points isolés.
			NK_PrimitiveType_Lines = 1, ///< Segments deux à deux.
			NK_PrimitiveType_Line_Strip = 2, ///< Ligne brisée.
			NK_PrimitiveType_Triangles = 3, ///< Triangles trois à trois.
			NK_PrimitiveType_Triangle_Strip = 4, ///< Bande de triangles.
			NK_PrimitiveType_Triangle_Fan = 5, ///< Éventail de triangles.
		};

		// ── Vertex for 2D rendering ──────────────────────────────────────────────
		/**
		 * @struct NkVertex2D
		 * @brief Le sommet 2D envoyé au GPU : position (x, y), coordonnées de texture (u, v) et couleur RGBA sur 8 bits
		 *        par canal.
		 * @ingroup CanvasModule
		 */
		struct NkVertex2D {
				float32 x, y;	  ///< position
				float32 u, v;	  ///< texture coords
				uint8 r, g, b, a; ///< color
		};

		// Alias SFML-friendly : NkVertex (sans le « 2D ») pour les nouvelles APIs.
		// NkVertex2D est conserve comme nom canonique du POD pour la compat des
		// sous-systemes existants (NkIRenderer2D::DrawVertices, batchers, etc.).
		/**
		 * @typedef NkVertex
		 * @brief Un autre nom de NkVertex2D, sans le « 2D », pour les nouvelles API.
		 */
		using NkVertex = NkVertex2D;

		// ── Render stats (per frame) ─────────────────────────────────────────────
		/**
		 * @struct NkRenderStats2D
		 * @brief Les compteurs d'une trame du moteur 2D : appels de dessin, sommets, indices, changements de texture,
		 *        envois au backend (vidages) et tampons neufs demandés au pilote.
		 * @ingroup CanvasModule
		 */
		struct NkRenderStats2D {
				uint32 drawCalls = 0; ///< Nombre d'appels de dessin.
				uint32 vertexCount = 0; ///< Nombre de sommets.
				uint32 indexCount = 0; ///< Nombre d'indices.
				uint32 textureSwap = 0; ///< Nombre de changements de texture.
				uint32 flushes = 0;	   ///< les ENVOIS au dorsal (un par vidage du lot ; drawCalls compte les groupes)
				uint32 newBuffers = 0; ///< les tampons NEUFS demandes au pilote pour ces envois (compte par DirectX 11)
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKRENDERER2DTYPES_H__
