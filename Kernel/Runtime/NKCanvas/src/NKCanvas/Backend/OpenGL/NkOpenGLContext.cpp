// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkOpenGLContext.cpp â€” Production Ready
// Loader OpenGL externe possible (NK_NO_GLAD2 recommandé pour NKCanvas).
// =============================================================================
#include "NkOpenGLContext.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKWindow/Core/NkWindow.h" // Adaptez selon votre include NkWindow

#include "NKPlatform/NkPlatformDetect.h"
#include "NKLogger/NkLog.h"
#include "NKMemory/NkAllocator.h"
#include "NKPlatform/NkEnv.h" // (03/12/2026, antialiasing-3) la contre-epreuve NK_LISSAGE_MUTATION

#include <cstdlib>
#include <cstring>

#if !defined(NK_NO_GLAD2) && defined(__has_include)
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#if !__has_include(<glad/wgl.h>) || !__has_include(<glad/gl.h>)
#define NK_NO_GLAD2
#endif
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
#if !__has_include(<glad/glx.h>) || !__has_include(<glad/gl.h>)
#define NK_NO_GLAD2
#endif
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
#if !__has_include(<glad/egl.h>) || !__has_include(<glad/gles2.h>)
#define NK_NO_GLAD2
#endif
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#if !__has_include(<glad/gles2.h>)
#define NK_NO_GLAD2
#endif
#else
#if !__has_include(<glad/gl.h>)
#define NK_NO_GLAD2
#endif
#endif
#endif

// â”€â”€ Includes GLAD2 optionnels
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
#ifndef NK_NO_GLAD2
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include <glad/wgl.h>
#include <glad/gl.h>
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
#include <glad/glx.h>
#include <glad/gl.h>
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
#include <glad/egl.h>
#include <glad/gles2.h>
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include <glad/gles2.h>
#include <emscripten/html5.h>
#else
#include <glad/gl.h>
#endif
#else
// Stubs GLAD2 pour compilation sans GLAD2
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include <GL/gl.h>
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
#include <GL/gl.h>
#include <GL/glx.h>
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
#include <EGL/egl.h>
#include <GLES3/gl32.h>
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include <emscripten/html5.h>
#include <GLES3/gl3.h>
// (15/12/2026, serveur-unkeny-2, lot S1.3) Linux SANS AFFICHAGE (NKENTSEU_FORCE_WINDOWING_NOOP_ONLY, NK_NO_GLAD2) : aucune
// branche ci-dessus ne s'appliquait, GL_RENDERER etc. manquaient et NKCanvas ne se compilait pas. Seul l'en-tete de GL (sans glx,
// sans lien) : le contexte reste inutilisable sans fenetre, et aucun objet n'en est tire par un serveur.
#elif defined(NKENTSEU_PLATFORM_LINUX)
#include <GL/gl.h>
#elif defined(NKENTSEU_PLATFORM_MACOS)
// Apple ne livre pas GL/gl.h : le cœur GL 3.2+ vit dans OpenGL/gl3.h.
// Branche ABSENTE jusqu'à la première CI macOS (aucun header GL inclus →
// GL_RENDERER inconnu).
// (18/12/2026, unkeny-ci-2) Apple declare tout OpenGL obsolete depuis macOS 10.14 : 10 avertissements
// -Wdeprecated-declarations dans CE fichier (run 50311404068 : glGetString l. 347-349, glGetIntegerv 566, glDisable 583,
// glEnable 589, glPixelStorei 613, glReadPixels 614 lus ; les 2 restants non imprimes, sans doute glReadPixels 1764 et
// 1798). Le dorsal OpenGL du Mac est VOULU (--backend=opengl, Metal reste le defaut) : GL_SILENCE_DEPRECATION, le
// moyen qu'Apple donne, tait les seuls avertissements d'OpenGL (comme NKRHI/Opengl/NkOpenglAppleContext.mm).
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION 1
#endif
#include <OpenGL/gl3.h>
#endif
#define GLAD_WGL_EXT_swap_control 0
#define GLAD_WGL_EXT_swap_control_tear 0
#define GLAD_WGL_ARB_create_context_no_error 0
#define GLAD_GLX_EXT_swap_control 0
#define GLAD_GLX_MESA_swap_control 0
#define GLAD_GLX_SGI_swap_control 0
#define GLAD_GLX_ARB_create_context 1
#define GLAD_GLX_ARB_create_context_profile 1
#endif

#if defined(NKENTSEU_WINDOWING_WAYLAND)
#if __has_include(<wayland-egl.h>)
#include <wayland-egl.h>
#define NKENTSEU_OPENGL_HAS_WAYLAND_EGL 1
#else
#define NKENTSEU_OPENGL_HAS_WAYLAND_EGL 0
#endif
// NkWaylandSetEglWindow / NkWaylandClearEglWindow : la fenetre doit connaitre
// le wl_egl_window pour le redimensionner des la reception du configure.
#include "NKWindow/Platform/Wayland/NkWaylandWindow.h"
#endif

// -----------------------------------------------------------------------------
// Helper local : resolution du handle natif de fenetre pour EGL/GLES.
// NkSurfaceDesc expose `.nativeWindow` sur Android et `.ohNativeWindow` sur
// HarmonyOS (cf. NkSurface.h). Cette macro unifie les usages internes de ce
// fichier sans imposer un alias dans le struct partage entre modules.
// -----------------------------------------------------------------------------
#if defined(NKENTSEU_PLATFORM_HARMONYOS)
#define NK_NATIVE_WIN(s) ((s).ohNativeWindow)
#include <native_window/external_window.h>
#else
#define NK_NATIVE_WIN(s) ((s).nativeWindow)
#endif

namespace {
#if defined(NKENTSEU_PLATFORM_HARMONYOS)
	// Impose au tampon de la fenetre native la geometrie annoncee par le
	// XComponent, AVANT toute creation de surface EGL : c'est ce qui garantit
	// que l'on dessine dans un tampon de la forme attendue par l'ecran.
	//
	// Le code de retour est journalise a dessein. eglQuerySurface continuera
	// d'annoncer les dimensions transposees meme quand cet appel REUSSIT (code
	// 0) — sans cette trace on croirait l'appel sans effet, et on serait tente
	// de suivre eglQuerySurface, ce qui fait rendre a l'envers.
	inline void NkHarmonyAlignerTampon(void *nativeWindow, unsigned int largeur, unsigned int hauteur) {
		if (!nativeWindow || largeur == 0u || hauteur == 0u) {
			return;
		}
		const int32_t r =
			OH_NativeWindow_NativeWindowHandleOpt(static_cast<OHNativeWindow *>(nativeWindow), SET_BUFFER_GEOMETRY,
												  static_cast<int32_t>(largeur), static_cast<int32_t>(hauteur));
		logger.Infof("[NkOpenGL] geometrie du tampon %ux%u -> code %d\n", largeur, hauteur, (int)r);
	}
#endif
} // namespace


// Constantes WGL ARB (utilisÃ©es si GLAD2 absent, magic numbers nommÃ©s)
#ifndef WGL_DRAW_TO_WINDOW_ARB
#define WGL_DRAW_TO_WINDOW_ARB 0x2001
#define WGL_SUPPORT_OPENGL_ARB 0x2010
#define WGL_DOUBLE_BUFFER_ARB 0x2011
#define WGL_PIXEL_TYPE_ARB 0x2013
#define WGL_TYPE_RGBA_ARB 0x202B
#define WGL_COLOR_BITS_ARB 0x2014
#define WGL_RED_BITS_ARB 0x2015
#define WGL_GREEN_BITS_ARB 0x2017
#define WGL_BLUE_BITS_ARB 0x2019
#define WGL_ALPHA_BITS_ARB 0x201B
#define WGL_DEPTH_BITS_ARB 0x2022
#define WGL_STENCIL_BITS_ARB 0x2023
#define WGL_SAMPLE_BUFFERS_ARB 0x2041
#define WGL_SAMPLES_ARB 0x2042
#define WGL_FRAMEBUFFER_SRGB_CAPABLE_ARB 0x20A9
#define WGL_CONTEXT_MAJOR_VERSION_ARB 0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB 0x2092
#define WGL_CONTEXT_FLAGS_ARB 0x2094
#define WGL_CONTEXT_PROFILE_MASK_ARB 0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB 0x00000001
#define WGL_CONTEXT_COMPAT_PROFILE_BIT_ARB 0x00000002
#define WGL_CONTEXT_DEBUG_BIT_ARB 0x00000001
#define WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB 0x00000002
#define WGL_CONTEXT_ROBUST_ACCESS_BIT_ARB 0x00000004
#endif

#ifndef WGL_CONTEXT_COMPAT_PROFILE_BIT_ARB
#define WGL_CONTEXT_COMPAT_PROFILE_BIT_ARB 0x00000002
#endif

#define NK_GL_LOG(...) logger.Infof("[NkOpenGL] " __VA_ARGS__)
#define NK_GL_ERR(...) logger.Errorf("[NkOpenGL] " __VA_ARGS__)

namespace nkentseu {

#if defined(NKENTSEU_PLATFORM_WINDOWS)
	static void *NkWglGetProcAddressCompat(const char *name) {
		void *proc = reinterpret_cast<void *>(wglGetProcAddress(name));
		if (!proc || proc == reinterpret_cast<void *>(1) || proc == reinterpret_cast<void *>(2) ||
			proc == reinterpret_cast<void *>(3) || proc == reinterpret_cast<void *>(-1)) {
			static HMODULE kOpenGL32 = LoadLibraryA("opengl32.dll");
			if (kOpenGL32) {
				proc = reinterpret_cast<void *>(GetProcAddress(kOpenGL32, name));
			}
		}
		return proc;
	}
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
	static void *NkGlxGetProcAddressCompat(const char *name) {
		return reinterpret_cast<void *>(glXGetProcAddressARB(reinterpret_cast<const GLubyte *>(name)));
	}
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
	static void *NkEglGetProcAddressCompat(const char *name) {
		return reinterpret_cast<void *>(eglGetProcAddress(name));
	}
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
	static void *NkWebglGetProcAddressCompat(const char *name) {
		return reinterpret_cast<void *>(emscripten_webgl_get_proc_address(name));
	}
#endif

// â”€â”€ Debug callback GL
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
#ifndef NK_NO_GLAD2
#if defined(NKENTSEU_PLATFORM_WINDOWS) || defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
	static void GLAPIENTRY GLDebugCallback(GLenum src, GLenum type, GLuint id, GLenum severity, GLsizei /*len*/,
										   const GLchar *msg, const void *user) {
		const NkOpenGLDesc *d = static_cast<const NkOpenGLDesc *>(user);
		if (!d)
			return;
		uint32 sev = (severity == GL_DEBUG_SEVERITY_HIGH)	  ? 3
					 : (severity == GL_DEBUG_SEVERITY_MEDIUM) ? 2
					 : (severity == GL_DEBUG_SEVERITY_LOW)	  ? 1
															  : 0;
		if (sev < d->runtime.debugSeverityLevel)
			return;
		const char *ss = sev == 3 ? "HIGH" : sev == 2 ? "MEDIUM" : sev == 1 ? "LOW" : "NOTIF";
		const char *ts = type == GL_DEBUG_TYPE_ERROR				? "ERROR"
						 : type == GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR ? "UB"
						 : type == GL_DEBUG_TYPE_PERFORMANCE		? "PERF"
																	: "OTHER";
		NK_GL_ERR("[%s][%s] id=%u : %s\n", ss, ts, id, msg);
		(void)src;
	}
#endif
#endif // NK_NO_GLAD2

	// =============================================================================
	NkOpenGLContext::~NkOpenGLContext() {
		if (mIsValid)
			Shutdown();
	}

