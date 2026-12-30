// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKUI_NKUIBANC_H__
#define __NKENTSEU_NKUI_NKUIBANC_H__
// =============================================================================
// @File    NkUIBanc.h
// @Brief   Le petit cadre des bancs de NKUI : chaque banc s'inscrit tout seul, main() les lance tous.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  POURQUOI CE FICHIER EXISTE (25/12/2026) : chaque défaut corrigé de NKUI arrive avec son banc, dans son propre
//  fichier (tests/Test<Défaut>.cpp). Pour qu'un commit n'ait à toucher que son fichier, un banc s'inscrit par un
//  objet statique (une liste chaînée, sans bibliothèque standard) ; NkUIBancs.cpp fournit main() et les lance.
//
//  Usage :
//      NKUI_BANC(MonDefaut) {
//          int fautes = 0;
//          NKUI_VERIFIE(fautes, 1 + 1 == 2, "l'addition");
//          return fautes;
//      }
//  Lancer : Build/Tests/.../NKUI_Tests.exe [nom]   (sans nom : tous ; code de sortie 0 si tout passe)
// =============================================================================

#include <cstdio>

namespace nkuibanc {

	/// Un banc inscrit : son nom, sa fonction (rend son nombre de fautes) et le suivant de la liste.
	struct NkUIBancCas {
			const char *nom;
			int (*fonction)();
			NkUIBancCas *suivant;
			NkUIBancCas(const char *n, int (*f)()) noexcept;
	};

	/// La tête de la liste des bancs inscrits (définie dans NkUIBancs.cpp).
	NkUIBancCas *&Premier() noexcept;

} // namespace nkuibanc

/// Déclare et inscrit un banc ; le corps qui suit rend le nombre de fautes.
#define NKUI_BANC(nom)                                                                                                 \
	static int NkUIBanc_##nom();                                                                                       \
	static nkuibanc::NkUIBancCas sNkUIBancCas_##nom(#nom, &NkUIBanc_##nom);                                            \
	static int NkUIBanc_##nom()

/// Vérifie une condition : l'écrit, et compte une faute si elle est fausse.
#define NKUI_VERIFIE(fautes, condition, texte)                                                                         \
	do {                                                                                                               \
		if (condition) {                                                                                               \
			::printf("    ok      %s\n", texte);                                                                       \
		} else {                                                                                                       \
			::printf("    FAUTE   %s  (%s:%d)\n", texte, __FILE__, __LINE__);                                          \
			++(fautes);                                                                                                \
		}                                                                                                              \
	} while (0)

#endif // __NKENTSEU_NKUI_NKUIBANC_H__
