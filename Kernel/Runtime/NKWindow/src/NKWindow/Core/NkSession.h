/**
 * @file NkSession.h
 * @brief Réouverture après un redémarrage du PC : fin de session annoncée à l'application et relance demandée au
 *        système.
 * @details LA REOUVERTURE APRES UN REDEMARRAGE DU PC (decision de Rodolf, 07/11/2026 :
 *          « le lancement de toutes les fenetres fermees a la fermeture du systeme, qui n'ont
 *          pas ete fermees manuellement, comme VS Code »).
 *
 *          Ce service ne sait PAS ce que chaque application garde ouvert : il sait seulement
 *            1. dire a l'application que le SYSTEME met fin a la session (et non l'utilisateur
 *               qui ferme une fenetre) : un rappel, appele une fois, de facon synchrone, avant
 *               que le processus soit tue -- c'est l'instant d'ecrire la memoire ;
 *            2. demander au systeme de relancer l'application apres le redemarrage, avec
 *               l'argument `--reouvrir-session` ;
 *            3. reconnaitre cet argument au lancement.
 *          Aucun type du systeme dans cette interface. Une fenetre fermee a la main ne revient
 *          jamais : c'est la memoire de l'application qui le garantit (elle ne l'inscrit pas, ou
 *          la desinscrit a la fermeture) ; ce service ne la rouvre pas lui-meme.
 *
 *          TROIS CHOIX (NkSessionReopen) :
 *            NK_SessionReopen_Restart : le systeme relance l'application ; un lancement ordinaire (double-clic)
 *                            ne reprend rien ;
 *            NK_SessionReopen_Double_Click  : aucune relance par le systeme ; un lancement ordinaire reprend ;
 *            Aucun         : ni l'un ni l'autre (l'application s'ouvre vide, ou sur le chemin demande).
 *          Le choix est celui de l'application (son reglage) ; ce service l'applique cote systeme.
 *
 *          PLATEFORMES
 *            Windows : WM_QUERYENDSESSION / WM_ENDSESSION (NkWin32EventSystem.cpp) et
 *                      RegisterApplicationRestart. N'ACTIVE AUCUN REGLAGE de Windows : si la personne
 *                      a coupe « Redemarrer les applications » (Parametres > Comptes > Options de
 *                      connexion), Windows ne relance rien -- `SystemRelaunchActive()` le dit.
 *            Autres  : repli qui compile : le rappel n'est jamais appele par le systeme, aucune relance
 *                      n'est inscrite (`Activer` rend false pour NK_SessionReopen_Restart), le reste fonctionne.
 * @ingroup NKWindow
 * @note Explication détaillée : Docs/reference/fr/NKWindow/NkSession.md.
 * @note Le service ne sait pas ce que chaque application garde ouvert : il annonce la fin de session, inscrit la
 *       relance et reconnaît l'argument --reouvrir-session ; la mémoire de l'application garantit qu'une fenêtre fermée à la
 *       main ne revient pas.
 * @note Windows : WM_QUERYENDSESSION, WM_ENDSESSION et RegisterApplicationRestart ; aucun réglage de Windows n'est
 *       activé (voir SystemRelaunchActive). Ailleurs : repli qui compile, le rappel n'est jamais appelé par le système.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKSESSION_H__
#define __NKENTSEU_NKWINDOW_NKSESSION_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {

	/**
	 * @enum NkSessionReopen
	 * @brief Choix de réouverture après un redémarrage, réglage de l'application appliqué côté système.
	 * @note Restart : le système relance l'application, un lancement ordinaire ne reprend rien. Double_Click : aucune
	 * relance par le système, un lancement ordinaire reprend. None : ni l'un ni l'autre.
	 * @ingroup NKWindow
	 */
	enum class NkSessionReopen : int32 {
		NK_SessionReopen_Restart = 0, ///< Le système relance l'application ; un lancement ordinaire ne reprend rien.
		NK_SessionReopen_Double_Click = 1, ///< Aucune relance par le système ; un lancement ordinaire reprend.
		NK_SessionReopen_None = 2 ///< Ni relance ni reprise.
	};

	/**
	 * @class NkSession
	 * @brief Service de fin de session et de relance après redémarrage, sans aucun type du système dans son interface.
	 * @ingroup NKWindow
	 */
	class NkSession {
		public:
			/**
			 * @typedef Callback
			 * @brief Rappel de fin de session, appelé une fois et de façon synchrone avant que le processus soit tué.
			 * @param user Valeur donnée à OnSessionEnd.
			 */
			using Callback = void (*)(void *user);

			/**
			 * @fn ArgumentRelaunch
			 * @brief Donne l'argument que le système passe à l'application relancée.
			 * @return L'argument (--reouvrir-session).
			 */
			static const char *ArgumentRelaunch();

			/**
			 * @fn Enable
			 * @brief Applique le choix de réouverture côté système.
			 * @param mode Restart inscrit la relance ; les deux autres choix la retirent.
			 * @return true si le système a accepté (toujours true pour Double_Click et None).
			 */
			static bool Enable(NkSessionReopen mode);
			/**
			 * @fn Mode
			 * @brief Donne le choix de réouverture appliqué.
			 * @return Le choix courant.
			 */
			static NkSessionReopen Mode();

			/**
			 * @fn OnSessionEnd
			 * @brief Pose le rappel de fin de session, appelé une fois et de façon synchrone quand le système met fin à
			 * la session.
			 * @param callback Rappel à appeler ; un seul rappel existe, le dernier remplace le précédent.
			 * @param user Valeur transmise au rappel.
			 */
			static void OnSessionEnd(Callback callback, void *user);

			/**
			 * @fn SessionEndAnnounced
			 * @brief Dit si le système a déjà mis fin à la session.
			 * @return true dès que le rappel a été appelé.
			 */
			static bool SessionEndAnnounced();

			/**
			 * @fn LaunchedBySystem
			 * @brief Dit si le lancement vient d'une relance du système.
			 * @param argc Nombre d'arguments.
			 * @param argv Arguments du lancement.
			 * @return true si les arguments portent --reouvrir-session.
			 */
			static bool LaunchedBySystem(int argc, const char *const *argv);

			/**
			 * @fn SystemRelaunchActive
			 * @brief Dit si le réglage « Redémarrer les applications » est activé pour cette personne (lecture seule du
			 * registre, jamais modifié).
			 * @param known Mis à false quand le système ne sait pas le dire ; peut être nullptr.
			 * @return true si la relance est active ; false sous les autres systèmes.
			 */
			static bool SystemRelaunchActive(bool *known = nullptr);

			// ── Appeles par les dorsaux de plateforme (jamais par les applications) ──
			/**
			 * @fn NotifyRequest
			 * @brief Appelée par les dorsaux : le système demande si la session peut finir.
			 * @return Toujours true : NKWindow ne s'y oppose jamais.
			 * @note Réservée aux dorsaux de plateforme, jamais aux applications.
			 */
			static bool NotifyRequest();
			/**
			 * @fn NotifyEnd
			 * @brief Appelée par les dorsaux : le système annonce la fin de session.
			 * @param real true si la fin de session aura bien lieu.
			 * @note Réservée aux dorsaux de plateforme, jamais aux applications.
			 */
			static void NotifyEnd(
				bool real); // pas : le rappel de l application peut tout faire, et tirerait std::terminate (libstdc++)
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKSESSION_H__
