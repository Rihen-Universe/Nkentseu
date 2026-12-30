/**
 * @file NkCamera.h
 * @brief Les caméras du renderer : la base NkCamera (vue, projection, tampon commun), NkCamera3D et NkCamera2D.
 * @details NKRenderer v5.0  (Core/)
 *
 *          Hierarchie de cameras :
 *
 *               NkCamera   (base : view + proj + viewProj + UBO commun)
 *                 |
 *                 +- NkCamera3D  (perspective/ortho 3D, LookAt, frustum culling)
 *                 |
 *                 +- NkCamera2D  (ortho 2D, center/zoom/rotation)
 *
 *          La base permet d'ecrire des fonctions qui acceptent n'importe quelle camera
 *          (utile pour upload UBO generique, debug overlay, picking 2D dans une vue 3D).
 *          La specialisation forte garantit a compile-time qu'on n'utilise pas une cam
 *          2D ou ne s'attend a une 3D (et vice-versa) : pas de bugs runtime du genre
 *          "GetForward() sur une cam 2D".
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKCAMERA_H__
#define __NKENTSEU_NKRENDERER_NKCAMERA_H__
#include "NkRendererTypes.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace renderer {

		// (NkCameraUBO defini dans NkRendererTypes.h : version etendue avec
		//  invView/invProj, depthParams, frustumPlanes pour shader-side culling.)

		/**
		 * @brief classe de base
		 *
		 * Fournit l'API commune : matrices view/proj/viewProj, BuildUBO, dirty flag.
		 * Les sous-classes implementent Rebuild() pour reconstruire les matrices.
		 */
		class NkCamera {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkCamera() = default;
				/// @brief Détruit la caméra.
				virtual ~NkCamera() = default;

				/// @brief Matrices (lazy-rebuild si dirty)
				const NkMat4f &GetView() const noexcept {
					Rebuild();
					return mView;
				}

				/// @brief La matrice de projection.
				/// @return La matrice.
				const NkMat4f &GetProj() const noexcept {
					Rebuild();
					return mProj;
				}

				/// @brief La matrice vue-projection.
				/// @return La matrice.
				const NkMat4f &GetViewProj() const noexcept {
					Rebuild();
					return mViewProj;
				}

				/// @brief UBO standard (rempli en fonction du type concret).
				virtual NkCameraUBO BuildUBO(float32 time = 0.f, float32 dt = 0.f) const noexcept = 0;

				/// @brief Marque les matrices comme obsoletes (les setters des sous-classes l'appellent).
				void Invalidate() noexcept {
					mDirty = true;
				}

			protected:
				// Reconstruit mView, mProj, mViewProj (et derives : frustum 3D, ortho 2D).
				virtual void RebuildImpl() const noexcept = 0;

				void Rebuild() const noexcept {
					if (!mDirty)
						return;
					RebuildImpl();
					mDirty = false;
				}

				mutable NkMat4f mView = NkMat4f::Identity();
				mutable NkMat4f mProj = NkMat4f::Identity();
				mutable NkMat4f mViewProj = NkMat4f::Identity();
				mutable bool mDirty = true;
		};

		// =====================================================================
		// NkCamera3D
		// =====================================================================
		/// @brief Une caméra 3D, perspective ou orthographique.
		class NkCamera3D : public NkCamera {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkCamera3D() = default;
				/// @brief Construit la caméra.
				/// @param data Description.
				explicit NkCamera3D(const NkCamera3DData &data);

				/// @brief Setters
				void SetPosition(NkVec3f pos) noexcept;
				/// @brief Fixe le point visé.
				/// @param target Point.
				void SetTarget(NkVec3f target) noexcept;
				/// @brief Fixe la direction du haut.
				/// @param up Direction.
				void SetUp(NkVec3f up) noexcept;
				/// @brief Fixe le champ de vision.
				/// @param fovDeg Champ vertical en degrés.
				void SetFOV(float32 fovDeg) noexcept;
				/// @brief Fixe le rapport largeur sur hauteur.
				/// @param aspect Rapport.
				void SetAspect(float32 aspect) noexcept;
				/// @brief Fixe le rapport depuis la taille de la vue.
				/// @param w Largeur.
				/// @param h Hauteur.
				void SetAspect(uint32 w, uint32 h) noexcept;
				/// @brief Fixe les plans proche et lointain.
				/// @param near_ Plan proche.
				/// @param far_ Plan lointain.
				void SetNearFar(float32 near_, float32 far_) noexcept;
				/// @brief Choisit la projection orthographique.
				/// @param ortho Vrai pour l'orthographique.
				/// @param size Demi-hauteur de la vue.
				void SetOrtho(bool ortho, float32 size = 10.f) noexcept;
				/// @brief Frustum décentré XR (radians signés, left/down négatifs)
				/// remplace fovY+aspect ; SetFOV/SetAspect le désarment.
				void SetFovAsym(float32 left, float32 right, float32 up, float32 down) noexcept;
				/// @brief Revient à un champ symétrique.
				void ClearFovAsym() noexcept;

				/// @brief Getters
				NkVec3f GetPosition() const noexcept {
					return mData.position;
				}

				/// @brief Le point visé.
				/// @return La valeur.
				NkVec3f GetTarget() const noexcept {
					return mData.target;
				}

				/// @brief La direction du regard.
				/// @return La valeur.
				NkVec3f GetForward() const noexcept;
				/// @brief La direction à droite.
				/// @return La valeur.
				NkVec3f GetRight() const noexcept;

				/// @brief La direction du haut.
				/// @return La valeur.
				NkVec3f GetUp() const noexcept {
					return mData.up;
				}

				/// @brief Le champ de vision en degrés.
				/// @return La valeur.
				float32 GetFOV() const noexcept {
					return mData.fovY;
				}

				/// @brief Le plan proche.
				/// @return La valeur.
				float32 GetNear() const noexcept {
					return mData.nearPlane;
				}

				/// @brief Le plan lointain.
				/// @return La valeur.
				float32 GetFar() const noexcept {
					return mData.farPlane;
				}

				/// @brief Le rapport largeur sur hauteur.
				/// @return La valeur.
				float32 GetAspect() const noexcept {
					return mData.aspect;
				}

				/// @brief Si la projection est orthographique.
				/// @return La valeur.
				bool IsOrtho() const noexcept {
					return mData.ortho;
				}

				/// @brief Frustum culling (calcule a chaque appel les 6 plans normalises a partir du viewProj)
				bool IsAABBVisible(const NkAABB &aabb) const noexcept;
				/// @brief Dit si une sphère est dans le champ.
				/// @param center Centre.
				/// @param radius Rayon.
				/// @return Faux si elle est entièrement dehors.
				bool IsSphereVisible(NkVec3f center, float32 radius) const noexcept;

				/// @brief UBO override
				NkCameraUBO BuildUBO(float32 time = 0.f, float32 dt = 0.f) const noexcept override;

				/// @brief Raw data
				const NkCamera3DData &GetData() const noexcept {
					return mData;
				}

				/// @brief Remplace toute la description.
				/// @param d La description.
				void SetData(const NkCamera3DData &d) noexcept {
					mData = d;
					mDirty = true;
				}

			private:
				NkCamera3DData mData;
				mutable float32 mFrustumPlanes[6][4] = {};

				void RebuildImpl() const noexcept override;
				void BuildFrustum() const noexcept;
		};

		// =====================================================================
		// NkCamera2D
		// =====================================================================
		/// @brief Une caméra 2D : centre, zoom et rotation.
		class NkCamera2D : public NkCamera {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkCamera2D() = default;
				/// @brief Construit la caméra.
				/// @param data Description.
				explicit NkCamera2D(const NkCamera2DData &data);

				/// @brief Fixe le centre de la vue.
				/// @param c Point.
				void SetCenter(NkVec2f c) noexcept;
				/// @brief Fixe le zoom.
				/// @param z Zoom.
				void SetZoom(float32 z) noexcept;
				/// @brief Fixe la rotation.
				/// @param deg Angle en degrés.
				void SetRotation(float32 deg) noexcept;
				/// @brief Fixe la taille de la vue.
				/// @param w Largeur.
				/// @param h Hauteur.
				void SetViewport(uint32 w, uint32 h) noexcept;

				/// @brief Le centre.
				/// @return La valeur.
				NkVec2f GetCenter() const noexcept {
					return mData.center;
				}

				/// @brief Le zoom.
				/// @return La valeur.
				float32 GetZoom() const noexcept {
					return mData.zoom;
				}

				/// @brief La rotation en degrés.
				/// @return La valeur.
				float32 GetRotation() const noexcept {
					return mData.rotation;
				}

				/// @brief La largeur.
				/// @return La valeur.
				uint32 GetWidth() const noexcept {
					return mData.width;
				}

				/// @brief La hauteur.
				/// @return La valeur.
				uint32 GetHeight() const noexcept {
					return mData.height;
				}

				/// @brief Alias pour API uniforme (= GetProj() de la base, qui est l'ortho ici)
				const NkMat4f &GetOrtho() const noexcept {
					return GetProj();
				}

				/// @brief Conversion screen <-> world
				NkVec2f ScreenToWorld(NkVec2f screen) const noexcept;
				/// @brief Convertit un point du monde en point à l'écran.
				/// @param world Point.
				/// @return Le point à l'écran.
				NkVec2f WorldToScreen(NkVec2f world) const noexcept;

				/// @brief UBO override (vide les champs 3D, remplit ortho)
				NkCameraUBO BuildUBO(float32 time = 0.f, float32 dt = 0.f) const noexcept override;

				/// @brief La description courante.
				/// @return La description.
				const NkCamera2DData &GetData() const noexcept {
					return mData;
				}

				/// @brief Remplace la description.
				/// @param d La description.
				void SetData(const NkCamera2DData &d) noexcept {
					mData = d;
					mDirty = true;
				}

			private:
				NkCamera2DData mData;

				void RebuildImpl() const noexcept override;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKCAMERA_H__
