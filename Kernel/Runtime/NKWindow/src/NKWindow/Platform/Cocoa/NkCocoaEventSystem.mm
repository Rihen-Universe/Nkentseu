// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkCocoaEventSystem.mm
// Implémentation Cocoa (macOS) des méthodes platform-spécifiques de NkEventSystem.
//
// Architecture Cocoa :
//   PumpOS() pompe la queue NSApp via nextEventMatchingMask et appelle
//   Enqueue(evt, winId) pour chaque événement trouvé.
//
// Les événements NSApp sont processés en @autoreleasepool pour éviter les
// fuites mémoire Objective-C.
// =============================================================================

#import <Cocoa/Cocoa.h>

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

#include "NKEvent/NkEventSystem.h"
#include "NKMemory/NkAllocator.h" // NkGetDefaultAllocator().New/Delete (regle maison : pas de new/delete)
#include "NKWindow/Platform/Cocoa/NkCocoaEventSystem.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeycodeMap.h"
#include "NKWindow/Core/NkWESystem.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Platform/Cocoa/NkCocoaKeyboard.h" // (14/12/2026) Cmd fait ce que Ctrl fait ailleurs
#include <cstdio>									 // (14/12/2026) printf de la sonde NK_SONDE_CMD_MAC
#include <cstdlib>									 // getenv (NK_MAC_CMD, NK_SONDE_CMD_MAC)

namespace nkentseu {
	using namespace math;

	// (17/12/2026, M1) La pompe est-elle en train d'envoyer un evenement ? (NkCocoaEventSystem.h)
	static int sCocoaPumpDepth = 0;
	static bool sCocoaResizeDuringSend = false;
	static unsigned long sCocoaSystemPresses = 0; // appuis rendus au systeme (sonde NK_SONDE_FENETRE_MAC)

	void NkCocoaPumpEnter() {
		++sCocoaPumpDepth;
	}

	void NkCocoaPumpExit() {
		if (sCocoaPumpDepth > 0)
			--sCocoaPumpDepth;
	}

	bool NkCocoaInPump() {
		return sCocoaPumpDepth > 0;
	}

	void NkCocoaResizeDirectRecord() {
		sCocoaResizeDuringSend = true;
	}

	// Sonde de la CI (NkCocoaWindow.mm, NK_SONDE_FENETRE_MAC) : combien d'appuis la pompe a rendus au systeme.
	unsigned long NkCocoaSystemPresses() {
		return sCocoaSystemPresses;
	}

	// (17/12/2026) Sonde de la CI : combien d'appuis gauches la pompe a sortis de la file. Un geste dont
	// l'appui n'est jamais arrive (coin hors de l'ecran, sous le Dock) n'a rien pu montrer : le banc le dit INCONNU.
	static unsigned long sCocoaPressesSeen = 0;

	unsigned long NkCocoaPressesSeenByPump() {
		return sCocoaPressesSeen;
	}

	// =============================================================================
	// Helpers
	// =============================================================================

	static NkModifierState CocoaNsMods(NSEventModifierFlags flags) {
		NkModifierState m;
		m.ctrl = !!(flags & NSEventModifierFlagControl);
		m.alt = !!(flags & NSEventModifierFlagOption);
		m.shift = !!(flags & NSEventModifierFlagShift);
		m.super = !!(flags & NSEventModifierFlagCommand);
		m.capLock = !!(flags & NSEventModifierFlagCapsLock);
		return m;
	}

	// ── Coordonnées : le contrat de NkMouseEvent, pas celui d'AppKit ──
	// NkMouseMoveEvent promet des PIXELS de la zone client, origine en HAUT à
	// gauche (Win32, X11, Wayland font ainsi). AppKit donne des POINTS, origine
	// en BAS à gauche. Sans conversion, sur l'écran Retina d'un MacBook, le clic
	// arrivait à la moitié de sa position et renversé de haut en bas.
	static NSPoint CocoaClientPx(NSEvent *ev) {
		NSWindow *w = [ev window];
		const NSPoint p = [ev locationInWindow];
		if (!w) {
			return p;
		}
		NSView *v = [w contentView];
		const NSPoint local = v ? [v convertPoint:p fromView:nil] : p;
		const CGFloat height = v ? v.bounds.size.height : [w contentRectForFrameRect:w.frame].size.height;
		const CGFloat scale = w.backingScaleFactor;
		const CGFloat y = (v && v.isFlipped) ? local.y : (height - local.y);
		return NSMakePoint(local.x * scale, y * scale);
	}

