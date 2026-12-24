// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
/**
 * @file NkTypeRegistry.h
 * @brief Le registre des types de composants (ComponentMeta, NkTypeRegistry), le masque NkComponentMask et la
 *        macro NK_COMPONENT.
 * @ingroup ECSCore
 */
// =============================================================================
// Core/NkTypeRegistry.h
// Registre central de tous les types de components.
//
// Design :
//  - Chaque type T reçoit un NkComponentId unique via NkComponentTraits<T>::Id()
//    lors du premier appel (lazy init, thread-safe via atomic).
//  - NkTypeRegistry stocke les métadonnées : taille, alignement, ctor/dtor/move.
//  - Zéro macro obligatoire — l'enregistrement est automatique via template.
//  - NK_COMPONENT(T) est optionnel : il enrichit les métadonnées (nom, champs).
// =============================================================================

#pragma once

// -----------------------------------------------------------------------------
// En-têtes nécessaires pour le registre de types
// -----------------------------------------------------------------------------
#include "NKECS/NkECSDefines.h" // Constantes (kMaxComponentTypes) et macros utilitaires
#include <atomic>				// Pour les opérations thread‑safe sur les IDs
#include <cstring>				// Pour std::memcpy, std::memcmp
#include <typeinfo>				// Pour obtenir le nom du type à l'exécution
#include <new>					// Pour le placement new (construction dans un buffer)

namespace nkentseu {

	// -------------------------------------------------------------------------
	// Forward declarations du pont reflexion (Phase 4).
	// ComponentMeta porte un pointeur NkClass (NKReflection, couche System) et
	// des hooks (de)serialize sur NkArchive (NKSerialization). On les declare
	// ici en avant pour ne PAS tirer les en-tetes lourds de System dans chaque
	// unite de compilation ECS : seuls le pont (NkReflectBridge) et l'appelant
	// de la serialisation incluent les en-tetes complets.
	// -------------------------------------------------------------------------
	namespace reflection {
		class NkClass;
	}
	class NkArchive;

	namespace ecs {

		// =========================================================================
		// ComponentMeta
		// =========================================================================
		/**
		 * @brief Tout ce que l'ECS doit savoir d'un type de composant sans connaître T : numéro, nom, taille,
		 *        alignement, fonctions de cycle de vie et crochets de réflexion.
		 *
		 * C'est par elle que NkComponentPool construit, copie, déplace et détruit des valeurs.
		 * @note Un composant déclaré par un script (RegisterDynamic) n'a pas de fonctions de cycle de vie :
		 *       il est traité comme des octets (copiés, ou mis à zéro).
		 * @ingroup ECSCore
		 */
		struct ComponentMeta {
				// Identifiant unique attribué par le registre.
				NkComponentId id = kInvalidComponentId;

				// Nom lisible du type (par défaut le nom décoré retourné par typeid).
				// Peut être écrasé via SetName ou la macro NK_COMPONENT.
				const char *name = "<unknown>";

				// Hash 64 bits du nom du type (FNV‑1a) – utilisé pour des comparaisons
				// rapides et la compatibilité entre modules.
				uint64 typeHash = 0;

				// Taille en octets du type (retournée par sizeof(T)).
				uint32 size = 0;

				// Alignement requis en octets (retourné par alignof(T)).
				uint32 align = 0;

				// Vrai si le type est une classe vide (std::is_empty_v<T>).
				// Les tag components ne consomment pas de mémoire dans les chunks.
				bool isZeroSize = false;

				// ---------------------------------------------------------------------
				// Pointeurs sur fonctions de gestion du cycle de vie.
				// Ces pointeurs sont typés `void` pour rester indépendants de T.
				// Ils sont initialisés avec les fonctions du namespace `detail`
				// spécialisées pour chaque type.
				// ---------------------------------------------------------------------

				// Construit `count` instances de T par défaut à l'adresse `ptr`.
				void (*defaultConstruct)(void *ptr, uint32 count) = nullptr;

				// Détruit `count` instances de T situées à l'adresse `ptr`.
				void (*destruct)(void *ptr, uint32 count) = nullptr;

				// Déplace `count` instances de T de `src` vers `dst`.
				// Utilisé lors du déplacement d'une entité vers un autre chunk.
				void (*moveConstruct)(void *dst, void *src, uint32 count) = nullptr;

				// Copie `count` instances de T de `src` vers `dst`.
				// Utilisé pour la duplication d'entités ou de composants.
				void (*copyConstruct)(void *dst, const void *src, uint32 count) = nullptr;

				// Échange deux instances de T (utile pour le tri, la défragmentation).
				void (*swapAt)(void *a, void *b) = nullptr;

				// ---------------------------------------------------------------------
				// Pont reflexion (Phase 4 — NKReflection comme source de verite).
				// ---------------------------------------------------------------------

				// Meta-classe NKReflection generee a partir des champs reflechis du
				// composant (NkFieldInfo -> NkProperty). nullptr si le composant n'a
				// pas ete enregistre via NkRegisterComponentReflection<T>().
				const ::nkentseu::reflection::NkClass *reflectClass = nullptr;

				// Serialise l'instance de composant a `comp` dans l'archive via le
				// pont generique NkReflectSerializer::SerializeReflected(reflectClass,
				// comp, ar). nullptr si pas de reflexion enregistree.
				void (*serialize)(const void *comp, ::nkentseu::NkArchive &ar) = nullptr;

				// Remplit l'instance de composant a `comp` depuis l'archive via
				// NkReflectSerializer::DeserializeReflected(reflectClass, comp, ar).
				void (*deserialize)(void *comp, const ::nkentseu::NkArchive &ar) = nullptr;

				// (25/11/2026, scripts) Vrai pour un composant DÉCLARÉ À L'EXÉCUTION (un script,
				// NkTypeRegistry::RegisterDynamic) : aucun type C++, aucun crochet ; le pool le
				// traite comme des octets (NkComponentPool : zéro, copie, déplacement).
				bool isDynamic = false;
		};

		// =========================================================================
		// Fonctions internes de gestion du cycle de vie (namespace detail)
		// =========================================================================
		// Ces templates génèrent les fonctions de construction / destruction /
		// copie / déplacement pour un type T donné. Elles utilisent `if constexpr`
		// pour optimiser les cas triviaux (types vides, trivialement copiables, etc.).
		namespace detail {

			// Construction par défaut de `count` objets T à l'adresse `ptr`.
			// Si T est vide, aucune opération n'est effectuée (gain de performance).
			template <typename T> void DefaultConstruct(void *ptr, uint32 count) noexcept {
				if constexpr (!std::is_empty_v<T>) {
					T *p = static_cast<T *>(ptr);
					for (uint32 i = 0; i < count; ++i) {
						new (p + i) T();
					}
				}
			}

			// Destruction de `count` objets T à l'adresse `ptr`.
			// Ignorée si T est vide ou trivialement destructible.
			template <typename T> void Destruct(void *ptr, uint32 count) noexcept {
				if constexpr (!std::is_empty_v<T> && !std::is_trivially_destructible_v<T>) {
					T *p = static_cast<T *>(ptr);
					for (uint32 i = 0; i < count; ++i) {
						p[i].~T();
					}
				}
			}

			// Construction par déplacement de `count` objets T de `src` vers `dst`.
			// Utilise std::memcpy si le type est trivialement déplaçable.
			template <typename T> void MoveConstruct(void *dst, void *src, uint32 count) noexcept {
				if constexpr (!std::is_empty_v<T>) {
					T *d = static_cast<T *>(dst);
					T *s = static_cast<T *>(src);
					if constexpr (std::is_trivially_move_constructible_v<T>) {
						std::memcpy(d, s, count * sizeof(T));
					} else {
						for (uint32 i = 0; i < count; ++i) {
							new (d + i) T(std::move(s[i]));
						}
					}
				}
			}

			// Construction par copie de `count` objets T de `src` vers `dst`.
			// Utilise std::memcpy si le type est trivialement copiable.
			template <typename T> void CopyConstruct(void *dst, const void *src, uint32 count) noexcept {
				if constexpr (!std::is_empty_v<T>) {
					T *d = static_cast<T *>(dst);
					const T *s = static_cast<const T *>(src);
					if constexpr (std::is_trivially_copy_constructible_v<T>) {
						std::memcpy(d, s, count * sizeof(T));
					} else {
						for (uint32 i = 0; i < count; ++i) {
							new (d + i) T(s[i]);
						}
					}
				}
			}

			// Échange deux instances de T en utilisant ADL (Argument Dependent Lookup)
			// sur std::swap ou une surcharge personnalisée.
			template <typename T> void SwapAt(void *a, void *b) noexcept {
				if constexpr (!std::is_empty_v<T>) {
					using std::swap;
					swap(*static_cast<T *>(a), *static_cast<T *>(b));
				}
			}