	bool NkOpenGLContext::Initialize(const NkWindow &window, const NkContextDesc &desc) {
		logger.Warn("[NkOpenGL][DBG] Initialize enter");
		if (mIsValid) {
			NK_GL_ERR("Already initialized\n");
			return false;
		}
		logger.Warn("[NkOpenGL][DBG] before mDesc copy");
		mDesc = desc;
		logger.Warn("[NkOpenGL][DBG] after mDesc copy");

		// ── ES force sur plateformes mobiles (correctif definitif NKCanvas) ─────
		// Sur Android/HarmonyOS/iOS/Web, seul OpenGL ES existe. On normalise le desc
		// ICI pour que TOUT le backend (contexte EGL + version GLSL + shaders) soit
		// coherent, quel que soit le profil demande par l'appelant (souvent Core/4.6
		// par defaut, ce qui produirait des shaders desktop -> ecran noir).
#if defined(__ANDROID__) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(__OHOS__) ||                                 \
	defined(NKENTSEU_PLATFORM_HARMONYOS) || defined(__EMSCRIPTEN__) || defined(NKENTSEU_PLATFORM_IOS)
		if (mDesc.opengl.profile != NkGLProfile::NK_GLProfile_ES) {
			mDesc.opengl.profile = NkGLProfile::NK_GLProfile_ES;
			if (mDesc.opengl.majorVersion > 3 || mDesc.opengl.majorVersion < 2) {
				mDesc.opengl.majorVersion = 3;
				mDesc.opengl.minorVersion = 0;
			}
			mDesc.opengl.contextFlags = NkGLContextFlags::NK_GLContextFlags_None; // Forward_Compat n'existe pas en ES
			logger.Warn("[NkOpenGL] Mobile: profil GL force a ES (normalisation desc)");
		}
#endif
		const NkSurfaceDesc surf = window.GetSurfaceDesc();
		logger.Warnf("[NkOpenGL][DBG] surface valid=%d %ux%u", surf.IsValid() ? 1 : 0,
					 static_cast<unsigned>(surf.width), static_cast<unsigned>(surf.height));
		if (!surf.IsValid()) {
			NK_GL_ERR("Invalid NkSurfaceDesc\n");
			return false;
		}

		bool ok = false;
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		ok = InitWGL(surf, desc.opengl);
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
		ok = InitGLX(surf, desc.opengl);
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
		ok = InitEGL(surf, mDesc.opengl);
#elif defined(NKENTSEU_PLATFORM_MACOS)
		ok = InitNSGL(surf, desc.opengl);
#elif defined(NKENTSEU_PLATFORM_IOS)
		ok = InitEAGL(surf, desc.opengl);
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		ok = InitWebGL(surf, desc.opengl);
#else
		NK_GL_ERR("No OpenGL backend for this platform\n");
#endif
		if (!ok)
			return false;

#if defined(NKENTSEU_PLATFORM_WINDOWS)
		mData.getProcAddress = &NkWglGetProcAddressCompat;
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
		mData.getProcAddress = &NkGlxGetProcAddressCompat;
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
		mData.getProcAddress = &NkEglGetProcAddressCompat;
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		mData.getProcAddress = &NkWebglGetProcAddressCompat;
#else
		mData.getProcAddress = nullptr;
#endif

#ifndef NK_NO_GLAD2
		// Avec glad, les entry points sont des POINTEURS qui DOIVENT etre charges, quel que
		// soit autoLoadEntryPoints (ce flag ne concerne que le chemin manuel ou les fonctions
		// GL sont link-ees au systeme). Sinon glGetString/glClear... = NULL -> crash.
		if (!LoadOpenGLEntryPoints(desc.opengl)) {
			Shutdown();
			return false;
		}
#elif defined(NKENTSEU_PLATFORM_MACOS)
		// macOS + NK_NO_GLAD2 : le rendu 2D consomme glad quand meme (voir
		// LoadOpenGLEntryPoints) -- il faut donc l'APPELER ici. Il se termine par
		// FillInfo(). (2026-09-24 : le chargement ajoute dans LoadOpenGLEntryPoints
		// ne s'executait pas, cette branche n'appelait que FillInfo.)
		if (!LoadOpenGLEntryPoints(desc.opengl)) {
			Shutdown();
			return false;
		}
#else
		FillInfo();
#endif

		mData.width = surf.width;
		mData.height = surf.height;

		// ⚠️ NE PAS remplacer ces dimensions par celles de eglQuerySurface.
		//
		// Sur HarmonyOS, EGL exprime la taille de la surface dans l'orientation
		// PHYSIQUE de la dalle : pour une fenêtre portrait de 1260x2503, il
		// rapporte 2503x1260 — et ce, MÊME après un SET_BUFFER_GEOMETRY accepté
		// (code de retour 0) pour 1260x2503. Se fier à cette valeur fait rendre
		// en paysage une application portrait : l'image sort tournée d'un quart
		// de tour, ce qui a été constaté sur Mou comme sur Pong.
		//
		// La géométrie de la FENÊTRE est la seule vérité pour le viewport et la
		// projection.

		mIsValid = true;
		mVSync = (desc.opengl.swapInterval != NkGLSwapInterval::NK_GLSwapInterval_Immediate);
		NK_GL_LOG("Ready - %s | %s | %s\n", mData.renderer, mData.version, mData.vendor);
		return true;
	}

	// =============================================================================
	void NkOpenGLContext::FillInfo() {
		const unsigned char *r = glGetString(GL_RENDERER);
		const unsigned char *v = glGetString(GL_VENDOR);
		const unsigned char *s = glGetString(GL_VERSION);
		mData.renderer = r ? (const char *)r : "Unknown";
		mData.vendor = v ? (const char *)v : "Unknown";
		mData.version = s ? (const char *)s : "Unknown";
	}

#if defined(NKENTSEU_PLATFORM_MACOS) && defined(NK_NO_GLAD2)
	// Fourni par NKGlad (dependance de NKCanvas) ; liaison C, comme dans glad/gl.h.
	extern "C" int gladLoaderLoadGL(void);
#endif

	bool NkOpenGLContext::LoadOpenGLEntryPoints(const NkOpenGLDesc &gl) {
#if defined(NKENTSEU_PLATFORM_MACOS) && defined(NK_NO_GLAD2)
		// 2026-09-24 : macOS compile NKCanvas avec NK_NO_GLAD2 (NKCanvas.jenga,
		// _GLAD_DEF_OTHER), donc CE fichier n'utilise pas glad -- mais
		// NkOpenGLRenderer2D.cpp, lui, inclut glad/gl.h sous macOS et appelle ses
		// pointeurs. Personne ne les chargeait : « GLAD: ERROR glCreateShader is
		// NULL! », SIGSEGV au premier dessin (etape Machine vierge). Le contexte
		// charge donc glad sous macOS quoi qu'il arrive : c'est ce que le rendu
		// consomme. (Aligner les deux fichiers sur une seule decision -- glad ou
		// en-tetes systeme -- reste a faire ; ceci rend le couple coherent.)
		if (!gladLoaderLoadGL()) {
			NK_GL_ERR("gladLoaderLoadGL(OpenGL.framework) failed\n");
			return false;
		}
#endif
#ifndef NK_NO_GLAD2
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		if (!gladLoadWGL(mData.hdc, (GLADloadfunc)wglGetProcAddress)) {
			NK_GL_ERR("gladLoadWGL failed\n");
			return false;
		}
		int ver = gladLoadGL((GLADloadfunc)NkWglGetProcAddressCompat);
		if (!ver) {
			NK_GL_ERR("gladLoadGL failed\n");
			return false;
		}
		NK_GL_LOG("GLAD2 GL %d.%d\n", GLAD_VERSION_MAJOR(ver), GLAD_VERSION_MINOR(ver));

// Les plateformes MOBILES sont testées AVANT X11, et ce n'est pas un détail de
// style : HarmonyOS et Android sont bâtis sur Linux, donc les macros de
// fenêtrage X11 peuvent être définies chez eux. Testées en premier, elles
// emmenaient HarmonyOS dans la branche GLX ; glXGetProcAddressARB n'y résout
// évidemment rien, et glad gardait ses pointeurs à zéro. Le contexte
// s'initialisait « avec succès », puis la première fonction GL appelée sautait
// à l'adresse 0 — SIGSEGV dans glCreateShader, sans aucun message.
#elif defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS) ||                                    \
	defined(NKENTSEU_WINDOWING_WAYLAND)
		// Loaders glad (dlopen libEGL/libGLESv2) : indispensables car eglGetProcAddress NE
		// resout PAS les fonctions GLES2 CORE (glGetString, glClear...) sur Mesa -> NULL.
		gladLoaderLoadEGL(mData.eglDisplay);
		// Deux chemins, dans cet ordre — même stratégie que NKRHI, pour la même
		// raison. Le loader par dlopen est préféré : sur certains pilotes
		// (émulateurs notamment) eglGetProcAddress rend des pointeurs vers une
		// implémentation GLES distincte de celle liée à la swapchain, et le
		// rendu « réussit » sans jamais être composé. Mais il cherche
		// libGLESv2.so, qui n'existe pas sous ce nom sur HarmonyOS : sans le
		// repli ci-dessous, le chargement échouait et toutes les fonctions GL
		// restaient nulles.
		int ver = gladLoaderLoadGLES2();
		if (!ver) {
			NK_GL_LOG("gladLoaderLoadGLES2 (dlopen) a echoue, repli sur eglGetProcAddress\n");
			ver = gladLoadGLES2((GLADloadfunc)eglGetProcAddress);
		}
		if (!ver) {
			NK_GL_ERR("gladLoadGLES2 failed\n");
			return false;
		}

#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
		int ver = gladLoadGL((GLADloadfunc)glXGetProcAddressARB);
		if (!ver) {
			NK_GL_ERR("gladLoadGL(GLX) failed\n");
			return false;
		}

#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		int ver = gladLoadGLES2((GLADloadfunc)emscripten_webgl_get_proc_address);
		if (!ver) {
			NK_GL_ERR("gladLoadGLES2(WebGL) failed\n");
			return false;
		}

#elif defined(NKENTSEU_PLATFORM_MACOS)
		// 2026-09-24 : cette branche MANQUAIT. Sous macOS glad n'etait jamais
		// charge : le contexte NSGL se creait, puis le premier appel GL passait
		// par un pointeur nul (« GLAD: ERROR glCreateShader is NULL! », SIGSEGV).
		// Le chargeur de glad ouvre OpenGL.framework (chemins systeme connus).
		int ver = gladLoaderLoadGL();
		if (!ver) {
			NK_GL_ERR("gladLoaderLoadGL(OpenGL.framework) failed\n");
			return false;
		}
#endif

		// La validation de version cible le GL DESKTOP. Sur les chemins EGL/GLES
		// (Wayland/Android/Harmony/Emscripten/iOS) le contexte est ES (versionne
		// differemment, ex. ES 3.1) -> ne pas comparer a la version desktop demandee.
#if !defined(NKENTSEU_WINDOWING_WAYLAND) && !defined(NKENTSEU_PLATFORM_ANDROID) &&                                     \
	!defined(NKENTSEU_PLATFORM_HARMONYOS) && !defined(NKENTSEU_PLATFORM_EMSCRIPTEN) && !defined(NKENTSEU_PLATFORM_IOS)
		if (gl.runtime.validateVersion) {
			int major = 0, min = 0;
			glGetIntegerv(GL_MAJOR_VERSION, &major);
			glGetIntegerv(GL_MINOR_VERSION, &min);
			if (major < gl.majorVersion || (major == gl.majorVersion && min < gl.minorVersion)) {
				// Non fatal : le rendu 2D NKCanvas ne requiert pas la version demandee
				// (souvent 4.6 par defaut). Beaucoup de pilotes plafonnent plus bas
				// (ex. WSLg/llvmpipe = 4.2) -> on avertit et on continue avec ce qu'on a.
				NK_GL_LOG("GL %d.%d demande, %d.%d obtenu - on continue (suffisant pour la 2D)\n", gl.majorVersion,
						  gl.minorVersion, major, min);
			}
		}
#endif

		if (gl.runtime.installDebugCallback && HasFlag(gl.contextFlags, NkGLContextFlags::NK_GLContextFlags_Debug)) {
#if defined(NKENTSEU_PLATFORM_WINDOWS) || defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
			glEnable(GL_DEBUG_OUTPUT);
			glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
			glDebugMessageCallback(GLDebugCallback, &mDesc.opengl);
			glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
			NK_GL_LOG("Debug callback installed\n");
#endif
		}
#endif // NK_NO_GLAD2
		FillInfo();
		return true;
	}

	// =============================================================================
	void NkOpenGLContext::Shutdown() {
		if (!mIsValid)
			return;
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		ShutdownWGL();
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
		ShutdownGLX();
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
		ShutdownEGL();
#elif defined(NKENTSEU_PLATFORM_MACOS)
		ShutdownNSGL();
#elif defined(NKENTSEU_PLATFORM_IOS)
		ShutdownEAGL();
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		ShutdownWebGL();
#endif
		mIsValid = false;
		mData.getProcAddress = nullptr;
		NK_GL_LOG("Shutdown OK\n");
	}

	bool NkOpenGLContext::BeginFrame() {
		return mIsValid;
	}

	void NkOpenGLContext::EndFrame() { /* optionnel : glFlush() */
	}

	void NkOpenGLContext::Present() {
		if (!mIsValid)
			return;
		// NE PAS sauter la presentation apres un redimensionnement.
		//
		// Cela avait ete tente : sans eglSwapBuffers, Mesa ne fait pas TOURNER
		// ses tampons et ne reacquiert donc jamais. La frame suivante reutilise
		// le meme tampon perime, et l'erreur de protocole survient une frame
		// plus tard — le correctif deplacait le probleme au lieu de le
		// resoudre. Le champ mSkipNextPresent est conserve mais neutralise ici,
		// le temps de trouver la vraie sequence.
		(void)mSkipNextPresent;
		if (mKeepImage) {
			KeepImageBeforePresent(); // (03/12/2026, antialiasing-1) la capture lit l'image AVANT l'echange
		}
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		SwapWGL();
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
		SwapGLX();
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
		SwapEGL();
#elif defined(NKENTSEU_PLATFORM_MACOS)
		SwapNSGL();
#elif defined(NKENTSEU_PLATFORM_IOS)
		SwapEAGL();
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		SwapWebGL();
#endif
	}

	// (03/12/2026, antialiasing-1) LA CAPTURE EN OPENGL (voir NkOpenGLContext.h). Le tampon arriere est lu tel qu'il
	// sera presente ; glReadPixels resout lui-meme un tampon par defaut multi-echantillonne. Les rangees GL vont de
	// bas en haut : elles sont rangees de haut en bas, comme les autres dorsaux.
	void NkOpenGLContext::KeepLastFrame(bool keep) {
		mKeepImage = keep;
	}

	// (03/12/2026, antialiasing-1) Le tampon par defaut garde les echantillons de sa creation ; OpenGL de bureau sait
	// seulement les ignorer (GL_MULTISAMPLE coupe) ou les reprendre. OpenGL ES n'a pas cet interrupteur : -1, le
	// reglage vaut au prochain demarrage.
	//
	// (03/12/2026, antialiasing-3) SOUS WINDOWS, CET INTERRUPTEUR N'ETAIT JAMAIS COMPILE. NKCanvas s'y construit sans
	// glad (NK_NO_GLAD2, NKCanvas.jenga) : l'en-tete est alors <GL/gl.h> de Windows, qui s'arrete a OpenGL 1.1 et ne
	// definit ni GL_MULTISAMPLE ni GL_SAMPLES (OpenGL 1.3). Le « #if defined(GL_MULTISAMPLE) » ci-dessous tombait dans
	// sa branche « -1 » : couper le lissage en jeu n'appelait aucun glDisable, et le journal annoncait « MSAA x1 » pour
	// une fenetre nee a 4 echantillons. Les deux valeurs sont celles de la norme (glDisable et glGetIntegerv existent
	// dans opengl32 depuis 1.1). OpenGL ES n'est pas concerne : il n'a pas GL_MULTISAMPLE, et ces lignes ne le
	// definissent que pour Windows.
#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(GL_MULTISAMPLE)
#define GL_MULTISAMPLE 0x809D
#endif
#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(GL_SAMPLES)
#define GL_SAMPLES 0x80A9
#endif
	int32 NkOpenGLContext::ChangeSamples(uint32 samples) {
#if defined(GL_MULTISAMPLE)
		if (!mIsValid)
			return -1;
		GLint obtained = static_cast<GLint>(mObtainedSamples);
		if (obtained <= 1) {
			glGetIntegerv(GL_SAMPLES, &obtained); // les autres plateformes : la question au pilote
			mObtainedSamples = static_cast<int32>(obtained);
		}
		// (03/12/2026, antialiasing-3) LA CONTRE-EPREUVE DES BANCS : NK_LISSAGE_MUTATION=gl-interrupteur-ignore rend la
		// meme reponse sans toucher l'interrupteur (ce que faisait Windows avant ce correctif). Un banc du changement en
		// cours de jeu qui reste vert sous elle ne prouve rien.
		const char *mutation = nkentseu::env::GetEnvVar("NK_LISSAGE_MUTATION");
		bool ignore = mutation != nullptr;
		if (ignore) {
			const char *expected = "gl-interrupteur-ignore";
			usize k = 0;
			while (expected[k] != '\0' && mutation[k] == expected[k])
				++k;
			ignore = expected[k] == '\0' && mutation[k] == '\0';
		}
		if (samples <= 1u) {
			if (!ignore)
				glDisable(GL_MULTISAMPLE);
			return 1;
		}
		if (obtained <= 1)
			return -1; // le tampon n'a pas d'echantillons : il faut recreer la fenetre
		if (!ignore)
			glEnable(GL_MULTISAMPLE);
		return static_cast<int32>(obtained);
#else
		(void)samples;
		return -1;
#endif
	}

	bool NkOpenGLContext::ReadLastFrame(NkVector<uint8> &rgba, uint32 &width, uint32 &height) const {
		if (mLastWidth == 0u || mLastHeight == 0u || mLastImage.Size() == 0u)
			return false;
		rgba = mLastImage;
		width = mLastWidth;
		height = mLastHeight;
		return true;
	}

	void NkOpenGLContext::KeepImageBeforePresent() {
		const uint32 w = mData.width, h = mData.height;
		if (w == 0u || h == 0u)
			return;
		const usize row = static_cast<usize>(w) * 4u;
		NkVector<uint8> raw;
		raw.Resize(row * h);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(0, 0, static_cast<GLsizei>(w), static_cast<GLsizei>(h), GL_RGBA, GL_UNSIGNED_BYTE, raw.Data());
		mLastImage.Resize(row * h);
		for (uint32 y = 0; y < h; ++y) {
			const uint8 *src = raw.Data() + static_cast<usize>(h - 1u - y) * row;
			uint8 *dst = mLastImage.Data() + static_cast<usize>(y) * row;
			for (usize k = 0; k < row; ++k)
				dst[k] = src[k];
		}
		mLastWidth = w;
		mLastHeight = h;
	}

	bool NkOpenGLContext::OnResize(uint32 w, uint32 h) {
		if (!mIsValid)
			return false;
		if (w == 0 || h == 0)
			return true; // FenÃªtre minimisÃ©e â€” skip
		const bool sizeChanged = (mData.width != w || mData.height != h);
		mData.width = w;
		mData.height = h;
#if defined(NKENTSEU_WINDOWING_WAYLAND) && NKENTSEU_OPENGL_HAS_WAYLAND_EGL
		if (mData.eglNativeWindow) {
			wl_egl_window_resize(static_cast<wl_egl_window *>(mData.eglNativeWindow), static_cast<int>(w),
								 static_cast<int>(h), 0, 0);
		}
		// La frame EN VOL porte encore l'ancienne taille : la presenter apres
		// l'acquittement du configure ferait tuer la fenetre par le
		// compositeur. On saute cette presentation (cf. mSkipNextPresent).
		if (sizeChanged) {
			mSkipNextPresent = true;
		}
#else
		(void)sizeChanged;
#endif
#if defined(NKENTSEU_PLATFORM_MACOS)
		// (14/12/2026, nkcode-mac) SOUS macOS, GL NE SUIT PAS LA SURFACE TOUT SEUL : le NSOpenGLContext attache a la
		// vue doit recevoir `update` (NkOpenGLContextMacOS.mm, NkNsglMettreAJour). Declaree ici, pas dans l'en-tete :
		// Windows et Linux n'en voient pas un caractere.
		void NkNsglMettreAJour(void *contexte);
		if (sizeChanged)
			NkNsglMettreAJour(mData.context);
#endif
		// GL suit la surface automatiquement (le viewport est gÃ©rÃ© par l'utilisateur)
		return true;
	}

	void NkOpenGLContext::SetVSync(bool enabled) {
		mVSync = enabled;
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		SetVSyncWGL(enabled);
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
		SetVSyncGLX(enabled);
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
		SetVSyncEGL(enabled);
#endif
	}

	bool NkOpenGLContext::GetVSync() const {
		return mVSync;
	}

	bool NkOpenGLContext::IsValid() const {
		return mIsValid;
	}

	NkGraphicsApi NkOpenGLContext::GetApi() const {
		return mDesc.api;
	}

	NkContextDesc NkOpenGLContext::GetDesc() const {
		return mDesc;
	}

	void *NkOpenGLContext::GetNativeContextData() {
		return &mData;
	}

	bool NkOpenGLContext::SupportsCompute() const {
		return mDesc.opengl.majorVersion > 4 || (mDesc.opengl.majorVersion == 4 && mDesc.opengl.minorVersion >= 3);
	}

	NkContextInfo NkOpenGLContext::GetInfo() const {
		NkContextInfo i;
		i.api = mDesc.api;
		i.renderer = mData.renderer;
		i.vendor = mData.vendor;
		i.version = mData.version;
		// Fix 2026-05-30 : windowWidth/Height etaient laisses a 0 -> consommateurs
		// (NkOpenGLRenderer2D::Initialize) tombent sur fallback W=800,H=600 ->
		// mViewport et mDefaultView trop petits -> seule la moitie gauche du
		// monde est visible (le reste culled par le clipping NDC ortho).
		i.windowWidth = mData.width;
		i.windowHeight = mData.height;
		i.debugMode = HasFlag(mDesc.opengl.contextFlags, NkGLContextFlags::NK_GLContextFlags_Debug);
		i.computeSupported = SupportsCompute();
		return i;
	}

	bool NkOpenGLContext::MakeCurrent() {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		return wglMakeCurrent(mData.hdc, mData.hglrc) == TRUE;
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
		return glXMakeCurrent(mData.display, mData.window, mData.context) == True;
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
		return eglMakeCurrent(mData.eglDisplay, mData.eglSurface, mData.eglSurface, mData.eglContext) == EGL_TRUE;
#else
		return false;
#endif
	}

	bool NkOpenGLContext::RecreateSurface(const NkWindow &window) {
#if defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
		if (!mIsValid) {
			return false;
		}
		if (mData.eglDisplay == EGL_NO_DISPLAY || mData.eglContext == EGL_NO_CONTEXT || mData.eglConfig == nullptr) {
			return false;
		}
		const NkSurfaceDesc surf = window.GetSurfaceDesc();
#if defined(NKENTSEU_WINDOWING_WAYLAND) && NKENTSEU_OPENGL_HAS_WAYLAND_EGL
		if (!surf.surface) { // Wayland : la wl_surface est le handle natif
			return false;
		}
#else
		if (!NK_NATIVE_WIN(surf)) {
			// Pas de native window valide (app encore en background sur Android).
			return false;
		}
		// Rien n'a changé -> NE RIEN FAIRE. Sans cette garde, la fonction
		// détruisait et recréait la surface EGL à CHAQUE appel. Appelée une fois
		// par frame — ce qu'exige le cycle de vie mobile, où la fenêtre native
		// peut être remplacée à tout moment — elle jetait la surface juste
		// remplie avant même que le compositeur ne l'affiche.
		//
		// La TAILLE fait partie de la comparaison, et c'est le point essentiel :
		// sur HarmonyOS la surface est d'abord créée pendant que le XComponent
		// n'a pas encore sa géométrie définitive (mesuré : 2503x1260 pour un
		// écran de 1260x2720). Le pointeur de fenêtre, lui, ne change jamais —
		// une garde qui ne regarderait que lui figerait l'application sur cette
		// surface bâtarde, que le compositeur n'affiche pas : écran noir, sans
		// une seule erreur GL ni le moindre échec de eglSwapBuffers.
		if (NK_NATIVE_WIN(surf) == mData.eglNativeWindow && mData.eglSurface != EGL_NO_SURFACE) {
			EGLint curW = 0, curH = 0;
			eglQuerySurface(mData.eglDisplay, mData.eglSurface, EGL_WIDTH, &curW);
			eglQuerySurface(mData.eglDisplay, mData.eglSurface, EGL_HEIGHT, &curH);
			const math::NkVec2u taille = window.GetSize();
			const EGLint wantW = static_cast<EGLint>(taille.x);
			const EGLint wantH = static_cast<EGLint>(taille.y);
			if (wantW <= 0 || wantH <= 0 || (curW == wantW && curH == wantH)) {
				return true; // conforme (ou taille de fenêtre pas encore connue)
			}
			logger.Infof("[NkOpenGL] surface %dx%d != fenetre %dx%d -> recreation\n", (int)curW, (int)curH,
						 (int)wantW, (int)wantH);
		}
#endif

		// 1. Libere le current context (eglDestroySurface ne marche pas si la
		//    surface est encore courante).
		eglMakeCurrent(mData.eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);

		// 2. Detruit l'ancienne surface (qui pointe sur un ANativeWindow detruit).
		if (mData.eglSurface != EGL_NO_SURFACE) {
			eglDestroySurface(mData.eglDisplay, mData.eglSurface);
			mData.eglSurface = EGL_NO_SURFACE;
		}

#if defined(NKENTSEU_WINDOWING_WAYLAND) && NKENTSEU_OPENGL_HAS_WAYLAND_EGL
		// Wayland : il faut aussi recreer l'wl_egl_window
		if (mData.eglNativeWindow) {
			// Retire la reference cote fenetre AVANT de detruire l'objet :
			// un configure recu ensuite utiliserait un pointeur pendant.
			NkWaylandClearEglWindow(mData.eglNativeWindow);
			wl_egl_window_destroy(static_cast<wl_egl_window *>(mData.eglNativeWindow));
			mData.eglNativeWindow = nullptr;
		}
		const int width = mData.width > 0 ? (int)mData.width : 1;
		const int height = mData.height > 0 ? (int)mData.height : 1;
		wl_egl_window *wlEglWindow = wl_egl_window_create(surf.surface, width, height);
		if (!wlEglWindow) {
			return false;
		}
		mData.eglNativeWindow = wlEglWindow;
		// Meme enregistrement que dans InitEGL : ce chemin de RECREATION doit
		// lui aussi confier le wl_egl_window a la fenetre, sinon un configure
		// recu ensuite ne le redimensionnerait plus.
		NkWaylandSetEglWindow(surf.surface, wlEglWindow);
		EGLNativeWindowType nwin = reinterpret_cast<EGLNativeWindowType>(wlEglWindow);
#else
		// Android : on stocke le nouveau ANativeWindow et on l'utilise direct
		mData.eglNativeWindow = NK_NATIVE_WIN(surf);
		EGLNativeWindowType nwin = reinterpret_cast<EGLNativeWindowType>(NK_NATIVE_WIN(surf));
#endif

#if defined(NKENTSEU_PLATFORM_HARMONYOS)
		NkHarmonyAlignerTampon(NK_NATIVE_WIN(surf), surf.width, surf.height);
#endif

		// 3. Cree une nouvelle eglSurface attachee au nouveau native window.
		mData.eglSurface = eglCreateWindowSurface(mData.eglDisplay, mData.eglConfig, nwin, nullptr);
		if (mData.eglSurface == EGL_NO_SURFACE) {
			return false;
		}

		// 4. Re-bind le contexte sur la nouvelle surface.
		if (eglMakeCurrent(mData.eglDisplay, mData.eglSurface, mData.eglSurface, mData.eglContext) != EGL_TRUE) {
			return false;
		}
		eglSwapInterval(mData.eglDisplay, mVSync ? 1 : 0);

		// Même règle qu'à l'initialisation : c'est la FENÊTRE qui fait autorité
		// (eglQuerySurface transpose sur HarmonyOS, cf. le commentaire là-bas).
		// Cette reprise reste nécessaire pour qu'une rotation ne laisse pas le
		// contexte sur l'ancienne géométrie.
		if (surf.width > 0 && surf.height > 0) {
			mData.width = surf.width;
			mData.height = surf.height;
		}
		return true;
#else
		// PC / iOS / Web : surface non perdue par le system. No-op.
		(void)window;
		return true;
#endif
	}

	void NkOpenGLContext::ReleaseCurrent() {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		wglMakeCurrent(nullptr, nullptr);
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
		glXMakeCurrent(mData.display, None, nullptr);
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
		eglMakeCurrent(mData.eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
#endif
	}

	NkOpenGLContext *NkOpenGLContext::CreateSharedContext(const NkWindow &window) {
		if (!mIsValid)
			return nullptr;
		auto *shared = nkentseu::memory::NkGetDefaultAllocator().New<NkOpenGLContext>();
		shared->mSharedParent = this;
		NkContextDesc sharedDesc = mDesc;
		if (!shared->Initialize(window, sharedDesc)) {
			nkentseu::memory::NkGetDefaultAllocator().Delete(shared);
			return nullptr;
		}
		return shared;
	}

// =============================================================================
//  WGL â€” Windows
// =============================================================================
#if defined(NKENTSEU_PLATFORM_WINDOWS)

	static PIXELFORMATDESCRIPTOR BuildPFD(const NkWGLFallbackPixelFormat &f) {
		PIXELFORMATDESCRIPTOR pfd = {};
		pfd.nSize = sizeof(pfd);
		pfd.nVersion = f.version;
		pfd.dwFlags = static_cast<DWORD>(f.flags);
		pfd.iPixelType = (f.pixelType == NkPFDPixelType::NK_PFDPixelType_RGBA) ? PFD_TYPE_RGBA : PFD_TYPE_COLORINDEX;
		pfd.cColorBits = f.colorBits;
		pfd.cAlphaBits = f.alphaBits;
		pfd.cDepthBits = f.depthBits;
		pfd.cStencilBits = f.stencilBits;
		pfd.cAccumBits = f.accumBits;
		pfd.cAuxBuffers = f.auxBuffers;
		pfd.iLayerType = PFD_MAIN_PLANE;
		return pfd;
	}

	bool NkOpenGLContext::InitWGL(const NkSurfaceDesc &surf, const NkOpenGLDesc &gl) {
#ifdef NK_NO_GLAD2
		// (03/12/2026, antialiasing-3) local a cette fonction : un champ de plus dans NkOpenGLContextData.h changerait
		// la disposition lue par NkNativeContextAccess.h, donc par tous ses utilisateurs.
		using NkReadAttributeFormatWgl = BOOL(WINAPI *)(HDC, int, int, UINT, const int *, int *);
		NkReadAttributeFormatWgl readAttributeFormat = nullptr;
#endif
		mData.hwnd = static_cast<HWND>(surf.hwnd);
		mData.hdc = GetDC(mData.hwnd);
		if (!mData.hdc) {
			NK_GL_ERR("GetDC failed\n");
			return false;
		}

		// Ã‰tape 1 â€” Bootstrap avec NkWGLFallbackPixelFormat (configurable utilisateur)
		//
		// (03/12/2026, antialiasing-1) L'AMORCE SE FAIT SUR UNE FENETRE JETABLE, plus sur la vraie. Windows ne pose le
		// format de pixel d'une fenetre qu'UNE fois : l'amorce le posait sur la vraie fenetre, et le SetPixelFormat
		// final (format ARB : MSAA, sRGB...) echouait en silence. Mesure du banc du lissage (UnkenyPlayer
		// --banc-lissage --backend=opengl, RTX 3070, pilote 616.92) : WGL_SAMPLES_ARB=4 demande, GL_SAMPLES=0 obtenu,
		// bords en escalier. La fenetre jetable est de la classe predefinie STATIC, jamais montree, detruite aussitot.
		// L'amorce d'avant, sur mData.hdc, est gardee en commentaire :
		//   int tmpFmt = ChoosePixelFormat(mData.hdc, &pfd); SetPixelFormat(mData.hdc, tmpFmt, &pfd);
		//   HGLRC tmpCtx = wglCreateContext(mData.hdc); wglMakeCurrent(mData.hdc, tmpCtx); gladLoadWGL(mData.hdc, ...)
		HWND bootstrapWnd = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr),
										 nullptr);
		HDC bootstrapDc = bootstrapWnd != nullptr ? GetDC(bootstrapWnd) : nullptr;
		auto releaseBootstrap = [&]() {
			if (bootstrapDc != nullptr && bootstrapWnd != nullptr)
				ReleaseDC(bootstrapWnd, bootstrapDc);
			if (bootstrapWnd != nullptr)
				DestroyWindow(bootstrapWnd);
			bootstrapDc = nullptr;
			bootstrapWnd = nullptr;
		};
		if (bootstrapDc == nullptr) {
			NK_GL_ERR("Bootstrap : fenetre d'amorce impossible\n");
			releaseBootstrap();
			return false;
		}
		PIXELFORMATDESCRIPTOR pfd = BuildPFD(gl.wglFallback);
		int tmpFmt = ChoosePixelFormat(bootstrapDc, &pfd);
		if (!tmpFmt || !SetPixelFormat(bootstrapDc, tmpFmt, &pfd)) {
			NK_GL_ERR("Bootstrap SetPixelFormat failed\n");
			releaseBootstrap();
			return false;
		}
		HGLRC tmpCtx = wglCreateContext(bootstrapDc);
		if (!tmpCtx) {
			NK_GL_ERR("Bootstrap wglCreateContext failed\n");
			releaseBootstrap();
			return false;
		}
		wglMakeCurrent(bootstrapDc, tmpCtx);

		// Ã‰tape 2 â€” Charger les extensions WGL ARB
#ifndef NK_NO_GLAD2
		if (!gladLoadWGL(bootstrapDc, (GLADloadfunc)wglGetProcAddress)) {
			NK_GL_ERR("gladLoadWGL failed\n");
			wglMakeCurrent(nullptr, nullptr);
			wglDeleteContext(tmpCtx);
			releaseBootstrap();
			return false;
		}
#else
		mData._wglCreateCtxARB = (PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");
		mData._wglChoosePFARB = (PFNWGLCHOOSEPIXELFORMATARBPROC)wglGetProcAddress("wglChoosePixelFormatARB");
		mData._wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
		// (03/12/2026, antialiasing-3) la lecture des echantillons du format retenu, comme la branche glad (etape 3)
		readAttributeFormat = (NkReadAttributeFormatWgl)wglGetProcAddress("wglGetPixelFormatAttribivARB");
		if (!mData._wglCreateCtxARB || !mData._wglChoosePFARB) {
			NK_GL_ERR("WGL ARB extensions not found â€” driver too old?\n");
			wglMakeCurrent(nullptr, nullptr);
			wglDeleteContext(tmpCtx);
			releaseBootstrap();
			return false;
		}
#endif
		wglMakeCurrent(nullptr, nullptr);
		wglDeleteContext(tmpCtx);
		releaseBootstrap();

		// Ã‰tape 3 â€” Pixel format ARB final (attributs issus de NkOpenGLDesc)
		const int pfAttribs[] = {WGL_DRAW_TO_WINDOW_ARB,
								 1,
								 WGL_SUPPORT_OPENGL_ARB,
								 1,
								 WGL_DOUBLE_BUFFER_ARB,
								 gl.doubleBuffer ? 1 : 0,
								 WGL_PIXEL_TYPE_ARB,
								 WGL_TYPE_RGBA_ARB,
								 WGL_COLOR_BITS_ARB,
								 gl.colorBits,
								 WGL_RED_BITS_ARB,
								 gl.redBits,
								 WGL_GREEN_BITS_ARB,
								 gl.greenBits,
								 WGL_BLUE_BITS_ARB,
								 gl.blueBits,
								 WGL_ALPHA_BITS_ARB,
								 gl.alphaBits,
								 WGL_DEPTH_BITS_ARB,
								 gl.depthBits,
								 WGL_STENCIL_BITS_ARB,
								 gl.stencilBits,
								 WGL_SAMPLE_BUFFERS_ARB,
								 gl.msaaSamples > 1 ? 1 : 0,
								 WGL_SAMPLES_ARB,
								 gl.msaaSamples,
								 WGL_FRAMEBUFFER_SRGB_CAPABLE_ARB,
								 gl.srgbFramebuffer ? 1 : 0,
								 0};
		int pixFmt = 0;
		UINT numFmt = 0;
		// (03/12/2026, antialiasing-1) LE LISSAGE DEMANDE N'EMPECHE JAMAIS DE DEMARRER : un pilote sans format
		// multi-echantillonne a ce nombre d'echantillons (une machine virtuelle, un pilote logiciel) rendait « failed »
		// et la fenetre ne s'ouvrait pas. On retente alors SANS echantillons, et le journal le dit (comme le repli EGL).
		int pfNoMsaa[sizeof(pfAttribs) / sizeof(pfAttribs[0])];
		for (usize k = 0; k < sizeof(pfAttribs) / sizeof(pfAttribs[0]); ++k)
			pfNoMsaa[k] = pfAttribs[k];
		for (usize k = 0; k + 1u < sizeof(pfAttribs) / sizeof(pfAttribs[0]); k += 2u) {
			if (pfNoMsaa[k] == WGL_SAMPLE_BUFFERS_ARB || pfNoMsaa[k] == WGL_SAMPLES_ARB)
				pfNoMsaa[k + 1u] = 0;
		}
#ifndef NK_NO_GLAD2
		if ((!wglChoosePixelFormatARB(mData.hdc, pfAttribs, nullptr, 1, &pixFmt, &numFmt) || numFmt == 0) &&
			gl.msaaSamples > 1) {
			NK_GL_LOG("MSAA x%d refuse par le pilote : format sans echantillons\n", gl.msaaSamples);
			numFmt = 0;
			(void)wglChoosePixelFormatARB(mData.hdc, pfNoMsaa, nullptr, 1, &pixFmt, &numFmt);
		}
		if (numFmt == 0) {
			NK_GL_ERR("wglChoosePixelFormatARB failed\n");
			return false;
		}
		{
			// (03/12/2026, antialiasing-1) les echantillons du format RETENU, lus a la source (GL_SAMPLES, lu plus tard,
			// rendait 0 alors que le bord etait lisse : il depend du tampon lie a ce moment-la)
			const int key = WGL_SAMPLES_ARB;
			int value = 0;
			if (wglGetPixelFormatAttribivARB != nullptr &&
				wglGetPixelFormatAttribivARB(mData.hdc, pixFmt, 0, 1, &key, &value))
				mObtainedSamples = static_cast<int32>(value);
		}
#else
		(void)pfNoMsaa;
		if (!mData._wglChoosePFARB(mData.hdc, pfAttribs, nullptr, 1, &pixFmt, &numFmt) || numFmt == 0) {
			NK_GL_ERR("wglChoosePixelFormatARB (manual) failed\n");
			return false;
		}
		{
			// (03/12/2026, antialiasing-3) les echantillons du format RETENU, lus a la source, comme la branche glad :
			// cette branche (celle de Windows) ne les lisait pas, et la fenetre se croyait sans MSAA.
			const int key = WGL_SAMPLES_ARB;
			int value = 0;
			if (readAttributeFormat != nullptr && readAttributeFormat(mData.hdc, pixFmt, 0, 1, &key, &value))
				mObtainedSamples = static_cast<int32>(value);
		}
#endif

		// SetPixelFormat final (PFD en output â€” obligatoire mÃªme avec ARB)
		PIXELFORMATDESCRIPTOR finalPfd = {};
		DescribePixelFormat(mData.hdc, pixFmt, sizeof(finalPfd), &finalPfd);
		if (!SetPixelFormat(mData.hdc, pixFmt, &finalPfd)) {
			// (03/12/2026, antialiasing-1) plus jamais en silence : c'est ainsi que le MSAA se perdait
			NK_GL_ERR("SetPixelFormat final refuse (format deja pose sur cette fenetre ?)\n");
		}

		// Ã‰tape 4 â€” Contexte final avec attributs version/profil
		int ctxFlags = 0;
		if (HasFlag(gl.contextFlags, NkGLContextFlags::NK_GLContextFlags_Debug))
			ctxFlags |= WGL_CONTEXT_DEBUG_BIT_ARB;
		if (HasFlag(gl.contextFlags, NkGLContextFlags::NK_GLContextFlags_Forward_Compat))
			ctxFlags |= WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB;
		if (HasFlag(gl.contextFlags, NkGLContextFlags::NK_GLContextFlags_Robust_Access))
			ctxFlags |= WGL_CONTEXT_ROBUST_ACCESS_BIT_ARB;

		int profileMask =
			(gl.profile == NkGLProfile::NK_GLProfile_Core) ? WGL_CONTEXT_CORE_PROFILE_BIT_ARB : WGL_CONTEXT_COMPAT_PROFILE_BIT_ARB;

		const int ctxAttribs[] = {WGL_CONTEXT_MAJOR_VERSION_ARB,
								  gl.majorVersion,
								  WGL_CONTEXT_MINOR_VERSION_ARB,
								  gl.minorVersion,
								  WGL_CONTEXT_PROFILE_MASK_ARB,
								  profileMask,
								  WGL_CONTEXT_FLAGS_ARB,
								  ctxFlags,
								  0};

		// Partage de ressources : contexte parent transmis comme shareContext
		HGLRC shareCtx = mSharedParent ? mSharedParent->mData.hglrc : nullptr;
#ifndef NK_NO_GLAD2
		mData.hglrc = wglCreateContextAttribsARB(mData.hdc, shareCtx, ctxAttribs);
#else
		mData.hglrc = mData._wglCreateCtxARB(mData.hdc, shareCtx, ctxAttribs);
#endif
		if (!mData.hglrc) {
			NK_GL_ERR("wglCreateContextAttribsARB failed\n");
			return false;
		}
		wglMakeCurrent(mData.hdc, mData.hglrc);

		// Ã‰tape 5 â€” VSync
#ifndef NK_NO_GLAD2
		if (GLAD_WGL_EXT_swap_control) {
			int interval = (int)gl.swapInterval;
			if (gl.swapInterval == NkGLSwapInterval::NK_GLSwapInterval_Adaptive_VSync && !GLAD_WGL_EXT_swap_control_tear)
				interval = 1; // Fallback VSync classique
			wglSwapIntervalEXT(interval);
		}
#else
		if (mData._wglSwapIntervalEXT)
			mData._wglSwapIntervalEXT(gl.swapInterval == NkGLSwapInterval::NK_GLSwapInterval_Immediate ? 0 : 1);
#endif

		NK_GL_LOG("WGL OK (GL %d.%d %s)\n", gl.majorVersion, gl.minorVersion,
				  gl.profile == NkGLProfile::NK_GLProfile_Core ? "Core" : "Compat");
		return true;
	}

	void NkOpenGLContext::ShutdownWGL() {
		wglMakeCurrent(nullptr, nullptr);
		if (mData.hglrc) {
			wglDeleteContext(mData.hglrc);
			mData.hglrc = nullptr;
		}
		if (mData.hdc && mData.hwnd) {
			ReleaseDC(mData.hwnd, mData.hdc);
			mData.hdc = nullptr;
		}
	}

	void NkOpenGLContext::SwapWGL() {
		SwapBuffers(mData.hdc);
	}

	void NkOpenGLContext::SetVSyncWGL(bool on) {
#ifndef NK_NO_GLAD2
		if (GLAD_WGL_EXT_swap_control)
			wglSwapIntervalEXT(on ? 1 : 0);
#else
		if (mData._wglSwapIntervalEXT)
			mData._wglSwapIntervalEXT(on ? 1 : 0);
#endif
	}
#endif // WINDOWS

// =============================================================================
//  GLX â€” Linux XLib / XCB
// =============================================================================
#if defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)

