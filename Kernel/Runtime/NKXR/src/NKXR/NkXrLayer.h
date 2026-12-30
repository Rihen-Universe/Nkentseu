/**
 * @file NkXrLayer.h
 * @brief Les couches de composition qu'une application soumet à EndFrame : projection stéréo et quads.
 * @details Les couches de composition XR : ce que l'application SOUMET à EndFrame.
 *            Une couche de projection (une vue par œil) pour la scène, des couches
 *            quad (un rectangle posé dans le monde) pour les UI.
 *
 *          Caractéristiques :
 *            - La couche de projection reprend pose + FOV utilisés AU RENDU : le
 *              compositeur d'un vrai casque s'en sert pour la reprojection (timewarp)
 *              quand la tête a bougé entre le rendu et l'affichage. Les transmettre
 *              dès l'étage 0 : même si le simulateur ne reprojette pas, garantit que
 *              l'application les a sous la main le jour où ça compte.
 *            - Pointeurs non possédants : les couches décrivent, la session consomme
 *              pendant EndFrame, rien ne survit à l'appel.
 * @ingroup NKXR
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_XR_NKXRLAYER_H__
#define __NKENTSEU_XR_NKXRLAYER_H__

#include "NKXR/NkXrTypes.h"
#include "NKXR/NkXrPose.h"
#include "NKXR/NkXrSwapchain.h"

namespace nkentseu {
	namespace xr {

		// ── Une vue de la couche de projection (un œil) ──────────────────────
		/**
		 * @struct NkXrProjectionLayerView
		 * @brief Une vue de la couche de projection (un œil) : pose et champ utilisés au rendu, swapchain et image
		 * rendue.
		 * @ingroup NKXR
		 */
		struct NkXrProjectionLayerView {
				NkXrPose pose{}; ///< Pose de l'œil utilisée au rendu.
				NkXrFov fov{};	 ///< FOV utilisé au rendu.
				NkXrSwapchain *swapchain = nullptr; ///< Swapchain rendue ; non possédée.
				uint32 imageIndex = 0; ///< Indice de l'image dans la swapchain.
		};

		// ── Couche de projection : la scène stéréo ───────────────────────────
		/**
		 * @struct NkXrLayerProjection
		 * @brief La couche de projection : la scène stéréo, une vue par œil, dans un espace de référence.
		 * @ingroup NKXR
		 */
		struct NkXrLayerProjection {
				/// @brief Espace dans lequel les poses des vues sont exprimées.
				NkXrSpaceType space = NkXrSpaceType::NK_XrSpaceType_Stage;
				NkXrProjectionLayerView views[NK_XR_EYE_COUNT]{}; ///< Une vue par œil.
		};

		// ── Couche quad : un rectangle dans le monde ─────────────────────────
		/**
		 * @struct NkXrLayerQuad
		 * @brief Une couche quad : un rectangle posé dans le monde (taille en mètres), pour une interface.
		 * @ingroup NKXR
		 */
		struct NkXrLayerQuad {
				NkXrSpaceType space = NkXrSpaceType::NK_XrSpaceType_Local; ///< Espace dans lequel le quad est posé.
				NkXrPose pose{}; ///< Centre du quad dans l'espace.
				NkVec2f sizeMeters{1.f, 1.f}; ///< Largeur et hauteur, en mètres.
				NkXrSwapchain *swapchain = nullptr; ///< Swapchain affichée ; non possédée.
				uint32 imageIndex = 0; ///< Indice de l'image dans la swapchain.
		};

		// ── Ce qu'EndFrame reçoit ────────────────────────────────────────────
		/**
		 * @struct NkXrFrameEndInfo
		 * @brief Ce que reçoit EndFrame : l'instant d'affichage de la frame, la couche de projection et les quads.
		 *   Pointeurs non possédants, lus pendant l'appel seulement.
		 * @ingroup NKXR
		 */
		struct NkXrFrameEndInfo {
				/// @brief Reprendre le predictedDisplayTime du WaitFrame de CETTE frame :
				/// c'est lui qui date les poses soumises.
				NkXrTime displayTime = 0;
				const NkXrLayerProjection *projection = nullptr; ///< La scène stéréo ; nul : aucune.
				const NkXrLayerQuad *quads = nullptr; ///< Tableau de `quadCount` quads.
				uint32 quadCount = 0; ///< Nombre de quads.
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKXRLAYER_H__
