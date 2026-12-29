// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkGameplayEventBus.h
// =============================================================================
// Description :
//   NkGameplayEventBus : le système d'événements gameplay de l'ECS.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
#pragma once
// =============================================================================
// Events/NkGameplayEventBus.h — v2 (STL-free public surface)
// =============================================================================
/**
 * @file NkGameplayEventBus.h
 * @brief Définition de NkGameplayEventBus : système d'événements gameplay pour l'ECS.
 *
 * Un canal typé par type d'événement (NkEventChannel<T>) ; émission tout de suite (Emit) ou en file (Queue,
 * vidée par Drain) ; abonnés typés (Subscribe<T>) ou sans gabarit (SubscribeRaw, pour les scripts). Le bus
 * rend son verrou avant d'appeler les abonnés ; un abonné typé est appelé sous le verrou de SON canal.
 * @ingroup ECSWorld
 * @note Exemple compilé : Docs/exemples/Runtime/NKECS/evenements.cpp. Exemples et ancien texte non compilés :
 *       Docs/exemples/Runtime/NKECS/a_compiler/NkGameplayEventBus.md
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @version 2.0
 * @date 2026
 */

#include "NKECS/NkECSDefines.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"

namespace nkentseu {
	namespace ecs {

// Macro documentaire — sans effet sur le code, pour annotation Doxygen
#define NK_EVENT(Type) /* no-op */

		// =====================================================================
		// 🎭 IEventQueue — Interface type-erased pour les canaux d'événements
		// =====================================================================
		/**
		 * @struct IEventQueue
		 * @brief Interface polymorphique pour la gestion des files d'événements.
		 *
		 * 🔹 Objectif : Permettre le stockage hétérogène de canaux typés
		 *    (NkEventChannel<T>) dans un conteneur non-template (NkGameplayEventBus).
		 *
		 * 🔹 Méthodes virtuelles :
		 *    • Drain() : exécute tous les événements en attente dans la file
		 *    • Clear() : vide la file sans exécuter les événements
		 *    • Empty() : vérifie si la file est vide
		 *
		 * @note Interface minimale — les méthodes typées (Subscribe, Emit, etc.)
		 *       sont exposées via NkEventChannel<T> et NkGameplayEventBus.
		 *
		 * @warning Destructeur virtuel noexcept : essentiel pour la suppression
		 *          correcte des objets dérivés via pointeur de base.
		 * @ingroup ECSWorld
		 */
		struct IEventQueue {
				/**
				 * @brief Destructeur virtuel, pour détruire un canal par son interface.
				 * @note Défini dans le .cpp (fonction clé : la table virtuelle est émise dans une seule unité).
				 */
				virtual ~IEventQueue() noexcept;

				/**
				 * @fn Drain
				 * @brief Exécute tous les événements en attente dans la file.
				 * @note Appelle les handlers pour chaque événement, puis vide la file.
				 */
				virtual void Drain() noexcept = 0;

				/**
				 * @fn Clear
				 * @brief Vide la file sans exécuter les événements en attente.
				 * @note Utile pour annuler des événements différés non encore traités.
				 */
				virtual void Clear() noexcept = 0;

				/**
				 * @fn Empty
				 * @brief Vérifie si la file contient des événements en attente.
				 * @return true si la file est vide, false sinon.
				 */
				virtual bool Empty() const noexcept = 0;

				/**
				 * @fn EmitErased
				 * @brief (25/11/2026, scripts) Émission EFFACÉE de type : l'appelant garantit que
				 *        `event` pointe un événement du type de ce canal (NkGameplayEventBus::EmitRaw).
				 * @note Non pure : un canal qui ne la surcharge pas ignore l'émission.
				 */
				virtual void EmitErased(const void * /*event*/) noexcept {
				}
		};

