/**
 * @file NkISwapchain.h
 * @brief Interface facultative d'une chaîne d'échange par fenêtre (éditeurs, vues secondaires).
 * @details Interface multi-fenêtre optionnelle pour les backends RHI.
 *
 *          Usage normal (mono-fenêtre) : ne pas utiliser, le device gère son swapchain
 *          interne via BeginFrame() / SubmitAndPresent() / EndFrame() / OnResize().
 *
 *          Usage multi-fenêtre (éditeur, secondary viewports) :
 *            swapchain->Initialize(ctx, desc)
 *            while (running) {
 *                swapchain->AcquireNextImage(...)
 *                ... render ...
 *                swapchain->Present(...)
 *            }
 *            swapchain->Shutdown()
 * @ingroup RHIModule
 * @note Cet en-tête redéfinit NkSwapchainDesc, déjà définie dans NkDescs.h qu'il inclut : il ne compile pas
 *       tel quel, et NkRHI.h ne l'inclut pas.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKISWAPCHAIN_H__
#define __NKENTSEU_NKRHI_NKISWAPCHAIN_H__
#include "NkDescs.h"
#include "NkTypes.h"

namespace nkentseu {
	// Forward declarations : évite les dépendances circulaires avec NKCanvas
	class NkIGraphicsContext;

	/**
	 * @struct NkSwapchainDesc
	 * @brief Description d'une chaîne d'échange (version de cet en-tête : 2 images, RGBA8 sRGB par défaut).
	 */
	struct NkSwapchainDesc {
			uint32 width = 0; ///< largeur, en pixels
			uint32 height = 0; ///< hauteur, en pixels
			bool vsync = true; ///< vrai : présentation synchronisée avec l'écran
			uint32 imageCount = 2; ///< nombre d'images de la chaîne
			NkGPUFormat colorFormat = NkGPUFormat::NK_GPUFormat_RGBA8_SRGB; ///< format de la couleur
			NkGPUFormat depthFormat = NkGPUFormat::NK_GPUFormat_D32_Float; ///< format de la profondeur
			bool hdr = false; ///< vrai : sortie à grande plage dynamique
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun
	};

	/**
	 * @class NkISwapchain
	 * @brief Chaîne d'échange d'une fenêtre : acquérir une image, rendre, présenter.
	 * @ingroup RHIModule
	 */
	class NkISwapchain {
		public:
			/// @brief Destructeur virtuel : une chaîne se détruit par son interface.
			virtual ~NkISwapchain() = default;

			/**
			 * @fn Initialize
			 * @brief Crée la chaîne pour un contexte graphique.
			 * @param ctx  Contexte graphique de la fenêtre.
			 * @param desc Description de la chaîne.
			 * @return Vrai si la chaîne est prête.
			 */
			virtual bool Initialize(NkIGraphicsContext *ctx, const NkSwapchainDesc &desc) = 0;
			/**
			 * @fn Shutdown
			 * @brief Libère la chaîne.
			 */
			virtual void Shutdown() = 0;
			/**
			 * @fn IsValid
			 * @brief Dit si la chaîne est utilisable.
			 * @return Vrai entre un Initialize réussi et Shutdown.
			 */
			virtual bool IsValid() const = 0;

			/**
			 * @fn AcquireNextImage
			 * @brief Acquiert l'image suivante à rendre.
			 * @param signalSemaphore Sémaphore signalé quand l'image est disponible.
			 * @param fence           Barrière signalée en même temps (nulle : aucune).
			 * @param timeoutNs       Délai maximal en nanosecondes.
			 * @return Vrai si une image est acquise.
			 */
			virtual bool AcquireNextImage(NkSemaphoreHandle signalSemaphore,
										  NkFenceHandle fence = NkFenceHandle::Null(),
										  uint64 timeoutNs = UINT64_MAX) = 0;

			/**
			 * @fn Present
			 * @brief Présente l'image courante après des sémaphores.
			 * @param waitSemaphores Sémaphores attendus, ou nullptr.
			 * @param waitCount      Nombre de sémaphores.
			 * @return Vrai si la présentation a réussi.
			 */
			virtual bool Present(const NkSemaphoreHandle *waitSemaphores, uint32 waitCount) = 0;

			/**
			 * @fn Present
			 * @brief Présente l'image courante sans attendre de sémaphore.
			 * @return Vrai si la présentation a réussi.
			 */
			bool Present() {
				return Present(nullptr, 0);
			}

			/**
			 * @fn Resize
			 * @brief Recrée les images à une nouvelle taille.
			 * @param width  Largeur en pixels.
			 * @param height Hauteur en pixels.
			 */
			virtual void Resize(uint32 width, uint32 height) = 0;

			/**
			 * @fn GetCurrentFramebuffer
			 * @brief Donne le framebuffer de l'image courante.
			 * @return Sa poignée.
			 */
			virtual NkFramebufferHandle GetCurrentFramebuffer() const = 0;
			/**
			 * @fn GetCurrentRenderPass
			 * @brief Donne la passe de rendu des images de la chaîne.
			 * @return Sa poignée.
			 */
			virtual NkRenderPassHandle GetCurrentRenderPass() const = 0;
			/**
			 * @fn GetColorFormat
			 * @brief Donne le format couleur.
			 * @return Le format.
			 */
			virtual NkGPUFormat GetColorFormat() const = 0;
			/**
			 * @fn GetDepthFormat
			 * @brief Donne le format de profondeur.
			 * @return Le format.
			 */
			virtual NkGPUFormat GetDepthFormat() const = 0;
			/**
			 * @fn GetWidth
			 * @brief Donne la largeur des images.
			 * @return Largeur en pixels.
			 */
			virtual uint32 GetWidth() const = 0;
			/**
			 * @fn GetHeight
			 * @brief Donne la hauteur des images.
			 * @return Hauteur en pixels.
			 */
			virtual uint32 GetHeight() const = 0;
			/**
			 * @fn GetCurrentImageIndex
			 * @brief Donne l'indice de l'image acquise.
			 * @return Un indice entre 0 et GetImageCount() - 1.
			 */
			virtual uint32 GetCurrentImageIndex() const = 0;
			/**
			 * @fn GetImageCount
			 * @brief Donne le nombre d'images de la chaîne.
			 * @return Le nombre d'images.
			 */
			virtual uint32 GetImageCount() const = 0;

			/**
			 * @fn SupportsHDR
			 * @brief Dit si la chaîne peut présenter en HDR.
			 * @return Faux par défaut.
			 */
			virtual bool SupportsHDR() const {
				return false;
			}

			/**
			 * @fn SupportsTearing
			 * @brief Dit si la chaîne accepte la présentation sans synchronisation (déchirement permis).
			 * @return Faux par défaut.
			 */
			virtual bool SupportsTearing() const {
				return false;
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKISWAPCHAIN_H__