			// ---------------------------------------------------------------------
			// Compteur global pour les IDs de composants.
			// Démarré à 1 car la valeur 0 est réservée pour "invalide".
			// ---------------------------------------------------------------------
			inline std::atomic<uint32> gNextComponentId{1u};

			// Stockage thread‑safe de l'ID pour un type T.
			// Chaque type a sa propre instance statique de cette structure.
			template <typename T> struct ComponentIdStorage {
					inline static std::atomic<NkComponentId> value{kInvalidComponentId};
			};

		} // namespace detail

		// =========================================================================
		// NkTypeRegistry – Singleton global gérant l'enregistrement des types
		// =========================================================================
		/**
		 * @brief Le registre unique des types de composants : il donne un numéro à chaque type, au premier
		 *        usage, et garde ses métadonnées (ComponentMeta) dans un tableau indexé par ce numéro.
		 * @note kMaxComponentTypes types au plus. Register et RegisterDynamic sont sûrs entre fils (verrou
		 *       interne) ; les numéros dépendent de l'ordre du premier usage.
		 * @ingroup ECSCore
		 */
		class NkTypeRegistry {
			public:
				/**
				 * @brief Le registre unique du programme (variable statique locale).
				 * @return Référence sur le registre.
				 */
				static NkTypeRegistry &Global() noexcept {
					static NkTypeRegistry sInstance;
					return sInstance;
				}

				/**
				 * @brief Enregistre le type T s'il ne l'est pas encore et rend son numéro.
				 *
				 * Lecture sans verrou quand le numéro existe déjà ; sinon, sous le verrou, les métadonnées sont
				 * remplies (nom typeid, taille, alignement, fonctions de cycle de vie de T).
				 * @tparam T Type du composant (const et référence retirés).
				 * @return Son numéro ; une assertion échoue au-delà de kMaxComponentTypes.
				 */
				template <typename T> NkComponentId Register() noexcept {
					// Supprime les qualificateurs const et référence.
					using TRaw = std::remove_const_t<std::remove_reference_t<T>>;

					// Lecture atomique sans lock – la plupart des appels trouveront l'ID déjà présent.
					NkComponentId id = detail::ComponentIdStorage<TRaw>::value.load(std::memory_order_acquire);
					if (id != kInvalidComponentId) {
						return id;
					}

					// Double‑checked locking : on verrouille et on relit au cas où un autre
					// thread aurait enregistré le type entre temps.
					// NB : on utilise le UniqueLock interne (RAII sur SpinLock) et non
					// std::unique_lock — mMutex est un SpinLock maison, et cela evite une
					// dependance a <mutex> en compilation standalone.
					UniqueLock lock(mMutex);
					id = detail::ComponentIdStorage<TRaw>::value.load(std::memory_order_relaxed);
					if (id != kInvalidComponentId) {
						return id;
					}

					// Attribution d'un nouvel ID depuis le compteur global.
					id = detail::gNextComponentId.fetch_add(1, std::memory_order_relaxed);
					// Vérification que l'on ne dépasse pas la capacité maximale définie.
					NKECS_ASSERT(id < kMaxComponentTypes);

					// Construction des métadonnées pour ce type.
					ComponentMeta meta{};
					meta.id = id;
					meta.name = typeid(TRaw).name(); // Nom démanglé à l'exécution
					meta.typeHash = detail::FNV1a(typeid(TRaw).name());
					meta.size = static_cast<uint32>(sizeof(TRaw));
					meta.align = static_cast<uint32>(alignof(TRaw));
					meta.isZeroSize = std::is_empty_v<TRaw>;
					meta.defaultConstruct = detail::DefaultConstruct<TRaw>;
					meta.destruct = detail::Destruct<TRaw>;
					meta.moveConstruct = detail::MoveConstruct<TRaw>;
					meta.copyConstruct = detail::CopyConstruct<TRaw>;
					meta.swapAt = detail::SwapAt<TRaw>;

					// Stockage dans le tableau (si l'ID est dans les limites).
					if (id < kMaxComponentTypes) {
						mMetas[id] = meta;
					}

					// Sauvegarde de l'ID dans le stockage atomique du type T.
					detail::ComponentIdStorage<TRaw>::value.store(id, std::memory_order_release);

					// Mise à jour du nombre de types enregistrés.
					mNumRegistered = id + 1;
					return id;
				}

