// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKOVERLAYRENDERER_H__
#define __NKENTSEU_NKRENDERER_NKOVERLAYRENDERER_H__
/**
 * @file NkOverlayRenderer.h
 * @brief La couche dessinée par-dessus l'image (statistiques, aperçu de textures), sur NkRender2D et
 *        NkTextRenderer.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// NkOverlayRenderer.h — NKRenderer v4.0 (Tools/Overlay/)
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
// Suppress Win32 GDI macro that maps DrawText → DrawTextW/A
#ifdef DrawText
#undef DrawText
#endif

namespace nkentseu {
	namespace renderer {
		class NkRender2D;
		class NkTextRenderer;

		class NkOverlayRenderer {
			public:
				bool Init(NkIDevice *d, NkRender2D *r2d, NkTextRenderer *txt);
				void Shutdown();
				void BeginOverlay(NkICommandBuffer *cmd, uint32 w, uint32 h);
				void EndOverlay();
				void FlushPending(NkICommandBuffer *cmd);

				// Notification de resize : Overlay ne possede pas de RT propre,
				// on cache juste la taille pour les futurs BeginOverlay() sans args.
				void OnResize(uint32 w, uint32 h) {
					mW = w;
					mH = h;
				}

				void DrawStats(const NkRendererStats &s, NkVec2f pos = {10, 10});
				void ShowTexture(NkTexHandle t, NkRectF dst);
				void DrawText(NkVec2f pos, const char *fmt, ...);

			private:
				NkIDevice *mDevice = nullptr;
				NkRender2D *mR2D = nullptr;
				NkTextRenderer *mTxt = nullptr;
				NkFontHandle mFont;
				uint32 mW = 0, mH = 0;
				bool mActive = false;
		};
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKOVERLAYRENDERER_H__
