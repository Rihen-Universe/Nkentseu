/**
 * @file NkCloudNoise.h
 * @brief Les trois champs de bruit, répétables sans couture, dont les nuages en volume tirent leur forme.
 * @details Calculés une fois sur le processeur (en fils), puis téléversés par NkVolumetricClouds :
 *            la forme    : gradient et cellules mêlés (le « Perlin-Worley » décrit par Schneider, 2015), en volume ;
 *            le détail   : des cellules fines, en volume, qui rongent les bords ;
 *            la météo    : où sont les nuages, et jusqu'où ils montent, vus de dessus.
 *          La forme et la météo sont ÉGALISÉES (chaque valeur devient son rang) : un seuil à 30 % y garde 30 % du
 * champ. Sans cela, la couverture demandée et la couverture obtenue n'auraient aucun rapport simple.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKCLOUDNOISE_H__
#define __NKENTSEU_NKRENDERER_NKCLOUDNOISE_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Une grille cubique d'octets RGBA et tous ses niveaux réduits, à la suite.
		struct NkCloudNoiseVolume {
				uint32 size = 0;		 ///< Côté du niveau 0, en texels (une puissance de deux).
				uint32 levels = 0;		 ///< Nombre de niveaux, jusqu'au texel unique.
				NkVector<uint8> texels;	 ///< Les niveaux à la suite, 4 octets par texel.
				NkVector<uint32> offset; ///< Début de chaque niveau dans `texels`, en octets.
		};

		/**
		 * @brief Calcule la forme des nuages : rouge = gradient et cellules mêlés, égalisé ; vert = cellules moyennes.
		 * @param size Côté du volume (64 ou 128).
		 * @param output Reçoit le volume et ses niveaux.
		 */
		void NkCloudBakeShape(uint32 size, NkCloudNoiseVolume &output);

		/**
		 * @brief Calcule le détail fin : rouge = trois octaves de cellules.
		 * @param size Côté du volume (32 ou 64).
		 * @param output Reçoit le volume et ses niveaux.
		 */
		void NkCloudBakeDetail(uint32 size, NkCloudNoiseVolume &output);

		/**
		 * @brief Calcule la météo : rouge = présence, égalisée ; vert = hauteur relative des sommets.
		 * @param size Côté de la carte.
		 * @param rgba Reçoit size x size texels de 4 octets.
		 */
		void NkCloudBakeWeather(uint32 size, NkVector<uint8> &rgba);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKCLOUDNOISE_H__
