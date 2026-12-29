// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkThreadPool.h
// =============================================================================
// Description :
//   Pool de threads haute performance avec algorithme de work-stealing
//   pour l'équilibrage automatique de charge entre workers.
//
// Caractéristiques :
//   - Work-stealing queue : les threads idle volent du travail aux threads occupés
//   - Minimal contention : queues atomiques lock-free quand possible
//   - Affinity-aware scheduling : tâches épinglées sur un core CPU si spécifié
//   - Zero-copy semantics : déplacement des tâches sans copie inutile
//   - Shutdown gracieux : exécution des tâches restantes avant arrêt
//
// Algorithmes implémentés :
//   - Work-stealing : détection de threads idle + vol de tâches depuis queues distantes
//   - ParallelFor : découpage automatique en chunks de taille configurable
//   - Priority queue : ordonnancement par priorité (high/normal/low)
//   - Graceful shutdown : notification + attente de completion avant destruction
//
// Types disponibles :
//   Task              : alias pour NkFunction<void()> - tâche exécutable
//   NkThreadPool      : pool de workers avec API d'enqueue/query/control
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkThreadPool.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le groupe de fils de travail, avec vol de tâches entre les files.
 * @ingroup ThreadPoolTypes
 * @note Exemple compilé : Docs/exemples/System/NKThreading/pool.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/groupe_fils.cpp (les fragments de
 * a_compiler/NkThreadPool.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkThreadPool.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_THREADPOOL_H__
#define __NKENTSEU_THREADING_THREADPOOL_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
#include "NKCore/NkTypes.h"
#include "NKContainers/Adapters/NkQueue.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKThreading/NkThreadingApi.h"
#include "NKThreading/NkMutex.h"
#include "NKMemory/NkUniquePtr.h"

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
namespace nkentseu {

	// =====================================================================
	// SOUS-NAMESPACE : threading
	// =====================================================================
	namespace threading {

		// -------------------------------------------------------------------------
		// TYPE ALIAS : Task
		// -------------------------------------------------------------------------
		/**
		 * @typedef Task
		 * @brief Type de tâche exécutable par le thread pool.
		 * @ingroup ThreadPoolTypes
		 * @note Fonction sans arguments ni valeur de retour, encapsulée dans NkFunction.
		 * @note Supporte lambdas, std::function, pointeurs de fonction, functors.
		 */
		using NkTask = NkFunction<void()>;

		// -------------------------------------------------------------------------
		// FORWARD DECLARATION
		// -------------------------------------------------------------------------
		/**
		 * @brief Déclaration anticipée de l'implémentation interne.
		 * @note NkThreadPoolImpl est définie dans le fichier .cpp pour isolation.
		 */
		class NkThreadPoolImpl;

		/**
		 * @class NkThreadPool
		 * @brief Pool de threads avec work-stealing pour parallélisme efficace.
		 *
		 * Architecture interne (Pimpl idiom) :
		 *   - NkThreadPool : interface publique légère (forwarding vers mImpl)
		 *   - NkThreadPoolImpl : implémentation détaillée dans .cpp
		 *   - Avantage : réduction des dépendances de compilation, ABI stable
		 *
		 * Invariant de production :
		 *   - Les tâches soumises via Enqueue() sont exécutées exactement une fois
		 *   - Join() bloque jusqu'à ce que toutes les tâches soumises soient terminées
		 *   - Shutdown() arrête proprement les workers après completion des tâches
		 *   - Après Shutdown(), toute nouvelle soumission est ignorée silencieusement
		 *
		 * Modèle d'exécution :
		 *   - Chaque worker thread exécute une boucle infinie : wait → dequeue → execute
		 *   - La queue principale est protégée par mutex pour l'accès concurrent
		 *   - Work-stealing : les workers idle tentent de voler depuis les queues locales
		 *   - Affinité CPU : si spécifiée, la tâche est routée vers le worker correspondant
		 *
		 * Cas d'usage typiques :
		 *   - Parallélisation de boucles via ParallelFor()
		 *   - Exécution asynchrone de tâches indépendantes
		 *   - Pipeline de traitement avec étapes parallélisables
		 *   - Serveur concurrent avec handling de requêtes en pool
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkThreadPool {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET DESTRUCTEUR
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur : crée un pool avec N worker threads.
				 * @param numWorkers Nombre de threads workers.
				 * @note Si numWorkers == 0 : utilise le nombre de cores logiques détectés.
				 * @note Garantie noexcept : les échecs d'allocation sont gérés en interne.
				 * @note Les threads démarrent immédiatement après construction.
				 */
				explicit NkThreadPool(nk_uint32 numWorkers = 0) noexcept;

				/**
				 * @brief Destructeur : appelle Shutdown() automatiquement.
				 * @note Garantie noexcept : nettoyage toujours sûr.
				 * @note Attend la completion des tâches en cours avant destruction.
				 * @warning Ne pas détruire le pool pendant qu'une tâche accède
				 *          à des données locales du scope parent.
				 */
				~NkThreadPool() noexcept;

				// -------------------------------------------------------------
				// RÈGLES DE COPIE ET DÉPLACEMENT (INTERDITES)
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur de copie supprimé : pool non-copiable.
				 * @note Un pool de threads représente une ressource système unique.
				 */
				NkThreadPool(const NkThreadPool &) = delete;

				/** @brief Opérateur d'affectation supprimé : pool non-affectable. */
				NkThreadPool &operator=(const NkThreadPool &) = delete;

				/**
				 * @brief Constructeur de déplacement supprimé : non-déplaçable.
				 * @note L'état interne du pool ne peut être transféré entre instances.
				 */
				NkThreadPool(NkThreadPool &&) = delete;

				/** @brief Opérateur de déplacement supprimé : non-déplaçable. */
				NkThreadPool &operator=(NkThreadPool &&) = delete;

				// -------------------------------------------------------------
				// API DE SOUMISSION DE TÂCHES
				// -------------------------------------------------------------

				/**
				 * @fn Enqueue
				 * @brief Soumet une tâche à exécution asynchrone.
				 * @param task Fonction à exécuter dans le pool (déplacée).
				 * @note La tâche est ajoutée à la queue et exécutée par un worker disponible.
				 * @note Si le pool est en shutdown, la tâche est ignorée silencieusement.
				 * @note Garantie noexcept : les erreurs de soumission sont gérées en interne.
				 */
				void Enqueue(NkTask task) noexcept;

				/**
				 * @fn EnqueuePriority
				 * @brief Soumet une tâche avec priorité d'ordonnancement.
				 * @param task Fonction à exécuter dans le pool.
				 * @param priority Priorité dans [-2, +2] : -2=low, 0=normal, +2=high.
				 * @note Les tâches high-priority sont traitées avant les normal/low.
				 * @note Implémentation actuelle : la priorité est ignorée (stub pour extension future).
				 * @note Pour un ordonnancement prioritaire réel, utiliser une queue hiérarchique.
				 */
				void EnqueuePriority(NkTask task, nk_int32 priority = 0) noexcept;

				/**
				 * @fn EnqueueAffinity
				 * @brief Soumet une tâche avec affinité CPU préférée.
				 * @param task Fonction à exécuter dans le pool.
				 * @param cpuCore Index du core CPU préféré (0-based).
				 * @note Si le worker correspondant est idle, la tâche lui est routée directement.
				 * @note Sinon, la tâche tombe dans la queue générale (fallback).
				 * @note Implémentation actuelle : l'affinité est ignorée (stub pour extension future).
				 * @note Utile pour la localité de cache et la réduction des migrations inter-cores.
				 */
				void EnqueueAffinity(NkTask task, nk_uint32 cpuCore) noexcept;

				/**
				 * @fn ParallelFor
				 * @brief Parallélise une boucle sur un range d'itérations.
				 * @tparam Func Type callable prenant un index (size_t) et retournant void.
				 * @param count Nombre total d'itérations à paralléliser.
				 * @param func Fonction à exécuter pour chaque index [0, count).
				 * @param grainSize Nombre d'itérations regroupées par tâche (chunk size).
				 * @note Découpe automatiquement le travail en chunks de taille grainSize.
				 * @note Chaque chunk est soumis comme tâche indépendante via Enqueue().
				 * @note Un grainSize plus grand réduit l'overhead de scheduling mais peut
				 *       déséquilibrer la charge si les itérations ont des durées variables.
				 * @warning La fonction func doit être thread-safe et ne pas dépendre
				 *          de l'ordre d'exécution des itérations.
				 */
				template <typename Func> void ParallelFor(nk_size count, Func &&func, nk_size grainSize = 1) noexcept;

				// -------------------------------------------------------------
				// API DE CONTRÔLE ET REQUÊTES
				// -------------------------------------------------------------

				/**
				 * @fn Join
				 * @brief Attend la completion de toutes les tâches soumises.
				 * @note Bloque le thread appelant jusqu'à ce que la queue soit vide
				 *       ET que tous les workers aient terminé leur tâche courante.
				 * @note Thread-safe : peut être appelé depuis n'importe quel thread.
				 * @note N'est pas affecté par les nouvelles soumissions pendant l'attente :
				 *       si une tâche soumise pendant Join() en crée d'autres, Join() attendra aussi.
				 */
				void Join() noexcept;

				/**
				 * @fn Shutdown
				 * @brief Arrête gracieusement le pool de threads.
				 * @note 1. Marque le pool comme shutdown (nouvelles tâches ignorées)
				 *       2. Notifie tous les workers en attente pour qu'ils terminent
				 *       3. Attend que tous les workers aient terminé leur boucle
				 *       4. Libère les ressources associées aux threads
				 * @note Après Shutdown(), le pool ne peut plus être réutilisé.
				 * @note Appel automatique au destructeur si non appelé explicitement.
				 */
				void Shutdown() noexcept;

				/**
				 * @fn GetNumWorkers
				 * @brief Récupère le nombre de worker threads configurés.
				 * @return Nombre de threads workers (fixé à la construction).
				 * @note Thread-safe : lecture sans mutex car valeur immutable.
				 * @note Ne reflète pas l'état d'activité des threads (certains peuvent être idle).
				 */
				[[nodiscard]] nk_uint32 GetNumWorkers() const noexcept;

				/**
				 * @fn SetWorkerPriority
				 * @brief (19/11/2026) La priorite de scheduling de TOUS les workers (la meme
				 * echelle que NkThread::SetPriority : -2 a +2). Un groupe de fond (cuisson, ciel) passe sous le fil de
				 * l'image.
				 * @param priority La priorité, de -2 (la plus basse) à +2 (la plus haute).
				 */
				void SetWorkerPriority(nk_int32 priority) noexcept;

				/**
				 * @fn GetQueueSize
				 * @brief Récupère le nombre approximatif de tâches en attente.
				 * @return Taille courante de la queue de tâches.
				 * @note Valeur instantanée : peut changer immédiatement après la lecture.
				 * @note Thread-safe : lecture protégée par mutex interne.
				 * @note Utile pour le monitoring et le debugging, pas pour la logique de sync.
				 */
				[[nodiscard]] nk_size GetQueueSize() const noexcept;

				/**
				 * @fn GetTasksCompleted
				 * @brief Récupère le nombre total de tâches complétées depuis le démarrage.
				 * @return Compteur cumulatif de tâches exécutées avec succès.
				 * @note Thread-safe : lecture protégée par mutex interne.
				 * @note Ne décrémente jamais : valeur monotone croissante.
				 * @note Utile pour les métriques de performance et le profiling.
				 */
				[[nodiscard]] nk_uint64 GetTasksCompleted() const noexcept;

				/**
				 * @fn GetGlobal
				 * @brief Récupère le pool global singleton (lazy initialization).
				 * @return Référence vers l'instance unique de NkThreadPool.
				 * @note Thread-safe : initialisation garantie par C++11 magic static.
				 * @note Configure automatiquement le nombre de workers = cores logiques.
				 * @note Pratique pour l'accès rapide sans gestion manuelle du cycle de vie.
				 * @warning Le singleton persiste jusqu'à la fin du programme :
				 *          éviter de l'utiliser dans des bibliothèques chargées dynamiquement.
				 */
				static NkThreadPool &GetGlobal() noexcept;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS (implémentation Pimpl)
				// -------------------------------------------------------------

				/**
				 * @brief Pointeur unique vers l'implémentation interne.
				 * @note NkThreadPoolImpl est définie dans le fichier .cpp.
				 * @note Permet de cacher les détails d'implémentation et de réduire
				 *       les dépendances de compilation pour les utilisateurs du header.
				 */
				memory::NkUniquePtr<NkThreadPoolImpl> mImpl;
		};

	} // namespace threading
} // namespace nkentseu

