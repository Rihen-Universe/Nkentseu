// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKUICANVASBACKEND_H__
#define __NKENTSEU_NKCANVAS_NKUICANVASBACKEND_H__
/**
 * @file NkUICanvasBackend.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief DÉPRÉCIÉ : le pont qui dessinait NKUI par NKCanvas ; utiliser NkGuiCanvasBackend.h.
 * @ingroup CanvasModule
 */
// =============================================================================
// NkUICanvasBackend.h — Backend NKUI -> NkRenderer2D (NKCanvas)
// -----------------------------------------------------------------------------
// ⚠️ DÉPRÉCIÉ (Rihen, 2026-08-11) : NKUI est remplacé par NKGui. Pour toute
// NOUVELLE interface sur NKCanvas, utiliser NkGuiCanvasBackend.h (header-only,
// à côté de ce fichier). Ce pont reste compilable (NK_CANVAS_WITH_NKUI=1)
// uniquement pour le code existant. Cf. Kernel/Runtime/NKUI/ROADMAP.md.
// -----------------------------------------------------------------------------
// Rend les draw-lists immediate-mode de NKUI (NkUIContext) via le renderer 2D
// de NKCanvas (NkIRenderer2D). Equivalent de NkUINKRHIBackend mais sans la
// plomberie GPU bas-niveau : NkRenderer2D absorbe pipeline/buffers/clip/textures.
//
// Optionnel : compile uniquement si NK_CANVAS_WITH_NKUI=1 (cf. NKCanvas.jenga,
// flag env NK_CANVAS_NKUI). Les utilisateurs de NKCanvas restent libres de ne
// pas lier NKUI.
//
// Usage (immediate-mode, par frame) :
//   NkUICanvasBackend ui;
//   ui.Init(&renderer);                 // une fois
//   ui.UploadTextureGray8(fontTexId, atlas, w, h);   // atlas police NKUI
//   ...
//   target->Begin();
//   ui.Submit(uiContext, fbW, fbH);     // entre Begin()/End()
//   target->End();
// Le header n'inclut PAS NKUI (forward-declare NkUIContext) : toujours utilisable
// par les consommateurs. Seul le .cpp depend de NKUI (compile si NK_CANVAS_WITH_NKUI=1).
// =============================================================================

#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h" // NkVertex2D
#include "NKCanvas/Renderer/Resources/NkTexture.h"	  // NkTexture
#include "NKContainers/Associative/NkHashMap.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace nkui {
		struct NkUIContext;
	} // namespace nkui

	namespace renderer {

		class NkIRenderer2D;

		// Bridge immediate-mode NKUI -> NKCanvas. Possede les textures uploadees
		// (atlas police / images), indexees par le texId NKUI.
		/**
		 * @class NkUICanvasBackend
		 * @brief DÉPRÉCIÉ (NKUI est remplacé par NKGui ; utiliser NkGuiCanvasBackend). Le pont qui rend les listes de
		 *        dessin de NKUI (NkUIContext) par le moteur 2D de NKCanvas, et possède les textures téléversées (atlas
		 *        de police, images) rangées par l'identifiant de texture de NKUI. Les méthodes ne sont compilées
		 *        qu'avec NK_CANVAS_WITH_NKUI=1 ; sans cela, l'en-tête se lit mais rien n'est défini.
		 * @ingroup CanvasModule
		 */
		class NkUICanvasBackend {
			public:
				NkUICanvasBackend() = default;

				~NkUICanvasBackend() {
					Destroy();
				}

				NkUICanvasBackend(const NkUICanvasBackend &) = delete;
				NkUICanvasBackend &operator=(const NkUICanvasBackend &) = delete;

				// renderer : NkIRenderer2D actif (cf. NkRenderWindow / NkRenderer2D).
				/**
				 * @fn Init
				 * @brief Retient le moteur 2D qui dessinera.
				 * @param renderer Le moteur 2D actif ; il n'appartient pas au pont.
				 * @return Vrai si le moteur n'est pas nul.
				 */
				bool Init(NkIRenderer2D *renderer);
				/**
				 * @fn Destroy
				 * @brief Libère toutes les textures du pont, vide ses tampons et oublie le moteur. Appelé aussi par le
				 *        destructeur.
				 */
				void Destroy();

				// Rend toutes les couches du contexte NKUI. A appeler entre
				// Begin()/End() de la cible. fbW/fbH = taille framebuffer (clip).
				/**
				 * @fn Submit
				 * @brief Téléverse d'abord les atlas de police que NKUI marque comme modifiés, puis dessine toutes les
				 *        couches du contexte NKUI, commande par commande, avec leur découpe et leur texture. À appeler
				 *        entre Begin et End de la cible ; ne fait rien sans moteur.
				 * @param ctx Le contexte NKUI de la trame.
				 * @param fbW La largeur du tampon d'image, en pixels, qui borne la découpe.
				 * @param fbH La hauteur du tampon d'image, en pixels, qui borne la découpe.
				 */
				void Submit(const nkui::NkUIContext &ctx, uint32 fbW, uint32 fbH);

				// Upload / mise a jour d'une texture NKUI (texId != 0).
				// RGBA8 : data = w*h*4. Gray8 : data = w*h (etendu en RGBA blanc + alpha).
				/**
				 * @fn UploadTextureRGBA8
				 * @brief Crée ou met à jour la texture d'un identifiant NKUI à partir de pixels RGBA8 ; la texture est
				 *        recréée si sa taille change, et filtrée en linéaire.
				 * @param texId L'identifiant de texture de NKUI, non nul.
				 * @param data Les pixels, 4 octets par pixel, width x height.
				 * @param width La largeur, en pixels, positive.
				 * @param height La hauteur, en pixels, positive.
				 * @return Vrai si la texture est à jour ; faux sans moteur, pour des pixels nuls, une taille non
				 *         positive, l'identifiant 0, ou si la création ou la mise à jour échoue.
				 */
				bool UploadTextureRGBA8(uint32 texId, const uint8 *data, int32 width, int32 height);
				/**
				 * @fn UploadTextureGray8
				 * @brief Comme UploadTextureRGBA8, pour une image à un octet par pixel : chaque octet devient l'alpha
				 *        d'un pixel blanc.
				 * @param texId L'identifiant de texture de NKUI, non nul.
				 * @param data Les octets, un par pixel, width x height.
				 * @param width La largeur, en pixels, positive.
				 * @param height La hauteur, en pixels, positive.
				 * @return Vrai si la texture est à jour ; faux dans les mêmes cas que UploadTextureRGBA8.
				 */
				bool UploadTextureGray8(uint32 texId, const uint8 *data, int32 width, int32 height);
				/**
				 * @fn HasTexture
				 * @brief Dit si le pont possède déjà une texture pour cet identifiant.
				 * @param texId L'identifiant de texture de NKUI.
				 * @return Vrai si une texture existe ; toujours faux pour 0.
				 */
				bool HasTexture(uint32 texId) const noexcept;

			private:
				NkIRenderer2D *mRenderer = nullptr;
				NkHashMap<uint32, NkTexture *> mTextures; // texId -> texture (owned)
				NkVector<NkVertex2D> mScratch;			  // conversion par couche
				NkVector<uint8> mExpand;				  // gray -> rgba scratch

				NkTexture *AcquireTexture(uint32 texId, int32 width, int32 height);

				// Upload automatique des atlas de police "dirty" du contexte (sinon
				// NkUIFont::RenderChar retombe sur le bitmap fallback -> texte crenele).
				// Trampoline statique car UploadDirtyAtlases attend un void(*)(...).
				static NkUICanvasBackend *s_uploadSelf;
				static void UploadGray8Trampoline(uint32 texId, const uint8 *data, int32 w, int32 h);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKUICANVASBACKEND_H__
