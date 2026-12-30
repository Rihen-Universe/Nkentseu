/**
 * @file NkHarmonyGamepad.h
 * @brief Gamepads HarmonyOS : une version de remplacement (stub) qui ne détecte aucune manette.
 * @details HarmonyOS gamepad backend (STUB)
 *
 *          Implémentation STUB alignée sur l'interface NkIGamepad (NkGamepadSystem.h).
 *          Permet de COMPILER NKWindow pour HarmonyOS sans tirer OH_Input ; toutes les
 *          méthodes retournent des valeurs par défaut (aucune manette détectée).
 *
 *          L'intégration réelle utilisera OH_Input_GetGamepadAxisValue (API 13+) et
 *          OH_Input_SetGamepadVibration (API 14+) : gardée pour plus tard quand un
 *          dispositif HarmonyOS pourra être testé.
 *
 *          Interface NkIGamepad implémentée (signatures exactes) :
 *            - bool Init() / void Shutdown()
 *            - void Poll()
 *            - uint32 GetConnectedCount() const
 *            - const NkGamepadSnapshot& GetSnapshot(uint32 idx) const
 *            - void Rumble(uint32, float, float, float, float, uint32)
 *            - const char* GetName() const noexcept
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKHARMONYGAMEPAD_H__
#define __NKENTSEU_NKWINDOW_NKHARMONYGAMEPAD_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_HARMONYOS)

#include "NKEvent/NkGamepadSystem.h"

namespace nkentseu {

	/**
	 * @brief backend stub conforme NkIGamepad
	 */
	class NkHarmonyGamepad final : public NkIGamepad {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkHarmonyGamepad() = default;
			/// @brief Libère le dorsal.
			~NkHarmonyGamepad() override = default;

			/// @brief --- Cycle de vie ---
			bool Init() override {
				return true;
			}

			/// @brief Libère toutes les ressources (ferme les descripteurs, supprime les callbacks OS…) (dorsal
			///        HarmonyOS).
			/// @copydetails NkIGamepad::Shutdown
			void Shutdown() override {
			}

			/// @brief --- Polling (no-op stub) ---
			void Poll() override {
			}

			/// @brief --- État courant ---
			uint32 GetConnectedCount() const override {
				return 0;
			}

			/// @brief Retourne TOUJOURS le snapshot vide (connected=false) : aucun
			/// gamepad n'est détecté tant que OH_Input n'est pas câblé.
			const NkGamepadSnapshot &GetSnapshot(uint32 /*idx*/) const override {
				return mEmptySnapshot;
			}

			/// @brief --- Vibration (no-op) ---
			void Rumble(uint32 /*idx*/, float32 /*motorLow*/, float32 /*motorHigh*/, float32 /*trigLeft*/,
						float32 /*trigRight*/, uint32 /*durationMs*/) override {
			}

			/// @brief --- Diagnostic ---
			const char *GetName() const noexcept override {
				return "HarmonyOS-Stub";
			}

		private:
			// Snapshot vide partagé (Clear() au construction par les valeurs
			// par défaut du POD : connected=false, axes=0, buttons=0).
			NkGamepadSnapshot mEmptySnapshot{};
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_HARMONYOS

#endif // __NKENTSEU_NKWINDOW_NKHARMONYGAMEPAD_H__
