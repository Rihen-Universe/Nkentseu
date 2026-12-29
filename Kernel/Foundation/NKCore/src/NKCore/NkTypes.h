// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkTypes.h
// =============================================================================
// Description :
//   Définition des types fondamentaux et alias pour le framework NKCore.
//
// Caractéristiques :
//  - Types entiers fixes portables (int8, uint32, int64, etc.)
//  - Types flottants avec précision explicite (float32, float64, float80)
//  - Types caractères avec support Unicode (char8, char16, char32, wchar)
//  - Wrapper NkByte constexpr pour opérations bitwise sécurisées
//  - Support optionnel des entiers 128 bits
//  - Alias hiérarchiques : court (u32), préfixé (nk_uint32), sans préfixe (uint32)
//  - Constantes de limites et valeurs spéciales (NK_NULL, INVALID_ID, etc.)
//  - Macros de conversion d'endianness portables
//  - Types avancés : Hash, Handle, ID pour les systèmes internes
//  - Intégration avec NKPlatform pour détection d'architecture et exports
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkTypes.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les types fondamentaux portables (entiers de taille fixe, flottants, caractères, NkByte) et leurs alias.
 * @ingroup CoreModule
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/types_et_limites.cpp
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/types.cpp (les fragments de a_compiler/NkTypes.md)
 * @note Exemples non compilés : Docs/exemples/Foundation/NKCore/a_compiler/NkTypes.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_CORE_NKTYPES_H
#define NKENTSEU_CORE_NKTYPES_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion des modules de détection d'architecture et des macros d'export.
// NkArchDetect.h fournit NKENTSEU_ARCH_* pour la détection CPU.
// NkPlatformExport.h fournit NKENTSEU_PLATFORM_API pour l'export de symboles.
// NkPlatformInline.h fournit NKENTSEU_FORCE_INLINE pour l'inlining forcé.

#include "NKPlatform/NkArchDetect.h"
#include "NKPlatform/NkPlatformExport.h"
#include "NKPlatform/NkPlatformInline.h"

// -------------------------------------------------------------------------
// SECTION 2 : DÉTECTION DE stdint.h ET TYPES DE BASE
// -------------------------------------------------------------------------
// Vérification de la disponibilité des types fixes standards.

/**
 * @brief Indicateur de disponibilité de <stdint.h>
 * @def NKENTSEU_HAS_STDINT
 * @ingroup TypeDetection
 * @value 1 si disponible, 0 sinon
 *
 * Défini si le compilateur supporte C99+ ou fournit les types fixes.
 */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#include <stdint.h>
#define NKENTSEU_HAS_STDINT 1
#else
#define NKENTSEU_HAS_STDINT 0
#endif

// -------------------------------------------------------------------------
// SECTION 3 : ESPACE DE NOMS PRINCIPAL (INDENTATION HIÉRARCHIQUE)
// -------------------------------------------------------------------------
// Déclaration de l'espace de noms principal nkentseu.
// Les types publics sont exportés via NKENTSEU_CLASS_EXPORT si nécessaire.
//
// NOTE SUR L'INDENTATION :
//  - Le contenu de 'nkentseu' est indenté d'un niveau
//  - Les sous-namespaces (math) sont indentés d'un niveau supplémentaire

namespace nkentseu {

// ====================================================================
// SECTION 4 : MACROS UTILITAIRES DE BASE
// ====================================================================
// Macros génériques utilisées dans les définitions de types.

/**
 * @brief Macro pour créer un masque de bit unique
 * @def BIT
 * @param x Position du bit (0-31 pour uint32)
 * @return Valeur avec seul le bit x activé
 * @ingroup TypeMacros
 *
 * @example
 * @code
 * uint32 flags = BIT(0) | BIT(3);  // 0b00001001 = 9
 * @endcode
 */
#ifndef BIT
#define BIT(x) (1u << (x))
#endif

	// ====================================================================
	// SECTION 5 : TYPES ENTIERS FIXES (PRIMITIVES)
	// ====================================================================
	// Définition de types entiers de taille garantie, indépendants de la plateforme.

	/**
	 * @brief Entier signé 8 bits
	 * @typedef int8
	 * @ingroup PrimitiveTypes
	 * @value Plage : -128 à 127
	 */
	using int8 = signed char;

	/**
	 * @brief Entier non signé 8 bits
	 * @typedef uint8
	 * @ingroup PrimitiveTypes
	 * @value Plage : 0 à 255
	 */
	using uint8 = unsigned char;

	/**
	 * @brief Entier non signé 32 bits (alias pour unsigned long)
	 * @typedef uintl32
	 * @ingroup PrimitiveTypes
	 * @note Préférer uint32 pour la portabilité
	 */
	using uintl32 = unsigned long int;

	// -------------------------------------------------------------------------
	// Sous-section : Définitions dépendantes du compilateur
	// -------------------------------------------------------------------------
	// Adaptation des types 16/32/64 bits selon le compilateur cible.

#if defined(NKENTSEU_COMPILER_MSVC)
	// MSVC : types spécifiques avec préfixe __
	using int16 = __int16;			 ///< Entier signé 16 bits.
	using uint16 = unsigned __int16; ///< Entier non signé 16 bits.
	using int32 = __int32;			 ///< Entier signé 32 bits.
	using uint32 = unsigned __int32; ///< Entier non signé 32 bits.
	using int64 = __int64;			 ///< Entier signé 64 bits.
	using uint64 = unsigned __int64; ///< Entier non signé 64 bits.
#else
	// GCC/Clang et compatibles : types standards C++
	using int16 = short;			   ///< Entier signé 16 bits.
	using uint16 = unsigned short;	   ///< Entier non signé 16 bits.
	using int32 = int;				   ///< Entier signé 32 bits.
	using uint32 = unsigned int;	   ///< Entier non signé 32 bits.
	using int64 = long long;		   ///< Entier signé 64 bits.
	using uint64 = unsigned long long; ///< Entier non signé 64 bits.
#endif