	// Même contrat pour l'écran : origine en haut à gauche de l'écran PRINCIPAL
	// (celui de la barre de menus, [NSScreen screens][0]), en pixels.
	static NSPoint CocoaScreenPx() {
		const NSPoint p = [NSEvent mouseLocation];
		NSArray<NSScreen *> *screens = [NSScreen screens];
		NSScreen *mainScreen = screens.count > 0 ? screens[0] : [NSScreen mainScreen];
		if (!mainScreen) {
			return p;
		}
		const CGFloat scale = mainScreen.backingScaleFactor;
		return NSMakePoint(p.x * scale, (mainScreen.frame.size.height - p.y) * scale);
	}

	static CGFloat CocoaScale(NSEvent *ev) {
		NSWindow *w = [ev window];
		return w ? w.backingScaleFactor : 1.0;
	}

	// ── Touches de modification seules (Maj, Ctrl, Option, Cmd, Verr. Maj) ──
	// AppKit ne les envoie PAS en KeyDown/KeyUp mais en FlagsChanged, sans dire
	// si la touche descend ou remonte : on le lit dans les bits « par côté »
	// des drapeaux (NX_DEVICE*KEYMASK de IOKit, stables depuis 10.0). Sans ce
	// cas, appuyer sur Maj seul n'émettait rien.
	static bool CocoaModifierPressed(unsigned short macKC, NSEventModifierFlags flags) {
		const NSUInteger bits = static_cast<NSUInteger>(flags);
		switch (macKC) {
			case 0x38:
				return (bits & 0x00000002u) != 0; // Maj gauche
			case 0x3C:
				return (bits & 0x00000004u) != 0; // Maj droite
			case 0x3B:
				return (bits & 0x00000001u) != 0; // Ctrl gauche
			case 0x3E:
				return (bits & 0x00002000u) != 0; // Ctrl droite
			case 0x3A:
				return (bits & 0x00000020u) != 0; // Option gauche
			case 0x3D:
				return (bits & 0x00000040u) != 0; // Option droite
			case 0x37:
				return (bits & 0x00000008u) != 0; // Cmd gauche
			case 0x36:
				return (bits & 0x00000010u) != 0; // Cmd droite
			case 0x39:
				return (flags & NSEventModifierFlagCapsLock) != 0;
			default:
				return false;
		}
	}

	static NkWindowId FindWindowForNSWindow(NSWindow *nswin) {
		if (!nswin)
			return NK_INVALID_WINDOW_ID;
		uint32 count = NkWESystem::Instance().GetWindowCount();
		for (uint32 i = 0; i < count; ++i) {
			NkWindow *w = NkWESystem::Instance().GetWindowAt(i);
			if (w && w->mData.mNSWindow == nswin)
				return w->GetId();
		}
		return NK_INVALID_WINDOW_ID;
	}

	// =============================================================================
	// (14/12/2026) Cmd FAIT CE QUE Ctrl FAIT AILLEURS (NkCocoaKeyboard.h)
	// -----------------------------------------------------------------------------
	// Arbitrage de Rodolf : « sur macOS, Cmd fait ce que fait Ctrl pour les raccourcis (copier, coller, enregistrer,
	// annuler...), comme toute application Mac. Ctrl reste lu aussi, sauf conflit. » Avant : CocoaNsMods mettait Cmd
	// dans `super` seulement, et aucune application ne lit `super` (NkEditorShell, NkFamilleEntree, les jeux lisent
	// `ctrl`) : sur Mac on copiait avec Ctrl, comme sous Windows. La traduction se fait ICI, une fois pour toutes.
	// =============================================================================

