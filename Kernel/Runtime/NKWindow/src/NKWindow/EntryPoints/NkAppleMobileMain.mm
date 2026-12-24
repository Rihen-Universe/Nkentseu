// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkAppleMobileMain.mm — le point d'entrée iOS/tvOS/visionOS, côté ObjC++.
//
// Même chirurgie que NkCocoaMain.mm : NkAppleMobile.h définissait délégué
// UIKit + main() EN OBJECTIVE-C dans un header inclus par le main.cpp C++ des
// applications (NSString dans une TU C++ = mur d'erreurs — révélé par le
// premier probe iOS en CI, 2026-08-11). Tout l'ObjC vit ici, compilé par
// NKWindow ; le header ne fait que déléguer (NkAppleMobileRunApp).
//
// (16/12/2026, nkora-ios-1) L'OUVERTURE DE L'APPLICATION. Avant, nkmain() (donc TOUTE la partie, boucle comprise)
// tournait DANS application:didFinishLaunchingWithOptions: : cette méthode ne rendait jamais la main, iOS ne
// considérait jamais l'application ouverte, et son chien de garde la ferme au bout de quelques secondes sur un vrai
// iPhone (le simulateur ne le fait pas : le défaut n'y aurait pas paru). Maintenant :
//   1. l'ouverture se termine tout de suite ;
//   2. iOS donne sa scène (UIWindowScene : le cycle de vie qu'Apple exige avec le SDK d'iOS 27, TN3187) ;
//   3. nkmain() part au tour suivant de la boucle d'événements (performSelector:afterDelay: et surtout PAS
//      dispatch_async : la file principale est série, elle ne livrerait plus rien tant que nkmain tourne) ;
//   4. NkEventSystem::PumpOS fait avancer cette même boucle à chaque image, d'où viennent les touchers et le cycle de vie.
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_IOS)

#import <UIKit/UIKit.h>
#include "NKWindow/Core/NkEntry.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWESystem.h"
#include "NKWindow/Platform/UIKit/NkUIKitScene.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

#include <cstdio>  // std::fflush
#include <cstdlib> // std::exit, std::_Exit

namespace nkentseu {
	NkEntryState *gState = nullptr;
	static NkString sMobileAppName;
	static NkVector<NkString> sMobileArgs;

	// (16/12/2026, nkora-ios-1) L'état du cycle de vie. Tout se passe sur le fil principal (UIKit).
	static UIWindowScene *sMobileScene = nil;
	static bool sMobileLance = false;		// nkmain a commencé : les fenêtres et les événements existent
	static bool sMobileArrierePlan = false; // dernier état envoyé aux fenêtres
	static bool sMobileFocus = true;		// idem

	UIWindowScene *NkUIKitSceneCourante() {
		return sMobileScene;
	}

	void NkUIKitPoserScene(UIWindowScene *scene) {
		if (scene == sMobileScene) {
			return;
		}
#if !__has_feature(objc_arc)
		[scene retain];
		[sMobileScene release];
#endif
		sMobileScene = scene;
		if (scene == nil || !sMobileLance) {
			return;
		}
		// iOS peut rendre une scène au système pendant l'arrière-plan, puis en donner une AUTRE au retour : les fenêtres
		// du jeu, restées sur l'ancienne, ne s'afficheraient plus.
		const uint32 nombre = NkWESystem::Instance().GetWindowCount();
		for (uint32 i = 0; i < nombre; ++i) {
			NkWindow *w = NkWESystem::Instance().GetWindowAt(i);
			UIView *vue = w != nullptr ? w->GetSurfaceDesc().view : nil;
			UIWindow *fenetre = vue != nil ? vue.window : nil;
			if (fenetre != nil && fenetre.windowScene != scene) {
				fenetre.windowScene = scene;
				[fenetre makeKeyAndVisible];
			}
		}
	}

	/// Le même événement à toutes les fenêtres ouvertes.
	template <typename TEvenement> static void NkMobileDireAuxFenetres() {
		if (!sMobileLance) {
			return;
		}
		const uint32 nombre = NkWESystem::Instance().GetWindowCount();
		for (uint32 i = 0; i < nombre; ++i) {
			NkWindow *w = NkWESystem::Instance().GetWindowAt(i);
			if (w != nullptr && w->IsOpen()) {
				TEvenement evenement;
				NkWESystem::Events().Enqueue_Public(evenement, w->GetId());
			}
		}
	}

	void NkUIKitPoserArrierePlan(bool arrierePlan) {
		if (arrierePlan == sMobileArrierePlan) {
			return; // iOS dit aussi « au premier plan » à la première ouverture : rien n'était caché
		}
		sMobileArrierePlan = arrierePlan;
		if (arrierePlan) {
			NkMobileDireAuxFenetres<NkWindowHiddenEvent>();
		} else {
			NkMobileDireAuxFenetres<NkWindowShownEvent>();
		}
	}

	void NkUIKitPoserFocus(bool actif) {
		if (actif == sMobileFocus) {
			return;
		}
		sMobileFocus = actif;
		if (actif) {
			NkMobileDireAuxFenetres<NkWindowFocusGainedEvent>();
		} else {
			NkMobileDireAuxFenetres<NkWindowFocusLostEvent>();
		}
	}