	// ====================================================================
	// SECTION 6 : STRUCTURE BYTE (WRAPPER CONSTEXPR POUR OPÉRATIONS BITWISE)
	// ====================================================================
	// Wrapper type-safe pour uint8 avec opérateurs constexpr et conversions sécurisées.

	/**
	 * @brief Wrapper type-safe pour opérations bitwise sur octets
	 * @struct NkByte
	 * @ingroup PrimitiveTypes
	 *
	 * Fournit des opérations bitwise constexpr avec vérification de type.
	 * Toutes les opérations sont noexcept et évaluables à la compilation.
	 *
	 * @note Utiliser NkByte::From<T>() pour des conversions sécurisées depuis d'autres types.
	 *
	 * @example
	 * @code
	 * NkByte flags = NkByte::From(0xFF);
	 * NkByte masked = flags & NkByte::From(0x0F);  // 0x0F
	 * uint8 value = static_cast<uint8>(masked); // Conversion explicite
	 *
	 * // Opérations constexpr
	 * constexpr NkByte b = NkByte::From(0x80) >> 4;  // 0x08
	 * @endcode
	 */
	struct NKENTSEU_CLASS_EXPORT NkByte {
			/**
			 * @brief Valeurs hexadécimales prédéfinies pour commodité
			 * @enum Value
			 * @ingroup PrimitiveTypes
			 */
			enum Value : uint8 {
				NK_Byte_0 = 0x0, ///< Valeur 0.
				NK_Byte_1 = 0x1, ///< Valeur 1.
				NK_Byte_2 = 0x2, ///< Valeur 2.
				NK_Byte_3 = 0x3, ///< Valeur 3.
				NK_Byte_4 = 0x4, ///< Valeur 4.
				NK_Byte_5 = 0x5, ///< Valeur 5.
				NK_Byte_6 = 0x6, ///< Valeur 6.
				NK_Byte_7 = 0x7, ///< Valeur 7.
				NK_Byte_8 = 0x8, ///< Valeur 8.
				NK_Byte_9 = 0x9, ///< Valeur 9.
				NK_Byte_A = 0xA, ///< Valeur 10.
				NK_Byte_B = 0xB, ///< Valeur 11.
				NK_Byte_C = 0xC, ///< Valeur 12.
				NK_Byte_D = 0xD, ///< Valeur 13.
				NK_Byte_E = 0xE, ///< Valeur 14.
				NK_Byte_F = 0xF	 ///< Valeur 15.
			};

			/** @brief Valeur brute stockée */
			uint8 value;

			/**
			 * @brief Constructeur explicite depuis uint8
			 * @param v Valeur initiale
			 */
			NKENTSEU_FORCE_INLINE constexpr explicit NkByte(uint8 v) noexcept : value(v) {
			}

			/**
			 * @brief Constructeur par défaut (valeur 0)
			 */
			NKENTSEU_FORCE_INLINE constexpr NkByte() noexcept : value(0) {
			}

			// -----------------------------------------------------------------
			// Opérateurs bitwise (constexpr, noexcept)
			// -----------------------------------------------------------------

			/**
			 * @brief OU bitwise
			 * @param b L'autre octet.
			 * @return Un nouveau NkByte : chaque bit vaut 1 s'il vaut 1 dans l'un des deux octets.
			 */
			NKENTSEU_FORCE_INLINE constexpr NkByte operator|(NkByte b) const noexcept {
				return NkByte(value | b.value);
			}

			/**
			 * @brief ET bitwise
			 * @param b L'autre octet.
			 * @return Un nouveau NkByte : chaque bit vaut 1 s'il vaut 1 dans les deux octets.
			 */
			NKENTSEU_FORCE_INLINE constexpr NkByte operator&(NkByte b) const noexcept {
				return NkByte(value & b.value);
			}

			/**
			 * @brief OU exclusif bitwise
			 * @param b L'autre octet.
			 * @return Un nouveau NkByte : chaque bit vaut 1 s'il diffère entre les deux octets.
			 */
			NKENTSEU_FORCE_INLINE constexpr NkByte operator^(NkByte b) const noexcept {
				return NkByte(value ^ b.value);
			}

			/**
			 * @brief NON bitwise
			 * @return Un nouveau NkByte dont chaque bit est inversé.
			 */
			NKENTSEU_FORCE_INLINE constexpr NkByte operator~() const noexcept {
				return NkByte(~value);
			}

			/**
			 * @brief Décalage à gauche
			 * @tparam T Type du décalage (int, uint, etc.)
			 * @param shift Nombre de positions à décaler
			 * @return Nouveau NkByte avec bits décalés
			 */
			template <typename T> NKENTSEU_FORCE_INLINE constexpr NkByte operator<<(T shift) const noexcept {
				return NkByte(static_cast<uint8>(value << shift));
			}

			/**
			 * @brief Décalage à droite
			 * @tparam T Type du décalage
			 * @param shift Nombre de positions à décaler
			 * @return Nouveau NkByte avec bits décalés
			 */
			template <typename T> NKENTSEU_FORCE_INLINE constexpr NkByte operator>>(T shift) const noexcept {
				return NkByte(static_cast<uint8>(value >> shift));
			}

			// -----------------------------------------------------------------
			// Conversions sécurisées
			// -----------------------------------------------------------------

			/**
			 * @brief Conversion sécurisée depuis n'importe quel type entier
			 * @tparam T Type source (doit être convertible en uint8)
			 * @param v Valeur à convertir
			 * @return NkByte avec valeur tronquée si nécessaire
			 *
			 * @note La conversion est silencieuse : les bits de poids fort sont perdus
			 * si T est plus large que uint8.
			 */
			template <typename T> NKENTSEU_FORCE_INLINE static constexpr NkByte From(T v) noexcept {
				return NkByte(static_cast<uint8>(v));
			}

			/**
			 * @brief Opérateur de conversion explicite vers n'importe quel type
			 * @tparam T Type cible
			 * @return Valeur convertie
			 *
			 * @note Conversion explicite requise pour éviter les ambiguïtés.
			 */
			template <typename T> NKENTSEU_FORCE_INLINE constexpr explicit operator T() const noexcept {
				return static_cast<T>(value);
			}
	};

// ====================================================================
// SECTION 7 : SUPPORT OPTIONNEL DES ENTIERS 128 BITS
// ====================================================================
// Détection et définition conditionnelle des types 128 bits.

/**
 * @brief Indicateur de disponibilité des entiers 128 bits natifs
 * @def NKENTSEU_INT128_AVAILABLE
 * @ingroup TypeDetection
 * @value 1 si __int128 disponible, 0 sinon
 *
 * Exclut les plateformes embarquées (PSP, NDS) qui ne supportent pas __int128.
 */
#if defined(__SIZEOF_INT128__) && !defined(__PSP__) && !defined(__NDS__)
#define NKENTSEU_INT128_AVAILABLE 1

	/**
	 * @brief Entier signé 128 bits (natif GCC/Clang)
	 * @typedef int128
	 * @ingroup PrimitiveTypes
	 */
	using int128 = __int128_t;

	/**
	 * @brief Entier non signé 128 bits (natif GCC/Clang)
	 * @typedef uint128
	 * @ingroup PrimitiveTypes
	 */
	using uint128 = __uint128_t;
#else
#define NKENTSEU_INT128_AVAILABLE 0

	/**
	 * @brief Structure émulant un entier signé 128 bits
	 * @struct int128
	 * @ingroup PrimitiveTypes
	 *
	 * Représentation logicielle : deux int64 (low/high).
	 * Les opérations arithmétiques doivent être implémentées manuellement.
	 */
	struct NKENTSEU_CLASS_EXPORT int128 {
			int64 low;	/** @brief 64 bits de poids faible */
			int64 high; /** @brief 64 bits de poids fort */
	};

	/**
	 * @brief Structure émulant un entier non signé 128 bits
	 * @struct uint128
	 * @ingroup PrimitiveTypes
	 */
	struct NKENTSEU_CLASS_EXPORT uint128 {
			uint64 low;	 /** @brief 64 bits de poids faible */
			uint64 high; /** @brief 64 bits de poids fort */
	};
#endif

	// ====================================================================
	// SECTION 8 : TYPES FLOTTANTS
	// ====================================================================
	// Alias avec précision explicite pour les calculs numériques.

	/**
	 * @brief Flottant simple précision (32 bits, IEEE 754)
	 * @typedef float32
	 * @ingroup PrimitiveTypes
	 * @note Équivalent à float standard
	 */
	using float32 = float;

	/**
	 * @brief Flottant double précision (64 bits, IEEE 754)
	 * @typedef float64
	 * @ingroup PrimitiveTypes
	 * @note Équivalent à double standard
	 */
	using float64 = double;

	/**
	 * @brief Flottant précision étendue (80+ bits, dépend de la plateforme)
	 * @typedef float80
	 * @ingroup PrimitiveTypes
	 * @note Sur x86 : 80 bits (long double), sur ARM : souvent 64 bits
	 */
	using float80 = long double;

	// ====================================================================
	// SECTION 9 : TYPES CARACTÈRES ET ENCODAGE
	// ====================================================================
	// Support des différents encodages de caractères (ASCII, UTF-8, UTF-16, UTF-32).

	/**
	 * @brief Type de caractère par défaut du framework
	 * @typedef Char
	 * @ingroup CharacterTypes
	 * @note Équivalent à char (encoding dépendant de la plateforme)
	 */
	using Char = char;

// -------------------------------------------------------------------------
// Sous-section : Support C++20 char8_t/char16_t/char32_t
// -------------------------------------------------------------------------
#if defined(__cplusplus) && __cplusplus >= 202002L
	/** @brief Caractère UTF-8 (C++20 char8_t) */
	using char8 = char8_t;
	/** @brief Caractère UTF-16 (C++20 char16_t) */
	using char16 = char16_t;
	/** @brief Caractère UTF-32 (C++20 char32_t) */
	using char32 = char32_t;
#else
	/** @brief Caractère UTF-8 (fallback uint8) */
	using char8 = uint8;
	/** @brief Caractère UTF-16 (fallback uint16) */
	using char16 = uint16;
	/** @brief Caractère UTF-32 (fallback uint32) */
	using char32 = uint32;
#endif

/**
 * @brief Caractère large (wchar_t sur Windows, char32 sur POSIX)
 * @typedef wchar
 * @ingroup CharacterTypes
 *
 * Abstraction portable pour le traitement de texte large.
 * Sur Windows : wchar_t (UTF-16), sur POSIX : char32 (UTF-32).
 */
#if defined(_WIN32) || defined(_WIN64)
	using wchar = wchar_t;
#else
	using wchar = char32; ///< Caractère large hors Windows : UTF-32.
#endif

// ====================================================================
// SECTION 10 : TYPES BOOLÉENS
// ====================================================================
// Définitions de types booléens avec tailles explicites.

/**
 * @brief Type booléen par défaut
 * @typedef Bool
 * @ingroup BooleanTypes
 * @note Équivalent à bool standard si non redéfini
 */
#ifndef Bool
	using Bool = bool;
#endif

	/**
	 * @brief Booléen stocké sur 8 bits (0 = false, 1 = true)
	 * @typedef Boolean
	 * @ingroup BooleanTypes
	 * @note Utile pour les structures binaires ou l'interop C
	 */
	using Boolean = uint8;

	/**
	 * @brief Booléen stocké sur 32 bits (pour alignement mémoire)
	 * @typedef bool32
	 * @ingroup BooleanTypes
	 * @note Utile pour éviter le padding dans les structures
	 */
	using bool32 = int32;

/**
 * @brief Constante true pour le type Boolean
 * @def True
 * @ingroup BooleanTypes
 * @value 1
 */
#ifndef True
	static constexpr Boolean True = 1;
#endif

/**
 * @brief Constante false pour le type Boolean
 * @def False
 * @ingroup BooleanTypes
 * @value 0
 */
#ifndef False
	static constexpr Boolean False = 0;
#endif

	// ====================================================================
	// SECTION 11 : TYPES POINTEURS ET TAILLES
	// ====================================================================
	// Alias pour les pointeurs et types de taille avec sémantique explicite.

	/** @brief Pointeur générique vers void */
	using PTR = void *;

	/** @brief Pointeur constant vers uint8 */
	using ConstBytePtr = const uint8 *;

	/** @brief Pointeur constant vers void */
	using ConstVoidPtr = const void *;

	/** @brief Pointeur mutable vers uint8 */
	using BytePtr = uint8 *;

	/** @brief Pointeur mutable vers void */
	using VoidPtr = void *;

	/** @brief Entier non signé capable de contenir un pointeur */
	using UPTR = unsigned long long int;

	/** @brief Taille non signée (alias pour uint64) */
	using usize = uint64;

/**
 * @brief Type pour les différences de pointeurs
 * @typedef ptrdiff
 * @ingroup PointerTypes
 * @note Dépend de l'architecture : int32 sur 32-bit, int64 sur 64-bit
 */
#if !defined(NKENTSEU_USING_STD_PTRDIFF_T)
#ifdef NKENTSEU_ARCH_64BIT
	using ptrdiff = int64;
#else
	using ptrdiff = int32; ///< Différence de pointeurs en 32 bits.
#endif
#endif

	/**
	 * @brief Conversion sécurisée de ConstVoidPtr vers T*
	 * @tparam T Type cible du pointeur
	 * @param ptr Pointeur source const void*
	 * @return Pointeur converti vers T*
	 * @ingroup PointerUtilities
	 *
	 * @note Cette fonction n'effectue pas de vérification de type à l'exécution.
	 * La responsabilité de la validité du cast incombe à l'appelant.
	 */
	template <typename T> NKENTSEU_FORCE_INLINE T *SafeConstCast(ConstVoidPtr ptr) noexcept {
		return const_cast<T *>(static_cast<const T *>(ptr));
	}

	/**
	 * @brief Conversion sécurisée de VoidPtr vers T*
	 * @tparam T Type cible du pointeur
	 * @param ptr Pointeur source void*
	 * @return Pointeur converti vers T*
	 * @ingroup PointerUtilities
	 */
	template <typename T> NKENTSEU_FORCE_INLINE T *NkSafeCast(VoidPtr ptr) noexcept {
		return static_cast<T *>(ptr);
	}

// ====================================================================
// SECTION 12 : TYPES DE TAILLE UNIVERSELS (CPU/GPU)
// ====================================================================
// Types de taille avec alignement spécifique pour CPU ou GPU.

/**
 * @brief Taille alignée pour opérations CPU
 * @typedef usize_cpu
 * @ingroup SizeTypes
 * @note Aligné sur 8 bytes en 64-bit, 4 bytes en 32-bit
 */
#ifdef NKENTSEU_ARCH_64BIT
	using usize_cpu = NKENTSEU_ALIGN(8) uint64;
#else
	using usize_cpu = NKENTSEU_ALIGN(4) uint32; ///< Taille CPU en 32 bits, alignée sur 4 octets.
#endif

	/**
	 * @brief Taille alignée pour opérations GPU/transfert
	 * @typedef usize_gpu
	 * @ingroup SizeTypes
	 * @note Toujours aligné sur 16 bytes pour compatibilité SIMD/DMA
	 */
	using usize_gpu = NKENTSEU_ALIGN(16) int64;

/**
 * @brief Entier signé capable de contenir un pointeur
 * @typedef intptr
 * @ingroup PointerTypes
 */
#if defined(NKENTSEU_ARCH_64BIT)
	using intptr = int64;
	using uintptr = uint64; ///< Entier non signé capable de contenir un pointeur.
#else
	using intptr = int32; ///< Entier signé capable de contenir un pointeur (32 bits).
	using uintptr = uint32; ///< Entier non signé capable de contenir un pointeur.
#endif

	// ====================================================================
	// SECTION 13 : ALIAS AVEC PRÉFIXE NKENTSEU_ (NOMENCLATURE OFFICIELLE)
	// ====================================================================
	// Alias avec préfixe nk_ pour une identification claire dans le code.

	// -------------------------------------------------------------------------
	// Types entiers signés
	// -------------------------------------------------------------------------
	using nk_int8 = int8;	  ///< Entier signé 8 bits.
	using nk_int16 = int16;	  ///< Entier signé 16 bits.
	using nk_int32 = int32;	  ///< Entier signé 32 bits.
	using nk_int64 = int64;	  ///< Entier signé 64 bits.
	using nk_int128 = int128; ///< Entier signé 128 bits (sans __int128 : deux moitiés, sans arithmétique).

	// -------------------------------------------------------------------------
	// Types entiers non signés
	// -------------------------------------------------------------------------
	using nk_uint8 = uint8;		///< Entier non signé 8 bits.
	using nk_uint16 = uint16;	///< Entier non signé 16 bits.
	using nk_uint32 = uint32;	///< Entier non signé 32 bits.
	using nk_uint64 = uint64;	///< Entier non signé 64 bits.
	using nk_uint128 = uint128; ///< Entier non signé 128 bits (sans __int128 : deux moitiés, sans arithmétique).

	// -------------------------------------------------------------------------
	// Types flottants
	// -------------------------------------------------------------------------
	using nk_float32 = float32; ///< Flottant simple précision (IEEE 754, 32 bits).
	using nk_float64 = float64; ///< Flottant double précision (IEEE 754, 64 bits).
	using nk_float80 = float80; ///< Flottant étendu (long double ; sa taille dépend du compilateur).

