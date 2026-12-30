// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkCocoaMain.mm — le point d'entrée macOS, côté Objective-C++.
//
// POURQUOI ce fichier : NkCocoa.h définissait NSApplication + délégué + main()
// EN OBJECTIVE-C DANS UN HEADER, inclus par le main.cpp (C++ pur) de chaque
// application → Foundation entrait dans une unité C++ et explosait (révélé par
// la première CI macOS, 2026-08-11). Même doctrine que NkMetalContext : tout
// l'ObjC vit dans un .mm compilé par NKWindow ; le header ne fait que
// déléguer (NkCocoaRunApp).
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

#import <Cocoa/Cocoa.h>
#include <cstdlib> // (17/12/2026) getenv : NK_COCOA_LANCEMENT
#include <cstring> // strcmp
#include "NKWindow/Core/NkEntry.h"
#include "NKWindow/Core/NkWESystem.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	NkEntryState *gState = nullptr;
	// Nom d'app fourni par NkCocoaRunApp (le NK_APP_NAME de l'application) —
	// le délégué en a besoin après [app run], hors de toute pile C++.
	static NkString sCocoaAppName;
	// Le code de retour de nkmain, rendu par main() — voir StopLoop.
	static int sCocoaExitCode = 0;
	// (17/12/2026) nkmain a-t-il deja tourne DANS [NSApp run] (le chemin par defaut ; voir NK_COCOA_LANCEMENT) ?
	static bool sNkMainDone = false;
} // namespace nkentseu

// ---------------------------------------------------------------------------
// LE LANCEMENT DOIT-IL FINIR AVANT NKMAIN ? (17/12/2026, hypothese en essai)
// ---------------------------------------------------------------------------
// Rodolf, 17/12 : « unkeny est tres lent sur macos et en plus ca fais tourner le curseur tout le temps comme si ca
// chargeais ». MESURE sur la CI macOS (mesure-mac-unkeny, run 50086998948, `sample` du fil principal) : toute
// l'application tourne DANS applicationDidFinishLaunching:, lui-meme appele pendant le traitement de l'Apple Event
// « ouvrir l'application » (_handleAEOpenEvent), qui n'est jamais rendu. HYPOTHESE : c'est le curseur qui tourne.
// Le chemin essaye (meme patron que GLFW) : applicationDidFinishLaunching: arrete [NSApp run] tout de suite ;
// nkmain tourne APRES, hors de toute notification, et sa boucle pompe les evenements (PumpOS).
//
// ⚠️ NON PROUVE, DONC PAS PAR DEFAUT (17/12/2026, run 50092522288) : le temoin choisi
//    (NSRunningApplication.finishedLaunching lu depuis un autre processus) repond « oui » sur les DEUX chemins : il
//    ne departage rien, et rien ne montre que l'ancien chemin fait tourner le curseur. Promesse faite a Rodolf :
//    sans difference mesuree, on revient. Le chemin par defaut est donc de nouveau l'ancien (nkmain dans
//    applicationDidFinishLaunching:) ; le nouveau ne s'active que par
//      NK_COCOA_LANCEMENT=fini
//    pour un essai sur un vrai Mac (celui ou le curseur tourne) : si le curseur s'y arrete, ce chemin devient le
//    defaut. Condition de retrait de la variable : cet essai fait, dans un sens ou dans l'autre.
static bool LaunchBeforeNkMain() {
	const char *m = getenv("NK_COCOA_LANCEMENT");
	return m != nullptr && strcmp(m, "fini") == 0;
}

// Le corps commun aux deux chemins : initialiser, nkmain, liberer ; rend le code de nkmain (1 si l'init echoue).
static int LaunchNkMain(nkentseu::NkVector<nkentseu::NkString> &args) {
	if (!nkentseu::NkEntryRuntimeInit(nkentseu::sCocoaAppName.CStr())) {
		return 1;
	}
	nkentseu::NkEntryState state(args);
	nkentseu::NkApplyEntryAppName(state, nkentseu::sCocoaAppName.CStr());
	nkentseu::gState = &state;
	const int code = nkmain(state);
	nkentseu::gState = nullptr;
	nkentseu::NkEntryRuntimeShutdown(true);
	return code;
}

// ---------------------------------------------------------------------------
// Sortir de [NSApp run] SANS passer par exit()
// ---------------------------------------------------------------------------
// ⚠️ `[NSApp terminate:]` finit par appeler exit(0) : le code de retour de
//    nkmain était PERDU, et `UnkenyEditor --selftest` ou `Physic2D --selftest`
//    auraient répondu 0 sur macOS même avec un banc rouge — un verdict de CI
//    qui ne peut pas rougir. On demande donc à la boucle de s'arrêter
//    (`stop:`), et comme elle ne le remarque qu'au prochain événement, on lui
//    en poste un, vide (même patron que GLFW). [NSApp run] rend alors la main
//    à NkCocoaRunApp, qui rend le code à main().
static void StopLoop(int code) {
	nkentseu::sCocoaExitCode = code;
	[NSApp stop:nil];
	NSEvent *wakeup = [NSEvent otherEventWithType:NSEventTypeApplicationDefined
										 location:NSZeroPoint
									modifierFlags:0
										timestamp:0
									 windowNumber:0
										  context:nil
										  subtype:0
											data1:0
											data2:0];
	[NSApp postEvent:wakeup atStart:YES];
}

// ---------------------------------------------------------------------------
// Delegate NSApplication
// ---------------------------------------------------------------------------

@interface NkAppDelegate : NSObject <NSApplicationDelegate>
@property(nonatomic, assign) nkentseu::NkVector<nkentseu::NkString> *argsPtr;
@end

@implementation NkAppDelegate

- (void)applicationDidFinishLaunching:(NSNotification *)notif {
	(void)notif;
	if (!LaunchBeforeNkMain()) {
		// Le chemin PAR DEFAUT (celui d'avant le 17/12/2026) : nkmain dans la notification de lancement.
		nkentseu::sNkMainDone = true;
		StopLoop(LaunchNkMain(*self.argsPtr));
		return;
	}
	// NK_COCOA_LANCEMENT=fini : le lancement finit ICI ; [NSApp run] rend la main a NkCocoaRunApp, qui lance nkmain.
	StopLoop(0);
}

// Cmd+Q, le menu « Quit », une déconnexion : tant que nkmain tourne, c'est une
// DEMANDE de fermeture adressée à chaque fenêtre (la même que la croix, voir
// windowShouldClose: dans NkCocoaWindow.mm), pas un exit() qui couperait
// l'application au milieu de sa boucle — sauvegardes et libérations comprises.
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)sender {
	(void)sender;
	if (nkentseu::gState == nullptr) {
		return NSTerminateNow;
	}
	nkentseu::NkWESystem &system = nkentseu::NkWESystem::Instance();
	const nkentseu::uint32 count = system.GetWindowCount();
	for (nkentseu::uint32 i = 0; i < count; ++i) {
		nkentseu::NkWindow *window = system.GetWindowAt(i);
		if (!window) {
			continue;
		}
		nkentseu::NkWindowCloseEvent request(false);
		nkentseu::NkWESystem::Events().Enqueue_Public(request, window->GetId());
	}
	return NSTerminateCancel;
}

// NON, et c'est voulu : la fin de l'application appartient à nkmain. Avec YES,
// AppKit lançait terminate: dès que la dernière fenêtre se fermait — y compris
// quand l'application la ferme elle-même, juste avant de libérer ses
// ressources et de rendre son code.
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender {
	(void)sender;
	return NO;
}

@end

// ---------------------------------------------------------------------------
// NkCocoaRunApp — appelé par le main() C++ généré dans NkCocoa.h.
// ---------------------------------------------------------------------------

namespace nkentseu {

