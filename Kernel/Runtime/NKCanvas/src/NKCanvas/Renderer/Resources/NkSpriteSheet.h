/**
 * @file NkSpriteSheet.h
 * @brief Une planche de sprites : des cases nommées dans une même image.
 * @details les rectangles d'une PLANCHE de dessins, nommés.
 *
 *          Une planche (« sprite sheet ») est une image qui contient plusieurs dessins.
 *          NkSprite sait déjà n'afficher qu'une partie d'une texture (SetTextureRect) :
 *          ce fichier ne refait pas cela. Il ne fait que CALCULER les rectangles et les
 *          NOMMER, pour qu'on écrive
 *              sprite.SetTextureRect(*planche.Find("Burger"));
 *          Deux façons d'obtenir les rectangles :
 *
 *          1. GRILLE RÉGULIÈRE (BuildGrid). L'image est découpée en `colonnes x lignes`
 *             cases égales, après retrait des marges de bord et des écarts entre cases.
 *             Pour la case (c, l), l'origine est
 *                 x = marginLeft + c * (largeurCase + ecartX),
 *                 y = marginTop   + l * (hauteurCase + ecartY),
 *             avec largeurCase = (imageWidth - marginLeft - marginRight
 *                                 - (colonnes - 1) * ecartX) / colonnes (division entière).
 *             Une planche réelle porte souvent, dans chaque case, autre chose que le
 *             dessin : une case à cocher, une étiquette. La « zone utile » (fractions de
 *             la case, entre 0 et 1) restreint le rectangle rendu au dessin seul :
 *                 rect = case.x + u.x * w, case.y + u.y * h, u.w * w, u.h * h.
 *
 *          2. DÉTECTION AUTOMATIQUE (BuildAuto), pour une planche sur FOND UNI sans
 *             grille régulière. On projette l'image sur l'axe vertical : une ligne est
 *             « occupée » si elle contient un pixel différent du fond (voir
 *             NkImagePalette::Spans). Les lignes occupées consécutives forment des
 *             BANDES ; dans chaque bande on recommence sur l'axe horizontal pour
 *             séparer les dessins côte à côte, puis on resserre le rectangle sur la
 *             hauteur réellement occupée. Les rectangles sont rendus ligne par ligne,
 *             de gauche à droite (ordre de lecture). Limite : deux dessins qui se
 *             chevauchent dans les deux projections ne se séparent pas.
 *
 *          Les noms sont attribués dans l'ordre de lecture (SetNames), ou un par un
 *          (Rename). Un nom absent s'appelle « case_<indice> ».
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKSPRITESHEET_H__
#define __NKENTSEU_NKCANVAS_NKSPRITESHEET_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NkRectangle.h"
#include "NKMath/NkColor.h"
#include "NKImage/Core/NkImage.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @struct NkSheetGrid
		 * @brief Parametres d'une planche en grille reguliere.
		 * @ingroup CanvasModule
		 */
		struct NkSheetGrid {
				int32 columns = 1; ///< Nombre de colonnes de la grille.
				int32 lines = 1; ///< Nombre de lignes de la grille.
				int32 marginLeft = 0, marginTop = 0, marginRight = 0, marginBottom = 0; ///< pixels
				int32 gapX = 0, gapY = 0;												///< pixels entre deux cases
				/// @brief Zone utile de chaque case, en fractions de la case (0..1).
				float32 usefulX = 0.f, usefulY = 0.f, usefulL = 1.f, usefulH = 1.f;
		};

		/**
		 * @struct NkSheetCell
		 * @brief Une case de la planche : son nom (47 caractères au plus) et son rectangle en pixels de l'image.
		 * @ingroup CanvasModule
		 */
		struct NkSheetCell {
				char name[48] = {0}; ///< Nom de la case.
				math::NkRect2i rect; ///< Rectangle de la case dans la texture.
		};

		/**
		 * @class NkSpriteSheet
		 * @brief Les rectangles nommés d'une planche de dessins (sprite sheet) : découpés en grille régulière ou
		 *        détectés sur fond uni, puis nommés, pour écrire sprite.SetTextureRect(*planche.Find("Burger")). Chaque
		 *        construction remplace les cases précédentes et les nomme « case_<indice> ».
		 * @ingroup CanvasModule
		 */
		class NkSpriteSheet {
			public:
				/**
				 * @fn BuildGrid
				 * @brief Decoupe en grille. Rend le nombre de rectangles (colonnes x lignes), 0 si invalide.
				 * @param imageWidth La largeur de l'image, en pixels.
				 * @param imageHeight La hauteur de l'image, en pixels.
				 * @param g Les paramètres de la grille : colonnes et lignes, marges, écarts, zone utile.
				 * @return Le nombre de cases (colonnes x lignes) ; 0 si la grille ou l'image est invalide, ou si une
				 *         case aurait une taille nulle.
				 */
				int32 BuildGrid(int32 imageWidth, int32 imageHeight, const NkSheetGrid &g);

				/**
				 * @fn BuildAuto
				 * @brief Detection sur fond uni (voir l'en-tete). `fond` : couleur du fond ;
				 * `tolerance` : ecart par canal tolere ; `gapMin` : lignes vides pour
				 * separer deux dessins ; `sizeMin` : plus petite bande retenue.
				 * @param image L'image de la planche.
				 * @param background La couleur du fond.
				 * @param tolerance L'écart toléré par canal pour qu'un pixel compte comme du fond.
				 * @param gapMin Le nombre de lignes (ou colonnes) vides qui sépare deux dessins.
				 * @param sizeMin La plus petite bande retenue, en pixels.
				 * @return Le nombre de dessins trouvés ; 0 si l'image n'est pas valide.
				 */
				int32 BuildAuto(const NkImage &image, const math::NkColor &background, int32 tolerance,
								int32 gapMin = 3, int32 sizeMin = 8);

				/**
				 * @fn Tighten
				 * @brief Resserre chaque rectangle sur les pixels occupes (autres que le fond) qu'il
				 * contient : retire les marges vides d'une zone utile trop genereuse.
				 * Un rectangle sans aucun pixel occupe est laisse tel quel.
				 * @param image L'image de la planche.
				 * @param background La couleur du fond.
				 * @param tolerance L'écart toléré par canal.
				 */
				void Tighten(const NkImage &image, const math::NkColor &background, int32 tolerance);

				/**
				 * @fn Extract
				 * @brief (07/11, 1.5.8) EXTRAIT la sous-image `indice` de `image` : copie du rectangle, FOND retire
				 *        (les pixels proches de `fond` ET reliés au bord par un
				 * chemin de pixels de fond deviennent transparents ; les blancs INTERIEURS a l'icone restent opaques),
				 *        puis recadrage serre sur le contenu (+1 pixel).
				 * Faux si l'indice est hors planche, le rectangle trop petit (< 2 pixels) ou la sous-image entierement
				 *        du fond. Vient de FoodHunt (SpriteSheet::Extract).
				 * @param image L'image de la planche.
				 * @param index L'indice de la case, dans l'ordre de lecture.
				 * @param background La couleur du fond.
				 * @param tolerance L'écart toléré par canal.
				 * @param out Reçoit la sous-image RGBA, fond rendu transparent et recadrée.
				 * @return Vrai si la sous-image est extraite.
				 */
				bool Extract(const NkImage &image, int32 index, const math::NkColor &background, int32 tolerance,
							 NkImage &out) const;

				/**
				 * @fn SetNames
				 * @brief Noms dans l'ordre de lecture : `noms[0]` pour le premier rectangle, etc.
				 * @param names Les noms, un par case dans l'ordre de lecture ; un nom nul donne un nom vide ; chaque
				 *             nom est coupé à 47 caractères.
				 * @param n Le nombre de noms ; les noms au-delà du nombre de cases sont ignorés.
				 */
				void SetNames(const char *const *names, int32 n);
				/**
				 * @fn Rename
				 * @brief Renomme une case.
				 * @param index L'indice de la case ; hors planche, rien ne change.
				 * @param name Le nouveau nom, coupé à 47 caractères ; nullptr donne un nom vide.
				 */
				void Rename(int32 index, const char *name);

				/**
				 * @fn Count
				 * @brief Le nombre de cases.
				 * @return Le nombre de cases de la planche.
				 */
				int32 Count() const noexcept {
					return static_cast<int32>(mCases.Size());
				}

				/**
				 * @fn Get
				 * @brief La case d'un indice.
				 * @param index L'indice de la case.
				 * @return La case, ou nullptr si l'indice est hors planche ; l'adresse change après une nouvelle
				 *         construction.
				 */
				const NkSheetCell *Get(int32 index) const noexcept;
				/**
				 * @fn Find
				 * @brief Rectangle d'un nom, nullptr s'il n'existe pas.
				 * @param name Le nom cherché, comparé à l'exact ; nullptr ne trouve rien.
				 * @return Le rectangle de la première case de ce nom, ou nullptr.
				 */
				const math::NkRect2i *Find(const char *name) const noexcept;

			private:
				void NameByDefault();
				NkVector<NkSheetCell> mCases;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKSPRITESHEET_H__
