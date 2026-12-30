/**
 * @file NkLegacyNamesNKCollision.h
 * @brief Les anciens noms publics du module NKCollision, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKCOLLISION_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKCOLLISION_H__

#define NK_BOX2D NK_ShapeType_Box_2D
#define NK_BOX3D NK_ShapeType_Box_3D
#define NK_CAPSULE2D NK_ShapeType_Capsule_2D
#define NK_CAPSULE3D NK_ShapeType_Capsule_3D
#define NK_CHAIN2D NK_ShapeType_Chain_2D
#define NK_CIRCLE2D NK_ShapeType_Circle_2D
#define NK_COMPOUND NK_ShapeType_Compound
#define NK_CONE3D NK_ShapeType_Cone_3D
#define NK_CONVEX3D NK_ShapeType_Convex_3D
#define NK_CYLINDER3D NK_ShapeType_Cylinder_3D
#define NK_HEIGHTFIELD3D NK_ShapeType_Heightfield_3D
#define NK_PLANE3D NK_ShapeType_Plane_3D
#define NK_POINT2D NK_ShapeType_Point_2D
#define NK_POLYGON2D NK_ShapeType_Polygon_2D
#define NK_SEGMENT2D NK_ShapeType_Segment_2D
#define NK_TRIANGLE2D NK_ShapeType_Triangle_2D
#define NK_TRIANGLE3D NK_ShapeType_Triangle_3D
#define NK_TRIMESH3D NK_ShapeType_Trimesh_3D
#define NkBodyAABBPas NkBodyAABBForStep
#define NkBoxBox3DGardeSAT NkBoxBox3DSATGuard
#define NkBoxBox3DSepares NkBoxBox3DSeparated
#define NkRayAABBSlab RayAABBSlab
#define NkRayonChampAncien NkUseLegacyHeightfieldRay

#if defined(__clang__)
#pragma clang deprecated(NK_BOX2D, "ancien nom, remplacé par NK_ShapeType_Box_2D")
#pragma clang deprecated(NK_BOX3D, "ancien nom, remplacé par NK_ShapeType_Box_3D")
#pragma clang deprecated(NK_CAPSULE2D, "ancien nom, remplacé par NK_ShapeType_Capsule_2D")
#pragma clang deprecated(NK_CAPSULE3D, "ancien nom, remplacé par NK_ShapeType_Capsule_3D")
#pragma clang deprecated(NK_CHAIN2D, "ancien nom, remplacé par NK_ShapeType_Chain_2D")
#pragma clang deprecated(NK_CIRCLE2D, "ancien nom, remplacé par NK_ShapeType_Circle_2D")
#pragma clang deprecated(NK_COMPOUND, "ancien nom, remplacé par NK_ShapeType_Compound")
#pragma clang deprecated(NK_CONE3D, "ancien nom, remplacé par NK_ShapeType_Cone_3D")
#pragma clang deprecated(NK_CONVEX3D, "ancien nom, remplacé par NK_ShapeType_Convex_3D")
#pragma clang deprecated(NK_CYLINDER3D, "ancien nom, remplacé par NK_ShapeType_Cylinder_3D")
#pragma clang deprecated(NK_HEIGHTFIELD3D, "ancien nom, remplacé par NK_ShapeType_Heightfield_3D")
#pragma clang deprecated(NK_PLANE3D, "ancien nom, remplacé par NK_ShapeType_Plane_3D")
#pragma clang deprecated(NK_POINT2D, "ancien nom, remplacé par NK_ShapeType_Point_2D")
#pragma clang deprecated(NK_POLYGON2D, "ancien nom, remplacé par NK_ShapeType_Polygon_2D")
#pragma clang deprecated(NK_SEGMENT2D, "ancien nom, remplacé par NK_ShapeType_Segment_2D")
#pragma clang deprecated(NK_TRIANGLE2D, "ancien nom, remplacé par NK_ShapeType_Triangle_2D")
#pragma clang deprecated(NK_TRIANGLE3D, "ancien nom, remplacé par NK_ShapeType_Triangle_3D")
#pragma clang deprecated(NK_TRIMESH3D, "ancien nom, remplacé par NK_ShapeType_Trimesh_3D")
#pragma clang deprecated(NkBodyAABBPas, "ancien nom, remplacé par NkBodyAABBForStep")
#pragma clang deprecated(NkBoxBox3DGardeSAT, "ancien nom, remplacé par NkBoxBox3DSATGuard")
#pragma clang deprecated(NkBoxBox3DSepares, "ancien nom, remplacé par NkBoxBox3DSeparated")
#pragma clang deprecated(NkRayAABBSlab, "ancien nom, remplacé par RayAABBSlab")
#pragma clang deprecated(NkRayonChampAncien, "ancien nom, remplacé par NkUseLegacyHeightfieldRay")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKCOLLISION_H__
