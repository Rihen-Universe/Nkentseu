// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkOutput.h
// =============================================================================
// Description :
//   La sortie standard et la sortie d'erreur sans la bibliothèque C, avec un
//   tampon par flux.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkOutput.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La sortie standard et la sortie d'erreur sans la bibliothèque C (NkPuts, NkFputs, NkFprintf, NkFflush
 *        et leurs pareils), avec un tampon par flux.
 * @ingroup CoreModule
 */
// =============================================================================
// NKCore/Text/NkOutput.h
// La sortie standard et la sortie d'erreur, sans libc : les équivalents de
// fputs, puts, fputc, fwrite, fflush, printf et fprintf.
//
// Rodolf (22/10/2026) : « tu penses que tu peux recoder std::fputs, std::puts,
// etc., pour les rendre aussi performants que l'original ? »
//
// D'où vient la vitesse de la libc, et ce que ce module en reprend :
//  1. UN TAMPON par flux : les octets s'accumulent en mémoire, et un seul appel
//     système (WriteFile sous Windows, write ailleurs) écrit tout le paquet.
//  2. LA POLITIQUE DE VIDAGE de la libc :
//       - vers une console : vidé après chaque appel qui écrit une fin de ligne ;
//       - vers un fichier ou un tube : vidé quand le tampon est plein ;
//       - la sortie d'erreur : jamais retenue (vidée à chaque appel) ;
//       - à la fin du programme : tout ce qui reste est écrit.
//  3. MOINS DE TRAVAIL que la libc : ni locale, ni conversion « mode texte »
//     (« \n » reste « \n », comme un flux binaire), un verrou rotatif minimal.
//     Vers la console Windows, l'UTF-8 passe en UTF-16 (WriteConsoleW) : les
//     accents s'affichent justes quelle que soit la page de codes.
//
// Mélanger ces fonctions et printf/fputs de la libc DANS UN MÊME PROGRAMME peut
// changer l'ordre des lignes quand la sortie va dans un fichier : chacun a son
// tampon. On convertit un programme entier, pas une ligne sur deux. NkFflush
// avant un appel à la libc remet l'ordre.
//
// Valeurs de retour : celles de la libc (fputs, puts : >= 0 si tout est écrit,
// -1 sinon ; fputc : le caractère, ou -1 ; fwrite : le nombre d'octets écrits ;
// printf : le nombre d'octets, ou -1).
//
// Le banc contre la libc : NKCore/bancs/banc_output_libc.cpp et banc_sortie.sh.
// Mesuré le 22/10/2026 (Windows, clang 18 de NKCode, un million de lignes) :
// plus rapide que la libc dans les 15 cas (fputs, puts, printf, fputc, fwrite ;
// fichier, NUL, tube), rapport de 0,09 à 0,85 ; octets identiques à la libc
// (77,9 Mo) ; 1 189 appels système au lieu d'un par ligne. Console Windows :
// accents relus justes (la libc affiche « ├ » pour « é »), y compris un « é » à
// cheval sur deux blocs ; la mutation du découpage est repérée.
//
// Date     : 2026-10-22
// =============================================================================
#pragma once
#ifndef NK_CORE_TEXT_NKSORTIE_H_INCLUDED
#define NK_CORE_TEXT_NKSORTIE_H_INCLUDED

#include "NKCore/NkTypes.h"
#include "NKCore/NkCoreApi.h"
#include "NKCore/Text/NkSnprintf.h" // NK_PRINTF_FORMAT
#include <cstdarg>					// va_list : fourni par le compilateur, pas par la libc

namespace nkentseu {

	// -------------------------------------------------------------------------
	// Les flux
	// -------------------------------------------------------------------------

	/**
	 * @brief Les deux flux du processus : la sortie standard (stdout) et la sortie d'erreur (stderr).
	 *
	 * Chaque flux a son propre tampon et son propre verrou ; toutes les fonctions de ce fichier
	 * peuvent être appelées depuis n'importe quel fil.
	 */
	enum class NkStdStream : uint32 {
		NK_StdStream_Output = 1, ///< La sortie standard (stdout) : retenue en tampon, vidée selon la destination.
		NK_StdStream_Error = 2	 ///< La sortie d'erreur (stderr) : jamais retenue, vidée à chaque appel.
	};

	// -------------------------------------------------------------------------
	// Écrire du texte et des octets
	// -------------------------------------------------------------------------

	/**
	 * @brief Équivalent de fputs : écrit le texte, sans ajouter de fin de ligne.
	 * @param text   Texte terminé par un zéro (UTF-8). Un pointeur nul est une erreur.
	 * @param stream Flux de destination.
	 * @return Une valeur >= 0 si tout est écrit, -1 sinon.
	 */
	NKENTSEU_CORE_API int NkFputs(const char *text, NkStdStream stream) noexcept;

	/**
	 * @brief Équivalent de puts : écrit le texte puis « \n » sur la sortie standard.
	 * @param text Texte terminé par un zéro (UTF-8).
	 * @return Une valeur >= 0 si tout est écrit, -1 sinon.
	 */
	NKENTSEU_CORE_API int NkPuts(const char *text) noexcept;

	/**
	 * @brief Équivalent de fputc et putchar : écrit un octet.
	 * @param c      L'octet à écrire (seuls les 8 bits de poids faible comptent).
	 * @param stream Flux de destination.
	 * @return L'octet écrit, ou -1 en cas d'échec.
	 */
	NKENTSEU_CORE_API int NkFputc(int c, NkStdStream stream) noexcept;

