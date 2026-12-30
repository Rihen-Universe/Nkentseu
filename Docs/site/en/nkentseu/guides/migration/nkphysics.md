---
titre: Migrating NKPhysics: former and new names
resume: The former names of NKPhysics and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkphysics
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `physics::NkParticules2D` | `physics::NkParticles2D` | class |
| `physics::NkAttacheP2D` | `physics::NkAttachmentP2D` | struct |
| `physics::NkContactCorpsP2D` | `physics::NkBodyContactP2D` | struct |
| `physics::NkCorpsP2D` | `physics::NkBodyP2D` | struct |
| `physics::NkEvenementP2D` | `physics::NkEventP2D` | struct |
| `physics::NkLien2D` | `physics::NkLink2D` | struct |
| `physics::NkLimites2D` | `physics::NkLimits2D` | struct |
| `physics::NkParamsFluide2D` | `physics::NkFluidParams2D` | struct |
| `physics::NkParticule2D` | `physics::NkParticle2D` | struct |
| `physics::NkParticules2D::Pointeur` | `physics::NkParticles2D::Pointer` | struct |
| `physics::NkParticules2D::Rigide` | `physics::NkParticles2D::Rigid` | struct |
| `physics::NkPartieP2D` | `physics::NkPartP2D` | struct |
| `physics::NkPhysicsWorld::NkSommets2D` | `physics::NkPhysicsWorld::NkVertices2D` | struct |
| `physics::NkReglagesP2D` | `physics::NkSettingsP2D` | struct |
| `physics::NkSolMouP2D` | `physics::NkSoftGroundP2D` | struct |
| `physics::NkGenreEvenementP2D` | `physics::NkEventKindP2D` | enum |
| `physics::NkGenreLien2D` | `physics::NkLinkKind2D` | enum |
| `physics::NkMateriauP2D` | `physics::NkMaterialP2D` | enum |
| `physics::NkNatureContactP2D` | `physics::NkContactKindP2D` | enum |
| `physics::NkBodyFlags::NK_BODY_CCD` | `physics::NkBodyFlags::NK_BodyFlags_CCD` | enum value |
| `physics::NkBodyFlags::NK_BODY_FIXED_ROT` | `physics::NkBodyFlags::NK_BodyFlags_Fixed_Rot` | enum value |
| `physics::NkBodyFlags::NK_BODY_NO_GRAVITY` | `physics::NkBodyFlags::NK_BodyFlags_No_Gravity` | enum value |
| `physics::NkBodyFlags::NK_BODY_NONE` | `physics::NkBodyFlags::NK_BodyFlags_None` | enum value |
| `physics::NkBodyFlags::NK_BODY_SLEEPING` | `physics::NkBodyFlags::NK_BodyFlags_Sleeping` | enum value |
| `physics::NkBodyFlags::NK_BODY_TRIGGER` | `physics::NkBodyFlags::NK_BodyFlags_Trigger` | enum value |
| `physics::NkBodyType::DYNAMIC` | `physics::NkBodyType::NK_BodyType_Dynamic` | enum value |
| `physics::NkBodyType::KINEMATIC` | `physics::NkBodyType::NK_BodyType_Kinematic` | enum value |
| `physics::NkBodyType::STATIC` | `physics::NkBodyType::NK_BodyType_Static` | enum value |
| `physics::NkCloth::Kind::BEND` | `physics::NkCloth::Kind::NK_Cloth_Bend` | enum value |
| `physics::NkCloth::Kind::SHEAR` | `physics::NkCloth::Kind::NK_Cloth_Shear` | enum value |
| `physics::NkCloth::Kind::STRUCTURAL` | `physics::NkCloth::Kind::NK_Cloth_Structural` | enum value |
| `physics::NkCombine::AVERAGE` | `physics::NkCombine::NK_Combine_Average` | enum value |
| `physics::NkCombine::MAX` | `physics::NkCombine::NK_Combine_Max` | enum value |
| `physics::NkCombine::MIN` | `physics::NkCombine::NK_Combine_Min` | enum value |
| `physics::NkCombine::MULTIPLY` | `physics::NkCombine::NK_Combine_Multiply` | enum value |
| `physics::NkDriveLayout::kAll` | `physics::NkDriveLayout::NK_DriveLayout_All` | enum value |
| `physics::NkDriveLayout::kFront` | `physics::NkDriveLayout::NK_DriveLayout_Front` | enum value |
| `physics::NkDriveLayout::kRear` | `physics::NkDriveLayout::NK_DriveLayout_Rear` | enum value |
| `physics::NkGarmentCollision::NK_AUTO` | `physics::NkGarmentCollision::NK_GarmentCollision_Auto` | enum value |
| `physics::NkGarmentCollision::NK_EXACT` | `physics::NkGarmentCollision::NK_GarmentCollision_Exact` | enum value |
| `physics::NkGarmentCollision::NK_FIELD` | `physics::NkGarmentCollision::NK_GarmentCollision_Field` | enum value |
| `physics::NkGarmentKind::NK_GARMENT_CAPE` | `physics::NkGarmentKind::NK_GarmentKind_Cape` | enum value |
| `physics::NkGarmentKind::NK_GARMENT_CHEMISE` | `physics::NkGarmentKind::NK_GarmentKind_Shirt` | enum value |
| `physics::NkGarmentKind::NK_GARMENT_COUNT` | `physics::NkGarmentKind::NK_GarmentKind_Count` | enum value |
| `physics::NkGarmentKind::NK_GARMENT_FOULARD` | `physics::NkGarmentKind::NK_GarmentKind_Scarf` | enum value |
| `physics::NkGarmentKind::NK_GARMENT_JUPE` | `physics::NkGarmentKind::NK_GarmentKind_Skirt` | enum value |
| `physics::NkGarmentKind::NK_GARMENT_PANTALON` | `physics::NkGarmentKind::NK_GarmentKind_Trousers` | enum value |
| `physics::NkGarmentKind::NK_GARMENT_ROBE` | `physics::NkGarmentKind::NK_GarmentKind_Dress` | enum value |
| `physics::NkGarmentKind::NK_GARMENT_TSHIRT` | `physics::NkGarmentKind::NK_GarmentKind_Tshirt` | enum value |
| `physics::NkGenreEvenementP2D::NK_CORPS_MOU` | `physics::NkEventKindP2D::NK_EventKindP2D_Soft_Body` | enum value |
| `physics::NkGenreEvenementP2D::NK_RIGIDE` | `physics::NkEventKindP2D::NK_EventKindP2D_Rigid` | enum value |
| `physics::NkGenreEvenementP2D::NK_ZONE` | `physics::NkEventKindP2D::NK_EventKindP2D_Zone` | enum value |
| `physics::NkGenreLien2D::NK_CISAILLEMENT` | `physics::NkLinkKind2D::NK_LinkKind2D_Shear` | enum value |
| `physics::NkGenreLien2D::NK_FLEXION` | `physics::NkLinkKind2D::NK_LinkKind2D_Bending` | enum value |
| `physics::NkGenreLien2D::NK_LIAISON` | `physics::NkLinkKind2D::NK_LinkKind2D_Link` | enum value |
| `physics::NkGenreLien2D::NK_STRUCTURE` | `physics::NkLinkKind2D::NK_LinkKind2D_Structure` | enum value |
| `physics::NkHumanBone::NK_HB_CHEST` | `physics::NkHumanBone::NK_HumanBone_Chest` | enum value |
| `physics::NkHumanBone::NK_HB_COUNT` | `physics::NkHumanBone::NK_HumanBone_Count` | enum value |
| `physics::NkHumanBone::NK_HB_HEAD` | `physics::NkHumanBone::NK_HumanBone_Head` | enum value |
| `physics::NkHumanBone::NK_HB_HEAD_TOP` | `physics::NkHumanBone::NK_HumanBone_Head_Top` | enum value |
| `physics::NkHumanBone::NK_HB_HIPS` | `physics::NkHumanBone::NK_HumanBone_Hips` | enum value |
| `physics::NkHumanBone::NK_HB_L_FOOT` | `physics::NkHumanBone::NK_HumanBone_L_Foot` | enum value |
| `physics::NkHumanBone::NK_HB_L_FOREARM` | `physics::NkHumanBone::NK_HumanBone_L_Forearm` | enum value |
| `physics::NkHumanBone::NK_HB_L_HAND` | `physics::NkHumanBone::NK_HumanBone_L_Hand` | enum value |
| `physics::NkHumanBone::NK_HB_L_LOWER_LEG` | `physics::NkHumanBone::NK_HumanBone_L_Lower_Leg` | enum value |
| `physics::NkHumanBone::NK_HB_L_SHOULDER` | `physics::NkHumanBone::NK_HumanBone_L_Shoulder` | enum value |
| `physics::NkHumanBone::NK_HB_L_UPPER_ARM` | `physics::NkHumanBone::NK_HumanBone_L_Upper_ARM` | enum value |
| `physics::NkHumanBone::NK_HB_L_UPPER_LEG` | `physics::NkHumanBone::NK_HumanBone_L_Upper_Leg` | enum value |
| `physics::NkHumanBone::NK_HB_NECK` | `physics::NkHumanBone::NK_HumanBone_Neck` | enum value |
| `physics::NkHumanBone::NK_HB_R_FOOT` | `physics::NkHumanBone::NK_HumanBone_R_Foot` | enum value |
| `physics::NkHumanBone::NK_HB_R_FOREARM` | `physics::NkHumanBone::NK_HumanBone_R_Forearm` | enum value |
| `physics::NkHumanBone::NK_HB_R_HAND` | `physics::NkHumanBone::NK_HumanBone_R_Hand` | enum value |
| `physics::NkHumanBone::NK_HB_R_LOWER_LEG` | `physics::NkHumanBone::NK_HumanBone_R_Lower_Leg` | enum value |
| `physics::NkHumanBone::NK_HB_R_SHOULDER` | `physics::NkHumanBone::NK_HumanBone_R_Shoulder` | enum value |
| `physics::NkHumanBone::NK_HB_R_UPPER_ARM` | `physics::NkHumanBone::NK_HumanBone_R_Upper_ARM` | enum value |
| `physics::NkHumanBone::NK_HB_R_UPPER_LEG` | `physics::NkHumanBone::NK_HumanBone_R_Upper_Leg` | enum value |
| `physics::NkHumanBone::NK_HB_SPINE` | `physics::NkHumanBone::NK_HumanBone_Spine` | enum value |
| `physics::NkJointType::BALL` | `physics::NkJointType::NK_JointType_Ball` | enum value |
| `physics::NkJointType::DISTANCE` | `physics::NkJointType::NK_JointType_Distance` | enum value |
| `physics::NkJointType::PRISMATIC` | `physics::NkJointType::NK_JointType_Prismatic` | enum value |
| `physics::NkJointType::REVOLUTE` | `physics::NkJointType::NK_JointType_Revolute` | enum value |
| `physics::NkJointType::WELD` | `physics::NkJointType::NK_JointType_Weld` | enum value |
| `physics::NkMateriauP2D::NK_ATOMES` | `physics::NkMaterialP2D::NK_MaterialP2D_Atoms` | enum value |
| `physics::NkMateriauP2D::NK_BALLON` | `physics::NkMaterialP2D::NK_MaterialP2D_Balloon` | enum value |
| `physics::NkMateriauP2D::NK_BLOB` | `physics::NkMaterialP2D::NK_MaterialP2D_Blob` | enum value |
| `physics::NkMateriauP2D::NK_CORDE` | `physics::NkMaterialP2D::NK_MaterialP2D_Rope` | enum value |
| `physics::NkMateriauP2D::NK_COUNT` | `physics::NkMaterialP2D::NK_MaterialP2D_Count` | enum value |
| `physics::NkMateriauP2D::NK_EAU` | `physics::NkMaterialP2D::NK_MaterialP2D_Water` | enum value |
| `physics::NkMateriauP2D::NK_GELEE` | `physics::NkMaterialP2D::NK_MaterialP2D_Jelly` | enum value |
| `physics::NkMateriauP2D::NK_MIEL` | `physics::NkMaterialP2D::NK_MaterialP2D_Honey` | enum value |
| `physics::NkMateriauP2D::NK_SABLE` | `physics::NkMaterialP2D::NK_MaterialP2D_Sand` | enum value |
| `physics::NkMateriauP2D::NK_TISSU` | `physics::NkMaterialP2D::NK_MaterialP2D_Fabric` | enum value |
| `physics::NkNatureContactP2D::NK_P2D_CONTACT_CINEMATIQUE` | `physics::NkContactKindP2D::NK_ContactKindP2D_Kinematic` | enum value |
| `physics::NkNatureContactP2D::NK_P2D_CONTACT_DYNAMIQUE` | `physics::NkContactKindP2D::NK_ContactKindP2D_Dynamic` | enum value |
| `physics::NkNatureContactP2D::NK_P2D_CONTACT_LIMITES` | `physics::NkContactKindP2D::NK_ContactKindP2D_Limits` | enum value |
| `physics::NkNatureContactP2D::NK_P2D_CONTACT_MOU` | `physics::NkContactKindP2D::NK_ContactKindP2D_Soft` | enum value |
| `physics::NkNatureContactP2D::NK_P2D_CONTACT_STATIQUE` | `physics::NkContactKindP2D::NK_ContactKindP2D_Static` | enum value |
| `physics::NkPresetP2D::NK_BALLON` | `physics::NkPresetP2D::NK_PresetP2D_Balloon` | enum value |
| `physics::NkPresetP2D::NK_BLOB` | `physics::NkPresetP2D::NK_PresetP2D_Blob` | enum value |
| `physics::NkPresetP2D::NK_CORDE` | `physics::NkPresetP2D::NK_PresetP2D_Rope` | enum value |
| `physics::NkPresetP2D::NK_COUNT` | `physics::NkPresetP2D::NK_PresetP2D_Count` | enum value |
| `physics::NkPresetP2D::NK_CRISTAL` | `physics::NkPresetP2D::NK_PresetP2D_Crystal` | enum value |
| `physics::NkPresetP2D::NK_EAU` | `physics::NkPresetP2D::NK_PresetP2D_Water` | enum value |
| `physics::NkPresetP2D::NK_GELEE` | `physics::NkPresetP2D::NK_PresetP2D_Jelly` | enum value |
| `physics::NkPresetP2D::NK_MIEL` | `physics::NkPresetP2D::NK_PresetP2D_Honey` | enum value |
| `physics::NkPresetP2D::NK_PONT` | `physics::NkPresetP2D::NK_PresetP2D_Bridge` | enum value |
| `physics::NkPresetP2D::NK_SABLE` | `physics::NkPresetP2D::NK_PresetP2D_Sand` | enum value |
| `physics::NkPresetP2D::NK_SLIME` | `physics::NkPresetP2D::NK_PresetP2D_Slime` | enum value |
| `physics::NkPresetP2D::NK_TISSU` | `physics::NkPresetP2D::NK_PresetP2D_Fabric` | enum value |
| `physics::NkRoadMaterial::NK_BITUME` | `physics::NkRoadMaterial::NK_RoadMaterial_Asphalt` | enum value |
| `physics::NkRoadMaterial::NK_BITUME_FISSURE` | `physics::NkRoadMaterial::NK_RoadMaterial_Asphalt_Crack` | enum value |
| `physics::NkRoadMaterial::NK_BOUE` | `physics::NkRoadMaterial::NK_RoadMaterial_Mud` | enum value |
| `physics::NkRoadMaterial::NK_COUNT` | `physics::NkRoadMaterial::NK_RoadMaterial_Count` | enum value |
| `physics::NkRoadMaterial::NK_FLAQUE` | `physics::NkRoadMaterial::NK_RoadMaterial_Puddle` | enum value |
| `physics::NkRoadMaterial::NK_GRAVIER` | `physics::NkRoadMaterial::NK_RoadMaterial_Gravel` | enum value |
| `physics::NkRoadMaterial::NK_LATERITE` | `physics::NkRoadMaterial::NK_RoadMaterial_Laterite` | enum value |
| `physics::NkSDFSign::NK_PSEUDONORMAL` | `physics::NkSDFSign::NK_SDFSign_Pseudonormal` | enum value |
| `physics::NkSDFSign::NK_WINDING` | `physics::NkSDFSign::NK_SDFSign_Winding` | enum value |
| `physics::NkAppliquerPresetP2D` | `physics::NkApplyPresetP2D` | function |
| `physics::NkCreerBallonP2D` | `physics::NkCreateBalloonP2D` | function |
| `physics::NkCreerBlobP2D` | `physics::NkCreateBlobP2D` | function |
| `physics::NkCreerCordeP2D` | `physics::NkCreateRopeP2D` | function |
| `physics::NkCreerCristalP2D` | `physics::NkCreateCrystalP2D` | function |
| `physics::NkCreerFluideP2D` | `physics::NkCreateFluidP2D` | function |
| `physics::NkCreerGeleeP2D` | `physics::NkCreateJellyP2D` | function |
| `physics::NkCreerPontP2D` | `physics::NkCreateBridgeP2D` | function |
| `physics::NkCreerTissuP2D` | `physics::NkCreateFabricP2D` | function |
| `physics::NkDensiteReseauP2D` | `physics::NkLatticeDensityP2D` | function |
| `physics::NkEstFluideP2D` | `physics::NkIsFluidP2D` | function |
| `physics::NkEstGrilleP2D` | `physics::NkIsGridP2D` | function |
| `physics::NkEstSoudableP2D` | `physics::NkIsWeldableP2D` | function |
| `physics::NkMateriauP2DNom` | `physics::NkMaterialP2DName` | function |
| `physics::NkOuvrirPinceauP2D` | `physics::NkOpenBrushP2D` | function |
| `physics::NkParticules2D::PourCellules` | `physics::NkParticles2D::ForCells` | function |
| `physics::NkParticules2D::PourPaires` | `physics::NkParticles2D::ForPairs` | function |
| `physics::NkVerserP2D` | `physics::NkForP2D` | function |
| `physics::NkContactCorpsP2D::Touche` | `physics::NkBodyContactP2D::Touches` | method |
| `physics::NkParticules2D::Aimant` | `physics::NkParticles2D::Magnet` | method |
| `physics::NkParticules2D::AjouterLien` | `physics::NkParticles2D::AddLink` | method |
| `physics::NkParticules2D::AjouterParticule` | `physics::NkParticles2D::AddParticle` | method |
| `physics::NkParticules2D::AjouterVitesse` | `physics::NkParticles2D::AddVelocity` | method |
| `physics::NkParticules2D::AjouterVitessePartie` | `physics::NkParticles2D::AddPartVelocity` | method |
| `physics::NkParticules2D::Alea` | `physics::NkParticles2D::Random` | method |
| `physics::NkParticules2D::AmortirLiens` | `physics::NkParticles2D::DampLinks` | method |
| `physics::NkParticules2D::AppliquerAcceleration` | `physics::NkParticles2D::ApplyAcceleration` | method |
| `physics::NkParticules2D::AppliquerCouple` | `physics::NkParticles2D::ApplyTorque` | method |
| `physics::NkParticules2D::AppliquerForce` | `physics::NkParticles2D::ApplyForce` | method |
| `physics::NkParticules2D::AppliquerForcePartie` | `physics::NkParticles2D::ApplyPartForce` | method |
| `physics::NkParticules2D::AppliquerMasse` | `physics::NkParticles2D::ApplyMass` | method |
| `physics::NkParticules2D::AppliquerVitesse` | `physics::NkParticles2D::ApplyVelocity` | method |
| `physics::NkParticules2D::Attacher` | `physics::NkParticles2D::Attach` | method |
| `physics::NkParticules2D::AttacherZone` | `physics::NkParticles2D::AttachZone` | method |
| `physics::NkParticules2D::AttachesActives` | `physics::NkParticles2D::ActiveAttachments` | method |
| `physics::NkParticules2D::BasculerEpingle` | `physics::NkParticles2D::TogglePin` | method |
| `physics::NkParticules2D::BoiteCorps` | `physics::NkParticles2D::BodyBox` | method |
| `physics::NkParticules2D::CentreCorps` | `physics::NkParticles2D::BodyCenter` | method |
| `physics::NkParticules2D::CentrePartie` | `physics::NkParticles2D::PartCenter` | method |
| `physics::NkParticules2D::CibleSaisie` | `physics::NkParticles2D::GrabTarget` | method |
| `physics::NkParticules2D::Compacter` | `physics::NkParticles2D::Compact` | method |
| `physics::NkParticules2D::ConstruireGrille` | `physics::NkParticles2D::BuildGrid` | method |
| `physics::NkParticules2D::ConstruirePaires` | `physics::NkParticles2D::BuildPairs` | method |
| `physics::NkParticules2D::ContactCorps` | `physics::NkParticles2D::BodyContact` | method |
| `physics::NkParticules2D::ContactPartie` | `physics::NkParticles2D::PartContact` | method |
| `physics::NkParticules2D::ContactsDebut` | `physics::NkParticles2D::ContactsStart` | method |
| `physics::NkParticules2D::ContactsEnCours` | `physics::NkParticles2D::ContactsInProgress` | method |
| `physics::NkParticules2D::ContactsFin` | `physics::NkParticles2D::ContactsEnd` | method |
| `physics::NkParticules2D::Couper` | `physics::NkParticles2D::Cut` | method |
| `physics::NkParticules2D::CreerPartie` | `physics::NkParticles2D::CreatePart` | method |
| `physics::NkParticules2D::CreerPartieBoite` | `physics::NkParticles2D::CreatePartBox` | method |
| `physics::NkParticules2D::CreerPartieZone` | `physics::NkParticles2D::CreatePartZone` | method |
| `physics::NkParticules2D::Detacher` | `physics::NkParticles2D::Detach` | method |
| `physics::NkParticules2D::DetecterZones` | `physics::NkParticles2D::DetectZones` | method |
| `physics::NkParticules2D::EnSaisie` | `physics::NkParticles2D::IsGrabbing` | method |
| `physics::NkParticules2D::EnSaisiePointeur` | `physics::NkParticles2D::IsPointerGrabbing` | method |
| `physics::NkParticules2D::EpinglerCorps` | `physics::NkParticles2D::PinBody` | method |
| `physics::NkParticules2D::FermerEvenementsDuPas` | `physics::NkParticles2D::CloseStepEvents` | method |
| `physics::NkParticules2D::FinaliserCorps` | `physics::NkParticles2D::FinalizeBody` | method |
| `physics::NkParticules2D::FinirAppuis` | `physics::NkParticles2D::FinishSupports` | method |
| `physics::NkParticules2D::FreinerRotation` | `physics::NkParticles2D::BrakeRotation` | method |
| `physics::NkParticules2D::Gommer` | `physics::NkParticles2D::Erase` | method |
| `physics::NkParticules2D::IndexCorps` | `physics::NkParticles2D::BodyIndex` | method |
| `physics::NkParticules2D::IndexPartie` | `physics::NkParticles2D::PartIndex` | method |
| `physics::NkParticules2D::LiensActifs` | `physics::NkParticles2D::ActiveLinks` | method |
| `physics::NkParticules2D::LiensActifsDuCorps` | `physics::NkParticles2D::BodyActiveLinks` | method |
| `physics::NkParticules2D::MajVitesses` | `physics::NkParticles2D::UpdateVelocities` | method |
| `physics::NkParticules2D::NoterContact` | `physics::NkParticles2D::RecordContact` | method |
| `physics::NkParticules2D::NoterPaire` | `physics::NkParticles2D::RecordPair` | method |
| `physics::NkParticules2D::NouveauCorps` | `physics::NkParticles2D::NewBody` | method |
| `physics::NkParticules2D::OuvrirContactsDuPas` | `physics::NkParticles2D::OpenStepContacts` | method |
| `physics::NkParticules2D::ParamsFluide` | `physics::NkParticles2D::FluidParams` | method |
| `physics::NkParticules2D::ParticuleProche` | `physics::NkParticles2D::NearestParticle` | method |
| `physics::NkParticules2D::ParticulesSaisies` | `physics::NkParticles2D::GrabbedParticles` | method |
| `physics::NkParticules2D::Pas` | `physics::NkParticles2D::Step` | method |
| `physics::NkParticules2D::PointeursEnSaisie` | `physics::NkParticles2D::GrabbingPointers` | method |
| `physics::NkParticules2D::PoseRigide` | `physics::NkParticles2D::RigidPose` | method |
| `physics::NkParticules2D::Predire` | `physics::NkParticles2D::Predict` | method |
| `physics::NkParticules2D::PreparerAttaches` | `physics::NkParticles2D::PrepareAttachments` | method |
| `physics::NkParticules2D::PreparerRigides` | `physics::NkParticles2D::PrepareRigids` | method |
| `physics::NkParticules2D::PurgerLiens` | `physics::NkParticles2D::PurgeLinks` | method |
| `physics::NkParticules2D::RecalculerPlages` | `physics::NkParticles2D::RecomputeRanges` | method |
| `physics::NkParticules2D::Relier` | `physics::NkParticles2D::Link` | method |
| `physics::NkParticules2D::RelierCorps` | `physics::NkParticles2D::LinkBodies` | method |
| `physics::NkParticules2D::RemapperJeu` | `physics::NkParticles2D::RemapGame` | method |
| `physics::NkParticules2D::RemapperRigides` | `physics::NkParticles2D::RemapRigids` | method |
| `physics::NkParticules2D::ResoudreAppuis` | `physics::NkParticles2D::SolveSupports` | method |
| `physics::NkParticules2D::ResoudreAttaches` | `physics::NkParticles2D::SolveAttachments` | method |
| `physics::NkParticules2D::ResoudreForme` | `physics::NkParticles2D::SolveShape` | method |
| `physics::NkParticules2D::ResoudreLiens` | `physics::NkParticles2D::SolveLinks` | method |
| `physics::NkParticules2D::ResoudreLimites` | `physics::NkParticles2D::SolveLimits` | method |
| `physics::NkParticules2D::ResoudreParticules` | `physics::NkParticles2D::SolveParticles` | method |
| `physics::NkParticules2D::ResoudrePression` | `physics::NkParticles2D::SolvePressure` | method |
| `physics::NkParticules2D::ResoudreRigides` | `physics::NkParticles2D::SolveRigids` | method |
| `physics::NkParticules2D::ResoudreSaisie` | `physics::NkParticles2D::SolveGrab` | method |
| `physics::NkParticules2D::ResoudreSaisiesPointeurs` | `physics::NkParticles2D::SolvePointerGrabs` | method |
| `physics::NkParticules2D::RetirerVoisin` | `physics::NkParticles2D::RemoveNeighbor` | method |
| `physics::NkParticules2D::SaisirDebut` | `physics::NkParticles2D::GrabStart` | method |
| `physics::NkParticules2D::SaisirFin` | `physics::NkParticles2D::GrabEnd` | method |
| `physics::NkParticules2D::SaisirPointeurDebut` | `physics::NkParticles2D::GrabPointerStart` | method |
| `physics::NkParticules2D::SaisirPointeurFin` | `physics::NkParticles2D::GrabPointerEnd` | method |
| `physics::NkParticules2D::SaisirPointeursFin` | `physics::NkParticles2D::GrabPointersEnd` | method |
| `physics::NkParticules2D::SaisirPointeurVers` | `physics::NkParticles2D::GrabPointerTo` | method |
| `physics::NkParticules2D::SaisirVers` | `physics::NkParticles2D::GrabTo` | method |
| `physics::NkParticules2D::SolMouSous` | `physics::NkParticles2D::SoftGroundBelow` | method |
| `physics::NkParticules2D::Souder` | `physics::NkParticles2D::Weld` | method |
| `physics::NkParticules2D::SousPas` | `physics::NkParticles2D::SubStep` | method |
| `physics::NkParticules2D::SupprimerCorps` | `physics::NkParticles2D::RemoveBody` | method |
| `physics::NkParticules2D::SupprimerPartie` | `physics::NkParticles2D::RemovePart` | method |
| `physics::NkParticules2D::Translater` | `physics::NkParticles2D::Translate` | method |
| `physics::NkParticules2D::TrouverPartie` | `physics::NkParticles2D::FindPart` | method |
| `physics::NkParticules2D::Vider` | `physics::NkParticles2D::Clear` | method |
| `physics::NkParticules2D::Viscosite` | `physics::NkParticles2D::Viscosity` | method |
| `physics::NkParticules2D::VitesseAngulaireCorps` | `physics::NkParticles2D::BodyAngularVelocity` | method |
| `physics::NkParticules2D::VitesseCorps` | `physics::NkParticles2D::BodyVelocity` | method |
| `physics::NkParticules2D::VitessePartie` | `physics::NkParticles2D::PartVelocity` | method |
| `physics::NkPhysicsWorld::ContraindrePlan` | `physics::NkPhysicsWorld::ConstrainPlane` | method |
| `physics::NkPhysicsWorld::Sommets2D` | `physics::NkPhysicsWorld::Vertices2D` | method |
| `physics::NkPhysicsWorld::SynchroniserSommets2D` | `physics::NkPhysicsWorld::SyncVertices2D` | method |
| `physics::NkRoadSurface::Recaler` | `physics::NkRoadSurface::Realign` | method |
| `physics::NkAttacheP2D::ancre` | `physics::NkAttachmentP2D::anchor` | field |
| `physics::NkAttacheP2D::casse` | `physics::NkAttachmentP2D::broken` | field |
| `physics::NkAttacheP2D::corps` | `physics::NkAttachmentP2D::body` | field |
| `physics::NkAttacheP2D::ecart` | `physics::NkAttachmentP2D::gap` | field |
| `physics::NkAttacheP2D::particule` | `physics::NkAttachmentP2D::particle` | field |
| `physics::NkAttacheP2D::raideur` | `physics::NkAttachmentP2D::stiffness` | field |
| `physics::NkAttacheP2D::rigide` | `physics::NkAttachmentP2D::rigid` | field |
| `physics::NkBodyProximity::mCellTri` | `physics::NkBodyProximity::mCellSort` | field |
| `physics::NkClothTraceSub::bodyExces` | `physics::NkClothTraceSub::bodyExcess` | field |
| `physics::NkContactCorpsP2D::autreCorps` | `physics::NkBodyContactP2D::otherBody` | field |
| `physics::NkContactCorpsP2D::cinematique` | `physics::NkBodyContactP2D::kinematic` | field |
| `physics::NkContactCorpsP2D::dynamique` | `physics::NkBodyContactP2D::dynamic` | field |
| `physics::NkContactCorpsP2D::limites` | `physics::NkBodyContactP2D::limits` | field |
| `physics::NkContactCorpsP2D::mou` | `physics::NkBodyContactP2D::soft` | field |
| `physics::NkContactCorpsP2D::normale` | `physics::NkBodyContactP2D::normal` | field |
| `physics::NkContactCorpsP2D::particules` | `physics::NkBodyContactP2D::particles` | field |
| `physics::NkContactCorpsP2D::rigide` | `physics::NkBodyContactP2D::rigid` | field |
| `physics::NkContactCorpsP2D::statique` | `physics::NkBodyContactP2D::staticCount` | field |
| `physics::NkCorpsP2D::actif` | `physics::NkBodyP2D::active` | field |
| `physics::NkCorpsP2D::aireRepos` | `physics::NkBodyP2D::restArea` | field |
| `physics::NkCorpsP2D::amortissement` | `physics::NkBodyP2D::damping` | field |
| `physics::NkCorpsP2D::appuiStable` | `physics::NkBodyP2D::stableSupport` | field |
| `physics::NkCorpsP2D::couplageRigide` | `physics::NkBodyP2D::rigidCoupling` | field |
| `physics::NkCorpsP2D::debut` | `physics::NkBodyP2D::start` | field |
| `physics::NkCorpsP2D::espacement` | `physics::NkBodyP2D::spacing` | field |
| `physics::NkCorpsP2D::formeRaideur` | `physics::NkBodyP2D::shapeStiffness` | field |
| `physics::NkCorpsP2D::freinAir` | `physics::NkBodyP2D::airBrake` | field |
| `physics::NkCorpsP2D::lienDebut` | `physics::NkBodyP2D::linkStart` | field |
| `physics::NkCorpsP2D::lienNombre` | `physics::NkBodyP2D::linkCount` | field |
| `physics::NkCorpsP2D::masseParticule` | `physics::NkBodyP2D::particleMass` | field |
| `physics::NkCorpsP2D::nombre` | `physics::NkBodyP2D::count` | field |
| `physics::NkCorpsP2D::plasticite` | `physics::NkBodyP2D::plasticity` | field |
| `physics::NkCorpsP2D::pression` | `physics::NkBodyP2D::pressure` | field |
| `physics::NkCorpsP2D::raideur` | `physics::NkBodyP2D::stiffness` | field |
| `physics::NkCorpsP2D::utilisateur` | `physics::NkBodyP2D::user` | field |
| `physics::NkCorpsP2D::viscosite` | `physics::NkBodyP2D::viscosity` | field |
| `physics::NkEvenementP2D::autre` | `physics::NkEventP2D::other` | field |
| `physics::NkEvenementP2D::corps` | `physics::NkEventP2D::body` | field |
| `physics::NkEvenementP2D::genre` | `physics::NkEventP2D::kind` | field |
| `physics::NkLien2D::casse` | `physics::NkLink2D::broken` | field |
| `physics::NkLien2D::corps` | `physics::NkLink2D::body` | field |
| `physics::NkLien2D::genre` | `physics::NkLink2D::kind` | field |
| `physics::NkLien2D::repos` | `physics::NkLink2D::rest` | field |
| `physics::NkLien2D::reposInitial` | `physics::NkLink2D::initialRest` | field |
| `physics::NkLimites2D::actif` | `physics::NkLimits2D::active` | field |
| `physics::NkLimites2D::bas` | `physics::NkLimits2D::bottom` | field |
| `physics::NkLimites2D::droite` | `physics::NkLimits2D::right` | field |
| `physics::NkLimites2D::gauche` | `physics::NkLimits2D::left` | field |
| `physics::NkLimites2D::haut` | `physics::NkLimits2D::top` | field |
| `physics::NkLimites2D::murs` | `physics::NkLimits2D::walls` | field |
| `physics::NkLimites2D::plafond` | `physics::NkLimits2D::ceiling` | field |
| `physics::NkMeshInsideTester::mCellTri` | `physics::NkMeshInsideTester::mCellSort` | field |
| `physics::NkParamsFluide2D::kPression` | `physics::NkFluidParams2D::kPressure` | field |
| `physics::NkParamsFluide2D::kProche` | `physics::NkFluidParams2D::kNear` | field |
| `physics::NkParticule2D::corps` | `physics::NkParticle2D::body` | field |
| `physics::NkParticule2D::densite` | `physics::NkParticle2D::density` | field |
| `physics::NkParticule2D::densiteProche` | `physics::NkParticle2D::nearDensity` | field |
| `physics::NkParticule2D::epingle` | `physics::NkParticle2D::pinned` | field |
| `physics::NkParticule2D::invMasse` | `physics::NkParticle2D::invMass` | field |
| `physics::NkParticule2D::masse` | `physics::NkParticle2D::mass` | field |
| `physics::NkParticule2D::nbVoisins` | `physics::NkParticle2D::nbNeighbors` | field |
| `physics::NkParticule2D::normale` | `physics::NkParticle2D::normal` | field |
| `physics::NkParticule2D::rayon` | `physics::NkParticle2D::radius` | field |
| `physics::NkParticule2D::repos` | `physics::NkParticle2D::rest` | field |
| `physics::NkParticule2D::saisie` | `physics::NkParticle2D::grabbed` | field |
| `physics::NkParticule2D::vit` | `physics::NkParticle2D::vel` | field |
| `physics::NkParticule2D::voisins` | `physics::NkParticle2D::neighbors` | field |
| `physics::NkParticules2D::attaches` | `physics::NkParticles2D::attachments` | field |
| `physics::NkParticules2D::corps` | `physics::NkParticles2D::bodies` | field |
| `physics::NkParticules2D::liens` | `physics::NkParticles2D::links` | field |
| `physics::NkParticules2D::mAlea` | `physics::NkParticles2D::mRandom` | field |
| `physics::NkParticules2D::mAppuiPresent` | `physics::NkParticles2D::mSupportPresent` | field |
| `physics::NkParticules2D::mAttacheRigide` | `physics::NkParticles2D::mRigidAttachment` | field |
| `physics::NkParticules2D::mCasseesPurgeables` | `physics::NkParticles2D::mBrokenPurgeable` | field |
| `physics::NkParticules2D::mCellDebut` | `physics::NkParticles2D::mCellStart` | field |
| `physics::NkParticules2D::mCellFin` | `physics::NkParticles2D::mCellEnd` | field |
| `physics::NkParticules2D::mCibleSaisie` | `physics::NkParticles2D::mGrabTarget` | field |
| `physics::NkParticules2D::mCleTri` | `physics::NkParticles2D::mSortKey` | field |
| `physics::NkParticules2D::mContactMou` | `physics::NkParticles2D::mSoftContact` | field |
| `physics::NkParticules2D::mContactNormale` | `physics::NkParticles2D::mContactNormal` | field |
| `physics::NkParticules2D::mContactRigide` | `physics::NkParticles2D::mRigidContact` | field |
| `physics::NkParticules2D::mDebuts` | `physics::NkParticles2D::mStarts` | field |
| `physics::NkParticules2D::mEstFluide` | `physics::NkParticles2D::mIsFluid` | field |
| `physics::NkParticules2D::mFins` | `physics::NkParticles2D::mEnds` | field |
| `physics::NkParticules2D::mFluide` | `physics::NkParticles2D::mFluid` | field |
| `physics::NkParticules2D::mGrilleValide` | `physics::NkParticles2D::mGridValid` | field |
| `physics::NkParticules2D::mOrigine` | `physics::NkParticles2D::mOrigin` | field |
| `physics::NkParticules2D::mPaires` | `physics::NkParticles2D::mPairs` | field |
| `physics::NkParticules2D::mPairesPas` | `physics::NkParticles2D::mStepPairs` | field |
| `physics::NkParticules2D::mPairesPrec` | `physics::NkParticles2D::mPrevPairs` | field |
| `physics::NkParticules2D::mPointeurs` | `physics::NkParticles2D::mPointers` | field |
| `physics::NkParticules2D::mPtrDecalage` | `physics::NkParticles2D::mPtrOffset` | field |
| `physics::NkParticules2D::mPtrParticule` | `physics::NkParticles2D::mPtrParticle` | field |
| `physics::NkParticules2D::mRigides` | `physics::NkParticles2D::mRigids` | field |
| `physics::NkParticules2D::mSaisis` | `physics::NkParticles2D::mGrabbed` | field |
| `physics::NkParticules2D::mSaisisDecalage` | `physics::NkParticles2D::mGrabbedOffset` | field |
| `physics::NkParticules2D::mTri` | `physics::NkParticles2D::mSort` | field |
| `physics::NkParticules2D::particules` | `physics::NkParticles2D::particles` | field |
| `physics::NkParticules2D::parties` | `physics::NkParticles2D::parts` | field |
| `physics::NkParticules2D::partiesParticules` | `physics::NkParticles2D::partParticles` | field |
| `physics::NkParticules2D::Pointeur::cible` | `physics::NkParticles2D::Pointer::target` | field |
| `physics::NkParticules2D::prochainId` | `physics::NkParticles2D::nextId` | field |
| `physics::NkParticules2D::prochainIdPartie` | `physics::NkParticles2D::nextPartId` | field |
| `physics::NkParticules2D::reglages` | `physics::NkParticles2D::settings` | field |
| `physics::NkParticules2D::Rigide::angleCorps` | `physics::NkParticles2D::Rigid::bodyAngle` | field |
| `physics::NkParticules2D::Rigide::appui` | `physics::NkParticles2D::Rigid::support` | field |
| `physics::NkParticules2D::Rigide::appuiTouche` | `physics::NkParticles2D::Rigid::supportTouched` | field |
| `physics::NkParticules2D::Rigide::centre` | `physics::NkParticles2D::Rigid::center` | field |
| `physics::NkParticules2D::Rigide::corps` | `physics::NkParticles2D::Rigid::body` | field |
| `physics::NkParticules2D::Rigide::demi` | `physics::NkParticles2D::Rigid::half` | field |
| `physics::NkParticules2D::Rigide::forme` | `physics::NkParticles2D::Rigid::shape` | field |
| `physics::NkParticules2D::Rigide::gravite` | `physics::NkParticles2D::Rigid::gravity` | field |
| `physics::NkParticules2D::Rigide::invInertie` | `physics::NkParticles2D::Rigid::invInertia` | field |
| `physics::NkParticules2D::Rigide::invMasse` | `physics::NkParticles2D::Rigid::invMass` | field |
| `physics::NkParticules2D::Rigide::lVit` | `physics::NkParticles2D::Rigid::lVel` | field |
| `physics::NkParticules2D::Rigide::posCorps` | `physics::NkParticles2D::Rigid::bodyPos` | field |
| `physics::NkParticules2D::Rigide::rayon` | `physics::NkParticles2D::Rigid::radius` | field |
| `physics::NkParticules2D::Rigide::vitesse` | `physics::NkParticles2D::Rigid::velocity` | field |
| `physics::NkParticules2D::Rigide::vitessePose` | `physics::NkParticles2D::Rigid::velocityPose` | field |
| `physics::NkPartieP2D::corps` | `physics::NkPartP2D::body` | field |
| `physics::NkPartieP2D::debut` | `physics::NkPartP2D::start` | field |
| `physics::NkPartieP2D::nom` | `physics::NkPartP2D::name` | field |
| `physics::NkPartieP2D::nombre` | `physics::NkPartP2D::count` | field |
| `physics::NkPhysicsWorld::mSommets2D` | `physics::NkPhysicsWorld::mVertices2D` | field |
| `physics::NkPhysicsWorld::NkSommets2D::corps` | `physics::NkPhysicsWorld::NkVertices2D::body` | field |
| `physics::NkPhysicsWorld::NkSommets2D::monde` | `physics::NkPhysicsWorld::NkVertices2D::world` | field |
| `physics::NkPhysicsWorld::NkSommets2D::nombre` | `physics::NkPhysicsWorld::NkVertices2D::count` | field |
| `physics::NkReglagesP2D::amortAir` | `physics::NkSettingsP2D::airDamp` | field |
| `physics::NkReglagesP2D::echelleTemps` | `physics::NkSettingsP2D::timeScale` | field |
| `physics::NkReglagesP2D::gravite` | `physics::NkSettingsP2D::gravity` | field |
| `physics::NkReglagesP2D::limites` | `physics::NkSettingsP2D::limits` | field |
| `physics::NkReglagesP2D::soudure` | `physics::NkSettingsP2D::weld` | field |
| `physics::NkReglagesP2D::sousPas` | `physics::NkSettingsP2D::subStep` | field |
| `physics::NkReglagesP2D::vent` | `physics::NkSettingsP2D::wind` | field |
| `physics::NkRoadWear::graine` | `physics::NkRoadWear::seed` | field |
| `physics::NkRoadWear::pluie` | `physics::NkRoadWear::rain` | field |
| `physics::NkRoadWear::usure` | `physics::NkRoadWear::wear` | field |
| `physics::NkSolMouP2D::normale` | `physics::NkSoftGroundP2D::normal` | field |
| `physics::NkSolMouP2D::particules` | `physics::NkSoftGroundP2D::particles` | field |
| `physics::NkSolMouP2D::touche` | `physics::NkSoftGroundP2D::touching` | field |
| `physics::NkSolMouP2D::vitesse` | `physics::NkSoftGroundP2D::velocity` | field |
| `physics::NkStatsP2D::contactsRigides` | `physics::NkStatsP2D::rigidContacts` | field |
| `physics::NkStatsP2D::energieCinetique` | `physics::NkStatsP2D::kineticEnergy` | field |
| `physics::NkStatsP2D::rupturesAttaches` | `physics::NkStatsP2D::attachmentRuptures` | field |
| `physics::NkStatsP2D::soudures` | `physics::NkStatsP2D::welds` | field |
| `physics::NK_P2D_AUCUN` | `physics::NK_P2D_NONE` | variable |
| `physics::NK_P2D_MAX_VOISINS` | `physics::NK_P2D_MAX_NEIGHBORS` | variable |
| `physics::NK_SOLMOU_FLUIDES` | `physics::NK_SOFT_GROUND_FLUIDS` | variable |
| `physics::NK_SOLMOU_VX_CORPS` | `physics::NK_SOFT_GROUND_VX_BODY` | variable |
| `physics::NK_SOLMOU_VX_LOCALE` | `physics::NK_SOFT_GROUND_VX_LOCAL` | variable |
| `physics::NK_SOLMOU_X_NUL` | `physics::NK_SOFT_GROUND_X_ZERO` | variable |
| `physics::NK_SOMMETS_2D_MAX` | `physics::NK_VERTICES_2D_MAX` | variable |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKPhysics/src/NKPhysics/NkParticules2D.h` | `Kernel/Runtime/NKPhysics/src/NKPhysics/NkParticles2D.h` |
| `Kernel/Runtime/NKPhysics/src/NKPhysics/NkParticules2DFabrique.h` | `Kernel/Runtime/NKPhysics/src/NKPhysics/NkParticles2DFactory.h` |
