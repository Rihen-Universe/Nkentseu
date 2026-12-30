/**
 * @file NkLegacyNamesNKTime.h
 * @brief Les anciens noms publics du module NKTime, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKTIME_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKTIME_H__

#define NK_FIXED_OFFSET NK_Kind_Fixed_Offset
#define NK_UTC NK_Kind_UTC
#define NkPeriodeMinimale MinimumTimerPeriod

#if defined(__clang__)
#pragma clang deprecated(NK_FIXED_OFFSET, "ancien nom, remplacé par NK_Kind_Fixed_Offset")
#pragma clang deprecated(NK_UTC, "ancien nom, remplacé par NK_Kind_UTC")
#pragma clang deprecated(NkPeriodeMinimale, "ancien nom, remplacé par MinimumTimerPeriod")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKTIME_H__
