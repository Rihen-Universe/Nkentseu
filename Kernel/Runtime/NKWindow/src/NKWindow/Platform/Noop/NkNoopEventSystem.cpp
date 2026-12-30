// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkNoopEventSystem.cpp
// Headless/fallback implementation of platform-specific NkEventSystem methods.
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_FORCE_WINDOWING_NOOP_ONLY) ||                                                                     \
	(!defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX) &&     \
	 !defined(NKENTSEU_PLATFORM_ANDROID) && !defined(NKENTSEU_PLATFORM_MACOS) && !defined(NKENTSEU_PLATFORM_IOS) &&    \
	 !defined(NKENTSEU_PLATFORM_EMSCRIPTEN) && !defined(__EMSCRIPTEN__) &&                                             \
	 !(defined(NKENTSEU_PLATFORM_LINUX) &&                                                                             \
	   (defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB) || defined(NKENTSEU_WINDOWING_WAYLAND))))

#include "NKEvent/NkEventSystem.h"
#include "NKWindow/Platform/Noop/NkNoopEventSystem.h" // struct NkEventSystemData (complet)
#include "NKMemory/NkAllocator.h"					  // NkGetDefaultAllocator().New/Delete

namespace nkentseu {
	using namespace math;

	bool NkEventSystem::Init() {
		if (mReady) {
			return true;
		}

		mData = memory::NkGetDefaultAllocator().New<NkEventSystemData>();
		if (mData == nullptr)
			return false;

		mTotalEventCount = 0;
		{
			NkScopedSpinLock lock(mQueueMutex);
			mEventQueue.Clear();
		}
		mPumping = false;
		mReady = true;
		// (15/12/2026, lot S1.3) mData est un POINTEUR : « mData.mInitialized » ne compilait pas, ce
		// dorsal n'avait jamais ete construit. Etait : mData.mInitialized = true;
		mData->mInitialized = true;
		return true;
	}

	// (15/12/2026) la declaration de NKEvent rend void ; etait : bool NkEventSystem::Shutdown() {
	void NkEventSystem::Shutdown() {
		memory::NkGetDefaultAllocator().Delete(mData);
		mData = nullptr;
	}

	void NkEventSystem::PumpOS() {
		if (!mReady || mPumping) {
			return;
		}
		mPumping = true;
		// No operating-system queue in headless/noop mode.
		mPumping = false;
	}

	const char *NkEventSystem::GetPlatformName() const noexcept {
		return "Noop";
	}

	void NkEventSystem::Enqueue_Public(NkEvent &evt, NkWindowId winId) {
		Enqueue(evt, winId);
	}

} // namespace nkentseu

#endif
