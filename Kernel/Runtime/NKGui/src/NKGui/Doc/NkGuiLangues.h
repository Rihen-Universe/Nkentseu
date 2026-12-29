// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once
// -----------------------------------------------------------------------------
// @File    NkGuiLangues.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiLangues.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le multilingue de la famille : une clé donne un texte, dans la langue courante, avec repli.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-jetons-langues.md
 * @ingroup NKGui
 */

#ifndef __NKENTSEU_NKGUI_DOC_NKGUILANGUES_H__
#define __NKENTSEU_NKGUI_DOC_NKGUILANGUES_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace nkgui {

		/// Les langues de la famille, dans l'ordre des colonnes d'une table.
		///
		/// ⚠️ EN AJOUT SEUL, ET STRICTEMENT. Chaque table declaree par une
		///    application porte ses colonnes DANS CET ORDRE : inserer une langue au
		///    milieu decalerait toutes les traductions de toutes les tables, et
		///    afficherait de l'espagnol la ou on attend du portugais -- sans une
		///    seule erreur de compilation.
		static const int32 kNkGuiLanguages = 8;

		/**
		 * @fn NkGuiLanguageCode
		 * @brief Le code d'une langue (« fr », « en »...).
		 * @param lang L'indice de la langue, de 0 à kNkGuiLanguages - 1.
		 * @return Son code, une chaîne statique ; « en » hors des bornes.
		 */
		const char *NkGuiLanguageCode(int32 lang) noexcept;
		/**
		 * @fn NkGuiLanguageNames
		 * @brief Les noms des langues, chacun écrit dans sa propre langue, dans l'ordre des colonnes.
		 * @return Un tableau statique de kNkGuiLanguages chaînes.
		 */
		const char *const *NkGuiLanguageNames() noexcept;

		/**
		 * @fn NkGuiLanguage
		 * @brief La langue courante (indice). Bascule A CHAUD : rien a redemarrer.
		 * @return L'indice de la langue courante.
		 */
		int32 NkGuiLanguage() noexcept;
		/**
		 * @fn NkGuiSetLanguage
		 * @brief Change la langue courante, à chaud.
		 * @param lang L'indice de la langue ; hors des bornes : 0 (français).
		 */
		void NkGuiSetLanguage(int32 lang) noexcept;

		/**
		 * @struct NkGuiTranslation
		 * @brief Une ligne de table : une cle, et ses traductions dans l'ordre des
		 * colonnes.
		 */
		struct NkGuiTranslation {
				const char *key;
				const char *s[kNkGuiLanguages];
		};

		/**
		 * @fn NkGuiSetLanguageTable
		 * @brief Pose une table. Plusieurs peuvent coexister ; la premiere posee qui
		 * repond gagne (voir l'en-tete).
		 *
		 * ⚠️ LA TABLE N'EST PAS COPIEE. Elle doit vivre aussi longtemps que
		 *    l'interface -- en pratique un `static` de l'application. Une table
		 *    locale a une fonction rendrait des pointeurs pendouillants au premier
		 *    libelle demande apres son retour, et le texte affiche serait ce qui
		 *    traine en memoire : parfois juste, ce qui est le pire des cas.
		 * @param table La table des traductions, non copiée : elle doit vivre aussi longtemps que l'interface.
		 * @param nb Le nombre d'entrées ; 0 ou moins : refusé.
		 * @return Faux si la table est nulle, vide, ou si le nombre de tables posées est au plafond.
		 */
		bool NkGuiSetLanguageTable(const NkGuiTranslation *table, int32 nb) noexcept;
		/**
		 * @fn NkGuiForgetLanguageTables
		 * @brief Retire toutes les tables posées.
		 */
		void NkGuiForgetLanguageTables() noexcept;

		/**
		 * @fn NkGuiOverride
		 * @brief Une surcharge POUSSEE par l'hote. Remplace une entree de table pour une
		 * langue donnee.
		 * @param key La clé du texte ; nulle ou vide : refusé.
		 * @param lang L'indice de la langue.
		 * @param text Le texte, copié ; nul : refusé.
		 * @return Faux si un argument est refusé ; vrai sinon (une même clé dans la même langue est remplacée).
		 */
		bool NkGuiOverride(const char *key, int32 lang, const char *text) noexcept;
		/**
		 * @fn NkGuiForgetOverrides
		 * @brief Retire toutes les surcharges posées par l'hôte.
		 */
		void NkGuiForgetOverrides() noexcept;

		/**
		 * @fn NkGuiLoadOverrides
		 * @brief Analyse un tampon `cle=valeur`, une paire par ligne, et pose chaque
		 * paire comme surcharge de `lang`. Rend le nombre de paires retenues.
		 *
		 * 🔴 ANALYSER N'EST PAS LIRE, ET C'ETAIT MA CONFUSION. J'avais conclu que
		 *    NKGui ne pouvait pas porter les surcharges parce qu'il n'a pas
		 *    `NKFileSystem`. Faux : ce qui lui est interdit, c'est d'OUVRIR un
		 *    fichier -- pas d'analyser des octets. Rodolf, 27/09 : « s'il ne lit pas
		 *    les fichiers il peut charger du texte avec son propre langage ».
		 *
		 *    Le partage juste est donc : **l'hote OUVRE, NKGui ANALYSE.** Et
		 *    l'analyse -- la seule partie ou l'on peut se tromper -- est ecrite UNE
		 *    fois pour toutes les applications, au lieu d'une fois par application.
		 *
		 * Format : `cle=valeur` par ligne. Une ligne vide ou commencant par `#` ou
		 * `//` est ignoree. Les espaces autour de la cle et de la valeur sont
		 * retires ; ceux a l'INTERIEUR de la valeur sont gardes -- un libelle a le
		 * droit de contenir des espaces, et c'est meme le cas courant.
		 * @param text Le tampon, une paire `cle=valeur` par ligne, ouvert par l'hôte.
		 * @param size Taille du tampon, en octets.
		 * @param lang L'indice de la langue des surcharges.
		 * @return Le nombre de paires retenues.
		 */
		uint32 NkGuiLoadOverrides(const char *text, uint32 size, int32 lang) noexcept;

		/**
		 * @fn NkGuiLanguageText
		 * @brief 🔴 LE TEXTE D'UNE CLE, DANS LA LANGUE COURANTE.
		 *
		 * Priorite : surcharge > table posee > anglais > **la cle elle-meme**.
		 *
		 * ⚠️ LE REPLI EST LA CLE, PAS UNE CHAINE VIDE, et c'est un choix repris de
		 *    NKCode. Un libelle manquant affiche `design.enregistrer` : c'est laid,
		 *    ca se voit, et ca se corrige en trente secondes. Une chaine vide
		 *    afficherait un bouton SANS TEXTE -- que personne ne signale, parce que
		 *    ca ressemble a une icone.
		 * @param key La clé du texte.
		 * @return Le texte dans la langue courante (surcharge, puis table, puis anglais), ou la clé elle-même.
		 */
		const char *NkGuiLanguageText(const char *key) noexcept;

		/**
		 * @fn NkGuiStableShape
		 * @brief 🔴 LA FORME STABLE D'UN TEXTE : sa CLE s'il est traduit, lui-meme sinon.
		 *
		 * C'est la parade que Rodolf a vue en demandant que le mecanisme vive ici :
		 * *« ça vit à la racine et ça pourrait trouver une parade aux identifiants
		 * qui changent à chaud. »*
		 *
		 * Le defaut : six sites du monteur fabriquent l'identite d'interaction d'un
		 * widget a partir de son LIBELLE (`ctx.GetId(titre)`). Avec une bascule de
		 * langue A CHAUD, cette identite change SOUS LES DOIGTS de l'utilisateur --
		 * les sections repliees se rouvrent au moment meme ou il change de langue.
		 *
		 * La parade tient parce que le mecanisme est DANS NKGui : lui seul sait
		 * qu'un libelle est une traduction, et peut donc rendre la partie qui NE
		 * BOUGE PAS -- la cle. `@t:design.enregistrer` rend toujours
		 * `design.enregistrer`, dans les huit langues.
		 *
		 * ⚠️ ELLE NE REGLE PAS LE CAS DES LIBELLES NON TRADUITS, et il ne faut pas
		 *    croire le contraire : un libelle ecrit en dur rend lui-meme, donc reste
		 *    l'identite. Mais un libelle en dur NE CHANGE PAS -- le defaut est donc
		 *    inerte pour lui. La parade couvre exactement les cas ou le defaut peut
		 *    se produire.
		 * @param text Un texte affiché.
		 * @return Sa clé s'il est traduit, sinon lui-même.
		 */
		NkString NkGuiStableShape(const NkString &text) noexcept;

		/**
		 * @struct NkGuiLanguagesReport
		 * @brief Le releve, pour qu'une sonde puisse juger sans deviner.
		 */
		struct NkGuiLanguagesReport {
				int32 tables = 0;
				int32 entries = 0;
				int32 surcharges = 0;
				uint32 requests = 0;
				uint32 servedByOverride = 0;
				uint32 servedByTable = 0;
				uint32 englishFallback = 0;
				/// 🔴 LE CHIFFRE QUI COMPTE. Une cle qui retombe sur elle-meme est un
				///    libelle qu'on a oublie de traduire ; sans ce compteur, il ne se
				///    voit qu'a l'ecran, et seulement par quelqu'un qui parle la
				///    langue.
				uint32 keyFallback = 0;
				NkString lastWithoutTranslation;
		};

		/**
		 * @fn NkGuiLanguagesSnapshot
		 * @brief Le relevé des langues : tables, entrées et surcharges posées, textes demandés et leur source.
		 * @return Le relevé courant, statique.
		 */
		const NkGuiLanguagesReport &NkGuiLanguagesSnapshot() noexcept;
		/**
		 * @fn NkGuiLanguagesResetToZero
		 * @brief Remet le relevé des langues à zéro.
		 */
		void NkGuiLanguagesResetToZero() noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_DOC_NKGUILANGUES_H__

// =============================================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
