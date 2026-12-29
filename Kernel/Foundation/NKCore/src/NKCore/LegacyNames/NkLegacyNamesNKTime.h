// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKTime.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKTime, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKTIME_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKTIME_H__

#define NkPeriodeMinimale MinimumTimerPeriod

#if defined(__clang__)
#pragma clang deprecated(NkPeriodeMinimale, "ancien nom : MinimumTimerPeriod")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKTIME_H__
