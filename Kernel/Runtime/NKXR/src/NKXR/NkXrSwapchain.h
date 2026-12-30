// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
/**
 * @file NkXrSwapchain.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La swapchain XR d'un œil et sa discipline Acquire, rendre, Release.
 * @ingroup NKXR
 */
//
// NkXrSwapchain.h
// =============================================================================
// Description :
//   La swapchain XR : la file d'images d'UN œil, avec la discipline
//   Acquire → rendre → Release → soumettre en couche.
//
// Caractéristiques :
//   - À l'étage 0 (simulateur), les images GPU appartiennent à l'application
//     (cibles offscreen NKRenderer) : la swapchain ne porte que des handles
//     OPAQUES (uint64) posés par l'app. Ce n'est pas un trou dans le design,
//     c'est le design : à l'étage 2 c'est le runtime OpenXR qui FOURNIT les
//     images, et ce qui doit être en place côté application d'ici là, c'est
//     précisément la discipline d'acquisition — elle, est déjà réelle ici
//     (double Acquire refusé, Release exigé avant soumission).
//   - Zéro allocation : tableau d'images à taille fixe. Quatre suffisent, les
//     runtimes réels en donnent 2 ou 3.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_XR_NKXRSWAPCHAIN_H__
#define __NKENTSEU_XR_NKXRSWAPCHAIN_H__

#include "NKXR/NkXrTypes.h"

namespace nkentseu {
	namespace xr {

		/**
		 * @struct NkXrSwapchainDesc
		 * @brief La description d'une swapchain XR : taille en pixels, nombre d'images (1 à 4), œil et nom lisible.
		 * @ingroup NKXR
		 */
		struct NkXrSwapchainDesc {
				uint32 width = 0;
				uint32 height = 0;

				// 1 image = rendu direct dans une cible unique (le cas simulateur :
				// le compositeur lit la cible après le rendu, pas en parallèle).
				uint32 imageCount = 1;
				NkXrEye eye = NkXrEye::NK_XrEye_Left;
				const char *name = "";
		};

		/**
		 * @class NkXrSwapchain
		 * @brief La swapchain XR d'un œil : une file d'images à taille fixe et la discipline Acquire, rendre, Release.
		 *   Les images GPU sont des handles opaques posés par l'application (simulateur) ou fournis par le runtime
		 * (OpenXR).
		 * @note Le détail : Docs/reference/fr/NKXR/NkXrSwapchain.md
		 * @ingroup NKXR
		 */
		class NkXrSwapchain {
			public:
				/** @brief Le nombre maximal d'images d'une swapchain (4 ; les runtimes réels en donnent 2 ou 3). */
				static constexpr uint32 kMaxImages = 4u;

				/**
				 * @fn Init
				 * @brief Prépare la swapchain : copie la description, remet la file à la première image, efface les
				 * handles.
				 * @param desc La description ; largeur et hauteur non nulles, imageCount entre 1 et kMaxImages.
				 * @return false si la description est refusée (rien n'est modifié), true sinon.
				 */
				bool Init(const NkXrSwapchainDesc &desc) noexcept {
					if (desc.width == 0u || desc.height == 0u) {
						return false;
					}

					if (desc.imageCount == 0u || desc.imageCount > kMaxImages) {
						return false;
					}

					mDesc = desc;
					mNextImage = 0u;
					mAcquired = false;
					for (uint32 i = 0u; i < kMaxImages; ++i) {
						mNativeImages[i] = 0u;
					}

					return true;
				}

				/**
				 * @fn GetWidth
				 * @brief La largeur des images.
				 * @return La largeur en pixels.
				 */
				uint32 GetWidth() const noexcept {
					return mDesc.width;
				}

				/**
				 * @fn GetHeight
				 * @brief La hauteur des images.
				 * @return La hauteur en pixels.
				 */
				uint32 GetHeight() const noexcept {
					return mDesc.height;
				}

				/**
				 * @fn GetImageCount
				 * @brief Le nombre d'images de la file.
				 * @return Entre 1 et kMaxImages après un Init réussi.
				 */
				uint32 GetImageCount() const noexcept {
					return mDesc.imageCount;
				}

				/**
				 * @fn GetEye
				 * @brief L'œil que sert cette swapchain.
				 * @return NK_XrEye_Left ou NK_XrEye_Right.
				 */
				NkXrEye GetEye() const noexcept {
					return mDesc.eye;
				}

				// L'application enregistre SES images GPU (handle opaque —
				// NkTexHandle, id RHI, peu importe : la swapchain ne les
				// interprète pas, elle les restitue à la composition).
				/**
				 * @fn SetImageNative
				 * @brief Enregistre le handle GPU d'une image (NkTexHandle, identifiant RHI : la swapchain ne
				 * l'interprète pas).
				 * @param index L'indice de l'image ; ignoré s'il dépasse imageCount.
				 * @param native Le handle opaque de l'image.
				 */
				void SetImageNative(uint32 index, uint64 native) noexcept {
					if (index < mDesc.imageCount) {
						mNativeImages[index] = native;
					}
				}

				/**
				 * @fn GetImageNative
				 * @brief Le handle GPU enregistré pour une image.
				 * @param index L'indice de l'image.
				 * @return Le handle, ou 0 si l'indice dépasse imageCount ou si rien n'a été enregistré.
				 */
				uint64 GetImageNative(uint32 index) const noexcept {
					return (index < mDesc.imageCount) ? mNativeImages[index] : 0u;
				}

				// Refuse le double-Acquire : c'est l'erreur que les runtimes
				// réels sanctionnent, autant qu'elle soit impossible dès ici.
				/**
				 * @fn AcquireImage
				 * @brief Acquiert la prochaine image de la file ; un second Acquire sans Release est refusé.
				 * @param outIndex Reçoit l'indice de l'image acquise (inchangé en cas de refus).
				 * @return false si une image est déjà acquise, true sinon.
				 */
				bool AcquireImage(uint32 &outIndex) noexcept {
					if (mAcquired) {
						return false;
					}

					outIndex = mNextImage;
					mAcquired = true;
					return true;
				}

				/**
				 * @fn ReleaseImage
				 * @brief Relâche l'image acquise et avance la file d'une image.
				 * @return false si aucune image n'était acquise, true sinon.
				 */
				bool ReleaseImage() noexcept {
					if (!mAcquired) {
						return false;
					}

					mNextImage = (mNextImage + 1u) % mDesc.imageCount;
					mAcquired = false;
					return true;
				}

				/**
				 * @fn IsAcquired
				 * @brief Dit si une image est acquise et pas encore relâchée.
				 * @return true entre AcquireImage et ReleaseImage.
				 */
				bool IsAcquired() const noexcept {
					return mAcquired;
				}

				// Index de la DERNIÈRE image relâchée : celle qu'une couche
				// peut légitimement référencer à EndFrame.
				/**
				 * @fn GetLastReleasedIndex
				 * @brief L'indice de la DERNIÈRE image relâchée : celle qu'une couche peut référencer à EndFrame.
				 * @return L'indice de l'image précédant la prochaine à acquérir.
				 */
				uint32 GetLastReleasedIndex() const noexcept {
					return (mNextImage + mDesc.imageCount - 1u) % mDesc.imageCount;
				}

			private:
				NkXrSwapchainDesc mDesc{};
				uint64 mNativeImages[kMaxImages]{};
				uint32 mNextImage = 0u;
				bool mAcquired = false;
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKXRSWAPCHAIN_H__