		// =====================================================================
		// 📡 NkEventChannel<T> — Canal typé pour événements de type T
		// =====================================================================
		/**
		 * @class NkEventChannel
		 * @brief Canal thread-safe pour l'émission et la réception d'événements de type T.
		 *
		 * @tparam T Type de l'événement géré par ce canal (doit être copiable/movable).
		 *
		 * 🔹 Responsabilités :
		 *    • Gestion des abonnements (Subscribe/Unsubscribe) avec IDs uniques
		 *    • Émission immédiate (Emit) à tous les handlers actifs
		 *    • File d'attente différée (Queue) avec exécution contrôlée (Drain)
		 *    • Thread-safety via NkMutex sur toutes les opérations publiques
		 *    • Purge automatique des handlers désactivés lors du Drain()
		 *
		 * 🔹 Pattern Deferred (Queue/Drain) :
		 *    • Queue() ajoute un événement à une file interne sans exécution immédiate
		 *    • Drain() exécute tous les événements en file, puis purge les handlers inactifs
		 *    • Essentiel pour éviter les modifications de structure pendant l'itération ECS
		 *
		 * 🔹 Gestion mémoire :
		 *    • Handlers stockés dans NkVector<HandlerEntry> — pas d'allocation par handler
		 *    • File d'attente dans NkVector<T> — allocation unique au premier Queue()
		 *    • Swap local dans Drain() pour éviter la réentrance et les itérations invalides
		 *
		 * @warning Ne pas conserver de références aux événements émis au-delà du callback :
		 *          l'événement peut être temporaire (rvalue) ou détruit après Drain().
		 * @note Exemple compilé (par le bus, qui crée les canaux) : Docs/exemples/Runtime/NKECS/evenements.cpp.
		 * @ingroup ECSWorld
		 */
		template <typename T> class NkEventChannel final : public IEventQueue {
			public:
				/**
				 * @typedef Handler
				 * @brief Type du callback handler : fonction prenant const T& en argument
				 */
				using Handler = NkFunction<void(const T &)>;

				/**
				 * @typedef HandleId
				 * @brief Type des IDs de subscription pour ce canal
				 */
				using HandleId = uint32;

				/** @brief L'identifiant d'abonnement invalide. */
				static constexpr HandleId kInvalidHandle = 0xFFFFFFFFu;

				// ── Abonnement / Désabonnement ─────────────────────────────
				/**
				 * @fn Subscribe
				 * @brief Souscrit un handler à ce canal d'événements.
				 * @param handler Callback à exécuter lors de l'émission d'un événement.
				 * @return HandleId unique pour désabonnement ultérieur.
				 *
				 * 🔹 Comportement :
				 *    • Le handler est copié/moved dans un HandlerEntry interne
				 *    • L'ID est généré incrémentalement (mNextId++) — unique par canal
				 *    • Thread-safe via NkLockGuard sur mMutex
				 *
				 * @note Le handler reçoit l'événement par const reference — pas de copie.
				 *       Si le handler doit modifier l'événement, utiliser un type mutable.
				 *
				 * @warning Les handlers sont appelés dans l'ordre d'abonnement.
				 *          Ne pas compter sur un ordre spécifique pour la logique métier.
				 */
				HandleId Subscribe(Handler handler) noexcept;

				/**
				 * @fn Unsubscribe
				 * @brief Désabonne un handler précédemment souscrit.
				 * @param id HandleId retourné par Subscribe().
				 *
				 * 🔹 Mécanisme :
				 *    • Recherche linéaire du handler par ID dans mHandlers
				 *    • Marquage comme inactif (active=false) plutôt que suppression immédiate
				 *    • La purge effective a lieu au prochain Drain() pour sécurité d'itération
				 *
				 * @note Silencieusement ignoré si l'ID n'est pas trouvé (robustesse).
				 *       Un handler désactivé n'est plus appelé, mais reste en mémoire
				 *       jusqu'au prochain Drain() qui le purge définitivement.
				 */
				void Unsubscribe(HandleId id) noexcept;

				// ── Émission immédiate ─────────────────────────────────────
				/**
				 * @fn Emit
				 * @brief Émet un événement à tous les handlers actifs immédiatement.
				 * @param event Événement à émettre (copié par const reference).
				 *
				 * 🔹 Comportement :
				 *    • Parcours séquentiel de tous les handlers actifs
				 *    • Appel synchrone de chaque handler avec l'événement
				 *    • Thread-safe via NkLockGuard — bloque les autres threads
				 *
				 * @warning ⚠️ Ne pas appeler Emit() pendant l'itération sur une query ECS
				 *          si les handlers peuvent modifier la structure du monde.
				 *          Préférer Queue() + Drain() différé dans ce cas.
				 *
				 * @note Les handlers sont appelés dans l'ordre d'abonnement.
				 *       Un handler peut désabonner un autre handler pendant l'appel,
				 *       mais le changement ne sera effectif qu'après Drain().
				 */
				void Emit(const T &event) noexcept;

				// ── File différée : Queue / Drain ──────────────────────────
				/**
				 * @fn Queue
				 * @brief Ajoute un événement à la file d'attente pour exécution différée.
				 * @param event Événement à queue (copié par const reference).
				 *
				 * 🔹 Pourquoi différer ?
				 *    • Sécurité : évite les modifications de structure pendant l'itération
				 *    • Performance : batche plusieurs événements pour un seul parcours handlers
				 *    • Flexibilité : permet d'annuler (Clear()) avant exécution
				 *
				 * @note L'événement est copié dans mQueue — assurez-vous que T est copiable.
				 *       Pour éviter la copie, utiliser Queue(T&&) avec sémantique de move.
				 */
				void Queue(const T &event) noexcept;

				/**
				 * @fn Queue
				 * @brief Version avec sémantique de move pour Queue().
				 * @param event Événement à queue (déplacé pour éviter la copie).
				 *
				 * @note Utile pour les événements lourds (conteneurs, strings, etc.).
				 *       L'événement source est dans un état valide mais indéfini après l'appel.
				 */
				void Queue(T &&event) noexcept;

				// ── Implémentation de IEventQueue ──────────────────────────
				/**
				 * @brief Exécute tous les événements en file et purge les handlers inactifs.
				 *
				 * 🔹 Algorithme détaillé :
				 *    1. Swap local : isole mQueue dans toDispatch pour éviter la réentrance
				 *    2. Pour chaque événement dans toDispatch :
				 *       • Parcours de tous les handlers actifs
				 *       • Appel du handler avec l'événement courant
				 *    3. Purge des handlers désactivés (write-pointer pattern) :
				 *       • Parcours de lecture (r) et écriture (write) simultanés
				 *       • Copie uniquement des handlers actifs vers le début du vecteur
				 *       • Resize final pour tronquer les entrées inactives en fin de vecteur
				 *
				 * 🔹 Sécurité :
				 *    • Le swap local empêche les nouveaux Queue() d'être exécutés
				 *      prématurément pendant le Drain() (évite boucles infinies)
				 *    • La purge différée des handlers évite l'invalidation d'itérateurs
				 *      si un handler se désabonne pendant l'exécution
				 *
				 * @note À appeler à la fin de chaque frame ou phase de mise à jour gameplay.
				 *       Typiquement : world.FlushDeferred(); bus.Drain();
				 */
				void Drain() noexcept override;

				/**
				 * @brief Vide la file d'attente sans exécuter les événements.
				 * @note Utile pour annuler des événements différés (ex: changement de niveau).
				 */
				void Clear() noexcept override;

				/**
				 * @brief Vérifie si la file contient des événements en attente.
				 * @return true si mQueue est vide, false sinon.
				 */
				bool Empty() const noexcept override;

				/**
				 * @brief Émet un événement passé sans type aux abonnés typés de ce canal.
				 * @param event Adresse d'un T ; rien n'est fait si elle est nulle.
				 */
				void EmitErased(const void *event) noexcept override {
					if (event != nullptr) {
						Emit(*static_cast<const T *>(event));
					}
				}

				// ── Métriques et debug ─────────────────────────────────────
				/**
				 * @fn HandlerCount
				 * @brief Retourne le nombre de handlers actuellement souscrits.
				 * @return Nombre d'entrées dans mHandlers (actives + inactives avant purge).
				 *
				 * @note Thread-safe via NkLockGuard — peut être appelé depuis n'importe quel thread.
				 *       Pour des métriques performance-critical, envisager un compteur atomique.
				 */
				[[nodiscard]] uint32 HandlerCount() const noexcept;

			private:
				/**
				 * @struct HandlerEntry
				 * @brief Représente un handler souscrit avec son état d'activation.
				 */
				struct HandlerEntry {
						HandleId id; ///< ID unique pour désabonnement
						Handler fn;	 ///< Callback à exécuter
						bool active; ///< Flag d'activation (false = marqué pour purge)
				};

				// Mutex pour thread-safety sur toutes les opérations publiques. RÉCURSIF (26/12/2026) : Emit et Drain
				// appellent les rappels verrou tenu ; un rappel qui se désabonne (Unsubscribe) ou poste un événement
				// (Queue) sur le même canal reprenait ce verrou sur le même fil et bloquait pour toujours.
				mutable threading::NkRecursiveMutex mMutex;

				// Liste des handlers souscrits (actifs et inactifs avant purge)
				NkVector<HandlerEntry> mHandlers;

				// File d'attente des événements à exécuter au prochain Drain()
				NkVector<T> mQueue;

				// Compteur incrémental pour génération d'IDs uniques
				HandleId mNextId = 1u;
		};

