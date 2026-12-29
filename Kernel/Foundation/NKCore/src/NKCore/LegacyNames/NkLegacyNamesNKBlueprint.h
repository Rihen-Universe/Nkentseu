// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKBlueprint.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKBlueprint, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKBLUEPRINT_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKBLUEPRINT_H__

#define NkEcrivain NkWriter

#if defined(__clang__)
#pragma clang deprecated(NkEcrivain, "ancien nom : NkWriter")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKBLUEPRINT_H__