				// ---------------------------------------------------------------------
				// (25/11/2026, scripts) Enregistre un composant DÉCLARÉ À L'EXÉCUTION (par un
				// script), SANS type C++ : c'est ce qui permet à un créateur de déclarer « Vie »
				// en AngelScript, Python ou Lua sans macro (CONCEPTION_SCRIPTS.md, M10).
				// Le composant est TRIVIAL : aucun crochet ; le pool met à zéro, copie et déplace
				// ses octets. Idempotent par NOM : même nom, même taille, même alignement -> même
				// identifiant. Un nom déjà pris avec une autre disposition (ou par un type C++)
				// rend kInvalidComponentId : pas d'écrasement silencieux.
				// Le nom n'est PAS copié : il doit vivre aussi longtemps que le registre.
				// ---------------------------------------------------------------------
				/**
				 * @brief Enregistre un composant déclaré à l'exécution (par un script), sans type C++.
				 * @param name  Nom du composant ; non copié, il doit vivre aussi longtemps que le registre.
				 * @param size  Taille en octets, non nulle.
				 * @param align Alignement en octets, puissance de deux.
				 * @return Son numéro : le même pour un même nom, une même taille et un même alignement ;
				 *         kInvalidComponentId si un argument est invalide, si le nom est pris autrement ou si
				 *         le registre est plein.
				 */
				NkComponentId RegisterDynamic(const char *name, uint32 size, uint32 align) noexcept {
					if (name == nullptr || name[0] == '\0' || size == 0u || align == 0u || (align & (align - 1u)) != 0u) {
						return kInvalidComponentId;
					}
					UniqueLock lock(mMutex);
					const NkComponentId existing = FindByNameNoLock(name);
					if (existing != kInvalidComponentId) {
						const ComponentMeta &m = mMetas[existing];
						return (m.isDynamic && m.size == size && m.align == align) ? existing : kInvalidComponentId;
					}
					const NkComponentId id = detail::gNextComponentId.fetch_add(1u); // (28/11, sans-std) etait memory_order_relaxed ; l'ordre par defaut est plus fort, sous le verrou mMutex
					if (id >= kMaxComponentTypes) {
						return kInvalidComponentId;
					}
					ComponentMeta meta{};
					meta.id = id;
					meta.name = name;
					meta.typeHash = detail::FNV1a(name);
					meta.size = size;
					meta.align = align;
					meta.isZeroSize = false;
					meta.isDynamic = true;
					mMetas[id] = meta;
					if (mNumRegistered < id + 1u) {
						mNumRegistered = id + 1u;
					}
					return id;
				}

				// ---------------------------------------------------------------------
				// (25/11/2026, scripts) Identifiant d'un composant par son NOM (celui de
				// NK_COMPONENT, de SetName ou de RegisterDynamic) ; kInvalidComponentId sinon.
				// ---------------------------------------------------------------------
				/**
				 * @brief Le numéro d'un composant enregistré, par son nom.
				 * @param name Nom donné par NK_COMPONENT, SetName ou RegisterDynamic.
				 * @return Son numéro, ou kInvalidComponentId (nom nul ou inconnu).
				 * @note Lecture sans verrou.
				 */
				[[nodiscard]] NkComponentId FindByName(const char *name) const noexcept {
					return FindByNameNoLock(name);
				}

				// ---------------------------------------------------------------------
				// Remplace le nom du composant par une chaîne plus lisible.
				// Typiquement appelé par la macro NK_COMPONENT.
				// ---------------------------------------------------------------------
				/**
				 * @brief Remplace le nom d'un composant par un nom lisible (macro NK_COMPONENT).
				 * @param id   Numéro du composant ; ignoré au-delà de kMaxComponentTypes.
				 * @param name Nouveau nom, non copié (un littéral).
				 */
				void SetName(NkComponentId id, const char *name) noexcept {
					if (id < kMaxComponentTypes) {
						mMetas[id].name = name;
					}
				}

