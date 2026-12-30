/**
 * @file NkContextInfo.h
 * @brief Ce qu'un contexte graphique dit de lui-même une fois créé (GetInfo).
 * @details Infos runtime sur un contexte
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKCONTEXTINFO_H__
#define __NKENTSEU_NKCANVAS_NKCONTEXTINFO_H__
#include "NkGraphicsApi.h"

namespace nkentseu {

	/**
	 * @struct NkContextInfo
	 * @brief Ce qu'un contexte graphique dit de lui-même (GetInfo) : API, carte, fabricant, version, mémoire vidéo,
	 *        limites, taille de la fenêtre. maxMSAASamples n'est rempli par aucun backend (il reste à 1) ; vramMB ne
	 *        l'est ni par OpenGL ni par le logiciel (il reste à 0).
	 * @ingroup CanvasModule
	 */
	struct NkContextInfo {
			NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_None; ///< Interface graphique du contexte.
			const char *renderer = ""; ///< Nom du processeur graphique ou du moteur de rendu.
			const char *vendor = ""; ///< Nom du fabricant.
			const char *version = ""; ///< Version de l'interface graphique.
			uint32 vramMB = 0; ///< Mémoire vidéo, en mégaoctets.
			bool debugMode = false; ///< Vrai si le mode de débogage est actif.
			bool computeSupported = false; ///< Vrai si le calcul est pris en charge.
			uint32 maxTextureSize = 0; ///< Taille maximale d'une texture, en pixels.
			uint32 maxMSAASamples = 1; ///< Nombre maximal d'échantillons d'anticrénelage.
			uint32 windowWidth = 0; ///< Largeur de la fenêtre.
			uint32 windowHeight = 0; ///< Hauteur de la fenêtre.
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKCONTEXTINFO_H__
