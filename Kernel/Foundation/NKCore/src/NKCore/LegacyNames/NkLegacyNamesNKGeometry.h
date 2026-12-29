// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKGeometry.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKGeometry, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKGEOMETRY_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKGEOMETRY_H__

#define NkGeoCommande NkGeoCommand
#define NkGeoEcrireNkchar NkGeoWriteNkchar
#define NkGeoEvaluer NkGeoEvaluate
#define NkGeoIndiceParametre NkGeoParameterIndex
#define NkGeoLireDefinitions NkGeoReadDefinitions
#define NkGeoLireNkchar NkGeoReadNkchar
#define NkGeoParametre NkGeoParameter
#define NkGeoPersonnage NkGeoCharacter
#define NkGeoPilote NkGeoDriver
#define NkGeoValeur NkGeoValue
#define NkGeoValeurDe NkGeoValueOf

#if defined(__clang__)
#pragma clang deprecated(NkGeoCommande, "ancien nom : NkGeoCommand")
#pragma clang deprecated(NkGeoEcrireNkchar, "ancien nom : NkGeoWriteNkchar")
#pragma clang deprecated(NkGeoEvaluer, "ancien nom : NkGeoEvaluate")
#pragma clang deprecated(NkGeoIndiceParametre, "ancien nom : NkGeoParameterIndex")
#pragma clang deprecated(NkGeoLireDefinitions, "ancien nom : NkGeoReadDefinitions")
#pragma clang deprecated(NkGeoLireNkchar, "ancien nom : NkGeoReadNkchar")
#pragma clang deprecated(NkGeoParametre, "ancien nom : NkGeoParameter")
#pragma clang deprecated(NkGeoPersonnage, "ancien nom : NkGeoCharacter")
#pragma clang deprecated(NkGeoPilote, "ancien nom : NkGeoDriver")
#pragma clang deprecated(NkGeoValeur, "ancien nom : NkGeoValue")
#pragma clang deprecated(NkGeoValeurDe, "ancien nom : NkGeoValueOf")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKGEOMETRY_H__
