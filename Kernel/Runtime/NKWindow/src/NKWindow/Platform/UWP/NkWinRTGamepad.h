/**
 * @file NkWinRTGamepad.h
 * @brief Gamepads Windows.Gaming.Input (WinRT), le dorsal réel de NkUWPGamepad.
 * @details Backend manette sur Windows.Gaming.Input (WinRT), l'API des manettes
 *            d'UWP. C'est le backend REEL de NkUWPGamepad (qui etait un bouchon
 *            rendant « aucune manette » pour toujours).
 *
 *          Caracteristiques :
 *            - Ecrit contre l'ABI C++ de WinRT (ABI::Windows::Gaming::Input), que
 *              fournissent A L'IDENTIQUE le SDK Windows et les en-tetes MinGW. C'est ce
 *              qui permet de le COMPILER ET DE L'EXECUTER ici, sous Windows de bureau
 *              (clang-mingw), alors qu'aucune chaine UWP n'est installee : l'API
 *              Windows.Gaming.Input fonctionne aussi dans une application de bureau.
 *            - UWP : lien direct (windowsapp, deja au lien de NKWindow). Bureau :
 *              combase.dll charge a la main, comme XInput -- rien a ajouter au lien.
 *            - Chaque manette garde SON emplacement tant qu'elle reste branchee :
 *              l'ordre de la liste de WinRT change quand une autre se debranche, et
 *              suivre l'indice de la liste ferait changer un joueur de manette.
 *            - Les axes suivent XInput (Y du stick vers le HAUT = +), comme
 *              NkWin32Gamepad : les deux dorsaux Windows disent la meme chose.
 *            - Vibration : WinRT n'a pas de duree ; elle est tenue ici et coupee au
 *              premier Poll apres l'echeance.
 *
 *          ⚠️ NkWinRTFill est PURE (une lecture WinRT -> un NkGamepadSnapshot) : le
 *             banc l'eprouve sans manette branchee.
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_WINDOW_NKWINRTGAMEPAD_H__
#define __NKENTSEU_WINDOW_NKWINRTGAMEPAD_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(_WIN32) && !defined(NKENTSEU_PLATFORM_XBOX)

#include "NKEvent/NkGamepadSystem.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <roapi.h>
#include <winstring.h>
#include <windows.gaming.input.h>

#include <cstdio>

namespace nkentseu {

	namespace nk_winrt_dyn {
		/**
		 * @typedef FnRoInitialize
		 * @brief Type de `RoInitialize` (démarre le Windows Runtime sur le thread), chargé dynamiquement.
		 */
		using FnRoInitialize = HRESULT(WINAPI *)(RO_INIT_TYPE);
		/**
		 * @typedef FnRoGetActivationFactory
		 * @brief Type de `RoGetActivationFactory` (obtient la fabrique d'une classe du Windows Runtime), chargé
		 * dynamiquement.
		 */
		using FnRoGetActivationFactory = HRESULT(WINAPI *)(HSTRING, REFIID, void **);
		/**
		 * @typedef FnWindowsCreateString
		 * @brief Type de `WindowsCreateString` (crée un HSTRING à partir d'une chaîne large), chargé dynamiquement.
		 */
		using FnWindowsCreateString = HRESULT(WINAPI *)(LPCWSTR, UINT32, HSTRING *);
		/**
		 * @typedef FnWindowsDeleteString
		 * @brief Type de `WindowsDeleteString` (libère un HSTRING), chargé dynamiquement.
		 */
		using FnWindowsDeleteString = HRESULT(WINAPI *)(HSTRING);

		/**
		 * @struct NkWinRTFunctions
		 * @brief Les quatre fonctions du Windows Runtime utilisées par le gamepad, avec un drapeau `charge` qui dit que
		 * le chargement a été tenté.
		 */
		struct NkWinRTFunctions {
				bool load = false; ///< Vrai une fois les fonctions chargées.
				/// @brief Fonction du système chargée à l'exécution ; nullptr si absente.
				FnRoInitialize roInitialize = nullptr;
				/// @brief Fonction du système chargée à l'exécution ; nullptr si absente.
				FnRoGetActivationFactory roGetActivationFactory = nullptr;
				/// @brief Fonction du système chargée à l'exécution ; nullptr si absente.
				FnWindowsCreateString windowsCreateString = nullptr;
				/// @brief Fonction du système chargée à l'exécution ; nullptr si absente.
				FnWindowsDeleteString windowsDeleteString = nullptr;
		};

		/**
		 * @fn Functions
		 * @brief Charge une seule fois les fonctions du Windows Runtime (liées directement en UWP, via combase.dll
		 * sinon).
		 * @return La table des fonctions ; un pointeur reste nul si sa fonction n'a pas été trouvée.
		 */
		inline const NkWinRTFunctions &Functions() noexcept {
			static NkWinRTFunctions f;
			if (f.load) {
				return f;
			}
			f.load = true;
#if defined(NKENTSEU_PLATFORM_UWP)
			// UWP : LoadLibrary n'existe pas dans la partition d'API ; windowsapp
			// est au lien, les fonctions sont la.
			f.roInitialize = &::RoInitialize;
			f.roGetActivationFactory = &::RoGetActivationFactory;
			f.windowsCreateString = &::WindowsCreateString;
			f.windowsDeleteString = &::WindowsDeleteString;
#else
			HMODULE h = ::LoadLibraryW(L"combase.dll");
			if (h != nullptr) {
				f.roInitialize = reinterpret_cast<FnRoInitialize>(::GetProcAddress(h, "RoInitialize"));
				f.roGetActivationFactory =
					reinterpret_cast<FnRoGetActivationFactory>(::GetProcAddress(h, "RoGetActivationFactory"));
				f.windowsCreateString =
					reinterpret_cast<FnWindowsCreateString>(::GetProcAddress(h, "WindowsCreateString"));
				f.windowsDeleteString =
					reinterpret_cast<FnWindowsDeleteString>(::GetProcAddress(h, "WindowsDeleteString"));
			}
#endif
			return f;
		}
	} // namespace nk_winrt_dyn

	/**
	 * @fn NkWinRTFill
	 * @brief Une lecture Windows.Gaming.Input -> un NkGamepadSnapshot (boutons et
	 * axes seulement ; `connected` et `info` sont a l'appelant).
	 * @param r La lecture Windows.Gaming.Input à convertir.
	 * @param s L'instantané à remplir : seuls ses boutons et ses axes sont écrits.
	 */
	inline void NkWinRTFill(const ABI::Windows::Gaming::Input::GamepadReading &r, NkGamepadSnapshot &s) noexcept {
		using B = NkGamepadButton;
		using A = NkGamepadAxis;
		const uint32 m = static_cast<uint32>(r.Buttons);
		auto button = [&](B b, uint32 mask) {
			// Range l'état d'un bouton.
			s.buttons[static_cast<uint32>(b)] = (m & mask) != 0u;
		};
		button(B::NK_GamepadButton_South, 0x4u);  // A
		button(B::NK_GamepadButton_East, 0x8u);	  // B
		button(B::NK_GamepadButton_West, 0x10u);  // X
		button(B::NK_GamepadButton_North, 0x20u); // Y
		button(B::NK_GamepadButton_Start, 0x1u);  // Menu
		button(B::NK_GamepadButton_Back, 0x2u);	  // View
		button(B::NK_GamepadButton_DPad_Up, 0x40u);
		button(B::NK_GamepadButton_DPad_Down, 0x80u);
		button(B::NK_GamepadButton_DPad_Left, 0x100u);
		button(B::NK_GamepadButton_DPad_Right, 0x200u);
		button(B::NK_GamepadButton_LB, 0x400u);
		button(B::NK_GamepadButton_RB, 0x800u);
		button(B::NK_GamepadButton_Left_Stick, 0x1000u);
		button(B::NK_GamepadButton_Right_Stick, 0x2000u);
		// Les palettes (manette Elite) : masques en clair, parce que l'enumeration
		// ne les declare qu'a partir d'un contrat d'API (0x30000) que tous les
		// en-tetes ne supposent pas.
		button(B::NK_GamepadButton_Paddle_1, 0x4000u);
		button(B::NK_GamepadButton_Paddle_2, 0x8000u);
		button(B::NK_GamepadButton_Paddle_3, 0x10000u);
		button(B::NK_GamepadButton_Paddle_4, 0x20000u);

		const float32 lt = static_cast<float32>(r.LeftTrigger);
		const float32 rt = static_cast<float32>(r.RightTrigger);
		s.axes[static_cast<uint32>(A::NK_GamepadAxis_LX)] = static_cast<float32>(r.LeftThumbstickX);
		s.axes[static_cast<uint32>(A::NK_GamepadAxis_LY)] = static_cast<float32>(r.LeftThumbstickY);
		s.axes[static_cast<uint32>(A::NK_GamepadAxis_RX)] = static_cast<float32>(r.RightThumbstickX);
		s.axes[static_cast<uint32>(A::NK_GamepadAxis_RY)] = static_cast<float32>(r.RightThumbstickY);
		s.axes[static_cast<uint32>(A::NK_GamepadAxis_LT)] = lt;
		s.axes[static_cast<uint32>(A::NK_GamepadAxis_RT)] = rt;
		s.buttons[static_cast<uint32>(B::NK_GamepadButton_LT_Digital)] = lt > 0.5f;
		s.buttons[static_cast<uint32>(B::NK_GamepadButton_RT_Digital)] = rt > 0.5f;
		// La croix en axes aussi, dans la convention de NkWin32Gamepad (haut = +).
		const bool right = s.buttons[static_cast<uint32>(B::NK_GamepadButton_DPad_Right)];
		const bool left = s.buttons[static_cast<uint32>(B::NK_GamepadButton_DPad_Left)];
		const bool top = s.buttons[static_cast<uint32>(B::NK_GamepadButton_DPad_Up)];
		const bool bottom = s.buttons[static_cast<uint32>(B::NK_GamepadButton_DPad_Down)];
		s.axes[static_cast<uint32>(A::NK_GamepadAxis_DPad_X)] = right ? 1.f : (left ? -1.f : 0.f);
		s.axes[static_cast<uint32>(A::NK_GamepadAxis_DPad_Y)] = top ? 1.f : (bottom ? -1.f : 0.f);
	}

	/**
	 * @class NkWinRTGamepad
	 * @brief Gamepads Windows (Windows.Gaming.Input) : obtient la fabrique IGamepadStatics et lit chaque manette dans
	 * les instantanés de NkIGamepad.
	 */
	class NkWinRTGamepad : public NkIGamepad {
		public:
			/// @brief Libère le dorsal.
			~NkWinRTGamepad() override {
				Shutdown();
			}

			/// @brief Initialise le backend (ouvre les descripteurs, enregistre les callbacks OS, configure XInput…)
			///        (dorsal WinRT).
			/// @copydetails NkIGamepad::Init
			bool Init() override {
				for (auto &s : mSnapshots) {
					s.Clear();
				}
				const nk_winrt_dyn::NkWinRTFunctions &f = nk_winrt_dyn::Functions();
				if (f.roGetActivationFactory == nullptr || f.windowsCreateString == nullptr) {
					return false;
				}
				// Le thread doit avoir le Windows Runtime. Deja fait (OLE en STA
				// par NkWESystem, ou l'application) : S_FALSE ou RPC_E_CHANGED_MODE,
				// et les deux conviennent.
				if (f.roInitialize != nullptr) {
					f.roInitialize(RO_INIT_MULTITHREADED);
				}
				HSTRING className = nullptr;
				const wchar_t *name = L"Windows.Gaming.Input.Gamepad";
				if (FAILED(f.windowsCreateString(name, static_cast<UINT32>(::wcslen(name)), &className))) {
					return false;
				}
				// {8BBCE529-D49C-39E9-9560-E47DDE96B7C8} : IGamepadStatics, ecrit en
				// clair pour ne dependre ni de __uuidof ni d'une bibliotheque d'IID.
				static const IID kIGamepadStatics = {
					0x8bbce529, 0xd49c, 0x39e9, {0x95, 0x60, 0xe4, 0x7d, 0xde, 0x96, 0xb7, 0xc8}};
				const HRESULT hr =
					f.roGetActivationFactory(className, kIGamepadStatics, reinterpret_cast<void **>(&mStatics));
				if (f.windowsDeleteString != nullptr) {
					f.windowsDeleteString(className);
				}
				return SUCCEEDED(hr) && mStatics != nullptr;
			}

			/// @brief Libère toutes les ressources (ferme les descripteurs, supprime les callbacks OS…) (dorsal WinRT).
			/// @copydetails NkIGamepad::Shutdown
			void Shutdown() override {
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
					Release(i);
				}
				if (mStatics != nullptr) {
					mStatics->Release();
					mStatics = nullptr;
				}
			}

			/// @brief Pompe les événements manette et met à jour les snapshots internes (dorsal WinRT).
			/// @copydetails NkIGamepad::Poll
			void Poll() override {
				if (mStatics == nullptr) {
					return;
				}
				using namespace ABI::Windows::Gaming::Input;
				using ABI::Windows::Foundation::Collections::IVectorView;
				IVectorView<Gamepad *> *list = nullptr;
				if (FAILED(mStatics->get_Gamepads(&list)) || list == nullptr) {
					return;
				}
				UINT32 n = 0;
				list->get_Size(&n);
				bool view[NK_MAX_GAMEPADS] = {};
				for (UINT32 k = 0; k < n; ++k) {
					IGamepad *gp = nullptr;
					if (FAILED(list->GetAt(k, &gp)) || gp == nullptr) {
						continue;
					}
					const int32 slot = Slot(gp);
					if (slot < 0) {
						gp->Release(); // plus de 8 manettes : la neuvieme attend
						continue;
					}
					view[slot] = true;
					GamepadReading reading{};
					if (SUCCEEDED(mPads[slot]->GetCurrentReading(&reading))) {
						NkGamepadSnapshot &s = mSnapshots[slot];
						const NkGamepadInfo info = s.info;
						s.Clear();
						s.info = info;
						s.connected = true;
						NkWinRTFill(reading, s);
					}
					gp->Release();
				}
				list->Release();
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
					if (!view[i] && mPads[i] != nullptr) {
						Release(i);
					}
				}
				// La vibration qui a fait son temps.
				const uint64 now = ::GetTickCount64();
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
					if (mEndVibration[i] != 0u && now >= mEndVibration[i] && mPads[i] != nullptr) {
						GamepadVibration zero{};
						mPads[i]->put_Vibration(zero);
						mEndVibration[i] = 0u;
					}
				}
			}

			/// @brief Nombre de manettes actuellement connectées (dorsal WinRT).
			/// @copydetails NkIGamepad::GetConnectedCount
			uint32 GetConnectedCount() const override {
				uint32 c = 0;
				for (const auto &s : mSnapshots) {
					c += s.connected ? 1u : 0u;
				}
				return c;
			}

			/// @brief Snapshot complet de la manette à l'indice idx (dorsal WinRT).
			/// @copydetails NkIGamepad::GetSnapshot
			const NkGamepadSnapshot &GetSnapshot(uint32 idx) const override {
				static const NkGamepadSnapshot empty{};
				return idx < NK_MAX_GAMEPADS ? mSnapshots[idx] : empty;
			}

			/// @brief Fait vibrer la manette : deux moteurs du corps et deux moteurs de gâchette.
			/// @copydetails NkIGamepad::Rumble
			void Rumble(uint32 idx, float32 motorLow, float32 motorHigh, float32 triggerLeft, float32 triggerRight,
						uint32 durationMs) override {
				if (idx >= NK_MAX_GAMEPADS || mPads[idx] == nullptr) {
					return;
				}
				ABI::Windows::Gaming::Input::GamepadVibration v{};
				v.LeftMotor = motorLow;
				v.RightMotor = motorHigh;
				v.LeftTrigger = triggerLeft;
				v.RightTrigger = triggerRight;
				mPads[idx]->put_Vibration(v);
				mEndVibration[idx] = durationMs > 0u ? ::GetTickCount64() + durationMs : 0u;
			}

			/// @brief Nom du dorsal, pour les journaux.
			/// @return Une chaîne constante.
			const char *GetName() const noexcept override {
				return "WindowsGamingInput";
			}

			/**
			 * @fn Available
			 * @brief Diagnostic : l'API a-t-elle repondu a Init ?
			 * @return Vrai si la fabrique IGamepadStatics a été obtenue par Init, faux sinon.
			 */
			bool Available() const noexcept {
				return mStatics != nullptr;
			}

		private:
			/// L'emplacement de cette manette : le sien si on la connait deja,
			/// sinon le premier libre (et on la garde, AddRef). -1 si plein.
			int32 Slot(ABI::Windows::Gaming::Input::IGamepad *gp) noexcept {
				IUnknown *id = Identity(gp);
				int32 free = -1;
				for (uint32 i = 0; i < NK_MAX_GAMEPADS; ++i) {
					if (mPads[i] != nullptr && mIdentities[i] == id) {
						if (id != nullptr) {
							id->Release();
						}
						return static_cast<int32>(i);
					}
					if (mPads[i] == nullptr && free < 0) {
						free = static_cast<int32>(i);
					}
				}
				if (free < 0) {
					if (id != nullptr) {
						id->Release();
					}
					return -1;
				}
				gp->AddRef();
				mPads[free] = gp;
				mIdentities[free] = id; // garde la reference d'Identite
				NkGamepadSnapshot &s = mSnapshots[free];
				s.Clear();
				s.info.index = static_cast<uint32>(free);
				s.info.type = NkGamepadType::NK_GamepadType_Xbox;
				s.info.numButtons = static_cast<uint32>(NkGamepadButton::NK_GamepadButton_Max);
				s.info.numAxes = static_cast<uint32>(NkGamepadAxis::NK_GamepadAxis_Max);
				s.info.hasRumble = true;
				s.info.hasTriggerRumble = true;
				std::snprintf(s.info.id, sizeof(s.info.id), "WGI_%d", free);
				std::snprintf(s.info.name, sizeof(s.info.name), "Windows.Gaming.Input Gamepad");
				return free;
			}

			/// L'identite COM d'un objet : son IUnknown. Deux pointeurs d'interface
			/// sur le MEME objet peuvent differer ; leurs IUnknown, jamais.
			static IUnknown *Identity(IUnknown *p) noexcept {
				IUnknown *u = nullptr;
				if (p == nullptr || FAILED(p->QueryInterface(__uuidof(IUnknown), reinterpret_cast<void **>(&u)))) {
					return nullptr;
				}
				return u;
			}

			void Release(uint32 i) noexcept {
				if (mPads[i] != nullptr) {
					mPads[i]->Release();
					mPads[i] = nullptr;
				}
				if (mIdentities[i] != nullptr) {
					mIdentities[i]->Release();
					mIdentities[i] = nullptr;
				}
				mEndVibration[i] = 0u;
				mSnapshots[i].Clear();
			}

			ABI::Windows::Gaming::Input::IGamepadStatics *mStatics = nullptr;
			ABI::Windows::Gaming::Input::IGamepad *mPads[NK_MAX_GAMEPADS] = {};
			IUnknown *mIdentities[NK_MAX_GAMEPADS] = {};
			uint64 mEndVibration[NK_MAX_GAMEPADS] = {};
			NkArray<NkGamepadSnapshot, NK_MAX_GAMEPADS> mSnapshots{};
	};

} // namespace nkentseu

#endif // _WIN32 && !XBOX

#endif // __NKENTSEU_WINDOW_NKWINRTGAMEPAD_H__