	int NkCocoaRunApp(int argc, const char **argv, const char *appName) {
		@autoreleasepool {
			sCocoaAppName = appName ? appName : "cocoa_app";
			NkVector<NkString> args;
			for (int i = 0; i < argc; ++i)
				args.PushBack(NkString(argv[i]));

			NSApplication *app = [NSApplication sharedApplication];
			[app setActivationPolicy:NSApplicationActivationPolicyRegular];

			// Menu minimal avec Quit
			NSMenu *menuBar = [[NSMenu alloc] init];
			NSMenuItem *appMenuItem = [[NSMenuItem alloc] init];
			[menuBar addItem:appMenuItem];
			NSMenu *appMenu = [[NSMenu alloc] init];
			[appMenuItem setSubmenu:appMenu];
			// (14/12/2026, nkcode-mac) LE MENU DU SYSTEME D'UNE APPLICATION MAC : masquer, quitter, et le menu Fenetre
			// (reduire, agrandir, plein ecran). Il n'y avait que « Quit ». Les raccourcis Cmd ne croisent pas ceux des
			// applications : le kit ne lit que Ctrl (NkEditorShell), et Cmd+lettre ne saisit aucun texte
			// (NkCocoaEventSystem.mm). Le plein ecran n'a PAS de raccourci : Ctrl+Cmd+F arriverait aussi a
			// l'application comme Ctrl+F (rechercher) ; Fn+F, le raccourci du systeme, reste disponible.
			NSString *appName = [NSString stringWithUTF8String:sCocoaAppName.CStr()];
			NSMenuItem *hideItem = [[NSMenuItem alloc] initWithTitle:[@"Masquer " stringByAppendingString:appName]
															  action:@selector(hide:)
													   keyEquivalent:@"h"];
			[appMenu addItem:hideItem];
			[appMenu addItem:[NSMenuItem separatorItem]];
			NSString *quitTitle = [@"Quitter " stringByAppendingString:appName];
			NSMenuItem *quitItem = [[NSMenuItem alloc] initWithTitle:quitTitle
															  action:@selector(terminate:)
													   keyEquivalent:@"q"];
			[appMenu addItem:quitItem];
			// Le menu Fenetre : `performMiniaturize:` / `performZoom:` / `toggleFullScreen:` vont a la fenetre CLE par
			// la chaine des repondeurs (cible nil) ; une fenetre qui ne sait pas les faire grise l'entree d'elle-meme.
			NSMenuItem *windowMenuItem = [[NSMenuItem alloc] init];
			[menuBar addItem:windowMenuItem];
			NSMenu *windowMenu = [[NSMenu alloc] initWithTitle:@"Fenêtre"];
			[windowMenuItem setSubmenu:windowMenu];
			[windowMenu addItem:[[NSMenuItem alloc] initWithTitle:@"Réduire"
														   action:@selector(performMiniaturize:)
													keyEquivalent:@"m"]];
			[windowMenu addItem:[[NSMenuItem alloc] initWithTitle:@"Agrandir"
														   action:@selector(performZoom:)
													keyEquivalent:@""]];
			[windowMenu addItem:[NSMenuItem separatorItem]];
			[windowMenu addItem:[[NSMenuItem alloc] initWithTitle:@"Plein écran"
														   action:@selector(toggleFullScreen:)
													keyEquivalent:@""]];
			[app setMainMenu:menuBar];
			[app setWindowsMenu:windowMenu]; // AppKit y ajoute la liste des fenetres ouvertes

			NkAppDelegate *delegate = [[NkAppDelegate alloc] init];
			delegate.argsPtr = &args;
			[app setDelegate:delegate];

			[app run];
			// (17/12/2026) Sous NK_COCOA_LANCEMENT=fini, applicationDidFinishLaunching: a seulement arrete la boucle :
			// nkmain tourne maintenant, hors de toute notification. Par defaut, il a deja tourne dans [app run].
			if (!sNkMainDone) {
				sNkMainDone = true;
				sCocoaExitCode = LaunchNkMain(args);
			}
		}
		return sCocoaExitCode;
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_MACOS
