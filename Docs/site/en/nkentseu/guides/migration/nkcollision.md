---
titre: Migrating NKCollision: former and new names
resume: The former names of NKCollision and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkcollision
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `collision::NkShapeType::NK_BOX2D` | `collision::NkShapeType::NK_ShapeType_Box_2D` | enum value |
| `collision::NkShapeType::NK_BOX3D` | `collision::NkShapeType::NK_ShapeType_Box_3D` | enum value |
| `collision::NkShapeType::NK_CAPSULE2D` | `collision::NkShapeType::NK_ShapeType_Capsule_2D` | enum value |
| `collision::NkShapeType::NK_CAPSULE3D` | `collision::NkShapeType::NK_ShapeType_Capsule_3D` | enum value |
| `collision::NkShapeType::NK_CHAIN2D` | `collision::NkShapeType::NK_ShapeType_Chain_2D` | enum value |
| `collision::NkShapeType::NK_CIRCLE2D` | `collision::NkShapeType::NK_ShapeType_Circle_2D` | enum value |
| `collision::NkShapeType::NK_COMPOUND` | `collision::NkShapeType::NK_ShapeType_Compound` | enum value |
| `collision::NkShapeType::NK_CONE3D` | `collision::NkShapeType::NK_ShapeType_Cone_3D` | enum value |
| `collision::NkShapeType::NK_CONVEX3D` | `collision::NkShapeType::NK_ShapeType_Convex_3D` | enum value |
| `collision::NkShapeType::NK_COUNT` | `collision::NkShapeType::NK_ShapeType_Count` | enum value |
| `collision::NkShapeType::NK_CYLINDER3D` | `collision::NkShapeType::NK_ShapeType_Cylinder_3D` | enum value |
| `collision::NkShapeType::NK_HEIGHTFIELD3D` | `collision::NkShapeType::NK_ShapeType_Heightfield_3D` | enum value |
| `collision::NkShapeType::NK_PLANE3D` | `collision::NkShapeType::NK_ShapeType_Plane_3D` | enum value |
| `collision::NkShapeType::NK_POINT2D` | `collision::NkShapeType::NK_ShapeType_Point_2D` | enum value |
| `collision::NkShapeType::NK_POLYGON2D` | `collision::NkShapeType::NK_ShapeType_Polygon_2D` | enum value |
| `collision::NkShapeType::NK_SEGMENT2D` | `collision::NkShapeType::NK_ShapeType_Segment_2D` | enum value |
| `collision::NkShapeType::NK_SPHERE` | `collision::NkShapeType::NK_ShapeType_Sphere` | enum value |
| `collision::NkShapeType::NK_TRIANGLE2D` | `collision::NkShapeType::NK_ShapeType_Triangle_2D` | enum value |
| `collision::NkShapeType::NK_TRIANGLE3D` | `collision::NkShapeType::NK_ShapeType_Triangle_3D` | enum value |
| `collision::NkShapeType::NK_TRIMESH3D` | `collision::NkShapeType::NK_ShapeType_Trimesh_3D` | enum value |
| `collision::NkBoxBox3DGardeSAT` | `collision::NkBoxBox3DSATGuard` | function |
| `collision::NkBoxBox3DSepares` | `collision::NkBoxBox3DSeparated` | function |
| `collision::NkRayonChampAncien` | `collision::NkUseLegacyHeightfieldRay` | function |
| `collision::NkDbvh::NkRayAABBSlab` | `collision::NkDbvh::RayAABBSlab` | method |
| `collision::NkWorld::Raycast2DBoites` | `collision::NkWorld::Raycast2DBoxes` | method |
| `collision::NkRayHit3D::kAucunTriangle` | `collision::NkRayHit3D::kNoTriangle` | variable |
