// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkECSDefines.h
// Types fondamentaux, macros, constantes partagées dans tout le module NkECS.
// =============================================================================
#pragma once

// =============================================================================
// 1. En-têtes système et dépendances internes
// =============================================================================
#include <cstdint>	   // Pour les types entiers à largeur fixe
#include <cstddef>	   // Pour std::size_t
#include <type_traits> // Pour les traits de type (utilitaires templates)
#include <utility>	   // Pour std::forward, std::move, etc.
#include <limits>	   // Pour les valeurs limites des types numériques

#include "NKCore/NkTypes.h" // Définitions communes de types du moteur (uint8, float32, etc.)
#include "NKLogger/NkLog.h" // Système de logging (utilisé pour les assertions)

namespace nkentseu {
	namespace ecs {

		// =============================================================================
		// 2. Alias de types numériques (cohérence avec les conventions du moteur)
		// =============================================================================
		/** @brief Entier non signé sur 8 bits (nkentseu::uint8, repris dans ecs). */
		using uint8 = nkentseu::uint8;
		/** @brief Entier non signé sur 16 bits (nkentseu::uint16, repris dans ecs). */
		using uint16 = nkentseu::uint16;
		/** @brief Entier non signé sur 32 bits (nkentseu::uint32, repris dans ecs). */
		using uint32 = nkentseu::uint32;
		/** @brief Entier non signé sur 64 bits (nkentseu::uint64, repris dans ecs). */
		using uint64 = nkentseu::uint64;

		/** @brief Entier signé sur 8 bits (nkentseu::int8, repris dans ecs). */
		using int8 = nkentseu::int8;
		/** @brief Entier signé sur 16 bits (nkentseu::int16, repris dans ecs). */
		using int16 = nkentseu::int16;
		/** @brief Entier signé sur 32 bits (nkentseu::int32, repris dans ecs). */
		using int32 = nkentseu::int32;
		/** @brief Entier signé sur 64 bits (nkentseu::int64, repris dans ecs). */
		using int64 = nkentseu::int64;

		/** @brief Taille ou nombre d'éléments, non signé (nkentseu::usize, repris dans ecs). */
		using usize = nkentseu::usize;

		/** @brief Flottant simple précision, 32 bits (nkentseu::float32, repris dans ecs). */
		using float32 = nkentseu::float32;
		/** @brief Flottant double précision, 64 bits (nkentseu::float64, repris dans ecs). */
		using float64 = nkentseu::float64;

		// =============================================================================
		// 3. NkEntityId — Identifiant fort d'entité avec protection contre la réutilisation
		// =============================================================================
		/**
		 * @brief L'identifiant d'une entité : un index dans la table du monde et une génération.
		 *
		 * Quand une entité est détruite, la génération de son index augmente : un ancien
		 * identifiant ne désigne plus rien (NkWorld::IsAlive rend faux), même si l'index sert
		 * à une nouvelle entité. La génération 0 est réservée à « invalide ».
		 * @ingroup ECSCore
		 */
		struct NkEntityId {
				// --- Constantes de valeurs invalides ---
				static constexpr uint32 kInvalidIndex = 0xFFFFFFFFu; // Index réservé pour "aucune entité"
				static constexpr uint32 kInvalidGen = 0u;			 // Génération invalide

				// --- Membres ---
				uint32 index = kInvalidIndex; // Index dans le tableau d'entités
				uint32 gen = kInvalidGen;	  // Numéro de génération (incrémenté à chaque destruction)

				// --- Vérification de validité ---
				/**
				 * @brief Vrai si l'identifiant est bien formé (index et génération non réservés).
				 * @return true si index != kInvalidIndex et gen != kInvalidGen.
				 * @note Ne dit pas si l'entité vit encore : seul NkWorld::IsAlive le sait.
				 */
				[[nodiscard]] constexpr bool IsValid() const noexcept {
					return index != kInvalidIndex && gen != kInvalidGen;
				}

				// --- Sérialisation / désérialisation sur 64 bits ---
				/**
				 * @brief Range l'identifiant dans un seul entier de 64 bits.
				 * @return La génération dans les 32 bits hauts, l'index dans les 32 bits bas.
				 */
				[[nodiscard]] constexpr uint64 Pack() const noexcept {
					return (static_cast<uint64>(gen) << 32u) | static_cast<uint64>(index);
				}

				/**
				 * @brief Reconstruit un identifiant rangé par Pack().
				 * @param v Valeur de 64 bits : génération en haut, index en bas.
				 * @return L'identifiant correspondant (Unpack(id.Pack()) == id).
				 */
				[[nodiscard]] static constexpr NkEntityId Unpack(uint64 v) noexcept {
					return {
						static_cast<uint32>(v & 0xFFFFFFFFu), // Partie basse : index
						static_cast<uint32>(v >> 32u)		  // Partie haute : génération
					};
				}

				// --- Constructeur d'identifiant invalide ---
				/**
				 * @brief L'identifiant « aucune entité ».
				 * @return {kInvalidIndex, kInvalidGen} ; IsValid() y rend false.
				 */
				[[nodiscard]] static constexpr NkEntityId Invalid() noexcept {
					return {kInvalidIndex, kInvalidGen};
				}

				// --- Opérateurs de comparaison ---
				/**
				 * @brief Égalité : même index et même génération.
				 * @param o Identifiant comparé.
				 * @return true si les deux champs sont égaux.
				 */
				constexpr bool operator==(NkEntityId o) const noexcept {
					return index == o.index && gen == o.gen;
				}

				/**
				 * @brief Différence : l'inverse de operator==.
				 * @param o Identifiant comparé.
				 * @return true si l'index ou la génération diffère.
				 */
				constexpr bool operator!=(NkEntityId o) const noexcept {
					return !(*this == o);
				}

				/**
				 * @brief Ordre total, pour servir de clé dans un conteneur trié.
				 * @param o Identifiant comparé.
				 * @return true si Pack() < o.Pack() (génération d'abord, puis index).
				 */
				constexpr bool operator<(NkEntityId o) const noexcept {
					return Pack() < o.Pack();
				}
		};

		// =============================================================================
		// 4. Identifiants pour les composants et les archétypes
		// =============================================================================
		/**
		 * @brief Le numéro d'un type de composant, donné par NkTypeRegistry à son enregistrement.
		 * @note Valeur réservée : kInvalidComponentId (0xFFFFFFFF).
		 */
		using NkComponentId = uint32;

		// Valeur réservée pour "composant inexistant".
		static constexpr NkComponentId kInvalidComponentId = 0xFFFFFFFFu;

		/**
		 * @brief Le numéro d'un archétype (une combinaison unique de types de composants).
		 * @note Valeur réservée : kInvalidArchetypeId (0xFFFFFFFF).
		 */
		using NkArchetypeId = uint32;

		// Valeur réservée pour "archétype invalide".
		static constexpr NkArchetypeId kInvalidArchetypeId = 0xFFFFFFFFu;

		// =============================================================================
		// 5. Constantes globales de dimensionnement de l'ECS
		// =============================================================================
		// Nombre maximal de types de composants différents supportés.
		static constexpr uint32 kMaxComponentTypes = 256u;

		// Nombre maximal d'archétypes pouvant coexister.
		static constexpr uint32 kMaxArchetypes = 4096u;

		// Nombre maximal d'entités vivantes simultanément (~1 million).
		static constexpr uint32 kMaxEntities = (1u << 20u);

		// Taille d'un chunk de mémoire (16 Ko), utilisé pour le stockage dense.
		static constexpr uint32 kChunkSize = 16u * 1024u;

		// Nombre maximal de systèmes dans un groupe d'exécution.
		static constexpr uint32 kMaxSystemsPerGroup = 128u;

// =============================================================================
// 6. Macros utilitaires (attributs et optimisations)
// =============================================================================
// Indique que la valeur de retour ne doit pas être ignorée.
#define NKECS_NODISCARD [[nodiscard]]

// Suggère l'inlining au compilateur.
#define NKECS_INLINE inline

// Force l'inlining (spécifique MSVC, GCC, Clang).
#define NKECS_FORCEINLINE __forceinline

// Macro pour marquer un chemin de code inatteignable.
// Aide le compilateur à optimiser et à éviter des warnings.
#if defined(_MSC_VER)
#define NKECS_UNREACHABLE() __assume(false) // MSVC
#elif defined(__GNUC__) || defined(__clang__)
#define NKECS_UNREACHABLE() __builtin_unreachable() // GCC / Clang
#else
#define NKECS_UNREACHABLE()                                                                                            \
	do {                                                                                                               \
	} while (0) // Fallback (aucun effet)
#endif

// Macro d'assertion utilisée en développement.
// En cas d'échec, appelle la fonction interne AssertFail.
#define NKECS_ASSERT(cond)                                                                                             \
	do {                                                                                                               \
		if (!(cond)) {                                                                                                 \
			::nkentseu::ecs::detail::AssertFail(#cond, __FILE__, __LINE__);                                            \
		}                                                                                                              \
	} while (0)

		// =============================================================================
		// 7. Détail : Gestion des assertions (header-only, logging via NkLogger)
		// =============================================================================
		namespace detail {
			// Fonction appelée lors d'un échec d'assertion.
			// En production, elle pourrait déclencher un crash handler.
			inline void AssertFail(const char *cond, const char *file, int line) noexcept {
				// Évite les warnings "unused parameter" en production.
				(void)cond;
				(void)file;
				(void)line;

				// Log l'erreur via le logger global du moteur.
				// Si le logger n'est pas disponible, on pourrait appeler std::abort().
				logger.Error("Assertion failed: {0} at {1}:{2}", cond, file, line);

				// Optionnel : provoquer un arrêt brutal.
				// std::abort();
			}
		} // namespace detail

		// =============================================================================
		// 8. Utilitaires de hachage (FNV-1a 64 bits)
		// =============================================================================
		// Le hachage FNV-1a est utilisé pour générer des identifiants uniques à partir
		// de chaînes de caractères (par exemple, pour les noms de composants).
		namespace detail {
			// Constantes de l'algorithme FNV-1a 64 bits.
			constexpr uint64 kFNVBasis = 14695981039346656037ULL; // Valeur initiale du hash
			constexpr uint64 kFNVPrime = 1099511628211ULL;		  // Multiplicateur

			// Hachage d'une chaîne de caractères terminée par '\0'.
			constexpr uint64 FNV1a(const char *s, uint64 h = kFNVBasis) noexcept {
				// Fin de chaîne : retourne le hash courant.
				return (!s || !*s) ? h : FNV1a(s + 1, (h ^ static_cast<uint64>(*s)) * kFNVPrime);
			}

			// Hachage d'un bloc mémoire quelconque.
			constexpr uint64 FNV1aBytes(const uint8 *data, usize len, uint64 h = kFNVBasis) noexcept {
				for (usize i = 0; i < len; ++i) {
					h = (h ^ static_cast<uint64>(data[i])) * kFNVPrime;
				}
				return h;
			}
		} // namespace detail

		// =============================================================================
		// 9. NkSpan — Vue légère sur un tableau contigu (compatibilité C++20)
		// =============================================================================
		/**
		 * @brief Une vue sur un tableau contigu : un pointeur et un nombre d'éléments, sans copie.
		 * @tparam T Type des éléments (const T pour une vue en lecture).
		 * @note La vue ne possède rien : le tableau doit vivre plus longtemps qu'elle. Aucun
		 *       contrôle de bornes.
		 * @ingroup ECSCore
		 */
		template <typename T> struct NkSpan {
				// Pointeur vers le premier élément.
				T *data = nullptr;

				// Nombre d'éléments dans la vue.
				usize size = 0;

				// Constructeur par défaut (vide).
				constexpr NkSpan() noexcept = default;

				// Constructeur à partir d'un pointeur et d'une taille.
				constexpr NkSpan(T *d, usize s) noexcept : data(d), size(s) {
				}

				/**
				 * @brief Vue sur un tableau C entier ; sa taille N est déduite.
				 * @param arr Tableau regardé (non copié).
				 */
				template <usize N> constexpr NkSpan(T (&arr)[N]) noexcept : data(arr), size(N) {
				}

				/**
				 * @brief Début de la vue, pour une boucle `for (x : vue)`.
				 * @return Pointeur sur le premier élément (data).
				 */
				constexpr T *begin() const noexcept {
					return data;
				}

				/**
				 * @brief Fin de la vue, juste après le dernier élément.
				 * @return data + size.
				 */
				constexpr T *end() const noexcept {
					return data + size;
				}

				/**
				 * @brief Accès à l'élément i, sans contrôle de bornes.
				 * @param i Position, de 0 à size - 1.
				 * @return Référence sur data[i].
				 */
				constexpr T &operator[](usize i) const noexcept {
					return data[i];
				}

				/**
				 * @brief Vrai si la vue ne contient aucun élément.
				 * @return true si size == 0.
				 */
				constexpr bool empty() const noexcept {
					return size == 0;
				}
		};

	} // namespace ecs
} // namespace nkentseu

// =============================================================================
// EXEMPLES D'UTILISATION DE NKECSDEFINES.H
// =============================================================================
//
// Ce fichier définit les briques de base de l'ECS. Il n'est généralement pas
// inclus directement (il l'est via NKECS.h), mais il est utile de comprendre
// comment manipuler ses types.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Manipulation de NkEntityId
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECSDefines.h"

