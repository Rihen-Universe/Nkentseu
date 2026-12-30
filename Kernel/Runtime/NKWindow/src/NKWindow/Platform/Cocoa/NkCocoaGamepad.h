// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCocoaGamepad.h
 * @brief Gamepads macOS (Cocoa).
 * @ingroup NKWindow
 */
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKCOCOAGAMEPAD_H__
#define __NKENTSEU_NKWINDOW_NKCOCOAGAMEPAD_H__
// =============================================================================
// NkCocoaGamepad.h - Cocoa gamepad backend
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

#if defined(NKENTSEU_GAMECONTROLLER_REAL)
// ⚠️ NON COMPILE, NON VERIFIE (30/09) : le backend GameController reel, ETEINT
//    par defaut. Voir NkAppleGameController.h pour l'activer sur un Mac.
#include "NKWindow/Platform/Cocoa/NkAppleGameController.h"

namespace nkentseu {

	class NkCocoaGamepad final : public NkAppleGameController {};

} // namespace nkentseu

#else // le bouchon d'avant, inchange : aucune manette

#include "NKEvent/NkGamepadSystem.h"

namespace nkentseu {

	class NkCocoaGamepad final : public NkIGamepad {
		public:
			bool Init() override {
				for (auto &snapshot : mSnapshots) {
					snapshot.Clear();
				}
				return true;
			}

			void Shutdown() override {
				for (auto &snapshot : mSnapshots) {
					snapshot.Clear();
				}
			}

			void Poll() override {
				// Native GCController polling can be plugged here for macOS.
				for (auto &snapshot : mSnapshots) {
					snapshot.connected = false;
				}
			}

			uint32 GetConnectedCount() const override {
				uint32 count = 0;
				for (const auto &snapshot : mSnapshots) {
					if (snapshot.connected) {
						++count;
					}
				}
				return count;
			}

			const NkGamepadSnapshot &GetSnapshot(uint32 idx) const override {
				static NkGamepadSnapshot dummy{};
				return idx < NK_MAX_GAMEPADS ? mSnapshots[idx] : dummy;
			}

			void Rumble(uint32, float32, float32, float32, float32, uint32) override {
			}

			const char *GetName() const noexcept override {
				return "CocoaGamepad";
			}

		private:
			NkArray<NkGamepadSnapshot, NK_MAX_GAMEPADS> mSnapshots{};
	};

} // namespace nkentseu

#endif // NKENTSEU_GAMECONTROLLER_REAL

#endif // NKENTSEU_PLATFORM_MACOS

#endif // __NKENTSEU_NKWINDOW_NKCOCOAGAMEPAD_H__
