// =============================================================================
// NkCocoaWindow.mm
// Cocoa implementation of NkWindow without PIMPL.
// =============================================================================

#import <Cocoa/Cocoa.h>
#import <QuartzCore/CAMetalLayer.h>
#import <CoreGraphics/CoreGraphics.h>

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

#include "NKWindow/Platform/Cocoa/NkCocoaWindow.h"
#include "NKWindow/Platform/Cocoa/NkCocoaBarreTitre.h" // (14/12/2026) la barre de titre integree (boutons du systeme)
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowAudit.h" // refus NOMME
#include "NKLogger/NkLog.h" // SetMousePositionClient DIT ses refus : jamais un repli muet
#include "NKWindow/Core/NkWESystem.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKMath/NkFunctions.h"

#include <algorithm>
#include <cstring>
#include <cstdio>  // (14/12/2026) printf de la sonde NK_SONDE_FENETRE_MAC
#include <cstdlib> // getenv

// =============================================================================
// NkCocoaContentView — la vue de contenu : premier répondeur, et SILENCIEUSE
// =============================================================================
// Les touches sont LUES par NkEventSystem::PumpOS, avant [NSApp sendEvent:].
// Mais sendEvent les fait ensuite descendre la chaîne des répondeurs : une
// NSView ordinaire les refuse, elles remontent jusqu'à NSWindow, qui ne sait
// pas quoi en faire et fait « bip » — À CHAQUE TOUCHE. D'où cette vue, qui les
// accepte et n'en fait rien : le traitement a déjà eu lieu.
//
// Elle porte aussi la zone de suivi sans laquelle AppKit n'envoie JAMAIS
// NSEventTypeMouseEntered / MouseExited : les NkMouseEnter/LeaveEvent du
// dorsal étaient écrits, mais rien ne pouvait les déclencher.
@interface NkCocoaContentView : NSView
@end

@implementation NkCocoaContentView

- (instancetype)initWithFrame:(NSRect)frame {
	self = [super initWithFrame:frame];
	if (self) {
		// InVisibleRect : AppKit fait suivre la zone à la partie visible de la
		// vue, redimensionnement compris — une seule zone, créée une fois.
		const NSTrackingAreaOptions options =
			NSTrackingMouseEnteredAndExited | NSTrackingActiveAlways | NSTrackingInVisibleRect;
		NSTrackingArea *zone = [[NSTrackingArea alloc] initWithRect:NSZeroRect
															options:options
															  owner:self
														   userInfo:nil];
		[self addTrackingArea:zone];
#if !__has_feature(objc_arc)
		// Jenga compile les .mm SANS -fobjc-arc : addTrackingArea retient la
		// zone, notre alloc la retient aussi — on rend la nôtre.
		[zone release];
#endif
	}
	return self;
}

- (BOOL)acceptsFirstResponder {
	return YES;
}

- (BOOL)acceptsFirstMouse:(NSEvent *)event {
	(void)event;
	return YES;
}

// (14/12/2026, nkcode-mac) LA BARRE DE TITRE INTEGREE : le contenu passe SOUS la barre transparente
// (NSWindowStyleMaskFullSizeContentView). Une NSView non opaque repond OUI par defaut, et AppKit prendrait alors
// tout clic de cette bande pour le debut d'un deplacement de fenetre : les menus, la recherche et les boutons que
// l'application peint la ne recevraient plus leurs clics. NON : le deplacement et le double-clic restent decides par
// l'application (ses zones libres, BeginDragMove, NkCocoaBarreTitreDoubleClic). Sans effet sur une fenetre sans
// barre ou a barre opaque : AppKit ne consulte ce drapeau que dans la bande de titre (et pour
// movableByWindowBackground, jamais pose ici).
- (BOOL)mouseDownCanMoveWindow {
	return NO;
}

- (void)keyDown:(NSEvent *)event {
	(void)event;
}

- (void)keyUp:(NSEvent *)event {
	(void)event;
}

- (void)flagsChanged:(NSEvent *)event {
	(void)event;
}

@end

// =============================================================================
// NkCocoaWindowDelegate — cycle de vie de la fenêtre (fermeture, focus,
// redimensionnement, déplacement, réduction)
// =============================================================================
@interface NkCocoaWindowDelegate : NSObject <NSWindowDelegate>
@property(nonatomic, assign) nkentseu::NkWindow *nkWindow;
@end

@implementation NkCocoaWindowDelegate

// La croix rouge DEMANDE, l'application DECIDE — exactement WM_CLOSE sous
// Win32 (NkWin32EventSystem.cpp : NkWindowCloseEvent, DefWindowProc supprimé).
// Sans cette méthode, AppKit fermait la NSWindow tout seul : aucun
// NkWindowCloseEvent n'arrivait, `window.IsOpen()` restait vrai, et la boucle
// de l'application tournait sans fenêtre.
- (BOOL)windowShouldClose:(NSWindow *)sender {
	(void)sender;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return YES;
	nkentseu::NkWindowCloseEvent e(false);
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
	return NO;
}

- (void)windowDidBecomeKey:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	nkentseu::NkWindowFocusGainedEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

- (void)windowDidResignKey:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	nkentseu::NkWindowFocusLostEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

// Passage d'un ecran Retina a un ecran externe (ou l'inverse) : l'echelle du
// calque Metal doit suivre, et l'application doit le savoir (tailles en pixels).
- (void)windowDidChangeBackingProperties:(NSNotification *)notification {
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	NSWindow *nswin = win->mData.mNSWindow;
	if (!nswin)
		return;
	const CGFloat echelle = nswin.backingScaleFactor;
	NSNumber *ancienne = notification.userInfo[NSBackingPropertyOldScaleFactorKey];
	const float prec = ancienne ? static_cast<float>(ancienne.doubleValue) : static_cast<float>(echelle);
	if (win->mData.mMetalLayer) {
		win->mData.mMetalLayer.contentsScale = echelle;
	}
	nkentseu::NkWindowDpiEvent e(static_cast<float>(echelle), prec, static_cast<nkentseu::uint32>(echelle * 96.0));
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

- (void)windowDidMiniaturize:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	nkentseu::NkWindowMinimizeEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

- (void)windowDidDeminiaturize:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	nkentseu::NkWindowRestoreEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

// (14/12/2026, nkcode-mac) LE PLEIN ECRAN DEMANDE PAR LE SYSTEME (bouton vert, menu Fenetre, Fn+F) : l'etat suivi
// (`mFullscreen`, rendu par IsFullscreen) doit le savoir, sinon SetFullscreen(false) croyait la fenetre deja
// fenetree et ne faisait rien. Un seul evenement : SetFullscreen pose l'etat AVANT de basculer, ces methodes ne
// renvoient alors rien de plus.
- (void)windowDidEnterFullScreen:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win || win->mData.mFullscreen)
		return;
	win->mData.mFullscreen = true;
	win->ConfigData().fullscreen = true;
	nkentseu::NkWindowFullscreenEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

- (void)windowDidExitFullScreen:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win || !win->mData.mFullscreen)
		return;
	win->mData.mFullscreen = false;
	win->ConfigData().fullscreen = false;
	nkentseu::NkWindowWindowedEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

- (void)windowWillStartLiveResize:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	nkentseu::NkWindowResizeBeginEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

- (void)windowDidResize:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	NSWindow *nswin = win->mData.mNSWindow;
	if (!nswin)
		return;

	NSRect contentRect = [nswin contentRectForFrameRect:nswin.frame];
	const float scale = static_cast<float>(nswin.backingScaleFactor);
	nkentseu::uint32 newW =
		static_cast<nkentseu::uint32>(nkentseu::math::NkMax(0.0f, static_cast<float>(contentRect.size.width)) * scale);
	nkentseu::uint32 newH =
		static_cast<nkentseu::uint32>(nkentseu::math::NkMax(0.0f, static_cast<float>(contentRect.size.height)) * scale);

	// L'ANCIENNE taille d'abord (l'événement transporte prev) — l'écraser avant
	// de la lire donnait un prev toujours égal au nouveau.
	const nkentseu::uint32 prevW = win->mData.mWidth, prevH = win->mData.mHeight;
	win->mData.mWidth = newW;
	win->mData.mHeight = newH;

	// mConfig est privé : le délégué ObjC n'est pas membre de NkWindow —
	// ConfigData() existe exactement pour ces callbacks (précédent Wayland).
	win->ConfigData().width = newW;
	win->ConfigData().height = newH;

	nkentseu::NkWindowResizeEvent e(newW, newH, prevW, prevH);
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

- (void)windowDidEndLiveResize:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	nkentseu::NkWindowResizeEndEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

- (void)windowWillMove:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	nkentseu::NkWindowMoveBeginEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

- (void)windowDidMove:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	NSWindow *nswin = win->mData.mNSWindow;
	if (!nswin)
		return;
	NSRect frame = nswin.frame;

	// mConfig via ConfigData() (privé sinon) ; types qualifiés — ce bloc ObjC
	// vit hors du namespace nkentseu.
	win->ConfigData().x = static_cast<nkentseu::int32>(frame.origin.x);
	win->ConfigData().y = static_cast<nkentseu::int32>(frame.origin.y);

	nkentseu::NkWindowMoveEvent mv(static_cast<nkentseu::int32>(frame.origin.x),
								   static_cast<nkentseu::int32>(frame.origin.y));
	nkentseu::NkWESystem::Events().Enqueue_Public(mv, win->GetId());
	nkentseu::NkWindowMoveEndEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
}

@end

namespace nkentseu {
	using namespace math;

	static NkVec2u QueryContentSizePx(NSWindow *window) {
		if (!window) {
			return {0u, 0u};
		}
		NSRect contentRect = [window contentRectForFrameRect:window.frame];
		const float scale = static_cast<float>(window.backingScaleFactor);
		return {static_cast<uint32>(math::NkMax(0.0f, static_cast<float>(contentRect.size.width)) * scale),
				static_cast<uint32>(math::NkMax(0.0f, static_cast<float>(contentRect.size.height)) * scale)};
	}

	static void NkCocoaSonderFenetre(NSWindow *w, const char *moment); // (14/12/2026) la sonde de la CI, plus bas

	static void ApplyCocoaWindowTransparency(NSWindow *window, bool transparent, bool hasShadow) {
		if (!window) {
			return;
		}
		if (transparent) {
			[window setOpaque:NO];
			[window setBackgroundColor:[NSColor clearColor]];
			[window setHasShadow:hasShadow ? YES : NO];
		} else {
			[window setOpaque:YES];
			[window setHasShadow:hasShadow ? YES : NO];
		}
	}

	static void ApplyCocoaWindowIcon(NSWindow *window, const NkString &iconPath) {
		if (!window || iconPath.Empty()) {
			return;
		}
		NSString *path = [NSString stringWithUTF8String:iconPath.CStr()];
		if (!path || path.length == 0) {
			return;
		}
		NSImage *icon = [[NSImage alloc] initWithContentsOfFile:path];
		if (!icon) {
			return;
		}
		[window setMiniwindowImage:icon];
		[NSApp setApplicationIconImage:icon];
	}

	static CAMetalLayer *EnsureCocoaMetalLayer(NSView *view) {
		if (!view) {
			return nil;
		}
		view.wantsLayer = YES;
		view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;

		CAMetalLayer *metalLayer = nil;
		if (view.layer) {
			for (CALayer *sublayer in view.layer.sublayers) {
				if ([sublayer isKindOfClass:[CAMetalLayer class]]) {
					metalLayer = (CAMetalLayer *)sublayer;
					break;
				}
			}
		}
		if (!metalLayer) {
			metalLayer = [CAMetalLayer layer];
			metalLayer.frame = view.bounds;
			metalLayer.autoresizingMask = kCALayerWidthSizable | kCALayerHeightSizable;
			[view.layer addSublayer:metalLayer];
		}
		return metalLayer;
	}

	// =========================================================================
	// Fonctions de synchronisation mData ↔ mConfig
	// =========================================================================

	static void SyncConfigFromWindow(const NkWindowData &data, NkWindowConfig &config) {
		config.width = data.mWidth;
		config.height = data.mHeight;
		config.visible = data.mVisible;
		config.fullscreen = data.mFullscreen;
		// La position est mise à jour dans windowDidMove
		// Le titre est mis à jour dans GetTitle/SetTitle
	}

	static void SyncWindowFromConfig(NkWindowData &data, const NkWindowConfig &config) {
		data.mVisible = config.visible;
		data.mFullscreen = config.fullscreen;
		// Les autres propriétés seront appliquées via les méthodes dédiées
	}

	NkWindow::NkWindow() = default;

	NkWindow::NkWindow(const NkWindowConfig &config) {
		Create(config);
	}

	NkWindow::~NkWindow() {
		if (mIsOpen) {
			Close();
		}
	}

	bool NkWindow::Create(const NkWindowConfig &config) {
		if (mIsOpen) {
			Close();
		}

		mConfig = config;
		mData.mAppliedHints = config.surfaceHints;
		mData.mExternal = false;
		mData.mOwnsWindow = true;
		mData.mParentWindow = nil;

		@autoreleasepool {
			const bool wantsExternal = config.native.useExternalWindow;
			const bool hasExternalHandle = (config.native.externalWindowHandle != 0);
			if (wantsExternal && !hasExternalHandle) {
				mLastError = NkError(1, "Cocoa: useExternalWindow=true but externalWindowHandle is null");
				return false;
			}

			NSScreen *targetScreen = [NSScreen mainScreen];
			if (config.native.externalDisplayHandle != 0) {
				targetScreen = reinterpret_cast<NSScreen *>(config.native.externalDisplayHandle);
				if (!targetScreen) {
					targetScreen = [NSScreen mainScreen];
				}
			}

			NSWindow *window = nil;
			NSView *view = nil;
			CAMetalLayer *metalLayer = nil;

			if (wantsExternal && hasExternalHandle) {
				window = reinterpret_cast<NSWindow *>(config.native.externalWindowHandle);
				if (!window) {
					mLastError = NkError(1, "Cocoa: external NSWindow is null");
					return false;
				}
				mData.mExternal = true;
				mData.mOwnsWindow = false;

				view = [window contentView];
				if (!view) {
					NSRect contentRect = [window contentRectForFrameRect:window.frame];
					view = [[NSView alloc] initWithFrame:contentRect];
					[window setContentView:view];
				}

				metalLayer = EnsureCocoaMetalLayer(view);
				[window setAcceptsMouseMovedEvents:YES];

				if (!config.title.Empty()) {
					[window setTitle:[NSString stringWithUTF8String:config.title.CStr()]];
				}
			} else {
				NSWindowStyleMask style = NSWindowStyleMaskBorderless;
				if (config.frame) {
					style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable;
					if (config.resizable) {
						style |= NSWindowStyleMaskResizable;
					}
					if (config.minimizable) {
						style |= NSWindowStyleMaskMiniaturizable;
					}
				}
#ifdef NSWindowStyleMaskUtilityWindow
				if (config.native.utilityWindow) {
					style |= NSWindowStyleMaskUtilityWindow;
				}
#endif

				NSRect frame = NSMakeRect(config.x, config.y, config.width, config.height);
				if (config.centered) {
					NSRect screen = targetScreen ? [targetScreen frame] : [[NSScreen mainScreen] frame];
					frame.origin.x = (screen.size.width - config.width) * 0.5;
					frame.origin.y = (screen.size.height - config.height) * 0.5;

					// Mettre à jour mConfig avec les coordonnées calculées
					mConfig.x = static_cast<int32>(frame.origin.x);
					mConfig.y = static_cast<int32>(frame.origin.y);
				}

				window = [[NSWindow alloc] initWithContentRect:frame
													 styleMask:style
													   backing:NSBackingStoreBuffered
														 defer:NO];
				if (!window) {
					mLastError = NkError(1, "Cocoa: failed to create NSWindow");
					return false;
				}

				// La vue commence à l'origine de la FENÊTRE, pas de l'écran :
				// `frame` porte la position de la fenêtre sur l'écran.
				view = [[NkCocoaContentView alloc]
					initWithFrame:NSMakeRect(0.0, 0.0, frame.size.width, frame.size.height)];
				metalLayer = EnsureCocoaMetalLayer(view);

				[window setContentView:view];
				[window makeFirstResponder:view];
				// Le calque Metal doit connaitre l'echelle de l'ecran : sinon son
				// drawable est en POINTS quand GetSize() rend des PIXELS, et sur
				// Retina l'image Metal serait deux fois trop petite.
				if (metalLayer) {
					metalLayer.contentsScale = window.backingScaleFactor;
				}
				[window setReleasedWhenClosed:NO];
				[window setTitle:[NSString stringWithUTF8String:config.title.CStr()]];
				[window setAcceptsMouseMovedEvents:YES];
			}

#ifdef NSWindowStyleMaskUtilityWindow
			if (config.native.utilityWindow && window) {
				const NSWindowStyleMask currentMask = [window styleMask];
				[window setStyleMask:(currentMask | NSWindowStyleMaskUtilityWindow)];
			}
#endif

			ApplyCocoaWindowTransparency(window, config.transparent, config.hasShadow);
			ApplyCocoaWindowIcon(window, config.iconPath);

			if (config.native.parentWindowHandle != 0 && window) {
				NSWindow *parent = reinterpret_cast<NSWindow *>(config.native.parentWindowHandle);
				if (parent && parent != window) {
					[parent addChildWindow:window ordered:NSWindowAbove];
					mData.mParentWindow = parent;
				}
			}

			if (config.visible) {
				[window makeKeyAndOrderFront:nil];
				[NSApp activateIgnoringOtherApps:YES];
			} else {
				[window orderOut:nil];
			}

			mData.mNSWindow = window;
			mData.mNSView = view;
			mData.mMetalLayer = metalLayer;
			mData.mVisible = config.visible;
			mData.mFullscreen = config.fullscreen;

			const NkVec2u sizePx = QueryContentSizePx(window);
			mData.mWidth = sizePx.x;
			mData.mHeight = sizePx.y;

			// Synchroniser mConfig avec les dimensions réelles
			mConfig.width = mData.mWidth;
			mConfig.height = mData.mHeight;

			mId = NkWESystem::Instance().RegisterWindow(this);
			if (mId == NK_INVALID_WINDOW_ID) {
				mLastError = NkError(1, "Cocoa: failed to register window");
				if (mData.mParentWindow && window) {
					[mData.mParentWindow removeChildWindow:window];
					mData.mParentWindow = nil;
				}
				if (!mData.mExternal && window) {
					[window orderOut:nil];
					[window close];
				}
				mData.mNSWindow = nil;
				mData.mNSView = nil;
				mData.mMetalLayer = nil;
				return false;
			}

			// Attach live-resize delegate
			{
				NkCocoaWindowDelegate *delegate = [[NkCocoaWindowDelegate alloc] init];
				delegate.nkWindow = this;
				[window setDelegate:delegate];
				mData.mDelegate = delegate;
			}

			// Observer hot-plug / changement de config écrans -> NkSystemDisplayEvent.
			{
				NkWindow *self = this;
				mData.mScreenObserver = [[NSNotificationCenter defaultCenter]
					addObserverForName:NSApplicationDidChangeScreenParametersNotification
								object:nil
								 queue:nil
							usingBlock:^(NSNotification *note) {
							  (void)note;
							  if (!self->mIsOpen) {
								  return;
							  }
							  // On ne peut pas distinguer trivialement add/remove/resolution
							  // ici : on rapporte un changement de résolution sur le moniteur
							  // courant (l'app peut ré-énumérer via EnumerateMonitors()).
							  NkDisplayInfo info = self->GetCurrentMonitor();
							  NkSystemDisplayEvent evt(NkDisplayChange::NK_DISPLAY_RESOLUTION_CHANGED, info,
													   self->GetId());
							  NkWESystem::Events().Enqueue_Public(evt, self->GetId());
							}];
			}

			if (config.fullscreen) {
				const BOOL isFullscreen = (window.styleMask & NSWindowStyleMaskFullScreen) != 0;
				if (!isFullscreen) {
					[window toggleFullScreen:nil];
				}
			}
		}

		// Fenêtre discrète demandée à la création : appliquer via les setters
		// runtime (ils vérifient les handles et centralisent la mécanique).
		if (config.alwaysOnTop)
			SetAlwaysOnTop(true);
		if (config.opacity < 1.0f)
			SetOpacity(config.opacity);
		if (config.clickThrough)
			SetClickThrough(true);

		mIsOpen = true;

		NkWindowCreateEvent createEvent(mData.mWidth, mData.mHeight);
		NkWESystem::Events().Enqueue_Public(createEvent, mId);

		if (mData.mVisible) {
			NkWindowShownEvent shownEvent;
			NkWESystem::Events().Enqueue_Public(shownEvent, mId);
		}

		// (14/12/2026) NK_SONDE_FENETRE_MAC : l'etat d'AVANT (une fenetre sans cadre naît Borderless). Sinon : rien.
		if (!config.frame)
			NkCocoaSonderFenetre(mData.mNSWindow, "creation (sans cadre)");
		return true;
	}

	void NkWindow::Close() {
		if (!mIsOpen) {
			return;
		}

		const NkWindowId closingId = mId;

		NkWindowCloseEvent closeEvent(false);
		NkWESystem::Events().Enqueue_Public(closeEvent, closingId);

		@autoreleasepool {
			if (mData.mScreenObserver) {
				[[NSNotificationCenter defaultCenter] removeObserver:mData.mScreenObserver];
				mData.mScreenObserver = nil;
			}
			if (mData.mNSWindow && mData.mDelegate) {
				[mData.mNSWindow setDelegate:nil];
				mData.mDelegate = nil;
			}
			if (mData.mParentWindow && mData.mNSWindow) {
				[mData.mParentWindow removeChildWindow:mData.mNSWindow];
			}
			if (mData.mNSWindow) {
				if (mData.mOwnsWindow) {
					[mData.mNSWindow orderOut:nil];
					[mData.mNSWindow close];
				}
			}
			mData.mNSWindow = nil;
			mData.mNSView = nil;
			mData.mMetalLayer = nil;
			mData.mParentWindow = nil;
		}

		NkWindowDestroyEvent destroyEvent;
		NkWESystem::Events().Enqueue_Public(destroyEvent, closingId);

		NkWESystem::Instance().UnregisterWindow(closingId);

		mId = NK_INVALID_WINDOW_ID;
		mIsOpen = false;
		mData.mWidth = 0;
		mData.mHeight = 0;
		mData.mVisible = false;
		mData.mFullscreen = false;
		mData.mExternal = false;
		mData.mOwnsWindow = true;
	}

	bool NkWindow::IsOpen() const {
		return mIsOpen;
	}

	bool NkWindow::IsValid() const {
		return mIsOpen && mData.mNSWindow != nil;
	}

	NkError NkWindow::GetLastError() const {
		return mLastError;
	}

	NkWindowConfig NkWindow::GetConfig() const {
		// Synchroniser avant de retourner
		if (mIsOpen) {
			SyncConfigFromWindow(mData, const_cast<NkWindow *>(this)->mConfig);
		}
		return mConfig;
	}

	NkString NkWindow::GetTitle() const {
		if (!mData.mNSWindow) {
			return mConfig.title;
		}
		const char *utf8 = mData.mNSWindow.title.UTF8String;
		NkString title = utf8 ? NkString(utf8) : NkString();

		// Synchroniser mConfig
		const_cast<NkWindow *>(this)->mConfig.title = title;

		return title;
	}

	void NkWindow::SetTitle(const NkString &title) {
		mConfig.title = title;
		if (mData.mNSWindow) {
			[mData.mNSWindow setTitle:[NSString stringWithUTF8String:title.CStr()]];
		}
	}

	NkVec2u NkWindow::GetSize() const {
		if (!mData.mNSWindow) {
			return {0u, 0u};
		}
		NkVec2u size = QueryContentSizePx(mData.mNSWindow);

		// Synchroniser mData et mConfig
		const_cast<NkWindow *>(this)->mData.mWidth = size.x;
		const_cast<NkWindow *>(this)->mData.mHeight = size.y;
		const_cast<NkWindow *>(this)->mConfig.width = size.x;
		const_cast<NkWindow *>(this)->mConfig.height = size.y;

		return size;
	}

	NkVec2u NkWindow::GetPosition() const {
		if (!mData.mNSWindow) {
			return {0u, 0u};
		}
		NSRect frame = mData.mNSWindow.frame;
		NkVec2u pos = {static_cast<uint32>(math::NkMax(0.0, frame.origin.x)),
					   static_cast<uint32>(math::NkMax(0.0, frame.origin.y))};

		// Synchroniser mConfig
		const_cast<NkWindow *>(this)->mConfig.x = static_cast<int32>(frame.origin.x);
		const_cast<NkWindow *>(this)->mConfig.y = static_cast<int32>(frame.origin.y);

		return pos;
	}

	float NkWindow::GetDpiScale() const {
		if (!mData.mNSWindow) {
			return 1.0f;
		}
		return static_cast<float>(mData.mNSWindow.backingScaleFactor);
	}

	NkVec2u NkWindow::GetDisplaySize() const {
		NSScreen *screen = [NSScreen mainScreen];
		if (!screen) {
			return {0u, 0u};
		}
		const CGFloat scale = [screen backingScaleFactor];
		NSRect frame = [screen frame];
		return {static_cast<uint32>(math::NkMax(0.0, frame.size.width * scale)),
				static_cast<uint32>(math::NkMax(0.0, frame.size.height * scale))};
	}

	NkVec2u NkWindow::GetDisplayPosition() const {
		return {0u, 0u};
	}

	// =========================================================================
	// Moniteurs / Display (DPI runtime, multi-écran)
	// =========================================================================

	// Remplit un NkDisplayInfo depuis un NSScreen : géométrie (frame en points),
	// facteur d'échelle (backingScaleFactor), résolution physique (frame * scale),
	// fréquence de rafraîchissement (CGDisplayMode), nom lisible et drapeau primaire.
	// dpiX/dpiY = scale * 96 pour cohérence cross-platform (baseline macOS = 72 pt
	// mais on aligne sur la convention 96 dpi du reste du framework).
	static NkDisplayInfo CocoaFillDisplayInfo(NSScreen *screen, uint32 index) {
		NkDisplayInfo info;
		info.index = index;
		if (!screen) {
			return info;
		}

		const NSRect frame = [screen frame];
		const float32 scale = static_cast<float32>([screen backingScaleFactor]);

		info.posX = static_cast<int32>(frame.origin.x);
		info.posY = static_cast<int32>(frame.origin.y);
		info.width = static_cast<uint32>(math::NkMax(0.0, frame.size.width));
		info.height = static_cast<uint32>(math::NkMax(0.0, frame.size.height));

		// Résolution physique = taille logique en points * facteur d'échelle.
		info.physWidth = static_cast<uint32>(math::NkMax(0.0f, static_cast<float32>(frame.size.width) * scale));
		info.physHeight = static_cast<uint32>(math::NkMax(0.0f, static_cast<float32>(frame.size.height) * scale));

		// Facteur d'échelle DPI + densité alignée sur la baseline 96 dpi du framework.
		info.dpiScale = scale;
		info.dpiX = scale * 96.0f;
		info.dpiY = scale * 96.0f;

		// Moniteur principal = celui qui contient le menu bar ([NSScreen mainScreen]).
		info.isPrimary = (screen == [NSScreen mainScreen]);

		// Fréquence de rafraîchissement via CGDisplayCopyDisplayMode.
		NSDictionary *deviceDesc = [screen deviceDescription];
		NSNumber *screenNumber = [deviceDesc objectForKey:@"NSScreenNumber"];
		if (screenNumber) {
			const CGDirectDisplayID displayId = static_cast<CGDirectDisplayID>([screenNumber unsignedIntValue]);
			CGDisplayModeRef mode = CGDisplayCopyDisplayMode(displayId);
			if (mode) {
				const double hz = CGDisplayModeGetRefreshRate(mode);
				if (hz > 0.0) {
					info.refreshRate = static_cast<uint32>(hz + 0.5);
				}
				CGDisplayModeRelease(mode);
			}
		}

		// Nom lisible : localizedName (macOS 10.15+), sinon "Display N".
		const char *utf8Name = nullptr;
		if (@available(macOS 10.15, *)) {
			NSString *localized = [screen localizedName];
			if (localized) {
				utf8Name = localized.UTF8String;
			}
		}
		if (utf8Name && utf8Name[0] != '\0') {
			::strncpy(info.name, utf8Name, sizeof(info.name) - 1);
			info.name[sizeof(info.name) - 1] = '\0';
		} else {
			NkString fallback = NkString::Fmt("Display {0}", index + 1);
			::strncpy(info.name, fallback.CStr(), sizeof(info.name) - 1);
			info.name[sizeof(info.name) - 1] = '\0';
		}
		return info;
	}

	NkVector<NkDisplayInfo> NkWindow::EnumerateMonitors() const {
		NkVector<NkDisplayInfo> out;
		NSArray<NSScreen *> *screens = [NSScreen screens];
		const uint32 count = static_cast<uint32>(screens.count);
		for (uint32 i = 0; i < count; ++i) {
			out.PushBack(CocoaFillDisplayInfo(screens[i], i));
		}
		// Garantir au moins une entrée (mainScreen) si l'API renvoie une liste vide.
		if (out.Size() == 0) {
			out.PushBack(CocoaFillDisplayInfo([NSScreen mainScreen], 0));
		}
		return out;
	}

	NkDisplayInfo NkWindow::GetCurrentMonitor() const {
		// Écran qui contient (majoritairement) la fenêtre, sinon mainScreen.
		NSScreen *screen = (mData.mNSWindow && mData.mNSWindow.screen) ? mData.mNSWindow.screen : [NSScreen mainScreen];

		// Retrouver l'index réel de cet écran dans [NSScreen screens].
		NSArray<NSScreen *> *screens = [NSScreen screens];
		uint32 index = 0;
		for (uint32 i = 0; i < static_cast<uint32>(screens.count); ++i) {
			if (screens[i] == screen) {
				index = i;
				break;
			}
		}
		return CocoaFillDisplayInfo(screen, index);
	}

	uint32 NkWindow::GetMonitorCount() const {
		const NSUInteger count = [[NSScreen screens] count];
		return count > 0 ? static_cast<uint32>(count) : 1u;
	}

	void NkWindow::SetSize(uint32 width, uint32 height) {
		if (!mData.mNSWindow) {
			return;
		}

		const uint32 oldW = mData.mWidth;
		const uint32 oldH = mData.mHeight;

		NSRect frame = [mData.mNSWindow frame];
		frame.size.width = static_cast<CGFloat>(width);
		frame.size.height = static_cast<CGFloat>(height);
		[mData.mNSWindow setFrame:frame display:YES];

		const NkVec2u sizePx = QueryContentSizePx(mData.mNSWindow);
		mData.mWidth = sizePx.x;
		mData.mHeight = sizePx.y;
		mConfig.width = mData.mWidth;
		mConfig.height = mData.mHeight;

		NkWindowResizeEvent resizeEvent(mData.mWidth, mData.mHeight, oldW, oldH);
		NkWESystem::Events().Enqueue_Public(resizeEvent, mId);
	}

	void NkWindow::SetPosition(int32 x, int32 y) {
		if (!mData.mNSWindow) {
			return;
		}
		mConfig.x = x;
		mConfig.y = y;
		[mData.mNSWindow setFrameOrigin:NSMakePoint(x, y)];
	}

	void NkWindow::SetVisible(bool visible) {
		if (!mData.mNSWindow || mData.mVisible == visible) {
			return;
		}
		mData.mVisible = visible;
		mConfig.visible = visible;

		if (visible) {
			[mData.mNSWindow makeKeyAndOrderFront:nil];
			NkWindowShownEvent event;
			NkWESystem::Events().Enqueue_Public(event, mId);
		} else {
			[mData.mNSWindow orderOut:nil];
			NkWindowHiddenEvent event;
			NkWESystem::Events().Enqueue_Public(event, mId);
		}
	}

	void NkWindow::Minimize() {
		if (mData.mNSWindow) {
			[mData.mNSWindow miniaturize:nil];
		}
	}

	bool NkWindow::IsMinimized() const {
		return mData.mNSWindow && [mData.mNSWindow isMiniaturized];
	}

	// (14/12/2026, nkcode-mac) MAXIMIZE ET RESTORE ONT LE CONTRAT DE WIN32, pas celui de `zoom:`.
	// `zoom:` BASCULE : appele sur une fenetre deja agrandie, Maximize() la RAPETISSAIT -- or les appelants du kit
	// (restauration de la geometrie, `if (!IsMaximized()) Maximize()`, et ceux qui ne gardent pas) attendent
	// SW_MAXIMIZE, qui ne fait rien sur une fenetre deja maximisee. Et Restore() ne savait que sortir du Dock : le
	// bouton « restaurer » et la restauration de la geometrie (`Restore(); SetSize(...)`) laissaient une fenetre
	// agrandie telle quelle. Sans effet sur une fenetre Borderless non redimensionnable (zoom: n'y fait rien).
	void NkWindow::Maximize() {
		if (mData.mNSWindow) {
			if (![mData.mNSWindow isZoomed])
				[mData.mNSWindow zoom:nil];
		}
	}

	void NkWindow::Restore() {
		NSWindow *w = mData.mNSWindow;
		if (!w)
			return;
		if ([w isMiniaturized]) {
			[w deminiaturize:nil];
			return;
		}
		if ((w.styleMask & NSWindowStyleMaskFullScreen) == 0 && [w isZoomed])
			[w zoom:nil]; // retour au cadre d'avant l'agrandissement (le « user state » d'AppKit)
	}

	void NkWindow::SetFullscreen(bool fullscreen) {
		if (!mData.mNSWindow || mData.mFullscreen == fullscreen) {
			return;
		}
		mData.mFullscreen = fullscreen;
		mConfig.fullscreen = fullscreen;

		const BOOL isFullscreen = (mData.mNSWindow.styleMask & NSWindowStyleMaskFullScreen) != 0;
		if ((fullscreen && !isFullscreen) || (!fullscreen && isFullscreen)) {
			[mData.mNSWindow toggleFullScreen:nil];
		}

		if (fullscreen) {
			NkWindowFullscreenEvent event;
			NkWESystem::Events().Enqueue_Public(event, mId);
		} else {
			NkWindowWindowedEvent event;
			NkWESystem::Events().Enqueue_Public(event, mId);
		}
	}

	// ── Fenêtre discrète ─────────────────────────────────────────────────────────
	// Cocoa a les trois nativement : alphaValue (opacité de toute la fenêtre),
	// level NSFloatingWindowLevel (toujours-devant), ignoresMouseEvents
	// (click-through).

	void NkWindow::SetOpacity(float32 opacity) {
		if (opacity < 0.0f)
			opacity = 0.0f;
		if (opacity > 1.0f)
			opacity = 1.0f;
		mConfig.opacity = opacity;
		if (mData.mNSWindow) {
			[mData.mNSWindow setAlphaValue:(CGFloat)opacity];
		}
	}

	float32 NkWindow::GetOpacity() const {
		return mConfig.opacity;
	}

	// ── LA COULEUR DE FOND APRES LA CREATION — non tenue sur ce dorsal ─────
	//
	// La couleur est RANGEE (un accesseur doit rendre ce que l'appelant a
	// demande), mais rien ne la repeint : ce dorsal n'a pas de chemin equivalent
	// a la brosse de fenetre Win32. Le refus est donc NOMME, une fois, plutot
	// que laisse en silence — un reglage muet se prend pour un reglage tenu.
	void NkWindow::SetBackgroundColor(uint32 rgba) {
		mConfig.bgColor = rgba;
		NkWindowRefuserUneFois(NkWindowProp::BgColor, "Cocoa",
							   "changer la couleur de fond APRES la creation n'est pas implemente sur ce "
							   "dorsal : la valeur est conservee et relue, mais rien n'est repeint. "
							   "Posez `bgColor` dans NkWindowConfig avant Create()");
	}

	uint32 NkWindow::GetBackgroundColor() const {
		return mConfig.bgColor;
	}


	void NkWindow::SetAlwaysOnTop(bool onTop) {
		mConfig.alwaysOnTop = onTop;
		if (mData.mNSWindow) {
			// Floating : au-dessus des fenêtres normales, mais sous les alertes
			// système — le niveau attendu d'un outil flottant.
			[mData.mNSWindow setLevel:(onTop ? NSFloatingWindowLevel : NSNormalWindowLevel)];
		}
	}

	bool NkWindow::IsAlwaysOnTop() const {
		if (mData.mNSWindow)
			return [mData.mNSWindow level] != NSNormalWindowLevel;
		// Pas de fenetre native : rien n'a ete applique, donc rien n'est vrai.
		// Meme regle que l'arbitrage du 25/09 — un accesseur decrit le monde.
		return false;
	}

	void NkWindow::SetClickThrough(bool clickThrough) {
		mConfig.clickThrough = clickThrough;
		if (mData.mNSWindow) {
			[mData.mNSWindow setIgnoresMouseEvents:(clickThrough ? YES : NO)];
		}
	}

	bool NkWindow::IsClickThrough() const {
		if (mData.mNSWindow)
			return [mData.mNSWindow ignoresMouseEvents] != NO;
		// Pas de fenetre native : rien n'a ete applique, donc rien n'est vrai.
		// Meme regle que l'arbitrage du 25/09 — un accesseur decrit le monde.
		return false;
	}

	// ── Fenêtre sans bordure / barre de titre custom (préparation NkRef) ─────
	// Ces méthodes manquaient au backend Cocoa (trou de link pour toute app qui
	// les appelle — NkRef borderless en dépend). Écrites d'après AppKit, à
	// VALIDER sur machine réelle (aucun Mac sous la main, 2026-08-11).

	void NkWindow::SetDecorated(bool decorated) {
		mConfig.frame = decorated;
		if (!mData.mNSWindow)
			return;
		NSUInteger mask = mData.mNSWindow.styleMask;
		if (decorated) {
			mask |= (NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable |
					 NSWindowStyleMaskResizable);
		} else {
			// Borderless MAIS résizable : les bords AppKit continuent de
			// fonctionner sans chrome (équivalent du WM_NCCALCSIZE Win32).
			mask &= ~(NSUInteger)(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
								  NSWindowStyleMaskMiniaturizable);
			mask |= NSWindowStyleMaskResizable;
		}
		mData.mNSWindow.styleMask = mask;
	}

	bool NkWindow::IsDecorated() const {
		return mConfig.frame;
	}

	bool NkWindow::IsMaximized() const {
		return mData.mNSWindow && [mData.mNSWindow isZoomed];
	}

	void NkWindow::BeginDragMove() {
		// Hand-off natif : AppKit prend la main sur le déplacement.
		if (mData.mNSWindow) {
			NSEvent *ev = [NSApp currentEvent];
			if (ev)
				[mData.mNSWindow performWindowDragWithEvent:ev];
		}
	}

	void NkWindow::BeginResize(NkResizeEdge /*edge*/) {
		// Pas de hand-off natif « par bord » dans AppKit : une fenêtre
		// NSWindowStyleMaskResizable (même borderless) gère déjà ses bords.
		// Intention consommée sans effet — documenté, pas un contournement.
	}

	bool NkWindow::SupportsOrientationControl() const {
		return false;
	}

	void NkWindow::SetScreenOrientation(NkScreenOrientation) {
	}

	NkScreenOrientation NkWindow::GetScreenOrientation() const {
		return NkScreenOrientation::NK_SCREEN_ORIENTATION_LANDSCAPE;
	}

	void NkWindow::SetAutoRotateEnabled(bool) {
	}

	bool NkWindow::IsAutoRotateEnabled() const {
		return false;
	}

	// COORDONNEES CLIENT : NON IMPLEMENTE sur macOS. On le DIT et on rend
	// FAUX -- un repli silencieux ferait croire a l'appelant que le curseur a
	// bouge, et le rebouclage de la vue 3D corrigerait alors un deplacement qui
	// n'a jamais eu lieu. Une absence annoncee se repare ; une absence muette se
	// decouvre par un defaut incomprehensible, des mois plus tard.
	bool NkWindow::SetMousePositionClient(int32 x, int32 y) {
		(void)x;
		(void)y;
		NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient : NON IMPLEMENTE sur macOS.");
		return false;
	}

	void NkWindow::SetMousePosition(uint32 x, uint32 y) {
		CGWarpMouseCursorPosition(CGPointMake(x, y));
	}

	void NkWindow::ShowMouse(bool show) {
		if (show) {
			[NSCursor unhide];
		} else {
			[NSCursor hide];
		}
	}

	void NkWindow::CaptureMouse(bool capture) {
		CGAssociateMouseAndMouseCursorPosition(capture ? false : true);
	}

	// macOS n'expose pas de ClipCursor natif. On simule via le decouplage
	// souris/cursor + un re-snap a la position fenetre dans le main loop si
	// necessaire (TODO si l'user veut un confinement strict). En l'etat,
	// alias vers CaptureMouse pour fournir une API symetrique cross-platform.
	void NkWindow::ClipMouseToClient(bool clip) {
		// ⚠️ CE N'EST PAS UN CONFINEMENT. `CGAssociateMouseAndMouseCursorPosition`
		//    DECOUPLE le curseur du mouvement physique -- utile pour une camera
		//    FPS, mais le nom de cette methode promet un RECTANGLE : garder le
		//    curseur dans la zone cliente, qu'il reste visible et utilisable.
		//    macOS n'a pas d'equivalent direct de ClipCursor ; il faudrait
		//    repositionner le curseur a chaque mouvement.
		//    *Une methode qui fait autre chose que son nom est un silence qui
		//    parle* : on croit l'avoir, on batit dessus, et l'ecart se voit tard.
		CGAssociateMouseAndMouseCursorPosition(clip ? false : true);
		NkWindowRefuserMethode("ClipMouseToClient", "Cocoa",
							   "macOS decouple le curseur (CGAssociateMouse...) au lieu de le "
							   "confiner a un rectangle : l'effet n'est pas celui du nom.");
	}

	void NkWindow::SetWebInputOptions(const NkWebInputOptions &) {
	}

	NkWebInputOptions NkWindow::GetWebInputOptions() const {
		return {};
	}

	void NkWindow::SetProgress(float) {
	}

	// macOS desktop : clavier physique, pas de clavier logiciel. No-op.
	void NkWindow::ShowSoftKeyboard(const NkSoftKeyboardConfig &) {
	}

	void NkWindow::HideSoftKeyboard() {
	}

	bool NkWindow::IsSoftKeyboardVisible() const {
		return false;
	}

	NkSafeAreaInsets NkWindow::GetSafeAreaInsets() const {
		return {};
	}

	NkSurfaceDesc NkWindow::GetSurfaceDesc() const {
		NkSurfaceDesc desc;
		const NkVec2u size = GetSize(); // GetSize synchronise déjà mConfig
		desc.width = size.x;
		desc.height = size.y;
		desc.dpi = GetDpiScale();
		desc.view = mData.mNSView;
		desc.metalLayer = mData.mMetalLayer;
		desc.appliedHints = mData.mAppliedHints;
		return desc;
	}

	// =========================================================================
	// (14/12/2026, nkcode-mac) LA BARRE DE TITRE INTEGREE -- voir NkCocoaBarreTitre.h
	// =========================================================================
	// Une fenetre `frame = false` naissait Borderless SANS Resizable (Create, plus haut) : pas de bords, `zoom:` sans
	// effet, pas de plein ecran, et les boutons peints a droite. Le kit (NkEditorShell, NkFamilleEditeur) appelle
	// NkCocoaBarreTitreIntegrer apres la creation : la fenetre devient TITREE, barre transparente, contenu pleine
	// taille. Create n'est pas touche : les autres fenetres sans cadre (bulles, sondes, flottantes) ne changent pas.

	// (14/12/2026, nkcode-mac) LA SONDE DE LA CI macOS. NK_SONDE_FENETRE_MAC=1 fait DIRE a la fenetre ce qu'AppKit en
	// pense, et ESSAIE le zoom et le plein ecran (puis les defait) : le banc .github/scripts/banc-fenetre-mac.sh lit
	// ces lignes, sur la fenetre de creation (Borderless : l'etat d'avant) et apres l'integration (l'etat d'apres).
	// Aucun Mac ici : c'est le seul temoin du correctif qui ne soit pas une lecture du code. Sans la variable : rien.
	static void NkCocoaSonderFenetre(NSWindow *w, const char *moment) {
		const char *sonde = getenv("NK_SONDE_FENETRE_MAC");
		if (!w || !sonde || !sonde[0] || sonde[0] == '0')
			return;
		const NSWindowStyleMask s = w.styleMask;
		printf("[fenetre-mac] %s : titree=%d pleine-taille=%d redimensionnable=%d reductible=%d barre-transparente=%d "
			   "zoomable=%d plein-ecran-primaire=%d cle-possible=%d\n",
			   moment, (s & NSWindowStyleMaskTitled) != 0, (s & NSWindowStyleMaskFullSizeContentView) != 0,
			   (s & NSWindowStyleMaskResizable) != 0, (s & NSWindowStyleMaskMiniaturizable) != 0,
			   w.titlebarAppearsTransparent ? 1 : 0, [w isZoomable] ? 1 : 0,
			   (w.collectionBehavior & NSWindowCollectionBehaviorFullScreenPrimary) != 0, [w canBecomeKeyWindow] ? 1 : 0);
		const NSWindowButton boutons[3] = {NSWindowCloseButton, NSWindowMiniaturizeButton, NSWindowZoomButton};
		const char *const noms[3] = {"fermer", "reduire", "zoom"};
		for (int i = 0; i < 3; ++i) {
			NSButton *b = [w standardWindowButton:boutons[i]];
			if (!b || b.hidden) {
				printf("[fenetre-mac] %s : bouton %s absent\n", moment, noms[i]);
				continue;
			}
			const NSRect r = [b convertRect:b.bounds toView:nil]; // repere de la fenetre, origine en bas a gauche
			printf("[fenetre-mac] %s : bouton %s x=%.0f..%.0f pt, haut a %.0f pt du haut de la fenetre\n", moment,
				   noms[i], NSMinX(r), NSMaxX(r), w.frame.size.height - NSMaxY(r));
		}
		const NSRect avant = w.frame;
		[w zoom:nil];
		const BOOL agrandie = [w isZoomed];
		const NSRect pendant = w.frame;
		if (agrandie)
			[w zoom:nil];
		printf("[fenetre-mac] %s : zoom -> %s (cadre %.0fx%.0f -> %.0fx%.0f)\n", moment, agrandie ? "AGRANDIE" : "SANS EFFET",
			   avant.size.width, avant.size.height, pendant.size.width, pendant.size.height);
		// Le plein ecran est ASYNCHRONE (une animation d'AppKit) : on laisse tourner la boucle, puis on lit.
		if ([w isVisible]) {
			[w toggleFullScreen:nil];
			[[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:2.5]];
			const bool plein = (w.styleMask & NSWindowStyleMaskFullScreen) != 0;
			if (plein) {
				[w toggleFullScreen:nil];
				[[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:2.5]];
			}
			printf("[fenetre-mac] %s : plein ecran -> %s\n", moment, plein ? "ENTRE" : "REFUSE");
		} else {
			printf("[fenetre-mac] %s : plein ecran non essaye (fenetre cachee)\n", moment);
		}
		fflush(stdout);
	}

	static bool NkCocoaBarreEstIntegree(NSWindow *w) {
		const NSWindowStyleMask s = w.styleMask;
		return (s & NSWindowStyleMaskTitled) != 0 && (s & NSWindowStyleMaskFullSizeContentView) != 0 &&
			   w.titlebarAppearsTransparent;
	}

	bool NkCocoaBarreTitreIntegrer(NkWindow &fenetre) {
		NSWindow *w = fenetre.mData.mNSWindow;
		if (!w || fenetre.mData.mExternal || fenetre.mData.mParentWindow)
			return false;
		if (NkCocoaBarreEstIntegree(w))
			return true; // deja integree : idempotent
		NkWindowConfig &cfg = fenetre.ConfigData();
		// Une fenetre a cadre a deja la barre du systeme ; une transparente, utilitaire ou discrete (sonde) reste
		// sans bordure -- ce n'est pas une fenetre principale.
		if (cfg.frame || cfg.transparent || cfg.native.utilityWindow || cfg.noActivate)
			return false;
		@autoreleasepool {
			// Le cadre ne bouge pas, et avec un contenu pleine taille le contenu EST le cadre : la taille rendue par
			// GetSize() reste la meme, aucune image n'est perdue.
			NSWindowStyleMask style =
				NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskFullSizeContentView;
			if (cfg.minimizable)
				style |= NSWindowStyleMaskMiniaturizable;
			if (cfg.resizable)
				style |= NSWindowStyleMaskResizable; // bords d'AppKit, et `zoom:` qui agit enfin
			[w setStyleMask:style];
			w.titlebarAppearsTransparent = YES;
			w.titleVisibility = NSWindowTitleHidden; // le titre reste connu de Mission Control et du menu Fenetre
			w.movableByWindowBackground = NO;
			if (cfg.resizable && cfg.canFullscreen)
				w.collectionBehavior = w.collectionBehavior | NSWindowCollectionBehaviorFullScreenPrimary;
			// La taille MINIMALE de l'application : Create ne la posait pas (une Borderless fixe n'en avait pas besoin).
			// Redimensionnable, la fenetre descendrait sous le minimum et les barres se chevaucheraient. En POINTS,
			// comme la taille donnee a initWithContentRect dans Create.
			if (cfg.minWidth > 0 && cfg.minHeight > 0)
				[w setContentMinSize:NSMakeSize(static_cast<CGFloat>(cfg.minWidth), static_cast<CGFloat>(cfg.minHeight))];
			// Une Borderless ne devient jamais fenetre CLE (canBecomeKeyWindow = NON) ; titree, elle le peut : on la
			// rend cle si elle est deja montree (une fenetre cachee -- NK_FENETRE_CACHEE -- le reste).
			if ([w isVisible])
				[w makeKeyAndOrderFront:nil];
		}
		NkCocoaSonderFenetre(w, "barre integree"); // NK_SONDE_FENETRE_MAC : l'etat d'APRES. Sinon : rien.
		return NkCocoaBarreEstIntegree(w);
	}

	NkCocoaBarreTitreInfo NkCocoaBarreTitreLire(const NkWindow &fenetre) {
		NkCocoaBarreTitreInfo info;
		NSWindow *w = fenetre.mData.mNSWindow;
		if (!w || !NkCocoaBarreEstIntegree(w))
			return info;
		info.integree = true;
		if ((w.styleMask & NSWindowStyleMaskFullScreen) != 0) {
			info.pleinEcran = true; // AppKit cache la barre en plein ecran : rien a reserver
			return info;
		}
		NSView *contenu = [w contentView];
		if (!contenu)
			return info;
		// Les boutons sont LUS, pas supposes (leur place change avec les versions de macOS et la taille de la barre).
		const NSWindowButton boutons[3] = {NSWindowCloseButton, NSWindowMiniaturizeButton, NSWindowZoomButton};
		CGFloat droite = 0.0, bas = 0.0;
		for (int i = 0; i < 3; ++i) {
			NSButton *b = [w standardWindowButton:boutons[i]];
			if (!b || b.hidden)
				continue;
			// Repere du contenu (pleine taille = la fenetre), origine en bas a gauche sauf vue retournee.
			const NSRect r = [contenu convertRect:b.bounds fromView:b];
			const CGFloat depuisLeHaut = contenu.isFlipped ? NSMaxY(r) : (contenu.bounds.size.height - NSMinY(r));
			if (NSMaxX(r) > droite)
				droite = NSMaxX(r);
			if (depuisLeHaut > bas)
				bas = depuisLeHaut;
		}
		const CGFloat echelle = w.backingScaleFactor;
		if (droite > 0.0)
			info.margeGauche = static_cast<float32>((droite + 10.0) * echelle); // + 10 pt : l'air apres le bouton vert
		info.hauteurBoutons = static_cast<float32>(bas * echelle);
		return info;
	}

	void NkCocoaBarreTitreDoubleClic(NkWindow &fenetre) {
		NSWindow *w = fenetre.mData.mNSWindow;
		if (!w)
			return;
		// Le reglage du systeme (domaine global). Absent = « agrandir », le defaut de macOS ; « Fill » (macOS 15) remplit
		// l'ecran, `zoom:` est ce qui s'en approche. L'ancienne cle booleenne vaut « placer dans le Dock ».
		NSUserDefaults *preferences = [NSUserDefaults standardUserDefaults];
		NSString *action = [preferences stringForKey:@"AppleActionOnDoubleClick"];
		if (action == nil && [preferences boolForKey:@"AppleMiniaturizeOnDoubleClick"])
			action = @"Minimize";
		if (action != nil && [action isEqualToString:@"None"])
			return;
		if (action != nil && [action isEqualToString:@"Minimize"]) {
			[w miniaturize:nil];
			return;
		}
		[w zoom:nil];
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS