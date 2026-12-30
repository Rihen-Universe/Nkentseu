/**
 * @file CousineRegular_data.h
 * @brief Les octets compressés (deflate) de la police CousineRegular et ses tailles, lus par NkFontEmbedded.cpp seul.
 * @details Sortis de NkFontEmbedded.cpp au découpage de 2026-12-30 (refonte, § 11.11) ; les octets sont répartis
 *          dans Data/CousineRegular_data_NN.inl, inclus dans l'initialiseur du tableau. Inclus par NkFontEmbedded.cpp DANS
 *          l'espace de noms nkentseu, à la place où ces lignes se trouvaient.
 * @ingroup NKFont
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#ifndef NK_NKFONT_EMBEDDED_COUSINEREGULAR_DATA_H
#define NK_NKFONT_EMBEDDED_COUSINEREGULAR_DATA_H

    /// @brief Taille en octets de la police CousineRegular une fois décompressée (le fichier de police d'origine).
    static const nkft_uint32 sCousineRegularOriginalSize    = 43912u;
    /// @brief Taille en octets des données compressées de la police CousineRegular (longueur du tableau ci-dessous).
    static const nkft_uint32 sCousineRegularCompressedSize  = 30339u;

    // Tableau de bytes compressés (hex) :
    /// @brief Police CousineRegular compressée (zlib/deflate), embarquée dans l'exécutable ; à décompresser avant lecture.
    static const nkft_uint8  sCousineRegularCompressedData[30339] = {
#include "NKFont/Embedded/Data/CousineRegular_data_01.inl"
#include "NKFont/Embedded/Data/CousineRegular_data_02.inl"
    };

#endif // NK_NKFONT_EMBEDDED_COUSINEREGULAR_DATA_H
