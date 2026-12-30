/**
 * @file NkLegacyNamesNKGuiInteractTest.h
 * @brief Les anciens noms publics du module NKGuiInteractTest, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKGUIINTERACTTEST_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKGUIINTERACTTEST_H__

#define NkDefinirVariable NkDefineVariable
#define NkcbmCompterDansLePuits NkcbmCountInWell
#define NkcbmMesurerBande NkcbmMeasureBand

#if defined(__clang__)
#pragma clang deprecated(NkDefinirVariable, "ancien nom, remplacé par NkDefineVariable")
#pragma clang deprecated(NkcbmCompterDansLePuits, "ancien nom, remplacé par NkcbmCountInWell")
#pragma clang deprecated(NkcbmMesurerBande, "ancien nom, remplacé par NkcbmMeasureBand")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKGUIINTERACTTEST_H__