	bool NkOpenGLContext::InitGLX(const NkSurfaceDesc &surf, const NkOpenGLDesc &gl) {
#if defined(NKENTSEU_WINDOWING_XCB)
		// XCB utilise le bridge Xlib pour GLX
		mData.display = XOpenDisplay(nullptr);
		if (!mData.display) {
			NK_GL_ERR("XOpenDisplay failed\n");
			return false;
		}
		mData.window = (::Window)surf.window;
#else
		mData.display = static_cast<Display *>(surf.display);
		mData.window = (::Window)surf.window;
#endif
		if (!mData.display || !mData.window) {
			NK_GL_ERR("Invalid X11 handles for GLX\n");
			return false;
		}
		int screen = DefaultScreen(mData.display);

		const char *wslInterop = std::getenv("WSL_INTEROP");
		const char *wslDistro = std::getenv("WSL_DISTRO_NAME");
		const bool runningInWsl = (wslInterop && *wslInterop) || (wslDistro && *wslDistro);

#ifndef NK_NO_GLAD2
		// gladLoaderLoadGLX (dlopen libGL) charge les fonctions GLX (glXQueryVersion,
		// glXChooseFBConfig, glXCreateContextAttribsARB...). INDISPENSABLE : sans ca ces
		// fonctions sont des pointeurs glad NULL -> crash des glXQueryVersion. On le fait
		// AUSSI sous WSL (l'ancien "skip" provoquait justement ce crash).
		(void)runningInWsl;
		if (!gladLoaderLoadGLX(mData.display, screen)) {
			NK_GL_ERR("gladLoaderLoadGLX failed (GLX indisponible ?)\n");
			return false;
		}
#endif

		int glxMajor = 0;
		int glxMinor = 0;
		if (!glXQueryVersion(mData.display, &glxMajor, &glxMinor) || (glxMajor == 1 && glxMinor < 3)) {
			NK_GL_ERR("GLX 1.3+ required\n");
			return false;
		}

		// FBConfig â€” rÃ©utiliser celui injectÃ© par PrepareWindowConfig ou en choisir un
		GLXFBConfig fbConfig = nullptr;
		uintptr fbPtr = surf.appliedHints.Get(NkSurfaceHintKey::NK_SurfaceHintKey_GLX_Fb_Config_Ptr, 0);
		if (fbPtr) {
			fbConfig = reinterpret_cast<GLXFBConfig>(fbPtr);
			NK_GL_LOG("GLX: reuse FBConfig from PrepareWindowConfig\n");
		} else {
			const NkGLXHints &h = gl.glxHints;
			int drawBits = GLX_WINDOW_BIT;
			if (h.allowPixmap)
				drawBits |= GLX_PIXMAP_BIT;
			if (h.allowPbuffer)
				drawBits |= GLX_PBUFFER_BIT;

			VisualID windowVisualId = 0;
			XWindowAttributes winAttrs{};
			if (XGetWindowAttributes(mData.display, mData.window, &winAttrs) != 0 && winAttrs.visual != nullptr) {
				windowVisualId = XVisualIDFromVisual(winAttrs.visual);
			}

			const int fbAttribsNoVisual[] = {GLX_RENDER_TYPE,
											 h.floatingPointFB ? GLX_RGBA_FLOAT_BIT_ARB : GLX_RGBA_BIT,
											 GLX_DRAWABLE_TYPE,
											 drawBits,
											 GLX_X_VISUAL_TYPE,
											 GLX_TRUE_COLOR,
											 GLX_RED_SIZE,
											 h.redBits,
											 GLX_GREEN_SIZE,
											 h.greenBits,
											 GLX_BLUE_SIZE,
											 h.blueBits,
											 GLX_ALPHA_SIZE,
											 h.alphaBits,
											 GLX_DEPTH_SIZE,
											 gl.depthBits,
											 GLX_STENCIL_SIZE,
											 gl.stencilBits,
											 GLX_DOUBLEBUFFER,
											 gl.doubleBuffer ? True : False,
											 GLX_STEREO,
											 h.stereoRendering ? True : False,
											 GLX_SAMPLE_BUFFERS,
											 gl.msaaSamples > 1 ? 1 : 0,
											 GLX_SAMPLES,
											 gl.msaaSamples,
											 None};
			const int fbAttribsWithVisual[] = {GLX_RENDER_TYPE,
											   h.floatingPointFB ? GLX_RGBA_FLOAT_BIT_ARB : GLX_RGBA_BIT,
											   GLX_DRAWABLE_TYPE,
											   drawBits,
											   GLX_X_VISUAL_TYPE,
											   GLX_TRUE_COLOR,
											   GLX_RED_SIZE,
											   h.redBits,
											   GLX_GREEN_SIZE,
											   h.greenBits,
											   GLX_BLUE_SIZE,
											   h.blueBits,
											   GLX_ALPHA_SIZE,
											   h.alphaBits,
											   GLX_DEPTH_SIZE,
											   gl.depthBits,
											   GLX_STENCIL_SIZE,
											   gl.stencilBits,
											   GLX_DOUBLEBUFFER,
											   gl.doubleBuffer ? True : False,
											   GLX_STEREO,
											   h.stereoRendering ? True : False,
											   GLX_SAMPLE_BUFFERS,
											   gl.msaaSamples > 1 ? 1 : 0,
											   GLX_SAMPLES,
											   gl.msaaSamples,
											   GLX_VISUAL_ID,
											   static_cast<int>(windowVisualId),
											   None};
			const int *fbAttribs = windowVisualId ? fbAttribsWithVisual : fbAttribsNoVisual;
			int count = 0;
			GLXFBConfig *cfgs = glXChooseFBConfig(mData.display, screen, fbAttribs, &count);
			// (11/12/2026, plateformes-2) LE REPLI GLX, comme celui de WGL (antialiasing-1) et d'EGL : le lissage ou
			// l'alpha demandes n'empechent jamais de demarrer. Sous Xvfb (llvmpipe, le banc Linux de NKORA), AUCUNE
			// configuration n'a d'echantillons, et le visuel 24 bits de la fenetre n'en a aucune avec alpha 8 : le jeu
			// s'arretait sur « glXChooseFBConfig failed » (mesure 07:25 : 240 configurations, 0 multi-echantillonnee).
			// On retente SANS echantillons, puis aussi sans alpha (le visuel de la fenetre decide), et le journal le
			// dit. Contre-epreuve : NK_GLX_SANS_REPLI=1 (l'ancien comportement : le banc Linux rougit).
			const char *sansRepli = nkentseu::env::GetEnvVar("NK_GLX_SANS_REPLI");
			if ((!cfgs || count == 0) && !(sansRepli != nullptr && sansRepli[0] == '1')) {
				int repli[sizeof(fbAttribsWithVisual) / sizeof(fbAttribsWithVisual[0])] = {};
				const usize n = windowVisualId ? sizeof(fbAttribsWithVisual) / sizeof(fbAttribsWithVisual[0])
											   : sizeof(fbAttribsNoVisual) / sizeof(fbAttribsNoVisual[0]);
				for (usize k = 0; k < n; ++k)
					repli[k] = fbAttribs[k];
				for (int etape = 0; etape < 2 && (!cfgs || count == 0); ++etape) {
					for (usize k = 0; k + 1u < n; k += 2u) {
						if (repli[k] == GLX_SAMPLE_BUFFERS || repli[k] == GLX_SAMPLES || (etape == 1 && repli[k] == GLX_ALPHA_SIZE))
							repli[k + 1u] = 0;
					}
					if (cfgs)
						XFree(cfgs);
					count = 0;
					cfgs = glXChooseFBConfig(mData.display, screen, repli, &count);
					NK_GL_LOG("GLX : aucune configuration demandee ; repli %s : %d configuration(s)\n",
							  etape == 0 ? "sans echantillons" : "sans echantillons ni alpha", count);
				}
			}
			if (!cfgs || count == 0) {
				NK_GL_ERR("glXChooseFBConfig failed\n");
				return false;
			}
			fbConfig = mData.fbConfig = cfgs[0];
			XFree(cfgs);
		}

		int ctxFlags = 0;
		if (HasFlag(gl.contextFlags, NkGLContextFlags::NK_GLContextFlags_Debug))
			ctxFlags |= GLX_CONTEXT_DEBUG_BIT_ARB;
		if (HasFlag(gl.contextFlags, NkGLContextFlags::NK_GLContextFlags_Forward_Compat))
			ctxFlags |= GLX_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB;

		int profileMask = (gl.profile == NkGLProfile::NK_GLProfile_Core) ? GLX_CONTEXT_CORE_PROFILE_BIT_ARB
															: GLX_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB;

		const int ctxAttribs[] = {GLX_CONTEXT_MAJOR_VERSION_ARB,
								  gl.majorVersion,
								  GLX_CONTEXT_MINOR_VERSION_ARB,
								  gl.minorVersion,
								  GLX_CONTEXT_PROFILE_MASK_ARB,
								  profileMask,
								  GLX_CONTEXT_FLAGS_ARB,
								  ctxFlags,
								  None};

		GLXContext shareCtx = mSharedParent ? mSharedParent->mData.context : nullptr;

		using FnType = GLXContext (*)(Display *, GLXFBConfig, GLXContext, Bool, const int *);
		auto fn = (FnType)glXGetProcAddressARB((const GLubyte *)"glXCreateContextAttribsARB");

		// ── Version demandee, puis REPLI (2026-09-24) ─────────────────────────
		// Avant : la version demandee (4.6) etait passee telle quelle. Un pilote
		// qui ne l'a pas (Mesa llvmpipe = 4.5, carte ancienne, Xvfb) repond par
		// une ERREUR X11 (GLXBadFBConfig / BadMatch), et le gestionnaire par
		// defaut de Xlib TERMINE le processus : le test `!mData.context` plus bas
		// n'etait jamais atteint. Mesure : NKCode mourait au demarrage sous Xvfb
		// (CI), et ne demarrait sous WSLg que par le chemin legacy reserve a WSL.
		// Remede (celui de GLFW) : intercepter les erreurs X le temps de la
		// creation, descendre les versions, puis le contexte legacy -- pour
		// TOUTES les machines. La suite accepte deja une version plus basse
		// (« GL x demande, y obtenu - on continue »).
		if (fn && !runningInWsl) {
			static bool sErreurGlx = false;
			struct Guard {
				static int Handler(Display *, XErrorEvent *) {
					sErreurGlx = true;
					return 0;
				}
			};
			int (*ancien)(Display *, XErrorEvent *) = XSetErrorHandler(&Guard::Handler);
			const int essais[][2] = {{gl.majorVersion, gl.minorVersion}, {4, 5}, {4, 3}, {3, 3}};
			for (const auto &v : essais) {
				const bool plusBas = (v[0] < gl.majorVersion) || (v[0] == gl.majorVersion && v[1] < gl.minorVersion);
				if (&v != &essais[0] && !plusBas)
					continue;
				int attribs[sizeof(ctxAttribs) / sizeof(ctxAttribs[0])];
				for (size_t i = 0; i < sizeof(ctxAttribs) / sizeof(ctxAttribs[0]); ++i)
					attribs[i] = ctxAttribs[i];
				attribs[1] = v[0];
				attribs[3] = v[1];
				sErreurGlx = false;
				GLXContext c = fn(mData.display, fbConfig, shareCtx, True, attribs);
				XSync(mData.display, False);
				if (c && !sErreurGlx) {
					mData.context = c;
					if (&v != &essais[0])
						NK_GL_LOG("GLX: GL %d.%d refuse par le pilote, contexte %d.%d obtenu\n",
								  gl.majorVersion, gl.minorVersion, v[0], v[1]);
					break;
				}
				if (c)
					glXDestroyContext(mData.display, c);
			}
			XSync(mData.display, False);
			XSetErrorHandler(ancien);
			if (!mData.context)
				NK_GL_LOG("GLX: aucune version moderne acceptee -> contexte legacy\n");
		}
		if (!mData.context) {
			NK_GL_LOG("Using legacy GLX context path%s\n", runningInWsl ? " (WSL)" : "");
			mData.context = glXCreateNewContext(mData.display, fbConfig, GLX_RGBA_TYPE, shareCtx, True);
		}

		if (!mData.context) {
			NK_GL_ERR("GLX context creation failed\n");
			return false;
		}
		if (!glXMakeCurrent(mData.display, mData.window, mData.context)) {
			NK_GL_ERR("glXMakeCurrent failed\n");
			glXDestroyContext(mData.display, mData.context);
			mData.context = nullptr;
			return false;
		}
		SetVSyncGLX(gl.swapInterval != NkGLSwapInterval::NK_GLSwapInterval_Immediate);

		// Version DEMANDEE seulement : l'obtenue peut etre plus basse (repli
		// ci-dessus), et LoadOpenGLEntryPoints la mesure et la journalise.
		NK_GL_LOG("GLX OK (GL %d.%d demande)\n", gl.majorVersion, gl.minorVersion);
		return true;
	}

	void NkOpenGLContext::ShutdownGLX() {
		glXMakeCurrent(mData.display, None, nullptr);
		if (mData.context) {
			glXDestroyContext(mData.display, mData.context);
			mData.context = nullptr;
		}
#if defined(NKENTSEU_WINDOWING_XCB)
		if (mData.display) {
			XCloseDisplay(mData.display);
			mData.display = nullptr;
		}
#endif
	}

	void NkOpenGLContext::SwapGLX() {
		glXSwapBuffers(mData.display, mData.window);
	}

	void NkOpenGLContext::SetVSyncGLX(bool on) {
		using FnEXT = void (*)(Display *, GLXDrawable, int);
		using FnMESA = int (*)(unsigned int);
		using FnSGI = int (*)(int);

		auto fnExt = (FnEXT)glXGetProcAddressARB((const GLubyte *)"glXSwapIntervalEXT");
		if (fnExt) {
			fnExt(mData.display, mData.window, on ? 1 : 0);
			return;
		}

		auto fnMesa = (FnMESA)glXGetProcAddressARB((const GLubyte *)"glXSwapIntervalMESA");
		if (fnMesa) {
			fnMesa(on ? 1u : 0u);
			return;
		}

		auto fnSgi = (FnSGI)glXGetProcAddressARB((const GLubyte *)"glXSwapIntervalSGI");
		if (fnSgi) {
			fnSgi(on ? 1 : 0);
		}
	}
#endif // XLIB/XCB

// =============================================================================
//  EGL â€” Wayland / Android
// =============================================================================
#if defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)

