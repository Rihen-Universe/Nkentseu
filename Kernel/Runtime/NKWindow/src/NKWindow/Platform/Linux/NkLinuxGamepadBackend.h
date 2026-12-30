// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKLINUXGAMEPADBACKEND_H__
#define __NKENTSEU_NKWINDOW_NKLINUXGAMEPADBACKEND_H__

// =============================================================================
// NkLinuxGamepadBackend.h : Joystick/Gamepad Linux via evdev
//
// Chemin : /dev/input/js* (interface joystick classique, read-only)
//   - Notifications inotify pour brancher à chaud
//   - Support rumble via /dev/input/event* si disponible (ff_effect)
//
// Compile pour NKENTSEU_WINDOWING_XCB / XLIB / WAYLAND.
// =============================================================================

#include "NKEvent/NkGamepadSystem.h"
#include "NKMath/NkFunctions.h"
#include <cstring>
#include <cstdio>
#include <cmath>
#include <fcntl.h>
#include <unistd.h>
#include <linux/joystick.h>
#include <sys/inotify.h>
#include <dirent.h>
#include <sys/ioctl.h>
#include <linux/input.h> // ff_effect, EVIOCGNAME

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {

	// ---------------------------------------------------------------------------
	// Seuil deadzone par défaut pour les axes (jsDZ)
	// ---------------------------------------------------------------------------

	/// @brief Zone morte par défaut des axes : en dessous, l'axe vaut zéro.
	static constexpr float NK_JS_DEADZONE = 0.08f;

	// ---------------------------------------------------------------------------
	// NkJsDevice : un joystick /dev/input/jsN ouvert
	// ---------------------------------------------------------------------------

	/**
	 * @struct NkJsDevice
	 * @brief Un joystick `/dev/input/jsN` ouvert : ses descripteurs (lecture et force-feedback), son indice logique et
	 * ses chemins.
	 */
	struct NkJsDevice {
			int fd = -1;			 ///< Descripteur du joystick
			int ffFd = -1;			 ///< Descripteur event pour force-feedback
			int ffEffectId = -1;	 ///< ID de l'effet rumble (ou -1)
			uint32 index = 0;		 ///< Indice logique (0 = joueur 1...)
			char path[64] = {};		 ///< Ex: "/dev/input/js0"
			char eventPath[64] = {}; ///< Ex: "/dev/input/event3" (ou vide)
			bool open = false; ///< Vrai si le joystick est ouvert.
	};

	// ---------------------------------------------------------------------------

	/**
	 * @class NkLinuxGamepad
	 * @brief Gamepads Linux : lit les joysticks `/dev/input/jsN` (événements bruts) et les range dans les instantanés
	 * de NkIGamepad, avec la rumble par force-feedback.
	 */
	class NkLinuxGamepad final : public NkIGamepad {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkLinuxGamepad() = default;

			/// @brief Libère le dorsal.
			~NkLinuxGamepad() override {
				Shutdown();
			}

			/// @brief Initialise le backend (ouvre les descripteurs, enregistre les callbacks OS, configure XInput…)
			///        (dorsal Linux).
			/// @copydetails NkIGamepad::Init
			bool Init() override {
				for (auto &snap : mSnapshots)
					snap.Clear();
				for (auto &info : mInfos)
					info = {};
				for (auto &d : mDevices) {
					d.fd = -1;
					d.ffFd = -1;
					d.ffEffectId = -1;
					d.open = false;
				}

				// Surveillance /dev/input pour hot-plug
				mInotifyFd = inotify_init1(IN_NONBLOCK);
				if (mInotifyFd >= 0)
					inotify_add_watch(mInotifyFd, "/dev/input", IN_CREATE | IN_DELETE | IN_ATTRIB);

				ScanDevices();
				return true;
			}

			/// @brief Libère toutes les ressources (ferme les descripteurs, supprime les callbacks OS…) (dorsal Linux).
			/// @copydetails NkIGamepad::Shutdown
			void Shutdown() override {
				for (auto &d : mDevices)
					CloseDevice(d);
				if (mInotifyFd >= 0) {
					close(mInotifyFd);
					mInotifyFd = -1;
				}
			}

			/// @brief Pompe les événements manette et met à jour les snapshots internes (dorsal Linux).
			/// @copydetails NkIGamepad::Poll
			void Poll() override {
				// Hot-plug
				if (mInotifyFd >= 0)
					CheckHotPlug();

				// Lecture des événements bruts
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
					NkJsDevice &dev = mDevices[i];
					if (!dev.open || dev.fd < 0)
						continue;

					struct js_event evt{};
					while (read(dev.fd, &evt, sizeof(evt)) == sizeof(evt)) {
						// Ignore les événements d'initialisation (JS_EVENT_INIT flag)
						uint8 type = evt.type & ~JS_EVENT_INIT;
						if (type == JS_EVENT_BUTTON) {
							if (evt.number < static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Max)) {
								// Mapping générique : bouton js -> NkGamepadButton
								NkGamepadButton btn = JsButtonToNk(evt.number);
								if (btn != NkGamepadButton::NK_GamepadButton_Unknown)
									mSnapshots[i].buttons[static_cast<uint32>(btn)] = (evt.value != 0);
							}
						} else if (type == JS_EVENT_AXIS) {
							// Axe js [-32767,32767] -> [-1,1]
							float v = static_cast<float>(evt.value) / 32767.f;
							if (!math::NkIsFinite(v))
								v = 0.f;
							if (v > 1.f)
								v = 1.f;
							else if (v < -1.f)
								v = -1.f;
							if (math::NkFabs(v) < NK_JS_DEADZONE)
								v = 0.f;
							NkGamepadAxis ax = JsAxisToNk(evt.number);
							if (ax != NkGamepadAxis::NK_GamepadAxis_Max)
								mSnapshots[i].axes[static_cast<uint32>(ax)] = v;
						}
					}
				}
			}

			/// @brief Nombre de manettes actuellement connectées (dorsal Linux).
			/// @copydetails NkIGamepad::GetConnectedCount
			uint32 GetConnectedCount() const override {
				uint32 count = 0;
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i)
					if (mSnapshots[i].connected)
						++count;
				return count;
			}

			/// @brief Snapshot complet de la manette à l'indice idx (dorsal Linux).
			/// @copydetails NkIGamepad::GetSnapshot
			const NkGamepadSnapshot &GetSnapshot(uint32 idx) const override {
				static NkGamepadSnapshot dummy;
				return idx < NK_MAX_GAMEPADS ? mSnapshots[idx] : dummy;
			}

			/// @brief Fait vibrer la manette par le retour de force du noyau ; les moteurs de gâchette sont ignorés.
			/// @copydetails NkIGamepad::Rumble
			void Rumble(uint32 idx, float motorLow, float motorHigh, float /*tl*/, float /*tr*/,
						uint32 durationMs) override {
				if (idx >= NK_MAX_GAMEPADS)
					return;
				NkJsDevice &dev = mDevices[idx];
				if (dev.ffFd < 0)
					return;

				// Arrêt de l'effet précédent
				if (dev.ffEffectId >= 0) {
					ioctl(dev.ffFd, EVIOCRMFF, dev.ffEffectId);
					dev.ffEffectId = -1;
				}

				if (motorLow <= 0.f && motorHigh <= 0.f)
					return;

				struct ff_effect eff{};
				eff.type = FF_RUMBLE;
				eff.id = -1;
				eff.u.rumble.strong_magnitude = static_cast<uint16>(math::NkMin(motorLow, 1.f) * 0xFFFF);
				eff.u.rumble.weak_magnitude = static_cast<uint16>(math::NkMin(motorHigh, 1.f) * 0xFFFF);
				eff.replay.length =
					durationMs > 0 ? static_cast<uint16>(math::NkMin<uint32>(durationMs, 0xFFFF)) : 0xFFFF;
				eff.replay.delay = 0;

				if (ioctl(dev.ffFd, EVIOCSFF, &eff) >= 0) {
					dev.ffEffectId = eff.id;
					struct input_event play{};
					play.type = EV_FF;
					play.code = static_cast<uint16>(dev.ffEffectId);
					play.value = 1;
					write(dev.ffFd, &play, sizeof(play));
				}
			}

			/// @brief Définit la couleur de la LED d'une manette (dorsal Linux).
			/// @copydetails NkIGamepad::SetLEDColor
			void SetLEDColor(uint32 /*idx*/, uint32 /*rgba*/) override {
				// Non supporté
			}

			/// @brief Capteurs de mouvement : jamais disponibles par cette interface.
			/// @copydetails NkIGamepad::HasMotion
			bool HasMotion(uint32 /*idx*/) const noexcept override {
				return false;
			}

			/// @brief Nom du dorsal, pour les journaux.
			/// @return Une chaîne constante.
			const char *GetName() const noexcept override {
				return "evdev";
			}

		private:
			NkArray<NkGamepadSnapshot, NK_MAX_GAMEPADS> mSnapshots{};
			NkArray<NkGamepadInfo, NK_MAX_GAMEPADS> mInfos{};
			NkArray<NkJsDevice, NK_MAX_GAMEPADS> mDevices{};
			int mInotifyFd = -1;

			// -----------------------------------------------------------------------
			// Scan /dev/input/jsN
			// -----------------------------------------------------------------------

			void ScanDevices() {
				DIR *dir = opendir("/dev/input");
				if (!dir)
					return;
				struct dirent *ent;
				while ((ent = readdir(dir)) != nullptr) {
					if (strncmp(ent->d_name, "js", 2) != 0)
						continue;
					char path[64];
					snprintf(path, sizeof(path), "/dev/input/%s", ent->d_name);
					TryOpenDevice(path);
				}
				closedir(dir);
			}

			void TryOpenDevice(const char *path) {
				// Trouver un slot libre
				uint32 slot = NK_MAX_GAMEPADS;
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
					if (!mDevices[i].open) {
						slot = i;
						break;
					}
				}
				if (slot == NK_MAX_GAMEPADS)
					return;

				int fd = open(path, O_RDONLY | O_NONBLOCK);
				if (fd < 0)
					return;

				NkJsDevice &dev = mDevices[slot];
				dev.fd = fd;
				dev.index = slot;
				dev.open = true;
				strncpy(dev.path, path, sizeof(dev.path) - 1);

				// Remplis les infos
				NkGamepadInfo &info = mInfos[slot];
				info.index = slot;
				info.type = NkGamepadType::NK_GamepadType_Generic;

				char name[128] = "Unknown Joystick";
				ioctl(fd, JSIOCGNAME(sizeof(name)), name);
				strncpy(info.name, name, sizeof(info.name) - 1);
				snprintf(info.id, sizeof(info.id), "%s", path);

				uint8 numAxes = 0, numBtns = 0;
				ioctl(fd, JSIOCGAXES, &numAxes);
				ioctl(fd, JSIOCGBUTTONS, &numBtns);
				info.numAxes = numAxes;
				info.numButtons = numBtns;

				// Chercher le event* correspondant (pour rumble)
				TryOpenForceFeedback(slot, path);

				mSnapshots[slot].connected = true;
				mSnapshots[slot].info = info;

				if (mInfos[slot].hasRumble)
					info.hasRumble = true;
			}

			void TryOpenForceFeedback(uint32 slot, const char *jsPath) {
				// Exemple : /dev/input/js0 -> /dev/input/event3
				// On recherche dans /sys/class/input/jsN/device/event*/
				char sysPath[128];
				const char *jsName = strrchr(jsPath, '/');
				if (!jsName)
					return;
				++jsName; // "js0"

				snprintf(sysPath, sizeof(sysPath), "/sys/class/input/%s/device", jsName);
				DIR *dir = opendir(sysPath);
				if (!dir)
					return;
				struct dirent *ent;
				while ((ent = readdir(dir)) != nullptr) {
					if (strncmp(ent->d_name, "event", 5) != 0)
						continue;
					char evPath[64];
					snprintf(evPath, sizeof(evPath), "/dev/input/%s", ent->d_name);
					int fd = open(evPath, O_RDWR | O_NONBLOCK);
					if (fd < 0)
						continue;

					// Vérifier FF_RUMBLE supporté
					unsigned char ffBits[FF_CNT / 8 + 1] = {};
					if (ioctl(fd, EVIOCGBIT(EV_FF, sizeof(ffBits)), ffBits) >= 0) {
						bool hasRumble = (ffBits[FF_RUMBLE / 8] >> (FF_RUMBLE % 8)) & 1;
						if (hasRumble) {
							mDevices[slot].ffFd = fd;
							strncpy(mDevices[slot].eventPath, evPath, sizeof(mDevices[slot].eventPath) - 1);
							mInfos[slot].hasRumble = true;
							break;
						}
					}
					close(fd);
				}
				closedir(dir);
			}

			void CloseDevice(NkJsDevice &dev) {
				if (!dev.open)
					return;
				if (dev.ffFd >= 0) {
					if (dev.ffEffectId >= 0)
						ioctl(dev.ffFd, EVIOCRMFF, dev.ffEffectId);
					close(dev.ffFd);
					dev.ffFd = -1;
				}
				if (dev.fd >= 0) {
					close(dev.fd);
					dev.fd = -1;
				}
				uint32 i = dev.index;
				dev = {};
				mSnapshots[i] = {};
				mInfos[i] = {};
			}

			// -----------------------------------------------------------------------
			// Hot-plug (inotify)
			// -----------------------------------------------------------------------

			void CheckHotPlug() {
				char buf[sizeof(struct inotify_event) + NAME_MAX + 1];
				ssize_t n;
				while ((n = read(mInotifyFd, buf, sizeof(buf))) > 0) {
					struct inotify_event *ev = reinterpret_cast<struct inotify_event *>(buf);
					if (ev->len > 0 && strncmp(ev->name, "js", 2) == 0) {
						char path[64];
						snprintf(path, sizeof(path), "/dev/input/%s", ev->name);
						if (ev->mask & (IN_CREATE | IN_ATTRIB))
							TryOpenDevice(path);
						else if (ev->mask & IN_DELETE) {
							for (auto &d : mDevices)
								if (d.open && strcmp(d.path, path) == 0)
									CloseDevice(d);
						}
					}
				}
			}

			// -----------------------------------------------------------------------
			// Mapping générique js -> NkGamepadButton
			// -----------------------------------------------------------------------

			static NkGamepadButton JsButtonToNk(uint8 n) {
				using B = NkGamepadButton;
				// Standard linux mapping (Xbox-like)
				switch (n) {
					case 0:
						return B::NK_GamepadButton_South;
					case 1:
						return B::NK_GamepadButton_East;
					case 2:
						return B::NK_GamepadButton_West;
					case 3:
						return B::NK_GamepadButton_North;
					case 4:
						return B::NK_GamepadButton_LB;
					case 5:
						return B::NK_GamepadButton_RB;
					case 6:
						return B::NK_GamepadButton_Back;
					case 7:
						return B::NK_GamepadButton_Start;
					case 8:
						return B::NK_GamepadButton_Guide;
					case 9:
						return B::NK_GamepadButton_Left_Stick;
					case 10:
						return B::NK_GamepadButton_Right_Stick;
					case 11:
						return B::NK_GamepadButton_DPad_Up;
					case 12:
						return B::NK_GamepadButton_DPad_Down;
					case 13:
						return B::NK_GamepadButton_DPad_Left;
					case 14:
						return B::NK_GamepadButton_DPad_Right;
					default:
						return B::NK_GamepadButton_Unknown;
				}
			}

			static NkGamepadAxis JsAxisToNk(uint8 n) {
				using A = NkGamepadAxis;
				switch (n) {
					case 0:
						return A::NK_GamepadAxis_LX;
					case 1:
						return A::NK_GamepadAxis_LY;
					case 2:
						return A::NK_GamepadAxis_LT;
					case 3:
						return A::NK_GamepadAxis_RX;
					case 4:
						return A::NK_GamepadAxis_RY;
					case 5:
						return A::NK_GamepadAxis_RT;
					case 6:
						return A::NK_GamepadAxis_DPad_X;
					case 7:
						return A::NK_GamepadAxis_DPad_Y;
					default:
						return A::NK_GamepadAxis_Max; // invalide
				}
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKLINUXGAMEPADBACKEND_H__
