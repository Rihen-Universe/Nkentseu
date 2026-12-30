// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKGRAPHICSAPI_H__
#define __NKENTSEU_NKRHI_NKGRAPHICSAPI_H__
/**
 * @file NkGraphicsApi.h
 * @brief Nom lisible d'une API graphique (l'énumération NkGraphicsApi vient de NKEvent).
 * @ingroup RHIModule
 */
#include "NKEvent/NkGraphicsEvent.h"

namespace nkentseu {

	/**
	 * @fn NkGraphicsApiName
	 * @brief Donne le nom lisible d'une API graphique, pour les journaux et les menus.
	 * @param api API.
	 * @return « OpenGL », « Vulkan », « DirectX 12 »... ; « None » pour une valeur inconnue.
	 */
	inline const char *NkGraphicsApiName(NkGraphicsApi api) {
		switch (api) {
			case NkGraphicsApi::NK_GraphicsApi_OpenGL:
				return "OpenGL";
			case NkGraphicsApi::NK_GraphicsApi_OpenGLES:
				return "OpenGL ES";
			case NkGraphicsApi::NK_GraphicsApi_WebGL:
				return "WebGL";
			case NkGraphicsApi::NK_GraphicsApi_Vulkan:
				return "Vulkan";
			case NkGraphicsApi::NK_GraphicsApi_DX11:
				return "DirectX 11";
			case NkGraphicsApi::NK_GraphicsApi_DX12:
				return "DirectX 12";
			case NkGraphicsApi::NK_GraphicsApi_Metal:
				return "Metal";
			case NkGraphicsApi::NK_GraphicsApi_Software:
				return "Software";
			default:
				return "None";
		}
	}

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKGRAPHICSAPI_H__