	bool NkOpenGLContext::InitEGL(const NkSurfaceDesc &surf, const NkOpenGLDesc &gl) {
		logger.Warn("[NkOpenGL][DBG] InitEGL begin");
#ifndef NK_NO_GLAD2
		// Bootstrap glad EGL : avec glad, eglGetDisplay/eglInitialize/... sont des pointeurs
		// de fonction glad NULL tant que rien ne les charge (probleme oeuf/poule, car
		// eglGetProcAddress est lui-meme un ptr glad). gladLoaderLoadEGL(EGL_NO_DISPLAY)
		// dlopen libEGL et charge les fonctions sans display -> on peut appeler eglGetDisplay.
		if (!gladLoaderLoadEGL(EGL_NO_DISPLAY)) {
			NK_GL_ERR("gladLoaderLoadEGL(EGL_NO_DISPLAY) failed\n");
			return false;
		}
#endif
#if defined(NKENTSEU_WINDOWING_WAYLAND)
		logger.Warnf("[NkOpenGL][DBG] InitEGL wayland display=%p surface=%p", surf.display, surf.surface);
		mData.eglDisplay = eglGetDisplay((EGLNativeDisplayType)surf.display);
#else
		logger.Warnf("[NkOpenGL][DBG] InitEGL android nativeWindow=%p", NK_NATIVE_WIN(surf));
		mData.eglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
#endif
		logger.Warnf("[NkOpenGL][DBG] InitEGL eglDisplay=%p", mData.eglDisplay);
		if (mData.eglDisplay == EGL_NO_DISPLAY) {
			NK_GL_ERR("eglGetDisplay failed\n");
			return false;
		}

		EGLint major, min;
		logger.Warn("[NkOpenGL][DBG] InitEGL before eglInitialize");
		if (!eglInitialize(mData.eglDisplay, &major, &min)) {
			NK_GL_ERR("eglInitialize failed\n");
			return false;
		}
		logger.Warnf("[NkOpenGL][DBG] InitEGL eglInitialize OK %d.%d", (int)major, (int)min);
#ifndef NK_NO_GLAD2
		// Recharge glad EGL avec le display : charge les fonctions dependantes du display.
		gladLoaderLoadEGL(mData.eglDisplay);
#endif

		const NkEGLHints &h = gl.eglHints;
		// Sur les plateformes purement OpenGL ES (Android/HarmonyOS/iOS/Web), l'EGL ne
		// connait QUE l'API ES : il faut forcer ES quel que soit gl.profile (sinon
		// eglBindAPI(EGL_OPENGL_API) -> EGL_BAD_PARAMETER et eglCreateContext sur une
		// config ES -> EGL_BAD_CONFIG => ecran noir). Sur desktop (Wayland/X), on
		// respecte gl.profile (EGL peut servir du GL desktop).
#if defined(__ANDROID__) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(__OHOS__) ||                                 \
	defined(NKENTSEU_PLATFORM_HARMONYOS) || defined(__EMSCRIPTEN__) || defined(NKENTSEU_PLATFORM_IOS) ||               \
	(defined(NKENTSEU_WINDOWING_WAYLAND) && !defined(NK_NO_GLAD2))
		// Wayland+glad : on inclut glad/gles2.h (pas glad/gl.h) -> le contexte DOIT etre
		// GLES pour rester coherent avec les entry points charges (sinon glGetString NULL).
		const bool kForceES = true;
#else
		const bool kForceES = (gl.profile == NkGLProfile::NK_GLProfile_ES);
#endif
		// Version de contexte ES demandee (3 par defaut ; respecte 2/3 si fournis).
		const EGLint kEsMajor = (kForceES && (gl.majorVersion == 2 || gl.majorVersion == 3)) ? gl.majorVersion : 3;

		int renderType = kForceES ? EGL_OPENGL_ES3_BIT : EGL_OPENGL_BIT;
		int surfTypes = EGL_WINDOW_BIT | (h.pbufferSurface ? EGL_PBUFFER_BIT : 0);

		// ⚠️ NE PAS demander zéro bit d'alpha sur HarmonyOS.
		//
		// Cela a été tenté pour rendre la fenêtre opaque, en supposant que le
		// compositeur assombrissait le rendu via le canal alpha. Le résultat est
		// bien pire : l'application continue de dessiner correctement — la sonde
		// d'image lit des couleurs justes dans le framebuffer — mais son image
		// n'atteint plus l'écran du tout. Le compositeur attend une couche au
		// format RGBA ; une surface sans alpha n'est jamais composée, et l'écran
		// reste noir alors qu'aucune erreur n'est signalée, ni au rendu ni au
		// eglSwapBuffers.
		//
		// L'alpha demandé reste donc celui de la configuration.
		const EGLint alphaDemande = h.alphaBits;

		const EGLint cfgAttribs[] = {EGL_RENDERABLE_TYPE, renderType,		  EGL_SURFACE_TYPE,
									 surfTypes,			  EGL_RED_SIZE,		  h.redBits,
									 EGL_GREEN_SIZE,	  h.greenBits,		  EGL_BLUE_SIZE,
									 h.blueBits,		  EGL_ALPHA_SIZE,	  alphaDemande,
									 EGL_DEPTH_SIZE,	  gl.depthBits,		  EGL_STENCIL_SIZE,
									 gl.stencilBits,	  EGL_SAMPLE_BUFFERS, gl.msaaSamples > 1 ? 1 : 0,
									 EGL_SAMPLES,		  gl.msaaSamples,	  EGL_NONE};
		EGLint numCfg = 0;
		logger.Warn("[NkOpenGL][DBG] InitEGL before eglChooseConfig");
		eglChooseConfig(mData.eglDisplay, cfgAttribs, &mData.eglConfig, 1, &numCfg);
		logger.Warnf("[NkOpenGL][DBG] InitEGL eglChooseConfig numCfg=%d cfg=%p", (int)numCfg, mData.eglConfig);
		if (numCfg == 0) {
			// Fallback : beaucoup de GPU/emulateurs mobiles (EGL 1.4) n'exposent
			// aucune config qui satisfasse les hints stricts (MSAA + stencil + alpha
			// precis), NI EGL_OPENGL_ES3_BIT en EGL_RENDERABLE_TYPE. On retombe sur
			// une config fenetre RGB8 + depth 16 demandant EGL_OPENGL_ES2_BIT (toujours
			// present ; un contexte ES3 tourne sans probleme sur une config ES2).
			const int fbRender = kForceES ? EGL_OPENGL_ES2_BIT : EGL_OPENGL_BIT;
			const EGLint fbAttribs[] = {EGL_RENDERABLE_TYPE,
										fbRender,
										EGL_SURFACE_TYPE,
										EGL_WINDOW_BIT,
										EGL_RED_SIZE,
										8,
										EGL_GREEN_SIZE,
										8,
										EGL_BLUE_SIZE,
										8,
										EGL_DEPTH_SIZE,
										16,
										EGL_NONE};
			eglChooseConfig(mData.eglDisplay, fbAttribs, &mData.eglConfig, 1, &numCfg);
			logger.Warnf("[NkOpenGL][DBG] InitEGL fallback eglChooseConfig numCfg=%d", (int)numCfg);
		}
		if (numCfg == 0) {
			// Dernier recours : certains drivers EGL (emulateurs / appareils streames)
			// ne renvoient rien via eglChooseConfig. On enumere TOUTES les configs et
			// on prend la premiere compatible fenetre + ES2/ES3.
			logger.Warnf("[NkOpenGL][DBG] eglChooseConfig err=0x%x; enumerating via eglGetConfigs", (int)eglGetError());
			EGLint total = 0;
			eglGetConfigs(mData.eglDisplay, nullptr, 0, &total);
			if (total > 0) {
				if (total > 256)
					total = 256;
				EGLConfig all[256];
				EGLint got = 0;
				eglGetConfigs(mData.eglDisplay, all, total, &got);
				for (EGLint i = 0; i < got; ++i) {
					EGLint st = 0, rt = 0, rs = 0, gs = 0, bs = 0;
					eglGetConfigAttrib(mData.eglDisplay, all[i], EGL_SURFACE_TYPE, &st);
					eglGetConfigAttrib(mData.eglDisplay, all[i], EGL_RENDERABLE_TYPE, &rt);
					eglGetConfigAttrib(mData.eglDisplay, all[i], EGL_RED_SIZE, &rs);
					eglGetConfigAttrib(mData.eglDisplay, all[i], EGL_GREEN_SIZE, &gs);
					eglGetConfigAttrib(mData.eglDisplay, all[i], EGL_BLUE_SIZE, &bs);
					const bool windowOk = (st & EGL_WINDOW_BIT) != 0;
					const bool esOk = (rt & (EGL_OPENGL_ES2_BIT | EGL_OPENGL_ES3_BIT)) != 0;
					if (windowOk && esOk && rs >= 8 && gs >= 8 && bs >= 8) {
						mData.eglConfig = all[i];
						numCfg = 1;
						break;
					}
				}
				logger.Warnf("[NkOpenGL][DBG] eglGetConfigs total=%d picked=%d", (int)got, (int)numCfg);
			}
		}
		if (numCfg == 0) {
			NK_GL_ERR("eglChooseConfig failed\n");
			return false;
		}

#if defined(NKENTSEU_WINDOWING_WAYLAND)
#if NKENTSEU_OPENGL_HAS_WAYLAND_EGL
		const int width = static_cast<int>(surf.width > 0 ? surf.width : 1u);
		const int height = static_cast<int>(surf.height > 0 ? surf.height : 1u);
		if (!surf.surface) {
			NK_GL_ERR("Wayland surface is null\n");
			return false;
		}
		if (mData.eglNativeWindow) {
			// Retire la reference cote fenetre AVANT de detruire l'objet :
			// un configure recu ensuite utiliserait un pointeur pendant.
			NkWaylandClearEglWindow(mData.eglNativeWindow);
			wl_egl_window_destroy(static_cast<wl_egl_window *>(mData.eglNativeWindow));
			mData.eglNativeWindow = nullptr;
		}
		wl_egl_window *wlEglWindow = wl_egl_window_create(surf.surface, width, height);
		logger.Warnf("[NkOpenGL][DBG] InitEGL wl_egl_window=%p size=%dx%d", static_cast<void *>(wlEglWindow), width,
					 height);
		if (!wlEglWindow) {
			NK_GL_ERR("wl_egl_window_create failed\n");
			return false;
		}
		mData.eglNativeWindow = wlEglWindow;
		// Confie le wl_egl_window a la fenetre proprietaire de la surface :
		// elle le redimensionnera DES la reception du configure, sans attendre
		// le OnResize de l'application. Sans cela, Mesa presente un tampon a
		// l'ancienne taille juste apres une maximisation et le compositeur tue
		// la fenetre (xdg_wm_base error 4). Details dans NkWaylandWindow.cpp.
		NkWaylandSetEglWindow(surf.surface, wlEglWindow);
		EGLNativeWindowType nwin = reinterpret_cast<EGLNativeWindowType>(wlEglWindow);
#else
		NK_GL_ERR("Wayland EGL support requires <wayland-egl.h>\n");
		return false;
#endif
#else
		mData.eglNativeWindow = NK_NATIVE_WIN(surf);
		logger.Warnf("[NkOpenGL][DBG] InitEGL nativeWindow=%p", mData.eglNativeWindow);
		EGLNativeWindowType nwin = reinterpret_cast<EGLNativeWindowType>(NK_NATIVE_WIN(surf));
#endif
#if defined(NKENTSEU_PLATFORM_HARMONYOS)
		NkHarmonyAlignerTampon(NK_NATIVE_WIN(surf), surf.width, surf.height);
#endif

		logger.Warn("[NkOpenGL][DBG] InitEGL before eglCreateWindowSurface");
		mData.eglSurface = eglCreateWindowSurface(mData.eglDisplay, mData.eglConfig, nwin, nullptr);
		logger.Warnf("[NkOpenGL][DBG] InitEGL eglSurface=%p", mData.eglSurface);
		if (mData.eglSurface == EGL_NO_SURFACE) {
#if defined(NKENTSEU_WINDOWING_WAYLAND) && NKENTSEU_OPENGL_HAS_WAYLAND_EGL
			if (mData.eglNativeWindow) {
				// Retire la reference cote fenetre AVANT de detruire l'objet :
			// un configure recu ensuite utiliserait un pointeur pendant.
			NkWaylandClearEglWindow(mData.eglNativeWindow);
			wl_egl_window_destroy(static_cast<wl_egl_window *>(mData.eglNativeWindow));
				mData.eglNativeWindow = nullptr;
			}
#endif
			NK_GL_ERR("eglCreateWindowSurface failed\n");
			return false;
		}

		// Taille REELLE de la surface obtenue. Une surface de dimensions nulles
		// ou differentes de la fenetre ne montre rien, et c'est indetectable
		// autrement : la creation « reussit » et le rendu ne signale aucune
		// erreur.
		{
			EGLint sw = 0, sh = 0;
			eglQuerySurface(mData.eglDisplay, mData.eglSurface, EGL_WIDTH, &sw);
			eglQuerySurface(mData.eglDisplay, mData.eglSurface, EGL_HEIGHT, &sh);
			logger.Infof("[NkOpenGL] surface EGL %dx%d | contexte %ux%u | surf.desc %ux%u | natif %p\n", (int)sw,
						 (int)sh, mData.width, mData.height, surf.width, surf.height,
						 (void *)mData.eglNativeWindow);
		}

		logger.Warn("[NkOpenGL][DBG] InitEGL before eglBindAPI");
		eglBindAPI(kForceES ? EGL_OPENGL_ES_API : EGL_OPENGL_API);
		const EGLint ctxAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, kForceES ? kEsMajor : gl.majorVersion, EGL_NONE};
		EGLContext shareCtx = mSharedParent ? mSharedParent->mData.eglContext : EGL_NO_CONTEXT;
		logger.Warnf("[NkOpenGL][DBG] InitEGL before eglCreateContext share=%p", shareCtx);
		mData.eglContext = eglCreateContext(mData.eglDisplay, mData.eglConfig, shareCtx, ctxAttribs);
		logger.Warnf("[NkOpenGL][DBG] InitEGL eglContext=%p", mData.eglContext);
		if (mData.eglContext == EGL_NO_CONTEXT && kForceES && kEsMajor > 2) {
			// Certains drivers EGL 1.4 (emulateurs / appareils streames) n'exposent
			// que des configs ES2 et refusent un contexte ES3. On retombe sur ES2.
			logger.Warnf("[NkOpenGL][DBG] eglCreateContext ES%d failed (0x%x); retry ES2", (int)gl.majorVersion,
						 (int)eglGetError());
			const EGLint es2Attribs[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
			mData.eglContext = eglCreateContext(mData.eglDisplay, mData.eglConfig, shareCtx, es2Attribs);
			logger.Warnf("[NkOpenGL][DBG] InitEGL eglContext(ES2)=%p", mData.eglContext);
		}
		if (mData.eglContext == EGL_NO_CONTEXT) {
			if (mData.eglSurface != EGL_NO_SURFACE) {
				eglDestroySurface(mData.eglDisplay, mData.eglSurface);
				mData.eglSurface = EGL_NO_SURFACE;
			}
#if defined(NKENTSEU_WINDOWING_WAYLAND) && NKENTSEU_OPENGL_HAS_WAYLAND_EGL
			if (mData.eglNativeWindow) {
				// Retire la reference cote fenetre AVANT de detruire l'objet :
			// un configure recu ensuite utiliserait un pointeur pendant.
			NkWaylandClearEglWindow(mData.eglNativeWindow);
			wl_egl_window_destroy(static_cast<wl_egl_window *>(mData.eglNativeWindow));
				mData.eglNativeWindow = nullptr;
			}
#endif
			NK_GL_ERR("eglCreateContext failed\n");
			return false;
		}

		logger.Warn("[NkOpenGL][DBG] InitEGL before eglMakeCurrent");
		eglMakeCurrent(mData.eglDisplay, mData.eglSurface, mData.eglSurface, mData.eglContext);
		eglSwapInterval(mData.eglDisplay, gl.swapInterval == NkGLSwapInterval::NK_GLSwapInterval_Immediate ? 0 : 1);
		NK_GL_LOG("EGL OK\n");
		return true;
	}

