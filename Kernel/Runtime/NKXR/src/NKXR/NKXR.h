// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NKXR.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'en-tête unique du runtime VR, AR et XR de Nkentseu : session, poses, espaces, swapchains, couches, actions,
 * backends.
 * @defgroup NKXR NKXR : réalité virtuelle et augmentée
 *   Le runtime XR de Nkentseu, sans bibliothèque standard : un simulateur de casque sur ordinateur, OpenXR pour les
 * vrais casques, et l'AR par marqueurs.
 * @ingroup NKXR
 */
#pragma once

#ifndef __NKENTSEU_NKXR_NKXR_H__
#define __NKENTSEU_NKXR_NKXR_H__
// =============================================================================
// NKXR.h — Include unique du runtime VR/AR/XR de Nkentseu (ZÉRO STL).
//
//   #include "NKXR/NKXR.h"
//   nkentseu::xr::NkXrSessionDesc desc;
//   desc.window = &window;                       // simulateur desktop
//   auto *session = nkentseu::xr::NkXrSession::Create(desc);
//   ... PollEvent → Begin → WaitFrame/BeginFrame/LocateViews/EndFrame ...
//   nkentseu::xr::NkXrSession::Destroy(session);
// =============================================================================
#include "NKXR/NkXrTypes.h"
#include "NKXR/NkXrPose.h"
#include "NKXR/NkXrSpace.h"
#include "NKXR/NkXrSwapchain.h"
#include "NKXR/NkXrLayer.h"
#include "NKXR/NkXrInput.h"
#include "NKXR/NkIXrBackend.h"
#include "NKXR/NkXrSession.h"

#endif // __NKENTSEU_NKXR_NKXR_H__
