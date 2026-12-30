/**
 * @file NkImagePalette.h
 * @brief Palette, fond et bandes occupées d'une image 8 bits.
 * @ingroup NKImage
 *
 *          Quatre outils, tous sur le même modèle : l'image est lue pixel par pixel,
 *          sans aucune dépendance en dehors de NkImage.
 *
 *            Quantize         réduit l'image à k couleurs (k-means) : l'allure « pixel art »
 *                             d'un aliment photographié.
 *            EstimateBg       devine la couleur de fond : médiane des pixels du bord.
 *            RemoveBackground rend transparent le fond relié au bord de l'image.
 *            Spans            bandes occupées : sur quelles lignes (ou colonnes) l'image
 *                             contient autre chose que le fond ; sert à découper une planche
 *                             de dessins en cases (voir NkSpriteSheet).
 *
 *          Les pixels sont lus en RGB (3 premiers canaux) et, s'il existe, en alpha
 *          (dernier canal) : Gray8 est traité comme R = G = B.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKIMAGEPALETTE_H__
#define __NKENTSEU_NKIMAGE_NKIMAGEPALETTE_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NkColor.h"
#include "NKMath/NkRectangle.h"
#include "NKImage/Core/NkImage.h"

namespace nkentseu {

	/**
	 * @struct NkImageSpan
	 * @brief Intervalle [start, end[ de lignes ou de colonnes, en pixels.
	 */
	struct NkImageSpan {
			int32 start = 0; ///< Début de l'intervalle, inclus
			int32 end = 0; ///< exclu
	};

	/**
	 * @enum NkImageAxis
	 * @brief Axe de projection pour Spans.
	 */
	enum class NkImageAxis : uint8 {
		NK_ImageAxis_Rows,	 ///< bandes de lignes (découpe en hauteur)
		NK_ImageAxis_Columns ///< bandes de colonnes (découpe en largeur)
	};

	/**
	 * @class NkImagePalette
	 * @brief Outils de palette sur une image 8 bits : réduction à k couleurs, couleur de fond, effacement du fond,
	 * bandes occupées.
	 *
	 * Fonctions statiques sans état partagé : plusieurs fils peuvent les appeler, chacun sur ses propres images. Les
	 * images HDR sont refusées.
	 */
	class NKENTSEU_IMAGE_API NkImagePalette {
		public:
			/**
			 * @fn Quantize
			 * @brief Quantification par k-means (k <= 64, pixels d'alpha >= 128 seulement).
			 *
			 * Problème : trouver k couleurs c_1..c_k qui minimisent la somme, sur les
			 * pixels p, de la distance au carré au centre le plus proche,
			 *     J = somme_p  min_j || p - c_j ||^2 .
			 * Algorithme de Lloyd (1982), répété jusqu'à stabilité ou `iterations` :
			 *   1. affectation : chaque pixel va au centre le plus proche ;
			 *   2. mise à jour : chaque centre devient la moyenne de ses pixels.
			 * J ne peut que décroître à chaque tour : l'algorithme converge, vers un
			 * minimum LOCAL, qui dépend de l'initialisation. Initialisation choisie :
			 * premier centre tiré par un NkLcg32 de graine `seed` (rejouable), puis
			 * chaque centre suivant est le pixel le plus éloigné des centres déjà
			 * posés (« maximin ») : les couleurs rares mais distinctes ne sont pas
			 * absorbées. Au plus 65 536 pixels sont échantillonnés (pas régulier).
			 * `output` reçoit l'image dont chaque pixel opaque est remplacé par son
			 * centre ; l'alpha est conservé. `palette` (facultatif) reçoit les centres.
			 * @param source Image 8 bits à réduire, non modifiée.
			 * @param k Nombre de couleurs voulu, de 1 à 64.
			 * @param output Reçoit l'image réduite.
			 * @param palette Si non nul, reçoit les k couleurs trouvées.
			 * @param seed Graine du tirage du premier centre : même graine, même résultat.
			 * @param iterations Nombre maximal de tours de l'algorithme de Lloyd.
			 * @return false si l'image est invalide ou HDR, si k sort de [1, 64] ou si aucun pixel n'est opaque ;
			 *         true sinon.
			 */
			static bool Quantize(const NkImage &source, int32 k, NkImage &output,
								 NkVector<math::NkColor> *palette = nullptr, uint32 seed = 1u, int32 iterations = 12);

			/**
			 * @fn EstimateBg
			 * @brief Couleur de fond : médiane, canal par canal, des pixels du bord de l'image.
			 * @param image Image 8 bits à examiner.
			 * @return La couleur estimée ; blanc opaque si l'image est invalide ou HDR.
			 */
			static math::NkColor EstimateBg(const NkImage &image);

			/**
			 * @fn RemoveBackground
			 * @brief Rend transparents les pixels proches de `background` (écart maximal par canal
			 * <= tolerance) ET reliés au bord par un chemin de pixels du même type
			 * (remplissage par diffusion, 4 voisins). Un blanc à l'INTÉRIEUR du dessin
			 * (une assiette, un œil) reste donc opaque. L'image doit avoir un alpha ;
			 * sinon elle est convertie en RGBA32.
			 * @param image Image modifiée sur place (convertie en RGBA32 si elle ne l'est pas).
			 * @param background Couleur du fond, par exemple rendue par EstimateBg().
			 * @param tolerance Écart maximal par canal, de 0 à 255, pour qu'un pixel compte comme fond.
			 * @return Le nombre de pixels effacés ; 0 si l'image est invalide, HDR ou ne peut pas être convertie.
			 */
			static int32 RemoveBackground(NkImage &image, const math::NkColor &background, int32 tolerance);

			/**
			 * @fn Spans
			 * @brief Bandes occupées. Un pixel est « occupé » s'il est opaque (alpha >= 128)
			 * et plus loin que `tolerance` du fond. Chaque ligne (axe NK_ImageAxis_Rows) ou
			 * colonne est occupée si elle contient un pixel occupé dans `zone`
			 * (image entière si nullptr). Des lignes occupées consécutives forment une
			 * bande ; deux bandes séparées par moins de `gapMin` lignes vides sont
			 * fusionnées (un dessin à trous reste d'un seul tenant) ; une bande de
			 * moins de `sizeMin` lignes est ignorée (poussière, filigrane fin).
			 * Les positions rendues sont dans le repère de l'image entière.
			 * @param image Image 8 bits à examiner.
			 * @param background Couleur du fond.
			 * @param tolerance Écart maximal par canal pour qu'un pixel compte comme fond.
			 * @param axis NK_ImageAxis_Rows pour des bandes de lignes, NK_ImageAxis_Columns pour des bandes de
			 * colonnes.
			 * @param output Reçoit les bandes, de haut en bas ou de gauche à droite ; son contenu précédent est effacé.
			 * @param gapMin Nombre minimal de lignes vides qui séparent deux bandes.
			 * @param sizeMin Épaisseur minimale d'une bande gardée, en lignes ou colonnes.
			 * @param zone Rectangle de recherche, ou nullptr pour toute l'image.
			 */
			static void Spans(const NkImage &image, const math::NkColor &background, int32 tolerance, NkImageAxis axis,
							  NkVector<NkImageSpan> &output, int32 gapMin = 1, int32 sizeMin = 1,
							  const math::NkIntRect *zone = nullptr);
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKIMAGEPALETTE_H__
