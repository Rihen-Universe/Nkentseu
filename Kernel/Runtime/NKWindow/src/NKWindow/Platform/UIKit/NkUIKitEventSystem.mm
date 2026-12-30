// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkUIKitEventSystem.mm
// Implémentation UIKit (iOS) des méthodes platform-spécifiques de NkEventSystem.
//
// Sur iOS, les événements tactiles et de cycle de vie sont délivrés via
// UIKit à travers UIViewController / AppDelegate. PumpOS() traite la
// RunLoop CFRunLoop pour pomper les événements en attente.
//
// Les événements touch sont produits par NkUIKitWindow via une UIView dédiée
// déléguées et injectées dans NkEventSystem via Enqueue_Public().
// =============================================================================

#import <UIKit/UIKit.h>
#import <Foundation/Foundation.h>

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_IOS)

#include "NKEvent/NkEventSystem.h"
#include "NKMemory/NkAllocator.h" // NkGetDefaultAllocator().New/Delete (regle maison : pas de new/delete)
#include "NKWindow/Platform/UIKit/NkUIKitEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkTouchEvent.h"
#include "NKWindow/Core/NkWESystem.h"
#include "NKWindow/Core/NkWindow.h"

namespace nkentseu {
	using namespace math;

	// =============================================================================
	// NkEventSystem — méthodes platform-spécifiques UIKit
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

		// Sur iOS, pumper la CFRunLoop en mode non-bloquant pour traiter
		// les callbacks UIKit en attente (timers, sources réseau, etc.)
		//
		// (16/12/2026) TANT QU'IL Y EN A, et non un seul par image : avec TRUE, CFRunLoopRunInMode revient
		// après UNE source traitée ; un glissement du doigt (plusieurs touchers par image sur un écran à 120 Hz)
		// prenait du retard. Bornée : une source bavarde ne doit pas retenir l'image. La seconde boucle est le mode où
		// UIKit livre les touchers pendant un défilement système (clavier, centre de notifications). La réserve
		// d'objets
		// (@autoreleasepool) rend à chaque image ce que UIKit y dépose : la boucle du jeu ne revient jamais à celle du
		// système, qui le ferait sinon. Avant : CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.0, TRUE);
		@autoreleasepool {
			const int32 kMaxSources = 64;
			for (int32 i = 0; i < kMaxSources; ++i) {
				if (CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.0, TRUE) != kCFRunLoopRunHandledSource) {
					break;
				}
			}
			for (int32 i = 0; i < kMaxSources; ++i) {
				if (CFRunLoopRunInMode((CFStringRef)UITrackingRunLoopMode, 0.0, TRUE) != kCFRunLoopRunHandledSource) {
					break;
				}
			}
		}
		// Pas de demande de fermeture à relever ici : sur iOS, c'est le système qui ferme (NkAppleMobileMain.mm).

		mPumping = false;
	}

	const char *NkEventSystem::GetPlatformName() const noexcept {
		return "UIKit";
	}

	// =============================================================================
	// Enqueue_Public — exposé pour les UIView delegates
	// =============================================================================

	void NkEventSystem::Enqueue_Public(NkEvent &evt, NkWindowId winId) {
		Enqueue(evt, winId);
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_IOS
