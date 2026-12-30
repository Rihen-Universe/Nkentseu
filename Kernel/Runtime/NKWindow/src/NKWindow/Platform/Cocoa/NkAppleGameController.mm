// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkAppleGameController.mm
// =============================================================================
// Description :
//   Corps du backend GameController (macOS / iOS). Voir NkAppleGameController.h.
//
// ⚠️⚠️ NON COMPILE, NON VERIFIE (30/09/2026) : ecrit sans chaine Apple. Eteint
//    tant que NKENTSEU_GAMECONTROLLER_REAL n'est pas defini ; ce fichier n'est
//    alors qu'une unite de compilation vide. ⚠️⚠️
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKWindow/Platform/Cocoa/NkAppleGameController.h"

#if (defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_IOS)) && defined(NKENTSEU_GAMECONTROLLER_REAL)

#import <GameController/GameController.h>

#include <cstdio>

namespace nkentseu {

	NkAppleGameController::~NkAppleGameController() {
		Shutdown();
	}

	bool NkAppleGameController::Init() {
		for (auto &s : mSnapshots) {
			s.Clear();
		}
		return true;
	}

	void NkAppleGameController::Shutdown() {
		for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
			Release(i);
		}
	}

	void NkAppleGameController::Release(uint32 i) noexcept {
		if (mGamepads[i] != nullptr) {
			CFRelease(mGamepads[i]);
			mGamepads[i] = nullptr;
		}
		mSnapshots[i].Clear();
	}

	void NkAppleGameController::Poll() {
		@autoreleasepool {
			NSArray<GCController *> *list = [GCController controllers];
			bool vu[NK_MAX_GAMEPADS] = {};
			for (GCController *c in list) {
				GCExtendedGamepad *g = c.extendedGamepad;
				if (g == nil) {
					continue; // micro gamepad (telecommande Siri) : pas une manette de jeu
				}
				// L'IDENTITE de l'objet donne l'emplacement : l'ordre de la liste
				// change quand une autre manette se debranche.
				const void *id = (__bridge const void *)c;
				int32 slot = -1;
				int32 free = -1;
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
					if (mGamepads[i] == id) {
						slot = static_cast<int32>(i);
						break;
					}
					if (mGamepads[i] == nullptr && free < 0) {
						free = static_cast<int32>(i);
					}
				}
				if (slot < 0) {
					if (free < 0) {
						continue;
					}
					slot = free;
					mGamepads[slot] = CFBridgingRetain(c);
					NkGamepadSnapshot &n = mSnapshots[slot];
					n.Clear();
					n.info.index = static_cast<uint32>(slot);
					n.info.type = NkGamepadType::NK_GamepadType_Generic;
					n.info.numButtons = static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Max);
					n.info.numAxes = static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_Max);
					const char *name = c.vendorName != nil ? [c.vendorName UTF8String] : "GameController";
					std::snprintf(n.info.name, sizeof(n.info.name), "%s", name != nullptr ? name : "GameController");
					std::snprintf(n.info.id, sizeof(n.info.id), "GC_%d", slot);
				}
				vu[slot] = true;

				NkGamepadSnapshot &s = mSnapshots[slot];
				const NkGamepadInfo info = s.info;
				s.Clear();
				s.info = info;
				s.connected = true;
				auto button = [&](NkGamepadButton b, GCControllerButtonInput *entry) {
					if (entry != nil) {
						s.buttons[static_cast<uint32>(b)] = entry.isPressed ? true : false;
					}
				};
				button(NkGamepadButton::NK_GamepadButton_South, g.buttonA);
				button(NkGamepadButton::NK_GamepadButton_East, g.buttonB);
				button(NkGamepadButton::NK_GamepadButton_West, g.buttonX);
				button(NkGamepadButton::NK_GamepadButton_North, g.buttonY);
				button(NkGamepadButton::NK_GamepadButton_LB, g.leftShoulder);
				button(NkGamepadButton::NK_GamepadButton_RB, g.rightShoulder);
				button(NkGamepadButton::NK_GamepadButton_DPad_Up, g.dpad.up);
				button(NkGamepadButton::NK_GamepadButton_DPad_Down, g.dpad.down);
				button(NkGamepadButton::NK_GamepadButton_DPad_Left, g.dpad.left);
				button(NkGamepadButton::NK_GamepadButton_DPad_Right, g.dpad.right);
				if (@available(macOS 10.14.1, iOS 12.1, *)) {
					button(NkGamepadButton::NK_GamepadButton_Left_Stick, g.leftThumbstickButton);
					button(NkGamepadButton::NK_GamepadButton_Right_Stick, g.rightThumbstickButton);
				}
				if (@available(macOS 10.15, iOS 13.0, *)) {
					button(NkGamepadButton::NK_GamepadButton_Start, g.buttonMenu);
					button(NkGamepadButton::NK_GamepadButton_Back, g.buttonOptions);
				}
				if (@available(macOS 11.0, iOS 14.0, *)) {
					button(NkGamepadButton::NK_GamepadButton_Guide, g.buttonHome);
				}

				const float32 lt = g.leftTrigger.value;
				const float32 rt = g.rightTrigger.value;
				s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LX)] = g.leftThumbstick.xAxis.value;
				s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LY)] = g.leftThumbstick.yAxis.value;
				s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_RX)] = g.rightThumbstick.xAxis.value;
				s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_RY)] = g.rightThumbstick.yAxis.value;
				s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LT)] = lt;
				s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_RT)] = rt;
				s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_LT_Digital)] = lt > 0.5f;
				s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_RT_Digital)] = rt > 0.5f;
				const bool right = s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Right)];
				const bool left = s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Left)];
				const bool top = s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Up)];
				const bool bottom = s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Down)];
				s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_DPad_X)] = right ? 1.f : (left ? -1.f : 0.f);
				s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_DPad_Y)] = top ? 1.f : (bottom ? -1.f : 0.f);
			}
			for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
				if (!vu[i] && mGamepads[i] != nullptr) {
					Release(i);
				}
			}
		}
	}

	uint32 NkAppleGameController::GetConnectedCount() const {
		uint32 n = 0;
		for (const auto &s : mSnapshots) {
			n += s.connected ? 1u : 0u;
		}
		return n;
	}

	const NkGamepadSnapshot &NkAppleGameController::GetSnapshot(uint32 idx) const {
		static const NkGamepadSnapshot empty{};
		return idx < NK_MAX_GAMEPADS ? mSnapshots[idx] : empty;
	}

	void NkAppleGameController::Rumble(uint32, float32, float32, float32, float32, uint32) {
	}

	const char *NkAppleGameController::GetName() const noexcept {
		return "GameController (sans vibration)";
	}

} // namespace nkentseu

#endif // (macOS || iOS) && NKENTSEU_GAMECONTROLLER_REAL
