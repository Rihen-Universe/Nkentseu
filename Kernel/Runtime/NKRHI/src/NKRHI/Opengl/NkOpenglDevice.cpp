// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkRHI_Device_GL.cpp — Implémentation OpenGL 4.3+ du NkIDevice
// Utilise Direct State Access (GL 4.5+) avec fallback OpenGL ES sur Android
// =============================================================================
#include "NkOpenglDevice.h"
#include "NkOpenglCommandBuffer.h"
#include "NKRHI/Core/NkGpuPolicy.h"
#include "NKRHI/Core/NkOrphanBindings.h" // (02/12/2026) NkRhiReadbackLogging, NkRhiSubmitMutation
#include "NKLogger/NkLog.h"
#include "NKMemory/NkAllocator.h"
#include "NKContainers/Associative/NkUnorderedMap.h"
#include <cmath>
#include <cstring>
#include <cstdarg>

// ── Contexte NSOpenGL 4.1 core (macOS) ──────────────────────────────────────
// Contexte (NkOpenglAppleContext.mm) et doublures 4.2-4.5 des fonctions que ce
// device appelle (NkOpenglCompat41.cpp) : macOS plafonne a OpenGL 4.1 core.
#include "NkOpenglCompat41.h"			// NK_GL_41 : macOS, ou simulation NK_GL_SIMULER_41
#include "NkOpenglEsNative.h"			// (24/12/2026) GLSL de bureau -> GL ES natif (Android, HarmonyOS)
#include "NKWindow/Core/NkSystemPump.h" // (25/12/2026) les événements et l'image pendant le chargement (Android)
#if defined(NKENTSEU_PLATFORM_MACOS)
#include "NkOpenglAppleContext.h"
#endif
#if defined(NK_GL_41)
#include <cstdlib> // atoi (NkGL41AdapterLigne)
#endif

// ── Contexte GLX (Linux/X11) ────────────────────────────────────────────────
// glad (via NkOpenglDevice.h) définit __gl_h_ AVANT -> <GL/glx.h> n'inclut pas
// <GL/gl.h> une 2e fois (pas de conflit avec glad). On retire ensuite les macros
// Xlib polluantes (None/Status/Success/Always) qui collisionnent avec des
// identifiants du reste de ce TU / NKRHI. True/False/Bool sont conservés (glx.h).
#if defined(NKENTSEU_WINDOWING_XLIB)
#include <cstdlib> // setenv/getenv (override version Mesa WSLg)
#include <X11/Xlib.h>
#include <glad/glx.h> // wrappers GLX glad (chargés via gladLoaderLoadGLX)
#ifdef None
#undef None
#endif
#ifdef Status
#undef Status
#endif
#ifdef Success
#undef Success
#endif
#ifdef Always
#undef Always
#endif
#endif

// ── Contexte EGL (Android/HarmonyOS) ────────────────────────────────────────
// glad/gles2.h ne peut PAS être inclus ici : son garde `__gl3_h_` entre en
// conflit avec glad/gl.h (déjà inclus par NkOpenglDevice.h, utilisé partout
// dans ce fichier via le define NK_OPENGL_ES) et déclenche un #error "already
// included". Les DEUX headers glad déclarent pourtant les MÊMES symboles
// globaux (glad_glGetIntegerv, etc. — même convention de nommage, indépendante
// du dialecte) : seule l'implémentation change selon qui est linké (gl.c sur
// desktop, gles2.c sur mobile/web). Il suffit donc de déclarer localement le
// point d'entrée du LOADER ES (gladLoadGLES2, défini dans gles2.c, qui remplit
// ces globaux) sans inclure gles2.h. glad/egl.h n'a pas ce conflit (namespace
// EGL_*/EGLxxx séparé) et peut s'inclure normalement.
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
#include <glad/egl.h>
#include <unistd.h> // usleep (repli eglCreateWindowSurface, cf. commentaire plus bas)
#if defined(NKENTSEU_PLATFORM_ANDROID)
#include <sys/system_properties.h> // (25/12/2026) contre-epreuve de l'alpha opaque : debug.nkrhi.mutation
#endif
extern "C" int gladLoadGLES2(GLADloadfunc load);
// Loader glad "dlopen" (ouvre libGLESv2.so directement) : NKCanvas s'en sert
// EXCLUSIVEMENT sur mobile car eglGetProcAddress ne resout PAS toujours les
// fonctions GLES2 CORE de la MEME implementation que celle liee au swapchain
// (couches d'emulation/trace). Utiliser ce loader = charger EXACTEMENT les
// memes entrypoints que Mou/Pong (qui s'affichent).
extern "C" int gladLoaderLoadGLES2(void);
#endif

// ── Contexte WebGL (Emscripten/WASM) ────────────────────────────────────────
// Meme contrainte de header que le bloc EGL ci-dessus : glad/gles2.h est
// inconciliable avec glad/gl.h deja inclus — on declare donc localement le
// loader ES (defini dans gles2.c, seul glad compile sur Web). Le contexte est
// cree via l'API HTML5 Emscripten (motif identique a NKWindow/Core/
// NkContext.cpp, branche NKENTSEU_PLATFORM_EMSCRIPTEN).
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include <emscripten/html5.h>
extern "C" int gladLoadGLES2(GLADloadfunc load);
// NKTEMP-DIAG : a retirer — declare le setter de post-callback de gles2.c
// (gl.h ne declare que la variante GL desktop, jamais linkee sur Web).
extern "C" void gladSetGLES2PostCallback(GLADpostcallback cb);

// NKTEMP-DIAG : a retirer (fonction libre : une lambda variadique n'est pas
// convertible en pointeur de fonction variadique sous clang/wasm).
// 2026-09-04 : (1) pour glEnable/glDisable/glIsEnabled l'argument est LU
// (va_arg) et imprime -- « GLERR in glDisable » ne disait pas QUELLE capacite,
// et c'est la capacite qu'il faut garder ; (2) une erreur REPETEE se dit UNE
// fois puis se tait : le triplet (erreur, fonction, argument) est memorise. Le
// budget global de 40 d'avant laissait passer 40 fois la MEME ligne (une par
// image), puis taisait les suivantes, differentes -- un instrument qui parle
// a chaque image est un instrument qu'on finit par ne plus lire.
static void NkWebGladPostCallback(void *, const char *name, GLADapiproc, int len_args, ...) {
	if (!glad_glGetError)
		return;
	GLenum err = glad_glGetError();
	if (err == GL_NO_ERROR)
		return;
	if (!name)
		name = "?";
	// Argument « capacite » des interrupteurs d'etat -- seul cas ou le premier
	// argument variadique est un GLenum a coup sur.
	unsigned cap = 0u;
	bool hasCap = false;
	if (len_args >= 1 &&
		(strcmp(name, "glEnable") == 0 || strcmp(name, "glDisable") == 0 || strcmp(name, "glIsEnabled") == 0)) {
		va_list ap;
		va_start(ap, len_args);
		cap = va_arg(ap, unsigned);
		va_end(ap);
		hasCap = true;
	}

	// Memoire des erreurs deja dites : table fixe, sans allocation (chemin
	// appele a chaque commande GL). `name` est un litteral de glad : stable.
	struct NkViewInfo {
			GLenum err;
			const char *name;
			unsigned cap;
	};

	static NkViewInfo sVues[32];
	static int sNb = 0;
	for (int i = 0; i < sNb; ++i)
		if (sVues[i].err == err && sVues[i].cap == cap && strcmp(sVues[i].name, name) == 0)
			return; // deja dite : silence
	if (sNb >= 32)
		return; // table pleine : borne, comme l'ancien budget
	sVues[sNb++] = {err, name, cap};
	GLint prog = 0, vao = 0, fbo = 0;
	glad_glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
	glad_glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
	glad_glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &fbo);
	if (hasCap)
		fprintf(stderr, "[WebDiag] GLERR 0x%X in %s(cap=0x%X) prog=%d vao=%d fbo=%d (dite une fois, tue ensuite)\n",
				err, name, cap, prog, vao, fbo);
	else
		fprintf(stderr, "[WebDiag] GLERR 0x%X in %s prog=%d vao=%d fbo=%d (dite une fois, tue ensuite)\n", err, name,
				prog, vao, fbo);
}
#endif

#define NK_GL_LOG(...) logger_src.Infof("[NkRHI_GL] " __VA_ARGS__)
// 🔴 UNE ERREUR SE JOURNALISE AU NIVEAU ERREUR. Jusqu'au 2026-09-07 cette
// macro appelait `Infof` : le `[ERR]` n'etait que du TEXTE dans le message,
// invisible a tout filtre de niveau. Mesure ce jour-la : les CINQ dorsaux du
// RHI faisaient pareil, pour 126 sites d'erreur au total, aucun au bon
// niveau. C'est ainsi qu'un shader refuse par le pilote a pu vivre invisible
// assez longtemps pour que Rodolf regle un parametre mort.
#define NK_GL_ERR(...) logger_src.Errorf("[NkRHI_GL][ERR] " __VA_ARGS__)
#define NK_GL_CHECK()                                                                                                  \
	do {                                                                                                               \
		GLenum e = glGetError();                                                                                       \
		if (e != GL_NO_ERROR)                                                                                          \
			NK_GL_ERR("GL error 0x%X at %s:%d\n", e, __FILE__, __LINE__);                                              \
	} while (0)

namespace nkentseu {

	// ── COMPTEURS D'ERREURS OPENGL ──────────────────────────────────────────
	// Globaux parce que le callback de GLAD est une fonction C sans contexte.
	// `gTotales` compte tout ; `gCompressees` ne compte que les televersements de
	// texture compressee — c'est celui qu'un banc exige a zero.
	static uint32 gNkGlTotalErrors = 0;
	static uint32 gNkGlCompressedErrors = 0;

	uint32 NkOpenGLDevice::GetCompressedUploadErrors() const {
		return gNkGlCompressedErrors;
	}

	static void NkGladPostCallback(void *ret, const char *name, GLADapiproc proc, int nArgs, ...) {
		(void)ret;
		(void)proc;
		(void)nArgs;
		const GLenum e = glad_glGetError();
		if (e == GL_NO_ERROR)
			return;
		++gNkGlTotalErrors;
		if (name && strstr(name, "Compressed") != nullptr)
			++gNkGlCompressedErrors;
		// Au JOURNAL, pas sur stderr : les 25 lignes du 2026-09-05 sont parties
		// dans un terminal que personne ne relisait.
		NkLog::Instance().Errorf("[NkRHI_GL] erreur %u (0x%04X) dans %s", (unsigned)e, (unsigned)e, name ? name : "?");
	}

	bool NkWebDiagEnabled() noexcept {
		// Lu UNE fois : le diagnostic est sur un chemin chaud (chaque liaison
		// de tampon), une lecture d'environnement par appel couterait plus que
		// la trace elle-meme.
		static const bool active = []() noexcept {
			// Deux sources, une seule garde : la variable d'environnement (bureau,
			// CI) et celle que la page pose depuis `?diag=1` (Emscripten mappe
			// Module.ENV sur getenv). Cote utilisateur, l'URL suffit.
			const char *v = ::getenv("NK_WEB_DIAG");
			return v && v[0] && v[0] != '0';
		}();
		return active;
	}

	namespace {
		// ── Debug callback OpenGL (GL_KHR_debug, core 4.3+) ─────────────────────
		// Route les messages drivers/validation vers NkLog avec mapping severity.
		// 'minSeverity' filtre via NkOpenGLRuntimeOptions::debugSeverityLevel :
		//   0 = NOTIFICATION (tout), 1 = LOW, 2 = MEDIUM (defaut), 3 = HIGH.
		static uint32 gGLDebugMinSeverity = 2;

		static void GLAPIENTRY GlDebugCallback(GLenum source, GLenum type, GLuint id, GLenum severity,
											   GLsizei /*length*/, const GLchar *message, const void * /*userParam*/) {
			// Mapper severity -> tier (0..3) pour filtrage.
			uint32 tier = 0;
			switch (severity) {
				case GL_DEBUG_SEVERITY_HIGH:
					tier = 3;
					break;
				case GL_DEBUG_SEVERITY_MEDIUM:
					tier = 2;
					break;
				case GL_DEBUG_SEVERITY_LOW:
					tier = 1;
					break;
				case GL_DEBUG_SEVERITY_NOTIFICATION:
					tier = 0;
					break;
				default:
					tier = 2;
					break;
			}
			if (tier < gGLDebugMinSeverity)
				return;

			const char *srcStr = "?";
			switch (source) {
				case GL_DEBUG_SOURCE_API:
					srcStr = "API";
					break;
				case GL_DEBUG_SOURCE_WINDOW_SYSTEM:
					srcStr = "WIN";
					break;
				case GL_DEBUG_SOURCE_SHADER_COMPILER:
					srcStr = "SHD";
					break;
				case GL_DEBUG_SOURCE_THIRD_PARTY:
					srcStr = "3RD";
					break;
				case GL_DEBUG_SOURCE_APPLICATION:
					srcStr = "APP";
					break;
				case GL_DEBUG_SOURCE_OTHER:
					srcStr = "OTH";
					break;
			}
			const char *typStr = "?";
			switch (type) {
				case GL_DEBUG_TYPE_ERROR:
					typStr = "ERROR";
					break;
				case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR:
					typStr = "DEPR";
					break;
				case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:
					typStr = "UB";
					break;
				case GL_DEBUG_TYPE_PORTABILITY:
					typStr = "PORT";
					break;
				case GL_DEBUG_TYPE_PERFORMANCE:
					typStr = "PERF";
					break;
				case GL_DEBUG_TYPE_MARKER:
					typStr = "MARK";
					break;
				case GL_DEBUG_TYPE_PUSH_GROUP:
					typStr = "PUSH";
					break;
				case GL_DEBUG_TYPE_POP_GROUP:
					typStr = "POP";
					break;
				case GL_DEBUG_TYPE_OTHER:
					typStr = "OTH";
					break;
			}
			switch (tier) {
				case 3:
					logger.Errorf("[NkRHI_GL][%s/%s/%u] %s", srcStr, typStr, id, message);
					break;
				case 2:
					logger.Warnf("[NkRHI_GL][%s/%s/%u] %s", srcStr, typStr, id, message);
					break;
				case 1:
					logger.Debugf("[NkRHI_GL][%s/%s/%u] %s", srcStr, typStr, id, message);
					break;
				default:
					logger.Tracef("[NkRHI_GL][%s/%s/%u] %s", srcStr, typStr, id, message);
					break;
			}
		}

		static void InstallGLDebugCallback(uint32 minSeverity) {
#if defined(NK_OPENGL_ES)
			// GL_KHR_debug est nominalement core en ES 3.2, mais certains pilotes ES
			// émulés (observé : goldfish/Adreno virtualisé, MEmu) annoncent le support
			// (fonctions résolues non-null par gladLoadGLES2) sans l'implémenter
			// réellement côté serveur -> glEnable(GL_DEBUG_OUTPUT)/glDebugMessageCallback
			// répondent "called unimplemented OpenGL ES API". Purement diagnostique
			// (RenderDoc/logs), sans impact sur le rendu voulu : désactivé sur ES,
			// comme NKCanvas qui n'utilise pas du tout cette API.
			(void)minSeverity;
			return;
#else
#if defined(NK_GL_41)
			// macOS 4.1 : KHR_debug absente. Avec glad en mode debug, `glDebugMessage*`
			// sont les enveloppes, JAMAIS nulles : c'est le pointeur BRUT qu'il faut
			// tester (sinon « GLAD: ERROR glDebugMessageCallback is NULL! » et plantage).
			if (!glad_glDebugMessageCallback || !glad_glDebugMessageControl)
				return;
#else
			if (!glDebugMessageCallback || !glDebugMessageControl)
				return;
#endif
			gGLDebugMinSeverity = minSeverity;
			glEnable(GL_DEBUG_OUTPUT);
			// GL_DEBUG_OUTPUT_SYNCHRONOUS force le driver a vider sa pipeline avant
			// chaque callback — la stack du call fautif est preservee pour breakpoint
			// mais le FPS chute (2-3x). Active uniquement en build debug.
#if defined(NKENTSEU_DEBUG)
			glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
#endif
			glDebugMessageCallback(GlDebugCallback, nullptr);
			// Activer tout, le filtrage fin est fait cote callback via gGLDebugMinSeverity.
			glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
#endif
		}
	} // namespace

#if defined(NKENTSEU_PLATFORM_WINDOWS)
	namespace {

		static PIXELFORMATDESCRIPTOR BuildFallbackPfd(const NkWGLFallbackPixelFormat &fb) {
			PIXELFORMATDESCRIPTOR pfd{};
			pfd.nSize = sizeof(pfd);
			pfd.nVersion = fb.version;
			pfd.dwFlags = static_cast<DWORD>(fb.flags);
			pfd.iPixelType =
				(fb.pixelType == NkPFDPixelType::NK_PFDPixelType_RGBA) ? PFD_TYPE_RGBA : PFD_TYPE_COLORINDEX;
			pfd.cColorBits = fb.colorBits;
			pfd.cAlphaBits = fb.alphaBits;
			pfd.cDepthBits = fb.depthBits;
			pfd.cStencilBits = fb.stencilBits;
			pfd.cAccumBits = fb.accumBits;
			pfd.cAuxBuffers = fb.auxBuffers;
			pfd.iLayerType = PFD_MAIN_PLANE;
			return pfd;
		}

		static void *NkOpenGLGetProcAddressCompat(const char *name) {
			if (!name)
				return nullptr;
			void *proc = reinterpret_cast<void *>(wglGetProcAddress(name));
			if (proc && proc != reinterpret_cast<void *>(0x1) && proc != reinterpret_cast<void *>(0x2) &&
				proc != reinterpret_cast<void *>(0x3) && proc != reinterpret_cast<void *>(-1)) {
				return proc;
			}
			static HMODULE opengl32 = GetModuleHandleA("opengl32.dll");
			return opengl32 ? reinterpret_cast<void *>(GetProcAddress(opengl32, name)) : nullptr;
		}

	} // namespace
#endif

#if defined(NKENTSEU_WINDOWING_XLIB)
	namespace {
		// Loader glad pour GLX : glXGetProcAddressARB(const GLubyte*) -> GLADapiproc.
		static GLADapiproc NkGlxGetProcCompat(const char *name) {
			if (!name)
				return nullptr;
			return reinterpret_cast<GLADapiproc>(glXGetProcAddressARB(reinterpret_cast<const GLubyte *>(name)));
		}

		// glXCreateContextAttribsARB lève des ERREURS X ASYNCHRONES (ex. GLXBadFBConfig
		// si la version/profil demandé n'est pas supporté par le FBConfig, fréquent sur
		// WSLg/Mesa). Le handler X par défaut TUE le process -> notre fallback (4.3) ne
		// s'exécute jamais. On installe un handler qui note l'erreur au lieu de crasher.
		static int gGlxCtxErr = 0;

		static int NkGlxCtxErrorHandler(Display *, XErrorEvent *) {
			gGlxCtxErr = 1;
			return 0;
		}
	} // namespace
#endif

#if defined(NKENTSEU_PLATFORM_ANDROID)
	// (25/12/2026) L'IMAGE DE CHARGEMENT QUI SUIT LA FENETRE. Sur le telephone de Rodolf (25/12), la premiere image
	// bleu nuit couvrait la MOITIE HAUTE de l'ecran, le reste noir : la fenetre a change de taille apres elle (NKWindow
	// demande la rotation a la creation de la fenetre ; mise a l'echelle de l'ecran), et personne n'a pose d'image
	// pendant le chargement : le vieux tampon restait affiche, rogne. Mesure sur l'emulateur (1080x2340 puis 1440x3088
	// pendant le chargement) : 57 % de l'ecran en bleu, la colonne du milieu bleue sur 76 % de la hauteur (2340/3088).
	// La pompe du chargement (NKWindow/Core/NkSystemPump.h) rappelle donc ce geste quand la fenetre change et toutes
	// les secondes : effacer le tampon par defaut en bleu nuit et l'echanger, l'etat GL rendu tel quel (le chargement
	// peut etre au milieu d'un rendu hors ecran : ciel, eclairage indirect). Aucun verrou du peripherique n'est pris.
	// (26/12/2026) L'echange se fait SANS attendre la synchronisation verticale pendant le chargement (intervalle 0,
	// l'intervalle demande est rendu a la premiere vraie image) : avec l'intervalle 1, un echange bloquait le fil du
	// chargement jusqu'a plusieurs secondes sur un appareil sature, et ces blocages s'ajoutaient aux trous de la pompe.
	// Etat du fichier, pas du peripherique : un seul peripherique GL charge a la fois sur Android.
	namespace {
		struct NkGlImageLoading {
				bool active = false;
				void *dpy = nullptr;
				void *surf = nullptr;
				void *fenetre = nullptr; // l'ANativeWindow de la surface EGL ; une autre fenetre : rien n'est pose
				int intervalle = 1;		 // l'intervalle d'echange demande par le jeu, rendu a la fin du chargement
		};

		NkGlImageLoading gImageChargement;

		void NkGlReposerImageChargement(void *utilisateur, void *fenetreNative, int32 /*largeur*/, int32 /*hauteur*/) {
			NkGlImageLoading *e = static_cast<NkGlImageLoading *>(utilisateur);
			if (e == nullptr || !e->active || e->dpy == nullptr || e->surf == nullptr || fenetreNative != e->fenetre) {
				return;
			}
			GLint fbDessin = 0, fbLecture = 0;
			glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &fbDessin);
			glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &fbLecture);
			GLboolean mask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
			GLfloat fond[4] = {0.f, 0.f, 0.f, 0.f};
			glGetBooleanv(GL_COLOR_WRITEMASK, mask);
			glGetFloatv(GL_COLOR_CLEAR_VALUE, fond);
			const GLboolean ciseaux = glIsEnabled(GL_SCISSOR_TEST);
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			if (ciseaux)
				glDisable(GL_SCISSOR_TEST);
			glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
			glClearColor(0.06f, 0.08f, 0.13f, 1.f); // le bleu nuit de la premiere image (Initialize)
			glClear(GL_COLOR_BUFFER_BIT);
			(void)eglSwapBuffers(reinterpret_cast<EGLDisplay>(e->dpy), reinterpret_cast<EGLSurface>(e->surf));
			glClearColor(fond[0], fond[1], fond[2], fond[3]);
			glColorMask(mask[0], mask[1], mask[2], mask[3]);
			if (ciseaux)
				glEnable(GL_SCISSOR_TEST);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(fbDessin));
			glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(fbLecture));
		}

		// La fin du chargement (premiere vraie image, ou arret) : le rappel retire, le bilan au journal.
		// Pendant le chargement, la pompe entre deux creations de ressources : Render3D cree des milliers de tampons
		// uniformes a la suite (mesure sur l'emulateur, arm64 traduit : 52 s sans pompe entre le debut de son
		// initialisation et sa premiere compilation). Un booleen lu d'abord : hors chargement, rien ne coute.
		inline void NkGlPomperChargement(const char *lieu) {
			if (gImageChargement.active) {
				NkPumpSystemEvents(lieu);
			}
		}

		void NkGlFinImageChargement() {
			if (gImageChargement.active) {
				gImageChargement.active = false;
				// L'intervalle d'echange voulu par le jeu revient avant sa premiere vraie image.
				eglSwapInterval(reinterpret_cast<EGLDisplay>(gImageChargement.dpy),
								static_cast<EGLint>(gImageChargement.intervalle));
				NkSetLoadingFrameCallback(nullptr, nullptr);
			}
		}
	} // namespace
#endif

	NkOpenGLDevice::~NkOpenGLDevice() {
		if (mIsValid)
			Shutdown();
	}

	// =============================================================================
	bool NkOpenGLDevice::Initialize(const NkDeviceInitInfo &init) {
		mInit = init;

		NkGpuPolicy::ApplyPreContext(mInit.context);

#if defined(NKENTSEU_PLATFORM_WINDOWS)
		mNativeHwnd = init.surface.hwnd;
		if (!mNativeHwnd) {
			// Headless / compute-only : OpenGL exige un contexte lié à une surface, on
			// crée donc une fenêtre CACHÉE 1x1 (jamais affichée, classe STATIC built-in)
			// juste pour obtenir un HDC. C'est la voie "compute GL sans fenêtre visible"
			// (équivalent WGL du pbuffer / EGL surfaceless).
			mNativeHwnd = CreateWindowExW(0, L"STATIC", L"NkGLHeadless", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr,
										  GetModuleHandleW(nullptr), nullptr);
			if (!mNativeHwnd) {
				NK_GL_ERR("HWND absent et création fenêtre cachée échouée\n");
				return false;
			}
			mOwnsHeadlessWindow = true;
			NK_GL_LOG("Mode headless : fenêtre cachée créée pour le contexte GL compute\n");
		}

		mNativeHdc = GetDC(mNativeHwnd);
		if (!mNativeHdc) {
			NK_GL_ERR("GetDC failed for window handle\n");
			return false;
		}

		if (GetPixelFormat(mNativeHdc) == 0) {
			const PIXELFORMATDESCRIPTOR pfd = BuildFallbackPfd(init.context.opengl.wglFallback);
			const int pixelFormat = ChoosePixelFormat(mNativeHdc, &pfd);
			if (pixelFormat == 0 || !SetPixelFormat(mNativeHdc, pixelFormat, &pfd)) {
				NK_GL_ERR("Failed to setup WGL pixel format\n");
				ReleaseDC(mNativeHwnd, mNativeHdc);
				mNativeHdc = nullptr;
				return false;
			}
		}

		// Etape 1 — Dummy context pour charger wglCreateContextAttribsARB.
		// wglCreateContext seul produit un contexte Compatibility legacy non capturable
		// par RenderDoc. On a besoin d'un Core profile + Debug bit explicite, qui
		// n'est accessible que via wglCreateContextAttribsARB (extension ARB).
		HGLRC dummyCtx = wglCreateContext(mNativeHdc);
		if (!dummyCtx || !wglMakeCurrent(mNativeHdc, dummyCtx)) {
			NK_GL_ERR("Bootstrap wglCreateContext failed\n");
			if (dummyCtx)
				wglDeleteContext(dummyCtx);
			ReleaseDC(mNativeHwnd, mNativeHdc);
			mNativeHdc = nullptr;
			return false;
		}

		// Etape 2 — Resolve wglCreateContextAttribsARB depuis le dummy.
		typedef HGLRC(WINAPI * PFNWGLCREATECONTEXTATTRIBSARBPROC)(HDC, HGLRC, const int *);
		PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB_ =
			(PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");

		if (!wglCreateContextAttribsARB_) {
			NK_GL_ERR("wglCreateContextAttribsARB introuvable — driver trop ancien?\n");
			wglMakeCurrent(nullptr, nullptr);
			wglDeleteContext(dummyCtx);
			ReleaseDC(mNativeHwnd, mNativeHdc);
			mNativeHdc = nullptr;
			return false;
		}

		// Etape 3 — Vrai contexte avec attribs Core 4.6 + Debug + ForwardCompat.
		// Ces constantes ARB ne sont pas dans <gl/GL.h> standard ; on les définit
		// localement (mêmes valeurs que NKCanvas/Backend/OpenGL/NkOpenGLContext.cpp).
		constexpr int NK_WGL_CONTEXT_MAJOR_VERSION_ARB = 0x2091;
		constexpr int NK_WGL_CONTEXT_MINOR_VERSION_ARB = 0x2092;
		constexpr int NK_WGL_CONTEXT_FLAGS_ARB = 0x2094;
		constexpr int NK_WGL_CONTEXT_PROFILE_MASK_ARB = 0x9126;
		constexpr int NK_WGL_CONTEXT_CORE_PROFILE_BIT_ARB = 0x00000001;
		constexpr int NK_WGL_CONTEXT_DEBUG_BIT_ARB = 0x00000001;
		constexpr int NK_WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB = 0x00000002;

		const int ctxAttribs[] = {NK_WGL_CONTEXT_MAJOR_VERSION_ARB,
								  4,
								  NK_WGL_CONTEXT_MINOR_VERSION_ARB,
								  6,
								  NK_WGL_CONTEXT_PROFILE_MASK_ARB,
								  NK_WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
								  NK_WGL_CONTEXT_FLAGS_ARB,
								  NK_WGL_CONTEXT_DEBUG_BIT_ARB | NK_WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB,
								  0};

		mNativeGlrc = wglCreateContextAttribsARB_(mNativeHdc, nullptr, ctxAttribs);
		if (!mNativeGlrc) {
			NK_GL_ERR("wglCreateContextAttribsARB failed (Core 4.6 + Debug)\n");
			wglMakeCurrent(nullptr, nullptr);
			wglDeleteContext(dummyCtx);
			ReleaseDC(mNativeHwnd, mNativeHdc);
			mNativeHdc = nullptr;
			return false;
		}

		// Switch sur le vrai contexte et détruit le dummy.
		wglMakeCurrent(nullptr, nullptr);
		wglDeleteContext(dummyCtx);
		if (!wglMakeCurrent(mNativeHdc, mNativeGlrc)) {
			NK_GL_ERR("wglMakeCurrent sur Core context failed\n");
			wglDeleteContext(mNativeGlrc);
			mNativeGlrc = nullptr;
			ReleaseDC(mNativeHwnd, mNativeHdc);
			mNativeHdc = nullptr;
			return false;
		}

#ifndef NK_NO_GLAD2
		if (!gladLoadGL((GLADloadfunc)NkOpenGLGetProcAddressCompat)) {
			NK_GL_ERR("gladLoadGL failed\n");
			wglMakeCurrent(nullptr, nullptr);
			wglDeleteContext(mNativeGlrc);
			mNativeGlrc = nullptr;
			ReleaseDC(mNativeHwnd, mNativeHdc);
			mNativeHdc = nullptr;
			return false;
		}
#endif

		mWglSwapIntervalExt = reinterpret_cast<BOOL(WINAPI *)(int)>(NkOpenGLGetProcAddressCompat("wglSwapIntervalEXT"));
		if (mWglSwapIntervalExt) {
			// (21/12/2026) NK_GL_SYNCHRO=0 : sans attendre l'ecran, POUR MESURER le temps d'une image. Avec
			// l'attente, une image qui depasse 16,7 ms en compte 33,3 (deux balayages), quelle que soit sa duree.
			// Absente : l'intervalle demande, comme avant.
			const char *synchro = ::getenv("NK_GL_SYNCHRO");
			const bool noWait = synchro != nullptr && synchro[0] == '0';
			mWglSwapIntervalExt(noWait ? 0 : static_cast<int>(init.context.opengl.swapInterval));
		}

#elif defined(NKENTSEU_WINDOWING_XLIB)
		// ── Contexte GLX (Linux/X11) ──────────────────────────────────────────
		// init.surface porte Display*/Window/screen (rempli par le backend NKWindow
		// XLIB). Le RHI crée SON contexte GLX Core 4.3+ sur cette fenêtre, comme le
		// fait le chemin WGL sous Windows, puis charge glad via glXGetProcAddressARB.
		Display *dpy = init.surface.display;
		::Window win = init.surface.window;
		if (!dpy || !win) {
			NK_GL_ERR("X11 Display/Window manquant dans NkDeviceInitInfo.surface\n");
			return false;
		}
		const int screen = init.surface.screen;

		// WSLg (et certains Mesa) rapportent GL 4.2 PAR DÉFAUT alors que le driver réel
		// (ex. D3D12/RTX) supporte 4.6 — or le moteur exige 4.3 (compute). On force le
		// niveau rapporté AVANT toute création de contexte, SANS écraser une valeur déjà
		// posée par l'utilisateur (overwrite=0). N'affecte QUE les drivers Mesa (ignoré
		// par NVIDIA/AMD propriétaires, où 4.6 est déjà natif). Désactivable en exportant
		// soi-même MESA_GL_VERSION_OVERRIDE (ex. à une autre valeur).
		setenv("MESA_GL_VERSION_OVERRIDE", "4.6", 0);
		setenv("MESA_GLSL_VERSION_OVERRIDE", "460", 0);

		// Charge les fonctions GLX de glad via son loader dlopen(libGL) — nécessaire
		// AVANT tout appel glXxxx (les wrappers glad sont NULL sinon -> segfault).
		if (!gladLoaderLoadGLX(dpy, screen)) {
			NK_GL_ERR("gladLoaderLoadGLX failed (libGL introuvable ?)\n");
			return false;
		}

		// FBConfig volontairement PERMISSIF (WSLg/Mesa software rejettent les configs
		// strictes) : pas de GLX_X_VISUAL_TYPE imposé, stencil optionnel.
		const int fbAttrs[] = {GLX_X_RENDERABLE,
							   True,
							   GLX_DRAWABLE_TYPE,
							   GLX_WINDOW_BIT,
							   GLX_RENDER_TYPE,
							   GLX_RGBA_BIT,
							   GLX_RED_SIZE,
							   8,
							   GLX_GREEN_SIZE,
							   8,
							   GLX_BLUE_SIZE,
							   8,
							   GLX_ALPHA_SIZE,
							   8,
							   GLX_DEPTH_SIZE,
							   24,
							   GLX_STENCIL_SIZE,
							   8,
							   GLX_DOUBLEBUFFER,
							   True,
							   0};
		int fbCount = 0;
		GLXFBConfig *fbs = glXChooseFBConfig(dpy, screen, fbAttrs, &fbCount);
		if (!fbs || fbCount <= 0) {
			// 2e essai encore plus permissif (sans depth/stencil imposés).
			const int fbAttrsMin[] = {GLX_RENDER_TYPE,
									  GLX_RGBA_BIT,
									  GLX_DOUBLEBUFFER,
									  True,
									  GLX_RED_SIZE,
									  8,
									  GLX_GREEN_SIZE,
									  8,
									  GLX_BLUE_SIZE,
									  8,
									  0};
			fbs = glXChooseFBConfig(dpy, screen, fbAttrsMin, &fbCount);
		}
		if (!fbs || fbCount <= 0) {
			NK_GL_ERR("glXChooseFBConfig : aucun FBConfig compatible\n");
			return false;
		}
		GLXFBConfig fbConfig = fbs[0];
		XFree(fbs);

		typedef GLXContext (*NkGlxCreateCtxProc)(Display *, GLXFBConfig, GLXContext, Bool, const int *);
		NkGlxCreateCtxProc glXCreateContextAttribsARB_ = reinterpret_cast<NkGlxCreateCtxProc>(
			glXGetProcAddressARB(reinterpret_cast<const GLubyte *>("glXCreateContextAttribsARB")));
		if (!glXCreateContextAttribsARB_) {
			NK_GL_ERR("glXCreateContextAttribsARB introuvable (driver trop ancien?)\n");
			return false;
		}

		constexpr int NK_GLX_MAJOR = 0x2091, NK_GLX_MINOR = 0x2092, NK_GLX_FLAGS = 0x2094, NK_GLX_PROFILE = 0x9126,
					  NK_GLX_CORE_BIT = 0x1, NK_GLX_DEBUG_BIT = 0x1;
		// On tente 4.6 -> 4.5 -> 4.3 Core, chaque version AVEC puis SANS le bit debug
		// (Mesa software rejette souvent les contextes debug). Le handler X rend
		// GLXBadFBConfig non-fatal pour enchaîner les fallbacks.
		int (*oldXErr)(Display *, XErrorEvent *) = XSetErrorHandler(NkGlxCtxErrorHandler);
		GLXContext glx = nullptr;
		const int kMinors[] = {6, 5, 3};
		for (int mIdx = 0; mIdx < 3 && !glx; ++mIdx) {
			for (int dbg = 1; dbg >= 0 && !glx; --dbg) {
				const int ctxAttribs[] = {NK_GLX_MAJOR,
										  4,
										  NK_GLX_MINOR,
										  kMinors[mIdx],
										  NK_GLX_PROFILE,
										  NK_GLX_CORE_BIT,
										  NK_GLX_FLAGS,
										  dbg ? NK_GLX_DEBUG_BIT : 0,
										  0};
				gGlxCtxErr = 0;
				GLXContext c = glXCreateContextAttribsARB_(dpy, fbConfig, nullptr, True, ctxAttribs);
				XSync(dpy, False);
				if (c && !gGlxCtxErr)
					glx = c;
				else if (c)
					glXDestroyContext(dpy, c);
			}
		}
		// Dernier recours : contexte sans contrainte de version/profil (le driver donne
		// son max ; on vérifie ensuite qu'on a bien >= 4.3 plus bas).
		if (!glx) {
			gGlxCtxErr = 0;
			GLXContext c = glXCreateNewContext(dpy, fbConfig, GLX_RGBA_TYPE, nullptr, True);
			XSync(dpy, False);
			if (c && !gGlxCtxErr)
				glx = c;
			else if (c)
				glXDestroyContext(dpy, c);
		}
		XSetErrorHandler(oldXErr);
		if (!glx) {
			NK_GL_ERR("Création contexte GLX échouée (aucun profil compatible sur ce driver)\n");
			return false;
		}

		if (!glXMakeCurrent(dpy, win, glx)) {
			NK_GL_ERR("glXMakeCurrent failed\n");
			glXDestroyContext(dpy, glx);
			return false;
		}

		mGlxDisplay = reinterpret_cast<void *>(dpy);
		mGlxWindow = static_cast<unsigned long>(win);
		mGlxContext = reinterpret_cast<void *>(glx);

#ifndef NK_NO_GLAD2
		if (!gladLoadGL(NkGlxGetProcCompat)) {
			NK_GL_ERR("gladLoadGL (GLX) failed\n");
			glXMakeCurrent(dpy, 0, nullptr);
			glXDestroyContext(dpy, glx);
			mGlxContext = nullptr;
			return false;
		}
#endif

		// VSync via GLX_EXT_swap_control (best-effort).
		{
			typedef void (*NkGlxSwapIntervalProc)(Display *, GLXDrawable, int);
			NkGlxSwapIntervalProc glXSwapIntervalEXT_ = reinterpret_cast<NkGlxSwapIntervalProc>(
				glXGetProcAddressARB(reinterpret_cast<const GLubyte *>("glXSwapIntervalEXT")));
			if (glXSwapIntervalEXT_)
				glXSwapIntervalEXT_(dpy, win, static_cast<int>(init.context.opengl.swapInterval));
		}

#elif defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
		// ── Contexte EGL (Android/HarmonyOS) ────────────────────────────────────
		// Sans ce bloc, AUCUN pointeur de fonction glad n'était jamais chargé sur
		// mobile (aucun eglCreateContext ni gladLoadGLES2 nulle part dans NKRHI) :
		// les appels gl* suivants (glGetIntegerv, QueryCaps, etc.) sautaient à une
		// adresse 0 -> SIGSEGV fault addr 0x0 au premier lancement réel sur device.
		void *nativeWindow = nullptr;
#if defined(NKENTSEU_PLATFORM_ANDROID)
		nativeWindow = reinterpret_cast<void *>(init.surface.nativeWindow);
#else // HarmonyOS
		nativeWindow = reinterpret_cast<void *>(init.surface.ohNativeWindow);
#endif
		if (!nativeWindow) {
			NK_GL_ERR("Native window (ANativeWindow*/OHNativeWindow*) manquant dans surface\n");
			return false;
		}

		// gladLoaderLoadEGL(EGL_NO_DISPLAY) : bootstrap sans display (dlopen libEGL),
		// nécessaire car eglGetProcAddress lui-même est un pointeur glad NULL tant
		// que rien ne l'a chargé (même oeuf-poule que GLX plus haut).
		if (!gladLoaderLoadEGL(nullptr)) {
			NK_GL_ERR("gladLoaderLoadEGL(EGL_NO_DISPLAY) failed\n");
			return false;
		}

		EGLDisplay eglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
		if (eglDisplay == EGL_NO_DISPLAY) {
			NK_GL_ERR("eglGetDisplay failed\n");
			return false;
		}
		EGLint eglMaj = 0, eglMin = 0;
		if (!eglInitialize(eglDisplay, &eglMaj, &eglMin)) {
			NK_GL_ERR("eglInitialize failed\n");
			return false;
		}
		// Recharge glad EGL avec le display : charge les fonctions dépendantes de celui-ci.
		gladLoaderLoadEGL(eglDisplay);

		// Config : ES3 d'abord, repli ES2 (drivers/émulateurs EGL 1.4 qui n'exposent
		// pas EGL_OPENGL_ES3_BIT), puis énumération complète en dernier recours —
		// même cascade que NKCanvas (NkOpenGLContext::InitEGL, éprouvée en prod).
		EGLConfig eglConfig = nullptr;
		EGLint numCfg = 0;
		const EGLint cfgAttribs[] = {EGL_RENDERABLE_TYPE,
									 EGL_OPENGL_ES3_BIT,
									 EGL_SURFACE_TYPE,
									 EGL_WINDOW_BIT,
									 EGL_RED_SIZE,
									 8,
									 EGL_GREEN_SIZE,
									 8,
									 EGL_BLUE_SIZE,
									 8,
									 EGL_ALPHA_SIZE,
									 8,
									 EGL_DEPTH_SIZE,
									 24,
									 EGL_STENCIL_SIZE,
									 8,
									 EGL_NONE};
		eglChooseConfig(eglDisplay, cfgAttribs, &eglConfig, 1, &numCfg);
		if (numCfg == 0) {
			const EGLint fbAttribs[] = {EGL_RENDERABLE_TYPE,
										EGL_OPENGL_ES2_BIT,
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
			eglChooseConfig(eglDisplay, fbAttribs, &eglConfig, 1, &numCfg);
		}
		if (numCfg == 0) {
			EGLint total = 0;
			eglGetConfigs(eglDisplay, nullptr, 0, &total);
			if (total > 0) {
				if (total > 256)
					total = 256;
				EGLConfig all[256];
				EGLint got = 0;
				eglGetConfigs(eglDisplay, all, total, &got);
				for (EGLint i = 0; i < got; ++i) {
					EGLint st = 0, rt = 0, rs = 0, gs = 0, bs = 0;
					eglGetConfigAttrib(eglDisplay, all[i], EGL_SURFACE_TYPE, &st);
					eglGetConfigAttrib(eglDisplay, all[i], EGL_RENDERABLE_TYPE, &rt);
					eglGetConfigAttrib(eglDisplay, all[i], EGL_RED_SIZE, &rs);
					eglGetConfigAttrib(eglDisplay, all[i], EGL_GREEN_SIZE, &gs);
					eglGetConfigAttrib(eglDisplay, all[i], EGL_BLUE_SIZE, &bs);
					const bool windowOk = (st & EGL_WINDOW_BIT) != 0;
					const bool esOk = (rt & (EGL_OPENGL_ES2_BIT | EGL_OPENGL_ES3_BIT)) != 0;
					if (windowOk && esOk && rs >= 8 && gs >= 8 && bs >= 8) {
						eglConfig = all[i];
						numCfg = 1;
						break;
					}
				}
			}
		}
		if (numCfg == 0) {
			NK_GL_ERR("eglChooseConfig failed (aucune config ES compatible)\n");
			return false;
		}

		// Repli avec ré-essais : juste après le démarrage d'une NativeActivity,
		// le splash screen système (Android 12+) peut encore tenir la connexion
		// EGL sur CE MÊME ANativeWindow pendant quelques dizaines de ms ->
		// eglCreateWindowSurface échoue une fois avec EGL_BAD_ALLOC / "already
		// connected to another API" (native_window_api_connect). Le système
		// libère la fenêtre très vite ; quelques tentatives espacées suffisent
		// (comportement observé et contourné de la même façon par les moteurs
		// natifs Android usuels).
		EGLSurface eglSurface = EGL_NO_SURFACE;
		for (int attempt = 0; attempt < 10; ++attempt) {
			eglSurface = eglCreateWindowSurface(eglDisplay, eglConfig,
												reinterpret_cast<EGLNativeWindowType>(nativeWindow), nullptr);
			if (eglSurface != EGL_NO_SURFACE)
				break;
			NK_GL_LOG("eglCreateWindowSurface essai %d/10 echoue (0x%x), nouvelle tentative...\n", attempt + 1,
					  (int)eglGetError());
			usleep(50000); // 50 ms
		}
		if (eglSurface == EGL_NO_SURFACE) {
			NK_GL_ERR("eglCreateWindowSurface failed apres 10 tentatives\n");
			return false;
		}

		eglBindAPI(EGL_OPENGL_ES_API);
		const EGLint ctxAttribs3[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
		EGLContext eglContext = eglCreateContext(eglDisplay, eglConfig, EGL_NO_CONTEXT, ctxAttribs3);
		if (eglContext == EGL_NO_CONTEXT) {
			// Repli ES2 : certains émulateurs EGL 1.4 refusent un contexte ES3
			// même sur une config qui l'annonçait.
			const EGLint ctxAttribs2[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
			eglContext = eglCreateContext(eglDisplay, eglConfig, EGL_NO_CONTEXT, ctxAttribs2);
		}
		if (eglContext == EGL_NO_CONTEXT) {
			eglDestroySurface(eglDisplay, eglSurface);
			NK_GL_ERR("eglCreateContext failed\n");
			return false;
		}

		if (!eglMakeCurrent(eglDisplay, eglSurface, eglSurface, eglContext)) {
			eglDestroyContext(eglDisplay, eglContext);
			eglDestroySurface(eglDisplay, eglSurface);
			NK_GL_ERR("eglMakeCurrent failed\n");
			return false;
		}

		mEglDisplay = eglDisplay;
		mEglSurface = eglSurface;
		mEglContext = eglContext;
		mEglConfig = eglConfig;
		mEglNativeWindow = nativeWindow;
		NK_GL_LOG("EGL surface creee sur ANativeWindow=%p\n", nativeWindow);
		// DIAGNOSTIC (temporaire) : attributs REELS du config et de la surface
		// obtenus. Compare a NKCanvas (qui s'affiche) : on cherche pourquoi un swap
		// "reussi" sur cette surface n'atteint pas l'ecran (RENDER_BUFFER=SINGLE ?
		// SURFACE_TYPE sans WINDOW_BIT ? NATIVE_VISUAL_ID != format fenetre RGBA_8888 ?
		// mauvais config pris par le fallback d'enumeration ?). A retirer ensuite.
		{
			EGLint cfgId = -1, visId = -1, surfType = -1, renderable = -1, redS = -1, alphaS = -1;
			eglGetConfigAttrib(eglDisplay, eglConfig, EGL_CONFIG_ID, &cfgId);
			eglGetConfigAttrib(eglDisplay, eglConfig, EGL_NATIVE_VISUAL_ID, &visId);
			eglGetConfigAttrib(eglDisplay, eglConfig, EGL_SURFACE_TYPE, &surfType);
			eglGetConfigAttrib(eglDisplay, eglConfig, EGL_RENDERABLE_TYPE, &renderable);
			eglGetConfigAttrib(eglDisplay, eglConfig, EGL_RED_SIZE, &redS);
			eglGetConfigAttrib(eglDisplay, eglConfig, EGL_ALPHA_SIZE, &alphaS);
			EGLint renderBuf = -1, swapBehav = -1;
			eglQuerySurface(eglDisplay, eglSurface, EGL_RENDER_BUFFER, &renderBuf);
			eglQuerySurface(eglDisplay, eglSurface, EGL_SWAP_BEHAVIOR, &swapBehav);
			NK_GL_LOG("EGL cfg: id=%d visualId=%d surfType=0x%X renderable=0x%X R=%d A=%d | surf: "
					  "renderBuffer=0x%X(back=0x%X) swapBehavior=0x%X\n",
					  cfgId, visId, surfType, renderable, redS, alphaS, renderBuf, EGL_BACK_BUFFER, swapBehav);
		}

#ifndef NK_NO_GLAD2
		// Charge les entrypoints GLES via le loader dlopen (libGLESv2.so), comme
		// NKCanvas (Mou/Pong qui s'affichent). AVANT on passait par
		// gladLoadGLES2(eglGetProcAddress) : sur certains drivers (dont l'emulateur
		// MEmu) eglGetProcAddress renvoie des pointeurs vers une implementation GLES
		// distincte de celle reellement liee au swapchain -> le rendu "reussit" mais
		// le back buffer poste par eglSwapBuffers n'est jamais compose (ecran noir,
		// swap ok=1). Repli sur l'ancien chemin si le loader dlopen echoue.
		int glesVer = gladLoaderLoadGLES2();
		if (!glesVer) {
			NK_GL_LOG("gladLoaderLoadGLES2 (dlopen) failed, repli sur eglGetProcAddress\n");
			glesVer = gladLoadGLES2((GLADloadfunc)eglGetProcAddress);
		}
		if (!glesVer) {
			NK_GL_ERR("gladLoadGLES2 failed\n");
			eglMakeCurrent(eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
			eglDestroyContext(eglDisplay, eglContext);
			eglDestroySurface(eglDisplay, eglSurface);
			mEglContext = nullptr;
			mEglSurface = nullptr;
			return false;
		}
#endif
		eglSwapInterval(eglDisplay, static_cast<EGLint>(init.context.opengl.swapInterval));
		NK_GL_LOG("EGL OK (%d.%d)\n", (int)eglMaj, (int)eglMin);
		// (25/12/2026) UNE PREMIERE IMAGE TOUT DE SUITE. Le chargement d'un jeu (nuanceurs, lieu, eclairage) tient la
		// fenetre NOIRE de longues secondes avant sa premiere image (sur l'emulateur : 17 a 30 s a chaud, 240 s juste
		// apres son demarrage a froid) ; Rodolf (son telephone, 25/12) a vu « la page noire ». On
		// pose donc des maintenant une image unie bleu nuit, opaque : l'application se voit vivante pendant le
		// chargement. Contre-epreuve sur l'appareil : `setprop debug.nkrhi.mutation sanspremiere` saute ce geste.
		// Effet de bord mesure (25/12, emulateur qui remet en portrait un jeu qui demande le paysage) :
		// l'initialisation, retardee d'environ 0,6 s par ce swap, peut lire la taille paysage, et un cadrage calcule
		// une seule fois au demarrage en garde la trace. Sur un appareil qui suit le paysage, les deux tailles sont les
		// memes.
		{
			bool sauterPremiere = false;
#if defined(NKENTSEU_PLATFORM_ANDROID)
			char mutationPremiere[PROP_VALUE_MAX] = {0};
			sauterPremiere = __system_property_get("debug.nkrhi.mutation", mutationPremiere) > 0 &&
							 ::strcmp(mutationPremiere, "sanspremiere") == 0;
#endif
			if (!sauterPremiere) {
				glClearColor(0.06f, 0.08f, 0.13f, 1.f);
				glClear(GL_COLOR_BUFFER_BIT);
				const EGLBoolean premiereOk = eglSwapBuffers(eglDisplay, eglSurface);
				NK_GL_LOG("premiere image bleu nuit posee (swap ok=%d)\n", (int)premiereOk);
#if defined(NKENTSEU_PLATFORM_ANDROID)
				// (25/12/2026) et elle suit la fenetre pendant tout le chargement (voir NkGlReposerImageChargement) ;
				// la pompe du chargement veille jusqu'a la premiere vraie image (SubmitAndPresent).
				gImageChargement.active = true;
				gImageChargement.dpy = eglDisplay;
				gImageChargement.surf = eglSurface;
				gImageChargement.fenetre = nativeWindow;
				gImageChargement.intervalle = static_cast<int>(init.context.opengl.swapInterval);
				eglSwapInterval(eglDisplay, 0); // echanges du chargement sans attente (voir NkGlImageChargement)
				NkSetLoadingFrameCallback(&NkGlReposerImageChargement, &gImageChargement);
#endif
			}
		}

#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// ── Contexte WebGL (Emscripten) ─────────────────────────────────────────
		// Sans cette branche, AUCUN contexte n'etait cree sur Web : les pointeurs
		// glad restaient nuls et le premier glGetIntegerv plantait le module WASM.
		// Motif repris de NkContext.cpp (NKWindow) : emscripten_webgl_create_context
		// + make_context_current + gladLoadGLES2(emscripten_webgl_get_proc_address).
		EmscriptenWebGLContextAttributes webglAttrs;
		emscripten_webgl_init_context_attributes(&webglAttrs);
		webglAttrs.alpha = false;
		webglAttrs.depth = true;
		webglAttrs.stencil = true;
		webglAttrs.antialias = false; // MSAA gere par le renderer (offscreen), pas par le canvas
		webglAttrs.premultipliedAlpha = false;
		webglAttrs.preserveDrawingBuffer = false;
		webglAttrs.enableExtensionsByDefault = true;
		// WebGL 2 obligatoire : le moteur exige ES 3.0+ (verification plus bas).
		// Pas de repli WebGL 1 (= ES 2.0) : il echouerait de toute facon au check.
		webglAttrs.majorVersion = 2;
		webglAttrs.minorVersion = 0;

		const char *canvasSelector = init.surface.canvasId ? init.surface.canvasId : "#canvas";
		EMSCRIPTEN_WEBGL_CONTEXT_HANDLE webglCtx = emscripten_webgl_create_context(canvasSelector, &webglAttrs);
		if (webglCtx <= 0) {
			NK_GL_ERR("emscripten_webgl_create_context failed (canvas '%s', WebGL2 requis)\n", canvasSelector);
			return false;
		}
		if (emscripten_webgl_make_context_current(webglCtx) != EMSCRIPTEN_RESULT_SUCCESS) {
			NK_GL_ERR("emscripten_webgl_make_context_current failed\n");
			emscripten_webgl_destroy_context(webglCtx);
			return false;
		}
		mWebGLContext = static_cast<long>(webglCtx);

#ifndef NK_NO_GLAD2
		// emscripten_webgl_get_proc_address resout les symboles GLES2/3 exposes
		// par la libGL Emscripten (linkee dans le module WASM).
		if (!gladLoadGLES2((GLADloadfunc)emscripten_webgl_get_proc_address)) {
			NK_GL_ERR("gladLoadGLES2 (emscripten_webgl_get_proc_address) failed\n");
			emscripten_webgl_make_context_current(0);
			emscripten_webgl_destroy_context(webglCtx);
			mWebGLContext = 0;
			return false;
		}
#endif
		NK_GL_LOG("WebGL2 context OK (canvas '%s')\n", canvasSelector);
		// NKTEMP-DIAG : a retirer (post-callback glad custom — sur erreur GL,
		// log le nom de la fonction + programme/VAO courants via les pointeurs
		// BRUTS glad_* pour ne pas re-passer par le wrapper debug).
		gladSetGLES2PostCallback(&NkWebGladPostCallback);

#elif defined(NKENTSEU_PLATFORM_MACOS)
		// ── OpenGL 4.1 CORE sur macOS (2026-10-01) ──────────────────────────────
		// Jusqu'ici : refus nomme, faute de chemin de contexte et parce que ce
		// device exigeait 4.3 quand macOS plafonne a 4.1. Le repli de NKRenderer
		// apres Metal tombait donc sur le rendu logiciel.
		// Maintenant : contexte NSOpenGL 4.1 core (NkOpenglAppleContext.mm),
		// glad charge depuis OpenGL.framework, puis DOUBLURES des fonctions
		// 4.2-4.5 que ce device appelle (NkOpenglCompat41.cpp) : le reste du
		// fichier ne change pas. Ce qui n'a pas de doublure est refuse par son nom.
		{
			const bool vsync = static_cast<int>(init.context.opengl.swapInterval) != 0;
			if (!NkGLAppleCreateContext((void *)init.surface.view, vsync, mNsglContexte, mNsglFormat)) {
				NK_GL_ERR("macOS : contexte NSOpenGL 4.1 core refuse\n");
				return false;
			}
			if (!gladLoaderLoadGL()) {
				NK_GL_ERR("macOS : gladLoaderLoadGL (OpenGL.framework) a echoue\n");
				NkGLAppleDestroy(mNsglContexte, mNsglFormat);
				return false;
			}
			const int doublures = NkGLCompat41Installer();
			NK_GL_LOG("macOS : OpenGL %s (%s), %d doublures 4.2-4.5 posees\n", (const char *)glGetString(GL_VERSION),
					  (const char *)glGetString(GL_RENDERER), doublures);
			NK_GL_LOG("macOS : refus nommes en 4.1 core : %s\n", NkGLCompat41Refused());
		}
#elif defined(NKENTSEU_PLATFORM_IOS)
		// ── REFUS NOMME sur iOS ─────────────────────────────────────────────────
		// Aucun chemin de contexte EAGL dans ce device (et OpenGL ES y est
		// deprecie) : sans ce refus, les pointeurs glad restaient nuls et le
		// premier glGetIntegerv plantait le processus. Sur iOS, le GPU passe par
		// Metal.
		NK_GL_ERR("OpenGL (NKRHI) indisponible sur iOS : aucun chemin de contexte EAGL -- utiliser Metal\n");
		return false;
#endif

		// Vérifier GL 4.3 minimum (compute shaders) ou OpenGL ES 3.1+
		GLint major = 0, minor = 0;
		glGetIntegerv(GL_MAJOR_VERSION, &major);
		glGetIntegerv(GL_MINOR_VERSION, &minor);
#if defined(NK_OPENGL_ES)
		// Sur Android, on accepte OpenGL ES 3.0+
		if (major < 3) {
			NK_GL_ERR("OpenGL ES 3.0+ required (got %d.%d)\n", major, minor);
			return false;
		}
#elif defined(NKENTSEU_PLATFORM_MACOS)
		// macOS : 4.1 core suffit, le calcul et les SSBO sont refuses par nom.
		if (major < 4 || (major == 4 && minor < 1)) {
			NK_GL_ERR("OpenGL 4.1 core requis sur macOS (obtenu %d.%d)\n", major, minor);
			NkGLAppleDestroy(mNsglContexte, mNsglFormat);
			return false;
		}
#else
		if (major < 4 || (major == 4 && minor < 3)) {
			NK_GL_ERR("OpenGL 4.3+ required (got %d.%d)\n", major, minor);
			return false;
		}
#endif
#if defined(NK_GL_SIMULER_41)
		// Outil de mise au point (cf. NkOpenglCompat41.h) : contexte du PC garde,
		// pointeurs 4.2-4.5 vides, doublures posees, comme sur macOS.
		NkGLCompat41Simuler();
		NK_GL_LOG("simulation 4.1 : %d doublures posees ; refus nommes : %s\n", NkGLCompat41Installer(),
				  NkGLCompat41Refused());
#endif

		mWidth = NkDeviceInitWidth(init);
		mHeight = NkDeviceInitHeight(init);
		if (mWidth == 0)
			mWidth = 1280;
		if (mHeight == 0)
			mHeight = 720;

		// Debug callback OpenGL (KHR_debug, core 4.3+). Route les warnings/erreurs
		// drivers vers NkLog. Filtre selon runtime.debugSeverityLevel (0=tout,
		// 1=LOW+, 2=MEDIUM+, 3=HIGH only). No-op si extension non chargee.
		if (init.context.opengl.runtime.installDebugCallback) {
			InstallGLDebugCallback(init.context.opengl.runtime.debugSeverityLevel);
			NK_GL_LOG("Debug callback installe (severity>=%u -> NkLog)\n",
					  init.context.opengl.runtime.debugSeverityLevel);
		}

		QueryCaps();

#if !defined(NK_OPENGL_ES)
		// Aligner la plage de profondeur sur Vulkan ([0,1] au lieu du [-1,1] OpenGL par défaut).
		// Le Y est corrigé par flip_vert_y dans SPIRV-Cross pour les vertex shaders géométrie.
		// Desktop seulement : glClipControl n'existe pas en GLES et son symbole glad
		// (glad_debug_glClipControl, défini dans gl.c) n'est pas linké sur mobile/web —
		// le null-check runtime ne suffit pas, il faut aussi garder le site au link.
#if defined(NK_GL_41)
		// macOS 4.1 : pas de glClipControl. Avec glad en mode debug, `glClipControl`
		// est l'enveloppe (jamais nulle) : c'est le pointeur BRUT qu'il faut tester.
		// La profondeur [0,1] des matrices est remappee dans chaque vertex shader
		// (NkGL41AdapterGLSL) : le tampon de profondeur contient les memes valeurs.
		if (glad_glClipControl)
			glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);
#else
		if (glClipControl)
			glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);
#endif
#endif

		// Créer le render pass et framebuffer swapchain virtuels
		{
			NkRenderPassDesc rpd;
			rpd.AddColor(NkAttachmentDesc::Color(mSwapchainFormat)).SetDepth(NkAttachmentDesc::Depth());
			mSwapchainRP = CreateRenderPass(rpd);
			// FBO 0 = back buffer GL — on crée un handle factice
			uint64 fbId = NextId();
			mFramebuffers[fbId] = {0, mWidth, mHeight}; // GL FBO 0
			mSwapchainFB.id = fbId;
		}

		mIsValid = true;
		NK_GL_LOG("Initialized (GL %d.%d, %s)\n", major, minor, (const char *)glGetString(GL_RENDERER));
#if defined(NK_OPENGL_ES)
		// Diagnostic temporaire (enquete ecran noir Tuto02Renderer Android) :
		// glDrawElementsBaseVertex n'est core qu'a partir de GLES 3.2 (extension
		// EXT/OES_draw_elements_base_vertex sinon) — si le driver ne negocie que
		// 3.0/3.1 et n'expose pas l'extension, tout DrawIndexed avec vtxOff!=0
		// appelait un symbole absent. On journalise ici de quoi trancher.
		const char *glslv = (const char *)glGetString(GL_SHADING_LANGUAGE_VERSION);
		const char *ext = (const char *)glGetString(GL_EXTENSIONS);
		bool hasBaseVtx = ext && (strstr(ext, "draw_elements_base_vertex") != nullptr);
		bool hasVAB = ext && (strstr(ext, "vertex_attrib_binding") != nullptr);
		NK_GL_LOG("ES caps: GLSL=%s draw_elements_base_vertex(ext)=%d vertex_attrib_binding(ext)=%d (3.1+ core "
				  "sinon)\n",
				  glslv ? glslv : "?", (int)hasBaseVtx, (int)hasVAB);
#endif
		return true;
	}

	void NkOpenGLDevice::Shutdown() {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		NkGlFinImageChargement(); // (25/12/2026) un arret pendant le chargement : plus de rappel vers ce peripherique
#endif
		WaitIdle();
		// Détruire toutes les ressources restantes
		mBuffers.ForEach([](const uint64 &, GLBuffer &b) {
			// Libère l'objet OpenGL.
			glDeleteBuffers(1, &b.id);
		});
		mTextures.ForEach([](const uint64 &, GLTexture &t) {
			// Libère l'objet OpenGL.
			glDeleteTextures(1, &t.id);
		});
		mSamplers.ForEach([](const uint64 &, GLSampler &s) {
			// Libère l'objet OpenGL.
			glDeleteSamplers(1, &s.id);
		});
		mShaders.ForEach([](const uint64 &, GLShader &sh) {
			// Libère l'objet OpenGL.
			glDeleteProgram(sh.program);
		});
		mPipelines.ForEach([](const uint64 &, GLPipeline &p) {
			if (p.vao)
				glDeleteVertexArrays(1, &p.vao);
		});
		mFramebuffers.ForEach([](const uint64 &, GLFBO &f) {
			if (f.id != 0)
				glDeleteFramebuffers(1, &f.id);
		});
		mFences.ForEach([](const uint64 &, GLFenceObj &fn) {
			if (fn.sync)
				glDeleteSync(fn.sync);
		});
		mBuffers.Clear();
		mTextures.Clear();
		mSamplers.Clear();
		mShaders.Clear();
		mPipelines.Clear();
		mFramebuffers.Clear();
		mRenderPasses.Clear();
		mDescLayouts.Clear();
		mDescSets.Clear();
		mFences.Clear();

#if defined(NKENTSEU_PLATFORM_WINDOWS)
		if (mNativeHdc && mNativeGlrc) {
			wglMakeCurrent(nullptr, nullptr);
		}
		if (mNativeGlrc) {
			wglDeleteContext(mNativeGlrc);
			mNativeGlrc = nullptr;
		}
		if (mNativeHwnd && mNativeHdc) {
			ReleaseDC(mNativeHwnd, mNativeHdc);
			mNativeHdc = nullptr;
		}
		// Détruire la fenêtre cachée si on l'a créée nous-mêmes (headless).
		if (mOwnsHeadlessWindow && mNativeHwnd) {
			DestroyWindow(mNativeHwnd);
			mOwnsHeadlessWindow = false;
		}
		mNativeHwnd = nullptr;
#elif defined(NKENTSEU_WINDOWING_XLIB)
		if (mGlxDisplay && mGlxContext) {
			Display *dpy = reinterpret_cast<Display *>(mGlxDisplay);
			glXMakeCurrent(dpy, 0, nullptr);
			glXDestroyContext(dpy, reinterpret_cast<GLXContext>(mGlxContext));
			mGlxContext = nullptr;
		}
		// Display appartient au backend NKWindow (surface) : ne pas XCloseDisplay ici.
		mGlxDisplay = nullptr;
		mGlxWindow = 0;
#elif defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
		if (mEglDisplay) {
			EGLDisplay dpy = reinterpret_cast<EGLDisplay>(mEglDisplay);
			eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
			if (mEglContext) {
				eglDestroyContext(dpy, reinterpret_cast<EGLContext>(mEglContext));
				mEglContext = nullptr;
			}
			if (mEglSurface) {
				eglDestroySurface(dpy, reinterpret_cast<EGLSurface>(mEglSurface));
				mEglSurface = nullptr;
			}
			// Le display EGL_DEFAULT_DISPLAY est un singleton process-wide : ne pas
			// eglTerminate ici (d'autres devices/contextes peuvent le partager).
			mEglDisplay = nullptr;
		}
#elif defined(NKENTSEU_PLATFORM_MACOS)
		NkGLAppleDestroy(mNsglContexte, mNsglFormat);
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		if (mWebGLContext) {
			emscripten_webgl_make_context_current(0);
			emscripten_webgl_destroy_context(static_cast<EMSCRIPTEN_WEBGL_CONTEXT_HANDLE>(mWebGLContext));
			mWebGLContext = 0;
		}
#endif

		mIsValid = false;
		NK_GL_LOG("Shutdown\n");
	}

#include "NKRHI/Opengl/NkOpenglDeviceCaps.inl"        // capacités : requêtes GL gardées, QueryCaps
#include "NKRHI/Opengl/NkOpenglDeviceResources.inl"   // tampons, textures, échantillonneurs
#include "NKRHI/Opengl/NkOpenglDeviceShaders.inl"     // réécriture GLSL (WebGL2, macOS 4.1), compilation, shaders
#include "NKRHI/Opengl/NkOpenglDevicePipelines.inl"   // pipelines, passes, framebuffers, descripteurs
#include "NKRHI/Opengl/NkOpenglDeviceSubmit.inl"      // tampons de commandes, soumission, présentation, barrières, image
#include "NKRHI/Opengl/NkOpenglDeviceConversions.inl" // conversions vers les énumérations GL


} // namespace nkentseu