		// =====================================================================
		// 🚌 NkGameplayEventBus — Façade principale pour événements gameplay
		// =====================================================================
		/**
		 * @class NkGameplayEventBus
		 * @brief Orchestrateur centralisant la gestion des événements gameplay typés.
		 *
		 * 🔹 Responsabilités :
		 *    • Création et gestion dynamique de canaux NkEventChannel<T> par type d'événement
		 *    • Encodage des SubscriptionId pour désabonnement type-safe (typeId << 32 | handleId)
		 *    • Thread-safety globale via NkMutex sur les opérations de gestion de canaux
		 *    • Drain/Clear coordonnés sur tous les canaux actifs
		 *
		 * 🔹 Architecture interne :
		 *    • Tableau fixe mEntries[kMaxChannels] pour stockage inline des canaux
		 *    • Placement-new dans storage[] pour éviter les allocations heap par canal
		 *    • Recherche linéaire par TypeId pour GetOrCreate/Find — O(n) mais n ≤ 256
		 *
		 * 🔹 Différence avec EventBus (moteur) :
		 *    • NkGameplayEventBus : événements métier entre systèmes ECS (DamageEvent, QuestCompleted)
		 *    • EventBus (Core) : événements bas-niveau plateforme (NkKeyPressEvent, NkWindowResize)
		 *    • Les deux peuvent coexister — choisir selon le niveau d'abstraction
		 *
		 * @warning NkGameplayEventBus n'est PAS un singleton global — instanciez-le
		 *          dans votre NkWorld ou GameManager selon l'architecture souhaitée.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKECS/evenements.cpp. L'objet est gros (tableau de
		 *       canaux de taille fixe) : l'exemple le crée par new.
		 * @ingroup ECSWorld
		 */
		class NkGameplayEventBus {
			public:
				/**
				 * @typedef SubscriptionId
				 * @brief Type des IDs de subscription : encodage 64 bits.
				 *
				 * 🔹 Layout :
				 *    • Bits 63-32 : TypeId de l'événement (via NkTypeRegistry)
				 *    • Bits 31-0  : HandleId local au canal (via NkEventChannel<T>)
				 *
				 * 🔹 Avantages :
				 *    • Désabonnement type-safe : Unsubscribe<T>(id) vérifie que le TypeId correspond
				 *    • Pas de collision entre canaux : même HandleId, TypeId différent → ID différent
				 *    • Compact : un uint64 suffit pour identifier globalement un abonnement
				 *
				 * @note L'encodage est interne — les utilisateurs manipulent opaque SubscriptionId.
				 */
				using SubscriptionId = uint64;

