// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// -----------------------------------------------------------------------------
// @File    Kernel/Foundation/NKCore/src/NKCore/NkSignalInterface.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @Brief   LE SIGNAL ENTRE FILS : « j'ai du neuf a montrer ». Un fil qui ecrit
//          ce que l'interface lit pendant son dessin (la sortie d'un terminal,
//          une ligne de construction, la fin d'un tour d'IA) le dit ici ; la
//          coquille de l'interface, endormie, se reveille et rend une image.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// (22/12/2026, PLAN_GUI_A_LA_DEMANDE.md, etape 2)
//   Le rythme « a la demande » dort jusqu'au premier d'un geste, d'un reveil
//   date ou d'un SIGNAL. Le signal vient d'autres fils, de modules qui ne
//   connaissent pas la fenetre (terminal, NKConverse, projets de NKCode) : NKCore
//   est le seul module dont ils dependent TOUS, d'ou ce fichier ici.
//
// LE CONTRAT
//   - `NkNotifyInterface()` : sur de N'IMPORTE QUEL fil, sans verrou, sans
//     allocation. Il compte (`NkInterfaceSignalCount`), puis appelle le rappel pose.
//   - `NkSetInterfaceWakeCallback(rappel, donnee)` : la coquille y pose SON
//     reveil (Windows : `SetEvent` d'un evenement auto-rearme).
//
// ⚠️ LE RAPPEL DOIT REVEILLER UN OBJET DU NOYAU QUI GARDE LE SIGNAL (evenement
//    auto-rearme, eventfd), JAMAIS poser un booleen que l'attente lirait avant
//    de s'endormir : un signal tombe entre la lecture et l'attente serait perdu
//    jusqu'au delai (la contre-epreuve `signal-sans-noyau` de NKEditorKitTest).
//
// ⚠️ `donnee` DOIT VIVRE AUTANT QUE LE PROCESSUS. Un fil peut avoir lu le rappel
//    juste avant qu'on le retire : il l'appellera encore une fois avec `donnee`.
//    La coquille n'y met donc qu'un objet jamais detruit.
// -----------------------------------------------------------------------------

#include "NKCore/NkTypes.h"
#include "NKCore/NkAtomic.h"
#include <stdlib.h> // getenv : la contre-epreuve « <source>-muette » d'un producteur, lue une fois par source

namespace nkentseu {

	/// Le reveil pose par la coquille. Appele depuis n'importe quel fil : bref, sans verrou.
	using NkInterfaceWakeCallback = void (*)(void *userData);

	namespace signalinterface {
		struct NkInterfaceSignalState {
				NkAtomic<uint64> count;
				NkAtomic<NkInterfaceWakeCallback> callback;
				NkAtomic<void *> userData;
		};
		/// Un seul etat par programme (les modules se lient en statique dans l'executable).
		inline NkInterfaceSignalState &NkSignalState() noexcept {
			static NkInterfaceSignalState e;
			return e;
		}
	} // namespace signalinterface

	/// Un autre fil a du neuf a montrer : reveille l'interface. Sur de tout fil.
	inline void NkNotifyInterface() noexcept {
		signalinterface::NkInterfaceSignalState &e = signalinterface::NkSignalState();
		e.count.FetchAdd(1);
		const NkInterfaceWakeCallback r = e.callback.Load();
		if (r)
			r(e.userData.Load());
	}

	/// Le nombre de signaux depuis le debut du programme. La coquille compare au compte vu a l'image d'avant.
	inline uint64 NkInterfaceSignalCount() noexcept {
		return signalinterface::NkSignalState().count.Load();
	}

	/// (22/12/2026, etape 5) LES SOURCES, pour le banc de latence : chaque producteur note l'instant de son dernier
	/// evenement (sur SA propre horloge, `NkChrono::Now` en nanosecondes ; NKCore n'en a pas) AVANT de signaler. La
	/// coquille le lit avant chaque image (NK_TRACE_IMAGES) : de l'evenement a la presentation, meme quand le
	/// producteur est rendu muet par sa contre-epreuve (le temoin ne depend pas du signal).
	enum NkSourceInterface : int32 {
		NK_SourceInterface_Pty = 0,	   ///< un terminal a recu une sortie (NkPty::NoterSortieRecue)
		NK_SourceInterface_Jenga = 1,	   ///< le Jenga embarque de NKCode a pousse une ligne (NkEmbeddedJenga::PushLine)
		NK_SourceInterface_Process = 2, ///< un programme lance par NKCode a ecrit une ligne (NkProcess::Push)
		NK_SourceInterface_AI = 3,		   ///< un tour d'IA est fini (NKConverse)
		NK_SourceInterface_Git = 4,	   ///< une commande git est finie (NkGitProc)
		NK_SourceInterface_Collab = 5,	   ///< la collaboration a recu du neuf (NkCollab)
		NK_SourceInterface_Count = 6
	};

	namespace signalinterface {
		inline NkAtomic<int64> *NkSourceInstants() noexcept {
			static NkAtomic<int64> t[NK_SourceInterface_Count];
			return t;
		}
	} // namespace signalinterface

	/// Le producteur `source` a du neuf a l'instant `instantNs` (sa propre horloge, en nanosecondes).
	inline void NkRecordInterfaceSource(int32 source, int64 instantNs) noexcept {
		if (source >= 0 && source < NK_SourceInterface_Count)
			signalinterface::NkSourceInstants()[source].Store(instantNs);
	}

	/// L'instant du dernier evenement de `source` (0 : aucun encore).
	inline int64 NkLastInterfaceSourceInstant(int32 source) noexcept {
		return (source >= 0 && source < NK_SourceInterface_Count) ? signalinterface::NkSourceInstants()[source].Load() : 0;
	}

	/// (22/12/2026, etape 5) La contre-epreuve d'un producteur : `NK_CADENCE_MUTATION` vaut-il « <source>-muette » ?
	/// Le producteur la lit UNE fois (`static const bool muette = NkIsSignalMuted("pty");`) et ne signale plus : le banc
	/// de latence de cette source doit alors rougir (la veille de 0,5 s ne passe pas le critere de 50 ms).
	inline bool NkIsSignalMuted(const char *source) noexcept {
		const char *m = getenv("NK_CADENCE_MUTATION");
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

	/// Pose (ou retire, avec `nullptr`) le reveil de la coquille. `donnee` d'abord, le rappel ensuite : un fil
	/// qui voit le rappel voit sa donnee.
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