	/// Toute la partie. Ne revient qu'à la fin du jeu.
	static void NkMobileLancer() {
		if (sMobileLance) {
			return;
		}
		if (!NkEntryRuntimeInit(sMobileAppName.CStr())) {
			NSLog(@"[Nkentseu] initialisation refusee : l'application ne demarre pas");
			std::exit(1);
		}
		sMobileLance = true;
		int code = 0;
		{
			NkEntryState state(sMobileArgs);
			NkApplyEntryAppName(state, sMobileAppName.CStr());
			gState = &state;
			code = nkmain(state);
			gState = nullptr;
		}
		sMobileLance = false;
		NkEntryRuntimeShutdown(true);
		// Le jeu s'est fermé lui-même (bouton Quitter, capture d'un banc) : sans cette sortie, il resterait un écran noir
		// figé, car UIApplicationMain ne rend jamais la main. _Exit et non exit : la mémoire de la maison vient d'être
		// rendue, les destructeurs des objets statiques passeraient après elle.
		std::fflush(nullptr);
		std::_Exit(code);
	}
} // namespace nkentseu

@interface NkAppDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow *window;
- (void)nk_lancer;
@end

@interface NkSceneDelegate : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, strong) UIWindow *window;
@end

@implementation NkAppDelegate

- (BOOL)application:(UIApplication *)app didFinishLaunchingWithOptions:(NSDictionary *)options {
	(void)app;
	(void)options;
	// Le lancement vient de la scène (NkSceneDelegate). Si iOS n'en donne aucune (une application sans ce cycle de vie),
	// la partie part quand même, une seconde plus tard ; nk_lancer ne sert qu'une fois.
	[self performSelector:@selector(nk_lancer) withObject:nil afterDelay:1.0];
	return YES;
}

- (UISceneConfiguration *)application:(UIApplication *)app
	configurationForConnectingSceneSession:(UISceneSession *)session
								   options:(UISceneConnectionOptions *)options {
	(void)app;
	(void)options;
	UISceneConfiguration *configuration = [UISceneConfiguration configurationWithName:nil sessionRole:session.role];
	// Un écran externe garde la copie d'écran du système : pas de délégué pour lui.
	if ([session.role isEqualToString:UIWindowSceneSessionRoleApplication]) {
		configuration.sceneClass = [UIWindowScene class];
		configuration.delegateClass = [NkSceneDelegate class];
	}
	return configuration;
}

- (void)nk_lancer {
	[NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(nk_lancer) object:nil];
	nkentseu::NkMobileLancer();
}

- (void)applicationWillTerminate:(UIApplication *)application {
	(void)application;
	// (16/12/2026, nkora-ios-1) La partie tourne encore sous cet appel (PumpOS) : détruire l'environnement ici lui
	// retirerait le sol. On la prévient comme d'un départ en arrière-plan (elle enregistre), et iOS ferme ensuite.
	// Avant : nkentseu::NkEntryRuntimeShutdown(true);
	nkentseu::NkUIKitPoserArrierePlan(true);
}

@end

@implementation NkSceneDelegate

- (void)scene:(UIScene *)scene
	willConnectToSession:(UISceneSession *)session
				 options:(UISceneConnectionOptions *)options {
	(void)session;
	(void)options;
	if (![scene isKindOfClass:[UIWindowScene class]]) {
		return;
	}
	nkentseu::NkUIKitPoserScene(static_cast<UIWindowScene *>(scene));
	NSObject *delegue = (NSObject *)[UIApplication sharedApplication].delegate;
	[delegue performSelector:@selector(nk_lancer) withObject:nil afterDelay:0.0];
}

- (void)sceneDidDisconnect:(UIScene *)scene {
	if (scene == nkentseu::NkUIKitSceneCourante()) {
		nkentseu::NkUIKitPoserScene(nil);
	}
}

- (void)sceneDidBecomeActive:(UIScene *)scene {
	(void)scene;
	nkentseu::NkUIKitPoserFocus(true);
}

- (void)sceneWillResignActive:(UIScene *)scene {
	(void)scene;
	nkentseu::NkUIKitPoserFocus(false);
}

- (void)sceneWillEnterForeground:(UIScene *)scene {
	(void)scene;
	nkentseu::NkUIKitPoserArrierePlan(false);
}

- (void)sceneDidEnterBackground:(UIScene *)scene {
	(void)scene;
	nkentseu::NkUIKitPoserArrierePlan(true);
}

@end

namespace nkentseu {

	int NkAppleMobileRunApp(int argc, char **argv, const char *appName) {
		@autoreleasepool {
			sMobileAppName = appName ? appName : "ios_app";
			// Infos bundle
			NSBundle *b = [NSBundle mainBundle];
			sMobileArgs.PushBack(NkString([[b bundleIdentifier] UTF8String] ?: ""));
			sMobileArgs.PushBack(
				NkString([[b objectForInfoDictionaryKey:@"CFBundleShortVersionString"] UTF8String] ?: ""));

			NSArray *paths = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES);
			if ([paths count])
				sMobileArgs.PushBack(NkString([[paths firstObject] UTF8String]));

			// Une ligne écrite est une ligne sortie : vers un fichier (simctl launch --stdout=), la sortie standard attend
			// sinon d'avoir 4 Ko, et tout ce qui précède une fermeture par le système serait perdu.
			std::setvbuf(stdout, nullptr, _IOLBF, 0);

			// (16/12/2026, nkora-ios-1) Les options du lancement, APRÈS ces trois-là : « xcrun simctl launch <appareil>
			// <identifiant> --option=... » (bancs) ; iOS n'en donne aucune quand on touche l'icône.
			for (int i = 1; i < argc; ++i) {
				if (argv[i] != nullptr) {
					sMobileArgs.PushBack(NkString(argv[i]));
				}
			}

			return UIApplicationMain(argc, argv, nil, NSStringFromClass([NkAppDelegate class]));
		}
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_IOS
