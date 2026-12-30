// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkUikit.h
// Point d'entrée iOS/tvOS (UIKit).
// Inclure UNE SEULE FOIS via NkMain.h : ne pas inclure directement.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKUIKIT_H__
#define __NKENTSEU_NKWINDOW_NKUIKIT_H__

#import <UIKit/UIKit.h>
/**
 * @file NkUikit.h
 * @brief Point d'entrée iOS, tvOS et visionOS par UIKit : délégué d'application, état de démarrage et main().
 * @ingroup NKWindow
 * @note À inclure une seule fois, via NkMain.h, jamais directement.
 */

#include "NKWindow/Core/NkEntry.h"
#include "NKMemory/NkAllocator.h" // NkGetDefaultAllocator().New/Delete (regle maison : pas de new/delete)

// ---------------------------------------------------------------------------
// Arguments iOS globaux
// ---------------------------------------------------------------------------

/**
 * @struct NkAppleMobileArgs
 * @brief Arguments globaux iOS : identifiant de paquet, version, build, dossier Documents et arguments du processus.
 * @ingroup NKWindow
 */
struct NkAppleMobileArgs {
		NkString bundleId; ///< Identifiant du paquet de l'application.
		NkString version; ///< Version affichée de l'application.
		NkString build; ///< Numéro de construction de l'application.
		NkString documentsPath; ///< Dossier des documents de l'application.
		NkVector<NkString> args; ///< Arguments de la ligne de commande.
};

static NkAppleMobileArgs gIosArgs;

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {
	NkEntryState *gState = nullptr;
}

// ---------------------------------------------------------------------------
// Delegate UIKit
// ---------------------------------------------------------------------------

/// @brief Délégué de l'application : reçoit le cycle de vie du système et lance nkmain().
@interface NkUIAppDelegate : UIResponder <UIApplicationDelegate>
@end

@implementation NkUIAppDelegate

- (BOOL)application:(UIApplication *)app didFinishLaunchingWithOptions:(NSDictionary *)opts {
	if (!nkentseu::NkEntryRuntimeInit(gIosArgs.bundleId.CStr())) {
		return NO;
	}
	nkentseu::gState = nkentseu::memory::NkGetDefaultAllocator().New<nkentseu::NkEntryState>(gIosArgs.args);
	nkentseu::NkApplyEntryAppName(*nkentseu::gState, gIosArgs.bundleId.CStr());
	int ret = nkmain(*nkentseu::gState);
	(void)ret;
	return YES;
}

- (void)applicationWillTerminate:(UIApplication *)app {
	(void)app;
	nkentseu::NkEntryRuntimeShutdown(true);
	nkentseu::memory::NkGetDefaultAllocator().Delete(nkentseu::gState);
	nkentseu::gState = nullptr;
}

@end

// ---------------------------------------------------------------------------
// main()
// ---------------------------------------------------------------------------

/**
 * @brief Point d'entrée du processus : lit le paquet (identifiant, version, build, dossier Documents) puis lance
 * UIApplicationMain avec le délégué NkUIAppDelegate.
 * @param argc Nombre d'arguments.
 * @param argv Arguments du processus.
 * @return Le code de UIApplicationMain.
 */
int main(int argc, char *argv[]) {
	@autoreleasepool {
		NSBundle *bundle = [NSBundle mainBundle];
		gIosArgs.bundleId = [[bundle bundleIdentifier] UTF8String] ?: "unknown";
		gIosArgs.version =
			[[bundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"] description].UTF8String ?: "1.0";
		gIosArgs.build = [[bundle objectForInfoDictionaryKey:@"CFBundleVersion"] description].UTF8String ?: "1";

		NSArray *paths = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES);
		if ([paths count] > 0)
			gIosArgs.documentsPath = [[paths firstObject] UTF8String];

		for (int i = 0; i < argc; ++i)
			gIosArgs.args.PushBack(argv[i]);

#if TARGET_OS_TV
		NSLog(@"[NK] Platform: tvOS");
#elif TARGET_OS_VISION
		NSLog(@"[NK] Platform: visionOS");
#else
		NSLog(@"[NK] Platform: iOS");
#endif

		return UIApplicationMain(argc, argv, nil, NSStringFromClass([NkUIAppDelegate class]));
	}
}

#endif // __NKENTSEU_NKWINDOW_NKUIKIT_H__
