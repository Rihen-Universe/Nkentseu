// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWatchOS.h
// Point d'entrée watchOS (WatchKit).
// Inclure UNE SEULE FOIS via NkMain.h : ne pas inclure directement.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWATCHOS_H__
#define __NKENTSEU_NKWINDOW_NKWATCHOS_H__

#import <WatchKit/WatchKit.h>
/**
 * @file NkWatchOS.h
 * @brief Point d'entrée watchOS (WatchKit) : délégué d'application, état de démarrage et main().
 * @ingroup NKWindow
 * @note À inclure une seule fois, via NkMain.h, jamais directement.
 */

#include "NKWindow/Core/NkEntry.h"
#include "NKMemory/NkAllocator.h" // NkGetDefaultAllocator().New/Delete (regle maison : pas de new/delete)

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {
	NkEntryState *gState = nullptr;
}

// ---------------------------------------------------------------------------
// Arguments watchOS globaux
// ---------------------------------------------------------------------------

/**
 * @struct NkWatchOSArgs
 * @brief Arguments globaux watchOS : identifiant de paquet, version, build, dossier de cache et arguments du processus.
 * @ingroup NKWindow
 */
struct NkWatchOSArgs {
		NkString bundleId; ///< Identifiant du paquet de l'application.
		NkString version; ///< Version affichée de l'application.
		NkString build; ///< Numéro de construction de l'application.
		NkString cachePath; ///< Dossier de cache de l'application.
		NkVector<NkString> args; ///< Arguments de la ligne de commande.
};

static NkWatchOSArgs gWatchosArgs;

// ---------------------------------------------------------------------------
// WKApplication delegate
// ---------------------------------------------------------------------------

/// @brief Délégué de l'application : reçoit le cycle de vie du système et lance nkmain().
@interface NkWatchAppDelegate : NSObject <WKApplicationDelegate>
@end

@implementation NkWatchAppDelegate

- (void)applicationDidBecomeActive {
	if (!nkentseu::NkEntryRuntimeInit(gWatchosArgs.bundleId.CStr())) {
		return;
	}
	nkentseu::gState = nkentseu::memory::NkGetDefaultAllocator().New<nkentseu::NkEntryState>(gWatchosArgs.args);
	nkentseu::NkApplyEntryAppName(*nkentseu::gState, gWatchosArgs.bundleId.CStr());
	nkmain(*nkentseu::gState);
}

- (void)applicationWillResignActive {
	nkentseu::NkEntryRuntimeShutdown(true);
	nkentseu::memory::NkGetDefaultAllocator().Delete(nkentseu::gState);
	nkentseu::gState = nullptr;
}

@end

// ---------------------------------------------------------------------------
// main()
// ---------------------------------------------------------------------------

/**
 * @brief Point d'entrée du processus : lit le paquet (identifiant, version, build, dossier de cache) puis lance
 * WKApplicationMain avec le délégué NkWatchAppDelegate.
 * @param argc Nombre d'arguments.
 * @param argv Arguments du processus.
 * @return Le code de WKApplicationMain.
 */
int main(int argc, char *argv[]) {
	@autoreleasepool {
		NSBundle *bundle = [NSBundle mainBundle];
		gWatchosArgs.bundleId = [[bundle bundleIdentifier] UTF8String] ?: "unknown";
		gWatchosArgs.version =
			[[bundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"] description].UTF8String ?: "1.0";
		gWatchosArgs.build = [[bundle objectForInfoDictionaryKey:@"CFBundleVersion"] description].UTF8String ?: "1";

		NSArray *paths = NSSearchPathForDirectoriesInDomains(NSCachesDirectory, NSUserDomainMask, YES);
		if ([paths count] > 0)
			gWatchosArgs.cachePath = [[paths firstObject] UTF8String];

		for (int i = 0; i < argc; ++i)
			gWatchosArgs.args.PushBack(argv[i]);

		NSLog(@"[NK] Platform: watchOS");

		return WKApplicationMain(argc, argv, NSStringFromClass([NkWatchAppDelegate class]));
	}
}

#endif // __NKENTSEU_NKWINDOW_NKWATCHOS_H__
