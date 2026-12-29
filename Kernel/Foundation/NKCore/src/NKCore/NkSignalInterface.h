// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkSignalInterface.h
// =============================================================================
// Description :
//   LE SIGNAL ENTRE FILS : « j'ai du neuf a montrer ». Un fil qui ecrit ce que
//   l'interface lit pendant son dessin (la sortie d'un terminal, une ligne de
//   construction, la fin d'un tour d'IA) le dit ici ; la coquille de l'interface,
//   endormie, se reveille et rend une image.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_CORE_NKSIGNALINTERFACE_H__
#define __NKENTSEU_CORE_NKSIGNALINTERFACE_H__
// -----------------------------------------------------------------------------
// (22/12/2026, PLAN_GUI_A_LA_DEMANDE.md, etape 2)
//   Le rythme « a la demande » dort jusqu'au premier d'un geste, d'un reveil
//   date ou d'un SIGNAL. Le signal vient d'autres fils, de modules qui ne
//   connaissent pas la fenetre (terminal, NKConverse, projets de NKCode) : NKCore
//   est le seul module dont ils dependent TOUS, d'ou ce fichier ici.
//
// LE CONTRAT
//   - `NkNotifyInterface()` : sur de N'IMPORTE QUEL fil, sans verrou, sans
//     allocation. Il compte (`NkInterfaceSignalCount`), puis appelle le rappel pose.
//   - `NkSetInterfaceWakeCallback(callback, userData)` : la coquille y pose SON
//     reveil (Windows : `SetEvent` d'un evenement auto-rearme).
//
// ⚠️ LE RAPPEL DOIT REVEILLER UN OBJET DU NOYAU QUI GARDE LE SIGNAL (evenement
//    auto-rearme, eventfd), JAMAIS poser un booleen que l'attente lirait avant
//    de s'endormir : un signal tombe entre la lecture et l'attente serait perdu
//    jusqu'au delai (la contre-epreuve `signal-sans-noyau` de NKEditorKitTest).
//
// ⚠️ `userData` DOIT VIVRE AUTANT QUE LE PROCESSUS. Un fil peut avoir lu le rappel
//    juste avant qu'on le retire : il l'appellera encore une fois avec `userData`.
//    La coquille n'y met donc qu'un objet jamais detruit.
// -----------------------------------------------------------------------------

#include "NKCore/NkTypes.h"
#include "NKCore/NkAtomic.h"
// La contre-épreuve « <source>-muette » d'un producteur se lit par env::GetEnvVar du noyau, plus par getenv de
// <stdlib.h> (29/12/2026, jamais la bibliothèque standard).
#include "NKPlatform/NkEnv.h"

namespace nkentseu {

	// -------------------------------------------------------------------------
	// Le signal et le réveil
	// -------------------------------------------------------------------------

	/**
	 * @brief Le réveil posé par la coquille de l'interface.
	 *
	 * Appelé depuis n'importe quel fil : il doit être bref, sans verrou, et réveiller un objet du noyau
	 * qui garde le signal (voir l'avertissement en tête de fichier).
	 *
	 * @param userData La donnée passée à NkSetInterfaceWakeCallback.
	 */
	using NkInterfaceWakeCallback = void (*)(void *userData);

	namespace signalinterface {

		/**
		 * @brief L'état partagé du signal : un compteur et le réveil posé. Détail interne ; passer par les
		 *        fonctions NkNotifyInterface, NkInterfaceSignalCount et NkSetInterfaceWakeCallback.
		 */
		struct NkInterfaceSignalState {
				NkAtomic<uint64> count;						///< Nombre de signaux depuis le début du programme.
				NkAtomic<NkInterfaceWakeCallback> callback; ///< Réveil posé par la coquille (nul : aucun).
				NkAtomic<void *> userData;					///< Donnée rendue au réveil ; vit autant que le processus.
		};

		/**
		 * @brief L'unique état du signal pour tout le programme (les modules se lient en statique dans
		 *        l'exécutable, donc un seul exemplaire).
		 * @return Une référence vers l'état, créé au premier appel et jamais détruit avant la fin du programme.
		 */
		inline NkInterfaceSignalState &NkSignalState() noexcept {
			static NkInterfaceSignalState e;
			return e;
		}

	} // namespace signalinterface

	/**
	 * @brief Dit à l'interface qu'un autre fil a du neuf à montrer : compte le signal, puis appelle le réveil.
	 *
	 * Sûr depuis N'IMPORTE QUEL fil : ni verrou, ni allocation.
	 */
	inline void NkNotifyInterface() noexcept {
		signalinterface::NkInterfaceSignalState &e = signalinterface::NkSignalState();
		e.count.FetchAdd(1);

		const NkInterfaceWakeCallback r = e.callback.Load();
		if (r)
			r(e.userData.Load());
	}

	/**
	 * @brief Nombre de signaux reçus depuis le début du programme.
	 *
	 * La coquille le compare au compte vu à l'image d'avant : s'il a bougé, elle redessine.
	 *
	 * @return Le compte, qui ne fait que croître.
	 */
	inline uint64 NkInterfaceSignalCount() noexcept {
		return signalinterface::NkSignalState().count.Load();
	}

