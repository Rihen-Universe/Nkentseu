---
titre: Migrating Noge: former and new names
resume: The former names of Noge and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers noge
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `ecs::python_natif` | `ecs::python_native` | namespace |
| `scripts::detail_graphe` | `scripts::detail_graph` | namespace |
| `ecs::NkActorHote` | `ecs::NkActorHost` | class |
| `ecs::NkHUDTraceur` | `ecs::NkHUDTracer` | class |
| `ecs::python_natif::AppelEnCours` | `ecs::python_native::CallInProgress` | class |
| `ecs::python_natif::VerrouGIL` | `ecs::python_native::GILLock` | class |
| `iledemo::IleApp` | `iledemo::IslandApp` | class |
| `NkArbreCuitFichier` | `NkBakedTreeFile` | class |
| `NkBancMouvement` | `NkMovementBench` | class |
| `NkCellulesSystem` | `NkCellSystem` | class |
| `NkChaussee` | `NkRoadway` | class |
| `NkDispersion` | `NkScatter` | class |
| `NkMobilier` | `NkFurniture` | class |
| `NkOrigineRendu` | `NkRenderOrigin` | class |
| `NkRoutes` | `NkRoads` | class |
| `NkTerrainIle` | `NkIslandTerrain` | class |
| `NkTraficLointain` | `NkDistantTraffic` | class |
| `NkTraficPromu` | `NkPromotedTraffic` | class |
| `scripts::NkBlueprintEdition` | `scripts::NkBlueprintEditing` | class |
| `scripts::NkComportementScript` | `scripts::NkScriptBehaviour` | class |
| `scripts::NkHoteAngelScript` | `scripts::NkAngelScriptHost` | class |
| `scripts::NkHoteBlueprint` | `scripts::NkBlueprintHost` | class |
| `scripts::NkHoteLua` | `scripts::NkLuaHost` | class |
| `scripts::NkHotePocketPy` | `scripts::NkPocketPyHost` | class |
| `scripts::NkHoteScript` | `scripts::NkScriptHost` | class |
| `scripts::NkModeleGrapheBlueprint` | `scripts::NkBlueprintGraphModel` | class |
| `scripts::NkScenesGestionnaire` | `scripts::NkScenesManager` | class |
| `scripts::NkSortieSonScript` | `scripts::NkScriptSoundOutput` | class |
| `scripts::NkSystemeScript` | `scripts::NkScriptedSystem` | class |
| `ecs::NkAppelBehaviour` | `ecs::NkBehaviourCall` | struct |
| `ecs::NkComposantsGardes` | `ecs::NkKeptComponents` | struct |
| `ecs::NkDemandeEffet` | `ecs::NkEffectRequest` | struct |
| `ecs::NkEffetFabrique` | `ecs::NkBuiltEffect` | struct |
| `ecs::NkMulticastDelegate::Entree` | `ecs::NkMulticastDelegate::Input` | struct |
| `ecs::NkObjectDelegates::Liaison` | `ecs::NkObjectDelegates::Binding` | struct |
| `ecs::NkTimerManager::Minuterie` | `ecs::NkTimerManager::Timer` | struct |
| `eprouvette::Envol` | `eprouvette::Takeoff` | struct |
| `eprouvette::Etat` | `eprouvette::State` | struct |
| `eprouvette::Hanche` | `eprouvette::Hip` | struct |
| `eprouvette::OsNomme` | `eprouvette::NamedBone` | struct |
| `eprouvette::SurPente` | `eprouvette::OnSlope` | struct |
| `iledemo::CarteIle` | `iledemo::IslandMap` | struct |
| `iledemo::RoutesIleInfo` | `iledemo::IslandRoadsInfo` | struct |
| `jeu_genere::Vie` | `jeu_genere::Life` | struct |
| `monjeu::Vie` | `monjeu::Life` | struct |
| `NkApplication::NkEtatBoucle` | `NkApplication::NkLoopState` | struct |
| `NkArbreCuit` | `NkBakedTree` | struct |
| `NkArbreCuitNiveau` | `NkBakedTreeLevel` | struct |
| `NkArbreCuitPiece` | `NkBakedTreePart` | struct |
| `NkArbreCuitTexture` | `NkBakedTreeTexture` | struct |
| `NkBancMouvementConsigne` | `NkMovementBenchSetpoint` | struct |
| `NkBancMouvementReglages` | `NkMovementBenchSettings` | struct |
| `NkBancMouvementResultat` | `NkMovementBenchResult` | struct |
| `NkCellulesSystem::Cellule` | `NkCellSystem::Cell` | struct |
| `NkCellulesSystem::Libre` | `NkCellSystem::FreeSlot` | struct |
| `NkCellulesSystem::Reglages` | `NkCellSystem::Settings` | struct |
| `NkCellulesSystem::Resultat` | `NkCellSystem::Result` | struct |
| `NkCellulesSystem::TypeObjet` | `NkCellSystem::ObjectType` | struct |
| `NkChaussee::Reglages` | `NkRoadway::Settings` | struct |
| `NkDispersionPoint` | `NkScatterPoint` | struct |
| `NkDispersionReglages` | `NkScatterSettings` | struct |
| `NkDispersionStats` | `NkScatterStats` | struct |
| `NkGameModeSystem::Classe` | `NkGameModeSystem::Class` | struct |
| `NkHUDSystem::Entree` | `NkHUDSystem::Input` | struct |
| `NkLuminaireNoge` | `NkNogeLuminaire` | struct |
| `NkMobilierElement` | `NkFurnitureElement` | struct |
| `NkMobilierNiveau` | `NkFurnitureLevel` | struct |
| `NkMobilierPiece` | `NkFurniturePart` | struct |
| `NkMobilierPose` | `NkFurniturePose` | struct |
| `NkMobilierReglages` | `NkFurnitureSettings` | struct |
| `NkPhysicsSystem::PaireContact` | `NkPhysicsSystem::ContactPair` | struct |
| `NkPlayerInputSystem::Liaison` | `NkPlayerInputSystem::Binding` | struct |
| `NkReglagesRenduNoge` | `NkNogeRenderSettings` | struct |
| `NkRenderSystem::NkMatricePrecedente` | `NkRenderSystem::NkPreviousMatrix` | struct |
| `NkRoutesReglages` | `NkRoadsSettings` | struct |
| `NkSceneRealisteNoge` | `NkNogeRealisticScene` | struct |
| `NkTerrainIleParams` | `NkIslandTerrainParams` | struct |
| `NkTerrainIleStats` | `NkIslandTerrainStats` | struct |
| `NkTerrainSystem::Niveau` | `NkTerrainSystem::Level` | struct |
| `NkTraficLointain::Reglages` | `NkDistantTraffic::Settings` | struct |
| `NkTraficLointain::Voiture` | `NkDistantTraffic::Car` | struct |
| `NkTraficPromu::Promu` | `NkPromotedTraffic::Promoted` | struct |
| `NkTraficPromu::Reglages` | `NkPromotedTraffic::Settings` | struct |
| `NkTriChamp` | `NkFieldSort` | struct |
| `NkTriLumiere` | `NkLightSort` | struct |
| `NkVegetationSystem::Candidat` | `NkVegetationSystem::Candidate` | struct |
| `NkVegetationSystem::Lot` | `NkVegetationSystem::Batch` | struct |
| `NkVegetationSystem::Piece` | `NkVegetationSystem::Part` | struct |
| `NkVegetationSystem::Reglages` | `NkVegetationSystem::Settings` | struct |
| `NkVegetationSystem::Vue` | `NkVegetationSystem::View` | struct |
| `nogedemo::NkDemoCameraOrbite` | `nogedemo::NkDemoCameraOrbit` | struct |
| `nogedemo::NkDemoEtat` | `nogedemo::NkDemoState` | struct |
| `renderer::NkRrMorceau` | `renderer::NkRrChunk` | struct |
| `renderer::NkRrPrecalculApplique` | `renderer::NkRrAppliedBake` | struct |
| `scripts::NkChampMoteur` | `scripts::NkEngineField` | struct |
| `scripts::NkComposantMoteur` | `scripts::NkEngineComponent` | struct |
| `scripts::NkDemandeSonScript` | `scripts::NkScriptSoundRequest` | struct |
| `scripts::NkEntreePaletteBp` | `scripts::NkBpPaletteEntry` | struct |
| `scripts::NkEnumNatif` | `scripts::NkNativeEnum` | struct |
| `scripts::NkFonctionModeleBp` | `scripts::NkBpModelFunction` | struct |
| `scripts::NkHoteAngelScript::Abonnement` | `scripts::NkAngelScriptHost::Subscription` | struct |
| `scripts::NkHoteAngelScript::Champ` | `scripts::NkAngelScriptHost::Field` | struct |
| `scripts::NkHoteAngelScript::Classe` | `scripts::NkAngelScriptHost::Class` | struct |
| `scripts::NkHoteAngelScript::Composant` | `scripts::NkAngelScriptHost::Component` | struct |
| `scripts::NkHoteAngelScript::Systeme` | `scripts::NkAngelScriptHost::System` | struct |
| `scripts::NkHoteBlueprint::Abonnement` | `scripts::NkBlueprintHost::Subscription` | struct |
| `scripts::NkHoteBlueprint::Bloc` | `scripts::NkBlueprintHost::Block` | struct |
| `scripts::NkHoteBlueprint::Classe` | `scripts::NkBlueprintHost::Class` | struct |
| `scripts::NkHoteBlueprint::Classe::TimelineResolue` | `scripts::NkBlueprintHost::Class::ResolvedTimeline` | struct |
| `scripts::NkHoteBlueprint::EvenementScript` | `scripts::NkBlueprintHost::ScriptEvent` | struct |
| `scripts::NkHoteBlueprint::EvenementScript::Champ` | `scripts::NkBlueprintHost::ScriptEvent::Field` | struct |
| `scripts::NkHoteBlueprint::FonctionNommee` | `scripts::NkBlueprintHost::NamedFunction` | struct |
| `scripts::NkHoteBlueprint::MessageEcran` | `scripts::NkBlueprintHost::ScreenMessage` | struct |
| `scripts::NkHoteBlueprint::Seuil` | `scripts::NkBlueprintHost::Threshold` | struct |
| `scripts::NkHoteLua::Abonnement` | `scripts::NkLuaHost::Subscription` | struct |
| `scripts::NkHoteLua::Champ` | `scripts::NkLuaHost::Field` | struct |
| `scripts::NkHoteLua::Classe` | `scripts::NkLuaHost::Class` | struct |
| `scripts::NkHoteLua::Donnees` | `scripts::NkLuaHost::Data` | struct |
| `scripts::NkHoteLua::Systeme` | `scripts::NkLuaHost::System` | struct |
| `scripts::NkHotePocketPy::Abonnement` | `scripts::NkPocketPyHost::Subscription` | struct |
| `scripts::NkHotePocketPy::Champ` | `scripts::NkPocketPyHost::Field` | struct |
| `scripts::NkHotePocketPy::Classe` | `scripts::NkPocketPyHost::Class` | struct |
| `scripts::NkHotePocketPy::Donnees` | `scripts::NkPocketPyHost::Data` | struct |
| `scripts::NkHotePocketPy::Systeme` | `scripts::NkPocketPyHost::System` | struct |
| `scripts::NkHoteScript::NkEntreeApi` | `scripts::NkScriptHost::NkApiEntry` | struct |
| `scripts::NkRappelConnu` | `scripts::NkKnownCallback` | struct |
| `scripts::NkTraceDebogage` | `scripts::NkDebugTrace` | struct |
| `scripts::NkValeurScript` | `scripts::NkScriptValue` | struct |
| `scripts::NkVariableModeleBp` | `scripts::NkBpModelVariable` | struct |
| `ecs::NkCarteMateriau` | `ecs::NkMaterialMap` | enum |
| `ecs::NkCSharpScriptAdapter::RappelNeuf` | `ecs::NkCSharpScriptAdapter::NewCallback` | enum |
| `ecs::NkPythonScriptAdapter::RappelNeuf` | `ecs::NkPythonScriptAdapter::NewCallback` | enum |
| `NkArbreCuitGenre` | `NkBakedTreeKind` | enum |
| `NkArbreCuitTex` | `NkBakedTreeTex` | enum |
| `NkCellulesSystem::Etat` | `NkCellSystem::State` | enum |
| `NkFeuillageNoge` | `NkNogeFoliage` | enum |
| `NkOmbresNoge` | `NkNogeShadows` | enum |
| `NkTriNoge` | `NkNogeSort` | enum |
| `scripts::NkFormeDebogage` | `scripts::NkDebugShape` | enum |
| `scripts::NkRappelActeur` | `scripts::NkActorCallback` | enum |
| `scripts::NkRappelComportement` | `scripts::NkBehaviourCallback` | enum |
| `scripts::NkRappelSysteme` | `scripts::NkSystemCallback` | enum |
| `scripts::NkTypeChamp` | `scripts::NkScriptFieldType` | enum |
| `ecs::NkFabriqueEffet` | `ecs::NkEffectFactory` | type alias |
| `ecs::NkOublieurMateriau` | `ecs::NkMaterialForgetter` | type alias |
| `ecs::NkResolveurMateriau` | `ecs::NkMaterialResolver` | type alias |
| `NkCellulesSystem::Generateur` | `NkCellSystem::Generator` | type alias |
| `NkRenduNogeRemplirGI` | `NkNogeRenderFillGI` | type alias |
| `NkWaterSystem::NkFondFn` | `NkWaterSystem::NkBackgroundFn` | type alias |
| `scripts::NkHoteBlueprint::NkJournalNiveauFn` | `scripts::NkBlueprintHost::NkLogLevelFn` | type alias |
| `scripts::NkHoteScript::NkJournalFn` | `scripts::NkScriptHost::NkLogFn` | type alias |
| `AlphaMode::Blend` | `AlphaMode::NK_AlphaMode_Blend` | enum value |
| `AlphaMode::Mask` | `AlphaMode::NK_AlphaMode_Mask` | enum value |
| `AlphaMode::Opaque` | `AlphaMode::NK_AlphaMode_Opaque` | enum value |
| `Axis::X` | `Axis::NK_Axis_X` | enum value |
| `Axis::Y` | `Axis::NK_Axis_Y` | enum value |
| `Axis::Z` | `Axis::NK_Axis_Z` | enum value |
| `BlendMode::Color` | `BlendMode::NK_BlendMode_Color` | enum value |
| `BlendMode::Darken` | `BlendMode::NK_BlendMode_Darken` | enum value |
| `BlendMode::Difference` | `BlendMode::NK_BlendMode_Difference` | enum value |
| `BlendMode::Erase` | `BlendMode::NK_BlendMode_Erase` | enum value |
| `BlendMode::HardLight` | `BlendMode::NK_BlendMode_Hard_Light` | enum value |
| `BlendMode::Hue` | `BlendMode::NK_BlendMode_Hue` | enum value |
| `BlendMode::Lighten` | `BlendMode::NK_BlendMode_Lighten` | enum value |
| `BlendMode::Luminosity` | `BlendMode::NK_BlendMode_Luminosity` | enum value |
| `BlendMode::Multiply` | `BlendMode::NK_BlendMode_Multiply` | enum value |
| `BlendMode::Normal` | `BlendMode::NK_BlendMode_Normal` | enum value |
| `BlendMode::Overlay` | `BlendMode::NK_BlendMode_Overlay` | enum value |
| `BlendMode::Saturation` | `BlendMode::NK_BlendMode_Saturation` | enum value |
| `BlendMode::Screen` | `BlendMode::NK_BlendMode_Screen` | enum value |
| `BlendMode::SoftLight` | `BlendMode::NK_BlendMode_Soft_Light` | enum value |
| `BlendType::Add` | `BlendType::NK_BlendType_Add` | enum value |
| `BlendType::Multiply` | `BlendType::NK_BlendType_Multiply` | enum value |
| `BlendType::Replace` | `BlendType::NK_BlendType_Replace` | enum value |
| `BoolOp::Add` | `BoolOp::NK_BoolOp_Add` | enum value |
| `BoolOp::Intersect` | `BoolOp::NK_BoolOp_Intersect` | enum value |
| `BoolOp::Replace` | `BoolOp::NK_BoolOp_Replace` | enum value |
| `BoolOp::Subtract` | `BoolOp::NK_BoolOp_Subtract` | enum value |
| `DriverType::AudioLevel` | `DriverType::NK_DriverType_Audio_Level` | enum value |
| `DriverType::BoneAngle` | `DriverType::NK_DriverType_Bone_Angle` | enum value |
| `DriverType::ECSProperty` | `DriverType::NK_DriverType_ECS_Property` | enum value |
| `DriverType::FacialAU` | `DriverType::NK_DriverType_Facial_Au` | enum value |
| `DriverType::Manual` | `DriverType::NK_DriverType_Manual` | enum value |
| `DriverType::Physics` | `DriverType::NK_DriverType_Physics` | enum value |
| `ecs::NkCarteMateriau::Couleur` | `ecs::NkMaterialMap::Color` | enum value |
| `ecs::NkCarteMateriau::Nombre` | `ecs::NkMaterialMap::Count` | enum value |
| `ecs::NkCarteMateriau::Normale` | `ecs::NkMaterialMap::Normal` | enum value |
| `ecs::NkCSharpScriptAdapter::RappelNeuf::kNbRappelsNeufs` | `ecs::NkCSharpScriptAdapter::NewCallback::kNewCallbackCount` | enum value |
| `ecs::NkPythonScriptAdapter::RappelNeuf::kNbRappelsNeufs` | `ecs::NkPythonScriptAdapter::NewCallback::kNewCallbackCount` | enum value |
| `Encoding::Bool` | `Encoding::NK_Encoding_Bool` | enum value |
| `Encoding::Entity` | `Encoding::NK_Encoding_Entity` | enum value |
| `Encoding::F32` | `Encoding::NK_Encoding_F32` | enum value |
| `Encoding::F64` | `Encoding::NK_Encoding_F64` | enum value |
| `Encoding::I16` | `Encoding::NK_Encoding_I16` | enum value |
| `Encoding::I32` | `Encoding::NK_Encoding_I32` | enum value |
| `Encoding::I64` | `Encoding::NK_Encoding_I64` | enum value |
| `Encoding::I8` | `Encoding::NK_Encoding_I8` | enum value |
| `Encoding::Mat4` | `Encoding::NK_Encoding_Mat4` | enum value |
| `Encoding::None` | `Encoding::NK_Encoding_None` | enum value |
| `Encoding::Quat` | `Encoding::NK_Encoding_Quat` | enum value |
| `Encoding::U16` | `Encoding::NK_Encoding_U16` | enum value |
| `Encoding::U32` | `Encoding::NK_Encoding_U32` | enum value |
| `Encoding::U64` | `Encoding::NK_Encoding_U64` | enum value |
| `Encoding::U8` | `Encoding::NK_Encoding_U8` | enum value |
| `Encoding::Vec3` | `Encoding::NK_Encoding_Vec3` | enum value |
| `Format::BMP` | `Format::NK_Format_BMP` | enum value |
| `Format::EXR` | `Format::NK_Format_EXR` | enum value |
| `Format::GLB` | `Format::NK_Format_GLB` | enum value |
| `Format::GLTF` | `Format::NK_Format_glTF` | enum value |
| `Format::JPEG` | `Format::NK_Format_JPEG` | enum value |
| `Format::PNG` | `Format::NK_Format_PNG` | enum value |
| `Format::TIFF` | `Format::NK_Format_TIFF` | enum value |
| `Format::WebP` | `Format::NK_Format_WebP` | enum value |
| `Interpolation::CubicSpline` | `Interpolation::NK_Interpolation_Cubic_Spline` | enum value |
| `Interpolation::Linear` | `Interpolation::NK_Interpolation_Linear` | enum value |
| `Interpolation::Step` | `Interpolation::NK_Interpolation_Step` | enum value |
| `Kind::Bool` | `Kind::NK_Kind_Bool` | enum value |
| `Kind::Done` | `Kind::NK_Kind_Done` | enum value |
| `Kind::Entity` | `Kind::NK_Kind_Entity` | enum value |
| `Kind::Frames` | `Kind::NK_Kind_Frames` | enum value |
| `Kind::NextFrame` | `Kind::NK_Kind_Next_Frame` | enum value |
| `Kind::None` | `Kind::NK_Kind_None` | enum value |
| `Kind::Number` | `Kind::NK_Kind_Number` | enum value |
| `Kind::Rect` | `Kind::NK_Kind_Rect` | enum value |
| `Kind::Seconds` | `Kind::NK_Kind_Seconds` | enum value |
| `Kind::Text` | `Kind::NK_Kind_Text` | enum value |
| `Kind::Until` | `Kind::NK_Kind_Until` | enum value |
| `Kind::Vec3` | `Kind::NK_Kind_Vec3` | enum value |
| `Kind::While` | `Kind::NK_Kind_While` | enum value |
| `LOD::Culled` | `LOD::NK_LOD_Culled` | enum value |
| `LOD::Full` | `LOD::NK_LOD_Full` | enum value |
| `LOD::Low` | `LOD::NK_LOD_Low` | enum value |
| `LOD::Medium` | `LOD::NK_LOD_Medium` | enum value |
| `MarkerType::Custom` | `MarkerType::NK_MarkerType_Custom` | enum value |
| `MarkerType::Frame` | `MarkerType::NK_MarkerType_Frame` | enum value |
| `MarkerType::Query` | `MarkerType::NK_MarkerType_Query` | enum value |
| `MarkerType::Script` | `MarkerType::NK_MarkerType_Script` | enum value |
| `MarkerType::System` | `MarkerType::NK_MarkerType_System` | enum value |
| `Mode::Average` | `Mode::NK_Mode_Average` | enum value |
| `Mode::Chaikin` | `Mode::NK_Mode_Chaikin` | enum value |
| `Mode::Fly` | `Mode::NK_Mode_Fly` | enum value |
| `Mode::Isometric` | `Mode::NK_Mode_Isometric` | enum value |
| `Mode::Kaleidoscope` | `Mode::NK_Mode_Kaleidoscope` | enum value |
| `Mode::Kalman` | `Mode::NK_Mode_Kalman` | enum value |
| `Mode::LazyNezumi` | `Mode::NK_Mode_Lazy_Nezumi` | enum value |
| `Mode::Mandala` | `Mode::NK_Mode_Mandala` | enum value |
| `Mode::MirrorBoth` | `Mode::NK_Mode_Mirror_Both` | enum value |
| `Mode::MirrorH` | `Mode::NK_Mode_Mirror_H` | enum value |
| `Mode::MirrorV` | `Mode::NK_Mode_Mirror_V` | enum value |
| `Mode::None` | `Mode::NK_Mode_None` | enum value |
| `Mode::OnePoint` | `Mode::NK_Mode_One_Point` | enum value |
| `Mode::Orbit` | `Mode::NK_Mode_Orbit` | enum value |
| `Mode::Pan` | `Mode::NK_Mode_Pan` | enum value |
| `Mode::Point` | `Mode::NK_Mode_Point` | enum value |
| `Mode::Radial` | `Mode::NK_Mode_Radial` | enum value |
| `Mode::ThreePoint` | `Mode::NK_Mode_Three_Point` | enum value |
| `Mode::TwoPoint` | `Mode::NK_Mode_Two_Point` | enum value |
| `Mode::Walk` | `Mode::NK_Mode_Walk` | enum value |
| `NewCallback::kApplicationFocus` | `NewCallback::NK_NewCallback_Application_Focus` | enum value |
| `NewCallback::kApplicationPause` | `NewCallback::NK_NewCallback_Application_Pause` | enum value |
| `NewCallback::kApplicationQuit` | `NewCallback::NK_NewCallback_Application_Quit` | enum value |
| `NewCallback::kBecameInvisible` | `NewCallback::NK_NewCallback_Became_Invisible` | enum value |
| `NewCallback::kBecameVisible` | `NewCallback::NK_NewCallback_Became_Visible` | enum value |
| `NewCallback::kDrawHUD` | `NewCallback::NK_NewCallback_Draw_HUD` | enum value |
| `NewCallback::kMouseDown` | `NewCallback::NK_NewCallback_Mouse_Down` | enum value |
| `NewCallback::kMouseDrag` | `NewCallback::NK_NewCallback_Mouse_Drag` | enum value |
| `NewCallback::kMouseEnter` | `NewCallback::NK_NewCallback_Mouse_Enter` | enum value |
| `NewCallback::kMouseExit` | `NewCallback::NK_NewCallback_Mouse_Exit` | enum value |
| `NewCallback::kMouseOver` | `NewCallback::NK_NewCallback_Mouse_Over` | enum value |
| `NewCallback::kMouseUp` | `NewCallback::NK_NewCallback_Mouse_Up` | enum value |
| `NewCallback::kMouseUpAsButton` | `NewCallback::NK_NewCallback_Mouse_Up_As_Button` | enum value |
| `NewCallback::kNewCallbackCount` | `NewCallback::NK_NewCallback_Count` | enum value |
| `NewCallback::kPossess` | `NewCallback::NK_NewCallback_Possess` | enum value |
| `NewCallback::kPossessedBy` | `NewCallback::NK_NewCallback_Possessed_By` | enum value |
| `NewCallback::kUnPossess` | `NewCallback::NK_NewCallback_Unpossess` | enum value |
| `NewCallback::kUnPossessed` | `NewCallback::NK_NewCallback_Unpossessed` | enum value |
| `NK_BAKED_TREE_KIND_FLOWERS` | `NK_BakedTreeKind_Flowers` | enum value |
| `NK_BAKED_TREE_KIND_FOLIAGE` | `NK_BakedTreeKind_Foliage` | enum value |
| `NK_BAKED_TREE_KIND_FRUITS` | `NK_BakedTreeKind_Fruits` | enum value |
| `NK_BAKED_TREE_KIND_IMPOSTOR` | `NK_BakedTreeKind_Impostor` | enum value |
| `NK_BAKED_TREE_KIND_WOOD` | `NK_BakedTreeKind_Wood` | enum value |
| `NK_BAKED_TREE_TEX_BARK` | `NK_BakedTreeTex_Bark` | enum value |
| `NK_BAKED_TREE_TEX_BARK_NORMAL` | `NK_BakedTreeTex_Bark_Normal` | enum value |
| `NK_BAKED_TREE_TEX_IMPOSTOR` | `NK_BakedTreeTex_Impostor` | enum value |
| `NK_BAKED_TREE_TEX_LEAVES` | `NK_BakedTreeTex_Leaves` | enum value |
| `NkActorCallback::kActorCallbackCount` | `NkActorCallback::NK_ActorCallback_Count` | enum value |
| `NkActorCallback::kActorOnPossess` | `NkActorCallback::NK_ActorCallback_Actor_On_Possess` | enum value |
| `NkActorCallback::kActorOnUnPossess` | `NkActorCallback::NK_ActorCallback_Actor_On_Unpossess` | enum value |
| `NkActorCallback::kBeginOverlap` | `NkActorCallback::NK_ActorCallback_Begin_Overlap` | enum value |
| `NkActorCallback::kBeginPlay` | `NkActorCallback::NK_ActorCallback_Begin_Play` | enum value |
| `NkActorCallback::kDrawHUD` | `NkActorCallback::NK_ActorCallback_Draw_HUD` | enum value |
| `NkActorCallback::kEndOverlap` | `NkActorCallback::NK_ActorCallback_End_Overlap` | enum value |
| `NkActorCallback::kEndPlay` | `NkActorCallback::NK_ActorCallback_End_Play` | enum value |
| `NkActorCallback::kFixedTick` | `NkActorCallback::NK_ActorCallback_Fixed_Tick` | enum value |
| `NkActorCallback::kLateTick` | `NkActorCallback::NK_ActorCallback_Late_Tick` | enum value |
| `NkActorCallback::kNotifyActorBeginCursorOver` | `NkActorCallback::NK_ActorCallback_Notify_Actor_Begin_Cursor_Over` | enum value |
| `NkActorCallback::kNotifyActorEndCursorOver` | `NkActorCallback::NK_ActorCallback_Notify_Actor_End_Cursor_Over` | enum value |
| `NkActorCallback::kNotifyActorOnClicked` | `NkActorCallback::NK_ActorCallback_Notify_Actor_On_Clicked` | enum value |
| `NkActorCallback::kNotifyActorOnReleased` | `NkActorCallback::NK_ActorCallback_Notify_Actor_On_Released` | enum value |
| `NkActorCallback::kNotifyHit` | `NkActorCallback::NK_ActorCallback_Notify_Hit` | enum value |
| `NkActorCallback::kPossessedBy` | `NkActorCallback::NK_ActorCallback_Possessed_By` | enum value |
| `NkActorCallback::kSetupPlayerInputComponent` | `NkActorCallback::NK_ActorCallback_Setup_Player_Input_Component` | enum value |
| `NkActorCallback::kTakeDamage` | `NkActorCallback::NK_ActorCallback_Take_Damage` | enum value |
| `NkActorCallback::kTick` | `NkActorCallback::NK_ActorCallback_Tick` | enum value |
| `NkActorCallback::kUnPossessed` | `NkActorCallback::NK_ActorCallback_Unpossessed` | enum value |
| `NkAdjustmentType::BrightnessContrast` | `NkAdjustmentType::NK_AdjustmentType_Brightness_Contrast` | enum value |
| `NkAdjustmentType::ColorBalance` | `NkAdjustmentType::NK_AdjustmentType_Color_Balance` | enum value |
| `NkAdjustmentType::CurvesRGB` | `NkAdjustmentType::NK_AdjustmentType_Curves_RGB` | enum value |
| `NkAdjustmentType::Exposure` | `NkAdjustmentType::NK_AdjustmentType_Exposure` | enum value |
| `NkAdjustmentType::GaussianBlur` | `NkAdjustmentType::NK_AdjustmentType_Gaussian_Blur` | enum value |
| `NkAdjustmentType::GradientMap` | `NkAdjustmentType::NK_AdjustmentType_Gradient_Map` | enum value |
| `NkAdjustmentType::HueSaturation` | `NkAdjustmentType::NK_AdjustmentType_Hue_Saturation` | enum value |
| `NkAdjustmentType::Invert` | `NkAdjustmentType::NK_AdjustmentType_Invert` | enum value |
| `NkAdjustmentType::LevelsRGB` | `NkAdjustmentType::NK_AdjustmentType_Levels_RGB` | enum value |
| `NkAdjustmentType::Posterize` | `NkAdjustmentType::NK_AdjustmentType_Posterize` | enum value |
| `NkAdjustmentType::Sharpen` | `NkAdjustmentType::NK_AdjustmentType_Sharpen` | enum value |
| `NkAdjustmentType::Threshold` | `NkAdjustmentType::NK_AdjustmentType_Threshold` | enum value |
| `NkAdjustmentType::Vibrance` | `NkAdjustmentType::NK_AdjustmentType_Vibrance` | enum value |
| `NkApplicationPhase::Focus` | `NkApplicationPhase::NK_ApplicationPhase_Focus` | enum value |
| `NkApplicationPhase::Pause` | `NkApplicationPhase::NK_ApplicationPhase_Pause` | enum value |
| `NkApplicationPhase::Quit` | `NkApplicationPhase::NK_ApplicationPhase_Quit` | enum value |
| `NkArbreCuitGenre::NK_ARBRE_CUIT_GENRE_BOIS` | `NkBakedTreeKind::NK_BAKED_TREE_KIND_WOOD` | enum value |
| `NkArbreCuitGenre::NK_ARBRE_CUIT_GENRE_FEUILLAGE` | `NkBakedTreeKind::NK_BAKED_TREE_KIND_FOLIAGE` | enum value |
| `NkArbreCuitGenre::NK_ARBRE_CUIT_GENRE_FLEURS` | `NkBakedTreeKind::NK_BAKED_TREE_KIND_FLOWERS` | enum value |
| `NkArbreCuitGenre::NK_ARBRE_CUIT_GENRE_FRUITS` | `NkBakedTreeKind::NK_BAKED_TREE_KIND_FRUITS` | enum value |
| `NkArbreCuitGenre::NK_ARBRE_CUIT_GENRE_IMPOSTEUR` | `NkBakedTreeKind::NK_BAKED_TREE_KIND_IMPOSTOR` | enum value |
| `NkArbreCuitTex::NK_ARBRE_CUIT_TEX_ECORCE` | `NkBakedTreeTex::NK_BAKED_TREE_TEX_BARK` | enum value |
| `NkArbreCuitTex::NK_ARBRE_CUIT_TEX_ECORCE_NORMALE` | `NkBakedTreeTex::NK_BAKED_TREE_TEX_BARK_NORMAL` | enum value |
| `NkArbreCuitTex::NK_ARBRE_CUIT_TEX_FEUILLES` | `NkBakedTreeTex::NK_BAKED_TREE_TEX_LEAVES` | enum value |
| `NkArbreCuitTex::NK_ARBRE_CUIT_TEX_IMPOSTEUR` | `NkBakedTreeTex::NK_BAKED_TREE_TEX_IMPOSTOR` | enum value |
| `NkAudioRolloff::Custom` | `NkAudioRolloff::NK_AudioRolloff_Custom` | enum value |
| `NkAudioRolloff::Linear` | `NkAudioRolloff::NK_AudioRolloff_Linear` | enum value |
| `NkAudioRolloff::Logarithmic` | `NkAudioRolloff::NK_AudioRolloff_Logarithmic` | enum value |
| `NkBehaviourCallback::kBehaviourCallbackCount` | `NkBehaviourCallback::NK_BehaviourCallback_Count` | enum value |
| `NkBehaviourCallback::kOnApplicationFocus` | `NkBehaviourCallback::NK_BehaviourCallback_On_Application_Focus` | enum value |
| `NkBehaviourCallback::kOnApplicationPause` | `NkBehaviourCallback::NK_BehaviourCallback_On_Application_Pause` | enum value |
| `NkBehaviourCallback::kOnApplicationQuit` | `NkBehaviourCallback::NK_BehaviourCallback_On_Application_Quit` | enum value |
| `NkBehaviourCallback::kOnAwake` | `NkBehaviourCallback::NK_BehaviourCallback_On_Awake` | enum value |
| `NkBehaviourCallback::kOnBecameInvisible` | `NkBehaviourCallback::NK_BehaviourCallback_On_Became_Invisible` | enum value |
| `NkBehaviourCallback::kOnBecameVisible` | `NkBehaviourCallback::NK_BehaviourCallback_On_Became_Visible` | enum value |
| `NkBehaviourCallback::kOnCollisionEnter` | `NkBehaviourCallback::NK_BehaviourCallback_On_Collision_Enter` | enum value |
| `NkBehaviourCallback::kOnCollisionExit` | `NkBehaviourCallback::NK_BehaviourCallback_On_Collision_Exit` | enum value |
| `NkBehaviourCallback::kOnCollisionStay` | `NkBehaviourCallback::NK_BehaviourCallback_On_Collision_Stay` | enum value |
| `NkBehaviourCallback::kOnDestroy` | `NkBehaviourCallback::NK_BehaviourCallback_On_Destroy` | enum value |
| `NkBehaviourCallback::kOnDisable` | `NkBehaviourCallback::NK_BehaviourCallback_On_Disable` | enum value |
| `NkBehaviourCallback::kOnDrawHUD` | `NkBehaviourCallback::NK_BehaviourCallback_On_Draw_HUD` | enum value |
| `NkBehaviourCallback::kOnEnable` | `NkBehaviourCallback::NK_BehaviourCallback_On_Enable` | enum value |
| `NkBehaviourCallback::kOnFixedUpdate` | `NkBehaviourCallback::NK_BehaviourCallback_On_Fixed_Update` | enum value |
| `NkBehaviourCallback::kOnLateUpdate` | `NkBehaviourCallback::NK_BehaviourCallback_On_Late_Update` | enum value |
| `NkBehaviourCallback::kOnMouseDown` | `NkBehaviourCallback::NK_BehaviourCallback_On_Mouse_Down` | enum value |
| `NkBehaviourCallback::kOnMouseDrag` | `NkBehaviourCallback::NK_BehaviourCallback_On_Mouse_Drag` | enum value |
| `NkBehaviourCallback::kOnMouseEnter` | `NkBehaviourCallback::NK_BehaviourCallback_On_Mouse_Enter` | enum value |
| `NkBehaviourCallback::kOnMouseExit` | `NkBehaviourCallback::NK_BehaviourCallback_On_Mouse_Exit` | enum value |
| `NkBehaviourCallback::kOnMouseOver` | `NkBehaviourCallback::NK_BehaviourCallback_On_Mouse_Over` | enum value |
| `NkBehaviourCallback::kOnMouseUp` | `NkBehaviourCallback::NK_BehaviourCallback_On_Mouse_Up` | enum value |
| `NkBehaviourCallback::kOnMouseUpAsButton` | `NkBehaviourCallback::NK_BehaviourCallback_On_Mouse_Up_As_Button` | enum value |
| `NkBehaviourCallback::kOnPossess` | `NkBehaviourCallback::NK_BehaviourCallback_On_Possess` | enum value |
| `NkBehaviourCallback::kOnPossessedBy` | `NkBehaviourCallback::NK_BehaviourCallback_On_Possessed_By` | enum value |
| `NkBehaviourCallback::kOnSetupPlayerInput` | `NkBehaviourCallback::NK_BehaviourCallback_On_Setup_Player_Input` | enum value |
| `NkBehaviourCallback::kOnStart` | `NkBehaviourCallback::NK_BehaviourCallback_On_Start` | enum value |
| `NkBehaviourCallback::kOnTakeDamage` | `NkBehaviourCallback::NK_BehaviourCallback_On_Take_Damage` | enum value |
| `NkBehaviourCallback::kOnTriggerEnter` | `NkBehaviourCallback::NK_BehaviourCallback_On_Trigger_Enter` | enum value |
| `NkBehaviourCallback::kOnTriggerExit` | `NkBehaviourCallback::NK_BehaviourCallback_On_Trigger_Exit` | enum value |
| `NkBehaviourCallback::kOnTriggerStay` | `NkBehaviourCallback::NK_BehaviourCallback_On_Trigger_Stay` | enum value |
| `NkBehaviourCallback::kOnUnPossess` | `NkBehaviourCallback::NK_BehaviourCallback_On_Unpossess` | enum value |
| `NkBehaviourCallback::kOnUnPossessed` | `NkBehaviourCallback::NK_BehaviourCallback_On_Unpossessed` | enum value |
| `NkBehaviourCallback::kOnUpdate` | `NkBehaviourCallback::NK_BehaviourCallback_On_Update` | enum value |
| `NkBillboardMode::FullFacing` | `NkBillboardMode::NK_BillboardMode_Full_Facing` | enum value |
| `NkBillboardMode::Horizontal` | `NkBillboardMode::NK_BillboardMode_Horizontal` | enum value |
| `NkBillboardMode::VerticalOnly` | `NkBillboardMode::NK_BillboardMode_Vertical_Only` | enum value |
| `NkBlendMode::Additive` | `NkBlendMode::NK_BlendMode_Additive` | enum value |
| `NkBlendMode::AlphaBlend` | `NkBlendMode::NK_BlendMode_Alpha_Blend` | enum value |
| `NkBlendMode::Color` | `NkBlendMode::NK_BlendMode_Color` | enum value |
| `NkBlendMode::ColorBurn` | `NkBlendMode::NK_BlendMode_Color_Burn` | enum value |
| `NkBlendMode::ColorDodge` | `NkBlendMode::NK_BlendMode_Color_Dodge` | enum value |
| `NkBlendMode::COUNT` | `NkBlendMode::NK_BlendMode_Count` | enum value |
| `NkBlendMode::Darken` | `NkBlendMode::NK_BlendMode_Darken` | enum value |
| `NkBlendMode::DarkerColor` | `NkBlendMode::NK_BlendMode_Darker_Color` | enum value |
| `NkBlendMode::Difference` | `NkBlendMode::NK_BlendMode_Difference` | enum value |
| `NkBlendMode::Dissolve` | `NkBlendMode::NK_BlendMode_Dissolve` | enum value |
| `NkBlendMode::Divide` | `NkBlendMode::NK_BlendMode_Divide` | enum value |
| `NkBlendMode::Erase` | `NkBlendMode::NK_BlendMode_Erase` | enum value |
| `NkBlendMode::Exclusion` | `NkBlendMode::NK_BlendMode_Exclusion` | enum value |
| `NkBlendMode::HardLight` | `NkBlendMode::NK_BlendMode_Hard_Light` | enum value |
| `NkBlendMode::HardMix` | `NkBlendMode::NK_BlendMode_Hard_Mix` | enum value |
| `NkBlendMode::Hue` | `NkBlendMode::NK_BlendMode_Hue` | enum value |
| `NkBlendMode::Lighten` | `NkBlendMode::NK_BlendMode_Lighten` | enum value |
| `NkBlendMode::LighterColor` | `NkBlendMode::NK_BlendMode_Lighter_Color` | enum value |
| `NkBlendMode::LinearBurn` | `NkBlendMode::NK_BlendMode_Linear_Burn` | enum value |
| `NkBlendMode::LinearDodge` | `NkBlendMode::NK_BlendMode_Linear_Dodge` | enum value |
| `NkBlendMode::LinearLight` | `NkBlendMode::NK_BlendMode_Linear_Light` | enum value |
| `NkBlendMode::Luminosity` | `NkBlendMode::NK_BlendMode_Luminosity` | enum value |
| `NkBlendMode::Multiply` | `NkBlendMode::NK_BlendMode_Multiply` | enum value |
| `NkBlendMode::Normal` | `NkBlendMode::NK_BlendMode_Normal` | enum value |
| `NkBlendMode::Opaque` | `NkBlendMode::NK_BlendMode_Opaque` | enum value |
| `NkBlendMode::Overlay` | `NkBlendMode::NK_BlendMode_Overlay` | enum value |
| `NkBlendMode::PinLight` | `NkBlendMode::NK_BlendMode_Pin_Light` | enum value |
| `NkBlendMode::PremultAlpha` | `NkBlendMode::NK_BlendMode_Premult_Alpha` | enum value |
| `NkBlendMode::Saturation` | `NkBlendMode::NK_BlendMode_Saturation` | enum value |
| `NkBlendMode::Screen` | `NkBlendMode::NK_BlendMode_Screen` | enum value |
| `NkBlendMode::SoftLight` | `NkBlendMode::NK_BlendMode_Soft_Light` | enum value |
| `NkBlendMode::Subtract` | `NkBlendMode::NK_BlendMode_Subtract` | enum value |
| `NkBlendMode::VividLight` | `NkBlendMode::NK_BlendMode_Vivid_Light` | enum value |
| `NkBodyType::Dynamic` | `NkBodyType::NK_BodyType_Dynamic` | enum value |
| `NkBodyType::Kinematic` | `NkBodyType::NK_BodyType_Kinematic` | enum value |
| `NkBodyType::Static` | `NkBodyType::NK_BodyType_Static` | enum value |
| `NkButtonTransition::Animation` | `NkButtonTransition::NK_ButtonTransition_Animation` | enum value |
| `NkButtonTransition::ColorTint` | `NkButtonTransition::NK_ButtonTransition_Color_Tint` | enum value |
| `NkButtonTransition::None` | `NkButtonTransition::NK_ButtonTransition_None` | enum value |
| `NkButtonTransition::SpriteSwap` | `NkButtonTransition::NK_ButtonTransition_Sprite_Swap` | enum value |
| `NkCameraProjection::Orthographic` | `NkCameraProjection::NK_CameraProjection_Orthographic` | enum value |
| `NkCameraProjection::Perspective` | `NkCameraProjection::NK_CameraProjection_Perspective` | enum value |
| `NkCanvasMode::CameraSpace` | `NkCanvasMode::NK_CanvasMode_Camera_Space` | enum value |
| `NkCanvasMode::ScreenSpace` | `NkCanvasMode::NK_CanvasMode_Screen_Space` | enum value |
| `NkCanvasMode::WorldSpace` | `NkCanvasMode::NK_CanvasMode_World_Space` | enum value |
| `NkCapsuleDirection2D::Horizontal` | `NkCapsuleDirection2D::NK_CapsuleDirection2D_Horizontal` | enum value |
| `NkCapsuleDirection2D::Vertical` | `NkCapsuleDirection2D::NK_CapsuleDirection2D_Vertical` | enum value |
| `NkCapsuleDirection3D::X` | `NkCapsuleDirection3D::NK_CapsuleDirection3D_X` | enum value |
| `NkCapsuleDirection3D::Y` | `NkCapsuleDirection3D::NK_CapsuleDirection3D_Y` | enum value |
| `NkCapsuleDirection3D::Z` | `NkCapsuleDirection3D::NK_CapsuleDirection3D_Z` | enum value |
| `NkCellulesSystem::Etat::Absente` | `NkCellSystem::State::Absent` | enum value |
| `NkCellulesSystem::Etat::Chargee` | `NkCellSystem::State::Loaded` | enum value |
| `NkCellulesSystem::Etat::Demandee` | `NkCellSystem::State::Requested` | enum value |
| `NkCellulesSystem::Etat::EnCreation` | `NkCellSystem::State::Creating` | enum value |
| `NkCellulesSystem::Etat::EnDestruction` | `NkCellSystem::State::Destroying` | enum value |
| `NkCellulesSystem::Etat::Illisible` | `NkCellSystem::State::Unreadable` | enum value |
| `NkClearMode::Color` | `NkClearMode::NK_ClearMode_Color` | enum value |
| `NkClearMode::DepthOnly` | `NkClearMode::NK_ClearMode_Depth_Only` | enum value |
| `NkClearMode::None` | `NkClearMode::NK_ClearMode_None` | enum value |
| `NkClearMode::SkyboxOrColor` | `NkClearMode::NK_ClearMode_Skybox_Or_Color` | enum value |
| `NkCollider2DShape::Box` | `NkCollider2DShape::NK_Collider2DShape_Box` | enum value |
| `NkCollider2DShape::Capsule` | `NkCollider2DShape::NK_Collider2DShape_Capsule` | enum value |
| `NkCollider2DShape::Chain` | `NkCollider2DShape::NK_Collider2DShape_Chain` | enum value |
| `NkCollider2DShape::Circle` | `NkCollider2DShape::NK_Collider2DShape_Circle` | enum value |
| `NkCollider2DShape::Edge` | `NkCollider2DShape::NK_Collider2DShape_Edge` | enum value |
| `NkCollider2DShape::Polygon` | `NkCollider2DShape::NK_Collider2DShape_Polygon` | enum value |
| `NkCollider3DShape::Box` | `NkCollider3DShape::NK_Collider3DShape_Box` | enum value |
| `NkCollider3DShape::Capsule` | `NkCollider3DShape::NK_Collider3DShape_Capsule` | enum value |
| `NkCollider3DShape::ConvexMesh` | `NkCollider3DShape::NK_Collider3DShape_Convex_Mesh` | enum value |
| `NkCollider3DShape::Cylinder` | `NkCollider3DShape::NK_Collider3DShape_Cylinder` | enum value |
| `NkCollider3DShape::Sphere` | `NkCollider3DShape::NK_Collider3DShape_Sphere` | enum value |
| `NkCollider3DShape::Terrain` | `NkCollider3DShape::NK_Collider3DShape_Terrain` | enum value |
| `NkCollider3DShape::TriangleMesh` | `NkCollider3DShape::NK_Collider3DShape_Triangle_Mesh` | enum value |
| `NkCollisionDetection::Continuous` | `NkCollisionDetection::NK_CollisionDetection_Continuous` | enum value |
| `NkCollisionDetection::ContinuousDynamic` | `NkCollisionDetection::NK_CollisionDetection_Continuous_Dynamic` | enum value |
| `NkCollisionDetection::Discrete` | `NkCollisionDetection::NK_CollisionDetection_Discrete` | enum value |
| `NkColorSpace::CMYK` | `NkColorSpace::NK_ColorSpace_Cmyk` | enum value |
| `NkColorSpace::HSL` | `NkColorSpace::NK_ColorSpace_HSL` | enum value |
| `NkColorSpace::HSV` | `NkColorSpace::NK_ColorSpace_HSV` | enum value |
| `NkColorSpace::LAB` | `NkColorSpace::NK_ColorSpace_Lab` | enum value |
| `NkColorSpace::LCH` | `NkColorSpace::NK_ColorSpace_Lch` | enum value |
| `NkColorSpace::LinearRGB` | `NkColorSpace::NK_ColorSpace_Linear_RGB` | enum value |
| `NkColorSpace::OKLab` | `NkColorSpace::NK_ColorSpace_OK_Lab` | enum value |
| `NkColorSpace::OKLch` | `NkColorSpace::NK_ColorSpace_OK_Lch` | enum value |
| `NkColorSpace::sRGB` | `NkColorSpace::NK_ColorSpace_SRGB` | enum value |
| `NkColorSpace::XYZ` | `NkColorSpace::NK_ColorSpace_XYZ` | enum value |
| `NkConstraintType::ChildOf` | `NkConstraintType::NK_ConstraintType_Child_Of` | enum value |
| `NkConstraintType::ClampTo` | `NkConstraintType::NK_ConstraintType_Clamp_To` | enum value |
| `NkConstraintType::CopyLocation` | `NkConstraintType::NK_ConstraintType_Copy_Location` | enum value |
| `NkConstraintType::CopyRotation` | `NkConstraintType::NK_ConstraintType_Copy_Rotation` | enum value |
| `NkConstraintType::CopyScale` | `NkConstraintType::NK_ConstraintType_Copy_Scale` | enum value |
| `NkConstraintType::CopyTransform` | `NkConstraintType::NK_ConstraintType_Copy_Transform` | enum value |
| `NkConstraintType::Floor` | `NkConstraintType::NK_ConstraintType_Floor` | enum value |
| `NkConstraintType::LimitLocation` | `NkConstraintType::NK_ConstraintType_Limit_Location` | enum value |
| `NkConstraintType::LimitRotation` | `NkConstraintType::NK_ConstraintType_Limit_Rotation` | enum value |
| `NkConstraintType::LimitScale` | `NkConstraintType::NK_ConstraintType_Limit_Scale` | enum value |
| `NkConstraintType::LookAt` | `NkConstraintType::NK_ConstraintType_Look_At` | enum value |
| `NkConstraintType::StretchTo` | `NkConstraintType::NK_ConstraintType_Stretch_To` | enum value |
| `NkConstraintType::TrackTo` | `NkConstraintType::NK_ConstraintType_Track_To` | enum value |
| `NkContactPhase::Enter` | `NkContactPhase::NK_ContactPhase_Enter` | enum value |
| `NkContactPhase::Exit` | `NkContactPhase::NK_ContactPhase_Exit` | enum value |
| `NkContactPhase::Stay` | `NkContactPhase::NK_ContactPhase_Stay` | enum value |
| `NkControllerKind::AI` | `NkControllerKind::NK_ControllerKind_AI` | enum value |
| `NkControllerKind::Player` | `NkControllerKind::NK_ControllerKind_Player` | enum value |
| `NkCutType::Blend` | `NkCutType::NK_CutType_Blend` | enum value |
| `NkCutType::Cut` | `NkCutType::NK_CutType_Cut` | enum value |
| `NkCutType::Wipe` | `NkCutType::NK_CutType_Wipe` | enum value |
| `NkDebugShape::NK_BOX` | `NkDebugShape::NK_DebugShape_Box` | enum value |
| `NkDebugShape::NK_LINE` | `NkDebugShape::NK_DebugShape_Line` | enum value |
| `NkDebugShape::NK_SPHERE` | `NkDebugShape::NK_DebugShape_Sphere` | enum value |
| `NkEase::BackIn` | `NkEase::NK_Ease_Back_In` | enum value |
| `NkEase::BackInOut` | `NkEase::NK_Ease_Back_In_Out` | enum value |
| `NkEase::BackOut` | `NkEase::NK_Ease_Back_Out` | enum value |
| `NkEase::BounceIn` | `NkEase::NK_Ease_Bounce_In` | enum value |
| `NkEase::BounceInOut` | `NkEase::NK_Ease_Bounce_In_Out` | enum value |
| `NkEase::BounceOut` | `NkEase::NK_Ease_Bounce_Out` | enum value |
| `NkEase::CircIn` | `NkEase::NK_Ease_Circ_In` | enum value |
| `NkEase::CircInOut` | `NkEase::NK_Ease_Circ_In_Out` | enum value |
| `NkEase::CircOut` | `NkEase::NK_Ease_Circ_Out` | enum value |
| `NkEase::CubicIn` | `NkEase::NK_Ease_Cubic_In` | enum value |
| `NkEase::CubicInOut` | `NkEase::NK_Ease_Cubic_In_Out` | enum value |
| `NkEase::CubicOut` | `NkEase::NK_Ease_Cubic_Out` | enum value |
| `NkEase::Custom` | `NkEase::NK_Ease_Custom` | enum value |
| `NkEase::ElasticIn` | `NkEase::NK_Ease_Elastic_In` | enum value |
| `NkEase::ElasticInOut` | `NkEase::NK_Ease_Elastic_In_Out` | enum value |
| `NkEase::ElasticOut` | `NkEase::NK_Ease_Elastic_Out` | enum value |
| `NkEase::ExpoIn` | `NkEase::NK_Ease_Expo_In` | enum value |
| `NkEase::ExpoInOut` | `NkEase::NK_Ease_Expo_In_Out` | enum value |
| `NkEase::ExpoOut` | `NkEase::NK_Ease_Expo_Out` | enum value |
| `NkEase::Linear` | `NkEase::NK_Ease_Linear` | enum value |
| `NkEase::QuadIn` | `NkEase::NK_Ease_Quad_In` | enum value |
| `NkEase::QuadInOut` | `NkEase::NK_Ease_Quad_In_Out` | enum value |
| `NkEase::QuadOut` | `NkEase::NK_Ease_Quad_Out` | enum value |
| `NkEase::QuartIn` | `NkEase::NK_Ease_Quart_In` | enum value |
| `NkEase::QuartInOut` | `NkEase::NK_Ease_Quart_In_Out` | enum value |
| `NkEase::QuartOut` | `NkEase::NK_Ease_Quart_Out` | enum value |
| `NkEase::QuintIn` | `NkEase::NK_Ease_Quint_In` | enum value |
| `NkEase::QuintInOut` | `NkEase::NK_Ease_Quint_In_Out` | enum value |
| `NkEase::QuintOut` | `NkEase::NK_Ease_Quint_Out` | enum value |
| `NkEase::SineIn` | `NkEase::NK_Ease_Sine_In` | enum value |
| `NkEase::SineInOut` | `NkEase::NK_Ease_Sine_In_Out` | enum value |
| `NkEase::SineOut` | `NkEase::NK_Ease_Sine_Out` | enum value |
| `NkFACS::AU01_InnerBrowRaise` | `NkFACS::NK_FACS_AU01_Inner_Brow_Raise` | enum value |
| `NkFACS::AU02_OuterBrowRaise` | `NkFACS::NK_FACS_AU02_Outer_Brow_Raise` | enum value |
| `NkFACS::AU04_BrowLowerer` | `NkFACS::NK_FACS_AU04_Brow_Lowerer` | enum value |
| `NkFACS::AU05_UpperLidRaiser` | `NkFACS::NK_FACS_AU05_Upper_Lid_Raiser` | enum value |
| `NkFACS::AU06_CheekRaiser` | `NkFACS::NK_FACS_AU06_Cheek_Raiser` | enum value |
| `NkFACS::AU07_LidTightener` | `NkFACS::NK_FACS_AU07_Lid_Tightener` | enum value |
| `NkFACS::AU09_NoseWrinkler` | `NkFACS::NK_FACS_AU09_Nose_Wrinkler` | enum value |
| `NkFACS::AU10_UpperLipRaiser` | `NkFACS::NK_FACS_AU10_Upper_Lip_Raiser` | enum value |
| `NkFACS::AU11_NasalabialDeepener` | `NkFACS::NK_FACS_AU11_Nasalabial_Deepener` | enum value |
| `NkFACS::AU12_LipCornerPullerL` | `NkFACS::NK_FACS_AU12_Lip_Corner_Puller_L` | enum value |
| `NkFACS::AU12_LipCornerPullerR` | `NkFACS::NK_FACS_AU12_Lip_Corner_Puller_R` | enum value |
| `NkFACS::AU13_CheekPuffer` | `NkFACS::NK_FACS_AU13_Cheek_Puffer` | enum value |
| `NkFACS::AU14_DimplerL` | `NkFACS::NK_FACS_AU14_Dimpler_L` | enum value |
| `NkFACS::AU14_DimplerR` | `NkFACS::NK_FACS_AU14_Dimpler_R` | enum value |
| `NkFACS::AU15_LipCornerDepressorL` | `NkFACS::NK_FACS_AU15_Lip_Corner_Depressor_L` | enum value |
| `NkFACS::AU15_LipCornerDepressorR` | `NkFACS::NK_FACS_AU15_Lip_Corner_Depressor_R` | enum value |
| `NkFACS::AU16_LowerLipDepressor` | `NkFACS::NK_FACS_AU16_Lower_Lip_Depressor` | enum value |
| `NkFACS::AU17_ChinRaiser` | `NkFACS::NK_FACS_AU17_Chin_Raiser` | enum value |
| `NkFACS::AU18_LipPuckerer` | `NkFACS::NK_FACS_AU18_Lip_Puckerer` | enum value |
| `NkFACS::AU20_LipStretcher` | `NkFACS::NK_FACS_AU20_Lip_Stretcher` | enum value |
| `NkFACS::AU22_LipFunneler` | `NkFACS::NK_FACS_AU22_Lip_Funneler` | enum value |
| `NkFACS::AU23_LipTightener` | `NkFACS::NK_FACS_AU23_Lip_Tightener` | enum value |
| `NkFACS::AU24_LipPressor` | `NkFACS::NK_FACS_AU24_Lip_Pressor` | enum value |
| `NkFACS::AU25_LipsParting` | `NkFACS::NK_FACS_AU25_Lips_Parting` | enum value |
| `NkFACS::AU26_JawDrop` | `NkFACS::NK_FACS_AU26_Jaw_Drop` | enum value |
| `NkFACS::AU27_MouthStretch` | `NkFACS::NK_FACS_AU27_Mouth_Stretch` | enum value |
| `NkFACS::AU28_LipSucker` | `NkFACS::NK_FACS_AU28_Lip_Sucker` | enum value |
| `NkFACS::AU38_NostrilDilator` | `NkFACS::NK_FACS_AU38_Nostril_Dilator` | enum value |
| `NkFACS::AU39_NostrilCompressor` | `NkFACS::NK_FACS_AU39_Nostril_Compressor` | enum value |
| `NkFACS::AU43_EyeClose` | `NkFACS::NK_FACS_AU43_Eye_Close` | enum value |
| `NkFACS::AU45_Blink` | `NkFACS::NK_FACS_AU45_Blink` | enum value |
| `NkFACS::AU46_WinkL` | `NkFACS::NK_FACS_AU46_Wink_L` | enum value |
| `NkFACS::AU46_WinkR` | `NkFACS::NK_FACS_AU46_Wink_R` | enum value |
| `NkFACS::AU_PROC_BreathCycle` | `NkFACS::NK_FACS_Au_Proc_Breath_Cycle` | enum value |
| `NkFACS::AU_PROC_EyeDirection` | `NkFACS::NK_FACS_Au_Proc_Eye_Direction` | enum value |
| `NkFACS::AU_PROC_HeadRotation` | `NkFACS::NK_FACS_Au_Proc_Head_Rotation` | enum value |
| `NkFACS::AU_PROC_MicroSaccade` | `NkFACS::NK_FACS_Au_Proc_Micro_Saccade` | enum value |
| `NkFACS::FACS_COUNT` | `NkFACS::NK_FACS_Count` | enum value |
| `NkFACS::VIS_Aa` | `NkFACS::NK_FACS_Vis_Aa` | enum value |
| `NkFACS::VIS_Ch` | `NkFACS::NK_FACS_Vis_Ch` | enum value |
| `NkFACS::VIS_Ee` | `NkFACS::NK_FACS_Vis_Ee` | enum value |
| `NkFACS::VIS_Ff` | `NkFACS::NK_FACS_Vis_Ff` | enum value |
| `NkFACS::VIS_Mm` | `NkFACS::NK_FACS_Vis_Mm` | enum value |
| `NkFACS::VIS_Oh` | `NkFACS::NK_FACS_Vis_Oh` | enum value |
| `NkFACS::VIS_Oo` | `NkFACS::NK_FACS_Vis_Oo` | enum value |
| `NkFACS::VIS_Rest` | `NkFACS::NK_FACS_Vis_Rest` | enum value |
| `NkFACS::VIS_Rr` | `NkFACS::NK_FACS_Vis_Rr` | enum value |
| `NkFACS::VIS_Ss` | `NkFACS::NK_FACS_Vis_Ss` | enum value |
| `NkFACS::VIS_Th` | `NkFACS::NK_FACS_Vis_Th` | enum value |
| `NkFACS::VIS_Ww` | `NkFACS::NK_FACS_Vis_Ww` | enum value |
| `NkFeuillageNoge::Ancien` | `NkNogeFoliage::Old` | enum value |
| `NkFeuillageNoge::DiagLumiere` | `NkNogeFoliage::DiagLight` | enum value |
| `NkFeuillageNoge::DiagOmbre` | `NkNogeFoliage::DiagShadow` | enum value |
| `NkFeuillageNoge::Hache` | `NkNogeFoliage::Hashed` | enum value |
| `NkFeuillageNoge::Masque` | `NkNogeFoliage::Mask` | enum value |
| `NkFieldType::AssetPath` | `NkFieldType::NK_FieldType_Asset_Path` | enum value |
| `NkFieldType::Bool` | `NkFieldType::NK_FieldType_Bool` | enum value |
| `NkFieldType::Color` | `NkFieldType::NK_FieldType_Color` | enum value |
| `NkFieldType::Enum` | `NkFieldType::NK_FieldType_Enum` | enum value |
| `NkFieldType::Float32` | `NkFieldType::NK_FieldType_Float32` | enum value |
| `NkFieldType::Float64` | `NkFieldType::NK_FieldType_Float64` | enum value |
| `NkFieldType::Int16` | `NkFieldType::NK_FieldType_Int16` | enum value |
| `NkFieldType::Int32` | `NkFieldType::NK_FieldType_Int32` | enum value |
| `NkFieldType::Int64` | `NkFieldType::NK_FieldType_Int64` | enum value |
| `NkFieldType::Int8` | `NkFieldType::NK_FieldType_Int8` | enum value |
| `NkFieldType::Mat4f` | `NkFieldType::NK_FieldType_Mat4` | enum value |
| `NkFieldType::Quatf` | `NkFieldType::NK_FieldType_Quat` | enum value |
| `NkFieldType::String` | `NkFieldType::NK_FieldType_String` | enum value |
| `NkFieldType::StringFixed` | `NkFieldType::NK_FieldType_String_Fixed` | enum value |
| `NkFieldType::UInt16` | `NkFieldType::NK_FieldType_Uint16` | enum value |
| `NkFieldType::UInt32` | `NkFieldType::NK_FieldType_Uint32` | enum value |
| `NkFieldType::UInt64` | `NkFieldType::NK_FieldType_Uint64` | enum value |
| `NkFieldType::UInt8` | `NkFieldType::NK_FieldType_Uint8` | enum value |
| `NkFieldType::Unknown` | `NkFieldType::NK_FieldType_Unknown` | enum value |
| `NkFieldType::Vec2f` | `NkFieldType::NK_FieldType_Vec2` | enum value |
| `NkFieldType::Vec3f` | `NkFieldType::NK_FieldType_Vec3` | enum value |
| `NkFieldType::Vec4f` | `NkFieldType::NK_FieldType_Vec4` | enum value |
| `NkFillMethod::Horizontal` | `NkFillMethod::NK_FillMethod_Horizontal` | enum value |
| `NkFillMethod::Radial180` | `NkFillMethod::NK_FillMethod_Radial_180` | enum value |
| `NkFillMethod::Radial360` | `NkFillMethod::NK_FillMethod_Radial_360` | enum value |
| `NkFillMethod::Radial90` | `NkFillMethod::NK_FillMethod_Radial_90` | enum value |
| `NkFillMethod::Vertical` | `NkFillMethod::NK_FillMethod_Vertical` | enum value |
| `NkFillRule::EvenOdd` | `NkFillRule::NK_FillRule_Even_Odd` | enum value |
| `NkFillRule::NonZero` | `NkFillRule::NK_FillRule_Non_Zero` | enum value |
| `NkFilterType::BoxBlur` | `NkFilterType::NK_FilterType_Box_Blur` | enum value |
| `NkFilterType::BrightnessContrast` | `NkFilterType::NK_FilterType_Brightness_Contrast` | enum value |
| `NkFilterType::ColorBalance` | `NkFilterType::NK_FilterType_Color_Balance` | enum value |
| `NkFilterType::CurvesRGB` | `NkFilterType::NK_FilterType_Curves_RGB` | enum value |
| `NkFilterType::Desaturate` | `NkFilterType::NK_FilterType_Desaturate` | enum value |
| `NkFilterType::Distort` | `NkFilterType::NK_FilterType_Distort` | enum value |
| `NkFilterType::EdgeDetect` | `NkFilterType::NK_FilterType_Edge_Detect` | enum value |
| `NkFilterType::Emboss` | `NkFilterType::NK_FilterType_Emboss` | enum value |
| `NkFilterType::Exposure` | `NkFilterType::NK_FilterType_Exposure` | enum value |
| `NkFilterType::GaussianBlur` | `NkFilterType::NK_FilterType_Gaussian_Blur` | enum value |
| `NkFilterType::HighPass` | `NkFilterType::NK_FilterType_High_Pass` | enum value |
| `NkFilterType::HueSaturation` | `NkFilterType::NK_FilterType_Hue_Saturation` | enum value |
| `NkFilterType::Invert` | `NkFilterType::NK_FilterType_Invert` | enum value |
| `NkFilterType::LevelsRGB` | `NkFilterType::NK_FilterType_Levels_RGB` | enum value |
| `NkFilterType::Liquify` | `NkFilterType::NK_FilterType_Liquify` | enum value |
| `NkFilterType::MotionBlur` | `NkFilterType::NK_FilterType_Motion_Blur` | enum value |
| `NkFilterType::Noise` | `NkFilterType::NK_FilterType_Noise` | enum value |
| `NkFilterType::Posterize` | `NkFilterType::NK_FilterType_Posterize` | enum value |
| `NkFilterType::RadialBlur` | `NkFilterType::NK_FilterType_Radial_Blur` | enum value |
| `NkFilterType::Sharpen` | `NkFilterType::NK_FilterType_Sharpen` | enum value |
| `NkFilterType::Threshold` | `NkFilterType::NK_FilterType_Threshold` | enum value |
| `NkFilterType::UnsharpMask` | `NkFilterType::NK_FilterType_Unsharp_Mask` | enum value |
| `NkFilterType::Vibrance` | `NkFilterType::NK_FilterType_Vibrance` | enum value |
| `NkFilterType::Warp` | `NkFilterType::NK_FilterType_Warp` | enum value |
| `NkHUDCommandKind::Rect` | `NkHUDCommandKind::NK_HUDCommandKind_Rect` | enum value |
| `NkHUDCommandKind::Text` | `NkHUDCommandKind::NK_HUDCommandKind_Text` | enum value |
| `NkImageType::Filled` | `NkImageType::NK_ImageType_Filled` | enum value |
| `NkImageType::Simple` | `NkImageType::NK_ImageType_Simple` | enum value |
| `NkImageType::Sliced` | `NkImageType::NK_ImageType_Sliced` | enum value |
| `NkImageType::Tiled` | `NkImageType::NK_ImageType_Tiled` | enum value |
| `NkInputContentType::Alphanumeric` | `NkInputContentType::NK_InputContentType_Alphanumeric` | enum value |
| `NkInputContentType::Custom` | `NkInputContentType::NK_InputContentType_Custom` | enum value |
| `NkInputContentType::Decimal` | `NkInputContentType::NK_InputContentType_Decimal` | enum value |
| `NkInputContentType::Email` | `NkInputContentType::NK_InputContentType_Email` | enum value |
| `NkInputContentType::Integer` | `NkInputContentType::NK_InputContentType_Integer` | enum value |
| `NkInputContentType::Password` | `NkInputContentType::NK_InputContentType_Password` | enum value |
| `NkInputContentType::Standard` | `NkInputContentType::NK_InputContentType_Standard` | enum value |
| `NkInputEventKind::Axis` | `NkInputEventKind::NK_InputEventKind_Axis` | enum value |
| `NkInputEventKind::Held` | `NkInputEventKind::NK_InputEventKind_Held` | enum value |
| `NkInputEventKind::Pressed` | `NkInputEventKind::NK_InputEventKind_Pressed` | enum value |
| `NkInputEventKind::Released` | `NkInputEventKind::NK_InputEventKind_Released` | enum value |
| `NkInterpolation::Auto` | `NkInterpolation::NK_Interpolation_Auto` | enum value |
| `NkInterpolation::Bezier` | `NkInterpolation::NK_Interpolation_Bezier` | enum value |
| `NkInterpolation::Constant` | `NkInterpolation::NK_Interpolation_Constant` | enum value |
| `NkInterpolation::EaseIn` | `NkInterpolation::NK_Interpolation_Ease_In` | enum value |
| `NkInterpolation::EaseInOut` | `NkInterpolation::NK_Interpolation_Ease_In_Out` | enum value |
| `NkInterpolation::EaseOut` | `NkInterpolation::NK_Interpolation_Ease_Out` | enum value |
| `NkInterpolation::Extrapolate` | `NkInterpolation::NK_Interpolation_Extrapolate` | enum value |
| `NkInterpolation::Interpolate` | `NkInterpolation::NK_Interpolation_Interpolate` | enum value |
| `NkInterpolation::Linear` | `NkInterpolation::NK_Interpolation_Linear` | enum value |
| `NkInterpolation::None` | `NkInterpolation::NK_Interpolation_None` | enum value |
| `NkJoint2DType::Distance` | `NkJoint2DType::NK_Joint2DType_Distance` | enum value |
| `NkJoint2DType::Fixed` | `NkJoint2DType::NK_Joint2DType_Fixed` | enum value |
| `NkJoint2DType::Hinge` | `NkJoint2DType::NK_Joint2DType_Hinge` | enum value |
| `NkJoint2DType::Slider` | `NkJoint2DType::NK_Joint2DType_Slider` | enum value |
| `NkJoint2DType::Spring` | `NkJoint2DType::NK_Joint2DType_Spring` | enum value |
| `NkJoint3DType::BallSocket` | `NkJoint3DType::NK_Joint3DType_Ball_Socket` | enum value |
| `NkJoint3DType::Fixed` | `NkJoint3DType::NK_Joint3DType_Fixed` | enum value |
| `NkJoint3DType::Hinge` | `NkJoint3DType::NK_Joint3DType_Hinge` | enum value |
| `NkJoint3DType::Slider` | `NkJoint3DType::NK_Joint3DType_Slider` | enum value |
| `NkJoint3DType::Spring` | `NkJoint3DType::NK_Joint3DType_Spring` | enum value |
| `NkJoint3DType::Universal` | `NkJoint3DType::NK_Joint3DType_Universal` | enum value |
| `NkLightType::Ambient` | `NkLightType::NK_LightType_Ambient` | enum value |
| `NkLightType::Area` | `NkLightType::NK_LightType_Area` | enum value |
| `NkLightType::Directional` | `NkLightType::NK_LightType_Directional` | enum value |
| `NkLightType::Point` | `NkLightType::NK_LightType_Point` | enum value |
| `NkLightType::Spot` | `NkLightType::NK_LightType_Spot` | enum value |
| `NkMatchState::InProgress` | `NkMatchState::NK_MatchState_In_Progress` | enum value |
| `NkMatchState::WaitingPostMatch` | `NkMatchState::NK_MatchState_Waiting_Post_Match` | enum value |
| `NkMatchState::WaitingToStart` | `NkMatchState::NK_MatchState_Waiting_To_Start` | enum value |
| `NkMaterialMap::Color` | `NkMaterialMap::NK_MaterialMap_Color` | enum value |
| `NkMaterialMap::Count` | `NkMaterialMap::NK_MaterialMap_Count` | enum value |
| `NkMaterialMap::Normal` | `NkMaterialMap::NK_MaterialMap_Normal` | enum value |
| `NkMaterialMap::ORM` | `NkMaterialMap::NK_MaterialMap_Orm` | enum value |
| `NkMeshEditMode::Edge` | `NkMeshEditMode::NK_MeshEditMode_Edge` | enum value |
| `NkMeshEditMode::Face` | `NkMeshEditMode::NK_MeshEditMode_Face` | enum value |
| `NkMeshEditMode::Object` | `NkMeshEditMode::NK_MeshEditMode_Object` | enum value |
| `NkMeshEditMode::Vertex` | `NkMeshEditMode::NK_MeshEditMode_Vertex` | enum value |
| `NkMeshTopology::Lines` | `NkMeshTopology::NK_MeshTopology_Lines` | enum value |
| `NkMeshTopology::Points` | `NkMeshTopology::NK_MeshTopology_Points` | enum value |
| `NkMeshTopology::Quads` | `NkMeshTopology::NK_MeshTopology_Quads` | enum value |
| `NkMeshTopology::Triangles` | `NkMeshTopology::NK_MeshTopology_Triangles` | enum value |
| `NkNavAgentState::Arrived` | `NkNavAgentState::NK_NavAgentState_Arrived` | enum value |
| `NkNavAgentState::Failed` | `NkNavAgentState::NK_NavAgentState_Failed` | enum value |
| `NkNavAgentState::Idle` | `NkNavAgentState::NK_NavAgentState_Idle` | enum value |
| `NkNavAgentState::Moving` | `NkNavAgentState::NK_NavAgentState_Moving` | enum value |
| `NkNavAgentState::Pathing` | `NkNavAgentState::NK_NavAgentState_Pathing` | enum value |
| `NkNogeFoliage::DiagAlbedo` | `NkNogeFoliage::NK_NogeFoliage_Diag_Albedo` | enum value |
| `NkNogeFoliage::DiagLight` | `NkNogeFoliage::NK_NogeFoliage_Diag_Light` | enum value |
| `NkNogeFoliage::DiagShadow` | `NkNogeFoliage::NK_NogeFoliage_Diag_Shadow` | enum value |
| `NkNogeFoliage::Hashed` | `NkNogeFoliage::NK_NogeFoliage_Hashed` | enum value |
| `NkNogeFoliage::Mask` | `NkNogeFoliage::NK_NogeFoliage_Mask` | enum value |
| `NkNogeFoliage::Noge` | `NkNogeFoliage::NK_NogeFoliage_Noge` | enum value |
| `NkNogeFoliage::Old` | `NkNogeFoliage::NK_NogeFoliage_Old` | enum value |
| `NkNogeShadows::AdjustedToCarriers` | `NkNogeShadows::NK_NogeShadows_Adjusted_To_Carriers` | enum value |
| `NkNogeShadows::Covering` | `NkNogeShadows::NK_NogeShadows_Covering` | enum value |
| `NkNogeShadows::Fixes` | `NkNogeShadows::NK_NogeShadows_Fixed` | enum value |
| `NkNogeShadows::Stable` | `NkNogeShadows::NK_NogeShadows_Stable` | enum value |
| `NkNogeSort::Field` | `NkNogeSort::NK_NogeSort_Field` | enum value |
| `NkNogeSort::None` | `NkNogeSort::NK_NogeSort_None` | enum value |
| `NkNogeSort::Shadow` | `NkNogeSort::NK_NogeSort_Shadow` | enum value |
| `NkOmbresNoge::AjusteesAuxPorteurs` | `NkNogeShadows::AdjustedToCarriers` | enum value |
| `NkOmbresNoge::Couvrantes` | `NkNogeShadows::Covering` | enum value |
| `NkOmbresNoge::Stables` | `NkNogeShadows::Stable` | enum value |
| `NkOverflow::Hidden` | `NkOverflow::NK_Overflow_Hidden` | enum value |
| `NkOverflow::Scroll` | `NkOverflow::NK_Overflow_Scroll` | enum value |
| `NkOverflow::Truncate` | `NkOverflow::NK_Overflow_Truncate` | enum value |
| `NkOverflow::Visible` | `NkOverflow::NK_Overflow_Visible` | enum value |
| `NkPathCmdType::ArcTo` | `NkPathCmdType::NK_PathCmdType_Arc_To` | enum value |
| `NkPathCmdType::Close` | `NkPathCmdType::NK_PathCmdType_Close` | enum value |
| `NkPathCmdType::CubicTo` | `NkPathCmdType::NK_PathCmdType_Cubic_To` | enum value |
| `NkPathCmdType::LineTo` | `NkPathCmdType::NK_PathCmdType_Line_To` | enum value |
| `NkPathCmdType::MoveTo` | `NkPathCmdType::NK_PathCmdType_Move_To` | enum value |
| `NkPathCmdType::QuadTo` | `NkPathCmdType::NK_PathCmdType_Quad_To` | enum value |
| `NkPhysicalCameraType::Capture` | `NkPhysicalCameraType::NK_PhysicalCameraType_Capture` | enum value |
| `NkPhysicalCameraType::Depth` | `NkPhysicalCameraType::NK_PhysicalCameraType_Depth` | enum value |
| `NkPhysicalCameraType::DSLR` | `NkPhysicalCameraType::NK_PhysicalCameraType_Dslr` | enum value |
| `NkPhysicalCameraType::IPCamera` | `NkPhysicalCameraType::NK_PhysicalCameraType_IP_Camera` | enum value |
| `NkPhysicalCameraType::Smartphone` | `NkPhysicalCameraType::NK_PhysicalCameraType_Smartphone` | enum value |
| `NkPhysicalCameraType::Stereo` | `NkPhysicalCameraType::NK_PhysicalCameraType_Stereo` | enum value |
| `NkPhysicalCameraType::Thermal` | `NkPhysicalCameraType::NK_PhysicalCameraType_Thermal` | enum value |
| `NkPhysicalCameraType::Virtual` | `NkPhysicalCameraType::NK_PhysicalCameraType_Virtual` | enum value |
| `NkPhysicalCameraType::Webcam` | `NkPhysicalCameraType::NK_PhysicalCameraType_Webcam` | enum value |
| `NkPinDirection::Input` | `NkPinDirection::NK_PinDirection_Input` | enum value |
| `NkPinDirection::Output` | `NkPinDirection::NK_PinDirection_Output` | enum value |
| `NkPinPrimitiveType::Bool` | `NkPinPrimitiveType::NK_PinPrimitiveType_Bool` | enum value |
| `NkPinPrimitiveType::EntityId` | `NkPinPrimitiveType::NK_PinPrimitiveType_Entity_ID` | enum value |
| `NkPinPrimitiveType::Exec` | `NkPinPrimitiveType::NK_PinPrimitiveType_Exec` | enum value |
| `NkPinPrimitiveType::Float` | `NkPinPrimitiveType::NK_PinPrimitiveType_Float` | enum value |
| `NkPinPrimitiveType::GameObject` | `NkPinPrimitiveType::NK_PinPrimitiveType_Game_Object` | enum value |
| `NkPinPrimitiveType::Int` | `NkPinPrimitiveType::NK_PinPrimitiveType_Int` | enum value |
| `NkPinPrimitiveType::None` | `NkPinPrimitiveType::NK_PinPrimitiveType_None` | enum value |
| `NkPinPrimitiveType::String` | `NkPinPrimitiveType::NK_PinPrimitiveType_String` | enum value |
| `NkPinPrimitiveType::Vec2` | `NkPinPrimitiveType::NK_PinPrimitiveType_Vec2` | enum value |
| `NkPinPrimitiveType::Vec3` | `NkPinPrimitiveType::NK_PinPrimitiveType_Vec3` | enum value |
| `NkPinPrimitiveType::Vec4` | `NkPinPrimitiveType::NK_PinPrimitiveType_Vec4` | enum value |
| `NkPixelDepth::Depth16` | `NkPixelDepth::NK_PixelDepth_Depth_16` | enum value |
| `NkPixelDepth::Depth32` | `NkPixelDepth::NK_PixelDepth_Depth_32` | enum value |
| `NkPixelDepth::Depth8` | `NkPixelDepth::NK_PixelDepth_Depth_8` | enum value |
| `NkPointerPhase::Down` | `NkPointerPhase::NK_PointerPhase_Down` | enum value |
| `NkPointerPhase::Drag` | `NkPointerPhase::NK_PointerPhase_Drag` | enum value |
| `NkPointerPhase::Enter` | `NkPointerPhase::NK_PointerPhase_Enter` | enum value |
| `NkPointerPhase::Exit` | `NkPointerPhase::NK_PointerPhase_Exit` | enum value |
| `NkPointerPhase::Over` | `NkPointerPhase::NK_PointerPhase_Over` | enum value |
| `NkPointerPhase::Up` | `NkPointerPhase::NK_PointerPhase_Up` | enum value |
| `NkPointerPhase::UpAsButton` | `NkPointerPhase::NK_PointerPhase_Up_As_Button` | enum value |
| `NkProjectionMode::Frustum` | `NkProjectionMode::NK_ProjectionMode_Frustum` | enum value |
| `NkProjectionMode::Orthographic` | `NkProjectionMode::NK_ProjectionMode_Orthographic` | enum value |
| `NkProjectionMode::Perspective` | `NkProjectionMode::NK_ProjectionMode_Perspective` | enum value |
| `NkRenderer2DType::Custom` | `NkRenderer2DType::NK_Renderer2DType_Custom` | enum value |
| `NkRenderer2DType::None` | `NkRenderer2DType::NK_Renderer2DType_None` | enum value |
| `NkRenderer2DType::Quad` | `NkRenderer2DType::NK_Renderer2DType_Quad` | enum value |
| `NkRenderer2DType::Shape` | `NkRenderer2DType::NK_Renderer2DType_Shape` | enum value |
| `NkRenderer2DType::Sprite` | `NkRenderer2DType::NK_Renderer2DType_Sprite` | enum value |
| `NkRenderer2DType::Text` | `NkRenderer2DType::NK_Renderer2DType_Text` | enum value |
| `NkRenderer2DType::Tilemap` | `NkRenderer2DType::NK_Renderer2DType_Tilemap` | enum value |
| `NkScriptFieldType::Boolean` | `NkScriptFieldType::NK_ScriptFieldType_Boolean` | enum value |
| `NkScriptFieldType::Entity` | `NkScriptFieldType::NK_ScriptFieldType_Entity` | enum value |
| `NkScriptFieldType::Integer` | `NkScriptFieldType::NK_ScriptFieldType_Integer` | enum value |
| `NkScriptFieldType::Mat4` | `NkScriptFieldType::NK_ScriptFieldType_Mat4` | enum value |
| `NkScriptFieldType::Quat` | `NkScriptFieldType::NK_ScriptFieldType_Quat` | enum value |
| `NkScriptFieldType::Real` | `NkScriptFieldType::NK_ScriptFieldType_Real` | enum value |
| `NkScriptFieldType::Vec3` | `NkScriptFieldType::NK_ScriptFieldType_Vec3` | enum value |
| `NkSculptBrushType::Clay` | `NkSculptBrushType::NK_SculptBrushType_Clay` | enum value |
| `NkSculptBrushType::Crease` | `NkSculptBrushType::NK_SculptBrushType_Crease` | enum value |
| `NkSculptBrushType::Draw` | `NkSculptBrushType::NK_SculptBrushType_Draw` | enum value |
| `NkSculptBrushType::FillMask` | `NkSculptBrushType::NK_SculptBrushType_Fill_Mask` | enum value |
| `NkSculptBrushType::Flatten` | `NkSculptBrushType::NK_SculptBrushType_Flatten` | enum value |
| `NkSculptBrushType::Grab` | `NkSculptBrushType::NK_SculptBrushType_Grab` | enum value |
| `NkSculptBrushType::Inflate` | `NkSculptBrushType::NK_SculptBrushType_Inflate` | enum value |
| `NkSculptBrushType::Mask` | `NkSculptBrushType::NK_SculptBrushType_Mask` | enum value |
| `NkSculptBrushType::Pinch` | `NkSculptBrushType::NK_SculptBrushType_Pinch` | enum value |
| `NkSculptBrushType::Smooth` | `NkSculptBrushType::NK_SculptBrushType_Smooth` | enum value |
| `NkSculptBrushType::SmoothMask` | `NkSculptBrushType::NK_SculptBrushType_Smooth_Mask` | enum value |
| `NkSculptBrushType::Snake` | `NkSculptBrushType::NK_SculptBrushType_Snake` | enum value |
| `NkSelectionToolType::ColorRange` | `NkSelectionToolType::NK_SelectionToolType_Color_Range` | enum value |
| `NkSelectionToolType::EllipseMarquee` | `NkSelectionToolType::NK_SelectionToolType_Ellipse_Marquee` | enum value |
| `NkSelectionToolType::Lasso` | `NkSelectionToolType::NK_SelectionToolType_Lasso` | enum value |
| `NkSelectionToolType::MagicWand` | `NkSelectionToolType::NK_SelectionToolType_Magic_Wand` | enum value |
| `NkSelectionToolType::PolyLasso` | `NkSelectionToolType::NK_SelectionToolType_Poly_Lasso` | enum value |
| `NkSelectionToolType::RectMarquee` | `NkSelectionToolType::NK_SelectionToolType_Rect_Marquee` | enum value |
| `NkStrokeCap::Butt` | `NkStrokeCap::NK_StrokeCap_Butt` | enum value |
| `NkStrokeCap::Round` | `NkStrokeCap::NK_StrokeCap_Round` | enum value |
| `NkStrokeCap::Square` | `NkStrokeCap::NK_StrokeCap_Square` | enum value |
| `NkStrokeJoin::Bevel` | `NkStrokeJoin::NK_StrokeJoin_Bevel` | enum value |
| `NkStrokeJoin::Miter` | `NkStrokeJoin::NK_StrokeJoin_Miter` | enum value |
| `NkStrokeJoin::Round` | `NkStrokeJoin::NK_StrokeJoin_Round` | enum value |
| `NkStyleScript::Actor` | `NkStyleScript::NK_StyleScript_Actor` | enum value |
| `NkStyleScript::Behaviour` | `NkStyleScript::NK_StyleScript_Behaviour` | enum value |
| `NkSystemCallback::kSysOnCreate` | `NkSystemCallback::NK_SystemCallback_On_Create` | enum value |
| `NkSystemCallback::kSysOnDestroy` | `NkSystemCallback::NK_SystemCallback_On_Destroy` | enum value |
| `NkSystemCallback::kSysOnDisable` | `NkSystemCallback::NK_SystemCallback_On_Disable` | enum value |
| `NkSystemCallback::kSysOnEnable` | `NkSystemCallback::NK_SystemCallback_On_Enable` | enum value |
| `NkSystemCallback::kSystemCallbackCount` | `NkSystemCallback::NK_SystemCallback_Count` | enum value |
| `NkTagBit::Ally` | `NkTagBit::NK_TagBit_Ally` | enum value |
| `NkTagBit::Audio` | `NkTagBit::NK_TagBit_Audio` | enum value |
| `NkTagBit::Camera` | `NkTagBit::NK_TagBit_Camera` | enum value |
| `NkTagBit::Ceiling` | `NkTagBit::NK_TagBit_Ceiling` | enum value |
| `NkTagBit::Destructible` | `NkTagBit::NK_TagBit_Destructible` | enum value |
| `NkTagBit::EditorOnly` | `NkTagBit::NK_TagBit_Editor_Only` | enum value |
| `NkTagBit::Enemy` | `NkTagBit::NK_TagBit_Enemy` | enum value |
| `NkTagBit::Environment` | `NkTagBit::NK_TagBit_Environment` | enum value |
| `NkTagBit::Ground` | `NkTagBit::NK_TagBit_Ground` | enum value |
| `NkTagBit::Interactable` | `NkTagBit::NK_TagBit_Interactable` | enum value |
| `NkTagBit::Internal` | `NkTagBit::NK_TagBit_Internal` | enum value |
| `NkTagBit::Light` | `NkTagBit::NK_TagBit_Light` | enum value |
| `NkTagBit::Neutral` | `NkTagBit::NK_TagBit_Neutral` | enum value |
| `NkTagBit::None` | `NkTagBit::NK_TagBit_None` | enum value |
| `NkTagBit::Particle` | `NkTagBit::NK_TagBit_Particle` | enum value |
| `NkTagBit::Pickup` | `NkTagBit::NK_TagBit_Pickup` | enum value |
| `NkTagBit::Player` | `NkTagBit::NK_TagBit_Player` | enum value |
| `NkTagBit::Prefab` | `NkTagBit::NK_TagBit_Prefab` | enum value |
| `NkTagBit::Projectile` | `NkTagBit::NK_TagBit_Projectile` | enum value |
| `NkTagBit::Sensor` | `NkTagBit::NK_TagBit_Sensor` | enum value |
| `NkTagBit::Terrain` | `NkTagBit::NK_TagBit_Terrain` | enum value |
| `NkTagBit::Trigger` | `NkTagBit::NK_TagBit_Trigger` | enum value |
| `NkTagBit::UI` | `NkTagBit::NK_TagBit_UI` | enum value |
| `NkTagBit::Wall` | `NkTagBit::NK_TagBit_Wall` | enum value |
| `NkTagBit::Water` | `NkTagBit::NK_TagBit_Water` | enum value |
| `NkTextAlign::Bottom` | `NkTextAlign::NK_TextAlign_Bottom` | enum value |
| `NkTextAlign::Center` | `NkTextAlign::NK_TextAlign_Center` | enum value |
| `NkTextAlign::Justify` | `NkTextAlign::NK_TextAlign_Justify` | enum value |
| `NkTextAlign::Left` | `NkTextAlign::NK_TextAlign_Left` | enum value |
| `NkTextAlign::Middle` | `NkTextAlign::NK_TextAlign_Middle` | enum value |
| `NkTextAlign::Right` | `NkTextAlign::NK_TextAlign_Right` | enum value |
| `NkTextAlign::Top` | `NkTextAlign::NK_TextAlign_Top` | enum value |
| `NkTextDecoration::None` | `NkTextDecoration::NK_TextDecoration_None` | enum value |
| `NkTextDecoration::Overline` | `NkTextDecoration::NK_TextDecoration_Overline` | enum value |
| `NkTextDecoration::Strikethrough` | `NkTextDecoration::NK_TextDecoration_Strikethrough` | enum value |
| `NkTextDecoration::Underline` | `NkTextDecoration::NK_TextDecoration_Underline` | enum value |
| `NkTrackType::Animation` | `NkTrackType::NK_TrackType_Animation` | enum value |
| `NkTrackType::Audio` | `NkTrackType::NK_TrackType_Audio` | enum value |
| `NkTrackType::BlendShape` | `NkTrackType::NK_TrackType_Blend_Shape` | enum value |
| `NkTrackType::Camera` | `NkTrackType::NK_TrackType_Camera` | enum value |
| `NkTrackType::Event` | `NkTrackType::NK_TrackType_Event` | enum value |
| `NkTrackType::FacialAnim` | `NkTrackType::NK_TrackType_Facial_Anim` | enum value |
| `NkTrackType::Light` | `NkTrackType::NK_TrackType_Light` | enum value |
| `NkTrackType::NLA` | `NkTrackType::NK_TrackType_Nla` | enum value |
| `NkTrackType::Particle` | `NkTrackType::NK_TrackType_Particle` | enum value |
| `NkTrackType::PostProcess` | `NkTrackType::NK_TrackType_Post_Process` | enum value |
| `NkTrackType::Property` | `NkTrackType::NK_TrackType_Property` | enum value |
| `NkTrackType::Transform` | `NkTrackType::NK_TrackType_Transform` | enum value |
| `NkTrackType::Visibility` | `NkTrackType::NK_TrackType_Visibility` | enum value |
| `NkTransitionType::Custom` | `NkTransitionType::NK_TransitionType_Custom` | enum value |
| `NkTransitionType::Fade` | `NkTransitionType::NK_TransitionType_Fade` | enum value |
| `NkTransitionType::FadeWhite` | `NkTransitionType::NK_TransitionType_Fade_White` | enum value |
| `NkTransitionType::Instant` | `NkTransitionType::NK_TransitionType_Instant` | enum value |
| `NkTriNoge::Aucun` | `NkNogeSort::None` | enum value |
| `NkTriNoge::Champ` | `NkNogeSort::Field` | enum value |
| `NkTriNoge::Ombre` | `NkNogeSort::Shadow` | enum value |
| `NkUIAlignment::Center` | `NkUIAlignment::NK_UIAlignment_Center` | enum value |
| `NkUIAlignment::End` | `NkUIAlignment::NK_UIAlignment_End` | enum value |
| `NkUIAlignment::SpaceAround` | `NkUIAlignment::NK_UIAlignment_Space_Around` | enum value |
| `NkUIAlignment::SpaceBetween` | `NkUIAlignment::NK_UIAlignment_Space_Between` | enum value |
| `NkUIAlignment::Start` | `NkUIAlignment::NK_UIAlignment_Start` | enum value |
| `NkUILayoutType::Grid` | `NkUILayoutType::NK_UILayoutType_Grid` | enum value |
| `NkUILayoutType::Horizontal` | `NkUILayoutType::NK_UILayoutType_Horizontal` | enum value |
| `NkUILayoutType::None` | `NkUILayoutType::NK_UILayoutType_None` | enum value |
| `NkUILayoutType::Vertical` | `NkUILayoutType::NK_UILayoutType_Vertical` | enum value |
| `NkUIState::Disabled` | `NkUIState::NK_UIState_Disabled` | enum value |
| `NkUIState::Hovered` | `NkUIState::NK_UIState_Hovered` | enum value |
| `NkUIState::Normal` | `NkUIState::NK_UIState_Normal` | enum value |
| `NkUIState::Pressed` | `NkUIState::NK_UIState_Pressed` | enum value |
| `NkUIState::Selected` | `NkUIState::NK_UIState_Selected` | enum value |
| `NkVectorObjectType::Group` | `NkVectorObjectType::NK_VectorObjectType_Group` | enum value |
| `NkVectorObjectType::Image` | `NkVectorObjectType::NK_VectorObjectType_Image` | enum value |
| `NkVectorObjectType::Path` | `NkVectorObjectType::NK_VectorObjectType_Path` | enum value |
| `NkVectorObjectType::Symbol` | `NkVectorObjectType::NK_VectorObjectType_Symbol` | enum value |
| `NkVectorObjectType::Text` | `NkVectorObjectType::NK_VectorObjectType_Text` | enum value |
| `NkVerticalAlign::Bottom` | `NkVerticalAlign::NK_VerticalAlign_Bottom` | enum value |
| `NkVerticalAlign::Middle` | `NkVerticalAlign::NK_VerticalAlign_Middle` | enum value |
| `NkVerticalAlign::Top` | `NkVerticalAlign::NK_VerticalAlign_Top` | enum value |
| `NkWrapMode::ClampForever` | `NkWrapMode::NK_WrapMode_Clamp_Forever` | enum value |
| `NkWrapMode::Loop` | `NkWrapMode::NK_WrapMode_Loop` | enum value |
| `NkWrapMode::Once` | `NkWrapMode::NK_WrapMode_Once` | enum value |
| `NkWrapMode::PingPong` | `NkWrapMode::NK_WrapMode_Ping_Pong` | enum value |
| `Orientation::Horizontal` | `Orientation::NK_Orientation_Horizontal` | enum value |
| `Orientation::Vertical` | `Orientation::NK_Orientation_Vertical` | enum value |
| `OrthoView::Back` | `OrthoView::NK_OrthoView_Back` | enum value |
| `OrthoView::Bottom` | `OrthoView::NK_OrthoView_Bottom` | enum value |
| `OrthoView::Front` | `OrthoView::NK_OrthoView_Front` | enum value |
| `OrthoView::Isometric` | `OrthoView::NK_OrthoView_Isometric` | enum value |
| `OrthoView::Left` | `OrthoView::NK_OrthoView_Left` | enum value |
| `OrthoView::None` | `OrthoView::NK_OrthoView_None` | enum value |
| `OrthoView::Right` | `OrthoView::NK_OrthoView_Right` | enum value |
| `OrthoView::Top` | `OrthoView::NK_OrthoView_Top` | enum value |
| `OutputFormat::EXR` | `OutputFormat::NK_OutputFormat_EXR` | enum value |
| `OutputFormat::GIF` | `OutputFormat::NK_OutputFormat_GIF` | enum value |
| `OutputFormat::JPEG` | `OutputFormat::NK_OutputFormat_JPEG` | enum value |
| `OutputFormat::PDF` | `OutputFormat::NK_OutputFormat_PDF` | enum value |
| `OutputFormat::PNG` | `OutputFormat::NK_OutputFormat_PNG` | enum value |
| `OutputFormat::SVG` | `OutputFormat::NK_OutputFormat_SVG` | enum value |
| `OutputFormat::TIFF` | `OutputFormat::NK_OutputFormat_TIFF` | enum value |
| `OutputFormat::WebP` | `OutputFormat::NK_OutputFormat_WebP` | enum value |
| `Path::MorphWeights` | `Path::NK_Path_Morph_Weights` | enum value |
| `Path::Rotation` | `Path::NK_Path_Rotation` | enum value |
| `Path::Scale` | `Path::NK_Path_Scale` | enum value |
| `Path::Translation` | `Path::NK_Path_Translation` | enum value |
| `ReflectionState::Found` | `ReflectionState::NK_ReflectionState_Found` | enum value |
| `ReflectionState::TypeNotSupported` | `ReflectionState::NK_ReflectionState_Type_Not_Supported` | enum value |
| `ReflectionState::Unknown` | `ReflectionState::NK_ReflectionState_Unknown` | enum value |
| `scripts::NkFormeDebogage::NK_BOITE` | `scripts::NkDebugShape::NK_BOX` | enum value |
| `scripts::NkFormeDebogage::NK_LIGNE` | `scripts::NkDebugShape::NK_LINE` | enum value |
| `scripts::NkRappelActeur::kActeurOnPossess` | `scripts::NkActorCallback::kActorOnPossess` | enum value |
| `scripts::NkRappelActeur::kActeurOnUnPossess` | `scripts::NkActorCallback::kActorOnUnPossess` | enum value |
| `scripts::NkRappelActeur::kNbRappelsActeur` | `scripts::NkActorCallback::kActorCallbackCount` | enum value |
| `scripts::NkRappelComportement::kNbRappelsComportement` | `scripts::NkBehaviourCallback::kBehaviourCallbackCount` | enum value |
| `scripts::NkRappelSysteme::kNbRappelsSysteme` | `scripts::NkSystemCallback::kSystemCallbackCount` | enum value |
| `scripts::NkStyleScript::Acteur` | `scripts::NkStyleScript::Actor` | enum value |
| `scripts::NkStyleScript::Comportement` | `scripts::NkStyleScript::Behaviour` | enum value |
| `scripts::NkTypeChamp::Booleen` | `scripts::NkScriptFieldType::Boolean` | enum value |
| `scripts::NkTypeChamp::Entier` | `scripts::NkScriptFieldType::Integer` | enum value |
| `scripts::NkTypeChamp::Entite` | `scripts::NkScriptFieldType::Entity` | enum value |
| `scripts::NkTypeChamp::Reel` | `scripts::NkScriptFieldType::Real` | enum value |
| `Side::Left` | `Side::NK_Side_Left` | enum value |
| `Side::Right` | `Side::NK_Side_Right` | enum value |
| `Stance::Climb` | `Stance::NK_Stance_Climb` | enum value |
| `Stance::Crouch` | `Stance::NK_Stance_Crouch` | enum value |
| `Stance::Prone` | `Stance::NK_Stance_Prone` | enum value |
| `Stance::Stand` | `Stance::NK_Stance_Stand` | enum value |
| `Stance::Swim` | `Stance::NK_Stance_Swim` | enum value |
| `State::Absent` | `State::NK_State_Absent` | enum value |
| `State::Animated` | `State::NK_State_Animated` | enum value |
| `State::Blending` | `State::NK_State_Blending` | enum value |
| `State::Completed` | `State::NK_State_Completed` | enum value |
| `State::Creating` | `State::NK_State_Creating` | enum value |
| `State::Destroying` | `State::NK_State_Destroying` | enum value |
| `State::FullRagdoll` | `State::NK_State_Full_Ragdoll` | enum value |
| `State::Idle` | `State::NK_State_Idle` | enum value |
| `State::Killed` | `State::NK_State_Killed` | enum value |
| `State::Kinematic` | `State::NK_State_Kinematic` | enum value |
| `State::Loaded` | `State::NK_State_Loaded` | enum value |
| `State::Paused` | `State::NK_State_Paused` | enum value |
| `State::Playing` | `State::NK_State_Playing` | enum value |
| `State::Requested` | `State::NK_State_Requested` | enum value |
| `State::Unreadable` | `State::NK_State_Unreadable` | enum value |
| `State::Waiting` | `State::NK_State_Waiting` | enum value |
| `Target::Animation` | `Target::NK_Target_Animation` | enum value |
| `Target::Custom` | `Target::NK_Target_Custom` | enum value |
| `Target::HighRes` | `Target::NK_Target_High_Res` | enum value |
| `Target::Print` | `Target::NK_Target_Print` | enum value |
| `Target::Social` | `Target::NK_Target_Social` | enum value |
| `Target::Vector` | `Target::NK_Target_Vector` | enum value |
| `Target::Web` | `Target::NK_Target_Web` | enum value |
| `Type::Adjustment` | `Type::NK_Type_Adjustment` | enum value |
| `Type::Audio` | `Type::NK_Type_Audio` | enum value |
| `Type::Bend` | `Type::NK_Type_Bend` | enum value |
| `Type::ConicGradient` | `Type::NK_Type_Conic_Gradient` | enum value |
| `Type::Distance` | `Type::NK_Type_Distance` | enum value |
| `Type::Dots` | `Type::NK_Type_Dots` | enum value |
| `Type::Event` | `Type::NK_Type_Event` | enum value |
| `Type::Group` | `Type::NK_Type_Group` | enum value |
| `Type::ImageFill` | `Type::NK_Type_Image_Fill` | enum value |
| `Type::Isometric` | `Type::NK_Type_Isometric` | enum value |
| `Type::LinearGradient` | `Type::NK_Type_Linear_Gradient` | enum value |
| `Type::Lines` | `Type::NK_Type_Lines` | enum value |
| `Type::None` | `Type::NK_Type_None` | enum value |
| `Type::Note` | `Type::NK_Type_Note` | enum value |
| `Type::Pattern` | `Type::NK_Type_Pattern` | enum value |
| `Type::Pin` | `Type::NK_Type_Pin` | enum value |
| `Type::RadialGradient` | `Type::NK_Type_Radial_Gradient` | enum value |
| `Type::Raster` | `Type::NK_Type_Raster` | enum value |
| `Type::Reference` | `Type::NK_Type_Reference` | enum value |
| `Type::Scene` | `Type::NK_Type_Scene` | enum value |
| `Type::Shear` | `Type::NK_Type_Shear` | enum value |
| `Type::Single` | `Type::NK_Type_Single` | enum value |
| `Type::Solid` | `Type::NK_Type_Solid` | enum value |
| `Type::Split2H` | `Type::NK_Type_Split_2_H` | enum value |
| `Type::Split2V` | `Type::NK_Type_Split_2_V` | enum value |
| `Type::Split4` | `Type::NK_Type_Split_4` | enum value |
| `Type::Text` | `Type::NK_Type_Text` | enum value |
| `Type::Vector` | `Type::NK_Type_Vector` | enum value |
| `Units::Centimeters` | `Units::NK_Units_Centimeters` | enum value |
| `Units::Inches` | `Units::NK_Units_Inches` | enum value |
| `Units::Millimeters` | `Units::NK_Units_Millimeters` | enum value |
| `Units::Pixels` | `Units::NK_Units_Pixels` | enum value |
| `Units::Points` | `Units::NK_Units_Points` | enum value |
| `ecs::CSharpInternals::NkCS_DireRefusScene` | `ecs::CSharpInternals::NkCS_ReportSceneRefusal` | function |
| `ecs::CSharpInternals::NkCS_ErreurScenes` | `ecs::CSharpInternals::NkCS_ErrorScenes` | function |
| `ecs::CSharpInternals::NkCS_LierScenes` | `ecs::CSharpInternals::NkCS_LinkScenes` | function |
| `ecs::CSharpInternals::NkCS_ScenesLiees` | `ecs::CSharpInternals::NkCS_LinkedScenes` | function |
| `ecs::NkAppelerBehaviours` | `ecs::NkCallBehaviours` | function |
| `ecs::NkAppelerScripts` | `ecs::NkCallScripts` | function |
| `ecs::NkCalculerCamera` | `ecs::NkComputeCamera` | function |
| `ecs::NkCouleurHUD` | `ecs::NkHUDColor` | function |
| `ecs::NkCubeUniteDansLeChamp` | `ecs::NkUnitCubeInView` | function |
| `ecs::NkEncoreLa` | `ecs::NkStillThere` | function |
| `ecs::NkFabriquerEffet` | `ecs::NkMakeEffect` | function |
| `ecs::NkMateriauAppliquer` | `ecs::NkMaterialApply` | function |
| `ecs::NkMateriauDebutImage` | `ecs::NkMaterialBeginFrame` | function |
| `ecs::NkMateriauNombreReglages` | `ecs::NkMaterialSettingCount` | function |
| `ecs::NkMateriauOublier` | `ecs::NkMaterialForget` | function |
| `ecs::NkMateriauReglerCarteFichier` | `ecs::NkMaterialSetMapFile` | function |
| `ecs::NkMateriauReglerCarteTexture` | `ecs::NkMaterialSetTextureMap` | function |
| `ecs::NkMateriauReglerCouleur` | `ecs::NkMaterialSetColor` | function |
| `ecs::NkMateriauReglerGraphe` | `ecs::NkMaterialSetGraph` | function |
| `ecs::NkMateriauReglerScalaire` | `ecs::NkMaterialSetScalar` | function |
| `ecs::NkMateriauToutOublier` | `ecs::NkMaterialForgetAll` | function |
| `ecs::NkPoserFabriqueEffet` | `ecs::NkSetEffectFactory` | function |
| `ecs::NkPoserOublieurMateriau` | `ecs::NkSetMaterialForgetter` | function |
| `ecs::NkPoserResolveurMateriau` | `ecs::NkSetMaterialResolver` | function |
| `ecs::NkPoserVueSolide` | `ecs::NkSetSolidView` | function |
| `ecs::NkResoudreMateriau` | `ecs::NkResolveMaterial` | function |
| `ecs::NkTracerHUD` | `ecs::NkDrawHUD` | function |
| `ecs::NkTracerHUDsJoueurs` | `ecs::NkDrawPlayerHUDs` | function |
| `ecs::NkVueSolide` | `ecs::NkSolidView` | function |
| `ecs::python_natif::Enregistrer` | `ecs::python_native::Register` | function |
| `ecs::python_natif::TransformDe` | `ecs::python_native::TransformOf` | function |
| `ecs::RegisterSceneLifecycleCourante` | `ecs::RegisterSceneCurrentLifecycle` | function |
| `eprouvette::Construire` | `eprouvette::Build` | function |
| `eprouvette::DemiEcartementPieds` | `eprouvette::HalfFeetSpread` | function |
| `eprouvette::EprouverEnvol` | `eprouvette::TestTakeoff` | function |
| `eprouvette::EprouverHanche` | `eprouvette::TestHip` | function |
| `eprouvette::HauteurSemelle` | `eprouvette::SoleHeight` | function |
| `eprouvette::ImposerAlternance` | `eprouvette::EnforceAlternation` | function |
| `eprouvette::Lire` | `eprouvette::Read` | function |
| `eprouvette::Mesurer` | `eprouvette::Measure` | function |
| `eprouvette::PenteConsigneDeg` | `eprouvette::SlopeSetpointDeg` | function |
| `eprouvette::PoserCesiumSurPente` | `eprouvette::PlaceCesiumOnSlope` | function |
| `iledemo::BancCellules` | `iledemo::CellsBench` | function |
| `iledemo::BancChaussee` | `iledemo::RoadwayBench` | function |
| `iledemo::BancCouronnes` | `iledemo::CrownsBench` | function |
| `iledemo::BancEnroulement` | `iledemo::WindingBench` | function |
| `iledemo::BancLots` | `iledemo::BatchesBench` | function |
| `iledemo::BancMobilier` | `iledemo::FurnitureBench` | function |
| `iledemo::BancPromues` | `iledemo::PromotedBench` | function |
| `iledemo::BancRoutes` | `iledemo::RoadsBench` | function |
| `iledemo::BancSolMatiere` | `iledemo::GroundMaterialBench` | function |
| `iledemo::BancTrafic` | `iledemo::TrafficBench` | function |
| `iledemo::BancVegetation` | `iledemo::VegetationBench` | function |
| `iledemo::CatalogueIle` | `iledemo::IslandCatalog` | function |
| `iledemo::ChargerArbresIle` | `iledemo::LoadIslandTrees` | function |
| `iledemo::CouronneGI` | `iledemo::GICrown` | function |
| `iledemo::EssenceIle` | `iledemo::IslandSpecies` | function |
| `iledemo::GenererCelluleIle` | `iledemo::GenerateIslandCell` | function |
| `iledemo::HauteurIle` | `iledemo::IslandHeight` | function |
| `iledemo::Poser` | `iledemo::Place` | function |
| `iledemo::RemplirCellulesIle` | `iledemo::FillIslandCells` | function |
| `iledemo::RoutesIle` | `iledemo::IslandRoads` | function |
| `iledemo::VegetationIle` | `iledemo::IslandVegetation` | function |
| `NkAppliquerRenduNoge` | `NkApplyNogeRender` | function |
| `NkConfigRenduNoge` | `NkConfigRenderNoge` | function |
| `NkDorsalNoge` | `NkNogeBackend` | function |
| `NkEnregistrer_jeu_genere` | `NkRegister_jeu_genere` | function |
| `NkEnregistrer_NkRenderComponents` | `NkRegister_NkRenderComponents` | function |
| `NkEnregistrer_NkSceneComponent` | `NkRegister_NkSceneComponent` | function |
| `NkEnregistrer_NkSceneGraph` | `NkRegister_NkSceneGraph` | function |
| `NkEnregistrer_NkScriptComponent` | `NkRegister_NkScriptComponent` | function |
| `NkEnregistrer_NkSkinMaterial` | `NkRegister_NkSkinMaterial` | function |
| `NkEnregistrer_NkTag` | `NkRegister_NkTag` | function |
| `NkEnregistrer_NkTransform` | `NkRegister_NkTransform` | function |
| `NkEnregistrer_NkUIComponent` | `NkRegister_NkUIComponent` | function |
| `NkEnregistrer_NkWaterComponent` | `NkRegister_NkWaterComponent` | function |
| `nkgen_jeu_genere::Classe_Poison` | `nkgen_jeu_genere::Class_Poison` | function |
| `nkgen_jeu_genere::Classe_Vie` | `nkgen_jeu_genere::Class_Life` | function |
| `nkgen_jeu_genere::Enregistrer_Poison` | `nkgen_jeu_genere::Register_Poison` | function |
| `nkgen_jeu_genere::Enregistrer_Vie` | `nkgen_jeu_genere::Register_Life` | function |
| `nkgen_jeu_genere::RetourDe` | `nkgen_jeu_genere::ReturnOf` | function |
| `nkgen_liste::ToutCompter` | `nkgen_liste::CountAll` | function |
| `nkgen_liste::ToutEnregistrer` | `nkgen_liste::AllRegister` | function |
| `NkLireReglagesRenduNoge` | `NkReadNogeRenderSettings` | function |
| `NkNombre_NkRenderComponents` | `NkCount_NkRenderComponents` | function |
| `NkNombre_NkSceneComponent` | `NkCount_NkSceneComponent` | function |
| `NkNombre_NkSceneGraph` | `NkCount_NkSceneGraph` | function |
| `NkNombre_NkScriptComponent` | `NkCount_NkScriptComponent` | function |
| `NkNombre_NkSkinMaterial` | `NkCount_NkSkinMaterial` | function |
| `NkNombre_NkTag` | `NkCount_NkTag` | function |
| `NkNombre_NkTransform` | `NkCount_NkTransform` | function |
| `NkNombre_NkUIComponent` | `NkCount_NkUIComponent` | function |
| `NkNombre_NkWaterComponent` | `NkCount_NkWaterComponent` | function |
| `NkReglagesRenduNogeCourants` | `NkCurrentNogeRenderSettings` | function |
| `NkRenduNogeAjouterSoleil` | `NkNogeRenderAddSun` | function |
| `NkRenduNogeArmerLumiere` | `NkNogeRenderArmLight` | function |
| `NkRenduNogeBancMatiere` | `NkNogeRenderMaterialBench` | function |
| `NkRenduNogeBrume` | `NkNogeRenderFog` | function |
| `NkRenduNogeChargerScene` | `NkNogeRenderLoadScene` | function |
| `NkRenduNogeCiel` | `NkNogeRenderSky` | function |
| `NkRenduNogeConsommerDecalage` | `NkNogeRenderConsumeOffset` | function |
| `NkRenduNogeCrochetGI` | `NkNogeRenderHookGI` | function |
| `NkRenduNogeDecalerOrigine` | `NkNogeRenderShiftOrigin` | function |
| `NkRenduNogeDechargerScene` | `NkNogeRenderUnloadScene` | function |
| `NkRenduNogeDesarmerLumiere` | `NkNogeRenderDisarmLight` | function |
| `NkRenduNogeDessinEmplacement` | `NkNogeRenderDrawingSlot` | function |
| `NkRenduNogeImageCommune` | `NkNogeRenderSharedImage` | function |
| `NkRenduNogeImageDeScene` | `NkNogeRenderSceneImage` | function |
| `NkRenduNogeLierLuminaires` | `NkNogeRenderLinkLuminaires` | function |
| `NkRenduNogeLumiereIndirecte` | `NkNogeRenderIndirectLight` | function |
| `NkRenduNogeLumierePrecalculee` | `NkNogeRenderPrecomputedLight` | function |
| `NkRenduNogeLumiereVive` | `NkNogeRenderLiveLight` | function |
| `NkRenduNogeMatiere` | `NkNogeRenderMaterial` | function |
| `NkRenduNogeParImage` | `NkNogeRenderPerFrame` | function |
| `NkRenduNogePoserScene` | `NkNogeRenderSetScene` | function |
| `NkRenduNogePoserTri` | `NkNogeRenderSetSort` | function |
| `NkRenduNogePrecalculCourant` | `NkNogeRenderCurrentPrecomputation` | function |
| `NkRenduNogeSansLumierePrecalculee` | `NkNogeRenderWithoutPrecomputedLight` | function |
| `NkRenduNogeSoleilDeScene` | `NkNogeRenderSceneSun` | function |
| `NkRenduNogeSondesDeGrille` | `NkNogeRenderGridProbes` | function |
| `NkRenduNogeSuivreLumiere` | `NkNogeRenderFollowLight` | function |
| `NkRenduNogeTri` | `NkNogeRenderSort` | function |
| `NkSequenceDernierRefus` | `NkSequenceLastRefusal` | function |
| `NkTriChampDepuis` | `NkFieldSortFrom` | function |
| `NkTriDansLeChamp` | `NkSortInField` | function |
| `NkTriLumieres` | `NkLightsSort` | function |
| `NkTriOmbreDansLeChamp` | `NkShadowSortInField` | function |
| `noge::detail_spec::Lire` | `noge::detail_spec::Read` | function |
| `noge::detail_spec::Nombre` | `noge::detail_spec::Count` | function |
| `noge::detail_spec::Poste` | `noge::detail_spec::Cockpit` | function |
| `noge::detail_spec::Tableau` | `noge::detail_spec::Array` | function |
| `noge::VehicleTuningJeu` | `noge::GameVehicleTuning` | function |
| `nogedemo::NogeDemoCharger` | `nogedemo::NogeDemoLoad` | function |
| `nogedemo::NogeDemoCompterNommees` | `nogedemo::NogeDemoCountNamed` | function |
| `nogedemo::NogeDemoConstruireScene` | `nogedemo::NogeDemoBuildScene` | function |
| `nogedemo::NogeDemoDeclarerEntrees` | `nogedemo::NogeDemoDeclareInputs` | function |
| `nogedemo::NogeDemoLacherCaisse` | `nogedemo::NogeDemoReleaseCrate` | function |
| `nogedemo::NogeDemoLancerBanc` | `nogedemo::NogeDemoLaunchBench` | function |
| `nogedemo::NogeDemoPas` | `nogedemo::NogeDemoStep` | function |
| `nogedemo::NogeDemoPoserCamera` | `nogedemo::NogeDemoSetCamera` | function |
| `nogedemo::NogeDemoSauver` | `nogedemo::NogeDemoSave` | function |
| `nogedemo::NogeDemoTexteEntrees` | `nogedemo::NogeDemoTextInputs` | function |
| `nogedemo::NogeDemoTrouver` | `nogedemo::NogeDemoFind` | function |
| `nogedemo::NogeDemoViderMonde` | `nogedemo::NogeDemoClearWorld` | function |
| `scripts::detail_graphe::MemeTexteGraphe` | `scripts::detail_graph::SameGraphText` | function |
| `scripts::detail_graphe::PriseUnique` | `scripts::detail_graph::UniqueSocket` | function |
| `scripts::NkAjouterNatifsMateriauBp` | `scripts::NkAddMaterialBpNatives` | function |
| `scripts::NkAjouterNatifsPhysiqueBp` | `scripts::NkAddPhysicsBpNatives` | function |
| `scripts::NkAttacherBlueprints` | `scripts::NkAttachBlueprints` | function |
| `scripts::NkBlueprintJouerEcart` | `scripts::NkBlueprintPlayDiff` | function |
| `scripts::NkBlueprintVersGraphe` | `scripts::NkBlueprintToGraph` | function |
| `scripts::NkChargerFichierBlueprint` | `scripts::NkLoadBlueprintFile` | function |
| `scripts::NkClasseDuBlueprint` | `scripts::NkBlueprintClass` | function |
| `scripts::NkEcrireFichierBlueprint` | `scripts::NkWriteBlueprintFile` | function |
| `scripts::NkEffacerValeurInstance` | `scripts::NkEraseInstanceValue` | function |
| `scripts::NkEnregistrerSerialiseurBlueprint` | `scripts::NkRegisterBlueprintSerializer` | function |
| `scripts::NkEnumNatifA` | `scripts::NkNativeEnumAt` | function |
| `scripts::NkEstIdentifiantScript` | `scripts::NkIsScriptIdentifier` | function |
| `scripts::NkLireFichierBlueprint` | `scripts::NkReadBlueprintFile` | function |
| `scripts::NkNombreEnumsNatifs` | `scripts::NkNativeEnumCount` | function |
| `scripts::NkPoserValeurInstance` | `scripts::NkSetInstanceValue` | function |
| `scripts::NkScriptAvantAlpha` | `scripts::NkScriptBeforeAlpha` | function |
| `scripts::NkScriptComposantsMoteur` | `scripts::NkScriptEngineComponents` | function |
| `scripts::NkScriptConcatener` | `scripts::NkScriptConcat` | function |
| `scripts::NkScriptCopier` | `scripts::NkScriptCopy` | function |
| `scripts::NkScriptDecrireChamp` | `scripts::NkScriptDescribeField` | function |
| `scripts::NkScriptEntier` | `scripts::NkScriptInteger` | function |
| `scripts::NkScriptInterner` | `scripts::NkScriptIntern` | function |
| `scripts::NkScriptMemesChaines` | `scripts::NkScriptSameStrings` | function |
| `scripts::NkScriptNomEnum` | `scripts::NkScriptNameEnum` | function |
| `scripts::NkScriptValeurEnum` | `scripts::NkScriptValueEnum` | function |
| `scripts::NkValeurInstance` | `scripts::NkValueInstance` | function |
| `tampon::Noter` | `buffer::Record` | function |
| `ecs::NkActorHote::Acteur` | `ecs::NkActorHost::Actor` | method |
| `ecs::NkBehaviour::ArreterTaches` | `ecs::NkBehaviour::StopTasks` | method |
| `ecs::NkBehaviour::LibererPoignee` | `ecs::NkBehaviour::ReleaseHandle` | method |
| `ecs::NkBehaviour::Proprietaire` | `ecs::NkBehaviour::Owner` | method |
| `ecs::NkBehaviourSystem::DemarrerEnAttente` | `ecs::NkBehaviourSystem::StartPending` | method |
| `ecs::NkBehaviourSystem::NkRelever` | `ecs::NkBehaviourSystem::NkRaise` | method |
| `ecs::NkCoroutineScheduler::Attendre` | `ecs::NkCoroutineScheduler::Wait` | method |
| `ecs::NkCoroutineScheduler::Compacter` | `ecs::NkCoroutineScheduler::Compact` | method |
| `ecs::NkCoroutineScheduler::Reprendre` | `ecs::NkCoroutineScheduler::Resume` | method |
| `ecs::NkCoroutineScheduler::Trouver` | `ecs::NkCoroutineScheduler::Find` | method |
| `ecs::NkCoroutineScheduler::Tuer` | `ecs::NkCoroutineScheduler::Kill` | method |
| `ecs::NkCSharpScriptAdapter::Cible` | `ecs::NkCSharpScriptAdapter::Target` | method |
| `ecs::NkCSharpScriptAdapter::DerniereFaute` | `ecs::NkCSharpScriptAdapter::LastFault` | method |
| `ecs::NkCSharpScriptAdapter::DernierRappel` | `ecs::NkCSharpScriptAdapter::LastCallback` | method |
| `ecs::NkCSharpScriptAdapter::NbAppelsCSharp` | `ecs::NkCSharpScriptAdapter::CSharpCallCount` | method |
| `ecs::NkCSharpScriptAdapter::NbFautesCSharp` | `ecs::NkCSharpScriptAdapter::CSharpFaultCount` | method |
| `ecs::NkCSharpScriptAdapter::NbRappelsRelayes` | `ecs::NkCSharpScriptAdapter::RelayedCallbackCount` | method |
| `ecs::NkCSharpScriptAdapter::NomRappelNeuf` | `ecs::NkCSharpScriptAdapter::NewCallbackName` | method |
| `ecs::NkCSharpScriptAdapter::Relayer` | `ecs::NkCSharpScriptAdapter::Relay` | method |
| `ecs::NkDLLScriptAdapter::Drapeau` | `ecs::NkDLLScriptAdapter::Flag` | method |
| `ecs::NkDLLScriptAdapter::HUDTexte` | `ecs::NkDLLScriptAdapter::HUDText` | method |
| `ecs::NkHUDTraceur::Texte` | `ecs::NkHUDTracer::Text` | method |
| `ecs::NkMulticastDelegate::Compacter` | `ecs::NkMulticastDelegate::Compact` | method |
| `ecs::NkObjectDelegates::Compacter` | `ecs::NkObjectDelegates::Compact` | method |
| `ecs::NkObjectDelegates::Tuer` | `ecs::NkObjectDelegates::Kill` | method |
| `ecs::NkParticleEmitter::Effet` | `ecs::NkParticleEmitter::Effect` | method |
| `ecs::NkPythonScriptAdapter::AppliquerCommandeHUD` | `ecs::NkPythonScriptAdapter::ApplyCommandHUD` | method |
| `ecs::NkPythonScriptAdapter::DernierRappel` | `ecs::NkPythonScriptAdapter::LastCallback` | method |
| `ecs::NkPythonScriptAdapter::NbAppelsPython` | `ecs::NkPythonScriptAdapter::PythonCallCount` | method |
| `ecs::NkPythonScriptAdapter::NbFautesPython` | `ecs::NkPythonScriptAdapter::PythonFaultCount` | method |
| `ecs::NkPythonScriptAdapter::NbRappelsRelayes` | `ecs::NkPythonScriptAdapter::RelayedCallbackCount` | method |
| `ecs::NkPythonScriptAdapter::NomRappelNeuf` | `ecs::NkPythonScriptAdapter::NewCallbackName` | method |
| `ecs::NkPythonScriptAdapter::Noter` | `ecs::NkPythonScriptAdapter::Record` | method |
| `ecs::NkPythonScriptAdapter::NouveauContexte` | `ecs::NkPythonScriptAdapter::NewContext` | method |
| `ecs::NkPythonScriptAdapter::Porte` | `ecs::NkPythonScriptAdapter::Defines` | method |
| `ecs::NkPythonScriptAdapter::Resultat` | `ecs::NkPythonScriptAdapter::Result` | method |
| `ecs::NkScriptRegistry::NomsEgaux` | `ecs::NkScriptRegistry::EqualNames` | method |
| `ecs::NkScriptSystem::DemarrerEnAttente` | `ecs::NkScriptSystem::StartPending` | method |
| `ecs::NkTimerManager::Ajouter` | `ecs::NkTimerManager::Add` | method |
| `ecs::NkTimerManager::Compacter` | `ecs::NkTimerManager::Compact` | method |
| `ecs::NkTimerManager::Trouver` | `ecs::NkTimerManager::Find` | method |
| `ecs::NkTimerManager::Tuer` | `ecs::NkTimerManager::Kill` | method |
| `iledemo::IleApp::CodeSortie` | `iledemo::IslandApp::ExitCode` | method |
| `iledemo::IleApp::ConstruireDecor` | `iledemo::IslandApp::BuildScenery` | method |
| `iledemo::IleApp::ConstruireMobilier` | `iledemo::IslandApp::BuildFurniture` | method |
| `iledemo::IleApp::ConstruireRubans` | `iledemo::IslandApp::BuildRibbons` | method |
| `iledemo::IleApp::ConstruireVegetation` | `iledemo::IslandApp::BuildVegetation` | method |
| `iledemo::IleApp::ConstruireVoiture` | `iledemo::IslandApp::BuildCar` | method |
| `iledemo::IleApp::FondRendu` | `iledemo::IslandApp::RenderBackground` | method |
| `iledemo::IleApp::Juger` | `iledemo::IslandApp::Judge` | method |
| `iledemo::IleApp::Mesurer` | `iledemo::IslandApp::Measure` | method |
| `iledemo::IleApp::PiloterBancMouvement` | `iledemo::IslandApp::DriveBenchMovement` | method |
| `iledemo::IleApp::PiloterCapture` | `iledemo::IslandApp::DriveCapture` | method |
| `iledemo::IleApp::PoserMobilier` | `iledemo::IslandApp::PlaceFurniture` | method |
| `iledemo::IleApp::PoserVoitureEtCamera` | `iledemo::IslandApp::PlaceCarAndCamera` | method |
| `iledemo::IleApp::RemplirGI` | `iledemo::IslandApp::FillGI` | method |
| `iledemo::IleApp::SondeGI` | `iledemo::IslandApp::GIProbe` | method |
| `NkApplication::DemanderCapture` | `NkApplication::RequestCapture` | method |
| `NkApplication::ImagePendantRedim` | `NkApplication::ImageDuringResize` | method |
| `NkApplication::OnApresImage` | `NkApplication::OnAfterImage` | method |
| `NkApplication::UneImage` | `NkApplication::OneFrame` | method |
| `NkArbreCuitFichier::Decoder` | `NkBakedTreeFile::Decode` | method |
| `NkArbreCuitFichier::Ecrire` | `NkBakedTreeFile::Write` | method |
| `NkArbreCuitFichier::Encoder` | `NkBakedTreeFile::Encode` | method |
| `NkArbreCuitFichier::Lire` | `NkBakedTreeFile::Read` | method |
| `NkArbreCuitFichier::OrienterPbr` | `NkBakedTreeFile::OrientPbr` | method |
| `NkBancMouvement::Armer` | `NkMovementBench::Arm` | method |
| `NkBancMouvement::Avancer` | `NkMovementBench::Advance` | method |
| `NkBancMouvement::Conclure` | `NkMovementBench::Conclude` | method |
| `NkBancMouvement::Configurer` | `NkMovementBench::Configure` | method |
| `NkBancMouvement::Ecrire` | `NkMovementBench::Write` | method |
| `NkBancMouvement::Liberer` | `NkMovementBench::Release` | method |
| `NkBancMouvement::Mesurer` | `NkMovementBench::Measure` | method |
| `NkBancMouvement::Rapport` | `NkMovementBench::Report` | method |
| `NkBancMouvement::Reduire` | `NkMovementBench::Reduce` | method |
| `NkBancMouvement::Resultat` | `NkMovementBench::Result` | method |
| `NkCellulesSystem::Arreter` | `NkCellSystem::Stop` | method |
| `NkCellulesSystem::Boucle` | `NkCellSystem::Loop` | method |
| `NkCellulesSystem::CellulesAuPlus` | `NkCellSystem::MaxCells` | method |
| `NkCellulesSystem::Chemin` | `NkCellSystem::Path` | method |
| `NkCellulesSystem::Creer` | `NkCellSystem::Create` | method |
| `NkCellulesSystem::Cuire` | `NkCellSystem::Bake` | method |
| `NkCellulesSystem::DernieresStats` | `NkCellSystem::LastStats` | method |
| `NkCellulesSystem::DonneesDe` | `NkCellSystem::Data` | method |
| `NkCellulesSystem::Ecrire` | `NkCellSystem::Write` | method |
| `NkCellulesSystem::Entites` | `NkCellSystem::Entities` | method |
| `NkCellulesSystem::EntitesDe` | `NkCellSystem::EntitiesOf` | method |
| `NkCellulesSystem::EtatDe` | `NkCellSystem::StateOf` | method |
| `NkCellulesSystem::Libres` | `NkCellSystem::FreeSlots` | method |
| `NkCellulesSystem::Lire` | `NkCellSystem::Read` | method |
| `NkCellulesSystem::Mettre` | `NkCellSystem::Refresh` | method |
| `NkCellulesSystem::Poser` | `NkCellSystem::Set` | method |
| `NkCellulesSystem::PositionObjet` | `NkCellSystem::ObjectPosition` | method |
| `NkCellulesSystem::Recevoir` | `NkCellSystem::Receive` | method |
| `NkCellulesSystem::Regl` | `NkCellSystem::GetSettings` | method |
| `NkCellulesSystem::Rendre` | `NkCellSystem::Release` | method |
| `NkCellulesSystem::Reposer` | `NkCellSystem::Reposition` | method |
| `NkCellulesSystem::Reserver` | `NkCellSystem::Reserve` | method |
| `NkCellulesSystem::Tranches` | `NkCellSystem::Slices` | method |
| `NkChaussee::Avancer` | `NkRoadway::Advance` | method |
| `NkChaussee::Commencer` | `NkRoadway::Begin` | method |
| `NkChaussee::Contenu` | `NkRoadway::Content` | method |
| `NkChaussee::Demarrer` | `NkRoadway::Start` | method |
| `NkChaussee::DernieresStats` | `NkRoadway::LastStats` | method |
| `NkChaussee::Echantillon` | `NkRoadway::Sample` | method |
| `NkChaussee::Mettre` | `NkRoadway::Refresh` | method |
| `NkChaussee::Nids` | `NkRoadway::Nests` | method |
| `NkChaussee::Preparer` | `NkRoadway::Prepare` | method |
| `NkChaussee::Proches` | `NkRoadway::Nearby` | method |
| `NkChaussee::Valeur` | `NkRoadway::Value` | method |
| `NkDispersion::Disperser` | `NkScatter::Scatter` | method |
| `NkDispersion::Empreinte` | `NkScatter::Fingerprint` | method |
| `NkDispersion::Poids` | `NkScatter::Weight` | method |
| `NkDispersion::Rayon` | `NkScatter::Radius` | method |
| `NkEcrivainJsonBorne::Brut` | `NkWriterJsonBound::Raw` | method |
| `NkEcrivainJsonBorne::Chaine` | `NkWriterJsonBound::String` | method |
| `NkEcrivainJsonBorne::Cle` | `NkWriterJsonBound::Key` | method |
| `NkEcrivainJsonBorne::Entier` | `NkWriterJsonBound::Integer` | method |
| `NkEcrivainJsonBorne::Flottant` | `NkWriterJsonBound::Float` | method |
| `NkEcrivainJsonBorne::Octet` | `NkWriterJsonBound::Byte` | method |
| `NkEcrivainJsonBorne::Surcharges` | `NkWriterJsonBound::Overrides` | method |
| `NkEditableMesh::AddTri` | `NkEditableMesh::AddSort` | method |
| `NkEngineLayer::GetHUDTextesTraces` | `NkEngineLayer::GetHUDTextsTraces` | method |
| `NkEngineLayer::LirePointeurEtApplication` | `NkEngineLayer::ReadPointerAndApplication` | method |
| `NkEngineLayer::MutationCycleFige` | `NkEngineLayer::MutationFrozenCycle` | method |
| `NkEngineLayer::TracerLeHUD` | `NkEngineLayer::DrawHUD` | method |
| `NkGameModeSystem::SurPossession` | `NkGameModeSystem::OnPossession` | method |
| `NkMobilier::Charger` | `NkFurniture::Load` | method |
| `NkMobilier::Croisement` | `NkFurniture::Crossing` | method |
| `NkMobilier::Placer` | `NkFurniture::Place` | method |
| `NkMobilier::Trouver` | `NkFurniture::Find` | method |
| `NkOrigineRendu::Arrondi` | `NkRenderOrigin::Rounded` | method |
| `NkOrigineRendu::Origine` | `NkRenderOrigin::Origin` | method |
| `NkOrigineRendu::Recentrages` | `NkRenderOrigin::Recenterings` | method |
| `NkOrigineRendu::SetSeuil` | `NkRenderOrigin::SetThreshold` | method |
| `NkOrigineRendu::Seuil` | `NkRenderOrigin::Threshold` | method |
| `NkOrigineRendu::Suivre` | `NkRenderOrigin::Follow` | method |
| `NkOrigineRendu::VersMonde` | `NkRenderOrigin::ToWorld` | method |
| `NkOrigineRendu::VersRendu` | `NkRenderOrigin::ToRender` | method |
| `NkPhysicsSystem::Emettre` | `NkPhysicsSystem::Emit` | method |
| `NkPhysicsSystem::EntiteDuCorps` | `NkPhysicsSystem::BodyEntity` | method |
| `NkPhysicsSystem::Envoyer` | `NkPhysicsSystem::Send` | method |
| `NkPhysicsSystem::RendreOrphelins` | `NkPhysicsSystem::ReleaseOrphans` | method |
| `NkPhysicsSystem::RepereParent` | `NkPhysicsSystem::ParentFrame` | method |
| `NkPhysicsSystem::Retenir` | `NkPhysicsSystem::Retain` | method |
| `NkPhysicsSystem::SuivreContacts` | `NkPhysicsSystem::FollowContacts` | method |
| `NkPlayerInputSystem::Compacter` | `NkPlayerInputSystem::Compact` | method |
| `NkPlayerInputSystem::Tuer` | `NkPlayerInputSystem::Kill` | method |
| `NkPointerSystem::Envoyer` | `NkPointerSystem::Send` | method |
| `NkRenderSystem::GetContexte` | `NkRenderSystem::GetContext` | method |
| `NkRenderSystem::GetDureeTriMs` | `NkRenderSystem::GetSortDurationMs` | method |
| `NkRenderSystem::GetTriGardesPourOmbre` | `NkRenderSystem::GetKeptSortForShadow` | method |
| `NkRenderSystem::GetTriOtes` | `NkRenderSystem::GetSortRemoved` | method |
| `NkRenderSystem::LumieresDuMonde` | `NkRenderSystem::WorldLights` | method |
| `NkRenderSystem::PrecedenteDe` | `NkRenderSystem::Previous` | method |
| `NkRenderSystem::SetTempsScene` | `NkRenderSystem::SetSceneTime` | method |
| `NkRoutes::Aplanir` | `NkRoads::Flatten` | method |
| `NkRoutes::Hauteur` | `NkRoads::Height` | method |
| `NkRoutes::HauteurTriangles` | `NkRoads::HeightTriangles` | method |
| `NkRoutes::Lisser` | `NkRoads::Smooth` | method |
| `NkRoutes::PlusProche` | `NkRoads::Nearest` | method |
| `NkRoutes::Ruban` | `NkRoads::Ribbon` | method |
| `NkRoutes::Tracer` | `NkRoads::Draw` | method |
| `NkTerrainIle::Generer` | `NkIslandTerrain::Generate` | method |
| `NkTerrainIle::Hauteur` | `NkIslandTerrain::Height` | method |
| `NkTerrainIle::Mesurer` | `NkIslandTerrain::Measure` | method |
| `NkTerrainSystem::CentreMonde` | `NkTerrainSystem::WorldCenter` | method |
| `NkTerrainSystem::Demi` | `NkTerrainSystem::Half` | method |
| `NkTerrainSystem::DernieresStats` | `NkTerrainSystem::LastStats` | method |
| `NkTerrainSystem::HauteurGrille` | `NkTerrainSystem::GridHeight` | method |
| `NkTerrainSystem::HauteurNiveau` | `NkTerrainSystem::LevelHeight` | method |
| `NkTerrainSystem::Mettre` | `NkTerrainSystem::Refresh` | method |
| `NkTerrainSystem::Niveaux` | `NkTerrainSystem::Levels` | method |
| `NkTerrainSystem::Pas` | `NkTerrainSystem::Step` | method |
| `NkTerrainSystem::Paver` | `NkTerrainSystem::Tile` | method |
| `NkTerrainSystem::Recalculer` | `NkTerrainSystem::Recompute` | method |
| `NkTerrainSystem::SetCarte` | `NkTerrainSystem::SetMap` | method |
| `NkTerrainSystem::SetCouleurs` | `NkTerrainSystem::SetColors` | method |
| `NkTerrainSystem::SetCouture` | `NkTerrainSystem::SetSeam` | method |
| `NkTerrainSystem::SetMateriau` | `NkTerrainSystem::SetMaterial` | method |
| `NkTerrainSystem::SetTrouFixe` | `NkTerrainSystem::SetFixedHole` | method |
| `NkTerrainSystem::Sommets` | `NkTerrainSystem::Vertices` | method |
| `NkTerrainSystem::TrianglesAttendus` | `NkTerrainSystem::ExpectedTriangles` | method |
| `NkTerrainSystem::TrouX` | `NkTerrainSystem::HoleX` | method |
| `NkTerrainSystem::TrouZ` | `NkTerrainSystem::HoleZ` | method |
| `NkTraficLointain::Avancer` | `NkDistantTraffic::Advance` | method |
| `NkTraficLointain::DernieresStats` | `NkDistantTraffic::LastStats` | method |
| `NkTraficLointain::LongueurVoie` | `NkDistantTraffic::LaneLength` | method |
| `NkTraficLointain::NombreVoies` | `NkDistantTraffic::LaneCount` | method |
| `NkTraficLointain::Promues` | `NkDistantTraffic::Promoted` | method |
| `NkTraficLointain::Voie` | `NkDistantTraffic::Lane` | method |
| `NkTraficLointain::Voitures` | `NkDistantTraffic::Cars` | method |
| `NkTraficPromu::Arreter` | `NkPromotedTraffic::Stop` | method |
| `NkTraficPromu::Conduire` | `NkPromotedTraffic::Drive` | method |
| `NkTraficPromu::DernieresStats` | `NkPromotedTraffic::LastStats` | method |
| `NkTraficPromu::Ecart` | `NkPromotedTraffic::Gap` | method |
| `NkTraficPromu::Promus` | `NkPromotedTraffic::PromotedList` | method |
| `NkTraficPromu::Retirer` | `NkPromotedTraffic::Remove` | method |
| `NkTraficPromu::Synchroniser` | `NkPromotedTraffic::Synchronize` | method |
| `NkVegetationSystem::AdoucirCouleursCouronne` | `NkVegetationSystem::SoftenCrownColors` | method |
| `NkVegetationSystem::Arreter` | `NkVegetationSystem::Stop` | method |
| `NkVegetationSystem::ConstruireLot` | `NkVegetationSystem::BuildBatch` | method |
| `NkVegetationSystem::CourberNormalesCouronne` | `NkVegetationSystem::BendCrownNormals` | method |
| `NkVegetationSystem::DernieresStats` | `NkVegetationSystem::LastStats` | method |
| `NkVegetationSystem::DistanceNiveau` | `NkVegetationSystem::DistanceLevel` | method |
| `NkVegetationSystem::EcrireIndices` | `NkVegetationSystem::WriteIndices` | method |
| `NkVegetationSystem::ImposteurActif` | `NkVegetationSystem::ActiveImpostor` | method |
| `NkVegetationSystem::InstancesNombre` | `NkVegetationSystem::InstanceCount` | method |
| `NkVegetationSystem::Lots` | `NkVegetationSystem::Batches` | method |
| `NkVegetationSystem::Mettre` | `NkVegetationSystem::Refresh` | method |
| `NkVegetationSystem::NiveauDe` | `NkVegetationSystem::Level` | method |
| `NkVegetationSystem::Poser` | `NkVegetationSystem::Set` | method |
| `NkVegetationSystem::Qualite` | `NkVegetationSystem::Quality` | method |
| `NkVegetationSystem::Reserver` | `NkVegetationSystem::Reserve` | method |
| `NkVegetationSystem::SetReglages` | `NkVegetationSystem::SetSettings` | method |
| `NkVegetationSystem::Stats::Appels` | `NkVegetationSystem::Stats::Calls` | method |
| `NkVegetationSystem::TailleType` | `NkVegetationSystem::SizeType` | method |
| `NkVegetationSystem::TrianglesNiveau` | `NkVegetationSystem::TrianglesLevel` | method |
| `NkVegetationSystem::Vue::Voit` | `NkVegetationSystem::View::Sees` | method |
| `NkVisibilitySystem::Envoyer` | `NkVisibilitySystem::Send` | method |
| `NkWaterSystem::Paver` | `NkWaterSystem::Tile` | method |
| `NkWaterSystem::SetFond` | `NkWaterSystem::SetBackground` | method |
| `noge::NkVehicleTuningDoc::LisBool` | `noge::NkVehicleTuningDoc::ReadBool` | method |
| `noge::NkVehicleTuningDoc::LisFloat` | `noge::NkVehicleTuningDoc::ReadFloat` | method |
| `nogedemo::NogeDemoApp::CodeSortie` | `nogedemo::NogeDemoApp::ExitCode` | method |
| `nogedemo::NogeDemoApp::ExecuterDemandes` | `nogedemo::NogeDemoApp::ExecuteRequests` | method |
| `nogedemo::NogeDemoApp::PiloterBancMouvement` | `nogedemo::NogeDemoApp::DriveBenchMovement` | method |
| `nogedemo::NogeDemoApp::PiloterCapture` | `nogedemo::NogeDemoApp::DriveCapture` | method |
| `nogedemo::NogeDemoApp::VerifierCapture` | `nogedemo::NogeDemoApp::CheckCapture` | method |
| `posteconduite::PosteApp::AngleVolant` | `posteconduite::CockpitApp::SteeringWheelAngle` | method |
| `posteconduite::PosteApp::CodeSortie` | `posteconduite::CockpitApp::ExitCode` | method |
| `posteconduite::PosteApp::ConstruireDecor` | `posteconduite::CockpitApp::BuildScenery` | method |
| `posteconduite::PosteApp::ConstruirePoste` | `posteconduite::CockpitApp::BuildCockpit` | method |
| `posteconduite::PosteApp::Juger` | `posteconduite::CockpitApp::Judge` | method |
| `posteconduite::PosteApp::PiloterCapture` | `posteconduite::CockpitApp::DriveCapture` | method |
| `posteconduite::PosteApp::PoserPoste` | `posteconduite::CockpitApp::PlaceCockpit` | method |
| `scripts::NkBlueprintEdition::AjouterVariable` | `scripts::NkBlueprintEditing::AddVariable` | method |
| `scripts::NkBlueprintEdition::Chemin` | `scripts::NkBlueprintEditing::Path` | method |
| `scripts::NkBlueprintEdition::Decrire` | `scripts::NkBlueprintEditing::Describe` | method |
| `scripts::NkBlueprintEdition::Enregistrer` | `scripts::NkBlueprintEditing::Register` | method |
| `scripts::NkBlueprintEdition::Evenements` | `scripts::NkBlueprintEditing::Events` | method |
| `scripts::NkBlueprintEdition::InsererApres` | `scripts::NkBlueprintEditing::InsertAfter` | method |
| `scripts::NkBlueprintEdition::Modifie` | `scripts::NkBlueprintEditing::Modified` | method |
| `scripts::NkBlueprintEdition::Ouvrir` | `scripts::NkBlueprintEditing::Open` | method |
| `scripts::NkBlueprintEdition::PoserDefautVariable` | `scripts::NkBlueprintEditing::SetVariableDefault` | method |
| `scripts::NkBlueprintEdition::PoserTexte` | `scripts::NkBlueprintEditing::SetText` | method |
| `scripts::NkBlueprintEdition::PoserValeurEntree` | `scripts::NkBlueprintEditing::SetInputValue` | method |
| `scripts::NkBlueprintEdition::SupprimerNoeud` | `scripts::NkBlueprintEditing::DeleteNode` | method |
| `scripts::NkBlueprintEdition::SupprimerVariable` | `scripts::NkBlueprintEditing::DeleteVariable` | method |
| `scripts::NkBlueprintEdition::Texte` | `scripts::NkBlueprintEditing::Text` | method |
| `scripts::NkComportementScript::Acteur` | `scripts::NkScriptBehaviour::Actor` | method |
| `scripts::NkComportementScript::Appel` | `scripts::NkScriptBehaviour::Call` | method |
| `scripts::NkComportementScript::AppelComportement` | `scripts::NkScriptBehaviour::BehaviourCall` | method |
| `scripts::NkComportementScript::AppelDeuxStyles` | `scripts::NkScriptBehaviour::CallTwoStyles` | method |
| `scripts::NkComportementScript::Desarmer` | `scripts::NkScriptBehaviour::Disarm` | method |
| `scripts::NkHoteAngelScript::AbonnementsOuverts` | `scripts::NkAngelScriptHost::OpenSubscriptions` | method |
| `scripts::NkHoteAngelScript::Abonner` | `scripts::NkAngelScriptHost::Subscribe` | method |
| `scripts::NkHoteAngelScript::Ajouter` | `scripts::NkAngelScriptHost::Add` | method |
| `scripts::NkHoteAngelScript::Appeler` | `scripts::NkAngelScriptHost::Call` | method |
| `scripts::NkHoteAngelScript::AppelerMethodeParNom` | `scripts::NkAngelScriptHost::CallMethodByName` | method |
| `scripts::NkHoteAngelScript::AppelerRappel` | `scripts::NkAngelScriptHost::CallCallback` | method |
| `scripts::NkHoteAngelScript::Attacher` | `scripts::NkAngelScriptHost::Attach` | method |
| `scripts::NkHoteAngelScript::AttendreConditionScript` | `scripts::NkAngelScriptHost::WaitConditionScript` | method |
| `scripts::NkHoteAngelScript::AttendreScript` | `scripts::NkAngelScriptHost::WaitScript` | method |
| `scripts::NkHoteAngelScript::Avancer` | `scripts::NkAngelScriptHost::Advance` | method |
| `scripts::NkHoteAngelScript::Charger` | `scripts::NkAngelScriptHost::Load` | method |
| `scripts::NkHoteAngelScript::ConnaitClasse` | `scripts::NkAngelScriptHost::ClassKnows` | method |
| `scripts::NkHoteAngelScript::CycleSysteme` | `scripts::NkAngelScriptHost::CycleSystem` | method |
| `scripts::NkHoteAngelScript::DecrireApi` | `scripts::NkAngelScriptHost::DescribeApi` | method |
| `scripts::NkHoteAngelScript::DecrireSysteme` | `scripts::NkAngelScriptHost::DescribeSystem` | method |
| `scripts::NkHoteAngelScript::Desabonner` | `scripts::NkAngelScriptHost::Unsubscribe` | method |
| `scripts::NkHoteAngelScript::DesabonnerObjet` | `scripts::NkAngelScriptHost::UnsubscribeObject` | method |
| `scripts::NkHoteAngelScript::Ecrire` | `scripts::NkAngelScriptHost::Write` | method |
| `scripts::NkHoteAngelScript::Emettre` | `scripts::NkAngelScriptHost::Emit` | method |
| `scripts::NkHoteAngelScript::ExecuterSysteme` | `scripts::NkAngelScriptHost::ExecuteSystem` | method |
| `scripts::NkHoteAngelScript::FermerAbonnements` | `scripts::NkAngelScriptHost::CloseSubscriptions` | method |
| `scripts::NkHoteAngelScript::IdComposant` | `scripts::NkAngelScriptHost::ComponentId` | method |
| `scripts::NkHoteAngelScript::IdEvenement` | `scripts::NkAngelScriptHost::IdEvent` | method |
| `scripts::NkHoteAngelScript::InscrireSystemes` | `scripts::NkAngelScriptHost::RegisterSystems` | method |
| `scripts::NkHoteAngelScript::InvoquerScript` | `scripts::NkAngelScriptHost::InvokeScript` | method |
| `scripts::NkHoteAngelScript::Liberer` | `scripts::NkAngelScriptHost::Release` | method |
| `scripts::NkHoteAngelScript::LibererInstance` | `scripts::NkAngelScriptHost::ReleaseInstance` | method |
| `scripts::NkHoteAngelScript::LierEntreeScript` | `scripts::NkAngelScriptHost::LinkScriptInput` | method |
| `scripts::NkHoteAngelScript::LierScript` | `scripts::NkAngelScriptHost::LinkScript` | method |
| `scripts::NkHoteAngelScript::Lire` | `scripts::NkAngelScriptHost::Read` | method |
| `scripts::NkHoteAngelScript::LireClasse` | `scripts::NkAngelScriptHost::ReadClass` | method |
| `scripts::NkHoteAngelScript::LireDonnees` | `scripts::NkAngelScriptHost::ReadData` | method |
| `scripts::NkHoteAngelScript::LireSysteme` | `scripts::NkAngelScriptHost::ReadSystem` | method |
| `scripts::NkHoteAngelScript::MinuterieScript` | `scripts::NkAngelScriptHost::ScriptTimer` | method |
| `scripts::NkHoteAngelScript::NombreClasses` | `scripts::NkAngelScriptHost::ClassCount` | method |
| `scripts::NkHoteAngelScript::NombreComposants` | `scripts::NkAngelScriptHost::ComponentCount` | method |
| `scripts::NkHoteAngelScript::NombreEvenements` | `scripts::NkAngelScriptHost::EventCount` | method |
| `scripts::NkHoteAngelScript::NombreSystemes` | `scripts::NkAngelScriptHost::SystemCount` | method |
| `scripts::NkHoteAngelScript::NomSysteme` | `scripts::NkAngelScriptHost::SystemName` | method |
| `scripts::NkHoteAngelScript::PasCoroutine` | `scripts::NkAngelScriptHost::StepCoroutine` | method |
| `scripts::NkHoteAngelScript::SurEvenementBrut` | `scripts::NkAngelScriptHost::OnRawEvent` | method |
| `scripts::NkHoteAngelScript::Trouver` | `scripts::NkAngelScriptHost::Find` | method |
| `scripts::NkHoteAngelScript::TrouverClasse` | `scripts::NkAngelScriptHost::FindClass` | method |
| `scripts::NkHoteAngelScript::UnAppel` | `scripts::NkAngelScriptHost::EntityCall` | method |
| `scripts::NkHoteBlueprint::AbonnementsOuverts` | `scripts::NkBlueprintHost::OpenSubscriptions` | method |
| `scripts::NkHoteBlueprint::Abonner` | `scripts::NkBlueprintHost::Subscribe` | method |
| `scripts::NkHoteBlueprint::ActiverDebogage` | `scripts::NkBlueprintHost::EnableDebug` | method |
| `scripts::NkHoteBlueprint::Afficher` | `scripts::NkBlueprintHost::Show` | method |
| `scripts::NkHoteBlueprint::AjouterPointArret` | `scripts::NkBlueprintHost::AddBreakpoint` | method |
| `scripts::NkHoteBlueprint::AnnulerParNom` | `scripts::NkBlueprintHost::CancelByName` | method |
| `scripts::NkHoteBlueprint::AppelerRappel` | `scripts::NkBlueprintHost::CallCallback` | method |
| `scripts::NkHoteBlueprint::ArreterCoroutine` | `scripts::NkBlueprintHost::StopCoroutine` | method |
| `scripts::NkHoteBlueprint::Attacher` | `scripts::NkBlueprintHost::Attach` | method |
| `scripts::NkHoteBlueprint::AttacherAvecValeurs` | `scripts::NkBlueprintHost::AttachWithValues` | method |
| `scripts::NkHoteBlueprint::Attendre` | `scripts::NkBlueprintHost::Wait` | method |
| `scripts::NkHoteBlueprint::AttendreCondition` | `scripts::NkBlueprintHost::WaitCondition` | method |
| `scripts::NkHoteBlueprint::AvancerMessagesEcran` | `scripts::NkBlueprintHost::AdvanceScreenMessages` | method |
| `scripts::NkHoteBlueprint::AvancerTimelines` | `scripts::NkBlueprintHost::AdvanceTimelines` | method |
| `scripts::NkHoteBlueprint::Charger` | `scripts::NkBlueprintHost::Load` | method |
| `scripts::NkHoteBlueprint::ConnaitClasse` | `scripts::NkBlueprintHost::ClassKnows` | method |
| `scripts::NkHoteBlueprint::Construire` | `scripts::NkBlueprintHost::Build` | method |
| `scripts::NkHoteBlueprint::ConstruireTable` | `scripts::NkBlueprintHost::BuildTable` | method |
| `scripts::NkHoteBlueprint::Courante` | `scripts::NkBlueprintHost::Current` | method |
| `scripts::NkHoteBlueprint::CycleSysteme` | `scripts::NkBlueprintHost::CycleSystem` | method |
| `scripts::NkHoteBlueprint::Debogueur` | `scripts::NkBlueprintHost::Debugger` | method |
| `scripts::NkHoteBlueprint::DeclarerEvenements` | `scripts::NkBlueprintHost::DeclareEvents` | method |
| `scripts::NkHoteBlueprint::DecrireApi` | `scripts::NkBlueprintHost::DescribeApi` | method |
| `scripts::NkHoteBlueprint::DecrireSysteme` | `scripts::NkBlueprintHost::DescribeSystem` | method |
| `scripts::NkHoteBlueprint::Demandeur` | `scripts::NkBlueprintHost::Requester` | method |
| `scripts::NkHoteBlueprint::Demarrer` | `scripts::NkBlueprintHost::Start` | method |
| `scripts::NkHoteBlueprint::Desabonner` | `scripts::NkBlueprintHost::Unsubscribe` | method |
| `scripts::NkHoteBlueprint::Diffuseur` | `scripts::NkBlueprintHost::Broadcaster` | method |
| `scripts::NkHoteBlueprint::EffacerMinuterie` | `scripts::NkBlueprintHost::EraseTimer` | method |
| `scripts::NkHoteBlueprint::Emettre` | `scripts::NkBlueprintHost::Emit` | method |
| `scripts::NkHoteBlueprint::EstDeClasse` | `scripts::NkBlueprintHost::IsOfClass` | method |
| `scripts::NkHoteBlueprint::EstPrivee` | `scripts::NkBlueprintHost::IsPrivate` | method |
| `scripts::NkHoteBlueprint::EstReglable` | `scripts::NkBlueprintHost::IsAdjustable` | method |
| `scripts::NkHoteBlueprint::EvaluerCondition` | `scripts::NkBlueprintHost::EvaluateCondition` | method |
| `scripts::NkHoteBlueprint::ExecuterSysteme` | `scripts::NkBlueprintHost::ExecuteSystem` | method |
| `scripts::NkHoteBlueprint::FermerAbonnements` | `scripts::NkBlueprintHost::CloseSubscriptions` | method |
| `scripts::NkHoteBlueprint::FermerAbonnementsDe` | `scripts::NkBlueprintHost::CloseSubscriptionsOf` | method |
| `scripts::NkHoteBlueprint::FonctionDe` | `scripts::NkBlueprintHost::Function` | method |
| `scripts::NkHoteBlueprint::GesteTimeline` | `scripts::NkBlueprintHost::GestureTimeline` | method |
| `scripts::NkHoteBlueprint::IdEvenement` | `scripts::NkBlueprintHost::IdEvent` | method |
| `scripts::NkHoteBlueprint::Implemente` | `scripts::NkBlueprintHost::Implemented` | method |
| `scripts::NkHoteBlueprint::InscrireSystemes` | `scripts::NkBlueprintHost::RegisterSystems` | method |
| `scripts::NkHoteBlueprint::InvocationParNom` | `scripts::NkBlueprintHost::InvocationByName` | method |
| `scripts::NkHoteBlueprint::InvoquerParNom` | `scripts::NkBlueprintHost::InvokeByName` | method |
| `scripts::NkHoteBlueprint::Jouer` | `scripts::NkBlueprintHost::Play` | method |
| `scripts::NkHoteBlueprint::JournalNiveau` | `scripts::NkBlueprintHost::LogLevel` | method |
| `scripts::NkHoteBlueprint::Lancer` | `scripts::NkBlueprintHost::Launch` | method |
| `scripts::NkHoteBlueprint::LancerCoroutineParNom` | `scripts::NkBlueprintHost::LaunchCoroutineByName` | method |
| `scripts::NkHoteBlueprint::LibererInstance` | `scripts::NkBlueprintHost::ReleaseInstance` | method |
| `scripts::NkHoteBlueprint::LierEntreeParNom` | `scripts::NkBlueprintHost::LinkInputByName` | method |
| `scripts::NkHoteBlueprint::LierParNom` | `scripts::NkBlueprintHost::LinkByName` | method |
| `scripts::NkHoteBlueprint::LivrerMessage` | `scripts::NkBlueprintHost::DeliverMessage` | method |
| `scripts::NkHoteBlueprint::MessagesEcran` | `scripts::NkBlueprintHost::MessagesScreen` | method |
| `scripts::NkHoteBlueprint::MinuterieParNom` | `scripts::NkBlueprintHost::TimerByName` | method |
| `scripts::NkHoteBlueprint::NatifsGeneres` | `scripts::NkBlueprintHost::GeneratedNatives` | method |
| `scripts::NkHoteBlueprint::NombreArguments` | `scripts::NkBlueprintHost::ArgumentCount` | method |
| `scripts::NkHoteBlueprint::NombreClasses` | `scripts::NkBlueprintHost::ClassCount` | method |
| `scripts::NkHoteBlueprint::NomNiveauJournal` | `scripts::NkBlueprintHost::LogLevelName` | method |
| `scripts::NkHoteBlueprint::NomSysteme` | `scripts::NkBlueprintHost::SystemName` | method |
| `scripts::NkHoteBlueprint::PasCoroutine` | `scripts::NkBlueprintHost::StepCoroutine` | method |
| `scripts::NkHoteBlueprint::PoserReel` | `scripts::NkBlueprintHost::SetReal` | method |
| `scripts::NkHoteBlueprint::PoserValeurInstance` | `scripts::NkBlueprintHost::SetInstanceValue` | method |
| `scripts::NkHoteBlueprint::PoserVariable` | `scripts::NkBlueprintHost::SetVariable` | method |
| `scripts::NkHoteBlueprint::Reconstruire` | `scripts::NkBlueprintHost::Rebuild` | method |
| `scripts::NkHoteBlueprint::Repondre` | `scripts::NkBlueprintHost::Respond` | method |
| `scripts::NkHoteBlueprint::RetablirVariable` | `scripts::NkBlueprintHost::RestoreVariable` | method |
| `scripts::NkHoteBlueprint::SetJournalNiveaux` | `scripts::NkBlueprintHost::SetLogLevels` | method |
| `scripts::NkHoteBlueprint::SetNiveauJournal` | `scripts::NkBlueprintHost::SetLogLevel` | method |
| `scripts::NkHoteBlueprint::SurEvenementBrut` | `scripts::NkBlueprintHost::OnRawEvent` | method |
| `scripts::NkHoteBlueprint::TempsTimeline` | `scripts::NkBlueprintHost::TimelineTime` | method |
| `scripts::NkHoteBlueprint::TrouverClasse` | `scripts::NkBlueprintHost::FindClass` | method |
| `scripts::NkHoteBlueprint::ValeurInstanceValide` | `scripts::NkBlueprintHost::InstanceValueValid` | method |
| `scripts::NkHoteBlueprint::ValeurSuivie` | `scripts::NkBlueprintHost::TrackedValue` | method |
| `scripts::NkHoteBlueprint::VariablesReglables` | `scripts::NkBlueprintHost::AdjustableVariables` | method |
| `scripts::NkHoteLua::AbonnementsOuverts` | `scripts::NkLuaHost::OpenSubscriptions` | method |
| `scripts::NkHoteLua::Abonner` | `scripts::NkLuaHost::Subscribe` | method |
| `scripts::NkHoteLua::Ajouter` | `scripts::NkLuaHost::Add` | method |
| `scripts::NkHoteLua::Appel` | `scripts::NkLuaHost::Call` | method |
| `scripts::NkHoteLua::AppelerRappel` | `scripts::NkLuaHost::CallCallback` | method |
| `scripts::NkHoteLua::Attacher` | `scripts::NkLuaHost::Attach` | method |
| `scripts::NkHoteLua::Avancer` | `scripts::NkLuaHost::Advance` | method |
| `scripts::NkHoteLua::CalculerDisposition` | `scripts::NkLuaHost::ComputeLayout` | method |
| `scripts::NkHoteLua::Charger` | `scripts::NkLuaHost::Load` | method |
| `scripts::NkHoteLua::ConnaitClasse` | `scripts::NkLuaHost::ClassKnows` | method |
| `scripts::NkHoteLua::CreerSystemes` | `scripts::NkLuaHost::CreateSystems` | method |
| `scripts::NkHoteLua::CycleSysteme` | `scripts::NkLuaHost::CycleSystem` | method |
| `scripts::NkHoteLua::DeclarerClasse` | `scripts::NkLuaHost::DeclareClass` | method |
| `scripts::NkHoteLua::DeclarerDonnees` | `scripts::NkLuaHost::DeclareData` | method |
| `scripts::NkHoteLua::DeclarerSysteme` | `scripts::NkLuaHost::DeclareSystem` | method |
| `scripts::NkHoteLua::DecrireApi` | `scripts::NkLuaHost::DescribeApi` | method |
| `scripts::NkHoteLua::DecrireSysteme` | `scripts::NkLuaHost::DescribeSystem` | method |
| `scripts::NkHoteLua::Desabonner` | `scripts::NkLuaHost::Unsubscribe` | method |
| `scripts::NkHoteLua::DesabonnerObjet` | `scripts::NkLuaHost::UnsubscribeObject` | method |
| `scripts::NkHoteLua::Ecrire` | `scripts::NkLuaHost::Write` | method |
| `scripts::NkHoteLua::Emettre` | `scripts::NkLuaHost::Emit` | method |
| `scripts::NkHoteLua::ExecuterSysteme` | `scripts::NkLuaHost::ExecuteSystem` | method |
| `scripts::NkHoteLua::Fermer` | `scripts::NkLuaHost::Close` | method |
| `scripts::NkHoteLua::FermerAbonnements` | `scripts::NkLuaHost::CloseSubscriptions` | method |
| `scripts::NkHoteLua::IdComposant` | `scripts::NkLuaHost::ComponentId` | method |
| `scripts::NkHoteLua::IdEvenement` | `scripts::NkLuaHost::IdEvent` | method |
| `scripts::NkHoteLua::InscrireSystemes` | `scripts::NkLuaHost::RegisterSystems` | method |
| `scripts::NkHoteLua::InvoquerLua` | `scripts::NkLuaHost::InvokeLua` | method |
| `scripts::NkHoteLua::LibererInstance` | `scripts::NkLuaHost::ReleaseInstance` | method |
| `scripts::NkHoteLua::LierEntreeLua` | `scripts::NkLuaHost::LinkLuaInput` | method |
| `scripts::NkHoteLua::LierLua` | `scripts::NkLuaHost::LinkLua` | method |
| `scripts::NkHoteLua::Lire` | `scripts::NkLuaHost::Read` | method |
| `scripts::NkHoteLua::LireDonnees` | `scripts::NkLuaHost::ReadData` | method |
| `scripts::NkHoteLua::MinuterieLua` | `scripts::NkLuaHost::LuaTimer` | method |
| `scripts::NkHoteLua::NombreClasses` | `scripts::NkLuaHost::ClassCount` | method |
| `scripts::NkHoteLua::NombreComposants` | `scripts::NkLuaHost::ComponentCount` | method |
| `scripts::NkHoteLua::NombreEvenements` | `scripts::NkLuaHost::EventCount` | method |
| `scripts::NkHoteLua::NombreSystemes` | `scripts::NkLuaHost::SystemCount` | method |
| `scripts::NkHoteLua::NomSysteme` | `scripts::NkLuaHost::SystemName` | method |
| `scripts::NkHoteLua::PasCoroutineLua` | `scripts::NkLuaHost::StepCoroutineLua` | method |
| `scripts::NkHoteLua::PousserDonnees` | `scripts::NkLuaHost::PushData` | method |
| `scripts::NkHoteLua::SurEvenementBrut` | `scripts::NkLuaHost::OnRawEvent` | method |
| `scripts::NkHoteLua::Trouver` | `scripts::NkLuaHost::Find` | method |
| `scripts::NkHoteLua::TrouverClasse` | `scripts::NkLuaHost::FindClass` | method |
| `scripts::NkHoteLua::UnAppel` | `scripts::NkLuaHost::EntityCall` | method |
| `scripts::NkHotePocketPy::AbonnementsOuverts` | `scripts::NkPocketPyHost::OpenSubscriptions` | method |
| `scripts::NkHotePocketPy::Abonner` | `scripts::NkPocketPyHost::Subscribe` | method |
| `scripts::NkHotePocketPy::Activer` | `scripts::NkPocketPyHost::Enable` | method |
| `scripts::NkHotePocketPy::Ajouter` | `scripts::NkPocketPyHost::Add` | method |
| `scripts::NkHotePocketPy::AppelerMethode` | `scripts::NkPocketPyHost::CallMethod` | method |
| `scripts::NkHotePocketPy::AppelerRappel` | `scripts::NkPocketPyHost::CallCallback` | method |
| `scripts::NkHotePocketPy::Attacher` | `scripts::NkPocketPyHost::Attach` | method |
| `scripts::NkHotePocketPy::Avancer` | `scripts::NkPocketPyHost::Advance` | method |
| `scripts::NkHotePocketPy::Charger` | `scripts::NkPocketPyHost::Load` | method |
| `scripts::NkHotePocketPy::ConnaitClasse` | `scripts::NkPocketPyHost::ClassKnows` | method |
| `scripts::NkHotePocketPy::Courant` | `scripts::NkPocketPyHost::Current` | method |
| `scripts::NkHotePocketPy::CycleSysteme` | `scripts::NkPocketPyHost::CycleSystem` | method |
| `scripts::NkHotePocketPy::DecrireApi` | `scripts::NkPocketPyHost::DescribeApi` | method |
| `scripts::NkHotePocketPy::DecrireSysteme` | `scripts::NkPocketPyHost::DescribeSystem` | method |
| `scripts::NkHotePocketPy::DepuisObjet` | `scripts::NkPocketPyHost::ObjectFrom` | method |
| `scripts::NkHotePocketPy::Desabonner` | `scripts::NkPocketPyHost::Unsubscribe` | method |
| `scripts::NkHotePocketPy::DesabonnerObjet` | `scripts::NkPocketPyHost::UnsubscribeObject` | method |
| `scripts::NkHotePocketPy::Ecrire` | `scripts::NkPocketPyHost::Write` | method |
| `scripts::NkHotePocketPy::Emettre` | `scripts::NkPocketPyHost::Emit` | method |
| `scripts::NkHotePocketPy::ExecuterSysteme` | `scripts::NkPocketPyHost::ExecuteSystem` | method |
| `scripts::NkHotePocketPy::Fermer` | `scripts::NkPocketPyHost::Close` | method |
| `scripts::NkHotePocketPy::FermerAbonnements` | `scripts::NkPocketPyHost::CloseSubscriptions` | method |
| `scripts::NkHotePocketPy::Garder` | `scripts::NkPocketPyHost::Keep` | method |
| `scripts::NkHotePocketPy::IdComposant` | `scripts::NkPocketPyHost::ComponentId` | method |
| `scripts::NkHotePocketPy::IdEvenement` | `scripts::NkPocketPyHost::IdEvent` | method |
| `scripts::NkHotePocketPy::InscrireSystemes` | `scripts::NkPocketPyHost::RegisterSystems` | method |
| `scripts::NkHotePocketPy::InvoquerPy` | `scripts::NkPocketPyHost::InvokePy` | method |
| `scripts::NkHotePocketPy::Lacher` | `scripts::NkPocketPyHost::Release` | method |
| `scripts::NkHotePocketPy::LibererInstance` | `scripts::NkPocketPyHost::ReleaseInstance` | method |
| `scripts::NkHotePocketPy::LierEntreePy` | `scripts::NkPocketPyHost::LinkPyInput` | method |
| `scripts::NkHotePocketPy::LierPy` | `scripts::NkPocketPyHost::LinkPy` | method |
| `scripts::NkHotePocketPy::Lire` | `scripts::NkPocketPyHost::Read` | method |
| `scripts::NkHotePocketPy::LireClasse` | `scripts::NkPocketPyHost::ReadClass` | method |
| `scripts::NkHotePocketPy::LireClasseCopie` | `scripts::NkPocketPyHost::ReadClassCopy` | method |
| `scripts::NkHotePocketPy::LireDonnees` | `scripts::NkPocketPyHost::ReadData` | method |
| `scripts::NkHotePocketPy::LireSysteme` | `scripts::NkPocketPyHost::ReadSystem` | method |
| `scripts::NkHotePocketPy::MinuteriePy` | `scripts::NkPocketPyHost::PyTimer` | method |
| `scripts::NkHotePocketPy::NombreClasses` | `scripts::NkPocketPyHost::ClassCount` | method |
| `scripts::NkHotePocketPy::NombreComposants` | `scripts::NkPocketPyHost::ComponentCount` | method |
| `scripts::NkHotePocketPy::NombreEvenements` | `scripts::NkPocketPyHost::EventCount` | method |
| `scripts::NkHotePocketPy::NombreSystemes` | `scripts::NkPocketPyHost::SystemCount` | method |
| `scripts::NkHotePocketPy::NomSysteme` | `scripts::NkPocketPyHost::SystemName` | method |
| `scripts::NkHotePocketPy::NoterException` | `scripts::NkPocketPyHost::RecordException` | method |
| `scripts::NkHotePocketPy::PasCoroutinePy` | `scripts::NkPocketPyHost::StepCoroutinePy` | method |
| `scripts::NkHotePocketPy::PositionDeClasse` | `scripts::NkPocketPyHost::ClassPosition` | method |
| `scripts::NkHotePocketPy::Pret` | `scripts::NkPocketPyHost::Ready` | method |
| `scripts::NkHotePocketPy::Reprendre` | `scripts::NkPocketPyHost::Resume` | method |
| `scripts::NkHotePocketPy::SurEvenementBrut` | `scripts::NkPocketPyHost::OnRawEvent` | method |
| `scripts::NkHotePocketPy::Trouver` | `scripts::NkPocketPyHost::Find` | method |
| `scripts::NkHotePocketPy::TrouverClasse` | `scripts::NkPocketPyHost::FindClass` | method |
| `scripts::NkHotePocketPy::UnAppel` | `scripts::NkPocketPyHost::EntityCall` | method |
| `scripts::NkHotePocketPy::VersObjet` | `scripts::NkPocketPyHost::ToObject` | method |
| `scripts::NkHoteScript::AjouterForce` | `scripts::NkScriptHost::AddForce` | method |
| `scripts::NkHoteScript::AjouterImpulsion` | `scripts::NkScriptHost::AddImpulse` | method |
| `scripts::NkHoteScript::AnnulerInvocations` | `scripts::NkScriptHost::CancelInvocations` | method |
| `scripts::NkHoteScript::Apparaitre` | `scripts::NkScriptHost::Appear` | method |
| `scripts::NkHoteScript::AppelerRappel` | `scripts::NkScriptHost::CallCallback` | method |
| `scripts::NkHoteScript::AppliquerDegats` | `scripts::NkScriptHost::ApplyDamage` | method |
| `scripts::NkHoteScript::AppliquerDegatsRadiaux` | `scripts::NkScriptHost::ApplyRadialDamage` | method |
| `scripts::NkHoteScript::ArreterTachesDe` | `scripts::NkScriptHost::StopTasksOf` | method |
| `scripts::NkHoteScript::Attacher` | `scripts::NkScriptHost::Attach` | method |
| `scripts::NkHoteScript::ChargerDonnee` | `scripts::NkScriptHost::LoadData` | method |
| `scripts::NkHoteScript::ChargerScene` | `scripts::NkScriptHost::LoadScene` | method |
| `scripts::NkHoteScript::ConnaitClasse` | `scripts::NkScriptHost::ClassKnows` | method |
| `scripts::NkHoteScript::CycleSysteme` | `scripts::NkScriptHost::CycleSystem` | method |
| `scripts::NkHoteScript::DecrireApi` | `scripts::NkScriptHost::DescribeApi` | method |
| `scripts::NkHoteScript::DecrireSysteme` | `scripts::NkScriptHost::DescribeSystem` | method |
| `scripts::NkHoteScript::Delier` | `scripts::NkScriptHost::Unbind` | method |
| `scripts::NkHoteScript::DelierDelegue` | `scripts::NkScriptHost::UnbindDelegate` | method |
| `scripts::NkHoteScript::DerniereErreur` | `scripts::NkScriptHost::LastError` | method |
| `scripts::NkHoteScript::DesabonnerObjet` | `scripts::NkScriptHost::UnsubscribeObject` | method |
| `scripts::NkHoteScript::DesarmerSystemes` | `scripts::NkScriptHost::DisarmSystems` | method |
| `scripts::NkHoteScript::DesarmerTout` | `scripts::NkScriptHost::DisarmAll` | method |
| `scripts::NkHoteScript::DessinerRectangle` | `scripts::NkScriptHost::DrawRectangle` | method |
| `scripts::NkHoteScript::DessinerTexte` | `scripts::NkScriptHost::DrawScreenText` | method |
| `scripts::NkHoteScript::Detruire` | `scripts::NkScriptHost::DestroyEntity` | method |
| `scripts::NkHoteScript::DiffuserDelegue` | `scripts::NkScriptHost::BroadcastDelegate` | method |
| `scripts::NkHoteScript::EcrireChamp` | `scripts::NkScriptHost::WriteField` | method |
| `scripts::NkHoteScript::Entrees` | `scripts::NkScriptHost::Inputs` | method |
| `scripts::NkHoteScript::EstVivant` | `scripts::NkScriptHost::IsAlive` | method |
| `scripts::NkHoteScript::ExecuterSysteme` | `scripts::NkScriptHost::ExecuteSystem` | method |
| `scripts::NkHoteScript::FermerAbonnements` | `scripts::NkScriptHost::CloseSubscriptions` | method |
| `scripts::NkHoteScript::Inscrire` | `scripts::NkScriptHost::Register` | method |
| `scripts::NkHoteScript::InscrireUnSysteme` | `scripts::NkScriptHost::RegisterSystem` | method |
| `scripts::NkHoteScript::InvocationEnCours` | `scripts::NkScriptHost::InvocationInProgress` | method |
| `scripts::NkHoteScript::Invoquer` | `scripts::NkScriptHost::Invoke` | method |
| `scripts::NkHoteScript::JouerSon` | `scripts::NkScriptHost::PlaySoundClip` | method |
| `scripts::NkHoteScript::Journal` | `scripts::NkScriptHost::Log` | method |
| `scripts::NkHoteScript::LancerCoroutine` | `scripts::NkScriptHost::LaunchCoroutine` | method |
| `scripts::NkHoteScript::LancerRayon` | `scripts::NkScriptHost::CastRay` | method |
| `scripts::NkHoteScript::LibererInstance` | `scripts::NkScriptHost::ReleaseInstance` | method |
| `scripts::NkHoteScript::Lier` | `scripts::NkScriptHost::Link` | method |
| `scripts::NkHoteScript::LierDelegue` | `scripts::NkScriptHost::LinkDelegate` | method |
| `scripts::NkHoteScript::LierPhysique` | `scripts::NkScriptHost::LinkPhysics` | method |
| `scripts::NkHoteScript::LierScenes` | `scripts::NkScriptHost::LinkScenes` | method |
| `scripts::NkHoteScript::LierSortieSon` | `scripts::NkScriptHost::LinkSoundOutput` | method |
| `scripts::NkHoteScript::LireChamp` | `scripts::NkScriptHost::ReadField` | method |
| `scripts::NkHoteScript::LireVitesse` | `scripts::NkScriptHost::ReadSpeed` | method |
| `scripts::NkHoteScript::Loger` | `scripts::NkScriptHost::Host` | method |
| `scripts::NkHoteScript::MateriauCarte` | `scripts::NkScriptHost::MaterialMap` | method |
| `scripts::NkHoteScript::MateriauCarteTexture` | `scripts::NkScriptHost::MaterialTextureMap` | method |
| `scripts::NkHoteScript::MateriauCouleur` | `scripts::NkScriptHost::MaterialColor` | method |
| `scripts::NkHoteScript::MateriauGraphe` | `scripts::NkScriptHost::MaterialGraph` | method |
| `scripts::NkHoteScript::MateriauOublier` | `scripts::NkScriptHost::MaterialForget` | method |
| `scripts::NkHoteScript::MateriauScalaire` | `scripts::NkScriptHost::MaterialScalar` | method |
| `scripts::NkHoteScript::Minuterie` | `scripts::NkScriptHost::Timer` | method |
| `scripts::NkHoteScript::Minuteries` | `scripts::NkScriptHost::Timers` | method |
| `scripts::NkHoteScript::Monde` | `scripts::NkScriptHost::World` | method |
| `scripts::NkHoteScript::NomScene` | `scripts::NkScriptHost::SceneName` | method |
| `scripts::NkHoteScript::NomSysteme` | `scripts::NkScriptHost::SystemName` | method |
| `scripts::NkHoteScript::NoterErreur` | `scripts::NkScriptHost::RecordError` | method |
| `scripts::NkHoteScript::PasDuMonde` | `scripts::NkScriptHost::WorldStep` | method |
| `scripts::NkHoteScript::RechargerScene` | `scripts::NkScriptHost::ReloadScene` | method |
| `scripts::NkHoteScript::Retirer` | `scripts::NkScriptHost::Remove` | method |
| `scripts::NkHoteScript::ScriptsVivants` | `scripts::NkScriptHost::LiveScripts` | method |
| `scripts::NkHoteScript::SetJournal` | `scripts::NkScriptHost::SetLog` | method |
| `scripts::NkHoteScript::SonsJoues` | `scripts::NkScriptHost::PlayedSounds` | method |
| `scripts::NkHoteScript::SystemeInscrit` | `scripts::NkScriptHost::RegisteredSystem` | method |
| `scripts::NkHoteScript::TempsDeJeu` | `scripts::NkScriptHost::GameTime` | method |
| `scripts::NkHoteScript::TracerDebogage` | `scripts::NkScriptHost::DrawDebug` | method |
| `scripts::NkHoteScript::TracesDebogage` | `scripts::NkScriptHost::TracesDebug` | method |
| `scripts::NkHoteScript::VieillirTracesDebogage` | `scripts::NkScriptHost::AgeDebugTraces` | method |
| `scripts::NkModeleGrapheBlueprint::AjouterNoeud` | `scripts::NkBlueprintGraphModel::AddNode` | method |
| `scripts::NkModeleGrapheBlueprint::Annuler` | `scripts::NkBlueprintGraphModel::Cancel` | method |
| `scripts::NkModeleGrapheBlueprint::AttributAVenir` | `scripts::NkBlueprintGraphModel::UpcomingAttribute` | method |
| `scripts::NkModeleGrapheBlueprint::Charger` | `scripts::NkBlueprintGraphModel::Load` | method |
| `scripts::NkModeleGrapheBlueprint::Chercher` | `scripts::NkBlueprintGraphModel::FindNodes` | method |
| `scripts::NkModeleGrapheBlueprint::CommencerGroupe` | `scripts::NkBlueprintGraphModel::BeginGroup` | method |
| `scripts::NkModeleGrapheBlueprint::Commettre` | `scripts::NkBlueprintGraphModel::Commit` | method |
| `scripts::NkModeleGrapheBlueprint::ConstruirePalette` | `scripts::NkBlueprintGraphModel::BuildPalette` | method |
| `scripts::NkModeleGrapheBlueprint::DeclarerEvenement` | `scripts::NkBlueprintGraphModel::DeclareEvent` | method |
| `scripts::NkModeleGrapheBlueprint::DeclarerFonction` | `scripts::NkBlueprintGraphModel::DeclareFunction` | method |
| `scripts::NkModeleGrapheBlueprint::DeclarerVariable` | `scripts::NkBlueprintGraphModel::DeclareVariable` | method |
| `scripts::NkModeleGrapheBlueprint::Delier` | `scripts::NkBlueprintGraphModel::Unbind` | method |
| `scripts::NkModeleGrapheBlueprint::Deplacer` | `scripts::NkBlueprintGraphModel::Move` | method |
| `scripts::NkModeleGrapheBlueprint::DeplacerPlusieurs` | `scripts::NkBlueprintGraphModel::MoveSeveral` | method |
| `scripts::NkModeleGrapheBlueprint::DisposerOuvert` | `scripts::NkBlueprintGraphModel::LayoutOpen` | method |
| `scripts::NkModeleGrapheBlueprint::EffacerValeur` | `scripts::NkBlueprintGraphModel::EraseValue` | method |
| `scripts::NkModeleGrapheBlueprint::Enregistrer` | `scripts::NkBlueprintGraphModel::Register` | method |
| `scripts::NkModeleGrapheBlueprint::EnregistrerFichier` | `scripts::NkBlueprintGraphModel::RegisterFile` | method |
| `scripts::NkModeleGrapheBlueprint::EnregistrerTypes` | `scripts::NkBlueprintGraphModel::RegisterTypes` | method |
| `scripts::NkModeleGrapheBlueprint::EntreeDuNoeud` | `scripts::NkBlueprintGraphModel::NodeInput` | method |
| `scripts::NkModeleGrapheBlueprint::EntreePalette` | `scripts::NkBlueprintGraphModel::InputPalette` | method |
| `scripts::NkModeleGrapheBlueprint::EntreesDeCategorie` | `scripts::NkBlueprintGraphModel::CategoryInputs` | method |
| `scripts::NkModeleGrapheBlueprint::FinirGroupe` | `scripts::NkBlueprintGraphModel::FinishGroup` | method |
| `scripts::NkModeleGrapheBlueprint::Fonction` | `scripts::NkBlueprintGraphModel::Function` | method |
| `scripts::NkModeleGrapheBlueprint::Graphe` | `scripts::NkBlueprintGraphModel::Graph` | method |
| `scripts::NkModeleGrapheBlueprint::Instantane` | `scripts::NkBlueprintGraphModel::TakeSnapshot` | method |
| `scripts::NkModeleGrapheBlueprint::LireAttributsEnCommentaire` | `scripts::NkBlueprintGraphModel::ReadAttributesInComment` | method |
| `scripts::NkModeleGrapheBlueprint::NombreFonctions` | `scripts::NkBlueprintGraphModel::FunctionCount` | method |
| `scripts::NkModeleGrapheBlueprint::NombrePalette` | `scripts::NkBlueprintGraphModel::PaletteCount` | method |
| `scripts::NkModeleGrapheBlueprint::NombreVariables` | `scripts::NkBlueprintGraphModel::VariableCount` | method |
| `scripts::NkModeleGrapheBlueprint::OublierDeclarations` | `scripts::NkBlueprintGraphModel::ForgetDeclarations` | method |
| `scripts::NkModeleGrapheBlueprint::OuvrirTexte` | `scripts::NkBlueprintGraphModel::OpenText` | method |
| `scripts::NkModeleGrapheBlueprint::PoserAttributVariable` | `scripts::NkBlueprintGraphModel::SetVariableAttribute` | method |
| `scripts::NkModeleGrapheBlueprint::PoserValeur` | `scripts::NkBlueprintGraphModel::SetValue` | method |
| `scripts::NkModeleGrapheBlueprint::ProfondeurAnnuler` | `scripts::NkBlueprintGraphModel::CancelDepth` | method |
| `scripts::NkModeleGrapheBlueprint::ProfondeurRefaire` | `scripts::NkBlueprintGraphModel::RedoDepth` | method |
| `scripts::NkModeleGrapheBlueprint::RangerVariableDansPalette` | `scripts::NkBlueprintGraphModel::StoreVariableInPalette` | method |
| `scripts::NkModeleGrapheBlueprint::Refaire` | `scripts::NkBlueprintGraphModel::Redo` | method |
| `scripts::NkModeleGrapheBlueprint::Relier` | `scripts::NkBlueprintGraphModel::Link` | method |
| `scripts::NkModeleGrapheBlueprint::Relire` | `scripts::NkBlueprintGraphModel::Reread` | method |
| `scripts::NkModeleGrapheBlueprint::RelireFichier` | `scripts::NkBlueprintGraphModel::RereadFile` | method |
| `scripts::NkModeleGrapheBlueprint::RepartirHistorique` | `scripts::NkBlueprintGraphModel::DistributeHistory` | method |
| `scripts::NkModeleGrapheBlueprint::Restaurer` | `scripts::NkBlueprintGraphModel::Restore` | method |
| `scripts::NkModeleGrapheBlueprint::RetirerNoeud` | `scripts::NkBlueprintGraphModel::RemoveNode` | method |
| `scripts::NkModeleGrapheBlueprint::RetirerPlusieurs` | `scripts::NkBlueprintGraphModel::RemoveSeveral` | method |
| `scripts::NkModeleGrapheBlueprint::TrouverDansPalette` | `scripts::NkBlueprintGraphModel::FindInPalette` | method |
| `scripts::NkModeleGrapheBlueprint::Valider` | `scripts::NkBlueprintGraphModel::Validate` | method |
| `scripts::NkModeleGrapheBlueprint::VersTexte` | `scripts::NkBlueprintGraphModel::ToText` | method |
| `scripts::NkScenesGestionnaire::Courante` | `scripts::NkScenesManager::Current` | method |
| `scripts::NkScenesGestionnaire::Demander` | `scripts::NkScenesManager::Request` | method |
| `scripts::NkScenesGestionnaire::DemanderRechargement` | `scripts::NkScenesManager::RequestReload` | method |
| `scripts::NkScenesGestionnaire::Gestionnaire` | `scripts::NkScenesManager::Manager` | method |
| `scripts::NkScenesScript::Courante` | `scripts::NkScenesScript::Current` | method |
| `scripts::NkScenesScript::Demander` | `scripts::NkScenesScript::Request` | method |
| `scripts::NkScenesScript::DemanderRechargement` | `scripts::NkScenesScript::RequestReload` | method |
| `scripts::NkSortieSonScript::Jouer` | `scripts::NkScriptSoundOutput::Play` | method |
| `scripts::NkSourceBlueprint::AppliquerEcart` | `scripts::NkSourceBlueprint::ApplyGap` | method |
| `scripts::NkSourceBlueprint::DerniersGestes` | `scripts::NkSourceBlueprint::LastGestures` | method |
| `scripts::NkSourceBlueprint::Domaine` | `scripts::NkSourceBlueprint::Domain` | method |
| `scripts::NkSourceBlueprint::Graphe` | `scripts::NkSourceBlueprint::Graph` | method |
| `scripts::NkSourceBlueprint::Modele` | `scripts::NkSourceBlueprint::Model` | method |
| `scripts::NkSourceBlueprint::NatureDe` | `scripts::NkSourceBlueprint::KindOf` | method |
| `scripts::NkSourceBlueprint::Poser` | `scripts::NkSourceBlueprint::Set` | method |
| `scripts::NkSourceBlueprint::Toucher` | `scripts::NkSourceBlueprint::Touch` | method |
| `scripts::NkSystemeScript::Desarmer` | `scripts::NkScriptedSystem::Disarm` | method |
| `scripts::NkSystemeScript::Indice` | `scripts::NkScriptedSystem::Index` | method |
| `banc_mat4::BancPose::autre` | `banc_mat4::BancPose::other` | field |
| `banc_mat4::BancPose::cible` | `banc_mat4::BancPose::target` | field |
| `banc_mat4::BancPose::copie` | `banc_mat4::BancPose::copy` | field |
| `ecs::NkActorHote::mActeur` | `ecs::NkActorHost::mActor` | field |
| `ecs::NkActorHote::mCommence` | `ecs::NkActorHost::mStarted` | field |
| `ecs::NkAppelBehaviour::entite` | `ecs::NkBehaviourCall::entity` | field |
| `ecs::NkBehaviourFixedSystem::mAppels` | `ecs::NkBehaviourFixedSystem::mCalls` | field |
| `ecs::NkBehaviourHost::actif` | `ecs::NkBehaviourHost::active` | field |
| `ecs::NkBehaviourLateSystem::mAppels` | `ecs::NkBehaviourLateSystem::mCalls` | field |
| `ecs::NkBehaviourSystem::mAppels` | `ecs::NkBehaviourSystem::mCalls` | field |
| `ecs::NkCameraMatrices::avant` | `ecs::NkCameraMatrices::forward` | field |
| `ecs::NkCameraMatrices::haut` | `ecs::NkCameraMatrices::up` | field |
| `ecs::NkCameraMatrices::vue` | `ecs::NkCameraMatrices::view` | field |
| `ecs::NkCameraMatrices::vueProjection` | `ecs::NkCameraMatrices::viewProjection` | field |
| `ecs::NkComposantsGardes::noms` | `ecs::NkKeptComponents::names` | field |
| `ecs::NkComposantsGardes::ordre` | `ecs::NkKeptComponents::order` | field |
| `ecs::NkCoroutineScheduler::Coroutine::aLiberer` | `ecs::NkCoroutineScheduler::Coroutine::aRelease` | field |
| `ecs::NkCoroutineScheduler::Coroutine::attente` | `ecs::NkCoroutineScheduler::Coroutine::pending` | field |
| `ecs::NkCoroutineScheduler::Coroutine::echeance` | `ecs::NkCoroutineScheduler::Coroutine::deadline` | field |
| `ecs::NkCoroutineScheduler::Coroutine::enCours` | `ecs::NkCoroutineScheduler::Coroutine::inProgress` | field |
| `ecs::NkCoroutineScheduler::Coroutine::liberation` | `ecs::NkCoroutineScheduler::Coroutine::release` | field |
| `ecs::NkCoroutineScheduler::Coroutine::morte` | `ecs::NkCoroutineScheduler::Coroutine::dead` | field |
| `ecs::NkCoroutineScheduler::Coroutine::pas` | `ecs::NkCoroutineScheduler::Coroutine::step` | field |
| `ecs::NkCoroutineScheduler::Coroutine::proprietaire` | `ecs::NkCoroutineScheduler::Coroutine::owner` | field |
| `ecs::NkCoroutineScheduler::mDansTick` | `ecs::NkCoroutineScheduler::mInTick` | field |
| `ecs::NkCoroutineScheduler::mProfondeur` | `ecs::NkCoroutineScheduler::mDepth` | field |
| `ecs::NkCoroutineScheduler::mSuivant` | `ecs::NkCoroutineScheduler::mNext` | field |
| `ecs::NkCoroutineScheduler::mTemps` | `ecs::NkCoroutineScheduler::mTime` | field |
| `ecs::NkCSharpScriptAdapter::mDernier` | `ecs::NkCSharpScriptAdapter::mLast` | field |
| `ecs::NkCSharpScriptAdapter::mDerniereFaute` | `ecs::NkCSharpScriptAdapter::mLastFault` | field |
| `ecs::NkCSharpScriptAdapter::mNbAppels` | `ecs::NkCSharpScriptAdapter::mCallCount` | field |
| `ecs::NkCSharpScriptAdapter::mNbFautes` | `ecs::NkCSharpScriptAdapter::mFaultCount` | field |
| `ecs::NkCSharpScriptAdapter::mNbRelayes` | `ecs::NkCSharpScriptAdapter::mRelayedCount` | field |
| `ecs::NkCSharpScriptAdapter::mNeufs` | `ecs::NkCSharpScriptAdapter::mNew` | field |
| `ecs::NkDemandeEffet::axeX` | `ecs::NkEffectRequest::axisX` | field |
| `ecs::NkDemandeEffet::axeY` | `ecs::NkEffectRequest::axisY` | field |
| `ecs::NkDemandeEffet::chemin` | `ecs::NkEffectRequest::path` | field |
| `ecs::NkEffetFabrique::additif` | `ecs::NkBuiltEffect::additive` | field |
| `ecs::NkEffetFabrique::plafond` | `ecs::NkBuiltEffect::cap` | field |
| `ecs::NkEffetFabrique::raison` | `ecs::NkBuiltEffect::reason` | field |
| `ecs::NkEffetFabrique::stockage` | `ecs::NkBuiltEffect::storage` | field |
| `ecs::NkHUDCanvas::mCommandes` | `ecs::NkHUDCanvas::mCommands` | field |
| `ecs::NkInputBinder::mMonde` | `ecs::NkInputBinder::mWorld` | field |
| `ecs::NkInputBinder::mPion` | `ecs::NkInputBinder::mPawn` | field |
| `ecs::NkInputBinder::mProprietaire` | `ecs::NkInputBinder::mOwner` | field |
| `ecs::NkMulticastDelegate::Entree::mort` | `ecs::NkMulticastDelegate::Input::dead` | field |
| `ecs::NkMulticastDelegate::mEntrees` | `ecs::NkMulticastDelegate::mInputs` | field |
| `ecs::NkMulticastDelegate::mProfondeur` | `ecs::NkMulticastDelegate::mDepth` | field |
| `ecs::NkMulticastDelegate::mSuivant` | `ecs::NkMulticastDelegate::mNext` | field |
| `ecs::NkObjectDelegates::Liaison::aLiberer` | `ecs::NkObjectDelegates::Binding::aRelease` | field |
| `ecs::NkObjectDelegates::Liaison::cible` | `ecs::NkObjectDelegates::Binding::target` | field |
| `ecs::NkObjectDelegates::Liaison::ecouteur` | `ecs::NkObjectDelegates::Binding::listener` | field |
| `ecs::NkObjectDelegates::Liaison::enCours` | `ecs::NkObjectDelegates::Binding::inProgress` | field |
| `ecs::NkObjectDelegates::Liaison::liberation` | `ecs::NkObjectDelegates::Binding::release` | field |
| `ecs::NkObjectDelegates::Liaison::morte` | `ecs::NkObjectDelegates::Binding::dead` | field |
| `ecs::NkObjectDelegates::Liaison::nom` | `ecs::NkObjectDelegates::Binding::name` | field |
| `ecs::NkObjectDelegates::mLiaisons` | `ecs::NkObjectDelegates::mBindings` | field |
| `ecs::NkObjectDelegates::mProfondeur` | `ecs::NkObjectDelegates::mDepth` | field |
| `ecs::NkObjectDelegates::mSuivant` | `ecs::NkObjectDelegates::mNext` | field |
| `ecs::NkParticleEmitter::effet` | `ecs::NkParticleEmitter::effect` | field |
| `ecs::NkPythonBridge::mDemarreParNous` | `ecs::NkPythonBridge::mStartedByUs` | field |
| `ecs::NkPythonScriptAdapter::mDernier` | `ecs::NkPythonScriptAdapter::mLast` | field |
| `ecs::NkPythonScriptAdapter::mNbAppels` | `ecs::NkPythonScriptAdapter::mCallCount` | field |
| `ecs::NkPythonScriptAdapter::mNbFautes` | `ecs::NkPythonScriptAdapter::mFaultCount` | field |
| `ecs::NkPythonScriptAdapter::mNbRelayes` | `ecs::NkPythonScriptAdapter::mRelayedCount` | field |
| `ecs::NkScriptComponent::mEveille` | `ecs::NkScriptComponent::mAwake` | field |
| `ecs::NkScriptHost::actif` | `ecs::NkScriptHost::active` | field |
| `ecs::NkScriptHost::entite` | `ecs::NkScriptHost::entity` | field |
| `ecs::NkScriptHost::monde` | `ecs::NkScriptHost::world` | field |
| `ecs::NkTimerManager::mDernierPas` | `ecs::NkTimerManager::mLastStep` | field |
| `ecs::NkTimerManager::Minuterie::aLiberer` | `ecs::NkTimerManager::Timer::aRelease` | field |
| `ecs::NkTimerManager::Minuterie::boucle` | `ecs::NkTimerManager::Timer::loop` | field |
| `ecs::NkTimerManager::Minuterie::echeance` | `ecs::NkTimerManager::Timer::deadline` | field |
| `ecs::NkTimerManager::Minuterie::enCours` | `ecs::NkTimerManager::Timer::inProgress` | field |
| `ecs::NkTimerManager::Minuterie::enPause` | `ecs::NkTimerManager::Timer::paused` | field |
| `ecs::NkTimerManager::Minuterie::liberation` | `ecs::NkTimerManager::Timer::release` | field |
| `ecs::NkTimerManager::Minuterie::morte` | `ecs::NkTimerManager::Timer::dead` | field |
| `ecs::NkTimerManager::Minuterie::periode` | `ecs::NkTimerManager::Timer::period` | field |
| `ecs::NkTimerManager::Minuterie::prochainTick` | `ecs::NkTimerManager::Timer::nextTick` | field |
| `ecs::NkTimerManager::Minuterie::proprietaire` | `ecs::NkTimerManager::Timer::owner` | field |
| `ecs::NkTimerManager::Minuterie::rappel` | `ecs::NkTimerManager::Timer::callback` | field |
| `ecs::NkTimerManager::Minuterie::resteEnPause` | `ecs::NkTimerManager::Timer::staysPaused` | field |
| `ecs::NkTimerManager::mMinuteries` | `ecs::NkTimerManager::mTimers` | field |
| `ecs::NkTimerManager::mProfondeur` | `ecs::NkTimerManager::mDepth` | field |
| `ecs::NkTimerManager::mSuivant` | `ecs::NkTimerManager::mNext` | field |
| `ecs::NkTimerManager::mTemps` | `ecs::NkTimerManager::mTime` | field |
| `ecs::python_natif::AppelEnCours::mAvant` | `ecs::python_native::CallInProgress::mBefore` | field |
| `ecs::python_natif::AppelEnCours::mEtat` | `ecs::python_native::CallInProgress::mState` | field |
| `ecs::python_natif::VerrouGIL::mEtat` | `ecs::python_native::GILLock::mState` | field |
| `eprouvette::Envol::apres` | `eprouvette::Takeoff::after` | field |
| `eprouvette::Envol::groundeEnLair` | `eprouvette::Takeoff::groundedInAir` | field |
| `eprouvette::Envol::leveA` | `eprouvette::Takeoff::raisedA` | field |
| `eprouvette::Envol::mesure` | `eprouvette::Takeoff::measure` | field |
| `eprouvette::Envol::poids` | `eprouvette::Takeoff::weight` | field |
| `eprouvette::Envol::solSous` | `eprouvette::Takeoff::groundBelow` | field |
| `eprouvette::Etat::penteLisible` | `eprouvette::State::readableSlope` | field |
| `eprouvette::Etat::penteLueDeg` | `eprouvette::State::readSlopeDeg` | field |
| `eprouvette::Etat::planteD` | `eprouvette::State::plantedD` | field |
| `eprouvette::Etat::planteG` | `eprouvette::State::plantedG` | field |
| `eprouvette::Etat::solDroiteY` | `eprouvette::State::groundRightY` | field |
| `eprouvette::Etat::solGaucheY` | `eprouvette::State::groundLeftY` | field |
| `eprouvette::Etat::solLisible` | `eprouvette::State::readableGround` | field |
| `eprouvette::Etat::solSousPiedD` | `eprouvette::State::groundBelowFootD` | field |
| `eprouvette::Etat::solSousPiedG` | `eprouvette::State::groundBelowFootG` | field |
| `eprouvette::Etat::solTracable` | `eprouvette::State::traceableGround` | field |
| `eprouvette::Hanche::apres1` | `eprouvette::Hip::after1` | field |
| `eprouvette::Hanche::apres200` | `eprouvette::Hip::after200` | field |
| `eprouvette::Hanche::apres30` | `eprouvette::Hip::after30` | field |
| `eprouvette::Hanche::avant` | `eprouvette::Hip::before` | field |
| `eprouvette::Hanche::corrPiedD` | `eprouvette::Hip::corrFootD` | field |
| `eprouvette::Hanche::corrPiedG` | `eprouvette::Hip::corrFootG` | field |
| `eprouvette::Hanche::mesure` | `eprouvette::Hip::measure` | field |
| `eprouvette::Import::cuisse` | `eprouvette::Import::thigh` | field |
| `eprouvette::Import::indiceAbsent` | `eprouvette::Import::indexAbsent` | field |
| `eprouvette::Import::mollet` | `eprouvette::Import::calf` | field |
| `eprouvette::Import::osAvecParent` | `eprouvette::Import::boneWithParent` | field |
| `eprouvette::Import::osNommes` | `eprouvette::Import::namedBones` | field |
| `eprouvette::Import::pied` | `eprouvette::Import::foot` | field |
| `eprouvette::Import::piedLocalY` | `eprouvette::Import::footLocalY` | field |
| `eprouvette::Import::piedMondeY` | `eprouvette::Import::footWorldY` | field |
| `eprouvette::Import::refus` | `eprouvette::Import::refusal` | field |
| `eprouvette::OsNomme::indice` | `eprouvette::NamedBone::index` | field |
| `eprouvette::OsNomme::nom` | `eprouvette::NamedBone::name` | field |
| `eprouvette::SurPente::penteLueDeg` | `eprouvette::OnSlope::readSlopeDeg` | field |
| `eprouvette::SurPente::piedXMonde` | `eprouvette::OnSlope::footXWorld` | field |
| `eprouvette::SurPente::piedY` | `eprouvette::OnSlope::footY` | field |
| `eprouvette::SurPente::solY` | `eprouvette::OnSlope::groundY` | field |
| `hudtrace::Espion::genre` | `hudtrace::Spy::kind` | field |
| `hudtrace::Espion::texte` | `hudtrace::Spy::text` | field |
| `iledemo::CarteIle::pas` | `iledemo::IslandMap::step` | field |
| `iledemo::CarteIle::remplie` | `iledemo::IslandMap::filled` | field |
| `iledemo::IleApp::mAttente` | `iledemo::IslandApp::mPending` | field |
| `iledemo::IleApp::mBanc` | `iledemo::IslandApp::mBench` | field |
| `iledemo::IleApp::mCaisse` | `iledemo::IslandApp::mCrate` | field |
| `iledemo::IleApp::mCamDroite` | `iledemo::IslandApp::mCamRight` | field |
| `iledemo::IleApp::mCameraFixe` | `iledemo::IslandApp::mFixedCamera` | field |
| `iledemo::IleApp::mCamHaut` | `iledemo::IslandApp::mCamTop` | field |
| `iledemo::IleApp::mCamRegard` | `iledemo::IslandApp::mCamLook` | field |
| `iledemo::IleApp::mChaine` | `iledemo::IslandApp::mString` | field |
| `iledemo::IleApp::mChronoArme` | `iledemo::IslandApp::mChronoWeapon` | field |
| `iledemo::IleApp::mCible` | `iledemo::IslandApp::mTarget` | field |
| `iledemo::IleApp::mConsigne` | `iledemo::IslandApp::mSetpoint` | field |
| `iledemo::IleApp::mCouche` | `iledemo::IslandApp::mOverlay` | field |
| `iledemo::IleApp::mEau` | `iledemo::IslandApp::mWater` | field |
| `iledemo::IleApp::mEchelon` | `iledemo::IslandApp::mRung` | field |
| `iledemo::IleApp::mEcrite` | `iledemo::IslandApp::mWritten` | field |
| `iledemo::IleApp::mFiche` | `iledemo::IslandApp::mSheet` | field |
| `iledemo::IleApp::mHauteurs` | `iledemo::IslandApp::mHeights` | field |
| `iledemo::IleApp::mIle` | `iledemo::IslandApp::mIsland` | field |
| `iledemo::IleApp::mLignes` | `iledemo::IslandApp::mLines` | field |
| `iledemo::IleApp::mLots` | `iledemo::IslandApp::mBatches` | field |
| `iledemo::IleApp::mMer` | `iledemo::IslandApp::mSea` | field |
| `iledemo::IleApp::mMerActive` | `iledemo::IslandApp::mSeaActive` | field |
| `iledemo::IleApp::mMonde` | `iledemo::IslandApp::mWorld` | field |
| `iledemo::IleApp::mMsMer` | `iledemo::IslandApp::mMsSea` | field |
| `iledemo::IleApp::mMsTerrainEnvoi` | `iledemo::IslandApp::mMsTerrainSend` | field |
| `iledemo::IleApp::mNbRoues` | `iledemo::IslandApp::mWheelCount` | field |
| `iledemo::IleApp::mNiveauxRecalcules` | `iledemo::IslandApp::mRecomputedLevels` | field |
| `iledemo::IleApp::MobEntite::niveau` | `iledemo::IslandApp::MobEntity::level` | field |
| `iledemo::IleApp::mOrigine` | `iledemo::IslandApp::mOrigin` | field |
| `iledemo::IleApp::mPoursuite` | `iledemo::IslandApp::mChase` | field |
| `iledemo::IleApp::mRelue` | `iledemo::IslandApp::mReread` | field |
| `iledemo::IleApp::mRoues` | `iledemo::IslandApp::mWheels` | field |
| `iledemo::IleApp::mRoutes` | `iledemo::IslandApp::mRoads` | field |
| `iledemo::IleApp::mRubans` | `iledemo::IslandApp::mRibbons` | field |
| `iledemo::IleApp::mRubansCoin` | `iledemo::IslandApp::mCornerRibbons` | field |
| `iledemo::IleApp::mSoleil` | `iledemo::IslandApp::mSun` | field |
| `iledemo::IleApp::mSoleilIntensite` | `iledemo::IslandApp::mSunIntensity` | field |
| `iledemo::IleApp::mSondeGIChemin` | `iledemo::IslandApp::mGIProbePath` | field |
| `iledemo::IleApp::mSondeGIFaite` | `iledemo::IslandApp::mGIProbeDone` | field |
| `iledemo::IleApp::mTableLodChemin` | `iledemo::IslandApp::mLodTablePath` | field |
| `iledemo::IleApp::mTemps` | `iledemo::IslandApp::mTime` | field |
| `iledemo::IleApp::mValeursFinies` | `iledemo::IslandApp::mFinishedValues` | field |
| `iledemo::IleApp::mVoiture` | `iledemo::IslandApp::mCar` | field |
| `iledemo::IleApp::mVoitureVisible` | `iledemo::IslandApp::mCarVisible` | field |
| `iledemo::MesureClip::couvertureFausse` | `iledemo::ClipMeasure::wrongCoverage` | field |
| `iledemo::MesureClip::fenteMax` | `iledemo::ClipMeasure::maxSlot` | field |
| `iledemo::MesureClip::msMoy` | `iledemo::ClipMeasure::msAvg` | field |
| `iledemo::MesureClip::msPic` | `iledemo::ClipMeasure::msPeak` | field |
| `iledemo::MesureClip::msPicTraversee` | `iledemo::ClipMeasure::msCrossingPeak` | field |
| `iledemo::MesureClip::msRecalcul` | `iledemo::ClipMeasure::msRecompute` | field |
| `iledemo::MesureClip::recalculs` | `iledemo::ClipMeasure::recomputes` | field |
| `iledemo::MesureClip::trianglesFaux` | `iledemo::ClipMeasure::wrongTriangles` | field |
| `iledemo::MesureOrigine::errMoy` | `iledemo::OriginMeasure::errAvg` | field |
| `iledemo::MesureOrigine::recentrages` | `iledemo::OriginMeasure::recenterings` | field |
| `iledemo::MesureOrigine::tremble` | `iledemo::OriginMeasure::jitter` | field |
| `iledemo::Options::aerienne` | `iledemo::Options::aerial` | field |
| `iledemo::Options::bancMouvement` | `iledemo::Options::movementBench` | field |
| `iledemo::Options::decorVide` | `iledemo::Options::emptyScenery` | field |
| `iledemo::Options::fiche` | `iledemo::Options::sheet` | field |
| `iledemo::Options::ile` | `iledemo::Options::island` | field |
| `iledemo::Options::mer` | `iledemo::Options::sea` | field |
| `iledemo::Options::mobilier` | `iledemo::Options::furniture` | field |
| `iledemo::Options::origine` | `iledemo::Options::origin` | field |
| `iledemo::Options::quartier` | `iledemo::Options::district` | field |
| `iledemo::Options::routes` | `iledemo::Options::roads` | field |
| `iledemo::RoutesIleInfo::est` | `iledemo::IslandRoadsInfo::is` | field |
| `iledemo::RoutesIleInfo::nord` | `iledemo::IslandRoadsInfo::north` | field |
| `iledemo::RoutesIleInfo::ouest` | `iledemo::IslandRoadsInfo::west` | field |
| `iledemo::RoutesIleInfo::sud` | `iledemo::IslandRoadsInfo::south` | field |
| `jeu_genere::Poison::degatsParS` | `jeu_genere::Poison::damageByS` | field |
| `jeu_genere::Poison::resteS` | `jeu_genere::Poison::remainingS` | field |
| `jeu_genere::Vie::regenParS` | `jeu_genere::Life::regenByS` | field |
| `monde_brut::Lu::apresRetrait` | `raw_world::ReadResult::afterRemoval` | field |
| `monde_brut::Lu::migre` | `raw_world::ReadResult::migrates` | field |
| `monde_brut::Pas::decalageRegen` | `raw_world::Step::offsetRegen` | field |
| `monde_brut::Recu::dernier` | `raw_world::Received::last` | field |
| `monde_brut::Recu::nombre` | `raw_world::Received::count` | field |
| `monde_brut::Temoin::valeur` | `raw_world::Witness::value` | field |
| `monjeu::Poison::degatsParS` | `monjeu::Poison::damageByS` | field |
| `monjeu::Poison::resteS` | `monjeu::Poison::remainingS` | field |
| `monjeu::Vie::regenParS` | `monjeu::Life::regenByS` | field |
| `NkApplication::mBoucle` | `NkApplication::mLoop` | field |
| `NkApplication::mDansImage` | `NkApplication::mInImage` | field |
| `NkApplication::NkEtatBoucle::fenetreH` | `NkApplication::NkLoopState::windowH` | field |
| `NkApplication::NkEtatBoucle::fenetreW` | `NkApplication::NkLoopState::windowW` | field |
| `NkApplication::NkEtatBoucle::pasImage` | `NkApplication::NkLoopState::stepImage` | field |
| `NkApplicationConfig::expositionAuto` | `NkApplicationConfig::autoExposure` | field |
| `NkApplicationConfig::renduRealiste` | `NkApplicationConfig::realisticRender` | field |
| `NkArbreCuit::boite` | `NkBakedTree::box` | field |
| `NkArbreCuit::empreinte` | `NkBakedTree::fingerprint` | field |
| `NkArbreCuit::essence` | `NkBakedTree::species` | field |
| `NkArbreCuit::graine` | `NkBakedTree::seed` | field |
| `NkArbreCuit::hauteur` | `NkBakedTree::height` | field |
| `NkArbreCuit::niveaux` | `NkBakedTree::levels` | field |
| `NkArbreCuit::rayon` | `NkBakedTree::radius` | field |
| `NkArbreCuitNiveau::pieces` | `NkBakedTreeLevel::parts` | field |
| `NkArbreCuitPiece::genre` | `NkBakedTreePart::kind` | field |
| `NkArbreCuitTexture::genre` | `NkBakedTreeTexture::kind` | field |
| `NkArbreCuitTexture::nom` | `NkBakedTreeTexture::name` | field |
| `NkAUMapping::au` | `NkAUMapping::to` | field |
| `NkBancMouvement::mArme` | `NkMovementBench::mWeapon` | field |
| `NkBancMouvement::mCarte` | `NkMovementBench::mMap` | field |
| `NkBancMouvement::mCible` | `NkMovementBench::mTarget` | field |
| `NkBancMouvement::mCompteur` | `NkMovementBench::mCounter` | field |
| `NkBancMouvement::mD2Ombre` | `NkMovementBench::mD2Shadow` | field |
| `NkBancMouvement::mEcart` | `NkMovementBench::mGap` | field |
| `NkBancMouvement::mEcartPrecedent` | `NkMovementBench::mPreviousGap` | field |
| `NkBancMouvement::mEchelle` | `NkMovementBench::mScale` | field |
| `NkBancMouvement::mEnChauffe` | `NkMovementBench::mInWarmup` | field |
| `NkBancMouvement::mFini` | `NkMovementBench::mFinished` | field |
| `NkBancMouvement::mLPlein` | `NkMovementBench::mLFull` | field |
| `NkBancMouvement::mMasque` | `NkMovementBench::mMask` | field |
| `NkBancMouvement::mMasquePret` | `NkMovementBench::mReadyMask` | field |
| `NkBancMouvement::mMoy` | `NkMovementBench::mAvg` | field |
| `NkBancMouvement::mNbCarte` | `NkMovementBench::mMapCount` | field |
| `NkBancMouvement::mNbClign` | `NkMovementBench::mBlinkCount` | field |
| `NkBancMouvement::mNbClignF` | `NkMovementBench::mBlinkCountF` | field |
| `NkBancMouvement::mNbClignH` | `NkMovementBench::mBlinkCountH` | field |
| `NkBancMouvement::mNbClignOmbre` | `NkMovementBench::mShadowBlinkCount` | field |
| `NkBancMouvement::mNbD2` | `NkMovementBench::mD2Count` | field |
| `NkBancMouvement::mNbEcart` | `NkMovementBench::mGapCount` | field |
| `NkBancMouvement::mNbF` | `NkMovementBench::mFCount` | field |
| `NkBancMouvement::mNbH` | `NkMovementBench::mHCount` | field |
| `NkBancMouvement::mNbInst` | `NkMovementBench::mInstCount` | field |
| `NkBancMouvement::mNbInstF` | `NkMovementBench::mInstFCount` | field |
| `NkBancMouvement::mNbInstH` | `NkMovementBench::mInstHCount` | field |
| `NkBancMouvement::mOmb` | `NkMovementBench::mShd` | field |
| `NkBancMouvement::mPartOmbre` | `NkMovementBench::mShadowPart` | field |
| `NkBancMouvement::mPasse` | `NkMovementBench::mPass` | field |
| `NkBancMouvement::mPlein` | `NkMovementBench::mFull` | field |
| `NkBancMouvement::mPrecedente` | `NkMovementBench::mPrevious` | field |
| `NkBancMouvement::mPrecedenteValide` | `NkMovementBench::mPreviousValid` | field |
| `NkBancMouvement::mReferencePrete` | `NkMovementBench::mReferenceReady` | field |
| `NkBancMouvement::mSansOmbres` | `NkMovementBench::mNoShadows` | field |
| `NkBancMouvement::mSommeD2` | `NkMovementBench::mSumD2` | field |
| `NkBancMouvement::mSommeD2F` | `NkMovementBench::mSumD2F` | field |
| `NkBancMouvement::mSommeD2H` | `NkMovementBench::mSumD2H` | field |
| `NkBancMouvement::mSommeD2Ombre` | `NkMovementBench::mShadowD2Sum` | field |
| `NkBancMouvement::mSommeEcart` | `NkMovementBench::mGapSum` | field |
| `NkBancMouvement::mSommeInst` | `NkMovementBench::mSumInst` | field |
| `NkBancMouvement::mSommeInstF` | `NkMovementBench::mSumInstF` | field |
| `NkBancMouvement::mSommeInstH` | `NkMovementBench::mSumInstH` | field |
| `NkBancMouvement::mTour` | `NkMovementBench::mTurn` | field |
| `NkBancMouvementConsigne::echec` | `NkMovementBenchSetpoint::failure` | field |
| `NkBancMouvementConsigne::fini` | `NkMovementBenchSetpoint::finished` | field |
| `NkBancMouvementConsigne::mesuree` | `NkMovementBenchSetpoint::measured` | field |
| `NkBancMouvementConsigne::ombres` | `NkMovementBenchSetpoint::shadows` | field |
| `NkBancMouvementConsigne::passe` | `NkMovementBenchSetpoint::pass` | field |
| `NkBancMouvementReglages::carte` | `NkMovementBenchSettings::map` | field |
| `NkBancMouvementReglages::chauffe` | `NkMovementBenchSettings::warmup` | field |
| `NkBancMouvementReglages::dossierImages` | `NkMovementBenchSettings::imagesFolder` | field |
| `NkBancMouvementReglages::masqueEcrire` | `NkMovementBenchSettings::writeMask` | field |
| `NkBancMouvementReglages::masqueLire` | `NkMovementBenchSettings::readMask` | field |
| `NkBancMouvementReglages::passeSansOmbres` | `NkMovementBenchSettings::passWithoutShadows` | field |
| `NkBancMouvementReglages::rapport` | `NkMovementBenchSettings::report` | field |
| `NkBancMouvementReglages::referenceEcrire` | `NkMovementBenchSettings::writeReference` | field |
| `NkBancMouvementReglages::referenceLire` | `NkMovementBenchSettings::readReference` | field |
| `NkBancMouvementReglages::seuilClignotement` | `NkMovementBenchSettings::flickerThreshold` | field |
| `NkBancMouvementReglages::seuilOmbre` | `NkMovementBenchSettings::shadowThreshold` | field |
| `NkBancMouvementReglages::titre` | `NkMovementBenchSettings::title` | field |
| `NkBancMouvementResultat::clignFeuillage` | `NkMovementBenchResult::foliageBlink` | field |
| `NkBancMouvementResultat::clignHors` | `NkMovementBenchResult::outsideBlink` | field |
| `NkBancMouvementResultat::clignotantsFeuillage` | `NkMovementBenchResult::flickeringFoliage` | field |
| `NkBancMouvementResultat::clignotantsHors` | `NkMovementBenchResult::flickeringOutside` | field |
| `NkBancMouvementResultat::clignotement` | `NkMovementBenchResult::flicker` | field |
| `NkBancMouvementResultat::ecartMoyen` | `NkMovementBenchResult::meanGap` | field |
| `NkBancMouvementResultat::expoSautMax` | `NkMovementBenchResult::expoJumpMax` | field |
| `NkBancMouvementResultat::expoSeconde` | `NkMovementBenchResult::expoSecond` | field |
| `NkBancMouvementResultat::hauteur` | `NkMovementBenchResult::height` | field |
| `NkBancMouvementResultat::instabilite` | `NkMovementBenchResult::instability` | field |
| `NkBancMouvementResultat::instabiliteFeuillage` | `NkMovementBenchResult::foliageInstability` | field |
| `NkBancMouvementResultat::instabiliteHors` | `NkMovementBenchResult::outsideInstability` | field |
| `NkBancMouvementResultat::largeur` | `NkMovementBenchResult::width` | field |
| `NkBancMouvementResultat::lumMoy` | `NkMovementBenchResult::lumAvg` | field |
| `NkBancMouvementResultat::masque` | `NkMovementBenchResult::mask` | field |
| `NkBancMouvementResultat::ombreClignotement` | `NkMovementBenchResult::shadowFlicker` | field |
| `NkBancMouvementResultat::ombrePartClignotante` | `NkMovementBenchResult::shadowFlickerShare` | field |
| `NkBancMouvementResultat::ombrePartMoy` | `NkMovementBenchResult::shadowShareAvg` | field |
| `NkBancMouvementResultat::ombreSautMax` | `NkMovementBenchResult::shadowJumpMax` | field |
| `NkBancMouvementResultat::ombresMesurees` | `NkMovementBenchResult::measuredShadows` | field |
| `NkBancMouvementResultat::partClignotante` | `NkMovementBenchResult::flickeringPart` | field |
| `NkBancMouvementResultat::partEnergieFeuillage` | `NkMovementBenchResult::foliageEnergyPart` | field |
| `NkBancMouvementResultat::partFeuillage` | `NkMovementBenchResult::foliagePart` | field |
| `NkBancSansStdAncien::marge` | `NkNoStdBenchOld::margin` | field |
| `NkBancSansStdAncien::vitesse` | `NkNoStdBenchOld::speed` | field |
| `NkCellulesSystem::Cellule::donnees` | `NkCellSystem::Cell::data` | field |
| `NkCellulesSystem::Cellule::entites` | `NkCellSystem::Cell::entities` | field |
| `NkCellulesSystem::Cellule::etat` | `NkCellSystem::Cell::state` | field |
| `NkCellulesSystem::Instance::echelle` | `NkCellSystem::Instance::scale` | field |
| `NkCellulesSystem::Instance::lacet` | `NkCellSystem::Instance::yaw` | field |
| `NkCellulesSystem::Instance::variante` | `NkCellSystem::Instance::variant` | field |
| `NkCellulesSystem::mCatalogue` | `NkCellSystem::mCatalog` | field |
| `NkCellulesSystem::mCellules` | `NkCellSystem::mCells` | field |
| `NkCellulesSystem::mDemandes` | `NkCellSystem::mRequests` | field |
| `NkCellulesSystem::mEntites` | `NkCellSystem::mEntities` | field |
| `NkCellulesSystem::mFil` | `NkCellSystem::mThread` | field |
| `NkCellulesSystem::mFilLance` | `NkCellSystem::mLaunchedThread` | field |
| `NkCellulesSystem::mLibres` | `NkCellSystem::mFree` | field |
| `NkCellulesSystem::mMaillages` | `NkCellSystem::mMeshes` | field |
| `NkCellulesSystem::mMateriaux` | `NkCellSystem::mMaterials` | field |
| `NkCellulesSystem::mRecentrages` | `NkCellSystem::mRecenterings` | field |
| `NkCellulesSystem::mResultats` | `NkCellSystem::mResults` | field |
| `NkCellulesSystem::mReveil` | `NkCellSystem::mWakeup` | field |
| `NkCellulesSystem::mVerrou` | `NkCellSystem::mLock` | field |
| `NkCellulesSystem::Reglages::coin` | `NkCellSystem::Settings::corner` | field |
| `NkCellulesSystem::Reglages::decharger` | `NkCellSystem::Settings::unload` | field |
| `NkCellulesSystem::Reglages::dossier` | `NkCellSystem::Settings::folder` | field |
| `NkCellulesSystem::Reglages::libresMax` | `NkCellSystem::Settings::maxFree` | field |
| `NkCellulesSystem::Reglages::rayonCharge` | `NkCellSystem::Settings::loadRadius` | field |
| `NkCellulesSystem::Reglages::rayonGarde` | `NkCellSystem::Settings::guardRadius` | field |
| `NkCellulesSystem::Reglages::taille` | `NkCellSystem::Settings::size` | field |
| `NkCellulesSystem::Stats::arrivees` | `NkCellSystem::Stats::arrivals` | field |
| `NkCellulesSystem::Stats::cellulesChargees` | `NkCellSystem::Stats::loadedCells` | field |
| `NkCellulesSystem::Stats::cellulesEnAttente` | `NkCellSystem::Stats::pendingCells` | field |
| `NkCellulesSystem::Stats::creees` | `NkCellSystem::Stats::created` | field |
| `NkCellulesSystem::Stats::demandees` | `NkCellSystem::Stats::requested` | field |
| `NkCellulesSystem::Stats::detruites` | `NkCellSystem::Stats::destroyed` | field |
| `NkCellulesSystem::Stats::entites` | `NkCellSystem::Stats::entities` | field |
| `NkCellulesSystem::Stats::libres` | `NkCellSystem::Stats::free` | field |
| `NkCellulesSystem::Stats::msLecture` | `NkCellSystem::Stats::msRead` | field |
| `NkCellulesSystem::Stats::msPrincipal` | `NkCellSystem::Stats::msMain` | field |
| `NkCellulesSystem::Stats::msReposer` | `NkCellSystem::Stats::msReposition` | field |
| `NkCellulesSystem::Stats::msTranches` | `NkCellSystem::Stats::msSlices` | field |
| `NkCellulesSystem::Stats::reposees` | `NkCellSystem::Stats::repositioned` | field |
| `NkCellulesSystem::Stats::reprises` | `NkCellSystem::Stats::reclaimed` | field |
| `NkCellulesSystem::TypeObjet::couleur` | `NkCellSystem::ObjectType::color` | field |
| `NkCellulesSystem::TypeObjet::maillage` | `NkCellSystem::ObjectType::mesh` | field |
| `NkCellulesSystem::TypeObjet::ombre` | `NkCellSystem::ObjectType::shadow` | field |
| `NkCellulesSystem::TypeObjet::taille` | `NkCellSystem::ObjectType::size` | field |
| `NkChaussee::Local::largeur` | `NkRoadway::Local::width` | field |
| `NkChaussee::Local::marge` | `NkRoadway::Local::margin` | field |
| `NkChaussee::mAPreparer` | `NkRoadway::mToPrepare` | field |
| `NkChaussee::mCartes` | `NkRoadway::mMaps` | field |
| `NkChaussee::mCote` | `NkRoadway::mSide` | field |
| `NkChaussee::mEnCours` | `NkRoadway::mInProgress` | field |
| `NkChaussee::mLigne` | `NkRoadway::mLine` | field |
| `NkChaussee::mMsCumul` | `NkRoadway::mMsCumulative` | field |
| `NkChaussee::mNids` | `NkRoadway::mNests` | field |
| `NkChaussee::mNidsLoc` | `NkRoadway::mNestsLoc` | field |
| `NkChaussee::mNidsLocActifs` | `NkRoadway::mActiveLocNests` | field |
| `NkChaussee::mRoutes` | `NkRoadway::mRoads` | field |
| `NkChaussee::mSegCurseur` | `NkRoadway::mSegCursor` | field |
| `NkChaussee::Reglages::cellule` | `NkRoadway::Settings::cell` | field |
| `NkChaussee::Reglages::pasNid` | `NkRoadway::Settings::nestStep` | field |
| `NkChaussee::Reglages::profNid` | `NkRoadway::Settings::nestDepth` | field |
| `NkChaussee::Reglages::rayonNid` | `NkRoadway::Settings::nestRadius` | field |
| `NkChaussee::Reglages::recaler` | `NkRoadway::Settings::realign` | field |
| `NkChaussee::Reglages::recentrage` | `NkRoadway::Settings::recentering` | field |
| `NkChaussee::Reglages::recentrer` | `NkRoadway::Settings::recenter` | field |
| `NkChaussee::Reglages::taille` | `NkRoadway::Settings::size` | field |
| `NkChaussee::Stats::departs` | `NkRoadway::Stats::departures` | field |
| `NkChaussee::Stats::echanges` | `NkRoadway::Stats::exchanges` | field |
| `NkChaussee::Stats::msDepartSomme` | `NkRoadway::Stats::msStartSum` | field |
| `NkChaussee::Stats::msPic` | `NkRoadway::Stats::msPeak` | field |
| `NkChaussee::Stats::msPicCommencer` | `NkRoadway::Stats::msPeakBegin` | field |
| `NkChaussee::Stats::msPicTranche` | `NkRoadway::Stats::msPeakSlice` | field |
| `NkChaussee::Stats::msRemplissage` | `NkRoadway::Stats::msFill` | field |
| `NkDelegateSystem::mDelegues` | `NkDelegateSystem::mDelegates` | field |
| `NkDelegateSystem::mMonde` | `NkDelegateSystem::mWorld` | field |
| `NkDispersionPoint::alea` | `NkScatterPoint::random` | field |
| `NkDispersionPoint::poids` | `NkScatterPoint::weight` | field |
| `NkDispersionReglages::disques` | `NkScatterSettings::disks` | field |
| `NkDispersionReglages::essais` | `NkScatterSettings::tries` | field |
| `NkDispersionReglages::exclureRoutes` | `NkScatterSettings::excludeRoads` | field |
| `NkDispersionReglages::graine` | `NkScatterSettings::seed` | field |
| `NkDispersionReglages::hHaut` | `NkScatterSettings::hTop` | field |
| `NkDispersionReglages::hNul` | `NkScatterSettings::hZero` | field |
| `NkDispersionReglages::hPlein` | `NkScatterSettings::hFull` | field |
| `NkDispersionReglages::hSommet` | `NkScatterSettings::hSummit` | field |
| `NkDispersionReglages::margeRoute` | `NkScatterSettings::roadMargin` | field |
| `NkDispersionReglages::nDisques` | `NkScatterSettings::nDisks` | field |
| `NkDispersionReglages::pasGraines` | `NkScatterSettings::seedStep` | field |
| `NkDispersionReglages::pasMasque` | `NkScatterSettings::maskStep` | field |
| `NkDispersionReglages::penteDouce` | `NkScatterSettings::gentleSlope` | field |
| `NkDispersionReglages::penteMax` | `NkScatterSettings::maxSlope` | field |
| `NkDispersionReglages::ponderer` | `NkScatterSettings::weight` | field |
| `NkDispersionReglages::rapportMax` | `NkScatterSettings::maxRatio` | field |
| `NkDispersionReglages::rayonMin` | `NkScatterSettings::minRadius` | field |
| `NkDispersionStats::candidats` | `NkScatterStats::candidates` | field |
| `NkDispersionStats::empreinte` | `NkScatterStats::fingerprint` | field |
| `NkDispersionStats::graines` | `NkScatterStats::seeds` | field |
| `NkDispersionStats::msMasque` | `NkScatterStats::msMask` | field |
| `NkEcrivainJsonBorne::capacite` | `NkWriterJsonBound::capacity` | field |
| `NkEcrivainJsonBorne::echec` | `NkWriterJsonBound::failure` | field |
| `NkEditableMesh::mGpuTriFaceCache` | `NkEditableMesh::mGpuSortFaceCache` | field |
| `NkEngineLayer::mAppQuitEnvoye` | `NkEngineLayer::mAppQuitSent` | field |
| `NkEngineLayer::mCycleScenesInscrit` | `NkEngineLayer::mSceneCycleRegistered` | field |
| `NkEngineLayer::mHUDTextes` | `NkEngineLayer::mHUDTexts` | field |
| `NkFacialRig::auWeights` | `NkFacialRig::toWeights` | field |
| `NkGameModeSystem::Classe::nom` | `NkGameModeSystem::Class::name` | field |
| `NkGameModeSystem::mAbonnement` | `NkGameModeSystem::mSubscription` | field |
| `NkGameModeSystem::mActif` | `NkGameModeSystem::mActive` | field |
| `NkGameModeSystem::mMonde` | `NkGameModeSystem::mWorld` | field |
| `NkGameModeSystem::mMondeAbonne` | `NkGameModeSystem::mSubscribedWorld` | field |
| `NkGameModeSystem::mReglages` | `NkGameModeSystem::mSettings` | field |
| `NkHUDSystem::Entree::controleur` | `NkHUDSystem::Input::controller` | field |
| `NkHUDSystem::mEntrees` | `NkHUDSystem::mInputs` | field |
| `NkHUDSystem::mMonde` | `NkHUDSystem::mWorld` | field |
| `NkLuminaireNoge::ecart` | `NkNogeLuminaire::gap` | field |
| `NkLuminaireNoge::entite` | `NkNogeLuminaire::entity` | field |
| `NkMobilierElement::boite` | `NkFurnitureElement::box` | field |
| `NkMobilierElement::fichier` | `NkFurnitureElement::file` | field |
| `NkMobilierElement::hauteur` | `NkFurnitureElement::height` | field |
| `NkMobilierElement::largeur` | `NkFurnitureElement::width` | field |
| `NkMobilierElement::niveaux` | `NkFurnitureElement::levels` | field |
| `NkMobilierElement::nom` | `NkFurnitureElement::name` | field |
| `NkMobilierElement::profondeur` | `NkFurnitureElement::depth` | field |
| `NkMobilierElement::tranches` | `NkFurnitureElement::slices` | field |
| `NkMobilierElement::tranchesSansNiveau` | `NkFurnitureElement::slicesWithoutLevel` | field |
| `NkMobilierElement::trianglesCatalogue` | `NkFurnitureElement::catalogTriangles` | field |
| `NkMobilierNiveau::pieces` | `NkFurnitureLevel::parts` | field |
| `NkMobilierPiece::couleur` | `NkFurniturePart::color` | field |
| `NkMobilierPiece::rugosite` | `NkFurniturePart::roughness` | field |
| `NkMobilierPose::genre` | `NkFurniturePose::kind` | field |
| `NkMobilierPose::lacet` | `NkFurniturePose::yaw` | field |
| `NkMobilierPose::rayon` | `NkFurniturePose::radius` | field |
| `NkMobilierReglages::dLampadaire` | `NkFurnitureSettings::dStreetlight` | field |
| `NkMobilierReglages::lotQuartier` | `NkFurnitureSettings::districtLot` | field |
| `NkMobilierReglages::lotsParCote` | `NkFurnitureSettings::lotsPerSide` | field |
| `NkMobilierReglages::parNiveau` | `NkFurnitureSettings::byLevel` | field |
| `NkMobilierReglages::pasArret` | `NkFurnitureSettings::busStopStep` | field |
| `NkMobilierReglages::pasBorne` | `NkFurnitureSettings::bollardStep` | field |
| `NkMobilierReglages::pasLampadaire` | `NkFurnitureSettings::streetlightStep` | field |
| `NkMobilierReglages::pasPoteau` | `NkFurnitureSettings::poleStep` | field |
| `NkOrigineRendu::mOrigine` | `NkRenderOrigin::mOrigin` | field |
| `NkOrigineRendu::mRecentrages` | `NkRenderOrigin::mRecenterings` | field |
| `NkOrigineRendu::mSeuil` | `NkRenderOrigin::mThreshold` | field |
| `NkPhysicsSystem::mEntiteDuCorps` | `NkPhysicsSystem::mBodyEntity` | field |
| `NkPhysicsSystem::mPaires` | `NkPhysicsSystem::mPairs` | field |
| `NkPhysicsSystem::mPairesAvant` | `NkPhysicsSystem::mPreviousPairs` | field |
| `NkPhysicsSystem::mPas` | `NkPhysicsSystem::mStep` | field |
| `NkPhysicsSystem::mVuAuPas` | `NkPhysicsSystem::mSeenAtStep` | field |
| `NkPlayerInputSystem::Liaison::liberation` | `NkPlayerInputSystem::Binding::release` | field |
| `NkPlayerInputSystem::Liaison::morte` | `NkPlayerInputSystem::Binding::dead` | field |
| `NkPlayerInputSystem::Liaison::pion` | `NkPlayerInputSystem::Binding::pawn` | field |
| `NkPlayerInputSystem::Liaison::proprietaire` | `NkPlayerInputSystem::Binding::owner` | field |
| `NkPlayerInputSystem::Liaison::sorte` | `NkPlayerInputSystem::Binding::kind` | field |
| `NkPlayerInputSystem::mCartes` | `NkPlayerInputSystem::mMaps` | field |
| `NkPlayerInputSystem::mLiaisons` | `NkPlayerInputSystem::mBindings` | field |
| `NkPlayerInputSystem::mMonde` | `NkPlayerInputSystem::mWorld` | field |
| `NkPlayerInputSystem::mProfondeur` | `NkPlayerInputSystem::mDepth` | field |
| `NkPointerSystem::mBouton` | `NkPointerSystem::mButton` | field |
| `NkPointerSystem::mBoutonAvant` | `NkPointerSystem::mPreviousButton` | field |
| `NkPointerSystem::mDansFenetre` | `NkPointerSystem::mInWindow` | field |
| `NkPointerSystem::mEmis` | `NkPointerSystem::mEmitted` | field |
| `NkPointerSystem::mHauteur` | `NkPointerSystem::mHeight` | field |
| `NkPointerSystem::mLargeur` | `NkPointerSystem::mWidth` | field |
| `NkPointerSystem::mPosee` | `NkPointerSystem::mPlaced` | field |
| `NkPointerSystem::mPressee` | `NkPointerSystem::mPressed` | field |
| `NkPointerSystem::mRayonDirection` | `NkPointerSystem::mRayDirection` | field |
| `NkPointerSystem::mRayonDonne` | `NkPointerSystem::mRayGiven` | field |
| `NkPointerSystem::mRayonOrigine` | `NkPointerSystem::mRayOrigin` | field |
| `NkPointerSystem::mSurvolee` | `NkPointerSystem::mHovered` | field |
| `NkReglagesRenduNoge::ambianceCiel` | `NkNogeRenderSettings::ambienceSky` | field |
| `NkReglagesRenduNoge::ancien` | `NkNogeRenderSettings::old` | field |
| `NkReglagesRenduNoge::arretExpoIL` | `NkNogeRenderSettings::stopExpoIL` | field |
| `NkReglagesRenduNoge::brume` | `NkNogeRenderSettings::fog` | field |
| `NkReglagesRenduNoge::brumeDemi` | `NkNogeRenderSettings::halfFog` | field |
| `NkReglagesRenduNoge::brumeNappe` | `NkNogeRenderSettings::layerFog` | field |
| `NkReglagesRenduNoge::ciel` | `NkNogeRenderSettings::sky` | field |
| `NkReglagesRenduNoge::cielParSoleil` | `NkNogeRenderSettings::skyPerSun` | field |
| `NkReglagesRenduNoge::cleExpo` | `NkNogeRenderSettings::keyExpo` | field |
| `NkReglagesRenduNoge::feuillage` | `NkNogeRenderSettings::foliage` | field |
| `NkReglagesRenduNoge::giIntensite` | `NkNogeRenderSettings::giIntensity` | field |
| `NkReglagesRenduNoge::giRayon` | `NkNogeRenderSettings::giRadius` | field |
| `NkReglagesRenduNoge::imageCommune` | `NkNogeRenderSettings::sharedImage` | field |
| `NkReglagesRenduNoge::lumiereCiel` | `NkNogeRenderSettings::skyLight` | field |
| `NkReglagesRenduNoge::niveauImage` | `NkNogeRenderSettings::imageLevel` | field |
| `NkReglagesRenduNoge::ombreNormale` | `NkNogeRenderSettings::normalShadow` | field |
| `NkReglagesRenduNoge::ombrePente` | `NkNogeRenderSettings::shadowSlope` | field |
| `NkReglagesRenduNoge::ombres` | `NkNogeRenderSettings::shadows` | field |
| `NkReglagesRenduNoge::precedentes` | `NkNogeRenderSettings::previous` | field |
| `NkReglagesRenduNoge::solSrgb` | `NkNogeRenderSettings::groundSrgb` | field |
| `NkReglagesRenduNoge::ssaoBiais` | `NkNogeRenderSettings::ssaoBias` | field |
| `NkReglagesRenduNoge::ssaoIntensite` | `NkNogeRenderSettings::ssaoIntensity` | field |
| `NkReglagesRenduNoge::ssaoRayon` | `NkNogeRenderSettings::ssaoRadius` | field |
| `NkReglagesRenduNoge::taaVariante` | `NkNogeRenderSettings::taaVariant` | field |
| `NkReglagesRenduNoge::tri` | `NkNogeRenderSettings::sort` | field |
| `NkReglagesRenduNoge::vitesseExpo` | `NkNogeRenderSettings::speedExpo` | field |
| `NkRenderSystem::mAmbianteCouleur` | `NkRenderSystem::mAmbientColor` | field |
| `NkRenderSystem::mAmbianteIntensite` | `NkRenderSystem::mSeenAmbientIntensity` | field |
| `NkRenderSystem::mAmbianteVue` | `NkRenderSystem::mAmbientSeen` | field |
| `NkRenderSystem::mAmbientPosee` | `NkRenderSystem::mAmbientSet` | field |
| `NkRenderSystem::mDureeTriMs` | `NkRenderSystem::mSortDurationMs` | field |
| `NkRenderSystem::mImageRendu` | `NkRenderSystem::mRenderedImage` | field |
| `NkRenderSystem::mOrigineCouleur` | `NkRenderSystem::mOriginalColor` | field |
| `NkRenderSystem::mOrigineIntensite` | `NkRenderSystem::mOriginalIntensity` | field |
| `NkRenderSystem::mOrigineRetenue` | `NkRenderSystem::mRetainedOrigin` | field |
| `NkRenderSystem::mPrecedentes` | `NkRenderSystem::mPrevious` | field |
| `NkRenderSystem::mTriChamp` | `NkRenderSystem::mFieldSort` | field |
| `NkRenderSystem::mTriGardes` | `NkRenderSystem::mSortKept` | field |
| `NkRenderSystem::mTriLumieres` | `NkRenderSystem::mLightSort` | field |
| `NkRenderSystem::mTriOtes` | `NkRenderSystem::mSortRemoved` | field |
| `NkRenderSystem::NkMatricePrecedente::maillage` | `NkRenderSystem::NkPreviousMatrix::mesh` | field |
| `NkRenderSystem::NkMatricePrecedente::monde` | `NkRenderSystem::NkPreviousMatrix::world` | field |
| `NkRoute::accotement` | `NkRoute::shoulder` | field |
| `NkRoute::axe` | `NkRoute::axis` | field |
| `NkRoute::epaisseur` | `NkRoute::thickness` | field |
| `NkRoute::largeur` | `NkRoute::width` | field |
| `NkRoute::marge` | `NkRoute::margin` | field |
| `NkRoute::pasAxe` | `NkRoute::axisStep` | field |
| `NkRoutesReglages::courbeVerticale` | `NkRoadsSettings::verticalCurve` | field |
| `NkRoutesReglages::fenetre` | `NkRoadsSettings::window` | field |
| `NkRoutesReglages::hEau` | `NkRoadsSettings::hWater` | field |
| `NkRoutesReglages::lissage` | `NkRoadsSettings::smoothing` | field |
| `NkRoutesReglages::pasGrille` | `NkRoadsSettings::gridStep` | field |
| `NkRoutesReglages::penteMax` | `NkRoadsSettings::maxSlope` | field |
| `NkRoutesReglages::penteRoute` | `NkRoadsSettings::roadSlope` | field |
| `NkRoutesReglages::surcout` | `NkRoadsSettings::overhead` | field |
| `NkSceneRealisteNoge::entites` | `NkNogeRealisticScene::entities` | field |
| `NkSceneRealisteNoge::grille` | `NkNogeRealisticScene::grid` | field |
| `NkSceneRealisteNoge::lue` | `NkNogeRealisticScene::wasRead` | field |
| `NkSceneRealisteNoge::lumiere` | `NkNogeRealisticScene::light` | field |
| `NkSceneRealisteNoge::maillages` | `NkNogeRealisticScene::meshes` | field |
| `NkSceneRealisteNoge::matieres` | `NkNogeRealisticScene::materials` | field |
| `NkSceneRealisteNoge::morceaux` | `NkNogeRealisticScene::chunks` | field |
| `NkSceneRealisteNoge::refuses` | `NkNogeRealisticScene::rejected` | field |
| `NkSceneRealisteNoge::sondesGrille` | `NkNogeRealisticScene::gridProbes` | field |
| `NkSceneRealisteNoge::vides` | `NkNogeRealisticScene::empty` | field |
| `NkTerrainIleParams::ampliCote` | `NkIslandTerrainParams::shoreAmplitude` | field |
| `NkTerrainIleParams::fondBord` | `NkIslandTerrainParams::edgeBackground` | field |
| `NkTerrainIleParams::graine` | `NkIslandTerrainParams::seed` | field |
| `NkTerrainIleParams::hauteurCrete` | `NkIslandTerrainParams::crestHeight` | field |
| `NkTerrainIleParams::hauteurFalaise` | `NkIslandTerrainParams::cliffHeight` | field |
| `NkTerrainIleParams::largeurCrete` | `NkIslandTerrainParams::crestWidth` | field |
| `NkTerrainIleParams::largeurPlage` | `NkIslandTerrainParams::beachWidth` | field |
| `NkTerrainIleParams::masqueCotier` | `NkIslandTerrainParams::coastalMask` | field |
| `NkTerrainIleParams::pas` | `NkIslandTerrainParams::step` | field |
| `NkTerrainIleParams::pasDetail` | `NkIslandTerrainParams::detailStep` | field |
| `NkTerrainIleParams::rayonCote` | `NkIslandTerrainParams::sideRadius` | field |
| `NkTerrainIleParams::taille` | `NkIslandTerrainParams::size` | field |
| `NkTerrainIleStats::bordMax` | `NkIslandTerrainStats::maxEdge` | field |
| `NkTerrainIleStats::empreinte` | `NkIslandTerrainStats::fingerprint` | field |
| `NkTerrainIleStats::partTerre` | `NkIslandTerrainStats::landShare` | field |
| `NkTerrainSystem::mBloc` | `NkTerrainSystem::mBlock` | field |
| `NkTerrainSystem::mCoin` | `NkTerrainSystem::mCorner` | field |
| `NkTerrainSystem::mCouleurs` | `NkTerrainSystem::mColors` | field |
| `NkTerrainSystem::mCouture` | `NkTerrainSystem::mSeam` | field |
| `NkTerrainSystem::mDemi` | `NkTerrainSystem::mHalf` | field |
| `NkTerrainSystem::mHDehors` | `NkTerrainSystem::mHOutside` | field |
| `NkTerrainSystem::mMotifs` | `NkTerrainSystem::mPatterns` | field |
| `NkTerrainSystem::mNiv` | `NkTerrainSystem::mLvl` | field |
| `NkTerrainSystem::mNiveaux` | `NkTerrainSystem::mLevels` | field |
| `NkTerrainSystem::mPas0` | `NkTerrainSystem::mStep0` | field |
| `NkTerrainSystem::mPasCarte` | `NkTerrainSystem::mMapStep` | field |
| `NkTerrainSystem::mTrouFixe` | `NkTerrainSystem::mFixedHole` | field |
| `NkTerrainSystem::Niveau::entite` | `NkTerrainSystem::Level::entity` | field |
| `NkTerrainSystem::Niveau::maillage` | `NkTerrainSystem::Level::mesh` | field |
| `NkTerrainSystem::Niveau::motif` | `NkTerrainSystem::Level::pattern` | field |
| `NkTerrainSystem::Niveau::sommets` | `NkTerrainSystem::Level::vertices` | field |
| `NkTerrainSystem::Niveau::trouValide` | `NkTerrainSystem::Level::validHole` | field |
| `NkTerrainSystem::Niveau::valide` | `NkTerrainSystem::Level::valid` | field |
| `NkTerrainSystem::Stats::msEnvoi` | `NkTerrainSystem::Stats::msSend` | field |
| `NkTerrainSystem::Stats::msRecalcul` | `NkTerrainSystem::Stats::msRecompute` | field |
| `NkTerrainSystem::Stats::niveauxEnRetard` | `NkTerrainSystem::Stats::lateLevels` | field |
| `NkTerrainSystem::Stats::niveauxRecalcules` | `NkTerrainSystem::Stats::recomputedLevels` | field |
| `NkTerrainSystem::Stats::sommetsEnvoyes` | `NkTerrainSystem::Stats::sentVertices` | field |
| `NkTerrainSystem::Stats::trousDeplaces` | `NkTerrainSystem::Stats::movedHoles` | field |
| `NkTimerSystem::mMinuteries` | `NkTimerSystem::mTimers` | field |
| `NkTimerSystem::mMonde` | `NkTimerSystem::mWorld` | field |
| `NkTraficLointain::mLongueurs` | `NkDistantTraffic::mLengths` | field |
| `NkTraficLointain::mOrdre` | `NkDistantTraffic::mOrder` | field |
| `NkTraficLointain::mPromues` | `NkDistantTraffic::mPromoted` | field |
| `NkTraficLointain::mRoutes` | `NkDistantTraffic::mRoads` | field |
| `NkTraficLointain::mVoitures` | `NkDistantTraffic::mCars` | field |
| `NkTraficLointain::Reglages::bConfort` | `NkDistantTraffic::Settings::bComfort` | field |
| `NkTraficLointain::Reglages::chefDeFile` | `NkDistantTraffic::Settings::leader` | field |
| `NkTraficLointain::Reglages::decalage` | `NkDistantTraffic::Settings::offset` | field |
| `NkTraficLointain::Reglages::longueur` | `NkDistantTraffic::Settings::length` | field |
| `NkTraficLointain::Reglages::rayonPromu` | `NkDistantTraffic::Settings::promotedRadius` | field |
| `NkTraficLointain::Reglages::rayonRendu` | `NkDistantTraffic::Settings::renderRadius` | field |
| `NkTraficLointain::Reglages::rechercheNaive` | `NkDistantTraffic::Settings::naiveSearch` | field |
| `NkTraficLointain::Stats::promues` | `NkDistantTraffic::Stats::promoted` | field |
| `NkTraficLointain::Stats::retours` | `NkDistantTraffic::Stats::returns` | field |
| `NkTraficLointain::Voiture::promue` | `NkDistantTraffic::Car::promoted` | field |
| `NkTraficLointain::Voiture::voie` | `NkDistantTraffic::Car::lane` | field |
| `NkTraficLointain::Voiture::vVoulue` | `NkDistantTraffic::Car::vWanted` | field |
| `NkTraficPromu::mMonde` | `NkPromotedTraffic::mWorld` | field |
| `NkTraficPromu::mPas` | `NkPromotedTraffic::mStep` | field |
| `NkTraficPromu::mPromus` | `NkPromotedTraffic::mPromoted` | field |
| `NkTraficPromu::mTrafic` | `NkPromotedTraffic::mTraffic` | field |
| `NkTraficPromu::Promu::chaine` | `NkPromotedTraffic::Promoted::drivetrain` | field |
| `NkTraficPromu::Promu::voie` | `NkPromotedTraffic::Promoted::lane` | field |
| `NkTraficPromu::Promu::voiture` | `NkPromotedTraffic::Promoted::car` | field |
| `NkTraficPromu::Reglages::gainGaz` | `NkPromotedTraffic::Settings::throttleGain` | field |
| `NkTraficPromu::Reglages::kSuivi` | `NkPromotedTraffic::Settings::kTracking` | field |
| `NkTraficPromu::Reglages::suivre` | `NkPromotedTraffic::Settings::follow` | field |
| `NkTraficPromu::Stats::retraits` | `NkPromotedTraffic::Stats::removals` | field |
| `NkTraficPromu::Stats::vehicules` | `NkPromotedTraffic::Stats::vehicles` | field |
| `NkTransformFinalSystem::mPassage` | `NkTransformFinalSystem::mPass` | field |
| `NkTriChamp::plans` | `NkFieldSort::planes` | field |
| `NkTriLumiere::figee` | `NkLightSort::frozen` | field |
| `NkTriLumiere::marge` | `NkLightSort::margin` | field |
| `NkTriLumiere::portee` | `NkLightSort::range` | field |
| `NkVegetationSystem::Candidat::arbre` | `NkVegetationSystem::Candidate::tree` | field |
| `NkVegetationSystem::Instance::echelle` | `NkVegetationSystem::Instance::scale` | field |
| `NkVegetationSystem::Instance::lacet` | `NkVegetationSystem::Instance::yaw` | field |
| `NkVegetationSystem::Lot::actifs` | `NkVegetationSystem::Batch::active` | field |
| `NkVegetationSystem::Lot::arbres` | `NkVegetationSystem::Batch::trees` | field |
| `NkVegetationSystem::Lot::coin` | `NkVegetationSystem::Batch::corner` | field |
| `NkVegetationSystem::Lot::entite` | `NkVegetationSystem::Batch::entity` | field |
| `NkVegetationSystem::Lot::maillage` | `NkVegetationSystem::Batch::mesh` | field |
| `NkVegetationSystem::Lot::retires` | `NkVegetationSystem::Batch::removed` | field |
| `NkVegetationSystem::Lot::sale` | `NkVegetationSystem::Batch::dirty` | field |
| `NkVegetationSystem::mCoin` | `NkVegetationSystem::mCorner` | field |
| `NkVegetationSystem::mEchelleMax` | `NkVegetationSystem::mMaxScale` | field |
| `NkVegetationSystem::mLotDe` | `NkVegetationSystem::mBatchOf` | field |
| `NkVegetationSystem::mLots` | `NkVegetationSystem::mBatches` | field |
| `NkVegetationSystem::mMatImposteur` | `NkVegetationSystem::mImpostorMat` | field |
| `NkVegetationSystem::mNiveau` | `NkVegetationSystem::mLevel` | field |
| `NkVegetationSystem::mNiveauGele` | `NkVegetationSystem::mFrozenLevel` | field |
| `NkVegetationSystem::mPosDansLot` | `NkVegetationSystem::mPosInBatch` | field |
| `NkVegetationSystem::mPret` | `NkVegetationSystem::mReady` | field |
| `NkVegetationSystem::Piece::maillage` | `NkVegetationSystem::Part::mesh` | field |
| `NkVegetationSystem::Piece::materiau` | `NkVegetationSystem::Part::material` | field |
| `NkVegetationSystem::Reglages::budgetAppels` | `NkVegetationSystem::Settings::budgetCalls` | field |
| `NkVegetationSystem::Reglages::couleursCouronne` | `NkVegetationSystem::Settings::crownColors` | field |
| `NkVegetationSystem::Reglages::gelNiveaux` | `NkVegetationSystem::Settings::freezeLevels` | field |
| `NkVegetationSystem::Reglages::lots` | `NkVegetationSystem::Settings::batches` | field |
| `NkVegetationSystem::Reglages::niveauForce` | `NkVegetationSystem::Settings::forcedLevel` | field |
| `NkVegetationSystem::Reglages::normalesCouronne` | `NkVegetationSystem::Settings::crownNormals` | field |
| `NkVegetationSystem::Reglages::ombresProches` | `NkVegetationSystem::Settings::nearbyShadows` | field |
| `NkVegetationSystem::Reglages::qualite` | `NkVegetationSystem::Settings::quality` | field |
| `NkVegetationSystem::Reglages::rayonDetail` | `NkVegetationSystem::Settings::detailRadius` | field |
| `NkVegetationSystem::Reglages::tailleLot` | `NkVegetationSystem::Settings::batchSize` | field |
| `NkVegetationSystem::Stats::appelsDetail` | `NkVegetationSystem::Stats::callsDetail` | field |
| `NkVegetationSystem::Stats::appelsLots` | `NkVegetationSystem::Stats::batchCalls` | field |
| `NkVegetationSystem::Stats::candidats` | `NkVegetationSystem::Stats::candidates` | field |
| `NkVegetationSystem::Stats::detailles` | `NkVegetationSystem::Stats::detailed` | field |
| `NkVegetationSystem::Stats::imposteursVisibles` | `NkVegetationSystem::Stats::visibleImpostors` | field |
| `NkVegetationSystem::Stats::lotsRefaits` | `NkVegetationSystem::Stats::redoneBatches` | field |
| `NkVegetationSystem::Stats::lotsVisibles` | `NkVegetationSystem::Stats::visibleBatches` | field |
| `NkVegetationSystem::Stats::msLots` | `NkVegetationSystem::Stats::msBatches` | field |
| `NkVegetationSystem::Stats::parNiveau` | `NkVegetationSystem::Stats::byLevel` | field |
| `NkVegetationSystem::Stats::triDetail` | `NkVegetationSystem::Stats::sortDetail` | field |
| `NkVegetationSystem::Stats::triLots` | `NkVegetationSystem::Stats::batchesSort` | field |
| `NkVegetationSystem::Type::hauteur` | `NkVegetationSystem::Type::height` | field |
| `NkVegetationSystem::Type::imposteurI` | `NkVegetationSystem::Type::impostorI` | field |
| `NkVegetationSystem::Type::imposteurV` | `NkVegetationSystem::Type::impostorV` | field |
| `NkVegetationSystem::Type::niveaux` | `NkVegetationSystem::Type::levels` | field |
| `NkVegetationSystem::Type::rayon` | `NkVegetationSystem::Type::radius` | field |
| `NkVegetationSystem::Type::triNiveau` | `NkVegetationSystem::Type::levelSort` | field |
| `NkVegetationSystem::Vue::avant` | `NkVegetationSystem::View::forward` | field |
| `NkVegetationSystem::Vue::droite` | `NkVegetationSystem::View::right` | field |
| `NkVegetationSystem::Vue::haut` | `NkVegetationSystem::View::up` | field |
| `NkVegetationSystem::Vue::loin` | `NkVegetationSystem::View::farDistance` | field |
| `NkVegetationSystem::Vue::oeil` | `NkVegetationSystem::View::eye` | field |
| `NkVegetationSystem::Vue::tanDemiY` | `NkVegetationSystem::View::tanHalfY` | field |
| `NkVisibilitySystem::mEmis` | `NkVisibilitySystem::mEmitted` | field |
| `NkVisibilitySystem::mEntrees` | `NkVisibilitySystem::mInputs` | field |
| `NkVisibilitySystem::mHauteur` | `NkVisibilitySystem::mHeight` | field |
| `NkVisibilitySystem::mLargeur` | `NkVisibilitySystem::mWidth` | field |
| `NkVisibilitySystem::mMaintenant` | `NkVisibilitySystem::mNow` | field |
| `NkVisibilitySystem::mSorties` | `NkVisibilitySystem::mOutputs` | field |
| `NkVisibilitySystem::mVisibles` | `NkVisibilitySystem::mVisible` | field |
| `NkVisibilitySystem::mVuALImage` | `NkVisibilitySystem::mSeenAtFrame` | field |
| `NkWaterSystem::mCouleurFond` | `NkWaterSystem::mBackgroundColor` | field |
| `NkWaterSystem::mFond` | `NkWaterSystem::mBackground` | field |
| `NkWaterSystem::mFondCtx` | `NkWaterSystem::mBackgroundCtx` | field |
| `NkWaterSystem::mOptique` | `NkWaterSystem::mOptics` | field |
| `nogedemo::NkDemoActions::charger` | `nogedemo::NkDemoActions::load` | field |
| `nogedemo::NkDemoActions::deplacer` | `nogedemo::NkDemoActions::move` | field |
| `nogedemo::NkDemoActions::lacher` | `nogedemo::NkDemoActions::release` | field |
| `nogedemo::NkDemoActions::orbiterClavier` | `nogedemo::NkDemoActions::orbitKeyboard` | field |
| `nogedemo::NkDemoActions::orbiterSouris` | `nogedemo::NkDemoActions::orbitMouse` | field |
| `nogedemo::NkDemoActions::quitter` | `nogedemo::NkDemoActions::quit` | field |
| `nogedemo::NkDemoActions::sauver` | `nogedemo::NkDemoActions::save` | field |
| `nogedemo::NkDemoCameraOrbite::lacetDeg` | `nogedemo::NkDemoCameraOrbit::yawDeg` | field |
| `nogedemo::NkDemoCameraOrbite::tangageDeg` | `nogedemo::NkDemoCameraOrbit::pitchDeg` | field |
| `nogedemo::NkDemoEtat::caissesLachees` | `nogedemo::NkDemoState::releasedCrates` | field |
| `nogedemo::NkDemoEtat::demandeCharger` | `nogedemo::NkDemoState::loadRequest` | field |
| `nogedemo::NkDemoEtat::demandeQuitter` | `nogedemo::NkDemoState::quitRequest` | field |
| `nogedemo::NkDemoEtat::demandeSauver` | `nogedemo::NkDemoState::saveRequest` | field |
| `nogedemo::NkDemoEtat::impulsionSaut` | `nogedemo::NkDemoState::jumpImpulse` | field |
| `nogedemo::NkDemoEtat::orbiteSourisDeg` | `nogedemo::NkDemoState::orbitMouseDeg` | field |
| `nogedemo::NkDemoEtat::pasZoom` | `nogedemo::NkDemoState::stepZoom` | field |
| `nogedemo::NkDemoEtat::vitesseJoueur` | `nogedemo::NkDemoState::playerSpeed` | field |
| `nogedemo::NkDemoEtat::vitesseOrbiteDeg` | `nogedemo::NkDemoState::speedOrbitDeg` | field |
| `nogedemo::NogeDemoApp::mAmbianceApres` | `nogedemo::NogeDemoApp::mAmbianceAfter` | field |
| `nogedemo::NogeDemoApp::mAmbianceAvant` | `nogedemo::NogeDemoApp::mAmbianceBefore` | field |
| `nogedemo::NogeDemoApp::mAmbianceEntite` | `nogedemo::NogeDemoApp::mAmbianceEntity` | field |
| `nogedemo::NogeDemoApp::mAmbianceRetour` | `nogedemo::NogeDemoApp::mAmbianceReturn` | field |
| `nogedemo::NogeDemoApp::mBanc` | `nogedemo::NogeDemoApp::mBench` | field |
| `nogedemo::NogeDemoApp::mCameraFixe` | `nogedemo::NogeDemoApp::mFixedCamera` | field |
| `nogedemo::NogeDemoApp::mCible` | `nogedemo::NogeDemoApp::mTarget` | field |
| `nogedemo::NogeDemoApp::mCodeSortie` | `nogedemo::NogeDemoApp::mExitCode` | field |
| `nogedemo::NogeDemoApp::mCouche` | `nogedemo::NogeDemoApp::mOverlay` | field |
| `nogedemo::NogeDemoApp::mEntiteAmbiante` | `nogedemo::NogeDemoApp::mAmbientEntity` | field |
| `nogedemo::NogeDemoApp::mEtat` | `nogedemo::NogeDemoApp::mState` | field |
| `nogedemo::NogeDemoApp::mHauteur` | `nogedemo::NogeDemoApp::mHeight` | field |
| `nogedemo::NogeDemoApp::mImagesAvantCapture` | `nogedemo::NogeDemoApp::mImagesBeforeCapture` | field |
| `nogedemo::NogeDemoApp::mImagesDepuisPhase` | `nogedemo::NogeDemoApp::mImagesFromPhase` | field |
| `nogedemo::NogeDemoApp::mLargeur` | `nogedemo::NogeDemoApp::mWidth` | field |
| `nogedemo::NogeDemoApp::mPixelsEntiteAmbiante` | `nogedemo::NogeDemoApp::mPixelsAmbientEntity` | field |
| `nogedemo::NogeDemoApp::mPixelsRetour` | `nogedemo::NogeDemoApp::mPixelsReturn` | field |
| `nogedemo::NogeDemoApp::mTemps` | `nogedemo::NogeDemoApp::mTime` | field |
| `nogedemo::NogeDemoApp::mVueProj` | `nogedemo::NogeDemoApp::mViewProj` | field |
| `nogedemo::NogeDemoOptions::bancMouvement` | `nogedemo::NogeDemoOptions::movementBench` | field |
| `nogedemo::NogeDemoOptions::chargerAuDepart` | `nogedemo::NogeDemoOptions::loadAtStart` | field |
| `nogedemo::NogeDemoOptions::cheminEntrees` | `nogedemo::NogeDemoOptions::inputsPath` | field |
| `nogedemo::NogeDemoOptions::cheminScene` | `nogedemo::NogeDemoOptions::scenePath` | field |
| `nogedemo::NogeDemoOptions::tempsBanc` | `nogedemo::NogeDemoOptions::benchTime` | field |
| `nogedemo::NogeDemoOptions::tempsCapture` | `nogedemo::NogeDemoOptions::captureTime` | field |
| `posteconduite::Options::braquage` | `posteconduite::Options::steering` | field |
| `posteconduite::Options::fiche` | `posteconduite::Options::sheet` | field |
| `posteconduite::Options::volantFige` | `posteconduite::Options::frozenSteeringWheel` | field |
| `posteconduite::Piece::taille` | `posteconduite::Part::size` | field |
| `posteconduite::PosteApp::mAngleBraque` | `posteconduite::CockpitApp::mSteerAngle` | field |
| `posteconduite::PosteApp::mAngleDroit` | `posteconduite::CockpitApp::mAngleStraight` | field |
| `posteconduite::PosteApp::mAxe` | `posteconduite::CockpitApp::mAxis` | field |
| `posteconduite::PosteApp::mBraque` | `posteconduite::CockpitApp::mSteer` | field |
| `posteconduite::PosteApp::mCentre` | `posteconduite::CockpitApp::mCenter` | field |
| `posteconduite::PosteApp::mChaine` | `posteconduite::CockpitApp::mString` | field |
| `posteconduite::PosteApp::mCible` | `posteconduite::CockpitApp::mTarget` | field |
| `posteconduite::PosteApp::mCouche` | `posteconduite::CockpitApp::mOverlay` | field |
| `posteconduite::PosteApp::mDroit` | `posteconduite::CockpitApp::mStraight` | field |
| `posteconduite::PosteApp::mDroite` | `posteconduite::CockpitApp::mRight` | field |
| `posteconduite::PosteApp::mFiche` | `posteconduite::CockpitApp::mSheet` | field |
| `posteconduite::PosteApp::mHaut` | `posteconduite::CockpitApp::mTop` | field |
| `posteconduite::PosteApp::mJante` | `posteconduite::CockpitApp::mRim` | field |
| `posteconduite::PosteApp::mMonde` | `posteconduite::CockpitApp::mWorld` | field |
| `posteconduite::PosteApp::mMoyeu` | `posteconduite::CockpitApp::mHub` | field |
| `posteconduite::PosteApp::mOeil` | `posteconduite::CockpitApp::mEye` | field |
| `posteconduite::PosteApp::mRayon` | `posteconduite::CockpitApp::mRadius` | field |
| `posteconduite::PosteApp::mRepere` | `posteconduite::CockpitApp::mFrame` | field |
| `posteconduite::PosteApp::mRouesBraque` | `posteconduite::CockpitApp::mSteeredWheels` | field |
| `posteconduite::PosteApp::mTemps` | `posteconduite::CockpitApp::mTime` | field |
| `posteconduite::PosteApp::mVoiture` | `posteconduite::CockpitApp::mCar` | field |
| `posteconduite::PosteApp::mVueProj` | `posteconduite::CockpitApp::mViewProj` | field |
| `scripts::NkBlueprintComponent::attache` | `scripts::NkBlueprintComponent::attached` | field |
| `scripts::NkBlueprintComponent::chemin` | `scripts::NkBlueprintComponent::path` | field |
| `scripts::NkBlueprintComponent::classe` | `scripts::NkBlueprintComponent::className` | field |
| `scripts::NkBlueprintComponent::creationNoms` | `scripts::NkBlueprintComponent::creationNames` | field |
| `scripts::NkBlueprintComponent::creationValeurs` | `scripts::NkBlueprintComponent::creationValues` | field |
| `scripts::NkBlueprintComponent::instanceNoms` | `scripts::NkBlueprintComponent::instanceNames` | field |
| `scripts::NkBlueprintComponent::instanceValeurs` | `scripts::NkBlueprintComponent::instanceValues` | field |
| `scripts::NkBlueprintComponent::refuse` | `scripts::NkBlueprintComponent::refused` | field |
| `scripts::NkBlueprintEdition::mChemin` | `scripts::NkBlueprintEditing::mPath` | field |
| `scripts::NkBlueprintEdition::mModifie` | `scripts::NkBlueprintEditing::mModified` | field |
| `scripts::NkBlueprintEdition::mTexte` | `scripts::NkBlueprintEditing::mText` | field |
| `scripts::NkChampMoteur::decalage` | `scripts::NkEngineField::offset` | field |
| `scripts::NkChampMoteur::lectureSeule` | `scripts::NkEngineField::readOnly` | field |
| `scripts::NkChampMoteur::nom` | `scripts::NkEngineField::name` | field |
| `scripts::NkComportementScript::mCommence` | `scripts::NkScriptBehaviour::mStarted` | field |
| `scripts::NkComportementScript::mHote` | `scripts::NkScriptBehaviour::mHost` | field |
| `scripts::NkComportementScript::mNom` | `scripts::NkScriptBehaviour::mName` | field |
| `scripts::NkComportementScript::mPoignees` | `scripts::NkScriptBehaviour::mHandles` | field |
| `scripts::NkComportementScript::precedent` | `scripts::NkScriptBehaviour::previous` | field |
| `scripts::NkComportementScript::suivant` | `scripts::NkScriptBehaviour::next` | field |
| `scripts::NkComposantMoteur::apresEcriture` | `scripts::NkEngineComponent::afterWrite` | field |
| `scripts::NkComposantMoteur::champs` | `scripts::NkEngineComponent::fields` | field |
| `scripts::NkComposantMoteur::nbChamps` | `scripts::NkEngineComponent::fieldCount` | field |
| `scripts::NkComposantMoteur::nom` | `scripts::NkEngineComponent::name` | field |
| `scripts::NkDemandeSonScript::hauteur` | `scripts::NkScriptSoundRequest::height` | field |
| `scripts::NkDemandeSonScript::son` | `scripts::NkScriptSoundRequest::sound` | field |
| `scripts::NkEntreePaletteBp::boucle` | `scripts::NkBpPaletteEntry::loop` | field |
| `scripts::NkEntreePaletteBp::branche` | `scripts::NkBpPaletteEntry::connected` | field |
| `scripts::NkEntreePaletteBp::categorie` | `scripts::NkBpPaletteEntry::category` | field |
| `scripts::NkEntreePaletteBp::cle` | `scripts::NkBpPaletteEntry::key` | field |
| `scripts::NkEntreePaletteBp::entreesNoms` | `scripts::NkBpPaletteEntry::inputNames` | field |
| `scripts::NkEntreePaletteBp::entreesTypes` | `scripts::NkBpPaletteEntry::inputTypes` | field |
| `scripts::NkEntreePaletteBp::evenement` | `scripts::NkBpPaletteEntry::event` | field |
| `scripts::NkEntreePaletteBp::infobulle` | `scripts::NkBpPaletteEntry::tooltip` | field |
| `scripts::NkEntreePaletteBp::libelle` | `scripts::NkBpPaletteEntry::label` | field |
| `scripts::NkEntreePaletteBp::pur` | `scripts::NkBpPaletteEntry::pure` | field |
| `scripts::NkEntreePaletteBp::sansSuite` | `scripts::NkBpPaletteEntry::noContinuation` | field |
| `scripts::NkEntreePaletteBp::sortiesNoms` | `scripts::NkBpPaletteEntry::outputNames` | field |
| `scripts::NkEntreePaletteBp::sortiesTypes` | `scripts::NkBpPaletteEntry::outputTypes` | field |
| `scripts::NkEnumNatif::descripteur` | `scripts::NkNativeEnum::descriptor` | field |
| `scripts::NkEnumNatif::espace` | `scripts::NkNativeEnum::space` | field |
| `scripts::NkEnumNatif::nom` | `scripts::NkNativeEnum::name` | field |
| `scripts::NkEnumNatif::nomAffichage` | `scripts::NkNativeEnum::displayName` | field |
| `scripts::NkFonctionModeleBp::entreesNoms` | `scripts::NkBpModelFunction::inputNames` | field |
| `scripts::NkFonctionModeleBp::entreesTypes` | `scripts::NkBpModelFunction::inputTypes` | field |
| `scripts::NkFonctionModeleBp::evenement` | `scripts::NkBpModelFunction::event` | field |
| `scripts::NkFonctionModeleBp::nom` | `scripts::NkBpModelFunction::name` | field |
| `scripts::NkFonctionModeleBp::pur` | `scripts::NkBpModelFunction::pure` | field |
| `scripts::NkFonctionModeleBp::sortiesNoms` | `scripts::NkBpModelFunction::outputNames` | field |
| `scripts::NkFonctionModeleBp::sortiesTypes` | `scripts::NkBpModelFunction::outputTypes` | field |
| `scripts::NkHoteAngelScript::Abonnement::entite` | `scripts::NkAngelScriptHost::Subscription::entity` | field |
| `scripts::NkHoteAngelScript::Abonnement::evenement` | `scripts::NkAngelScriptHost::Subscription::event` | field |
| `scripts::NkHoteAngelScript::Abonnement::hote` | `scripts::NkAngelScriptHost::Subscription::host` | field |
| `scripts::NkHoteAngelScript::Abonnement::objet` | `scripts::NkAngelScriptHost::Subscription::object` | field |
| `scripts::NkHoteAngelScript::Abonnement::rappel` | `scripts::NkAngelScriptHost::Subscription::callback` | field |
| `scripts::NkHoteAngelScript::Champ::decalage` | `scripts::NkAngelScriptHost::Field::offset` | field |
| `scripts::NkHoteAngelScript::Champ::indice` | `scripts::NkAngelScriptHost::Field::index` | field |
| `scripts::NkHoteAngelScript::Champ::nom` | `scripts::NkAngelScriptHost::Field::name` | field |
| `scripts::NkHoteAngelScript::Champ::octets` | `scripts::NkAngelScriptHost::Field::bytes` | field |
| `scripts::NkHoteAngelScript::Classe::nom` | `scripts::NkAngelScriptHost::Class::name` | field |
| `scripts::NkHoteAngelScript::Classe::rappels` | `scripts::NkAngelScriptHost::Class::callbacks` | field |
| `scripts::NkHoteAngelScript::Composant::alignement` | `scripts::NkAngelScriptHost::Component::alignment` | field |
| `scripts::NkHoteAngelScript::Composant::champs` | `scripts::NkAngelScriptHost::Component::fields` | field |
| `scripts::NkHoteAngelScript::Composant::defauts` | `scripts::NkAngelScriptHost::Component::defaults` | field |
| `scripts::NkHoteAngelScript::Composant::nbChamps` | `scripts::NkAngelScriptHost::Component::fieldCount` | field |
| `scripts::NkHoteAngelScript::Composant::nom` | `scripts::NkAngelScriptHost::Component::name` | field |
| `scripts::NkHoteAngelScript::Composant::taille` | `scripts::NkAngelScriptHost::Component::size` | field |
| `scripts::NkHoteAngelScript::mAbonnements` | `scripts::NkAngelScriptHost::mSubscriptions` | field |
| `scripts::NkHoteAngelScript::mAppelEchoue` | `scripts::NkAngelScriptHost::mFailedCall` | field |
| `scripts::NkHoteAngelScript::mAttente` | `scripts::NkAngelScriptHost::mPending` | field |
| `scripts::NkHoteAngelScript::mComposants` | `scripts::NkAngelScriptHost::mComponents` | field |
| `scripts::NkHoteAngelScript::mContexte` | `scripts::NkAngelScriptHost::mContext` | field |
| `scripts::NkHoteAngelScript::mCoroutineCourante` | `scripts::NkAngelScriptHost::mCurrentCoroutine` | field |
| `scripts::NkHoteAngelScript::mDtCourant` | `scripts::NkAngelScriptHost::mDtCurrent` | field |
| `scripts::NkHoteAngelScript::mEvenements` | `scripts::NkAngelScriptHost::mEvents` | field |
| `scripts::NkHoteAngelScript::mMoteur` | `scripts::NkAngelScriptHost::mEngine` | field |
| `scripts::NkHoteAngelScript::mNbClasses` | `scripts::NkAngelScriptHost::mClassCount` | field |
| `scripts::NkHoteAngelScript::mNbComposants` | `scripts::NkAngelScriptHost::mComponentCount` | field |
| `scripts::NkHoteAngelScript::mNbEvenements` | `scripts::NkAngelScriptHost::mEventCount` | field |
| `scripts::NkHoteAngelScript::mNbSystemes` | `scripts::NkAngelScriptHost::mSystemCount` | field |
| `scripts::NkHoteAngelScript::mProchainAbonnement` | `scripts::NkAngelScriptHost::mNextSubscription` | field |
| `scripts::NkHoteAngelScript::mSystemeCourant` | `scripts::NkAngelScriptHost::mCurrentSystem` | field |
| `scripts::NkHoteAngelScript::mSystemes` | `scripts::NkAngelScriptHost::mSystems` | field |
| `scripts::NkHoteAngelScript::Systeme::composant` | `scripts::NkAngelScriptHost::System::component` | field |
| `scripts::NkHoteAngelScript::Systeme::nbComposants` | `scripts::NkAngelScriptHost::System::componentCount` | field |
| `scripts::NkHoteAngelScript::Systeme::nomDurable` | `scripts::NkAngelScriptHost::System::durableName` | field |
| `scripts::NkHoteAngelScript::Systeme::pourChaque` | `scripts::NkAngelScriptHost::System::forEach` | field |
| `scripts::NkHoteAngelScript::Systeme::tampons` | `scripts::NkAngelScriptHost::System::buffers` | field |
| `scripts::NkHoteBlueprint::Abonnement::evenement` | `scripts::NkBlueprintHost::Subscription::event` | field |
| `scripts::NkHoteBlueprint::Abonnement::fonction` | `scripts::NkBlueprintHost::Subscription::function` | field |
| `scripts::NkHoteBlueprint::Abonnement::hote` | `scripts::NkBlueprintHost::Subscription::host` | field |
| `scripts::NkHoteBlueprint::Bloc::octets` | `scripts::NkBlueprintHost::Block::bytes` | field |
| `scripts::NkHoteBlueprint::Bloc::pris` | `scripts::NkBlueprintHost::Block::taken` | field |
| `scripts::NkHoteBlueprint::Bloc::suivant` | `scripts::NkBlueprintHost::Block::next` | field |
| `scripts::NkHoteBlueprint::Classe::fonctions` | `scripts::NkBlueprintHost::Class::functions` | field |
| `scripts::NkHoteBlueprint::Classe::groupe` | `scripts::NkBlueprintHost::Class::group` | field |
| `scripts::NkHoteBlueprint::Classe::nom` | `scripts::NkBlueprintHost::Class::name` | field |
| `scripts::NkHoteBlueprint::Classe::nomDurable` | `scripts::NkBlueprintHost::Class::durableName` | field |
| `scripts::NkHoteBlueprint::Classe::pointsArret` | `scripts::NkBlueprintHost::Class::breakpoints` | field |
| `scripts::NkHoteBlueprint::Classe::programme` | `scripts::NkBlueprintHost::Class::program` | field |
| `scripts::NkHoteBlueprint::Classe::rappels` | `scripts::NkBlueprintHost::Class::callbacks` | field |
| `scripts::NkHoteBlueprint::Classe::reglables` | `scripts::NkBlueprintHost::Class::adjustable` | field |
| `scripts::NkHoteBlueprint::Classe::systeme` | `scripts::NkBlueprintHost::Class::system` | field |
| `scripts::NkHoteBlueprint::Classe::TimelineResolue::evenements` | `scripts::NkBlueprintHost::Class::ResolvedTimeline::events` | field |
| `scripts::NkHoteBlueprint::Classe::TimelineResolue::fin` | `scripts::NkBlueprintHost::Class::ResolvedTimeline::end` | field |
| `scripts::NkHoteBlueprint::Classe::TimelineResolue::miseAJour` | `scripts::NkBlueprintHost::Class::ResolvedTimeline::updateFunction` | field |
| `scripts::NkHoteBlueprint::Coroutine::attente` | `scripts::NkBlueprintHost::Coroutine::pending` | field |
| `scripts::NkHoteBlueprint::Coroutine::attenteInitiale` | `scripts::NkBlueprintHost::Coroutine::initialPending` | field |
| `scripts::NkHoteBlueprint::Coroutine::demarree` | `scripts::NkBlueprintHost::Coroutine::started` | field |
| `scripts::NkHoteBlueprint::Coroutine::fonction` | `scripts::NkBlueprintHost::Coroutine::function` | field |
| `scripts::NkHoteBlueprint::EvenementScript::alignement` | `scripts::NkBlueprintHost::ScriptEvent::alignment` | field |
| `scripts::NkHoteBlueprint::EvenementScript::Champ::decalage` | `scripts::NkBlueprintHost::ScriptEvent::Field::offset` | field |
| `scripts::NkHoteBlueprint::EvenementScript::Champ::nom` | `scripts::NkBlueprintHost::ScriptEvent::Field::name` | field |
| `scripts::NkHoteBlueprint::EvenementScript::champs` | `scripts::NkBlueprintHost::ScriptEvent::fields` | field |
| `scripts::NkHoteBlueprint::EvenementScript::defauts` | `scripts::NkBlueprintHost::ScriptEvent::defaults` | field |
| `scripts::NkHoteBlueprint::EvenementScript::nbChamps` | `scripts::NkBlueprintHost::ScriptEvent::fieldCount` | field |
| `scripts::NkHoteBlueprint::EvenementScript::nom` | `scripts::NkBlueprintHost::ScriptEvent::name` | field |
| `scripts::NkHoteBlueprint::EvenementScript::taille` | `scripts::NkBlueprintHost::ScriptEvent::size` | field |
| `scripts::NkHoteBlueprint::FonctionNommee::indice` | `scripts::NkBlueprintHost::NamedFunction::index` | field |
| `scripts::NkHoteBlueprint::FonctionNommee::nom` | `scripts::NkBlueprintHost::NamedFunction::name` | field |
| `scripts::NkHoteBlueprint::Instance::classe` | `scripts::NkBlueprintHost::Instance::cls` | field |
| `scripts::NkHoteBlueprint::Instance::conteneurs` | `scripts::NkBlueprintHost::Instance::containers` | field |
| `scripts::NkHoteBlueprint::Instance::entite` | `scripts::NkBlueprintHost::Instance::entity` | field |
| `scripts::NkHoteBlueprint::Instance::lectures` | `scripts::NkBlueprintHost::Instance::reads` | field |
| `scripts::NkHoteBlueprint::mAbonnements` | `scripts::NkBlueprintHost::mSubscriptions` | field |
| `scripts::NkHoteBlueprint::mArret` | `scripts::NkBlueprintHost::mStop` | field |
| `scripts::NkHoteBlueprint::mArretDonnees` | `scripts::NkBlueprintHost::mStopData` | field |
| `scripts::NkHoteBlueprint::mAttente` | `scripts::NkBlueprintHost::mPending` | field |
| `scripts::NkHoteBlueprint::mDebogage` | `scripts::NkBlueprintHost::mDebug` | field |
| `scripts::NkHoteBlueprint::mEcran` | `scripts::NkBlueprintHost::mScreen` | field |
| `scripts::NkHoteBlueprint::MessageEcran::cle` | `scripts::NkBlueprintHost::ScreenMessage::key` | field |
| `scripts::NkHoteBlueprint::MessageEcran::couleur` | `scripts::NkBlueprintHost::ScreenMessage::color` | field |
| `scripts::NkHoteBlueprint::MessageEcran::reste` | `scripts::NkBlueprintHost::ScreenMessage::rest` | field |
| `scripts::NkHoteBlueprint::MessageEcran::texte` | `scripts::NkBlueprintHost::ScreenMessage::text` | field |
| `scripts::NkHoteBlueprint::mEvenements` | `scripts::NkBlueprintHost::mEvents` | field |
| `scripts::NkHoteBlueprint::mGeneres` | `scripts::NkBlueprintHost::mGenerated` | field |
| `scripts::NkHoteBlueprint::mJournalNiveaux` | `scripts::NkBlueprintHost::mLogLevels` | field |
| `scripts::NkHoteBlueprint::mJournalNiveauxDonnees` | `scripts::NkBlueprintHost::mLogLevelData` | field |
| `scripts::NkHoteBlueprint::mLocaux` | `scripts::NkBlueprintHost::mLocals` | field |
| `scripts::NkHoteBlueprint::mNbArgs` | `scripts::NkBlueprintHost::mArgCount` | field |
| `scripts::NkHoteBlueprint::mNoms` | `scripts::NkBlueprintHost::mNames` | field |
| `scripts::NkHoteBlueprint::mPile` | `scripts::NkBlueprintHost::mStack` | field |
| `scripts::NkHoteBlueprint::mProchainAbonnement` | `scripts::NkBlueprintHost::mNextSubscription` | field |
| `scripts::NkHoteBlueprint::mProfondeur` | `scripts::NkBlueprintHost::mDepth` | field |
| `scripts::NkHoteBlueprint::mRegistres` | `scripts::NkBlueprintHost::mRegistries` | field |
| `scripts::NkHoteBlueprint::mSeuilGeneral` | `scripts::NkBlueprintHost::mGeneralThreshold` | field |
| `scripts::NkHoteBlueprint::mSeuils` | `scripts::NkBlueprintHost::mThresholds` | field |
| `scripts::NkHoteBlueprint::mSystemes` | `scripts::NkBlueprintHost::mSystems` | field |
| `scripts::NkHoteBlueprint::mTextes` | `scripts::NkBlueprintHost::mTexts` | field |
| `scripts::NkHoteBlueprint::Seuil::categorie` | `scripts::NkBlueprintHost::Threshold::category` | field |
| `scripts::NkHoteLua::Abonnement::entite` | `scripts::NkLuaHost::Subscription::entity` | field |
| `scripts::NkHoteLua::Abonnement::evenement` | `scripts::NkLuaHost::Subscription::event` | field |
| `scripts::NkHoteLua::Abonnement::fonction` | `scripts::NkLuaHost::Subscription::function` | field |
| `scripts::NkHoteLua::Abonnement::hote` | `scripts::NkLuaHost::Subscription::host` | field |
| `scripts::NkHoteLua::Abonnement::objet` | `scripts::NkLuaHost::Subscription::object` | field |
| `scripts::NkHoteLua::Champ::booleen` | `scripts::NkLuaHost::Field::boolValue` | field |
| `scripts::NkHoteLua::Champ::decalage` | `scripts::NkLuaHost::Field::offset` | field |
| `scripts::NkHoteLua::Champ::nom` | `scripts::NkLuaHost::Field::name` | field |
| `scripts::NkHoteLua::Champ::octets` | `scripts::NkLuaHost::Field::bytes` | field |
| `scripts::NkHoteLua::Classe::classe` | `scripts::NkLuaHost::Class::classRef` | field |
| `scripts::NkHoteLua::Classe::nom` | `scripts::NkLuaHost::Class::name` | field |
| `scripts::NkHoteLua::Donnees::alignement` | `scripts::NkLuaHost::Data::alignment` | field |
| `scripts::NkHoteLua::Donnees::champs` | `scripts::NkLuaHost::Data::fields` | field |
| `scripts::NkHoteLua::Donnees::classe` | `scripts::NkLuaHost::Data::classRef` | field |
| `scripts::NkHoteLua::Donnees::defauts` | `scripts::NkLuaHost::Data::defaults` | field |
| `scripts::NkHoteLua::Donnees::nbChamps` | `scripts::NkLuaHost::Data::fieldCount` | field |
| `scripts::NkHoteLua::Donnees::nom` | `scripts::NkLuaHost::Data::name` | field |
| `scripts::NkHoteLua::Donnees::taille` | `scripts::NkLuaHost::Data::size` | field |
| `scripts::NkHoteLua::mAbonnements` | `scripts::NkLuaHost::mSubscriptions` | field |
| `scripts::NkHoteLua::mAppelEchoue` | `scripts::NkLuaHost::mFailedCall` | field |
| `scripts::NkHoteLua::mComposants` | `scripts::NkLuaHost::mComponents` | field |
| `scripts::NkHoteLua::mDtCourant` | `scripts::NkLuaHost::mDtCurrent` | field |
| `scripts::NkHoteLua::mEvenements` | `scripts::NkLuaHost::mEvents` | field |
| `scripts::NkHoteLua::mNbClasses` | `scripts::NkLuaHost::mClassCount` | field |
| `scripts::NkHoteLua::mNbComposants` | `scripts::NkLuaHost::mComponentCount` | field |
| `scripts::NkHoteLua::mNbEvenements` | `scripts::NkLuaHost::mEventCount` | field |
| `scripts::NkHoteLua::mNbSystemes` | `scripts::NkLuaHost::mSystemCount` | field |
| `scripts::NkHoteLua::mProchainAbonnement` | `scripts::NkLuaHost::mNextSubscription` | field |
| `scripts::NkHoteLua::mSystemeCourant` | `scripts::NkLuaHost::mCurrentSystem` | field |
| `scripts::NkHoteLua::mSystemes` | `scripts::NkLuaHost::mSystems` | field |
| `scripts::NkHoteLua::Systeme::classe` | `scripts::NkLuaHost::System::classRef` | field |
| `scripts::NkHoteLua::Systeme::composant` | `scripts::NkLuaHost::System::component` | field |
| `scripts::NkHoteLua::Systeme::groupe` | `scripts::NkLuaHost::System::group` | field |
| `scripts::NkHoteLua::Systeme::nbComposants` | `scripts::NkLuaHost::System::componentCount` | field |
| `scripts::NkHoteLua::Systeme::nom` | `scripts::NkLuaHost::System::name` | field |
| `scripts::NkHoteLua::Systeme::nomDurable` | `scripts::NkLuaHost::System::durableName` | field |
| `scripts::NkHoteLua::Systeme::priorite` | `scripts::NkLuaHost::System::priority` | field |
| `scripts::NkHoteLua::Systeme::tampons` | `scripts::NkLuaHost::System::buffers` | field |
| `scripts::NkHotePocketPy::Abonnement::entite` | `scripts::NkPocketPyHost::Subscription::entity` | field |
| `scripts::NkHotePocketPy::Abonnement::evenement` | `scripts::NkPocketPyHost::Subscription::event` | field |
| `scripts::NkHotePocketPy::Abonnement::fonction` | `scripts::NkPocketPyHost::Subscription::function` | field |
| `scripts::NkHotePocketPy::Abonnement::hote` | `scripts::NkPocketPyHost::Subscription::host` | field |
| `scripts::NkHotePocketPy::Abonnement::objet` | `scripts::NkPocketPyHost::Subscription::object` | field |
| `scripts::NkHotePocketPy::Champ::booleen` | `scripts::NkPocketPyHost::Field::boolValue` | field |
| `scripts::NkHotePocketPy::Champ::decalage` | `scripts::NkPocketPyHost::Field::offset` | field |
| `scripts::NkHotePocketPy::Champ::nom` | `scripts::NkPocketPyHost::Field::name` | field |
| `scripts::NkHotePocketPy::Champ::octets` | `scripts::NkPocketPyHost::Field::bytes` | field |
| `scripts::NkHotePocketPy::Classe::cleType` | `scripts::NkPocketPyHost::Class::keyType` | field |
| `scripts::NkHotePocketPy::Classe::nom` | `scripts::NkPocketPyHost::Class::name` | field |
| `scripts::NkHotePocketPy::Donnees::alignement` | `scripts::NkPocketPyHost::Data::alignment` | field |
| `scripts::NkHotePocketPy::Donnees::champs` | `scripts::NkPocketPyHost::Data::fields` | field |
| `scripts::NkHotePocketPy::Donnees::cleType` | `scripts::NkPocketPyHost::Data::keyType` | field |
| `scripts::NkHotePocketPy::Donnees::defauts` | `scripts::NkPocketPyHost::Data::defaults` | field |
| `scripts::NkHotePocketPy::Donnees::nbChamps` | `scripts::NkPocketPyHost::Data::fieldCount` | field |
| `scripts::NkHotePocketPy::Donnees::nom` | `scripts::NkPocketPyHost::Data::name` | field |
| `scripts::NkHotePocketPy::Donnees::taille` | `scripts::NkPocketPyHost::Data::size` | field |
| `scripts::NkHotePocketPy::mAbonnements` | `scripts::NkPocketPyHost::mSubscriptions` | field |
| `scripts::NkHotePocketPy::mAppelEchoue` | `scripts::NkPocketPyHost::mFailedCall` | field |
| `scripts::NkHotePocketPy::mComposants` | `scripts::NkPocketPyHost::mComponents` | field |
| `scripts::NkHotePocketPy::mDtCourant` | `scripts::NkPocketPyHost::mDtCurrent` | field |
| `scripts::NkHotePocketPy::mEvenements` | `scripts::NkPocketPyHost::mEvents` | field |
| `scripts::NkHotePocketPy::mNbClasses` | `scripts::NkPocketPyHost::mClassCount` | field |
| `scripts::NkHotePocketPy::mNbComposants` | `scripts::NkPocketPyHost::mComponentCount` | field |
| `scripts::NkHotePocketPy::mNbEvenements` | `scripts::NkPocketPyHost::mEventCount` | field |
| `scripts::NkHotePocketPy::mNbSystemes` | `scripts::NkPocketPyHost::mSystemCount` | field |
| `scripts::NkHotePocketPy::mPasseSystemes` | `scripts::NkPocketPyHost::mSystemPass` | field |
| `scripts::NkHotePocketPy::mProchainAbonnement` | `scripts::NkPocketPyHost::mNextSubscription` | field |
| `scripts::NkHotePocketPy::mProchaineCle` | `scripts::NkPocketPyHost::mNextKey` | field |
| `scripts::NkHotePocketPy::mSystemeCourant` | `scripts::NkPocketPyHost::mCurrentSystem` | field |
| `scripts::NkHotePocketPy::mSystemes` | `scripts::NkPocketPyHost::mSystems` | field |
| `scripts::NkHotePocketPy::mTpActeur` | `scripts::NkPocketPyHost::mTpActor` | field |
| `scripts::NkHotePocketPy::mTpAttente` | `scripts::NkPocketPyHost::mTpPending` | field |
| `scripts::NkHotePocketPy::mTpComportement` | `scripts::NkPocketPyHost::mTpBehaviour` | field |
| `scripts::NkHotePocketPy::mTpComposant` | `scripts::NkPocketPyHost::mTpComponent` | field |
| `scripts::NkHotePocketPy::mTpEntite` | `scripts::NkPocketPyHost::mTpEntity` | field |
| `scripts::NkHotePocketPy::mTpEvenement` | `scripts::NkPocketPyHost::mTpEvent` | field |
| `scripts::NkHotePocketPy::mTpSysteme` | `scripts::NkPocketPyHost::mTpSystem` | field |
| `scripts::NkHotePocketPy::Systeme::composant` | `scripts::NkPocketPyHost::System::component` | field |
| `scripts::NkHotePocketPy::Systeme::groupe` | `scripts::NkPocketPyHost::System::group` | field |
| `scripts::NkHotePocketPy::Systeme::nbComposants` | `scripts::NkPocketPyHost::System::componentCount` | field |
| `scripts::NkHotePocketPy::Systeme::nom` | `scripts::NkPocketPyHost::System::name` | field |
| `scripts::NkHotePocketPy::Systeme::nomDurable` | `scripts::NkPocketPyHost::System::durableName` | field |
| `scripts::NkHotePocketPy::Systeme::priorite` | `scripts::NkPocketPyHost::System::priority` | field |
| `scripts::NkHotePocketPy::Systeme::tampons` | `scripts::NkPocketPyHost::System::buffers` | field |
| `scripts::NkHoteScript::mDansSysteme` | `scripts::NkScriptHost::mInSystem` | field |
| `scripts::NkHoteScript::mEntiteCourante` | `scripts::NkScriptHost::mCurrentEntity` | field |
| `scripts::NkHoteScript::mEntrees` | `scripts::NkScriptHost::mInputs` | field |
| `scripts::NkHoteScript::mErreur` | `scripts::NkScriptHost::mError` | field |
| `scripts::NkHoteScript::mJournal` | `scripts::NkScriptHost::mLog` | field |
| `scripts::NkHoteScript::mJournalUtilisateur` | `scripts::NkScriptHost::mUserLog` | field |
| `scripts::NkHoteScript::mMonde` | `scripts::NkScriptHost::mWorld` | field |
| `scripts::NkHoteScript::mObjetCourant` | `scripts::NkScriptHost::mCurrentObject` | field |
| `scripts::NkHoteScript::mPhysique` | `scripts::NkScriptHost::mPhysics` | field |
| `scripts::NkHoteScript::mSonsJoues` | `scripts::NkScriptHost::mPlayedSounds` | field |
| `scripts::NkHoteScript::mSortieSon` | `scripts::NkScriptHost::mSoundOutput` | field |
| `scripts::NkHoteScript::mSystemesInscrits` | `scripts::NkScriptHost::mRegisteredSystems` | field |
| `scripts::NkHoteScript::NkEntreeApi::nom` | `scripts::NkScriptHost::NkApiEntry::name` | field |
| `scripts::NkHoteScript::NkInvocation::nom` | `scripts::NkScriptHost::NkInvocation::name` | field |
| `scripts::NkHoteScript::NkInvocation::objet` | `scripts::NkScriptHost::NkInvocation::object` | field |
| `scripts::NkMessageValidationBp::noeud` | `scripts::NkMessageValidationBp::node` | field |
| `scripts::NkMessageValidationBp::prise` | `scripts::NkMessageValidationBp::socket` | field |
| `scripts::NkMessageValidationBp::texte` | `scripts::NkMessageValidationBp::text` | field |
| `scripts::NkModeleGrapheBlueprint::mFonctions` | `scripts::NkBlueprintGraphModel::mFunctions` | field |
| `scripts::NkModeleGrapheBlueprint::mGraphe` | `scripts::NkBlueprintGraphModel::mGraph` | field |
| `scripts::NkModeleGrapheBlueprint::mGroupe` | `scripts::NkBlueprintGraphModel::mGroup` | field |
| `scripts::NkModeleGrapheBlueprint::mGroupeModifie` | `scripts::NkBlueprintGraphModel::mModifiedGroup` | field |
| `scripts::NkModeleGrapheBlueprint::mInstantanes` | `scripts::NkBlueprintGraphModel::mSnapshots` | field |
| `scripts::NkModeleGrapheBlueprint::mPas` | `scripts::NkBlueprintGraphModel::mStep` | field |
| `scripts::NkModeleGrapheBlueprint::mSansInscription` | `scripts::NkBlueprintGraphModel::mWithoutRegistration` | field |
| `scripts::NkRappelConnu::nom` | `scripts::NkKnownCallback::name` | field |
| `scripts::NkScenesGestionnaire::mGestionnaire` | `scripts::NkScenesManager::mManager` | field |
| `scripts::NkSourceBlueprint::mGestes` | `scripts::NkSourceBlueprint::mGestures` | field |
| `scripts::NkSourceBlueprint::mModele` | `scripts::NkSourceBlueprint::mModel` | field |
| `scripts::NkSystemeScript::mHote` | `scripts::NkScriptedSystem::mHost` | field |
| `scripts::NkSystemeScript::mIndice` | `scripts::NkScriptedSystem::mIndex` | field |
| `scripts::NkSystemeScript::precedent` | `scripts::NkScriptedSystem::previous` | field |
| `scripts::NkSystemeScript::suivant` | `scripts::NkScriptedSystem::next` | field |
| `scripts::NkTraceDebogage::couleur` | `scripts::NkDebugTrace::color` | field |
| `scripts::NkTraceDebogage::forme` | `scripts::NkDebugTrace::shape` | field |
| `scripts::NkTraceDebogage::rayon` | `scripts::NkDebugTrace::radius` | field |
| `scripts::NkTraceDebogage::vie` | `scripts::NkDebugTrace::lifetime` | field |
| `scripts::NkValeurScript::entite` | `scripts::NkScriptValue::entity` | field |
| `scripts::NkVariableModeleBp::categorie` | `scripts::NkBpModelVariable::category` | field |
| `scripts::NkVariableModeleBp::defaut` | `scripts::NkBpModelVariable::defaultValue` | field |
| `scripts::NkVariableModeleBp::exposeeCreation` | `scripts::NkBpModelVariable::exposedAtCreation` | field |
| `scripts::NkVariableModeleBp::infobulle` | `scripts::NkBpModelVariable::tooltip` | field |
| `scripts::NkVariableModeleBp::lectureSeule` | `scripts::NkBpModelVariable::readOnly` | field |
| `scripts::NkVariableModeleBp::nom` | `scripts::NkBpModelVariable::name` | field |
| `scripts::NkVariableModeleBp::privee` | `scripts::NkBpModelVariable::isPrivate` | field |
| `scripts::NkVariableModeleBp::reglableInstance` | `scripts::NkBpModelVariable::adjustableInstance` | field |
| `tampon::Etat::empreinte` | `buffer::State::fingerprint` | field |
| `tampon::Etat::graines` | `buffer::State::seeds` | field |
| `tampon::Etat::liensJustes` | `buffer::State::correctLinks` | field |
| `tampon::Lien2::cible` | `buffer::Link2::target` | field |
| `tampon::Ligne::autre` | `buffer::Line::other` | field |
| `tampon::Ligne::valeur` | `buffer::Line::value` | field |
| `tampon::SemeurCpp::mFait` | `buffer::SeederCpp::mDone` | field |
| `vueprojection::Pose::avant` | `vueprojection::Pose::before` | field |
| `vueprojection::Pose::droite` | `vueprojection::Pose::right` | field |
| `vueprojection::Pose::haut` | `vueprojection::Pose::top` | field |
| `ecs::python_natif::gMethodes` | `ecs::python_native::gMethods` | variable |
| `ecs::python_natif::gMonde` | `ecs::python_native::gWorld` | variable |
| `NkTerrainSystem::kNiveauxMax` | `NkTerrainSystem::kMaxLevels` | variable |
| `nogedemo::kBalleDepartY` | `nogedemo::kBallStartY` | variable |
| `nogedemo::kBalleRayon` | `nogedemo::kBallRadius` | variable |
| `nogedemo::kCaissesMax` | `nogedemo::kMaxCrates` | variable |
| `nogedemo::kCoucheDecor` | `nogedemo::kSceneryOverlay` | variable |
| `nogedemo::kCoucheJoueur` | `nogedemo::kPlayerOverlay` | variable |
| `nogedemo::kJoueurCote` | `nogedemo::kPlayerSide` | variable |
| `nogedemo::kJoueurDepartY` | `nogedemo::kPlayerStartY` | variable |
| `nogedemo::kMasseBalle` | `nogedemo::kBallMass` | variable |
| `nogedemo::kMasseCaisse` | `nogedemo::kCrateMass` | variable |
| `nogedemo::kMasseJoueur` | `nogedemo::kPlayerMass` | variable |
| `nogedemo::kNomBalle` | `nogedemo::kBallName` | variable |
| `nogedemo::kNomCamera` | `nogedemo::kCameraName` | variable |
| `nogedemo::kNomJoueur` | `nogedemo::kPlayerName` | variable |
| `nogedemo::kNomSol` | `nogedemo::kGroundName` | variable |
| `nogedemo::kNomSoleil` | `nogedemo::kSunName` | variable |
| `nogedemo::kPrefixeCaisse` | `nogedemo::kCratePrefix` | variable |
| `nogedemo::kSolDemiLargeur` | `nogedemo::kGroundHalfWidth` | variable |
| `nogedemo::kSolEpaisseur` | `nogedemo::kGroundThickness` | variable |
| `scripts::kNkEnteteTexteBp` | `scripts::kNkBpTextHeader` | variable |
| `scripts::kNkMaxRappels` | `scripts::kNkMaxCallbacks` | variable |
| `scripts::kNkRappelsActeur` | `scripts::kNkActorCallbacks` | variable |
| `scripts::kNkRappelsComportement` | `scripts::kNkBehaviourCallbacks` | variable |
| `scripts::kNkRappelsSysteme` | `scripts::kNkSystemCallbacks` | variable |
| `scripts::NkHoteAngelScript::kMaxAbonnements` | `scripts::NkAngelScriptHost::kMaxSubscriptions` | variable |
| `scripts::NkHoteAngelScript::kMaxChamps` | `scripts::NkAngelScriptHost::kMaxFields` | variable |
| `scripts::NkHoteAngelScript::kMaxComposants` | `scripts::NkAngelScriptHost::kMaxComponents` | variable |
| `scripts::NkHoteAngelScript::kMaxEvenements` | `scripts::NkAngelScriptHost::kMaxEvents` | variable |
| `scripts::NkHoteAngelScript::kMaxParametres` | `scripts::NkAngelScriptHost::kMaxParameters` | variable |
| `scripts::NkHoteAngelScript::kMaxSystemes` | `scripts::NkAngelScriptHost::kMaxSystems` | variable |
| `scripts::NkHoteBlueprint::kMaxAbonnements` | `scripts::NkBlueprintHost::kMaxSubscriptions` | variable |
| `scripts::NkHoteBlueprint::kMaxMessagesEcran` | `scripts::NkBlueprintHost::kMaxScreenMessages` | variable |
| `scripts::NkHoteBlueprint::kMaxProfondeur` | `scripts::NkBlueprintHost::kMaxDepth` | variable |
| `scripts::NkHoteLua::kMaxAbonnements` | `scripts::NkLuaHost::kMaxSubscriptions` | variable |
| `scripts::NkHoteLua::kMaxChamps` | `scripts::NkLuaHost::kMaxFields` | variable |
| `scripts::NkHoteLua::kMaxComposants` | `scripts::NkLuaHost::kMaxComponents` | variable |
| `scripts::NkHoteLua::kMaxEvenements` | `scripts::NkLuaHost::kMaxEvents` | variable |
| `scripts::NkHoteLua::kMaxParametres` | `scripts::NkLuaHost::kMaxParameters` | variable |
| `scripts::NkHoteLua::kMaxSystemes` | `scripts::NkLuaHost::kMaxSystems` | variable |
| `scripts::NkHotePocketPy::kMaxAbonnements` | `scripts::NkPocketPyHost::kMaxSubscriptions` | variable |
| `scripts::NkHotePocketPy::kMaxChamps` | `scripts::NkPocketPyHost::kMaxFields` | variable |
| `scripts::NkHotePocketPy::kMaxComposants` | `scripts::NkPocketPyHost::kMaxComponents` | variable |
| `scripts::NkHotePocketPy::kMaxEvenements` | `scripts::NkPocketPyHost::kMaxEvents` | variable |
| `scripts::NkHotePocketPy::kMaxParametres` | `scripts::NkPocketPyHost::kMaxParameters` | variable |
| `scripts::NkHotePocketPy::kMaxSystemes` | `scripts::NkPocketPyHost::kMaxSystems` | variable |
| `scripts::NkHoteScript::kMaxTracesDebogage` | `scripts::NkScriptHost::kMaxDebugTraces` | variable |
| `scripts::NkHoteScript::kTailleErreur` | `scripts::NkScriptHost::kErrorSize` | variable |
| `NK_FICHE_LIRE` | `NK_SHEET_READ` | macro |
| `NKCS_REG_CHAINE` | `NKCS_REG_STRING` | macro |

