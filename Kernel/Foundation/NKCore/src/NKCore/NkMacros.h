// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkMacros.h
// =============================================================================
// Description :
//   Macros utilitaires générales.
//   Toutes les macros suivent la convention NKENTSEU_UPPER_SNAKE_CASE.
//
// Date     : 2026
// Version  : 1.1.0
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkMacros.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les macros utilitaires générales (taille d'un tableau, minimum, maximum, alignement, bits...).
 * @ingroup CoreModule
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/macros_utiles.cpp
 */

#pragma once

#ifndef NKENTSEU_CORE_NKCORE_SRC_NKCORE_NKMACROS_H_INCLUDED
#define NKENTSEU_CORE_NKCORE_SRC_NKCORE_NKMACROS_H_INCLUDED

#include "NKPlatform/NkCompilerDetect.h"
#include "NkVersion.h"
#include "NkTypes.h"

// ============================================================
// STRINGIFICATION
// ============================================================

/** @brief Étape interne de NKENTSEU_STRINGIFY : met l'argument en texte sans le développer. */
#define NKENTSEU_STRINGIFY_IMPL(x) #x
/** @brief Met l'argument en chaîne APRÈS développement de ses macros (d'où l'étape interne). */
#define NKENTSEU_STRINGIFY(x) NKENTSEU_STRINGIFY_IMPL(x)

// ============================================================
// CONCATÉNATION DE TOKENS
// ============================================================

/** @brief Étape interne de NKENTSEU_CONCAT : colle les deux jetons sans les développer. */
#define NKENTSEU_CONCAT_IMPL(a, b) a##b
/** @brief Colle deux jetons après développement de leurs macros (utile avec __LINE__). */
#define NKENTSEU_CONCAT(a, b) NKENTSEU_CONCAT_IMPL(a, b)
/** @brief Colle trois jetons, comme NKENTSEU_CONCAT. */
#define NKENTSEU_CONCAT3(a, b, c) NKENTSEU_CONCAT(NKENTSEU_CONCAT(a, b), c)
/** @brief Colle quatre jetons, comme NKENTSEU_CONCAT. */
#define NKENTSEU_CONCAT4(a, b, c, d) NKENTSEU_CONCAT(NKENTSEU_CONCAT3(a, b, c), d)

// ============================================================
// TAILLE & COMPTAGE
// ============================================================

/**
 * @brief Nombre d'éléments d'un tableau statique.
 * @warning Faux sur un pointeur (tableau passé en paramètre) : aucune vérification n'est faite.
 */
#ifndef NKENTSEU_ARRAY_SIZE
#define NKENTSEU_ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif

/** @brief Étape interne de NKENTSEU_VA_ARGS_COUNT : rend le dix-septième argument. */
#define NKENTSEU_VA_ARGS_COUNT_IMPL(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, N, ...) N
/** @brief Nombre d'arguments passés, de 1 à 16 (une liste vide compte pour 1). */
#define NKENTSEU_VA_ARGS_COUNT(...)                                                                                    \
	NKENTSEU_VA_ARGS_COUNT_IMPL(__VA_ARGS__, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0)

// ============================================================
// MANIPULATION DE BITS
// ============================================================

/**
 * @brief Masque du bit x, sur 32 bits non signés.
 * @note Au-delà de 31, employer NKENTSEU_BIT64.
 */
#ifndef NKENTSEU_BIT
#define NKENTSEU_BIT(x) (1U << (x))
#endif
/** @brief Masque du bit x, sur 64 bits non signés. */
#define NKENTSEU_BIT64(x) (1ULL << (x))
/** @brief Vrai si le bit b de v est à 1. */
#define NKENTSEU_BIT_TEST(v, b) (((v) & NKENTSEU_BIT(b)) != 0)
/** @brief Met à 1 le bit b de v (v est modifié). */
#define NKENTSEU_BIT_SET(v, b) ((v) |= NKENTSEU_BIT(b))
/** @brief Met à 0 le bit b de v (v est modifié). */
#define NKENTSEU_BIT_CLEAR(v, b) ((v) &= ~NKENTSEU_BIT(b))
/** @brief Inverse le bit b de v (v est modifié). */
#define NKENTSEU_BIT_TOGGLE(v, b) ((v) ^= NKENTSEU_BIT(b))

// ============================================================
// TAILLE MÉMOIRE
// ============================================================

/** @brief x kibioctets en octets (x fois 1024), en long long pour ne pas déborder sur 32 bits. */
#define NKENTSEU_KILOBYTES(x) ((x) * 1024LL)
/** @brief x mébioctets en octets. */
#define NKENTSEU_MEGABYTES(x) (NKENTSEU_KILOBYTES(x) * 1024LL)
/** @brief x gibioctets en octets. */
#define NKENTSEU_GIGABYTES(x) (NKENTSEU_MEGABYTES(x) * 1024LL)
/** @brief x tébioctets en octets. */
#define NKENTSEU_TERABYTES(x) (NKENTSEU_GIGABYTES(x) * 1024LL)

// ============================================================
// ALIGNEMENT
// ============================================================

/**
 * @brief Aligne un pointeur vers le haut sur `alignment`.
 * @warning Inutilisable en l'état : elle appelle NKENTSEU_ALIGN_UP, qui n'est défini nulle part ; tout appel échoue
 *          à la compilation.
 */
#define NKENTSEU_ALIGN_PTR(ptr, alignment) ((void *)NKENTSEU_ALIGN_UP((uintptr_t)(ptr), (alignment)))

// ============================================================
// MIN / MAX / CLAMP / ABS
// ============================================================

/** @brief Le plus petit des deux. @warning Un des arguments est évalué deux fois : pas d'effet de bord. */
#define NK_MIN(a, b) (((a) < (b)) ? (a) : (b))
/** @brief Le plus grand des deux. @warning Un des arguments est évalué deux fois : pas d'effet de bord. */
#define NK_MAX(a, b) (((a) > (b)) ? (a) : (b))
/** @brief v ramené dans [lo, hi]. @warning Les arguments peuvent être évalués plusieurs fois. */
#define NK_CLAMP(v, lo, hi) (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))
/** @brief Valeur absolue. @warning x est évalué deux fois ; le minimum d'un entier signé déborde. */
#define NK_ABS(x) (((x) < 0) ? -(x) : (x))

// ============================================================
// SWAP
// ============================================================

/** @brief Échange a et b, tous deux du type `type`, par une variable temporaire. */
#define NK_SWAP(a, b, type)                                                                                            \
	do {                                                                                                               \
		type NKENTSEU_CONCAT(nk_tmp_, __LINE__) = (a);                                                                 \
		(a) = (b);                                                                                                     \
		(b) = NKENTSEU_CONCAT(nk_tmp_, __LINE__);                                                                      \
	} while (0)

// ============================================================
// UNUSED
// ============================================================

/** @brief Fait taire l'avertissement d'un paramètre ou d'une variable volontairement inutilisé. */
#define NKENTSEU_UNUSED(x) (void)(x)
/**
 * @brief Comme NKENTSEU_UNUSED pour deux noms.
 * @warning Développe plusieurs instructions : entourer d'accolades après un if sans accolades.
 */
#define NKENTSEU_UNUSED2(x, y)                                                                                         \
	NKENTSEU_UNUSED(x);                                                                                                \
	NKENTSEU_UNUSED(y)
/** @brief Comme NKENTSEU_UNUSED2, pour trois noms. */
#define NKENTSEU_UNUSED3(x, y, z)                                                                                      \
	NKENTSEU_UNUSED2(x, y);                                                                                            \
	NKENTSEU_UNUSED(z)
/** @brief Comme NKENTSEU_UNUSED2, pour quatre noms. */
#define NKENTSEU_UNUSED4(x, y, z, w)                                                                                   \
	NKENTSEU_UNUSED3(x, y, z);                                                                                         \
	NKENTSEU_UNUSED(w)

// ============================================================
// OFFSET & CONTAINER_OF
// ============================================================

/**
 * @brief Décalage en octets du membre `member` dans le type `type`.
 * @note Sous MSVC, emploie offsetof : <stddef.h> doit être inclus par l'appelant.
 */
#ifndef NKENTSEU_OFFSETOF
#if defined(_MSC_VER)
#define NKENTSEU_OFFSETOF(type, member) offsetof(type, member)
#else
#define NKENTSEU_OFFSETOF(type, member) __builtin_offsetof(type, member)
#endif
#endif

/** @brief Retrouve l'objet de type `type` à partir de l'adresse de son membre `member`. */
#define NKENTSEU_CONTAINER_OF(ptr, type, member) ((type *)((char *)(ptr) - NKENTSEU_OFFSETOF(type, member)))

// ============================================================
// DO-WHILE(0) BLOCKS
// ============================================================

/** @brief Ouvre le bloc « do { ... } while (0) » d'une macro à plusieurs instructions. */
#define NKENTSEU_BLOCK_BEGIN do {
/** @brief Ferme le bloc ouvert par NKENTSEU_BLOCK_BEGIN (sans point-virgule). */
#define NKENTSEU_BLOCK_END                                                                                             \
	}                                                                                                                  \
	while (0)