				// ── Abonnement / Désabonnement ─────────────────────────────
				/**
				 * @fn Subscribe
				 * @brief Souscrit un handler à un type d'événement T.
				 * @tparam T Type de l'événement à écouter.
				 * @tparam Fn Type du callable (fonction, lambda, functor).
				 * @param fn Callback à exécuter lors de l'émission d'un événement de type T.
				 * @return SubscriptionId unique pour désabonnement ultérieur.
				 *
				 * 🔹 Mécanisme :
				 *    1. GetOrCreate<T>() : récupère ou crée le canal NkEventChannel<T>
				 *    2. channel.Subscribe() : enregistre le handler, retourne un HandleId local
				 *    3. Encodage : (TypeId<T> << 32) | HandleId → SubscriptionId global
				 *
				 * @note Thread-safe via NkLockGuard sur mMutex du bus.
				 *       Le premier Subscribe<T>() alloue le canal inline (placement-new).
				 *
				 * @warning Le handler reçoit const T& — ne pas modifier l'événement sauf si T
				 *          est explicitement mutable. Pour des modifications, utiliser
				 *          un événement wrapper avec champs mutable ou pointer.
				 */
				template <typename T, typename Fn> SubscriptionId Subscribe(Fn &&fn) noexcept;

				/**
				 * @fn Unsubscribe
				 * @brief Désabonne un handler précédemment souscrit.
				 * @tparam T Type de l'événement (doit correspondre au Subscribe original).
				 * @param id SubscriptionId retourné par Subscribe<T>().
				 *
				 * 🔹 Vérification de type :
				 *    • Extrait le HandleId local : id & 0xFFFFFFFF
				 *    • Trouve le canal par TypeId<T>() — retourne nullptr si type inconnu
				 *    • Appelle channel.Unsubscribe(handleId) si le canal existe
				 *
				 * @note Silencieusement ignoré si :
				 *    • Le type T n'a jamais eu de canal créé
				 *    • Le HandleId n'existe plus (déjà désabonné ou purgé)
				 *
				 * @warning Ne pas désabonner un handler pendant son propre exécution —
				 *          le marquage comme inactif est sûr, mais la purge effective
				 *          n'aura lieu qu'au prochain Drain().
				 */
				template <typename T> void Unsubscribe(SubscriptionId id) noexcept;

				// ── Émission immédiate ─────────────────────────────────────
				/**
				 * @fn Emit
				 * @brief Émet un événement de type T à tous les handlers souscrits.
				 * @tparam T Type de l'événement à émettre.
				 * @param event Événement à émettre (copié par const reference).
				 *
				 * 🔹 Comportement :
				 *    • Trouve le canal NkEventChannel<T> via Find<T>()
				 *    • Si trouvé : appelle channel.Emit(event) — exécution synchrone
				 *    • Si non trouvé : aucun handler n'est appelé (silencieux)
				 *
				 * @warning ⚠️ Emit() est synchrone et bloque le thread courant via NkLockGuard.
				 *          Éviter les handlers lourds ou bloquants pour ne pas ralentir
				 *          l'émetteur. Pour du découplage temporel, utiliser Queue().
				 */
				template <typename T> void Emit(const T &event) noexcept;

				/**
				 * @fn Emit
				 * @brief Version avec sémantique de move pour Emit().
				 * @tparam T Type de l'événement.
				 * @param event Événement à émettre (déplacé pour éviter la copie).
				 *
				 * @note Utile pour les événements contenant des conteneurs ou strings.
				 *       L'événement source est dans un état valide mais indéfini après l'appel.
				 */
				template <typename T> void Emit(T &&event) noexcept;

