/**
 * @file NKXR.h
 * @brief L'en-tête unique du runtime VR, AR et XR de Nkentseu : session, poses, espaces, swapchains, couches, actions,
 *        backends.
 * @details #include "NKXR/NKXR.h"
 *          nkentseu::xr::NkXrSessionDesc desc;
 *          desc.window = &window;                       // simulateur desktop
 *          auto *session = nkentseu::xr::NkXrSession::Create(desc);
 *          ... PollEvent → Begin → WaitFrame/BeginFrame/LocateViews/EndFrame ...
 *          nkentseu::xr::NkXrSession::Destroy(session);
 * @defgroup NKXR NKXR : réalité virtuelle et augmentée
 *             Le runtime XR de Nkentseu, sans bibliothèque standard : un simulateur de casque sur ordinateur, OpenXR pour les
 *           vrais casques, et l'AR par marqueurs.
 * @ingroup NKXR
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKXR_NKXR_H__
#define __NKENTSEU_NKXR_NKXR_H__
#include "NKXR/NkXrTypes.h"
#include "NKXR/NkXrPose.h"
#include "NKXR/NkXrSpace.h"
#include "NKXR/NkXrSwapchain.h"
#include "NKXR/NkXrLayer.h"
#include "NKXR/NkXrInput.h"
#include "NKXR/NkIXrBackend.h"
#include "NKXR/NkXrSession.h"

#endif // __NKENTSEU_NKXR_NKXR_H__
