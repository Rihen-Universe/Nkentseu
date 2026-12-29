// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKCONTEXTINFO_H__
#define __NKENTSEU_NKCANVAS_NKCONTEXTINFO_H__
/**
 * @file NkContextInfo.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Ce qu'un contexte graphique dit de lui-même une fois créé (GetInfo).
 * @ingroup CanvasModule
 */
// NkContextInfo.h — Infos runtime sur un contexte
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
			NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_None;
			const char *renderer = "";
			const char *vendor = "";
			const char *version = "";
			uint32 vramMB = 0;
			bool debugMode = false;
			bool computeSupported = false;
			uint32 maxTextureSize = 0;
			uint32 maxMSAASamples = 1;
			uint32 windowWidth = 0;
			uint32 windowHeight = 0;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKCONTEXTINFO_H__
