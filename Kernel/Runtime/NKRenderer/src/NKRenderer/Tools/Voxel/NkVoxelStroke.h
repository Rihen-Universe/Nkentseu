/**
 * @file NkVoxelStroke.h
 * @brief Le tracé 3D : les tampons accumulés le long du geste et la boîte des voxels touchés depuis le dernier
 *        envoi au GPU.
 * @details NKRenderer v5.0  (Tools/Voxel/)
 *
 *          Accumule les "dabs" 3D le long d'un trace et maintient la DIRTY BOX :
 *          l'union des boites de voxels touchees depuis le dernier dispatch. C'est CETTE
 *          boite, bornee par le rayon de la brosse, qui sera dispatchee en compute (3D)
 *          d'ou le cout proportionnel au volume edite, pas a la grille entiere.
 *
 *          ⚠️ SQUELETTE : interpolation/espacement des dabs et calcul de la dirty box
 *             a implementer.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKVOXELSTROKE_H__
#define __NKENTSEU_NKRENDERER_NKVOXELSTROKE_H__
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"
#include "NKRenderer/Tools/Voxel/NkVoxelBrush.h"
#include "NKRenderer/Tools/Voxel/NkVoxelTypes.h"

namespace nkentseu {
	namespace renderer {

		using namespace math;

		/// @brief Un tracé de sculpture par voxels : les échantillons deviennent des touches à envoyer au calcul.
		class NkVoxelStroke {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkVoxelStroke() noexcept = default;
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				~NkVoxelStroke() noexcept = default;

				/// @brief Commence un tracé.
				/// @param brush La brosse du tracé.
				void Begin(const NkVoxelBrush &brush) noexcept;
				/// @brief Ajoute un echantillon en coordonnees voxel ; interpole et genere
				/// les dabs espaces de brush.dabSpacing * radius.
				void AddSample(const NkVec3f &centerVox, float32 pressure) noexcept;
				/// @brief Termine le tracé courant.
				void End() noexcept;

				/// @brief Dit si un tracé est en cours.
				/// @return Vrai entre Begin et End.
				[[nodiscard]] bool IsActive() const noexcept {
					return mActive;
				}

				/// @brief Les touches en attente d'envoi.
				/// @return La liste, consommée par le système à chaque image.
				[[nodiscard]] const NkVector<NkVoxelDab> &PendingDabs() const noexcept {
					return mPending;
				}

				/// @brief La boîte de voxels touchée.
				/// @return La boîte à recalculer.
				[[nodiscard]] NkVoxelBox DirtyBox() const noexcept {
					return mDirty;
				}

				/// @brief La brosse du tracé.
				/// @return La brosse donnée à Begin.
				[[nodiscard]] const NkVoxelBrush &Brush() const noexcept {
					return mBrush;
				}

				/// @brief Vide les touches en attente, après leur envoi.
				void ClearPending() noexcept; // appele apres dispatch
				/// @brief Remet le tracé à zéro.
				void Reset() noexcept;

			private:
				// Etend la dirty box pour englober un dab (aligne sur la grille de
				// tuiles kNkVoxelTileSize), clampe aux dimensions de la grille.
				void ExpandDirty(const NkVoxelDab &dab) noexcept;

				NkVoxelBrush mBrush;
				NkVector<NkVoxelDab> mPending;
				NkVoxelBox mDirty;
				NkVec3f mLastSample = {0, 0, 0};
				bool mActive = false;
				bool mHasLast = false;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKVOXELSTROKE_H__
