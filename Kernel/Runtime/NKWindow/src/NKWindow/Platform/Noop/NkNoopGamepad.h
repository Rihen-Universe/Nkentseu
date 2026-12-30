/**
 * @file NkNoopGamepad.h
 * @brief fallback no-op gamepad backend
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKNOOPGAMEPAD_H__
#define __NKENTSEU_NKWINDOW_NKNOOPGAMEPAD_H__

#include "NKEvent/NkGamepadSystem.h"

namespace nkentseu {

	/**
	 * @class NkNoopGamepad
	 * @brief Gamepad sans plateforme : n'a aucun périphérique, ses instantanés restent vides.
	 */
	class NkNoopGamepad final : public NkIGamepad {
		public:
			/// @brief Initialise le backend (ouvre les descripteurs, enregistre les callbacks OS, configure XInput…)
			///        (dorsal sans manette).
			/// @copydetails NkIGamepad::Init
			bool Init() override {
				for (auto &snapshot : mSnapshots) {
					snapshot.Clear();
				}
				return true;
			}

			/// @brief Libère toutes les ressources (ferme les descripteurs, supprime les callbacks OS…) (dorsal sans
			///        manette).
			/// @copydetails NkIGamepad::Shutdown
			void Shutdown() override {
				for (auto &snapshot : mSnapshots) {
					snapshot.Clear();
				}
			}

			/// @brief Pompe les événements manette et met à jour les snapshots internes (dorsal sans manette).
			/// @copydetails NkIGamepad::Poll
			void Poll() override {
			}

			/// @brief Nombre de manettes actuellement connectées (dorsal sans manette).
			/// @copydetails NkIGamepad::GetConnectedCount
			uint32 GetConnectedCount() const override {
				return 0;
			}

			/// @brief Snapshot complet de la manette à l'indice idx (dorsal sans manette).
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
				return "NoopGamepad";
			}

		private:
			NkArray<NkGamepadSnapshot, NK_MAX_GAMEPADS> mSnapshots{};
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKNOOPGAMEPAD_H__
