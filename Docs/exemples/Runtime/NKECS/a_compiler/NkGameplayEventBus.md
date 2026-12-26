<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkGameplayEventBus.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKECS/src/NKECS/Events/NkGameplayEventBus.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage (certains noms ont changé
depuis). Les exemples compilés du module sont dans `Docs/exemples/Runtime/NKECS/`.

**Compilés le 26/12/2026** : `Docs/exemples/Runtime/NKECS/ecs_bus_evenements.cpp` (sortie dans `ecs_bus_evenements.attendu`,
zéro avertissement en `-Wall -Wextra`, trois courses identiques) couvre les six exemples, le canal seul (`NkEventChannel`)
et les trois petits extraits de l'en-tête. Corrections de la page d'après le vrai code : `printf` devient `NkPrintln`,
`std::move` est remplacé par un `static_cast<T &&>` ; `for (auto [a, b] : world.Query<...>())`, `NkTransform`,
`ownerEntity` n'existent pas (on parcourt par `Query<...>().ForEach(...)`) ; `NkGameplayEventBus::Queue` et `Drain` sont
bien ceux de la page, mais `HasPending()` ne compte que les événements en file ; un handler reçoit un `const T &` :
l'exemple « événement mutable » de l'exemple 5 ne peut pas modifier l'événement (le programme passe l'adresse du résultat
dans l'événement) ; dans l'exemple 3 `[&bus, onceSubId]` capture l'identifiant AVANT qu'il soit rempli (le programme
le capture par référence) ; les rappels tournent dans le fil qui appelle `Emit` ou `Drain`. **Défaut du code trouvé et
corrigé** : `NkEventChannel` et `NkGameplayEventBus` gardaient un `NkMutex` non récursif pendant les rappels ; un abonné
qui se retirait lui-même (exemple 3 : « auto-désabonnement ») ou postait un événement (`Queue`) bloquait pour toujours. Les
verrous sont maintenant récursifs (banc `tests/test_bus_reentrance.cpp`, cas 1 à 3 rouges avant, verts après).
**Reste vrai** : un abonné qui s'ABONNE (`Subscribe`) pendant un `Emit` n'est pas sûr (le tableau des abonnés peut changer
de place sous le rappel en cours).

## Lignes 868 à 1338 de l'en-tête

```cpp
		// =====================================================================
		// 📚 EXEMPLES D'UTILISATION COMPLETS ET DÉTAILLÉS
		// =====================================================================
		/**
		 * @addtogroup NkGameplayEventBus_Examples
		 * @{
		 */

		/**
		 * @example 01_basic_subscribe_emit.cpp
		 * @brief Souscription et émission basique d'événements gameplay.
		 *
		 * @code
		 * #include "NKECS/Events/NkGameplayEventBus.h"
		 *
		 * using namespace nkentseu::ecs;
		 *
		 * // Définition d'un événement personnalisé
		 * struct DamageEvent {
		 *     NkEntityId target;
		 *     float amount;
		 *     NkEntityId source;  // Optionnel : qui a infligé les dégâts
		 * };
		 * NK_EVENT(DamageEvent)  // Macro documentaire, sans effet
		 *
		 * void Example_BasicUsage() {
		 *     NkGameplayEventBus bus;
		 *
		 *     // ── Souscription à un événement avec lambda ─────────────────
		 *     auto subId = bus.Subscribe<DamageEvent>(
		 *         [](const DamageEvent& evt) {
		 *             printf("Entity %u received %.1f damage from %u\n",
		 *                    evt.target, evt.amount, evt.source);
		 *             // Logique métier : appliquer les dégâts, jouer un son, etc.
		 *         }
		 *     );
		 *
		 *     // ── Émission immédiate (synchrone) ─────────────────────────
		 *     bus.Emit<DamageEvent>({playerId, 25.0f, enemyId});
		 *     // Le handler est appelé IMMÉDIATEMENT dans le thread courant
		 *
		 *     // ── Émission avec move sémantique (pour événements lourds) ─
		 *     DamageEvent heavyEvent = BuildComplexDamageEvent();
		 *     bus.Emit<DamageEvent>(std::move(heavyEvent));
		 *     // heavyEvent est dans un état valide mais indéfini après l'appel
		 *
		 *     // ── Désabonnement ──────────────────────────────────────────
		 *     bus.Unsubscribe<DamageEvent>(subId);
		 *     // Les futures émissions de DamageEvent n'appelleront plus ce handler
		 *
		 *     // ── Souscription multiple au même type ─────────────────────
		 *     auto sub1 = bus.Subscribe<DamageEvent>(LogDamageToConsole);
		 *     auto sub2 = bus.Subscribe<DamageEvent>(ApplyArmorReduction);
		 *     auto sub3 = bus.Subscribe<DamageEvent>(TriggerOnHitEffects);
		 *     // Les trois handlers sont appelés dans l'ordre d'abonnement
		 * }
		 * @endcode
		 */

		/**
		 * @example 02_deferred_queue_drain.cpp
		 * @brief Utilisation du pattern Queue/Drain pour sécurité pendant l'itération.
		 *
		 * @code
		 * #include "NKECS/Events/NkGameplayEventBus.h"
		 * #include "NKECS/World/NkWorld.h"
		 *
		 * using namespace nkentseu::ecs;
		 *
		 * struct AreaDamageEvent {
		 *     NkVec3 center;
		 *     float radius;
		 *     float damage;
		 * };
		 * NK_EVENT(AreaDamageEvent)
		 *
		 * void Example_DeferredEvents() {
		 *     NkWorld world;
		 *     NkGameplayEventBus bus;
		 *
		 *     // Handler qui peut modifier la structure du monde (détruire des entités)
		 *     bus.Subscribe<AreaDamageEvent>(
		 *         [&world](const AreaDamageEvent& evt) {
		 *             // Query sur les entités dans la zone de dégâts
		 *             for (auto [health, pos] : world.Query<Health, NkTransform>()) {
		 *                 float dist = Distance(evt.center, pos->position);
		 *                 if (dist <= evt.radius) {
		 *                     health->value -= evt.damage;
		 *                     if (health->value <= 0) {
		 *                         // ⚠️ Destruction différée : sécurisée pendant l'itération
		 *                         world.DestroyDeferred(pos->ownerEntity);
		 *                     }
		 *                 }
		 *             }
		 *         }
		 *     );
		 *
		 *     // ── Scénario : explosion de grenade pendant une query ──────
		 *     // On itère sur les entités pour détecter les grenades actives
		 *     for (auto [grenade, pos] : world.Query<Grenade, NkTransform>()) {
		 *         if (grenade->IsExploded()) {
		 *             // ❌ NE PAS FAIRE : Emit immédiat pourrait modifier la query en cours
		 *             // bus.Emit<AreaDamageEvent>({pos->position, 5.f, 30.f});
		 *
		 *             // ✅ FAIRE : Queue différé pour exécution après la boucle
		 *             bus.Queue<AreaDamageEvent>({pos->position, 5.f, 30.f});
		 *         }
		 *     }
		 *
		 *     // ── Exécution des événements différés ──────────────────────
		 *     // À appeler APRÈS toutes les itérations de query de la frame
		 *     world.FlushDeferred();  // Applique les DestroyDeferred, AddDeferred, etc.
		 *     bus.Drain();            // Exécute les événements en file
		 *
		 *     // ── Annulation d'événements différés (ex: changement de niveau)
		 *     if (ShouldCancelPendingEvents()) {
		 *         bus.Clear();  // Vide toutes les files sans exécuter
		 *     }
		 *
		 *     // ── Vérification d'événements en attente (debug/optimisation)
		 *     if (bus.HasPending()) {
		 *         printf("Attention : %u événements en attente\n", / * comptage custom * /);
		 *     }
		 * }
		 * @endcode
		 */

		/**
		 * @example 03_handler_lifecycle.cpp
		 * @brief Gestion avancée du cycle de vie des handlers (désabonnement, purge).
		 *
		 * @code
		 * #include "NKECS/Events/NkGameplayEventBus.h"
		 *
		 * using namespace nkentseu::ecs;
		 *
		 * struct QuestCompletedEvent {
		 *     uint32 questId;
		 *     NkEntityId player;
		 * };
		 * NK_EVENT(QuestCompletedEvent)
		 *
		 * class QuestManager {
		 *     NkGameplayEventBus& mBus;
		 *     NkGameplayEventBus::SubscriptionId mQuestSubId;
		 *
		 * public:
		 *     QuestManager(NkGameplayEventBus& bus) : mBus(bus) {
		 *         // Souscription au démarrage du manager
		 *         mQuestSubId = mBus.Subscribe<QuestCompletedEvent>(
		 *             [this](const QuestCompletedEvent& evt) {
		 *                 OnQuestCompleted(evt.questId, evt.player);
		 *             }
		 *         );
		 *     }
		 *
		 *     ~QuestManager() {
		 *         // Désabonnement à la destruction pour éviter les dangling callbacks
		 *         mBus.Unsubscribe<QuestCompletedEvent>(mQuestSubId);
		 *     }
		 *
		 * private:
		 *     void OnQuestCompleted(uint32 questId, NkEntityId player) {
		 *         // Logique métier : récompenses, dialogue, sauvegarde, etc.
		 *     }
		 * };
		 *
		 * void Example_HandlerLifecycle() {
		 *     NkGameplayEventBus bus;
		 *
		 *     // ── Pattern RAII : souscription dans le constructeur, désabonnement dans le destructeur
		 *     {
		 *         QuestManager manager(bus);
		 *         bus.Emit<QuestCompletedEvent>({42, playerId});  // Handler appelé
		 *     }  // manager détruit → désabonnement automatique
		 *
		 *     bus.Emit<QuestCompletedEvent>({43, playerId});  // Aucun handler — silencieux
		 *
		 *     // ── Désabonnement conditionnel depuis un handler ───────────
		 *     NkGameplayEventBus::SubscriptionId onceSubId = bus.Subscribe<QuestCompletedEvent>(
		 *         [&bus, onceSubId](const QuestCompletedEvent& evt) {
		 *             printf("Première complétion de quête %u\n", evt.questId);
		 *             // Auto-désabonnement après première exécution
		 *             bus.Unsubscribe<QuestCompletedEvent>(onceSubId);
		 *         }
		 *     );
		 *
		 *     bus.Emit<QuestCompletedEvent>({1, playerId});  // Appelée
		 *     bus.Emit<QuestCompletedEvent>({2, playerId});  // Ignorée (handler désabonné)
		 *
		 *     // ── Purge des handlers inactifs lors du Drain() ────────────
		 *     // Quand un handler est désabonné, il est marqué inactive mais pas supprimé
		 *     // immédiatement pour éviter d'invalider l'itération en cours.
		 *     // La purge effective a lieu au prochain Drain().
		 *
		 *     // Pour forcer la purge immédiate (rarement nécessaire) :
		 *     bus.Drain();  // Exécute les événements en file ET purge les handlers inactifs
		 * }
		 * @endcode
		 */

		/**
		 * @example 04_thread_safety_patterns.cpp
		 * @brief Utilisation thread-safe de NkGameplayEventBus dans un contexte multi-thread.
		 *
		 * @code
		 * #include "NKECS/Events/NkGameplayEventBus.h"
		 * #include "NKThreading/NkThread.h"
		 *
		 * using namespace nkentseu::ecs;
		 *
		 * struct NetworkMessageEvent {
		 *     uint32 playerId;
		 *     NkString payload;  // String personnalisée (copiable)
		 * };
		 * NK_EVENT(NetworkMessageEvent)
		 *
		 * void Example_ThreadSafety() {
		 *     NkGameplayEventBus bus;
		 *
		 *     // ── Handler appelé depuis le thread principal (game loop) ──
		 *     bus.Subscribe<NetworkMessageEvent>(
		 *         [](const NetworkMessageEvent& evt) {
		 *             // Ce handler s'exécute dans le thread qui appelle Emit/Drain
		 *             // Typiquement : thread principal du jeu
		 *             ProcessNetworkMessage(evt.playerId, evt.payload);
		 *         }
		 *     );
		 *
		 *     // ── Thread réseau : émission depuis un worker thread ───────
		 *     NkThread networkThread([&bus]() {
		 *         while (networkRunning) {
		 *             auto msg = ReceiveNetworkMessage();  // Bloquant
		 *             if (msg.has_value()) {
		 *                 // ✅ Thread-safe : Emit() acquiert le mutex interne
		 *                 // ⚠️ Mais : le handler s'exécute dans CE thread (networkThread)
		 *                 //    Si le handler accède à des données non thread-safe (ex: monde ECS),
		 *                 //    cela peut causer des race conditions.
		 *                 bus.Emit<NetworkMessageEvent>({msg->playerId, msg->payload});
		 *             }
		 *         }
		 *     });
		 *
		 *     // ── Solution recommandée : Queue + Drain dans le thread principal
		 *     // Thread réseau :
		 *     NkThread networkThreadSafe([&bus]() {
		 *         while (networkRunning) {
		 *             auto msg = ReceiveNetworkMessage();
		 *             if (msg.has_value()) {
		 *                 // ✅ Queue est thread-safe et ne déclenche pas l'exécution
		 *                 bus.Queue<NetworkMessageEvent>({msg->playerId, msg->payload});
		 *             }
		 *         }
		 *     });
		 *
		 *     // Thread principal (game loop) :
		 *     while (gameRunning) {
		 *         UpdateGameLogic();
		 *
		 *         // ✅ Drain exécute les événements dans le thread principal
		 *         //    → Les handlers accèdent aux données ECS en toute sécurité
		 *         bus.Drain();
		 *
		 *         RenderFrame();
		 *     }
		 *
		 *     networkThreadSafe.Join();
		 *
		 *     // ── Bonnes pratiques thread-safety :
		 *     // • Préférer Queue/Drain pour découpler l'émission de l'exécution
		 *     // • Documenter dans quel thread les handlers sont censés s'exécuter
		 *     // • Éviter les handlers bloquants ou longs dans Emit() synchrone
		 *     // • Pour les événements critiques temps-réel, envisager un bus dédié
		 *     //   avec priorité ou thread-pool d'exécution
		 * }
		 * @endcode
		 */

		/**
		 * @example 05_advanced_patterns.cpp
		 * @brief Patterns avancés : filtrage, priorité, événement avec contexte.
		 *
		 * @code
		 * #include "NKECS/Events/NkGameplayEventBus.h"
		 *
		 * using namespace nkentseu::ecs;
		 *
		 * // ── Pattern 1 : Événement avec contexte mutable pour accumulation ─
		 * struct DamageCalculationEvent {
		 *     float baseDamage;
		 *     float finalDamage;  // Modifiable par les handlers
		 *     NkEntityId attacker;
		 *     NkEntityId target;
		 *
		 *     DamageCalculationEvent(float base, NkEntityId atk, NkEntityId tgt)
		 *         : baseDamage(base), finalDamage(base), attacker(atk), target(tgt) {}
		 * };
		 * NK_EVENT(DamageCalculationEvent)
		 *
		 * void Example_MutableEvent() {
		 *     NkGameplayEventBus bus;
		 *
		 *     // Handler 1 : bonus de critique
		 *     bus.Subscribe<DamageCalculationEvent>(
		 *         [](DamageCalculationEvent& evt) {  // Note : prend par référence non-const !
		 *             if (IsCriticalHit(evt.attacker)) {
		 *                 evt.finalDamage *= 2.0f;
		 *             }
		 *         }
		 *     );
		 *
		 *     // Handler 2 : réduction d'armure
		 *     bus.Subscribe<DamageCalculationEvent>(
		 *         [](DamageCalculationEvent& evt) {
		 *             float armor = GetArmor(evt.target);
		 *             evt.finalDamage *= (100.f / (100.f + armor));
		 *         }
		 *     );
		 *
		 *     // Émission : les handlers modifient evt.finalDamage en chaîne
		 *     DamageCalculationEvent evt(50.f, attackerId, targetId);
		 *     bus.Emit<DamageCalculationEvent>(evt);  // Attention : passe par const T& par défaut !
		 *     // Pour permettre la modification, il faudrait un bus spécialisé ou un wrapper mutable
		 *
		 *     // 🔹 Alternative recommandée : retour de valeur ou callback de finalisation
		 *     float ComputeFinalDamage(float base, NkEntityId atk, NkEntityId tgt) {
		 *         float result = base;
		 *         if (IsCriticalHit(atk)) result *= 2.0f;
		 *         float armor = GetArmor(tgt);
		 *         result *= (100.f / (100.f + armor));
		 *         return result;
		 *     }
		 * }
		 *
		 * // ── Pattern 2 : Filtrage par métadonnées dans le handler ───────
		 * struct TaggedEvent {
		 *     uint8 priority;  // 0 = basse, 255 = critique
		 *     uint8 category;  // Bitmask de catégories
		 *     // ... autres champs
		 * };
		 *
		 * void Example_FilteredHandler() {
		 *     NkGameplayEventBus bus;
		 *
		 *     // Handler qui ignore les événements basse priorité
		 *     bus.Subscribe<TaggedEvent>(
		 *         [](const TaggedEvent& evt) {
		 *             if (evt.priority < 128) return;  // Skip basse priorité
		 *             if (!(evt.category & CATEGORY_COMBAT)) return;  // Skip si pas combat
		 *             ProcessHighPriorityCombatEvent(evt);
		 *         }
		 *     );
		 *
		 *     // 🔹 Alternative : créer des bus séparés par catégorie/priority
		 *     // NkGameplayEventBus combatBus, uiBus, audioBus;
		 *     // Plus de contrôle, mais plus de complexité de gestion
		 * }
		 *
		 * // ── Pattern 3 : Événement avec callback de réponse (request/response)
		 * template<typename ResponseT>
		 * struct RequestEvent {
		 *     NkFunction<void(const ResponseT&)> onResponse;  // Callback de réponse
		 *     // ... champs de la requête
		 * };
		 *
		 * void Example_RequestResponse() {
		 *     NkGameplayEventBus bus;
		 *
		 *     // Handler qui traite une requête et appelle le callback de réponse
		 *     bus.Subscribe<RequestEvent<int>>(
		 *         [](const RequestEvent<int>& req) {
		 *             int result = ComputeAnswer(req.data);
		 *             if (req.onResponse) {
		 *                 req.onResponse(result);  // Appel synchrone de la réponse
		 *             }
		 *         }
		 *     );
		 *
		 *     // Émission avec callback de réponse
		 *     bus.Emit<RequestEvent<int>>({
		 *         .onResponse = [](int answer) {
		 *             printf("Réponse reçue : %d\n", answer);
		 *         },
		 *         // ... autres champs
		 *     });
		 *
		 *     // ⚠️ Attention : le callback onResponse s'exécute dans le thread
		 *     // du handler, pas nécessairement dans le thread émetteur.
		 *     // Pour un vrai async, utiliser Queue + futur/promise ou coroutine.
		 * }
		 * @endcode
		 */

		/**
		 * @example 06_best_practices_pitfalls.cpp
		 * @brief Bonnes pratiques et pièges courants avec NkGameplayEventBus.
		 *
		 * @code
		 * // ✅ BONNES PRATIQUES
		 *
		 * // 1. Désabonner les handlers à la destruction de leur propriétaire
		 * class MySystem {
		 *     NkGameplayEventBus& bus;
		 *     SubscriptionId subId;
		 * public:
		 *     MySystem(NkGameplayEventBus& b) : bus(b) {
		 *         subId = bus.Subscribe<MyEvent>([this](auto& e) { OnEvent(e); });
		 *     }
		 *     ~MySystem() { bus.Unsubscribe<MyEvent>(subId); }  // ✅ Évite dangling callback
		 * };
		 *
		 * // 2. Préférer Queue/Drain pour les événements pouvant modifier l'ECS
		 * for (auto [comp] : world.Query<MyComp>()) {
		 *     if (ShouldTriggerEvent(comp)) {
		 *         bus.Queue<MyEvent>(BuildEvent(comp));  // ✅ Sécurisé
		 *         // bus.Emit<MyEvent>(...);             // ❌ Risque d'invalidation d'itérateur
		 *     }
		 * }
		 * world.FlushDeferred();
		 * bus.Drain();  // ✅ Exécute dans un contexte sûr
		 *
		 * // 3. Garder les handlers légers et non-bloquants pour Emit() synchrone
		 * bus.Subscribe<FrameEvent>([](auto&) {
		 *     // ✅ Logique rapide : mise à jour de compteur, flag, etc.
		 * });
		 * // ❌ Éviter : I/O, allocations heap lourdes, locks externes dans Emit()
		 *
		 * // 4. Documenter le thread d'exécution attendu des handlers
		 * /// @thread MainThread — ne pas appeler depuis un worker sans Queue/Drain
		 * bus.Subscribe<RenderEvent>(OnRender);
		 *
		 * // 5. Utiliser HasPending() pour optimiser les frames vides
		 * if (!bus.HasPending() && !world.HasPendingOps()) {
		 *     SkipExpensiveUpdate();  // ✅ Optimisation safe
		 * }
		 *
		 *
		 * // ❌ PIÈGES À ÉVITER
		 *
		 * // 1. Conserver des pointeurs/références aux événements au-delà du handler
		 * bus.Subscribe<MyEvent>([](const MyEvent& evt) {
		 *     globalCache = &evt;  // ❌ Dangling pointer après retour du handler !
		 * });
		 * // ✅ Solution : copier les données nécessaires dans un contexte durable
		 *
		 * // 2. Désabonner un handler depuis son propre callback sans précaution
		 * SubscriptionId selfSub;
		 * selfSub = bus.Subscribe<MyEvent>([&bus, selfSub](auto&) {
		 *     bus.Unsubscribe<MyEvent>(selfSub);  // ⚠️ Marquage OK, mais purge différée
		 *     // Le handler peut encore être appelé une fois si dans une boucle d'émission
		 * });
		 * // ✅ Solution : utiliser un flag "oneShot" interne au handler si nécessaire
		 *
		 * // 3. Émettre depuis un thread worker avec Emit() sans synchronisation des données
		 * NkThread worker([&bus, &world]() {
		 *     bus.Emit<DataEvent>({world.GetCriticalData()});  // ❌ Race condition si world non thread-safe
		 * });
		 * // ✅ Solution : Queue depuis le worker, Drain dans le thread principal
		 *
		 * // 4. Oublier de drainer les événements différés
		 * bus.Queue<MyEvent>(evt);
		 * // ... sans jamais appeler bus.Drain() → l'événement n'est jamais traité
		 * // ✅ Pattern : appeler Drain() systématiquement en fin de frame/update
		 *
		 * // 5. Confondre NkGameplayEventBus (gameplay) et EventBus (moteur)
		 * // ❌ bus.Emit<NkKeyPressEvent>(...);  // NkKeyPressEvent est pour EventBus (Core)
		 * // ✅ bus.Emit<PlayerJumpedEvent>(...);  // Événement gameplay métier
		 * @endcode
		 */

		/** @} */ // end of NkGameplayEventBus_Examples group
```

## Lignes 351 à 369 de l'en-tête

```cpp
		 * @example
		 * @code
		 * NkGameplayEventBus bus;
		 *
		 * // Souscription à un événement de dégâts
		 * auto subId = bus.Subscribe<DamageEvent>([](const DamageEvent& evt) {
		 *     ApplyDamage(evt.target, evt.amount);
		 * });
		 *
		 * // Émission immédiate
		 * bus.Emit<DamageEvent>({playerId, 25.0f});
		 *
		 * // Émission différée (sécurisée pendant itération)
		 * bus.Queue<DamageEvent>({enemyId, 10.0f});
		 * bus.Drain();  // Exécute tous les événements en file
		 *
		 * // Désabonnement
		 * bus.Unsubscribe<DamageEvent>(subId);
		 * @endcode
```

## Lignes 138 à 149 de l'en-tête

```cpp
		 * @example
		 * @code
		 * NkEventChannel<DamageEvent> channel;
		 *
		 * auto id = channel.Subscribe([](const DamageEvent& evt) {
		 *     printf("Dégâts reçus : %.1f\n", evt.amount);
		 * });
		 *
		 * channel.Emit({10.0f, sourceEntity});  // Exécution immédiate
		 * channel.Queue({5.0f, otherEntity});   // Exécution au prochain Drain()
		 * channel.Drain();                      // Exécute les événements en file
		 * @endcode
```

