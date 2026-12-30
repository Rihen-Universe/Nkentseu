/**
 * @file NkExplique2D.h
 * @brief la peinture 2D d'une image de la vidéo, par le processeur.
 * @details Une image RVB 8 bits et les gestes qu'il faut pour le style des vidéos explicatives : un fond en dégradé, une
 *          vignette, des rectangles (pleins, en cadre, arrondis), des traits fins, des disques, du texte (NKFont, police Inter
 *          embarquée, Cousine embarquée ou un fichier .ttf/.otf), la pose d'une image PNG (le rendu 3D de l'atelier) et le
 *          fondu de deux images. Toutes les formes ont un bord adouci sur un pixel (couverture analytique). Sans GPU.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKEXPLIQUE_NKEXPLIQUE2D_H__
#define __NKENTSEU_NKEXPLIQUE_NKEXPLIQUE2D_H__

#include "NkExpliqueGabarit.h"

#include "NKFont/Core/NkFontParser.h"

namespace nkentseu {
	namespace explique {

		/// Une image RVB 8 bits, ligne après ligne, sans bourrage.
		struct Image {
				int32 l = 0, h = 0;
				NkVector<uint8> px;
				void Creer(int32 largeur, int32 hauteur);

				uint8 *P(int32 x, int32 y) {
					return &px[(usize)((y * l + x) * 3)];
				}

				const uint8 *P(int32 x, int32 y) const {
					return &px[(usize)((y * l + x) * 3)];
				}
		};

		/// Une police chargée : « inter » et « cousine » sont embarquées dans NKFont, tout autre nom est un fichier.
		struct Police {
				nkfont::NkFontFaceInfo info{};
				NkVector<nk_uint8> fichier;
				nkft_uint8 *embarquee = nullptr;
				bool ok = false;
				Police() = default;
				Police(const Police &) = delete;
				Police &operator=(const Police &) = delete;
				~Police();
		};

		bool ChargerPolice(Police &p, const char *nom);

		/// La largeur (px) d'un texte UTF-8 à la taille `taille` (hauteur de ligne en px), crénage compris.
		float32 LargeurTexte(const Police &p, float32 taille, const char *texte);

		/// L'ascendante et la descendante (px, la descendante est négative) à la taille `taille`.
		void Hauteurs(const Police &p, float32 taille, float32 &asc, float32 &desc);

		/// Peint un texte : `x` le bord gauche, `base` la ligne de base. `graisse` (px) épaissit le trait.
		void PeindreTexte(Image &im, const Police &p, float32 taille, float32 x, float32 base, const char *texte,
						  Couleur c, float32 opacite, int32 graisse = 0);

		/// Le fond : un dégradé vertical, du haut vers le bas.
		void Degrade(Image &im, Couleur haut, Couleur bas);

		/// Assombrit les bords (force 0 : rien ; 1 : les coins vont au noir).
		void Vignette(Image &im, float32 force);

		/// Un rectangle plein [x0, x1] x [y0, y1].
		void Remplir(Image &im, float32 x0, float32 y0, float32 x1, float32 y1, Couleur c, float32 opacite);

		/// Le contour d'un rectangle, d'épaisseur `ep`, posé à l'intérieur du rectangle.
		void Cadre(Image &im, float32 x0, float32 y0, float32 x1, float32 y1, float32 ep, Couleur c, float32 opacite);

		/// Un rectangle arrondi : un fond (opacité `opFond`) puis un trait intérieur d'épaisseur `epTrait` (0 : aucun).
		void RectangleArrondi(Image &im, float32 x0, float32 y0, float32 x1, float32 y1, float32 rayon, Couleur fond,
							  float32 opFond, Couleur trait, float32 epTrait, float32 opacite);

		/// Un trait de (xa, ya) à (xb, yb), d'épaisseur `ep`, bouts arrondis.
		void Trait(Image &im, float32 xa, float32 ya, float32 xb, float32 yb, float32 ep, Couleur c, float32 opacite);

		/// Un disque plein.
		void Disque(Image &im, float32 cx, float32 cy, float32 r, Couleur c, float32 opacite);

		/// Pose une image PNG de la même taille (le rendu 3D) : elle remplace le contenu. Rend faux si elle est
		/// illisible ou d'une autre taille.
		bool PoserPng(Image &im, const char *chemin);

		/// Mélange `avant` dans `im` avec le poids `poidsAvant` (1 : seulement `avant`).
		void Fondu(Image &im, const Image &avant, float32 poidsAvant);

		/// Écrit l'image en PNG.
		bool EcrirePng(const Image &im, const char *chemin);

		/// Réduit `src` dans un rectangle de `dst` (moyenne des pixels couverts) : la planche de contrôle.
		void Reduire(const Image &src, Image &dst, int32 x0, int32 y0, int32 l, int32 h);

	} // namespace explique
} // namespace nkentseu

#endif // __NKENTSEU_NKEXPLIQUE_NKEXPLIQUE2D_H__
