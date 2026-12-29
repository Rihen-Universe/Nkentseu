// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkRecursiveMutex.h
// =============================================================================
// Description :
//   Fichier de compatibilité legacy fournissant un alias de type pour
//   rediriger les anciennes références vers l'implémentation moderne.
//
// Objectif :
//   - Maintenir la compatibilité avec le code existant utilisant l'ancien
//     namespace nkentseu pour la primitive NkRecursiveMutex
//   - Faciliter la migration progressive vers nkentseu::threading
//   - Éviter les breaking changes dans les projets dépendants
//
// Architecture :
//   - Simple redirection via alias using (zero overhead à l'exécution)
//   - Inclusion unique de NkMutex.h qui contient la définition réelle
//   - Aucune implémentation supplémentaire : pure couche de compatibilité
//
// Type redirigé :
//   nkentseu::NkRecursiveMutex → nkentseu::threading::NkRecursiveMutex
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkRecursiveMutex.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Alias de compatibilité : NkRecursiveMutex accessible depuis nkentseu, à remplacer par nkentseu::threading.
 * @ingroup LegacyCompatibility
 * @note Exemple compilé : Docs/exemples/System/NKThreading/verrous.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/mutex_recursif.cpp (les fragments de
 * a_compiler/NkRecursiveMutex.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkRecursiveMutex.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_NKRECURSIVEMUTEX_H__
#define __NKENTSEU_THREADING_NKRECURSIVEMUTEX_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion du header principal qui contient la définition réelle.
// Ce fichier ne fait que rediriger via un alias, donc une seule inclusion.
#include "NKThreading/NkMutex.h"

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
namespace nkentseu {

	// -----------------------------------------------------------------
	// ALIAS LEGACY : NkRecursiveMutex
	// -----------------------------------------------------------------
	/**
	 * @typedef NkRecursiveMutex
	 * @brief Alias de compatibilité pour NkRecursiveMutex.
	 * @ingroup LegacyCompatibility
	 * @deprecated Utiliser directement nkentseu::threading::NkRecursiveMutex
	 * @note Cet alias est résolu à la compilation : zero runtime overhead.
	 * @note Aucune duplication de code : pointe vers l'implémentation moderne.
	 * @warning Les mutex réentrants ont un overhead de performance ;
	 *          privilégier NkMutex quand la récursivité n'est pas requise.
	 */
	using NkRecursiveMutex = ::nkentseu::threading::NkRecursiveMutex;
} // namespace nkentseu

#endif

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================