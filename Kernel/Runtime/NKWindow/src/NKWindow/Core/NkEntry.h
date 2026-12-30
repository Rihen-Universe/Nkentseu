// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

// =============================================================================
// NkEntry.h
// NkEntryState : conteneur des arguments de démarrage par plateforme.
// La variable globale gState est créée par le point d'entrée de plateforme
// et détruite après le retour de nkmain().
// =============================================================================

/**
 * @file NkEntry.h
 * @brief État de démarrage par plateforme (NkEntryState), réglages d'AppData du point d'entrée et prototype de
 * nkmain().
 * @ingroup NKWindow
 * @note La variable globale gState est créée par le point d'entrée de la plateforme et détruite après le retour de
 * nkmain().
 */

#include "NKPlatform/NkPlatformDetect.h"
#include "NKCore/NkTraits.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMemory/NKMemory.h"
#include "NkWESystem.h"

// Inclusions conditionnelles des types natifs
#if (defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP)) || defined(NKENTSEU_PLATFORM_XBOX)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(NKENTSEU_WINDOWING_WAYLAND)
// Wayland: no global native handle in entry state.
#elif defined(NKENTSEU_WINDOWING_XCB)
#include <xcb/xcb.h>
#elif defined(NKENTSEU_WINDOWING_XLIB)
#include <X11/Xlib.h>
#elif defined(NKENTSEU_PLATFORM_ANDROID)
#include <android_native_app_glue.h>
#endif

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {

	// ---------------------------------------------------------------------------
	// NkEntryState
	// ---------------------------------------------------------------------------

	/**
	 * @struct NkEntryState
	 * @brief Conteneur des arguments de démarrage et des poignées natives optionnelles de la plateforme (nullptr ou 0
	 * ailleurs).
	 * @ingroup NKWindow
	 */
	struct NkEntryState {
			/// @brief Nom de l'application (argument commun à toutes les plateformes, comme args).
			NkString appName;
			NkVector<NkString> args; ///< Arguments de la ligne de commande.

			// --- Handles natifs optionnels (nullptr / 0 sur les autres plateformes) ---

#if defined(NKENTSEU_PLATFORM_UWP)
			/// @brief UWP : CoreWindow est fourni par le runtime (entrypoint UWP).
			void *uwpCoreWindow = nullptr;

			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkEntryState() = default;

			/// @brief Construit l'état à partir des arguments.
			/// @param a Arguments de la ligne de commande.
			/// @param coreWindow Fenêtre fournie par le runtime ; nullptr si elle n'est pas encore connue.
			explicit NkEntryState(const NkVector<NkString> &a, void *coreWindow = nullptr)
				: args(traits::NkMove(a)), uwpCoreWindow(coreWindow) {
			}

#elif defined(NKENTSEU_PLATFORM_XBOX)
			void *xboxNativeWindow = nullptr; ///< Fenêtre native de la console, opaque ici.
			HINSTANCE hInstance = nullptr; ///< Instance du module, reçue de WinMain.
			/// @brief Instance précédente, reçue de WinMain (toujours nulle sur les systèmes actuels).
			HINSTANCE hPrevInstance = nullptr;
			LPSTR lpCmdLine = nullptr; ///< Ligne de commande brute, reçue de WinMain.
			int nCmdShow = 1; ///< Mode d'affichage demandé, reçu de WinMain.

			/// @brief Construit l'état à partir des paramètres de WinMain.
			/// @param hi Instance du module.
			/// @param hpi Instance précédente.
			/// @param cmd Ligne de commande brute.
			/// @param ncmd Mode d'affichage demandé.
			/// @param a Arguments de la ligne de commande.
			/// @param nativeWindow Fenêtre native ; nullptr si elle n'est pas encore connue.
			NkEntryState(HINSTANCE hi, HINSTANCE hpi, LPSTR cmd, int ncmd, const NkVector<NkString> &a,
						 void *nativeWindow = nullptr)
				: xboxNativeWindow(nativeWindow), hInstance(hi), hPrevInstance(hpi), lpCmdLine(cmd), nCmdShow(ncmd),
				  args(traits::NkMove(a)) {
			}

#elif defined(NKENTSEU_PLATFORM_WINDOWS)
			HINSTANCE hInstance = nullptr; ///< Instance du module, reçue de WinMain.
			/// @brief Instance précédente, reçue de WinMain (toujours nulle sur les systèmes actuels).
			HINSTANCE hPrevInstance = nullptr;
			LPSTR lpCmdLine = nullptr; ///< Ligne de commande brute, reçue de WinMain.
			int nCmdShow = 1; ///< Mode d'affichage demandé, reçu de WinMain.

			/// @brief Construit l'état à partir des paramètres de WinMain.
			/// @param hi Instance du module.
			/// @param hpi Instance précédente.
			/// @param cmd Ligne de commande brute.
			/// @param ncmd Mode d'affichage demandé.
			/// @param a Arguments de la ligne de commande.
			NkEntryState(HINSTANCE hi, HINSTANCE hpi, LPSTR cmd, int ncmd, const NkVector<NkString> &a)
				: hInstance(hi), hPrevInstance(hpi), lpCmdLine(cmd), nCmdShow(ncmd), args(traits::NkMove(a)) {
			}

#elif defined(NKENTSEU_WINDOWING_WAYLAND)
			/// @brief Wayland : wl_display est créé par fenêtre dans NkWaylandWindow::Create()
			/// aucun handle global à transmettre ici.
			NkEntryState() = default;

			/// @brief Construit l'état à partir des arguments.
			/// @param a Arguments de la ligne de commande.
			explicit NkEntryState(const NkVector<NkString> &a) : args(traits::NkMove(a)) {
			}

#elif defined(NKENTSEU_WINDOWING_XCB)
			xcb_connection_t *connection = nullptr; ///< Connexion au serveur X, ouverte par le point d'entrée.
			xcb_screen_t *screen = nullptr; ///< Écran par défaut de la connexion.

			NkEntryState(xcb_connection_t *c, xcb_screen_t *s, const NkVector<NkString> &a)
				: connection(c), screen(s), args(traits::NkMove(a)) {
			}

#elif defined(NKENTSEU_WINDOWING_XLIB)
			Display *display = nullptr; ///< Connexion au serveur X, ouverte par le point d'entrée.

			explicit NkEntryState(Display *d, const NkVector<NkString> &a) : display(d), args(traits::NkMove(a)) {
			}

#elif defined(NKENTSEU_PLATFORM_ANDROID)
			android_app *androidApp = nullptr; ///< Application native donnée par le système.

			explicit NkEntryState(android_app *app, NkVector<NkString> a) : androidApp(app), args(traits::NkMove(a)) {
			}

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
			/// @brief HarmonyOS : pas de handle global nécessaire.
			/// La surface arrive via OH_NativeXComponent_Callback.
			NkEntryState() = default;

			/// @brief Construit l'état à partir des arguments.
			/// @param a Arguments de la ligne de commande.
			explicit NkEntryState(const NkVector<NkString> &a) : args(traits::NkMove(a)) {
			}

#else
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkEntryState() = default;

			/// @brief Construit l'état à partir des arguments.
			/// @param a Arguments de la ligne de commande.
			explicit NkEntryState(const NkVector<NkString> &a) : args(traits::NkMove(a)) {
			}
#endif

			// ═══════════════════════════════════════════════════════════════════
			//  LES ARGUMENTS : ET CE QUE `[0]` CONTIENT VRAIMENT
			// ═══════════════════════════════════════════════════════════════════
			//  ⚠️ `args[0]` N'EST JAMAIS UN ARGUMENT UTILISATEUR. C'est l'IDENTITE
			//     du programme, comme `argv[0]` en C. Une boucle de lecture
			//     d'arguments commence donc a 1.
			//
			//  ⚠️ ET SA VALEUR CHANGE SELON LA PLATEFORME : c'est la partie qui ne
			//     se devine pas depuis un bureau Windows :
			//
			//       desktop et web   le CHEMIN DE L'EXECUTABLE (Windows, XLib,
			//                        XCB, Wayland, Cocoa, Emscripten, Noob, UWP,
			//                        Xbox, UIKit, WatchOS : tous bouclent sur
			//                        `argv` depuis `i = 0`)
			//       Android          le NOM DE PAQUET       (NkAndroid.h)
			//       HarmonyOS        `NK_APP_NAME`          (NkHarmonyOS.h)
			//
			//     Sur Android et HarmonyOS, `args` ne contient QUE cet element :
			//     il n'y a aucun argument utilisateur. **Retirer `[0]` a la source
			//     y viderait donc la seule information transmise** : c'est
			//     pourquoi la boucle des points d'entree ne doit pas etre
			//     « corrigee ».
			//
			//  POURQUOI CE BLOC EXISTE (mesure du 2026-09-14). Cet accesseur
			//  n'avait aucun commentaire. **21 sites du depot ecrivent `i = 1`
			//  sans que rien ne le leur dise** ; 7 autres n'y echappent que parce
			//  qu'ils comparent a des litteraux exacts ; et **un s'est trompe**
			//  NkAnimaEditor prenait le chemin de son propre executable pour un
			//  modele 3D, et n'a donc jamais charge son rig. Quand N sites font le
			//  meme geste defensif, ce geste EST un contrat : il doit s'ecrire la
			//  ou il se lit.
			//
			//  ⚠️ NE CHANGE PAS ce que rend `GetArgs()` : 21 sites en dependent
			//     dans sa forme actuelle. Pour du code neuf, prefere `UserArgs()`.
			/**
			 * @fn GetArgs
			 * @brief Donne les arguments tels que reçus, args[0] compris.
			 * @return Les arguments.
			 * @note args[0] n'est jamais un argument utilisateur, comme argv[0] en C : une boucle de lecture commence
			 * à 1. Sa valeur change selon la plateforme : chemin de l'exécutable (bureau et web), nom de paquet
			 * (Android, NkAndroid.h) ou NK_APP_NAME (HarmonyOS, NkHarmonyOS.h).
			 * @note Sur Android et HarmonyOS, args ne contient que cet élément et aucun argument utilisateur : retirer
			 * args[0] à la source viderait la seule information transmise.
			 * @note Ne change pas ce que GetArgs() rend, car 21 sites du dépôt en dépendent dans cette forme ; pour du
			 * code neuf, préférer UserArgs().
			 */
			const NkVector<NkString> &GetArgs() const {
				return args;
			}

			/**
			 * @fn UserArgs
			 * @brief Donne les arguments utilisateur seuls : args sans son premier élément.
			 * @return Une copie des arguments, vide sur Android et HarmonyOS qui ne transmettent aucun argument.
			 * @note À préférer à GetArgs() dans du code neuf : la boucle s'écrit depuis 0 sans piège. Pour le nom du
			 * paquet ou de l'application, appeler GetAppName() et jamais args[0].
			 * @note Rend une copie : garder une seconde vue par référence obligerait NkEntryState à stocker deux
			 * vecteurs.
			 */
			NkVector<NkString> UserArgs() const {
				NkVector<NkString> out;
				if (args.Size() <= 1)
					return out;
				out.Reserve(args.Size() - 1);
				for (usize i = 1; i < args.Size(); ++i)
					out.PushBack(args[i]);
				return out;
			}

			/**
			 * @fn GetAppName
			 * @brief Donne le nom de l'application.
			 * @return Le nom de l'application.
			 */
			const NkString &GetAppName() const {
				return appName;
			}
	};

	// ---------------------------------------------------------------------------
	// Variable globale (définie dans chaque entry point de plateforme)
	// ---------------------------------------------------------------------------

	extern NkEntryState *gState;

	// -----------------------------------------------------------------------
	// Runtime lifecycle helpers pour les entrypoints
	// -----------------------------------------------------------------------

	/**
	 * @typedef NkEntryAppDataUpdater
	 * @brief Fonction qui ajuste les réglages d'AppData avant le démarrage du runtime.
	 * @param data Réglages à modifier.
	 */
	using NkEntryAppDataUpdater = void (*)(NkAppData &);
	/**
	 * @fn NkSetEntryAppDataUpdater
	 * @brief Pose la fonction qui ajuste AppData au démarrage ; la dernière posée remplace la précédente.
	 * @param updater Fonction d'ajustement, ou nullptr pour aucune.
	 * @note NkEntryAppDataAutoRegister l'appelle pendant l'initialisation statique de l'unité.
	 */
	inline void NkSetEntryAppDataUpdater(NkEntryAppDataUpdater updater);

	/**
	 * @struct NkEntryAppDataAutoRegister
	 * @brief Enregistre automatiquement un updater d'AppData pendant
	 * l'initialisation statique du TU.
	 *
	 * Usage:
	 *   static void Configure(NkAppData& d) { d.appName = "MyApp"; }
	 *   NK_REGISTER_ENTRY_APPDATA_UPDATER(Configure);
	 */
	struct NkEntryAppDataAutoRegister {
			/// @brief Enregistre la fonction de configuration dès la construction de l'objet statique.
			/// @param updater Fonction qui remplit le NkAppData avant le démarrage.
			explicit NkEntryAppDataAutoRegister(NkEntryAppDataUpdater updater) {
				NkSetEntryAppDataUpdater(updater);
			}
	};

	/**
	 * @fn NkEntryAppDataUpdaterSlot
	 * @brief Donne l'emplacement qui garde la fonction d'ajustement d'AppData.
	 * @return Une référence à l'emplacement, initialement nullptr.
	 */
	inline NkEntryAppDataUpdater &NkEntryAppDataUpdaterSlot() {
		static NkEntryAppDataUpdater sUpdater = nullptr;
		return sUpdater;
	}

	/**
	 * @fn NkEntryAppDataOverrideSlot
	 * @brief Donne l'emplacement qui garde l'AppData imposée par NkSetEntryAppData.
	 * @return Une référence à cet AppData.
	 */
	inline NkAppData &NkEntryAppDataOverrideSlot() {
		static NkAppData sData{};
		return sData;
	}

	/**
	 * @fn NkEntryHasAppDataOverrideSlot
	 * @brief Donne l'indicateur qui dit qu'une AppData a été imposée.
	 * @return Une référence à l'indicateur, initialement faux.
	 */
	inline nk_bool &NkEntryHasAppDataOverrideSlot() {
		static nk_bool sHasOverride = false;
		return sHasOverride;
	}

	/**
	 * @fn NkEntryRuntimeAppDataSlot
	 * @brief Donne l'emplacement de l'AppData effectivement utilisée par le runtime démarré.
	 * @return Une référence à cet AppData.
	 */
	inline NkAppData &NkEntryRuntimeAppDataSlot() {
		static NkAppData sRuntimeAppData{};
		return sRuntimeAppData;
	}

	/// @brief Pose la fonction qui remplit le NkAppData avant le démarrage.
	/// @param updater Fonction à appeler ; nullptr retire la précédente.
	inline void NkSetEntryAppDataUpdater(NkEntryAppDataUpdater updater) {
		NkEntryAppDataUpdaterSlot() = updater;
	}

	/**
	 * @fn NkRegisterEntryAppDataUpdater
	 * @brief Enregistre la fonction d'ajustement d'AppData ; équivalent de NkSetEntryAppDataUpdater.
	 * @param updater Fonction d'ajustement.
	 */
	inline void NkRegisterEntryAppDataUpdater(NkEntryAppDataUpdater updater) {
		NkSetEntryAppDataUpdater(updater);
	}

	/**
	 * @fn NkSetEntryAppData
	 * @brief Impose l'AppData de départ du runtime.
	 * @param data AppData à utiliser à la place de celle par défaut.
	 */
	inline void NkSetEntryAppData(const NkAppData &data) {
		NkEntryAppDataOverrideSlot() = data;
		NkEntryHasAppDataOverrideSlot() = true;
	}

	/**
	 * @fn NkClearEntryAppDataOverride
	 * @brief Retire l'AppData imposée par NkSetEntryAppData.
	 */
	inline void NkClearEntryAppDataOverride() {
		NkEntryHasAppDataOverrideSlot() = false;
	}

	/**
	 * @fn NkBuildEntryAppData
	 * @brief Construit l'AppData de départ : celle imposée, sinon celle par défaut, puis ajustée par la fonction
	 * d'ajustement.
	 * @param defaultAppName Nom d'application utilisé quand aucun nom n'a été imposé ; nullptr ou vide pour aucun.
	 * @return L'AppData à passer à NkInitialize.
	 */
	inline NkAppData NkBuildEntryAppData(const char *defaultAppName = nullptr) {
		const nk_bool hasOverride = NkEntryHasAppDataOverrideSlot();
		NkAppData data = hasOverride ? NkEntryAppDataOverrideSlot() : NkAppData{};
		if ((!hasOverride || data.appName.Empty()) && defaultAppName && defaultAppName[0] != '\0') {
			data.appName = defaultAppName;
		}

		NkEntryAppDataUpdater updater = NkEntryAppDataUpdaterSlot();
		if (updater) {
			updater(data);
		}
		return data;
	}

	/**
	 * @fn NkGetEntryRuntimeAppData
	 * @brief Donne l'AppData effectivement utilisée par le runtime démarré.
	 * @return L'AppData du runtime ; vide hors d'un runtime démarré.
	 */
	inline const NkAppData &NkGetEntryRuntimeAppData() {
		return NkEntryRuntimeAppDataSlot();
	}

	/**
	 * @fn NkApplyEntryAppName
	 * @brief Fixe le nom d'application de l'état : celui du runtime, sinon le nom de repli.
	 * @param state État de démarrage à compléter.
	 * @param fallbackAppName Nom de repli quand le runtime n'en a pas ; nullptr ou vide pour aucun.
	 */
	inline void NkApplyEntryAppName(NkEntryState &state, const char *fallbackAppName = nullptr) {
		const NkString &runtimeAppName = NkGetEntryRuntimeAppData().appName;
		if (!runtimeAppName.Empty()) {
			state.appName = runtimeAppName;
			return;
		}

		if (fallbackAppName && fallbackAppName[0] != '\0') {
			state.appName = fallbackAppName;
		}
	}

	/**
	 * @fn NkEntryRuntimeInit
	 * @brief Démarre le runtime pour un point d'entrée : initialise le système mémoire puis NKWindow.
	 * @param defaultAppName Nom d'application par défaut.
	 * @return true si NKWindow a démarré ; en cas d'échec, le système mémoire est arrêté et le résultat est false.
	 */
	inline nk_bool NkEntryRuntimeInit(const char *defaultAppName = nullptr) {
		memory::NkMemorySystem::Instance().Initialize(nullptr);

		const NkAppData appData = NkBuildEntryAppData(defaultAppName);
		NkEntryRuntimeAppDataSlot() = appData;
		if (!NkInitialize(appData)) {
			NkEntryRuntimeAppDataSlot() = NkAppData{};
			memory::NkMemorySystem::Instance().Shutdown(true);
			return false;
		}
		return true;
	}

	/**
	 * @fn NkEntryRuntimeShutdown
	 * @brief Arrête le runtime : ferme NKWindow (idempotent), puis vide le système mémoire et le GC global.
	 * @param reportLeaks true pour signaler les fuites mémoire.
	 */
	inline void NkEntryRuntimeShutdown(nk_bool reportLeaks = true) {
		// Ferme proprement le runtime fenêtre/événements (idempotent).
		NkClose();
		// Puis vide le système mémoire + GC global.
		memory::NkMemorySystem::Instance().Shutdown(reportLeaks);
		NkEntryRuntimeAppDataSlot() = NkAppData{};
	}

#if defined(NKENTSEU_PLATFORM_UWP)
	// API runtime exposée par l'entrypoint UWP (NkUWP.h) et utilisée
	// par le backend UWP dans NkUWPWindow/NkUWPEventSystem.
	/**
	 * @brief Dit si la CoreWindow UWP fournie par le runtime est prête.
	 * @return true si la CoreWindow existe (toujours false sans C++/WinRT).
	 */
	bool NkUWPIsCoreWindowReady();
	/**
	 * @brief Donne la poignée opaque de la CoreWindow, pour le dorsal UWP.
	 * @return La poignée ; nullptr sans C++/WinRT ou avant SetWindow.
	 */
	void *NkUWPGetCoreWindowHandle();
	/**
	 * @brief Traite les événements système en attente de la CoreWindow, sans bloquer.
	 * @note Sans effet sans C++/WinRT ou sans CoreWindow.
	 */
	void NkUWPPumpSystemEvents();
#endif

#if defined(NKENTSEU_PLATFORM_XBOX)
	// API runtime exposée par l'entrypoint Xbox (NkXbox.h) et utilisée
	// par le backend Xbox dans NkXboxWindow/NkXboxEventSystem.
	/**
	 * @brief Dit si la fenêtre native Xbox est connue (la première fenêtre active ou au premier plan est capturée au
	 * premier appel).
	 * @return true si une fenêtre native a été trouvée.
	 */
	bool NkXboxIsNativeWindowReady();
	/**
	 * @brief Donne la poignée opaque de la fenêtre native Xbox, capturée au premier appel.
	 * @return La poignée ; nullptr si aucune fenêtre n'est trouvée.
	 */
	void *NkXboxGetNativeWindowHandle();
	/**
	 * @brief Traite les messages Windows en attente (PeekMessage, TranslateMessage, DispatchMessage), sans bloquer.
	 */
	void NkXboxPumpSystemEvents();
#endif

} // namespace nkentseu

