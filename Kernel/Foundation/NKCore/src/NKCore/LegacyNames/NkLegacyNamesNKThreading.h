/**
 * @file NkLegacyNamesNKThreading.h
 * @brief Les anciens noms publics du module NKThreading, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKTHREADING_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKTHREADING_H__

#define NkCrochetAttente NkWaitHook
#define NkCrochetAttenteEtat NkWaitHookState
#define NkLireCrochetAttente NkGetWaitHook
#define NkPoserCrochetAttente NkSetWaitHook

#if defined(__clang__)
#pragma clang deprecated(NkCrochetAttente, "ancien nom : NkWaitHook")
#pragma clang deprecated(NkCrochetAttenteEtat, "ancien nom : NkWaitHookState")
#pragma clang deprecated(NkLireCrochetAttente, "ancien nom : NkGetWaitHook")
#pragma clang deprecated(NkPoserCrochetAttente, "ancien nom : NkSetWaitHook")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKTHREADING_H__
