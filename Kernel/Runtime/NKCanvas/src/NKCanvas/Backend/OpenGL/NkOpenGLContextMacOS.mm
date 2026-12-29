// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkOpenGLContext_macOS.mm â€” ImplÃ©mentation macOS (Objective-C++)
// Compiler avec : -x objective-c++
// CMake : set_source_files_properties(NkOpenGLContext_macOS.mm
//             PROPERTIES COMPILE_FLAGS "-x objective-c++")
// =============================================================================
#include "NKPlatform/NkPlatformDetect.h"
#include "NKLogger/NkLog.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

#include "NkOpenGLContext.h"
// ⑪ `NKContext` n'existe plus : ce fichier est dans NKCanvas depuis le renommage, et
//    `NkSurfaceDesc.h` avec lui (mesure du 05/09 : aucun module `NKContext` dans l'arbre,
//    un seul `NkSurfaceDesc.h`, ici). L'erreur ne se voyait qu'a la compilation macOS.
#include "NKCanvas/Core/NkSurfaceDesc.h"
#include "NKContainers/NKContainers.h"
#import <AppKit/AppKit.h>
#import <OpenGL/OpenGL.h>

// (18/12/2026) NSOpenGL* est declare obsolete depuis macOS 10.14. Le dorsal OpenGL du Mac est VOULU (option
// --backend=opengl, Metal reste le defaut) et l'API fonctionne : on ne la remplace pas, on dit ici qu'on la connait. Le
// jour ou le dorsal OpenGL quitte le Mac, ce bloc part avec lui. (18/12/2026) CE QUE LA CI A PROUVE : 30 des 40
// avertissements -Wdeprecated-declarations du run 50305139958 etaient dans ce fichier (NSOpenGLPixelFormat,
// NSOpenGLPFA*, NSOpenGLContext) et cette pragma les tait (run 50311404068 : 40 -> 10 sur arm, 41 -> 11 sur Intel). Les
// 10 autres n'etaient PAS ici, contrairement a ce que ce commentaire supposait (« tous dans ce fichier ») : ils sont
// dans NkOpenGLContext.cpp (glGetString, glReadPixels...), tus la-bas par GL_SILENCE_DEPRECATION. La pragma ne vaut que
// pour ce fichier.
#pragma clang diagnostic ignored "-Wdeprecated-declarations"

#define NK_GL_LOG(...) logger.Infof("[NkOpenGL/NSGL] " __VA_ARGS__)
#define NK_GL_ERR(...) logger.Errorf("[NkOpenGL/NSGL] " __VA_ARGS__)

namespace nkentseu {

	bool NkOpenGLContext::InitNSGL(const NkSurfaceDesc &surf, const NkOpenGLDesc &gl) {
		// surf.view est deja un NSView* en .mm (NkSurface.h) : pas de __bridge,
		// refuse sous ARC entre deux types Objective-C.
		NSView *view = surf.view;
		if (!view) {
			NK_GL_ERR("NSView is null\n");
			return false;
		}

		// Construire les attributs pixel format depuis NkOpenGLDesc.
		//
		// REPLI (2026-09-24) : la demande complete (acceleration materielle +
		// MSAA) echouait sur une machine sans GPU accelere (VM macOS de GitHub :
		// « NSOpenGLPixelFormat creation failed ») et NKCode ne s'ouvrait pas.
		// On descend : complet -> sans MSAA -> sans exiger l'acceleration (rendu
		// logiciel d'Apple) -> profil 3.2 Core. Meme principe que le repli GLX
		// de NkOpenGLContext.cpp : ce qui ne peut pas se faire a une doublure,
		// jamais un trou.
		auto construire = [&](bool accel, bool msaa, bool profil41, NkVector<NSOpenGLPixelFormatAttribute> &attribs) {
			attribs.Clear();
			if (gl.profile == NkGLProfile::NK_GLProfile_Core) {
				attribs.PushBack(NSOpenGLPFAOpenGLProfile);
				attribs.PushBack(profil41 ? NSOpenGLProfileVersion4_1Core : NSOpenGLProfileVersion3_2Core);
			}
			if (accel)
				attribs.PushBack(NSOpenGLPFAAccelerated);
			attribs.PushBack(NSOpenGLPFADoubleBuffer); // doubleBuffer toujours sur macOS
			attribs.PushBack(NSOpenGLPFAColorSize);
			attribs.PushBack(gl.colorBits >= 32 ? 32 : 24);
			if (gl.alphaBits > 0) {
				attribs.PushBack(NSOpenGLPFAAlphaSize);
				attribs.PushBack(gl.alphaBits);
			}
			if (gl.depthBits > 0) {
				attribs.PushBack(NSOpenGLPFADepthSize);
				attribs.PushBack(gl.depthBits);
			}
			if (gl.stencilBits > 0) {
				attribs.PushBack(NSOpenGLPFAStencilSize);
				attribs.PushBack(gl.stencilBits);
			}
			if (msaa && gl.msaaSamples > 1) {
				attribs.PushBack(NSOpenGLPFAMultisample);
				attribs.PushBack(NSOpenGLPFASampleBuffers);
				attribs.PushBack(1);
				attribs.PushBack(NSOpenGLPFASamples);
				attribs.PushBack(gl.msaaSamples);
			}
			attribs.PushBack(0);
		};

		const bool veut41 = gl.majorVersion >= 4;

		struct Attempt {
				bool accel, msaa, profil41;
				const char *name;
		};

		const Attempt essais[] = {
			{true, true, veut41, "demande complete"},
			{true, false, veut41, "sans MSAA"},
			{false, false, veut41, "sans acceleration exigee"},
			{false, false, false, "profil 3.2 Core, sans acceleration exigee"},
		};
		NkVector<NSOpenGLPixelFormatAttribute> attribs;
		NSOpenGLPixelFormat *pf = nil;
		for (const Attempt &e : essais) {
			construire(e.accel, e.msaa, e.profil41, attribs);
			pf = [[NSOpenGLPixelFormat alloc] initWithAttributes:attribs.Data()];
			if (pf) {
				if (&e != &essais[0])
					NK_GL_LOG("pixel format obtenu en repli : %s\n", e.name);
				break;
			}
		}
		if (!pf) {
			NK_GL_ERR("NSOpenGLPixelFormat creation failed (tous les replis refuses)\n");
			return false;
		}

		// Partage de ressources avec contexte parent
		NSOpenGLContext *shareNSCtx = nil;
		if (mSharedParent && mSharedParent->mData.context)
			shareNSCtx = (__bridge NSOpenGLContext *)mSharedParent->mData.context;

		NSOpenGLContext *ctx = [[NSOpenGLContext alloc] initWithFormat:pf shareContext:shareNSCtx];
		if (!ctx) {
			NK_GL_ERR("NSOpenGLContext creation failed\n");
			return false;
		}

		// ⚠️ RETINA : sans ce drapeau, le tampon d'image d'une NSView est en
		//    POINTS, alors que NkWindow::GetSize() rend des PIXELS (points x
		//    backingScaleFactor, NkCocoaWindow.mm). Sur l'ecran d'un MacBook
		//    (facteur 2), un glViewport a la taille de la fenetre couvrait donc
		//    quatre fois le tampon : seul un quart de l'image restait visible.
		//    Le runner de CI est en facteur 1 et ne pouvait pas le montrer.
		view.wantsBestResolutionOpenGLSurface = YES;
		[ctx setView:view];
		[ctx makeCurrentContext];

		// VSync via CGLSetParameter
		GLint swapInterval = (gl.swapInterval == NkGLSwapInterval::NK_GLSwapInterval_Immediate) ? 0 : 1;
		[ctx setValues:&swapInterval forParameter:NSOpenGLContextParameterSwapInterval];

		// Stocker dans mData
		mData.context = (void *)CFBridgingRetain(ctx);
		mData.pixelFormat = (void *)CFBridgingRetain(pf);
		mData.view = (void *)CFBridgingRetain(view);

		NK_GL_LOG("NSGL OK (OpenGL %d.%d)\n", gl.majorVersion, gl.minorVersion);
		return true;
	}

	void NkOpenGLContext::ShutdownNSGL() {
		if (mData.context) {
			NSOpenGLContext *ctx = (__bridge_transfer NSOpenGLContext *)mData.context;
			[NSOpenGLContext clearCurrentContext];
			[ctx clearDrawable];
			mData.context = nullptr;
		}
		if (mData.pixelFormat) {
			CFBridgingRelease(mData.pixelFormat);
			mData.pixelFormat = nullptr;
		}
		if (mData.view) {
			CFBridgingRelease(mData.view);
			mData.view = nullptr;
		}
	}

	// (14/12/2026, nkcode-mac) LE CONTEXTE SUIT LA VUE QUAND ELLE CHANGE DE TAILLE. AppKit le dit : un NSOpenGLContext
	// attache a une NSView doit recevoir `update` a chaque changement de taille ou de position de la vue (NSOpenGLView
	// le fait seule ; une NSView ordinaire, jamais). Il n'etait appele nulle part : apres un redimensionnement, un
	// zoom, le plein ecran ou un passage Retina <-> ecran externe, le tampon gardait sa taille de creation, et l'image
	// sortait etiree ou rognee. Invisible tant que la fenetre ne pouvait pas changer de taille (Borderless fixe).
	// Appele par NkOpenGLContext::OnResize ; `update` appartient au fil principal (celui des vues).
	void NkNsglMettreAJour(void *contexte); // le prototype (-Wmissing-prototypes) : l'appelant le redeclare chez lui

	void NkNsglMettreAJour(void *contexte) {
		if (!contexte)
			return;
		NSOpenGLContext *ctx = (__bridge NSOpenGLContext *)contexte;
		if ([NSThread isMainThread]) {
			[ctx update];
		} else {
			dispatch_async(dispatch_get_main_queue(), ^{
			  [ctx update];
			});
		}
	}

	void NkOpenGLContext::SwapNSGL() {
		if (mData.context) {
			NSOpenGLContext *ctx = (__bridge NSOpenGLContext *)mData.context;
			[ctx flushBuffer];
		}
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS
