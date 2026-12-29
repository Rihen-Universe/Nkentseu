// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_CORE_NKRENDERER2D_H__
#define __NKENTSEU_NKCANVAS_CORE_NKRENDERER2D_H__
/**
 * @file NKRenderer2D.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Inclut d'un coup le rendu 2D de NKCanvas : types, interface, fabrique, textures, polices, sprites et textes.
 * @ingroup CanvasModule
 */
// =============================================================================
// NKRenderer2D.h — Single include for the entire NKRenderer 2D system
//
// Usage in nkmain.cpp:
//   #include "NKRenderer2D.h"
//   using namespace nkentseu::renderer;
//
//   // In nkmain():
//   NkIGraphicsContext* gfx = NkContextFactory::Create(window, desc);
//   auto r2d = NkRenderer2DFactory::CreateUnique(gfx);
//
//   // Load resources:
//   NkTexture bg; bg.LoadFromFile(*r2d, "assets/bg.png");
//   NkFont    font; font.LoadFromFile(*r2d, "assets/Roboto-Regular.ttf");
//   NkSprite  sprite(bg);
//   NkText    label(font, "Hello, NkEngine!", 32);
//   label.SetFillColor(NkColor2D::Yellow);
//   label.SetPosition({50, 50});
//
//   // In the render loop:
//   r2d->Clear(NkColor2D::Black);
//   r2d->Begin();
//     r2d->Draw(sprite);
//     r2d->Draw(label);
//     r2d->DrawFilledRect({100,100,200,50}, NkColor2D::Red);
//     r2d->DrawFilledCircle({400,300}, 80, NkColor2D::Blue);
//   r2d->End();
// =============================================================================

// Core types
#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h"
#include "NKCanvas/Renderer/Core/NkIRenderer2D.h"
#include "NKCanvas/Renderer/Core/NkRenderer2DFactory.h"

// Resources
// NOTE : l'ancien renderer::NkImage a été retiré au profit du module externe
// NKImage (nkentseu::NkImage), tiré via NkTexture.h. Voir refactoring 2026-05-28.
#include "NKImage/NKImage.h"
#include "NKCanvas/Renderer/Resources/NkTexture.h"
#include "NKCanvas/Renderer/Resources/NkFont.h"
#include "NKCanvas/Renderer/Resources/NkSprite.h" // also contains NkText

#endif // __NKENTSEU_NKCANVAS_CORE_NKRENDERER2D_H__