	void ExampleEntityId() {
		using namespace nkentseu::ecs;

		// Création d'un identifiant valide (index 42, génération 1).
		NkEntityId id1{42, 1};

		// Test de validité.
		if (id1.IsValid()) {
			// Empaquetage dans un uint64 (pratique pour le réseau/sérialisation).
			uint64 packed = id1.Pack();

			// Reconstruction depuis la valeur empaquetée.
			NkEntityId id2 = NkEntityId::Unpack(packed);

			// Comparaison.
			assert(id1 == id2);
		}

		// Identifiant invalide.
		NkEntityId invalid = NkEntityId::Invalid();
		assert(!invalid.IsValid());
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation de NkSpan
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECSDefines.h"

	void ExampleSpan() {
		using namespace nkentseu::ecs;

		int arr[] = {1, 2, 3, 4, 5};

		// Construction d'un span sur un tableau C.
		NkSpan<int> span(arr);

		// Parcours avec une boucle for-range.
		for (int& value : span) {
			value *= 2;
		}

		// Accès par index.
		span[0] = 10;

		// Test de vacuité.
		assert(!span.empty());
		assert(span.size == 5);
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Assertions et macros
// -----------------------------------------------------------------------------
/*
	#include "NkECS/NkECSDefines.h"

	void ExampleAssertions() {
		using namespace nkentseu::ecs;

		int* ptr = nullptr;

		// L'assertion échouera et loguera l'erreur via NkLogger.
		NKECS_ASSERT(ptr != nullptr);

		// Utilisation de NKECS_UNREACHABLE() après un switch exhaustif.
		enum Color { Red, Green, Blue };
		Color c = Red;
		switch (c) {
			case Red:   break;
			case Green: break;
			case Blue:  break;
			default:    NKECS_UNREACHABLE(); // Ne devrait jamais arriver
		}
	}
*/

// =============================================================================