## Lignes 9 à 36 de l'en-tête

```cpp
 * Ce fichier expose l'API publique pour :
 * - Souscrire à des événements gameplay typés avec des callbacks
 * - Émettre des événements immédiatement (Emit) ou de façon différée (Queue/Drain)
 * - Gérer la thread-safety via NkMutex pour les accès concurrents
 * - Désabonner proprement via des SubscriptionId uniques
 * - Purger les handlers désactivés sans allocation heap
 *
 * 🔹 RENOMMAGE IMPORTANT : NkEventBus → NkGameplayEventBus
 *    Raison : évite le conflit avec EventBus (Nkentseu/Core/EventBus.h) qui gère
 *    les événements moteur (input, fenêtre, plateforme).
 *
 *    • NkGameplayEventBus = événements GAMEPLAY entre systèmes ECS
 *    • EventBus           = événements MOTEUR (NkKeyPressEvent, NkWindowClose…)
 *
 * 🔹 Modifications STL-free :
 *    • std::function → NkFunction (wrapper léger sans allocation heap)
 *    • std::vector → NkVector (conteneur séquentiel maison)
 *    • std::unique_ptr → NkOwned<T> / placement-new inline (pas de heap indirect)
 *    • std::mutex → NkMutex (NKThreading, abstraction portable)
 *    • typeid(T).name() → NkTypeRegistry::TypeId<T>() (compile-time, zéro runtime)
 *    • std::remove_if → boucle manuelle write-pointer (pas de <algorithm>)
 *
 * 🔹 Philosophie de conception :
 *    • Zéro allocation heap sur le chemin critique (Emit/Drain)
 *    • Thread-safe par défaut via NkLockGuard sur chaque opération publique
 *    • Type-safe grâce aux templates + TypeRegistry pour l'identification
 *    • Deferred pattern (Queue/Drain) pour sécurité pendant l'itération ECS
 *
```
