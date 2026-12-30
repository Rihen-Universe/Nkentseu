/**
 * @file RobotoRegular_data.h
 * @brief Les octets compressés (deflate) de la police RobotoRegular et ses tailles, lus par NkFontEmbedded.cpp seul.
 * @details Sortis de NkFontEmbedded.cpp au découpage de 2026-12-30 (refonte, § 11.11) ; les octets sont répartis
 *          dans Data/RobotoRegular_data_NN.inl, inclus dans l'initialiseur du tableau. Inclus par NkFontEmbedded.cpp DANS
 *          l'espace de noms nkentseu, à la place où ces lignes se trouvaient.
 * @ingroup NKFont
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#ifndef NK_NKFONT_EMBEDDED_ROBOTOREGULAR_DATA_H
#define NK_NKFONT_EMBEDDED_ROBOTOREGULAR_DATA_H

    /// @brief Taille en octets de la police RobotoRegular une fois décompressée (le fichier de police d'origine).
    static const nkft_uint32 sRobotoRegularOriginalSize    = 129584u;
    /// @brief Taille en octets des données compressées de la police RobotoRegular (longueur du tableau ci-dessous).
    static const nkft_uint32 sRobotoRegularCompressedSize  = 68790u;

    // Tableau de bytes compressés (hex) :
    /// @brief Police RobotoRegular compressée (zlib/deflate), embarquée dans l'exécutable ; à décompresser avant lecture.
    static const nkft_uint8  sRobotoRegularCompressedData[68790] = {
#include "NKFont/Embedded/Data/RobotoRegular_data_01.inl"
#include "NKFont/Embedded/Data/RobotoRegular_data_02.inl"
#include "NKFont/Embedded/Data/RobotoRegular_data_03.inl"
#include "NKFont/Embedded/Data/RobotoRegular_data_04.inl"
    };

#endif // NK_NKFONT_EMBEDDED_ROBOTOREGULAR_DATA_H
