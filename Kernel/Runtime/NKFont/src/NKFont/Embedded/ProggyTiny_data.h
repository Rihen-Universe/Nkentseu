/**
 * @file ProggyTiny_data.h
 * @brief Les octets compressés (deflate) de la police ProggyTiny et ses tailles, lus par NkFontEmbedded.cpp seul.
 * @details Sortis de NkFontEmbedded.cpp au découpage de 2026-12-30 (refonte, § 11.11) ; les octets sont répartis
 *          dans Data/ProggyTiny_data_NN.inl, inclus dans l'initialiseur du tableau. Inclus par NkFontEmbedded.cpp DANS
 *          l'espace de noms nkentseu, à la place où ces lignes se trouvaient.
 * @ingroup NKFont
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#ifndef NK_NKFONT_EMBEDDED_PROGGYTINY_DATA_H
#define NK_NKFONT_EMBEDDED_PROGGYTINY_DATA_H

    static const nkft_uint32 sProggyTinyOriginalSize    = 35656u;
    static const nkft_uint32 sProggyTinyCompressedSize  = 5427u;

    // Tableau de bytes compressés (hex) :
    static const nkft_uint8  sProggyTinyCompressedData[5427] = {
#include "NKFont/Embedded/Data/ProggyTiny_data_01.inl"
    };

#endif // NK_NKFONT_EMBEDDED_PROGGYTINY_DATA_H