	// -------------------------------------------------------------------------
	// Types de taille machine
	// -------------------------------------------------------------------------
	using nk_size = usize;		///< Taille ou nombre d'éléments (non signé, largeur d'un pointeur).
	using nk_ptrdiff = ptrdiff; ///< Différence entre deux pointeurs (signée).
	using nk_intptr = intptr;	///< Entier signé qui peut contenir un pointeur.
	using nk_uintptr = uintptr; ///< Entier non signé qui peut contenir un pointeur.

	// -------------------------------------------------------------------------
	// Types booléens
	// -------------------------------------------------------------------------
	using nk_bool = Bool;		///< Booléen du langage (bool).
	using nk_boolean = Boolean; ///< Booléen 8 bits de taille garantie (formats binaires).
	using nk_bool8 = uint8;		///< Booléen stocké sur 8 bits (0 ou 1).
	using nk_bool32 = bool32;	///< Booléen stocké sur 32 bits (alignement GPU, API système).

	// -------------------------------------------------------------------------
	// Types caractères
	// -------------------------------------------------------------------------
	using nk_char = Char;			///< Caractère de texte (char).
	using nk_char8 = char8;			///< Unité de code UTF-8.
	using nk_uchar = unsigned char; ///< Caractère non signé.
	using nk_char16 = char16;		///< Unité de code UTF-16.
	using nk_char32 = char32;		///< Point de code UTF-32.
	using nk_wchar = wchar;			///< Caractère large : UTF-16 sous Windows, UTF-32 ailleurs.

	// -------------------------------------------------------------------------
	// Types octets
	// -------------------------------------------------------------------------
	using nk_byte = uint8; ///< Octet non signé (donnée brute).
	using nk_sbyte = int8; ///< Octet signé.

	// -------------------------------------------------------------------------
	// Types pointeurs
	// -------------------------------------------------------------------------
	using nk_ptr = PTR;					  ///< Pointeur générique.
	using nk_constbyteptr = ConstBytePtr; ///< Pointeur vers des octets en lecture seule.
	using nk_constvoidptr = ConstVoidPtr; ///< Pointeur générique en lecture seule.
	using nk_byteptr = BytePtr;			  ///< Pointeur vers des octets modifiables.
	using nk_voidptr = VoidPtr;			  ///< Pointeur générique modifiable.
	using nk_uptr = UPTR;				  ///< Adresse sous forme d'entier non signé.
	using nk_usize = usize;				  ///< Autre nom de nk_size.

	// ====================================================================
	// SECTION 14 : ALIAS COURTS POUR USAGE INTERNE (COMPATIBILITÉ)
	// ====================================================================
	// Alias très courts (i8, u32, f32) pour le code interne du framework.
	// Déconseillés pour le code application (préférer nk_* ou types standards).

	// -------------------------------------------------------------------------
	// Entiers signés courts
	// -------------------------------------------------------------------------
	using i8 = nk_int8;	  ///< Nom court de nk_int8.
	using i16 = nk_int16; ///< Nom court de nk_int16.
	using i32 = nk_int32; ///< Nom court de nk_int32.
	using i64 = nk_int64; ///< Nom court de nk_int64.
#if NKENTSEU_INT128_AVAILABLE
	using i128 = nk_int128; ///< Nom court de nk_int128 (seulement si le compilateur a __int128).
#endif

	// -------------------------------------------------------------------------
	// Entiers non signés courts
	// -------------------------------------------------------------------------
	using u8 = nk_uint8;   ///< Nom court de nk_uint8.
	using u16 = nk_uint16; ///< Nom court de nk_uint16.
	using u32 = nk_uint32; ///< Nom court de nk_uint32.
	using u64 = nk_uint64; ///< Nom court de nk_uint64.
#if NKENTSEU_INT128_AVAILABLE
	using u128 = nk_uint128; ///< Nom court de nk_uint128 (seulement si le compilateur a __int128).
#endif

	// -------------------------------------------------------------------------
	// Flottants courts
	// -------------------------------------------------------------------------
	using f32 = nk_float32; ///< Nom court de nk_float32.
	using f64 = nk_float64; ///< Nom court de nk_float64.
	using f80 = nk_float80; ///< Nom court de nk_float80.

	// -------------------------------------------------------------------------
	// Tailles courtes
	// -------------------------------------------------------------------------
	using usize = nk_size;	  ///< Taille ou nombre d'éléments (non signé) : le type des tailles de tout Nkentseu.
	using isize = nk_ptrdiff; ///< Taille signée (différence de pointeurs, index qui peut être négatif).

// ====================================================================
// SECTION 15 : CONSTANTES ET LIMITES DES TYPES
// ====================================================================
// Définitions des valeurs minimales et maximales pour chaque type.

// -------------------------------------------------------------------------
// Limites int8 / uint8
// -------------------------------------------------------------------------
#define NKENTSEU_INT8_MIN static_cast<nk_int8>(-128)	///< Plus petite valeur d'un nk_int8.
#define NKENTSEU_INT8_MAX static_cast<nk_int8>(127)		///< Plus grande valeur d'un nk_int8.
#define NKENTSEU_UINT8_MAX static_cast<nk_uint8>(255U)	///< Plus grande valeur d'un nk_uint8.

// -------------------------------------------------------------------------
// Limites int16 / uint16
// -------------------------------------------------------------------------
#define NKENTSEU_INT16_MIN static_cast<nk_int16>(-32768)   ///< Plus petite valeur d'un nk_int16.
#define NKENTSEU_INT16_MAX static_cast<nk_int16>(32767)	   ///< Plus grande valeur d'un nk_int16.
#define NKENTSEU_UINT16_MAX static_cast<nk_uint16>(65535U) ///< Plus grande valeur d'un nk_uint16.

// -------------------------------------------------------------------------
// Limites int32 / uint32
// -------------------------------------------------------------------------
#define NKENTSEU_INT32_MIN static_cast<nk_int32>(-2147483647 - 1) ///< Plus petite valeur d'un nk_int32.
#define NKENTSEU_INT32_MAX static_cast<nk_int32>(2147483647)	  ///< Plus grande valeur d'un nk_int32.
#define NKENTSEU_UINT32_MAX static_cast<nk_uint32>(4294967295U)	  ///< Plus grande valeur d'un nk_uint32.

// -------------------------------------------------------------------------
// Limites int64 / uint64
// -------------------------------------------------------------------------
#define NKENTSEU_INT64_MIN static_cast<nk_int64>(-9223372036854775807LL - 1) ///< Plus petite valeur d'un nk_int64.
#define NKENTSEU_INT64_MAX static_cast<nk_int64>(9223372036854775807LL)		 ///< Plus grande valeur d'un nk_int64.
#define NKENTSEU_UINT64_MAX static_cast<nk_uint64>(18446744073709551615ULL)	 ///< Plus grande valeur d'un nk_uint64.

// -------------------------------------------------------------------------
// Limites flottantes (valeurs approximatives IEEE 754)
// -------------------------------------------------------------------------
#define NKENTSEU_FLOAT32_MIN 1.175494351e-38f		 ///< Plus petit float32 positif normalisé.
#define NKENTSEU_FLOAT32_MAX 3.402823466e+38f		 ///< Plus grand float32 fini.
#define NKENTSEU_FLOAT64_MIN 2.2250738585072014e-308 ///< Plus petit float64 positif normalisé.
#define NKENTSEU_FLOAT64_MAX 1.7976931348623158e+308 ///< Plus grand float64 fini.

// -------------------------------------------------------------------------
// Limite size_t (dépend de l'architecture)
// -------------------------------------------------------------------------
#if defined(NKENTSEU_ARCH_64BIT)
#define NKENTSEU_SIZE_MAX NKENTSEU_UINT64_MAX ///< Plus grande taille représentable (64 bits).
#else
#define NKENTSEU_SIZE_MAX NKENTSEU_UINT32_MAX ///< Plus grande taille représentable (32 bits).
#endif

