/**
 * @file NkAndroidGamepad.h
 * @brief Gamepads Android, lus par les événements AInputEvent.
 * @details Android gamepad backend via AInputEvent
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKANDROIDGAMEPAD_H__
#define __NKENTSEU_NKWINDOW_NKANDROIDGAMEPAD_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_ANDROID)

#include "NKEvent/NkGamepadSystem.h"

#include <cstdio>
#include <cstring>
#include <cstdint>

#ifdef __ANDROID__
#include <android/input.h>
#include <android/keycodes.h>
#endif

namespace nkentseu {

	/// @brief Dorsal de manette de cette plateforme.
	class NkAndroidGamepad final : public NkIGamepad {
		public:
			/// @brief Initialise le backend (ouvre les descripteurs, enregistre les callbacks OS, configure XInput…)
			///        (dorsal Android).
			/// @copydetails NkIGamepad::Init
			bool Init() override {
				for (auto &snapshot : mSnapshots) {
					snapshot.Clear();
				}
				for (auto &info : mInfos) {
					info = {};
				}
				mDeviceIds.fill(-1);
				return true;
			}

			/// @brief Libère toutes les ressources (ferme les descripteurs, supprime les callbacks OS…) (dorsal
			///        Android).
			/// @copydetails NkIGamepad::Shutdown
			void Shutdown() override {
				for (auto &snapshot : mSnapshots) {
					snapshot.Clear();
				}
				for (auto &info : mInfos) {
					info = {};
				}
				mDeviceIds.fill(-1);
			}

			/// @brief Pompe les événements manette et met à jour les snapshots internes (dorsal Android).
			/// @copydetails NkIGamepad::Poll
			void Poll() override {
			}

			/// @brief Nombre de manettes actuellement connectées (dorsal Android).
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

			/// @brief Snapshot complet de la manette à l'indice idx (dorsal Android).
			/// @copydetails NkIGamepad::GetSnapshot
			const NkGamepadSnapshot &GetSnapshot(uint32 idx) const override {
				static NkGamepadSnapshot dummy{};
				return idx < NK_MAX_GAMEPADS ? mSnapshots[idx] : dummy;
			}

			/// @brief Vibration : sans effet sur cette plateforme.
			/// @copydetails NkIGamepad::Rumble
			void Rumble(uint32, float32, float32, float32, float32, uint32) override {
				// Le NDK Android n'offre pas d'interface native stable pour la vibration des manettes.
			}

			/// @brief Nom du dorsal, pour les journaux.
			/// @return Une chaîne constante.
			const char *GetName() const noexcept override {
				return "AInputEvent";
			}

			void OnInputEvent(void *rawEvent) {
#ifdef __ANDROID__
				AInputEvent *ev = static_cast<AInputEvent *>(rawEvent);
				if (!ev) {
					return;
				}

				const int32_t source = AInputEvent_getSource(ev);
				if ((source & AINPUT_SOURCE_GAMEPAD) == 0 && (source & AINPUT_SOURCE_JOYSTICK) == 0) {
					return;
				}

				const uint32 slot = FindOrCreateSlot(AInputEvent_getDeviceId(ev));
				if (slot >= NK_MAX_GAMEPADS) {
					return;
				}

				NkGamepadSnapshot &snapshot = mSnapshots[slot];
				NkGamepadInfo &info = mInfos[slot];

				snapshot.connected = true;
				info.index = slot;
				info.type = NkGamepadType::NK_GamepadType_Mobile;
				info.numButtons = static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Max);
				info.numAxes = static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_Max);
				::snprintf(info.id, sizeof(info.id), "android-device-%d", AInputEvent_getDeviceId(ev));
				::snprintf(info.name, sizeof(info.name), "Android Gamepad %u", slot);
				snapshot.info = info;

				if (AInputEvent_getType(ev) == AINPUT_EVENT_TYPE_MOTION) {
					snapshot.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LX)] =
						AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_X, 0);
					snapshot.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LY)] =
						AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_Y, 0);
					snapshot.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_RX)] =
						AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_Z, 0);
					snapshot.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_RY)] =
						AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_RZ, 0);
					snapshot.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LT)] =
						AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_LTRIGGER, 0);
					snapshot.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_RT)] =
						AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_RTRIGGER, 0);

					const float hatX = AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_HAT_X, 0);
					const float hatY = AMotionEvent_getAxisValue(ev, AMOTION_EVENT_AXIS_HAT_Y, 0);
					snapshot.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_DPad_X)] = hatX;
					snapshot.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_DPad_Y)] = hatY;

					snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Left)] = hatX < -0.5f;
					snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Right)] = hatX > 0.5f;
					snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Up)] = hatY < -0.5f;
					snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Down)] = hatY > 0.5f;
					return;
				}

				if (AInputEvent_getType(ev) == AINPUT_EVENT_TYPE_KEY) {
					const bool pressed = AKeyEvent_getAction(ev) == AKEY_EVENT_ACTION_DOWN;
					switch (AKeyEvent_getKeyCode(ev)) {
						case AKEYCODE_BUTTON_A:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_South)] = pressed;
							break;
						case AKEYCODE_BUTTON_B:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_East)] = pressed;
							break;
						case AKEYCODE_BUTTON_X:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_West)] = pressed;
							break;
						case AKEYCODE_BUTTON_Y:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_North)] = pressed;
							break;
						case AKEYCODE_BUTTON_L1:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_LB)] = pressed;
							break;
						case AKEYCODE_BUTTON_R1:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_RB)] = pressed;
							break;
						case AKEYCODE_BUTTON_L2:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_LT_Digital)] =
								pressed;
							break;
						case AKEYCODE_BUTTON_R2:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_RT_Digital)] =
								pressed;
							break;
						case AKEYCODE_BUTTON_THUMBL:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Left_Stick)] =
								pressed;
							break;
						case AKEYCODE_BUTTON_THUMBR:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Right_Stick)] =
								pressed;
							break;
						case AKEYCODE_BUTTON_START:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Start)] = pressed;
							break;
						case AKEYCODE_BUTTON_SELECT:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Back)] = pressed;
							break;
						case AKEYCODE_BUTTON_MODE:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Guide)] = pressed;
							break;
						case AKEYCODE_DPAD_UP:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Up)] = pressed;
							break;
						case AKEYCODE_DPAD_DOWN:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Down)] =
								pressed;
							break;
						case AKEYCODE_DPAD_LEFT:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Left)] =
								pressed;
							break;
						case AKEYCODE_DPAD_RIGHT:
							snapshot.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Right)] =
								pressed;
							break;
						default:
							break;
					}
				}
#else
				(void)rawEvent;
#endif
			}

		private:
			uint32 FindOrCreateSlot(int32_t deviceId) {
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
					if (mDeviceIds[i] == deviceId) {
						return i;
					}
				}
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
					if (mDeviceIds[i] == -1) {
						mDeviceIds[i] = deviceId;
						return i;
					}
				}
				return NK_MAX_GAMEPADS;
			}

			NkArray<NkGamepadSnapshot, NK_MAX_GAMEPADS> mSnapshots{};
			NkArray<NkGamepadInfo, NK_MAX_GAMEPADS> mInfos{};
			NkArray<int32_t, NK_MAX_GAMEPADS> mDeviceIds{};
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_ANDROID

#endif // __NKENTSEU_NKWINDOW_NKANDROIDGAMEPAD_H__