#ifndef NKENTSEU_INTERNAL_CONCAT_IMPL_
#define NKENTSEU_INTERNAL_CONCAT_IMPL_(a, b) a##b
#endif

#ifndef NKENTSEU_INTERNAL_CONCAT_
#define NKENTSEU_INTERNAL_CONCAT_(a, b) NKENTSEU_INTERNAL_CONCAT_IMPL_(a, b)
#endif

/**
 * @brief Macro utilitaire: enregistre un callback d'AppData avant l'entrée main.
 *
 * À placer dans le même .cpp que nkmain():
 *   static void ConfigureAppData(nkentseu::NkAppData& d) { ... }
 *   NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)
 */
#define NK_REGISTER_ENTRY_APPDATA_UPDATER(fn)                                                                          \
	namespace {                                                                                                        \
		const nkentseu::NkEntryAppDataAutoRegister NKENTSEU_INTERNAL_CONCAT_(gNkEntryAppDataAutoRegister_,             \
																			 __LINE__)(fn);                            \
	}

/**
 * @brief Définit AppData (1 seul paramètre) et enregistre automatiquement son updater.
 *
 * Exemple:
 *   nkentseu::NkAppData appData{};
 *   appData.appName = "Sandbox";
 *   appData.enableEventLogging = true;
 *   NKENTSEU_DEFINE_APP_DATA(appData);
 */
#define NKENTSEU_DEFINE_APP_DATA(appData)                                                                              \
	static void NKENTSEU_INTERNAL_CONCAT_(NkConfigureAppData_, __LINE__)(nkentseu::NkAppData & d) {                    \
		d = appData;                                                                                                   \
	}                                                                                                                  \
	NK_REGISTER_ENTRY_APPDATA_UPDATER(NKENTSEU_INTERNAL_CONCAT_(NkConfigureAppData_, __LINE__))

// Alias lisible (1 seul paramètre).
#define NKENTSEU_APP_DATA_DEFINED(appData) NKENTSEU_DEFINE_APP_DATA(appData)

// ---------------------------------------------------------------------------
// Prototype de la fonction utilisateur à implémenter
// ---------------------------------------------------------------------------

/**
 * @fn nkmain
 * @brief Fonction utilisateur à implémenter : le programme commence ici, appelée par le point d'entrée de la
 * plateforme.
 * @param state État de démarrage (arguments et poignées natives).
 * @return Le code de sortie du programme.
 */
int nkmain(const nkentseu::NkEntryState &state);