// ============================================================
// SCOPE GUARD (DEFER)
// ============================================================

/** @brief Étape interne de NKENTSEU_DEFER_VARNAME. */
#define NKENTSEU_DEFER_CONCAT(a, b) a##b
/** @brief Fabrique le nom unique de la variable de garde (préfixe et numéro de ligne). */
#define NKENTSEU_DEFER_VARNAME(a, b) NKENTSEU_DEFER_CONCAT(a, b)
/**
 * @brief Exécute `code` à la sortie de la portée.
 * @warning Inutilisable en l'état : avec GCC et Clang elle nomme nkentseu::NkScopeGuard, qui n'existe pas (erreur de
 *          compilation) ; avec les autres compilateurs elle est vide et `code` n'est JAMAIS exécuté.
 */
#if defined(__GNUC__) || defined(__clang__)
#define NKENTSEU_DEFER(code) auto NKENTSEU_DEFER_VARNAME(nk_defer_, __LINE__) = nkentseu::NkScopeGuard([&]() { code; })
#else
#define NKENTSEU_DEFER(code)
#endif

// ============================================================
// STATIC_ASSERT
// ============================================================

/**
 * @brief Assertion vérifiée à la compilation, avec le message `msg`.
 * @note Avant C++11 et C11 : un typedef de tableau de taille -1 échoue à sa place, sans le message.
 */
#ifndef NKENTSEU_STATIC_ASSERT
#if defined(__cplusplus) && (__cplusplus >= 201103L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201103L))
#define NKENTSEU_STATIC_ASSERT(cond, msg) static_assert(cond, msg)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define NKENTSEU_STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)
#else
#define NKENTSEU_STATIC_ASSERT(cond, msg) typedef char NKENTSEU_CONCAT(nk_static_assert_, __LINE__)[(cond) ? 1 : -1]
#endif
#endif

// ============================================================
// TYPE CHECKING
// ============================================================

/**
 * @brief Vrai si les deux types sont compatibles (GCC et Clang).
 * @warning Rend toujours 0 avec les autres compilateurs : ne pas fonder un comportement dessus.
 */
#if defined(__GNUC__) || defined(__clang__)
#define NKENTSEU_SAME_TYPE(a, b) __builtin_types_compatible_p(typeof(a), typeof(b))
#else
#define NKENTSEU_SAME_TYPE(a, b) (0)
#endif

/** @brief Taille en octets d'un type. */
#define NKENTSEU_SIZEOF_TYPE(type) sizeof(type)
/** @brief Taille en octets du membre `member` du type `type`, sans objet. */
#define NKENTSEU_SIZEOF_MEMBER(type, member) sizeof(((type *)0)->member)

// ============================================================
// ARITHMÉTIQUE SÉCURISÉE
// ============================================================

/** @brief Vrai si a + b dépasserait `max` (pour des valeurs positives ou nulles). */
#define NKENTSEU_WILL_ADD_OVERFLOW(a, b, max) ((a) > (max) - (b))
/** @brief Vrai si a * b dépasserait `max` (pour des valeurs positives ou nulles). */
#define NKENTSEU_WILL_MUL_OVERFLOW(a, b, max) ((b) != 0 && (a) > (max) / (b))

// ============================================================
// MESSAGES DE COMPILATION
// ============================================================

/**
 * @brief Affiche `msg` pendant la compilation, sans l'arrêter.
 * @note Sans effet avec un compilateur inconnu.
 */
#if defined(_MSC_VER)
#define NKENTSEU_COMPILE_MESSAGE(msg) __pragma(message(msg))
#elif defined(__GNUC__) || defined(__clang__)
#define NKENTSEU_COMPILE_MESSAGE(msg) _Pragma(NKENTSEU_STRINGIFY(message msg))
#else
#define NKENTSEU_COMPILE_MESSAGE(msg)
#endif

/** @brief Signale à la compilation un travail à faire. */
#define NKENTSEU_TODO(msg) NKENTSEU_COMPILE_MESSAGE("TODO: " msg)
/** @brief Signale à la compilation un défaut à corriger. */
#define NKENTSEU_FIXME(msg) NKENTSEU_COMPILE_MESSAGE("FIXME: " msg)

// ============================================================
// STATIC ARRAY (C99)
// ============================================================

/**
 * @brief En C99, promet qu'un paramètre tableau a au moins `size` éléments ; vide ailleurs (dont en C++).
 */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#define NKENTSEU_STATIC_ARRAY(size) static size
#else
#define NKENTSEU_STATIC_ARRAY(size)
#endif

// ============================================================
// ENCODAGE DE VERSION
// ============================================================

/** @brief Range une version dans un entier : majeur (8 bits), mineur (8 bits), correctif (16 bits). */
#define NKENTSEU_VERSION_ENCODE(major, minor, patch) (((major) << 24) | ((minor) << 16) | (patch))
/** @brief Numéro majeur d'une version encodée. */
#define NKENTSEU_VERSION_MAJOR(v) (((v) >> 24) & 0xFF)
/** @brief Numéro mineur d'une version encodée. */
#define NKENTSEU_VERSION_MINOR(v) (((v) >> 16) & 0xFF)
/** @brief Numéro de correctif d'une version encodée. */
#define NKENTSEU_VERSION_PATCH(v) ((v) & 0xFFFF)

