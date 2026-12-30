// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWESystem.cpp â€” cycle de vie global + registre des fenÃªtres
// =============================================================================

#include "NkWESystem.h"
#include "NKTime/NkChrono.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkGamepadSystem.h"
#include "NKEvent/NkEventDispatcher.h"
#include "NkWindow.h"
#include "NkWindowAudit.h"

// ---------------------------------------------------------------------------
// Selection du backend gamepad par plateforme
// (deplace depuis NkGamepadSystem.cpp pour isoler NKEvent des includes NKWindow)
// ---------------------------------------------------------------------------

#if defined(NKENTSEU_FORCE_WINDOWING_NOOP_ONLY)
#include "NKWindow/Platform/Noop/NkNoopGamepad.h"
using PlatformGamepad = nkentseu::NkNoopGamepad;

#elif defined(NKENTSEU_PLATFORM_UWP)
#include "NKWindow/Platform/UWP/NkUWPGamepad.h"
using PlatformGamepad = nkentseu::NkUWPGamepad;

#elif defined(NKENTSEU_PLATFORM_XBOX)
#include "NKWindow/Platform/Xbox/NkXboxGamepad.h"
using PlatformGamepad = nkentseu::NkXboxGamepad;

#elif defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
#include "NKWindow/Platform/Win32/NkWin32Gamepad.h"
using PlatformGamepad = nkentseu::NkWin32Gamepad;

#elif defined(NKENTSEU_PLATFORM_MACOS)
#include "NKWindow/Platform/Cocoa/NkCocoaGamepad.h"
using PlatformGamepad = nkentseu::NkCocoaGamepad;

#elif defined(NKENTSEU_PLATFORM_IOS)
#include "NKWindow/Platform/UIKit/NkUIKitGamepad.h"
using PlatformGamepad = nkentseu::NkUIKitGamepad;

#elif defined(NKENTSEU_PLATFORM_ANDROID)
#include "NKWindow/Platform/Android/NkAndroidGamepad.h"
using PlatformGamepad = nkentseu::NkAndroidGamepad;

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
#include "NKWindow/Platform/HarmonyOS/NkHarmonyGamepad.h"
using PlatformGamepad = nkentseu::NkHarmonyGamepad;

#elif defined(NKENTSEU_WINDOWING_XCB) || defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_WAYLAND)
#include "NKWindow/Platform/Linux/NkLinuxGamepadBackend.h"
using PlatformGamepad = nkentseu::NkLinuxGamepad;

#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include "NKWindow/Platform/Emscripten/NkEmscriptenGamepad.h"
using PlatformGamepad = nkentseu::NkEmscriptenGamepad;

#else
#include "NKWindow/Platform/Noop/NkNoopGamepad.h"
using PlatformGamepad = nkentseu::NkNoopGamepad;
#endif

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <ole2.h>
#pragma comment(lib, "ole32.lib")
#endif

namespace nkentseu {

	NkWESystem &NkWESystem::Instance() {
		static NkWESystem sInstance;
		return sInstance;
	}

