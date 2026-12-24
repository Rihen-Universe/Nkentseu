// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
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
#include "NKWindow/Core/NkWindowPlace.h" // (21/12/2026, fenetres-place-1) la place retenue, voie generique
#include "NKLogger/NkLog.h" // SetMousePositionClient DIT ses refus : jamais un repli muet
#include "NKWindow/Core/NkWESystem.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKMath/NkFunctions.h"

#include "NKWindow/Platform/Cocoa/NkCocoaEventSystem.h" // (17/12/2026, M1) rendu pendant le redimensionnement en direct

#include <algorithm>
#include <cstring>
#include <cstdio>  // (14/12/2026) printf de la sonde NK_SONDE_FENETRE_MAC
#include <cstdlib> // getenv
#include <math.h>  // (17/12/2026, M1) floor, fabs : les cadres de placement et de la sonde
#include <unistd.h> // (17/12/2026, M1) usleep : les gestes postes par la sonde de la CI

// =============================================================================
// (17/12/2026, M1, fenetres-mac-1) LES CONTRE-EPREUVES DES BANCS, dans le meme binaire. Chaque variable rend UN
// comportement d'avant M1, et le banc de CI (.github/scripts/banc-fenetre-mac.sh) doit alors rougir sur SON temoin :
//   NK_MAC_BARRE=boutons-systeme  les boutons du systeme restent visibles (l'etat du 14/12)
//   NK_MAC_GLISSER=sans-dezoom    tirer une fenetre agrandie ne la rend pas a sa taille sous le pointeur
//   NK_MAC_REDIM=fige             aucune image pendant le redimensionnement en direct
//   NK_MAC_PLACER=ecran           placer a gauche/droite prend l'ecran ENTIER (sous la barre des menus et le Dock)
//   NK_MAC_CURSEUR=refus          SetCursor refuse, comme avant (aucun curseur natif)
//   NK_MAC_BANDE=appkit           (fenetres-mac-2) la souris remonte de la vue au cadre d'AppKit, qui glisse la fenetre
//                                 et l'agrandit au double-clic dans la bande de titre (l'etat du 14/12)
//   NK_MAC_RESTAURER=appkit       (fenetres-mac-3) Restore() d'une fenetre agrandie rend la main a `zoom:` d'AppKit
//                                 (l'etat du 14/12), au lieu de NOTRE cadre d'avant l'agrandissement
// Sans ces variables : rien ne change.
// =============================================================================
static bool NkCocoaMutation(const char *variable, const char *valeur) {
	const char *v = getenv(variable);
	return v != nullptr && strcmp(v, valeur) == 0;
}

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
// (17/12/2026, M1) le curseur demande par l'application (NkWindow::SetCursor) ; rend OUI s'il a change
- (BOOL)nkPoserCurseur:(NSCursor *)curseur type:(int)type;
@end

@implementation NkCocoaContentView {
	// (17/12/2026, M1) LE CURSEUR DE L'APPLICATION. AppKit remet la fleche a chaque entree dans la fenetre et montre
	// SES curseurs sur les bords (redimensionnement) : le notre est rendu par cursorUpdate: et les zones de curseur
	// (resetCursorRects), et pose tout de suite seulement quand il CHANGE -- le reposer a chaque image (l'application
	// rappelle SetCursor a chaque image) ecraserait les curseurs de bord d'AppKit.
	NSCursor *mCurseur;
	int mCurseurType;
}

- (instancetype)initWithFrame:(NSRect)frame {
	self = [super initWithFrame:frame];
	if (self) {
		mCurseur = nil;
		mCurseurType = -1;
		// InVisibleRect : AppKit fait suivre la zone à la partie visible de la
		// vue, redimensionnement compris — une seule zone, créée une fois.
		// (17/12/2026, M1) + CursorUpdate : AppKit nous demande le curseur quand la souris entre (cursorUpdate:).
		const NSTrackingAreaOptions options = NSTrackingMouseEnteredAndExited | NSTrackingActiveAlways |
											  NSTrackingInVisibleRect | NSTrackingCursorUpdate;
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

// (17/12/2026, M1, fenetres-mac-2) LA SOURIS S'ARRETE ICI, comme le clavier plus bas. mouseDownCanMoveWindow ne suffisait
// pas : une NSView qui n'implemente pas mouseDown: le fait REMONTER a sa vue parente, le cadre du theme d'AppKit
// (NSThemeFrame), qui le traite comme un clic de SA barre de titre -- glisser la fenetre, double-clic = agrandir -- et
// avale les glissements dans sa boucle de suivi. Vu par la CI le 17/12 (run 50100576141) : bande de titre glissee ->
// AppKit deplace la fenetre (« Window move completed without beginning ») ; double-clic -> un appui sur deux recu ;
// glisser natif -> glissements avales, fenetre immobile. La pompe (NkEventSystem::PumpOS) LIT deja chaque evenement
// souris dans la file et le traduit pour l'application : ici on n'en fait rien. Le redimensionnement par les bords se
// decide AVANT la vue (dans la fenetre) : il reste au systeme. NK_MAC_BANDE=appkit : l'ancienne remontee (contre-epreuve).
- (void)mouseDown:(NSEvent *)event {
	if (NkCocoaMutation("NK_MAC_BANDE", "appkit"))
		[super mouseDown:event];
}

- (void)mouseDragged:(NSEvent *)event {
	if (NkCocoaMutation("NK_MAC_BANDE", "appkit"))
		[super mouseDragged:event];
}

- (void)mouseUp:(NSEvent *)event {
	if (NkCocoaMutation("NK_MAC_BANDE", "appkit"))
		[super mouseUp:event];
}

- (void)rightMouseDown:(NSEvent *)event {
	if (NkCocoaMutation("NK_MAC_BANDE", "appkit"))
		[super rightMouseDown:event];
}

- (void)rightMouseDragged:(NSEvent *)event {
	if (NkCocoaMutation("NK_MAC_BANDE", "appkit"))
		[super rightMouseDragged:event];
}

- (void)rightMouseUp:(NSEvent *)event {
	if (NkCocoaMutation("NK_MAC_BANDE", "appkit"))
		[super rightMouseUp:event];
}

- (void)otherMouseDown:(NSEvent *)event {
	if (NkCocoaMutation("NK_MAC_BANDE", "appkit"))
		[super otherMouseDown:event];
}

- (void)otherMouseDragged:(NSEvent *)event {
	if (NkCocoaMutation("NK_MAC_BANDE", "appkit"))
		[super otherMouseDragged:event];
}

- (void)otherMouseUp:(NSEvent *)event {
	if (NkCocoaMutation("NK_MAC_BANDE", "appkit"))
		[super otherMouseUp:event];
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

// (17/12/2026, M1) LE CURSEUR DE L'APPLICATION (voir les variables d'instance)
- (BOOL)nkPoserCurseur:(NSCursor *)curseur type:(int)type {
	if (type == mCurseurType && curseur == mCurseur)
		return NO;
#if !__has_feature(objc_arc)
	[curseur retain]; // Jenga compile les .mm sans ARC : le curseur vit tant que la vue le montre
	[mCurseur release];
#endif
	mCurseur = curseur;
	mCurseurType = type;
	[[self window] invalidateCursorRectsForView:self];
	return YES;
}

- (void)cursorUpdate:(NSEvent *)event {
	(void)event;
	[(mCurseur != nil ? mCurseur : [NSCursor arrowCursor]) set];
}

- (void)resetCursorRects {
	[self addCursorRect:[self visibleRect] cursor:(mCurseur != nil ? mCurseur : [NSCursor arrowCursor])];
}

#if !__has_feature(objc_arc)
- (void)dealloc {
	[mCurseur release];
	[super dealloc];
}
#endif

@end

// =============================================================================
// NkCocoaWindowDelegate — cycle de vie de la fenêtre (fermeture, focus,
// redimensionnement, déplacement, réduction)
// =============================================================================
@interface NkCocoaWindowDelegate : NSObject <NSWindowDelegate>
@property(nonatomic, assign) nkentseu::NkWindow *nkWindow;
// (17/12/2026, M1, fenetres-mac-1) Ce que la fenetre retient entre deux gestes, sans toucher a NkWindowData (en-tete lu
// par des unites ARC et non ARC) : le delegue n'existe que dans ce fichier.
@property(nonatomic, assign) NSRect cadreAvantAgrandi;	 ///< le cadre d'avant le zoom (windowShouldZoom:toFrame:)
@property(nonatomic, assign) BOOL aCadreAvantAgrandi;
@property(nonatomic, assign) NSRect cadrePlace;			 ///< le cadre pose par NkCocoaBarreTitrePlacer
@property(nonatomic, assign) NSRect cadreAvantPlacement; ///< et celui d'avant, que Restore() et le glisser rendent
@property(nonatomic, assign) BOOL place;
@property(nonatomic, assign) NSTimer *minuterieRedim;	 ///< non retenue ici : la boucle d'execution la retient
@property(nonatomic, assign) double derniereImageRedim;	 ///< instant de la derniere image rendue pendant le suivi
@property(nonatomic, assign) long imagesRedim;			 ///< sonde de la CI : images rendues pendant le suivi
@property(nonatomic, assign) long redimsVus;			 ///< sonde de la CI : redimensionnements en direct commences
// (17/12/2026, fenetres-mac-3) Sonde de la CI : ce qu'AppKit demande a windowShouldZoom:toFrame: (appels, dernier cadre
// demande, et si la fenetre etait deja agrandie a cet appel). Lus par la sonde des gestes, jamais pour decider.
@property(nonatomic, assign) long zoomsVus;
@property(nonatomic, assign) NSRect dernierZoomDemande;
@property(nonatomic, assign) BOOL dernierZoomDepuisAgrandi;
- (void)nkRendreImageRedim:(BOOL)parMinuterie;
@end

// (17/12/2026, M1) Deux cadres egaux a 2 points pres (AppKit arrondit au point, l'ecran peut etre fractionnaire).
static bool NkCocoaCadresProches(NSRect a, NSRect b) {
	return fabs(a.origin.x - b.origin.x) <= 2.0 && fabs(a.origin.y - b.origin.y) <= 2.0 &&
		   fabs(a.size.width - b.size.width) <= 2.0 && fabs(a.size.height - b.size.height) <= 2.0;
}

namespace nkentseu {
	// (17/12/2026, M1) Definies plus bas, avec la barre integree ; le delegue et NkWindow s'en servent.
	static bool NkCocoaBarreEstIntegree(NSWindow *w);
	static void NkCocoaCacherBoutonsSysteme(NSWindow *w);
	static bool NkCocoaDezoomerSousLePointeur(NSWindow *w, NkCocoaWindowDelegate *d, NSPoint pointeur);
	static void NkCocoaSondeGestesPlanifier(NkWindow *fenetre);
} // namespace nkentseu

@implementation NkCocoaWindowDelegate

// (17/12/2026, M1) LE CADRE D'AVANT L'AGRANDISSEMENT. AppKit le garde pour lui (le « user state » que `zoom:` rend) ;
// on le retient aussi : tirer la barre d'une fenetre agrandie la rend a CETTE taille, sous le pointeur.
// (17/12/2026, fenetres-mac-3) Et Restore() rend CE cadre : celui d'AppKit ne revenait pas (voir NkWindow::Restore).
- (BOOL)windowShouldZoom:(NSWindow *)window toFrame:(NSRect)newFrame {
	(void)newFrame; // (fenetres-mac-3) lu desormais par la sonde ci-dessous ; garde : sans effet
	self.zoomsVus = self.zoomsVus + 1;
	self.dernierZoomDemande = newFrame;
	self.dernierZoomDepuisAgrandi = [window isZoomed];
	if (![window isZoomed]) {
		self.cadreAvantAgrandi = window.frame;
		self.aCadreAvantAgrandi = YES;
	}
	return YES;
}

// (17/12/2026, M1) UNE IMAGE PENDANT LE REDIMENSIONNEMENT EN DIRECT : AppKit tient la boucle de l'application dans sa
// boucle de suivi (dans [NSApp sendEvent:]) ; sans ce rappel, le contenu reste fige ou etire jusqu'au relachement. Comme
// la minuterie de WM_ENTERSIZEMOVE sous Win32 : NkEventSystem::InvokeSizeMoveFrame. Seulement pendant un envoi de la
// pompe (NkCocoaDansLaPompe) : jamais dans l'image de l'application elle-meme. NK_MAC_REDIM=fige : l'ancien silence.
- (void)nkRendreImageRedim:(BOOL)parMinuterie {
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win || !win->mData.mNSWindow || ![win->mData.mNSWindow inLiveResize])
		return;
	if (NkCocoaMutation("NK_MAC_REDIM", "fige") || !nkentseu::NkCocoaDansLaPompe())
		return;
	const double maintenant = [[NSProcessInfo processInfo] systemUptime];
	if (parMinuterie && maintenant - self.derniereImageRedim < 1.0 / 120.0)
		return; // windowDidResize vient d'en rendre une
	self.derniereImageRedim = maintenant;
	self.imagesRedim = self.imagesRedim + 1;
	nkentseu::NkWESystem::Events().InvokeSizeMoveFrame();
}

- (void)nkMinuterieRedim:(NSTimer *)minuterie {
	(void)minuterie;
	[self nkRendreImageRedim:YES];
}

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
	nkentseu::NkCocoaCacherBoutonsSysteme(win->mData.mNSWindow); // (17/12/2026, M1) AppKit peut les remontrer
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
	// (17/12/2026, M1) Le plein ecran deplace la barre dans une fenetre a part, et sa sortie la recree : nos boutons
	// restent les seuls, avant comme apres (meme quand SetFullscreen a deja pose l'etat).
	if (win)
		nkentseu::NkCocoaCacherBoutonsSysteme(win->mData.mNSWindow);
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
	if (win)
		nkentseu::NkCocoaCacherBoutonsSysteme(win->mData.mNSWindow); // (17/12/2026, M1) voir windowDidEnterFullScreen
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
	// (17/12/2026, M1) L'appui en cours appartient au systeme (la pompe ne le transmet pas) ; une minuterie DANS le
	// mode de suivi rend une image meme quand la souris s'arrete (windowDidResize ne vient qu'au mouvement).
	self.redimsVus = self.redimsVus + 1;
	nkentseu::NkCocoaRedimDirectNoter();
	if (!NkCocoaMutation("NK_MAC_REDIM", "fige") && self.minuterieRedim == nil) {
		NSTimer *minuterie = [NSTimer timerWithTimeInterval:(1.0 / 60.0)
													 target:self
												   selector:@selector(nkMinuterieRedim:)
												   userInfo:nil
													repeats:YES];
		[[NSRunLoop currentRunLoop] addTimer:minuterie forMode:NSEventTrackingRunLoopMode];
		self.minuterieRedim = minuterie;
	}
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
	[self nkRendreImageRedim:NO]; // (17/12/2026, M1) pendant le suivi seulement (inLiveResize) ; sinon rien
}

- (void)windowDidEndLiveResize:(NSNotification *)notification {
	(void)notification;
	nkentseu::NkWindow *win = self.nkWindow;
	if (!win)
		return;
	nkentseu::NkWindowResizeEndEvent e;
	nkentseu::NkWESystem::Events().Enqueue_Public(e, win->GetId());
	if (self.minuterieRedim != nil) { // (17/12/2026, M1) fin du suivi : plus d'image par minuterie
		[self.minuterieRedim invalidate];
		self.minuterieRedim = nil;
	}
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

// =============================================================================
// (17/12/2026, M1, fenetres-mac-1) LA CIBLE DU MENU DE NOTRE BOUTON AGRANDIR (NkCocoaBarreTitreMenuAgrandir) : le menu
// du bouton vert du Mac, mais sous NOTRE bouton. Une entree = une etiquette (tag) :
//   1 plein ecran (ou le quitter), 2 placer a gauche, 3 placer a droite, 4 remplir (ou restaurer), 5 centrer.
// =============================================================================
@interface NkCocoaMenuAgrandirCible : NSObject
@property(nonatomic, assign) nkentseu::NkWindow *nkWindow;
@property(nonatomic, assign) long choix; ///< la derniere etiquette choisie (0 : aucune)
- (void)nkChoisir:(id)entree;
@end

@implementation NkCocoaMenuAgrandirCible
- (void)nkChoisir:(id)entree {
	nkentseu::NkWindow *f = self.nkWindow;
	if (!f || !f->mData.mNSWindow || ![entree isKindOfClass:[NSMenuItem class]])
		return;
	NSWindow *w = f->mData.mNSWindow;
	const long etiquette = static_cast<long>([(NSMenuItem *)entree tag]);
	self.choix = etiquette;
	const bool plein = (w.styleMask & NSWindowStyleMaskFullScreen) != 0;
	switch (etiquette) {
		case 1:
			f->SetFullscreen(!plein);
			break;
		case 2:
			(void)nkentseu::NkCocoaBarreTitrePlacer(*f, nkentseu::NkCocoaPlacement::NK_COCOA_PLACEMENT_GAUCHE);
			break;
		case 3:
			(void)nkentseu::NkCocoaBarreTitrePlacer(*f, nkentseu::NkCocoaPlacement::NK_COCOA_PLACEMENT_DROITE);
			break;
		case 4:
			if ([w isZoomed])
				f->Restore();
			else
				f->Maximize();
			break;
		case 5:
			(void)nkentseu::NkCocoaBarreTitrePlacer(*f, nkentseu::NkCocoaPlacement::NK_COCOA_PLACEMENT_CENTRER);
			break;
		default:
			break;
	}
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
		// (21/12/2026, fenetres-place-1) la place retenue (Core/NkWindowPlace.h, voie generique, eprouvee sous Windows
		// par l'essai L de NkWindowSonde). NON PROUVEE sur un Mac.
		NkPlaceRendreGenerique(*this, config);
		return true;
	}

	void NkWindow::Close() {
		if (!mIsOpen) {
			return;
		}
		NkPlaceRetenirGenerique(*this, mConfig); // (21/12/2026, fenetres-place-1) avant toute destruction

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

		// (21/12/2026, coordinateur) LE CONTRAT COMMUN DES PLATEFORMES : la taille donnee est celle du CONTENU, en
		// PIXELS, celle que GetSize() rend (QueryContentSizePx), comme sous Win32. Avant, elle devenait la taille
		// du CADRE en POINTS : SetSize(GetSize()) n'etait pas l'identite, et la place retenue (NkWindowPlace)
		// faisait rapetisser la fenetre de la hauteur de la barre de titre a chaque lancement (CI des kits Mac,
		// run 50754714945 : 640x400 puis 368 puis 336 sur arm64, -28 px sur Intel), et l'aurait doublee sur un
		// ecran Retina (pixels pris pour des points). Le coin HAUT-GAUCHE reste en place (Cocoa compte depuis le bas).
		const NSRect frame = [mData.mNSWindow frame];
		const CGFloat scale = mData.mNSWindow.backingScaleFactor > 0.0 ? mData.mNSWindow.backingScaleFactor : 1.0;
		NSRect contenu = [mData.mNSWindow contentRectForFrameRect:frame];
		contenu.size.width = static_cast<CGFloat>(width) / scale;
		contenu.size.height = static_cast<CGFloat>(height) / scale;
		NSRect cadre = [mData.mNSWindow frameRectForContentRect:contenu];
		cadre.origin.x = frame.origin.x;
		cadre.origin.y = frame.origin.y + frame.size.height - cadre.size.height;
		[mData.mNSWindow setFrame:cadre display:YES];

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
		if ((w.styleMask & NSWindowStyleMaskFullScreen) == 0 && [w isZoomed]) {
			// (17/12/2026, fenetres-mac-3) LE CADRE D'AVANT EST LE NOTRE, PAS LE « USER STATE » D'APPKIT. Run 50110766896
			// (xcode-27) : apres notre Maximize (205,195 614x406 -> 0,60 1024x677), `zoom:` laissait la fenetre au cadre
			// agrandi, dans les deux courses ; dans la meme course, la memoire du delegue (cadreAvantAgrandi, prise par
			// windowShouldZoom:toFrame: AVANT chaque agrandissement, quel qu'en soit l'auteur : notre bouton, performZoom:,
			// le double-clic d'AppKit) valait bien 614x406 (le dezoom sous le pointeur, qui la lit, etait VERT). Comme
			// SW_RESTORE sous Win32, qui rend le placement que le systeme a retenu. La memoire sert une fois ; sans elle
			// (fenetre nee a la taille de l'ecran, jamais agrandie par zoom:), l'ancienne voie. NK_MAC_RESTAURER=appkit :
			// l'ancienne voie toujours (contre-epreuve du banc).
			NkCocoaWindowDelegate *delegue = (NkCocoaWindowDelegate *)mData.mDelegate;
			if (delegue != nil && delegue.aCadreAvantAgrandi && !NkCocoaMutation("NK_MAC_RESTAURER", "appkit") &&
				delegue.cadreAvantAgrandi.size.width >= 64.0 && delegue.cadreAvantAgrandi.size.height >= 64.0) {
				const NSRect avant = delegue.cadreAvantAgrandi;
				delegue.aCadreAvantAgrandi = NO;
				[w setFrame:avant display:YES animate:YES];
				return;
			}
			[w zoom:nil]; // retour au cadre d'avant l'agrandissement (le « user state » d'AppKit)
			return;
		}
		// (17/12/2026, M1) PLACEE A GAUCHE OU A DROITE (NkCocoaBarreTitrePlacer) : retour au cadre d'avant, comme une
		// fenetre rangee par le systeme. Seulement si elle n'a pas bouge depuis (sinon ce cadre est le sien).
		NkCocoaWindowDelegate *d = (NkCocoaWindowDelegate *)mData.mDelegate;
		if (d && d.place && (w.styleMask & NSWindowStyleMaskFullScreen) == 0) {
			d.place = NO;
			if (NkCocoaCadresProches(w.frame, d.cadrePlace))
				[w setFrame:d.cadreAvantPlacement display:YES animate:YES];
		}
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

	// (17/12/2026, M1, fenetres-mac-1) LE GLISSER NATIF, ET LA FENETRE AGRANDIE QUI SE DEZOOME SOUS LE POINTEUR.
	// `performWindowDragWithEvent:` rend le deplacement au SYSTEME : c'est lui qui range alors la fenetre (bords de
	// l'ecran, Mission Control, autre bureau), comme une barre de titre du Mac. Avant, l'evenement passe etait
	// `[NSApp currentEvent]` tel quel : quand le kit lance le glisser APRES son image (armement a 5 px), ce peut etre un
	// mouvement sans bouton, ou un evenement d'une autre fenetre. On garde l'appui ou le glissement du bouton gauche de
	// CETTE fenetre ; sinon, bouton encore enfonce, un appui refait au point courant ; bouton relache : plus rien a tirer.
	// Une fenetre agrandie (ou placee a gauche/droite) reprend d'abord sa taille d'avant SOUS LE POINTEUR (meme fraction
	// de la largeur, meme distance au haut), en coordonnees ECRAN d'AppKit ; NK_MAC_GLISSER=sans-dezoom : l'ancien
	// glisser d'une fenetre agrandie, qui la deplacait grande.
	//   L'ancien corps, garde pour la lecture :
	//     NSEvent *ev = [NSApp currentEvent];
	//     if (ev) [mData.mNSWindow performWindowDragWithEvent:ev];
	// (17/12/2026, fenetres-mac-2) La voie prise par le dernier appel, LUE par la sonde de la CI (NK_SONDE_FENETRE_MAC) :
	// 0 jamais appele, 1 plein ecran, 2 bouton deja relache, 3 appui refait, 4 appui courant, 5 glissement courant.
	static int sNkCocoaVoieGlisser = 0;

	void NkWindow::BeginDragMove() {
		NSWindow *w = mData.mNSWindow;
		sNkCocoaVoieGlisser = 1;
		if (!w || (w.styleMask & NSWindowStyleMaskFullScreen) != 0)
			return; // plein ecran : rien a deplacer
		NSEvent *ev = [NSApp currentEvent];
		const bool utilisable = ev != nil && [ev window] == w &&
								([ev type] == NSEventTypeLeftMouseDown || [ev type] == NSEventTypeLeftMouseDragged);
		sNkCocoaVoieGlisser = utilisable ? ([ev type] == NSEventTypeLeftMouseDown ? 4 : 5) : 2;
		if (!utilisable) {
			if (([NSEvent pressedMouseButtons] & 1u) == 0)
				return;
			sNkCocoaVoieGlisser = 3;
			ev = [NSEvent mouseEventWithType:NSEventTypeLeftMouseDown
									location:[w mouseLocationOutsideOfEventStream]
							   modifierFlags:0
								   timestamp:[[NSProcessInfo processInfo] systemUptime]
								windowNumber:w.windowNumber
									 context:nil
								 eventNumber:0
								  clickCount:1
									pressure:1.0f];
			if (ev == nil)
				return;
		}
		NkCocoaDezoomerSousLePointeur(w, (NkCocoaWindowDelegate *)mData.mDelegate, [NSEvent mouseLocation]);
		[w performWindowDragWithEvent:ev];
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

	// (17/12/2026, M1, fenetres-mac-1) LES CURSEURS DU MAC. NkWindowCursor.cpp refusait macOS (« non cables ») : ils le
	// sont ici, l'Objective-C ne vivant que dans un .mm. Les diagonales n'ont pas de nom public avant macOS 15 : celles
	// des bords de fenetre du systeme (`_windowResize...`, lues si elles existent), sinon la croix. Le curseur est rendu
	// par la vue (cursorUpdate:, zones de curseur) et pose tout de suite seulement s'il CHANGE et que la souris est sur
	// le contenu : l'application le rappelle a chaque image, AppKit garde ainsi ses curseurs de bord.
	// NK_MAC_CURSEUR=refus : l'ancien refus nomme (contre-epreuve).
	static NSCursor *NkCocoaCurseurDiagonal(bool nordOuestSudEst) {
		SEL nom = NSSelectorFromString(nordOuestSudEst ? @"_windowResizeNorthWestSouthEastCursor"
													  : @"_windowResizeNorthEastSouthWestCursor");
		if ([NSCursor respondsToSelector:nom]) {
			id curseur = [(id)[NSCursor class] performSelector:nom];
			if ([curseur isKindOfClass:[NSCursor class]])
				return (NSCursor *)curseur;
		}
		return [NSCursor crosshairCursor];
	}

	static NSCursor *NkCocoaCurseur(NkWindow::NkCursorType type) {
		switch (type) {
			case NkWindow::NkCursorType::TextInput:
				return [NSCursor IBeamCursor];
			case NkWindow::NkCursorType::Hand:
				return [NSCursor pointingHandCursor];
			case NkWindow::NkCursorType::ResizeNS:
				return [NSCursor resizeUpDownCursor];
			case NkWindow::NkCursorType::ResizeWE:
				return [NSCursor resizeLeftRightCursor];
			case NkWindow::NkCursorType::ResizeNWSE:
				return NkCocoaCurseurDiagonal(true);
			case NkWindow::NkCursorType::ResizeNESW:
				return NkCocoaCurseurDiagonal(false);
			case NkWindow::NkCursorType::Arrow:
			default:
				return [NSCursor arrowCursor];
		}
	}

	void NkWindow::SetCursor(NkCursorType cursor) {
		if (NkCocoaMutation("NK_MAC_CURSEUR", "refus")) {
			NkWindowRefuserMethode("SetCursor", "Cocoa",
								   "La forme du curseur n'est implementee que sur Win32 ; "
								   "les curseurs natifs de ce dorsal ne sont pas encore cables.");
			return;
		}
		NSWindow *w = mData.mNSWindow;
		NSView *vue = mData.mNSView;
		if (!w || !vue || ![vue isKindOfClass:[NkCocoaContentView class]])
			return; // fenetre externe : sa vue n'est pas la notre, son curseur appartient a son hote
		@autoreleasepool {
			NSCursor *curseur = NkCocoaCurseur(cursor);
			if (![(NkCocoaContentView *)vue nkPoserCurseur:curseur type:static_cast<int>(cursor)])
				return; // inchange : la vue le rend deja (et AppKit garde ses curseurs de bord)
			const NSPoint p = [vue convertPoint:[w mouseLocationOutsideOfEventStream] fromView:nil];
			if (NSPointInRect(p, [vue bounds]) && ![w inLiveResize])
				[curseur set];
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
			if (!b) {
				printf("[fenetre-mac] %s : bouton %s absent\n", moment, noms[i]);
				continue;
			}
			if (b.hidden) { // (17/12/2026, M1) present mais CACHE : ce sont nos boutons qui le remplacent
				printf("[fenetre-mac] %s : bouton %s cache\n", moment, noms[i]);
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

	// (17/12/2026, M1, fenetres-mac-1) NOS BOUTONS, PAS CEUX DU SYSTEME. Rodolf (17/12) : « biensur ca doit etre sur nos
	// system personaliser pas ceux natif ». Les trois boutons d'une fenetre a barre integree sont CACHES (pas retires :
	// AppKit les garde, le menu Fenetre -- performZoom:, performMiniaturize: -- et le plein ecran continuent d'agir).
	// AppKit les remontre parfois (sortie du plein ecran, fenetre redevenue cle) : appele a chacun de ces moments et a
	// chaque lecture de la barre. Seulement les fenetres integrees : une fenetre a cadre garde les boutons du systeme.
	// NK_MAC_BARRE=boutons-systeme : l'etat du 14/12 (boutons du systeme visibles), contre-epreuve des bancs.
	static bool NkCocoaBoutonsSystemeVoulus() {
		return NkCocoaMutation("NK_MAC_BARRE", "boutons-systeme");
	}

	static void NkCocoaCacherBoutonsSysteme(NSWindow *w) {
		if (!w || NkCocoaBoutonsSystemeVoulus() || !NkCocoaBarreEstIntegree(w))
			return;
		const NSWindowButton boutons[3] = {NSWindowCloseButton, NSWindowMiniaturizeButton, NSWindowZoomButton};
		for (int i = 0; i < 3; ++i) {
			NSButton *b = [w standardWindowButton:boutons[i]];
			if (b && !b.hidden)
				b.hidden = YES;
		}
	}

	// (17/12/2026, M1) UNE FENETRE AGRANDIE (zoom) OU PLACEE (moitie d'ecran) QU'ON TIRE REPREND SA TAILLE D'AVANT, SOUS
	// LE POINTEUR : meme fraction de la largeur, meme distance au haut (bornee a la nouvelle hauteur). Tout en points
	// ECRAN d'AppKit (origine en bas a gauche de l'ecran principal) : le pointeur vient de [NSEvent mouseLocation], le
	// cadre de [w frame] -- aucune coordonnee cliente prise pour une coordonnee ecran. Rend vrai si le cadre a change.
	static bool NkCocoaDezoomerSousLePointeur(NSWindow *w, NkCocoaWindowDelegate *d, NSPoint pointeur) {
		if (!w || NkCocoaMutation("NK_MAC_GLISSER", "sans-dezoom") || (w.styleMask & NSWindowStyleMaskFullScreen) != 0)
			return false;
		const NSRect f = w.frame;
		const bool placee = d != nil && d.place && NkCocoaCadresProches(f, d.cadrePlace);
		const bool zoomee = [w isZoomed] != NO;
		if (!zoomee && !placee)
			return false;
		NSSize taille = NSZeroSize;
		if (placee)
			taille = d.cadreAvantPlacement.size;
		else if (d != nil && d.aCadreAvantAgrandi)
			taille = d.cadreAvantAgrandi.size;
		if (taille.width < 64.0 || taille.height < 64.0) // aucun cadre d'avant connu : les deux tiers
			taille = NSMakeSize(floor(f.size.width * 2.0 / 3.0), floor(f.size.height * 2.0 / 3.0));
		if (taille.width > f.size.width)
			taille.width = f.size.width;
		if (taille.height > f.size.height)
			taille.height = f.size.height;
		CGFloat fraction = f.size.width > 0.0 ? (pointeur.x - f.origin.x) / f.size.width : 0.5;
		if (fraction < 0.0)
			fraction = 0.0;
		if (fraction > 1.0)
			fraction = 1.0;
		CGFloat depuisLeHaut = NSMaxY(f) - pointeur.y;
		if (depuisLeHaut < 0.0)
			depuisLeHaut = 0.0;
		if (depuisLeHaut > taille.height - 1.0)
			depuisLeHaut = taille.height - 1.0;
		NSRect n;
		n.size = taille;
		n.origin.x = floor(pointeur.x - fraction * taille.width + 0.5);
		n.origin.y = floor(pointeur.y + depuisLeHaut - taille.height + 0.5);
		if (d != nil)
			d.place = NO;
		[w setFrame:n display:YES animate:NO];
		return true;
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
			// (17/12/2026, fenetres-mac-2) EXPERIENCE DE LA CI, jamais pour l'utilisateur (la variable n'existe que dans le
			// banc) : une fenetre que le systeme ne deplace plus par sa barre. La course « immobile » dit si la bande de
			// titre reste alors immobile ET si performWindowDragWithEvent: (BeginDragMove) la deplace encore.
			if (NkCocoaMutation("NK_MAC_BANDE", "immobile"))
				w.movable = NO;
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
		NkCocoaCacherBoutonsSysteme(w); // (17/12/2026, M1) nos boutons, pas ceux du systeme (sauf contre-epreuve)
		NkCocoaSonderFenetre(w, "barre integree"); // NK_SONDE_FENETRE_MAC : l'etat d'APRES. Sinon : rien.
		NkCocoaSondeGestesPlanifier(&fenetre);	   // (17/12/2026, M1) NK_SONDE_FENETRE_MAC : les gestes. Sinon : rien.
		return NkCocoaBarreEstIntegree(w);
	}

	NkCocoaBarreTitreInfo NkCocoaBarreTitreLire(const NkWindow &fenetre) {
		NkCocoaBarreTitreInfo info;
		NSWindow *w = fenetre.mData.mNSWindow;
		if (!w || !NkCocoaBarreEstIntegree(w))
			return info;
		// (17/12/2026, M1) NOS boutons : ceux du systeme sont caches (et recaches s'AppKit les a remontres) ; `integree`
		// ne dit vrai que s'ils sont visibles (contre-epreuve NK_MAC_BARRE=boutons-systeme), comme le 14/12.
		NkCocoaCacherBoutonsSysteme(w);
		info.titree = true;
		{
			NSButton *fermer = [w standardWindowButton:NSWindowCloseButton];
			info.boutonsSysteme = fermer != nil && !fermer.hidden;
		}
		info.integree = info.boutonsSysteme;
		info.zoomee = [w isZoomed] != NO;
		{
			NkCocoaWindowDelegate *d = (NkCocoaWindowDelegate *)fenetre.mData.mDelegate;
			info.placee = d != nil && d.place && NkCocoaCadresProches(w.frame, d.cadrePlace);
		}
		// La barre des menus : en plein ecran, elle ne descend que quand la souris touche le haut ; notre barre se pose
		// alors dessous (encoche comprise : safeAreaInsets).
		{
			const CGFloat echelleMenus = w.backingScaleFactor;
			CGFloat hauteur = [[NSApp mainMenu] menuBarHeight];
			if (@available(macOS 12.0, *)) {
				NSScreen *ecran = w.screen;
				if (ecran != nil && ecran.safeAreaInsets.top > hauteur)
					hauteur = ecran.safeAreaInsets.top;
			}
			info.menusVisibles = [NSMenu menuBarVisible] != NO;
			info.hauteurMenus = static_cast<float32>(hauteur * echelleMenus);
		}
		if ((w.styleMask & NSWindowStyleMaskFullScreen) != 0) {
			info.pleinEcran = true; // AppKit cache la barre en plein ecran : rien a reserver
			return info;
		}
		if (!info.boutonsSysteme)
			return info; // (17/12/2026, M1) nos boutons : rien a reserver pour ceux du systeme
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

	// =========================================================================
	// (17/12/2026, M1, fenetres-mac-1) PLACER A GAUCHE / A DROITE, et le menu de notre bouton agrandir
	// =========================================================================
	// Rodolf (17/12) : « pas d'agrandissement ni de basculade a droite pour agrandire la fenetre comme les applications
	// autre ». Le systeme range une fenetre qu'on TIRE contre un bord (glisser natif, BeginDragMove) ; ces fonctions
	// donnent les memes places a notre bouton : la moitie de la partie UTILE de l'ecran de la fenetre (visibleFrame : sans
	// la barre des menus ni le Dock), sans descendre sous la taille minimale de l'application. NK_MAC_PLACER=ecran : l'ecran
	// ENTIER (sous la barre des menus et le Dock), le defaut classique, pour la contre-epreuve.

	static id NkCocoaAutoLiberer(id objet) {
#if !__has_feature(objc_arc)
		return [objet autorelease];
#else
		return objet;
#endif
	}

	bool NkCocoaBarreTitrePlacer(NkWindow &fenetre, NkCocoaPlacement placement) {
		NSWindow *w = fenetre.mData.mNSWindow;
		if (!w || (w.styleMask & NSWindowStyleMaskFullScreen) != 0)
			return false;
		if (placement == NkCocoaPlacement::NK_COCOA_PLACEMENT_REMPLIR) {
			fenetre.Maximize(); // le zoom du Mac : AppKit garde le cadre d'avant, Restore() y revient
			return [w isZoomed] != NO;
		}
		NSScreen *ecran = w.screen != nil ? w.screen : [NSScreen mainScreen];
		if (ecran == nil)
			return false;
		const NSRect utile = NkCocoaMutation("NK_MAC_PLACER", "ecran") ? ecran.frame : ecran.visibleFrame;
		const NSRect f = w.frame;
		const NSSize mini = [w contentMinSize]; // contenu pleine taille : le contenu EST le cadre
		const CGFloat moitie = floor(utile.size.width / 2.0);
		NSRect n = utile;
		switch (placement) {
			case NkCocoaPlacement::NK_COCOA_PLACEMENT_GAUCHE:
				n.size.width = moitie;
				break;
			case NkCocoaPlacement::NK_COCOA_PLACEMENT_DROITE:
				n.size.width = utile.size.width - moitie;
				break;
			case NkCocoaPlacement::NK_COCOA_PLACEMENT_CENTRER:
			default:
				n.size.width = f.size.width < utile.size.width ? f.size.width : utile.size.width;
				n.size.height = f.size.height < utile.size.height ? f.size.height : utile.size.height;
				break;
		}
		if (n.size.width < mini.width)
			n.size.width = mini.width;
		if (n.size.height < mini.height)
			n.size.height = mini.height;
		switch (placement) {
			case NkCocoaPlacement::NK_COCOA_PLACEMENT_GAUCHE:
				n.origin.x = utile.origin.x;
				n.origin.y = NSMaxY(utile) - n.size.height; // collee en haut
				break;
			case NkCocoaPlacement::NK_COCOA_PLACEMENT_DROITE:
				n.origin.x = NSMaxX(utile) - n.size.width;
				n.origin.y = NSMaxY(utile) - n.size.height;
				break;
			case NkCocoaPlacement::NK_COCOA_PLACEMENT_CENTRER:
			default:
				n.origin.x = floor(utile.origin.x + (utile.size.width - n.size.width) / 2.0);
				n.origin.y = floor(utile.origin.y + (utile.size.height - n.size.height) / 2.0);
				break;
		}
		NkCocoaWindowDelegate *d = (NkCocoaWindowDelegate *)fenetre.mData.mDelegate;
		if (d != nil) {
			const bool dejaPlacee = d.place && NkCocoaCadresProches(f, d.cadrePlace);
			if (!dejaPlacee) // de gauche a droite : le cadre d'avant reste celui d'avant la PREMIERE place
				d.cadreAvantPlacement = ([w isZoomed] && d.aCadreAvantAgrandi) ? d.cadreAvantAgrandi : f;
			d.place = (placement != NkCocoaPlacement::NK_COCOA_PLACEMENT_CENTRER) ? YES : NO;
			d.cadrePlace = n;
		}
		[w setFrame:n display:YES animate:YES];
		// (17/12/2026, fenetres-mac-2) Le cadre que la fenetre A, pas celui demande : AppKit peut le contraindre (barre de
		// titre sous la barre des menus, hauteur ramenee a l'ecran utile), et Restore() comme le glisser ne
		// reconnaitraient plus une fenetre placee. Si le cadre n'a pas encore bouge (animation pas finie), le demande.
		if (d != nil) {
			const NSRect obtenu = w.frame;
			if (!NkCocoaCadresProches(obtenu, f))
				d.cadrePlace = obtenu;
		}
		return true;
	}

	static void NkCocoaMenuAjouter(NSMenu *menu, NkCocoaMenuAgrandirCible *cible, NSString *titre, long etiquette,
								   bool active) {
		NSMenuItem *entree = NkCocoaAutoLiberer([[NSMenuItem alloc] initWithTitle:titre
																		   action:@selector(nkChoisir:)
																	keyEquivalent:@""]);
		entree.target = cible;
		entree.tag = etiquette;
		entree.enabled = active ? YES : NO;
		[menu addItem:entree];
	}

	// Le menu, construit sans etre ouvert : la sonde de la CI joue ses entrees (performActionForItemAtIndex:).
	static NSMenu *NkCocoaMenuAgrandirConstruire(NkWindow &fenetre, NkCocoaMenuAgrandirCible *cible) {
		NSWindow *w = fenetre.mData.mNSWindow;
		const bool plein = w != nil && (w.styleMask & NSWindowStyleMaskFullScreen) != 0;
		const bool zoomee = w != nil && [w isZoomed];
		NSMenu *menu = NkCocoaAutoLiberer([[NSMenu alloc] initWithTitle:@"Agrandir"]);
		[menu setAutoenablesItems:NO];
		NkCocoaMenuAjouter(menu, cible, plein ? @"Quitter le plein écran" : @"Plein écran", 1, true);
		[menu addItem:[NSMenuItem separatorItem]];
		NkCocoaMenuAjouter(menu, cible, @"Placer à gauche de l'écran", 2, !plein);
		NkCocoaMenuAjouter(menu, cible, @"Placer à droite de l'écran", 3, !plein);
		[menu addItem:[NSMenuItem separatorItem]];
		NkCocoaMenuAjouter(menu, cible, zoomee ? @"Restaurer" : @"Remplir l'écran", 4, !plein);
		NkCocoaMenuAjouter(menu, cible, @"Centrer", 5, !plein);
		return menu;
	}

	bool NkCocoaBarreTitreMenuAgrandir(NkWindow &fenetre, float32 xPx, float32 yPx) {
		NSWindow *w = fenetre.mData.mNSWindow;
		NSView *vue = fenetre.mData.mNSView;
		if (!w || !vue)
			return false;
		NkCocoaMenuAgrandirCible *cible = [[NkCocoaMenuAgrandirCible alloc] init];
		cible.nkWindow = &fenetre;
		NSMenu *menu = NkCocoaMenuAgrandirConstruire(fenetre, cible);
		const CGFloat echelle = w.backingScaleFactor > 0.0 ? w.backingScaleFactor : 1.0;
		NSPoint p = NSMakePoint(static_cast<CGFloat>(xPx) / echelle, static_cast<CGFloat>(yPx) / echelle);
		if (![vue isFlipped])
			p.y = vue.bounds.size.height - p.y; // pixels clients (haut a gauche) -> points de la vue (bas a gauche)
		// Synchrone : le suivi du menu rend la main apres l'envoi de l'action choisie.
		const BOOL choisi = [menu popUpMenuPositioningItem:nil atLocation:p inView:vue];
#if !__has_feature(objc_arc)
		[cible release];
#endif
		return choisi != NO;
	}

	// =========================================================================
	// (17/12/2026, M1, fenetres-mac-1) LA SONDE DES GESTES DE LA CI (NK_SONDE_FENETRE_MAC), lue par
	// .github/scripts/banc-fenetre-mac.sh. Chaque ligne est LUE SUR APPKIT (cadres, etats, boutons, curseur), jamais sur
	// notre propre etat. Aucun Mac chez Rihen : c'est le seul temoin de M1 qui ne soit pas une lecture du code.
	//   T0 (4 s apres l'integration, dans la boucle de l'application) : boutons caches, notre agrandir, restaurer, dezoom
	//      sous le pointeur, placer a gauche/droite, menu de notre bouton, menu Fenetre, reduire, curseur, plein ecran ;
	//      puis un VRAI geste (CGEventPost, fil a part) au coin bas droit : la pompe de l'application le recoit.
	//   T1 (3,5 s plus tard) : le bilan du redimensionnement en direct (images rendues), puis les glisser natifs et la
	//      bande de titre, joues par une petite boucle a nous (l'application ne voit pas ces gestes).
	//   T2 (6 s plus tard) : Cmd+Q (terminate:) -> la demande va aux fenetres, et terminate: revient (annule).
	// Les gestes reels exigent que le runner laisse poster des evenements : sinon la sonde le DIT (recus=0) et le banc
	// marque ces temoins INCONNU, jamais VERT. Sans la variable : rien de tout cela n'existe.
	// (17/12/2026, fenetres-mac-2) UN TEMOIN QUI NE PEUT PAS VOIR LE DIT : sa ligne porte « -> NON OBSERVABLE (raison) » a
	// la place du verdict, et le banc l'ecrit INCONNU (ni VERT, ni ROUGE comme un defaut). Raisons : le cadre de reference
	// est deja le cadre agrandi (ecran plus petit que l'application) ; l'appui du geste n'est pas arrive ou le pointeur
	// n'a pas atteint son point d'arrivee ; aucun redimensionnement du systeme n'a commence ; la contre-epreuve donne ici
	// le meme cadre que le correctif. Le runner xcode-27 a un ecran de 1024x768 : la sonde y pose SA taille minimale
	// (30 % de l'ecran utile) le temps des gestes, et rend celle de l'application a la fin.
	// =========================================================================
	static bool NkCocoaSondeActive() {
		const char *sonde = getenv("NK_SONDE_FENETRE_MAC");
		return sonde && sonde[0] && sonde[0] != '0';
	}

	static void NkCocoaSondeAttendre(double secondes) {
		[[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:secondes]];
	}

	static NkWindow *NkCocoaSondeVivante(NkWindow *f) {
		NkWESystem &systeme = NkWESystem::Instance();
		const uint32 n = systeme.GetWindowCount();
		for (uint32 i = 0; i < n; ++i) {
			if (systeme.GetWindowAt(i) == f)
				return (f->mData.mNSWindow != nil) ? f : nullptr;
		}
		return nullptr;
	}

	// Point ecran d'AppKit (origine en bas a gauche de l'ecran principal) -> point Quartz (origine en haut a gauche).
	static CGPoint NkCocoaVersQuartz(NSPoint p) {
		NSArray *ecrans = [NSScreen screens];
		const CGFloat h = ecrans.count > 0 ? [(NSScreen *)[ecrans objectAtIndex:0] frame].size.height : 0.0;
		return CGPointMake(p.x, h - p.y);
	}

	static void NkCocoaSondePoster(CGEventType type, CGPoint p, int64_t clics) {
		CGEventRef e = CGEventCreateMouseEvent(nullptr, type, p, kCGMouseButtonLeft);
		if (e == nullptr)
			return;
		CGEventSetIntegerValueField(e, kCGMouseEventClickState, clics);
		CGEventPost(kCGHIDEventTap, e);
		CFRelease(e);
	}

	// Un appui, un glisser en 12 pas, un relachement, sur un fil a part (la boucle principale doit tourner pour les
	// recevoir). Les points sont convertis AVANT, sur le fil principal (NSScreen n'est pas lisible ailleurs).
	static void NkCocoaSondeGeste(NSPoint depart, NSPoint arrivee, double delai) {
		const CGPoint a = NkCocoaVersQuartz(depart);
		const CGPoint b = NkCocoaVersQuartz(arrivee);
		dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
			usleep(static_cast<useconds_t>(delai * 1000000.0));
			NkCocoaSondePoster(kCGEventMouseMoved, a, 0);
			usleep(150000);
			NkCocoaSondePoster(kCGEventLeftMouseDown, a, 1);
			usleep(200000);
			for (int i = 1; i <= 12; ++i) {
				const CGFloat t = static_cast<CGFloat>(i) / 12.0;
				NkCocoaSondePoster(kCGEventLeftMouseDragged, CGPointMake(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t), 1);
				usleep(40000);
			}
			usleep(200000);
			NkCocoaSondePoster(kCGEventLeftMouseUp, b, 1);
		});
	}

	static void NkCocoaSondeDoubleClic(NSPoint p, double delai) {
		const CGPoint a = NkCocoaVersQuartz(p);
		dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
			usleep(static_cast<useconds_t>(delai * 1000000.0));
			NkCocoaSondePoster(kCGEventMouseMoved, a, 0);
			usleep(150000);
			NkCocoaSondePoster(kCGEventLeftMouseDown, a, 1);
			usleep(60000);
			NkCocoaSondePoster(kCGEventLeftMouseUp, a, 1);
			usleep(90000);
			NkCocoaSondePoster(kCGEventLeftMouseDown, a, 2);
			usleep(60000);
			NkCocoaSondePoster(kCGEventLeftMouseUp, a, 2);
		});
	}

	struct NkCocoaSondeBilan {
			int appuis = 0;
			int glisses = 0;
			int relaches = 0;
			bool lance = false;
	};

	// Notre petite boucle : elle envoie les evenements a AppKit (comme la pompe) SANS les traduire pour l'application,
	// et appelle BeginDragMove comme le kit : `quand` 1 sur l'appui, 2 sur le premier glissement (le kit arme a 5 px), 0
	// jamais. Elle rend la main au relachement, ou au bout de `duree`.
	// (17/12/2026, fenetres-mac-2) ... au relachement du `relaches`-ieme appui. Avant : au premier relachement suivi de
	// 50 ms sans evenement -- un double-clic (90 ms entre les deux clics) s'y arretait apres le premier, et le second
	// clic, puis le geste suivant, tombaient dans la boucle d'apres (run 50100576141 : « appui=2 glisse=21 »).
	static NkCocoaSondeBilan NkCocoaSondeBoucle(NkWindow *f, double duree, int quand, int relaches) {
		NkCocoaSondeBilan bilan;
		NSDate *fin = [NSDate dateWithTimeIntervalSinceNow:duree];
		bool fini = false;
		while (!fini && [fin timeIntervalSinceNow] > 0.0) {
			@autoreleasepool {
				NSEvent *ev = [NSApp nextEventMatchingMask:NSEventMaskAny
												 untilDate:[NSDate dateWithTimeIntervalSinceNow:0.05]
													inMode:NSDefaultRunLoopMode
												   dequeue:YES];
				if (ev == nil) {
					fini = bilan.relaches >= relaches && bilan.appuis == bilan.relaches;
				} else {
					const NSEventType t = [ev type];
					if (t == NSEventTypeLeftMouseDown)
						++bilan.appuis;
					else if (t == NSEventTypeLeftMouseDragged)
						++bilan.glisses;
					else if (t == NSEventTypeLeftMouseUp)
						++bilan.relaches;
					NkCocoaPompeEntrer();
					[NSApp sendEvent:ev];
					NkCocoaPompeSortir();
					const bool declencheur = (quand == 1 && t == NSEventTypeLeftMouseDown) ||
											 (quand == 2 && t == NSEventTypeLeftMouseDragged);
					if (!bilan.lance && declencheur) {
						bilan.lance = true;
						f->BeginDragMove();
					}
				}
			}
		}
		return bilan;
	}

	// (17/12/2026, fenetres-mac-2) LES RESTES DU GESTE D'AVANT (un relachement tardif, des evenements rendus par AppKit)
	// partent a AppKit comme dans la pompe, AVANT le geste suivant : ils ne sont pas comptes pour lui.
	static void NkCocoaSondeVider() {
		bool vide = false;
		for (int i = 0; i < 256 && !vide; ++i) {
			@autoreleasepool {
				NSEvent *ev = [NSApp nextEventMatchingMask:NSEventMaskAny
												 untilDate:[NSDate distantPast]
													inMode:NSDefaultRunLoopMode
												   dequeue:YES];
				if (ev == nil) {
					vide = true;
				} else {
					NkCocoaPompeEntrer();
					[NSApp sendEvent:ev];
					NkCocoaPompeSortir();
				}
			}
		}
	}

	// (17/12/2026, fenetres-mac-2) LE POINTEUR EST-IL ARRIVE AU BOUT DU GESTE ? Lu sur AppKit apres coup. Un geste dont le
	// pointeur n'a pas atteint son point d'arrivee (point hors de l'ecran ramene au bord, runner qui refuse de poster) n'a
	// rien montre : son temoin est NON OBSERVABLE.
	static bool NkCocoaSondePointeurArrive(NSPoint attendu) {
		const NSPoint p = [NSEvent mouseLocation];
		return fabs(p.x - attendu.x) <= 3.0 && fabs(p.y - attendu.y) <= 3.0;
	}

	// La voie prise par BeginDragMove (sNkCocoaVoieGlisser), en mots pour la ligne de la sonde.
	static const char *NkCocoaSondeNomVoie(int voie) {
		switch (voie) {
			case 1:
				return "plein ecran ou sans fenetre";
			case 2:
				return "bouton deja relache";
			case 3:
				return "appui refait";
			case 4:
				return "appui courant";
			case 5:
				return "glissement courant";
			default:
				return "jamais appele";
		}
	}

	static int NkCocoaSondeBoutonsCaches(NSWindow *w) {
		const NSWindowButton boutons[3] = {NSWindowCloseButton, NSWindowMiniaturizeButton, NSWindowZoomButton};
		int caches = 0;
		for (int i = 0; i < 3; ++i) {
			NSButton *b = [w standardWindowButton:boutons[i]];
			if (b != nil && b.hidden)
				++caches;
		}
		return caches;
	}

	// La moitie attendue, calculee ICI depuis AppKit (visibleFrame, taille minimale), sans le code qui place.
	static NSRect NkCocoaSondeMoitie(NSRect utile, NSSize mini, bool gauche) {
		const CGFloat moitie = floor(utile.size.width / 2.0);
		NSRect n = utile;
		n.size.width = gauche ? moitie : utile.size.width - moitie;
		if (n.size.width < mini.width)
			n.size.width = mini.width;
		if (n.size.height < mini.height)
			n.size.height = mini.height;
		n.origin.x = gauche ? utile.origin.x : NSMaxX(utile) - n.size.width;
		n.origin.y = NSMaxY(utile) - n.size.height;
		return n;
	}

	static void NkCocoaSondeDireCadre(const char *quoi, NSRect r) {
		printf("%s %.0f,%.0f %.0fx%.0f", quoi, r.origin.x, r.origin.y, r.size.width, r.size.height);
	}

	struct NkCocoaSondeEtat {
			NkWindow *fenetre = nullptr;
			NSRect cadre = NSZeroRect; ///< le cadre de reference des gestes (F0)
			bool distinct = false;	   ///< F0 n'est ni agrandi ni de la taille de l'ecran utile : agrandir et restaurer se voient
			NSSize miniApp = NSZeroSize; ///< la taille minimale de l'application, rendue a la fin des gestes
			bool miniPose = false;		 ///< la sonde a pose la sienne (ecran plus petit que l'application)
			long images = 0;
			long suivis = 0;
			unsigned long appuisRendus = 0;
			unsigned long appuisVus = 0; ///< appuis gauches sortis de la file par la pompe, avant le geste
			NSRect avantRedim = NSZeroRect;
			NSPoint finRedim = NSZeroPoint; ///< ou le geste du redimensionnement doit laisser le pointeur
			int tentative = 0;
			int recus = 0; ///< evenements souris recus par nos boucles (0 : le runner ne laisse pas poster)
	};
	static NkCocoaSondeEtat sSonde;

	// La raison commune des temoins d'agrandissement quand le cadre de reference ne peut pas etre plus petit que l'ecran.
	static const char *const kNkCocoaSondeIndistinct =
		"le cadre de reference est deja le cadre agrandi : l'ecran utile est plus petit que la taille minimale";
	static const char *const kNkCocoaSondeGesteAbsent =
		"le geste n'est pas arrive : aucun appui recu, ou le pointeur n'a pas atteint son point d'arrivee";

	static void NkCocoaSondeT1();
	static void NkCocoaSondeT2();

	static void NkCocoaSondeLancerRedim(NSWindow *w, NkCocoaWindowDelegate *d) {
		[w setFrame:sSonde.cadre display:YES];
		[w makeKeyAndOrderFront:nil];
		NkCocoaSondeAttendre(0.4);
		sSonde.images = d != nil ? d.imagesRedim : 0;
		sSonde.suivis = d != nil ? d.redimsVus : 0;
		sSonde.appuisRendus = NkCocoaAppuisDuSysteme();
		sSonde.appuisVus = NkCocoaAppuisVusParLaPompe();
		sSonde.avantRedim = w.frame;
		const NSRect r = w.frame;
		// Le coin bas droit, a 1 pt DANS la fenetre (1re tentative), puis a 3 pt DEHORS (la zone de bord d'AppKit
		// deborde du cadre) si AppKit n'a pas ouvert de redimensionnement. (fenetres-mac-2) L'arrivee reste dans l'ecran
		// (60 pt a droite, 40 pt plus bas) : un point hors de l'ecran est ramene au bord par le systeme.
		const CGFloat ecart = sSonde.tentative == 0 ? -1.0 : 3.0;
		const NSPoint coin = NSMakePoint(NSMaxX(r) + ecart, NSMinY(r) - ecart);
		sSonde.finRedim = NSMakePoint(coin.x + 60.0, coin.y - 40.0);
		NkCocoaSondeGeste(coin, sSonde.finRedim, 0.3);
		printf("[fenetre-mac] gestes : redimensionnement en direct lance (tentative %d, coin %.0f,%.0f ; arrivee %.0f,%.0f)\n",
			   sSonde.tentative + 1, coin.x, coin.y, sSonde.finRedim.x, sSonde.finRedim.y);
		fflush(stdout);
		[NSTimer scheduledTimerWithTimeInterval:3.5
										repeats:NO
										  block:^(NSTimer *minuterie) {
											(void)minuterie;
											NkCocoaSondeT1();
										  }];
	}

	static void NkCocoaSondeT0() {
		NkWindow *f = NkCocoaSondeVivante(sSonde.fenetre);
		if (f == nullptr) {
			printf("[fenetre-mac] gestes : fenetre disparue avant la sonde\n");
			fflush(stdout);
			return;
		}
		NSWindow *w = f->mData.mNSWindow;
		NkCocoaWindowDelegate *d = (NkCocoaWindowDelegate *)f->mData.mDelegate;
		printf("[fenetre-mac] gestes : debut\n");
		// 1. Les boutons du systeme
		printf("[fenetre-mac] gestes : boutons du systeme caches=%d/3\n", NkCocoaSondeBoutonsCaches(w));
		// Le cadre de reference : 60 % de la partie utile de l'ecran. (17/12/2026, fenetres-mac-2) Il doit etre PLUS PETIT
		// que l'ecran utile, sinon agrandir, restaurer, dezoomer et placer ne changent rien de visible et leurs temoins ne
		// peuvent pas rougir (run 50100576141 : ecran utile 1024x677, minimum de NKCode 1280x720 : F0 etait le cadre
		// agrandi). Quand le minimum de l'application l'empeche, la SONDE pose le sien (30 % de l'ecran utile) le temps des
		// gestes, et rend celui de l'application a la fin. Sous NK_SONDE_FENETRE_MAC seulement : jamais pour l'utilisateur.
		NSScreen *ecran = w.screen != nil ? w.screen : [NSScreen mainScreen];
		const NSRect utile = ecran.visibleFrame;
		sSonde.miniApp = [w contentMinSize];
		NSRect f0 = NSMakeRect(0.0, 0.0, floor(utile.size.width * 0.6), floor(utile.size.height * 0.6));
		if (sSonde.miniApp.width > f0.size.width || sSonde.miniApp.height > f0.size.height) {
			[w setContentMinSize:NSMakeSize(floor(utile.size.width * 0.3), floor(utile.size.height * 0.3))];
			sSonde.miniPose = true;
		}
		const NSSize mini = [w contentMinSize];
		f0.origin.x = floor(utile.origin.x + (utile.size.width - f0.size.width) / 2.0);
		f0.origin.y = floor(utile.origin.y + (utile.size.height - f0.size.height) / 2.0);
		[w setFrame:f0 display:YES];
		NkCocoaSondeAttendre(0.3);
		f0 = w.frame;
		sSonde.cadre = f0;
		sSonde.distinct = [w isZoomed] == NO && (fabs(f0.size.width - utile.size.width) > 2.0 ||
												  fabs(f0.size.height - utile.size.height) > 2.0);
		NkCocoaSondeDireCadre("[fenetre-mac] gestes : cadre de reference", f0);
		NkCocoaSondeDireCadre(" ; ecran utile", utile);
		printf(" ; minimum de l'application %.0fx%.0f ; minimum des gestes %.0fx%.0f%s ; distinct du cadre agrandi : %s\n",
			   sSonde.miniApp.width, sSonde.miniApp.height, mini.width, mini.height,
			   sSonde.miniPose ? " (pose par la sonde)" : "", sSonde.distinct ? "OUI" : "NON");
		// 2. Notre bouton agrandir (Maximize), deux fois, puis restaurer
		f->Maximize();
		NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
		const bool z1 = [w isZoomed] != NO;
		const NSRect fz = w.frame;
		f->Maximize();
		NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
		const bool z2 = [w isZoomed] != NO;
		if (sSonde.distinct)
			printf("[fenetre-mac] gestes : notre agrandir -> %s ; deux fois -> %s (cadre %.0fx%.0f, ecran utile %.0fx%.0f)\n",
				   z1 ? "AGRANDIE" : "SANS EFFET", z2 ? "TOUJOURS AGRANDIE" : "BASCULE", fz.size.width, fz.size.height,
				   utile.size.width, utile.size.height);
		else
			printf("[fenetre-mac] gestes : notre agrandir -> NON OBSERVABLE (%s)\n", kNkCocoaSondeIndistinct);
		// (17/12/2026, fenetres-mac-3) Avant Restore() : la memoire du delegue et le compte des appels de
		// windowShouldZoom:toFrame:, pour dire APRES ce qu'AppKit a demande (ligne informative, jamais un temoin).
		const bool memoireAvant = d != nil && d.aCadreAvantAgrandi;
		const NSRect cadreMemoire = d != nil ? d.cadreAvantAgrandi : NSZeroRect;
		const long zoomsAvantRestaurer = d != nil ? d.zoomsVus : 0;
		f->Restore();
		NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
		if (sSonde.distinct) {
			const NSRect r = w.frame;
			printf("[fenetre-mac] gestes : notre restaurer -> %s (", NkCocoaCadresProches(r, f0) ? "CADRE D'AVANT" : "AUTRE CADRE");
			NkCocoaSondeDireCadre("cadre", r);
			NkCocoaSondeDireCadre(" ; attendu", f0);
			printf(")\n");
		} else {
			printf("[fenetre-mac] gestes : notre restaurer -> NON OBSERVABLE (%s)\n", kNkCocoaSondeIndistinct);
		}
		// (17/12/2026, fenetres-mac-3) LA CAUSE COTE APPKIT, informative. Sous NK_MAC_RESTAURER=appkit (course mutations),
		// Restore() appelle `zoom:` : on dit si AppKit a consulte le delegue, quel cadre il demandait, et si la fenetre
		// etait deja agrandie a cet appel. Aucun appel : AppKit n'avait pas de cadre d'avant ; le cadre agrandi demande
		// alors que la fenetre l'etait deja : AppKit se croyait dans l'etat de l'utilisateur, ou en avait retenu un faux.
		{
			const long zoomsPendant = d != nil ? d.zoomsVus - zoomsAvantRestaurer : 0;
			printf("[fenetre-mac] gestes : restaurer (informatif) : NK_MAC_RESTAURER=appkit %s ; memoire du delegue",
				   NkCocoaMutation("NK_MAC_RESTAURER", "appkit") ? "OUI" : "NON");
			if (memoireAvant)
				NkCocoaSondeDireCadre("", cadreMemoire);
			else
				printf(" aucune");
			printf(" ; windowShouldZoom:toFrame: appele %ld fois pendant Restore()", zoomsPendant);
			if (zoomsPendant > 0) {
				NkCocoaSondeDireCadre(" ; AppKit demandait", d.dernierZoomDemande);
				printf(" (deja agrandie a l'appel : %s)", d.dernierZoomDepuisAgrandi ? "OUI" : "NON");
			}
			printf("\n");
		}
		// 3. Le dezoom sous le pointeur (le pointeur est impose : 70 % de la largeur, 60 pt sous le haut)
		[w setFrame:f0 display:YES];
		f->Maximize();
		NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
		{
			const NSRect z = w.frame;
			const NSPoint p = NSMakePoint(z.origin.x + z.size.width * 0.7, NSMaxY(z) - 60.0);
			(void)NkCocoaDezoomerSousLePointeur(w, d, p);
			const NSRect r = w.frame;
			const CGFloat fraction = r.size.width > 0.0 ? (p.x - r.origin.x) / r.size.width : -1.0;
			const CGFloat haut = NSMaxY(r) - p.y;
			const bool taille = fabs(r.size.width - f0.size.width) <= 2.0 && fabs(r.size.height - f0.size.height) <= 2.0;
			const bool sous = fabs(fraction - 0.7) <= 0.02 && fabs(haut - 60.0) <= 2.0;
			if (sSonde.distinct)
				printf("[fenetre-mac] gestes : dezoom sous le pointeur -> %s%s (cadre %.0fx%.0f, avant %.0fx%.0f ; pointeur a "
					   "%.2f de la largeur, %.0f pt du haut)\n",
					   taille ? "TAILLE D'AVANT" : "AUTRE TAILLE", sous ? ", SOUS LE POINTEUR" : ", AILLEURS", r.size.width,
					   r.size.height, f0.size.width, f0.size.height, fraction, haut);
			else
				printf("[fenetre-mac] gestes : dezoom sous le pointeur -> NON OBSERVABLE (%s)\n", kNkCocoaSondeIndistinct);
		}
		if ([w isZoomed])
			f->Restore();
		NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
		[w setFrame:f0 display:YES];
		// 4. Placer a gauche, a droite, puis restaurer
		{
			const NSRect attG = NkCocoaSondeMoitie(utile, mini, true);
			const NSRect attD = NkCocoaSondeMoitie(utile, mini, false);
			// (17/12/2026, fenetres-mac-2) LA CONTRE-EPREUVE NK_MAC_PLACER=ecran SE VOIT-ELLE ICI ? La moitie de l'ecran ENTIER
			// est donnee a AppKit, comme la mutation la donne, puis relue : AppKit garde la barre de titre sous la barre des
			// menus et ramene la hauteur a l'ecran utile (run 50100576141 : 0,0 1280x768 -> 0,17 1280x720). Si elle revient
			// egale a la moitie de l'ecran utile, rien ne separe ici le correctif de son absence : NON OBSERVABLE.
			[w setFrame:NkCocoaSondeMoitie(ecran.frame, mini, true) display:YES animate:YES];
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
			const NSRect ecranG = w.frame;
			[w setFrame:NkCocoaSondeMoitie(ecran.frame, mini, false) display:YES animate:YES];
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
			const NSRect ecranD = w.frame;
			const bool discerneG = !NkCocoaCadresProches(ecranG, attG);
			const bool discerneD = !NkCocoaCadresProches(ecranD, attD);
			const bool mutationEcran = NkCocoaMutation("NK_MAC_PLACER", "ecran");
			[w setFrame:f0 display:YES];
			NkCocoaSondeAttendre(0.3);
			(void)NkCocoaBarreTitrePlacer(*f, NkCocoaPlacement::NK_COCOA_PLACEMENT_GAUCHE);
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
			const NSRect g = w.frame;
			if (mutationEcran && !discerneG)
				printf("[fenetre-mac] gestes : placer a gauche -> NON OBSERVABLE (l'ecran entier revient ici au cadre de "
					   "l'ecran utile : ");
			else
				printf("[fenetre-mac] gestes : placer a gauche -> %s (",
					   NkCocoaCadresProches(g, attG) ? "MOITIE GAUCHE" : "AUTRE CADRE");
			NkCocoaSondeDireCadre("cadre", g);
			NkCocoaSondeDireCadre(" ; attendu", attG);
			NkCocoaSondeDireCadre(" ; ecran entier", ecranG);
			printf(" ; contre-epreuve ecran : %s)\n", discerneG ? "DISCERNABLE" : "INDISCERNABLE ici");
			(void)NkCocoaBarreTitrePlacer(*f, NkCocoaPlacement::NK_COCOA_PLACEMENT_DROITE);
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
			const NSRect dr = w.frame;
			if (mutationEcran && !discerneD)
				printf("[fenetre-mac] gestes : placer a droite -> NON OBSERVABLE (l'ecran entier revient ici au cadre de "
					   "l'ecran utile : ");
			else
				printf("[fenetre-mac] gestes : placer a droite -> %s (",
					   NkCocoaCadresProches(dr, attD) ? "MOITIE DROITE" : "AUTRE CADRE");
			NkCocoaSondeDireCadre("cadre", dr);
			NkCocoaSondeDireCadre(" ; attendu", attD);
			NkCocoaSondeDireCadre(" ; ecran entier", ecranD);
			printf(" ; contre-epreuve ecran : %s)\n", discerneD ? "DISCERNABLE" : "INDISCERNABLE ici");
			f->Restore();
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
			{
				// Observable seulement si le cadre d'avant n'est ni agrandi ni l'une des deux moities.
				const NSRect r = w.frame;
				if (sSonde.distinct && !NkCocoaCadresProches(f0, attG) && !NkCocoaCadresProches(f0, attD)) {
					printf("[fenetre-mac] gestes : restaurer apres placement -> %s (",
						   NkCocoaCadresProches(r, f0) ? "CADRE D'AVANT" : "AUTRE CADRE");
					NkCocoaSondeDireCadre("cadre", r);
					NkCocoaSondeDireCadre(" ; attendu", f0);
					printf(")\n");
				} else {
					printf("[fenetre-mac] gestes : restaurer apres placement -> NON OBSERVABLE (%s)\n", kNkCocoaSondeIndistinct);
				}
			}
			// 5. Le menu de notre bouton agrandir, construit sans etre ouvert ; « Placer a droite » joue
			[w setFrame:f0 display:YES];
			NkCocoaSondeAttendre(0.3);
			NkCocoaMenuAgrandirCible *cible = [[NkCocoaMenuAgrandirCible alloc] init];
			cible.nkWindow = f;
			NSMenu *menu = NkCocoaMenuAgrandirConstruire(*f, cible);
			printf("[fenetre-mac] gestes : menu agrandir :");
			for (NSInteger i = 0; i < [menu numberOfItems]; ++i) {
				NSMenuItem *entree = [menu itemAtIndex:i];
				if (![entree isSeparatorItem])
					printf(" [%s]", [[entree title] UTF8String]);
			}
			const NSInteger droite = [menu indexOfItemWithTag:3];
			if (droite >= 0)
				[menu performActionForItemAtIndex:droite];
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
			printf(" ; « Placer a droite » -> %s\n", NkCocoaCadresProches(w.frame, attD) ? "MOITIE DROITE" : "AUTRE CADRE");
#if !__has_feature(objc_arc)
			[cible release];
#endif
			f->Restore();
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
			[w setFrame:f0 display:YES];
		}
		// 6. Le menu Fenetre du systeme (Cmd+M, Agrandir) et notre reduire, boutons du systeme caches
		{
			NkCocoaSondeAttendre(0.3);
			const bool dejaAgrandie = [w isZoomed] != NO;
			[w performZoom:nil];
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
			const bool pz = [w isZoomed] != NO;
			if (pz)
				f->Restore();
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
			if (sSonde.distinct && !dejaAgrandie)
				printf("[fenetre-mac] gestes : menu Agrandir (performZoom:) -> %s\n", pz ? "AGRANDIE" : "SANS EFFET");
			else
				printf("[fenetre-mac] gestes : menu Agrandir (performZoom:) -> NON OBSERVABLE (%s)\n", kNkCocoaSondeIndistinct);
			[w performMiniaturize:nil];
			NkCocoaSondeAttendre(1.5);
			const bool pm = [w isMiniaturized] != NO;
			if (pm) {
				[w deminiaturize:nil];
				NkCocoaSondeAttendre(1.5);
			}
			f->Minimize();
			NkCocoaSondeAttendre(1.5);
			const bool nm = [w isMiniaturized] != NO;
			if (nm) {
				f->Restore();
				NkCocoaSondeAttendre(1.5);
			}
			printf("[fenetre-mac] gestes : menu Reduire (performMiniaturize:) -> %s ; notre reduire -> %s ; puis restauree -> "
				   "%s\n",
				   pm ? "REDUITE" : "SANS EFFET", nm ? "REDUITE" : "SANS EFFET", [w isMiniaturized] ? "NON" : "OUI");
			[w makeKeyAndOrderFront:nil];
			[w setFrame:f0 display:YES];
		}
		// 7. Le curseur : la souris du RUNNER est posee au centre de la fenetre, puis SetCursor, lu par NSCursor
		{
			const NSRect r = w.frame;
			CGWarpMouseCursorPosition(NkCocoaVersQuartz(NSMakePoint(NSMidX(r), NSMidY(r))));
			NkCocoaSondeAttendre(0.2);
			f->SetCursor(NkWindow::NkCursorType::ResizeWE);
			const bool c1 = [NSCursor currentCursor] == [NSCursor resizeLeftRightCursor];
			f->SetCursor(NkWindow::NkCursorType::TextInput);
			const bool c2 = [NSCursor currentCursor] == [NSCursor IBeamCursor];
			f->SetCursor(NkWindow::NkCursorType::Arrow);
			const bool c3 = [NSCursor currentCursor] == [NSCursor arrowCursor];
			printf("[fenetre-mac] gestes : curseur ResizeWE -> %s ; TextInput -> %s ; Arrow -> %s\n", c1 ? "NATIF" : "AUTRE",
				   c2 ? "NATIF" : "AUTRE", c3 ? "NATIF" : "AUTRE");
		}
		// 8. Le plein ecran par notre bouton (SetFullscreen) : nos boutons restent les seuls, avant comme apres
		{
			f->SetFullscreen(true);
			NkCocoaSondeAttendre(3.0);
			const bool plein = (w.styleMask & NSWindowStyleMaskFullScreen) != 0;
			const int cachesPlein = NkCocoaSondeBoutonsCaches(w);
			const bool menus = [NSMenu menuBarVisible] != NO;
			f->SetFullscreen(false);
			NkCocoaSondeAttendre(3.0);
			const bool sorti = (w.styleMask & NSWindowStyleMaskFullScreen) == 0;
			printf("[fenetre-mac] gestes : notre plein ecran -> %s ; boutons du systeme en plein ecran caches=%d/3 ; "
				   "sortie -> %s ; apres caches=%d/3 ; barre des menus en plein ecran : %s\n",
				   plein ? "ENTRE" : "REFUSE", cachesPlein, sorti ? "OUI" : "NON", NkCocoaSondeBoutonsCaches(w),
				   menus ? "visible" : "cachee");
		}
		fflush(stdout);
		// 9. Un VRAI redimensionnement en direct, recu par la pompe de l'application (bilan en T1)
		NkCocoaSondeLancerRedim(w, d);
	}

	static void NkCocoaSondeT1() {
		NkWindow *f = NkCocoaSondeVivante(sSonde.fenetre);
		if (f == nullptr)
			return;
		NSWindow *w = f->mData.mNSWindow;
		NkCocoaWindowDelegate *d = (NkCocoaWindowDelegate *)f->mData.mDelegate;
		const long suivis = (d != nil ? d.redimsVus : 0) - sSonde.suivis;
		const long images = (d != nil ? d.imagesRedim : 0) - sSonde.images;
		const unsigned long appuis = NkCocoaAppuisDuSysteme() - sSonde.appuisRendus;
		const unsigned long vus = NkCocoaAppuisVusParLaPompe() - sSonde.appuisVus;
		const NSPoint pointeur = [NSEvent mouseLocation];
		const bool arriveRedim = NkCocoaSondePointeurArrive(sSonde.finRedim);
		const NSRect apres = w.frame;
		printf("[fenetre-mac] gestes : redimensionnement en direct (tentative %d) : suivis=%ld images=%ld "
			   "appuis-rendus-au-systeme=%lu appuis-vus-par-la-pompe=%lu pointeur %.0f,%.0f (arrive : %s) cadre %.0fx%.0f -> "
			   "%.0fx%.0f\n",
			   sSonde.tentative + 1, suivis, images, appuis, vus, pointeur.x, pointeur.y, arriveRedim ? "oui" : "non",
			   sSonde.avantRedim.size.width, sSonde.avantRedim.size.height, apres.size.width, apres.size.height);
		fflush(stdout);
		if (suivis == 0 && sSonde.tentative == 0) {
			++sSonde.tentative;
			NkCocoaSondeLancerRedim(w, d);
			return;
		}
		// (17/12/2026, fenetres-mac-2) LE VERDICT DU REDIMENSIONNEMENT. Sans aucun suivi du systeme, rien n'a ete vu : le
		// geste n'a pas touche de bord (ce n'est pas un defaut de M1, qui ne decide pas l'ouverture du suivi).
		if (suivis > 0)
			printf("[fenetre-mac] gestes : redimensionnement en direct -> %s (suivis=%ld images=%ld)\n",
				   images > 0 ? "IMAGES" : "FIGE", suivis, images);
		else
			printf("[fenetre-mac] gestes : redimensionnement en direct -> NON OBSERVABLE (aucun redimensionnement du systeme "
				   "n'a commence : appuis vus par la pompe=%lu, pointeur arrive : %s)\n",
				   vus, arriveRedim ? "oui" : "non");
		printf("[fenetre-mac] gestes : application active=%d ; fenetre cle=%d\n", [NSApp isActive] ? 1 : 0,
			   [w isKeyWindow] ? 1 : 0);
		const NSRect f0 = sSonde.cadre;
		// (e) Un glisser dans la bande de titre SANS BeginDragMove : AppKit ne doit pas deplacer la fenetre lui-meme (sinon
		//     le contenu -- nos menus -- ne recevrait pas ses clics dans cette bande). (fenetres-mac-2) La vue qu'AppKit
		//     touche a ce point est dite (diagnostic) : la vue de contenu attendue.
		{
			[w setFrame:f0 display:YES];
			[w makeKeyAndOrderFront:nil];
			NkCocoaSondeAttendre(0.3);
			NkCocoaSondeVider();
			const NSRect a = w.frame;
			const NSPoint p = NSMakePoint(a.origin.x + a.size.width * 0.5, NSMaxY(a) - 12.0);
			const NSPoint q = NSMakePoint(p.x + 80.0, p.y - 40.0);
			NSView *cadreTheme = [[w contentView] superview];
			NSView *touchee = cadreTheme != nil ? [cadreTheme hitTest:[w convertPointFromScreen:p]] : nil;
			NkCocoaSondeGeste(p, q, 0.2);
			const NkCocoaSondeBilan b = NkCocoaSondeBoucle(f, 3.0, 0, 1);
			sSonde.recus += b.appuis + b.glisses + b.relaches;
			NkCocoaSondeAttendre(0.3);
			const bool arrive = b.appuis > 0 && NkCocoaSondePointeurArrive(q);
			const bool bouge = fabs(w.frame.origin.x - a.origin.x) > 2.0 || fabs(w.frame.origin.y - a.origin.y) > 2.0;
			const char *verdict = !arrive ? "NON OBSERVABLE" : (bouge ? "APPKIT DEPLACE" : "IMMOBILE (l'application decide)");
			printf("[fenetre-mac] gestes : bande de titre sans BeginDragMove : recus appui=%d glisse=%d relache=%d ; vue touchee "
				   "%s -> %s%s%s%s\n",
				   b.appuis, b.glisses, b.relaches,
				   touchee != nil ? [NSStringFromClass([touchee class]) UTF8String] : "aucune", verdict,
				   arrive ? "" : " (", arrive ? "" : kNkCocoaSondeGesteAbsent, arrive ? "" : ")");
		}
		// (d) Un double-clic dans la bande de titre : AppKit ne doit pas agrandir de lui-meme (l'application le fait,
		//     selon le reglage du systeme : NkCocoaBarreTitreDoubleClic ; deux agrandissements s'annuleraient).
		{
			[w setFrame:f0 display:YES];
			NkCocoaSondeAttendre(0.3);
			NkCocoaSondeVider();
			const NSRect a = w.frame;
			const bool dejaAgrandie = [w isZoomed] != NO;
			const NSPoint p = NSMakePoint(a.origin.x + a.size.width * 0.5, NSMaxY(a) - 12.0);
			NkCocoaSondeDoubleClic(p, 0.2);
			const NkCocoaSondeBilan b = NkCocoaSondeBoucle(f, 2.0, 0, 2);
			sSonde.recus += b.appuis + b.glisses + b.relaches;
			NkCocoaSondeAttendre(0.5);
			const bool arrive = b.appuis > 0 && NkCocoaSondePointeurArrive(p);
			const bool zoomee = [w isZoomed] != NO || !NkCocoaCadresProches(w.frame, a);
			if (dejaAgrandie)
				printf("[fenetre-mac] gestes : double-clic dans la bande de titre : recus appui=%d relache=%d -> NON OBSERVABLE "
					   "(%s)\n",
					   b.appuis, b.relaches, kNkCocoaSondeIndistinct);
			else if (!arrive)
				printf("[fenetre-mac] gestes : double-clic dans la bande de titre : recus appui=%d relache=%d -> NON OBSERVABLE "
					   "(%s)\n",
					   b.appuis, b.relaches, kNkCocoaSondeGesteAbsent);
			else
				printf("[fenetre-mac] gestes : double-clic dans la bande de titre : recus appui=%d relache=%d -> %s\n", b.appuis,
					   b.relaches, zoomee ? "APPKIT AGRANDIT" : "RIEN (l'application decide)");
			if ([w isZoomed])
				f->Restore();
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
		}
		// (c) Le glisser natif lance sur l'appui (fenetre normale, milieu du contenu) : la fenetre suit le pointeur
		{
			[w setFrame:f0 display:YES];
			NkCocoaSondeAttendre(0.3);
			NkCocoaSondeVider();
			const NSRect a = w.frame;
			const NSPoint p = NSMakePoint(NSMidX(a), NSMidY(a));
			const NSPoint q = NSMakePoint(p.x + 100.0, p.y - 60.0);
			sNkCocoaVoieGlisser = 0;
			NkCocoaSondeGeste(p, q, 0.2);
			const NkCocoaSondeBilan b = NkCocoaSondeBoucle(f, 3.0, 1, 1);
			sSonde.recus += b.appuis + b.glisses + b.relaches;
			NkCocoaSondeAttendre(0.6);
			const bool arrive = b.appuis > 0 && NkCocoaSondePointeurArrive(q);
			const CGFloat dx = w.frame.origin.x - a.origin.x;
			const CGFloat dy = w.frame.origin.y - a.origin.y;
			const bool suit = fabs(dx - 100.0) <= 4.0 && fabs(dy + 60.0) <= 4.0;
			printf("[fenetre-mac] gestes : glisser natif (appui) : recus appui=%d glisse=%d relache=%d ; BeginDragMove : %s ; "
				   "deplacee de %.0f,%.0f (attendu 100,-60) -> %s%s%s%s\n",
				   b.appuis, b.glisses, b.relaches, NkCocoaSondeNomVoie(sNkCocoaVoieGlisser), dx, dy,
				   !arrive ? "NON OBSERVABLE" : (suit ? "SUIT LE POINTEUR" : "NE SUIT PAS"), arrive ? "" : " (",
				   arrive ? "" : kNkCocoaSondeGesteAbsent, arrive ? "" : ")");
		}
		// (b) Le glisser natif d'une fenetre AGRANDIE, lance au premier glissement comme le kit : elle reprend sa taille
		//     d'avant SOUS LE POINTEUR, puis le suit.
		{
			[w setFrame:f0 display:YES];
			f->Maximize();
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
			NkCocoaSondeVider();
			const NSRect z = w.frame;
			const NSPoint p = NSMakePoint(z.origin.x + z.size.width * 0.5, NSMaxY(z) - 60.0);
			const NSPoint q = NSMakePoint(p.x + 100.0, p.y - 60.0);
			sNkCocoaVoieGlisser = 0;
			NkCocoaSondeGeste(p, q, 0.2);
			const NkCocoaSondeBilan b = NkCocoaSondeBoucle(f, 3.0, 2, 1);
			sSonde.recus += b.appuis + b.glisses + b.relaches;
			NkCocoaSondeAttendre(0.6);
			const bool arrive = b.appuis > 0 && NkCocoaSondePointeurArrive(q);
			const NSRect r = w.frame;
			const bool taille = fabs(r.size.width - f0.size.width) <= 2.0 && fabs(r.size.height - f0.size.height) <= 2.0;
			const CGFloat fraction = r.size.width > 0.0 ? (q.x - r.origin.x) / r.size.width : -1.0;
			const CGFloat haut = NSMaxY(r) - q.y;
			const bool sous = fabs(fraction - 0.5) <= 0.03 && fabs(haut - 60.0) <= 12.0;
			printf("[fenetre-mac] gestes : glisser natif (agrandie, premier glissement) : recus appui=%d glisse=%d "
				   "relache=%d ; BeginDragMove : %s ; cadre %.0fx%.0f (avant %.0fx%.0f) ; pointeur a %.2f de la largeur, %.0f pt "
				   "du haut -> ",
				   b.appuis, b.glisses, b.relaches, NkCocoaSondeNomVoie(sNkCocoaVoieGlisser), r.size.width, r.size.height,
				   f0.size.width, f0.size.height, fraction, haut);
			if (!sSonde.distinct)
				printf("NON OBSERVABLE (%s)\n", kNkCocoaSondeIndistinct);
			else if (!arrive)
				printf("NON OBSERVABLE (%s)\n", kNkCocoaSondeGesteAbsent);
			else
				printf("%s%s\n", taille ? "DEZOOMEE" : "TOUJOURS GRANDE", sous ? ", SOUS LE POINTEUR" : ", AILLEURS");
			if ([w isZoomed])
				f->Restore();
			NkCocoaSondeAttendre(0.6); // l'animation d'AppKit finit avant la lecture
		}
		[w setFrame:f0 display:YES];
		// (17/12/2026, fenetres-mac-2) La taille minimale de l'application lui est rendue.
		if (sSonde.miniPose) {
			[w setContentMinSize:sSonde.miniApp];
			printf("[fenetre-mac] gestes : minimum de l'application rendu (%.0fx%.0f)\n", sSonde.miniApp.width,
				   sSonde.miniApp.height);
		}
		printf("[fenetre-mac] gestes : evenements souris recus=%d\n", sSonde.recus);
		printf("[fenetre-mac] gestes : fin\n");
		fflush(stdout);
		[NSTimer scheduledTimerWithTimeInterval:6.0
										repeats:NO
										  block:^(NSTimer *minuterie) {
											(void)minuterie;
											NkCocoaSondeT2();
										  }];
	}

	// Cmd+Q : terminate: passe par applicationShouldTerminate (NkCocoaMain.mm), qui DEMANDE la fermeture a chaque
	// fenetre et ANNULE ; terminate: revient donc ici. L'application decide ensuite (NKCode sans document : elle ferme).
	static void NkCocoaSondeT2() {
		const uint32 fenetres = NkWESystem::Instance().GetWindowCount();
		printf("[fenetre-mac] Cmd+Q : terminate: envoye (%u fenetre(s))\n", static_cast<unsigned>(fenetres));
		fflush(stdout);
		[NSApp terminate:nil];
		printf("[fenetre-mac] Cmd+Q : terminate: est revenu (annule) ; la demande est allee aux fenetres\n");
		fflush(stdout);
	}

	static void NkCocoaSondeGestesPlanifier(NkWindow *fenetre) {
		static bool sPlanifiee = false;
		if (sPlanifiee || fenetre == nullptr || !NkCocoaSondeActive())
			return;
		sPlanifiee = true;
		sSonde.fenetre = fenetre;
		// La minuterie part dans le mode par defaut : elle se declenche dans la pompe de l'application (PumpOS, son
		// nextEventMatchingMask), quand l'application tourne deja et s'est abonnee au rappel d'image.
		[NSTimer scheduledTimerWithTimeInterval:4.0
										repeats:NO
										  block:^(NSTimer *minuterie) {
											(void)minuterie;
											NkCocoaSondeT0();
										  }];
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS