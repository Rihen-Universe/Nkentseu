/**
 * @file NkContextInfo.h
 * @brief Informations d'exécution sur un périphérique ou un contexte du RHI.
 * @details Infos runtime sur un device/contexte RHI
 * @ingroup RHIModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKCONTEXTINFO_H__
#define __NKENTSEU_NKRHI_NKCONTEXTINFO_H__
#include "NKRHI/Core/NkGraphicsApi.h"

namespace nkentseu {

	/**
	 * @struct NkContextInfo
	 * @brief Résumé d'un contexte : API, carte, mémoire vidéo, calcul, limites et taille de fenêtre.
	 */
	struct NkContextInfo {
			NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_None; ///< API graphique du contexte
			const char *renderer = ""; ///< nom de la carte, tel que le pilote le donne
			const char *vendor = ""; ///< nom du fabricant, tel que le pilote le donne
			const char *version = ""; ///< version de l'API ou du pilote
			uint32 vramMB = 0; ///< mémoire vidéo, en mégaoctets ; 0 si inconnue
			bool debugMode = false; ///< vrai si le contexte est en mode de débogage
			bool computeSupported = false; ///< vrai si les nuanceurs de calcul sont disponibles
			uint32 maxTextureSize = 0; ///< côté maximal d'une texture, en texels
			uint32 maxMSAASamples = 1; ///< nombre maximal d'échantillons d'anticrénelage
			uint32 windowWidth = 0; ///< largeur de la fenêtre, en pixels
			uint32 windowHeight = 0; ///< hauteur de la fenêtre, en pixels
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKCONTEXTINFO_H__
