/**
 * @file NkSystemPump.h
 * @brief (25/12/2026) POMPER LES ÉVÉNEMENTS DU SYSTÈME PENDANT UN LONG CHARGEMENT.
 * @details Sur Android, le fil du jeu est AUSSI celui qui sert la file d'événements de l'activité (touchers, cycle de vie).
 *          Pendant le chargement (nuanceurs, ciel, éclairage indirect, lieu), il ne la servait plus : un toucher attendait
 *          plus de 5 s et Android déclarait « l'application ne répond pas » (le téléphone de Rodolf, 25/12). Le chargement
 *          appelle donc NkPumpSystemEvents() entre ses tranches de travail, au plus une fois toutes les 15 ms. Elle garde
 *          Android vivant SANS RIEN REMETTRE AU JEU, qui est en chantier : les commandes du cycle de vie (fenêtre, taille,
 *          focus) sont notées et rejouées par le premier tour de la boucle ; les touchers sont consommés et comptés, jamais
 *          remis ; les touches rendues au système (volume, retour). Ailleurs qu'Android, ou depuis un autre fil que celui de la
 *          fenêtre : sans effet. L'IMAGE DE CHARGEMENT : le dorsal graphique pose un rappel pendant son chargement
 *          (NkSetLoadingFrameCallback). La pompe l'appelle quand la fenêtre native change de taille (rotation, mise à l'échelle
 *          de l'écran) et toutes les secondes (250 ms au départ : sur un appareil saturé, chaque échange bloquait le chargement
 *          ; le dorsal échange donc aussi sans attendre la synchronisation verticale pendant le chargement). L'image de
 *          chargement suit la vraie taille de l'écran. Sans cela, le tampon d'avant restait affiché, rogné (la moitié haute de
 *          l'écran en bleu, le reste noir). Pendant que le rappel est posé, l'attente du pool de fils (NkThreadPool::Join) pompe
 *          aussi. Le rappel retiré (nullptr), la pompe écrit au journal le plus long trou entre deux pompes du chargement et ses
 *          deux lieux, les touchers consommés, et les événements remis au jeu avant sa boucle. Contre-épreuves sur l'appareil
 *          (lues une fois) : `setprop debug.nkwindow.mutation sanspompe` (la pompe ne fait rien), `setprop
 *          debug.nkwindow.mutation sansreprise` (la pompe ne rappelle jamais l'image de chargement), `setprop
 *          debug.nkwindow.mutation pompedirecte` (la pompe remet les événements au jeu pendant le chargement).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKSYSTEMPUMP_H__
#define __NKENTSEU_NKWINDOW_NKSYSTEMPUMP_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	/// @brief Lit et met en file les événements du système en attente (Android, fil de la fenêtre) ; `lieu` (texte
	/// constant) nomme l'appelant dans le bilan du chargement. Au plus une lecture toutes les 15 ms.
	void NkPumpSystemEvents(const char *lieu = nullptr) noexcept;

	/// @brief Le rappel de l'image de chargement : `nativeWindow` (ANativeWindow* sur Android) et sa taille actuelle.
	using NkLoadingFrameCallback = void (*)(void *userData, void *nativeWindow, int32 width, int32 height);

	/// @brief Pose le rappel (début du chargement) ou le retire (nullptr : fin du chargement, bilan au journal).
	void NkSetLoadingFrameCallback(NkLoadingFrameCallback callback, void *userData) noexcept;

	/// @brief Vrai entre la pose et le retrait du rappel.
	bool NkLoadingInProgress() noexcept;
} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKSYSTEMPUMP_H__