	/**
	 * @brief Équivalent de fwrite : écrit `size` octets tels quels (aucune conversion).
	 * @param data   Octets à écrire ; la mémoire reste à l'appelant.
	 * @param size   Nombre d'octets.
	 * @param stream Flux de destination.
	 * @return Le nombre d'octets écrits (égal à `size` si tout s'est bien passé).
	 */
	NKENTSEU_CORE_API usize NkFwrite(const void *data, usize size, NkStdStream stream) noexcept;

	// -------------------------------------------------------------------------
	// Vider les tampons
	// -------------------------------------------------------------------------

	/**
	 * @brief Équivalent de fflush : écrit tout ce que le tampon du flux retient encore.
	 * @param stream Flux à vider.
	 * @return 0, ou -1 en cas d'échec de l'écriture.
	 */
	NKENTSEU_CORE_API int NkFflush(NkStdStream stream) noexcept;

	/**
	 * @brief Vide les deux flux. Appelé aussi automatiquement à la fin du programme.
	 */
	NKENTSEU_CORE_API void NkFflushAll() noexcept;

	// -------------------------------------------------------------------------
	// Écrire du texte formaté (le format de NkSnprintf)
	// -------------------------------------------------------------------------

	/**
	 * @brief Équivalent de vfprintf : écrit un texte formaté à partir d'une liste d'arguments.
	 * @param stream Flux de destination.
	 * @param format Format de NkSnprintf (proche de printf).
	 * @param args   Arguments du format. Comme avec vfprintf, la liste peut être consommée : l'appelant ne la
	 *               réutilise pas sans va_copy.
	 * @return Le nombre d'octets écrits, ou -1 en cas d'échec.
	 */
	NKENTSEU_CORE_API int NkVfprintf(NkStdStream stream, const char *format, va_list args) noexcept
		NK_PRINTF_FORMAT(2, 0);

	/**
	 * @brief Équivalent de fprintf : écrit un texte formaté sur le flux choisi.
	 * @param stream Flux de destination.
	 * @param format Format de NkSnprintf (proche de printf), suivi de ses arguments.
	 * @return Le nombre d'octets écrits, ou -1 en cas d'échec.
	 */
	NKENTSEU_CORE_API int NkFprintf(NkStdStream stream, const char *format, ...) noexcept NK_PRINTF_FORMAT(2, 3);

	/**
	 * @brief Équivalent de printf : écrit un texte formaté sur la sortie standard.
	 * @param format Format de NkSnprintf (proche de printf), suivi de ses arguments.
	 * @return Le nombre d'octets écrits, ou -1 en cas d'échec.
	 */
	NKENTSEU_CORE_API int NkPrintfOutput(const char *format, ...) noexcept NK_PRINTF_FORMAT(1, 2);

	// -------------------------------------------------------------------------
	// Réglages et mesures pour les bancs
	// -------------------------------------------------------------------------

	/**
	 * @brief Fixe la taille du tampon d'un flux (pour les bancs).
	 * @param stream Flux à régler.
	 * @param size   Taille en octets ; 0 = sans tampon (chaque appel écrit tout de suite).
	 */
	NKENTSEU_CORE_API void NkOutputSetBufferSize(NkStdStream stream, usize size) noexcept;

	/**
	 * @brief Nombre d'appels système d'écriture faits sur un flux depuis le début du programme (pour les bancs).
	 * @param stream Flux mesuré.
	 * @return Le nombre d'appels (WriteFile, WriteConsoleW ou write).
	 */
	NKENTSEU_CORE_API uint64 NkOutputSystemCallCount(NkStdStream stream) noexcept;

	// -------------------------------------------------------------------------
	// Le journal du système
	// -------------------------------------------------------------------------

	/**
	 * @brief Rappel qui reçoit chaque ligne complète écrite sur la sortie ou l'erreur.
	 *
	 * (10/12/2026) LE JOURNAL DU SYSTÈME. Sur Android, la sortie standard d'une application va dans
	 * /dev/null : les messages des applications (le joueur d'Unkeny, ses scripts, ses bancs) n'atteignaient pas logcat.
	 * Chaque LIGNE complète écrite sur la sortie ou l'erreur y part aussi (étiquette « NkSortie », info ou
	 * avertissement), et le flux se vide alors à chaque fin de ligne.
	 *
	 * @param userData La donnée passée à NkOutputSetLogCallback.
	 * @param stream   Le flux d'où vient la ligne.
	 * @param line     La ligne, terminée par un zéro, sans « \n » ni « \r » (une ligne plus longue que 1 023
	 *                 octets arrive en plusieurs morceaux) ; valable seulement pendant l'appel.
	 */
	using NkOutputLogCallback = void (*)(void *userData, NkStdStream stream, const char *line);

	/**
	 * @brief Remplace le journal de la plateforme par un rappel (les bancs s'en servent, sur toute plateforme).
	 *
	 * Le rappel est appelé sous le verrou du flux : il n'écrit JAMAIS sur la sortie (blocage assuré).
	 * Contre-épreuve : NK_WS_MUTATION=sortie-sans-journal-systeme.
	 *
	 * @param callback Le rappel ; nul : le journal de la plateforme revient (logcat sur Android, aucun ailleurs).
	 * @param userData Donnée rendue telle quelle au rappel ; elle reste à l'appelant.
	 */
	NKENTSEU_CORE_API void NkOutputSetLogCallback(NkOutputLogCallback callback, void *userData) noexcept;

} // namespace nkentseu

#endif // NK_CORE_TEXT_NKSORTIE_H_INCLUDED