				// ---------------------------------------------------------------------
				// Renseigne les hooks de reflexion/serialisation d'un composant.
				// Appele par le pont NkRegisterComponentReflection<T>() (Phase 4).
				// ---------------------------------------------------------------------
				/**
				 * @brief Branche la réflexion et la sérialisation d'un composant (NkRegisterComponentReflection<T>).
				 * @param id           Numéro du composant ; ignoré au-delà de kMaxComponentTypes.
				 * @param reflectClass Classe NKReflection générée pour le composant.
				 * @param serialize    Crochet qui écrit une valeur dans une archive.
				 * @param deserialize  Crochet qui relit une valeur depuis une archive.
				 */
				void SetReflection(NkComponentId id, const ::nkentseu::reflection::NkClass *reflectClass,
								   void (*serialize)(const void *, ::nkentseu::NkArchive &),
								   void (*deserialize)(void *, const ::nkentseu::NkArchive &)) noexcept {
					if (id < kMaxComponentTypes) {
						mMetas[id].reflectClass = reflectClass;
						mMetas[id].serialize = serialize;
						mMetas[id].deserialize = deserialize;
					}
				}

				// ---------------------------------------------------------------------
				// Récupère les métadonnées d'un composant à partir de son ID.
				// Retourne nullptr si l'ID est invalide ou non enregistré.
				// ---------------------------------------------------------------------
				/**
				 * @brief Les métadonnées d'un composant.
				 * @param id Numéro du composant.
				 * @return Ses métadonnées, ou nullptr si `id` n'est pas inférieur à Count().
				 */
				[[nodiscard]] const ComponentMeta *Get(NkComponentId id) const noexcept {
					if (id >= mNumRegistered) {
						return nullptr;
					}
					return &mMetas[id];
				}

				// ---------------------------------------------------------------------
				// Retourne le nombre total de types enregistrés jusqu'à présent.
				// ---------------------------------------------------------------------
				/**
				 * @brief Le nombre de cases utiles : le plus haut numéro attribué, plus un.
				 * @return Ce nombre.
				 */
				[[nodiscard]] uint32 Count() const noexcept {
					return mNumRegistered;
				}

				// ---------------------------------------------------------------------
				// Helper : retourne l'ID du type T (enregistre automatiquement si besoin).
				// ---------------------------------------------------------------------
				/**
				 * @brief Le numéro du type T, enregistré au besoin (même chose que Register<T>()).
				 * @tparam T Type du composant.
				 * @return Son numéro.
				 */
				template <typename T> [[nodiscard]] NkComponentId IdOf() noexcept {
					return Register<T>();
				}

				// ---------------------------------------------------------------------
				// Helper : nom lisible du type T (enregistre automatiquement si besoin).
				// Utilisé par la couche moteur (Noge : prefab/factory) comme clé de
				// composant. Voir doc NkWorld.h (« typeid().name() -> TypeName<T>() »).
				// ---------------------------------------------------------------------
				/**
				 * @brief Le nom du type T dans le registre (enregistré au besoin), clé de composant du moteur.
				 * @tparam T Type du composant.
				 * @return Son nom (celui de NK_COMPONENT s'il est posé, sinon celui de typeid), ou "".
				 */
				template <typename T> [[nodiscard]] const char *TypeName() noexcept {
					const NkComponentId id = Register<T>();
					return (id < kMaxComponentTypes && mMetas[id].name) ? mMetas[id].name : "";
				}

				// ---------------------------------------------------------------------
				// Version const – ne modifie pas l'état du registre.
				// Si le type n'a jamais été enregistré, retourne kInvalidComponentId.
				// ---------------------------------------------------------------------
				/**
				 * @brief Le numéro du type T s'il est déjà enregistré, sans rien enregistrer.
				 * @tparam T Type du composant.
				 * @return Son numéro, ou kInvalidComponentId s'il n'a jamais été enregistré.
				 */
				template <typename T> [[nodiscard]] NkComponentId IdOfConst() const noexcept {
					using TRaw = std::remove_const_t<std::remove_reference_t<T>>;
					const NkComponentId id = detail::ComponentIdStorage<TRaw>::value.load(std::memory_order_acquire);
					return id;
				}

			private:
				// Constructeur par défaut privé (singleton).
				NkTypeRegistry() noexcept = default;