	// -------------------------------------------------------------------------
	// Les sources, pour le banc de latence
	// -------------------------------------------------------------------------

	/**
	 * @brief Les producteurs qui signalent l'interface.
	 *
	 * (22/12/2026, étape 5) LES SOURCES, pour le banc de latence : chaque producteur note l'instant de son dernier
	 * événement (sur SA propre horloge, `NkChrono::Now` en nanosecondes ; NKCore n'en a pas) AVANT de signaler. La
	 * coquille le lit avant chaque image (NK_TRACE_IMAGES) : de l'événement à la présentation, même quand le
	 * producteur est rendu muet par sa contre-épreuve (le témoin ne dépend pas du signal).
	 */
	enum NkSourceInterface : int32 {
		NK_SourceInterface_Pty = 0,		///< un terminal a recu une sortie (NkPty::NoterSortieRecue)
		NK_SourceInterface_Jenga = 1,	///< le Jenga embarque de NKCode a pousse une ligne (NkEmbeddedJenga::PushLine)
		NK_SourceInterface_Process = 2, ///< un programme lance par NKCode a ecrit une ligne (NkProcess::Push)
		NK_SourceInterface_AI = 3,		///< un tour d'IA est fini (NKConverse)
		NK_SourceInterface_Git = 4,		///< une commande git est finie (NkGitProc)
		NK_SourceInterface_Collab = 5,	///< la collaboration a recu du neuf (NkCollab)
		NK_SourceInterface_Count = 6	///< Nombre de sources (borne des tableaux, pas une source).
	};

	namespace signalinterface {

		/**
		 * @brief Le tableau des instants, une case par source (détail interne).
		 * @return Un tableau de NK_SourceInterface_Count cases, à zéro au départ, jamais détruit avant la fin.
		 */
		inline NkAtomic<int64> *NkSourceInstants() noexcept {
			static NkAtomic<int64> t[NK_SourceInterface_Count];
			return t;
		}

	} // namespace signalinterface

	/**
	 * @brief Note que le producteur `source` a du neuf à l'instant `instantNs`. À appeler AVANT NkNotifyInterface.
	 * @param source    Une valeur de NkSourceInterface ; hors bornes, l'appel est ignoré.
	 * @param instantNs Instant de l'événement, sur l'horloge du producteur, en nanosecondes.
	 */
	inline void NkRecordInterfaceSource(int32 source, int64 instantNs) noexcept {
		if (source >= 0 && source < NK_SourceInterface_Count)
			signalinterface::NkSourceInstants()[source].Store(instantNs);
	}

	/**
	 * @brief Instant du dernier événement noté pour `source`.
	 * @param source Une valeur de NkSourceInterface.
	 * @return L'instant en nanosecondes (horloge du producteur) ; 0 si aucun encore ou si `source` est hors bornes.
	 */
	inline int64 NkLastInterfaceSourceInstant(int32 source) noexcept {
		return (source >= 0 && source < NK_SourceInterface_Count) ? signalinterface::NkSourceInstants()[source].Load()
																  : 0;
	}

	/**
	 * @brief Contre-épreuve d'un producteur : vrai si `NK_CADENCE_MUTATION` vaut exactement « <source>-muette ».
	 *
	 * (22/12/2026, étape 5) Le producteur la lit UNE fois (`static const bool muette = NkIsSignalMuted("pty");`) et ne
	 * signale plus : le banc de latence de cette source doit alors rougir (la veille de 0,5 s ne passe pas le critère
	 * de 50 ms).
	 *
	 * @param source Nom court du producteur (« pty », « jenga »...) ; nul : faux.
	 * @return true si la variable désigne ce producteur, false sinon (variable absente comprise).
	 */
	inline bool NkIsSignalMuted(const char *source) noexcept {
		const char *m = env::GetEnvVar("NK_CADENCE_MUTATION");
		if (!m || !source)
			return false;
		usize i = 0;
		for (; source[i]; ++i)
			if (m[i] != source[i])
				return false;
		const char *suffix = "-muette";
		for (usize k = 0; suffix[k]; ++k)
			if (m[i + k] != suffix[k])
				return false;
		return m[i + 7] == '\0';
	}

	// -------------------------------------------------------------------------
	// Poser le réveil
	// -------------------------------------------------------------------------

	/**
	 * @brief Pose (ou retire, avec `nullptr`) le réveil de la coquille.
	 *
	 * La donnée est écrite d'abord, le rappel ensuite : un fil qui voit le rappel voit sa donnée.
	 *
	 * @param callback Le réveil ; nul : le retire (un fil qui l'a déjà lu peut l'appeler encore une fois).
	 * @param userData Donnée rendue au réveil ; elle doit vivre autant que le processus.
	 */
	inline void NkSetInterfaceWakeCallback(NkInterfaceWakeCallback callback, void *userData) noexcept {
		signalinterface::NkInterfaceSignalState &e = signalinterface::NkSignalState();
		if (!callback) {
			e.callback.Store(nullptr);
			return;
		}
		e.userData.Store(userData);
		e.callback.Store(callback);
	}

} // namespace nkentseu

#endif // __NKENTSEU_CORE_NKSIGNALINTERFACE_H__
