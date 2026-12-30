/**
 * @file NkPlanarReflectionSystem.h
 * @brief Les reflets plans automatiques : l'application enregistre des plans, le renderer gère leurs cibles
 *        de rendu et leurs passes.
 * @details NKRenderer Tools/Reflection
 *
 *          Systeme automatique de reflexions planaires. L'utilisateur enregistre des
 *          plans reflechissants ; le renderer s'occupe AUTOMATIQUEMENT de :
 *            1. Allouer et gerer les RT par plan
 *            2. Avant la passe Geometry principale, re-rendre la scene avec une camera
 *               miroir dans chaque RT
 *            3. Choisir le bon cote du plan en fonction de la position camera
 *               (camera +N -> reflete objets cote +N ; cote -N -> reflete cote -N)
 *            4. Mettre a jour le material cible avec le RT et mirrorViewProj
 *
 *          L'utilisateur (Demo4 par exemple) submit ses drawcalls une seule fois ;
 *          le systeme rejoue automatiquement la queue avec mirror_matrix pour le RT.
 *
 *          Usage :
 *            auto reflId = renderer->AddPlanarReflection({
 *                .normal = {0,1,0}, .point = {0,0,0},
 *                .rtWidth = 512, .rtHeight = 256, .hdr = true,
 *                .targetMaterial = floorMatInst,
 *            });
 *            // ... tous les frames : juste submit normalement
 *            r3d->BeginScene(ctx); r3d->Submit(sphere); ... r3d->EndScene();
 *            // -> reflexion auto-gere par le renderer
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKPLANARREFLECTIONSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKPLANARREFLECTIONSYSTEM_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkRenderTarget.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace renderer {

		class NkRender3D;
		class NkMaterialSystem;
		class NkTextureLibrary;

		/// @brief Mode d'affichage des faces du sol miroir (style Blender) :
		///   NK_PlanarFaceMode_Front_Only = face avant visible avec reflet, face arriere = discard
		///   NK_PlanarFaceMode_Back_Only  = face arriere visible (debug surtout), face avant = discard
		///   BOTH       = les deux faces visibles, chacune avec son propre RT
		///                (twoSided force auto -> active la 2eme passe miroir)
		enum class NkPlanarFaceMode : uint8 {
			NK_PlanarFaceMode_Front_Only = 0, ///< Reflet visible de face seulement.
			NK_PlanarFaceMode_Back_Only = 1, ///< De dos seulement.
			NK_PlanarFaceMode_Both = 2 ///< Des deux côtés.
		};

		/// @brief La description d'un reflet plan.
		struct NkPlanarReflectionDesc {
				/// @brief Plane equation : N . (P - point) = 0. Normale orientee vers le
				/// "cote actif" (cote dont on capture les objets pour le miroir).
				NkVec3f normal = {0.f, 1.f, 0.f};
				NkVec3f point = {0.f, 0.f, 0.f}; ///< Un point du plan.

				/// @brief Dimensions du RT (souvent demi-resolution suffit pour un effet
				/// de reflet realiste).
				uint32 rtWidth = 512;
				uint32 rtHeight = 256; ///< Hauteur de la cible de rendu.
				bool hdr = true; ///< Vrai pour une large plage lumineuse.
				NkString debugName; ///< Nom de mise au point.

				/// @brief Material cible : recevra le RT (binding "albedo") + le
				/// mirrorViewProj (via UBO Camera). Si invalide, le systeme rend
				/// dans le RT mais ne le bind nulle part : utile pour debug.
				NkMatInstHandle targetMaterial;

				/// @brief Cull mode pour le sol miroir lui-meme (lecture par le shader
				/// via uniform faceMode dans le UBO materiau). Independant du
				/// pipeline cullMode.
				NkPlanarFaceMode faceMode = NkPlanarFaceMode::NK_PlanarFaceMode_Front_Only;

				/// @brief Si true : alloue un 2eme RT pour la face arriere (objets cote -N)
				/// et fait une passe miroir supplementaire avec clip plane inverse.
				/// Le shader ReflFloor sample le bon RT selon le cote vu. Force
				/// automatiquement si faceMode == BOTH.
				bool twoSided = false;

				/// @brief (09/12/2026) LA CIBLE PBR (le parquet, le plateau d'un comptoir) : le RT va au
				/// slot « emissive » de CHAQUE instance de pbrTargets (une matiere coupee en plusieurs seaux en a
				/// plusieurs), leur reflFloorFaceMode vaut 4, et pbr.frag le lit au point de l'ecran du fragment
				/// (NkRefletPlanLire), floute selon la rugosite, a la place du reflet des sondes. La passe miroir porte
				/// le plan avec chaque dessin (NkRender3D::FlushIntoRT, planPbr) : le plan peut etre quelconque, et
				/// plusieurs plans par image. Le RT est efface a (0,0,0,0) : alpha 0 = rien de reflechi (le ciel), le
				/// reflet d'avant y reste. Le RT doit avoir les PROPORTIONS de la vue (la lecture se fait en
				/// coordonnees
				/// d'ecran). twoSided et faceMode ne s'y appliquent pas.
				bool pbr = false;
				NkVector<NkMatInstHandle> pbrTargets; ///< Matériaux qui reçoivent le reflet.
		};

		/// @brief L'identifiant d'un reflet plan.
		struct NkPlanarReflectionHandle {
				uint32 idx = ~0u; ///< Rang du reflet, invalide par défaut.

				/// @brief Dit si l'identifiant désigne un reflet.
				/// @return Vrai si oui.
				bool IsValid() const {
					return idx != ~0u;
				}
		};

		/// @brief Le système des reflets plans.
		class NkPlanarReflectionSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkPlanarReflectionSystem() = default;

				/// @brief Libère le système.
				~NkPlanarReflectionSystem() {
					Shutdown();
				}

				/// @brief Initialise le système.
				/// @param dev Périphérique.
				/// @param texLib Textures.
				/// @param matSys Système de matériaux.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *dev, NkTextureLibrary *texLib, NkMaterialSystem *matSys);
				/// @brief Libère les ressources.
				void Shutdown();

				/// @brief Enregistre un reflet.
				/// @param desc Description.
				/// @return Son identifiant.
				NkPlanarReflectionHandle Register(const NkPlanarReflectionDesc &desc);
				/// @brief Retire un reflet.
				/// @param handle Identifiant.
				void Unregister(NkPlanarReflectionHandle handle);
				/// @brief Retire tous les reflets.
				void Clear();

				/// @brief Appele par NkRendererImpl entre EndScene et le Flush principal :
				/// pour chaque plane reg, calcule la cam miroir, fait flush la queue
				/// de drawcalls dans le RT, met a jour le target material.
				/// Si r3d->IsInScene() est false, no-op.
				void RenderReflections(NkICommandBuffer *cmd, NkRender3D *r3d);

				/// @brief Accessors
				uint32 Size() const {
					return (uint32)mPlanes.Size();
				}

			private:
				struct Plane {
						NkPlanarReflectionDesc desc;
						NkRenderTarget rtPos; // cote +N (face avant)
						NkRenderTarget rtNeg; // cote -N (face arriere, si twoSided)
						bool active = false;
				};

				NkIDevice *mDevice = nullptr;
				NkTextureLibrary *mTexLib = nullptr;
				NkMaterialSystem *mMatSys = nullptr;
				NkVector<Plane> mPlanes;

				bool InitPlaneRT(Plane &p);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKPLANARREFLECTIONSYSTEM_H__
