/**
 * @file NkSculptStroke.h
 * @brief Le tracé de sculpture : les tampons accumulés le long du geste et le rectangle des tuiles touchées
 *        depuis le dernier envoi au GPU.
 * @details NKRenderer v5.0  (Tools/PixolSculpt/)
 *
 *          Accumule les "dabs" (tampons) le long d'un trace et maintient le DIRTY RECT :
 *          l'union des tuiles touchees depuis le dernier dispatch. C'est ce rectangle,
 *          borne par l'ecran, qui sera dispatche en compute : d'ou le cout constant en
 *          resolution (et non en nombre de polys). C'est l'idee centrale "ZBrush-like".
 *
 *          ⚠️ SQUELETTE : interpolation/espacement des dabs et calcul du dirty rect
 *             a implementer.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSCULPTSTROKE_H__
#define __NKENTSEU_NKRENDERER_NKSCULPTSTROKE_H__
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"
#include "NKRenderer/Tools/PixolSculpt/NkPixolBrush.h"
#include "NKRenderer/Tools/PixolSculpt/NkSculptTypes.h"

namespace nkentseu {
	namespace renderer {

		using namespace math;

		/// @brief Un tracé de sculpture : les échantillons du stylet deviennent des touches à envoyer au calcul.
		class NkSculptStroke {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkSculptStroke() noexcept = default;
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				~NkSculptStroke() noexcept = default;

				/// @brief Demarre un trace avec la brosse courante.
				void Begin(const NkPixolBrush &brush) noexcept;

				/// @brief Ajoute un echantillon (position souris/stylet). Interpole et
				/// genere les dabs espaces de brush.dabSpacing * radius.
				void AddSample(const NkVec2f &screenPos, float32 pressure) noexcept;

				/// @brief Termine le trace courant.
				void End() noexcept;

				/// @brief Dit si un tracé est en cours.
				/// @return Vrai entre le début et la fin du tracé.
				[[nodiscard]] bool IsActive() const noexcept {
					return mActive;
				}

				/// @brief Dabs en attente de dispatch (consommes par le systeme chaque frame).
				[[nodiscard]] const NkVector<NkPixolDab> &PendingDabs() const noexcept {
					return mPending;
				}

				/// @brief Rectangle de tuiles a dispatcher cette frame (working set borne).
				[[nodiscard]] NkSculptRect DirtyRect() const noexcept {
					return mDirty;
				}

				/// @brief La brosse du tracé.
				/// @return La brosse donnée au début.
				[[nodiscard]] const NkPixolBrush &Brush() const noexcept {
					return mBrush;
				}

				/// @brief Appele par le systeme APRES avoir dispatche les dabs en attente.
				void ClearPending() noexcept;

				/// @brief Remet le tracé à zéro.
				void Reset() noexcept;

			private:
				// Etend le dirty rect pour englober la zone touchee par un dab,
				// en l'alignant sur la grille de tuiles (kNkSculptTileSize).
				void ExpandDirty(const NkPixolDab &dab) noexcept;

				NkPixolBrush mBrush;
				NkVector<NkPixolDab> mPending;
				NkSculptRect mDirty;
				NkVec2f mLastSample = {0, 0};
				bool mActive = false;
				bool mHasLast = false;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSCULPTSTROKE_H__
