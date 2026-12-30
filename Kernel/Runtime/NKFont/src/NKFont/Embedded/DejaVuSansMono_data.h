/**
 * @file DejaVuSansMono_data.h
 * @brief Les octets compressés (deflate) de la police DejaVuSansMono (monospace à large couverture Unicode, licence Bitstream Vera), lus par NkFontEmbedded.cpp seul.
 * @details Auto-généré par Tools/EmbedFont.py : NE PAS ÉDITER
 *          Source  : DejaVuSansMono.ttf
 *          Taille  : 335,068 octets (original), 197,962 (zlib)
 *          Compression : 40.9%
 *
 *          Intégration dans NkFontEmbedded.cpp :
 *            #include "DejaVuSansMono_data.h"
 *            { "DejaVuSansMono", sDejaVuSansMonoCompressedData, sDejaVuSansMonoCompressedSize,
 *              sDejaVuSansMonoOriginalSize, NkFontKind::NK_FontKind_Vector, 0.f, "License" },
 * @ingroup NKFont
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#ifndef NK_NKFONT_EMBEDDED_DEJAVUSANSMONO_DATA_H
#define NK_NKFONT_EMBEDDED_DEJAVUSANSMONO_DATA_H

// ============================================================
// DONNÉES COMPRESSÉES (zlib/deflate)
// ============================================================

/// @brief Taille en octets de la police DejaVuSansMono une fois décompressée (le fichier de police d'origine).
static const nkft_uint32 sDejaVuSansMonoOriginalSize    = 335068u;
/// @brief Taille en octets des données compressées de la police DejaVuSansMono (longueur du tableau ci-dessous).
static const nkft_uint32 sDejaVuSansMonoCompressedSize  = 197962u;

// Tableau de bytes compressés (hex) :
/// @brief Police DejaVuSansMono compressée (zlib/deflate), embarquée dans l'exécutable ; à décompresser avant lecture.
static const nkft_uint8  sDejaVuSansMonoCompressedData[197962] = {
#include "NKFont/Embedded/Data/DejaVuSansMono_data_01.inl"
#include "NKFont/Embedded/Data/DejaVuSansMono_data_02.inl"
#include "NKFont/Embedded/Data/DejaVuSansMono_data_03.inl"
#include "NKFont/Embedded/Data/DejaVuSansMono_data_04.inl"
#include "NKFont/Embedded/Data/DejaVuSansMono_data_05.inl"
#include "NKFont/Embedded/Data/DejaVuSansMono_data_06.inl"
#include "NKFont/Embedded/Data/DejaVuSansMono_data_07.inl"
#include "NKFont/Embedded/Data/DejaVuSansMono_data_08.inl"
#include "NKFont/Embedded/Data/DejaVuSansMono_data_09.inl"
};

// Version Base85 (20% plus compact, optionnel) :
// static const char* sDejaVuSansMonoBase85 = "c-ri}33yb+@;BUl_L*}sTP7=HW|AQZkU&BpY$8NNWEYVOVUaZ=JIE%R3d#<$2og4"
// ... (3867 lignes total)

#endif // NK_NKFONT_EMBEDDED_DEJAVUSANSMONO_DATA_H
