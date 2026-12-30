/**
 * @file NkCrash.h
 * @brief Prévenir la personne quand l'application plante : compagnon de surveillance, rapport et fenêtre d'alerte.
 * @details PREVENIR LA PERSONNE QUAND L'APPLICATION PLANTE (08/12/2026 : l'utilisateur doit etre signale
 *          lorsqu'une application ou un editeur plante).
 *
 *          Un COMPAGNON est lance d'avance : le meme executable, avec `--nk-vigie`. Il attend la fin du processus
 *          et lit son code de sortie, donc il voit aussi ce qu'aucun filtre d'exception n'attrape (arret de securite,
 *          corruption du tas). Quand l'application connait son malheur (filtre d'exception, abort, corruption du
 *          tas), elle depose le code et l'adresse du contexte dans une section partagee, puis attend quelques
 *          secondes que le compagnon ait lu la pile de l'EXTERIEUR : le processus malade n'alloue rien.
 *
 *          Le compagnon ecrit un rapport (dossier `Rihen\plantages` des donnees locales), PUIS ouvre une petite
 *          fenetre : application, heure, cause, et quatre boutons. Rien ne part par le reseau, aucun vidage memoire.
 *
 *          REGLAGES (variables d'environnement)
 *            NK_SANS_VIGIE=1          : rien du tout (retour arriere sans reconstruire).
 *            NK_PLANTAGES_DOSSIER     : remplace le dossier des rapports ; autorise `--essai-plantage=...`.
 *            NK_FENETRE_CACHEE=1      : sans NK_PLANTAGES_DOSSIER, `Activer` ne fait rien ; avec, aucune fenetre.
 *
 *          Hors Windows : des replis vides (la prise en charge Linux viendra apres).
 * @ingroup NKWindow
 * @note Explication détaillée : Docs/reference/fr/NKWindow/NkCrash.md.
 * @note Le compagnon est le même exécutable lancé avec --nk-vigie ; il lit le code de sortie et la pile de l'extérieur.
 *       Rien ne part par le réseau, aucun vidage mémoire.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKCRASH_H__
#define __NKENTSEU_NKWINDOW_NKCRASH_H__

namespace nkentseu {

	// La section partagee entre l'application et son compagnon (interne : seul NkCrash*.cpp la lit).
	// Types de base seulement : `long` est le LONG de Windows, `unsigned long long` son ULONGLONG.
	/**
	 * @struct NkCrashShared
	 * @brief Section partagée entre l'application et son compagnon de surveillance : code, contexte et état de l'arrêt.
	 * @note Interne : seuls NkCrash*.cpp la lisent. Types de base seulement (long est le LONG de Windows, unsigned long
	 * long son ULONGLONG).
	 * @ingroup NKWindow
	 */
	struct NkCrashShared {
			unsigned int magic; ///< Marque de validité de la section.
			unsigned int pid; ///< Identifiant du processus surveillé.
			volatile long request;	  ///< 1 : le processus malade a depose code et contexte
			volatile long closing;	  ///< 1 : l'application s'arrete deja
			volatile long sessionEnd; ///< 1 : le systeme met fin a la session
			volatile long trial;	  ///< 1 : lance avec --essai-plantage (le filtre termine lui-meme le processus)
			unsigned int code; ///< Code de l'exception.
			unsigned int thread; ///< Identifiant du fil en faute.
			unsigned long long context;	  ///< adresse d'un CONTEXT dans le processus malade
			unsigned long long exception; ///< adresse d'un EXCEPTION_RECORD
			unsigned int durationActivateUs; ///< Durée de l'activation, en microsecondes.
			volatile long notesN; ///< Nombre de notes déposées.
			char name[64]; ///< Nom de l'application.
			char version[32]; ///< Version de l'application.
			wchar_t relaunch[512]; ///< Ligne de commande de relance.
			wchar_t sentence[256]; ///< la phrase de fin de fenetre donnee par l'application (vide : phrase generale)
			wchar_t command[1024]; ///< Ligne de commande du processus.
			char notes[8][64]; ///< Notes de l'application (8 au plus, 63 caractères chacune).
	};

	/**
	 * @fn NkCrashSentinel
	 * @brief Corps du compagnon (NkCrashSentinel.cpp) : reconnaît la ligne de commande d'un compagnon et joue son rôle.
	 * @param code Reçoit le code de sortie à rendre quand le processus est le compagnon.
	 * @return true si la ligne de commande est celle d'un compagnon.
	 */
	bool NkCrashSentinel(int *code);

	/**
	 * @class NkCrash
	 * @brief Prévient la personne quand l'application plante : un compagnon lancé d'avance lit la fin du processus,
	 * écrit un rapport puis ouvre une fenêtre d'alerte.
	 * @note Réglages par variables d'environnement : NK_SANS_VIGIE=1 (rien du tout), NK_PLANTAGES_DOSSIER (remplace le
	 * dossier des rapports et autorise --essai-plantage=...), NK_FENETRE_CACHEE=1 (sans NK_PLANTAGES_DOSSIER, Enable ne
	 * fait rien ; avec, aucune fenêtre).
	 * @note Hors Windows : des replis vides.
	 * @ingroup NKWindow
	 */
	class NkCrash {
		public:
			/**
			 * @fn IsCompanion
			 * @brief Dit si ce processus est le compagnon (argument --nk-vigie) ; à appeler au tout début du point
			 * d'entrée.
			 * @param code Reçoit le code de sortie à rendre quand le processus est le compagnon (qui a alors tout
			 * fait).
			 * @return true si ce processus est le compagnon.
			 */
			static bool IsCompanion(int *code);

			/**
			 * @fn Enable
			 * @brief Lance le compagnon et installe la capture des plantages.
			 * @param name Nom de l'application, écrit dans le rapport.
			 * @param version Version de l'application, écrite dans le rapport.
			 * @param sentence Dernière phrase de la fenêtre d'alerte, propre à l'application (255 caractères au plus) ;
			 * nullptr : phrase générale.
			 * @note Sans effet si NK_SANS_VIGIE=1, sous débogueur, ou en mode caché sans NK_PLANTAGES_DOSSIER. Lit
			 * aussi --essai-plantage=nul|pile|tas|abort|fil|fastfail (essais), seulement si NK_PLANTAGES_DOSSIER est
			 * posée.
			 * @note Le noyau ne connaît le nom d'aucune application.
			 */
			static void Enable(const char *name, const char *version, const wchar_t *sentence = nullptr);

			/**
			 * @fn SetRelaunch
			 * @brief Fixe les arguments (après le chemin de l'exécutable) avec lesquels le bouton Rouvrir relance
			 * l'application.
			 * @param args Arguments de relance ; à défaut, les arguments d'origine moins --essai-plantage.
			 */
			static void SetRelaunch(const char *args);

			/**
			 * @fn Record
			 * @brief Pose un repère dans le rapport (par exemple « scène ouverte »).
			 * @param labelConstant Littéral court de 63 caractères au plus.
			 */
			static void Record(const char *labelConstant);

			/**
			 * @fn ClosingInProgress
			 * @brief Signale que l'application commence à s'arrêter : un plantage ensuite donne un rapport, sans
			 * fenêtre.
			 */
			static void ClosingInProgress();

			/**
			 * @fn SessionEnd
			 * @brief Signale que le système met fin à la session : l'arrêt qui suit n'est pas un plantage.
			 */
			static void SessionEnd();
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKCRASH_H__