				// ── File différée : Queue / Drain ──────────────────────────
				/**
				 * @fn Queue
				 * @brief Ajoute un événement de type T à la file d'attente différée.
				 * @tparam T Type de l'événement.
				 * @param event Événement à queue (copié par const reference).
				 *
				 * 🔹 Pourquoi Queue() ?
				 *    • Sécurité : évite les modifications de structure ECS pendant l'itération
				 *    • Performance : batche plusieurs événements pour un seul parcours handlers
				 *    • Flexibilité : permet Clear() pour annuler avant exécution
				 *
				 * @note GetOrCreate<T>() garantit que le canal existe — allocation inline
				 *       au premier appel pour ce type. Thread-safe via NkLockGuard.
				 */
				template <typename T> void Queue(const T &event) noexcept;

				/**
				 * @fn Queue
				 * @brief Version avec sémantique de move pour Queue().
				 * @tparam T Type de l'événement.
				 * @param event Événement à queue (déplacé pour éviter la copie).
				 */
				template <typename T> void Queue(T &&event) noexcept;

				// ── (25/11/2026, scripts) Événements SANS GABARIT ────────────
				// Pour les hôtes de script et le Blueprint : le type d'événement est désigné par son
				// identifiant NkTypeRegistry (IdOf<T>() pour un type C++, RegisterDynamic pour un
				// événement déclaré par un script). Corps dans NkGameplayEventBus.cpp.
				// (25/11/2026, scripts-2) Les abonnés sans gabarit sont COPIÉS sous le verrou du bus, puis
				// appelés verrou RENDU (EmitRaw et Emit<T>) : un rappel peut émettre à son tour, s'abonner
				// ou se désabonner (un désabonné pendant l'émission reçoit encore CETTE émission, comme les
				// événements de C#). Avant : interblocage (le verrou SRW n'est pas réentrant). Les abonnés
				// typés (Subscribe<T>) tournent toujours sous le verrou de LEUR canal (NkEventChannel::Emit).
				/**
				 * @typedef NkRawEventFn
				 * @brief Rappel d'un abonné sans gabarit : `fn(userData, event)`.
				 * @note `event` pointe les octets d'un événement du type abonné ; il ne vit que le temps de l'appel.
				 */
				using NkRawEventFn = void (*)(void *userData, const void *event);
				static constexpr uint32 kMaxRawSubscribers = 128u;
				/**
				 * @fn SubscribeRaw
				 * @brief Abonne un rappel à un type d'événement désigné par son identifiant.
				 *
				 * Le rappel reçoit chaque émission de ce type, typée (Emit<T>) ou non (EmitRaw).
				 * @param typeId   Identifiant du type dans NkTypeRegistry (IdOf<T>() ou RegisterDynamic).
				 * @param fn       Rappel appelé, verrou du bus rendu (il peut émettre ou s'abonner).
				 * @param userData Pointeur rendu tel quel au rappel ; le bus ne le possède pas.
				 * @return L'identifiant d'abonnement à passer à UnsubscribeRaw ; 0 si fn est nul, si typeId
				 *         est invalide ou si les kMaxRawSubscribers places sont prises.
				 */
				SubscriptionId SubscribeRaw(NkComponentId typeId, NkRawEventFn fn, void *userData) noexcept;
				/**
				 * @fn UnsubscribeRaw
				 * @brief Retire un abonnement fait par SubscribeRaw ; l'ordre des autres est gardé.
				 * @param id Identifiant rendu par SubscribeRaw ; un identifiant inconnu ou typé est ignoré.
				 */
				void UnsubscribeRaw(SubscriptionId id) noexcept;
				/**
				 * @fn EmitRaw
				 * @brief Émet tout de suite un événement désigné par son identifiant de type.
				 *
				 * Les abonnés sans gabarit ET les abonnés typés (Subscribe<T>) de ce type le reçoivent.
				 * @param typeId Identifiant du type dans NkTypeRegistry.
				 * @param event  Octets d'un événement de ce type ; rien n'est fait s'il est nul ou si
				 *               typeId est invalide.
				 */
				void EmitRaw(NkComponentId typeId, const void *event) noexcept;

				// ── Drain / Clear coordonnés sur tous les canaux ───────────
				/**
				 * @fn Drain
				 * @brief Exécute tous les événements en file sur tous les canaux actifs.
				 *
				 * 🔹 Algorithme :
				 *    • Parcours séquentiel de mEntries[0..mCount-1]
				 *    • Pour chaque entrée avec queue != nullptr : appelle queue->Drain()
				 *    • Chaque Drain() de canal exécute ses événements et purge ses handlers
				 *
				 * 🔹 Ordre d'exécution :
				 *    • Les canaux sont drainés dans l'ordre de création (premier Subscribe<T>)
				 *    • À l'intérieur d'un canal : ordre FIFO des événements, ordre d'abonnement des handlers
				 *
				 * @note À appeler à la fin de chaque frame ou phase de mise à jour gameplay.
				 *       Pattern typique :
				 *       @code
				 *       world.FlushDeferred();  // Opérations ECS différées
				 *       eventBus.Drain();        // Événements gameplay différés
				 *       @endcode
				 */
				void Drain() noexcept;

