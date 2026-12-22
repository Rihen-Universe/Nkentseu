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
//   - `NkSignalerInterface()` : sur de N'IMPORTE QUEL fil, sans verrou, sans
//     allocation. Il compte (`NkSignauxInterface`), puis appelle le rappel pose.
//   - `NkPoserRappelSignalInterface(rappel, donnee)` : la coquille y pose SON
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
	using NkRappelSignalInterface = void (*)(void *donnee);

	namespace signalinterface {
		struct NkEtatSignalInterface {
				NkAtomic<uint64> compte;
				NkAtomic<NkRappelSignalInterface> rappel;
				NkAtomic<void *> donnee;
		};
		/// Un seul etat par programme (les modules se lient en statique dans l'executable).
		inline NkEtatSignalInterface &NkEtat() noexcept {
			static NkEtatSignalInterface e;
			return e;
		}
	} // namespace signalinterface

	/// Un autre fil a du neuf a montrer : reveille l'interface. Sur de tout fil.
	inline void NkSignalerInterface() noexcept {
		signalinterface::NkEtatSignalInterface &e = signalinterface::NkEtat();
		e.compte.FetchAdd(1);
		const NkRappelSignalInterface r = e.rappel.Load();
		if (r)
			r(e.donnee.Load());
	}

	/// Le nombre de signaux depuis le debut du programme. La coquille compare au compte vu a l'image d'avant.
	inline uint64 NkSignauxInterface() noexcept {
		return signalinterface::NkEtat().compte.Load();
	}

	/// (22/12/2026, etape 5) LES SOURCES, pour le banc de latence : chaque producteur note l'instant de son dernier
	/// evenement (sur SA propre horloge, `NkChrono::Now` en nanosecondes ; NKCore n'en a pas) AVANT de signaler. La
	/// coquille le lit avant chaque image (NK_TRACE_IMAGES) : de l'evenement a la presentation, meme quand le
	/// producteur est rendu muet par sa contre-epreuve (le temoin ne depend pas du signal).
	enum NkSourceInterface : int32 {
		NkSourcePty = 0,	   ///< un terminal a recu une sortie (NkPty::NoterSortieRecue)
		NkSourceJenga = 1,	   ///< le Jenga embarque de NKCode a pousse une ligne (NkEmbeddedJenga::PushLine)
		NkSourceProcessus = 2, ///< un programme lance par NKCode a ecrit une ligne (NkProcess::Push)
		NkSourceIA = 3,		   ///< un tour d'IA est fini (NKConverse)
		NkSourceGit = 4,	   ///< une commande git est finie (NkGitProc)
		NkSourceCollab = 5,	   ///< la collaboration a recu du neuf (NkCollab)
		NkSourceNombre = 6
	};

	namespace signalinterface {
		inline NkAtomic<int64> *NkInstantsSources() noexcept {
			static NkAtomic<int64> t[NkSourceNombre];
			return t;
		}
	} // namespace signalinterface

	/// Le producteur `source` a du neuf a l'instant `instantNs` (sa propre horloge, en nanosecondes).
	inline void NkNoterSourceInterface(int32 source, int64 instantNs) noexcept {
		if (source >= 0 && source < NkSourceNombre)
			signalinterface::NkInstantsSources()[source].Store(instantNs);
	}

	/// L'instant du dernier evenement de `source` (0 : aucun encore).
	inline int64 NkDerniereSourceInterface(int32 source) noexcept {
		return (source >= 0 && source < NkSourceNombre) ? signalinterface::NkInstantsSources()[source].Load() : 0;
	}

	/// (22/12/2026, etape 5) La contre-epreuve d'un producteur : `NK_CADENCE_MUTATION` vaut-il « <source>-muette » ?
	/// Le producteur la lit UNE fois (`static const bool muette = NkSignalMuette("pty");`) et ne signale plus : le banc
	/// de latence de cette source doit alors rougir (la veille de 0,5 s ne passe pas le critere de 50 ms).
	inline bool NkSignalMuette(const char *source) noexcept {
		const char *m = getenv("NK_CADENCE_MUTATION");
		if (!m || !source)
			return false;
		usize i = 0;
		for (; source[i]; ++i)
			if (m[i] != source[i])
				return false;
		const char *suite = "-muette";
		for (usize k = 0; suite[k]; ++k)
			if (m[i + k] != suite[k])
				return false;
		return m[i + 7] == '\0';
	}

	/// Pose (ou retire, avec `nullptr`) le reveil de la coquille. `donnee` d'abord, le rappel ensuite : un fil
	/// qui voit le rappel voit sa donnee.
	inline void NkPoserRappelSignalInterface(NkRappelSignalInterface rappel, void *donnee) noexcept {
		signalinterface::NkEtatSignalInterface &e = signalinterface::NkEtat();
		if (!rappel) {
			e.rappel.Store(nullptr);
			return;
		}
		e.donnee.Store(donnee);
		e.rappel.Store(rappel);
	}

} // namespace nkentseu
