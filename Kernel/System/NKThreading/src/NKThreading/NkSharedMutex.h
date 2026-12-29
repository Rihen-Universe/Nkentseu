// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkSharedMutex.h
// =============================================================================
// Description :
//   Fichier d'alias fournissant des noms familiers pour le verrou lecteur/rédacteur.
//   Redirige vers l'implémentation principale NkReaderWriterLock pour cohérence.
//
// Objectif :
//   - Fournir des alias std::like (SharedMutex, SharedLock, UniqueLock)
//   - Faciliter la migration depuis std::shared_mutex et code legacy
//   - Maintenir une API intuitive tout en utilisant l'implémentation optimisée NK
//
// Architecture :
//   - Pure couche d'alias : zero overhead à l'exécution
//   - Inclusion unique de NkReaderWriterLock.h qui contient l'implémentation
//   - Support dual-namespace : nkentseu::threading (moderne) + nkentseu (legacy)
//
// Alias exposés :
//   nkentseu::threading::NkSharedMutex → NkReaderWriterLock
//   nkentseu::threading::NkSharedLock  → NkReadLock
//   nkentseu::threading::NkUniqueLock  → NkWriteLock
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkSharedMutex.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Noms familiers du verrou lecteur-rédacteur : NkSharedMutex, NkSharedLock, NkUniqueLock.
 * @ingroup ThreadingPrimitives
 * @note Exemple compilé : Docs/exemples/System/NKThreading/verrou_partage.cpp (les fragments de
 * a_compiler/NkSharedMutex.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkSharedMutex.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_SHAREDMUTEX_H__
#define __NKENTSEU_THREADING_SHAREDMUTEX_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion du header principal contenant l'implémentation réelle.
// Ce fichier ne fait que définir des alias, donc une seule inclusion suffit.
#include "NKThreading/Synchronization/NkReaderWriterLock.h"

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
namespace nkentseu {

	// =====================================================================
	// SOUS-NAMESPACE : threading (namespace moderne recommandé)
	// =====================================================================
	namespace threading {

		// -----------------------------------------------------------------
		// ALIAS : NkSharedMutex
		// -----------------------------------------------------------------
		/**
		 * @typedef NkSharedMutex
		 * @brief Alias pour NkReaderWriterLock avec sémantique shared_mutex.
		 * @ingroup ThreadingPrimitives
		 * @note Permet un accès concurrent en lecture, exclusif en écriture.
		 * @note Équivalent fonctionnel à std::shared_mutex mais avec garanties NK.
		 * @see NkReaderWriterLock pour l'implémentation détaillée.
		 */
		using NkSharedMutex = NkReaderWriterLock;

		// -----------------------------------------------------------------
		// ALIAS : NkSharedLock
		// -----------------------------------------------------------------
		/**
		 * @typedef NkSharedLock
		 * @brief Alias pour NkReadLock avec sémantique shared_lock.
		 * @ingroup ThreadingUtilities
		 * @note Guard RAII pour verrouillage en lecture (mode partagé).
		 * @note Multiple NkSharedLock peuvent coexister sur le même mutex.
		 * @see NkReadLock pour l'implémentation détaillée.
		 */
		using NkSharedLock = NkReadLock;

		// -----------------------------------------------------------------
		// ALIAS : NkUniqueLock
		// -----------------------------------------------------------------
		/**
		 * @typedef NkUniqueLock
		 * @brief Alias pour NkWriteLock avec sémantique unique_lock.
		 * @ingroup ThreadingUtilities
		 * @note Guard RAII pour verrouillage en écriture (mode exclusif).
		 * @note Un seul NkUniqueLock peut être détenu à la fois (exclusion mutuelle).
		 * @see NkWriteLock pour l'implémentation détaillée.
		 */
		using NkUniqueLock = NkWriteLock;

	} // namespace threading
} // namespace nkentseu

// -------------------------------------------------------------------------
// SECTION 3 : NAMESPACE LEGACY (compatibilité rétroactive)
// -------------------------------------------------------------------------
// Ces alias dans nkentseu sont conservés uniquement pour la
// rétrocompatibilité avec le code existant. Tout nouveau code doit
// utiliser directement le namespace nkentseu::threading.
// =====================================================================
namespace nkentseu {

	// -----------------------------------------------------------------
	// ALIAS LEGACY : NkSharedMutex
	// -----------------------------------------------------------------
	/**
	 * @typedef NkSharedMutex
	 * @brief Alias de compatibilité legacy pour NkSharedMutex.
	 * @ingroup LegacyCompatibility
	 * @deprecated Utiliser nkentseu::threading::NkSharedMutex directement.
	 * @note Résolu à la compilation : zero runtime overhead.
	 */
	using NkSharedMutex = ::nkentseu::threading::NkSharedMutex;

	// -----------------------------------------------------------------
	// ALIAS LEGACY : NkSharedLock
	// -----------------------------------------------------------------
	/**
	 * @typedef NkSharedLock
	 * @brief Alias de compatibilité legacy pour NkSharedLock.
	 * @ingroup LegacyCompatibility
	 * @deprecated Utiliser nkentseu::threading::NkSharedLock directement.
	 * @note Résolu à la compilation : zero runtime overhead.
	 */
	using NkSharedLock = ::nkentseu::threading::NkSharedLock;

	// -----------------------------------------------------------------
	// ALIAS LEGACY : NkUniqueLock
	// -----------------------------------------------------------------
	/**
	 * @typedef NkUniqueLock
	 * @brief Alias de compatibilité legacy pour NkUniqueLock.
	 * @ingroup LegacyCompatibility
	 * @deprecated Utiliser nkentseu::threading::NkUniqueLock directement.
	 * @note Résolu à la compilation : zero runtime overhead.
	 */
	using NkUniqueLock = ::nkentseu::threading::NkUniqueLock;
} // namespace nkentseu

#endif

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================