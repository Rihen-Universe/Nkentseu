/**
 * @file NkLegacyNamesNKStream.h
 * @brief Les anciens noms publics du module NKStream, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKSTREAM_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKSTREAM_H__

#define NK_APPEND_MODE NK_OpenMode_Append
#define NK_BINARY_MODE NK_OpenMode_Binary
#define NK_OUTPUT NK_StreamType_Output
#define NK_READ_MODE NK_OpenMode_Read
#define NK_SYSTEM_DEFAULT NK_Encoding_System_Default
#define NK_TEXT_MODE NK_OpenMode_Text
#define NK_UTF16_BE NK_Encoding_UTF16_BE
#define NK_UTF16_LE NK_Encoding_UTF16_LE
#define NK_WRITE_MODE NK_OpenMode_Write

#if defined(__clang__)
#pragma clang deprecated(NK_APPEND_MODE, "ancien nom, remplacé par NK_OpenMode_Append")
#pragma clang deprecated(NK_BINARY_MODE, "ancien nom, remplacé par NK_OpenMode_Binary")
#pragma clang deprecated(NK_OUTPUT, "ancien nom, remplacé par NK_StreamType_Output")
#pragma clang deprecated(NK_READ_MODE, "ancien nom, remplacé par NK_OpenMode_Read")
#pragma clang deprecated(NK_SYSTEM_DEFAULT, "ancien nom, remplacé par NK_Encoding_System_Default")
#pragma clang deprecated(NK_TEXT_MODE, "ancien nom, remplacé par NK_OpenMode_Text")
#pragma clang deprecated(NK_UTF16_BE, "ancien nom, remplacé par NK_Encoding_UTF16_BE")
#pragma clang deprecated(NK_UTF16_LE, "ancien nom, remplacé par NK_Encoding_UTF16_LE")
#pragma clang deprecated(NK_WRITE_MODE, "ancien nom, remplacé par NK_OpenMode_Write")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKSTREAM_H__
