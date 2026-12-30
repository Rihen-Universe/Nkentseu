/**
 * @file NkCocoaGamepad.h
 * @brief Gamepads macOS (Cocoa).
 * @details Cocoa gamepad backend
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKCOCOAGAMEPAD_H__
#define __NKENTSEU_NKWINDOW_NKCOCOAGAMEPAD_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_MACOS)

#if defined(NKENTSEU_GAMECONTROLLER_REAL)
// ⚠️ NON COMPILE, NON VERIFIE (30/09) : le backend GameController reel, ETEINT
//    par defaut. Voir NkAppleGameController.h pour l'activer sur un Mac.
#include "NKWindow/Platform/Cocoa/NkAppleGameController.h"

namespace nkentseu {

	/// @brief Dorsal de manette de cette plateforme : celui des plateformes Apple, sans changement.
	class NkCocoaGamepad final : public NkAppleGameController {};

} // namespace nkentseu

#else // le bouchon d'avant, inchange : aucune manette

#include "NKEvent/NkGamepadSystem.h"

namespace nkentseu {

	/// @brief Dorsal de manette de cette plateforme.
	class NkCocoaGamepad final : public NkIGamepad {
		public:
			/// @brief Initialise le backend (ouvre les descripteurs, enregistre les callbacks OS, configure XInput…)
			///        (dorsal macOS).
			/// @copydetails NkIGamepad::Init
			bool Init() override {
				for (auto &snapshot : mSnapshots) {
					snapshot.Clear();
				}
				return true;
			}

			/// @brief Libère toutes les ressources (ferme les descripteurs, supprime les callbacks OS…) (dorsal macOS).
			/// @copydetails NkIGamepad::Shutdown
			void Shutdown() override {
				for (auto &snapshot : mSnapshots) {
					snapshot.Clear();
				}
			}

			/// @brief Pompe les événements manette et met à jour les snapshots internes (dorsal macOS).
			/// @copydetails NkIGamepad::Poll
			void Poll() override {
				// La lecture native de GCController peut se brancher ici pour macOS.
				for (auto &snapshot : mSnapshots) {
					snapshot.connected = false;
				}
			}

			/// @brief Nombre de manettes actuellement connectées (dorsal macOS).
			/// @copydetails NkIGamepad::GetConnectedCount
			uint32 GetConnectedCount() const override {
				uint32 count = 0;
				for (const auto &snapshot : mSnapshots) {
					if (snapshot.connected) {
						++count;
					}
				}
				return count;
			}

			/// @brief Snapshot complet de la manette à l'indice idx (dorsal macOS).
			/// @copydetails NkIGamepad::GetSnapshot
			const NkGamepadSnapshot &GetSnapshot(uint32 idx) const override {
				static NkGamepadSnapshot dummy{};
				return idx < NK_MAX_GAMEPADS ? mSnapshots[idx] : dummy;
			}

			/// @brief Vibration : sans effet sur cette plateforme.
			/// @copydetails NkIGamepad::Rumble
			void Rumble(uint32, float32, float32, float32, float32, uint32) override {
			}

			/// @brief Nom du dorsal, pour les journaux.
			/// @return Une chaîne constante.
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
