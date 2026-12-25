---
titre: Migration de NKCollision : anciens et nouveaux noms
resume: Les anciens noms de NKCollision et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkcollision
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `collision::NkShapeType::NK_BOX2D` | `collision::NkShapeType::NK_ShapeType_Box_2D` | valeur d'énumération |
| `collision::NkShapeType::NK_BOX3D` | `collision::NkShapeType::NK_ShapeType_Box_3D` | valeur d'énumération |
| `collision::NkShapeType::NK_CAPSULE2D` | `collision::NkShapeType::NK_ShapeType_Capsule_2D` | valeur d'énumération |
| `collision::NkShapeType::NK_CAPSULE3D` | `collision::NkShapeType::NK_ShapeType_Capsule_3D` | valeur d'énumération |
| `collision::NkShapeType::NK_CHAIN2D` | `collision::NkShapeType::NK_ShapeType_Chain_2D` | valeur d'énumération |
| `collision::NkShapeType::NK_CIRCLE2D` | `collision::NkShapeType::NK_ShapeType_Circle_2D` | valeur d'énumération |
| `collision::NkShapeType::NK_COMPOUND` | `collision::NkShapeType::NK_ShapeType_Compound` | valeur d'énumération |
| `collision::NkShapeType::NK_CONE3D` | `collision::NkShapeType::NK_ShapeType_Cone_3D` | valeur d'énumération |
| `collision::NkShapeType::NK_CONVEX3D` | `collision::NkShapeType::NK_ShapeType_Convex_3D` | valeur d'énumération |
| `collision::NkShapeType::NK_COUNT` | `collision::NkShapeType::NK_ShapeType_Count` | valeur d'énumération |
| `collision::NkShapeType::NK_CYLINDER3D` | `collision::NkShapeType::NK_ShapeType_Cylinder_3D` | valeur d'énumération |
| `collision::NkShapeType::NK_HEIGHTFIELD3D` | `collision::NkShapeType::NK_ShapeType_Heightfield_3D` | valeur d'énumération |
| `collision::NkShapeType::NK_PLANE3D` | `collision::NkShapeType::NK_ShapeType_Plane_3D` | valeur d'énumération |
| `collision::NkShapeType::NK_POINT2D` | `collision::NkShapeType::NK_ShapeType_Point_2D` | valeur d'énumération |
| `collision::NkShapeType::NK_POLYGON2D` | `collision::NkShapeType::NK_ShapeType_Polygon_2D` | valeur d'énumération |
| `collision::NkShapeType::NK_SEGMENT2D` | `collision::NkShapeType::NK_ShapeType_Segment_2D` | valeur d'énumération |
| `collision::NkShapeType::NK_SPHERE` | `collision::NkShapeType::NK_ShapeType_Sphere` | valeur d'énumération |
| `collision::NkShapeType::NK_TRIANGLE2D` | `collision::NkShapeType::NK_ShapeType_Triangle_2D` | valeur d'énumération |
| `collision::NkShapeType::NK_TRIANGLE3D` | `collision::NkShapeType::NK_ShapeType_Triangle_3D` | valeur d'énumération |
| `collision::NkShapeType::NK_TRIMESH3D` | `collision::NkShapeType::NK_ShapeType_Trimesh_3D` | valeur d'énumération |
| `collision::NkBoxBox3DGardeSAT` | `collision::NkBoxBox3DSATGuard` | fonction |
| `collision::NkBoxBox3DSepares` | `collision::NkBoxBox3DSeparated` | fonction |
| `collision::NkRayonChampAncien` | `collision::NkUseLegacyHeightfieldRay` | fonction |
| `collision::NkDbvh::NkRayAABBSlab` | `collision::NkDbvh::RayAABBSlab` | méthode |
| `collision::NkWorld::Raycast2DBoites` | `collision::NkWorld::Raycast2DBoxes` | méthode |
| `collision::NkRayHit3D::kAucunTriangle` | `collision::NkRayHit3D::kNoTriangle` | variable |
