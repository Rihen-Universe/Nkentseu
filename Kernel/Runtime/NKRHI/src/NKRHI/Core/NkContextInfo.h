// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKCONTEXTINFO_H__
#define __NKENTSEU_NKRHI_NKCONTEXTINFO_H__
/**
 * @file NkContextInfo.h
 * @brief Informations d'exécution sur un périphérique ou un contexte du RHI.
 * @ingroup RHIModule
 */
// NkContextInfo.h - Infos runtime sur un device/contexte RHI
#include "NKRHI/Core/NkGraphicsApi.h"

namespace nkentseu {

	/**
	 * @struct NkContextInfo
	 * @brief Résumé d'un contexte : API, carte, mémoire vidéo, calcul, limites et taille de fenêtre.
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

#endif // __NKENTSEU_NKRHI_NKCONTEXTINFO_H__
