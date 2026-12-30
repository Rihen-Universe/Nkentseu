/**
 * @file NkPixolBuffer.h
 * @brief Le canevas pixol : les images de stockage en espace écran (profondeur, normale, matériau, couleur,
 *        masque) écrites par les noyaux de brosse.
 * @details NKRenderer v5.0  (Tools/PixolSculpt/)
 *
 *          Le "canvas pixol" : un jeu de storage images en espace-ecran (NK_UNORDERED_
 *          ACCESS) : profondeur, normale, materiau, couleur, masque. C'est l'equivalent
 *          d'un G-buffer, mais ECRIT par l'utilisateur (les kernels de brosse) plutot
 *          que genere chaque frame par la rasterisation. Un pixol = un pixel qui porte
 *          Z + normale + materiau (cf. ZBrush).
 *
 *          ⚠️ SQUELETTE : la creation/destruction des textures est a implementer.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKPIXOLBUFFER_H__
#define __NKENTSEU_NKRENDERER_NKPIXOLBUFFER_H__
#include "NKRHI/Core/NkTypes.h"
#include "NKRenderer/Tools/PixolSculpt/NkSculptTypes.h"

namespace nkentseu {

	class NkIDevice;		// NKRHI
	class NkICommandBuffer; // NKRHI

	namespace renderer {

		class NkRenderGraph; // Core/NkRenderGraph.h

		/// @brief Les textures de la sculpture par pixol : normales, matière, couleur et masque.
		class NkPixolBuffer {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkPixolBuffer() noexcept = default;
				/// @brief Libère les textures.
				~NkPixolBuffer() noexcept;

				/// @brief Crée les textures.
				/// @param device Le périphérique.
				/// @param width Largeur.
				/// @param height Hauteur.
				/// @param cfg La configuration.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, uint32 width, uint32 height, const NkPixolSculptConfig &cfg) noexcept;
				/// @brief Libère les textures.
				void Shutdown() noexcept;
				/// @brief Change la taille des textures.
				/// @param width Largeur.
				/// @param height Hauteur.
				/// @return Faux en cas d'échec.
				bool Resize(uint32 width, uint32 height) noexcept;

				/// @brief Remet le canvas a zero (depth = +inf, mask = 0, etc.).
				void Clear(NkICommandBuffer *cmd) noexcept;

				/// @brief Dit si le tampon est prêt.
				/// @return Vrai après une initialisation réussie.
				[[nodiscard]] bool IsValid() const noexcept {
					return mReady;
				}

				/// @brief La largeur.
				/// @return En pixels.
				[[nodiscard]] uint32 Width() const noexcept {
					return mWidth;
				}

				/// @brief La hauteur.
				/// @return En pixels.
				[[nodiscard]] uint32 Height() const noexcept {
					return mHeight;
				}

				/// @brief Handles RHI (storage images, NK_UNORDERED_ACCESS).
				[[nodiscard]] NkTextureHandle Depth() const noexcept {
					return mDepth;
				}

				/// @brief La texture des normales.
				/// @return Sa poignée.
				[[nodiscard]] NkTextureHandle Normal() const noexcept {
					return mNormal;
				}

				/// @brief La texture des matières.
				/// @return Sa poignée.
				[[nodiscard]] NkTextureHandle Material() const noexcept {
					return mMaterial;
				}

				/// @brief La texture de couleur.
				/// @return Sa poignée.
				[[nodiscard]] NkTextureHandle Color() const noexcept {
					return mColor;
				}

				/// @brief La texture du masque.
				/// @return Sa poignée.
				[[nodiscard]] NkTextureHandle Mask() const noexcept {
					return mMask;
				}

				/// @brief Importe toutes les cibles dans le render graph (etat initial
				/// NK_UNORDERED_ACCESS). Les NkGraphResId sont conserves en interne
				/// et exposes via les accesseurs Res*().
				void ImportToGraph(NkRenderGraph *graph) noexcept;

				/// @brief NkGraphResId == uint32 (cf. NkRenderGraph.h). On garde uint32
				/// ici pour ne pas tirer l'include du graph dans ce header.
				[[nodiscard]] uint32 ResDepth() const noexcept {
					return mResDepth;
				}

				/// @brief La résolution de la texture des normales.
				/// @return En pixels.
				[[nodiscard]] uint32 ResNormal() const noexcept {
					return mResNormal;
				}

				/// @brief La résolution de la texture de couleur.
				/// @return En pixels.
				[[nodiscard]] uint32 ResColor() const noexcept {
					return mResColor;
				}

				/// @brief La résolution de la texture du masque.
				/// @return En pixels.
				[[nodiscard]] uint32 ResMask() const noexcept {
					return mResMask;
				}

			private:
				bool CreateTargets() noexcept;
				void DestroyTargets() noexcept;

				NkIDevice *mDevice = nullptr;
				NkPixolSculptConfig mCfg;
				uint32 mWidth = 0, mHeight = 0;
				bool mReady = false;

				NkTextureHandle mDepth, mNormal, mMaterial, mColor, mMask;
				uint32 mResDepth = 0, mResNormal = 0, mResColor = 0, mResMask = 0;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKPIXOLBUFFER_H__
