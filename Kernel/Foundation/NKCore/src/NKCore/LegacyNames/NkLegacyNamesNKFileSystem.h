// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKFileSystem.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKFileSystem, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKFILESYSTEM_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKFILESYSTEM_H__

#define NkDossierSpecialUtf8 NkSpecialFolderUtf8
#define NkFeEgal NkFeEqual
#define NkFeNonAtomique NkFeNonAtomic
#define NkFsPointOuPoints NkFsIsDotOrDotDot
#define NkFsVersUtf8 NkFsToUtf8
#define NkTcaContient NkTcaContains
#define NkTcaDossier NkTcaFolder
#define NkTcaRacine NkTcaRoot
#define NkTcaTemoin NkTcaWitness
#define NkTceMemesOctets NkTceSameBytes
#define NkTceRacine NkTceRoot

#if defined(__clang__)
#pragma clang deprecated(NkDossierSpecialUtf8, "ancien nom : NkSpecialFolderUtf8")
#pragma clang deprecated(NkFeEgal, "ancien nom : NkFeEqual")
#pragma clang deprecated(NkFeNonAtomique, "ancien nom : NkFeNonAtomic")
#pragma clang deprecated(NkFsPointOuPoints, "ancien nom : NkFsIsDotOrDotDot")
#pragma clang deprecated(NkFsVersUtf8, "ancien nom : NkFsToUtf8")
#pragma clang deprecated(NkTcaContient, "ancien nom : NkTcaContains")
#pragma clang deprecated(NkTcaDossier, "ancien nom : NkTcaFolder")
#pragma clang deprecated(NkTcaRacine, "ancien nom : NkTcaRoot")
#pragma clang deprecated(NkTcaTemoin, "ancien nom : NkTcaWitness")
#pragma clang deprecated(NkTceMemesOctets, "ancien nom : NkTceSameBytes")
#pragma clang deprecated(NkTceRacine, "ancien nom : NkTceRoot")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKFILESYSTEM_H__