	bool NkWESystem::Initialize(const NkAppData &data) {
		if (mInitialised)
			return true;
		mAppData = data;
		if (mWindows.BucketCount() == 0) {
			mWindows.Rehash(32);
		}

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
		// Point 6 : OleInitialize une seule fois ici, avant toute crÃ©ation
		// de fenÃªtre ou de NkWin32DropTarget. Tous les DropTarget crÃ©Ã©s
		// ultÃ©rieurement peuvent appeler RegisterDragDrop directement sans
		// rappeler OleInitialize.
		if (!mOleInitialised) {
			HRESULT hr = OleInitialize(nullptr);
			// S_FALSE signifie que OLE Ã©tait dÃ©jÃ  initialisÃ© sur ce thread â€” acceptable.
			mOleInitialised = SUCCEEDED(hr);
		}
#endif

		// NkEventSystem est possÃ©dÃ© ici â€” on appelle Init() directement
		if (!mEventSystem.Init())
			return false;

		// Injection de dependances croisees (NKEvent ne depend pas de NKWindow)
		mEventSystem.SetGamepadSystem(&mGamepadSystem);
		mGamepadSystem.SetEventSystem(&mEventSystem);
		NkInput.SetEventSystem(&mEventSystem);
		NkInput.SetGamepadSystem(&mGamepadSystem);

		// Cree le backend gamepad specifique a la plateforme
		{
			memory::NkAllocator &allocator = memory::NkGetDefaultAllocator();
			auto backend = memory::NkUniquePtr<NkIGamepad>(allocator.New<PlatformGamepad>(),
														   memory::NkDefaultDelete<NkIGamepad>(&allocator));
			mGamepadSystem.Init(traits::NkMove(backend));
		}
		// MINUTERIE FINE, demandee ici pour TOUTE application et non plus
		// seulement pour celles qui initialisent NKRenderer. Sans elle, tout
		// Sleep de 1 a 12 ms dure ~15,5 ms et une boucle calee au sommeil tourne
		// a 40 img/s la ou elle en vise 60 (mesure du 2026-08-15). Rendue dans
		// Close() : le systeme compte les demandes par processus, une demande
		// sans restitution est une fuite, pas un reglage.
		if (mAppData.enablePreciseTiming)
			NkChrono::BeginPreciseTiming();

		// ALIMENTATION AUTOMATIQUE DES ACTIONS
		//
		// Avant le 2026-09-05, NkActionManager etait un objet isole : personne
		// dans le depot n'en creait, et une application devait appeler
		// TriggerAction elle-meme depuis sa boucle. C'etait le seul etage de
		// l'entree qui ne se branchait pas tout seul, alors que NkEvents,
		// NkGamepads et NkInput le font depuis toujours.
		//
		// On s'abonne donc ici, une fois pour le processus. Les abonnements
		// sont appeles A L'EMPILEMENT : une application qui vide la file
		// elle-meme ne les prive de rien, et une application qui ne la vide
		// jamais recoit quand meme ses actions.
		// Les QUATRE appareils, et pas seulement le clavier : une action liee a
		// un bouton de manette ne partait pas, ce qui vidait de son sens l'idee
		// meme d'action, qui est justement de ne pas nommer l'appareil.
		NkActionManager &actions = mEventSystem.GetActionManager();

		mEventSystem.AddEventCallback<NkKeyPressEvent>([&actions](NkKeyPressEvent *e) {
			// Touche enfoncée : l'action s'arme.
			actions.TriggerAction(NkInputCode::Key(e->GetKey()), true);
		});
		mEventSystem.AddEventCallback<NkKeyReleaseEvent>([&actions](NkKeyReleaseEvent *e) {
			// Touche relâchée : l'action se désarme.
			actions.TriggerAction(NkInputCode::Key(e->GetKey()), false);
		});
		mEventSystem.AddEventCallback<NkMouseButtonPressEvent>([&actions](NkMouseButtonPressEvent *e) {
			actions.TriggerAction(NkInputCode::Mouse(e->GetButton()), true);
		});
		mEventSystem.AddEventCallback<NkMouseButtonReleaseEvent>([&actions](NkMouseButtonReleaseEvent *e) {
			actions.TriggerAction(NkInputCode::Mouse(e->GetButton()), false);
		});
		mEventSystem.AddEventCallback<NkGamepadButtonPressEvent>([&actions](NkGamepadButtonPressEvent *e) {
			actions.TriggerAction(NkInputCode::Gamepad(e->GetButton()), true);
		});
		mEventSystem.AddEventCallback<NkGamepadButtonReleaseEvent>([&actions](NkGamepadButtonReleaseEvent *e) {
			actions.TriggerAction(NkInputCode::Gamepad(e->GetButton()), false);
		});

		mInitialised = true;
		return true;
	}

	void NkWESystem::Close() {
		if (!mInitialised)
			return;

		mGamepadSystem.Shutdown();
		mEventSystem.Shutdown();

		// Symetrique de la demande faite dans Initialise. Inconditionnel : la
		// fonction sait elle-meme si quelque chose a ete demande, et tester
		// mAppData ici rouvrirait le trou si le drapeau changeait entre les deux.
		NkChrono::EndPreciseTiming();

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
		// Point 6 : OleUninitialize symÃ©trique Ã  OleInitialize
		if (mOleInitialised) {
			OleUninitialize();
			mOleInitialised = false;
		}
#endif

		mInitialised = false;
	}

	// -------------------------------------------------------------------------
	// Window registry
	// -------------------------------------------------------------------------

	NkWindowId NkWESystem::RegisterWindow(NkWindow *win) {
		if (!win)
			return NK_INVALID_WINDOW_ID;
		// CE QUI NE PEUT PAS AGIR LE DIT. Tous les dorsaux passent par ici dans
		// leur `Create` : c'est le seul endroit d'ou un refus nomme atteint les
		// douze plateformes. Silencieux si l'appelant n'a rien demande d'autre
		// que les defauts. Voir NkWindowAudit.h.
		NkWindowAuditCurrentBackend(win->GetConfig());
		if (mWindows.BucketCount() == 0) {
			mWindows.Rehash(32);
		}
		NkWindowId id = mNextWindowId++;
		mWindows[id] = win;
		return id;
	}

	void NkWESystem::UnregisterWindow(NkWindowId id) {
		if (mWindows.Contains(id)) {
			mWindows.Erase(id);
			mEventSystem.RemoveWindowCallback(id);
		}
	}

	NkWindow *NkWESystem::GetWindow(NkWindowId id) const {
		auto *win = mWindows.Find(id);
		return win ? *win : nullptr;
	}

	NkWindow *NkWESystem::GetWindowAt(uint32 index) const {
		if (index >= mWindows.Size())
			return nullptr;
		uint32 i = 0;
		NkWindow *result = nullptr;
		mWindows.ForEach([&](NkWindowId, NkWindow *win) {
			if (i++ == index)
				result = win;
		});
		return result;
	}

} // namespace nkentseu
