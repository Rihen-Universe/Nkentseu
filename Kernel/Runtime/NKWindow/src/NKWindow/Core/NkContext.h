/**
 * @file NkContext.h
 * @brief API de contexte graphique à la manière de GLFW et SDL : hints globaux, création, activation, échange des
 *        tampons et chargeur de fonctions.
 * @details API style GLFW/SDL pour gérer le contexte graphique depuis NKWindow.
 *
 *          Plateformes supportées :
 *            Windows          → WGL (OpenGL natif)
 *            Linux XLib/XCB   → GLX (OpenGL natif)
 *            Wayland          → EGL (OpenGL ES ou OpenGL)
 *            Android          → EGL (OpenGL ES uniquement)
 *            HarmonyOS        → EGL (OpenGL ES uniquement, via OHNativeWindow)
 *            macOS            → NSOpenGLContext / CGL (OpenGL legacy) ou Metal (surface-only)
 *            iOS/tvOS/watchOS → EAGLContext (OpenGL ES 2/3) ou Metal (surface-only)
 *            WebAssembly      → WebGL via Emscripten (OpenGL ES 2/3 émulé)
 *
 *          APIs "surface-only" (Vulkan, DX11/12, Metal, Software) :
 *            → NkContextCreate réussit toujours, mode NK_ContextMode_Surface_Only
 *            → Aucun contexte natif n'est créé : le backend RHI gère tout lui-même
 *
 *          Flux recommandé :
 *            NkContextInit();
 *            NkContextWindowHint(NK_ContextHint_API, NK_GraphicsApi_OpenGL);
 *            NkContextApplyWindowHints(windowCfg);   // avant window.Create
 *            window.Create(windowCfg);
 *            NkContext ctx;
 *            NkContextCreate(window, ctx);           // après Create
 *            NkContextMakeCurrent(ctx);
 *            gladLoadGLLoader(NkContextGetProcAddress);
 * @ingroup NKWindow
 * @note Contextes natifs : WGL (Windows), GLX (XLib et XCB), EGL (Wayland, Android, HarmonyOS), NSOpenGLContext ou CGL
 *       (macOS), EAGLContext (iOS, tvOS, watchOS), WebGL via Emscripten.
 * @note Les API sans contexte natif (Vulkan, DX11, DX12, Metal, Software) sont en mode surface seule : NkContextCreate
 *       réussit toujours et le RHI gère tout lui-même.
 * @note Flux recommandé : NkContextInit, NkContextWindowHint, NkContextApplyWindowHints avant Create, NkWindow::Create,
 *       NkContextCreate, NkContextMakeCurrent, puis gladLoadGLLoader(NkContextGetProcAddress).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKCONTEXT_H__
#define __NKENTSEU_NKWINDOW_NKCONTEXT_H__

#include "NkTypes.h"
#include "NkWindowConfig.h"
#include "NkSurface.h"

namespace nkentseu {

	class NkWindow;

	// ── Profil de contexte OpenGL ─────────────────────────────────────────────
	/**
	 * @enum NkContextProfile
	 * @brief Profil de contexte OpenGL : quelconque, Core, Compatibility ou ES (Android, HarmonyOS, iOS, web).
	 * @ingroup NKWindow
	 */
	enum class NkContextProfile : uint32 {
		NK_ContextProfile_Any = 0, ///< N'importe quel profil.
		NK_ContextProfile_Core, ///< Profil de base.
		NK_ContextProfile_Compatibility, ///< Profil de compatibilité.
		NK_ContextProfile_ES, ///< OpenGL ES (Android, HarmonyOS, iOS, Web)
	};

	// ── Hints de configuration ────────────────────────────────────────────────
	/**
	 * @enum NkContextHint
	 * @brief Hints de configuration du contexte, posés par NkContextWindowHint : API, version, profil, débogage, double
	 * tampon, MSAA, synchronisation verticale, bits de canaux, profondeur, stencil et stéréo.
	 * @ingroup NKWindow
	 */
	enum class NkContextHint : uint32 {
		NK_ContextHint_API = 0, ///< API graphique.
		NK_ContextHint_Version_Major, ///< Version majeure.
		NK_ContextHint_Version_Minor, ///< Version mineure.
		NK_ContextHint_Profile, ///< Profil du contexte.
		NK_ContextHint_Debug, ///< Contexte de débogage.
		NK_ContextHint_Doublebuffer, ///< Double tampon.
		NK_ContextHint_MSAA_Samples, ///< Nombre d'échantillons de l'anticrénelage.
		NK_ContextHint_VSync, ///< Synchronisation verticale.
		NK_ContextHint_Red_Bits, ///< Bits du canal rouge.
		NK_ContextHint_Green_Bits, ///< Bits du canal vert.
		NK_ContextHint_Blue_Bits, ///< Bits du canal bleu.
		NK_ContextHint_Alpha_Bits, ///< Bits du canal alpha.
		NK_ContextHint_Depth_Bits, ///< Bits de profondeur.
		NK_ContextHint_Stencil_Bits, ///< Bits du pochoir.
		NK_ContextHint_Stereo, ///< Stéréoscopie.
	};

	// ── Mode de contexte ──────────────────────────────────────────────────────
	/**
	 * @enum NkContextMode
	 * @brief Mode d'un contexte : surface seule (Vulkan, DX, Metal, Software) ou contexte graphique à la manière
	 * d'OpenGL.
	 * @ingroup NKWindow
	 */
	enum class NkContextMode : uint32 {
		NK_ContextMode_Surface_Only = 0,	 ///< Vulkan / DX / Metal / Software
		NK_ContextMode_Graphics_Context = 1, ///< OpenGL style context
	};

	/**
	 * @typedef NkContextProc
	 * @brief Chargeur de fonctions graphiques : rend l'adresse d'une fonction à partir de son nom.
	 * @param name Nom de la fonction (type const char *).
	 */
	using NkContextProc = void *(*)(const char *);

	// ── Pixel format Win32 (WGL uniquement) ───────────────────────────────────
	/**
	 * @struct NkWin32PixelFormatConfig
	 * @brief Format de pixel Win32, pour WGL uniquement : miroir du descripteur de format de pixel de Windows.
	 * @note pixelType : 0 = RGBA, 1 = indexé en couleurs. layerType : 0 = principal, 1 = recouvrement, -1 =
	 * sous-couche. forcedPixelFormatIndex : 0 = automatique.
	 * @ingroup NKWindow
	 */
	struct NkWin32PixelFormatConfig {
			bool useCustomDescriptor = false; ///< Vrai : ce descripteur remplace le choix automatique.
			bool drawToWindow = true; ///< Le format dessine dans une fenêtre.
			bool supportOpenGL = true; ///< Le format accepte OpenGL.
			bool doubleBuffer = true; ///< Double tampon.
			bool stereo = false; ///< Stéréoscopie.
			bool supportGDI = false; ///< Le format accepte le dessin GDI.
			bool genericFormat = false; ///< Format générique (logiciel).
			bool genericAccelerated = false; ///< Format générique accéléré.
			uint32 pixelType = 0; ///< 0 = RGBA, 1 = color-index
			uint32 colorBits = 32; ///< Bits de couleur par pixel.
			uint32 redBits = 8; ///< Bits du rouge.
			uint32 redShift = 0; ///< Décalage du rouge.
			uint32 greenBits = 8; ///< Bits du vert.
			uint32 greenShift = 0; ///< Décalage du vert.
			uint32 blueBits = 8; ///< Bits du bleu.
			uint32 blueShift = 0; ///< Décalage du bleu.
			uint32 alphaBits = 8; ///< Bits de l'alpha.
			uint32 alphaShift = 0; ///< Décalage de l'alpha.
			uint32 accumBits = 0; ///< Bits du tampon d'accumulation.
			uint32 accumRedBits = 0; ///< Bits rouges du tampon d'accumulation.
			uint32 accumGreenBits = 0; ///< Bits verts du tampon d'accumulation.
			uint32 accumBlueBits = 0; ///< Bits bleus du tampon d'accumulation.
			uint32 accumAlphaBits = 0; ///< Bits alpha du tampon d'accumulation.
			uint32 depthBits = 24; ///< Bits de profondeur.
			uint32 stencilBits = 8; ///< Bits du pochoir.
			uint32 auxBuffers = 0; ///< Nombre de tampons auxiliaires.
			int32 layerType = 0; ///< 0 = main, 1 = overlay, -1 = underlay
			uint32 layerMask = 0; ///< Masque de couche.
			uint32 visibleMask = 0; ///< Masque de visibilité.
			uint32 damageMask = 0; ///< Masque de dommage.
			int32 forcedPixelFormatIndex = 0; ///< 0 = auto
	};

	// ── Configuration complète du contexte ───────────────────────────────────
	/**
	 * @struct NkContextConfig
	 * @brief Configuration complète d'un contexte : API, version, profil, tampons, canaux et format de pixel Win32.
	 * @ingroup NKWindow
	 */
	struct NkContextConfig {
			graphics::NkGraphicsApi api = graphics::NkGraphicsApi::NK_GraphicsApi_OpenGL; ///< API graphique demandée.
			uint32 versionMajor = 3; ///< Version majeure demandée.
			uint32 versionMinor = 3; ///< Version mineure demandée.
			NkContextProfile profile = NkContextProfile::NK_ContextProfile_Core; ///< Profil demandé.

			bool debug = false; ///< Vrai : contexte de débogage.
			bool doubleBuffer = true; ///< Vrai : double tampon.
			uint32 msaaSamples = 1; ///< Nombre d'échantillons de l'anticrénelage (1 : aucun).
			bool vsync = true; ///< Vrai : synchronisation verticale.
			bool stereo = false; ///< Vrai : stéréoscopie.

			/// @brief Canaux couleur / profondeur / stencil
			uint32 redBits = 8;
			uint32 greenBits = 8; ///< Bits du vert.
			uint32 blueBits = 8; ///< Bits du bleu.
			uint32 alphaBits = 8; ///< Bits de l'alpha.
			uint32 depthBits = 24; ///< Bits de profondeur.
			uint32 stencilBits = 8; ///< Bits du pochoir.
			uint32 accumRedBits = 0; ///< Bits rouges du tampon d'accumulation.
			uint32 accumGreenBits = 0; ///< Bits verts du tampon d'accumulation.
			uint32 accumBlueBits = 0; ///< Bits bleus du tampon d'accumulation.
			uint32 accumAlphaBits = 0; ///< Bits alpha du tampon d'accumulation.
			uint32 auxBuffers = 0; ///< Nombre de tampons auxiliaires.

			/// @brief Win32 uniquement
			NkWin32PixelFormatConfig win32PixelFormat{};
	};

	// ── Contexte graphique ───────────────────────────────────────────────────
	/**
	 * @struct NkContext
	 * @brief Contexte graphique d'une fenêtre : configuration, mode, surface, dernière erreur et poignées natives
	 * opaques.
	 * @note Les poignées natives sont d'usage avancé : HDC, Display* ou EGLDisplay (nativeDisplay) ; HGLRC, GLXContext,
	 * EGLContext ou NSOpenGLContext* (nativeContext) ; wl_egl_window* ou EAGLContext* (nativeWindow) ; GLXDrawable,
	 * EGLSurface ou HWND (nativeDrawable).
	 * @ingroup NKWindow
	 */
	struct NkContext {
			NkContextConfig config{}; ///< Configuration demandée.
			NkContextMode mode = NkContextMode::NK_ContextMode_Surface_Only; ///< Mode du contexte.
			NkSurfaceDesc surface{}; ///< Surface native de la fenêtre.
			NkError lastError{}; ///< Dernière erreur.
			bool valid = false; ///< Vrai si le contexte est utilisable.

			// Handles natifs opaques (usage avancé)
			void *nativeDisplay = nullptr; ///< HDC (Win), Display* (X11), EGLDisplay (EGL)
			void *nativeContext = nullptr; ///< HGLRC, GLXContext, EGLContext, NSOpenGLContext*
			void *nativeWindow = nullptr;  ///< wl_egl_window* (Wayland), EAGLContext* (iOS)
			uintptr nativeDrawable = 0;	   ///< GLXDrawable, EGLSurface, HWND
			/// @brief Vrai si nativeDisplay a été ouvert par NKWindow et doit être rendu par lui.
			bool ownsNativeDisplay = false;

			/// @brief Fonction qui retrouve l'adresse d'une fonction de l'API graphique par son nom.
			NkContextProc getProcAddress = nullptr;

#if defined(NKENTSEU_PLATFORM_WINDOWS)
			void *nativeDeviceContext = nullptr; ///< HDC
#endif
	};

	// ── Lifecycle ─────────────────────────────────────────────────────────────
	/**
	 * @fn NkContextInit
	 * @brief Initialise le service de contexte et remet les hints à leurs défauts ; sans effet si déjà initialisé.
	 * @return Toujours true.
	 */
	bool NkContextInit();
	/**
	 * @fn NkContextShutdown
	 * @brief Arrête le service de contexte et remet les hints à leurs défauts.
	 */
	void NkContextShutdown();

	// ── Hints globaux ─────────────────────────────────────────────────────────
	/**
	 * @fn NkContextResetHints
	 * @brief Remet les hints globaux à leurs valeurs par défaut.
	 */
	void NkContextResetHints();
	/**
	 * @fn NkContextSetHints
	 * @brief Remplace tous les hints globaux par une configuration complète.
	 * @param config Configuration à adopter.
	 */
	void NkContextSetHints(const NkContextConfig &config);
	/**
	 * @fn NkContextSetApi
	 * @brief Choisit l'API graphique des hints globaux.
	 * @param api API graphique voulue.
	 */
	void NkContextSetApi(graphics::NkGraphicsApi api);
	/**
	 * @fn NkContextSetWin32PixelFormat
	 * @brief Fixe le format de pixel Win32 des hints globaux (WGL uniquement).
	 * @param config Format de pixel voulu.
	 */
	void NkContextSetWin32PixelFormat(const NkWin32PixelFormatConfig &config);
	/**
	 * @fn NkContextWindowHint
	 * @brief Pose un hint global, à la manière de glfwWindowHint.
	 * @param hint Hint à poser.
	 * @param value Valeur du hint (par exemple une valeur d'API graphique pour NK_ContextHint_API).
	 */
	void NkContextWindowHint(NkContextHint hint, int32 value);
	/**
	 * @fn NkContextGetHints
	 * @brief Lit les hints globaux courants.
	 * @return La configuration globale.
	 */
	NkContextConfig NkContextGetHints();

	// Applique les hints dans NkWindowConfig avant NkWindow::Create()
	/**
	 * @fn NkContextApplyWindowHints
	 * @brief Applique les hints globaux dans la configuration de fenêtre ; à appeler avant NkWindow::Create.
	 * @param config Configuration de fenêtre à compléter.
	 * @note Sans effet hors OpenGL ; sous GLX, elle pose le hint de visuel dans la configuration.
	 */
	void NkContextApplyWindowHints(NkWindowConfig &config);

	// ── Contexte par fenêtre ──────────────────────────────────────────────────
	/**
	 * @fn NkContextGetModeForApi
	 * @brief Donne le mode de contexte qu'une API graphique utilise.
	 * @param api API graphique.
	 * @return Surface seule pour Vulkan, DX, Metal et Software ; contexte graphique pour OpenGL.
	 */
	NkContextMode NkContextGetModeForApi(graphics::NkGraphicsApi api);

	/**
	 * @fn NkContextCreate
	 * @brief Crée le contexte d'une fenêtre ouverte, à appeler après NkWindow::Create.
	 * @param window Fenêtre ouverte.
	 * @param outContext Reçoit le contexte ; son lastError dit la cause d'un échec.
	 * @param overrideConfig Configuration à utiliser à la place des hints globaux ; nullptr pour les hints globaux.
	 * @return true si le contexte est valide ; false si la fenêtre est fermée, la surface invalide ou la création
	 * native échoue.
	 * @note En mode surface seule, réussit toujours : aucun contexte natif n'est créé.
	 */
	bool NkContextCreate(NkWindow &window, NkContext &outContext, const NkContextConfig *overrideConfig = nullptr);
	/**
	 * @fn NkContextDestroy
	 * @brief Détruit le contexte et remet la structure à zéro.
	 * @param context Contexte à détruire.
	 */
	void NkContextDestroy(NkContext &context);

	/**
	 * @fn NkContextMakeCurrent
	 * @brief Rend le contexte courant dans le thread appelant.
	 * @param context Contexte à activer.
	 * @return false si le contexte est invalide ou si l'activation échoue ; true en mode surface seule, où il n'y a
	 * rien à activer.
	 */
	bool NkContextMakeCurrent(NkContext &context);
	/**
	 * @fn NkContextSwapBuffers
	 * @brief Échange les tampons avant et arrière.
	 * @param context Contexte à présenter.
	 * @note Sans effet sur un contexte invalide ou en mode surface seule.
	 */
	void NkContextSwapBuffers(NkContext &context);

	/**
	 * @fn NkContextGetProcAddressLoader
	 * @brief Donne le chargeur de fonctions du contexte.
	 * @param context Contexte interrogé.
	 * @return Le chargeur, ou nullptr s'il n'y en a pas.
	 */
	NkContextProc NkContextGetProcAddressLoader(const NkContext &context);
	/**
	 * @fn NkContextGetProcAddress
	 * @brief Donne l'adresse d'une fonction graphique par son nom.
	 * @param context Contexte courant.
	 * @param procName Nom de la fonction.
	 * @return L'adresse, ou nullptr si le contexte est invalide, le nom nul ou le chargeur absent.
	 */
	void *NkContextGetProcAddress(NkContext &context, const char *procName);

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKCONTEXT_H__