	// -------------------------------------------------------------------------
	// Macros de compatibilité (noms alternatifs)
	// -------------------------------------------------------------------------
	// Ces macros sont fournies pour la compatibilité avec l'ancien code.
	// Préférer les versions NKENTSEU_*_MIN/MAX ci-dessus.

#define NKENTSEU_MAX_UINT8 0xFFU						///< Ancien nom de NKENTSEU_UINT8_MAX.
#define NKENTSEU_MAX_INT8 0x7F							///< Ancien nom de NKENTSEU_INT8_MAX.
#define NKENTSEU_MIN_INT8 (-0x7F - 1)					///< Ancien nom de NKENTSEU_INT8_MIN.
#define NKENTSEU_MAX_UINT16 0xFFFFU						///< Ancien nom de NKENTSEU_UINT16_MAX.
#define NKENTSEU_MAX_INT16 0x7FFF						///< Ancien nom de NKENTSEU_INT16_MAX.
#define NKENTSEU_MIN_INT16 (-0x7FFF - 1)				///< Ancien nom de NKENTSEU_INT16_MIN.
#define NKENTSEU_MAX_UINT32 0xFFFFFFFFU					///< Ancien nom de NKENTSEU_UINT32_MAX.
#define NKENTSEU_MAX_INT32 0x7FFFFFFF					///< Ancien nom de NKENTSEU_INT32_MAX.
#define NKENTSEU_MIN_INT32 (-0x7FFFFFFF - 1)			///< Ancien nom de NKENTSEU_INT32_MIN.
#define NKENTSEU_MAX_UINT64 0xFFFFFFFFFFFFFFFFULL		///< Ancien nom de NKENTSEU_UINT64_MAX.
#define NKENTSEU_MAX_INT64 0x7FFFFFFFFFFFFFFFLL			///< Ancien nom de NKENTSEU_INT64_MAX.
#define NKENTSEU_MIN_INT64 (-0x7FFFFFFFFFFFFFFFLL - 1)	///< Ancien nom de NKENTSEU_INT64_MIN.

// -------------------------------------------------------------------------
// Limites flottantes : les macros prédéfinies du compilateur, sans <cfloat> (29/12/2026, jamais la
// bibliothèque standard). clang et gcc les définissent toujours ; msvc n'en a pas, d'où ses valeurs IEEE 754
// écrites (chez msvc, long double est un double).
// -------------------------------------------------------------------------
#if defined(__FLT_MAX__)
#define NKENTSEU_MAX_FLOAT32 __FLT_MAX__  ///< Plus grand float32 fini.
#define NKENTSEU_MIN_FLOAT32 __FLT_MIN__  ///< Plus petit float32 positif normalisé.
#define NKENTSEU_MAX_FLOAT64 __DBL_MAX__  ///< Plus grand float64 fini.
#define NKENTSEU_MIN_FLOAT64 __DBL_MIN__  ///< Plus petit float64 positif normalisé.
#define NKENTSEU_MAX_FLOAT80 __LDBL_MAX__ ///< Plus grand long double fini.
#define NKENTSEU_MIN_FLOAT80 __LDBL_MIN__ ///< Plus petit long double positif normalisé.
#else
#define NKENTSEU_MAX_FLOAT32 3.402823466e+38F		  ///< Plus grand float32 fini.
#define NKENTSEU_MIN_FLOAT32 1.175494351e-38F		  ///< Plus petit float32 positif normalisé.
#define NKENTSEU_MAX_FLOAT64 1.7976931348623158e+308  ///< Plus grand float64 fini.
#define NKENTSEU_MIN_FLOAT64 2.2250738585072014e-308  ///< Plus petit float64 positif normalisé.
#define NKENTSEU_MAX_FLOAT80 1.7976931348623158e+308L ///< Plus grand long double (égal au double chez msvc).
#define NKENTSEU_MIN_FLOAT80 2.2250738585072014e-308L ///< Plus petit long double positif normalisé.
#endif

// ====================================================================
// SECTION 16 : VALEURS SPÉCIALES ET CONSTANTES D'ERREUR
// ====================================================================
// Constantes représentant des valeurs invalides ou sentinelles.

/**
 * @brief Macro pour le pointeur nul portable
 * @def NK_NULL
 * @ingroup SpecialValues
 * @value nullptr si C++11+, 0 sinon
 */
#if defined(NKENTSEU_HAS_NULLPTR)
#define NK_NULL nullptr
#else
#define NK_NULL 0
#endif

/**
 * @brief Valeur invalide pour nk_size
 * @def NKENTSEU_INVALID_SIZE
 * @ingroup SpecialValues
 * @value (nk_size)(-1) = valeur maximale
 */
#define NKENTSEU_INVALID_SIZE static_cast<nk_size>(-1)

/**
 * @brief Valeur invalide pour les indices
 * @def NKENTSEU_INVALID_INDEX
 * @ingroup SpecialValues
 * @value Identique à NKENTSEU_INVALID_SIZE
 */
#define NKENTSEU_INVALID_INDEX static_cast<nk_size>(-1)

/**
 * @brief Identifiant invalide générique (64-bit)
 * @def NKENTSEU_INVALID_ID
 * @ingroup SpecialValues
 * @value UINT64_MAX
 */
#define NKENTSEU_INVALID_ID UINT64_MAX

/**
 * @brief Alias pour NKENTSEU_INVALID_ID
 * @def NKENTSEU_INVALID_ID_UINT64
 * @ingroup SpecialValues
 */
#define NKENTSEU_INVALID_ID_UINT64 UINT64_MAX

/**
 * @brief Identifiant invalide 32-bit
 * @def NKENTSEU_INVALID_ID_UINT32
 * @ingroup SpecialValues
 * @value UINT32_MAX
 */
#define NKENTSEU_INVALID_ID_UINT32 UINT32_MAX

/**
 * @brief Identifiant invalide 16-bit
 * @def NKENTSEU_INVALID_ID_UINT16
 * @ingroup SpecialValues
 * @value UINT16_MAX
 */
#define NKENTSEU_INVALID_ID_UINT16 UINT16_MAX

/**
 * @brief Identifiant invalide 8-bit
 * @def NKENTSEU_INVALID_ID_UINT8
 * @ingroup SpecialValues
 * @value UINT8_MAX
 */
#define NKENTSEU_INVALID_ID_UINT8 UINT8_MAX

/**
 * @brief Valeur maximale pour usize
 * @def NKENTSEU_USIZE_MAX
 * @ingroup SpecialValues
 * @value UINT64_MAX (usize est toujours uint64)
 */
#define NKENTSEU_USIZE_MAX UINT64_MAX

// ====================================================================
// SECTION 17 : MACROS DE CONVERSION D'ENDIANNESS
// ====================================================================
// Conversion entre little-endian et big-endian (ordre réseau).

/**
 * @brief Convertir uint16 vers big-endian
 * @def NkToBigEndian16
 * @param x Valeur uint16 en host order
 * @return Valeur en big-endian
 * @ingroup EndianConversion
 *
 * @note Utilise les intrinsèques du compilateur si disponibles.
 * Sur little-endian : byte-swap, sur big-endian : no-op.
 */
#ifdef NKENTSEU_ARCH_LITTLE_ENDIAN
#if defined(NKENTSEU_COMPILER_MSVC)
#define NkToBigEndian16(x) _byteswap_ushort(x)
#else
#define NkToBigEndian16(x) __builtin_bswap16(x)
#endif
#else
#define NkToBigEndian16(x) (x)
#endif

/**
 * @brief Convertir uint32 vers big-endian
 * @def NkToBigEndian32
 * @param x Valeur uint32 en host order
 * @return Valeur en big-endian
 * @ingroup EndianConversion
 */
#ifdef NKENTSEU_ARCH_LITTLE_ENDIAN
#if defined(NKENTSEU_COMPILER_MSVC)
#define NkToBigEndian32(x) _byteswap_ulong(x)
#else
#define NkToBigEndian32(x) __builtin_bswap32(x)
#endif
#else
#define NkToBigEndian32(x) (x)
#endif

/**
 * @brief Convertir uint64 vers big-endian
 * @def NkToBigEndian64
 * @param x Valeur uint64 en host order
 * @return Valeur en big-endian
 * @ingroup EndianConversion
 */
#ifdef NKENTSEU_ARCH_LITTLE_ENDIAN
#if defined(NKENTSEU_COMPILER_MSVC)
#define NkToBigEndian64(x) _byteswap_uint64(x)
#else
#define NkToBigEndian64(x) __builtin_bswap64(x)
#endif
#else
#define NkToBigEndian64(x) (x)
#endif

/**
 * @brief Convertir uint16 depuis big-endian vers host order
 * @def NkFromBigEndian16
 * @param x Valeur uint16 en big-endian
 * @return Valeur en host order
 * @ingroup EndianConversion
 *
 * @note Opération symétrique : from-big = to-big sur little-endian.
 */
#ifdef NKENTSEU_ARCH_LITTLE_ENDIAN
#define NkFromBigEndian16(x) NkToBigEndian16(x)
#else
#define NkFromBigEndian16(x) (x)
#endif

/**
 * @brief Convertir uint32 depuis big-endian vers host order
 * @def NkFromBigEndian32
 * @param x Valeur uint32 en big-endian
 * @return Valeur en host order
 * @ingroup EndianConversion
 */
#ifdef NKENTSEU_ARCH_LITTLE_ENDIAN
#define NkFromBigEndian32(x) NkToBigEndian32(x)
#else
#define NkFromBigEndian32(x) (x)
#endif

/**
 * @brief Convertir uint64 depuis big-endian vers host order
 * @def NkFromBigEndian64
 * @param x Valeur uint64 en big-endian
 * @return Valeur en host order
 * @ingroup EndianConversion
 */
#ifdef NKENTSEU_ARCH_LITTLE_ENDIAN
#define NkFromBigEndian64(x) NkToBigEndian64(x)
#else
#define NkFromBigEndian64(x) (x)
#endif

} // namespace nkentseu

