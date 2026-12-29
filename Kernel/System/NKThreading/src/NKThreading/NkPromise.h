// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkPromise.h
// =============================================================================
// Description :
//   Fichier de compatibilité legacy fournissant des alias de types pour
//   rediriger les anciennes références vers les implémentations modernes.
//
// Objectif :
//   - Maintenir la compatibilité avec le code existant utilisant l'ancien
//     namespace nkentseu pour les primitives async Future/Promise
//   - Faciliter la migration progressive vers nkentseu::threading
//   - Éviter les breaking changes dans les projets dépendants
//
// Architecture :
//   - Simple redirection via alias template (zero overhead à l'exécution)
//   - Inclusion unique de NkFuture.h qui déclare les types cibles
//   - Aucune implémentation supplémentaire : pure couche de compatibilité
//
// Types redirigés :
//   nkentseu::NkPromise<T> → nkentseu::threading::NkPromise<T>
//   nkentseu::NkFuture<T>  → nkentseu::threading::NkFuture<T>
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkPromise.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Alias de compatibilité : NkPromise et NkFuture accessibles depuis nkentseu, à remplacer par
 * nkentseu::threading.
 * @ingroup LegacyCompatibility
 * @note Exemple compilé : Docs/exemples/System/NKThreading/promesse_alias.cpp (les fragments de
 * a_compiler/NkPromise.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkPromise.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_NKPROMISE_H__
#define __NKENTSEU_THREADING_NKPROMISE_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion du header principal qui contient les définitions réelles.
// Ce fichier ne fait que rediriger via des alias, donc une seule inclusion.
#include "NKThreading/NkFuture.h"

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
namespace nkentseu {

	// -----------------------------------------------------------------
	// ALIAS LEGACY : NkPromise<T>
	// -----------------------------------------------------------------
	/**
	 * @typedef NkPromise
	 * @brief Alias de compatibilité pour NkPromise<T>.
	 * @ingroup LegacyCompatibility
	 * @tparam T Type de la valeur produite par le promise.
	 * @deprecated Utiliser directement nkentseu::threading::NkPromise<T>
	 * @note Cet alias est résolu à la compilation : zero runtime overhead.
	 * @note Aucun code supplémentaire n'est généré par cet alias.
	 */
	template <typename T> using NkPromise = ::nkentseu::threading::NkPromise<T>;

	// -----------------------------------------------------------------
	// ALIAS LEGACY : NkFuture<T>
	// -----------------------------------------------------------------
	/**
	 * @typedef NkFuture
	 * @brief Alias de compatibilité pour NkFuture<T>.
	 * @ingroup LegacyCompatibility
	 * @tparam T Type de la valeur consommée via le future.
	 * @deprecated Utiliser directement nkentseu::threading::NkFuture<T>
	 * @note Cet alias est résolu à la compilation : zero runtime overhead.
	 * @note La spécialisation NkFuture<void> est également redirigée.
	 */
	template <typename T> using NkFuture = ::nkentseu::threading::NkFuture<T>;
} // namespace nkentseu

#endif

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================