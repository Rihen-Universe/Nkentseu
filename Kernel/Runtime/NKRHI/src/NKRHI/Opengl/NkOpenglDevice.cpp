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

	// =====================================================================
	// INTERROGATION DES CAPACITES -- deux pieges neutralises (2026-09-02)
	// =====================================================================
	// PIEGE 1 : glGetIntegerv N'ECRIT RIEN quand il echoue. Les 17 requetes de
	// QueryCaps partageaient UNE seule variable jamais reinitialisee : chaque
	// capacite ratee heritait de la derniere reussie. Mesure sous WebGL2 : six
	// capacites d'affilee recevaient MAX_UNIFORM_BLOCK_SIZE (~65536), dont une
	// anisotropie de 65536. Les capacites n'etaient pas manquantes : elles
	// etaient FAUSSES ET PLAUSIBLES -- aucune a zero, toutes l'air renseignees.
	//
	// PIEGE 2 : une file d'erreurs non vidue fait attribuer a une requete
	// l'echec de la precedente. On vide AVANT, on relit APRES.
	//
	// 📌 Et la vraie parade est en amont des deux : NE PAS POSER LA QUESTION
	// quand la cible n'a pas la fonctionnalite (cf. NkGLHasComputeAndSSBO).
	// Meme famille que la garde EGL : demander a une cible ce qu'elle n'a pas.
	static bool NkGLHasAnisotropicFilter();

	static void NkGLClearErrors() {
		for (int guard = 0; guard < 64 && glGetError() != GL_NO_ERROR; ++guard) {
		}
	}

	// Rend false ET remet `out` a zero si la requete echoue : jamais la valeur
	// du voisin, jamais un chiffre credible sorti de nulle part.
	static bool NkGLQueryCap(GLenum pname, GLint &out) {
		NkGLClearErrors();
		out = 0;
		glGetIntegerv(pname, &out);
		if (glGetError() != GL_NO_ERROR) {
			out = 0;
			return false;
		}
		return true;
	}

	static bool NkGLQueryCapIndexed(GLenum pname, GLuint index, GLint &out) {
		NkGLClearErrors();
		out = 0;
		glGetIntegeri_v(pname, index, &out);
		if (glGetError() != GL_NO_ERROR) {
			out = 0;
			return false;
		}
		return true;
	}

	// Compute et SSBO arrivent ENSEMBLE (GL 4.3 / ES 3.1). WebGL2 n'en a aucun,
	// quelle que soit la version que le contexte annonce -- c'est pour ca que le
	// test de version ne suffit pas et que la cible est traitee a part.
	static bool NkGLHasComputeAndSSBO() {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		return false;
#else
		GLint update = 0, min = 0;
		if (!NkGLQueryCap(GL_MAJOR_VERSION, update) || !NkGLQueryCap(GL_MINOR_VERSION, min))
			return false;
#if defined(NK_OPENGL_ES)
		return (update > 3) || (update == 3 && min >= 1);
#else
		return (update > 4) || (update == 4 && min >= 3);
#endif
#endif
	}

	// L'interrupteur GL_FRAMEBUFFER_SRGB est une capacite de BUREAU (GL 3.0 /
	// ARB_framebuffer_sRGB). En OpenGL ES et WebGL2, l'encodage sRGB est decide par
	// le FORMAT du framebuffer, pas par un interrupteur : glEnable/glDisable(0x8DB9)
	// leve GL_INVALID_ENUM. Mesure le 2026-09-04 sur le journal de Rodolf puis en
	// headless : « WebGL: INVALID_ENUM: disable: invalid capability » x33, puis
	// `[WebDiag] GLERR 0x500 in glDisable(cap=0x8DB9)` -- BeginFrame le posait a
	// CHAQUE image. Seule l'extension EXT_sRGB_write_control rend l'interrupteur a
	// ES ; on la demande, et sans elle on NE POSE PAS la question (meme famille
	// que la garde EGL et que NkGLHasComputeAndSSBO : ne pas demander a une cible
	// ce qu'elle n'a pas). Sur ES sans l'extension, le format du swapchain fait
	// foi : c'est deja ce que la cible fait toute seule.
	static bool NkGLHasFramebufferSrgbControl() {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		static int cached = -1;
		if (cached < 0) {
			cached = 0;
			EMSCRIPTEN_WEBGL_CONTEXT_HANDLE ctx = emscripten_webgl_get_current_context();
			if (ctx != 0 && emscripten_webgl_enable_extension(ctx, "EXT_sRGB_write_control"))
				cached = 1;
		}
		return cached == 1;
#elif defined(NK_OPENGL_ES)
		static int cached = -1;
		if (cached < 0) {
			const char *ext = (const char *)glGetString(GL_EXTENSIONS);
			cached = (ext && strstr(ext, "GL_EXT_sRGB_write_control") != nullptr) ? 1 : 0;
		}
		return cached == 1;
#else
		return true; // GL 3.3+ core, exige par ce device
#endif
	}

	void NkOpenGLDevice::QueryCaps() {
		GLint v = 0;
		mHasFramebufferSrgbControl = NkGLHasFramebufferSrgbControl();
		if (!mHasFramebufferSrgbControl)
			NK_GL_LOG("GL_FRAMEBUFFER_SRGB : pas d'interrupteur sur ce contexte (ES/WebGL2 sans "
					  "EXT_sRGB_write_control) -- le format du swapchain fait foi, BeginFrame ne le pose pas\n");

		// -- capacites universelles (present sur toutes les cibles GL/ES) -----
		if (NkGLQueryCap(GL_MAX_TEXTURE_SIZE, v))
			mCaps.maxTextureDim2D = (uint32)v;
		if (NkGLQueryCap(GL_MAX_3D_TEXTURE_SIZE, v))
			mCaps.maxTextureDim3D = (uint32)v;
		if (NkGLQueryCap(GL_MAX_CUBE_MAP_TEXTURE_SIZE, v))
			mCaps.maxTextureCubeSize = (uint32)v;
		if (NkGLQueryCap(GL_MAX_ARRAY_TEXTURE_LAYERS, v))
			mCaps.maxTextureArrayLayers = (uint32)v;
		if (NkGLQueryCap(GL_MAX_COLOR_ATTACHMENTS, v))
			mCaps.maxColorAttachments = (uint32)v;
		if (NkGLQueryCap(GL_MAX_VERTEX_ATTRIBS, v))
			mCaps.maxVertexAttributes = (uint32)v;
		if (NkGLQueryCap(GL_MAX_UNIFORM_BLOCK_SIZE, v))
			mCaps.maxUniformBufferRange = (uint32)v;
		if (NkGLQueryCap(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, v))
			mCaps.minUniformBufferAlign = (uint32)v;
		// Unites de texture du fragment -- la limite qui a fait tomber le Web le
		// 2026-09-02 (PBR : 17 demandes pour 16 accordees par ANGLE). Si la
		// requete echoue, NkGLQueryCap n'ecrit RIEN et le champ garde son defaut
		// DECIDE de 16 : le minimum garanti, jamais un zero ni la valeur de la
		// variable voisine (`v` est partagee -- c'est exactement le defaut des
		// sept capacites fausses et plausibles corrige plus bas).
		if (NkGLQueryCap(GL_MAX_TEXTURE_IMAGE_UNITS, v) && v > 0)
			mCaps.maxFragmentTextureUnits = (uint32)v;

		// -- compute et SSBO : on NE POSE PAS la question si la cible n'en a pas
		// Une capacite absente vaut ZERO, jamais un defaut optimiste : un
		// maxComputeGroupSizeX non nul sur une cible sans compute est exactement
		// le genre de valeur sur laquelle une decision de rendu se construit.
		if (NkGLHasComputeAndSSBO()) {
			if (NkGLQueryCap(GL_MAX_SHADER_STORAGE_BLOCK_SIZE, v))
				mCaps.maxStorageBufferRange = (uint32)v;
			if (NkGLQueryCap(GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT, v))
				mCaps.minStorageBufferAlign = (uint32)v;
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 0, v))
				mCaps.maxComputeGroupSizeX = (uint32)v;
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 1, v))
				mCaps.maxComputeGroupSizeY = (uint32)v;
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 2, v))
				mCaps.maxComputeGroupSizeZ = (uint32)v;
			if (NkGLQueryCap(GL_MAX_COMPUTE_SHARED_MEMORY_SIZE, v))
				mCaps.maxComputeSharedMemory = (uint32)v;
			// (02/12/2026, demande de noyaux-vitesse) le nombre maximal de groupes d'un Dispatch, par axe
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 0, v))
				mCaps.maxComputeWorkGroupCountX = (uint32)v;
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 1, v))
				mCaps.maxComputeWorkGroupCountY = (uint32)v;
			if (NkGLQueryCapIndexed(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 2, v))
				mCaps.maxComputeWorkGroupCountZ = (uint32)v;
		} else {
			mCaps.maxStorageBufferRange = 0;
			mCaps.minStorageBufferAlign = 0;
			mCaps.maxComputeGroupSizeX = 0;
			mCaps.maxComputeGroupSizeY = 0;
			mCaps.maxComputeGroupSizeZ = 0;
			mCaps.maxComputeSharedMemory = 0;
			mCaps.maxComputeWorkGroupCountX = 0; // pas de calcul
			mCaps.maxComputeWorkGroupCountY = 0;
			mCaps.maxComputeWorkGroupCountZ = 0;
		}

		// -- anisotropie : extension, absente du coeur WebGL2 ------------------
		// 1 = filtrage isotrope, la valeur JUSTE quand l'extension manque.
		if (NkGLHasAnisotropicFilter() && NkGLQueryCap(GL_MAX_TEXTURE_MAX_ANISOTROPY, v))
			mCaps.maxSamplerAnisotropy = (uint32)v;
		else
			mCaps.maxSamplerAnisotropy = 1;

		// La file est rendue PROPRE : sans ca, la premiere verification d'erreur
		// du reste du moteur heriterait des INVALID_ENUM d'ici et accuserait un
		// innocent.
		NkGLClearErrors();
		mCaps.computeShaders = NkDeviceInitComputeEnabledForApi(mInit, NkGraphicsApi::NK_GraphicsApi_OpenGL);
#if defined(NK_GL_41)
		// 4.1 core : ni calcul ni SSBO -- on le DIT au moteur au lieu de le laisser
		// tirer des dispatch que la doublure refuserait (NkOpenglCompat41.cpp).
		if (!NkGLHasComputeAndSSBO())
			mCaps.computeShaders = false;
#endif
#if defined(NK_GL_SIMULER_41)
		// Simulation : les limites d'Apple, pas celles de la carte du PC.
		mCaps.computeShaders = false;
		if (mCaps.maxFragmentTextureUnits == 0 || mCaps.maxFragmentTextureUnits > 16)
			mCaps.maxFragmentTextureUnits = 16;
#endif
		mCaps.geometryShaders = true;
		mCaps.tessellationShaders = true;
		mCaps.drawIndirect = true;
		mCaps.multiViewport = true;
		mCaps.independentBlend = true;
		mCaps.timestampQueries = true;
		// BC (S3TC/DXT) est un format DESKTOP. Sur ES/WebGL2 il n'existe que par
		// extension, et l'annoncer `true` sans l'avoir est une promesse faite au
		// code : le moteur choisirait un format que le televersement refusera.
		// Un drapeau de capacite dit ce que la cible A, pas ce qu'on souhaite.
#if defined(NK_OPENGL_ES)
		mCaps.textureCompressionBC = false;
#else
		// 🔴 LES ERREURS DU PILOTE VONT AU JOURNAL, ET SE COMPTENT.
		// Par defaut, GLAD ecrit « GLAD: ERROR 1280 in ... » sur stderr et
		// CONSOMME l'erreur dans son post-callback. Deux consequences payees le
		// 2026-09-05 : les 25 refus de televersement compresse n'ont atteint aucun
		// journal, et un `glGetError()` place apres GLAD rendait toujours
		// `GL_NO_ERROR` — un compteur qui ne pouvait pas voir. On prend donc la
		// place du callback.
		gladSetGLPostCallback(&NkGladPostCallback);

		// 🔴 ON LA LIT, ON NE LA SUPPOSE PAS. `true` en dur etait une promesse
		// faite au code : le moteur choisit BC1, et le televersement le refuse.
		// S3TC est presque partout sur bureau — « presque » n'est pas « toujours »,
		// et le jour ou ce n'est pas la, il vaut mieux cuire en brut que remplir
		// l'ecran d'erreurs. Meme regle que pour le dorsal logiciel.
		{
			bool s3tc = false;
			GLint nExt = 0;
			glGetIntegerv(GL_NUM_EXTENSIONS, &nExt);
			for (GLint i = 0; i < nExt && !s3tc; ++i) {
				const char *e = (const char *)glGetStringi(GL_EXTENSIONS, (GLuint)i);
				if (e && (strstr(e, "texture_compression_s3tc") != nullptr))
					s3tc = true;
			}
			mCaps.textureCompressionBC = s3tc;
			if (!s3tc)
				NK_GL_ERR("EXT_texture_compression_s3tc absente : les actifs seront cuits en BRUT\n");
		}
#endif

		// MSAA support
		GLint maxS = 0;
		// GL_MAX_COLOR_TEXTURE_SAMPLES est DESKTOP-ONLY (GL 3.2+). ES et WebGL2
		// exposent GL_MAX_SAMPLES. La requete brute echouait donc sur Web et
		// laissait maxS a 0 : les quatre drapeaux msaa* tombaient a false sans
		// que rien ne le dise. Dernier representant, dans cette meme fonction, de
		// la famille « demander a une cible ce qu'elle n'a pas ».
#if defined(NK_OPENGL_ES)
		NkGLQueryCap(GL_MAX_SAMPLES, maxS);
#else
		NkGLQueryCap(GL_MAX_COLOR_TEXTURE_SAMPLES, maxS);
#endif
		mCaps.msaa2x = maxS >= 2;
		mCaps.msaa4x = maxS >= 4;
		mCaps.msaa8x = maxS >= 8;
		mCaps.msaa16x = maxS >= 16;
	}

	// =============================================================================
	// Buffers
	// =============================================================================
	NkBufferHandle NkOpenGLDevice::CreateBuffer(const NkBufferDesc &desc) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		NkGlPomperChargement("gl : creation d'un tampon"); // (25/12/2026) voir NkGlPomperChargement
#endif
		if (desc.sizeBytes == 0)
			return {};
		threading::NkScopedLockMutex lock(mMutex);

		GLuint id = 0;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : le PREMIER bind non-COPY fige la "classe" du buffer (index vs
		// autre) et tout bind ulterieur d'une autre classe est un INVALID_OPERATION
		// ("buffers bound to non ELEMENT_ARRAY_BUFFER targets can not be bound...",
		// constate — nos descs ont souvent type=NK_BufferType_Index mais bindFlags=NONE).
		// COPY_READ/COPY_WRITE sont EXEMPTES : upload initial via COPY_WRITE, la
		// classe sera fixee par le premier bind reel (ARRAY / ELEMENT_ARRAY / UBO).
		glGenBuffers(1, &id);
		GLenum usage = ToGLBufferUsage(desc.usage, desc.bindFlags);
		const bool isIndex = desc.type == NkBufferType::NK_BufferType_Index ||
							 NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Index_Buffer);
		if (isIndex) {
			// Buffer d'INDEX : la classe "element" doit etre fixee ICI, des la
			// creation. Constate en boucle de rendu : le tout PREMIER
			// glBindBuffer(GL_ELEMENT_ARRAY_BUFFER) echouait deja en
			// INVALID_OPERATION ("buffers bound to non ELEMENT_ARRAY_BUFFER
			// targets...") -> un chemin intermediaire classait le buffer "other"
			// avant son premier bind index, et TOUS les draws indexes etaient
			// alors rejetes (scene invisible). En le liant une fois sur
			// ELEMENT_ARRAY_BUFFER a la creation, la classe est correcte et tout
			// bind fautif ulterieur devient bruyant au lieu de casser les draws.
			// PRECAUTION VAO : ELEMENT_ARRAY_BUFFER est un etat DU VAO courant —
			// on passe par le VAO 0 (defaut, jamais utilise par nos pipelines)
			// pour ne pas ecraser l'IBO d'un pipeline deja cree.
			GLint prevVAO = 0;
			glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVAO);
			glBindVertexArray(0);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)desc.sizeBytes, desc.initialData, usage);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
			glBindVertexArray((GLuint)prevVAO);
		} else {
			glBindBuffer(GL_COPY_WRITE_BUFFER, id);
			glBufferData(GL_COPY_WRITE_BUFFER, (GLsizeiptr)desc.sizeBytes, desc.initialData, usage);
			glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
		}
#elif defined(NK_OPENGL_ES)
		glGenBuffers(1, &id);
		GLenum target =
			(NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Uniform_Buffer))	? GL_UNIFORM_BUFFER
			: (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Storage_Buffer)) ? GL_SHADER_STORAGE_BUFFER
			: (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Vertex_Buffer))	? GL_ARRAY_BUFFER
			: (NkHasFlag(desc.bindFlags, NkBindFlags::NK_BindFlags_Index_Buffer))	? GL_ELEMENT_ARRAY_BUFFER
																					: GL_COPY_READ_BUFFER; // fallback
		glBindBuffer(target, id);
		GLenum usage = ToGLBufferUsage(desc.usage, desc.bindFlags);
		glBufferData(target, (GLsizeiptr)desc.sizeBytes, desc.initialData, usage);
		glBindBuffer(target, 0);
#else
		glCreateBuffers(1, &id);
		GLenum usage = ToGLBufferUsage(desc.usage, desc.bindFlags);
		glNamedBufferData(id, (GLsizeiptr)desc.sizeBytes, desc.initialData, usage);
#endif

#if !defined(NK_OPENGL_ES)
		// Purement diagnostique (RenderDoc/débogueur) : sans impact voulu sur le
		// rendu. GL_KHR_debug est core en ES 3.2, mais certains pilotes ES émulés
		// (observé : goldfish/Adreno virtualisé) ne l'implémentent pas vraiment et
		// répondent "called unimplemented OpenGL ES API" — désactivé sur mobile/ES
		// par précaution (même choix que NKCanvas, qui n'utilise pas cette API).
		if (desc.debugName) {
			glObjectLabel(GL_BUFFER, id, -1, desc.debugName);
		}
#endif

		uint64 hid = NextId();
		mBuffers[hid] = {id, desc.sizeBytes, desc.usage, desc.bindFlags};

		NkBufferHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyBuffer(NkBufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLBuffer *buffer = mBuffers.Find(h.id);
		if (!buffer)
			return;
		glDeleteBuffers(1, &buffer->id);
		mBuffers.Erase(h.id);
		h.id = 0;
	}

	bool NkOpenGLDevice::WriteBuffer(NkBufferHandle buf, const void *data, uint64 size, uint64 offset) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		NkGlPomperChargement("gl : ecriture d'un tampon"); // (25/12/2026) avant le verrou du peripherique
