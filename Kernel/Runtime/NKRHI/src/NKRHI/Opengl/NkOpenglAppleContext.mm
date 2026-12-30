// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkOpenglAppleContext.mm — CONTEXTE NSOPENGL 4.1 CORE POUR LE DEVICE GL
// (voir NkOpenglAppleContext.h). Compile sous ARC (nkobjcarc, NKRHI.jenga).
//
// REPLI : la VM macOS de GitHub n'a pas de GPU accelere pour OpenGL ; la
// demande « acceleree » y est refusee. On redescend alors vers le rendu
// logiciel d'Apple, toujours en 4.1 core (meme principe que NKCanvas). Le 3.2
// core n'est PAS essaye : le device exige 4.1 (separate_shader_objects,
// viewport_array, glClearDepthf...).
// =============================================================================
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

#define GL_SILENCE_DEPRECATION 1
#include "NkOpenglAppleContext.h"
#include "NKLogger/NkLog.h"
#import <AppKit/AppKit.h>
#import <OpenGL/OpenGL.h>

namespace nkentseu {

	bool NkGLAppleCreateContext(void *view, bool vsync, void *&context, void *&formatPixel) {
		context = nullptr;
		formatPixel = nullptr;

		struct Attempt {
				bool accelere;
				const char *name;
		};

		const Attempt essais[] = {
			{true, "4.1 core accelere"},
			{false, "4.1 core sans acceleration exigee (rendu logiciel d'Apple possible)"},
		};
		NSOpenGLPixelFormat *pf = nil;
		for (const Attempt &e : essais) {
			NSOpenGLPixelFormatAttribute a[20];
			int n = 0;
			a[n++] = NSOpenGLPFAOpenGLProfile;
			a[n++] = NSOpenGLProfileVersion4_1Core;
			if (e.accelere)
				a[n++] = NSOpenGLPFAAccelerated;
			a[n++] = NSOpenGLPFADoubleBuffer;
			a[n++] = NSOpenGLPFAColorSize;
			a[n++] = 24;
			a[n++] = NSOpenGLPFAAlphaSize;
			a[n++] = 8;
			a[n++] = NSOpenGLPFADepthSize;
			a[n++] = 24;
			a[n++] = NSOpenGLPFAStencilSize;
			a[n++] = 8;
			a[n++] = 0;
			pf = [[NSOpenGLPixelFormat alloc] initWithAttributes:a];
			if (pf) {
				logger_src.Infof("[NkRHI_GL][NSGL] format de pixel : %s\n", e.name);
				break;
			}
		}
		if (!pf) {
			logger_src.Errorf("[NkRHI_GL][NSGL] aucun format de pixel OpenGL 4.1 core accorde\n");
			return false;
		}

		NSOpenGLContext *ctx = [[NSOpenGLContext alloc] initWithFormat:pf shareContext:nil];
		if (!ctx) {
			logger_src.Errorf("[NkRHI_GL][NSGL] NSOpenGLContext refuse\n");
			return false;
		}

		NSView *v = (__bridge NSView *)view;
		if (v) {
			// ⚠️ RETINA : sans ce drapeau le tampon est en POINTS alors que la
			//    fenetre donne des PIXELS (cf. NkOpenGLContextMacOS.mm de NKCanvas).
			// (21/12/2026) GL_SILENCE_DEPRECATION ne couvre que les appels OpenGL : ces deux
			// appels d'AppKit (depreces depuis macOS 10.14, toujours servis) donnaient les 2 avertissements de
			// la construction du kit R3D pour Mac. L'OpenGL est ici le repli VOULU apres Metal : on les tait
			// ici seulement.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
			v.wantsBestResolutionOpenGLSurface = YES;
			[ctx setView:v];
#pragma clang diagnostic pop
		} else {
			logger_src.Infof("[NkRHI_GL][NSGL] aucune vue : contexte sans surface (rendu hors ecran)\n");
		}
		[ctx makeCurrentContext];

		GLint intervalle = vsync ? 1 : 0;
		[ctx setValues:&intervalle forParameter:NSOpenGLContextParameterSwapInterval];

		context = (void *)CFBridgingRetain(ctx);
		formatPixel = (void *)CFBridgingRetain(pf);
		return true;
	}

	void NkGLApplePresenter(void *context) {
		if (context)
			[(__bridge NSOpenGLContext *)context flushBuffer];
	}

	void NkGLAppleUpdate(void *context) {
		if (context)
			[(__bridge NSOpenGLContext *)context update];
	}

	void NkGLAppleDestroy(void *&context, void *&formatPixel) {
		if (context) {
			NSOpenGLContext *ctx = (__bridge_transfer NSOpenGLContext *)context;
			[NSOpenGLContext clearCurrentContext];
			[ctx clearDrawable];
			context = nullptr;
		}
		if (formatPixel) {
			CFBridgingRelease(formatPixel);
			formatPixel = nullptr;
		}
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS
