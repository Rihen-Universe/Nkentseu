/**
 * @file NkExpliqueComposition.h
 * @brief du gabarit à la vidéo.
 * @details 1. EcrireListeAtelier : la liste que l'atelier de NKCraft rend (NK_ATELIER=<liste>) : un « objet » par groupe de
 *             scène, puis UNE vue « camera » par image, avec les « decaler » de l'instant. L'atelier écrit
 *             <travail>/rendus/s<groupe>_f<image>.png (le rendu de sortie de NKCraft, par notre moteur).
 *          2. Monter : chaque image de la vidéo est composée (le rendu 3D, ou le dégradé d'un plan sans scène ; la vignette ;
 *             les mots, les étiquettes, les pastilles, les cartes de code ; le fondu d'entrée d'un plan), puis encodée en
 *             H.264 dans un .mp4 par notre encodeur (NkH264Encoder). Les images composées peuvent aussi être écrites en PNG
 *             (pour un encodeur extérieur) et une planche de contrôle tirée.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKEXPLIQUE_NKEXPLIQUECOMPOSITION_H__
#define __NKENTSEU_NKEXPLIQUE_NKEXPLIQUECOMPOSITION_H__

#include "NkExplique2D.h"
#include "NkExpliqueGabarit.h"

namespace nkentseu {
	namespace explique {

		/// Le chemin du rendu 3D de l'image `image` (indice global) du groupe `groupe` dans le dossier de travail.
		void CheminRendu(const char *travail, int32 groupe, int32 image, char *out, usize cap);

		/// (24/12) Le bout du trait d'une étiquette (abscisse, pixels) : `px` le point projeté, `versX` le décalage
		/// écrit (pixels pour un petit côté de 1080), `u` l'échelle du format. Le trait raccourcit (16 px pour 1080 au
		/// plus court) pour que le texte, de largeur `largeurTexte`, tienne dans l'image de son côté.
		float32 BoutDuTrait(float32 px, float32 versX, float32 u, int32 largeurImage, float32 largeurTexte);

		/// (24/12, v2) Le genre de couleur du morceau d'une ligne de carte de code qui couvre l'octet `i` : 0 texte, 1
		/// mot-clé, 2 fonction, 3 nombre, 4 chaîne, 5 commentaire, 6 balise de documentation (« @brief »...), 7
		/// constante (un nom tout en capitales) ; -1 : `i` au-delà de la ligne. Une ligne de bloc (« /** », « * », « */
		/// ») est un commentaire dont seules les balises ressortent.
		int32 GenreDuCode(const char *ligne, usize i);

		/// Écrit <travail>/atelier.txt (la liste de l'atelier) et <travail>/atelier.env (les variables NK_ATELIER_* de
		/// la course, à « sourcer » dans un shell). `pas` > 1 : une vue toutes les `pas` images seulement (un aperçu
		/// rapide avant la course complète). Rend faux avec la raison dans `erreur`.
		bool EcrireListeAtelier(const Gabarit &g, const char *travail, NkString &erreur, int32 pas = 1);

		/// Les options du montage.
		struct OptionsMontage {
				bool sans3D = false; ///< les plans avec scène prennent le dégradé (essai de la composition seule)
				NkString images;	 ///< si non vide : chaque image composée y est écrite en PNG (img_00000.png)
				NkString planche;	 ///< si non vide : la planche de contrôle (12 images, 4 colonnes)
				bool encoder = true; ///< écrire le .mp4 (H.264, notre encodeur)
				int32 seule = -1;	 ///< >= 0 : ne composer que cette image (écrite dans `images`), sans encoder
		};

		/// Compose et encode toute la vidéo. Rend 0 si tout est écrit, 1 pour un gabarit inutilisable, 2 pour un échec
		/// d'entrée-sortie (une police, un rendu 3D manquant, l'encodeur).
		int32 Monter(const Gabarit &g, const char *travail, const OptionsMontage &o);

		/// Les polices et l'état d'un montage (les images gardées pour les fondus).
		struct Compositeur {
				const Gabarit *g = nullptr;
				Police texte, grasse, code;
				bool grasseSimulee =
					false; ///< la police grasse est la même que la police du texte : on épaissit le trait
				Image derniere, avantFondu;
				Image
					degrade; ///< (24/12) le fond 2D, qui remplace le fond uni du rendu 3D quand la scène n'a pas de sol
				int32 planCourant = -1;
				bool Ouvrir(const Gabarit &gab, NkString &erreur);
				/// Compose l'image `image` dans `im` (déjà créée à la taille du gabarit). `rendu3D` : le PNG de
				/// l'atelier (nullptr : le dégradé).
				bool Composer(int32 image, const char *rendu3D, Image &im);
		};

	} // namespace explique
} // namespace nkentseu

#endif // __NKENTSEU_NKEXPLIQUE_NKEXPLIQUECOMPOSITION_H__
