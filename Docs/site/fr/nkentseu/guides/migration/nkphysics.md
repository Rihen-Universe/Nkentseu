---
titre: Migration de NKPhysics : anciens et nouveaux noms
resume: Les anciens noms de NKPhysics et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkphysics
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `physics::NkParticules2D` | `physics::NkParticles2D` | classe |
| `physics::NkAttacheP2D` | `physics::NkAttachmentP2D` | structure |
| `physics::NkContactCorpsP2D` | `physics::NkBodyContactP2D` | structure |
| `physics::NkCorpsP2D` | `physics::NkBodyP2D` | structure |
| `physics::NkEvenementP2D` | `physics::NkEventP2D` | structure |
| `physics::NkLien2D` | `physics::NkLink2D` | structure |
| `physics::NkLimites2D` | `physics::NkLimits2D` | structure |
| `physics::NkParamsFluide2D` | `physics::NkFluidParams2D` | structure |
| `physics::NkParticule2D` | `physics::NkParticle2D` | structure |
| `physics::NkParticules2D::Pointeur` | `physics::NkParticles2D::Pointer` | structure |
| `physics::NkParticules2D::Rigide` | `physics::NkParticles2D::Rigid` | structure |
| `physics::NkPartieP2D` | `physics::NkPartP2D` | structure |
| `physics::NkPhysicsWorld::NkSommets2D` | `physics::NkPhysicsWorld::NkVertices2D` | structure |
| `physics::NkReglagesP2D` | `physics::NkSettingsP2D` | structure |
| `physics::NkSolMouP2D` | `physics::NkSoftGroundP2D` | structure |
| `physics::NkGenreEvenementP2D` | `physics::NkEventKindP2D` | énumération |
| `physics::NkGenreLien2D` | `physics::NkLinkKind2D` | énumération |
| `physics::NkMateriauP2D` | `physics::NkMaterialP2D` | énumération |
| `physics::NkNatureContactP2D` | `physics::NkContactKindP2D` | énumération |
| `physics::NkBodyFlags::NK_BODY_CCD` | `physics::NkBodyFlags::NK_BodyFlags_CCD` | valeur d'énumération |
| `physics::NkBodyFlags::NK_BODY_FIXED_ROT` | `physics::NkBodyFlags::NK_BodyFlags_Fixed_Rot` | valeur d'énumération |
| `physics::NkBodyFlags::NK_BODY_NO_GRAVITY` | `physics::NkBodyFlags::NK_BodyFlags_No_Gravity` | valeur d'énumération |
| `physics::NkBodyFlags::NK_BODY_NONE` | `physics::NkBodyFlags::NK_BodyFlags_None` | valeur d'énumération |
| `physics::NkBodyFlags::NK_BODY_SLEEPING` | `physics::NkBodyFlags::NK_BodyFlags_Sleeping` | valeur d'énumération |
| `physics::NkBodyFlags::NK_BODY_TRIGGER` | `physics::NkBodyFlags::NK_BodyFlags_Trigger` | valeur d'énumération |
| `physics::NkBodyType::DYNAMIC` | `physics::NkBodyType::NK_BodyType_Dynamic` | valeur d'énumération |
| `physics::NkBodyType::KINEMATIC` | `physics::NkBodyType::NK_BodyType_Kinematic` | valeur d'énumération |
| `physics::NkBodyType::STATIC` | `physics::NkBodyType::NK_BodyType_Static` | valeur d'énumération |
| `physics::NkCloth::Kind::BEND` | `physics::NkCloth::Kind::NK_Cloth_Bend` | valeur d'énumération |
| `physics::NkCloth::Kind::SHEAR` | `physics::NkCloth::Kind::NK_Cloth_Shear` | valeur d'énumération |
| `physics::NkCloth::Kind::STRUCTURAL` | `physics::NkCloth::Kind::NK_Cloth_Structural` | valeur d'énumération |
| `physics::NkCombine::AVERAGE` | `physics::NkCombine::NK_Combine_Average` | valeur d'énumération |
| `physics::NkCombine::MAX` | `physics::NkCombine::NK_Combine_Max` | valeur d'énumération |
| `physics::NkCombine::MIN` | `physics::NkCombine::NK_Combine_Min` | valeur d'énumération |
| `physics::NkCombine::MULTIPLY` | `physics::NkCombine::NK_Combine_Multiply` | valeur d'énumération |
| `physics::NkDriveLayout::kAll` | `physics::NkDriveLayout::NK_DriveLayout_All` | valeur d'énumération |
| `physics::NkDriveLayout::kFront` | `physics::NkDriveLayout::NK_DriveLayout_Front` | valeur d'énumération |
| `physics::NkDriveLayout::kRear` | `physics::NkDriveLayout::NK_DriveLayout_Rear` | valeur d'énumération |
| `physics::NkGarmentCollision::NK_AUTO` | `physics::NkGarmentCollision::NK_GarmentCollision_Auto` | valeur d'énumération |
| `physics::NkGarmentCollision::NK_EXACT` | `physics::NkGarmentCollision::NK_GarmentCollision_Exact` | valeur d'énumération |
| `physics::NkGarmentCollision::NK_FIELD` | `physics::NkGarmentCollision::NK_GarmentCollision_Field` | valeur d'énumération |
| `physics::NkGarmentKind::NK_GARMENT_CAPE` | `physics::NkGarmentKind::NK_GarmentKind_Cape` | valeur d'énumération |
| `physics::NkGarmentKind::NK_GARMENT_CHEMISE` | `physics::NkGarmentKind::NK_GarmentKind_Shirt` | valeur d'énumération |
| `physics::NkGarmentKind::NK_GARMENT_COUNT` | `physics::NkGarmentKind::NK_GarmentKind_Count` | valeur d'énumération |
| `physics::NkGarmentKind::NK_GARMENT_FOULARD` | `physics::NkGarmentKind::NK_GarmentKind_Scarf` | valeur d'énumération |
| `physics::NkGarmentKind::NK_GARMENT_JUPE` | `physics::NkGarmentKind::NK_GarmentKind_Skirt` | valeur d'énumération |
| `physics::NkGarmentKind::NK_GARMENT_PANTALON` | `physics::NkGarmentKind::NK_GarmentKind_Trousers` | valeur d'énumération |
| `physics::NkGarmentKind::NK_GARMENT_ROBE` | `physics::NkGarmentKind::NK_GarmentKind_Dress` | valeur d'énumération |
| `physics::NkGarmentKind::NK_GARMENT_TSHIRT` | `physics::NkGarmentKind::NK_GarmentKind_Tshirt` | valeur d'énumération |
| `physics::NkGenreEvenementP2D::NK_CORPS_MOU` | `physics::NkEventKindP2D::NK_EventKindP2D_Soft_Body` | valeur d'énumération |
| `physics::NkGenreEvenementP2D::NK_RIGIDE` | `physics::NkEventKindP2D::NK_EventKindP2D_Rigid` | valeur d'énumération |
| `physics::NkGenreEvenementP2D::NK_ZONE` | `physics::NkEventKindP2D::NK_EventKindP2D_Zone` | valeur d'énumération |
| `physics::NkGenreLien2D::NK_CISAILLEMENT` | `physics::NkLinkKind2D::NK_LinkKind2D_Shear` | valeur d'énumération |
| `physics::NkGenreLien2D::NK_FLEXION` | `physics::NkLinkKind2D::NK_LinkKind2D_Bending` | valeur d'énumération |
| `physics::NkGenreLien2D::NK_LIAISON` | `physics::NkLinkKind2D::NK_LinkKind2D_Link` | valeur d'énumération |
| `physics::NkGenreLien2D::NK_STRUCTURE` | `physics::NkLinkKind2D::NK_LinkKind2D_Structure` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_CHEST` | `physics::NkHumanBone::NK_HumanBone_Chest` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_COUNT` | `physics::NkHumanBone::NK_HumanBone_Count` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_HEAD` | `physics::NkHumanBone::NK_HumanBone_Head` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_HEAD_TOP` | `physics::NkHumanBone::NK_HumanBone_Head_Top` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_HIPS` | `physics::NkHumanBone::NK_HumanBone_Hips` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_L_FOOT` | `physics::NkHumanBone::NK_HumanBone_L_Foot` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_L_FOREARM` | `physics::NkHumanBone::NK_HumanBone_L_Forearm` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_L_HAND` | `physics::NkHumanBone::NK_HumanBone_L_Hand` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_L_LOWER_LEG` | `physics::NkHumanBone::NK_HumanBone_L_Lower_Leg` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_L_SHOULDER` | `physics::NkHumanBone::NK_HumanBone_L_Shoulder` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_L_UPPER_ARM` | `physics::NkHumanBone::NK_HumanBone_L_Upper_ARM` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_L_UPPER_LEG` | `physics::NkHumanBone::NK_HumanBone_L_Upper_Leg` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_NECK` | `physics::NkHumanBone::NK_HumanBone_Neck` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_R_FOOT` | `physics::NkHumanBone::NK_HumanBone_R_Foot` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_R_FOREARM` | `physics::NkHumanBone::NK_HumanBone_R_Forearm` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_R_HAND` | `physics::NkHumanBone::NK_HumanBone_R_Hand` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_R_LOWER_LEG` | `physics::NkHumanBone::NK_HumanBone_R_Lower_Leg` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_R_SHOULDER` | `physics::NkHumanBone::NK_HumanBone_R_Shoulder` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_R_UPPER_ARM` | `physics::NkHumanBone::NK_HumanBone_R_Upper_ARM` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_R_UPPER_LEG` | `physics::NkHumanBone::NK_HumanBone_R_Upper_Leg` | valeur d'énumération |
| `physics::NkHumanBone::NK_HB_SPINE` | `physics::NkHumanBone::NK_HumanBone_Spine` | valeur d'énumération |
| `physics::NkJointType::BALL` | `physics::NkJointType::NK_JointType_Ball` | valeur d'énumération |
| `physics::NkJointType::DISTANCE` | `physics::NkJointType::NK_JointType_Distance` | valeur d'énumération |
| `physics::NkJointType::PRISMATIC` | `physics::NkJointType::NK_JointType_Prismatic` | valeur d'énumération |
| `physics::NkJointType::REVOLUTE` | `physics::NkJointType::NK_JointType_Revolute` | valeur d'énumération |
| `physics::NkJointType::WELD` | `physics::NkJointType::NK_JointType_Weld` | valeur d'énumération |
| `physics::NkMateriauP2D::NK_ATOMES` | `physics::NkMaterialP2D::NK_MaterialP2D_Atoms` | valeur d'énumération |
| `physics::NkMateriauP2D::NK_BALLON` | `physics::NkMaterialP2D::NK_MaterialP2D_Balloon` | valeur d'énumération |
| `physics::NkMateriauP2D::NK_BLOB` | `physics::NkMaterialP2D::NK_MaterialP2D_Blob` | valeur d'énumération |
| `physics::NkMateriauP2D::NK_CORDE` | `physics::NkMaterialP2D::NK_MaterialP2D_Rope` | valeur d'énumération |
| `physics::NkMateriauP2D::NK_COUNT` | `physics::NkMaterialP2D::NK_MaterialP2D_Count` | valeur d'énumération |
| `physics::NkMateriauP2D::NK_EAU` | `physics::NkMaterialP2D::NK_MaterialP2D_Water` | valeur d'énumération |
| `physics::NkMateriauP2D::NK_GELEE` | `physics::NkMaterialP2D::NK_MaterialP2D_Jelly` | valeur d'énumération |
| `physics::NkMateriauP2D::NK_MIEL` | `physics::NkMaterialP2D::NK_MaterialP2D_Honey` | valeur d'énumération |
| `physics::NkMateriauP2D::NK_SABLE` | `physics::NkMaterialP2D::NK_MaterialP2D_Sand` | valeur d'énumération |
| `physics::NkMateriauP2D::NK_TISSU` | `physics::NkMaterialP2D::NK_MaterialP2D_Fabric` | valeur d'énumération |
| `physics::NkNatureContactP2D::NK_P2D_CONTACT_CINEMATIQUE` | `physics::NkContactKindP2D::NK_ContactKindP2D_Kinematic` | valeur d'énumération |
| `physics::NkNatureContactP2D::NK_P2D_CONTACT_DYNAMIQUE` | `physics::NkContactKindP2D::NK_ContactKindP2D_Dynamic` | valeur d'énumération |
| `physics::NkNatureContactP2D::NK_P2D_CONTACT_LIMITES` | `physics::NkContactKindP2D::NK_ContactKindP2D_Limits` | valeur d'énumération |
| `physics::NkNatureContactP2D::NK_P2D_CONTACT_MOU` | `physics::NkContactKindP2D::NK_ContactKindP2D_Soft` | valeur d'énumération |
| `physics::NkNatureContactP2D::NK_P2D_CONTACT_STATIQUE` | `physics::NkContactKindP2D::NK_ContactKindP2D_Static` | valeur d'énumération |
| `physics::NkPresetP2D::NK_BALLON` | `physics::NkPresetP2D::NK_PresetP2D_Balloon` | valeur d'énumération |
| `physics::NkPresetP2D::NK_BLOB` | `physics::NkPresetP2D::NK_PresetP2D_Blob` | valeur d'énumération |
| `physics::NkPresetP2D::NK_CORDE` | `physics::NkPresetP2D::NK_PresetP2D_Rope` | valeur d'énumération |
| `physics::NkPresetP2D::NK_COUNT` | `physics::NkPresetP2D::NK_PresetP2D_Count` | valeur d'énumération |
| `physics::NkPresetP2D::NK_CRISTAL` | `physics::NkPresetP2D::NK_PresetP2D_Crystal` | valeur d'énumération |
| `physics::NkPresetP2D::NK_EAU` | `physics::NkPresetP2D::NK_PresetP2D_Water` | valeur d'énumération |
| `physics::NkPresetP2D::NK_GELEE` | `physics::NkPresetP2D::NK_PresetP2D_Jelly` | valeur d'énumération |
| `physics::NkPresetP2D::NK_MIEL` | `physics::NkPresetP2D::NK_PresetP2D_Honey` | valeur d'énumération |
| `physics::NkPresetP2D::NK_PONT` | `physics::NkPresetP2D::NK_PresetP2D_Bridge` | valeur d'énumération |
| `physics::NkPresetP2D::NK_SABLE` | `physics::NkPresetP2D::NK_PresetP2D_Sand` | valeur d'énumération |
| `physics::NkPresetP2D::NK_SLIME` | `physics::NkPresetP2D::NK_PresetP2D_Slime` | valeur d'énumération |
| `physics::NkPresetP2D::NK_TISSU` | `physics::NkPresetP2D::NK_PresetP2D_Fabric` | valeur d'énumération |
| `physics::NkRoadMaterial::NK_BITUME` | `physics::NkRoadMaterial::NK_RoadMaterial_Asphalt` | valeur d'énumération |
| `physics::NkRoadMaterial::NK_BITUME_FISSURE` | `physics::NkRoadMaterial::NK_RoadMaterial_Asphalt_Crack` | valeur d'énumération |
| `physics::NkRoadMaterial::NK_BOUE` | `physics::NkRoadMaterial::NK_RoadMaterial_Mud` | valeur d'énumération |
| `physics::NkRoadMaterial::NK_COUNT` | `physics::NkRoadMaterial::NK_RoadMaterial_Count` | valeur d'énumération |
| `physics::NkRoadMaterial::NK_FLAQUE` | `physics::NkRoadMaterial::NK_RoadMaterial_Puddle` | valeur d'énumération |
| `physics::NkRoadMaterial::NK_GRAVIER` | `physics::NkRoadMaterial::NK_RoadMaterial_Gravel` | valeur d'énumération |
| `physics::NkRoadMaterial::NK_LATERITE` | `physics::NkRoadMaterial::NK_RoadMaterial_Laterite` | valeur d'énumération |
| `physics::NkSDFSign::NK_PSEUDONORMAL` | `physics::NkSDFSign::NK_SDFSign_Pseudonormal` | valeur d'énumération |
| `physics::NkSDFSign::NK_WINDING` | `physics::NkSDFSign::NK_SDFSign_Winding` | valeur d'énumération |
| `physics::NkAppliquerPresetP2D` | `physics::NkApplyPresetP2D` | fonction |
| `physics::NkCreerBallonP2D` | `physics::NkCreateBalloonP2D` | fonction |
| `physics::NkCreerBlobP2D` | `physics::NkCreateBlobP2D` | fonction |
| `physics::NkCreerCordeP2D` | `physics::NkCreateRopeP2D` | fonction |
| `physics::NkCreerCristalP2D` | `physics::NkCreateCrystalP2D` | fonction |
| `physics::NkCreerFluideP2D` | `physics::NkCreateFluidP2D` | fonction |
| `physics::NkCreerGeleeP2D` | `physics::NkCreateJellyP2D` | fonction |
| `physics::NkCreerPontP2D` | `physics::NkCreateBridgeP2D` | fonction |
| `physics::NkCreerTissuP2D` | `physics::NkCreateFabricP2D` | fonction |
| `physics::NkDensiteReseauP2D` | `physics::NkLatticeDensityP2D` | fonction |
| `physics::NkEstFluideP2D` | `physics::NkIsFluidP2D` | fonction |
| `physics::NkEstGrilleP2D` | `physics::NkIsGridP2D` | fonction |
| `physics::NkEstSoudableP2D` | `physics::NkIsWeldableP2D` | fonction |
| `physics::NkMateriauP2DNom` | `physics::NkMaterialP2DName` | fonction |
| `physics::NkOuvrirPinceauP2D` | `physics::NkOpenBrushP2D` | fonction |
| `physics::NkParticules2D::PourCellules` | `physics::NkParticles2D::ForCells` | fonction |
| `physics::NkParticules2D::PourPaires` | `physics::NkParticles2D::ForPairs` | fonction |
| `physics::NkVerserP2D` | `physics::NkForP2D` | fonction |
| `physics::NkContactCorpsP2D::Touche` | `physics::NkBodyContactP2D::Touches` | méthode |
| `physics::NkParticules2D::Aimant` | `physics::NkParticles2D::Magnet` | méthode |
| `physics::NkParticules2D::AjouterLien` | `physics::NkParticles2D::AddLink` | méthode |
| `physics::NkParticules2D::AjouterParticule` | `physics::NkParticles2D::AddParticle` | méthode |
| `physics::NkParticules2D::AjouterVitesse` | `physics::NkParticles2D::AddVelocity` | méthode |
| `physics::NkParticules2D::AjouterVitessePartie` | `physics::NkParticles2D::AddPartVelocity` | méthode |
| `physics::NkParticules2D::Alea` | `physics::NkParticles2D::Random` | méthode |
| `physics::NkParticules2D::AmortirLiens` | `physics::NkParticles2D::DampLinks` | méthode |
| `physics::NkParticules2D::AppliquerAcceleration` | `physics::NkParticles2D::ApplyAcceleration` | méthode |
| `physics::NkParticules2D::AppliquerCouple` | `physics::NkParticles2D::ApplyTorque` | méthode |
| `physics::NkParticules2D::AppliquerForce` | `physics::NkParticles2D::ApplyForce` | méthode |
| `physics::NkParticules2D::AppliquerForcePartie` | `physics::NkParticles2D::ApplyPartForce` | méthode |
| `physics::NkParticules2D::AppliquerMasse` | `physics::NkParticles2D::ApplyMass` | méthode |
| `physics::NkParticules2D::AppliquerVitesse` | `physics::NkParticles2D::ApplyVelocity` | méthode |
| `physics::NkParticules2D::Attacher` | `physics::NkParticles2D::Attach` | méthode |
| `physics::NkParticules2D::AttacherZone` | `physics::NkParticles2D::AttachZone` | méthode |
| `physics::NkParticules2D::AttachesActives` | `physics::NkParticles2D::ActiveAttachments` | méthode |
| `physics::NkParticules2D::BasculerEpingle` | `physics::NkParticles2D::TogglePin` | méthode |
| `physics::NkParticules2D::BoiteCorps` | `physics::NkParticles2D::BodyBox` | méthode |
| `physics::NkParticules2D::CentreCorps` | `physics::NkParticles2D::BodyCenter` | méthode |
| `physics::NkParticules2D::CentrePartie` | `physics::NkParticles2D::PartCenter` | méthode |
| `physics::NkParticules2D::CibleSaisie` | `physics::NkParticles2D::GrabTarget` | méthode |
| `physics::NkParticules2D::Compacter` | `physics::NkParticles2D::Compact` | méthode |
| `physics::NkParticules2D::ConstruireGrille` | `physics::NkParticles2D::BuildGrid` | méthode |
| `physics::NkParticules2D::ConstruirePaires` | `physics::NkParticles2D::BuildPairs` | méthode |
| `physics::NkParticules2D::ContactCorps` | `physics::NkParticles2D::BodyContact` | méthode |
| `physics::NkParticules2D::ContactPartie` | `physics::NkParticles2D::PartContact` | méthode |
| `physics::NkParticules2D::ContactsDebut` | `physics::NkParticles2D::ContactsStart` | méthode |
| `physics::NkParticules2D::ContactsEnCours` | `physics::NkParticles2D::ContactsInProgress` | méthode |
| `physics::NkParticules2D::ContactsFin` | `physics::NkParticles2D::ContactsEnd` | méthode |
| `physics::NkParticules2D::Couper` | `physics::NkParticles2D::Cut` | méthode |
| `physics::NkParticules2D::CreerPartie` | `physics::NkParticles2D::CreatePart` | méthode |
| `physics::NkParticules2D::CreerPartieBoite` | `physics::NkParticles2D::CreatePartBox` | méthode |
| `physics::NkParticules2D::CreerPartieZone` | `physics::NkParticles2D::CreatePartZone` | méthode |
| `physics::NkParticules2D::Detacher` | `physics::NkParticles2D::Detach` | méthode |
| `physics::NkParticules2D::DetecterZones` | `physics::NkParticles2D::DetectZones` | méthode |
| `physics::NkParticules2D::EnSaisie` | `physics::NkParticles2D::IsGrabbing` | méthode |
| `physics::NkParticules2D::EnSaisiePointeur` | `physics::NkParticles2D::IsPointerGrabbing` | méthode |
| `physics::NkParticules2D::EpinglerCorps` | `physics::NkParticles2D::PinBody` | méthode |
| `physics::NkParticules2D::FermerEvenementsDuPas` | `physics::NkParticles2D::CloseStepEvents` | méthode |
| `physics::NkParticules2D::FinaliserCorps` | `physics::NkParticles2D::FinalizeBody` | méthode |
| `physics::NkParticules2D::FinirAppuis` | `physics::NkParticles2D::FinishSupports` | méthode |
| `physics::NkParticules2D::FreinerRotation` | `physics::NkParticles2D::BrakeRotation` | méthode |
| `physics::NkParticules2D::Gommer` | `physics::NkParticles2D::Erase` | méthode |
| `physics::NkParticules2D::IndexCorps` | `physics::NkParticles2D::BodyIndex` | méthode |
| `physics::NkParticules2D::IndexPartie` | `physics::NkParticles2D::PartIndex` | méthode |
| `physics::NkParticules2D::LiensActifs` | `physics::NkParticles2D::ActiveLinks` | méthode |
| `physics::NkParticules2D::LiensActifsDuCorps` | `physics::NkParticles2D::BodyActiveLinks` | méthode |
| `physics::NkParticules2D::MajVitesses` | `physics::NkParticles2D::UpdateVelocities` | méthode |
| `physics::NkParticules2D::NoterContact` | `physics::NkParticles2D::RecordContact` | méthode |
| `physics::NkParticules2D::NoterPaire` | `physics::NkParticles2D::RecordPair` | méthode |
| `physics::NkParticules2D::NouveauCorps` | `physics::NkParticles2D::NewBody` | méthode |
| `physics::NkParticules2D::OuvrirContactsDuPas` | `physics::NkParticles2D::OpenStepContacts` | méthode |
| `physics::NkParticules2D::ParamsFluide` | `physics::NkParticles2D::FluidParams` | méthode |
| `physics::NkParticules2D::ParticuleProche` | `physics::NkParticles2D::NearestParticle` | méthode |
| `physics::NkParticules2D::ParticulesSaisies` | `physics::NkParticles2D::GrabbedParticles` | méthode |
| `physics::NkParticules2D::Pas` | `physics::NkParticles2D::Step` | méthode |
| `physics::NkParticules2D::PointeursEnSaisie` | `physics::NkParticles2D::GrabbingPointers` | méthode |
| `physics::NkParticules2D::PoseRigide` | `physics::NkParticles2D::RigidPose` | méthode |
| `physics::NkParticules2D::Predire` | `physics::NkParticles2D::Predict` | méthode |
| `physics::NkParticules2D::PreparerAttaches` | `physics::NkParticles2D::PrepareAttachments` | méthode |
| `physics::NkParticules2D::PreparerRigides` | `physics::NkParticles2D::PrepareRigids` | méthode |
| `physics::NkParticules2D::PurgerLiens` | `physics::NkParticles2D::PurgeLinks` | méthode |
| `physics::NkParticules2D::RecalculerPlages` | `physics::NkParticles2D::RecomputeRanges` | méthode |
| `physics::NkParticules2D::Relier` | `physics::NkParticles2D::Link` | méthode |
| `physics::NkParticules2D::RelierCorps` | `physics::NkParticles2D::LinkBodies` | méthode |
| `physics::NkParticules2D::RemapperJeu` | `physics::NkParticles2D::RemapGame` | méthode |
| `physics::NkParticules2D::RemapperRigides` | `physics::NkParticles2D::RemapRigids` | méthode |
| `physics::NkParticules2D::ResoudreAppuis` | `physics::NkParticles2D::SolveSupports` | méthode |
| `physics::NkParticules2D::ResoudreAttaches` | `physics::NkParticles2D::SolveAttachments` | méthode |
| `physics::NkParticules2D::ResoudreForme` | `physics::NkParticles2D::SolveShape` | méthode |
| `physics::NkParticules2D::ResoudreLiens` | `physics::NkParticles2D::SolveLinks` | méthode |
| `physics::NkParticules2D::ResoudreLimites` | `physics::NkParticles2D::SolveLimits` | méthode |
| `physics::NkParticules2D::ResoudreParticules` | `physics::NkParticles2D::SolveParticles` | méthode |
| `physics::NkParticules2D::ResoudrePression` | `physics::NkParticles2D::SolvePressure` | méthode |
| `physics::NkParticules2D::ResoudreRigides` | `physics::NkParticles2D::SolveRigids` | méthode |
| `physics::NkParticules2D::ResoudreSaisie` | `physics::NkParticles2D::SolveGrab` | méthode |
| `physics::NkParticules2D::ResoudreSaisiesPointeurs` | `physics::NkParticles2D::SolvePointerGrabs` | méthode |
| `physics::NkParticules2D::RetirerVoisin` | `physics::NkParticles2D::RemoveNeighbor` | méthode |
| `physics::NkParticules2D::SaisirDebut` | `physics::NkParticles2D::GrabStart` | méthode |
| `physics::NkParticules2D::SaisirFin` | `physics::NkParticles2D::GrabEnd` | méthode |
| `physics::NkParticules2D::SaisirPointeurDebut` | `physics::NkParticles2D::GrabPointerStart` | méthode |
| `physics::NkParticules2D::SaisirPointeurFin` | `physics::NkParticles2D::GrabPointerEnd` | méthode |
| `physics::NkParticules2D::SaisirPointeursFin` | `physics::NkParticles2D::GrabPointersEnd` | méthode |
| `physics::NkParticules2D::SaisirPointeurVers` | `physics::NkParticles2D::GrabPointerTo` | méthode |
| `physics::NkParticules2D::SaisirVers` | `physics::NkParticles2D::GrabTo` | méthode |
| `physics::NkParticules2D::SolMouSous` | `physics::NkParticles2D::SoftGroundBelow` | méthode |
| `physics::NkParticules2D::Souder` | `physics::NkParticles2D::Weld` | méthode |
| `physics::NkParticules2D::SousPas` | `physics::NkParticles2D::SubStep` | méthode |
| `physics::NkParticules2D::SupprimerCorps` | `physics::NkParticles2D::RemoveBody` | méthode |
| `physics::NkParticules2D::SupprimerPartie` | `physics::NkParticles2D::RemovePart` | méthode |
| `physics::NkParticules2D::Translater` | `physics::NkParticles2D::Translate` | méthode |
| `physics::NkParticules2D::TrouverPartie` | `physics::NkParticles2D::FindPart` | méthode |
| `physics::NkParticules2D::Vider` | `physics::NkParticles2D::Clear` | méthode |
| `physics::NkParticules2D::Viscosite` | `physics::NkParticles2D::Viscosity` | méthode |
| `physics::NkParticules2D::VitesseAngulaireCorps` | `physics::NkParticles2D::BodyAngularVelocity` | méthode |
| `physics::NkParticules2D::VitesseCorps` | `physics::NkParticles2D::BodyVelocity` | méthode |
| `physics::NkParticules2D::VitessePartie` | `physics::NkParticles2D::PartVelocity` | méthode |
| `physics::NkPhysicsWorld::ContraindrePlan` | `physics::NkPhysicsWorld::ConstrainPlane` | méthode |
| `physics::NkPhysicsWorld::Sommets2D` | `physics::NkPhysicsWorld::Vertices2D` | méthode |
| `physics::NkPhysicsWorld::SynchroniserSommets2D` | `physics::NkPhysicsWorld::SyncVertices2D` | méthode |
| `physics::NkRoadSurface::Recaler` | `physics::NkRoadSurface::Realign` | méthode |
| `physics::NkAttacheP2D::ancre` | `physics::NkAttachmentP2D::anchor` | champ |
| `physics::NkAttacheP2D::casse` | `physics::NkAttachmentP2D::broken` | champ |
| `physics::NkAttacheP2D::corps` | `physics::NkAttachmentP2D::body` | champ |
| `physics::NkAttacheP2D::ecart` | `physics::NkAttachmentP2D::gap` | champ |
| `physics::NkAttacheP2D::particule` | `physics::NkAttachmentP2D::particle` | champ |
| `physics::NkAttacheP2D::raideur` | `physics::NkAttachmentP2D::stiffness` | champ |
| `physics::NkAttacheP2D::rigide` | `physics::NkAttachmentP2D::rigid` | champ |
| `physics::NkBodyProximity::mCellTri` | `physics::NkBodyProximity::mCellSort` | champ |
| `physics::NkClothTraceSub::bodyExces` | `physics::NkClothTraceSub::bodyExcess` | champ |
| `physics::NkContactCorpsP2D::autreCorps` | `physics::NkBodyContactP2D::otherBody` | champ |
| `physics::NkContactCorpsP2D::cinematique` | `physics::NkBodyContactP2D::kinematic` | champ |
| `physics::NkContactCorpsP2D::dynamique` | `physics::NkBodyContactP2D::dynamic` | champ |
| `physics::NkContactCorpsP2D::limites` | `physics::NkBodyContactP2D::limits` | champ |
| `physics::NkContactCorpsP2D::mou` | `physics::NkBodyContactP2D::soft` | champ |
| `physics::NkContactCorpsP2D::normale` | `physics::NkBodyContactP2D::normal` | champ |
| `physics::NkContactCorpsP2D::particules` | `physics::NkBodyContactP2D::particles` | champ |
| `physics::NkContactCorpsP2D::rigide` | `physics::NkBodyContactP2D::rigid` | champ |
| `physics::NkContactCorpsP2D::statique` | `physics::NkBodyContactP2D::staticCount` | champ |
| `physics::NkCorpsP2D::actif` | `physics::NkBodyP2D::active` | champ |
| `physics::NkCorpsP2D::aireRepos` | `physics::NkBodyP2D::restArea` | champ |
| `physics::NkCorpsP2D::amortissement` | `physics::NkBodyP2D::damping` | champ |
| `physics::NkCorpsP2D::appuiStable` | `physics::NkBodyP2D::stableSupport` | champ |
| `physics::NkCorpsP2D::couplageRigide` | `physics::NkBodyP2D::rigidCoupling` | champ |
| `physics::NkCorpsP2D::debut` | `physics::NkBodyP2D::start` | champ |
| `physics::NkCorpsP2D::espacement` | `physics::NkBodyP2D::spacing` | champ |
| `physics::NkCorpsP2D::formeRaideur` | `physics::NkBodyP2D::shapeStiffness` | champ |
| `physics::NkCorpsP2D::freinAir` | `physics::NkBodyP2D::airBrake` | champ |
| `physics::NkCorpsP2D::lienDebut` | `physics::NkBodyP2D::linkStart` | champ |
| `physics::NkCorpsP2D::lienNombre` | `physics::NkBodyP2D::linkCount` | champ |
| `physics::NkCorpsP2D::masseParticule` | `physics::NkBodyP2D::particleMass` | champ |
| `physics::NkCorpsP2D::nombre` | `physics::NkBodyP2D::count` | champ |
| `physics::NkCorpsP2D::plasticite` | `physics::NkBodyP2D::plasticity` | champ |
| `physics::NkCorpsP2D::pression` | `physics::NkBodyP2D::pressure` | champ |
| `physics::NkCorpsP2D::raideur` | `physics::NkBodyP2D::stiffness` | champ |
| `physics::NkCorpsP2D::utilisateur` | `physics::NkBodyP2D::user` | champ |
| `physics::NkCorpsP2D::viscosite` | `physics::NkBodyP2D::viscosity` | champ |
| `physics::NkEvenementP2D::autre` | `physics::NkEventP2D::other` | champ |
| `physics::NkEvenementP2D::corps` | `physics::NkEventP2D::body` | champ |
| `physics::NkEvenementP2D::genre` | `physics::NkEventP2D::kind` | champ |
| `physics::NkLien2D::casse` | `physics::NkLink2D::broken` | champ |
| `physics::NkLien2D::corps` | `physics::NkLink2D::body` | champ |
| `physics::NkLien2D::genre` | `physics::NkLink2D::kind` | champ |
| `physics::NkLien2D::repos` | `physics::NkLink2D::rest` | champ |
| `physics::NkLien2D::reposInitial` | `physics::NkLink2D::initialRest` | champ |
| `physics::NkLimites2D::actif` | `physics::NkLimits2D::active` | champ |
| `physics::NkLimites2D::bas` | `physics::NkLimits2D::bottom` | champ |
| `physics::NkLimites2D::droite` | `physics::NkLimits2D::right` | champ |
| `physics::NkLimites2D::gauche` | `physics::NkLimits2D::left` | champ |
| `physics::NkLimites2D::haut` | `physics::NkLimits2D::top` | champ |
| `physics::NkLimites2D::murs` | `physics::NkLimits2D::walls` | champ |
| `physics::NkLimites2D::plafond` | `physics::NkLimits2D::ceiling` | champ |
| `physics::NkMeshInsideTester::mCellTri` | `physics::NkMeshInsideTester::mCellSort` | champ |
| `physics::NkParamsFluide2D::kPression` | `physics::NkFluidParams2D::kPressure` | champ |
| `physics::NkParamsFluide2D::kProche` | `physics::NkFluidParams2D::kNear` | champ |
| `physics::NkParticule2D::corps` | `physics::NkParticle2D::body` | champ |
| `physics::NkParticule2D::densite` | `physics::NkParticle2D::density` | champ |
| `physics::NkParticule2D::densiteProche` | `physics::NkParticle2D::nearDensity` | champ |
| `physics::NkParticule2D::epingle` | `physics::NkParticle2D::pinned` | champ |
| `physics::NkParticule2D::invMasse` | `physics::NkParticle2D::invMass` | champ |
| `physics::NkParticule2D::masse` | `physics::NkParticle2D::mass` | champ |
| `physics::NkParticule2D::nbVoisins` | `physics::NkParticle2D::nbNeighbors` | champ |
| `physics::NkParticule2D::normale` | `physics::NkParticle2D::normal` | champ |
| `physics::NkParticule2D::rayon` | `physics::NkParticle2D::radius` | champ |
| `physics::NkParticule2D::repos` | `physics::NkParticle2D::rest` | champ |
| `physics::NkParticule2D::saisie` | `physics::NkParticle2D::grabbed` | champ |
| `physics::NkParticule2D::vit` | `physics::NkParticle2D::vel` | champ |
| `physics::NkParticule2D::voisins` | `physics::NkParticle2D::neighbors` | champ |
| `physics::NkParticules2D::attaches` | `physics::NkParticles2D::attachments` | champ |
| `physics::NkParticules2D::corps` | `physics::NkParticles2D::bodies` | champ |
| `physics::NkParticules2D::liens` | `physics::NkParticles2D::links` | champ |
| `physics::NkParticules2D::mAlea` | `physics::NkParticles2D::mRandom` | champ |
| `physics::NkParticules2D::mAppuiPresent` | `physics::NkParticles2D::mSupportPresent` | champ |
| `physics::NkParticules2D::mAttacheRigide` | `physics::NkParticles2D::mRigidAttachment` | champ |
| `physics::NkParticules2D::mCasseesPurgeables` | `physics::NkParticles2D::mBrokenPurgeable` | champ |
| `physics::NkParticules2D::mCellDebut` | `physics::NkParticles2D::mCellStart` | champ |
| `physics::NkParticules2D::mCellFin` | `physics::NkParticles2D::mCellEnd` | champ |
| `physics::NkParticules2D::mCibleSaisie` | `physics::NkParticles2D::mGrabTarget` | champ |
| `physics::NkParticules2D::mCleTri` | `physics::NkParticles2D::mSortKey` | champ |
| `physics::NkParticules2D::mContactMou` | `physics::NkParticles2D::mSoftContact` | champ |
| `physics::NkParticules2D::mContactNormale` | `physics::NkParticles2D::mContactNormal` | champ |
| `physics::NkParticules2D::mContactRigide` | `physics::NkParticles2D::mRigidContact` | champ |
| `physics::NkParticules2D::mDebuts` | `physics::NkParticles2D::mStarts` | champ |
| `physics::NkParticules2D::mEstFluide` | `physics::NkParticles2D::mIsFluid` | champ |
| `physics::NkParticules2D::mFins` | `physics::NkParticles2D::mEnds` | champ |
| `physics::NkParticules2D::mFluide` | `physics::NkParticles2D::mFluid` | champ |
| `physics::NkParticules2D::mGrilleValide` | `physics::NkParticles2D::mGridValid` | champ |
| `physics::NkParticules2D::mOrigine` | `physics::NkParticles2D::mOrigin` | champ |
| `physics::NkParticules2D::mPaires` | `physics::NkParticles2D::mPairs` | champ |
| `physics::NkParticules2D::mPairesPas` | `physics::NkParticles2D::mStepPairs` | champ |
| `physics::NkParticules2D::mPairesPrec` | `physics::NkParticles2D::mPrevPairs` | champ |
| `physics::NkParticules2D::mPointeurs` | `physics::NkParticles2D::mPointers` | champ |
| `physics::NkParticules2D::mPtrDecalage` | `physics::NkParticles2D::mPtrOffset` | champ |
| `physics::NkParticules2D::mPtrParticule` | `physics::NkParticles2D::mPtrParticle` | champ |
| `physics::NkParticules2D::mRigides` | `physics::NkParticles2D::mRigids` | champ |
| `physics::NkParticules2D::mSaisis` | `physics::NkParticles2D::mGrabbed` | champ |
| `physics::NkParticules2D::mSaisisDecalage` | `physics::NkParticles2D::mGrabbedOffset` | champ |
| `physics::NkParticules2D::mTri` | `physics::NkParticles2D::mSort` | champ |
| `physics::NkParticules2D::particules` | `physics::NkParticles2D::particles` | champ |
| `physics::NkParticules2D::parties` | `physics::NkParticles2D::parts` | champ |
| `physics::NkParticules2D::partiesParticules` | `physics::NkParticles2D::partParticles` | champ |
| `physics::NkParticules2D::Pointeur::cible` | `physics::NkParticles2D::Pointer::target` | champ |
| `physics::NkParticules2D::prochainId` | `physics::NkParticles2D::nextId` | champ |
| `physics::NkParticules2D::prochainIdPartie` | `physics::NkParticles2D::nextPartId` | champ |
| `physics::NkParticules2D::reglages` | `physics::NkParticles2D::settings` | champ |
| `physics::NkParticules2D::Rigide::angleCorps` | `physics::NkParticles2D::Rigid::bodyAngle` | champ |
| `physics::NkParticules2D::Rigide::appui` | `physics::NkParticles2D::Rigid::support` | champ |
| `physics::NkParticules2D::Rigide::appuiTouche` | `physics::NkParticles2D::Rigid::supportTouched` | champ |
| `physics::NkParticules2D::Rigide::centre` | `physics::NkParticles2D::Rigid::center` | champ |
| `physics::NkParticules2D::Rigide::corps` | `physics::NkParticles2D::Rigid::body` | champ |
| `physics::NkParticules2D::Rigide::demi` | `physics::NkParticles2D::Rigid::half` | champ |
| `physics::NkParticules2D::Rigide::forme` | `physics::NkParticles2D::Rigid::shape` | champ |
| `physics::NkParticules2D::Rigide::gravite` | `physics::NkParticles2D::Rigid::gravity` | champ |
| `physics::NkParticules2D::Rigide::invInertie` | `physics::NkParticles2D::Rigid::invInertia` | champ |
| `physics::NkParticules2D::Rigide::invMasse` | `physics::NkParticles2D::Rigid::invMass` | champ |
| `physics::NkParticules2D::Rigide::lVit` | `physics::NkParticles2D::Rigid::lVel` | champ |
| `physics::NkParticules2D::Rigide::posCorps` | `physics::NkParticles2D::Rigid::bodyPos` | champ |
| `physics::NkParticules2D::Rigide::rayon` | `physics::NkParticles2D::Rigid::radius` | champ |
| `physics::NkParticules2D::Rigide::vitesse` | `physics::NkParticles2D::Rigid::velocity` | champ |
| `physics::NkParticules2D::Rigide::vitessePose` | `physics::NkParticles2D::Rigid::velocityPose` | champ |
| `physics::NkPartieP2D::corps` | `physics::NkPartP2D::body` | champ |
| `physics::NkPartieP2D::debut` | `physics::NkPartP2D::start` | champ |
| `physics::NkPartieP2D::nom` | `physics::NkPartP2D::name` | champ |
| `physics::NkPartieP2D::nombre` | `physics::NkPartP2D::count` | champ |
| `physics::NkPhysicsWorld::mSommets2D` | `physics::NkPhysicsWorld::mVertices2D` | champ |
| `physics::NkPhysicsWorld::NkSommets2D::corps` | `physics::NkPhysicsWorld::NkVertices2D::body` | champ |
| `physics::NkPhysicsWorld::NkSommets2D::monde` | `physics::NkPhysicsWorld::NkVertices2D::world` | champ |
| `physics::NkPhysicsWorld::NkSommets2D::nombre` | `physics::NkPhysicsWorld::NkVertices2D::count` | champ |
| `physics::NkReglagesP2D::amortAir` | `physics::NkSettingsP2D::airDamp` | champ |
| `physics::NkReglagesP2D::echelleTemps` | `physics::NkSettingsP2D::timeScale` | champ |
| `physics::NkReglagesP2D::gravite` | `physics::NkSettingsP2D::gravity` | champ |
| `physics::NkReglagesP2D::limites` | `physics::NkSettingsP2D::limits` | champ |
| `physics::NkReglagesP2D::soudure` | `physics::NkSettingsP2D::weld` | champ |
| `physics::NkReglagesP2D::sousPas` | `physics::NkSettingsP2D::subStep` | champ |
| `physics::NkReglagesP2D::vent` | `physics::NkSettingsP2D::wind` | champ |
| `physics::NkRoadWear::graine` | `physics::NkRoadWear::seed` | champ |
| `physics::NkRoadWear::pluie` | `physics::NkRoadWear::rain` | champ |
| `physics::NkRoadWear::usure` | `physics::NkRoadWear::wear` | champ |
| `physics::NkSolMouP2D::normale` | `physics::NkSoftGroundP2D::normal` | champ |
| `physics::NkSolMouP2D::particules` | `physics::NkSoftGroundP2D::particles` | champ |
| `physics::NkSolMouP2D::touche` | `physics::NkSoftGroundP2D::touching` | champ |
| `physics::NkSolMouP2D::vitesse` | `physics::NkSoftGroundP2D::velocity` | champ |
| `physics::NkStatsP2D::contactsRigides` | `physics::NkStatsP2D::rigidContacts` | champ |
| `physics::NkStatsP2D::energieCinetique` | `physics::NkStatsP2D::kineticEnergy` | champ |
| `physics::NkStatsP2D::rupturesAttaches` | `physics::NkStatsP2D::attachmentRuptures` | champ |
| `physics::NkStatsP2D::soudures` | `physics::NkStatsP2D::welds` | champ |
| `physics::NK_P2D_AUCUN` | `physics::NK_P2D_NONE` | variable |
| `physics::NK_P2D_MAX_VOISINS` | `physics::NK_P2D_MAX_NEIGHBORS` | variable |
| `physics::NK_SOLMOU_FLUIDES` | `physics::NK_SOFT_GROUND_FLUIDS` | variable |
| `physics::NK_SOLMOU_VX_CORPS` | `physics::NK_SOFT_GROUND_VX_BODY` | variable |
| `physics::NK_SOLMOU_VX_LOCALE` | `physics::NK_SOFT_GROUND_VX_LOCAL` | variable |
| `physics::NK_SOLMOU_X_NUL` | `physics::NK_SOFT_GROUND_X_ZERO` | variable |
| `physics::NK_SOMMETS_2D_MAX` | `physics::NK_VERTICES_2D_MAX` | variable |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKPhysics/src/NKPhysics/NkParticules2D.h` | `Kernel/Runtime/NKPhysics/src/NKPhysics/NkParticles2D.h` |
| `Kernel/Runtime/NKPhysics/src/NKPhysics/NkParticules2DFabrique.h` | `Kernel/Runtime/NKPhysics/src/NKPhysics/NkParticles2DFactory.h` |
