// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFontTypes.h
// =============================================================================
// Description :
//   Types de base et macros du système NKFont.
//   DATE: 2026
//   VERSION: 2.0.0
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkFontTypes.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les types de base de NKFont (alias nkft_, point de code, identifiant de glyphe), ses constantes et ses macros.
 * @ingroup NKFont
 */

#pragma once

#ifndef NK_NKFONT_CORE_NKFONTTYPES_H
#define NK_NKFONT_CORE_NKFONTTYPES_H

// ============================================================
// INCLUDES
// ============================================================

#include <stdint.h>
#include <stddef.h>
#include <string.h> // memcpy, memset
#include <math.h>	// floorf, ceilf

#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"

// ============================================================
// ALIAS DE TYPES INTERNES (préfixe nkft_)
// Les types publics utilisent les alias nkentseu directement.
// ============================================================

/**
 * @typedef nkft_uint8
 * @brief Entier non signé de 8 bits (alias de nkentseu::uint8).
 * @ingroup NKFont
 */
using nkft_uint8 = nkentseu::uint8;
/**
 * @typedef nkft_uint16
 * @brief Entier non signé de 16 bits (alias de nkentseu::uint16).
 * @ingroup NKFont
 */
using nkft_uint16 = nkentseu::uint16;
/**
 * @typedef nkft_uint32
 * @brief Entier non signé de 32 bits (alias de nkentseu::uint32).
 * @ingroup NKFont
 */
using nkft_uint32 = nkentseu::uint32;
/**
 * @typedef nkft_uint64
 * @brief Entier non signé de 64 bits (alias de nkentseu::uint64).
 * @ingroup NKFont
 */
using nkft_uint64 = nkentseu::uint64;
/**
 * @typedef nkft_int8
 * @brief Entier signé de 8 bits (alias de nkentseu::int8).
 * @ingroup NKFont
 */
using nkft_int8 = nkentseu::int8;
/**
 * @typedef nkft_int16
 * @brief Entier signé de 16 bits (alias de nkentseu::int16).
 * @ingroup NKFont
 */
using nkft_int16 = nkentseu::int16;
/**
 * @typedef nkft_int32
 * @brief Entier signé de 32 bits (alias de nkentseu::int32).
 * @ingroup NKFont
 */
using nkft_int32 = nkentseu::int32;
/**
 * @typedef nkft_int64
 * @brief Entier signé de 64 bits (alias de nkentseu::int64).
 * @ingroup NKFont
 */
using nkft_int64 = nkentseu::int64;
/**
 * @typedef nkft_float32
 * @brief Flottant de 32 bits (alias de nkentseu::float32).
 * @ingroup NKFont
 */
using nkft_float32 = nkentseu::float32;
/**
 * @typedef nkft_float64
 * @brief Flottant de 64 bits (alias de nkentseu::float64).
 * @ingroup NKFont
 */
using nkft_float64 = nkentseu::float64;
/**
 * @typedef nkft_bool
 * @brief Booléen de NKFont (alias de nkentseu::nk_bool).
 * @ingroup NKFont
 */
using nkft_bool = nkentseu::nk_bool;
/**
 * @typedef nkft_size
 * @brief Taille en octets (alias de nkentseu::usize).
 * @ingroup NKFont
 */
using nkft_size = nkentseu::usize;

/**
 * @typedef NkFontCodepoint
 * @brief Codepoint Unicode (valeur entière d'un caractère Unicode).
 * @ingroup NKFont
 */
using NkFontCodepoint = nkentseu::uint32;

/**
 * @typedef NkGlyphId
 * @brief Index de glyphe dans la table interne de la fonte.
 * @ingroup NKFont
 */
using NkGlyphId = nkentseu::uint32;

// ============================================================
// CONSTANTES
// ============================================================

/**
 * @brief Valeur sentinelle pour un glyphe invalide.
 * @ingroup NKFont
 */
static constexpr NkGlyphId NKFONT_INVALID_GLYPH_ID = 0xFFFFFFFFu;

/**
 * @brief Codepoint de remplacement Unicode U+FFFD, rendu par le décodage UTF-8 sur une suite d'octets fausse.
 * @ingroup NKFont
 */
static constexpr NkFontCodepoint NKFONT_CODEPOINT_REPLACEMENT = 0x0000FFFDu;

/**
 * @brief Codepoint maximal Unicode (U+10FFFF).
 * @ingroup NKFont
 */
static constexpr NkFontCodepoint NKFONT_CODEPOINT_MAX = 0x0010FFFFu;

// ============================================================
// MACROS UTILITAIRES (constantes UPPER_SNAKE_CASE, fonctions PascalCase)
// ============================================================

#ifndef NK_FONT_UNUSED
/**
 * @brief Masque l'avertissement « variable non utilisée ».
 * @param x La variable.
 * @ingroup NKFont
 */
#define NK_FONT_UNUSED(x) (void)(x)
#endif

#ifndef NK_FONT_ASSERT
#include <assert.h>
/**
 * @brief Assertion du module NKFont : assert(x), donc rien en Release (NDEBUG).
 * @param x La condition qui doit être vraie.
 * @note Définis NK_FONT_ASSERT avant d'inclure cet en-tête pour la remplacer.
 * @ingroup NKFont
 */
#define NK_FONT_ASSERT(x) assert(x)
#endif

#ifndef NK_FONT_LIKELY
#if defined(__GNUC__) || defined(__clang__)
/**
 * @brief Indique au compilateur qu'une condition est probablement vraie.
 * @param x La condition.
 * @ingroup NKFont
 */
#define NK_FONT_LIKELY(x) __builtin_expect(!!(x), 1)
/**
 * @brief Indique au compilateur qu'une condition est probablement fausse.
 * @param x La condition.
 * @ingroup NKFont
 */
#define NK_FONT_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define NK_FONT_LIKELY(x) (x)
#define NK_FONT_UNLIKELY(x) (x)
#endif
#endif

// ============================================================
// TYPES MATH (alias depuis NKMath)
// ============================================================

namespace nkentseu {

	/**
	 * @typedef NkRecti
	 * @brief Rectangle entier (alias de math::NkIntRect).
	 * @ingroup NKFont
	 */
	using NkRecti = math::NkIntRect;

	/**
	 * @typedef NkRectf
	 * @brief Rectangle flottant (alias de math::NkFloatRect).
	 * @ingroup NKFont
	 */
	using NkRectf = math::NkFloatRect;

} // namespace nkentseu

#endif // NK_NKFONT_CORE_NKFONTTYPES_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
// Tous droits réservés.
// ============================================================