	void NkOpenGLContext::ShutdownEGL() {
		eglMakeCurrent(mData.eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
		if (mData.eglContext != EGL_NO_CONTEXT) {
			eglDestroyContext(mData.eglDisplay, mData.eglContext);
			mData.eglContext = EGL_NO_CONTEXT;
		}
		if (mData.eglSurface != EGL_NO_SURFACE) {
			eglDestroySurface(mData.eglDisplay, mData.eglSurface);
			mData.eglSurface = EGL_NO_SURFACE;
		}
		eglTerminate(mData.eglDisplay);
		mData.eglDisplay = EGL_NO_DISPLAY;
#if defined(NKENTSEU_WINDOWING_WAYLAND) && NKENTSEU_OPENGL_HAS_WAYLAND_EGL
		if (mData.eglNativeWindow) {
			// Retire la reference cote fenetre AVANT de detruire l'objet :
			// un configure recu ensuite utiliserait un pointeur pendant.
			NkWaylandClearEglWindow(mData.eglNativeWindow);
			wl_egl_window_destroy(static_cast<wl_egl_window *>(mData.eglNativeWindow));
			mData.eglNativeWindow = nullptr;
		}
#else
		mData.eglNativeWindow = nullptr;
#endif
	}

	void NkOpenGLContext::SwapEGL() {
		// ── Sonde d'image (NK_GL_PROBE=1) ────────────────────────────────────
		// Sur appareil, la capture d'écran du système NE VOIT PAS la couche GPU :
		// elle rend l'interface du système à la place de l'application. Impossible
		// donc de juger le rendu par une capture — c'est ce qui a fait tourner en
		// rond tout un diagnostic HarmonyOS.
		//
		// On demande donc à l'application ce qu'elle a RÉELLEMENT dessiné, juste
		// avant de présenter. Le journal, lui, sort parfaitement de l'appareil.
		//
		// Lit cinq points : centre et quatre coins (rentrés de 5 %, pour éviter
		// les bordures). Les coins révèlent une image transposée ou décalée ;
		// le centre dit si la scène est en couleur ou noire.
		//
		// glReadPixels synchronise le pipeline : réservé au diagnostic, jamais
		// actif par défaut. Une image sur 60 suffit à suivre l'évolution.
		{
			static const bool sonde = [] {
#if defined(NKENTSEU_DEBUG) && (defined(NKENTSEU_PLATFORM_HARMONYOS) || defined(NKENTSEU_PLATFORM_ANDROID))
				// Sur appareil, une application ne reçoit pas l'environnement du
				// shell : la variable ne servirait à rien. En Debug, la sonde est
				// donc active d'office — c'est précisément là qu'on en a besoin,
				// et c'est le seul endroit où l'on ne peut PAS voir l'écran
				// autrement. Les builds Release n'en portent aucune trace.
				return true;
#else
				const char *v = std::getenv("NK_GL_PROBE");
				return v && *v && *v != '0';
#endif
			}();
			if (sonde && mData.width > 8 && mData.height > 8) {
				static uint64 frame = 0;
				if ((frame++ % 60u) == 0u) {
					const int w = static_cast<int>(mData.width);
					const int h = static_cast<int>(mData.height);
					const int mx = w / 20, my = h / 20; // marge de 5 %

					// Balayage d'une GRILLE, en plus des cinq points nommes.
					//
					// Cinq points ne disent pas si un ecran est vide : ils peuvent
					// tous tomber entre les elements d'interface. Compter les
					// teintes distinctes et retenir la plus claire tranche enfin
					// entre « rien n'est dessine » et « c'est dessine, mais
					// sombre » — la question sur laquelle on tournait en rond.
					{
						unsigned distinctes = 0, plusClair = 0;
						unsigned vues[64] = {};
						for (int gy = 0; gy < 8; ++gy) {
							for (int gx = 0; gx < 8; ++gx) {
								unsigned char q[4] = {0, 0, 0, 0};
								glReadPixels(mx + (w - 2 * mx) * gx / 7, my + (h - 2 * my) * gy / 7, 1, 1, GL_RGBA,
											 GL_UNSIGNED_BYTE, q);
								const unsigned c = (unsigned)q[0] << 16 | (unsigned)q[1] << 8 | q[2];
								const unsigned lum = (unsigned)q[0] + q[1] + q[2];
								if (lum > plusClair) {
									plusClair = lum;
								}
								bool connue = false;
								for (unsigned k = 0; k < distinctes && !connue; ++k) {
									connue = (vues[k] == c);
								}
								if (!connue && distinctes < 64u) {
									vues[distinctes++] = c;
								}
							}
						}
						logger.Infof("[NkGL grille] %u teintes distinctes sur 64 points, luminosite max %u/765\n",
									 distinctes, plusClair);
					}
					struct Point {
							const char *name;
							int x, y;
					};
					const Point pts[] = {
						{"centre", w / 2, h / 2},
						{"bas-gauche", mx, my}, // origine GL = bas-gauche
						{"bas-droite", w - 1 - mx, my},
						{"haut-gauche", mx, h - 1 - my},
						{"haut-droite", w - 1 - mx, h - 1 - my},
					};
					char line[256];
					int n = nkentseu::NkSnprintf(line, sizeof(line), "[NkGL sonde] %dx%d :", w, h);
					for (const Point &p : pts) {
						unsigned char px[4] = {0, 0, 0, 0};
						glReadPixels(p.x, p.y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
						n += nkentseu::NkSnprintf(line + n, sizeof(line) - (size_t)n, " %s=%02X%02X%02X/%02X", p.name, px[0],
										   px[1], px[2], px[3]);
					}
					logger.Infof("%s\n", line);
				}
			}
		}

		eglSwapBuffers(mData.eglDisplay, mData.eglSurface);
	}

	void NkOpenGLContext::SetVSyncEGL(bool on) {
		eglSwapInterval(mData.eglDisplay, on ? 1 : 0);
	}
#endif // EGL

// =============================================================================
//  macOS NSGL â€” NkOpenGLContext_macOS.mm
// =============================================================================
// InitNSGL / ShutdownNSGL / SwapNSGL sont definis dans NkOpenGLContextMacOS.mm,
// compile sous macOS par NKCanvas.jenga. (2026-09-24 : ce fichier en portait un
// BOUCHON qui renvoyait false -- et le .mm n'etait jamais compile. NKCode ne
// pouvait ouvrir AUCUNE fenetre sur Mac, et quittait avec le code 0. Mesure :
// etape « Machine vierge » de build-remote, journal de NKCode.)

// =============================================================================
//  iOS EAGL â€” NkOpenGLContext_iOS.mm
// =============================================================================
#if defined(NKENTSEU_PLATFORM_IOS)
	bool NkOpenGLContext::InitEAGL(const NkSurfaceDesc &, const NkOpenGLDesc &) {
		NK_GL_ERR("iOS: compile NkOpenGLContext_iOS.mm instead\n");
		return false;
	}

	void NkOpenGLContext::ShutdownEAGL() {
	}

	void NkOpenGLContext::SwapEAGL() {
	}
#endif

// =============================================================================
//  WebGL â€” Emscripten
// =============================================================================
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
	bool NkOpenGLContext::InitWebGL(const NkSurfaceDesc &surf, const NkOpenGLDesc &gl) {
		EmscriptenWebGLContextAttributes attrs;
		emscripten_webgl_init_context_attributes(&attrs);
		attrs.majorVersion = gl.majorVersion >= 2 ? 2 : 1;
		attrs.minorVersion = 0;
		attrs.alpha = true;
		attrs.depth = gl.depthBits > 0;
		attrs.stencil = gl.stencilBits > 0;
		attrs.antialias = gl.msaaSamples > 1;
		attrs.premultipliedAlpha = false;
		attrs.preserveDrawingBuffer = false;
		attrs.enableExtensionsByDefault = true;
		mData.canvasId = surf.canvasId;
		mData.context = emscripten_webgl_create_context(surf.canvasId, &attrs);
		if (mData.context <= 0) {
			NK_GL_ERR("WebGL context failed\n");
			return false;
		}
		emscripten_webgl_make_context_current(mData.context);
		mData.getProcAddress = &NkWebglGetProcAddressCompat;
		NK_GL_LOG("WebGL OK\n");
		return true;
	}

	void NkOpenGLContext::ShutdownWebGL() {
		if (mData.context) {
			emscripten_webgl_destroy_context(mData.context);
			mData.context = 0;
		}
	}

	void NkOpenGLContext::SwapWebGL() { /* Emscripten gÃ¨re le swap */
	}
#endif

} // namespace nkentseu
