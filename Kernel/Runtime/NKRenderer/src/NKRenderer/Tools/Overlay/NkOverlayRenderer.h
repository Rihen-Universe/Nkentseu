/**
 * @file NkOverlayRenderer.h
 * @brief La couche dessinée par-dessus l'image (statistiques, aperçu de textures), sur NkRender2D et
 *        NkTextRenderer.
 * @details NKRenderer v4.0 (Tools/Overlay/)
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKOVERLAYRENDERER_H__
#define __NKENTSEU_NKRENDERER_NKOVERLAYRENDERER_H__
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

		/// @brief Le moteur des surimpressions : statistiques, textures et texte par-dessus l'image.
		class NkOverlayRenderer {
			public:
				/// @brief Initialise les surimpressions.
				/// @param d Périphérique.
				/// @param r2d Moteur 2D.
				/// @param txt Moteur de texte.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *d, NkRender2D *r2d, NkTextRenderer *txt);
				/// @brief Libère les ressources.
				void Shutdown();
				/// @brief Ouvre les surimpressions d'une image.
				/// @param cmd Liste de commandes.
				/// @param w Largeur.
				/// @param h Hauteur.
				void BeginOverlay(NkICommandBuffer *cmd, uint32 w, uint32 h);
				/// @brief Termine les surimpressions.
				void EndOverlay();
				/// @brief Enregistre les tracés en attente.
				/// @param cmd Liste de commandes.
				void FlushPending(NkICommandBuffer *cmd);

				/// @brief Notification de resize : Overlay ne possede pas de RT propre,
				/// on cache juste la taille pour les futurs BeginOverlay() sans args.
				void OnResize(uint32 w, uint32 h) {
					mW = w;
					mH = h;
				}

				/// @brief Affiche les statistiques de rendu.
				/// @param s Les compteurs.
				/// @param pos Position.
				void DrawStats(const NkRendererStats &s, NkVec2f pos = {10, 10});
				/// @brief Affiche une texture.
				/// @param t Texture.
				/// @param dst Rectangle de destination.
				void ShowTexture(NkTexHandle t, NkRectF dst);
				/// @brief Écrit un texte formaté.
				/// @param pos Position.
				/// @param fmt Format, puis ses arguments.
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