	// NK_MAC_CMD=brut : l'ancien comportement (contre-epreuve de la CI). Lu une fois.
	static bool CocoaCmdAsCtrl() {
		static int sState = -1; // -1 pas encore lu, 0 brut, 1 traduit
		if (sState < 0) {
			const char *v = getenv("NK_MAC_CMD");
			const bool raw = v && v[0] == 'b' && v[1] == 'r' && v[2] == 'u' && v[3] == 't' && v[4] == '\0';
			sState = raw ? 0 : 1;
		}
		return sState == 1;
	}

	// Cmd sur le dernier evenement clavier pompe (NkCocoaCommandPressed : le terminal distingue Cmd+C de Ctrl+C).
	static bool sCocoaCmdLastKey = false;

	// Un article de la barre des menus du systeme porte-t-il cette combinaison ? AppKit l'a alors DEJA executee dans
	// sendEvent: (NkCocoaMain.mm : Cmd+Q quitte, Cmd+H masque, Cmd+M reduit) : l'application ne doit pas la recevoir
	// AUSSI comme Ctrl+lettre (Cmd+H masquerait NKCode ET ouvrirait « Remplacer »). C'est le premier conflit.
	static bool CocoaArticleDeMenu(NSMenu *menu, NSString *key, NSEventModifierFlags flags) {
		if (menu == nil || key == nil || [key length] == 0)
			return false;
		const NSEventModifierFlags useful = NSEventModifierFlagCommand | NSEventModifierFlagOption |
											NSEventModifierFlagControl | NSEventModifierFlagShift;
		for (NSMenuItem *article in [menu itemArray]) {
			if ([article hasSubmenu] && CocoaArticleDeMenu([article submenu], key, flags))
				return true;
			NSString *eq = [article keyEquivalent];
			if (eq == nil || [eq length] == 0)
				continue;
			NSEventModifierFlags m = [article keyEquivalentModifierMask];
			NSString *eqMin = [eq lowercaseString];
			if (![eqMin isEqualToString:eq])
				m |= NSEventModifierFlagShift; // convention d'AppKit : une majuscule sous-entend Maj
			if ((m & useful) == (flags & useful) && [eqMin isEqualToString:key])
				return true;
		}
		return false;
	}

	// ⚠️ KeyDown / KeyUp SEULEMENT : charactersIgnoringModifiers leve une exception sur tout autre evenement
	//    (FlagsChanged, souris).
	static bool CocoaMenuKey(NSEvent *ev) {
		NSString *t = [ev charactersIgnoringModifiers];
		return t != nil && CocoaArticleDeMenu([NSApp mainMenu], [t lowercaseString], [ev modifierFlags]);
	}

	// Les modificateurs d'un evenement, Cmd traduit en Ctrl. `super` reste vrai (l'information n'est pas perdue) ;
	// Ctrl reste Ctrl. characterKey : l'evenement est un KeyDown / KeyUp (seul cas ou le menu peut le reclamer).
	static NkModifierState CocoaModsShortcut(NSEvent *ev, bool characterKey) {
		NkModifierState m = CocoaNsMods([ev modifierFlags]);
		if (m.super && CocoaCmdAsCtrl() && !(characterKey && CocoaMenuKey(ev)))
			m.ctrl = true;
		return m;
	}

	bool NkCocoaCommandPressed() noexcept {
		return sCocoaCmdLastKey && CocoaCmdAsCtrl();
	}

	// ── LA SONDE DE LA CI macOS (14/12/2026) ──
	// NK_SONDE_CMD_MAC=1 : des qu'une fenetre de l'application existe, la pompe se POSTE Cmd+C, Ctrl+C et C (appui
	// puis relachement ; evenements AppKit synthetiques : ni accessibilite, ni vrai clavier), puis DIT les
	// modificateurs qu'elle en tire (« [sonde-cmd] Cmd+C appui : ctrl=1 super=1 »), et si Cmd+Q, Cmd+H, Cmd+M, Cmd+C
	// sont des combinaisons du menu du systeme (evenements construits, JAMAIS postes : Cmd+Q quitterait).
	// Lu par .github/scripts/banc-fenetre-mac.sh. Sans la variable : rien.
	static int sProbeCmd = -1;					// -1 pas encore lu, 0 eteinte, 1 a poster, 2 postee
	static const unsigned short kProbeKeyC = 8; // kVK_ANSI_C

	static void CocoaProbeCmdPost() {
		if (sProbeCmd < 0) {
			const char *v = getenv("NK_SONDE_CMD_MAC");
			sProbeCmd = (v && v[0] == '1') ? 1 : 0;
		}
		if (sProbeCmd != 1)
			return;
		NSWindow *target = nil;
		for (NSWindow *w in [NSApp windows]) {
			if (FindWindowForNSWindow(w) != NK_INVALID_WINDOW_ID) {
				target = w;
				break;
			}
		}
		if (target == nil)
			return; // pas encore de fenetre : a la prochaine pompe
		sProbeCmd = 2;
		const char letters[4] = {'q', 'h', 'm', 'c'};
		for (int i = 0; i < 4; ++i) {
			NSString *s = [NSString stringWithFormat:@"%c", letters[i]];
			NSEvent *k = [NSEvent keyEventWithType:NSEventTypeKeyDown
										  location:NSZeroPoint
									 modifierFlags:NSEventModifierFlagCommand
										 timestamp:0
									  windowNumber:[target windowNumber]
										   context:nil
										characters:s
					   charactersIgnoringModifiers:s
										 isARepeat:NO
										   keyCode:0];
			printf("[sonde-cmd] menu Cmd+%c : %s\n", letters[i] - 32,
				   (k != nil && CocoaMenuKey(k)) ? "SYSTEME" : "application");
		}
		const NSEventModifierFlags trials[3] = {NSEventModifierFlagCommand, NSEventModifierFlagControl, 0};
		for (int i = 0; i < 3; ++i) {
			for (int top = 0; top < 2; ++top) {
				NSEvent *k = [NSEvent keyEventWithType:(top ? NSEventTypeKeyUp : NSEventTypeKeyDown)
											  location:NSZeroPoint
										 modifierFlags:trials[i]
											 timestamp:[[NSProcessInfo processInfo] systemUptime]
										  windowNumber:[target windowNumber]
											   context:nil
											characters:@"c"
						   charactersIgnoringModifiers:@"c"
											 isARepeat:NO
											   keyCode:kProbeKeyC];
				if (k != nil)
					[NSApp postEvent:k atStart:NO];
			}
		}
		printf("[sonde-cmd] postes : Cmd+C, Ctrl+C, C (NK_MAC_CMD=%s)\n", CocoaCmdAsCtrl() ? "traduit" : "brut");
		fflush(stdout);
	}

	static void CocoaProbeCmdReport(NSEvent *ev, const NkModifierState &mods) {
		if (sProbeCmd != 2 || [ev keyCode] != kProbeKeyC)
			return;
		const NSEventModifierFlags f = [ev modifierFlags];
		const char *name =
			(f & NSEventModifierFlagCommand) ? "Cmd+C" : ((f & NSEventModifierFlagControl) ? "Ctrl+C" : "C");
		printf("[sonde-cmd] %s %s : ctrl=%d super=%d commande=%d\n", name,
			   [ev type] == NSEventTypeKeyUp ? "relache" : "appui", mods.ctrl ? 1 : 0, mods.super ? 1 : 0,
			   NkCocoaCommandPressed() ? 1 : 0);
		fflush(stdout);
	}

	// =============================================================================
	// NkEventSystem — méthodes platform-spécifiques Cocoa
	// =============================================================================

	bool NkEventSystem::Init() {
		if (mReady)
			return true;

		mData = memory::NkGetDefaultAllocator().New<NkEventSystemData>();
		if (mData == nullptr)
			return false;

		mTotalEventCount = 0;
		{
			NkScopedSpinLock lock(mQueueMutex);
			mEventQueue.Clear();
		}
		mPumping = false;

		// S'assurer que NSApp est initialisé
		if (![NSApplication sharedApplication]) {
			[NSApplication sharedApplication];
		}
		// (17/12/2026) nkmain tourne desormais APRES [NSApp run] (NkCocoaMain.mm, « LE LANCEMENT DOIT FINIR ») :
		// isRunning y vaut NO alors que le lancement est deja fini. Ne pas le refaire : seulement s'il n'est pas fini.
		if (![NSApp isRunning] && ![[NSRunningApplication currentApplication] isFinishedLaunching]) {
			[NSApp finishLaunching];
		}

		mData->mInitialized = true;
		mReady = true;
		return true;
	}

	void NkEventSystem::Shutdown() {
		memory::NkGetDefaultAllocator().Delete(mData);
		mData = nullptr;
	}

	void NkEventSystem::PumpOS() {
		if (mPumping)
			return;
		mPumping = true;

		@autoreleasepool {
			CocoaProbeCmdPost(); // (14/12/2026) NK_SONDE_CMD_MAC (CI) ; sans la variable : rien
			NSEvent *ev = nil;
			while ((ev = [NSApp nextEventMatchingMask:NSEventMaskAny
											untilDate:[NSDate distantPast]
											   inMode:NSDefaultRunLoopMode
											  dequeue:YES]) != nil) {
				// Laisser NSApp traiter ses propres événements internes
				// (17/12/2026, M1) Encadre : pendant cet envoi, un redimensionnement en direct (boucle de suivi
				// d'AppKit) rend des images par le delegue de la fenetre (NkCocoaPumpEnter, NkCocoaEventSystem.h).
				sCocoaResizeDuringSend = false;
				if ([ev type] == NSEventTypeLeftMouseDown)
					++sCocoaPressesSeen; // sonde de la CI ; un simple compte, rien ne change
				NkCocoaPumpEnter();
				[NSApp sendEvent:ev];
				NkCocoaPumpExit();
				// (17/12/2026, M1) L'APPUI QUI A OUVERT UN REDIMENSIONNEMENT DU SYSTEME APPARTENAIT AU SYSTEME : sa
				// boucle de suivi a deja mange les glissements et le relachement. Le transmettre laisserait a
				// l'application un bouton enfonce sans relachement (et un clic sur ce qui se trouve sous le bord).
				if (sCocoaResizeDuringSend && [ev type] == NSEventTypeLeftMouseDown) {
					sCocoaResizeDuringSend = false;
					++sCocoaSystemPresses;
					continue;
				}

				NSWindow *srcWin = [ev window];
				NkWindowId winId = FindWindowForNSWindow(srcWin);

				switch ([ev type]) {
					// ----------------------------------------------------------------
					// Clavier
					// ----------------------------------------------------------------
					case NSEventTypeKeyDown:
					case NSEventTypeKeyUp: {
						unsigned short macKC = [ev keyCode];
						NkScancode sc = NkScancodeFromMac(macKC);
						NkKey key = NkScancodeToKey(sc);
						if (key == NkKey::NK_Key_Unknown)
							key = NkKeycodeMap::NkKeyFromMacKeyCode(macKC);

						// (14/12/2026) Cmd fait Ctrl (CocoaModsShortcut), sauf combinaison du menu du systeme.
						sCocoaCmdLastKey = ([ev modifierFlags] & NSEventModifierFlagCommand) != 0;
						if (key != NkKey::NK_Key_Unknown) {
							NkModifierState mods = CocoaModsShortcut(ev, true);
							CocoaProbeCmdReport(ev, mods);
							// (18/12/2026) Le code natif est le CARACTERE que la disposition donne a la
							// touche sans modificateur (le premier de charactersIgnoringModifiers ; Maj seule y compte,
							// Cmd et Ctrl non) : NkLayoutKey (NKEvent/NkLayoutKey.h) y lit la lettre
							// d'un AZERTY (la touche a la place du Q rend 'a'). La position reste dans `sc` et `key`.
							// Avant : `uint32 nativeKey = static_cast<uint32>(macKC);` (le code de position, deja dans
							// `sc`, et qu'aucun lecteur n'employait hors du journal de mise au point).
							NSString *withoutModifier = [ev charactersIgnoringModifiers];
							const uint32 nativeKey = (withoutModifier != nil && [withoutModifier length] > 0)
														 ? static_cast<uint32>([withoutModifier characterAtIndex:0])
														 : 0u;
							if ([ev type] == NSEventTypeKeyUp) {
								NkKeyReleaseEvent e(key, sc, mods, nativeKey);
								Enqueue(e, winId);
							} else if ([ev isARepeat]) {
								NkKeyRepeatEvent e(key, 1, sc, mods, nativeKey);
								Enqueue(e, winId);
							} else {
								NkKeyPressEvent e(key, sc, mods, nativeKey);
								Enqueue(e, winId);
							}
						}

						// Texte saisi
						// ⚠️ Deux filtres que Win32 fait sans qu'on le voie (WM_CHAR) :
						//    - les touches de fonction et les flèches portent un
						//      caractère de la zone privée 0xF700-0xF8FF
						//      (NSUpArrowFunctionKey…) : sans filtre, chaque flèche
						//      tapait un glyphe invisible dans les champs de texte ;
						//    - Cmd+C n'est pas la lettre « c » : un raccourci ne
						//      saisit rien.
						const NSEventModifierFlags flags = [ev modifierFlags];
						const bool shortcut = (flags & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) != 0;
						if ([ev type] == NSEventTypeKeyDown && !shortcut) {
							NSString *chars = [ev characters];
							const NSUInteger n = chars ? [chars length] : 0;
							for (NSUInteger i = 0; i < n; ++i) {
								const unichar c = [chars characterAtIndex:i];
								const bool function = (c >= 0xF700 && c <= 0xF8FF);
								if (c >= 0x20 && c != 0x7F && !function) {
									NkTextInputEvent e(static_cast<uint32>(c));
									Enqueue(e, winId);
								}
							}
						}
						break;
					}

					// ----------------------------------------------------------------
					// Touches de modification seules
					// ----------------------------------------------------------------
					case NSEventTypeFlagsChanged: {
						const unsigned short macKC = [ev keyCode];
						const NkScancode sc = NkScancodeFromMac(macKC);
						NkKey key = NkScancodeToKey(sc);
						if (key == NkKey::NK_Key_Unknown)
							key = NkKeycodeMap::NkKeyFromMacKeyCode(macKC);
						if (key == NkKey::NK_Key_Unknown)
							break;
						// (14/12/2026) Cmd seul enfonce : `ctrl` aussi (survol « Ctrl enfonce » des applications).
						sCocoaCmdLastKey = ([ev modifierFlags] & NSEventModifierFlagCommand) != 0;
						const NkModifierState mods = CocoaModsShortcut(ev, false);
						// (18/12/2026) Un modificateur n'a pas de lettre : code natif 0. Son code de
						// position (0x36 a 0x3C) se lirait sinon comme les chiffres '6' a '9' par NkLayoutKey
						// (le code natif du Mac est le caractere, voir NSEventTypeKeyDown plus haut).
						// Avant : `const uint32 nativeKey = static_cast<uint32>(macKC);`
						const uint32 nativeKey = 0u;
						if (CocoaModifierPressed(macKC, [ev modifierFlags])) {
							NkKeyPressEvent e(key, sc, mods, nativeKey);
							Enqueue(e, winId);
						} else {
							NkKeyReleaseEvent e(key, sc, mods, nativeKey);
							Enqueue(e, winId);
						}
						break;
					}

					// ----------------------------------------------------------------
					// Souris — déplacement
					// ----------------------------------------------------------------
					case NSEventTypeMouseMoved:
					case NSEventTypeLeftMouseDragged:
					case NSEventTypeRightMouseDragged:
					case NSEventTypeOtherMouseDragged: {
						const NSPoint p = CocoaClientPx(ev);
						const NSPoint screen = CocoaScreenPx();
						// deltaY d'un mouvement est deja « vers le bas positif »
						// (repere Quartz) : seule l'echelle manque.
						const CGFloat scale = CocoaScale(ev);
						NkMouseButtons btns;
						NSUInteger pb = [NSEvent pressedMouseButtons];
						if (pb & (1u << 0))
							btns.Set(NkMouseButton::NK_MouseButton_Left);
						if (pb & (1u << 1))
							btns.Set(NkMouseButton::NK_MouseButton_Right);
						if (pb & (1u << 2))
							btns.Set(NkMouseButton::NK_MouseButton_Middle);
						NkMouseMoveEvent e((int32)p.x, (int32)p.y, (int32)screen.x, (int32)screen.y,
										   (int32)([ev deltaX] * scale), (int32)([ev deltaY] * scale), btns,
										   CocoaModsShortcut(ev, false)); // (14/12/2026) Cmd fait Ctrl
						Enqueue(e, winId);
						break;
					}

					// ----------------------------------------------------------------
					// Souris — boutons
					// ----------------------------------------------------------------
					case NSEventTypeLeftMouseDown:
					case NSEventTypeLeftMouseUp:
					case NSEventTypeRightMouseDown:
					case NSEventTypeRightMouseUp:
					case NSEventTypeOtherMouseDown:
					case NSEventTypeOtherMouseUp: {
						NkMouseButton btn = NkMouseButton::NK_MouseButton_Unknown;
						NSEventType t = [ev type];
						if (t == NSEventTypeLeftMouseDown || t == NSEventTypeLeftMouseUp)
							btn = NkMouseButton::NK_MouseButton_Left;
						else if (t == NSEventTypeRightMouseDown || t == NSEventTypeRightMouseUp)
							btn = NkMouseButton::NK_MouseButton_Right;
						else {
							NSInteger n = [ev buttonNumber];
							if (n == 2)
								btn = NkMouseButton::NK_MouseButton_Middle;
							else if (n == 3)
								btn = NkMouseButton::NK_MouseButton_Back;
							else if (n == 4)
								btn = NkMouseButton::NK_MouseButton_Forward;
						}
						if (btn != NkMouseButton::NK_MouseButton_Unknown) {
							const NSPoint p = CocoaClientPx(ev);
							const NSPoint screen = CocoaScreenPx();
							// (14/12/2026) Cmd+clic fait Ctrl+clic (aller a la definition, ajouter a la selection) ;
							// Ctrl+clic reste Ctrl+clic.
							NkModifierState mods = CocoaModsShortcut(ev, false);
							uint32 clicks = (uint32)[ev clickCount];
							bool isDown = (t == NSEventTypeLeftMouseDown || t == NSEventTypeRightMouseDown ||
										   t == NSEventTypeOtherMouseDown);
							if (isDown) {
								NkMouseButtonPressEvent e(btn, (int32)p.x, (int32)p.y, (int32)screen.x, (int32)screen.y,
														  clicks, mods);
								Enqueue(e, winId);
							} else {
								NkMouseButtonReleaseEvent e(btn, (int32)p.x, (int32)p.y, (int32)screen.x,
															(int32)screen.y, clicks, mods);
								Enqueue(e, winId);
							}
						}
						break;
					}

					// ----------------------------------------------------------------
					// Molette
					// ----------------------------------------------------------------
					case NSEventTypeScrollWheel: {
						const NSPoint p = CocoaClientPx(ev);
						NkModifierState mods =
							CocoaModsShortcut(ev, false); // (14/12/2026) Cmd+molette fait Ctrl+molette
						bool precise = ([ev hasPreciseScrollingDeltas] == YES);
						double dy = [ev scrollingDeltaY];
						double dx = [ev scrollingDeltaX];
						int32 px = (int32)p.x, py = (int32)p.y;
						if (dy != 0.0) {
							NkMouseWheelVerticalEvent e(dy, px, py, precise ? dy : 0.0, precise, mods);
							Enqueue(e, winId);
						}
						if (dx != 0.0) {
							NkMouseWheelHorizontalEvent e(dx, px, py, precise ? dx : 0.0, precise, mods);
							Enqueue(e, winId);
						}
						break;
					}

					// ----------------------------------------------------------------
					// Entrée/sortie curseur
					// ----------------------------------------------------------------
					case NSEventTypeMouseEntered: {
						NkMouseEnterEvent e;
						Enqueue(e, winId);
						break;
					}
					case NSEventTypeMouseExited: {
						NkMouseLeaveEvent e;
						Enqueue(e, winId);
						break;
					}

					default:
						break;
				}
			}
		} // @autoreleasepool

		mPumping = false;
	}

	const char *NkEventSystem::GetPlatformName() const noexcept {
		return "Cocoa";
	}

	void NkEventSystem::Enqueue_Public(NkEvent &evt, NkWindowId winId) {
		Enqueue(evt, winId);
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS
