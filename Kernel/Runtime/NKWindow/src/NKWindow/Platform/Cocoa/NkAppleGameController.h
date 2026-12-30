/**
 * @file NkAppleGameController.h
 * @brief Gamepads macOS et iOS par le framework GameController (déclaration C++ seule).
 * @details Backend manette REEL pour macOS et iOS, sur le framework GameController
 *            (GCController / GCExtendedGamepad). Declaration C++ seule : le corps est
 *            en Objective-C++, dans NkAppleGameController.mm.
 *
 *          ⚠️⚠️ NON COMPILE, NON VERIFIE (30/09/2026). ⚠️⚠️
 *            Ecrit sous Windows, SANS chaine Apple : aucune ligne de ce backend n'a vu
 *            un compilateur Objective-C, ni un Mac, ni un iPhone, ni une manette. Rien
 *            ici n'est affirme au-dela de la documentation publique de GameController.
 *
 *            C'est pourquoi il est ETEINT PAR DEFAUT : sans la macro
 *            NKENTSEU_GAMECONTROLLER_REAL, NkCocoaGamepad et NkUIKitGamepad restent les
 *            bouchons d'avant (aucune manette), et la construction macOS / iOS existante
 *            ne change pas d'un octet.
 *
 *          POUR L'ACTIVER, SUR UN MAC (trois gestes, dans NKWindow.jenga) :
 *            1. ajouter "src/NKWindow/Platform/Cocoa/NkAppleGameController.mm" aux
 *               `files` des filtres system:macOS ET system:iOS ;
 *            2. ajouter "GameController" aux `frameworks` de ces deux filtres ;
 *            3. definir NKENTSEU_GAMECONTROLLER_REAL (defines) dans ces deux filtres.
 *            Puis : construire, brancher une manette, lancer NKWindow_Tests ou un jeu,
 *            et SEULEMENT ALORS retirer cet avertissement.
 *
 *          Caracteristiques (telles qu'ecrites) :
 *            - [GCController controllers] relu a chaque Poll : la liste suit les
 *              branchements sans ecouter les notifications.
 *            - Seuls les profils ETENDUS (GCExtendedGamepad) sont lus : la telecommande
 *              Siri (micro gamepad) n'est pas une manette de jeu au sens de NKEvent.
 *            - Slot STABLE par manette (identite de l'objet GCController).
 *            - Axes : Y du stick vers le HAUT = + (convention GameController), comme
 *              XInput et NkWin32Gamepad.
 *            - Vibration : NON implementee (CoreHaptics, iOS 14 / macOS 11) -- Rumble
 *              ne fait rien, et GetName le dit.
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_WINDOW_NKAPPLEGAMECONTROLLER_H__
#define __NKENTSEU_WINDOW_NKAPPLEGAMECONTROLLER_H__

#include "NKPlatform/NkPlatformDetect.h"

#if (defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_IOS)) && defined(NKENTSEU_GAMECONTROLLER_REAL)

#include "NKEvent/NkGamepadSystem.h"

namespace nkentseu {

	/// @brief Dorsal de manette de cette plateforme.
	class NkAppleGameController : public NkIGamepad {
		public:
			/// @brief Libère le dorsal.
			~NkAppleGameController() override;

			/// @brief Initialise le backend (ouvre les descripteurs, enregistre les callbacks OS, configure XInput…)
			///        (dorsal Apple).
			/// @copydetails NkIGamepad::Init
			bool Init() override;
			/// @brief Libère toutes les ressources (ferme les descripteurs, supprime les callbacks OS…) (dorsal Apple).
			/// @copydetails NkIGamepad::Shutdown
			void Shutdown() override;
			/// @brief Pompe les événements manette et met à jour les snapshots internes (dorsal Apple).
			/// @copydetails NkIGamepad::Poll
			void Poll() override;
			/// @brief Nombre de manettes actuellement connectées (dorsal Apple).
			/// @copydetails NkIGamepad::GetConnectedCount
			uint32 GetConnectedCount() const override;
			/// @brief Snapshot complet de la manette à l'indice idx (dorsal Apple).
			/// @copydetails NkIGamepad::GetSnapshot
			const NkGamepadSnapshot &GetSnapshot(uint32 idx) const override;
			/// @brief Sans effet : la vibration demande CoreHaptics (non ecrit).
			void Rumble(uint32 idx, float32 motorLow, float32 motorHigh, float32 triggerLeft, float32 triggerRight,
						uint32 durationMs) override;
			/// @brief Nom du dorsal, pour les journaux.
			/// @return Une chaîne constante.
			const char *GetName() const noexcept override;

		private:
			/// GCController retenus (CFBridgingRetain), un par emplacement.
			const void *mGamepads[NK_MAX_GAMEPADS] = {};
			NkArray<NkGamepadSnapshot, NK_MAX_GAMEPADS> mSnapshots{};

			void Release(uint32 i) noexcept;
	};

} // namespace nkentseu

#endif // (macOS || iOS) && NKENTSEU_GAMECONTROLLER_REAL

#endif // __NKENTSEU_WINDOW_NKAPPLEGAMECONTROLLER_H__
