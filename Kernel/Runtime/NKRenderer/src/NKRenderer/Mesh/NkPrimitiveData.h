/**
 * @file NkPrimitiveData.h
 * @brief LES PRIMITIVES, UNE SEULE SOURCE (25/12/2026). Les sommets et indices des primitives que NkMeshSystem televerse
 *        (GetSphere, GetIcosphere, GetPlane, GetQuad, GetCylinder, GetCone, GetCapsule, et les Create*Mesh) se construisent
 *        ICI, sur le processeur, sans carte graphique : une application qui doit les connaitre (le pinceau de Nogee touche
 *        une sphere et peint dans ses UV) lit exactement ce que le moteur affiche. Le cube a deja la sienne (NkCubeAtlas.h).
 * @details Les corps sont ceux de NkMeshSystem.cpp, recopies mot pour mot (meme ordre d'operations, memes fonctions de
 *          calcul) : les maillages produits sont identiques au bit a ceux d'avant. NkMeshSystem les appelle ; ses anciens
 *          corps y restent en commentaire.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Les reglages des primitives que GetSphere(), GetIcosphere()... rendent par defaut (NkMeshSystem.h).
		static constexpr uint32 NK_PRIMITIVE_SPHERE_STACKS = 32;
		/// @brief Nombre de méridiens de la sphère.
		static constexpr uint32 NK_PRIMITIVE_SPHERE_SLICES = 32;
		/// @brief Nombre de subdivisions de l'icosphère.
		static constexpr uint32 NK_PRIMITIVE_ICOSPHERE_SUBDIVISIONS = 3;
		/// @brief Nombre de segments du cylindre.
		static constexpr uint32 NK_PRIMITIVE_CYLINDER_SEGMENTS = 32;
		/// @brief Nombre de segments du cône.
		static constexpr uint32 NK_PRIMITIVE_CONE_SEGMENTS = 32;
		/// @brief Nombre de méridiens de la capsule.
		static constexpr uint32 NK_PRIMITIVE_CAPSULE_SEGMENTS = 24;
		/// @brief Nombre d'anneaux de chaque demi-sphère de la capsule.
		static constexpr uint32 NK_PRIMITIVE_CAPSULE_RINGS = 8;

		/// @brief La sphere UV : (stacks + 1) x (slices + 1) sommets, eventails aux poles.
		void NkBuildSphereData(uint32 stacks, uint32 slices, NkVector<NkVertex3D> &verts, NkVector<uint32> &idx);
		/// @brief L'icosaedre (les subdivisions ne sont pas encore faites : `subs` est ignore, comme avant).
		void NkBuildIcosphereData(uint32 subs, NkVector<NkVertex3D> &verts, NkVector<uint32> &idx);
		/// @brief Le plan unite de GetPlane() : 4 sommets, 2 triangles, normale +Y.
		void NkBuildPlaneData(NkVector<NkVertex3D> &verts, NkVector<uint32> &idx);
		/// @brief Le quad plein ecran de GetQuad() (NDC).
		void NkBuildQuadData(NkVector<NkVertex3D> &verts, NkVector<uint32> &idx);
		/// @brief Le cylindre FERME de CreateCylinderMesh (segs borne a 3..256).
		void NkBuildCylinderData(uint32 segs, NkVector<NkVertex3D> &verts, NkVector<uint32> &idx);
		/// @brief Le cone FERME de CreateConeMesh (segs borne a 3..256).
		void NkBuildConeData(uint32 segs, NkVector<NkVertex3D> &verts, NkVector<uint32> &idx);
		/// @brief Le tore de CreateTorusMesh (bornes comme avant) ; `minorRadiusOut` recoit le rayon interne retenu.
		void NkBuildTorusData(uint32 majorSegs, uint32 minorSegs, float32 minorRadius, NkVector<NkVertex3D> &verts,
							  NkVector<uint32> &idx, float32 *minorRadiusOut = nullptr);
		/// @brief La capsule de CreateCapsuleMesh (bornes comme avant).
		void NkBuildCapsuleData(uint32 segs, uint32 rings, NkVector<NkVertex3D> &verts, NkVector<uint32> &idx);

		/**
		 * @brief La primitive que NkMeshSystem rend sous ce nom (celui de « primitive:<nom> » dans Noge) : « cube »,
		 *        « sphere », « icosphere », « plane », « quad », « cylinder », « cone », « capsule ».
		 * @return false pour un nom inconnu (rien n'est ecrit).
		 */
		bool NkBuildPrimitiveData(const char *name, NkVector<NkVertex3D> &verts, NkVector<uint32> &idx);

	} // namespace renderer
} // namespace nkentseu
