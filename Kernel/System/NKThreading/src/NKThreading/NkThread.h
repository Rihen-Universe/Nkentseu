// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkThread.h
// =============================================================================
// Description :
//   Wrapper C++ multiplateforme autour des threads natifs du système
//   d'exploitation. Fournit une API unifiée pour la création et la gestion
//   de threads avec support des fonctionnalités avancées (nom, affinité, priorité).
//
// Caractéristiques :
//   - Abstraction native : CreateThread/Win32 (Windows), pthread (POSIX)
//   - Sémantique de déplacement pour transfert de propriété de thread
//   - Gestion RAII : Detach() automatique au destructeur si thread joinable
//   - Fonctionnalités avancées : SetName, SetAffinity, SetPriority
//   - Garantie noexcept sur toutes les opérations publiques
//
// Algorithmes implémentés :
//   - ThreadEntry : point d'entrée statique avec transfert de contexte via heap
//   - MoveFrom : transfert atomique des handles natifs entre instances
//   - GetID/GetCurrentThreadId : extraction portable d'identifiant thread
//   - SetName : conversion UTF-8 → plateforme native (WideChar/pthread_setname_np)
//
// Types disponibles :
//   NkThread : wrapper de thread natif avec API C++ moderne
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkThread.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le fil d'exécution multiplateforme : création, attente, nom, priorité, affinité.
 * @ingroup ThreadingPrimitives
 * @note Exemple compilé : Docs/exemples/System/NKThreading/fils.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/fil_execution.cpp (les fragments de a_compiler/NkThread.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkThread.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_THREAD_H__
#define __NKENTSEU_THREADING_THREAD_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"
#include "NKPlatform/NkPlatformDetect.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKThreading/NkThreadingApi.h"

// Inclusions système conditionnelles pour les primitives de threading natif
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <stdint.h>
#include <pthread.h>
#include <sched.h>
#include <string.h>
#if defined(NKENTSEU_PLATFORM_LINUX)
#include <sys/syscall.h>
#include <sys/types.h>
#endif
#include <unistd.h>
#endif

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
namespace nkentseu {

	// =====================================================================
	// SOUS-NAMESPACE : threading
	// =====================================================================
	namespace threading {

		/**
		 * @class NkThread
		 * @brief Wrapper C++ pour thread natif du système d'exploitation.
		 *
		 * Représentation interne :
		 *   - Windows : HANDLE + DWORD (thread ID) via CreateThread
		 *   - POSIX   : pthread_t + flag joinable via pthread_create
		 *
		 * Invariant de production :
		 *   - Un thread est soit joinable, soit détaché, soit non-initialisé
		 *   - Après Join() ou Detach(), le thread n'est plus joinable
		 *   - Le destructeur appelle Detach() si le thread est encore joinable
		 *
		 * Sémantique de propriété :
		 *   - Non-copiable : un thread OS ne peut être dupliqué
		 *   - Déplaçable : transfert de propriété via move semantics
		 *   - RAII : nettoyage automatique des ressources au destructeur
		 *
		 * Fonctionnalités avancées :
		 *   - SetName : nommage du thread pour debugging/profiling
		 *   - SetAffinity : pinning sur un core CPU spécifique
		 *   - SetPriority : ajustement de la priorité de scheduling
		 *   - GetCurrentCore : requête du core d'exécution courant
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkThread {
			public:
				// -------------------------------------------------------------
				// TYPE ALIAS ET MÉTA-INFORMATIONS
				// -------------------------------------------------------------

				/**
				 * @typedef ThreadFunc
				 * @brief Type de fonction exécutable par le thread.
				 * @note Basé sur NkFunction<void(void *userData)> : la fonction reçoit un pointeur de données (nullptr
				 * par défaut), même si elle l'ignore.
				 */
				using ThreadFunc = NkFunction<void(void *userData)>;

				/**
				 * @typedef ThreadId
				 * @brief Type d'identifiant unique de thread.
				 * @note nk_uint64 pour compatibilité multiplateforme.
				 */
				using ThreadId = nk_uint64;

				// -------------------------------------------------------------
				// CONSTRUCTEURS ET DESTRUCTEUR
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur par défaut : thread non-initialisé.
				 * @note Garantie noexcept : aucune allocation ni exception.
				 * @note Le thread n'est pas joinable : Joinable() retourne false.
				 */
				NkThread() noexcept;

				/**
				 * @fn NkThread
				 * @brief Constructeur avec fonction : crée et démarre le thread.
				 * @tparam Func Type callable compatible avec void(void *) : une lambda s'écrit `[](void *) { ... }` ;
				 * `[]() { ... }` ne compile pas.
				 * @param func Fonction à exécuter dans le nouveau thread.
				 * @note Garantie noexcept : les échecs de création sont gérés en interne.
				 * @note Le thread démarre immédiatement après construction.
				 */
				template <typename Func,
						  typename = traits::NkEnableIf_t<!traits::NkIsSame_v<traits::NkDecay_t<Func>, NkThread>>>
				explicit NkThread(Func &&func) noexcept : NkThread() {
					Start(ThreadFunc(traits::NkForward<Func>(func)));
				}

				/**
				 * @brief Destructeur : détache automatiquement si thread joinable.
				 * @note Garantie noexcept : nettoyage toujours sûr.
				 * @note Évite les fuites de ressources thread en cas d'oubli de Join/Detach.
				 * @warning Ne pas détruire un NkThread pendant que le thread OS est encore en exécution
				 *          si la fonction du thread accède à des données locales du destructeur.
				 */
				~NkThread();

				// -------------------------------------------------------------
				// SÉMANTIQUE DE DÉPLACEMENT (MOVE-ONLY)
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur de déplacement : transfère la propriété du thread.
				 * @param other Instance source dont la propriété est transférée.
				 * @note L'instance source devient non-initialisée après le déplacement.
				 * @note Le thread OS continue son exécution : seul le handle C++ est transféré.
				 */
				NkThread(NkThread &&other) noexcept {
					MoveFrom(other);
				}

				/**
				 * @fn operator=
				 * @brief Opérateur d'affectation par déplacement.
				 * @param other Instance source dont la propriété est transférée.
				 * @return Référence vers cette instance après transfert.
				 * @note Détache le thread courant si joinable avant le transfert.
				 */
				NkThread &operator=(NkThread &&other) noexcept {
					if (this != &other) {
						if (Joinable()) {
							Detach();
						}
						MoveFrom(other);
					}
					return *this;
				}

				// -------------------------------------------------------------
				// RÈGLES DE COPIE (INTERDITES)
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur de copie supprimé : thread non-copiable.
				 * @note Un thread OS représente une ressource système unique.
				 */
				NkThread(const NkThread &) = delete;

				/** @brief Opérateur d'affectation supprimé : thread non-affectable. */
				NkThread &operator=(const NkThread &) = delete;

				// -------------------------------------------------------------
				// API DE CONTRÔLE DU THREAD (Join/Detach)
				// -------------------------------------------------------------

				/**
				 * @fn Join
				 * @brief Attend la fin d'exécution du thread (bloquant).
				 * @note Bloque le thread appelant jusqu'à ce que le thread cible termine.
				 * @note Après Join(), le thread n'est plus joinable : Joinable() retourne false.
				 * @note Libère les ressources système associées au thread (handle pthread/Win32).
				 * @warning Ne pas appeler Join() sur un thread déjà détaché ou non-initialisé.
				 * @warning Ne pas appeler Join() depuis le thread lui-même = deadlock.
				 */
				void Join() noexcept;

				/**
				 * @fn Detach
				 * @brief Détache le thread : exécution indépendante jusqu'à completion.
				 * @note Le thread continue son exécution même après destruction du NkThread.
				 * @note Les ressources système sont libérées automatiquement à la fin du thread.
				 * @note Après Detach(), le thread n'est plus joinable : Join() n'est plus possible.
				 * @warning Ne pas accéder aux données locales du thread créateur après Detach().
				 */
				void Detach() noexcept;

				/**
				 * @fn Joinable
				 * @brief Vérifie si le thread est joinable (peut être joint).
				 * @return true si le thread a été créé et ni Join() ni Detach() n'a été appelé.
				 * @note Thread-safe : peut être appelé depuis n'importe quel thread.
				 * @note Non-bloquant : retourne immédiatement dans tous les cas.
				 */
				[[nodiscard]] nk_bool Joinable() const noexcept;

				// -------------------------------------------------------------
				// API D'IDENTIFICATION (Thread ID)
				// -------------------------------------------------------------

				/**
				 * @fn GetID
				 * @brief Récupère l'identifiant unique du thread.
				 * @return ThreadId opaque représentant le thread OS sous-jacent.
				 * @note Retourne 0 si le thread n'est pas joinable (non-initialisé/détaché).
				 * @note L'identifiant est stable pendant toute la vie du thread OS.
				 * @note Peut être comparé avec GetCurrentThreadId() pour l'auto-détection.
				 */
				[[nodiscard]] ThreadId GetID() const noexcept;

				/**
				 * @fn GetCurrentThreadId
				 * @brief Récupère l'identifiant du thread courant.
				 * @return ThreadId du thread qui appelle cette méthode.
				 * @note Fonction statique : peut être appelée sans instance NkThread.
				 * @note Utile pour le logging, le debugging, et l'auto-détection.
				 */
				[[nodiscard]] static ThreadId GetCurrentThreadId() noexcept;

				// -------------------------------------------------------------
				// API DE CONFIGURATION AVANCÉE
				// -------------------------------------------------------------

				/**
				 * @fn SetName
				 * @brief Définit un nom lisible pour le thread (debugging/profiling).
				 * @param name Chaîne UTF-8 représentant le nom du thread.
				 * @note Windows : utilise SetThreadDescription() (Kernel32.dll, Windows 10+).
				 * @note Linux  : utilise pthread_setname_np() (limite 16 caractères).
				 * @note macOS : utilise pthread_setname_np() uniquement sur le thread courant.
				 * @note Ignoré silencieusement si name est null/vide ou plateforme non-supportée.
				 * @warning Sur Linux, le nom est tronqué à 15 caractères + null terminator.
				 */
				void SetName(const nk_char *name) noexcept;

				/**
				 * @fn SetAffinity
				 * @brief Définit l'affinité CPU : pinning sur un core spécifique.
				 * @param cpuCore Index du core CPU (0 = premier core, 1 = deuxième, etc.).
				 * @note Windows : utilise SetThreadAffinityMask() avec bitmask.
				 * @note Linux  : utilise pthread_setaffinity_np() avec cpu_set_t.
				 * @note Ignoré silencieusement si cpuCore est hors limites ou plateforme non-supportée.
				 * @warning Le pinning peut dégrader les performances si mal utilisé (load imbalance).
				 * @warning Sur les systèmes avec CPU hotplug, le core spécifié peut devenir indisponible.
				 */
				void SetAffinity(nk_uint32 cpuCore) noexcept;

				/**
				 * @fn SetPriority
				 * @brief Définit la priorité de scheduling du thread.
				 * @param priority Valeur dans [-2, +2] : -2=lowest, 0=normal, +2=highest.
				 * @note Windows : mappe vers THREAD_PRIORITY_* constants natifs.
				 * @note POSIX  : mappe vers [minPriority, maxPriority] via interpolation linéaire.
				 * @note Ignoré silencieusement si le thread n'est pas joinable ou plateforme non-supportée.
				 * @warning Les priorités élevées peuvent affamer d'autres threads : utiliser avec précaution.
				 * @warning Sur Linux, peut nécessiter des privilèges CAP_SYS_NICE pour les priorités temps-réel.
				 */
				void SetPriority(nk_int32 priority) noexcept;

				/**
				 * @fn GetCurrentCore
				 * @brief Récupère l'index du core CPU sur lequel le thread courant s'exécute.
				 * @return Index du core (0-based), ou 0 en cas d'erreur/plattform non-supportée.
				 * @note Fonction membre const : peut être appelée sur n'importe quelle instance.
				 * @note Retourne le core du thread appelant, pas nécessairement celui de *this.
				 * @note Utile pour le profiling, le debugging, et l'optimisation d'affinité.
				 */
				[[nodiscard]] nk_uint32 GetCurrentCore() const noexcept;

			private:
				// -------------------------------------------------------------
				// STRUCTURE INTERNE : ThreadStartData
				// -------------------------------------------------------------
				// Données de contexte transférées au nouveau thread via heap.
				// Allouée dans Start(), libérée dans ThreadEntry() après transfert.
				// =================================================================
				struct ThreadStartData {
						/**
						 * @brief Constructeur : déplace la fonction dans le contexte.
						 * @param function Fonction à exécuter dans le nouveau thread.
						 */
						explicit ThreadStartData(ThreadFunc &&function) noexcept;

						ThreadFunc Function; ///< Fonction à exécuter (transférée par move)
				};

				// -------------------------------------------------------------
				// MÉTHODES PRIVÉES (implémentation interne)
				// -------------------------------------------------------------

			public:
				/**
				 * @fn Start
				 * @brief Démarre l'exécution du thread avec la fonction spécifiée.
				 * @param function Fonction à exécuter dans le nouveau thread.
				 * @note Détache le thread courant si déjà joinable avant de créer le nouveau.
				 * @note Alloue ThreadStartData sur le heap pour transfert inter-thread.
				 * @note En cas d'échec de création, libère startData et marque non-joinable.
				 */
				void Start(ThreadFunc &&function) noexcept;

			private:
				/**
				 * @brief Transfère les membres natifs depuis une autre instance.
				 * @param other Instance source dont les handles sont transférés.
				 * @note Met à jour les membres natifs et invalide l'instance source.
				 * @note Utilisé par le constructeur de déplacement et operator=.
				 */
				void MoveFrom(NkThread &other) noexcept;

/**
 * @brief Point d'entrée statique pour le thread OS.
 * @param userData Pointeur vers ThreadStartData allouée sur le heap.
 * @note Extrait la fonction, libère startData, exécute la fonction.
 * @note Retourne 0/nullptr selon la plateforme (convention OS).
 */
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				static DWORD WINAPI ThreadEntry(LPVOID userData);
#else
				static void *ThreadEntry(void *userData);
#endif

				// -------------------------------------------------------------
				// MEMBRES PRIVÉS (données internes)
				// -------------------------------------------------------------

#if defined(NKENTSEU_PLATFORM_WINDOWS)
				HANDLE mHandle;	 ///< Handle Win32 du thread (nullptr si non-initialisé)
				DWORD mThreadId; ///< Identifiant numérique du thread (0 si non-initialisé)
#else
				pthread_t mThread; ///< Handle pthread du thread
				nk_bool mJoinable; ///< Flag indiquant si le thread peut être joint
#endif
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
		// Constructeur template : création et démarrage du thread
		// ---------------------------------------------------------------------
		// Déduit le type de fonction via forwarding, l'enveloppe dans ThreadFunc,
		// puis délègue au constructeur par défaut + Start().
		//
		// Garantie noexcept :
		//   - NkFunction construction peut échouer silencieusement (état null)
		//   - Start() gère les échecs de création de thread en interne
		//   - Aucune exception ne peut être propagée vers l'appelant
		// ---------------------------------------------------------------------

	}
} // namespace nkentseu

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================