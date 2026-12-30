/**
 * @file NkWorld.h
 * @brief Définition de la classe NkWorld : façade principale du moteur ECS.
 *
 *        Ce fichier expose l'API publique pour :
 *        - Créer et gérer des entités et leurs composants
 *        - Exécuter des requêtes (queries) sur les entités
 *        - Émettre et gérer des événements gameplay
 *        - Gérer les opérations différées (sécurité pendant l'itération)
 *
 *        🔹 COUCHE DE RESPONSABILITÉ :
 *           NkWorld est un système ECS AUTONOME et GÉNÉRIQUE.
 *           Il ne connaît PAS les concepts de haut niveau tels que :
 *           - NkGameObject  → défini dans Nkentseu (couche moteur)
 *           - NkPrefab      → défini dans Nkentseu (couche moteur)
 *           - NkBehaviourHost → défini dans Nkentseu (couche moteur)
 *
 *           Ces abstractions haut-niveau sont construites AU-DESSUS de NkWorld
 *           par les couches applicatives (Nkentseu). NkWorld ne les inclut pas,
 *           ne les forward-declare pas, et ne les fabrique pas.
 *
 *        🔹 Ce que NkWorld fournit :
 *           - CreateEntity() / Destroy() / DestroyDeferred()
 *           - Add<T> / Remove<T> / Get<T> / Has<T> / Set<T>
 *           - Query<Ts...> : itération cache-friendly sur les archétypes
 *           - Subscribe<T> / Emit<T> / QueueEvent<T> : bus d'événements
 *           - FlushDeferred() / DrainEvents() : gestion sécurisée
 *
 *        🔹 Modifications par rapport à la version précédente (v2) :
 *           • SUPPRESSION de CreateGameObject<T>() : appartient à Nkentseu
 *           • SUPPRESSION de CreatePrefabInstance<T>() : appartient à Nkentseu
 *           • SUPPRESSION de CreateBatch() : simplifié via NkEntityBuilder::BuildBatch()
 *           • Ajout de CreateBatch() propre sans dépendance à NkGameObject
 *           • std::vector → NkVector (conteneur maison, pas d'allocation dynamique)
 *           • std::function → NkFunction (wrapper léger sans heap)
 *           • typeid().name() → NkTypeRegistry::TypeName<T>() (noms lisibles)
 *
 *        ⚠️ Les fichiers internes (NkArchetype, NkComponentPool, etc.) peuvent encore
 *           utiliser la STL temporairement : ils ne font pas partie de l'API publique.
 * @version 3.0
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKECS/NkECSDefines.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKECS/Storage/NkArchetypeGraph.h"
#include "NKECS/Query/NkQuery.h"
#include "NKECS/Events/NkGameplayEventBus.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKCore/NkTraits.h"

namespace nkentseu {
	namespace ecs {

		// Forward declaration pour les relations circulaires
		class NkWorld;
		class NkParallelCommandBuffer; // (27/11/2026) NKECS/World/NkCommandBuffer.h

		// =====================================================================
		// 🏗️ NkEntityBuilder : API fluente pour la création chaînée d'entités
		// =====================================================================
		/**
		 * @class NkEntityBuilder
		 * @brief Builder fluide pour créer une entité avec ses composants.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKECS/monde.cpp (extrait « creer »).
		 * @ingroup ECSWorld
		 */
		class NkEntityBuilder {
			public:
				/// @brief Prépare la création d'une entité dans un monde.
				/// @param world Monde où l'entité sera créée ; il doit vivre plus longtemps que le builder.
				explicit NkEntityBuilder(NkWorld &world) noexcept;

				/**
				 * @fn With
				 * @brief Ajoute tout de suite un composant (copié) à l'entité en construction.
				 * @tparam T Type du composant.
				 * @param value Valeur initiale (par défaut T{}).
				 * @return Ce constructeur, pour chaîner.
				 */
				template <typename T> NkEntityBuilder &With(const T &value = T{}) noexcept;

				/**
				 * @fn With
				 * @brief Ajoute tout de suite un composant (déplacé) à l'entité en construction.
				 * @tparam T Type du composant.
				 * @param value Valeur initiale, déplacée.
				 * @return Ce constructeur, pour chaîner.
				 */
				template <typename T> NkEntityBuilder &With(T &&value) noexcept;

				/**
				 * @fn Build
				 * @brief Termine la chaîne.
				 * @return L'entité, créée dès la construction du constructeur ; ses composants sont déjà posés.
				 */
				[[nodiscard]] NkEntityId Build() noexcept;

			private:
				NkWorld &mWorld;
				NkEntityId mId;

				struct PendingComponent {
						NkComponentId id = kInvalidComponentId;
						NkFunction<void(NkWorld &, NkEntityId)> apply;
				};

				NkVector<PendingComponent> mPending;
		};

		// =====================================================================
		// 📦 NkBatchBuilder : Création optimisée d'entités en masse
		// =====================================================================
		/**
		 * @class NkBatchBuilder
		 * @brief Builder pour créer plusieurs entités avec les mêmes composants.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKECS/monde.cpp (extrait « lot »).
		 * @note Ce builder crée des entités ECS génériques : pour créer
		 *       des GameObjects (couche Nkentseu), utiliser
		 *       NkGameObjectFactory::CreateBatch() défini dans Nkentseu.
		 * @ingroup ECSWorld
		 */
		class NkBatchBuilder {
			public:
				/// @brief Prépare la création d'un lot d'entités.
				/// @param world Monde où les entités seront créées.
				/// @param out Tableau de count cases qui reçoit les identifiants créés.
				/// @param count Nombre d'entités à créer.
				NkBatchBuilder(NkWorld &world, NkEntityId *out, uint32 count) noexcept;

				/**
				 * @fn With
				 * @brief Note un composant à poser sur chaque entité du lot (rien n'est créé avant Build).
				 * @tparam T Type du composant.
				 * @param value Valeur copiée sur chaque entité (par défaut T{}).
				 * @return Ce constructeur, pour chaîner.
				 */
				template <typename T> NkBatchBuilder &With(const T &value = T{}) noexcept;

				/**
				 * @fn Build
				 * @brief Crée les entités du lot, leur pose les composants notés, dans l'ordre, et les écrit dans
				 *        le tableau de sortie.
				 */
				void Build() noexcept;

			private:
				NkWorld &mWorld;
				NkEntityId *mOut;
				uint32 mCount;
				NkComponentMask mMask;

				struct PendingDefault {
						NkComponentId id;
						NkFunction<void(NkWorld &, NkEntityId)> apply;
				};

				NkVector<PendingDefault> mPending;
		};

		// =====================================================================
		// 🌍 NkWorld : Façade principale du système ECS
		// =====================================================================
		/**
		 * @class NkWorld
		 * @brief Conteneur principal gérant entités, composants, requêtes et événements.
		 *
		 * 🔹 Responsabilités :
		 * - Allocation/libération d'entités via NkEntityIndex
		 * - Gestion des archétypes (groupes d'entités par signature de composants)
		 * - Exécution de queries filtrées par composants
		 * - Système d'événements gameplay découplé (NkEventBus)
		 * - Support des opérations différées (sécurité pendant les itérations)
		 *
		 * 🔹 Ce que NkWorld NE FAIT PAS (couche Nkentseu) :
		 * - NkWorld ne crée pas de NkGameObject
		 * - NkWorld ne connaît pas les Prefabs
		 * - NkWorld ne gère pas les NkBehaviour
		 * Ces abstractions sont fournies par Nkentseu qui enveloppe NkWorld.
		 *
		 * 🔹 Thread-safety : Non thread-safe par défaut. Utiliser un mutex externe
		 *    si accès concurrent requis.
		 * @note Ne vit jamais sur la pile (tables de taille fixe) : le créer par new. Exemple compilé :
		 *       Docs/exemples/Runtime/NKECS/monde.cpp.
		 * @ingroup ECSWorld
		 */
		class NkWorld {
			public:
				// ── Constructeurs / Destructeur ──────────────────────────────
				/// @brief Construit un monde vide.
				NkWorld() noexcept;
				// (27/11/2026) défini dans NkWorld.cpp : il libère le tampon de commandes entre fils.
				// ~NkWorld() noexcept = default;
				/// @brief Détruit le monde ; défini dans NkWorld.cpp parce qu'il libère le tampon de commandes entre
				///        fils.
				~NkWorld() noexcept;

				/// @brief Copie interdite : un monde possède ses archétypes, ses entités et son bus d'événements.
				NkWorld(const NkWorld &) = delete;
				/// @brief Affectation par copie interdite, pour la même raison.
				NkWorld &operator=(const NkWorld &) = delete;

				/// @brief NON déplaçable : le membre mEventBus (NkGameplayEventBus) contient un
				/// threading::NkMutex dont le move est explicitement supprimé. Un
				/// `= default` ici serait MENSONGER (le compilateur le supprimerait
				/// silencieusement). On le marque donc `= delete` explicitement pour
				/// refléter l'API réelle. Note : NkArchetypeGraph et NkEntityIndex sont
				/// eux movables proprement (vrai move déclaré, anti double-free), mais
				/// ne suffisent pas à rendre NkWorld déplaçable tant que l'EventBus ne
				/// l'est pas.
				NkWorld(NkWorld &&) noexcept = delete;
				/// @brief Affectation par déplacement interdite, pour la même raison que le constructeur par
				///        déplacement.
				NkWorld &operator=(NkWorld &&) noexcept = delete;

				// ── Création d'entités ───────────────────────────────────────
				/**
				 * @fn CreateEntity
				 * @brief Crée une entité vide (sans composants).
				 * @return ID de la nouvelle entité.
				 */
				[[nodiscard]] NkEntityId CreateEntity() noexcept;

				/**
				 * @fn Create
				 * @brief Retourne un builder pour création fluide d'entité.
				 * @return NkEntityBuilder configuré.
				 */
				[[nodiscard]] NkEntityBuilder Create() noexcept;

				/**
				 * @fn CreateBatch
				 * @brief Prépare un builder pour création en masse.
				 * @param count Nombre d'entités à créer.
				 * @param out   Tableau de sortie pour les IDs (doit avoir 'count' éléments).
				 * @return NkBatchBuilder configuré.
				 *
				 * @note Pour créer des GameObjects en masse, utiliser
				 *       NkWorld::CreateBatch() puis NkGameObject::Wrap() depuis Nkentseu.
				 */
				NkBatchBuilder CreateBatch(uint32 count, NkEntityId *out) noexcept;

				// ── Destruction d'entités ────────────────────────────────────
				/**
				 * @fn Destroy
				 * @brief Détruit immédiatement une entité et libère ses ressources.
				 * @param id ID de l'entité à détruire.
				 * @warning Ne pas appeler pendant l'itération sur un Query !
				 */
				void Destroy(NkEntityId id) noexcept;

				/**
				 * @fn DestroyDeferred
				 * @brief Marque une entité pour destruction différée (sécurisée).
				 * @param id ID de l'entité à détruire.
				 * @note La destruction effective aura lieu au prochain FlushDeferred().
				 */
				void DestroyDeferred(NkEntityId id) noexcept;

				/**
				 * @fn Defer
				 * @brief Le tampon de commandes : diffère une commande quelconque (faire apparaître un objet, poser
				 *        plusieurs composants...), jouée par FlushDeferred dans l'ordre de soumission, avec les
				 *        AddDeferred / RemoveDeferred / DestroyDeferred.
				 * @param command Fonction appelée avec le monde au prochain FlushDeferred.
				 * @note CreateEntity() ne touche aucun archétype : on peut RÉSERVER une entité pendant un parcours et
				 *       la remplir par une commande. Une commande peut en différer d'autres : elles sont jouées dans le
				 *       même FlushDeferred, après elle.
				 * @warning Comme AddDeferred et DestroyDeferred, le tampon n'est PAS protégé entre fils : l'appeler
				 *          depuis le fil principal ou un système Sequential() (les systèmes de script le sont).
				 */
				void Defer(NkFunction<void(NkWorld &)> command) noexcept;

				/**
				 * @fn DeferredCount
				 * @brief Le nombre d'opérations différées en attente.
				 * @return Ce nombre (commandes Defer et Add/Remove/DestroyDeferred, hors tampon entre fils).
				 */
				[[nodiscard]] nk_usize DeferredCount() const noexcept {
					return mDeferredOps.Size();
				}

				/**
				 * @fn ParallelCommands
				 * @brief Le tampon de commandes protégé entre fils : des systèmes parallèles y créent, détruisent,
				 *        ajoutent, chacun dans le tampon de son fil, avec une clé de tri.
				 * @return Le tampon du monde (inclure NKECS/World/NkCommandBuffer.h pour l'écrire).
				 * @note FlushDeferred le joue EN PREMIER, dans l'ordre (clé, rang d'écriture), puis les opérations
				 *       différées ci-dessus.
				 */
				[[nodiscard]] NkParallelCommandBuffer &ParallelCommands() noexcept {
					return *mParallel;
				}

				// ── État des entités ─────────────────────────────────────────
				/**
				 * @fn IsAlive
				 * @brief Dit si un identifiant désigne une entité vivante de ce monde.
				 * @param id Identifiant testé.
				 * @return true s'il est vivant et de la génération courante.
				 */
				[[nodiscard]] bool IsAlive(NkEntityId id) const noexcept {
					return mEntityIndex.IsAlive(id);
				}

				/**
				 * @fn EntityCount
				 * @brief Le nombre d'entités vivantes.
				 * @return Ce nombre.
				 */
				[[nodiscard]] uint32 EntityCount() const noexcept {
					return mEntityIndex.AliveCount();
				}

				// (25/11/2026) CONTRE-ÉPREUVE SEULEMENT (tests/test_free_list.cpp) : 256 rend
				// l'ancienne liste d'indices libres plafonnée, 0 (défaut) celle qui grandit.
				/**
				 * @fn SetLegacyFreeListCap
				 * @brief Pour la contre-épreuve du banc test_free_list seulement : rétablit l'ancienne liste des
				 *        index libres, plafonnée.
				 * @param cap 256 : l'ancienne liste plafonnée ; 0 (défaut) : la liste qui grandit.
				 */
				void SetLegacyFreeListCap(uint32 cap) noexcept {
					mEntityIndex.SetLegacyFreeListCap(cap);
				}

				// ── Gestion des composants (ajout immédiat) ─────────────────
				/**
				 * @fn Add
				 * @brief Ajoute ou met à jour un composant de type T sur une entité.
				 * @tparam T Type du composant.
				 * @param id    ID de l'entité cible.
				 * @param value Valeur à copier.
				 * @return Référence au composant dans le monde.
				 */
				template <typename T> T &Add(NkEntityId id, const T &value = T{}) noexcept;

				/**
				 * @fn Add
				 * @brief Ajoute ou met à jour un composant de type T sur une entité, par déplacement.
				 * @tparam T Type du composant.
				 * @param id    ID de l'entité cible, vivante (assertion).
				 * @param value Valeur déplacée.
				 * @return Référence au composant dans le monde (un exemplaire partagé pour un marqueur vide).
				 */
				template <typename T> T &Add(NkEntityId id, T &&value) noexcept;

				/**
				 * @fn Remove
				 * @brief Supprime immédiatement un composant d'une entité.
				 * @tparam T Type du composant à supprimer.
				 * @param id ID de l'entité cible.
				 * @warning Peut invalider les itérateurs si appelé pendant un Query !
				 */
				template <typename T> void Remove(NkEntityId id) noexcept;

				// ── Gestion des composants (opérations différées) ───────────
				/**
				 * @fn AddDeferred
				 * @brief Ajoute (ou met à jour) un composant au prochain FlushDeferred.
				 * @tparam T Type du composant.
				 * @param id    Entité cible.
				 * @param value Valeur copiée maintenant, posée au FlushDeferred (par défaut T{}).
				 */
				template <typename T> void AddDeferred(NkEntityId id, const T &value = T{}) noexcept;

				/**
				 * @fn RemoveDeferred
				 * @brief Retire un composant au prochain FlushDeferred.
				 * @tparam T Type du composant.
				 * @param id Entité cible.
				 */
				template <typename T> void RemoveDeferred(NkEntityId id) noexcept;

				// ── Accès aux composants (lecture/écriture) ─────────────────
				/**
				 * @fn Get
				 * @brief Le composant T d'une entité.
				 * @tparam T Type du composant.
				 * @param id Entité.
				 * @return Le composant, ou nullptr si l'entité est morte ou ne le porte pas.
				 */
				template <typename T> [[nodiscard]] T *Get(NkEntityId id) noexcept;

				/**
				 * @fn Get
				 * @brief Le composant T d'une entité, en lecture seule.
				 * @tparam T Type du composant.
				 * @param id Entité.
				 * @return Le composant, ou nullptr si l'entité est morte ou ne le porte pas.
				 */
				template <typename T> [[nodiscard]] const T *Get(NkEntityId id) const noexcept;

				/**
				 * @fn GetRef
				 * @brief Récupère une référence garantie vers un composant.
				 * @warning Asserte si le composant n'existe pas.
				 * @tparam T Type du composant.
				 * @param id Entité qui porte T.
				 * @return Référence au composant.
				 */
				template <typename T> [[nodiscard]] T &GetRef(NkEntityId id) noexcept;

				/**
				 * @fn Has
				 * @brief Dit si une entité porte le composant T.
				 * @tparam T Type du composant.
				 * @param id Entité.
				 * @return true si elle est vivante et porte T.
				 */
				template <typename T> [[nodiscard]] bool Has(NkEntityId id) const noexcept;

				/**
				 * @fn Set
				 * @brief Met à jour la valeur d'un composant existant.
				 * @note Silencieusement ignoré si le composant n'existe pas.
				 *       Pour garantir l'ajout, utiliser Add<T>() à la place.
				 * @tparam T Type du composant.
				 * @param id    Entité.
				 * @param value Nouvelle valeur, copiée.
				 */
				template <typename T> void Set(NkEntityId id, const T &value) noexcept;

				// ── (25/11/2026) Accès SANS GABARIT, par NkComponentId ──
				// Pour les hôtes de script et le Blueprint (CONCEPTION_SCRIPTS.md, M10) : le
				// composant peut n'avoir aucun type C++ (NkTypeRegistry::RegisterDynamic).
				// Corps dans NkWorld.cpp. Banc : tests/test_monde_brut.cpp.
				//
				// AddRaw : ajoute, ou remplace s'il est déjà là ; `valeur` = octets initiaux, ou
				// nullptr pour le défaut (zéro pour un composant dynamique). Rend l'adresse du
				// composant, ou nullptr (entité morte, identifiant inconnu, marqueur vide).
				/**
				 * @fn AddRaw
				 * @brief Ajoute un composant par son numéro, sans type C++ (scripts, composants dynamiques) ;
				 *        le remplace s'il est déjà là.
				 * @param id    Entité vivante.
				 * @param cid   Numéro du composant (NkTypeRegistry).
				 * @param value Octets initiaux, ou nullptr pour la valeur par défaut (zéro pour un composant
				 *              dynamique).
				 * @return Adresse du composant, ou nullptr (entité morte, numéro inconnu, marqueur vide).
				 */
				void *AddRaw(NkEntityId id, NkComponentId cid, const void *value = nullptr) noexcept;
				/**
				 * @fn GetRaw
				 * @brief L'adresse d'un composant, par son numéro.
				 * @param id  Entité.
				 * @param cid Numéro du composant.
				 * @return Son adresse, ou nullptr (entité morte, numéro inconnu, composant absent).
				 */
				[[nodiscard]] void *GetRaw(NkEntityId id, NkComponentId cid) noexcept;
				/**
				 * @fn HasRaw
				 * @brief Dit si une entité porte un composant, par son numéro.
				 * @param id  Entité.
				 * @param cid Numéro du composant.
				 * @return true si elle est vivante et le porte.
				 */
				[[nodiscard]] bool HasRaw(NkEntityId id, NkComponentId cid) const noexcept;
				/**
				 * @fn RemoveRaw
				 * @brief Retire tout de suite un composant, par son numéro.
				 * @param id  Entité.
				 * @param cid Numéro du composant.
				 */
				void RemoveRaw(NkEntityId id, NkComponentId cid) noexcept;

				// Parcourt chaque entité qui porte TOUS les composants ids[0..n) (n <= kMaxRawQuery) ;
				// comps[i] est l'adresse du composant ids[i] de cette entité. Ne pas ajouter ni
				// retirer de composant pendant le parcours (même règle que Query).
				// Rend le nombre d'entités visitées.
				/// @brief Nombre maximal de composants demandés à ForEachRaw ; au-delà, l'appel ne visite rien.
				static constexpr uint32 kMaxRawQuery = 16u;
				/**
				 * @typedef NkRawEachFn
				 * @brief La fonction de ForEachRaw : (données de l'appelant, entité, adresses des composants dans
				 *        l'ordre demandé).
				 */
				using NkRawEachFn = void (*)(void *userData, NkEntityId entity, void *const *comps);
				/**
				 * @fn ForEachRaw
				 * @brief Parcourt chaque entité qui porte tous les composants demandés, par leurs numéros.
				 * @param ids      Numéros des composants.
				 * @param n        Nombre de numéros, de 1 à kMaxRawQuery.
				 * @param fn       Fonction appelée pour chaque entité ; comps[i] est l'adresse du composant ids[i].
				 * @param userData Pointeur rendu tel quel à `fn`.
				 * @return Le nombre d'entités visitées ; 0 si un argument est nul, si `n` est hors bornes ou si un
				 *         numéro est inconnu.
				 * @note Ne pas ajouter ni retirer de composant pendant le parcours (même règle que Query).
				 */
				uint32 ForEachRaw(const NkComponentId *ids, uint32 n, NkRawEachFn fn, void *userData) noexcept;

				// ── Système de requêtes (Queries) ───────────────────────────
				/**
				 * @fn Query
				 * @brief Crée une requête filtrant les entités par composants requis.
				 * @tparam Ts... Liste des types de composants requis.
				 * @return NkQueryResult, à parcourir par ForEach ou ForEachBatch (il n'a pas de begin/end : une
				 *         boucle `for (auto [a, b] : world.Query<A, B>())` ne compile pas).
				 * @note Exemple compilé : Docs/exemples/Runtime/NKECS/monde.cpp (extrait « requete »).
				 */
				template <typename... Ts> [[nodiscard]] NkQueryResult<Ts...> Query() noexcept;

				// ── Système d'événements gameplay ───────────────────────────
				/**
				 * @fn Subscribe
				 * @brief Abonne une fonction aux événements de type T (bus du monde).
				 * @tparam T Type d'événement.
				 * @param fn Fonction appelée avec chaque événement T.
				 * @return L'identifiant de l'abonnement, pour Unsubscribe.
				 */
				template <typename T, typename Fn> NkGameplayEventBus::SubscriptionId Subscribe(Fn &&fn) noexcept;

				/**
				 * @fn Unsubscribe
				 * @brief Retire un abonnement aux événements de type T.
				 * @tparam T Type d'événement.
				 * @param id Identifiant rendu par Subscribe.
				 */
				template <typename T> void Unsubscribe(NkGameplayEventBus::SubscriptionId id) noexcept;

				/**
				 * @fn Emit
				 * @brief Émet un événement tout de suite : les abonnés de T sont appelés avant le retour.
				 * @tparam T Type d'événement.
				 * @param event Événement.
				 */
				template <typename T> void Emit(const T &event) noexcept;

				/**
				 * @fn Emit
				 * @brief Émet un événement tout de suite, par déplacement.
				 * @tparam T Type d'événement.
				 * @param event Événement déplacé.
				 */
				template <typename T> void Emit(T &&event) noexcept;

				/**
				 * @fn QueueEvent
				 * @brief Met un événement en file ; il est remis aux abonnés au prochain DrainEvents.
				 * @tparam T Type d'événement.
				 * @param event Événement copié.
				 */
				template <typename T> void QueueEvent(const T &event) noexcept;

				// ── Gestion des opérations différées ────────────────────────
				/**
				 * @fn FlushDeferred
				 * @brief Exécute toutes les opérations différées en attente.
				 * @note À appeler à la fin de chaque frame/logic update.
				 */
				void FlushDeferred() noexcept;

				/**
				 * @fn DrainEvents
				 * @brief Remet aux abonnés les événements mis en file par QueueEvent.
				 */
				void DrainEvents() noexcept {
					mEventBus.Drain();
				}

				// ── Accès aux sous-systèmes internes (usage avancé) ─────────
				/**
				 * @fn Graph
				 * @brief Le graphe des archétypes du monde (usage avancé).
				 * @return Référence sur le graphe.
				 */
				[[nodiscard]] NkArchetypeGraph &Graph() noexcept {
					return mGraph;
				}

				/**
				 * @fn EntityIndex
				 * @brief La table des entités du monde (usage avancé).
				 * @return Référence sur la table.
				 */
				[[nodiscard]] NkEntityIndex &EntityIndex() noexcept {
					return mEntityIndex;
				}

				/**
				 * @fn EventBus
				 * @brief Le bus d'événements du monde.
				 * @return Référence sur le bus.
				 */
				[[nodiscard]] NkGameplayEventBus &EventBus() noexcept {
					return mEventBus;
				}

				/**
				 * @fn Registry
				 * @brief Le registre global des types de composants (le même pour tous les mondes).
				 * @return NkTypeRegistry::Global().
				 */
				[[nodiscard]] static NkTypeRegistry &Registry() noexcept {
					return NkTypeRegistry::Global();
				}

			private:
				// ── Implémentation privée de Add (template) ─────────────────
				template <typename T, typename TVal> T &AddImpl(NkEntityId id, TVal &&value) noexcept;

				// (25/11/2026) L'exemplaire rendu par Add<T> quand T est un marqueur VIDE (sans
				// stockage dans l'archétype) : un objet vide n'a pas d'état, le partager est sans effet.
				template <typename T> static T &EmptyMarker() noexcept {
					static T sMarker{};
					return sMarker;
				}

				void RemoveImpl(NkEntityId id, NkComponentId cid) noexcept;

				NkComponentMask SingleMask(NkComponentId cid) noexcept {
					NkComponentMask m;
					m.Set(cid);
					return m;
				}

				struct DeferredOp {
						/**
						 * @enum Kind
						 * @brief La sorte d'opération différée : ajout, retrait, destruction ou commande (Defer).
						 */
						enum class Kind : uint8 {
							NK_DeferredOp_Add,
							NK_DeferredOp_Remove,
							NK_DeferredOp_Destroy,
							NK_DeferredOp_Call
						}; // Call : (27/11/2026) Defer
						Kind kind;
						NkEntityId entity;
						NkComponentId componentId = kInvalidComponentId;
						NkFunction<void(NkWorld &, NkEntityId)> fn;
				};

				NkArchetypeGraph mGraph;
				NkEntityIndex mEntityIndex;
				NkGameplayEventBus mEventBus;
				NkVector<DeferredOp> mDeferredOps;
				NkParallelCommandBuffer *mParallel =
					nullptr; // (27/11/2026) possédé, créé par le constructeur
		};

		// =====================================================================
		// 📦 Implémentations inline des builders (templates = header requis)
		// =====================================================================

		// ── NkEntityBuilder ─────────────────────────────────────────────────
		inline NkEntityBuilder::NkEntityBuilder(NkWorld &world) noexcept : mWorld(world), mId(world.CreateEntity()) {
		}

		template <typename T> NkEntityBuilder &NkEntityBuilder::With(const T &value) noexcept {
			mWorld.Add<T>(mId, value);
			return *this;
		}

		template <typename T> NkEntityBuilder &NkEntityBuilder::With(T &&value) noexcept {
			mWorld.Add<T>(mId, traits::NkMove(value));
			return *this;
		}

		inline NkEntityId NkEntityBuilder::Build() noexcept {
			return mId;
		}

		// ── NkBatchBuilder ──────────────────────────────────────────────────
		inline NkBatchBuilder::NkBatchBuilder(NkWorld &world, NkEntityId *out, uint32 count) noexcept
			: mWorld(world), mOut(out), mCount(count) {
		}

		template <typename T> NkBatchBuilder &NkBatchBuilder::With(const T &value) noexcept {
			mMask.Set(NkIdOf<T>());
			mPending.PushBack({NkIdOf<T>(), NkFunction<void(NkWorld &, NkEntityId)>([value](NkWorld &w, NkEntityId id) {
								   // Ajout différé : rejoué à la vidange.
								   w.Add<T>(id, value);
							   })});
			return *this;
		}

		inline void NkBatchBuilder::Build() noexcept {
			for (uint32 i = 0; i < mCount; ++i) {
				mOut[i] = mWorld.CreateEntity();
				for (nk_usize j = 0; j < mPending.Size(); ++j) {
					mPending[j].apply(mWorld, mOut[i]);
				}
			}
		}

		// ── Méthodes inline simples de NkWorld ─────────────────────────────
		inline NkEntityId NkWorld::CreateEntity() noexcept {
			return mEntityIndex.Allocate();
		}

		inline NkEntityBuilder NkWorld::Create() noexcept {
			return NkEntityBuilder(*this);
		}

		inline NkBatchBuilder NkWorld::CreateBatch(uint32 count, NkEntityId *out) noexcept {
			return NkBatchBuilder(*this, out, count);
		}

		// ── Templates d'accès aux composants (doivent rester inline) ───────
		template <typename T> T &NkWorld::Add(NkEntityId id, const T &value) noexcept {
			return AddImpl<T>(id, value);
		}

		template <typename T> T &NkWorld::Add(NkEntityId id, T &&value) noexcept {
			return AddImpl<T>(id, traits::NkMove(value));
		}

		template <typename T> void NkWorld::Remove(NkEntityId id) noexcept {
			RemoveImpl(id, NkIdOf<T>());
		}

		template <typename T> void NkWorld::AddDeferred(NkEntityId id, const T &value) noexcept {
			mDeferredOps.PushBack({DeferredOp::Kind::NK_DeferredOp_Add, id, NkIdOf<T>(),
								   NkFunction<void(NkWorld &, NkEntityId)>([value](NkWorld &w, NkEntityId eid) {
									   // Ajout différé : rejoué à la vidange.
									   w.Add<T>(eid, value);
								   })});
		}

		template <typename T> void NkWorld::RemoveDeferred(NkEntityId id) noexcept {
			mDeferredOps.PushBack({DeferredOp::Kind::NK_DeferredOp_Remove, id, NkIdOf<T>(),
								   NkFunction<void(NkWorld &, NkEntityId)>([](NkWorld &w, NkEntityId eid) {
									   // Retrait différé : rejoué à la vidange.
									   w.Remove<T>(eid);
								   })});
		}

		template <typename T> T *NkWorld::Get(NkEntityId id) noexcept {
			const NkEntityRecord *rec = mEntityIndex.GetRecord(id);
			if (!rec || rec->archetypeId == kInvalidArchetypeId) {
				return nullptr;
			}
			NkArchetype *arch = mGraph.Get(rec->archetypeId);
			return arch ? arch->GetComponent<T>(rec->row) : nullptr;
		}

		template <typename T> const T *NkWorld::Get(NkEntityId id) const noexcept {
			const NkEntityRecord *rec = mEntityIndex.GetRecord(id);
			if (!rec || rec->archetypeId == kInvalidArchetypeId) {
				return nullptr;
			}
			const NkArchetype *arch = mGraph.Get(rec->archetypeId);
			return arch ? arch->GetComponent<T>(rec->row) : nullptr;
		}

		template <typename T> T &NkWorld::GetRef(NkEntityId id) noexcept {
			T *ptr = Get<T>(id);
			NKECS_ASSERT(ptr != nullptr);
			return *ptr;
		}

		template <typename T> bool NkWorld::Has(NkEntityId id) const noexcept {
			const NkEntityRecord *rec = mEntityIndex.GetRecord(id);
			if (!rec || rec->archetypeId == kInvalidArchetypeId) {
				return false;
			}
			const NkArchetype *arch = mGraph.Get(rec->archetypeId);
			return arch && arch->Has(NkIdOf<T>());
		}

		template <typename T> void NkWorld::Set(NkEntityId id, const T &value) noexcept {
			if (T *ptr = Get<T>(id)) {
				*ptr = value;
			}
		}

		template <typename... Ts> NkQueryResult<Ts...> NkWorld::Query() noexcept {
			const NkComponentMask required = detail::MakeMask<traits::NkRemoveConst_t<Ts>...>();
			return NkQueryResult<Ts...>(mGraph, mEntityIndex, required, NkComponentMask{}, NkComponentMask{});
		}

		template <typename T, typename Fn> NkGameplayEventBus::SubscriptionId NkWorld::Subscribe(Fn &&fn) noexcept {
			return mEventBus.Subscribe<T>(traits::NkForward<Fn>(fn));
		}

		template <typename T> void NkWorld::Unsubscribe(NkGameplayEventBus::SubscriptionId id) noexcept {
			mEventBus.Unsubscribe<T>(id);
		}

		template <typename T> void NkWorld::Emit(const T &event) noexcept {
			mEventBus.Emit(event);
		}

		template <typename T> void NkWorld::Emit(T &&event) noexcept {
			mEventBus.Emit(traits::NkMove(event));
		}

		template <typename T> void NkWorld::QueueEvent(const T &event) noexcept {
			mEventBus.Queue(event);
		}

		// =====================================================================
		// 🔐 Implémentation privée : AddImpl
		// =====================================================================
		template <typename T, typename TVal> T &NkWorld::AddImpl(NkEntityId id, TVal &&value) noexcept {
			const NkComponentId cid = NkIdOf<T>();
			NkEntityRecord *rec = mEntityIndex.GetRecord(id);
			NKECS_ASSERT(rec != nullptr);

			// CAS 1 : Composant déjà présent → mise à jour directe
			if (rec->archetypeId != kInvalidArchetypeId) {
				NkArchetype *arch = mGraph.Get(rec->archetypeId);
				if (arch && arch->Has(cid)) {
					T *ptr = arch->GetComponent<T>(rec->row);
					if constexpr (traits::NkIsEmpty<T>::value) {
						// (25/11/2026) Un marqueur VIDE (NkInactive...) n'a pas de stockage : voir plus bas.
						(void)ptr;
						(void)value;
						return EmptyMarker<T>();
					} else {
						NKECS_ASSERT(ptr);
						*ptr = traits::NkForward<TVal>(value);
						return *ptr;
					}
				}
			}

			// CAS 2 : Nouveau composant → migration d'archétype
			const NkArchetypeId oldArchId = rec->archetypeId;
			const uint32 oldRow = rec->row;

			const NkArchetypeId newArchId = (oldArchId == kInvalidArchetypeId) ? mGraph.GetOrCreate(SingleMask(cid))
																			   : mGraph.AddComponent(oldArchId, cid);

			NkArchetype *newArch = mGraph.Get(newArchId);
			NKECS_ASSERT(newArch);

			uint32 newRow = 0;

			if (oldArchId != kInvalidArchetypeId) {
				NkArchetype *oldArch = mGraph.Get(oldArchId);
				newRow = newArch->MigrateFrom(*oldArch, oldRow, id);

				const NkEntityId swapped = oldArch->RemoveEntity(oldRow);
				if (swapped.IsValid()) {
					mEntityIndex.SetRecord(swapped, oldArchId, oldRow);
				}
			} else {
				newRow = newArch->AddEntity(id);
			}

			mEntityIndex.SetRecord(id, newArchId, newRow);

			T *ptr = newArch->GetComponent<T>(newRow);
			if constexpr (traits::NkIsEmpty<T>::value) {
				// (25/11/2026) Un marqueur VIDE (NkInactive, NkTag de type...) n'a pas de stockage
				// (isZeroSize, NkTypeRegistry.h:256) : GetComponent rend nullptr. Avant, l'assertion
				// « ptr » criait et `*ptr = value; return *ptr;` rendait une référence NULLE (chaque
				// SetActive(false) le faisait, banc Engine/Noge/tests/test_cycle_de_vie.cpp, c16). Un
				// marqueur vide n'a rien à écrire : on rend un exemplaire partagé, sans état.
				(void)ptr;
				(void)value;
				return EmptyMarker<T>();
			} else {
				NKECS_ASSERT(ptr);
				*ptr = traits::NkForward<TVal>(value);
				return *ptr;
			}
		}

	} // namespace ecs
} // namespace nkentseu