				/**
				 * @fn Clear
				 * @brief Vide toutes les files d'attente sans exécuter les événements.
				 * @note Utile pour :
				 *    • Changement de niveau/scene : annuler les événements en transit
				 *    • Debug : reset de l'état événementiel
				 *    • Optimisation : skip des événements non critiques en cas de lag
				 */
				void Clear() noexcept;

				/**
				 * @fn HasPending
				 * @brief Vérifie s'il reste des événements en attente sur n'importe quel canal.
				 * @return true si au moins un canal a !Empty(), false sinon.
				 *
				 * @note Thread-safe via NkLockGuard — peut être appelé depuis n'importe quel thread.
				 *       Utile pour :
				 *       • Déterminer si le jeu peut passer en état "idle"
				 *       • Debug : vérifier qu'aucun événement n'est "perdu"
				 */
				[[nodiscard]] bool HasPending() const noexcept;

			private:
				/**
				 * @struct ChannelEntry
				 * @brief Stockage inline pour un canal NkEventChannel<T> sans allocation heap.
				 *
				 * 🔹 Mécanisme :
				 *    • typeId : identifiant compile-time du type T via NkTypeRegistry
				 *    • queue : pointeur polymorphique vers IEventQueue (pour Drain/Clear)
				 *    • storage[] : buffer inline surprovisionné pour placement-new du canal
				 *
				 * 🔹 Pourquoi surprovisionner avec sizeof(NkEventChannel<int>) * 4 ?
				 *    • NkEventChannel<T> a une taille qui dépend de T (via NkVector<T>)
				 *    • On prend une marge conservative pour couvrir la majorité des types
				 *    • En production : remplacer par un allocateur d'arènes dédié si besoin
				 *
				 * @warning static_assert dans GetOrCreate() vérifie que sizeof(NkEventChannel<T>)
				 *          tient dans storage[] — assertion compile-time pour sécurité.
				 */
				struct ChannelEntry {
						// TypeId du canal (via NkTypeRegistry::TypeId<T>())
						NkComponentId typeId = kInvalidComponentId;

						// Pointeur polymorphique vers l'interface IEventQueue
						IEventQueue *queue = nullptr;

						// Buffer inline pour placement-new du canal — évite heap allocation
						uint8 storage[sizeof(NkEventChannel<int>) * 4] = {};
				};

				// Nombre maximum de types d'événements distincts supportés
				static constexpr uint32 kMaxChannels = 256u;

				// Tableau fixe d'entrées de canaux — pas d'allocation dynamique
				ChannelEntry mEntries[kMaxChannels] = {};

				// Nombre de canaux actuellement actifs (≤ kMaxChannels)
				uint32 mCount = 0;

				// Mutex pour thread-safety sur la gestion des canaux
				mutable threading::NkRecursiveMutex mMutex; // récursif (26/12/2026) : Drain tient ce verrou pendant les
															// rappels, qui peuvent appeler Unsubscribe/Queue

				// (25/11/2026, scripts) Abonnés SANS GABARIT (SubscribeRaw), table fixe.
				struct RawEntry {
						NkComponentId typeId = kInvalidComponentId;
						NkRawEventFn fn = nullptr;
						void *userData = nullptr;
						uint32 id = 0;
				};

				RawEntry mRaw[kMaxRawSubscribers] = {};
				uint32 mRawCount = 0;
				uint32 mRawNextId = 1;

				// (25/11/2026, scripts) Appelle les abonnés sans gabarit de `typeId` (verrou tenu).
				// (25/11/2026, scripts-2) Plus appelée par le bus : CopyRawNoLock puis CallRaw, verrou rendu.
				void DispatchRawNoLock(NkComponentId typeId, const void *event) noexcept;

				// (25/11/2026, scripts-2) Un appel à faire, copié sous le verrou (sans initialiseur : la copie
				// sur la pile ne coûte rien quand personne n'écoute).
				struct RawCall {
						NkRawEventFn fn;
						void *userData;
				};

				// Copie (verrou TENU) les abonnés sans gabarit de `typeId` ; rend leur nombre.
				uint32 CopyRawNoLock(NkComponentId typeId, RawCall *dst) const noexcept;
				// Appelle les `n` abonnés copiés (verrou RENDU).
				static void CallRaw(const RawCall *calls, uint32 n, const void *event) noexcept;