// ============================================================
// FOR_EACH VARIADIQUE (max 4 args)
// ============================================================

/** @brief Étape interne de NKENTSEU_FOR_EACH : un argument. */
#define NKENTSEU_FOR_EACH_IMPL1(f, a) f(a)
/** @brief Étape interne de NKENTSEU_FOR_EACH : deux arguments. */
#define NKENTSEU_FOR_EACH_IMPL2(f, a, b)                                                                               \
	f(a);                                                                                                              \
	f(b)
/** @brief Étape interne de NKENTSEU_FOR_EACH : trois arguments. */
#define NKENTSEU_FOR_EACH_IMPL3(f, a, b, c)                                                                            \
	f(a);                                                                                                              \
	f(b);                                                                                                              \
	f(c)
/** @brief Étape interne de NKENTSEU_FOR_EACH : quatre arguments. */
#define NKENTSEU_FOR_EACH_IMPL4(f, a, b, c, d)                                                                         \
	f(a);                                                                                                              \
	f(b);                                                                                                              \
	f(c);                                                                                                              \
	f(d)
/** @brief Étape interne de NKENTSEU_FOR_EACH : choisit la variante selon le nombre d'arguments. */
#define NKENTSEU_FOR_EACH_IMPL(f, count, ...) NKENTSEU_FOR_EACH_IMPL##count(f, __VA_ARGS__)
/**
 * @brief Applique `f` à chacun des arguments (quatre au plus).
 * @warning Inutilisable en l'état : le nombre d'arguments est collé au nom avant d'être calculé ; tout appel échoue à
 *          la compilation (au moins avec Clang).
 */
#define NKENTSEU_FOR_EACH(f, ...) NKENTSEU_FOR_EACH_IMPL(f, NKENTSEU_VA_ARGS_COUNT(__VA_ARGS__), __VA_ARGS__)

// ============================================================
// UTILITAIRES POINTEURS
// ============================================================

/**
 * @brief Début de la page de 4 Kio contenant `ptr`.
 * @warning Le masque n'a que 32 bits : sur une machine 64 bits, la moitié haute de l'adresse est PERDUE.
 */
#define NKENTSEU_MASK_ADDRESS(ptr) ((void *)((uintptr_t)(ptr) & 0xFFFFF000))
/** @brief Distance signée en octets de ptr1 à ptr2 (les deux dans le même bloc). */
#define NKENTSEU_POINTER_DISTANCE(ptr1, ptr2) ((intptr_t)((const char *)(ptr2) - (const char *)(ptr1)))

// ============================================================
// CONVERSIONS ANGLES
// ============================================================

/** @brief Degrés vers radians, calculé en double précision. */
#define NKENTSEU_DEGREES_TO_RADIANS(d) ((d) * 3.14159265358979323846 / 180.0)
/** @brief Radians vers degrés, calculé en double précision. */
#define NKENTSEU_RADIANS_TO_DEGREES(r) ((r) * 180.0 / 3.14159265358979323846)

// ============================================================
// HINTS D'OPTIMISATION (délégation à NkPlatformInline.h si déjà défini)
// ============================================================

/** @brief Indique au compilateur que la condition est le plus souvent vraie (sans effet hors GCC et Clang). */
#ifndef NKENTSEU_LIKELY
#if defined(NKENTSEU_COMPILER_GCC) || defined(NKENTSEU_COMPILER_CLANG)
#define NKENTSEU_LIKELY(x) __builtin_expect(!!(x), 1)
/** @brief Indique au compilateur que la condition est le plus souvent fausse (sans effet hors GCC et Clang). */
#define NKENTSEU_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define NKENTSEU_LIKELY(x) (x)
#define NKENTSEU_UNLIKELY(x) (x)
#endif
#endif

/** @brief Marque un point jamais atteint. @warning L'atteindre est un comportement indéfini. */
#ifndef NKENTSEU_UNREACHABLE
#if defined(NKENTSEU_COMPILER_MSVC)
#define NKENTSEU_UNREACHABLE() __assume(0)
#elif defined(NKENTSEU_COMPILER_GCC) || defined(NKENTSEU_COMPILER_CLANG)
#define NKENTSEU_UNREACHABLE() __builtin_unreachable()
#else
#define NKENTSEU_UNREACHABLE()
#endif
#endif

#endif // NKENTSEU_CORE_NKCORE_SRC_NKCORE_NKMACROS_H_INCLUDED

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================
