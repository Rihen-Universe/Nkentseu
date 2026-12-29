// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkSnprintf.h
// =============================================================================
// Description :
//   Facades NkSnprintf / NkVsnprintf : la semantique EXACTE de snprintf, sans libc.
//
//  - Retour : la longueur qui AURAIT ete ecrite (hors '\0'), meme tronquee.
//  - Troncature : au plus cap-1 caracteres, toujours termines par '\0'.
//  - buf == nullptr ou cap == 0 : rien n'est ecrit, la longueur est calculee
//    (le motif « mesurer puis allouer » de NkString::VFormat).
//
// Conversions : d i u x X o (b B en extension) c s p f F e E g G a A n %%.
// Longueurs : hh h l ll j z t L. Largeur et precision par '*'.
// Nomme, pas fait : positions « %1$d », %ls / %lc (caracteres larges),
// long double a 80 bits (converti en double), drapeau « ' » (ignore, comme la
// CRT de reference).
//
// Le coeur nombre -> texte est NkNumberToText.h ; le banc differentiel contre la
// libc est NKContainers/tests/test_format_libc.cpp.
//
// Date     : 2026-09-04
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkSnprintf.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkSnprintf et NkVsnprintf : le comportement exact de snprintf, sans la bibliothèque C.
 * @ingroup CoreModule
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/texte_formate.cpp
 */

#pragma once

#ifndef NK_CORE_TEXT_NKSNPRINTF_H_INCLUDED
#define NK_CORE_TEXT_NKSNPRINTF_H_INCLUDED

#include "NKCore/NkTypes.h"
#include "NKCore/NkCoreApi.h"

#include <cstdarg> // va_list : fourni par le compilateur, pas par la libc

// Le compilateur verifiait les formats de snprintf (-Wformat) ; une fonction
// maison perd ce controle sauf a le declarer. GCC/clang : attribut format.
#if defined(__GNUC__) || defined(__clang__)
#define NK_PRINTF_FORMAT(fmtIndex, firstArg) __attribute__((format(printf, fmtIndex, firstArg)))
#else
#define NK_PRINTF_FORMAT(fmtIndex, firstArg)
#endif

namespace nkentseu {

	/**
	 * @brief Equivalent de vsnprintf(buf, cap, fmt, ap), sans libc.
	 * @param buf Tampon de sortie, fourni par l'appelant ; peut être nullptr pour seulement mesurer.
	 * @param cap Taille du tampon en octets, '\0' compris ; 0 : rien n'est écrit.
	 * @param fmt Format à la manière de printf ; nullptr donne une chaîne vide.
	 * @param ap Arguments du format ; la fonction en lit une copie (va_copy), ap reste utilisable.
	 * @return La longueur qui AURAIT été écrite, sans le '\0', même si le texte a été tronqué.
	 * @note Au plus cap-1 caractères sont écrits, toujours suivis de '\0' quand cap > 0.
	 */
	NKENTSEU_CORE_API int NkVsnprintf(char *buf, usize cap, const char *fmt, va_list ap) NK_PRINTF_FORMAT(3, 0);

	/**
	 * @brief Equivalent de snprintf(buf, cap, fmt, ...), sans libc.
	 * @param buf Tampon de sortie, fourni par l'appelant ; peut être nullptr pour seulement mesurer.
	 * @param cap Taille du tampon en octets, '\0' compris ; 0 : rien n'est écrit.
	 * @param fmt Format à la manière de printf, suivi de ses arguments.
	 * @return La longueur qui AURAIT été écrite, sans le '\0', même si le texte a été tronqué.
	 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/texte_formate.cpp
	 */
	NKENTSEU_CORE_API int NkSnprintf(char *buf, usize cap, const char *fmt, ...) NK_PRINTF_FORMAT(3, 4);

} // namespace nkentseu

#endif // NK_CORE_TEXT_NKSNPRINTF_H_INCLUDED
