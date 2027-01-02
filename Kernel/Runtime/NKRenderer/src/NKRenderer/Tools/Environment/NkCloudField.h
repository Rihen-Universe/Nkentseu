/**
 * @file NkCloudField.h
 * @brief Les nuages en volume marchés sur le processeur : ce que la SCÈNE reçoit d'eux (ambiance, reflets, soleil voilé).
 * @details Le ciel que l'on voit est calculé par la carte (clouds.frag.nksl). L'ambiance et les reflets, eux, viennent de
 *          cubes calculés par NkEnvironmentSystem : ce fichier leur donne le même champ de nuages, au relief moyen (ni
 *          cellules fines ni liseré du soleil, invisibles à cette définition). Les formules sont celles du nuanceur : une
 *          retouche de l'un se reporte dans l'autre.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKCLOUDFIELD_H__
#define __NKENTSEU_NKRENDERER_NKCLOUDFIELD_H__

#include "NKRenderer/Tools/Environment/NkCloudNoise.h"
#include "NKRenderer/Tools/Environment/NkVolumetricClouds.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Ce que les nuages font à la lumière de la scène, en moyenne autour de la caméra.
		struct NkCloudSceneLight {
				bool known = false;					///< Faux : aucun nuage, ou pas encore calculé.
				float32 sunPass = 1.f;				///< Part du soleil qui atteint le sol, de 0 à 1.
				NkVec3f hazeRatio = {1.f, 1.f, 1.f}; ///< Ciel bas sous les nuages, divisé par le ciel bas dégagé.
				float32 groundRatio = 1.f; ///< Lumière reçue par le sol, divisée par celle d'un ciel dégagé.
		};

		/**
		 * @brief L'effet des nuages sur la scène affichée : un seul état pour le processus, comme NkSceneClouds().
		 * @return Une référence, écrite par NkEnvironmentSystem sur le fil de l'image.
		 */
		NkCloudSceneLight &NkSceneCloudLight();

		/// @brief Le champ de nuages d'un instant, lisible par plusieurs fils à la fois une fois préparé.
		class NkCloudField {
			public:
				/**
				 * @brief Garde une copie réduite des bruits déjà calculés pour la carte.
				 * @param shape La forme et ses niveaux.
				 * @param weather La météo, 4 octets par texel.
				 * @param weatherSize Côté de la météo.
				 */
				static void KeepNoise(const NkCloudNoiseVolume &shape, const NkVector<uint8> &weather,
									  uint32 weatherSize);

				/// @brief Dit si les bruits sont là : avant la première image de nuages, il n'y a rien à marcher.
				/// @return Vrai si Prepare est possible.
				static bool Ready();

				/**
				 * @brief Fixe les nuages, le ciel, l'instant et le lieu.
				 * @param volume Les nuages.
				 * @param sky Le ciel qui les éclaire.
				 * @param time Temps de la scène, en secondes.
				 * @param eye Position de la caméra, en mètres.
				 */
				void Prepare(const NkCloudVolume &volume, const NkSkyParams &sky, float32 time, const NkVec3f &eye);

				/**
				 * @brief Marche un rayon depuis la caméra.
				 * @param direction Direction unitaire, Y en haut.
				 * @return xyz = lumière des nuages, w = part du ciel qui passe (1 sous l'horizon).
				 */
				NkVec4f March(const NkVec3f &direction) const;

				/// @brief La part du soleil qui atteint le sol, en moyenne sur six kilomètres autour de la caméra.
				/// @return De 0 à 1.
				float32 SunPass() const;

				/// @brief L'éclairement du soleil sur un plan horizontal au-dessus des nuages, en unités du ciel.
				/// @return La luminance de cet éclairement.
				float32 SunOnGround() const;

			private:
				NkVec2f Density(const NkVec3f &p, float32 heightFraction) const;
				float32 SunDepth(const NkVec3f &p) const;
				float32 Height(const NkVec3f &fromEye) const;
				float32 Reach(float32 dirY, float32 target) const;

				NkVolumetricClouds mSource; ///< Ne sert qu'à remplir le bloc : aucun périphérique.
				NkVolumetricClouds::Block mBlock{};
				float32 mClosed = 0.f;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKCLOUDFIELD_H__
