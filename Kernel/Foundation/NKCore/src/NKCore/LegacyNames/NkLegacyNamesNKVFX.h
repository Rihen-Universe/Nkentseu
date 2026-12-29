// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKVFX.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKVFX, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKVFX_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKVFX_H__

#define NK_VFX_BRAISES_3D_MAX NK_VFX_EMBERS_3D_MAX
#define NK_VFX_LUMIERES_3D_MAX NK_VFX_LIGHTS_3D_MAX
#define NkVfxAvancerEffet NkVfxAdvanceEffect
#define NkVfxBilanLumieres3D NkVfxLightStats3D
#define NkVfxCreerStockageEffet NkVfxCreateEffectStore
#define NkVfxEffetInfo NkVfxEffectInfo
#define NkVfxInstancesEffet NkVfxEffectInstances
#define NkVfxLirePosition NkVfxReadPosition
#define NkVfxLumiere3D NkVfxLight3D
#define NkVfxLumieresDesBraises NkVfxLightsFromEmbers
#define NkVfxPlan NkVfxPlane
#define NkVfxStockageEffet NkVfxEffectStore

#if defined(__clang__)
#pragma clang deprecated(NK_VFX_BRAISES_3D_MAX, "ancien nom : NK_VFX_EMBERS_3D_MAX")
#pragma clang deprecated(NK_VFX_LUMIERES_3D_MAX, "ancien nom : NK_VFX_LIGHTS_3D_MAX")
#pragma clang deprecated(NkVfxAvancerEffet, "ancien nom : NkVfxAdvanceEffect")
#pragma clang deprecated(NkVfxBilanLumieres3D, "ancien nom : NkVfxLightStats3D")
#pragma clang deprecated(NkVfxCreerStockageEffet, "ancien nom : NkVfxCreateEffectStore")
#pragma clang deprecated(NkVfxEffetInfo, "ancien nom : NkVfxEffectInfo")
#pragma clang deprecated(NkVfxInstancesEffet, "ancien nom : NkVfxEffectInstances")
#pragma clang deprecated(NkVfxLirePosition, "ancien nom : NkVfxReadPosition")
#pragma clang deprecated(NkVfxLumiere3D, "ancien nom : NkVfxLight3D")
#pragma clang deprecated(NkVfxLumieresDesBraises, "ancien nom : NkVfxLightsFromEmbers")
#pragma clang deprecated(NkVfxPlan, "ancien nom : NkVfxPlane")
#pragma clang deprecated(NkVfxStockageEffet, "ancien nom : NkVfxEffectStore")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKVFX_H__