#endif
		threading::NkScopedLockMutex lock(mMutex);
		GLBuffer *buffer = mBuffers.Find(buf.id);
		if (!buffer || !data)
			return false;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : cible NEUTRE (ne fige pas la classe du buffer, cf. CreateBuffer).
		glBindBuffer(GL_COPY_WRITE_BUFFER, buffer->id);
		glBufferSubData(GL_COPY_WRITE_BUFFER, (GLintptr)offset, (GLsizeiptr)size, data);
		glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
#elif defined(NK_OPENGL_ES)
		GLenum target = (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Uniform_Buffer))	  ? GL_UNIFORM_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Storage_Buffer)) ? GL_SHADER_STORAGE_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Vertex_Buffer))  ? GL_ARRAY_BUFFER
																							  : GL_ELEMENT_ARRAY_BUFFER;
		glBindBuffer(target, buffer->id);
		glBufferSubData(target, (GLintptr)offset, (GLsizeiptr)size, data);
		glBindBuffer(target, 0);
#else
		glNamedBufferSubData(buffer->id, (GLintptr)offset, (GLsizeiptr)size, data);
#endif
		return true;
	}

	bool NkOpenGLDevice::WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 size, uint64 offset) {
		threading::NkScopedLockMutex lock(mMutex);
		GLBuffer *buffer = mBuffers.Find(buf.id);
		if (!buffer || !data)
			return false;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : cible neutre + pas de vrai map (emulation Emscripten) — un
		// simple glBufferSubData est equivalent et evite la classe de cible.
		glBindBuffer(GL_COPY_WRITE_BUFFER, buffer->id);
		glBufferSubData(GL_COPY_WRITE_BUFFER, (GLintptr)offset, (GLsizeiptr)size, data);
		glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
#elif defined(NK_OPENGL_ES)
		GLenum target = (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Uniform_Buffer))	  ? GL_UNIFORM_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Storage_Buffer)) ? GL_SHADER_STORAGE_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Vertex_Buffer))  ? GL_ARRAY_BUFFER
																							  : GL_ELEMENT_ARRAY_BUFFER;
		glBindBuffer(target, buffer->id);
		void *ptr = glMapBufferRange(target, (GLintptr)offset, (GLsizeiptr)size,
									 GL_MAP_WRITE_BIT | GL_MAP_UNSYNCHRONIZED_BIT | GL_MAP_INVALIDATE_RANGE_BIT);
		if (!ptr) {
			glBindBuffer(target, 0);
			return false;
		}
		memcpy(ptr, data, (size_t)size);
		glUnmapBuffer(target);
		glBindBuffer(target, 0);
#else
		void *ptr = glMapNamedBufferRange(buffer->id, (GLintptr)offset, (GLsizeiptr)size,
										  GL_MAP_WRITE_BIT | GL_MAP_UNSYNCHRONIZED_BIT | GL_MAP_INVALIDATE_RANGE_BIT);
		if (!ptr)
			return false;
		memcpy(ptr, data, (size_t)size);
		glUnmapNamedBuffer(buffer->id);
#endif
		return true;
	}

	bool NkOpenGLDevice::ReadBuffer(NkBufferHandle buf, void *out, uint64 size, uint64 offset) {
		threading::NkScopedLockMutex lock(mMutex);
		GLBuffer *buffer = mBuffers.Find(buf.id);
		if (!buffer)
			return false;

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : cible neutre (classe du buffer non figee, cf. CreateBuffer).
		glBindBuffer(GL_COPY_READ_BUFFER, buffer->id);
		void *ptr = glMapBufferRange(GL_COPY_READ_BUFFER, (GLintptr)offset, (GLsizeiptr)size, GL_MAP_READ_BIT);
		if (ptr) {
			memcpy(out, ptr, (size_t)size);
			glUnmapBuffer(GL_COPY_READ_BUFFER);
		}
		glBindBuffer(GL_COPY_READ_BUFFER, 0);
		return ptr != nullptr;
#elif defined(NK_OPENGL_ES)
		GLenum target = NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Uniform_Buffer)	? GL_UNIFORM_BUFFER
						: NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Storage_Buffer) ? GL_SHADER_STORAGE_BUFFER
						: NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Vertex_Buffer)	? GL_ARRAY_BUFFER
																							: GL_ELEMENT_ARRAY_BUFFER;
		glBindBuffer(target, buffer->id);
		void *ptr = glMapBufferRange(target, (GLintptr)offset, (GLsizeiptr)size, GL_MAP_READ_BIT);
		if (ptr) {
			memcpy(out, ptr, (size_t)size);
			glUnmapBuffer(target);
		}
		glBindBuffer(target, 0);
		return ptr != nullptr;
#else
		glGetNamedBufferSubData(buffer->id, (GLintptr)offset, (GLsizeiptr)size, out);
		return true;
#endif
	}

	NkMappedMemory NkOpenGLDevice::MapBuffer(NkBufferHandle buf, uint64 off, uint64 sz) {
		threading::NkScopedLockMutex lock(mMutex);
		GLBuffer *buffer = mBuffers.Find(buf.id);
		if (!buffer)
			return {};
		uint64 mapSz = sz > 0 ? sz : buffer->size - off;
		// Flags d'accès selon l'usage du buffer :
		//  - NK_ResourceUsage_Readback : lecture CPU (capture/readback) → GL_MAP_READ_BIT.
		//  - sinon        : écriture CPU → GL_MAP_WRITE_BIT.
		// PAS de PERSISTENT/COHERENT : nos buffers sont créés par
		// glNamedBufferData (storage MUTABLE) et ces flags exigent un storage
		// immutable (glBufferStorage) → GL_INVALID_OPERATION 1282 garanti
		// (c'était le bug : MapBuffer échouait pour TOUS les buffers GL).
		const GLbitfield access =
			(buffer->usage == NkResourceUsage::NK_ResourceUsage_Readback) ? GL_MAP_READ_BIT : GL_MAP_WRITE_BIT;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : cible neutre (map emule par Emscripten, upload au Unmap).
		glBindBuffer(GL_COPY_WRITE_BUFFER, buffer->id);
		void *ptr = glMapBufferRange(GL_COPY_WRITE_BUFFER, (GLintptr)off, (GLsizeiptr)mapSz, access);
		glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
		if (!ptr)
			return {};
		return {ptr, mapSz};
#elif defined(NK_OPENGL_ES)
		GLenum target = (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Uniform_Buffer))	  ? GL_UNIFORM_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Storage_Buffer)) ? GL_SHADER_STORAGE_BUFFER
						: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Vertex_Buffer))  ? GL_ARRAY_BUFFER
																							  : GL_ELEMENT_ARRAY_BUFFER;
		glBindBuffer(target, buffer->id);
		void *ptr = glMapBufferRange(target, (GLintptr)off, (GLsizeiptr)mapSz, access);
		glBindBuffer(target, 0);
		if (!ptr)
			return {};
		return {ptr, mapSz};
#else
		void *ptr = glMapNamedBufferRange(buffer->id, (GLintptr)off, (GLsizeiptr)mapSz, access);
		// Echec -> memoire NULLE, jamais un pointeur nul accompagne d'une TAILLE
		// non nulle : l'appelant y lirait une plage qu'il croit valide.
		if (!ptr)
			return {};
		return {ptr, mapSz};
#endif
	}

	void NkOpenGLDevice::UnmapBuffer(NkBufferHandle buf) {
		GLBuffer *buffer = mBuffers.Find(buf.id);
		if (buffer) {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// WebGL2 : meme cible neutre que MapBuffer (l'emulation Emscripten
			// flush l'ecriture au Unmap via glBufferSubData sur cette cible).
			glBindBuffer(GL_COPY_WRITE_BUFFER, buffer->id);
			glUnmapBuffer(GL_COPY_WRITE_BUFFER);
			glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
#elif defined(NK_OPENGL_ES)
			GLenum target =
				(NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Uniform_Buffer))	  ? GL_UNIFORM_BUFFER
				: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Storage_Buffer)) ? GL_SHADER_STORAGE_BUFFER
				: (NkHasFlag(buffer->bind, NkBindFlags::NK_BindFlags_Vertex_Buffer))  ? GL_ARRAY_BUFFER
																					  : GL_ELEMENT_ARRAY_BUFFER;
			glBindBuffer(target, buffer->id);
			glUnmapBuffer(target);
			glBindBuffer(target, 0);
#else
			glUnmapNamedBuffer(buffer->id);
#endif
		}
	}

	// =============================================================================
	// Textures
	// =============================================================================
	NkTextureHandle NkOpenGLDevice::CreateTexture(const NkTextureDesc &desc) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		NkGlPomperChargement("gl : creation d'une texture"); // (25/12/2026) avant le verrou du peripherique
#endif
		threading::NkScopedLockMutex lock(mMutex);
		GLuint id = 0;
		GLenum target = ToGLTextureTarget(desc.type, desc.samples);
#if defined(NK_OPENGL_ES)
		glGenTextures(1, &id);
		glBindTexture(target, id);
#else
		glCreateTextures(target, 1, &id);
#endif

		const uint32 maxDim = desc.width > desc.height ? desc.width : desc.height;
		uint32 mips = desc.mipLevels == 0 ? (uint32)(std::floor(std::log2((double)maxDim)) + 1) : desc.mipLevels;

		GLenum internal = ToGLInternalFormat(desc.format);

		switch (desc.type) {
			case NkTextureType::NK_TextureType_Tex_2D:
				if (desc.samples > NkSampleCount::NK_SampleCount_S1) {
#if defined(NK_OPENGL_ES)
					// OpenGL ES n'a pas de texture storage multisample, on utilise renderbuffer ou on ignore
					// Pour simplifier, on stocke comme texture normale
					glTexStorage2D(target, mips, internal, desc.width, desc.height);
#else
					glTextureStorage2DMultisample(id, (GLsizei)desc.samples, internal, desc.width, desc.height,
												  GL_TRUE);
#endif
				} else {
#if defined(NK_OPENGL_ES)
					glTexStorage2D(target, mips, internal, desc.width, desc.height);
#else
					glTextureStorage2D(id, mips, internal, desc.width, desc.height);
#endif
				}
				break;
			case NkTextureType::NK_TextureType_Tex_2D_Array:
#if defined(NK_OPENGL_ES)
				glTexStorage3D(target, mips, internal, desc.width, desc.height, desc.arrayLayers);
#else
				glTextureStorage3D(id, mips, internal, desc.width, desc.height, desc.arrayLayers);
#endif
				break;
			case NkTextureType::NK_TextureType_Cube:
#if defined(NK_OPENGL_ES)
				glTexStorage2D(target, mips, internal, desc.width, desc.height);
#else
				glTextureStorage2D(id, mips, internal, desc.width, desc.height);
#endif
				break;
			case NkTextureType::NK_TextureType_Cube_Array:
#if defined(NK_OPENGL_ES)
				glTexStorage3D(target, mips, internal, desc.width, desc.height, desc.arrayLayers);
#else
				glTextureStorage3D(id, mips, internal, desc.width, desc.height, desc.arrayLayers);
#endif
				break;
			case NkTextureType::NK_TextureType_Tex_3D:
#if defined(NK_OPENGL_ES)
				glTexStorage3D(target, mips, internal, desc.width, desc.height, desc.depth);
#else
				glTextureStorage3D(id, mips, internal, desc.width, desc.height, desc.depth);
#endif
				break;
			case NkTextureType::NK_TextureType_Tex_1D:
#if defined(NK_OPENGL_ES)
				// OpenGL ES ne supporte pas 1D textures
				NK_GL_ERR("1D textures not supported on OpenGL ES\n");
#else
				glTextureStorage1D(id, mips, internal, desc.width);
#endif
				break;
		}

		// Un format par blocs sans equivalent OpenGL a fait rendre 0 a
		// `ToGLInternalFormat` : refuser ICI, avant d'allouer, plutot que
		// d'envoyer des sous-blocs a une texture RGBA8.
		if (NkFormatIsBlockCompressed(desc.format) && internal == 0) {
			NK_GL_ERR("texture par blocs refusee : aucun format interne OpenGL pour l'enum %d\n", (int)desc.format);
			++gNkGlCompressedErrors;
			return {};
		}

		if (desc.initialData && NkFormatIsBlockCompressed(desc.format)) {
			// ⚠️ UN FORMAT PAR BLOCS NE PASSE PAS PAR `glTexSubImage`. Le pilote
			// y lirait les octets compresses comme des pixels bruts : aucune
			// erreur, une image fausse. C'est `glCompressedTexSubImage`, et il
			// veut la TAILLE EN OCTETS du niveau, pas un pas de ligne.
			const GLsizei size = (GLsizei)NkFormatImageSize(desc.format, desc.width, desc.height);
#if defined(NK_OPENGL_ES)
			glBindTexture(target, id);
			glCompressedTexSubImage2D(target, 0, 0, 0, desc.width, desc.height, internal, size, desc.initialData);
#else
			glCompressedTextureSubImage2D(id, 0, 0, 0, desc.width, desc.height, internal, size, desc.initialData);
#endif
			// 🔴 LU, PAS SUPPOSE. Un televersement compresse qui echoue ne rend
			// rien : la texture reste noire et le chiffre de chargement, lui,
			// s'ameliore. C'est exactement ce qui est arrive le 2026-09-05 —
			// 25 erreurs a l'ecran de Rodolf, aucune dans le journal.
			// Le verdict est compte par le post-callback de GLAD (voir
			// `NkGladPostCallback`) : un `glGetError()` ici rendrait toujours
			// GL_NO_ERROR, puisque GLAD vient de vider la file.
			// Pas de `glGenerateMipmap` ici : le materiel ne sait pas filtrer des
			// blocs compresses. Un actif compresse PORTE ses mips ; s'il n'en a
			// pas, il n'en aura pas.
			if (mips > 1)
				NK_GL_ERR("mips demandes sur un format par blocs : ils doivent etre CUITS, le GPU ne peut pas les "
						  "generer\n");
		} else if (desc.initialData) {
			GLenum base = ToGLBaseFormat(desc.format), type2 = ToGLType(desc.format);
			uint32 rp = desc.rowPitch > 0 ? desc.rowPitch : NkFormatRowPitch(desc.format, desc.width);
			const uint32 bpp = NkFormatBytesPerPixel(desc.format);
			glPixelStorei(GL_UNPACK_ROW_LENGTH, rp / (bpp > 0 ? bpp : 1u));
#if defined(NK_OPENGL_ES)
			glTexSubImage2D(target, 0, 0, 0, desc.width, desc.height, base, type2, desc.initialData);
#else
			glTextureSubImage2D(id, 0, 0, 0, desc.width, desc.height, base, type2, desc.initialData);
#endif
			glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
			if (mips > 1) {
#if defined(NK_OPENGL_ES)
				glGenerateMipmap(target);
#else
				glGenerateTextureMipmap(id);
#endif
			}
		}

#if defined(NK_OPENGL_ES)
		glBindTexture(target, 0);
#endif

#if !defined(NK_OPENGL_ES)
		// Cf. commentaire de CreateBuffer : diagnostic seul, désactivé sur ES.
		if (desc.debugName)
			glObjectLabel(GL_TEXTURE, id, -1, desc.debugName);
#endif

		uint64 hid = NextId();
		mTextures[hid] = {id, target, desc};
		NkTextureHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyTexture(NkTextureHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLTexture *texture = mTextures.Find(h.id);
		if (!texture)
			return;
		glDeleteTextures(1, &texture->id);
		mTextures.Erase(h.id);
		h.id = 0;
	}

	bool NkOpenGLDevice::WriteTexture(NkTextureHandle t, const void *p, uint32 rp) {
		GLTexture *texture = mTextures.Find(t.id);
		if (!texture)
			return false;
		const NkTextureDesc &desc = texture->desc;
		// Phase H.6 : pour les textures 3D, ecrire les `desc.depth` slices.
		uint32 d = (desc.type == NkTextureType::NK_TextureType_Tex_3D) ? desc.depth : 1;
		return WriteTextureRegion(t, p, 0, 0, 0, desc.width, desc.height, d, 0, 0, rp);
	}

	bool NkOpenGLDevice::WriteTextureRegion(NkTextureHandle t, const void *pixels, uint32 x, uint32 y, uint32 z,
											uint32 w, uint32 h, uint32 d2, uint32 mip, uint32 layer, uint32 rowPitch) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		NkGlPomperChargement("gl : ecriture d'une texture"); // (25/12/2026) voir NkGlPomperChargement
#endif
		GLTexture *texture = mTextures.Find(t.id);
		if (!texture || !pixels)
			return false;
		const NkTextureDesc &desc = texture->desc;
		// ── Formats par blocs : chemin COMPRESSE, et il sort d'ici ──────────
		// `glTexSubImage` prendrait les octets compresses pour des pixels : pas
		// d'erreur, une image fausse. Et l'offset/la taille se comptent en
		// BLOCS, d'ou `NkFormatImageSize` plutot qu'un pas de ligne.
		if (NkFormatIsBlockCompressed(desc.format)) {
			const GLenum internal = ToGLInternalFormat(desc.format);
			if (internal == 0) {
				NK_GL_ERR("niveau %u refuse : aucun format interne OpenGL pour l'enum %d\n", (unsigned)mip,
						  (int)desc.format);
				++gNkGlCompressedErrors;
				return false;
			}
			const GLsizei size = (GLsizei)NkFormatImageSize(desc.format, w, h);
#if defined(NK_OPENGL_ES)
			glBindTexture(texture->target, texture->id);
			if (desc.type == NkTextureType::NK_TextureType_Cube)
				glCompressedTexSubImage2D(GLenum(GL_TEXTURE_CUBE_MAP_POSITIVE_X + layer), (GLint)mip, (GLint)x,
										  (GLint)y, (GLsizei)w, (GLsizei)h, internal, size, pixels);
			else
				glCompressedTexSubImage2D(texture->target, (GLint)mip, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h,
										  internal, size, pixels);
			glBindTexture(texture->target, 0);
#else
			if (desc.type == NkTextureType::NK_TextureType_Cube || desc.arrayLayers > 1)
				glCompressedTextureSubImage3D(texture->id, (GLint)mip, (GLint)x, (GLint)y, (GLint)layer, (GLsizei)w,
											  (GLsizei)h, 1, internal, size, pixels);
			else
				glCompressedTextureSubImage2D(texture->id, (GLint)mip, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h,
											  internal, size, pixels);
#endif
			// Le verdict du pilote, LU. Sans ça, un niveau refuse laisse la
			// texture noire et personne ne l'apprend avant de regarder l'ecran.
			// Idem : c'est le post-callback de GLAD qui voit et compte.
			return true;
		}

		GLenum base = ToGLBaseFormat(desc.format), type2 = ToGLType(desc.format);
		uint32 bpp = NkFormatBytesPerPixel(desc.format);
		uint32 rp2 = rowPitch > 0 ? rowPitch : w * bpp;
		glPixelStorei(GL_UNPACK_ROW_LENGTH, rp2 / (bpp > 0 ? bpp : 1u));
#if defined(NK_OPENGL_ES)
		glBindTexture(texture->target, texture->id);
		if (desc.type == NkTextureType::NK_TextureType_Tex_2D) {
			glTexSubImage2D(texture->target, (GLint)mip, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h, base, type2,
							pixels);
		} else if (desc.type == NkTextureType::NK_TextureType_Cube) {
			// Sur ES non-DSA : cible specifique a la face. Layer 0..5 -> +X, -X, +Y, -Y, +Z, -Z.
			GLenum face = GL_TEXTURE_CUBE_MAP_POSITIVE_X + layer;
			glTexSubImage2D(face, (GLint)mip, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h, base, type2, pixels);
		} else if (desc.type == NkTextureType::NK_TextureType_Tex_3D ||
				   desc.type == NkTextureType::NK_TextureType_Tex_2D_Array ||
				   desc.type == NkTextureType::NK_TextureType_Cube_Array) {
			glTexSubImage3D(texture->target, (GLint)mip, (GLint)x, (GLint)y, (GLint)(layer + z), (GLsizei)w, (GLsizei)h,
							(GLsizei)d2, base, type2, pixels);
		}
		glBindTexture(texture->target, 0);
#else
		if (desc.type == NkTextureType::NK_TextureType_Tex_2D) {
			glTextureSubImage2D(texture->id, (GLint)mip, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h, base, type2,
								pixels);
		} else if (desc.type == NkTextureType::NK_TextureType_Tex_3D ||
				   desc.type == NkTextureType::NK_TextureType_Tex_2D_Array ||
				   desc.type == NkTextureType::NK_TextureType_Cube ||
				   desc.type == NkTextureType::NK_TextureType_Cube_Array) {
			// En DSA, cubemap = TEX2D_ARRAY a 6 layers : on upload face N comme layer N
			// via glTextureSubImage3D. Sans ce cas, les faces n'etaient PAS uploadees
			// (bug silencieux de l'ancien code -> cubemap restait noire).
			glTextureSubImage3D(texture->id, (GLint)mip, (GLint)x, (GLint)y, (GLint)(layer + z), (GLsizei)w, (GLsizei)h,
								(GLsizei)d2, base, type2, pixels);
		}
#endif
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
		return true;
	}

	bool NkOpenGLDevice::GenerateMipmaps(NkTextureHandle t, NkFilter) {
		GLTexture *texture = mTextures.Find(t.id);
		if (!texture)
			return false;
#if defined(NK_OPENGL_ES)
		glBindTexture(texture->target, texture->id);
		glGenerateMipmap(texture->target);
		glBindTexture(texture->target, 0);
#else
		glGenerateTextureMipmap(texture->id);
#endif
		return true;
	}

	// =============================================================================
	// Extension EXT_texture_filter_anisotropic
	// =============================================================================
	// Le filtrage anisotrope n'appartient PAS au coeur d'OpenGL ES ni de WebGL2 :
	// c'est une extension (GL_TEXTURE_MAX_ANISOTROPY = 0x84FE). Emettre son enum
	// quand elle est absente leve GL_INVALID_ENUM et laisse l'objet sampler (ou la
	// texture) partiellement configure cote pilote — exactement le meme piege que
	// GL_TEXTURE_LOD_BIAS deja neutralise en ES.
	//   - desktop / GLES natif : presente partout (core depuis GL 4.6) -> true,
	//     aucun changement de comportement.
	//   - WebGL2 : interrogee UNE SEULE FOIS sur le contexte courant. Chrome/
	//     SwiftShader headless ne l'expose pas, d'ou la cascade
	//     "samplerParameter: invalid parameter".
	static bool NkGLHasAnisotropicFilter() {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		static int cached = -1;
		if (cached < 0) {
			cached = 0;
			EMSCRIPTEN_WEBGL_CONTEXT_HANDLE ctx = emscripten_webgl_get_current_context();
			if (ctx != 0 && emscripten_webgl_enable_extension(ctx, "EXT_texture_filter_anisotropic"))
				cached = 1;
		}
		return cached == 1;
#else
		return true;
#endif
	}

	// =============================================================================
	// Samplers
	// =============================================================================
	NkSamplerHandle NkOpenGLDevice::CreateSampler(const NkSamplerDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		GLuint id = 0;
#if defined(NK_OPENGL_ES)
		glGenSamplers(1, &id);
#else
		glCreateSamplers(1, &id);
#endif
		glSamplerParameteri(id, GL_TEXTURE_MAG_FILTER, (GLint)ToGLFilter(d.magFilter, NkMipFilter::NK_MipFilter_None));
		glSamplerParameteri(id, GL_TEXTURE_MIN_FILTER, (GLint)ToGLFilter(d.minFilter, d.mipFilter));
		glSamplerParameteri(id, GL_TEXTURE_WRAP_S, (GLint)ToGLWrap(d.addressU));
		glSamplerParameteri(id, GL_TEXTURE_WRAP_T, (GLint)ToGLWrap(d.addressV));
		glSamplerParameteri(id, GL_TEXTURE_WRAP_R, (GLint)ToGLWrap(d.addressW));
#if !defined(NK_OPENGL_ES)
		// GL_TEXTURE_LOD_BIAS n'existe PAS en OpenGL ES (absent de ES 2.0/3.x) :
		// l'appeler leve GL_INVALID_ENUM et laisse l'objet sampler partiellement
		// initialise cote pilote.
		glSamplerParameterf(id, GL_TEXTURE_LOD_BIAS, d.mipLodBias);
#endif
		glSamplerParameterf(id, GL_TEXTURE_MIN_LOD, d.minLod);
		glSamplerParameterf(id, GL_TEXTURE_MAX_LOD, d.maxLod);
		// Extension-only : cf. NkGLHasAnisotropicFilter (absente du coeur WebGL2).
		if (d.maxAnisotropy > 1.f && NkGLHasAnisotropicFilter())
			glSamplerParameterf(id, GL_TEXTURE_MAX_ANISOTROPY, d.maxAnisotropy);
		if (d.compareEnable) {
			glSamplerParameteri(id, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
			glSamplerParameteri(id, GL_TEXTURE_COMPARE_FUNC, (GLint)ToGLCompareOp(d.compareOp));
		}
		GLSampler s{};
		s.id = id;
		s.magFilter = (GLint)ToGLFilter(d.magFilter, NkMipFilter::NK_MipFilter_None);
		s.minFilter = (GLint)ToGLFilter(d.minFilter, d.mipFilter);
		s.wrapS = (GLint)ToGLWrap(d.addressU);
		s.wrapT = (GLint)ToGLWrap(d.addressV);
		s.wrapR = (GLint)ToGLWrap(d.addressW);
		s.minLod = d.minLod;
		s.maxLod = d.maxLod;
		s.maxAnisotropy = d.maxAnisotropy;
		s.compareEnable = d.compareEnable;
		s.compareFunc = (GLint)ToGLCompareOp(d.compareOp);
		uint64 hid = NextId();
		mSamplers[hid] = s;
		NkSamplerHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroySampler(NkSamplerHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLSampler *sampler = mSamplers.Find(h.id);
		if (!sampler)
			return;
		glDeleteSamplers(1, &sampler->id);
		mSamplers.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Adaptation WebGL2 (Emscripten uniquement)
	// =============================================================================
	// WebGL2 = GLSL ES 3.00 STRICT (mesure sur Chrome/ANGLE, cf. PLATEFORMES_ETAT) :
	//   - seul "#version 300 es" est accepte (310/320 es et tout profil desktop
	//     "NNN core" sont rejetes : "invalid version directive") ;
	//   - layout(binding = N) est INTERDIT partout (samplers ET blocs UBO :
	//     "invalid layout qualifier: not supported") ;
	//   - layout(location = N) n'est legal QUE sur les entrees du VS et les
	//     sorties du FS (pas sur les varyings) — le matching varying se fait
	//     alors PAR NOM (identiques cote VS/FS dans nos generateurs).
	// Or nos generateurs (NkSL codegen GLSL "#version 430 core" et SPIRV-Cross
	// ES "#version 320 es") produisent tous des bindings explicites — c'est le
	// contrat du backend GL (il ne fait AUCUN cablage par nom). Ce shim adapte
	// donc le GLSL a la volee au moment de CreateShader :
	//   1. en-tete remplace par "#version 300 es" + precisions par defaut
	//      (les samplers d'ombre/array n'ont PAS de precision par defaut en ES) ;
	//   2. qualifiers binding retires du texte, MAIS collectes (nom -> binding) ;
	//   3. qualifiers location retires des varyings (gardes sur VS in / FS out) ;
	//   4. apres glLinkProgram : les bindings collectes sont re-appliques par nom
	//      (glUniformBlockBinding pour les UBO, glUniform1i pour les samplers) —
	//      le reste du backend (unites de texture, points UBO) est inchange.
	// Zero impact hors Web : tout est sous NKENTSEU_PLATFORM_EMSCRIPTEN.
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
	namespace {

		struct NkWebGLBindingFix {
				char name[96] = {0};
				int binding = 0;
				bool isBlock = false; // true = bloc UBO, false = sampler
		};

		inline bool NkWebIsIdent(char c) {
			return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
		}

		// Cherche la sous-chaine `sub` dans [s,e) (strstr BORNE a la ligne :
		// strstr classique lirait au-dela et matcherait les lignes suivantes).
		const char *NkWebFindSub(const char *s, const char *e, const char *sub) {
			const size_t sl = strlen(sub);
			for (const char *p = s; p + sl <= e; ++p)
				if (strncmp(p, sub, sl) == 0)
					return p;
			return nullptr;
		}

		// Cherche le mot entier `word` dans [s,e). Retourne le pointeur ou nullptr.
		const char *NkWebFindWord(const char *s, const char *e, const char *word) {
			const size_t wl = strlen(word);
			for (const char *p = s; p + wl <= e; ++p) {
				if (strncmp(p, word, wl) != 0)
					continue;
				const bool okL = (p == s) || !NkWebIsIdent(p[-1]);
				const bool okR = (p + wl == e) || !NkWebIsIdent(p[wl]);
				if (okL && okR)
					return p;
			}
			return nullptr;
		}

		// Adapte UNE ligne de GLSL genere. Ajoute le resultat a `out` et collecte
		// les bindings retires dans `fixes`.
		void NkWebAdaptLine(const char *line, const char *lineEnd, GLenum stage, NkString &out,
							NkVector<NkWebGLBindingFix> &fixes) {
			const char *p = line;
			while (p < lineEnd && (*p == ' ' || *p == '\t'))
				++p;

			// ── 1. En-tete #version -> 300 es + precisions par defaut ────────────
			if (lineEnd - p >= 8 && strncmp(p, "#version", 8) == 0) {
				out += "#version 300 es\n";
				out += "precision highp float;\n";
				out += "precision highp int;\n";
				out += "precision highp sampler2D;\n";
				out += "precision highp sampler3D;\n";
				out += "precision highp samplerCube;\n";
				out += "precision highp sampler2DArray;\n";
				out += "precision highp sampler2DShadow;\n";
				out += "precision highp samplerCubeShadow;\n";
				out += "precision highp sampler2DArrayShadow;\n";
				out += "precision highp isampler2D;\n";
				out += "precision highp usampler2D;\n";
				return;
			}

			// ── 2. Ligne sans layout(...) : copie telle quelle ───────────────────
			const char *lay = NkWebFindWord(p, lineEnd, "layout");
			const char *open = nullptr;
			if (lay) {
				open = lay + 6;
				while (open < lineEnd && (*open == ' ' || *open == '\t'))
					++open;
				if (open >= lineEnd || *open != '(')
					lay = nullptr;
			}
			if (!lay) {
				out.Append(line, (uint32)(lineEnd - line));
				out += "\n";
				return;
			}
			const char *close = open;
			while (close < lineEnd && *close != ')')
				++close;
			if (close >= lineEnd) { // layout( non ferme sur la ligne : inattendu
				out.Append(line, (uint32)(lineEnd - line));
				out += "\n";
				return;
			}

			// Nature de la declaration (partie APRES la parenthese fermante).
			const char *rest = close + 1;
			const bool hasUniform = NkWebFindWord(rest, lineEnd, "uniform") != nullptr;
			const bool hasSampler =
				NkWebFindSub(rest, lineEnd, "sampler") != nullptr || NkWebFindSub(rest, lineEnd, "image") != nullptr;
			const bool isIn = NkWebFindWord(rest, lineEnd, "in") != nullptr;
			const bool isOut = NkWebFindWord(rest, lineEnd, "out") != nullptr;

			// ── 3. Reconstruire la liste de qualifiers sans binding/location ─────
			char kept[160] = {0};
			size_t keptLen = 0;
			int bindingVal = -1;
			const char *q = open + 1;
			while (q < close) {
				// isole un qualifier [q, qe) (separe par des virgules)
				const char *qe = q;
				while (qe < close && *qe != ',')
					++qe;
				// trim
				const char *ts = q;
				while (ts < qe && (*ts == ' ' || *ts == '\t'))
					++ts;
				const char *te = qe;
				while (te > ts && (te[-1] == ' ' || te[-1] == '\t'))
					--te;
				const size_t tl = (size_t)(te - ts);
				const bool isBinding = tl >= 7 && strncmp(ts, "binding", 7) == 0 && !NkWebIsIdent(ts[7]);
				const bool isLocation = tl >= 8 && strncmp(ts, "location", 8) == 0 && !NkWebIsIdent(ts[8]);
				// "set = N" (dialecte Vulkan, jamais legal en GL/WebGL) : retire.
				const bool isSet = tl >= 3 && strncmp(ts, "set", 3) == 0 && !NkWebIsIdent(ts[3]);
				if (isSet) {
					q = qe + 1;
					continue;
				}
				if (isBinding) {
					const char *v = ts + 7;
					while (v < te && (*v == ' ' || *v == '=' || *v == '\t'))
						++v;
					bindingVal = atoi(v);
				} else {
					// location : retiree des varyings (VS out / FS in), gardee sur
					// VS in (attributs) et FS out (cibles de rendu).
					const bool dropLocation =
						isLocation && !hasUniform &&
						((stage == GL_VERTEX_SHADER && isOut && !isIn) || (stage == GL_FRAGMENT_SHADER && isIn));
					if (!dropLocation && tl > 0 && keptLen + tl + 2 < sizeof(kept)) {
						if (keptLen) {
							kept[keptLen++] = ',';
							kept[keptLen++] = ' ';
						}
						memcpy(kept + keptLen, ts, tl);
						keptLen += tl;
						kept[keptLen] = '\0';
					}
				}
				q = qe + 1;
			}

			// ── 4. Collecte du binding retire (nom -> point de binding) ──────────
			if (bindingVal >= 0 && hasUniform) {
				NkWebGLBindingFix fix;
				fix.binding = bindingVal;
				if (hasSampler) {
					// sampler : dernier identifiant avant ';' (ignore un eventuel [N])
					fix.isBlock = false;
					const char *semi = rest;
					const char *lastSemi = nullptr;
					while ((semi = (const char *)memchr(semi, ';', (size_t)(lineEnd - semi))) != nullptr) {
						lastSemi = semi;
						++semi;
					}
					const char *ne = lastSemi ? lastSemi : lineEnd;
					while (ne > rest && !NkWebIsIdent(ne[-1]) && ne[-1] != ']')
						--ne;
					if (ne > rest && ne[-1] == ']') { // strip [N]
						while (ne > rest && ne[-1] != '[')
							--ne;
						if (ne > rest)
							--ne; // '['
					}
					const char *ns = ne;
					while (ns > rest && NkWebIsIdent(ns[-1]))
						--ns;
					const size_t nl = (size_t)(ne - ns);
					if (nl > 0 && nl < sizeof(fix.name)) {
						memcpy(fix.name, ns, nl);
						fix.name[nl] = '\0';
						fixes.PushBack(fix);
					}
				} else {
					// bloc UBO : premier identifiant apres le mot-cle "uniform"
					// (en sautant les qualifiers de precision).
					fix.isBlock = true;
					const char *u = NkWebFindWord(rest, lineEnd, "uniform");
					const char *ns = u ? u + 7 : rest;
					const char *name = nullptr;
					size_t nameLen = 0;
					while (ns < lineEnd) {
						while (ns < lineEnd && !NkWebIsIdent(*ns))
							++ns;
						const char *ne = ns;
						while (ne < lineEnd && NkWebIsIdent(*ne))
							++ne;
						const size_t nl = (size_t)(ne - ns);
						const bool isPrec = (nl == 5 && strncmp(ns, "highp", 5) == 0) ||
											(nl == 4 && strncmp(ns, "lowp", 4) == 0) ||
											(nl == 7 && strncmp(ns, "mediump", 7) == 0);
						if (nl > 0 && !isPrec) {
							name = ns;
							nameLen = nl;
							break;
						}
						ns = ne;
					}
					if (name && nameLen < sizeof(fix.name)) {
						memcpy(fix.name, name, nameLen);
						fix.name[nameLen] = '\0';
						fixes.PushBack(fix);
					}
				}
			}

			// ── 5. Re-emission de la ligne ───────────────────────────────────────
			out.Append(line, (uint32)(lay - line)); // avant "layout"
			if (keptLen) {
				out += "layout(";
				out.Append(kept, (uint32)keptLen);
				out += ") ";
			}
			// apres ')' : trim des espaces de tete pour eviter "  uniform"
			const char *tail = close + 1;
			while (tail < lineEnd && (*tail == ' ' || *tail == '\t'))
				++tail;
			out.Append(tail, (uint32)(lineEnd - tail));
			out += "\n";
		}

		// Fusion des samplers de cookies (limite WebGL2/SwiftShader) ─────────────
		// Le fragment PBR declare 24 samplers TOUS actifs (4 materiau + 3 IBL +
		// sky + voxelAO + 2 shadow + matcap + 8 cookies 2D + 4 cookies cube), or
		// SwiftShader n'accorde que MAX_TEXTURE_IMAGE_UNITS=16 au fragment ->
		// glLinkProgram echoue ("texture image units count exceeds...") et la
		// scene 3D ne peut pas s'initialiser. En GLSL seuls les samplers
		// REELLEMENT echantillonnes comptent : on redirige donc les USAGES des
		// cookies 1..7 (2D) et 1..3 (cube) vers le slot 0 — memes longueurs
		// d'identifiant, remplacement in-place — ce qui rend les samplers 1..N
		// inactifs (elimines par le compilateur) : 24 -> 14 unites. Cout visuel :
		// toutes les lumieres a cookie partagent la texture du slot 0 (aucune
		// dans les demos). Les declarations restent : leurs webFixes retombent
		// sur glGetUniformLocation == -1, ignore proprement.
		// Remap des unites de texture hautes (limite WebGL2/SwiftShader) ─────────
		// SwiftShader n'accorde que MAX_TEXTURE_IMAGE_UNITS=16 unites au fragment.
		// Or nos conventions NkSL placent des samplers aux bindings 21/26/27/28
		// (cube cookie 0, sky, voxel AO, matcap) : glUniform1i(loc, 26) est LEGAL
		// a l'appel, mais TOUT draw d'un programme dont un sampler actif pointe
		// une unite >= 16 leve GL_INVALID_OPERATION NATIF (sans message console —
		// la validation JS de WebGL passe, c'est le driver qui refuse). C'etait
		// la cause des "GLAD: ERROR 1282 in glDrawElements" en boucle : AUCUN
		// draw indexe 3D ne partait, ecran noir.
		// Table de remap GLOBALE (unites < 16), verifiee sans collision contre
		// les samplers ACTIFS de chaque programme concerne (apres fusion des
		// cookies, cf. NkWebMergeCookieSamplers) :
		//   PBR           : actifs {3..6,8..13} + 21,26,27,28 -> libres {2,7,14,15}
		//   DeferredLight : actifs {0..3,8..11,13} + 21       -> 14 libre
		//   Layered       : actifs {11,12} + 27               -> 2 libre
		//   Skybox        : actif  {} + 26                    -> 15 libre
		// Appliquee des DEUX cotes : glUniform1i au link (ci-dessous) ET
		// glActiveTexture dans ApplyDescriptors (meme .cpp) — toujours coherents.
		inline uint32 NkWebRemapTexUnit(uint32 b) {
			switch (b) {
				case 21:
					return 14;
				case 26:
					return 15;
				case 27:
					return 2;
				case 28:
					return 7;
				default:
					return b;
			}
		}

		// Trouve un identifiant cookie "tLight3D[Cube]CookieN" (N=1..9, mot entier)
		// dans [s,e). Retourne le pointeur sur le chiffre N, ou nullptr.
		char *NkWebFindCookieDigit(char *s, const char *e) {
			static const char *kPrefix2D = "tLight3DCookie";	   // + chiffre
			static const char *kPrefixCube = "tLight3DCubeCookie"; // + chiffre
			const size_t l2D = strlen(kPrefix2D), lCube = strlen(kPrefixCube);
			for (char *p = s; p + l2D + 1 <= e; ++p) {
				if (p > s && NkWebIsIdent(p[-1]))
					continue; // pas un debut de mot
				char *digit = nullptr;
				if (p + lCube + 1 <= e && strncmp(p, kPrefixCube, lCube) == 0)
					digit = p + lCube;
				else if (strncmp(p, kPrefix2D, l2D) == 0)
					digit = p + l2D;
				if (!digit)
					continue;
				if (*digit >= '1' && *digit <= '9' && (digit + 1 == e || !NkWebIsIdent(digit[1])))
					return digit;
			}
			return nullptr;
		}

		// Pre-passe : supprime les DECLARATIONS des cookies 1..N et redirige leurs
		// USAGES vers le slot 0. Opere ligne par ligne sur une copie de la source.
		NkString NkWebMergeCookieSamplers(const char *src) {
			NkString out;
			const char *p = src;
			const char *end = src + strlen(src);
			while (p < end) {
				const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
				const char *lineEnd = nl ? nl : end;
				// Ligne de DECLARATION d'un cookie 1..N ? (uniform + sampler + ident)
				const bool isDecl = NkWebFindWord(p, lineEnd, "uniform") != nullptr &&
									NkWebFindSub(p, lineEnd, "sampler") != nullptr &&
									NkWebFindCookieDigit((char *)p, lineEnd) != nullptr;
				if (!isDecl) {
					const uint32 before = out.Length();
					out.Append(p, (uint32)(lineEnd - p));
					out += "\n";
					// Redirection in-place des usages (longueur inchangee).
					char *w = (char *)out.CStr() + before;
					char *we = (char *)out.CStr() + out.Length();
					for (char *d = NkWebFindCookieDigit(w, we); d; d = NkWebFindCookieDigit(d + 1, we))
						*d = '0';
				}
				p = nl ? nl + 1 : end;
			}
			return out;
		}

		// Adapte une source complete. Retourne la source WebGL2 et remplit `fixes`.
		NkString NkWebGL2AdaptGLSL(const char *src, GLenum stage, NkVector<NkWebGLBindingFix> &fixes) {
			// Pre-passe cookies : ramene le fragment PBR sous MAX_TEXTURE_IMAGE_UNITS
			// (cf. NkWebMergeCookieSamplers). No-op pour les shaders sans cookies.
			NkString merged = NkWebMergeCookieSamplers(src);
			src = merged.CStr();
			NkString out;
			const char *p = src;
			const char *end = src + strlen(src);
			while (p < end) {
				const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
				const char *lineEnd = nl ? nl : end;
				// strip \r final (sources potentiellement CRLF)
				const char *le = lineEnd;
				if (le > p && le[-1] == '\r')
					--le;
				NkWebAdaptLine(p, le, stage, out, fixes);
				p = nl ? nl + 1 : end;
			}
			return out;
		}

	} // namespace
#endif // NKENTSEU_PLATFORM_EMSCRIPTEN

	// =============================================================================
	// Adaptation GLSL 4.1 core (macOS uniquement, 2026-10-01)
	// =============================================================================
	// Sur macOS, SPIRV-Cross ecrit deja du « #version 410 » (NkShaderConvert.cpp),
	// mais il garde les layout(binding = N) sous GL_ARB_shading_language_420pack,
	// extension qu'Apple n'expose pas ; et NkSL ecrit du 430. Ce shim, au moment
	// de CreateShader :
	//   1. pose « #version 410 core » et retire l'extension 420pack ;
	//   2. retire les qualifiers binding/set, MAIS les collecte (nom -> binding),
	//      puis les repose par nom apres le link (glUniformBlockBinding, glUniform1i)
	//      -- meme contrat que le shim WebGL2 ci-dessus, locations conservees
	//      (legales en 4.1 sur les varyings) ;
	//   3. sans glClipControl, remappe la profondeur dans le vertex shader : le
	//      main d'origine est renomme, un nouveau main l'appelle puis fait
	//      z = 2z - w. Les matrices du moteur visent [0,1] (convention Vulkan) ;
	//      ainsi le tampon de profondeur contient les MEMES valeurs qu'ailleurs
	//      (ombres, reconstruction de position) et rien n'est coupe devant.
	// Zero impact hors macOS : tout est sous NK_GL_41 (macOS, ou la simulation
	// NK_GL_SIMULER_41, jamais definie par defaut -- cf. NkOpenglCompat41.h).
#if defined(NK_GL_41)
	namespace {

		struct NkGL41Binding {
				char name[96] = {0};
				int binding = 0;
				int nombre = 1;	   // > 1 : tableau d'echantillonneurs (unites consecutives)
				bool bloc = false; // bloc UBO, sinon echantillonneur
		};

		inline bool NkGL41Ident(char c) {
			return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
		}

		// Mot entier `mot` dans [s,e), borne a la ligne.
		const char *NkGL41Mot(const char *s, const char *e, const char *mot) {
			const size_t l = strlen(mot);
			for (const char *p = s; p + l <= e; ++p) {
				if (strncmp(p, mot, l) != 0)
					continue;
				if ((p == s || !NkGL41Ident(p[-1])) && (p + l == e || !NkGL41Ident(p[l])))
					return p;
			}
			return nullptr;
		}

		const char *NkGL41Sous(const char *s, const char *e, const char *sous) {
			const size_t l = strlen(sous);
			for (const char *p = s; p + l <= e; ++p)
				if (strncmp(p, sous, l) == 0)
					return p;
			return nullptr;
		}

		void NkGL41AdapterLigne(const char *line, const char *end, bool sommet, NkString &out,
								NkVector<NkGL41Binding> &liaisons, bool &mainRenomme) {
			const char *p = line;
			while (p < end && (*p == ' ' || *p == '\t'))
				++p;

			// ── 1. En-tete et extension 420pack ─────────────────────────────────
			if (end - p >= 8 && strncmp(p, "#version", 8) == 0) {
				out += "#version 410 core\n";
				return;
			}
			if (end - p >= 10 && strncmp(p, "#extension", 10) == 0 &&
				NkGL41Sous(p, end, "shading_language_420pack") != nullptr)
				return; // retiree : ses bindings le sont aussi

			// ── 3. main du vertex shader : renomme (le vrai main est ajoute) ────
			if (sommet && !mainRenomme) {
				const char *v = NkGL41Mot(p, end, "void");
				const char *m = NkGL41Mot(p, end, "main");
				if (v == p && m) {
					const char *q = m + 4;
					while (q < end && (*q == ' ' || *q == '\t'))
						++q;
					if (q < end && *q == '(' && memchr(q, ';', (size_t)(end - q)) == nullptr) {
						out.Append(line, (uint32)(m - line));
						out += "nk_main_gl41";
						out.Append(m + 4, (uint32)(end - (m + 4)));
						out += "\n";
						mainRenomme = true;
						return;
					}
				}
			}

			// ── 2. layout(...) : binding et set retires, binding collecte ───────
			const char *lay = NkGL41Mot(p, end, "layout");
			const char *ouvre = nullptr;
			if (lay) {
				ouvre = lay + 6;
				while (ouvre < end && (*ouvre == ' ' || *ouvre == '\t'))
					++ouvre;
				if (ouvre >= end || *ouvre != '(')
					lay = nullptr;
			}
			const char *ferme = ouvre;
			if (lay) {
				while (ferme < end && *ferme != ')')
					++ferme;
				if (ferme >= end)
					lay = nullptr;
			}
			if (!lay) {
				out.Append(line, (uint32)(end - line));
				out += "\n";
				return;
			}

			char gardes[160] = {0};
			size_t nGardes = 0;
			int binding = -1;
			for (const char *q = ouvre + 1; q < ferme;) {
				const char *qe = q;
				while (qe < ferme && *qe != ',')
					++qe;
				const char *ts = q;
				while (ts < qe && (*ts == ' ' || *ts == '\t'))
					++ts;
				const char *te = qe;
				while (te > ts && (te[-1] == ' ' || te[-1] == '\t'))
					--te;
				const size_t tl = (size_t)(te - ts);
				const bool estLiaison = tl >= 7 && strncmp(ts, "binding", 7) == 0 && !NkGL41Ident(ts[7]);
				const bool estSet = tl >= 3 && strncmp(ts, "set", 3) == 0 && !NkGL41Ident(ts[3]);
				if (estLiaison) {
					const char *v = ts + 7;
					while (v < te && (*v == ' ' || *v == '=' || *v == '\t'))
						++v;
					binding = atoi(v);
				} else if (!estSet && tl > 0 && nGardes + tl + 2 < sizeof(gardes)) {
					if (nGardes) {
						gardes[nGardes++] = ',';
						gardes[nGardes++] = ' ';
					}
					memcpy(gardes + nGardes, ts, tl);
					nGardes += tl;
					gardes[nGardes] = '\0';
				}
				q = qe + 1;
			}

			const char *reste = ferme + 1;
			if (binding >= 0 && NkGL41Mot(reste, end, "uniform") != nullptr) {
				NkGL41Binding l;
				l.binding = binding;
				const char *name = nullptr;
				size_t lNom = 0;
				if (NkGL41Sous(reste, end, "sampler") != nullptr) {
					// echantillonneur : dernier identifiant avant ';', [N] eventuel
					const char *e = (const char *)memchr(reste, ';', (size_t)(end - reste));
					if (!e)
						e = end;
					while (e > reste && (e[-1] == ' ' || e[-1] == '\t'))
						--e;
					if (e > reste && e[-1] == ']') {
						const char *crochet = e - 1;
						while (crochet > reste && *crochet != '[')
							--crochet;
						const int n = atoi(crochet + 1);
						l.nombre = n > 1 ? n : 1;
						e = crochet;
						while (e > reste && (e[-1] == ' ' || e[-1] == '\t'))
							--e;
					}
					const char *s = e;
					while (s > reste && NkGL41Ident(s[-1]))
						--s;
					name = s;
					lNom = (size_t)(e - s);
				} else {
					// bloc UBO : premier identifiant apres « uniform »
					l.bloc = true;
					const char *s = NkGL41Mot(reste, end, "uniform") + 7;
					while (s < end && !NkGL41Ident(*s))
						++s;
					const char *e = s;
					while (e < end && NkGL41Ident(*e))
						++e;
					name = s;
					lNom = (size_t)(e - s);
				}
				if (name && lNom > 0 && lNom < sizeof(l.name)) {
					memcpy(l.name, name, lNom);
					l.name[lNom] = '\0';
					liaisons.PushBack(l);
				}
			}

			out.Append(line, (uint32)(lay - line));
			if (nGardes) {
				out += "layout(";
				out.Append(gardes, (uint32)nGardes);
				out += ") ";
			}
			while (reste < end && (*reste == ' ' || *reste == '\t'))
				++reste;
			out.Append(reste, (uint32)(end - reste));
			out += "\n";
		}

		NkString NkGL41AdapterGLSL(const char *src, bool sommet, bool remapperProfondeur,
								   NkVector<NkGL41Binding> &liaisons) {
			NkString out;
			bool mainRenomme = false;
			const char *p = src;
			const char *end = src + strlen(src);
			while (p < end) {
				const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
				const char *end = nl ? nl : end;
				const char *le = end;
				if (le > p && le[-1] == '\r')
					--le;
				NkGL41AdapterLigne(p, le, sommet && remapperProfondeur, out, liaisons, mainRenomme);
				p = nl ? nl + 1 : end;
			}
			if (sommet && remapperProfondeur) {
				if (mainRenomme) {
					out += "\nvoid main()\n{\n"
						   "    nk_main_gl41();\n"
						   "    // OpenGL 4.1 (macOS) sans glClipControl : profondeur [0,w] -> [-w,w]\n"
						   "    gl_Position.z = 2.0 * gl_Position.z - gl_Position.w;\n"
						   "}\n";
				} else {
					NK_GL_ERR("4.1 : main() du vertex shader introuvable -- profondeur NON remappee\n");
				}
			}
			return out;
		}

		// Apres le link : repose PAR NOM les bindings retires du texte.
		void NkGL41ReposerLiaisons(GLuint prog, const NkVector<NkGL41Binding> &liaisons) {
			GLint before = 0;
			glGetIntegerv(GL_CURRENT_PROGRAM, &before);
			glUseProgram(prog);
			for (uint32 i = 0; i < liaisons.Size(); i++) {
				const NkGL41Binding &l = liaisons[i];
				if (l.bloc) {
					const GLuint idx = glGetUniformBlockIndex(prog, l.name);
					if (idx != GL_INVALID_INDEX)
						glUniformBlockBinding(prog, idx, (GLuint)l.binding);
				} else {
					const GLint loc = glGetUniformLocation(prog, l.name);
					if (loc < 0)
						continue; // retire par le compilateur (inutilise) : rien a lier
					if (l.nombre > 1) {
						GLint unites[32];
						const int n = l.nombre < 32 ? l.nombre : 32;
						for (int k = 0; k < n; ++k)
							unites[k] = l.binding + k;
						glUniform1iv(loc, n, unites);
					} else {
						glUniform1i(loc, l.binding);
					}
				}
			}
			glUseProgram((GLuint)before);
		}

	} // namespace
#endif // NK_GL_41

	namespace {

		// =========================================================================
		// BUDGET D'UNITES DE TEXTURE — ET CE N'EST PAS UN CORRECTIF « WEB »
		// =========================================================================
		// Mesure du 2026-09-02, sur une VRAIE carte : `PBR` declare 17
		// echantillonneurs au fragment (apres la fusion des cookies), WebGL2 en
		// accorde 16, glLinkProgram refuse, ecran vide. Le defaut datait du 11/08
		// 00h01 (tables LTC) et personne ne l'avait vu pendant 22 jours : le seul
		// web jamais execute (SwiftShader) en accorde PLUS de 16.
		//
		// 🔴 CE BLOC NE TESTE AUCUNE PLATEFORME, ET C'EST TOUT L'INTERET. La regle
		// gravee dit : « une application qui interroge la plateforme a deja perdu ».
		// Le voisin du dessus (NkWebGL2AdaptGLSL) est pilote par
		// `#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)` -- un `si (web)` dans le
		// moteur. Celui-ci compare CE QUE LE SHADER DEMANDE a CE QUE LE PILOTE
		// ACCORDE (mCaps.maxFragmentTextureUnits, lu au glGetIntegerv). Il se
		// declenche donc sur n'importe quelle cible etroite -- WebGL2 aujourd'hui,
		// un GL ES pauvre demain -- sans que personne ne l'ait nommee.
		//
		// ⚠️ IL EST VOLONTAIREMENT HORS DE TOUTE GARDE DE PLATEFORME, et il
		// n'utilise AUCUN des helpers NkWeb* (qui, eux, vivent sous la garde) :
		// une fonction pilotee par une capacite ne doit pas dependre d'un #if de
		// cible, sinon elle redevient un `si (web)` par la porte de derriere.
		//
		// ⚠️ CE QU'IL RETIRE, ET POURQUOI C'EST GRATUIT ICI. `tShadowAtlasRaw` n'a
		// qu'UN usage : la recherche de bloqueurs PCSS (NkShadowAtlas.glsli). Or
		// NkRendererConfig::ApplyQuality() met `pcss = false` des NK_LOW, et
		// ForTarget() donne NK_MOBILE aux cibles etroites : sur elles, cette
		// branche est DEJA MORTE a l'execution. On ne perd aucune image.
		//
		// ⚠️ ET LE REPLI EST UNE DEGRADATION, PAS UN TROU. On neutralise le test
		// `mode == 4` : le flot tombe alors sur le PCF 3x3 de fin de fonction, qui
		// n'utilise que le sampler comparatif. L'ombre devient plus douce, elle ne
		// disparait pas. « Ce qui ne peut pas se faire doit avoir une doublure
		// credible, jamais un trou. »
		//
		// 🗄️ RESERVE DISPONIBLE, non depensee : fusionner l'IBL (irradiance +
		// prefiltre) et le cube de ciel rendrait 2 unites de plus. On ne les prend
		// pas parce qu'on n'en a pas besoin -- elles retablissent la marge le jour
		// ou une cible descendrait plus bas.

		// Combien d'echantillonneurs une source DECLARE-t-elle ?
		// On compare la DEMANDE du shader au BUDGET du pilote, plutot que de coder
		// en dur le besoin de PBR ici : NKRHI n'a pas a connaitre ses shaders.
		inline uint32 NkCountDeclaredSamplers(const char *src) {
			uint32 n = 0;
			for (const char *p = src; (p = strstr(p, "uniform")) != nullptr; ++p) {
				const char *q = p + 7;
				if (*q != ' ' && *q != '\t')
					continue;
				while (*q == ' ' || *q == '\t')
					++q;
				static const char *kPrec[] = {"lowp", "mediump", "highp"};
				for (uint32 i = 0; i < 3; ++i) {
					const size_t l = strlen(kPrec[i]);
					if (strncmp(q, kPrec[i], l) == 0 && (q[l] == ' ' || q[l] == '\t')) {
						q += l;
						while (*q == ' ' || *q == '\t')
							++q;
						break;
					}
				}
				if (strncmp(q, "sampler", 7) == 0 || strncmp(q, "isampler", 8) == 0 || strncmp(q, "usampler", 8) == 0)
					++n;
			}
			return n;
		}

		// FUSION DES COOKIES DE LUMIERE -- pilotee par le BUDGET, pas par la cible
		// (2026-10-01). macOS n'accorde que 16 unites au fragment, et `PBR` en declare
		// 24 : le seul retrait de PCSS (ci-dessous) n'y suffit pas. Meme mecanique que
		// NkWebMergeCookieSamplers (declarations des cookies 1..9 retirees, usages
		// rediriges vers le slot 0), ecrite SANS ses helpers NkWeb* pour la raison
		// dite plus haut. Cout visuel : les lumieres a cookie partagent la texture du
		// slot 0 (aucune dans les demos). Elle passe AVANT le retrait de PCSS : elle
		// ne coute rien a l'image, PCSS si. Sur le Web la source est deja fusionnee
		// (sans effet) ; sur un bureau large, jamais appelee.
		inline bool NkBudgetIdent(char c) {
			return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
		}

		// Chiffre N de « tLight3D[Cube]CookieN » (N = 1..9, mot entier) dans [s,e).
		inline char *NkBudgetChiffreCookie(char *s, const char *e) {
			static const char *k2D = "tLight3DCookie";
			static const char *kCube = "tLight3DCubeCookie";
			const size_t l2D = strlen(k2D), lCube = strlen(kCube);
			for (char *p = s; p + l2D + 1 <= e; ++p) {
				if (p > s && NkBudgetIdent(p[-1]))
					continue;
				char *chiffre = nullptr;
				if (p + lCube + 1 <= e && strncmp(p, kCube, lCube) == 0)
					chiffre = p + lCube;
				else if (strncmp(p, k2D, l2D) == 0)
					chiffre = p + l2D;
				if (!chiffre)
					continue;
				if (*chiffre >= '1' && *chiffre <= '9' && (chiffre + 1 == e || !NkBudgetIdent(chiffre[1])))
					return chiffre;
			}
			return nullptr;
		}

		inline NkString NkMergeBudgetCookies(const char *src) {
			NkString out;
			const char *p = src;
			const char *end = src + strlen(src);
			while (p < end) {
				const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
				const char *lineEnd = nl ? nl : end;
				NkString line;
				line.Append(p, (uint32)(lineEnd - p));
				char *c = (char *)line.CStr();
				char *ce = c + line.Length();
				const bool declaration = strstr(c, "uniform") != nullptr && strstr(c, "sampler") != nullptr &&
										 NkBudgetChiffreCookie(c, ce) != nullptr;
				if (!declaration) {
					for (char *d = NkBudgetChiffreCookie(c, ce); d; d = NkBudgetChiffreCookie(d + 1, ce))
						*d = '0'; // meme longueur : remplacement en place
					out.Append(c, line.Length());
					out += "\n";
				}
				p = nl ? nl + 1 : end;
			}
			return out;
		}

		// Retire `tShadowAtlasRaw` et neutralise la branche qui l'utilise.
		// Ligne par ligne, sur une COPIE : la source d'origine n'est jamais touchee,
		// donc le chemin BUREAU reste identique octet pour octet -- « le bureau ne
		// bouge pas d'un pixel » est vrai PAR CONSTRUCTION, pas par comparaison.
		inline NkString NkTrimShadowRawSampler(const char *src) {
			NkString out;
			const char *p = src;
			const char *end = src + strlen(src);
			while (p < end) {
				const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
				const char *lineEnd = nl ? nl : end;

				NkString line;
				line.Append(p, (uint32)(lineEnd - p));
				const char *c = line.CStr();
				const char *name = strstr(c, "tShadowAtlasRaw");
				const char *pcss = strstr(c, "mode == 4");

				if (name && strstr(c, "uniform") != nullptr) {
					// la DECLARATION disparait : c'est elle qui coute l'unite.
				} else if (name) {
					// usage unique (recherche de bloqueurs PCSS) : valeur neutre.
					// 1.0 = « rien de plus proche que le plan » -> aucun bloqueur.
					// Code mort de toute facon : le test ci-dessous ne passe plus.
					out += "            float zs = 1.0;\n";
				} else if (pcss) {
					// PCSS neutralise -> le flot tombe sur le PCF 3x3 de fin de
					// fonction. Degradation, pas suppression.
					out.Append(c, (uint32)(pcss - c));
					out += "false /* PCSS retire : budget d'unites de texture */";
					out += (pcss + 9);
					out += "\n";
				} else {
					out += line;
					out += "\n";
				}
				p = nl ? nl + 1 : end;
			}
			return out;
		}

	} // namespace

	// =============================================================================
	// Shaders
	// =============================================================================
	GLuint NkOpenGLDevice::CompileGLStage(GLenum stage, const char *src) {
		GLuint s = glCreateShader(stage);
		glShaderSource(s, 1, &src, nullptr);
		glCompileShader(s);
		GLint ok = 0;
		glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
		// (25/12/2026) pendant le chargement, les événements du système entre deux compilations (NkSystemPump.h).
		// Android seulement : ailleurs NKRHI ne lie pas NKWindow (ses en-têtes seuls).
#if defined(NKENTSEU_PLATFORM_ANDROID)
		if (NkChargementEnCours()) {
			NkPumpSystemEvents("gl : compilation d'un nuanceur");
		}
#endif
		if (!ok) {
			char buf[2048];
			glGetShaderInfoLog(s, 2048, nullptr, buf);
			NK_GL_ERR("Shader compile error:\n%s\n", buf);
#if defined(NK_GL_41)
			// macOS 4.1 : la source ADAPTEE (NkGL41AdapterGLSL), numerotee, au
			// journal d'erreur -- c'est elle que le pilote a refusee, et la CI
			// n'a pas d'autre fenetre sur elle.
			{
				const char *pp = src;
				int line = 1;
				while (pp && *pp && line <= 800) {
					const char *nl = strchr(pp, '\n');
					fprintf(stderr, "[NkRHI_GL][4.1] %4d| %.*s\n", line, nl ? (int)(nl - pp) : (int)strlen(pp), pp);
					pp = nl ? nl + 1 : nullptr;
					++line;
				}
				fflush(stderr);
			}
#endif
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// NKTEMP-DIAG : a retirer (instrumentation blocage Web)
			fprintf(stderr, "[NkRHI_GL][WebDiag] stage=0x%X compile FAIL:\n%s\n", (unsigned)stage, buf);
			{
				const char *pp = src;
				int line = 1;
				while (pp && *pp && line <= 40) {
					const char *nl = strchr(pp, '\n');
					fprintf(stderr, "%3d| %.*s\n", line, nl ? (int)(nl - pp) : (int)strlen(pp), pp);
					pp = nl ? nl + 1 : nullptr;
					++line;
				}
			}
#endif
			glDeleteShader(s);
			return 0;
		}
		return s;
	}

	NkShaderHandle NkOpenGLDevice::CreateShader(const NkShaderDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		GLuint prog = glCreateProgram();
		uint32 attachedCount = 0;

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : bindings retires du GLSL par le shim (ES 3.00), re-appliques
		// par nom apres le link (voir NkWebGL2AdaptGLSL ci-dessus).
		NkVector<NkWebGLBindingFix> webFixes;
#endif
#if defined(NK_GL_41)
		// 4.1 core : bindings retires du GLSL, reposes par nom apres le link
		// (NkGL41AdapterGLSL). Remap de profondeur dans le VS seulement s'il est
		// le DERNIER etage avant la rasterisation : un geometry/tessellation
		// shader le rendrait faux -- refus nomme dans ce cas.
		NkVector<NkGL41Binding> liaisons41;
		bool etageApresSommet = false;
		for (uint32 i = 0; i < desc.stages.Size(); i++) {
			const GLenum e = ToGLShaderStage(desc.stages[i].stage);
			if (desc.stages[i].glslSource && desc.stages[i].glslSource[0] &&
				(e == GL_GEOMETRY_SHADER || e == GL_TESS_EVALUATION_SHADER))
				etageApresSommet = true;
		}
		const bool remapperProfondeur = (glad_glClipControl == nullptr) && !etageApresSommet;
		if (glad_glClipControl == nullptr && etageApresSommet)
			NK_GL_ERR("4.1 : refus nomme -- profondeur non remappee (geometry/tessellation shader present, "
					  "pas de glClipControl)\n");
#endif
#if defined(NK_OPENGL_ES) && !defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// (24/12/2026) GL ES NATIF (Android, HarmonyOS) : la version GLSL ES du contexte, pour
		// l'en-tete pose sur le GLSL de bureau du generateur NkSL (NkOpenglEsNative.h). Mesure : l'emulateur Android
		// sur la vraie carte donne 3.1 (GLSL ES 3.10) ; les telephones recents 3.2. Un contexte 3.0 recoit 310 es et le
		// pilote le refuse par son nom au journal.
		GLint esMajeur = 3, esMineur = 0;
		glGetIntegerv(GL_MAJOR_VERSION, &esMajeur);
		glGetIntegerv(GL_MINOR_VERSION, &esMineur);
		const int versionEs = NkGlslEsVersionForContext((int)esMajeur, (int)esMineur);
		static bool sVersionEsDite = false;
		if (!sVersionEsDite) {
			sVersionEsDite = true;
			NK_GL_LOG("GL ES %d.%d : le GLSL de bureau recoit l'en-tete \"#version %d es\" et ses precisions\n",
					  (int)esMajeur, (int)esMineur, versionEs);
		}
#endif

		for (uint32 i = 0; i < desc.stages.Size(); i++) {
			auto &s = desc.stages[i];
			const char *src = s.glslSource;
			if (!src || !src[0]) {
				continue;
			}
			GLenum glStage = ToGLShaderStage(s.stage);
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			NkString adapted = NkWebGL2AdaptGLSL(src, glStage, webFixes);
			src = adapted.CStr();
#elif defined(NK_GL_41)
			NkString adapte41 = NkGL41AdapterGLSL(src, glStage == GL_VERTEX_SHADER, remapperProfondeur, liaisons41);
			src = adapte41.CStr();
#elif defined(NK_OPENGL_ES)
			// (24/12/2026) GL ES natif : seul un source de BUREAU est reecrit (en-tete ES et
			// precisions) ; un source deja ES (Render2D en ES, SPIRV-Cross en 320 es) passe tel quel.
			NkString adapteEs;
			if (NkGlslIsDesktop(src)) {
				adapteEs = NkGlslDesktopToEs(src, versionEs);
				src = adapteEs.CStr();
			} else if (NkGlslEsExceedsContext(src, versionEs)) {
				// (24/12/2026) un source deja ES plus recent que le contexte (« 320 es » de
				// SPIRV-Cross sur un contexte 3.1 : Decal, Trail) est ramene a la version du contexte.
				adapteEs = NkGlslEsClampToContext(src, versionEs);
				src = adapteEs.CStr();
			}
#endif
			// Cookies de lumiere d'abord (sans cout pour l'image), PCSS ensuite
			// si cela ne suffit pas (cf. NkMergeBudgetCookies). Meme garde que
			// le bloc suivant : sur bureau large, rien ne se passe.
			NkString mergedCookies;
			if (glStage == GL_FRAGMENT_SHADER && mCaps.maxFragmentTextureUnits > 0 &&
				NkCountDeclaredSamplers(src) > mCaps.maxFragmentTextureUnits) {
				mergedCookies = NkMergeBudgetCookies(src);
				const uint32 before = NkCountDeclaredSamplers(src);
				const uint32 after = NkCountDeclaredSamplers(mergedCookies.CStr());
				if (after < before) {
					fprintf(stderr,
							"[NkRHI_GL] budget d'unites de texture : %u demandees pour %u "
							"accordees -> cookies de lumiere fusionnes sur le slot 0, %u restantes\n",
							(unsigned)before, (unsigned)mCaps.maxFragmentTextureUnits, (unsigned)after);
					src = mergedCookies.CStr();
				}
			}
			// BUDGET D'UNITES DE TEXTURE — aucune plateforme n'est interrogee.
			// On compare ce que le shader DEMANDE a ce que le pilote ACCORDE.
			// Sur bureau (32 unites accordees pour 17 demandees) la condition est
			// fausse et `src` n'est pas touche : le chemin bureau est identique
			// octet pour octet, par construction.
			NkString budgetTrimmed;
			if (glStage == GL_FRAGMENT_SHADER && mCaps.maxFragmentTextureUnits > 0 &&
				NkCountDeclaredSamplers(src) > mCaps.maxFragmentTextureUnits) {
				budgetTrimmed = NkTrimShadowRawSampler(src);
				// fprintf, pas le formateur a marqueurs : c'est la convention de
				// diagnostic de ce fichier, et NkFormat prendrait des accolades
				// litterales pour des marqueurs de substitution.
				fprintf(stderr,
						"[NkRHI_GL] budget d'unites de texture : %u demandees pour %u "
						"accordees -> PCSS retire (repli PCF 3x3), %u restantes\n",
						(unsigned)NkCountDeclaredSamplers(src), (unsigned)mCaps.maxFragmentTextureUnits,
						(unsigned)NkCountDeclaredSamplers(budgetTrimmed.CStr()));
				src = budgetTrimmed.CStr();
			}
			GLuint sh = CompileGLStage(glStage, src);
			if (sh) {
				glAttachShader(prog, sh);
				glDeleteShader(sh);
				++attachedCount;
			}
		}

		if (attachedCount == 0) {
			NK_GL_ERR("GL shader: no GLSL stage provided\n");
			glDeleteProgram(prog);
			return {};
		}

		glLinkProgram(prog);
		GLint ok = 0;
		glGetProgramiv(prog, GL_LINK_STATUS, &ok);
#if defined(NKENTSEU_PLATFORM_ANDROID)
		if (NkChargementEnCours()) { // (25/12/2026) voir CompileGLStage
			NkPumpSystemEvents("gl : edition de liens d'un programme");
		}
#endif
		if (!ok) {
			char buf[2048];
			glGetProgramInfoLog(prog, 2048, nullptr, buf);
			NK_GL_ERR("Shader link error:\n%s\n", buf);
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// NKTEMP-DIAG : a retirer (instrumentation blocage Web)
			fprintf(stderr, "[NkRHI_GL][WebDiag] link FAIL:\n%s\n", buf);
#endif
			glDeleteProgram(prog);
			return {};
		}

#if defined(NK_GL_41)
		if (!liaisons41.Empty())
			NkGL41ReposerLiaisons(prog, liaisons41);
#endif
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// Re-application PAR NOM des bindings retires du GLSL (WebGL2 ne permet
		// pas layout(binding=N)). Blocs UBO -> glUniformBlockBinding ; samplers
		// -> glUniform1i (necessite le programme courant : sauve/restaure).
		if (!webFixes.Empty()) {
			GLint prevProg = 0;
			glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg);
			glUseProgram(prog);
			for (uint32 i = 0; i < webFixes.Size(); i++) {
				const NkWebGLBindingFix &f = webFixes[i];
				if (f.isBlock) {
					const GLuint idx = glGetUniformBlockIndex(prog, f.name);
					if (idx != GL_INVALID_INDEX)
						glUniformBlockBinding(prog, idx, (GLuint)f.binding);
				} else {
					const GLint loc = glGetUniformLocation(prog, f.name);
					// Unite remappee sous MAX_TEXTURE_IMAGE_UNITS (cf.
					// NkWebRemapTexUnit) — un sampler actif pointant une unite
					// >= 16 rendrait TOUS les draws du programme invalides.
					if (loc >= 0)
						glUniform1i(loc, (GLint)NkWebRemapTexUnit((uint32)f.binding));
					// DIAGNOSTIC, derriere la garde depuis le 2026-09-04 : ce dump
					// imprimait une ligne PAR SAMPLER, inconditionnellement -- ~40
					// lignes, chacune avec sa pile d'appels dans les outils de
					// developpement. C'est ce qui rendait le chargement « hyper
					// lent » quand ils sont ouverts, et ca ne dit rien a un
					// utilisateur. Un journal silencieux par defaut, verbeux a la
					// demande (?diag=1).
					if (NkWebDiagEnabled())
						fprintf(stderr, "[WebDiag] prog=%u '%s' assign '%s' bind=%d unit=%u loc=%d\n", prog,
								desc.debugName ? desc.debugName : "?", f.name, f.binding,
								NkWebRemapTexUnit((uint32)f.binding), loc);
				}
			}
			glUseProgram((GLuint)prevProg);
		}
		// DIAGNOSTIC, derriere la garde depuis le 2026-09-04 (cf. ci-dessus).
		// Dump de TOUS les uniforms sampler actifs du programme et de l'unite
		// qui leur est reellement assignee apres la re-application.
		if (NkWebDiagEnabled()) {
			GLint uniformCount = 0;
			glGetProgramiv(prog, GL_ACTIVE_UNIFORMS, &uniformCount);
			for (GLint u = 0; u < uniformCount; ++u) {
				char uname[128] = {0};
				GLint usize = 0;
				GLenum utype = 0;
				glGetActiveUniform(prog, (GLuint)u, 127, nullptr, &usize, &utype, uname);
				const bool isSampler = utype == GL_SAMPLER_2D || utype == GL_SAMPLER_3D || utype == GL_SAMPLER_CUBE ||
									   utype == GL_SAMPLER_2D_SHADOW || utype == GL_SAMPLER_2D_ARRAY ||
									   utype == GL_SAMPLER_2D_ARRAY_SHADOW || utype == GL_SAMPLER_CUBE_SHADOW ||
									   utype == GL_INT_SAMPLER_2D || utype == GL_UNSIGNED_INT_SAMPLER_2D;
				if (!isSampler)
					continue;
				fprintf(stderr, "[WebDiag] prog=%u '%s' active sampler '%s' type=0x%X\n", prog,
						desc.debugName ? desc.debugName : "?", uname, utype);
			}
		}
#endif
#if !defined(NK_OPENGL_ES)
		// Cf. commentaire de CreateBuffer : diagnostic seul, désactivé sur ES.
		if (desc.debugName)
			glObjectLabel(GL_PROGRAM, prog, -1, desc.debugName);
#endif

		uint64 hid = NextId();
		mShaders[hid] = {prog};
		NkShaderHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyShader(NkShaderHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLShader *shader = mShaders.Find(h.id);
		if (!shader)
			return;
		glDeleteProgram(shader->program);
		mShaders.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Pipelines
	// =============================================================================
	NkPipelineHandle NkOpenGLDevice::CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		GLShader *shader = mShaders.Find(d.shader.id);
		if (!shader)
			return {};

		GLPipeline p;
		p.program = shader->program;
		p.vertexLayout = d.vertexLayout;
		p.gfxDesc = d;
		p.isCompute = false;

		// Créer le VAO correspondant au vertex layout
#if defined(NK_OPENGL_ES)
		glGenVertexArrays(1, &p.vao);
		glBindVertexArray(p.vao);
#else
		glCreateVertexArrays(1, &p.vao);
#endif
		// NkUnorderedMap<uint32, uint32> bindingStride;
		// for (const auto& b : d.vertexLayout.bindings) {
		//     bindingStride[b.binding] = b.stride;
		// }

		for (uint32 i = 0; i < d.vertexLayout.attributes.Size(); i++) {
			auto &a = d.vertexLayout.attributes[i];
			auto &b = d.vertexLayout.bindings[a.binding];
			// uint32 stride = bindingStride[a.binding]; // Stride du binding associé
			uint32 stride = b.stride; // Stride du binding associé
#if defined(NK_OPENGL_ES)
			glEnableVertexAttribArray(a.location);
#else
			glEnableVertexArrayAttrib(p.vao, a.location);
#endif
			GLint compCount = 3;
			GLenum compType = GL_FLOAT;
			GLboolean norm = GL_FALSE;
			bool isInteger = false;
			switch (a.format) {
				case NkVertexFormat::NK_GPUFormat_R32_Uint:
					compCount = 1;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Uint:
					compCount = 2;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Uint:
					compCount = 4;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_R32_Sint:
					compCount = 1;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Sint:
					compCount = 2;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Sint:
					compCount = 4;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_R32_Float:
					compCount = 1;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Float:
					compCount = 2;
					break;
				case NkVertexFormat::NK_GPUFormat_RGB32_Float:
					compCount = 3;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Float:
					compCount = 4;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA8_Unorm:
				case NkVertexFormat::NK_GPUFormat_R8G8B8A8_Unorm_Packed:
					compCount = 4;
					compType = GL_UNSIGNED_BYTE;
					norm = GL_TRUE;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA8_Snorm:
					compCount = 4;
					compType = GL_BYTE;
					norm = GL_TRUE;
					break;
				case NkVertexFormat::NK_GPUFormat_A2B10G10R10_Unorm:
					compCount = 4;
					compType = GL_UNSIGNED_INT_2_10_10_10_REV;
					norm = GL_TRUE;
					break;
				default:
					break;
			}
				// IMPORTANT (ES) : glVertexAttribPointer/IPointer classiques exigent un
				// buffer DEJA lie sur GL_ARRAY_BUFFER au moment de l'appel — hors, ici,
				// à la création du pipeline, AUCUN vertex buffer n'est encore lié (il ne
				// l'est que plus tard, par tirage, via glBindVertexBuffer). Les appeler
				// ici capturait `offset` comme un POINTEUR CPU brut invalide dans le VAO
				// -> GL_INVALID_OPERATION (0x502) puis crash au premier draw. On utilise
				// donc le modele "vertex attrib binding" (ES 3.1+, disponible : nos
				// contextes ES sont créés en 3.2) : Format = géométrie de l'attribut
				// SEULE (sans buffer), Binding = association attribut<->binding index,
				// et c'est glBindVertexBuffer (déjà correct, cf. NkOpenglCommandBuffer)
				// qui fournit le buffer réel à chaque tirage. Exactement le pendant non-DSA
				// du chemin desktop (glVertexArrayAttribFormat/Binding) juste en-dessous.
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// WebGL2 = ES 3.0 : le modele "vertex attrib binding" (glVertexAttribFormat/
			// Binding/BindingDivisor, ES 3.1+) N'EXISTE PAS — les pointeurs glad sont
			// NULS ("GLAD: ERROR glVertexAttribFormat is NULL!" puis RuntimeError:
			// null function, constate sous Chrome headless). Sur Web, le format des
			// attributs est donc applique AU MOMENT DU BIND du vertex buffer, via
			// glVertexAttrib(I)Pointer classiques + glVertexAttribDivisor (tous ES 3.0),
			// dans NkOpenglWebBindVertexBuffer (appelee par GL_BindVertexBuffer).
			// Ici on a seulement active l'attribut dans le VAO du pipeline.
			(void)compCount;
			(void)compType;
			(void)norm;
			(void)isInteger;
		}
#else
			if (isInteger) {
#if defined(NK_OPENGL_ES)
				glVertexAttribIFormat(a.location, compCount, compType, (GLuint)a.offset);
#else
				glVertexArrayAttribIFormat(p.vao, a.location, compCount, compType, (GLuint)a.offset);
#endif
			} else {
#if defined(NK_OPENGL_ES)
				glVertexAttribFormat(a.location, compCount, compType, norm, (GLuint)a.offset);
#else
				glVertexArrayAttribFormat(p.vao, a.location, compCount, compType, norm, (GLuint)a.offset);
#endif
			}
#if defined(NK_OPENGL_ES)
			glVertexAttribBinding(a.location, a.binding);
#else
			glVertexArrayAttribBinding(p.vao, a.location, a.binding);
#endif
		}
		for (uint32 i = 0; i < d.vertexLayout.bindings.Size(); i++) {
			auto &b = d.vertexLayout.bindings[i];
			if (b.perInstance) {
#if defined(NK_OPENGL_ES)
				glVertexBindingDivisor(b.binding, 1);
#else
				glVertexArrayBindingDivisor(p.vao, b.binding, 1);
#endif
			}
		}
#endif // NKENTSEU_PLATFORM_EMSCRIPTEN
#if defined(NK_OPENGL_ES)
		glBindVertexArray(0);
#endif

		uint64 hid = NextId();
		mPipelines[hid] = p;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
	// =============================================================================
	// WebGL2 : application du vertex layout au bind du buffer (ES 3.0 pur)
	// =============================================================================
	// Pendant Web de glBindVertexBuffer : WebGL2 n'a pas le modele attrib-binding
	// (ES 3.1). On applique donc, pour chaque attribut du binding, le pointeur
	// classique (buffer ARRAY_BUFFER lie + glVertexAttrib(I)Pointer + divisor).
	// Le VAO du pipeline courant est deja lie (GL_BindPipeline) : l'etat est
	// capture dedans, comme sur les autres chemins.
	void NkOpenglWebBindVertexBuffer(NkOpenGLDevice *dev, uint64 pipelineId, uint32 binding, GLuint bufId, GLintptr off,
									 GLsizei stride) {
		auto *pipeline = dev->mPipelines.Find(pipelineId);
		if (!pipeline)
			return;
		const NkVertexLayout &vl = pipeline->vertexLayout;
		bool perInstance = false;
		for (uint32 i = 0; i < vl.bindings.Size(); ++i) {
			if (vl.bindings[i].binding == binding) {
				perInstance = vl.bindings[i].perInstance;
				break;
			}
		}
		// NKTEMP-DIAG : a retirer (instrumentation classes de buffers WebGL2)
		if (NkWebDiagEnabled())
			fprintf(stderr, "[WebDiag] BindVB gl=%u binding=%u\n", bufId, binding);
		glBindBuffer(GL_ARRAY_BUFFER, bufId);
		for (uint32 i = 0; i < vl.attributes.Size(); ++i) {
			const auto &a = vl.attributes[i];
			if (a.binding != binding)
				continue;
			GLint compCount = 3;
			GLenum compType = GL_FLOAT;
			GLboolean norm = GL_FALSE;
			bool isInteger = false;
			switch (a.format) { // meme decodage que CreateGraphicsPipeline
				case NkVertexFormat::NK_GPUFormat_R32_Uint:
					compCount = 1;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Uint:
					compCount = 2;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Uint:
					compCount = 4;
					compType = GL_UNSIGNED_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_R32_Sint:
					compCount = 1;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Sint:
					compCount = 2;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Sint:
					compCount = 4;
					compType = GL_INT;
					isInteger = true;
					break;
				case NkVertexFormat::NK_GPUFormat_R32_Float:
					compCount = 1;
					break;
				case NkVertexFormat::NK_GPUFormat_RG32_Float:
					compCount = 2;
					break;
				case NkVertexFormat::NK_GPUFormat_RGB32_Float:
					compCount = 3;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA32_Float:
					compCount = 4;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA8_Unorm:
				case NkVertexFormat::NK_GPUFormat_R8G8B8A8_Unorm_Packed:
					compCount = 4;
					compType = GL_UNSIGNED_BYTE;
					norm = GL_TRUE;
					break;
				case NkVertexFormat::NK_GPUFormat_RGBA8_Snorm:
					compCount = 4;
					compType = GL_BYTE;
					norm = GL_TRUE;
					break;
				case NkVertexFormat::NK_GPUFormat_A2B10G10R10_Unorm:
					compCount = 4;
					compType = GL_UNSIGNED_INT_2_10_10_10_REV;
					norm = GL_TRUE;
					break;
				default:
					break;
			}
			const void *ptr = (const void *)(size_t)((uint64)off + (uint64)a.offset);
			if (isInteger)
				glVertexAttribIPointer(a.location, compCount, compType, stride, ptr);
			else
				glVertexAttribPointer(a.location, compCount, compType, norm, stride, ptr);
			// divisor par ATTRIBUT en ES 3.0 (le divisor par binding est ES 3.1)
			glVertexAttribDivisor(a.location, perInstance ? 1u : 0u);
			glEnableVertexAttribArray(a.location);
		}
	}
#endif // NKENTSEU_PLATFORM_EMSCRIPTEN

	NkPipelineHandle NkOpenGLDevice::CreateComputePipeline(const NkComputePipelineDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		GLShader *shader = mShaders.Find(d.shader.id);
		if (!shader)
			return {};

		GLPipeline p;
		p.program = shader->program;
		p.compDesc = d;
		p.isCompute = true;

		uint64 hid = NextId();
		mPipelines[hid] = p;
		NkPipelineHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyPipeline(NkPipelineHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLPipeline *pipeline = mPipelines.Find(h.id);
		if (!pipeline)
			return;
		if (pipeline->vao)
			glDeleteVertexArrays(1, &pipeline->vao);
		mPipelines.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Render Passes & Framebuffers
	// =============================================================================
	NkRenderPassHandle NkOpenGLDevice::CreateRenderPass(const NkRenderPassDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mRenderPasses[hid] = d;
		NkRenderPassHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyRenderPass(NkRenderPassHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mRenderPasses.Erase(h.id);
		h.id = 0;
	}

	NkFramebufferHandle NkOpenGLDevice::CreateFramebuffer(const NkFramebufferDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		GLuint fbo = 0;
#if defined(NK_OPENGL_ES)
		glGenFramebuffers(1, &fbo);
		glBindFramebuffer(GL_FRAMEBUFFER, fbo);
#else
		glCreateFramebuffers(1, &fbo);
#endif

		for (uint32 i = 0; i < d.colorAttachments.Size(); i++) {
			GLTexture *texture = mTextures.Find(d.colorAttachments[i].id);
			if (texture) {
#if defined(NK_OPENGL_ES)
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, texture->target, texture->id, 0);
#else
				glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0 + i, texture->id, 0);
#endif
			}
		}
		if (d.depthAttachment.IsValid()) {
			GLTexture *texture = mTextures.Find(d.depthAttachment.id);
			if (texture) {
				const NkTextureDesc &desc = texture->desc;
				GLenum att = NkFormatHasStencil(desc.format) ? GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT;
#if defined(NK_OPENGL_ES)
				glFramebufferTexture2D(GL_FRAMEBUFFER, att, texture->target, texture->id, 0);
#else
				glNamedFramebufferTexture(fbo, att, texture->id, 0);
#endif
			}
		}

		// MRT : configurer les draw buffers pour TOUTES les cibles couleur.
		// Le defaut GL d'un FBO = GL_COLOR_ATTACHMENT0 SEUL -> sans cet appel,
		// les sorties fragment 1..N-1 (G-buffer deferred) etaient JETEES.
		if (d.colorAttachments.Size() > 1) {
			GLenum bufs[8];
			uint32 n = (uint32)d.colorAttachments.Size();
			if (n > 8)
				n = 8;
			for (uint32 i = 0; i < n; i++)
				bufs[i] = GL_COLOR_ATTACHMENT0 + i;
#if defined(NK_OPENGL_ES)
			glDrawBuffers((GLsizei)n, bufs); // FBO deja binde ci-dessus en ES
#else
			glNamedFramebufferDrawBuffers(fbo, (GLsizei)n, bufs);
#endif
		}

		// FBO depth-only (sans color attachment) : il faut explicitement dire que
		// ni le draw ni le read buffer ne sont color, sinon GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER.
		if (d.colorAttachments.Empty() && d.depthAttachment.IsValid()) {
#if defined(NK_OPENGL_ES)
			GLenum none = GL_NONE;
			glDrawBuffers(1, &none);
			glReadBuffer(GL_NONE);
#else
			glNamedFramebufferDrawBuffer(fbo, GL_NONE);
			glNamedFramebufferReadBuffer(fbo, GL_NONE);
#endif
		}

#if defined(NK_OPENGL_ES)
		GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
#else
		GLenum status = glCheckNamedFramebufferStatus(fbo, GL_FRAMEBUFFER);
#endif
		if (status != GL_FRAMEBUFFER_COMPLETE) {
			// Un FBO ne peut se creer que sur le thread qui detient le contexte.
			// Sans contexte courant, TOUS les appels GL sont des no-op silencieux
			// et le status renvoye ne veut rien dire : on le dit explicitement,
			// sinon on cherche un probleme d'attachement qui n'existe pas.
			//
			// Garde de CAPACITE (NK_EGL_AVAILABLE), PAS de dialecte (NK_OPENGL_ES) :
			// cf. la definition du macro en tete de fichier. Cette ligne a bloque le
			// build Web entier le 2026-09-02.
#if defined(NK_EGL_AVAILABLE)
			NK_GL_ERR("Framebuffer incomplete: 0x%X (ctx courant=%p, thread=%lu)\n", (unsigned)status,
					  (void *)eglGetCurrentContext(), (unsigned long)pthread_self());
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// DOUBLURE, pas trou : le Web n'a pas EGL mais expose EXACTEMENT le meme
			// renseignement -- le contexte courant. Le diagnostic garde donc sa valeur
			// la ou il servait le plus. (Meme appel qu'a la l. ~1507 de ce fichier.)
			NK_GL_ERR("Framebuffer incomplete: 0x%X (ctx WebGL courant=%d)\n", (unsigned)status,
					  (int)emscripten_webgl_get_current_context());
#else
				NK_GL_ERR("Framebuffer incomplete: 0x%X\n", (unsigned)status);
#endif
		}

#if !defined(NK_OPENGL_ES)
		// Cf. commentaire de CreateBuffer : diagnostic seul, désactivé sur ES.
		if (d.debugName)
			glObjectLabel(GL_FRAMEBUFFER, fbo, -1, d.debugName);
#endif

		uint64 hid = NextId();
		mFramebuffers[hid] = {fbo, d.width, d.height};
		NkFramebufferHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyFramebuffer(NkFramebufferHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLFBO *fbo = mFramebuffers.Find(h.id);
		if (!fbo)
			return;
		if (fbo->id != 0)
			glDeleteFramebuffers(1, &fbo->id);
		mFramebuffers.Erase(h.id);
		h.id = 0;
	}

	// =============================================================================
	// Descriptor Sets (émulation GL)
	// =============================================================================
	NkDescSetHandle NkOpenGLDevice::CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) {
		threading::NkScopedLockMutex lock(mMutex);
		uint64 hid = NextId();
		mDescLayouts[hid] = {d};
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyDescriptorSetLayout(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mDescLayouts.Erase(h.id);
		h.id = 0;
	}

	NkDescSetHandle NkOpenGLDevice::AllocateDescriptorSet(NkDescSetHandle layoutHandle) {
		threading::NkScopedLockMutex lock(mMutex);
		GLDescSet ds;
		ds.layoutHandle = layoutHandle;
		uint64 hid = NextId();
		mDescSets[hid] = ds;
		NkDescSetHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::FreeDescriptorSet(NkDescSetHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		mDescSets.Erase(h.id);
		h.id = 0;
	}

	void NkOpenGLDevice::UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 n) {
		threading::NkScopedLockMutex lock(mMutex);
		for (uint32 i = 0; i < n; i++) {
			auto &w = writes[i];
			GLDescSet *set = mDescSets.Find(w.set.id);
			if (!set)
				continue;
			if (w.binding >= GLDescSet::kMaxBindings) // garde : jamais hors du tableau
				continue;
			auto &b = set->bindings[w.binding];
			b.type = w.type;
			if (w.buffer.IsValid()) {
				GLBuffer *buffer = mBuffers.Find(w.buffer.id);
				if (buffer) {
					b.bufferId = buffer->id;
					b.bufferOffset = w.bufferOffset;
					b.bufferRange = w.bufferRange;
					b.bufferSize = buffer->size;
				}
			}
			if (w.texture.IsValid()) {
				GLTexture *texture = mTextures.Find(w.texture.id);
				if (texture) {
					b.textureId = texture->id;
					b.textureTarget = texture->target;
				}
			}
			if (w.sampler.IsValid()) {
				GLSampler *sampler = mSamplers.Find(w.sampler.id);
				if (sampler) {
					b.samplerId = sampler->id;
					b.samplerState = *sampler;
				}
			}
		}
	}

	void NkOpenGLDevice::ApplyDescriptors(const GLDescSet &ds) {
		GLDescSetLayout *layoutObj = mDescLayouts.Find(ds.layoutHandle.id);
		if (!layoutObj)
			return;
		const NkDescriptorSetLayoutDesc &layout = layoutObj->desc;
		for (uint32 i = 0; i < layout.bindings.Size(); i++) {
			auto &lb = layout.bindings[i];
			if (lb.binding >= GLDescSet::kMaxBindings) // garde : jamais hors du tableau
				continue;
			auto &b = ds.bindings[lb.binding];
			switch (b.type) {
				case NkDescriptorType::NK_DescriptorType_Uniform_Buffer:
				case NkDescriptorType::NK_DescriptorType_Uniform_Buffer_Dynamic:
					if (b.bufferId) {
						// glBindBufferRange EXIGE offset+size <= taille du buffer : sinon
						// GL_INVALID_VALUE, le binding n'est PAS etabli et, sur les pilotes
						// GLES emules (goldfish/MEmu), l'etat de presentation est corrompu
						// -> ecran noir sans erreur remontee. L'ancien defaut 65536 quand
						// bufferRange==0 depassait quasi toujours la taille reelle de l'UBO.
						uint64 range = b.bufferRange;
						const uint64 avail = (b.bufferSize > b.bufferOffset) ? (b.bufferSize - b.bufferOffset) : 0;
						if (range == 0 || (avail > 0 && range > avail))
							range = avail;
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
						// WebGL2 : les points de binding UBO sont BORNES par
						// GL_MAX_UNIFORM_BUFFER_BINDINGS (24 seulement sur SwiftShader,
						// le minimum spec). Le NkMaterialCollection UBO vit au binding
						// 25 : glBindBufferRange leve alors INVALID_VALUE ("index out
						// of range", constate 200+ fois/run, gl=30 range=1024) SANS
						// etablir le binding. Aucun shader de la scene 3D ne lit ce
						// bloc — on SAUTE le bind hors limite au lieu de spammer la
						// console (un remap complet programme+range serait requis le
						// jour ou un shader Web lira un bloc au-dela de la limite).
						{
							static GLint sMaxUboBindings = 0;
							if (sMaxUboBindings == 0)
								glGetIntegerv(GL_MAX_UNIFORM_BUFFER_BINDINGS, &sMaxUboBindings);
							if (sMaxUboBindings > 0 && (GLint)lb.binding >= sMaxUboBindings)
								break;
						}
#endif
						if (range > 0)
							glBindBufferRange(GL_UNIFORM_BUFFER, lb.binding, b.bufferId, (GLintptr)b.bufferOffset,
											  (GLsizeiptr)range);
						else
							glBindBufferBase(GL_UNIFORM_BUFFER, lb.binding, b.bufferId);
					}
					break;
				case NkDescriptorType::NK_DescriptorType_Storage_Buffer:
				case NkDescriptorType::NK_DescriptorType_Storage_Buffer_Dynamic:
					if (b.bufferId)
						glBindBufferBase(GL_SHADER_STORAGE_BUFFER, lb.binding, b.bufferId);
					break;
				case NkDescriptorType::NK_DescriptorType_Sampled_Texture:
				case NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler:
					if (b.textureId) {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
						// Unite remappee sous MAX_TEXTURE_IMAGE_UNITS=16 — MEME table
						// que le glUniform1i du link (NkWebRemapTexUnit), sinon la
						// texture serait liee sur une unite que le shader ne lit pas.
						glActiveTexture(GL_TEXTURE0 + NkWebRemapTexUnit(lb.binding));
						glBindTexture(b.textureTarget ? b.textureTarget : GL_TEXTURE_2D, b.textureId);
#elif defined(NK_OPENGL_ES)
						glActiveTexture(GL_TEXTURE0 + lb.binding);
						glBindTexture(b.textureTarget ? b.textureTarget : GL_TEXTURE_2D, b.textureId);
#else
							glBindTextureUnit(lb.binding, b.textureId);
#endif
					}
					if (b.samplerId) {
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
						// WebGL2 : les objets sampler sont CORE et fiables (le bug
						// glBindSampler ne concernait que le driver GLES emule de
						// MEmu, cf. repli Android ci-dessous). Ils sont meme
						// INDISPENSABLES ici : ANGLE valide au draw que toute texture
						// depth lue par un sampler2DShadow a COMPARE_MODE actif
						// (INVALID_OPERATION NATIF sinon, sans message console — le
						// draw PBR echouait ainsi en boucle, prog PBR + fbo offscreen,
						// isole au post-callback glad). Le repli glTexParameteri ne
						// peut pas exprimer "compare ON via tShadowAtlas et OFF via
						// tShadowAtlasRaw" sur la MEME texture ; l'objet sampler (etat
						// par UNITE) si. Unite remappee comme le glActiveTexture
						// ci-dessus.
						glBindSampler(NkWebRemapTexUnit(lb.binding), b.samplerId);
#elif defined(NK_OPENGL_ES)
						// PAS de glBindSampler sur OpenGL ES : sur les pilotes GLES emules
						// (MEmu/goldfish), lier un objet sampler corrompt la presentation —
						// le rendu continue sans la moindre erreur GL, eglSwapBuffers renvoie
						// ok=1, mais le compositeur n'affiche plus que du NOIR (cause isolee
						// par bisection de commandes, cf. rapport). On applique donc l'etat
						// du sampler directement sur la texture liee, ce qui est le repli
						// classique GLES2 et donne le meme resultat visuel.
						const GLenum tgt = b.textureTarget ? b.textureTarget : GL_TEXTURE_2D;
						const GLSampler &sst = b.samplerState;
						glTexParameteri(tgt, GL_TEXTURE_MAG_FILTER, sst.magFilter);
						glTexParameteri(tgt, GL_TEXTURE_MIN_FILTER, sst.minFilter);
						glTexParameteri(tgt, GL_TEXTURE_WRAP_S, sst.wrapS);
						glTexParameteri(tgt, GL_TEXTURE_WRAP_T, sst.wrapT);
						glTexParameteri(tgt, GL_TEXTURE_WRAP_R, sst.wrapR);
						glTexParameterf(tgt, GL_TEXTURE_MIN_LOD, sst.minLod);
						glTexParameterf(tgt, GL_TEXTURE_MAX_LOD, sst.maxLod);
						if (sst.maxAnisotropy > 1.f && NkGLHasAnisotropicFilter())
							glTexParameterf(tgt, GL_TEXTURE_MAX_ANISOTROPY, sst.maxAnisotropy);
						glTexParameteri(tgt, GL_TEXTURE_COMPARE_MODE,
										sst.compareEnable ? GL_COMPARE_REF_TO_TEXTURE : GL_NONE);
						if (sst.compareEnable)
							glTexParameteri(tgt, GL_TEXTURE_COMPARE_FUNC, sst.compareFunc);
#else
							glBindSampler(lb.binding, b.samplerId);
#endif
					}
					break;
				case NkDescriptorType::NK_DescriptorType_Storage_Texture:
					if (b.textureId)
						glBindImageTexture(lb.binding, b.textureId, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA32F);
					break;
				default:
					break;
			}
		}
	}

	// =============================================================================
	// Command Buffers
	// =============================================================================
	NkICommandBuffer *NkOpenGLDevice::CreateCommandBuffer(NkCommandBufferType t) {
		return nkentseu::memory::NkGetDefaultAllocator().New<NkOpenGLCommandBuffer>(this, t);
	}

	void NkOpenGLDevice::DestroyCommandBuffer(NkICommandBuffer *&cb) {
		nkentseu::memory::NkGetDefaultAllocator().Delete(cb);
		cb = nullptr;
	}

	// =============================================================================
	// Submit & Sync
	// =============================================================================
	void NkOpenGLDevice::Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) {
		for (uint32 i = 0; i < n; i++) {
			auto *gl = dynamic_cast<NkOpenGLCommandBuffer *>(cbs[i]);
			if (gl)
				gl->Execute(this);
		}
		if (fence.IsValid()) {
			GLFenceObj *fenceObj = mFences.Find(fence.id);
			if (fenceObj) {
				if (fenceObj->sync)
					glDeleteSync(fenceObj->sync);
				fenceObj->sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
				fenceObj->signaled = false;
			}
		}
	}

	void NkOpenGLDevice::SubmitAndPresent(NkICommandBuffer *cb) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		// (25/12/2026) la premiere vraie image : fin du chargement, l'image bleu nuit ne se repose plus (le rejeu qui
		// suit dessine dans le tampon par defaut) ; la boucle sert desormais les evenements a chaque image.
		NkGlFinImageChargement();
#endif
		Submit(&cb, 1, {});
		if (mInit.presentCallback) {
			mInit.presentCallback();
			return;
		}
#if defined(NKENTSEU_PLATFORM_WINDOWS)
		if (mNativeHdc) {
			SwapBuffers(mNativeHdc);
		}
#elif defined(NKENTSEU_WINDOWING_XLIB)
		if (mGlxDisplay && mGlxWindow) {
			glXSwapBuffers(reinterpret_cast<Display *>(mGlxDisplay), static_cast<::Window>(mGlxWindow));
		}
#elif defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
			if (mEglDisplay && mEglSurface) {
				// On controle le retour d'eglSwapBuffers : un swap sur une surface EGL
				// liee a un ANativeWindow recree par l'OS echoue sinon en SILENCE
				// (EGL_BAD_SURFACE / EGL_BAD_NATIVE_WINDOW) et l'ecran reste noir sans
				// qu'aucune erreur GL ne soit levee.
				EGLDisplay dpy = reinterpret_cast<EGLDisplay>(mEglDisplay);
				EGLSurface surf = reinterpret_cast<EGLSurface>(mEglSurface);
				// (25/12/2026) L'ALPHA DU TAMPON ARRIERE REMIS A 1 AVANT LE SWAP : UNE ASSURANCE, PAS UNE CAUSE
				// PROUVEE. La configuration EGL demande 8 bits d'alpha (une couche RGBA : HarmonyOS n'affiche rien
				// sans, voir NKCanvas, NkOpenGLContext::InitEGL). HYPOTHESE : si le compositeur melange la fenetre
				// selon cet alpha et que les passes 3D y laissent moins que 1, la fenetre devient transparente et la
				// page reste NOIRE (Rodolf, son telephone, 25/12 : « s'installe bien mais la page est noire »). MESURE
				// sur l'emulateur (25/12) : alpha deja 255 au centre avant le geste ; l'hypothese n'y est donc pas
				// reproduite. On ecrit quand meme alpha = 1 sur tout le tampon arriere, couleurs intactes (masque
				// d'ecriture), puis l'etat GL est rendu tel quel. Les 8 premieres images disent au journal l'alpha lu
				// au centre, avant et apres. Contre-epreuve sur l'appareil : `setprop debug.nkrhi.mutation alphalibre`
				// saute ce geste.
				{
					bool sauter = false;
#if defined(NKENTSEU_PLATFORM_ANDROID)
					char mutation[PROP_VALUE_MAX] = {0};
					sauter = __system_property_get("debug.nkrhi.mutation", mutation) > 0 &&
							 ::strcmp(mutation, "alphalibre") == 0;
#endif
					GLint fbDessin = 0, fbLecture = 0;
					glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &fbDessin);
					glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &fbLecture);
					glBindFramebuffer(GL_FRAMEBUFFER, 0);
					static int sAlphaLog = 0;
					const bool journal = sAlphaLog < 8;
					EGLint lw = 0, lh = 0;
					GLubyte before[4] = {0, 0, 0, 0};
					if (journal) {
						eglQuerySurface(dpy, surf, EGL_WIDTH, &lw);
						eglQuerySurface(dpy, surf, EGL_HEIGHT, &lh);
						glReadPixels(lw / 2, lh / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, before);
					}
					if (!sauter) {
						GLboolean mask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
						GLfloat fond[4] = {0.f, 0.f, 0.f, 0.f};
						glGetBooleanv(GL_COLOR_WRITEMASK, mask);
						glGetFloatv(GL_COLOR_CLEAR_VALUE, fond);
						const GLboolean ciseaux = glIsEnabled(GL_SCISSOR_TEST);
						if (ciseaux)
							glDisable(GL_SCISSOR_TEST);
						glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_TRUE);
						glClearColor(0.f, 0.f, 0.f, 1.f);
						glClear(GL_COLOR_BUFFER_BIT);
						glColorMask(mask[0], mask[1], mask[2], mask[3]);
						glClearColor(fond[0], fond[1], fond[2], fond[3]);
						if (ciseaux)
							glEnable(GL_SCISSOR_TEST);
					}
					if (journal) {
						GLubyte after[4] = {0, 0, 0, 0};
						glReadPixels(lw / 2, lh / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, after);
						++sAlphaLog;
						logger.Infof("[NkRHI_GL][ES] alpha du tampon arriere au centre (%dx%d) : avant=%u apres=%u "
									 "(rvb %u,%u,%u)%s\n",
									 (int)lw, (int)lh, (unsigned)before[3], (unsigned)after[3], (unsigned)after[0],
									 (unsigned)after[1], (unsigned)after[2], sauter ? " [mutation alphalibre]" : "");
					}
					glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(fbDessin));
					glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(fbLecture));
				}
				EGLBoolean swapOk = eglSwapBuffers(dpy, surf);
				static int sSwapLog = 0;
				if (!swapOk || sSwapLog < 8) {
					sSwapLog++;
					EGLint sw = -1, sh = -1;
					eglQuerySurface(dpy, surf, EGL_WIDTH, &sw);
					eglQuerySurface(dpy, surf, EGL_HEIGHT, &sh);
					logger.Infof("[NkRHI_GL][ES] eglSwapBuffers ok=%d eglErr=0x%X surf=%p natWin=%p surfSize=%dx%d "
								 "curCtx=%p curSurf=%p\n",
								 (int)swapOk, (unsigned)eglGetError(), mEglSurface, mEglNativeWindow, (int)sw, (int)sh,
								 (void *)eglGetCurrentContext(), (void *)eglGetCurrentSurface(EGL_DRAW));
				}
			}
#elif defined(NKENTSEU_PLATFORM_MACOS)
			NkGLApplePresenter(mNsglContexte);
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// Pas de swap explicite sur le Web : le navigateur compose le canvas a la
			// fin du callback requestAnimationFrame. Un glFlush suffit pour pousser
			// les commandes avant le retour au navigateur.
			if (mWebGLContext) {
				glFlush();
			}
#endif
		// (02/12/2026, demande de noyaux-vitesse) LA PERTE DU CONTEXTE, lue apres la presentation : un contexte
		// reinitialise par le pilote (GL_GUILTY / INNOCENT / UNKNOWN_CONTEXT_RESET) devient l'erreur nommee de
		// NkIDevice (GetDeviceError, « peripherique perdu »), la premiere, journalisee une fois. LIMITE : sans contexte
		// robuste (strategie LOSE_CONTEXT_ON_RESET), le pilote peut ne jamais la signaler (GL_NO_ERROR) ; l'appel reste
		// sans danger. Contre-epreuve : NK_RHI_SOUMISSION_MUTATION ; banc : NK_RHI_GL_PERTE_SIMULEE (voir
		// NkOrphanBindings.h).
		if (glad_glGetGraphicsResetStatus && !NkRhiSubmitMutation()) {
			GLenum state = glad_glGetGraphicsResetStatus();
			const char *ou = "glGetGraphicsResetStatus (SubmitAndPresent)";
			static bool sReportLogged = false;
			if (NkRhiReadbackLogging() && !sReportLogged) {
				sReportLogged = true;
				NK_GL_LOG("RETOUR LU : %s\n", ou);
			}
			static bool sSimulated = false;
			if (state == GL_NO_ERROR && NkRhiGlSimulatedLoss() && !sSimulated) {
				sSimulated = true;
				state = GL_UNKNOWN_CONTEXT_RESET;
				ou = "glGetGraphicsResetStatus (SubmitAndPresent) (banc)";
			}
			if (state != GL_NO_ERROR && RecordDeviceError(NkDeviceError::NK_DeviceError_Device_Lost, ou, (int64)state))
				NK_GL_ERR("ERREUR DU PERIPHERIQUE : %s\n", mDeviceErrorText);
		}
	}

#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
	// Re-attache la surface EGL quand l'OS a recree la fenetre native (cf. le
	// contrat dans NkIDevice.h). Pattern eprouve de NKCanvas
	// (NkOpenGLContext::SurfaceRecreated) : release current -> destroy surface ->
	// create sur la nouvelle fenetre (meme config) -> re-make-current. Le contexte
	// GL (et donc TOUTES les ressources : textures, buffers, programmes, VAOs)
	// survit — seul le point de presentation change.
	bool NkOpenGLDevice::RecreateSurface(const NkSurfaceDesc &surf) {
		if (!mIsValid || !mEglDisplay || !mEglContext || !mEglConfig)
			return false;
#if defined(NKENTSEU_PLATFORM_ANDROID)
		void *newWin = reinterpret_cast<void *>(surf.nativeWindow);
#else // HarmonyOS
		void *newWin = reinterpret_cast<void *>(surf.ohNativeWindow);
#endif
		if (!newWin) {
			// Fenetre pas (encore) disponible : app en arriere-plan. On garde
			// l'ancienne surface ; l'appelant retentera au prochain Shown.
			return false;
		}
		// Generation de la surface demandee. HarmonyOS l'incremente a chaque
		// creation ; les autres plateformes laissent 0 et ne changent donc pas
		// de comportement.
#if defined(NKENTSEU_PLATFORM_HARMONYOS)
		const uint32 genDemandee = surf.ohSurfaceGeneration;
#else
		// Le champ n'existe QUE dans la branche HarmonyOS de NkSurfaceDesc :
		// le lire ailleurs ne compile pas. Zero est exactement ce que le
		// commentaire ci-dessus promet pour les autres plateformes, donc le
		// comportement ne change pas.
		//
		// Constate le 7 septembre 2026 en construisant NKRHI pour
		// Android-arm64 : « no member named 'ohSurfaceGeneration' in
		// 'nkentseu::NkSurfaceDesc' ». C'etait la seule erreur bloquant toute
		// la pile 3D sur Android.
		const uint32 genDemandee = 0u;
#endif
		if (newWin == mEglNativeWindow && mEglSurface && genDemandee == mEglSurfaceGeneration) {
			return true; // meme fenetre ET meme surface -> rien a faire
		}
		logger.Infof("[NkRHI_GL][ES] RecreateSurface : ANativeWindow %p -> %p\n", mEglNativeWindow, newWin);

		EGLDisplay dpy = reinterpret_cast<EGLDisplay>(mEglDisplay);
		// 1. Liberer le current (eglDestroySurface est interdit sur une surface
		//    encore courante).
		eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
		// 2. Detruire l'ancienne surface (pointait sur la fenetre morte).
		if (mEglSurface) {
			eglDestroySurface(dpy, reinterpret_cast<EGLSurface>(mEglSurface));
			mEglSurface = nullptr;
		}
		// 3. Creer la nouvelle surface sur la fenetre courante (meme retry que
		//    l'init : le splash/system peut tenir la connexion quelques ms).
		EGLSurface newSurf = EGL_NO_SURFACE;
		for (int attempt = 0; attempt < 10; ++attempt) {
			newSurf = eglCreateWindowSurface(dpy, reinterpret_cast<EGLConfig>(mEglConfig),
											 reinterpret_cast<EGLNativeWindowType>(newWin), nullptr);
			if (newSurf != EGL_NO_SURFACE)
				break;
			NK_GL_LOG("RecreateSurface : eglCreateWindowSurface essai %d/10 echoue (0x%x)\n", attempt + 1,
					  (int)eglGetError());
			usleep(50000);
		}
		if (newSurf == EGL_NO_SURFACE) {
			NK_GL_ERR("RecreateSurface : eglCreateWindowSurface failed\n");
			return false;
		}
		// 4. Re-lier le contexte existant sur la nouvelle surface.
		if (!eglMakeCurrent(dpy, newSurf, newSurf, reinterpret_cast<EGLContext>(mEglContext))) {
			NK_GL_ERR("RecreateSurface : eglMakeCurrent failed (0x%x)\n", (int)eglGetError());
			eglDestroySurface(dpy, newSurf);
			return false;
		}
		mEglSurface = newSurf;
		mEglNativeWindow = newWin;
		mEglSurfaceGeneration = genDemandee;
		// Taille de la nouvelle surface -> swapchain virtuelle.
		EGLint sw = 0, sh = 0;
		eglQuerySurface(dpy, newSurf, EGL_WIDTH, &sw);
		eglQuerySurface(dpy, newSurf, EGL_HEIGHT, &sh);
		if (sw > 0 && sh > 0 && ((uint32)sw != mWidth || (uint32)sh != mHeight))
			OnResize((uint32)sw, (uint32)sh);
		logger.Infof("[NkRHI_GL][ES] RecreateSurface OK (%dx%d)\n", (int)sw, (int)sh);
		return true;
	}
#endif

	NkFenceHandle NkOpenGLDevice::CreateFence(bool signaled) {
		threading::NkScopedLockMutex lock(mMutex);
		GLFenceObj f;
		f.signaled = signaled;
		if (signaled)
			f.sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
		uint64 hid = NextId();
		mFences[hid] = f;
		NkFenceHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyFence(NkFenceHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLFenceObj *fenceObj = mFences.Find(h.id);
		if (!fenceObj)
			return;
		if (fenceObj->sync)
			glDeleteSync(fenceObj->sync);
		mFences.Erase(h.id);
		h.id = 0;
	}

	bool NkOpenGLDevice::WaitFence(NkFenceHandle f, uint64 timeoutNs) {
		GLFenceObj *fenceObj = mFences.Find(f.id);
		if (!fenceObj)
			return false;
		if (!fenceObj->sync)
			return true;
		GLenum r = glClientWaitSync(fenceObj->sync, GL_SYNC_FLUSH_COMMANDS_BIT, (GLuint64)timeoutNs);
		if (r == GL_ALREADY_SIGNALED || r == GL_CONDITION_SATISFIED) {
			fenceObj->signaled = true;
			return true;
		}
		return false;
	}

	bool NkOpenGLDevice::IsFenceSignaled(NkFenceHandle f) {
		GLFenceObj *fenceObj = mFences.Find(f.id);
		if (!fenceObj)
			return false;
		if (!fenceObj->sync)
			return fenceObj->signaled;
		GLint v = 0;
		GLsizei l = 0;
		glGetSynciv(fenceObj->sync, GL_SYNC_STATUS, sizeof(v), &l, &v);
		return v == GL_SIGNALED;
	}

	void NkOpenGLDevice::ResetFence(NkFenceHandle f) {
		GLFenceObj *fenceObj = mFences.Find(f.id);
		if (!fenceObj)
			return;
		if (fenceObj->sync) {
			glDeleteSync(fenceObj->sync);
			fenceObj->sync = nullptr;
		}
		fenceObj->signaled = false;
	}

	void NkOpenGLDevice::WaitIdle() {
		glFinish();
	}

	// =============================================================================
	// Frame
	// =============================================================================
	bool NkOpenGLDevice::BeginFrame(NkFrameContext &frame) {
		frame.frameIndex = mFrameIndex;
		frame.frameNumber = mFrameNumber;
		// Réglage GLOBAL d'espace colorimétrique (cf. NkContextDesc::srgbSwapchain) :
		// GL_FRAMEBUFFER_SRGB encode gamma à l'écriture du framebuffer par défaut. On le
		// pose chaque frame (idempotent, contexte courant garanti) pour rester cohérent
		// avec VK/DX : false = UNORM (affichage direct), true = sRGB (encode auto).
		// Garde de CAPACITE (2026-09-04) : sans interrupteur (ES/WebGL2), ne pas poser
		// la question -- glDisable(0x8DB9) levait GL_INVALID_ENUM a chaque image sur Web.
		if (mHasFramebufferSrgbControl) {
			if (NkSwapchainFormatIsSrgb(mInit.context.swapchainFormat))
				glEnable(GL_FRAMEBUFFER_SRGB);
			else
				glDisable(GL_FRAMEBUFFER_SRGB);
		}
		return true;
	}

	void NkOpenGLDevice::EndFrame(NkFrameContext &) {
		mFrameIndex = (mFrameIndex + 1) % MAX_FRAMES;
		++mFrameNumber;
	}

	void NkOpenGLDevice::OnResize(uint32 w, uint32 h) {
		if (w == 0 || h == 0)
			return;
		mWidth = w;
		mHeight = h;
		// Mettre à jour le FBO swapchain virtuel
		GLFBO *fbo = mFramebuffers.Find(mSwapchainFB.id);
		if (fbo) {
			fbo->w = w;
			fbo->h = h;
		}
#if defined(NKENTSEU_PLATFORM_MACOS)
		// NSOpenGL ne suit pas seul la taille de sa vue : [contexte update].
		NkGLAppleUpdate(mNsglContexte);
#endif
		if (mInit.resizeCallback) {
			mInit.resizeCallback(w, h);
		}
	}

	// =============================================================================
	// Conversions GL
	// =============================================================================
	GLenum NkOpenGLDevice::ToGLInternalFormat(NkGPUFormat f) {
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R8_Unorm:
				return GL_R8;
			case NkGPUFormat::NK_GPUFormat_RG8_Unorm:
				return GL_RG8;
			case NkGPUFormat::NK_GPUFormat_RGBA8_Unorm:
				return GL_RGBA8;
			case NkGPUFormat::NK_GPUFormat_RGBA8_SRGB:
				return GL_SRGB8_ALPHA8;
			case NkGPUFormat::NK_GPUFormat_BGRA8_Unorm:
				return GL_RGBA8; // swizzle manuel
			case NkGPUFormat::NK_GPUFormat_BGRA8_SRGB:
				return GL_SRGB8_ALPHA8;
			case NkGPUFormat::NK_GPUFormat_R16_Float:
				return GL_R16F;
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
				return GL_RG16F;
			case NkGPUFormat::NK_GPUFormat_RGBA16_Float:
				return GL_RGBA16F;
			case NkGPUFormat::NK_GPUFormat_R32_Float:
				return GL_R32F;
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
				return GL_RG32F;
			case NkGPUFormat::NK_GPUFormat_RGB32_Float:
				return GL_RGB32F;
			case NkGPUFormat::NK_GPUFormat_RGBA32_Float:
				return GL_RGBA32F;
			case NkGPUFormat::NK_GPUFormat_R32_Uint:
				return GL_R32UI;
			case NkGPUFormat::NK_GPUFormat_R16_Uint:
				return GL_R16UI;
			case NkGPUFormat::NK_GPUFormat_RGBA16_Uint:
				return GL_RGBA16UI;
			case NkGPUFormat::NK_GPUFormat_D16_Unorm:
				return GL_DEPTH_COMPONENT16;
			case NkGPUFormat::NK_GPUFormat_D32_Float:
				return GL_DEPTH_COMPONENT32F;
			case NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint:
				return GL_DEPTH24_STENCIL8;
			case NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint:
				return GL_DEPTH32F_STENCIL8;
			// ⚠️ LES VARIANTES sRGB MANQUAIENT, ET C'EST CE QUI A COUTE 25 ERREURS
			// GL_INVALID_ENUM sur la machine de Rodolf le 2026-09-05. Sans elles,
			// `NK_GPUFormat_BC1_RGB_SRGB` tombait dans le `default` -> `GL_RGBA8` : la
			// texture etait ALLOUEE non compressee, puis on lui envoyait un
			// sous-bloc compresse. Le pilote refusait, 25 fois (12 + 13 mips des
			// deux cartes couleur), et l'image restait noire.
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm:
				return GL_COMPRESSED_RGB_S3TC_DXT1_EXT;
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB:
				return GL_COMPRESSED_SRGB_S3TC_DXT1_EXT;
			case NkGPUFormat::NK_GPUFormat_BC3_Unorm:
				return GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
			case NkGPUFormat::NK_GPUFormat_BC3_SRGB:
				return GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT;
			case NkGPUFormat::NK_GPUFormat_BC5_Unorm:
				return GL_COMPRESSED_RG_RGTC2;
			case NkGPUFormat::NK_GPUFormat_BC5_Snorm:
				return GL_COMPRESSED_SIGNED_RG_RGTC2;
			case NkGPUFormat::NK_GPUFormat_BC7_Unorm:
				return GL_COMPRESSED_RGBA_BPTC_UNORM;
			case NkGPUFormat::NK_GPUFormat_BC7_SRGB:
				return GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM;
			case NkGPUFormat::NK_GPUFormat_R11G11B10_Float:
				return GL_R11F_G11F_B10F;
			default:
				// 🔴 LA GARDE. Le defaut `GL_RGBA8` est raisonnable pour un format
				// lineaire inconnu — il l'est CATASTROPHIQUEMENT pour un format par
				// blocs : la texture s'alloue non compressee et chaque
				// televersement compresse rend GL_INVALID_ENUM, en silence a
				// l'ecran. C'est ce qui est arrive le 2026-09-05. Le prochain
				// format bloc ajoute a `NkGPUFormat` sans sa ligne ici sera DIT,
				// pas subi 25 fois.
				if (NkFormatIsBlockCompressed(f)) {
					NK_GL_ERR("format par blocs sans equivalent OpenGL (enum %d) : la texture ne peut pas etre "
							  "allouee compressee\n",
							  (int)f);
					return 0; // 0 n'est pas un format valide : l'appelant DOIT refuser
				}
				return GL_RGBA8;
		}
	}

	GLenum NkOpenGLDevice::ToGLBaseFormat(NkGPUFormat f) {
		if (NkFormatIsDepth(f))
			return NkFormatHasStencil(f) ? GL_DEPTH_STENCIL : GL_DEPTH_COMPONENT;
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R8_Unorm:
			case NkGPUFormat::NK_GPUFormat_R16_Float:
			case NkGPUFormat::NK_GPUFormat_R32_Float:
			case NkGPUFormat::NK_GPUFormat_R32_Uint:
				return GL_RED;
			case NkGPUFormat::NK_GPUFormat_RG8_Unorm:
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
				return GL_RG;
			case NkGPUFormat::NK_GPUFormat_RGB32_Float:
				return GL_RGB;
			default:
				return GL_RGBA;
		}
	}

	GLenum NkOpenGLDevice::ToGLType(NkGPUFormat f) {
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R16_Float:
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
			case NkGPUFormat::NK_GPUFormat_RGBA16_Float:
				return GL_HALF_FLOAT;
			case NkGPUFormat::NK_GPUFormat_R32_Float:
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
			case NkGPUFormat::NK_GPUFormat_RGB32_Float:
			case NkGPUFormat::NK_GPUFormat_RGBA32_Float:
			case NkGPUFormat::NK_GPUFormat_D32_Float:
				return GL_FLOAT;
			case NkGPUFormat::NK_GPUFormat_R32_Uint:
			case NkGPUFormat::NK_GPUFormat_RGBA16_Uint:
				return GL_UNSIGNED_INT;
			case NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint:
				return GL_UNSIGNED_INT_24_8;
			case NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint:
				return GL_FLOAT_32_UNSIGNED_INT_24_8_REV;
			default:
				return GL_UNSIGNED_BYTE;
		}
	}

	GLenum NkOpenGLDevice::ToGLTextureTarget(NkTextureType t, NkSampleCount s) {
		bool msaa = s > NkSampleCount::NK_SampleCount_S1;
		switch (t) {
			case NkTextureType::NK_TextureType_Tex_1D:
				return GL_TEXTURE_1D;
			case NkTextureType::NK_TextureType_Tex_2D:
				return msaa ? GL_TEXTURE_2D_MULTISAMPLE : GL_TEXTURE_2D;
			case NkTextureType::NK_TextureType_Tex_3D:
				return GL_TEXTURE_3D;
			case NkTextureType::NK_TextureType_Cube:
				return GL_TEXTURE_CUBE_MAP;
			case NkTextureType::NK_TextureType_Tex_2D_Array:
				return GL_TEXTURE_2D_ARRAY;
			case NkTextureType::NK_TextureType_Cube_Array:
				return GL_TEXTURE_CUBE_MAP_ARRAY;
			default:
				return GL_TEXTURE_2D;
		}
	}

	GLenum NkOpenGLDevice::ToGLFilter(NkFilter f, NkMipFilter mf) {
		if (mf == NkMipFilter::NK_MipFilter_None)
			return f == NkFilter::NK_Filter_Nearest ? GL_NEAREST : GL_LINEAR;
		if (mf == NkMipFilter::NK_MipFilter_Nearest)
			return f == NkFilter::NK_Filter_Nearest ? GL_NEAREST_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_NEAREST;
		return f == NkFilter::NK_Filter_Nearest ? GL_NEAREST_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_LINEAR;
	}

	GLenum NkOpenGLDevice::ToGLWrap(NkAddressMode a) {
		switch (a) {
			case NkAddressMode::NK_AddressMode_Repeat:
				return GL_REPEAT;
			case NkAddressMode::NK_AddressMode_Mirrored_Repeat:
				return GL_MIRRORED_REPEAT;
			case NkAddressMode::NK_AddressMode_Clamp_To_Edge:
				return GL_CLAMP_TO_EDGE;
			case NkAddressMode::NK_AddressMode_Clamp_To_Border:
#if defined(NK_OPENGL_ES)
				// GL_CLAMP_TO_BORDER (0x812D) est DESKTOP-ONLY : OpenGL ES 3.x et WebGL2
				// ne connaissent que REPEAT / MIRRORED_REPEAT / CLAMP_TO_EDGE (le border
				// clamp n'y existe que via EXT_texture_border_clamp). Le passer a
				// glSamplerParameteri/glTexParameteri leve GL_INVALID_ENUM
				// ("samplerParameter: invalid parameter") et laisse le sampler
				// partiellement configure. CLAMP_TO_EDGE est le repli standard.
				return GL_CLAMP_TO_EDGE;
#else
				return GL_CLAMP_TO_BORDER;
#endif
			default:
				return GL_REPEAT;
		}
	}

	GLenum NkOpenGLDevice::ToGLCompareOp(NkCompareOp op) {
		switch (op) {
			case NkCompareOp::NK_CompareOp_Never:
				return GL_NEVER;
			case NkCompareOp::NK_CompareOp_Less:
				return GL_LESS;
			case NkCompareOp::NK_CompareOp_Equal:
				return GL_EQUAL;
			case NkCompareOp::NK_CompareOp_Less_Equal:
				return GL_LEQUAL;
			case NkCompareOp::NK_CompareOp_Greater:
				return GL_GREATER;
			case NkCompareOp::NK_CompareOp_Not_Equal:
				return GL_NOTEQUAL;
			case NkCompareOp::NK_CompareOp_Greater_Equal:
				return GL_GEQUAL;
			case NkCompareOp::NK_CompareOp_Always:
				return GL_ALWAYS;
			default:
				return GL_LEQUAL;
		}
	}

	GLenum NkOpenGLDevice::ToGLBlendFactor(NkBlendFactor f) {
		switch (f) {
			case NkBlendFactor::NK_BlendFactor_Zero:
				return GL_ZERO;
			case NkBlendFactor::NK_BlendFactor_One:
				return GL_ONE;
			case NkBlendFactor::NK_BlendFactor_Src_Color:
				return GL_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Color:
				return GL_ONE_MINUS_SRC_COLOR;
			case NkBlendFactor::NK_BlendFactor_Dst_Color:
				return GL_DST_COLOR;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Color:
				return GL_ONE_MINUS_DST_COLOR;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha:
				return GL_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha:
				return GL_ONE_MINUS_SRC_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Dst_Alpha:
				return GL_DST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Alpha:
				return GL_ONE_MINUS_DST_ALPHA;
			case NkBlendFactor::NK_BlendFactor_Constant_Color:
				return GL_CONSTANT_COLOR;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Constant_Color:
				return GL_ONE_MINUS_CONSTANT_COLOR;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha_Saturate:
				return GL_SRC_ALPHA_SATURATE;
			default:
				return GL_ONE;
		}
	}

	GLenum NkOpenGLDevice::ToGLBlendOp(NkBlendOp op) {
		switch (op) {
			case NkBlendOp::NK_BlendOp_Add:
				return GL_FUNC_ADD;
			case NkBlendOp::NK_BlendOp_Sub:
				return GL_FUNC_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Rev_Sub:
				return GL_FUNC_REVERSE_SUBTRACT;
			case NkBlendOp::NK_BlendOp_Min:
				return GL_MIN;
			case NkBlendOp::NK_BlendOp_Max:
				return GL_MAX;
			default:
				return GL_FUNC_ADD;
		}
	}

	GLenum NkOpenGLDevice::ToGLPrimitive(NkPrimitiveTopology t) {
		switch (t) {
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List:
				return GL_TRIANGLES;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Strip:
				return GL_TRIANGLE_STRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Fan:
				return GL_TRIANGLE_FAN;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_List:
				return GL_LINES;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip:
				return GL_LINE_STRIP;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Point_List:
				return GL_POINTS;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Patch_List:
				return GL_PATCHES;
			default:
				return GL_TRIANGLES;
		}
	}

	GLenum NkOpenGLDevice::ToGLShaderStage(NkShaderStage s) {
		switch (s) {
			case NkShaderStage::NK_SLStage_Vertex:
				return GL_VERTEX_SHADER;
			case NkShaderStage::NK_SLStage_Fragment:
				return GL_FRAGMENT_SHADER;
			case NkShaderStage::NK_SLStage_Geometry:
				return GL_GEOMETRY_SHADER;
			case NkShaderStage::NK_SLStage_Tess_Ctrl:
				return GL_TESS_CONTROL_SHADER;
			case NkShaderStage::NK_SLStage_Tess_Eval:
				return GL_TESS_EVALUATION_SHADER;
			case NkShaderStage::NK_SLStage_Compute:
				return GL_COMPUTE_SHADER;
			default:
				return GL_VERTEX_SHADER;
		}
	}

	GLenum NkOpenGLDevice::ToGLBufferUsage(NkResourceUsage u, NkBindFlags) {
		switch (u) {
			case NkResourceUsage::NK_ResourceUsage_Upload:
				return GL_DYNAMIC_DRAW;
			case NkResourceUsage::NK_ResourceUsage_Readback:
				return GL_DYNAMIC_READ;
			case NkResourceUsage::NK_ResourceUsage_Immutable:
				return GL_STATIC_DRAW;
			default:
				return GL_DYNAMIC_COPY;
		}
	}

} // namespace nkentseu