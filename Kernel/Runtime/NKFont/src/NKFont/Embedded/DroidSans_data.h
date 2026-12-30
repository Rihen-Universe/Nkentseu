/**
 * @file DroidSans_data.h
 * @brief Les octets compressés (deflate) de la police DroidSans et ses tailles, lus par NkFontEmbedded.cpp seul.
 * @details Sortis de NkFontEmbedded.cpp au découpage de 2026-12-30 (refonte, § 11.11) ; les octets sont répartis
 *          dans Data/DroidSans_data_NN.inl, inclus dans l'initialiseur du tableau. Inclus par NkFontEmbedded.cpp DANS
 *          l'espace de noms nkentseu, à la place où ces lignes se trouvaient.
 * @ingroup NKFont
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#ifndef NK_NKFONT_EMBEDDED_DROIDSANS_DATA_H
#define NK_NKFONT_EMBEDDED_DROIDSANS_DATA_H

    /// @brief Taille en octets de la police DroidSans une fois décompressée (le fichier de police d'origine).
    static const nkft_uint32 sDroidSansOriginalSize    = 190044u;
    /// @brief Taille en octets des données compressées de la police DroidSans (longueur du tableau ci-dessous).
    static const nkft_uint32 sDroidSansCompressedSize  = 101781u;

    // Tableau de bytes compressés (hex) :
    /// @brief Police DroidSans compressée (zlib/deflate), embarquée dans l'exécutable ; à décompresser avant lecture.
    static const nkft_uint8  sDroidSansCompressedData[101781] = {
#include "NKFont/Embedded/Data/DroidSans_data_01.inl"
#include "NKFont/Embedded/Data/DroidSans_data_02.inl"
#include "NKFont/Embedded/Data/DroidSans_data_03.inl"
#include "NKFont/Embedded/Data/DroidSans_data_04.inl"
#include "NKFont/Embedded/Data/DroidSans_data_05.inl"
    };

#endif // NK_NKFONT_EMBEDDED_DROIDSANS_DATA_H
