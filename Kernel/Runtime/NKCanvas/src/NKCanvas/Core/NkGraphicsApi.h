// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKGRAPHICSAPI_H__
#define __NKENTSEU_NKCANVAS_NKGRAPHICSAPI_H__
/**
 * @file NkGraphicsApi.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le nom lisible d'une API graphique (NkGraphicsApiName) et sa disponibilité sur la plateforme de construction
 *        (NkGraphicsApiIsAvailable).
 * @ingroup CanvasModule
 */
/**
 * @defgroup CanvasModule Module NKCanvas
 * @brief Rendu 2D à la manière de SFML sur OpenGL (et OpenGL ES, WebGL), Vulkan, Direct3D 11, Direct3D 12, Metal et
 *        un rendu logiciel : contextes graphiques et de calcul, moteurs de rendu 2D, formes, sprites, textes,
 *        textures, cibles de rendu (fenêtre, texture hors écran).
 * @ingroup FrameworkModules
 * @note Le guide d'utilisation est USAGE.md, à la racine du module.
 */
// NkGraphicsApi.h
#include "NKEvent/NkGraphicsEvent.h"

#if !defined(NKENTSEU_ENABLE_VULKAN_BACKEND)
#define NKENTSEU_ENABLE_VULKAN_BACKEND 1
#endif

namespace nkentseu {

	/**
	 * @fn NkGraphicsApiName
	 * @brief Le nom lisible d'une API graphique.
	 * @param api L'API.
	 * @return Une chaîne statique : "OpenGL", "OpenGL ES", "WebGL", "Vulkan", "DirectX 11", "DirectX 12", "Metal",
	 *         "Software", ou "None" pour toute autre valeur.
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

	/**
	 * @fn NkGraphicsApiIsAvailable
	 * @brief Dit si une API a un backend sur la plateforme de compilation : Windows (OpenGL, DirectX 11 et 12), macOS
	 *        (OpenGL, Metal), iOS (OpenGL ES, Metal), Android (OpenGL ES), Emscripten (WebGL), autres (OpenGL) ; le
	 *        logiciel partout ; Vulkan partout sauf Emscripten si NKENTSEU_ENABLE_VULKAN_BACKEND vaut 1.
	 * @param api L'API.
	 * @return Vrai si un backend existe pour cette API sur cette plateforme ; faux sinon.
	 */
	inline bool NkGraphicsApiIsAvailable(NkGraphicsApi api) {
		switch (api) {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
			case NkGraphicsApi::NK_GraphicsApi_OpenGL:
				return true;
			case NkGraphicsApi::NK_GraphicsApi_Vulkan:
				return NKENTSEU_ENABLE_VULKAN_BACKEND != 0;
			case NkGraphicsApi::NK_GraphicsApi_DX11:
				return true;
			case NkGraphicsApi::NK_GraphicsApi_DX12:
				return true;
			case NkGraphicsApi::NK_GraphicsApi_Software:
				return true;
#elif defined(NKENTSEU_PLATFORM_MACOS)
			case NkGraphicsApi::NK_GraphicsApi_OpenGL:
				return true;
			case NkGraphicsApi::NK_GraphicsApi_Vulkan:
				return NKENTSEU_ENABLE_VULKAN_BACKEND != 0;
			case NkGraphicsApi::NK_GraphicsApi_Metal:
				return true;
			case NkGraphicsApi::NK_GraphicsApi_Software:
				return true;
#elif defined(NKENTSEU_PLATFORM_IOS)
			case NkGraphicsApi::NK_GraphicsApi_OpenGLES:
				return true;
			case NkGraphicsApi::NK_GraphicsApi_Vulkan:
				return NKENTSEU_ENABLE_VULKAN_BACKEND != 0;
			case NkGraphicsApi::NK_GraphicsApi_Metal:
				return true;
			case NkGraphicsApi::NK_GraphicsApi_Software:
				return true;
#elif defined(NKENTSEU_PLATFORM_ANDROID)
			case NkGraphicsApi::NK_GraphicsApi_OpenGLES:
				return true;
			case NkGraphicsApi::NK_GraphicsApi_Vulkan:
				return NKENTSEU_ENABLE_VULKAN_BACKEND != 0;
			case NkGraphicsApi::NK_GraphicsApi_Software:
				return true;
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			case NkGraphicsApi::NK_GraphicsApi_WebGL:
				return true;
			case NkGraphicsApi::NK_GraphicsApi_Software:
				return true;
#else
			case NkGraphicsApi::NK_GraphicsApi_OpenGL:
				return true;
			case NkGraphicsApi::NK_GraphicsApi_Vulkan:
				return NKENTSEU_ENABLE_VULKAN_BACKEND != 0;
			case NkGraphicsApi::NK_GraphicsApi_Software:
				return true;
#endif
			default:
				return false;
		}
	}

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKGRAPHICSAPI_H__
