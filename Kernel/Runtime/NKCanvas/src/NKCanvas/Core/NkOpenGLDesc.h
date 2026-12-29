// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKOPENGLDESC_H__
#define __NKENTSEU_NKCANVAS_NKOPENGLDESC_H__
/**
 * @file NkOpenGLDesc.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les réglages d'un contexte OpenGL à créer : version, profil, drapeaux de création, intervalle de présentation,
 *        tampons, indications GLX et EGL, format de pixel WGL de repli.
 * @ingroup CanvasModule
 */
// NkOpenGLDesc.h — Descripteur complet contexte OpenGL
#include "NKCore/NkTypes.h"
#include "NkWGLPixelFormat.h"

namespace nkentseu {

	/**
	 * @enum NkGLProfile
	 * @brief Le profil du contexte OpenGL demandé : cœur, compatibilité ou OpenGL ES. Les anciens alias Core,
	 *        Compatibility et ES portent désormais le nom de la valeur principale.
	 * @ingroup CanvasModule
	 */
	enum class NkGLProfile : uint32 {
		NK_GLProfile_Core = 0,
		NK_GLProfile_Compatibility = 1,
		NK_GLProfile_ES = 2,

		// Alias de compatibilité mis en commentaire au renommage des valeurs (NK_<Type>_<Mots>, 24/12/2026) :
		// ils valaient la valeur principale, dont ils prennent désormais le nom.
		// Core = NK_GLProfile_Core,
		// Compatibility = NK_GLProfile_Compatibility,
		// ES = NK_GLProfile_ES
	};

	/**
	 * @enum NkGLContextFlags
	 * @brief Les drapeaux de création du contexte (débogage, compatibilité ascendante, accès robuste, sans erreur),
	 *        combinables avec l'opérateur | et testés par HasFlag. Les anciens alias en casse mixte portent désormais
	 *        le nom de la valeur principale.
	 * @ingroup CanvasModule
	 */
	enum class NkGLContextFlags : uint32 {
		NK_GLContextFlags_None = 0,
		NK_GLContextFlags_Debug = 1 << 0,
		NK_GLContextFlags_Forward_Compat = 1 << 1,
		NK_GLContextFlags_Robust_Access = 1 << 2,
		NK_GLContextFlags_No_Error = 1 << 3,

		// Alias de compatibilité mis en commentaire au renommage des valeurs (NK_<Type>_<Mots>, 24/12/2026) :
		// ils valaient la valeur principale, dont ils prennent désormais le nom.
		// NoneFlag = NK_GLContextFlags_None,
		// Debug = NK_GLContextFlags_Debug,
		// ForwardCompat = NK_GLContextFlags_Forward_Compat,
		// RobustAccess = NK_GLContextFlags_Robust_Access,
		// NoError = NK_GLContextFlags_No_Error
	};

	/**
	 * @fn operator|
	 * @brief Combine deux ensembles de drapeaux de contexte (OU bit à bit).
	 * @param a Le premier ensemble.
	 * @param b Le second ensemble.
	 * @return L'union des deux ensembles.
	 */
	inline NkGLContextFlags operator|(NkGLContextFlags a, NkGLContextFlags b) {
		return static_cast<NkGLContextFlags>(uint32(a) | uint32(b));
	}

	/**
	 * @fn HasFlag
	 * @brief Dit si un ensemble de drapeaux contient au moins un des drapeaux d'un autre.
	 * @param s L'ensemble à tester.
	 * @param f Le ou les drapeaux cherchés.
	 * @return Vrai si s et f ont au moins un bit commun ; faux pour f vide.
	 */
	inline bool HasFlag(NkGLContextFlags s, NkGLContextFlags f) {
		return (uint32(s) & uint32(f)) != 0;
	}

	/**
	 * @enum NkGLSwapInterval
	 * @brief L'intervalle de présentation : immédiat (0), synchronisé sur l'écran (1) ou synchronisation adaptative
	 *        (-1, si le pilote la propose). Les anciens alias Immediate, VSync et AdaptiveVSync portent désormais le
	 *        nom de la valeur principale.
	 * @ingroup CanvasModule
	 */
	enum class NkGLSwapInterval : int32 {
		NK_GLSwapInterval_Immediate = 0,
		NK_GLSwapInterval_VSync = 1,
		NK_GLSwapInterval_Adaptive_VSync = -1,

		// Alias de compatibilité mis en commentaire au renommage des valeurs (NK_<Type>_<Mots>, 24/12/2026) :
		// ils valaient la valeur principale, dont ils prennent désormais le nom.
		// Immediate = NK_GLSwapInterval_Immediate,
		// VSync = NK_GLSwapInterval_VSync,
		// AdaptiveVSync = NK_GLSwapInterval_Adaptive_VSync
	};

	/**
	 * @struct NkGLXHints
	 * @brief Les réglages propres à GLX (Linux sous X11) : stéréo, tampon d'image en flottants, pixmap, pbuffer, bits
	 *        par canal. transparentWindow n'est lu nulle part.
	 * @ingroup CanvasModule
	 */
	struct NkGLXHints {
			bool stereoRendering = false;
			bool floatingPointFB = false;
			bool transparentWindow = false;
			bool allowPixmap = false;
			bool allowPbuffer = false;
			int32 redBits = 8, greenBits = 8, blueBits = 8, alphaBits = 8;
	};

	/**
	 * @struct NkEGLHints
	 * @brief Les réglages propres à EGL (Wayland, Android, HarmonyOS) : bits par canal et surface pbuffer.
	 *        bindToTextureRGBA et openGLConformant ne sont lus nulle part.
	 * @ingroup CanvasModule
	 */
	struct NkEGLHints {
			int32 redBits = 8, greenBits = 8, blueBits = 8, alphaBits = 8;
			bool bindToTextureRGBA = false;
			bool pbufferSurface = false;
			bool openGLConformant = false;
	};

	/**
	 * @struct NkOpenGLRuntimeOptions
	 * @brief Les options d'exécution du contexte : charger soi-même les fonctions OpenGL (ignoré avec NK_NO_GLAD2),
	 *        vérifier la version obtenue, installer le rappel de débogage et son niveau de gravité.
	 * @ingroup CanvasModule
	 */
	struct NkOpenGLRuntimeOptions {
			// If true, the context may auto-load OpenGL entry points via an internal loader.
			// When NK_NO_GLAD2 is defined, this option is ignored and external loading is expected.
			bool autoLoadEntryPoints = false;
			bool validateVersion = true;
			bool installDebugCallback = true;
			uint32 debugSeverityLevel = 2;
	};

	/**
	 * @struct NkOpenGLDesc
	 * @brief La description complète d'un contexte OpenGL : version et profil, drapeaux, bits du tampon d'image,
	 *        multiéchantillonnage, sRGB, double tampon, intervalle de présentation, options d'exécution, et les
	 *        réglages propres à WGL, GLX et EGL. Par défaut : OpenGL 4.6 cœur, compatibilité ascendante, RGBA 8 bits,
	 *        profondeur 24, stencil 8, sans MSAA, sRGB, synchronisation verticale. accumBuffer n'est lu nulle part.
	 * @ingroup CanvasModule
	 */
	struct NkOpenGLDesc {
			int32 majorVersion = 4;
			int32 minorVersion = 6;
			NkGLProfile profile = NkGLProfile::NK_GLProfile_Core;
			NkGLContextFlags contextFlags = NkGLContextFlags::NK_GLContextFlags_Forward_Compat;

			int32 colorBits = 32;
			int32 redBits = 8;
			int32 greenBits = 8;
			int32 blueBits = 8;
			int32 alphaBits = 8;
			int32 depthBits = 24;
			int32 stencilBits = 8;
			int32 msaaSamples = 0;
			bool srgbFramebuffer = true;
			bool doubleBuffer = true;
			bool accumBuffer = false;

			NkGLSwapInterval swapInterval = NkGLSwapInterval::NK_GLSwapInterval_VSync;

			NkOpenGLRuntimeOptions runtime;

			NkWGLFallbackPixelFormat wglFallback = NkWGLFallbackPixelFormat::Standard();
			NkGLXHints glxHints;
			NkEGLHints eglHints;

			/**
			 * @fn Desktop46
			 * @brief Une description pour OpenGL 4.6 cœur, compatibilité ascendante ; le reste par défaut.
			 * @param dbg Vrai pour ajouter le drapeau de débogage et installer le rappel de débogage ; faux pour ne pas
			 *            installer le rappel.
			 * @return La description OpenGL 4.6.
			 */
			static NkOpenGLDesc Desktop46(bool dbg = false) {
				NkOpenGLDesc d;
				d.majorVersion = 4;
				d.minorVersion = 6;
				d.profile = NkGLProfile::NK_GLProfile_Core;
				d.contextFlags =
					NkGLContextFlags::NK_GLContextFlags_Forward_Compat |
					(dbg ? NkGLContextFlags::NK_GLContextFlags_Debug : NkGLContextFlags::NK_GLContextFlags_None);
				d.runtime.installDebugCallback = dbg;
				return d;
			}

			/**
			 * @fn Desktop33
			 * @brief Une description pour OpenGL 3.3 cœur, compatibilité ascendante ; le reste par défaut.
			 * @param dbg Vrai pour ajouter le drapeau de débogage. Le rappel de débogage reste demandé dans les deux
			 *            cas (installDebugCallback garde sa valeur par défaut, vrai).
			 * @return La description OpenGL 3.3.
			 */
			static NkOpenGLDesc Desktop33(bool dbg = false) {
				NkOpenGLDesc d;
				d.majorVersion = 3;
				d.minorVersion = 3;
				d.profile = NkGLProfile::NK_GLProfile_Core;
				d.contextFlags =
					NkGLContextFlags::NK_GLContextFlags_Forward_Compat |
					(dbg ? NkGLContextFlags::NK_GLContextFlags_Debug : NkGLContextFlags::NK_GLContextFlags_None);
				return d;
			}

			/**
			 * @fn ES32
			 * @brief Une description pour OpenGL ES 3.2, sans drapeau et sans rappel de débogage ; le reste par défaut.
			 * @return La description OpenGL ES 3.2.
			 */
			static NkOpenGLDesc ES32() {
				NkOpenGLDesc d;
				d.majorVersion = 3;
				d.minorVersion = 2;
				d.profile = NkGLProfile::NK_GLProfile_ES;
				d.contextFlags = NkGLContextFlags::NK_GLContextFlags_None;
				d.runtime.installDebugCallback = false;
				return d;
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKOPENGLDESC_H__
