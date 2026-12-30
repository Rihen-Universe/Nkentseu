// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once
// =============================================================================
// NKNavigation.h : l'en-tête unique du module de navigation (NavMesh et A*).
// Les explications sont dans Docs/reference/fr/NKNavigation/ (NkNavMesh.md, NkGridPath.md) ;
// les exemples compilés dans Docs/exemples/Runtime/NKNavigation/ (navmesh.cpp, grille.cpp).
// =============================================================================

/**
 * @defgroup NKNavigation NKNavigation
 * @brief Trouver un chemin : sur un NavMesh tiré d'un sol en triangles (A*), ou sur une grille de cases (BFS).
 */

/**
 * @file NKNavigation.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief En-tête unique du module : inclut NkNavTypes.h et NkNavMesh.h.
 * @note NkGridPath.h (la grille de cases) s'inclut à part.
 * @note Exemple compilé : Docs/exemples/Runtime/NKNavigation/navmesh.cpp
 * @ingroup NKNavigation
 */

#include "NKNavigation/NkNavTypes.h"
#include "NKNavigation/NkNavMesh.h"
