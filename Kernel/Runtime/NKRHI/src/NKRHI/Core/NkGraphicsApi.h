// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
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
			case NkGraphicsApi::NK_GFX_API_OPENGL:
				return "OpenGL";
			case NkGraphicsApi::NK_GFX_API_OPENGLES:
				return "OpenGL ES";
			case NkGraphicsApi::NK_GFX_API_WEBGL:
				return "WebGL";
			case NkGraphicsApi::NK_GFX_API_VULKAN:
				return "Vulkan";
			case NkGraphicsApi::NK_GFX_API_DX11:
				return "DirectX 11";
			case NkGraphicsApi::NK_GFX_API_DX12:
				return "DirectX 12";
			case NkGraphicsApi::NK_GFX_API_METAL:
				return "Metal";
			case NkGraphicsApi::NK_GFX_API_SOFTWARE:
				return "Software";
			default:
				return "None";
		}
	}

} // namespace nkentseu