/**
 * @file NkWindowIdentity.h
 * @brief Identité d'une application auprès de l'OS (AUMID sous Windows) : calcul, déclaration et pose.
 * @details L'IDENTITE D'UNE APPLICATION AUPRES DE L'OS
 *
 *          POURQUOI (2026-10-02, Rihen) : « je lance NKCode et Unkeny mais les deux
 *          icones se superposent, pourtant ce n'est pas la meme application ». La barre
 *          des taches de Windows REGROUPE les fenetres par AppUserModelID (AUMID). Le
 *          dorsal Win32 posait le MEME identifiant, `Rihen.Nkentseu.Pong`, dans TOUS les
 *          processus (un reste du jour ou Pong etait la seule application installee) :
 *          pour Windows, NKCode, UnkenyEditor, Nogee... etaient une seule application,
 *          donc un seul bouton, une seule icone (celle du premier lance).
 *
 *          LA REGLE, par ordre de priorite :
 *            1. la variable d'environnement `NkAppUserModelID` (installations
 *               multi-versions, deja promise par l'ancien code : elle reste) ;
 *            2. l'identifiant DECLARE par l'application (`NkWindowDeclareIdentity`),
 *               avant sa premiere fenetre ;
 *            3. sinon `Rihen.Nkentseu.<NomDeL'exe>` : deux executables distincts ont
 *               donc TOUJOURS deux identites distinctes, sans qu'aucune application
 *               n'ait rien a ecrire. (Pong.exe garde `Rihen.Nkentseu.Pong`.)
 *
 *          Hors Windows, l'identite est calculee de la meme facon (elle sert aux bancs
 *          et aux plateformes qui en auront l'usage : `app_id` Wayland, WM_CLASS X11) ;
 *          seul Win32 la POSE aujourd'hui.
 *
 *          (19/11/2026, NKCode 1.7.0) Repris du commit c17d825d (branche famille/maj-capture-aumid), la partie
 *          identite SEULE, par copie relue (le .cpp sans la bibliotheque standard). Rodolf : NKCraft se rangeait sous
 *          l'icone epinglee de NKCode. NK_DIRE_AUMID=1 : la fenetre Win32 dit l'identifiant que Windows tient.
 * @ingroup NKWindow
 * @note Explication détaillée : Docs/reference/fr/NKWindow/NkWindowIdentity.md.
 * @note Exemple compilé : Docs/exemples/Runtime/NKWindow/identite.cpp.
 * @note Priorité : variable d'environnement NkAppUserModelID, puis identifiant déclaré, puis Rihen.Nkentseu.<nom de
 *       l'exécutable>.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWINDOWIDENTITY_H__
#define __NKENTSEU_NKWINDOW_NKWINDOWIDENTITY_H__

#include "NKContainers/String/NkString.h"

namespace nkentseu {

	/**
	 * @fn NkWindowDeclareIdentity
	 * @brief Déclare l'identifiant de l'application (AUMID sous Windows).
	 * @param identifier Identifiant voulu ; nullptr ou vide pour revenir au calcul par défaut.
	 * @note À appeler avant la première fenêtre : l'OS lit l'identifiant du processus quand la fenêtre apparaît.
	 */
	void NkWindowDeclareIdentity(const char *identifier) noexcept;

	/**
	 * @fn NkWindowExecutableName
	 * @brief Donne le nom de l'exécutable de ce processus, sans dossier ni extension (par exemple UnkenyEditor,
	 * NKCode).
	 * @return Le nom, ou une chaîne vide si l'OS ne le dit pas.
	 */
	NkString NkWindowExecutableName() noexcept;

	/**
	 * @fn NkWindowIdentitySegment
	 * @brief Convertit un nom quelconque en segment d'AUMID : lettres, chiffres, '.' et '-' sont gardés, le reste
	 * devient '-', 64 caractères au plus.
	 * @param name Nom à convertir.
	 * @return Le segment obtenu.
	 */
	NkString NkWindowIdentitySegment(const char *name) noexcept;

	/**
	 * @fn NkWindowIdentityForExecutable
	 * @brief Calcule l'identifiant par défaut d'un exécutable : Rihen.Nkentseu.<segment>.
	 * @param nameExecutable Nom de l'exécutable.
	 * @return L'identifiant par défaut.
	 * @note Fonction pure : c'est elle que le banc compare pour deux noms.
	 */
	NkString NkWindowIdentityForExecutable(const char *nameExecutable) noexcept;

	/**
	 * @fn NkWindowComputedIdentity
	 * @brief Calcule l'identifiant que ce processus prendra, par priorité : environnement, puis déclaré, puis
	 * exécutable.
	 * @return L'identifiant calculé.
	 */
	NkString NkWindowComputedIdentity() noexcept;

	/**
	 * @fn NkWindowApplyIdentity
	 * @brief Pose l'identifiant calculé auprès de l'OS, une seule fois par processus (les appels suivants ne font
	 * rien).
	 * @return true si l'OS l'a accepté.
	 * @note Sans objet hors Windows : rend true.
	 */
	bool NkWindowApplyIdentity() noexcept;

	/**
	 * @fn NkWindowSetIdentity
	 * @brief Lit l'identifiant effectivement tenu par l'OS pour ce processus (Windows :
	 * GetCurrentProcessExplicitAppUserModelID).
	 * @return L'identifiant, ou une chaîne vide s'il n'y en a pas.
	 */
	NkString NkWindowSetIdentity() noexcept;

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKWINDOWIDENTITY_H__
