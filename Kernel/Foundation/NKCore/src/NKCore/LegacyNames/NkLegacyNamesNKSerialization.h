// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKSerialization.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKSerialization, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKSERIALIZATION_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKSERIALIZATION_H__

#define NkEcrireActifTexture NkWriteTextureAsset
#define NkGMigrate_0_2_vers_0_3 NkGMigrate_0_2_To_0_3
#define NkTexCuisson NkTexBakeSettings
#define NkTexFormatEstCompresse NkTexFormatIsCompressed
#define NkTexFormatEstSrgb NkTexFormatIsSrgb
#define NkTexFormatNom NkTexFormatName
#define NkTexFormatOctetsParPixel NkTexFormatBytesPerPixel
#define NkTexNiveauSource NkTexSourceLevel
#define NkTexNiveauVue NkTexLevelView
#define NkTexVue NkTexView

#if defined(__clang__)
#pragma clang deprecated(NkEcrireActifTexture, "ancien nom : NkWriteTextureAsset")
#pragma clang deprecated(NkGMigrate_0_2_vers_0_3, "ancien nom : NkGMigrate_0_2_To_0_3")
#pragma clang deprecated(NkTexCuisson, "ancien nom : NkTexBakeSettings")
#pragma clang deprecated(NkTexFormatEstCompresse, "ancien nom : NkTexFormatIsCompressed")
#pragma clang deprecated(NkTexFormatEstSrgb, "ancien nom : NkTexFormatIsSrgb")
#pragma clang deprecated(NkTexFormatNom, "ancien nom : NkTexFormatName")
#pragma clang deprecated(NkTexFormatOctetsParPixel, "ancien nom : NkTexFormatBytesPerPixel")
#pragma clang deprecated(NkTexNiveauSource, "ancien nom : NkTexSourceLevel")
#pragma clang deprecated(NkTexNiveauVue, "ancien nom : NkTexLevelView")
#pragma clang deprecated(NkTexVue, "ancien nom : NkTexView")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKSERIALIZATION_H__
