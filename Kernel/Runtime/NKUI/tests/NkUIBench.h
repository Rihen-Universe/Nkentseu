/**
 * @file NkUIBench.h
 * @brief Le petit cadre des bancs de NKUI : chaque banc s'inscrit tout seul, main() les lance tous.
 * @details POURQUOI CE FICHIER EXISTE (25/12/2026) : chaque défaut corrigé de NKUI arrive avec son banc, dans son propre
 *          fichier (tests/Test<Défaut>.cpp). Pour qu'un commit n'ait à toucher que son fichier, un banc s'inscrit par un
 *          objet statique (une liste chaînée, sans bibliothèque standard) ; NkUIBenches.cpp fournit main() et les
 *          lance.
 *
 *          Usage :
 *              NKUI_BENCH(MyDefect) {
 *                  int failures = 0;
 *                  NKUI_CHECK(failures, 1 + 1 == 2, "l'addition");
 *                  return failures;
 *              }
 *          Lancer : Build/Tests/.../NKUI_Tests.exe [nom]   (sans nom : tous ; code de sortie 0 si tout passe)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIBENCH_H__
#define __NKENTSEU_NKUI_NKUIBENCH_H__

#include <cstdio>

namespace nkuibench {

	/// @brief Un banc inscrit : son nom, sa fonction (rend son nombre de fautes) et le suivant de la liste.
	struct NkUIBenchCase {
			const char *name; ///< nom du banc
			int (*function)(); ///< fonction du banc, qui rend son nombre de fautes
			NkUIBenchCase *next; ///< banc suivant de la liste
			/// @brief Inscrit le banc de nom `n` et de fonction `f` dans la liste.
			NkUIBenchCase(const char *n, int (*f)()) noexcept;
	};

	/// @brief La tête de la liste des bancs inscrits (définie dans NkUIBenches.cpp).
	NkUIBenchCase *&First() noexcept;

} // namespace nkuibench

/// Déclare et inscrit un banc ; le corps qui suit rend le nombre de fautes.
#define NKUI_BENCH(name)                                                                                               \
	static int NkUIBench_##name();                                                                                     \
	static nkuibench::NkUIBenchCase sNkUIBenchCase_##name(#name, &NkUIBench_##name);                                   \
	static int NkUIBench_##name()

/// Vérifie une condition : l'écrit, et compte une faute si elle est fausse.
#define NKUI_CHECK(failures, condition, text)                                                                          \
	do {                                                                                                               \
		if (condition) {                                                                                               \
			::printf("    ok      %s\n", text);                                                                        \
		} else {                                                                                                       \
			::printf("    FAUTE   %s  (%s:%d)\n", text, __FILE__, __LINE__);                                           \
			++(failures);                                                                                              \
		}                                                                                                              \
	} while (0)

#endif // __NKENTSEU_NKUI_NKUIBENCH_H__