// ====================================================================
// SECTION 18 : SOUS-NAMESPACE NKENTSEU::CORE - TYPES AVANCÉS
// ====================================================================
// Types spécialisés pour les systèmes internes du core.

namespace nkentseu {

	// Indentation supplémentaire pour le sous-namespace
	namespace core {

// =================================================================
// TYPES HASH
// =================================================================

/**
 * @brief Type pour les valeurs de hash (taille dépend de l'architecture)
 * @typedef NkHashValue
 * @ingroup AdvancedTypes
 * @value uint64 sur 64-bit, uint32 sur 32-bit
 *
 * Utilisé pour les tables de hachage, caches, et identifiants dérivés.
 */
#if defined(NKENTSEU_ARCH_64BIT)
		using NkHashValue = uint64;
#else
		using NkHashValue = uint32; ///< Valeur de hachage en 32 bits.
#endif

		/**
		 * @brief Hash 32 bits explicite
		 * @typedef NkHash32
		 * @ingroup AdvancedTypes
		 */
		using NkHash32 = uint32;

		/**
		 * @brief Hash 64 bits explicite
		 * @typedef NkHash64
		 * @ingroup AdvancedTypes
		 */
		using NkHash64 = uint64;

		// =================================================================
		// TYPES HANDLE (RÉFÉRENCES OPAQUES)
		// =================================================================

		/**
		 * @brief Handle opaque pour références à des ressources
		 * @typedef NkHandle
		 * @ingroup AdvancedTypes
		 * @value uintptr (taille d'un pointeur)
		 *
		 * Utilisé pour les références à des ressources gérées (textures, buffers, etc.).
		 * La valeur 0 représente un handle invalide.
		 *
		 * @example
		 * @code
		 * NkHandle texture = CreateTexture(...);
		 * if (texture != INVALID_HANDLE) {
		 *     UseTexture(texture);
		 * }
		 * @endcode
		 */
		using NkHandle = uintptr;

		/**
		 * @brief Valeur représentant un handle invalide
		 * @def INVALID_HANDLE
		 * @ingroup AdvancedTypes
		 * @value 0
		 */
		constexpr NkHandle INVALID_HANDLE = 0;

		// =================================================================
		// TYPES ID (IDENTIFIANTS UNIQUES)
		// =================================================================

		/**
		 * @brief Identifiant unique 32 bits
		 * @typedef NkID32
		 * @ingroup AdvancedTypes
		 */
		using NkID32 = uint32;

		/**
		 * @brief Identifiant unique 64 bits
		 * @typedef NkID64
		 * @ingroup AdvancedTypes
		 */
		using NkID64 = uint64;

		/**
		 * @brief Valeur représentant un ID32 invalide
		 * @def INVALID_ID32
		 * @ingroup AdvancedTypes
		 * @value 0xFFFFFFFF
		 */
		constexpr NkID32 INVALID_ID32 = 0xFFFFFFFF;

		/**
		 * @brief Valeur représentant un ID64 invalide
		 * @def INVALID_ID64
		 * @ingroup AdvancedTypes
		 * @value 0xFFFFFFFFFFFFFFFF
		 */
		constexpr NkID64 INVALID_ID64 = 0xFFFFFFFFFFFFFFFF;

	} // namespace core

} // namespace nkentseu

// ====================================================================
// SECTION 19 : SOUS-NAMESPACE NKENTSEU::MATH - TYPES MATHÉMATIQUES
// ====================================================================
// Types pour les calculs mathématiques avec précision configurable.

namespace nkentseu {

	// Indentation supplémentaire pour le sous-namespace
	namespace math {

/**
 * @brief Type flottant par défaut pour les calculs mathématiques
 * @typedef NkReal
 * @ingroup MathTypes
 * @value float32 par défaut, float64 si NKENTSEU_MATH_USE_DOUBLE défini
 *
 * Permet de basculer globalement la précision des calculs mathématiques
 * en définissant NKENTSEU_MATH_USE_DOUBLE avant l'inclusion de ce fichier.
 *
 * @example
 * @code
 * // Pour utiliser double précision partout :
 * #define NKENTSEU_MATH_USE_DOUBLE
 * #include "NKCore/NkTypes.h"
 *
 * NkReal x = 3.14159;  // float64 si NKENTSEU_MATH_USE_DOUBLE défini
 * @endcode
 */
#if defined(NKENTSEU_MATH_USE_DOUBLE)
		using NkReal = float64;
#else
		using NkReal = float32; ///< Flottant des calculs mathématiques (float64 si NKENTSEU_MATH_USE_DOUBLE).
#endif

		/**
		 * @brief Angle exprimé en radians
		 * @typedef NkRadians
		 * @ingroup MathTypes
		 * @value Alias vers NkReal
		 *
		 * Utiliser pour documenter l'unité des paramètres/retours angulaires.
		 */
		using NkRadians = NkReal;

		/**
		 * @brief Angle exprimé en degrés
		 * @typedef NkDegrees
		 * @ingroup MathTypes
		 * @value Alias vers NkReal
		 *
		 * Utiliser pour documenter l'unité des paramètres/retours angulaires.
		 * Conversion : radians = degrés * (π / 180)
		 */
		using NkDegrees = NkReal;

	} // namespace math

} // namespace nkentseu

#endif // NKENTSEU_CORE_NKTYPES_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================