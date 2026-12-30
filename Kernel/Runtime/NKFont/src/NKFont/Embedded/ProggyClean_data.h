/**
 * @file ProggyClean_data.h
 * @brief Les octets compressés (deflate) de la police ProggyClean et ses tailles, lus par NkFontEmbedded.cpp seul.
 * @details Sortis de NkFontEmbedded.cpp au découpage de 2026-12-30 (refonte, § 11.11) ; les octets sont répartis
 *          dans Data/ProggyClean_data_NN.inl, inclus dans l'initialiseur du tableau. Inclus par NkFontEmbedded.cpp DANS
 *          l'espace de noms nkentseu, à la place où ces lignes se trouvaient.
 * @ingroup NKFont
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#ifndef NK_NKFONT_EMBEDDED_PROGGYCLEAN_DATA_H
#define NK_NKFONT_EMBEDDED_PROGGYCLEAN_DATA_H

    static const nkft_uint32 sProggyCleanOriginalSize    = 41208u;
    static const nkft_uint32 sProggyCleanCompressedSize  = 5936u;

    // Tableau de bytes compressés (hex) :
    static const nkft_uint8  sProggyCleanCompressedData[5936] = {
#include "NKFont/Embedded/Data/ProggyClean_data_01.inl"
    };

#endif // NK_NKFONT_EMBEDDED_PROGGYCLEAN_DATA_H