#endif

// =============================================================================
// IMPLÉMENTATIONS TEMPLATE (dans le header car templates)
// =============================================================================

namespace nkentseu {
	namespace threading {

		// ---------------------------------------------------------------------
		// Méthode template : ParallelFor
		// ---------------------------------------------------------------------
		// Parallélise une boucle en découpant le range [0, count) en chunks
		// de taille grainSize, puis soumet chaque chunk comme tâche indépendante.
		//
		// Algorithme :
		//   1. Pour i = 0 à count par pas de grainSize :
		//      a. Calculer end = min(i + grainSize, count)
		//      b. Créer un lambda capturant func, i, end par copie/move
		//      c. Soumettre le lambda via Enqueue() pour exécution asynchrone
		//
		// Choix de grainSize :
		//   - Petit (1-10) : meilleur équilibrage de charge, plus d'overhead de scheduling
		//   - Grand (100-1000) : moins d'overhead, risque de déséquilibre si tâches hétérogènes
		//   - Règle empirique : grainSize = max(1, count / (numWorkers * 4))
		//
		// Thread-safety de func :
		//   - La fonction func peut être appelée simultanément depuis plusieurs threads
		//   - Elle doit être thread-safe ou opérer sur des données disjointes par index
		//   - Exemple safe : data[idx] = compute(idx) si data est un tableau pré-alloué
		//   - Exemple unsafe : sharedVector.push_back(...) sans synchronisation
		// ---------------------------------------------------------------------
		template <typename Func>
		inline void NkThreadPool::ParallelFor(nk_size count, Func &&func, nk_size grainSize) noexcept {
			if (count == 0 || grainSize == 0) {
				return;
			}

			for (nk_size i = 0; i < count; i += grainSize) {
				const nk_size end = (i + grainSize < count) ? i + grainSize : count;

				Enqueue([func = traits::NkForward<Func>(func), i, end]() mutable {
					for (nk_size idx = i; idx < end; ++idx) {
						func(idx);
					}
				});
			}
		}

	} // namespace threading
} // namespace nkentseu

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================