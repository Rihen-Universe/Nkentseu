/**
 * @file NkWin32Gamepad.h
 * @brief Gamepads Win32 : XInput et DirectInput ensemble.
 * @details Backend gamepad Win32 : double backend XInput + DirectInput.
 *
 *          Stratégie :
 *            1. XInput : manettes Xbox (360 / One / Series). O(1), simple, limité à 4.
 *            2. DirectInput : tout le reste (joysticks, volants, HOTAS, manettes HID
 *               génériques). Utilisé uniquement pour les périphériques NON-XInput.
 *
 *          Détection XInput vs DirectInput :
 *            On énumère les périphériques DirectInput. Pour chacun, on vérifie si son
 *            VID/PID correspond à un contrôleur XInput connu (via le registre ou la
 *            liste statique). Si oui, on le saute côté DirectInput : XInput s'en charge.
 *
 *          Slots :
 *            [0..3]  → XInput (DWORD 0..3)
 *            [4..NK_MAX_GAMEPADS-1] → DirectInput (ordre d'énumération)
 *
 *          Dépendances :
 *            xinput.lib, dinput8.lib, dxguid.lib (via #pragma comment)
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWIN32GAMEPAD_H__
#define __NKENTSEU_NKWINDOW_NKWIN32GAMEPAD_H__

#include "NKPlatform/NkPlatformDetect.h"
#include "NKCore/Text/NkSnprintf.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif

#include <windows.h>
#include <xinput.h>
#include <dinput.h>
#include <wbemidl.h> // pour la détection XInput via WMI (optionnel, voir IsXInputDevice)
#include <oleauto.h>

// NOTE : xinput.lib n'est PAS link statiquement.
// On charge la DLL XInput dynamiquement via LoadLibrary (cf. nk_xinput_dyn
// plus bas) avec fallback XInput1_4 -> XInput1_3 -> XInput9_1_0. XInput1_4
// est systeme depuis Windows 8, XInput9_1_0 depuis Vista. Ceci evite que
// l'executable crashe au demarrage avec "XInput1_3.dll missing" sur Windows
// 10/11 vanilla (XInput1_3 vient du DirectX SDK June 2010 redistribuable).
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")

#include "NKEvent/NkGamepadEvent.h"
#include "NKEvent/NkGamepadSystem.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Associative/NkUnorderedMap.h"
#include "NKContainers/CacheFriendly/NkArray.h"
#include "NKMath/NkFunctions.h"

#include <array>
#include <vector>
#include <cstring>
#include <cmath>
#include <string>

namespace nkentseu {

	// =========================================================================
	// Constantes
	// =========================================================================

	/// @brief Nombre de slots XInput (fixé par l'API)
	static constexpr uint32 NK_XINPUT_MAX = 4u;
	/// @brief Slots DirectInput = total - XInput
	static constexpr uint32 NK_DI_MAX = NK_MAX_GAMEPADS - NK_XINPUT_MAX;
	/// @brief Deadzone XInput normalisée (SHORT → float32)
	static constexpr SHORT NK_XI_DEADZONE_L = XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
	/// @brief Zone morte du stick droit, en unités brutes de l'API.
	static constexpr SHORT NK_XI_DEADZONE_R = XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE;
	/// @brief Seuil des gâchettes, en unités brutes de l'API.
	static constexpr BYTE NK_XI_TRIGGER_DZ = XINPUT_GAMEPAD_TRIGGER_THRESHOLD;

	// =========================================================================
	// XInput dynamique : LoadLibrary fallback 1.4 -> 1.3 -> 9.1.0
	//
	// Evite la dependance dure a XInput1_3.dll (DirectX SDK June 2010, absent
	// de Windows 10/11 vanilla). XInput1_4.dll est systeme depuis Windows 8,
	// XInput9_1_0.dll depuis Vista. La premiere DLL chargee fournit toutes les
	// fonctions sauf XInputGetBatteryInformation (indisponible sur 9_1_0, le
	// wrapper retourne alors ERROR_NOT_SUPPORTED).
	//
	// Pattern repris d'UE5 / SDL / GLFW. Aucun symbole XInput n'est resolu au
	// link time -> ne pas lier xinput.lib / -lxinput dans les jengas
	// d'application.
	// =========================================================================

	namespace nk_xinput_dyn {

		/**
		 * @typedef FnGetState
		 * @brief Type de `XInputGetState` (état d'une manette), chargé dynamiquement.
		 */
		typedef DWORD(WINAPI *FnGetState)(DWORD, XINPUT_STATE *);
		/**
		 * @typedef FnSetState
		 * @brief Type de `XInputSetState` (vibration d'une manette), chargé dynamiquement.
		 */
		typedef DWORD(WINAPI *FnSetState)(DWORD, XINPUT_VIBRATION *);
		/**
		 * @typedef FnGetCaps
		 * @brief Type de `XInputGetCapabilities` (capacités d'une manette), chargé dynamiquement.
		 */
		typedef DWORD(WINAPI *FnGetCaps)(DWORD, DWORD, XINPUT_CAPABILITIES *);
		/**
		 * @typedef FnGetBat
		 * @brief Type de `XInputGetBatteryInformation` (batterie d'une manette), chargé dynamiquement.
		 */
		typedef DWORD(WINAPI *FnGetBat)(DWORD, BYTE, XINPUT_BATTERY_INFORMATION *);

		/**
		 * @fn Module
		 * @brief La DLL XInput chargée (statique) ; nulle tant qu'aucune n'a été trouvée.
		 * @return Une référence vers le module.
		 */
		inline HMODULE &Module() {
			static HMODULE m = nullptr;
			return m;
		}

		/**
		 * @fn PGet
		 * @brief Le pointeur vers `XInputGetState` (statique, nul si absent).
		 * @return Une référence vers le pointeur.
		 */
		inline FnGetState &PGet() {
			static FnGetState p = nullptr;
			return p;
		}

		/**
		 * @fn PSet
		 * @brief Le pointeur vers `XInputSetState` (statique, nul si absent).
		 * @return Une référence vers le pointeur.
		 */
		inline FnSetState &PSet() {
			static FnSetState p = nullptr;
			return p;
		}

		/**
		 * @fn PCaps
		 * @brief Le pointeur vers `XInputGetCapabilities` (statique, nul si absent).
		 * @return Une référence vers le pointeur.
		 */
		inline FnGetCaps &PCaps() {
			static FnGetCaps p = nullptr;
			return p;
		}

		/**
		 * @fn PBattery
		 * @brief Le pointeur vers `XInputGetBatteryInformation` (statique, nul si absent, par exemple avec
		 * XInput9_1_0).
		 * @return Une référence vers le pointeur.
		 */
		inline FnGetBat &PBattery() {
			static FnGetBat p = nullptr;
			return p;
		}

		/**
		 * @fn EnsureLoaded
		 * @brief Charge XInput une seule fois : essaie XInput1_4, XInput1_3 puis XInput9_1_0 et retient la première DLL
		 * trouvée.
		 */
		inline void EnsureLoaded() noexcept {
			static bool sTried = false;
			if (sTried)
				return;
			sTried = true;

			static const wchar_t *kDlls[] = {
				L"XInput1_4.dll",	// Windows 8+ (systeme)
				L"XInput1_3.dll",	// DirectX SDK June 2010 redistribuable
				L"XInput9_1_0.dll", // Windows Vista+ (systeme)
			};
			for (const wchar_t *dllName : kDlls) {
				HMODULE h = ::LoadLibraryW(dllName);
				if (!h)
					continue;
				Module() = h;
				PGet() = reinterpret_cast<FnGetState>(::GetProcAddress(h, "XInputGetState"));
				PSet() = reinterpret_cast<FnSetState>(::GetProcAddress(h, "XInputSetState"));
				PCaps() = reinterpret_cast<FnGetCaps>(::GetProcAddress(h, "XInputGetCapabilities"));
				PBattery() = reinterpret_cast<FnGetBat>(::GetProcAddress(h, "XInputGetBatteryInformation"));
				break;
			}
			// Si aucune DLL trouvee, les pointeurs restent nullptr -> les
			// wrappers retournent ERROR_DEVICE_NOT_CONNECTED -> aucun pad XInput
			// detecte. L'application continue normalement (DirectInput reste OK).
		}

		/**
		 * @fn GetState
		 * @brief Lit l'état d'une manette XInput ; ERROR_DEVICE_NOT_CONNECTED si XInput est absent.
		 * @param userIndex L'indice de la manette.
		 * @param state Reçoit l'état de la manette.
		 * @return Le code retour de XInput, ou ERROR_DEVICE_NOT_CONNECTED.
		 */
		inline DWORD GetState(DWORD userIndex, XINPUT_STATE *state) noexcept {
			EnsureLoaded();
			return PGet() ? PGet()(userIndex, state) : ERROR_DEVICE_NOT_CONNECTED;
		}

		/**
		 * @fn SetState
		 * @brief Règle la vibration d'une manette XInput ; ERROR_DEVICE_NOT_CONNECTED si XInput est absent.
		 * @param userIndex L'indice de la manette.
		 * @param vibration Les vitesses des moteurs à appliquer.
		 * @return Le code retour de XInput, ou ERROR_DEVICE_NOT_CONNECTED.
		 */
		inline DWORD SetState(DWORD userIndex, XINPUT_VIBRATION *vibration) noexcept {
			EnsureLoaded();
			return PSet() ? PSet()(userIndex, vibration) : ERROR_DEVICE_NOT_CONNECTED;
		}

		/**
		 * @fn GetCaps
		 * @brief Lit les capacités d'une manette XInput ; ERROR_DEVICE_NOT_CONNECTED si XInput est absent.
		 * @param userIndex L'indice de la manette.
		 * @param flags Les drapeaux de XInputGetCapabilities.
		 * @param caps Reçoit les capacités.
		 * @return Le code retour de XInput, ou ERROR_DEVICE_NOT_CONNECTED.
		 */
		inline DWORD GetCaps(DWORD userIndex, DWORD flags, XINPUT_CAPABILITIES *caps) noexcept {
			EnsureLoaded();
			return PCaps() ? PCaps()(userIndex, flags, caps) : ERROR_DEVICE_NOT_CONNECTED;
		}

		/**
		 * @fn GetBattery
		 * @brief Lit la batterie d'une manette XInput ; ERROR_NOT_SUPPORTED si la fonction est absente (XInput9_1_0).
		 * @param userIndex L'indice de la manette.
		 * @param devType Le type de périphérique (BATTERY_DEVTYPE_*).
		 * @param info Reçoit l'état de la batterie.
		 * @return Le code retour de XInput, ou ERROR_NOT_SUPPORTED.
		 */
		inline DWORD GetBattery(DWORD userIndex, BYTE devType, XINPUT_BATTERY_INFORMATION *info) noexcept {
			EnsureLoaded();
			// XInput9_1_0 n'expose pas XInputGetBatteryInformation. Le caller
			// doit gerer ERROR_NOT_SUPPORTED comme "info indisponible".
			return PBattery() ? PBattery()(userIndex, devType, info) : ERROR_NOT_SUPPORTED;
		}

	} // namespace nk_xinput_dyn

	// =========================================================================
	// Helpers XInput
	// =========================================================================

	/**
	 * @fn NkXINormAxis
	 * @brief Normalise un axe XInput dans [-1, 1] (divise par 32767 si positif, par 32768 sinon).
	 * @param raw La valeur brute de l'axe.
	 * @return La valeur normalisée.
	 */
	static inline float32 NkXINormAxis(SHORT raw) noexcept {
		return raw >= 0 ? static_cast<float32>(raw) / 32767.f : static_cast<float32>(raw) / 32768.f;
	}

	/**
	 * @fn NkXIDeadzone
	 * @brief Normalise un axe XInput en rendant 0 dans la zone morte.
	 * @param raw La valeur brute de l'axe.
	 * @param dz Le rayon de la zone morte, dans l'unité brute.
	 * @return 0 si la valeur absolue de `raw` est sous `dz`, sinon la valeur normalisée.
	 */
	static inline float32 NkXIDeadzone(SHORT raw, SHORT dz) noexcept {
		return (math::NkAbs(raw) < dz) ? 0.f : NkXINormAxis(raw);
	}

	/**
	 * @fn NkXITrigger
	 * @brief Normalise une gâchette XInput dans [0, 1] au-dessus de sa zone morte.
	 * @param raw La valeur brute de la gâchette (0 à 255).
	 * @param dz Le seuil de la zone morte.
	 * @return 0 si `raw` est sous `dz`, sinon `(raw - dz) / (255 - dz)`.
	 */
	static inline float32 NkXITrigger(BYTE raw, BYTE dz) noexcept {
		return (raw < dz) ? 0.f : static_cast<float32>(raw - dz) / (255.f - dz);
	}

	// =========================================================================
	// Détection XInput via VID/PID
	//
	// Certains contrôleurs Xbox apparaissent aussi dans l'énumération DirectInput.
	// On les exclut côté DirectInput pour éviter les doublons.
	// Méthode : comparer le GUID de produit DInput avec la liste des VID Xbox
	// connus. Le GUID produit DirectInput encode VID dans les octets [0..1] et
	// PID dans les octets [2..3] (little-endian).
	// =========================================================================

	/**
	 * @fn NkWin32IsXInputVID
	 * @brief Dit si un identifiant de constructeur (VID) est dans la liste des fabricants de manettes XInput
	 * (Microsoft, Mad Catz, PDP, Razer, PowerA, Harmonix).
	 * @param vid L'identifiant de constructeur USB.
	 * @return Vrai si le VID est connu comme XInput, faux sinon.
	 */
	static bool NkWin32IsXInputVID(WORD vid) noexcept {
		// VIDs connus pour les contrôleurs Xbox / XInput
		static const WORD kXInputVIDs[] = {
			0x045E, // Microsoft
			0x0738, // Mad Catz (XInput)
			0x0E6F, // PDP (XInput)
			0x1532, // Razer (XInput)
			0x24C6, // PowerA (XInput)
			0x1BAD, // Harmonix (XInput)
		};
		for (WORD v : kXInputVIDs)
			if (vid == v)
				return true;
		return false;
	}

	/**
	 * @fn NkWin32IsXInputGUID
	 * @brief Retourne true si le GUID produit DirectInput correspond à un device XInput
	 * @param productGuid Le GUID produit donné par DirectInput (son VID est dans les 16 bits hauts de Data1).
	 * @return Vrai si le constructeur est connu comme XInput, faux sinon.
	 */
	static bool NkWin32IsXInputGUID(const GUID &productGuid) noexcept {
		// GUID produit DInput : {VVVVPPPP-...}
		// Les 2 premiers octets du Data1 = PID, les 2 suivants = VID (little-endian)
		WORD vid = static_cast<WORD>((productGuid.Data1 >> 16) & 0x0000FFFF);
		return NkWin32IsXInputVID(vid);
	}

	// =========================================================================
	// NkDIDeviceState : état brut d'un périphérique DirectInput
	// =========================================================================

	/**
	 * @struct NkDIDeviceContext
	 * @brief Contexte d'un périphérique DirectInput : son objet, ses GUID, son nom, ses nombres de boutons et d'axes,
	 * et son état courant et précédent.
	 */
	struct NkDIDeviceContext {
			IDirectInputDevice8W *device = nullptr; ///< Périphérique DirectInput ; nullptr si le logement est libre.
			GUID guidInstance{}; ///< Identifiant de l'instance du périphérique.
			GUID guidProduct{}; ///< Identifiant du produit.
			char name[128] = {}; ///< Nom du périphérique.
			uint32 numButtons = 0; ///< Nombre de boutons.
			uint32 numAxes = 0; ///< Nombre d'axes.
			bool acquired = false; ///< Vrai si le périphérique est acquis.

			/// @brief État brut DIJOYSTATE2
			DIJOYSTATE2 state{};
			DIJOYSTATE2 prevState{}; ///< État brut de la lecture précédente.
	};

	// =========================================================================
	// Callback DirectInput : collecte les axes disponibles
	// =========================================================================

	/**
	 * @struct NkDIAxisCollector
	 * @brief Données de l'énumération des axes : le périphérique et le nombre d'axes trouvés.
	 */
	struct NkDIAxisCollector {
			IDirectInputDevice8W *device; ///< Périphérique dont on énumère les axes.
			uint32 axisCount = 0; ///< Nombre d'axes trouvés.
	};

	/**
	 * @fn NkDIEnumAxesCallback
	 * @brief Rappel d'énumération DirectInput : règle la plage de chaque axe à [-32768, 32767] et les compte.
	 * @param doi L'objet énuméré.
	 * @param pvRef Un NkDIAxisCollector.
	 * @return DIENUM_CONTINUE, pour passer à l'objet suivant.
	 */
	static BOOL CALLBACK NkDIEnumAxesCallback(const DIDEVICEOBJECTINSTANCEW *doi, LPVOID pvRef) noexcept {
		auto *col = static_cast<NkDIAxisCollector *>(pvRef);
		if (doi->dwType & DIDFT_AXIS) {
			DIPROPRANGE range{};
			range.diph.dwSize = sizeof(DIPROPRANGE);
			range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
			range.diph.dwHow = DIPH_BYID;
			range.diph.dwObj = doi->dwType;
			range.lMin = -32768;
			range.lMax = 32767;
			col->device->SetProperty(DIPROP_RANGE, &range.diph);
			++col->axisCount;
		}
		return DIENUM_CONTINUE;
	}

	// =========================================================================
	// Callback DirectInput : énumération des périphériques joystick
	// =========================================================================

	/**
	 * @struct NkDIEnumCtx
	 * @brief Données de l'énumération des périphériques : l'interface DirectInput, le tableau de sortie et le nombre
	 * maximal de périphériques.
	 */
	struct NkDIEnumCtx {
			IDirectInput8W *di8 = nullptr; ///< Interface DirectInput.
			NkVector<NkDIDeviceContext> *out = nullptr; ///< Tableau qui reçoit les périphériques trouvés.
			uint32 maxOut = NK_DI_MAX; ///< Nombre maximal de périphériques à garder.
	};

	/**
	 * @fn NkDIEnumDevicesCallback
	 * @brief Rappel d'énumération DirectInput : crée et ajoute chaque périphérique non XInput au tableau, jusqu'au
	 * maximum.
	 * @param ddi Le périphérique énuméré.
	 * @param pvRef Un NkDIEnumCtx.
	 * @return DIENUM_STOP si le contexte est invalide ou le maximum atteint, DIENUM_CONTINUE sinon.
	 */
	static BOOL CALLBACK NkDIEnumDevicesCallback(const DIDEVICEINSTANCEW *ddi, LPVOID pvRef) noexcept {
		auto *ctx = static_cast<NkDIEnumCtx *>(pvRef);
		if (!ctx || !ctx->out)
			return DIENUM_STOP;
		if (ctx->out->size() >= ctx->maxOut)
			return DIENUM_STOP;

		// Exclure les périphériques XInput (ils sont gérés par le slot XInput)
		if (NkWin32IsXInputGUID(ddi->guidProduct))
			return DIENUM_CONTINUE;

		NkDIDeviceContext dc{};
		dc.guidInstance = ddi->guidInstance;
		dc.guidProduct = ddi->guidProduct;
		WideCharToMultiByte(CP_UTF8, 0, ddi->tszProductName, -1, dc.name, static_cast<int>(sizeof(dc.name)), nullptr,
							nullptr);

		IDirectInputDevice8W *dev = nullptr;
		HRESULT hr = ctx->di8->CreateDevice(ddi->guidInstance, &dev, nullptr);
		if (FAILED(hr) || !dev)
			return DIENUM_CONTINUE;

		// Format de données
		hr = dev->SetDataFormat(&c_dfDIJoystick2);
		if (FAILED(hr)) {
			dev->Release();
			return DIENUM_CONTINUE;
		}

		// Mode coopératif non-exclusif (partage avec d'autres apps)
		hr = dev->SetCooperativeLevel(GetForegroundWindow(), DISCL_NONEXCLUSIVE | DISCL_BACKGROUND);
		if (FAILED(hr)) {
			dev->Release();
			return DIENUM_CONTINUE;
		}

		// Configurer les plages d'axes
		NkDIAxisCollector col{dev, 0};
		dev->EnumObjects(NkDIEnumAxesCallback, &col, DIDFT_AXIS);
		dc.numAxes = col.axisCount;

		// Compter les boutons
		DIDEVCAPS caps{};
		caps.dwSize = sizeof(DIDEVCAPS);
		if (SUCCEEDED(dev->GetCapabilities(&caps)))
			dc.numButtons = caps.dwButtons;

		dev->Acquire();
		dc.device = dev;
		dc.acquired = true;

		ctx->out->PushBack(dc);
		return DIENUM_CONTINUE;
	}

	// =========================================================================
	// Mapping DirectInput → NkGamepadSnapshot
	//
	// DIJOYSTATE2 axes :
	//   lX/lY        → stick gauche ([-32768..32767])
	//   lZ           → gâchette gauche (certains périphériques)
	//   lRx/lRy      → stick droit
	//   lRz          → gâchette droite (certains périphériques)
	//   rglSlider[0] → alternative pour LT
	//   rglSlider[1] → alternative pour RT
	//   rgdwPOV[0]   → D-pad (en centièmes de degrés, 0xFFFFFFFF = centré)
	// =========================================================================

	/**
	 * @fn NkDINormAxis
	 * @brief Normalise un axe DirectInput dans [-1, 1] (divise par 32767 si positif, par 32768 sinon).
	 * @param raw La valeur brute de l'axe, dans [-32768, 32767].
	 * @return La valeur normalisée.
	 */
	static float32 NkDINormAxis(LONG raw) noexcept {
		// DInput axe dans [-32768, 32767]
		return raw >= 0 ? static_cast<float32>(raw) / 32767.f : static_cast<float32>(raw) / 32768.f;
	}

	/**
	 * @fn NkDIFillSnapshot
	 * @brief Remplit un instantané de gamepad depuis l'état DirectInput d'un périphérique (boutons, axes et croix).
	 * @param dc Le contexte du périphérique, dont `state` est lu.
	 * @param slotIndex L'indice du slot, écrit dans `s.info.index`.
	 * @param s L'instantané à remplir ; son `info` est conservé.
	 */
	static void NkDIFillSnapshot(const NkDIDeviceContext &dc, uint32 slotIndex, NkGamepadSnapshot &s) noexcept {
		const DIJOYSTATE2 &st = dc.state;
		const uint32 logicalBtnCount = static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Max);
		const uint32 logicalAxisCount = static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_Max);
		const uint32 rawBtnBase = logicalBtnCount;
		const uint32 rawAxisBase = logicalAxisCount;

		NkGamepadInfo info = s.info;
		s.Clear();
		s.info = info;
		s.connected = true;
		s.info.index = slotIndex;
		s.info.type = NkGamepadType::NK_GamepadType_Generic;
		s.info.numButtons = dc.numButtons;
		s.info.numAxes = dc.numAxes;

		// Sticks (X/Y = gauche).
		const float32 lx = NkDINormAxis(st.lX);
		const float32 ly = NkDINormAxis(st.lY);
		float32 rx = NkDINormAxis(st.lRx);
		float32 ry = NkDINormAxis(st.lRy);

		// Certains pads HID exposent le stick droit sur Z/Rz.
		const float32 z = NkDINormAxis(st.lZ);
		const float32 rz = NkDINormAxis(st.lRz);
		if ((math::NkFabs(rx) < 0.01f && math::NkFabs(ry) < 0.01f) &&
			(math::NkFabs(z) > 0.05f || math::NkFabs(rz) > 0.05f)) {
			rx = z;
			ry = rz;
		}

		s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LX)] = lx;
		s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LY)] = ly;
		s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_RX)] = rx;
		s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_RY)] = ry;

		// Gâchettes : privilégier lZ/lRz, fallback sliders si pas d'activité.
		float32 lt = z;
		float32 rt = rz;
		if ((math::NkFabs(lt) < 0.01f && math::NkFabs(rt) < 0.01f) && (st.rglSlider[0] != 0 || st.rglSlider[1] != 0)) {
			lt = NkDINormAxis(st.rglSlider[0]);
			rt = NkDINormAxis(st.rglSlider[1]);
		}
		// Axe centré [-1,+1] -> trigger [0,+1]
		if (lt < 0.f)
			lt = (lt + 1.f) * 0.5f;
		if (rt < 0.f)
			rt = (rt + 1.f) * 0.5f;
		s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_LT)] = math::NkClamp(lt, 0.f, 1.f);
		s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_RT)] = math::NkClamp(rt, 0.f, 1.f);

		// Canal brut: exposer les boutons physiques DI en indices étendus.
		const uint32 physicalButtonCount =
			math::NkMin<uint32>(dc.numButtons, static_cast<uint32>(sizeof(st.rgbButtons) / sizeof(st.rgbButtons[0])));
		for (uint32 b = 0; b < physicalButtonCount; ++b) {
			const bool down = (st.rgbButtons[b] & 0x80) != 0;
			const uint32 rawIndex = rawBtnBase + b;
			if (rawIndex < NkGamepadSystem::BUTTON_COUNT) {
				s.buttons[rawIndex] = down;
			}
		}

		// Compatibilité: mapping générique DI [0..] -> layout NK depuis SOUTH.
		const uint32 firstBtn = static_cast<uint32>(NkGamepadButton::NK_GamepadButton_South);
		const uint32 mapCount = (logicalBtnCount > firstBtn) ? (logicalBtnCount - firstBtn) : 0u;
		uint32 btnMax = math::NkMin<uint32>(dc.numButtons, mapCount);
		for (uint32 b = 0; b < btnMax; ++b)
			s.buttons[firstBtn + b] = (st.rgbButtons[b] & 0x80) != 0;

		// D-pad (POV hat) → boutons D-pad discrets
		DWORD pov = st.rgdwPOV[0];
		bool povValid = (pov != 0xFFFFFFFF);
		if (povValid) {
			float32 deg = static_cast<float32>(pov) / 100.f; // centièmes → degrés
			s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Up)] = (deg >= 315.f || deg < 45.f);
			s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Right)] = (deg >= 45.f && deg < 135.f);
			s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Down)] = (deg >= 135.f && deg < 225.f);
			s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Left)] = (deg >= 225.f && deg < 315.f);
		} else {
			s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Up)] = false;
			s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Right)] = false;
			s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Down)] = false;
			s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Left)] = false;
		}

		// Axes D-pad analogiques
		const float32 dpadX = s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Right)]	? 1.f
							  : s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Left)] ? -1.f
																											: 0.f;
		const float32 dpadY = s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Up)]		? 1.f
							  : s.buttons[static_cast<uint32>(NkGamepadButton::NK_GamepadButton_DPad_Down)] ? -1.f
																											: 0.f;

		s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_DPad_X)] = dpadX;
		s.axes[static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_DPad_Y)] = dpadY;

		// Canal brut: axes physiques DI en indices étendus.
		const LONG physicalAxes[] = {st.lX, st.lY, st.lZ, st.lRx, st.lRy, st.lRz, st.rglSlider[0], st.rglSlider[1]};
		const uint32 physicalAxisCount = static_cast<uint32>(sizeof(physicalAxes) / sizeof(physicalAxes[0]));

		for (uint32 a = 0; a < physicalAxisCount; ++a) {
			const uint32 rawIndex = rawAxisBase + a;
			if (rawIndex >= NkGamepadSystem::AXIS_COUNT)
				break;
			s.axes[rawIndex] = NkDINormAxis(physicalAxes[a]);
		}

		if (rawAxisBase + physicalAxisCount + 1u < NkGamepadSystem::AXIS_COUNT) {
			s.axes[rawAxisBase + physicalAxisCount] = dpadX;
			s.axes[rawAxisBase + physicalAxisCount + 1u] = dpadY;
		}
	}

	// =========================================================================
	// NkWin32Gamepad : backend complet XInput + DirectInput
	// =========================================================================

	/**
	 * @class NkWin32Gamepad
	 * @brief Gamepads Windows : XInput et DirectInput ensemble, les périphériques XInput étant exclus de DirectInput
	 * pour éviter les doublons.
	 */
	class NkWin32Gamepad final : public NkIGamepad {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkWin32Gamepad() = default;

			/// @brief Arrête le dorsal.
			~NkWin32Gamepad() override {
				Shutdown();
			}

			// =====================================================================
			// Init
			// =====================================================================

			/// @brief Démarre le dorsal (dorsal Win32).
			/// @copydetails NkIGamepad::Init
			bool Init() override {
				if (mInitialised)
					return true;

				// Initialiser les snapshots
				for (auto &s : mSnapshots)
					s.Clear();

				// DirectInput8
				HRESULT hr = DirectInput8Create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, IID_IDirectInput8W,
												reinterpret_cast<void **>(&mDI8), nullptr);
				if (FAILED(hr)) {
					// DInput non disponible : on fonctionne en XInput seul
					mDI8 = nullptr;
				}

				// Énumérer les périphériques DirectInput (hors XInput)
				if (mDI8)
					RefreshDIDevices();

				mInitialised = true;
				return true;
			}

			// =====================================================================
			// Shutdown
			// =====================================================================

			/// @brief Arrête le dorsal et libère les périphériques (dorsal Win32).
			/// @copydetails NkIGamepad::Shutdown
			void Shutdown() override {
				if (!mInitialised)
					return;

				// Couper les vibrations XInput
				XINPUT_VIBRATION vz{};
				for (DWORD i = 0; i < NK_XINPUT_MAX; ++i)
					nk_xinput_dyn::SetState(i, &vz);

				// Libérer les devices DirectInput
				for (auto &dc : mDIDevices) {
					if (dc.device) {
						dc.device->Unacquire();
						dc.device->Release();
						dc.device = nullptr;
					}
				}
				mDIDevices.Clear();

				if (mDI8) {
					mDI8->Release();
					mDI8 = nullptr;
				}

				mInitialised = false;
			}

			/**
			 * @brief XInput + DirectInput
			 */
			void Poll() override {
				if (!mInitialised)
					return;
				PollXInput();
				PollDirectInput();
			}

			// =====================================================================
			// GetConnectedCount
			// =====================================================================

			/// @brief Nombre de manettes connectées (dorsal Win32).
			/// @copydetails NkIGamepad::GetConnectedCount
			uint32 GetConnectedCount() const override {
				uint32 n = 0;
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i)
					if (mSnapshots[i].connected)
						++n;
				return n;
			}

			// =====================================================================
			// GetSnapshot
			// =====================================================================

			/// @brief État d'une manette (dorsal Win32).
			/// @copydetails NkIGamepad::GetSnapshot
			const NkGamepadSnapshot &GetSnapshot(uint32 idx) const override {
				static NkGamepadSnapshot sDummy;
				return (idx < NK_MAX_GAMEPADS) ? mSnapshots[idx] : sDummy;
			}

			/**
			 * @brief XInput : moteurs L/R.
			 *        DirectInput : Force Feedback, non implémenté ici (complexe, rare).
			 */
			void Rumble(uint32 idx, float32 motorLow, float32 motorHigh, float32 /*triggerLeft*/,
						float32 /*triggerRight*/, uint32 /*durationMs*/) override {
				if (idx < NK_XINPUT_MAX) {
					// Slot XInput
					XINPUT_VIBRATION v{};
					v.wLeftMotorSpeed = static_cast<WORD>(math::NkMin(motorLow, 1.f) * 65535.f);
					v.wRightMotorSpeed = static_cast<WORD>(math::NkMin(motorHigh, 1.f) * 65535.f);
					nk_xinput_dyn::SetState(static_cast<DWORD>(idx), &v);
				}
				// DirectInput Force Feedback : ignoré silencieusement
			}

			// =====================================================================
			// GetName
			// =====================================================================

			/// @brief Nom du dorsal, pour les journaux.
			/// @return Une chaîne constante.
			const char *GetName() const noexcept override {
				return "Win32 (XInput + DirectInput8)";
			}

		private:
			bool mInitialised = false;
			IDirectInput8W *mDI8 = nullptr;

			// Snapshots unifiés [0..3]=XInput, [4..7]=DirectInput
			NkArray<NkGamepadSnapshot, NK_MAX_GAMEPADS> mSnapshots{};

			// Contextes DirectInput
			NkVector<NkDIDeviceContext> mDIDevices;

			// =====================================================================
			// PollXInput : slots 0..3
			// =====================================================================

			void PollXInput() {
				for (DWORD i = 0; i < NK_XINPUT_MAX; ++i) {
					XINPUT_STATE xs{};
					bool wasConnected = mSnapshots[i].connected;
					bool isConnected = (nk_xinput_dyn::GetState(i, &xs) == ERROR_SUCCESS);

					mSnapshots[i].connected = isConnected;

					if (isConnected) {
						FillXInputSnapshot(xs.Gamepad, i, mSnapshots[i]);
						FillXInputBattery(i, mSnapshots[i]);
						if (!wasConnected)
							FillXInputInfo(i, mSnapshots[i].info);
					} else {
						NkGamepadInfo saved = mSnapshots[i].info;
						mSnapshots[i].Clear();
						mSnapshots[i].info = saved;
					}
				}
			}

			// =====================================================================
			// FillXInputSnapshot
			// =====================================================================

			static void FillXInputSnapshot(const XINPUT_GAMEPAD &xp, uint32 idx, NkGamepadSnapshot &s) noexcept {
				using B = NkGamepadButton;
				using A = NkGamepadAxis;

				s.connected = true;
				s.info.index = idx;

				auto btn = [&](B b, WORD mask) {
					// Range l'état d'un bouton XInput.
					s.buttons[static_cast<uint32>(b)] = (xp.wButtons & mask) != 0;
				};

				btn(B::NK_GamepadButton_South, XINPUT_GAMEPAD_A);
				btn(B::NK_GamepadButton_East, XINPUT_GAMEPAD_B);
				btn(B::NK_GamepadButton_West, XINPUT_GAMEPAD_X);
				btn(B::NK_GamepadButton_North, XINPUT_GAMEPAD_Y);
				btn(B::NK_GamepadButton_LB, XINPUT_GAMEPAD_LEFT_SHOULDER);
				btn(B::NK_GamepadButton_RB, XINPUT_GAMEPAD_RIGHT_SHOULDER);
				btn(B::NK_GamepadButton_Left_Stick, XINPUT_GAMEPAD_LEFT_THUMB);
				btn(B::NK_GamepadButton_Right_Stick, XINPUT_GAMEPAD_RIGHT_THUMB);
				btn(B::NK_GamepadButton_Back, XINPUT_GAMEPAD_BACK);
				btn(B::NK_GamepadButton_Start, XINPUT_GAMEPAD_START);
				btn(B::NK_GamepadButton_DPad_Up, XINPUT_GAMEPAD_DPAD_UP);
				btn(B::NK_GamepadButton_DPad_Down, XINPUT_GAMEPAD_DPAD_DOWN);
				btn(B::NK_GamepadButton_DPad_Left, XINPUT_GAMEPAD_DPAD_LEFT);
				btn(B::NK_GamepadButton_DPad_Right, XINPUT_GAMEPAD_DPAD_RIGHT);

				float32 lt = NkXITrigger(xp.bLeftTrigger, NK_XI_TRIGGER_DZ);
				float32 rt = NkXITrigger(xp.bRightTrigger, NK_XI_TRIGGER_DZ);
				s.buttons[static_cast<uint32>(B::NK_GamepadButton_LT_Digital)] = (lt > 0.5f);
				s.buttons[static_cast<uint32>(B::NK_GamepadButton_RT_Digital)] = (rt > 0.5f);

				auto ax = [&](A a, float32 v) {
					// Range la valeur d'un axe.
					s.axes[static_cast<uint32>(a)] = v;
				};
				ax(A::NK_GamepadAxis_LX, NkXIDeadzone(xp.sThumbLX, NK_XI_DEADZONE_L));
				ax(A::NK_GamepadAxis_LY, NkXIDeadzone(xp.sThumbLY, NK_XI_DEADZONE_L));
				ax(A::NK_GamepadAxis_RX, NkXIDeadzone(xp.sThumbRX, NK_XI_DEADZONE_R));
				ax(A::NK_GamepadAxis_RY, NkXIDeadzone(xp.sThumbRY, NK_XI_DEADZONE_R));
				ax(A::NK_GamepadAxis_LT, lt);
				ax(A::NK_GamepadAxis_RT, rt);

				// D-pad axes analogiques (pour cohérence avec DInput)
				ax(A::NK_GamepadAxis_DPad_X, s.buttons[static_cast<uint32>(B::NK_GamepadButton_DPad_Right)]	 ? 1.f
											 : s.buttons[static_cast<uint32>(B::NK_GamepadButton_DPad_Left)] ? -1.f
																											 : 0.f);
				ax(A::NK_GamepadAxis_DPad_Y, s.buttons[static_cast<uint32>(B::NK_GamepadButton_DPad_Up)]	 ? 1.f
											 : s.buttons[static_cast<uint32>(B::NK_GamepadButton_DPad_Down)] ? -1.f
																											 : 0.f);
			}

			static void FillXInputBattery(DWORD idx, NkGamepadSnapshot &s) noexcept {
				XINPUT_BATTERY_INFORMATION bi{};
				// ERROR_NOT_SUPPORTED retourne par le wrapper si on est tombe sur
				// XInput9_1_0 (ne supporte pas la batterie info). On traite comme
				// "info indisponible" -> early return silencieux.
				if (nk_xinput_dyn::GetBattery(idx, BATTERY_DEVTYPE_GAMEPAD, &bi) != ERROR_SUCCESS)
					return;
				s.isCharging = false;
				switch (bi.BatteryLevel) {
					case BATTERY_LEVEL_EMPTY:
						s.batteryLevel = 0.00f;
						break;
					case BATTERY_LEVEL_LOW:
						s.batteryLevel = 0.25f;
						break;
					case BATTERY_LEVEL_MEDIUM:
						s.batteryLevel = 0.60f;
						break;
					case BATTERY_LEVEL_FULL:
						s.batteryLevel = 1.00f;
						break;
					default:
						s.batteryLevel = -1.f;
						break;
				}
			}

			static void FillXInputInfo(DWORD idx, NkGamepadInfo &info) noexcept {
				info.index = static_cast<uint32>(idx);
				info.type = NkGamepadType::NK_GamepadType_Xbox;
				info.hasRumble = true;
				info.hasBattery = true;
				info.numButtons = static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Max);
				info.numAxes = static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_Max);
				nkentseu::NkSnprintf(info.id, sizeof(info.id), "XInput#%u", static_cast<unsigned>(idx));
				nkentseu::NkSnprintf(info.name, sizeof(info.name), "Xbox Controller %u", static_cast<unsigned>(idx));
			}

			// =====================================================================
			// DirectInput : énumération et poll
			// =====================================================================

			void RefreshDIDevices() {
				if (!mDI8)
					return;

				// Libérer les anciens devices
				for (auto &dc : mDIDevices) {
					if (dc.device) {
						dc.device->Unacquire();
						dc.device->Release();
					}
				}
				mDIDevices.Clear();

				NkDIEnumCtx ctx{mDI8, &mDIDevices, NK_DI_MAX};
				mDI8->EnumDevices(DI8DEVCLASS_GAMECTRL, NkDIEnumDevicesCallback, &ctx, DIEDFL_ATTACHEDONLY);

				// Remplir les infos des snapshots DirectInput
				for (uint32 i = 0; i < static_cast<uint32>(mDIDevices.size()); ++i) {
					uint32 slot = NK_XINPUT_MAX + i;
					auto &dc = mDIDevices[i];
					auto &info = mSnapshots[slot].info;
					const uint16 vid = static_cast<uint16>((dc.guidProduct.Data1 >> 16) & 0xFFFF);
					const uint16 pid = static_cast<uint16>(dc.guidProduct.Data1 & 0xFFFF);

					info.index = slot;
					info.type = NkGamepadType::NK_GamepadType_Generic;
					info.hasRumble = false;
					info.numButtons = dc.numButtons;
					info.numAxes = dc.numAxes;
					info.vendorId = vid;
					info.productId = pid;

					if (vid == 0x054C)
						info.type = NkGamepadType::NK_GamepadType_Playstation;
					else if (vid == 0x045E)
						info.type = NkGamepadType::NK_GamepadType_Xbox;
					else if (vid == 0x057E)
						info.type = NkGamepadType::NK_GamepadType_Nintendo;

					nkentseu::NkSnprintf(info.id, sizeof(info.id), "DInput#%u-VID_%04X-PID_%04X", i,
										 static_cast<unsigned>(vid), static_cast<unsigned>(pid));
					nkentseu::NkSnprintf(info.name, sizeof(info.name), "%s", dc.name);
				}
			}

			void PollDirectInput() {
				if (!mDI8)
					return;

				for (uint32 i = 0; i < static_cast<uint32>(mDIDevices.size()); ++i) {
					uint32 slot = NK_XINPUT_MAX + i;
					auto &dc = mDIDevices[i];

					if (!dc.device) {
						mSnapshots[slot].connected = false;
						continue;
					}

					// Tentative de réacquisition si perdu
					HRESULT hr = dc.device->Poll();
					if (FAILED(hr)) {
						hr = dc.device->Acquire();
						if (FAILED(hr)) {
							mSnapshots[slot].connected = false;
							continue;
						}
						dc.device->Poll();
					}

					dc.prevState = dc.state;
					hr = dc.device->GetDeviceState(sizeof(DIJOYSTATE2), &dc.state);
					if (FAILED(hr)) {
						mSnapshots[slot].connected = false;
						continue;
					}

					NkDIFillSnapshot(dc, slot, mSnapshots[slot]);
				}

				// Slots DInput non remplis → déconnectés
				for (uint32 i = static_cast<uint32>(mDIDevices.size()); i < NK_DI_MAX; ++i) {
					uint32 slot = NK_XINPUT_MAX + i;
					mSnapshots[slot].connected = false;
				}
			}
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_WINDOWS && !NKENTSEU_PLATFORM_UWP && !NKENTSEU_PLATFORM_XBOX

#endif // __NKENTSEU_NKWINDOW_NKWIN32GAMEPAD_H__
