/**
 * @file NkLegacyNamesNKGeometry.h
 * @brief Les anciens noms publics du module NKGeometry, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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
#pragma clang deprecated(NkGeoCommande, "ancien nom, remplacé par NkGeoCommand")
#pragma clang deprecated(NkGeoEcrireNkchar, "ancien nom, remplacé par NkGeoWriteNkchar")
#pragma clang deprecated(NkGeoEvaluer, "ancien nom, remplacé par NkGeoEvaluate")
#pragma clang deprecated(NkGeoIndiceParametre, "ancien nom, remplacé par NkGeoParameterIndex")
#pragma clang deprecated(NkGeoLireDefinitions, "ancien nom, remplacé par NkGeoReadDefinitions")
#pragma clang deprecated(NkGeoLireNkchar, "ancien nom, remplacé par NkGeoReadNkchar")
#pragma clang deprecated(NkGeoParametre, "ancien nom, remplacé par NkGeoParameter")
#pragma clang deprecated(NkGeoPersonnage, "ancien nom, remplacé par NkGeoCharacter")
#pragma clang deprecated(NkGeoPilote, "ancien nom, remplacé par NkGeoDriver")
#pragma clang deprecated(NkGeoValeur, "ancien nom, remplacé par NkGeoValue")
#pragma clang deprecated(NkGeoValeurDe, "ancien nom, remplacé par NkGeoValueOf")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKGEOMETRY_H__
