/**
 * @file Inter_data.h
 * @brief Les octets compressés (deflate) de la police Inter (interface proportionnelle, licence OFL), lus par NkFontEmbedded.cpp seul.
 * @details Auto-généré par Tools/EmbedFont.py — NE PAS ÉDITER
 *          Source  : Inter_18pt-Regular.ttf
 *          Taille  : 342,680 octets (original), 165,756 (zlib)
 *          Compression : 51.6%
 *
 *          Intégration dans NkFontEmbedded.cpp :
 *            #include "Inter_data.h"
 *            { "Inter", sInterCompressedData, sInterCompressedSize,
 *              sInterOriginalSize, NkFontKind::NK_FontKind_Vector, 0.f, "License" },
 * @ingroup NKFont
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#ifndef NK_NKFONT_EMBEDDED_INTER_DATA_H
#define NK_NKFONT_EMBEDDED_INTER_DATA_H

// ============================================================
// DONNÉES COMPRESSÉES (zlib/deflate)
// ============================================================

static const nkft_uint32 sInterOriginalSize    = 342680u;
static const nkft_uint32 sInterCompressedSize  = 165756u;

// Tableau de bytes compressés (hex) :
static const nkft_uint8  sInterCompressedData[165756] = {
#include "NKFont/Embedded/Data/Inter_data_01.inl"
#include "NKFont/Embedded/Data/Inter_data_02.inl"
#include "NKFont/Embedded/Data/Inter_data_03.inl"
#include "NKFont/Embedded/Data/Inter_data_04.inl"
#include "NKFont/Embedded/Data/Inter_data_05.inl"
#include "NKFont/Embedded/Data/Inter_data_06.inl"
#include "NKFont/Embedded/Data/Inter_data_07.inl"
#include "NKFont/Embedded/Data/Inter_data_08.inl"
};

#endif // NK_NKFONT_EMBEDDED_INTER_DATA_H