				/**
				 * @brief Récupère ou crée un canal NkEventChannel<T> pour le type T.
				 * @tparam T Type de l'événement.
				 * @return Référence au canal NkEventChannel<T> créé ou réutilisé.
				 *
				 * 🔹 Algorithme :
				 *    1. Calcule TypeId<T>() via NkTypeRegistry (compile-time → runtime lookup)
				 *    2. Recherche linéaire dans mEntries[0..mCount-1] par typeId
				 *    3. Si trouvé : cast et retour du canal existant
				 *    4. Si non trouvé :
				 *       • Asserte que mCount < kMaxChannels (limite de types)
				 *       • Placement-new de NkEventChannel<T> dans storage[] de la nouvelle entrée
				 *       • Initialisation de typeId et queue, incrément de mCount
				 *       • Retour du nouveau canal
				 *
				 * @note Thread-safe via NkLockGuard du bus (appelé depuis Subscribe/Queue publics).
				 *       La création de canal est rare (premier événement de ce type) — impact négligeable.
				 *
				 * @warning Le placement-new dans storage[] suppose que sizeof(NkEventChannel<T>)
				 *          ≤ sizeof(storage) — vérifié par static_assert au compile-time.
				 */
				template <typename T> NkEventChannel<T> &GetOrCreate() noexcept;

				/**
				 * @brief Trouve un canal existant pour le type T, ou retourne nullptr.
				 * @tparam T Type de l'événement recherché.
				 * @return Pointeur vers NkEventChannel<T> si trouvé, nullptr sinon.
				 *
				 * @note Utilisé par Emit/Unsubscribe pour éviter de créer un canal
				 *       inutilement si aucun handler n'est souscrit pour ce type.
				 *
				 * @warning Retourne nullptr si le type T n'a jamais eu de Subscribe/Queue/Emit.
				 *          Les appelants doivent vérifier le résultat avant déréférencement.
				 */
				template <typename T> NkEventChannel<T> *Find() noexcept;
		};

		// =====================================================================
		// 🔗 Alias de compatibilité transitoire
		// =====================================================================
		/**
		 * @typedef NkEventBus
		 * @brief Alias pour migration progressive : NkEventBus → NkGameplayEventBus.
		 * @deprecated Utiliser directement NkGameplayEventBus dans le nouveau code.
		 *
		 * @note Cet alias sera supprimé après migration complète du codebase.
		 *       Nouveaux développements : toujours utiliser NkGameplayEventBus
		 *       pour éviter toute confusion avec EventBus (moteur).
		 */
		using NkEventBus = NkGameplayEventBus;

		// =====================================================================
		// 📦 Implémentations inline des templates (requis pour instantiation)
		// =====================================================================

		// ── NkEventChannel<T> : Abonnement ─────────────────────────────────
		template <typename T>
		typename NkEventChannel<T>::HandleId NkEventChannel<T>::Subscribe(Handler handler) noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			const HandleId id = mNextId++;
			mHandlers.PushBack({id, static_cast<Handler &&>(handler), true});
			return id;
		}