## The renamed headers

| Former path | New path |
|---|---|
| `Engine/Noge/src/Noge/ECS/Entities/NkBehaviourAppel.h` | `Engine/Noge/src/Noge/ECS/Entities/NkBehaviourCall.h` |
| `Engine/Noge/src/Noge/ECS/Reflet/NkRefletListe.gen.inl` | `Engine/Noge/src/Noge/ECS/Reflection/NkReflectionList.gen.inl` |
| `Engine/Noge/src/Noge/ECS/Reflet/NkRefletMoteur.h` | `Engine/Noge/src/Noge/ECS/Reflection/NkEngineReflection.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/AngelScript/NkHoteAngelScript.h` | `Engine/Noge/src/Noge/ECS/Scripting/AngelScript/NkAngelScriptHost.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintEcart.h` | `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintDiff.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintEdition.h` | `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintEditing.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintGraphe.h` | `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintGraph.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintModele.h` | `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintModel.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintToile.h` | `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintCanvas.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkHoteBlueprint.h` | `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkBlueprintHost.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkNatifsMateriauBp.h` | `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkMaterialBpNatives.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkNatifsPhysiqueBp.h` | `Engine/Noge/src/Noge/ECS/Scripting/Blueprint/NkPhysicsBpNatives.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/Lua/NkHoteLua.h` | `Engine/Noge/src/Noge/ECS/Scripting/Lua/NkLuaHost.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/NkEnumsNatifs.h` | `Engine/Noge/src/Noge/ECS/Scripting/NkNativeEnums.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/NkHoteScript.h` | `Engine/Noge/src/Noge/ECS/Scripting/NkScriptHost.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/NkScenesGestionnaire.h` | `Engine/Noge/src/Noge/ECS/Scripting/NkScenesManager.h` |
| `Engine/Noge/src/Noge/ECS/Scripting/Python/NkHotePocketPy.h` | `Engine/Noge/src/Noge/ECS/Scripting/Python/NkPocketPyHost.h` |
| `Engine/Noge/src/Noge/ECS/Systems/NkCellulesSystem.h` | `Engine/Noge/src/Noge/ECS/Systems/NkCellSystem.h` |
| `Engine/Noge/src/Noge/ECS/Systems/NkOrigineRendu.h` | `Engine/Noge/src/Noge/ECS/Systems/NkRenderOrigin.h` |
| `Engine/Noge/src/Noge/Monde/NkArbreCuit.h` | `Engine/Noge/src/Noge/World/NkBakedTree.h` |
| `Engine/Noge/src/Noge/Monde/NkChaussee.h` | `Engine/Noge/src/Noge/World/NkRoadway.h` |
| `Engine/Noge/src/Noge/Monde/NkDispersion.h` | `Engine/Noge/src/Noge/World/NkScatter.h` |
| `Engine/Noge/src/Noge/Monde/NkMobilier.h` | `Engine/Noge/src/Noge/World/NkFurniture.h` |
| `Engine/Noge/src/Noge/Monde/NkRoutes.h` | `Engine/Noge/src/Noge/World/NkRoads.h` |
| `Engine/Noge/src/Noge/Monde/NkTerrainIle.h` | `Engine/Noge/src/Noge/World/NkIslandTerrain.h` |
| `Engine/Noge/src/Noge/Monde/NkTraficLointain.h` | `Engine/Noge/src/Noge/World/NkDistantTraffic.h` |
| `Engine/Noge/src/Noge/Monde/NkTraficPromu.h` | `Engine/Noge/src/Noge/World/NkPromotedTraffic.h` |
| `Engine/Noge/src/Noge/Rendu/NkBancMouvement.h` | `Engine/Noge/src/Noge/Render/NkMovementBench.h` |
| `Engine/Noge/src/Noge/Rendu/NkFabriqueEffet.h` | `Engine/Noge/src/Noge/Render/NkEffectFactory.h` |
| `Engine/Noge/src/Noge/Rendu/NkLumiereViveNoge.h` | `Engine/Noge/src/Noge/Render/NkNogeLiveLight.h` |
| `Engine/Noge/src/Noge/Rendu/NkMateriauDynamique.h` | `Engine/Noge/src/Noge/Render/NkDynamicMaterial.h` |
| `Engine/Noge/src/Noge/Rendu/NkRenduNoge.h` | `Engine/Noge/src/Noge/Render/NkNogeRender.h` |
| `Engine/Noge/src/Noge/Rendu/NkResolveurMateriau.h` | `Engine/Noge/src/Noge/Render/NkMaterialResolver.h` |
| `Engine/Noge/src/Noge/Rendu/NkSceneRealisteNoge.h` | `Engine/Noge/src/Noge/Render/NkNogeRealisticScene.h` |
| `Engine/Noge/src/Noge/Rendu/NkTriOmbre.h` | `Engine/Noge/src/Noge/Render/NkShadowSort.h` |
