// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKRHI_H__
#define __NKENTSEU_NKRHI_NKRHI_H__
/**
 * @file NkRHI.h
 * @brief En-tête unique du module NKRHI : il inclut tout le cœur public du RHI.
 * @ingroup RHIModule
 */

/**
 * @defgroup RHIModule Module NKRHI
 * @brief Couche d'abstraction du matériel graphique : une seule interface (NkIDevice, NkICommandBuffer) pour
 *        OpenGL, Vulkan, DirectX 11 et 12, Metal et un dorsal logiciel.
 * @note Exemple compilé : Docs/exemples/Runtime/NKRHI/premier_rendu_logiciel.cpp
 */

#include "NKRHI/Core/NkContextDesc.h"
#include "NKRHI/Core/NkContextInfo.h"
#include "NKRHI/Core/NkDescs.h"
#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkDeviceInitInfo.h"
#include "NKRHI/Core/NkGpuPolicy.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRHI/Core/NkIDevice.h"
// #include "NKRHI/Core/NkISwapchain.h"   (25/12/2026 : rangé dans NKRHI/hors_service/, voir son LISEZMOI.md)
#include "NKRHI/Core/NkTypes.h"

#include "NKRHI/Commands/NkCommandPool.h"
#include "NKRHI/Commands/NkICommandBuffer.h"

#include "NKSL/NKSL.h"

#endif // __NKENTSEU_NKRHI_NKRHI_H__
