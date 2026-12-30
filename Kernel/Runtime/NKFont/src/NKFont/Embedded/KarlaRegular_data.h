/**
 * @file KarlaRegular_data.h
 * @brief Les octets compressés (deflate) de la police KarlaRegular et ses tailles, lus par NkFontEmbedded.cpp seul.
 * @details Sortis de NkFontEmbedded.cpp au découpage de 2026-12-30 (refonte, § 11.11) ; les octets sont répartis
 *          dans Data/KarlaRegular_data_NN.inl, inclus dans l'initialiseur du tableau. Inclus par NkFontEmbedded.cpp DANS
 *          l'espace de noms nkentseu, à la place où ces lignes se trouvaient.
 * @ingroup NKFont
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#ifndef NK_NKFONT_EMBEDDED_KARLAREGULAR_DATA_H
#define NK_NKFONT_EMBEDDED_KARLAREGULAR_DATA_H

    /// @brief Taille en octets de la police KarlaRegular une fois décompressée (le fichier de police d'origine).
    static const nkft_uint32 sKarlaRegularOriginalSize    = 16848u;
    /// @brief Taille en octets des données compressées de la police KarlaRegular (longueur du tableau ci-dessous).
    static const nkft_uint32 sKarlaRegularCompressedSize  = 10012u;

    // Tableau de bytes compressés (hex) :
    /// @brief Police KarlaRegular compressée (zlib/deflate), embarquée dans l'exécutable ; à décompresser avant lecture.
    static const nkft_uint8  sKarlaRegularCompressedData[10012] = {
#include "NKFont/Embedded/Data/KarlaRegular_data_01.inl"
    };

#endif // NK_NKFONT_EMBEDDED_KARLAREGULAR_DATA_H