		template <typename T> void NkEventChannel<T>::Unsubscribe(HandleId id) noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			for (nk_usize i = 0; i < mHandlers.Size(); ++i) {
				if (mHandlers[i].id == id) {
					mHandlers[i].active = false;
					return;
				}
			}
		}

		// ── NkEventChannel<T> : Émission immédiate ────────────────────────
		template <typename T> void NkEventChannel<T>::Emit(const T &event) noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			for (nk_usize i = 0; i < mHandlers.Size(); ++i) {
				auto &e = mHandlers[i];
				if (e.active && e.fn) {
					e.fn(event);
				}
			}
		}

		// ── NkEventChannel<T> : File différée ─────────────────────────────
		template <typename T> void NkEventChannel<T>::Queue(const T &event) noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			mQueue.PushBack(event);
		}

		template <typename T> void NkEventChannel<T>::Queue(T &&event) noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			mQueue.PushBack(static_cast<T &&>(event));
		}

		// ── NkEventChannel<T> : Drain (exécution différée + purge) ────────
		template <typename T> void NkEventChannel<T>::Drain() noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);

			// ── Étape 1 : Swap local pour éviter la réentrance ──
			NkVector<T> toDispatch;
			toDispatch.Swap(mQueue);

			// ── Étape 2 : Exécution des événements en file ──
			for (nk_usize i = 0; i < toDispatch.Size(); ++i) {
				for (nk_usize j = 0; j < mHandlers.Size(); ++j) {
					auto &e = mHandlers[j];
					if (e.active && e.fn) {
						e.fn(toDispatch[i]);
					}
				}
			}

			// ── Étape 3 : Purge des handlers désactivés (write-pointer) ──
			nk_usize write = 0;
			for (nk_usize r = 0; r < mHandlers.Size(); ++r) {
				if (mHandlers[r].active) {
					if (write != r) {
						mHandlers[write] = static_cast<HandlerEntry &&>(mHandlers[r]);
					}
					++write;
				}
			}
			mHandlers.Resize(write);
		}

		// ── NkEventChannel<T> : Clear / Empty / HandlerCount ─────────────
		template <typename T> void NkEventChannel<T>::Clear() noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			mQueue.Clear();
		}

		template <typename T> bool NkEventChannel<T>::Empty() const noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			return mQueue.IsEmpty();
		}

		template <typename T> uint32 NkEventChannel<T>::HandlerCount() const noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			return static_cast<uint32>(mHandlers.Size());
		}

		// ── NkGameplayEventBus : Subscribe / Unsubscribe ─────────────────
		template <typename T, typename Fn>
		typename NkGameplayEventBus::SubscriptionId NkGameplayEventBus::Subscribe(Fn &&fn) noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			NkEventChannel<T> &ch = GetOrCreate<T>();
			typename NkEventChannel<T>::HandleId hid =
				ch.Subscribe(NkFunction<void(const T &)>(traits::NkForward<Fn>(fn)));
			const uint64 tid = static_cast<uint64>(NkTypeRegistry::Global().IdOf<T>());
			return (tid << 32u) | static_cast<uint64>(hid);
		}

		template <typename T> void NkGameplayEventBus::Unsubscribe(SubscriptionId id) noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			NkEventChannel<T> *ch = Find<T>();
			if (ch) {
				ch->Unsubscribe(static_cast<uint32>(id & 0xFFFFFFFFu));
			}
		}

		// ── NkGameplayEventBus : Emit (immédiat) ─────────────────────────
		// (25/11/2026, scripts-2) Le verrou du bus ne couvre plus que la recherche du canal et la copie des
		// abonnés sans gabarit ; les rappels tournent verrou rendu (voir SubscribeRaw).
		template <typename T> void NkGameplayEventBus::Emit(const T &event) noexcept {
			RawCall rawCalls[kMaxRawSubscribers];
			uint32 rawCount = 0;
			NkEventChannel<T> *ch = nullptr;
			{
				threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
				if (mRawCount != 0u) { // (25/11/2026, scripts) abonnés sans gabarit d'abord
					rawCount = CopyRawNoLock(NkTypeRegistry::Global().IdOf<T>(), rawCalls);
				}
				ch = Find<T>();
			}
			CallRaw(rawCalls, rawCount, &event);
			if (ch) {
				ch->Emit(event);
			}
		}

		template <typename T> void NkGameplayEventBus::Emit(T &&event) noexcept {
			RawCall rawCalls[kMaxRawSubscribers];
			uint32 rawCount = 0;
			NkEventChannel<T> *ch = nullptr;
			{
				threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
				if (mRawCount != 0u) { // (25/11/2026, scripts) AVANT le déplacement de `event`
					rawCount = CopyRawNoLock(NkTypeRegistry::Global().IdOf<T>(), rawCalls);
				}
				ch = Find<T>();
			}
			CallRaw(rawCalls, rawCount, &event);
			if (ch) {
				ch->Emit(traits::NkForward<T>(event));
			}
		}

		// ── NkGameplayEventBus : Queue (différé) ─────────────────────────
		template <typename T> void NkGameplayEventBus::Queue(const T &event) noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			GetOrCreate<T>().Queue(event);
		}

		template <typename T> void NkGameplayEventBus::Queue(T &&event) noexcept {
			threading::NkScopedLock<threading::NkRecursiveMutex> lock(mMutex);
			GetOrCreate<T>().Queue(traits::NkForward<T>(event));
		}

		// ── NkGameplayEventBus : GetOrCreate / Find (privé) ──────────────
		template <typename T> NkEventChannel<T> &NkGameplayEventBus::GetOrCreate() noexcept {
			const NkComponentId tid = NkTypeRegistry::Global().IdOf<T>();
			for (uint32 i = 0; i < mCount; ++i) {
				if (mEntries[i].typeId == tid) {
					return *static_cast<NkEventChannel<T> *>(mEntries[i].queue);
				}
			}
			NKECS_ASSERT(mCount < kMaxChannels);
			ChannelEntry &e = mEntries[mCount++];
			e.typeId = tid;
			// Placement new dans le stockage inline
			static_assert(sizeof(NkEventChannel<T>) <= sizeof(e.storage),
						  "NkEventChannel<T> dépasse le stockage inline — augmenter storage[]");
			NkEventChannel<T> *ch = new (e.storage) NkEventChannel<T>();
			e.queue = ch;
			return *ch;
		}

		template <typename T> NkEventChannel<T> *NkGameplayEventBus::Find() noexcept {
			const NkComponentId tid = NkTypeRegistry::Global().IdOf<T>();
			for (uint32 i = 0; i < mCount; ++i) {
				if (mEntries[i].typeId == tid) {
					return static_cast<NkEventChannel<T> *>(mEntries[i].queue);
				}
			}
			return nullptr;
		}

	} // namespace ecs
} // namespace nkentseu