				// (25/11/2026, scripts) Recherche par nom, sans verrou (l'appelant tient mMutex ou
				// accepte une lecture concurrente, comme Get). Seules les entrées ENREGISTRÉES
				// comptent (mMetas[i].id == i) : le nom par défaut "<unknown>" des cases vides
				// ne répond jamais.
				[[nodiscard]] NkComponentId FindByNameNoLock(const char *name) const noexcept {
					if (name == nullptr) {
						return kInvalidComponentId;
					}
					for (uint32 i = 0; i < mNumRegistered && i < kMaxComponentTypes; ++i) {
						const char *n = mMetas[i].name;
						if (mMetas[i].id != i || n == nullptr) {
							continue;
						}
						const char *a = n;
						const char *b = name;
						while (*a != '\0' && *a == *b) {
							++a;
							++b;
						}
						if (*a == *b) {
							return i;
						}
					}
					return kInvalidComponentId;
				}

				// Tableau contenant les métadonnées de tous les composants enregistrés.
				// Indexé par NkComponentId.
				ComponentMeta mMetas[kMaxComponentTypes] = {};

				// Nombre de types actuellement enregistrés (utilisé pour des bornes rapides).
				uint32 mNumRegistered = 0;

				// ---------------------------------------------------------------------
				// SpinLock minimaliste
				// ---------------------------------------------------------------------
				// Évite la dépendance à <mutex> et son overhead.
				// L'enregistrement est rare (une fois par type au démarrage), donc
				// un spinlock est acceptable.
				struct SpinLock {
						std::atomic_flag flag = ATOMIC_FLAG_INIT;

						// Boucle jusqu'à l'acquisition du verrou.
						/**
						 * @brief Prend le verrou, en attente active jusqu'à ce qu'il se libère.
						 */
						void lock() noexcept {
							while (flag.test_and_set(std::memory_order_acquire)) {
								// attente active
							}
						}

						// Libère le verrou.
						/**
						 * @brief Rend le verrou.
						 */
						void unlock() noexcept {
							flag.clear(std::memory_order_release);
						}
				};

				// RAII pour le SpinLock (équivalent de std::unique_lock).
				struct UniqueLock {
						SpinLock &sl;

						UniqueLock(SpinLock &s) noexcept : sl(s) {
							sl.lock();
						}

						~UniqueLock() noexcept {
							sl.unlock();
						}
				};

				SpinLock mMutex;
		};

		// =========================================================================
		// Helpers globaux – accès simplifié depuis n'importe où dans l'ECS
		// =========================================================================

		/**
		 * @brief Le numéro de composant du type T dans le registre global, enregistré au besoin.
		 * @tparam T Type du composant.
		 * @return Son numéro.
		 * @ingroup ECSCore
		 */
		template <typename T> [[nodiscard]] NKECS_INLINE NkComponentId NkIdOf() noexcept {
			return NkTypeRegistry::Global().IdOf<T>();
		}

		/**
		 * @brief Les métadonnées du type T dans le registre global, enregistré au besoin.
		 * @tparam T Type du composant.
		 * @return Ses métadonnées (jamais nul une fois T enregistré).
		 * @ingroup ECSCore
		 */
		template <typename T> [[nodiscard]] NKECS_INLINE const ComponentMeta *NkMetaOf() noexcept {
			const NkComponentId id = NkIdOf<T>();
			return NkTypeRegistry::Global().Get(id);
		}

		// =========================================================================
		// NkComponentMask – Représentation compacte d'un ensemble de ComponentId
		// =========================================================================
		// Utilisé pour définir les archétypes (signature d'une entité) et les
		// requêtes (Query). Chaque bit correspond à un ComponentId.
		// La taille est fixée à kMaxComponentTypes bits (256 bits → 4 mots de 64).
		/**
		 * @brief Un ensemble de numéros de composants, un bit par numéro (kMaxComponentTypes bits).
		 * @note Sert de signature aux archétypes et de filtre aux requêtes. Un numéro hors bornes est ignoré
		 *       par Set et Clear, et absent pour Has.
		 * @ingroup ECSCore
		 */
		struct NkComponentMask {
				// Nombre de mots de 64 bits nécessaires pour couvrir tous les composants.
				static constexpr uint32 kWords = kMaxComponentTypes / 64u;

				// Les bits sont stockés dans un tableau de uint64.
				uint64 words[kWords] = {};

				/**
				 * @brief Ajoute un composant à l'ensemble.
				 * @param id Numéro du composant.
				 */
				void Set(NkComponentId id) noexcept {
					if (id < kMaxComponentTypes) {
						words[id / 64u] |= (1ULL << (id % 64u));
					}
				}

				/**
				 * @brief Retire un composant de l'ensemble.
				 * @param id Numéro du composant.
				 */
				void Clear(NkComponentId id) noexcept {
					if (id < kMaxComponentTypes) {
						words[id / 64u] &= ~(1ULL << (id % 64u));
					}
				}

				/**
				 * @brief Dit si un composant est dans l'ensemble.
				 * @param id Numéro du composant.
				 * @return true s'il y est ; false s'il n'y est pas ou si `id` est hors bornes.
				 */
				[[nodiscard]] bool Has(NkComponentId id) const noexcept {
					if (id >= kMaxComponentTypes) {
						return false;
					}
					return (words[id / 64u] >> (id % 64u)) & 1ULL;
				}

				/**
				 * @brief Dit si cet ensemble contient tous les composants d'un autre.
				 * @param other Ensemble cherché.
				 * @return true si cet ensemble est un sur-ensemble de `other` (vrai aussi si `other` est vide).
				 */
				[[nodiscard]] bool ContainsAll(const NkComponentMask &other) const noexcept {
					for (uint32 i = 0; i < kWords; ++i) {
						if ((words[i] & other.words[i]) != other.words[i]) {
							return false;
						}
					}
					return true;
				}

				/**
				 * @brief Dit si les deux ensembles ont au moins un composant en commun.
				 * @param other Autre ensemble.
				 * @return true s'ils se recoupent.
				 */
				[[nodiscard]] bool HasAny(const NkComponentMask &other) const noexcept {
					for (uint32 i = 0; i < kWords; ++i) {
						if (words[i] & other.words[i]) {
							return true;
						}
					}
					return false;
				}

				/**
				 * @brief Dit si l'ensemble est vide.
				 * @return true si aucun composant n'y est.
				 */
				[[nodiscard]] bool IsEmpty() const noexcept {
					for (uint32 i = 0; i < kWords; ++i) {
						if (words[i]) {
							return false;
						}
					}
					return true;
				}

				/**
				 * @brief Égalité bit à bit (deux archétypes de même signature).
				 * @param o Autre ensemble.
				 * @return true si les deux ensembles sont identiques.
				 */
				bool operator==(const NkComponentMask &o) const noexcept {
					return std::memcmp(words, o.words, sizeof(words)) == 0;
				}

				/**
				 * @brief Négation de l'égalité.
				 * @param o Autre ensemble.
				 * @return true si les deux ensembles diffèrent d'au moins un composant.
				 */
				bool operator!=(const NkComponentMask &o) const noexcept {
					return !(*this == o);
				}

				/**
				 * @brief Empreinte 64 bits de l'ensemble (FNV-1a sur ses mots), clé de la table des archétypes.
				 * @return L'empreinte.
				 */
				[[nodiscard]] uint64 Hash() const noexcept {
					return detail::FNV1aBytes(reinterpret_cast<const uint8 *>(words), sizeof(words));
				}

				/**
				 * @brief Le nombre de composants dans l'ensemble.
				 * @return Le nombre de bits à 1.
				 */
				[[nodiscard]] uint32 Count() const noexcept {
					uint32 n = 0;
					for (uint32 i = 0; i < kWords; ++i) {
						n += static_cast<uint32>(__builtin_popcountll(words[i]));
					}
					return n;
				}

				/**
				 * @brief Appelle une fonction pour chaque composant de l'ensemble, par numéro croissant.
				 * @param fn Fonction appelée avec chaque NkComponentId.
				 */
				template <typename Fn> void ForEach(Fn &&fn) const noexcept {
					for (uint32 w = 0; w < kWords; ++w) {
						uint64 word = words[w];
						while (word) {
							// Position du bit le plus bas (count trailing zeros).
							const uint32 bit = static_cast<uint32>(__builtin_ctzll(word));
							// Conversion en ID global.
							fn(static_cast<NkComponentId>(w * 64u + bit));
							// Efface le bit le plus bas pour passer au suivant.
							word &= word - 1ULL;
						}
					}
				}
		};

// =========================================================================
// Macro NK_COMPONENT (optionnelle) – Enregistre le type et lui donne un nom
// =========================================================================
// Utilisation : juste après la définition de la struct, écrire NK_COMPONENT(MaStruct).
// Elle crée un objet statique dont le constructeur appelle Register<Type>()
// et SetName() avec le nom littéral de la macro.
// Cela permet d'avoir des noms lisibles dans l'éditeur sans avoir à écrire
// du code manuellement.
#define NK_COMPONENT(Type)                                                                                             \
	namespace {                                                                                                        \
		/* Objet dont la construction force l'enregistrement du type. */                                               \
		struct _NkAutoReg_##Type {                                                                                     \
				_NkAutoReg_##Type() noexcept {                                                                         \
					::nkentseu::ecs::NkTypeRegistry::Global().Register<Type>();                                        \
					::nkentseu::ecs::NkTypeRegistry::Global().SetName(::nkentseu::ecs::NkIdOf<Type>(), #Type);         \
				}                                                                                                      \
		};                                                                                                             \
		/* Instance statique unique par unité de compilation. */                                                       \
		_NkAutoReg_##Type _sNkAutoReg_##Type;                                                                          \
	}

	} // namespace ecs
} // namespace nkentseu

// ============================================================
// Copyright © 2025-2026 Rihen. All rights reserved.
// Proprietary License - All Rights Reserved (see LICENSE)
// ============================================================

// =============================================================================
// EXEMPLES D'UTILISATION DE NKTYPREGISTRY.H
// =============================================================================
//
// Le registre de types est au cœur du système de composants. Il permet
// d'enregistrer dynamiquement des types et d'obtenir leurs métadonnées.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Enregistrement manuel d'un composant (sans macro)
// -----------------------------------------------------------------------------
/*
	#include "NKECS/Core/NkTypeRegistry.h"

	struct Position {
		float x, y, z;
	};

	struct Velocity {
		float vx, vy, vz;
	};

	void ManualRegistration() {
		using namespace nkentseu::ecs;

		// Accès au singleton.
		NkTypeRegistry& reg = NkTypeRegistry::Global();

		// Enregistrement explicite (appelé une seule fois).
		NkComponentId posId = reg.Register<Position>();
		NkComponentId velId = reg.Register<Velocity>();

		// Attribution d'un nom lisible.
		reg.SetName(posId, "Position");
		reg.SetName(velId, "Velocity");

		// Récupération des métadonnées.
		const ComponentMeta* metaPos = reg.Get(posId);
		if (metaPos) {
			printf("Component '%s' : size=%u, align=%u\n", metaPos->name, metaPos->size, metaPos->align);
		}

		// Utilisation des helpers globaux.
		NkComponentId id1 = NkIdOf<Position>();  // enregistre si nécessaire
		NkComponentId id2 = NkIdOf<Velocity>();

		const ComponentMeta* metaVel = NkMetaOf<Velocity>();
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation de la macro NK_COMPONENT
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Core/NkTypeRegistry.h"

	// Définition du composant.
	struct Health {
		float current;
		float max;
	};
	NK_COMPONENT(Health);  // Enregistrement automatique avec nom "Health"

	struct Armor {
		float value;
	};
	NK_COMPONENT(Armor);

	void MacroUsage() {
		using namespace nkentseu::ecs;

		// Les composants sont déjà enregistrés grâce aux objets statiques.
		NkComponentId healthId = NkIdOf<Health>();   // retourne l'ID sans appel à Register()
		NkComponentId armorId  = NkIdOf<Armor>();

		// Vérification des métadonnées.
		const ComponentMeta* meta = NkMetaOf<Health>();
		assert(meta != nullptr);
		assert(std::string(meta->name) == "Health");
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Manipulation de NkComponentMask
// -----------------------------------------------------------------------------
/*
	#include "NkECS/Core/NkTypeRegistry.h"

	void ExampleComponentMask() {
		using namespace nkentseu::ecs;

		// Supposons que Position et Velocity sont enregistrés.
		NkComponentId posId = NkIdOf<Position>();
		NkComponentId velId = NkIdOf<Velocity>();

		NkComponentMask mask;
		mask.Set(posId);
		mask.Set(velId);

		// Test d'appartenance.
		assert(mask.Has(posId));
		assert(mask.Has(velId));

		// Itération sur les bits actifs.
		mask.ForEach([](NkComponentId cid) {
			const ComponentMeta* meta = NkTypeRegistry::Global().Get(cid);
			printf("Mask contains: %s\n", meta->name);
		});

		// Comparaison de masques.
		NkComponentMask mask2;
		mask2.Set(posId);
		assert(mask.ContainsAll(mask2));  // mask est un sur-ensemble
		assert(mask.HasAny(mask2));       // ils partagent au moins un bit

		// Hachage pour utilisation dans une unordered_map.
		uint64 hash = mask.Hash();
	}
*/

// =============================================================================