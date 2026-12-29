// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKThreading.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKThreading, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKTHREADING_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKTHREADING_H__

#define NkCrochetAttenteEtat NkWaitHookState
#define NkLireCrochetAttente NkGetWaitHook
#define NkPoserCrochetAttente NkSetWaitHook

#if defined(__clang__)
#pragma clang deprecated(NkCrochetAttenteEtat, "ancien nom : NkWaitHookState")
#pragma clang deprecated(NkLireCrochetAttente, "ancien nom : NkGetWaitHook")
#pragma clang deprecated(NkPoserCrochetAttente, "ancien nom : NkSetWaitHook")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKTHREADING_H__
