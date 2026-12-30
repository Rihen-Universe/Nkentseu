/**
 * @file NkITransformable.h
 * @brief L'interface de tout objet qui a une transformation dans le monde, et la transformation locale NkTransform.
 * @details NKRenderer v5.0  (Core/)
 *
 *          Interface UE-style pour tout objet qui possede une transform monde
 *          (position, rotation, scale, parent). Implementee par NkSceneNode et tous
 *          ses derives (NkStaticMesh, NkSkeletalMesh, NkLight, NkCamera...).
 *
 *          Dual avec NkIDrawable : un objet peut etre transformable sans etre drawable
 *          (ex : pivot vide), drawable sans etre transformable (ex : skybox, debug HUD),
 *          ou les deux (la majorite : meshes, lights, particles).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKITRANSFORMABLE_H__
#define __NKENTSEU_NKRENDERER_NKITRANSFORMABLE_H__
#include "NkRendererTypes.h"
#include "NKMath/NkMat.h"
#include "NKMath/NkVec.h"
#include "NKMath/NkQuat.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Transform locale stockee comme TRS (translation + quaternion + scale).
		/// Plus efficace en memoire que mat4 (32 bytes vs 64), evite les derives
		/// numeriques de skew/non-uniform scale, et facilite les animations.
		struct NkTransform {
				NkVec3f translation = {0, 0, 0}; ///< Translation locale.
				NkQuatf rotation = {0, 0, 0, 1}; ///< identite
				NkVec3f scale = {1, 1, 1}; ///< Échelle locale.

				/// @brief Construit la matrice de transformation 4x4 column-major.
				NkMat4f ToMatrix() const noexcept {
					NkMat4f S = NkMat4f::Scale(scale);
					NkMat4f R = rotation.ToMat4();
					NkMat4f T = NkMat4f::Translate(translation);
					return T * R * S;
				}

				/// @brief La transformation neutre.
				/// @return Une transformation à l'origine, sans rotation, d'échelle un.
				static NkTransform Identity() noexcept {
					return {};
				}
		};

		// =====================================================================
		// NkITransformable
		// =====================================================================
		/// @brief Interface d'un objet placé dans une hiérarchie : transformation locale, matrice monde et parent.
		class NkITransformable {
			public:
				/// @brief Destructeur virtuel.
				virtual ~NkITransformable() = default;

				// ── Local transform ─────────────────────────────────────────────
				/// @brief La transformation locale.
				/// @return La translation, la rotation et l'échelle par rapport au parent.
				virtual const NkTransform &GetLocalTransform() const noexcept = 0;
				/// @brief Remplace la transformation locale.
				/// @param t La nouvelle transformation.
				virtual void SetLocalTransform(const NkTransform &t) noexcept = 0;

				/// @brief Helpers : modifient la transform locale composante par composante
				virtual void SetLocalPosition(NkVec3f pos) noexcept = 0;
				/// @brief Remplace la rotation locale.
				/// @param rot La nouvelle rotation.
				virtual void SetLocalRotation(NkQuatf rot) noexcept = 0;
				/// @brief Remplace l'échelle locale.
				/// @param s La nouvelle échelle.
				virtual void SetLocalScale(NkVec3f s) noexcept = 0;
				/// @brief La position locale.
				/// @return La translation par rapport au parent.
				virtual NkVec3f GetLocalPosition() const noexcept = 0;
				/// @brief La rotation locale.
				/// @return La rotation par rapport au parent.
				virtual NkQuatf GetLocalRotation() const noexcept = 0;
				/// @brief L'échelle locale.
				/// @return L'échelle par rapport au parent.
				virtual NkVec3f GetLocalScale() const noexcept = 0;

				// ── World transform (cache, recalcule si dirty) ────────────────
				/// @brief Inclut la composition avec le parent si attache.
				virtual const NkMat4f &GetWorldMatrix() const noexcept = 0;
				/// @brief La position dans le monde.
				/// @return La position tirée de la matrice monde.
				virtual NkVec3f GetWorldPosition() const noexcept = 0;

				// ── Hierarchie ─────────────────────────────────────────────────
				/// @brief Le parent dans la hiérarchie.
				/// @return Le parent, ou nul à la racine.
				virtual NkITransformable *GetParent() const noexcept = 0;
				/// @brief Attache l'objet à un parent.
				/// @param parent Le nouveau parent, nul pour détacher.
				virtual void SetParent(NkITransformable *parent) noexcept = 0;

				/// @brief Marque la transform world comme stale (a recalculer au prochain
				/// GetWorldMatrix). Appele par les setters et propage aux enfants.
				virtual void MarkTransformDirty() noexcept = 0;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKITRANSFORMABLE_H__
