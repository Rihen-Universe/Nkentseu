---
titre: Migrating NKGraph: former and new names
resume: The former names of NKGraph and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkgraph
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `textures::texcalcul` | `textures::texcompute` | namespace |
| `textures::NkTexAgentFil` | `textures::NkTexAgentThread` | class |
| `textures::NkTexAtelier` | `textures::NkTexWorkshop` | class |
| `textures::NkTexCalcul` | `textures::NkTexEvaluator` | class |
| `textures::NkTexFabrique` | `textures::NkTexRenderWorker` | class |
| `textures::NkTexIASession` | `textures::NkTexAISession` | class |
| `textures::NkTexOutillage` | `textures::NkTexTooling` | class |
| `graph::detail::GroupCorresp` | `graph::detail::GroupMatch` | struct |
| `graph::detail::GroupCroisement` | `graph::detail::GroupCrossing` | struct |
| `graph::detail::GroupPrise` | `graph::detail::GroupSocket` | struct |
| `graph::detail::GroupRang` | `graph::detail::GroupRank` | struct |
| `textures::NkTexAgent::Fait` | `textures::NkTexAgent::Done` | struct |
| `textures::NkTexAgent::Tour` | `textures::NkTexAgent::Turn` | struct |
| `textures::NkTexAppel` | `textures::NkTexCall` | struct |
| `textures::NkTexArret` | `textures::NkTexRampStop` | struct |
| `textures::NkTexCalcul::Case` | `textures::NkTexEvaluator::Cell` | struct |
| `textures::NkTexCalque` | `textures::NkTexLayer` | struct |
| `textures::NkTexCalqueCanal` | `textures::NkTexLayerChannel` | struct |
| `textures::NkTexCartes` | `textures::NkTexMaps` | struct |
| `textures::NkTexCouche` | `textures::NkTexOverlay` | struct |
| `textures::NkTexDocument::Etat` | `textures::NkTexDocument::State` | struct |
| `textures::NkTexDocument::Mots` | `textures::NkTexDocument::Words` | struct |
| `textures::NkTexDominante` | `textures::NkTexDominant` | struct |
| `textures::NkTexEffet` | `textures::NkTexEffect` | struct |
| `textures::NkTexEtape` | `textures::NkTexStep` | struct |
| `textures::NkTexHote` | `textures::NkTexHost` | struct |
| `textures::NkTexIAMessage` | `textures::NkTexAIMessage` | struct |
| `textures::NkTexMesures` | `textures::NkTexMeasures` | struct |
| `textures::NkTexModele` | `textures::NkTexPreset` | struct |
| `textures::NkTexNature` | `textures::NkTexKind` | struct |
| `textures::NkTexOutil` | `textures::NkTexTool` | struct |
| `textures::NkTexOutillage::Vue` | `textures::NkTexTooling::View` | struct |
| `textures::NkTexOutilsHote` | `textures::NkTexToolsHost` | struct |
| `textures::NkTexPileMain` | `textures::NkTexStackEditor` | struct |
| `textures::NkTexPrise` | `textures::NkTexSocket` | struct |
| `textures::NkTexPriseImage` | `textures::NkTexSocketImage` | struct |
| `textures::NkTexProposition` | `textures::NkTexProposal` | struct |
| `textures::NkTexReglage` | `textures::NkTexSetting` | struct |
| `textures::NkTexRendu` | `textures::NkTexRenderResult` | struct |
| `textures::NkTexVignette` | `textures::NkTexThumbnail` | struct |
| `textures::NkTexVoir` | `textures::NkTexView` | struct |
| `textures::texcalcul::SansMasque` | `textures::texcompute::WithoutMask` | struct |
| `textures::texcalcul::Vue` | `textures::texcompute::View` | struct |
| `textures::NkTexAgentEtat` | `textures::NkTexAgentState` | enum |
| `textures::NkTexCalqueGenre` | `textures::NkTexLayerCategory` | enum |
| `textures::NkTexFamille` | `textures::NkTexFamily` | enum |
| `textures::NkTexGenre` | `textures::NkTexCategory` | enum |
| `textures::NkTexIAEtat` | `textures::NkTexAIState` | enum |
| `textures::NkTexIAMode` | `textures::NkTexAIMode` | enum |
| `textures::NkTexIARole` | `textures::NkTexAIRole` | enum |
| `textures::NkTexOutillage::Genre` | `textures::NkTexTooling::Category` | enum |
| `textures::NkTexCalculNoeud` | `textures::NkTexNodeComputeFn` | type alias |
| `graph::NkGraphIssue::Cycle` | `graph::NkGraphIssue::NK_GraphIssue_Cycle` | enum value |
| `graph::NkGraphIssue::DefaultTypeMismatch` | `graph::NkGraphIssue::NK_GraphIssue_Default_Type_Mismatch` | enum value |
| `graph::NkGraphIssue::ExecOutputDuplicate` | `graph::NkGraphIssue::NK_GraphIssue_Exec_Output_Duplicate` | enum value |
| `graph::NkGraphIssue::LinkDirection` | `graph::NkGraphIssue::NK_GraphIssue_Link_Direction` | enum value |
| `graph::NkGraphIssue::LinkDuplicateTarget` | `graph::NkGraphIssue::NK_GraphIssue_Link_Duplicate_Target` | enum value |
| `graph::NkGraphIssue::LinkFamilyMismatch` | `graph::NkGraphIssue::NK_GraphIssue_Link_Family_Mismatch` | enum value |
| `graph::NkGraphIssue::LinkSocketOutOfRange` | `graph::NkGraphIssue::NK_GraphIssue_Link_Socket_Out_Of_Range` | enum value |
| `graph::NkGraphIssue::LinkTypeMismatch` | `graph::NkGraphIssue::NK_GraphIssue_Link_Type_Mismatch` | enum value |
| `graph::NkGraphIssue::LinkUnknownNode` | `graph::NkGraphIssue::NK_GraphIssue_Link_Unknown_Node` | enum value |
| `graph::NkGraphIssue::Ok` | `graph::NkGraphIssue::NK_GraphIssue_OK` | enum value |
| `graph::NkGraphIssue::PropUnknownType` | `graph::NkGraphIssue::NK_GraphIssue_Prop_Unknown_Type` | enum value |
| `graph::NkGraphIssue::SocketUnknownType` | `graph::NkGraphIssue::NK_GraphIssue_Socket_Unknown_Type` | enum value |
| `graph::NkGroupError::EmptySelection` | `graph::NkGroupError::NK_GroupError_Empty_Selection` | enum value |
| `graph::NkGroupError::NameTaken` | `graph::NkGroupError::NK_GroupError_Name_Taken` | enum value |
| `graph::NkGroupError::NotAnInstance` | `graph::NkGroupError::NK_GroupError_Not_An_Instance` | enum value |
| `graph::NkGroupError::Ok` | `graph::NkGroupError::NK_GroupError_OK` | enum value |
| `graph::NkGroupError::Recursive` | `graph::NkGroupError::NK_GroupError_Recursive` | enum value |
| `graph::NkGroupError::UnknownGraph` | `graph::NkGroupError::NK_GroupError_Unknown_Graph` | enum value |
| `graph::NkGroupError::UnknownNode` | `graph::NkGroupError::NK_GroupError_Unknown_Node` | enum value |
| `graph::NkGroupError::UnknownSubgraph` | `graph::NkGroupError::NK_GroupError_Unknown_Subgraph` | enum value |
| `graph::NkLinkError::DirectionMismatch` | `graph::NkLinkError::NK_LinkError_Direction_Mismatch` | enum value |
| `graph::NkLinkError::ExecOutputAlreadyBound` | `graph::NkLinkError::NK_LinkError_Exec_Output_Already_Bound` | enum value |
| `graph::NkLinkError::FamilyMismatch` | `graph::NkLinkError::NK_LinkError_Family_Mismatch` | enum value |
| `graph::NkLinkError::Ok` | `graph::NkLinkError::NK_LinkError_OK` | enum value |
| `graph::NkLinkError::SameNode` | `graph::NkLinkError::NK_LinkError_Same_Node` | enum value |
| `graph::NkLinkError::TypeMismatch` | `graph::NkLinkError::NK_LinkError_Type_Mismatch` | enum value |
| `graph::NkLinkError::UnknownNode` | `graph::NkLinkError::NK_LinkError_Unknown_Node` | enum value |
| `graph::NkLinkError::UnknownSocket` | `graph::NkLinkError::NK_LinkError_Unknown_Socket` | enum value |
| `graph::NkLinkError::WouldCycle` | `graph::NkLinkError::NK_LinkError_Would_Cycle` | enum value |
| `graph::NkPlanError::Cycle` | `graph::NkPlanError::NK_PlanError_Cycle` | enum value |
| `graph::NkPlanError::EmptyDocument` | `graph::NkPlanError::NK_PlanError_Empty_Document` | enum value |
| `graph::NkPlanError::InterfaceMismatch` | `graph::NkPlanError::NK_PlanError_Interface_Mismatch` | enum value |
| `graph::NkPlanError::Ok` | `graph::NkPlanError::NK_PlanError_OK` | enum value |
| `graph::NkPlanError::RecursiveSubgraph` | `graph::NkPlanError::NK_PlanError_Recursive_Subgraph` | enum value |
| `graph::NkPlanError::TooDeep` | `graph::NkPlanError::NK_PlanError_Too_Deep` | enum value |
| `graph::NkPlanError::UnknownSubgraph` | `graph::NkPlanError::NK_PlanError_Unknown_Subgraph` | enum value |
| `graph::NkSocketDir::Input` | `graph::NkSocketDir::NK_SocketDir_Input` | enum value |
| `graph::NkSocketDir::Output` | `graph::NkSocketDir::NK_SocketDir_Output` | enum value |
| `graph::NkSocketFamily::Data` | `graph::NkSocketFamily::NK_SocketFamily_Data` | enum value |
| `graph::NkSocketFamily::Exec` | `graph::NkSocketFamily::NK_SocketFamily_Exec` | enum value |
| `graph::NkTypeKind::Enum` | `graph::NkTypeKind::NK_TypeKind_Enum` | enum value |
| `graph::NkTypeKind::Leaf` | `graph::NkTypeKind::NK_TypeKind_Leaf` | enum value |
| `graph::NkTypeKind::Struct` | `graph::NkTypeKind::NK_TypeKind_Struct` | enum value |
| `graph::NkTypeKind::Union` | `graph::NkTypeKind::NK_TypeKind_Union` | enum value |
| `textures::NkTexAgentEtat::NK_MODELE` | `textures::NkTexAgentState::NK_TexAgentState_Model` | enum value |
| `textures::NkTexAgentEtat::NK_OUTILS` | `textures::NkTexAgentState::NK_TexAgentState_Tools` | enum value |
| `textures::NkTexAgentEtat::NK_REPOS` | `textures::NkTexAgentState::NK_TexAgentState_Rest` | enum value |
| `textures::NkTexAgentIssue::NK_ARRETE` | `textures::NkTexAgentIssue::NK_TexAgentIssue_Stop` | enum value |
| `textures::NkTexAgentIssue::NK_ECHEC` | `textures::NkTexAgentIssue::NK_TexAgentIssue_Failure` | enum value |
| `textures::NkTexAgentIssue::NK_FINI` | `textures::NkTexAgentIssue::NK_TexAgentIssue_Finished` | enum value |
| `textures::NkTexAgentIssue::NK_PLAFOND` | `textures::NkTexAgentIssue::NK_TexAgentIssue_Cap` | enum value |
| `textures::NkTexAgentIssue::NK_RIEN` | `textures::NkTexAgentIssue::NK_TexAgentIssue_Nothing` | enum value |
| `textures::NkTexAgentRole::NK_ASSISTANT` | `textures::NkTexAgentRole::NK_TexAgentRole_Assistant` | enum value |
| `textures::NkTexAgentRole::NK_OUTIL` | `textures::NkTexAgentRole::NK_TexAgentRole_Tool` | enum value |
| `textures::NkTexAgentRole::NK_SYSTEME` | `textures::NkTexAgentRole::NK_TexAgentRole_System` | enum value |
| `textures::NkTexAgentRole::NK_UTILISATEUR` | `textures::NkTexAgentRole::NK_TexAgentRole_User` | enum value |
| `textures::NkTexCalqueGenre::NK_COULEUR` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Color` | enum value |
| `textures::NkTexCalqueGenre::NK_IMAGE` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Image` | enum value |
| `textures::NkTexCalqueGenre::NK_MATIERE` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Material` | enum value |
| `textures::NkTexCalqueGenre::NK_MOTIF` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Pattern` | enum value |
| `textures::NkTexCalqueGenre::NK_PEINTURE` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Paint` | enum value |
| `textures::NkTexCalqueGenre::NK_REGLAGE` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Setting` | enum value |
| `textures::NkTexFamille::NK_COULEUR` | `textures::NkTexFamily::NK_TexFamily_Color` | enum value |
| `textures::NkTexFamille::NK_FORME` | `textures::NkTexFamily::NK_TexFamily_Shape` | enum value |
| `textures::NkTexFamille::NK_HASARD` | `textures::NkTexFamily::NK_TexFamily_Random` | enum value |
| `textures::NkTexFamille::NK_NOMBRE` | `textures::NkTexFamily::NK_TexFamily_Number` | enum value |
| `textures::NkTexGenre::NK_CHOIX` | `textures::NkTexCategory::NK_TexCategory_Choice` | enum value |
| `textures::NkTexGenre::NK_COULEUR` | `textures::NkTexCategory::NK_TexCategory_Color` | enum value |
| `textures::NkTexGenre::NK_ENTIER` | `textures::NkTexCategory::NK_TexCategory_Integer` | enum value |
| `textures::NkTexGenre::NK_RAMPE` | `textures::NkTexCategory::NK_TexCategory_Ramp` | enum value |
| `textures::NkTexGenre::NK_REEL` | `textures::NkTexCategory::NK_TexCategory_Real` | enum value |
| `textures::NkTexGenre::NK_TEXTE` | `textures::NkTexCategory::NK_TexCategory_Text` | enum value |
| `textures::NkTexIAEtat::NK_ECHEC` | `textures::NkTexAIState::NK_TexAIState_Failure` | enum value |
| `textures::NkTexIAEtat::NK_ENCORE` | `textures::NkTexAIState::NK_TexAIState_Still` | enum value |
| `textures::NkTexIAEtat::NK_FINI` | `textures::NkTexAIState::NK_TexAIState_Finished` | enum value |
| `textures::NkTexIAMode::NK_AUTO` | `textures::NkTexAIMode::NK_TexAIMode_Auto` | enum value |
| `textures::NkTexIAMode::NK_CREER` | `textures::NkTexAIMode::NK_TexAIMode_Create` | enum value |
| `textures::NkTexIAMode::NK_MODIFIER` | `textures::NkTexAIMode::NK_TexAIMode_Modify` | enum value |
| `textures::NkTexIARole::NK_ASSISTANT` | `textures::NkTexAIRole::NK_TexAIRole_Assistant` | enum value |
| `textures::NkTexIARole::NK_SYSTEME` | `textures::NkTexAIRole::NK_TexAIRole_System` | enum value |
| `textures::NkTexIARole::NK_UTILISATEUR` | `textures::NkTexAIRole::NK_TexAIRole_User` | enum value |
| `textures::NkTexOutillage::Genre::NK_COMPARER` | `textures::NkTexTooling::Category::NK_Category_Compare` | enum value |
| `textures::NkTexOutillage::Genre::NK_REGARDER` | `textures::NkTexTooling::Category::NK_Category_Look` | enum value |
| `textures::NkTexOutillage::Genre::NK_VARIANTES` | `textures::NkTexTooling::Category::NK_Category_Variants` | enum value |
| `graph::detail::DecrisDivergence` | `graph::detail::DescribeDivergence` | function |
| `graph::detail::EmpreinteAvale` | `graph::detail::FingerprintSwallowed` | function |
| `graph::detail::EmpreinteDeStructure` | `graph::detail::FingerprintOfStructure` | function |
| `graph::detail::GroupAtteint` | `graph::detail::GroupReached` | function |
| `graph::detail::GroupCopieNoeud` | `graph::detail::GroupCopyNode` | function |
| `graph::detail::GroupCopieRegistre` | `graph::detail::GroupCopyRegistry` | function |
| `graph::detail::GroupDansSelection` | `graph::detail::GroupInSelection` | function |
| `graph::detail::GroupNomPrise` | `graph::detail::GroupSocketName` | function |
| `graph::detail::GroupNomUnique` | `graph::detail::GroupUniqueName` | function |
| `graph::detail::GroupRangAvant` | `graph::detail::GroupRankBefore` | function |
| `graph::detail::GroupRangDe` | `graph::detail::GroupRankOf` | function |
| `graph::detail::GroupSuit` | `graph::detail::GroupFollows` | function |
| `graph::detail::GroupTraduitType` | `graph::detail::GroupTranslateType` | function |
| `graph::detail::GroupTraduitValeur` | `graph::detail::GroupTranslateValue` | function |
| `graph::detail::GroupTriPrises` | `graph::detail::GroupSortSockets` | function |
| `graph::detail::GroupTrouvePrise` | `graph::detail::GroupFindSocket` | function |
| `graph::detail::NombreDansTexte` | `graph::detail::NumberInText` | function |
| `graph::NkDegrouper` | `graph::NkUngroup` | function |
| `graph::NkGrouper` | `graph::NkGroup` | function |
| `graph::NkPoseInstance` | `graph::NkPlaceInstance` | function |
| `textures::HauteurDe` | `textures::HeightOf` | function |
| `textures::NkTexAffiche` | `textures::NkTexDisplay` | function |
| `textures::NkTexAgentConsigne` | `textures::NkTexAgentInstruction` | function |
| `textures::NkTexAppelsDuTexte` | `textures::NkTexCallsOfText` | function |
| `textures::NkTexBorner` | `textures::NkTexClamp` | function |
| `textures::NkTexBoule` | `textures::NkTexSphere` | function |
| `textures::NkTexCalqueGenreNom` | `textures::NkTexLayerCategoryName` | function |
| `textures::NkTexCanal` | `textures::NkTexChannel` | function |
| `textures::NkTexCanalDe` | `textures::NkTexChannelOf` | function |
| `textures::NkTexCatalogueTexte` | `textures::NkTexCatalogText` | function |
| `textures::NkTexCommentCestFait` | `textures::NkTexHowItIsMade` | function |
| `textures::NkTexCoucheMesures` | `textures::NkTexOverlayMeasures` | function |
| `textures::NkTexCoucheMotif` | `textures::NkTexOverlayPattern` | function |
| `textures::NkTexCoucheMotifs` | `textures::NkTexOverlayPatterns` | function |
| `textures::NkTexCoucheTexte` | `textures::NkTexOverlayText` | function |
| `textures::NkTexDepuisSRGB` | `textures::NkTexFromSRGB` | function |
| `textures::NkTexDireChangement` | `textures::NkTexTellChange` | function |
| `textures::NkTexDireMesures` | `textures::NkTexTellMeasures` | function |
| `textures::NkTexEcart` | `textures::NkTexDiff` | function |
| `textures::NkTexEcrireCouleur` | `textures::NkTexWriteColor` | function |
| `textures::NkTexEcrireNombre` | `textures::NkTexWriteNumber` | function |
| `textures::NkTexEcrirePNG` | `textures::NkTexWritePNG` | function |
| `textures::NkTexEcrirePrises` | `textures::NkTexWriteSockets` | function |
| `textures::NkTexEstNombre` | `textures::NkTexIsNumber` | function |
| `textures::NkTexFamilleDe` | `textures::NkTexFamilyOf` | function |
| `textures::NkTexFamilleNom` | `textures::NkTexFamilyName` | function |
| `textures::NkTexFiche` | `textures::NkTexKindSheet` | function |
| `textures::NkTexHauteurBloc` | `textures::NkTexBlockHeight` | function |
| `textures::NkTexHauteurNoeud` | `textures::NkTexNodeHeight` | function |
| `textures::NkTexIACompose` | `textures::NkTexAICompose` | function |
| `textures::NkTexIAConseils` | `textures::NkTexAISuggestions` | function |
| `textures::NkTexIAConsigne` | `textures::NkTexAIInstruction` | function |
| `textures::NkTexIADecrire` | `textures::NkTexAIDescribe` | function |
| `textures::NkTexIAImpossible` | `textures::NkTexAIImpossible` | function |
| `textures::NkTexIAInconnus` | `textures::NkTexAIUnknownWords` | function |
| `textures::NkTexIALire` | `textures::NkTexAIParseAnswer` | function |
| `textures::NkTexIALirePhrase` | `textures::NkTexAIReadSentence` | function |
| `textures::NkTexIAMotConnu` | `textures::NkTexAIKnownWord` | function |
| `textures::NkTexIAMotVide` | `textures::NkTexAIEmptyWord` | function |
| `textures::NkTexIARaconter` | `textures::NkTexAINarrate` | function |
| `textures::NkTexImageNoeud` | `textures::NkTexImageNode` | function |
| `textures::NkTexJouerEcart` | `textures::NkTexApplyDiff` | function |
| `textures::NkTexLireCouleur` | `textures::NkTexReadColor` | function |
| `textures::NkTexLireExposes` | `textures::NkTexReadExposed` | function |
| `textures::NkTexLireNombre` | `textures::NkTexReadNumber` | function |
| `textures::NkTexLirePile` | `textures::NkTexReadStack` | function |
| `textures::NkTexLirePrises` | `textures::NkTexReadSockets` | function |
| `textures::NkTexLireRampe` | `textures::NkTexReadRamp` | function |
| `textures::NkTexMasqueTexte` | `textures::NkTexMaskText` | function |
| `textures::NkTexMesurer` | `textures::NkTexMeasure` | function |
| `textures::NkTexModeleAt` | `textures::NkTexPresetAt` | function |
| `textures::NkTexModeleCount` | `textures::NkTexPresetCount` | function |
| `textures::NkTexModeleProche` | `textures::NkTexNearestPreset` | function |
| `textures::NkTexMutationAtelier` | `textures::NkTexMutationWorkshop` | function |
| `textures::NkTexMutationChantier` | `textures::NkTexMutationJob` | function |
| `textures::NkTexMutationEcart` | `textures::NkTexMutationDiff` | function |
| `textures::NkTexMutationIA` | `textures::NkTexMutationAI` | function |
| `textures::NkTexMutationIASansRetour` | `textures::NkTexMutationAINoFeedback` | function |
| `textures::NkTexMutationNonPeriodique` | `textures::NkTexMutationNonPeriodic` | function |
| `textures::NkTexMutationPile` | `textures::NkTexMutationStack` | function |
| `textures::NkTexMutationPrises` | `textures::NkTexMutationSockets` | function |
| `textures::NkTexMutationRefusAvale` | `textures::NkTexMutationSwallowedRefusal` | function |
| `textures::NkTexMutationSansPlafond` | `textures::NkTexMutationNoCap` | function |
| `textures::NkTexNatureAt` | `textures::NkTexKindAt` | function |
| `textures::NkTexNatureCount` | `textures::NkTexKindCount` | function |
| `textures::NkTexNatureExemple` | `textures::NkTexKindExample` | function |
| `textures::NkTexNoeudsBase` | `textures::NkTexBaseNodes` | function |
| `textures::NkTexNoeudsBruits` | `textures::NkTexNoiseNodes` | function |
| `textures::NkTexNoeudsCouleur` | `textures::NkTexColorNodes` | function |
| `textures::NkTexNoeudsDeformer` | `textures::NkTexDeformNodes` | function |
| `textures::NkTexNoeudsFormes` | `textures::NkTexShapeNodes` | function |
| `textures::NkTexNoeudsMelange` | `textures::NkTexBlendNodes` | function |
| `textures::NkTexNoeudsRelief` | `textures::NkTexReliefNodes` | function |
| `textures::NkTexNomCouleur` | `textures::NkTexColorName` | function |
| `textures::NkTexNormalise` | `textures::NkTexNormalize` | function |
| `textures::NkTexOutilAt` | `textures::NkTexToolAt` | function |
| `textures::NkTexOutilCount` | `textures::NkTexToolCount` | function |
| `textures::NkTexPas` | `textures::NkTexStepSize` | function |
| `textures::NkTexPetitModele` | `textures::NkTexSmallModel` | function |
| `textures::NkTexPileFiltres` | `textures::NkTexStackFilters` | function |
| `textures::NkTexPileMain::Copier` | `textures::NkTexStackEditor::CopyNodes` | function |
| `textures::NkTexPileMain::Fils` | `textures::NkTexStackEditor::Child` | function |
| `textures::NkTexPileMain::Melanges` | `textures::NkTexStackEditor::Blends` | function |
| `textures::NkTexPileTexte` | `textures::NkTexStackText` | function |
| `textures::NkTexPlageImage` | `textures::NkTexImageRange` | function |
| `textures::NkTexPlanche` | `textures::NkTexSheet` | function |
| `textures::NkTexPlat` | `textures::NkTexFlat` | function |
| `textures::NkTexPoserImageNoeud` | `textures::NkTexPlaceImageNode` | function |
| `textures::NkTexPrincipaux` | `textures::NkTexMainOnes` | function |
| `textures::NkTexPrisesSourdes` | `textures::NkTexDeafSockets` | function |
| `textures::NkTexRaccord` | `textures::NkTexSeam` | function |
| `textures::NkTexRefaireTexte` | `textures::NkTexRemakeText` | function |
| `textures::NkTexReglagesVus` | `textures::NkTexSeenSettings` | function |
| `textures::NkTexReparerJson` | `textures::NkTexRepairJson` | function |
| `textures::NkTexRepete` | `textures::NkTexRepeat` | function |
| `textures::NkTexTeinter` | `textures::NkTexTint` | function |
| `textures::NkTexTrouveCalque` | `textures::NkTexFindLayer` | function |
| `textures::NkTexTrouveModele` | `textures::NkTexFindPreset` | function |
| `textures::NkTexTrouveNature` | `textures::NkTexFindKind` | function |
| `textures::NkTexTrouveOutil` | `textures::NkTexFindTool` | function |
| `textures::NkTexUnite` | `textures::NkTexUnit` | function |
| `textures::NkTexVerbe` | `textures::NkTexVerb` | function |
| `textures::NkTexVersSRGB` | `textures::NkTexToSRGB` | function |
| `textures::texcalcul::Absolu` | `textures::texcompute::Absolute` | function |
| `textures::texcalcul::Alea` | `textures::texcompute::Random` | function |
| `textures::texcalcul::Borne` | `textures::texcompute::Clamp` | function |
| `textures::texcalcul::Est` | `textures::texcompute::Equals` | function |
| `textures::texcalcul::FlouGris` | `textures::texcompute::BlurGray` | function |
| `textures::texcalcul::Hache` | `textures::texcompute::Hash` | function |
| `textures::texcalcul::Lignes` | `textures::texcompute::ParallelRows` | function |
| `textures::texcalcul::Lisse` | `textures::texcompute::Smooth` | function |
| `textures::texcalcul::Marche` | `textures::texcompute::SmoothStep` | function |
| `textures::texcalcul::Melange` | `textures::texcompute::Blend` | function |
| `textures::texcalcul::ModVrai` | `textures::texcompute::PositiveMod` | function |
| `textures::texcalcul::ParPixel` | `textures::texcompute::ForEachPixel` | function |
| `textures::texcalcul::ParPixelComme` | `textures::texcompute::ForEachPixelLike` | function |
| `textures::texcalcul::ParPixelGris` | `textures::texcompute::ForEachPixelGray` | function |
| `textures::texcalcul::Pentes` | `textures::texcompute::GradientNoise` | function |
| `textures::texcalcul::Plancher` | `textures::texcompute::Floor` | function |
| `textures::texcalcul::PoidsCourants` | `textures::texcompute::CurrentWeights` | function |
| `textures::texcalcul::PoserPoids` | `textures::texcompute::SetWeights` | function |
| `textures::texcalcul::Valeur` | `textures::texcompute::ValueNoise` | function |
| `graph::NkNodeGraph::NomQualifieValide` | `graph::NkNodeGraph::IsValidQualifiedName` | method |
| `graph::NkNodeGraph::SepareNomQualifie` | `graph::NkNodeGraph::SplitQualifiedName` | method |
| `graph::NkNodeGraph::TrouveLien` | `graph::NkNodeGraph::FindLink` | method |
| `textures::NkTexAgent::Arreter` | `textures::NkTexAgent::Stop` | method |
| `textures::NkTexAgent::Attendre` | `textures::NkTexAgent::Wait` | method |
| `textures::NkTexAgent::Avancer` | `textures::NkTexAgent::Advance` | method |
| `textures::NkTexAgent::Changements` | `textures::NkTexAgent::Changes` | method |
| `textures::NkTexAgent::DecrireEtat` | `textures::NkTexAgent::DescribeState` | method |
| `textures::NkTexAgent::Demander` | `textures::NkTexAgent::Ask` | method |
| `textures::NkTexAgent::Demandes` | `textures::NkTexAgent::Requests` | method |
| `textures::NkTexAgent::Dire` | `textures::NkTexAgent::Say` | method |
| `textures::NkTexAgent::Echouer` | `textures::NkTexAgent::Fail` | method |
| `textures::NkTexAgent::Etapes` | `textures::NkTexAgent::Steps` | method |
| `textures::NkTexAgent::Etat` | `textures::NkTexAgent::State` | method |
| `textures::NkTexAgent::Executer` | `textures::NkTexAgent::Execute` | method |
| `textures::NkTexAgent::Finir` | `textures::NkTexAgent::Finish` | method |
| `textures::NkTexAgent::Oublier` | `textures::NkTexAgent::Forget` | method |
| `textures::NkTexAgent::Phrase` | `textures::NkTexAgent::Sentence` | method |
| `textures::NkTexAgent::Ranger` | `textures::NkTexAgent::Arrange` | method |
| `textures::NkTexAgent::Recevoir` | `textures::NkTexAgent::Receive` | method |
| `textures::NkTexAgent::Refus` | `textures::NkTexAgent::Refusal` | method |
| `textures::NkTexAgent::Reponse` | `textures::NkTexAgent::Answer` | method |
| `textures::NkTexAgent::Reprendre` | `textures::NkTexAgent::Resume` | method |
| `textures::NkTexAgent::Terminer` | `textures::NkTexAgent::Terminate` | method |
| `textures::NkTexAgent::Tours` | `textures::NkTexAgent::Turns` | method |
| `textures::NkTexAgentFil::Arreter` | `textures::NkTexAgentThread::Stop` | method |
| `textures::NkTexAgentFil::Avancer` | `textures::NkTexAgentThread::Advance` | method |
| `textures::NkTexAgentFil::Demander` | `textures::NkTexAgentThread::Ask` | method |
| `textures::NkTexAgentFil::Lancer` | `textures::NkTexAgentThread::Run` | method |
| `textures::NkTexAgentFil::Natifs` | `textures::NkTexAgentThread::Native` | method |
| `textures::NkTexAgentFil::Occupe` | `textures::NkTexAgentThread::Busy` | method |
| `textures::NkTexAgentFil::Requete` | `textures::NkTexAgentThread::Query` | method |
| `textures::NkTexAgentFil::TexteEnCours` | `textures::NkTexAgentThread::TextInProgress` | method |
| `textures::NkTexArguments::Lire` | `textures::NkTexArguments::Read` | method |
| `textures::NkTexArguments::Texte` | `textures::NkTexArguments::Text` | method |
| `textures::NkTexArguments::Trouve` | `textures::NkTexArguments::Find` | method |
| `textures::NkTexArguments::Valeur` | `textures::NkTexArguments::Value` | method |
| `textures::NkTexAtelier::AEnregistrer` | `textures::NkTexWorkshop::NeedsSave` | method |
| `textures::NkTexAtelier::Annuler` | `textures::NkTexWorkshop::Undo` | method |
| `textures::NkTexAtelier::Choisir` | `textures::NkTexWorkshop::ChoosePreset` | method |
| `textures::NkTexAtelier::Couleurs` | `textures::NkTexWorkshop::Colors` | method |
| `textures::NkTexAtelier::Demander` | `textures::NkTexWorkshop::Ask` | method |
| `textures::NkTexAtelier::Dire` | `textures::NkTexWorkshop::Say` | method |
| `textures::NkTexAtelier::EnAttente` | `textures::NkTexWorkshop::IsWaiting` | method |
| `textures::NkTexAtelier::EnGeste` | `textures::NkTexWorkshop::IsInGesture` | method |
| `textures::NkTexAtelier::Enregistrer` | `textures::NkTexWorkshop::Save` | method |
| `textures::NkTexAtelier::Exporter` | `textures::NkTexWorkshop::ExportToFolder` | method |
| `textures::NkTexAtelier::Fermer` | `textures::NkTexWorkshop::Close` | method |
| `textures::NkTexAtelier::Jouer` | `textures::NkTexWorkshop::Apply` | method |
| `textures::NkTexAtelier::JouerToile` | `textures::NkTexWorkshop::ApplyCanvas` | method |
| `textures::NkTexAtelier::Lacher` | `textures::NkTexWorkshop::Release` | method |
| `textures::NkTexAtelier::Ouvrir` | `textures::NkTexWorkshop::Open` | method |
| `textures::NkTexAtelier::PoserCouleur` | `textures::NkTexWorkshop::SetColor` | method |
| `textures::NkTexAtelier::Prendre` | `textures::NkTexWorkshop::TakeProposal` | method |
| `textures::NkTexAtelier::Regler` | `textures::NkTexWorkshop::Adjust` | method |
| `textures::NkTexAtelier::Renoncer` | `textures::NkTexWorkshop::Abandon` | method |
| `textures::NkTexAtelier::Repondre` | `textures::NkTexWorkshop::ReceiveAnswer` | method |
| `textures::NkTexAtelier::Retablir` | `textures::NkTexWorkshop::Redo` | method |
| `textures::NkTexAtelier::Saisir` | `textures::NkTexWorkshop::Grab` | method |
| `textures::NkTexAtelier::SansModele` | `textures::NkTexWorkshop::SolveWithoutModel` | method |
| `textures::NkTexAtelier::Suivre` | `textures::NkTexWorkshop::SyncCanvas` | method |
| `textures::NkTexAtelier::Vierge` | `textures::NkTexWorkshop::NewBlank` | method |
| `textures::NkTexCalcul::Calculer` | `textures::NkTexEvaluator::Compute` | method |
| `textures::NkTexCalcul::DerniersCalcules` | `textures::NkTexEvaluator::LastComputed` | method |
| `textures::NkTexCalcul::DerniersRepris` | `textures::NkTexEvaluator::LastReused` | method |
| `textures::NkTexCalcul::ImageDe` | `textures::NkTexEvaluator::ImageOf` | method |
| `textures::NkTexCalcul::Oublier` | `textures::NkTexEvaluator::Forget` | method |
| `textures::NkTexDocument::AjouterNoeud` | `textures::NkTexDocument::AddNode` | method |
| `textures::NkTexDocument::Annuler` | `textures::NkTexDocument::Undo` | method |
| `textures::NkTexDocument::Calculer` | `textures::NkTexDocument::Compute` | method |
| `textures::NkTexDocument::ChantierAgit` | `textures::NkTexDocument::SetJobActing` | method |
| `textures::NkTexDocument::Couche` | `textures::NkTexDocument::Overlay` | method |
| `textures::NkTexDocument::Desserrer` | `textures::NkTexDocument::SpreadOut` | method |
| `textures::NkTexDocument::Ecrire` | `textures::NkTexDocument::Write` | method |
| `textures::NkTexDocument::Empiler` | `textures::NkTexDocument::Push` | method |
| `textures::NkTexDocument::EnChantier` | `textures::NkTexDocument::InJob` | method |
| `textures::NkTexDocument::Executer` | `textures::NkTexDocument::Execute` | method |
| `textures::NkTexDocument::ExecuterTexte` | `textures::NkTexDocument::ExecuteText` | method |
| `textures::NkTexDocument::Exiger` | `textures::NkTexDocument::Require` | method |
| `textures::NkTexDocument::Exporter` | `textures::NkTexDocument::ExportToFolder` | method |
| `textures::NkTexDocument::FermerChantier` | `textures::NkTexDocument::CloseJob` | method |
| `textures::NkTexDocument::FermerLot` | `textures::NkTexDocument::CloseBatch` | method |
| `textures::NkTexDocument::Graphe` | `textures::NkTexDocument::Graph` | method |
| `textures::NkTexDocument::Lire` | `textures::NkTexDocument::Read` | method |
| `textures::NkTexDocument::Mesurer` | `textures::NkTexDocument::Measure` | method |
| `textures::NkTexDocument::Mots::Lire` | `textures::NkTexDocument::Words::Read` | method |
| `textures::NkTexDocument::Mots::Nu` | `textures::NkTexDocument::Words::Bare` | method |
| `textures::NkTexDocument::NbAnnuler` | `textures::NkTexDocument::UndoCount` | method |
| `textures::NkTexDocument::NbRetablir` | `textures::NkTexDocument::RedoCount` | method |
| `textures::NkTexDocument::NoeudCouleur` | `textures::NkTexDocument::ColorNode` | method |
| `textures::NkTexDocument::Nouveau` | `textures::NkTexDocument::New` | method |
| `textures::NkTexDocument::Numeroter` | `textures::NkTexDocument::Number` | method |
| `textures::NkTexDocument::OuvrirChantier` | `textures::NkTexDocument::OpenJob` | method |
| `textures::NkTexDocument::OuvrirLot` | `textures::NkTexDocument::OpenBatch` | method |
| `textures::NkTexDocument::OuvrirPrise` | `textures::NkTexDocument::OpenSocket` | method |
| `textures::NkTexDocument::PoserPrises` | `textures::NkTexDocument::SetSockets` | method |
| `textures::NkTexDocument::PoserReglage` | `textures::NkTexDocument::SetSetting` | method |
| `textures::NkTexDocument::Ranger` | `textures::NkTexDocument::Arrange` | method |
| `textures::NkTexDocument::RangerNeufs` | `textures::NkTexDocument::ArrangeNew` | method |
| `textures::NkTexDocument::Recoudre` | `textures::NkTexDocument::Restitch` | method |
| `textures::NkTexDocument::Relier` | `textures::NkTexDocument::Link` | method |
| `textures::NkTexDocument::Reprendre` | `textures::NkTexDocument::TakeState` | method |
| `textures::NkTexDocument::Retablir` | `textures::NkTexDocument::Redo` | method |
| `textures::NkTexDocument::Taille` | `textures::NkTexDocument::Size` | method |
| `textures::NkTexDocument::Titre` | `textures::NkTexDocument::Title` | method |
| `textures::NkTexDocument::Trouve` | `textures::NkTexDocument::FindNode` | method |
| `textures::NkTexDocument::Tuile` | `textures::NkTexDocument::Tile` | method |
| `textures::NkTexDocument::Variante` | `textures::NkTexDocument::Variant` | method |
| `textures::NkTexDocument::Verbe` | `textures::NkTexDocument::Verb` | method |
| `textures::NkTexFabrique::Arreter` | `textures::NkTexRenderWorker::Stop` | method |
| `textures::NkTexFabrique::Bibliotheque` | `textures::NkTexRenderWorker::LibraryThumbnails` | method |
| `textures::NkTexFabrique::Catalogue` | `textures::NkTexRenderWorker::CatalogThumbnails` | method |
| `textures::NkTexFabrique::Demander` | `textures::NkTexRenderWorker::Request` | method |
| `textures::NkTexFabrique::Demarrer` | `textures::NkTexRenderWorker::Start` | method |
| `textures::NkTexFabrique::Occupee` | `textures::NkTexRenderWorker::Busy` | method |
| `textures::NkTexFabrique::Recevoir` | `textures::NkTexRenderWorker::Receive` | method |
| `textures::NkTexFabrique::RecevoirModele` | `textures::NkTexRenderWorker::ReceivePreset` | method |
| `textures::NkTexFabrique::RecevoirNature` | `textures::NkTexRenderWorker::ReceiveKind` | method |
| `textures::NkTexFabrique::Tourner` | `textures::NkTexRenderWorker::RunLoop` | method |
| `textures::NkTexFabrique::Vignettes` | `textures::NkTexRenderWorker::SetThumbnailSize` | method |
| `textures::NkTexIASession::Commandes` | `textures::NkTexAISession::Commands` | method |
| `textures::NkTexIASession::Commencer` | `textures::NkTexAISession::Begin` | method |
| `textures::NkTexIASession::Completer` | `textures::NkTexAISession::Complete` | method |
| `textures::NkTexIASession::Conclure` | `textures::NkTexAISession::Conclude` | method |
| `textures::NkTexIASession::Defauts` | `textures::NkTexAISession::Issues` | method |
| `textures::NkTexIASession::Dire` | `textures::NkTexAISession::Say` | method |
| `textures::NkTexIASession::Interroge` | `textures::NkTexAISession::AsksQuestion` | method |
| `textures::NkTexIASession::Paroles` | `textures::NkTexAISession::Speech` | method |
| `textures::NkTexIASession::Poser` | `textures::NkTexAISession::Apply` | method |
| `textures::NkTexIASession::Propositions` | `textures::NkTexAISession::Proposals` | method |
| `textures::NkTexIASession::Recevoir` | `textures::NkTexAISession::Receive` | method |
| `textures::NkTexIASession::Rejouer` | `textures::NkTexAISession::Replay` | method |
| `textures::NkTexIASession::Reponses` | `textures::NkTexAISession::AnswerCount` | method |
| `textures::NkTexIASession::Verifier` | `textures::NkTexAISession::Check` | method |
| `textures::NkTexImage::Canal` | `textures::NkTexImage::Channel` | method |
| `textures::NkTexImage::Creer` | `textures::NkTexImage::Create` | method |
| `textures::NkTexImage::Gris` | `textures::NkTexImage::Gray` | method |
| `textures::NkTexImage::Valide` | `textures::NkTexImage::Valid` | method |
| `textures::NkTexNature::TrouveEntree` | `textures::NkTexKind::FindInput` | method |
| `textures::NkTexNature::TrouveReglage` | `textures::NkTexKind::FindSetting` | method |
| `textures::NkTexNature::TrouveSortie` | `textures::NkTexKind::FindOutput` | method |
| `textures::NkTexOutillage::Ajouter` | `textures::NkTexTooling::Add` | method |
| `textures::NkTexOutillage::Appeler` | `textures::NkTexTooling::Call` | method |
| `textures::NkTexOutillage::Calculer` | `textures::NkTexTooling::Compute` | method |
| `textures::NkTexOutillage::Commencer` | `textures::NkTexTooling::Begin` | method |
| `textures::NkTexOutillage::Comparer` | `textures::NkTexTooling::Compare` | method |
| `textures::NkTexOutillage::Conclure` | `textures::NkTexTooling::Conclude` | method |
| `textures::NkTexOutillage::Geste` | `textures::NkTexTooling::Gesture` | method |
| `textures::NkTexOutillage::Interdit` | `textures::NkTexTooling::Forbidden` | method |
| `textures::NkTexOutillage::Jouer` | `textures::NkTexTooling::Apply` | method |
| `textures::NkTexOutillage::Problemes` | `textures::NkTexTooling::Problems` | method |
| `textures::NkTexOutillage::Refuser` | `textures::NkTexTooling::Reject` | method |
| `textures::NkTexOutillage::Regarder` | `textures::NkTexTooling::Look` | method |
| `textures::NkTexOutillage::Tout` | `textures::NkTexTooling::All` | method |
| `textures::NkTexOutillage::Variantes` | `textures::NkTexTooling::Variants` | method |
| `textures::NkTexOutillage::VoirGraphe` | `textures::NkTexTooling::ViewGraph` | method |
| `textures::NkTexPileMain::Adopter` | `textures::NkTexStackEditor::Adopt` | method |
| `textures::NkTexPileMain::Ajouter` | `textures::NkTexStackEditor::Add` | method |
| `textures::NkTexPileMain::Bout` | `textures::NkTexStackEditor::Tip` | method |
| `textures::NkTexPileMain::Canal` | `textures::NkTexStackEditor::Channel` | method |
| `textures::NkTexPileMain::Cartes` | `textures::NkTexStackEditor::Maps` | method |
| `textures::NkTexPileMain::Classer` | `textures::NkTexStackEditor::Classify` | method |
| `textures::NkTexPileMain::Copie` | `textures::NkTexStackEditor::Copy` | method |
| `textures::NkTexPileMain::Couper` | `textures::NkTexStackEditor::Cut` | method |
| `textures::NkTexPileMain::Deplacer` | `textures::NkTexStackEditor::Move` | method |
| `textures::NkTexPileMain::Dessous` | `textures::NkTexStackEditor::Below` | method |
| `textures::NkTexPileMain::Dupliquer` | `textures::NkTexStackEditor::Duplicate` | method |
| `textures::NkTexPileMain::Ecrire` | `textures::NkTexStackEditor::Write` | method |
| `textures::NkTexPileMain::Grouper` | `textures::NkTexStackEditor::Group` | method |
| `textures::NkTexPileMain::GrouperNes` | `textures::NkTexStackEditor::GroupNes` | method |
| `textures::NkTexPileMain::Jouer` | `textures::NkTexStackEditor::Apply` | method |
| `textures::NkTexPileMain::Libre` | `textures::NkTexStackEditor::Free` | method |
| `textures::NkTexPileMain::Masquer` | `textures::NkTexStackEditor::Hide` | method |
| `textures::NkTexPileMain::Menage` | `textures::NkTexStackEditor::Cleanup` | method |
| `textures::NkTexPileMain::Neuf` | `textures::NkTexStackEditor::New` | method |
| `textures::NkTexPileMain::Nombre` | `textures::NkTexStackEditor::Number` | method |
| `textures::NkTexPileMain::Non` | `textures::NkTexStackEditor::Not` | method |
| `textures::NkTexPileMain::Oui` | `textures::NkTexStackEditor::Yes` | method |
| `textures::NkTexPileMain::PoserMatiere` | `textures::NkTexStackEditor::PlaceMaterial` | method |
| `textures::NkTexPileMain::Pris` | `textures::NkTexStackEditor::Taken` | method |
| `textures::NkTexPileMain::Racine` | `textures::NkTexStackEditor::Root` | method |
| `textures::NkTexPileMain::Ranger` | `textures::NkTexStackEditor::Reorder` | method |
| `textures::NkTexPileMain::Regler` | `textures::NkTexStackEditor::Adjust` | method |
| `textures::NkTexPileMain::ReglerDossier` | `textures::NkTexStackEditor::AdjustFolder` | method |
| `textures::NkTexPileMain::Relire` | `textures::NkTexStackEditor::Reload` | method |
| `textures::NkTexPileMain::Renommer` | `textures::NkTexStackEditor::Rename` | method |
| `textures::NkTexPileMain::Retirer` | `textures::NkTexStackEditor::Remove` | method |
| `textures::NkTexPileMain::TitreLibre` | `textures::NkTexStackEditor::TitleFree` | method |
| `textures::NkTexPileMain::Viser` | `textures::NkTexStackEditor::Aim` | method |
| `textures::NkTexPixels::De` | `textures::NkTexPixels::From` | method |
| `textures::texcalcul::Vue::Au` | `textures::texcompute::View::At` | method |
| `textures::texcalcul::Vue::AuPlus` | `textures::texcompute::View::MaxAt` | method |
| `textures::texcalcul::Vue::Canal` | `textures::texcompute::View::Channel` | method |
| `textures::texcalcul::Vue::Canaux` | `textures::texcompute::View::Channels` | method |
| `textures::texcalcul::Vue::Entier` | `textures::texcompute::View::Integer` | method |
| `textures::texcalcul::Vue::Graine` | `textures::texcompute::View::Seed` | method |
| `textures::texcalcul::Vue::Gris` | `textures::texcompute::View::Gray` | method |
| `textures::texcalcul::Vue::Lire` | `textures::texcompute::View::Read` | method |
| `textures::texcalcul::Vue::LireGris` | `textures::texcompute::View::ReadGray` | method |
| `graph::detail::GroupCorresp::apres` | `graph::detail::GroupMatch::after` | field |
| `graph::detail::GroupCorresp::avant` | `graph::detail::GroupMatch::before` | field |
| `graph::detail::GroupCroisement::prise` | `graph::detail::GroupCrossing::socket` | field |
| `graph::detail::GroupPrise::rang` | `graph::detail::GroupSocket::rank` | field |
| `graph::NkNodeGraph::TypeDef::aEmpreinte` | `graph::NkNodeGraph::TypeDef::aFingerprint` | field |
| `graph::NkNodeGraph::TypeDef::empreinte` | `graph::NkNodeGraph::TypeDef::fingerprint` | field |
| `textures::NkTexAgent::contexte` | `textures::NkTexAgent::context` | field |
| `textures::NkTexAgent::Fait::cle` | `textures::NkTexAgent::Done::key` | field |
| `textures::NkTexAgent::Fait::fois` | `textures::NkTexAgent::Done::times` | field |
| `textures::NkTexAgent::mBilan` | `textures::NkTexAgent::mReport` | field |
| `textures::NkTexAgent::mCourant` | `textures::NkTexAgent::mCurrent` | field |
| `textures::NkTexAgent::mDeRien` | `textures::NkTexAgent::mOfNothing` | field |
| `textures::NkTexAgent::mEffet` | `textures::NkTexAgent::mEffect` | field |
| `textures::NkTexAgent::mEnCalcul` | `textures::NkTexAgent::mInCalc` | field |
| `textures::NkTexAgent::mEtapes` | `textures::NkTexAgent::mSteps` | field |
| `textures::NkTexAgent::mEtat` | `textures::NkTexAgent::mState` | field |
| `textures::NkTexAgent::mFaits` | `textures::NkTexAgent::mDone` | field |
| `textures::NkTexAgent::mFil` | `textures::NkTexAgent::mThread` | field |
| `textures::NkTexAgent::mFini` | `textures::NkTexAgent::mFinished` | field |
| `textures::NkTexAgent::mNatifs` | `textures::NkTexAgent::mNative` | field |
| `textures::NkTexAgent::mPerime` | `textures::NkTexAgent::mStale` | field |
| `textures::NkTexAgent::mPhrase` | `textures::NkTexAgent::mSentence` | field |
| `textures::NkTexAgent::mRang` | `textures::NkTexAgent::mRank` | field |
| `textures::NkTexAgent::mRelance` | `textures::NkTexAgent::mRelaunch` | field |
| `textures::NkTexAgent::mReponse` | `textures::NkTexAgent::mAnswer` | field |
| `textures::NkTexAgent::mTourneEnRond` | `textures::NkTexAgent::mRotateInRound` | field |
| `textures::NkTexAgent::mTours` | `textures::NkTexAgent::mTurns` | field |
| `textures::NkTexAgent::mVersionSienne` | `textures::NkTexAgent::mVersionOwn` | field |
| `textures::NkTexAgent::outils` | `textures::NkTexAgent::tools` | field |
| `textures::NkTexAgent::reduit` | `textures::NkTexAgent::reduced` | field |
| `textures::NkTexAgent::surPlace` | `textures::NkTexAgent::inPlace` | field |
| `textures::NkTexAgent::Tour::phrase` | `textures::NkTexAgent::Turn::sentence` | field |
| `textures::NkTexAgent::Tour::reponse` | `textures::NkTexAgent::Turn::answer` | field |
| `textures::NkTexAgent::toursMax` | `textures::NkTexAgent::turnsMax` | field |
| `textures::NkTexAgentFil::cle` | `textures::NkTexAgentThread::key` | field |
| `textures::NkTexAgentFil::fenetreMax` | `textures::NkTexAgentThread::windowMax` | field |
| `textures::NkTexAgentFil::jetonsEntree` | `textures::NkTexAgentThread::tokensInput` | field |
| `textures::NkTexAgentFil::jetonsSortie` | `textures::NkTexAgentThread::tokensOutput` | field |
| `textures::NkTexAgentFil::mEnvoi` | `textures::NkTexAgentThread::mSend` | field |
| `textures::NkTexAgentFil::mModeleTexte` | `textures::NkTexAgentThread::mModelText` | field |
| `textures::NkTexAgentFil::mNatifs` | `textures::NkTexAgentThread::mNative` | field |
| `textures::NkTexAgentFil::mTexte` | `textures::NkTexAgentThread::mText` | field |
| `textures::NkTexAgentFil::outilsModele` | `textures::NkTexAgentThread::toolsModel` | field |
| `textures::NkTexAgentFil::reglages` | `textures::NkTexAgentThread::settings` | field |
| `textures::NkTexAgentFil::secondes` | `textures::NkTexAgentThread::seconds` | field |
| `textures::NkTexAgentMessage::appels` | `textures::NkTexAgentMessage::calls` | field |
| `textures::NkTexAgentMessage::idAppel` | `textures::NkTexAgentMessage::idCall` | field |
| `textures::NkTexAgentMessage::nomOutil` | `textures::NkTexAgentMessage::nameTool` | field |
| `textures::NkTexAgentMessage::texte` | `textures::NkTexAgentMessage::text` | field |
| `textures::NkTexAppel::nom` | `textures::NkTexCall::name` | field |
| `textures::NkTexAtelier::chemin` | `textures::NkTexWorkshop::path` | field |
| `textures::NkTexAtelier::mAttend` | `textures::NkTexWorkshop::mWait` | field |
| `textures::NkTexAtelier::mGeste` | `textures::NkTexWorkshop::mGesture` | field |
| `textures::NkTexAtelier::mIA` | `textures::NkTexWorkshop::mAI` | field |
| `textures::NkTexAtelier::mPhrase` | `textures::NkTexWorkshop::mSentence` | field |
| `textures::NkTexAtelier::mVersionFichier` | `textures::NkTexWorkshop::mVersionFile` | field |
| `textures::NkTexAtelier::ouvert` | `textures::NkTexWorkshop::open` | field |
| `textures::NkTexAtelier::propositions` | `textures::NkTexWorkshop::proposals` | field |
| `textures::NkTexAtelier::refus` | `textures::NkTexWorkshop::refusal` | field |
| `textures::NkTexAtelier::toile` | `textures::NkTexWorkshop::canvas` | field |
| `textures::NkTexCalcul::Case::cle` | `textures::NkTexEvaluator::Cell::key` | field |
| `textures::NkTexCalcul::Case::vu` | `textures::NkTexEvaluator::Cell::seen` | field |
| `textures::NkTexCalcul::mCalcules` | `textures::NkTexEvaluator::mComputed` | field |
| `textures::NkTexCalcul::mCases` | `textures::NkTexEvaluator::mCells` | field |
| `textures::NkTexCalcul::mRepris` | `textures::NkTexEvaluator::mReused` | field |
| `textures::NkTexCalcul::tuileM` | `textures::NkTexEvaluator::tileM` | field |
| `textures::NkTexCalque::canaux` | `textures::NkTexLayer::channels` | field |
| `textures::NkTexCalque::contenu` | `textures::NkTexLayer::content` | field |
| `textures::NkTexCalque::dossier` | `textures::NkTexLayer::folder` | field |
| `textures::NkTexCalque::dossierOpacite` | `textures::NkTexLayer::folderOpacity` | field |
| `textures::NkTexCalque::dossierVisible` | `textures::NkTexLayer::folderVisible` | field |
| `textures::NkTexCalque::echelle` | `textures::NkTexLayer::scale` | field |
| `textures::NkTexCalque::genre` | `textures::NkTexLayer::category` | field |
| `textures::NkTexCalque::graine` | `textures::NkTexLayer::seed` | field |
| `textures::NkTexCalque::masque` | `textures::NkTexLayer::mask` | field |
| `textures::NkTexCalque::motif` | `textures::NkTexLayer::pattern` | field |
| `textures::NkTexCalque::noeuds` | `textures::NkTexLayer::nodes` | field |
| `textures::NkTexCalque::nom` | `textures::NkTexLayer::name` | field |
| `textures::NkTexCalque::opacite` | `textures::NkTexLayer::opacity` | field |
| `textures::NkTexCalque::quantite` | `textures::NkTexLayer::quantity` | field |
| `textures::NkTexCalque::rang` | `textures::NkTexLayer::rank` | field |
| `textures::NkTexCalque::uni` | `textures::NkTexLayer::plain` | field |
| `textures::NkTexCalqueCanal::actif` | `textures::NkTexLayerChannel::active` | field |
| `textures::NkTexCalqueCanal::noeud` | `textures::NkTexLayerChannel::node` | field |
| `textures::NkTexCalqueCanal::opacite` | `textures::NkTexLayerChannel::opacity` | field |
| `textures::NkTexCartes::couleur` | `textures::NkTexMaps::color` | field |
| `textures::NkTexCartes::hauteur` | `textures::NkTexMaps::height` | field |
| `textures::NkTexCartes::normale` | `textures::NkTexMaps::normal` | field |
| `textures::NkTexCartes::opacite` | `textures::NkTexMaps::opacity` | field |
| `textures::NkTexCouche::aCouleur` | `textures::NkTexOverlay::aColor` | field |
| `textures::NkTexCouche::couleur` | `textures::NkTexOverlay::color` | field |
| `textures::NkTexCouche::echelle` | `textures::NkTexOverlay::scale` | field |
| `textures::NkTexCouche::graine` | `textures::NkTexOverlay::seed` | field |
| `textures::NkTexCouche::matiere` | `textures::NkTexOverlay::material` | field |
| `textures::NkTexCouche::motif` | `textures::NkTexOverlay::pattern` | field |
| `textures::NkTexCouche::nom` | `textures::NkTexOverlay::name` | field |
| `textures::NkTexCouche::opacite` | `textures::NkTexOverlay::opacity` | field |
| `textures::NkTexCouche::quantite` | `textures::NkTexOverlay::quantity` | field |
| `textures::NkTexCouche::rugosite` | `textures::NkTexOverlay::roughness` | field |
| `textures::NkTexDocument::calcul` | `textures::NkTexDocument::evaluator` | field |
| `textures::NkTexDocument::Etat::chantier` | `textures::NkTexDocument::State::job` | field |
| `textures::NkTexDocument::Etat::numero` | `textures::NkTexDocument::State::number` | field |
| `textures::NkTexDocument::Etat::taille` | `textures::NkTexDocument::State::size` | field |
| `textures::NkTexDocument::Etat::titre` | `textures::NkTexDocument::State::title` | field |
| `textures::NkTexDocument::Etat::tuile` | `textures::NkTexDocument::State::tile` | field |
| `textures::NkTexDocument::Export::cuit` | `textures::NkTexDocument::Export::baked` | field |
| `textures::NkTexDocument::Export::reponse` | `textures::NkTexDocument::Export::answer` | field |
| `textures::NkTexDocument::Export::taille` | `textures::NkTexDocument::Export::size` | field |
| `textures::NkTexDocument::exporte` | `textures::NkTexDocument::exported` | field |
| `textures::NkTexDocument::hote` | `textures::NkTexDocument::host` | field |
| `textures::NkTexDocument::mAgit` | `textures::NkTexDocument::mActs` | field |
| `textures::NkTexDocument::mAvantLot` | `textures::NkTexDocument::mBeforeBatch` | field |
| `textures::NkTexDocument::mChantier` | `textures::NkTexDocument::mJob` | field |
| `textures::NkTexDocument::mChantiers` | `textures::NkTexDocument::mJobs` | field |
| `textures::NkTexDocument::mDebut` | `textures::NkTexDocument::mStart` | field |
| `textures::NkTexDocument::mFutur` | `textures::NkTexDocument::mFuture` | field |
| `textures::NkTexDocument::mLot` | `textures::NkTexDocument::mBatch` | field |
| `textures::NkTexDocument::mLotChange` | `textures::NkTexDocument::mBatchChange` | field |
| `textures::NkTexDocument::mNumero` | `textures::NkTexDocument::mNumber` | field |
| `textures::NkTexDocument::Mots::cle` | `textures::NkTexDocument::Words::key` | field |
| `textures::NkTexDocument::Mots::nu` | `textures::NkTexDocument::Words::bare` | field |
| `textures::NkTexDocument::Mots::valeur` | `textures::NkTexDocument::Words::value` | field |
| `textures::NkTexDocument::mPasse` | `textures::NkTexDocument::mPass` | field |
| `textures::NkTexDocument::mRelit` | `textures::NkTexDocument::mReload` | field |
| `textures::NkTexEffet::ligne` | `textures::NkTexEffect::line` | field |
| `textures::NkTexEffet::motif` | `textures::NkTexEffect::pattern` | field |
| `textures::NkTexEffet::texte` | `textures::NkTexEffect::text` | field |
| `textures::NkTexEtape::ligne` | `textures::NkTexStep::line` | field |
| `textures::NkTexEtape::outil` | `textures::NkTexStep::tool` | field |
| `textures::NkTexEtape::refus` | `textures::NkTexStep::refusal` | field |
| `textures::NkTexEtape::resultat` | `textures::NkTexStep::result` | field |
| `textures::NkTexExpose::noeud` | `textures::NkTexExpose::node` | field |
| `textures::NkTexExpose::nom` | `textures::NkTexExpose::name` | field |
| `textures::NkTexExpose::reglage` | `textures::NkTexExpose::setting` | field |
| `textures::NkTexFabrique::mCoteModeles` | `textures::NkTexRenderWorker::mSideModels` | field |
| `textures::NkTexFabrique::mCoteNatures` | `textures::NkTexRenderWorker::mSideKinds` | field |
| `textures::NkTexFabrique::mFil` | `textures::NkTexRenderWorker::mThread` | field |
| `textures::NkTexFabrique::mFin` | `textures::NkTexRenderWorker::mEnd` | field |
| `textures::NkTexFabrique::mGrand` | `textures::NkTexRenderWorker::mBig` | field |
| `textures::NkTexFabrique::mGraphe` | `textures::NkTexRenderWorker::mGraph` | field |
| `textures::NkTexFabrique::mLance` | `textures::NkTexRenderWorker::mRun` | field |
| `textures::NkTexFabrique::mModele` | `textures::NkTexRenderWorker::mModel` | field |
| `textures::NkTexFabrique::mModeles` | `textures::NkTexRenderWorker::mModels` | field |
| `textures::NkTexFabrique::mModelesRendus` | `textures::NkTexRenderWorker::mModelsRendered` | field |
| `textures::NkTexFabrique::mNature` | `textures::NkTexRenderWorker::mKind` | field |
| `textures::NkTexFabrique::mNatures` | `textures::NkTexRenderWorker::mKinds` | field |
| `textures::NkTexFabrique::mNaturesRendues` | `textures::NkTexRenderWorker::mKindsRendered` | field |
| `textures::NkTexFabrique::mOccupe` | `textures::NkTexRenderWorker::mBusy` | field |
| `textures::NkTexFabrique::mPetit` | `textures::NkTexRenderWorker::mSmall` | field |
| `textures::NkTexFabrique::mPrets` | `textures::NkTexRenderWorker::mReady` | field |
| `textures::NkTexFabrique::mPris` | `textures::NkTexRenderWorker::mTaken` | field |
| `textures::NkTexFabrique::mReveil` | `textures::NkTexRenderWorker::mWake` | field |
| `textures::NkTexFabrique::mTour` | `textures::NkTexRenderWorker::mTurn` | field |
| `textures::NkTexFabrique::mTuile` | `textures::NkTexRenderWorker::mTile` | field |
| `textures::NkTexFabrique::mVerrou` | `textures::NkTexRenderWorker::mLock` | field |
| `textures::NkTexFabrique::mVoir` | `textures::NkTexRenderWorker::mView` | field |
| `textures::NkTexFabrique::mVoulue` | `textures::NkTexRenderWorker::mWanted` | field |
| `textures::NkTexFabrique::tailleFine` | `textures::NkTexRenderWorker::sizeFine` | field |
| `textures::NkTexFabrique::tailleVignette` | `textures::NkTexRenderWorker::sizeThumbnail` | field |
| `textures::NkTexHote::Appliquer` | `textures::NkTexHost::Apply` | field |
| `textures::NkTexHote::donnees` | `textures::NkTexHost::data` | field |
| `textures::NkTexIAMessage::texte` | `textures::NkTexAIMessage::text` | field |
| `textures::NkTexIASession::autoriseFichiers` | `textures::NkTexAISession::allowedFiles` | field |
| `textures::NkTexIASession::mAjoutees` | `textures::NkTexAISession::mAdded` | field |
| `textures::NkTexIASession::mApproche` | `textures::NkTexAISession::mApproach` | field |
| `textures::NkTexIASession::mAvant` | `textures::NkTexAISession::mBefore` | field |
| `textures::NkTexIASession::mDefauts` | `textures::NkTexAISession::mIssues` | field |
| `textures::NkTexIASession::mDemande` | `textures::NkTexAISession::mRequest` | field |
| `textures::NkTexIASession::mDepart` | `textures::NkTexAISession::mStart` | field |
| `textures::NkTexIASession::mDit` | `textures::NkTexAISession::mSaid` | field |
| `textures::NkTexIASession::mEfface` | `textures::NkTexAISession::mErase` | field |
| `textures::NkTexIASession::mEssai` | `textures::NkTexAISession::mTrial` | field |
| `textures::NkTexIASession::mFaites` | `textures::NkTexAISession::mDone` | field |
| `textures::NkTexIASession::mInterroge` | `textures::NkTexAISession::mQuery` | field |
| `textures::NkTexIASession::mPhrase` | `textures::NkTexAISession::mSentence` | field |
| `textures::NkTexIASession::mPropositions` | `textures::NkTexAISession::mProposals` | field |
| `textures::NkTexIASession::mRecours` | `textures::NkTexAISession::mFallback` | field |
| `textures::NkTexIASession::mReponses` | `textures::NkTexAISession::mAnswers` | field |
| `textures::NkTexIASession::mTenus` | `textures::NkTexAISession::mHeld` | field |
| `textures::NkTexIASession::prudent` | `textures::NkTexAISession::careful` | field |
| `textures::NkTexIASession::reponsesMax` | `textures::NkTexAISession::answersMax` | field |
| `textures::NkTexImage::canaux` | `textures::NkTexImage::channels` | field |
| `textures::NkTexMesures::clarte` | `textures::NkTexMeasures::brightness` | field |
| `textures::NkTexMesures::contraste` | `textures::NkTexMeasures::contrast` | field |
| `textures::NkTexMesures::couleurs` | `textures::NkTexMeasures::colors` | field |
| `textures::NkTexMesures::motifsX` | `textures::NkTexMeasures::patternsX` | field |
| `textures::NkTexMesures::motifsY` | `textures::NkTexMeasures::patternsY` | field |
| `textures::NkTexMesures::moyen` | `textures::NkTexMeasures::average` | field |
| `textures::NkTexMesures::pente` | `textures::NkTexMeasures::slope` | field |
| `textures::NkTexMesures::raccord` | `textures::NkTexMeasures::seam` | field |
| `textures::NkTexMesures::rugosite` | `textures::NkTexMeasures::roughness` | field |
| `textures::NkTexMesures::rugositeEcart` | `textures::NkTexMeasures::roughnessDiff` | field |
| `textures::NkTexModele::cle` | `textures::NkTexPreset::key` | field |
| `textures::NkTexModele::motsCles` | `textures::NkTexPreset::wordsKeys` | field |
| `textures::NkTexModele::texte` | `textures::NkTexPreset::text` | field |
| `textures::NkTexModele::titre` | `textures::NkTexPreset::title` | field |
| `textures::NkTexNature::aide` | `textures::NkTexKind::help` | field |
| `textures::NkTexNature::calcul` | `textures::NkTexKind::calc` | field |
| `textures::NkTexNature::categorie` | `textures::NkTexKind::category` | field |
| `textures::NkTexNature::cle` | `textures::NkTexKind::key` | field |
| `textures::NkTexNature::entrees` | `textures::NkTexKind::inputs` | field |
| `textures::NkTexNature::nEntrees` | `textures::NkTexKind::nInputs` | field |
| `textures::NkTexNature::nReglages` | `textures::NkTexKind::nSettings` | field |
| `textures::NkTexNature::nSorties` | `textures::NkTexKind::nOutputs` | field |
| `textures::NkTexNature::parElement` | `textures::NkTexKind::byElement` | field |
| `textures::NkTexNature::reglages` | `textures::NkTexKind::settings` | field |
| `textures::NkTexNature::sorties` | `textures::NkTexKind::outputs` | field |
| `textures::NkTexNature::synonymes` | `textures::NkTexKind::synonyms` | field |
| `textures::NkTexNature::temps` | `textures::NkTexKind::time` | field |
| `textures::NkTexNature::titre` | `textures::NkTexKind::title` | field |
| `textures::NkTexOutil::essentiel` | `textures::NkTexTool::essential` | field |
| `textures::NkTexOutil::exemple` | `textures::NkTexTool::example` | field |
| `textures::NkTexOutil::nom` | `textures::NkTexTool::name` | field |
| `textures::NkTexOutillage::hote` | `textures::NkTexTooling::host` | field |
| `textures::NkTexOutillage::mDebut` | `textures::NkTexTooling::mStart` | field |
| `textures::NkTexOutillage::mDossier` | `textures::NkTexTooling::mFolder` | field |
| `textures::NkTexOutillage::mEcrit` | `textures::NkTexTooling::mWritten` | field |
| `textures::NkTexOutillage::mErreur` | `textures::NkTexTooling::mError` | field |
| `textures::NkTexOutillage::mExporte` | `textures::NkTexTooling::mExport` | field |
| `textures::NkTexOutillage::mGenre` | `textures::NkTexTooling::mCategory` | field |
| `textures::NkTexOutillage::mGeste` | `textures::NkTexTooling::mGesture` | field |
| `textures::NkTexOutillage::mMemoire` | `textures::NkTexTooling::mMemory` | field |
| `textures::NkTexOutillage::mMesuresNoeud` | `textures::NkTexTooling::mMeasuresNode` | field |
| `textures::NkTexOutillage::mMesuresVues` | `textures::NkTexTooling::mMeasuresViews` | field |
| `textures::NkTexOutillage::mNoeud` | `textures::NkTexTooling::mNode` | field |
| `textures::NkTexOutillage::mNoeudVu` | `textures::NkTexTooling::mNodeSeen` | field |
| `textures::NkTexOutillage::mObjet` | `textures::NkTexTooling::mObject` | field |
| `textures::NkTexOutillage::mTaille` | `textures::NkTexTooling::mSize` | field |
| `textures::NkTexOutillage::mTexteCopie` | `textures::NkTexTooling::mTextCopy` | field |
| `textures::NkTexOutillage::mTuileDebut` | `textures::NkTexTooling::mTileStart` | field |
| `textures::NkTexOutillage::mVersionCopie` | `textures::NkTexTooling::mVersionCopy` | field |
| `textures::NkTexOutillage::mVersionDebut` | `textures::NkTexTooling::mVersionStart` | field |
| `textures::NkTexOutillage::mVersionEnCours` | `textures::NkTexTooling::mVersionInProgress` | field |
| `textures::NkTexOutillage::mVersionVue` | `textures::NkTexTooling::mVersionView` | field |
| `textures::NkTexOutillage::mVu` | `textures::NkTexTooling::mSeen` | field |
| `textures::NkTexOutillage::mVues` | `textures::NkTexTooling::mViews` | field |
| `textures::NkTexOutillage::parole` | `textures::NkTexTooling::speech` | field |
| `textures::NkTexOutillage::Vue::cartes` | `textures::NkTexTooling::View::maps` | field |
| `textures::NkTexOutillage::Vue::erreur` | `textures::NkTexTooling::View::error` | field |
| `textures::NkTexOutillage::Vue::graphe` | `textures::NkTexTooling::View::graph` | field |
| `textures::NkTexOutillage::Vue::mesures` | `textures::NkTexTooling::View::measures` | field |
| `textures::NkTexOutillage::Vue::titre` | `textures::NkTexTooling::View::title` | field |
| `textures::NkTexOutillage::Vue::tuile` | `textures::NkTexTooling::View::tile` | field |
| `textures::NkTexOutilsHote::Cuire` | `textures::NkTexToolsHost::Bake` | field |
| `textures::NkTexOutilsHote::donnees` | `textures::NkTexToolsHost::data` | field |
| `textures::NkTexOutilsHote::Dossier` | `textures::NkTexToolsHost::Folder` | field |
| `textures::NkTexOutilsHote::Enregistrer` | `textures::NkTexToolsHost::Save` | field |
| `textures::NkTexOutilsHote::Exporter` | `textures::NkTexToolsHost::ExportToFolder` | field |
| `textures::NkTexPileMain::mDe` | `textures::NkTexStackEditor::mOf` | field |
| `textures::NkTexPileMain::mVers` | `textures::NkTexStackEditor::mTo` | field |
| `textures::NkTexPrise::couleur` | `textures::NkTexSocket::color` | field |
| `textures::NkTexPrise::defaut` | `textures::NkTexSocket::fallback` | field |
| `textures::NkTexPrise::facultative` | `textures::NkTexSocket::optional` | field |
| `textures::NkTexPrise::nom` | `textures::NkTexSocket::name` | field |
| `textures::NkTexPriseImage::blanc` | `textures::NkTexSocketImage::white` | field |
| `textures::NkTexPriseImage::noir` | `textures::NkTexSocketImage::black` | field |
| `textures::NkTexPriseImage::reglage` | `textures::NkTexSocketImage::setting` | field |
| `textures::NkTexProposition::commandes` | `textures::NkTexProposal::commands` | field |
| `textures::NkTexProposition::titre` | `textures::NkTexProposal::title` | field |
| `textures::NkTexReglage::aide` | `textures::NkTexSetting::help` | field |
| `textures::NkTexReglage::calque` | `textures::NkTexSetting::layer` | field |
| `textures::NkTexReglage::defaut` | `textures::NkTexSetting::fallback` | field |
| `textures::NkTexReglage::genre` | `textures::NkTexSetting::category` | field |
| `textures::NkTexReglage::maxi` | `textures::NkTexSetting::maximum` | field |
| `textures::NkTexReglage::mini` | `textures::NkTexSetting::minimum` | field |
| `textures::NkTexReglage::nom` | `textures::NkTexSetting::name` | field |
| `textures::NkTexReglage::texte` | `textures::NkTexSetting::text` | field |
| `textures::NkTexRendu::cartes` | `textures::NkTexRenderResult::maps` | field |
| `textures::NkTexRendu::erreur` | `textures::NkTexRenderResult::error` | field |
| `textures::NkTexRendu::esquisse` | `textures::NkTexRenderResult::sketch` | field |
| `textures::NkTexRendu::objet` | `textures::NkTexRenderResult::object` | field |
| `textures::NkTexRendu::plat` | `textures::NkTexRenderResult::flat` | field |
| `textures::NkTexRendu::repete` | `textures::NkTexRenderResult::repeat` | field |
| `textures::NkTexRendu::vignettes` | `textures::NkTexRenderResult::thumbnails` | field |
| `textures::NkTexRendu::voir` | `textures::NkTexRenderResult::view` | field |
| `textures::NkTexVignette::noeud` | `textures::NkTexThumbnail::node` | field |
| `textures::NkTexVoir::carte` | `textures::NkTexView::map` | field |
| `textures::NkTexVoir::noeud` | `textures::NkTexView::node` | field |
| `textures::texcalcul::SansMasque::avant` | `textures::texcompute::WithoutMask::before` | field |
| `textures::texcalcul::Vue::defCouleur` | `textures::texcompute::View::defColor` | field |
| `textures::texcalcul::Vue::pblanc` | `textures::texcompute::View::pwhite` | field |
| `textures::texcalcul::Vue::pnoir` | `textures::texcompute::View::pblack` | field |
| `textures::texcalcul::Vue::taille` | `textures::texcompute::View::size` | field |
| `textures::kEcartRangee` | `textures::kDiffRow` | variable |
| `textures::kPasColonne` | `textures::kStepColumn` | variable |
| `textures::NK_TEX_CANAUX` | `textures::NK_TEX_CHANNELS` | variable |
| `textures::NK_TEX_ENTREES_MAX` | `textures::NK_TEX_INPUTS_MAX` | variable |
| `textures::NK_TEX_NOEUD_ENTETE` | `textures::NK_TEX_NODE_HEADER` | variable |
| `textures::NK_TEX_NOEUD_IMAGES` | `textures::NK_TEX_NODE_IMAGES` | variable |
| `textures::NK_TEX_NOEUD_LARGE` | `textures::NK_TEX_NODE_LARGE` | variable |
| `textures::NK_TEX_NOEUD_RANGEE` | `textures::NK_TEX_NODE_ROW` | variable |
| `textures::NK_TEX_NOEUD_REGLAGE` | `textures::NK_TEX_NODE_SETTING` | variable |
| `textures::NK_TEX_NOEUD_SUITE` | `textures::NK_TEX_NODE_REST` | variable |
| `textures::NK_TEX_REGLAGES_MAX` | `textures::NK_TEX_SETTINGS_MAX` | variable |
| `textures::NK_TEX_SORTIES_MAX` | `textures::NK_TEX_OUTPUTS_MAX` | variable |
| `textures::NK_TP_DESSOUS` | `textures::NK_TP_BELOW` | variable |
| `textures::NK_TP_EXPOSES` | `textures::NK_TP_EXPOSED` | variable |
| `textures::NK_TP_GROUPE` | `textures::NK_TP_GROUP` | variable |
| `textures::NK_TP_INCONNUS` | `textures::NK_TP_UNKNOWN` | variable |
| `textures::NK_TP_PRISES` | `textures::NK_TP_SOCKETS` | variable |
| `textures::NK_TT_COULEUR` | `textures::NK_TT_COLOR` | variable |
| `textures::NK_TT_GRIS` | `textures::NK_TT_GRAY` | variable |
| `textures::NK_TT_REEL` | `textures::NK_TT_REAL` | variable |
| `textures::NK_TT_TEXTE` | `textures::NK_TT_TEXT` | variable |
| `textures::sImageNoeud` | `textures::sImageNode` | variable |
| `textures::texcalcul::gNonPeriodique` | `textures::texcompute::gNotPeriodic` | variable |
| `NK_COULEURS` | `NK_COLORS` | macro |
| `NK_DAMIER` | `NK_CHECKER` | macro |
| `NK_EMPILER` | `NK_PUSH` | macro |
| `NK_ENTREE` | `NK_INPUT` | macro |
| `NK_FEUILLES` | `NK_LEAVES` | macro |
| `NK_FORMES` | `NK_SHAPES` | macro |
| `NK_GRAINE` | `NK_SEED` | macro |
| `NK_HAUTEUR` | `NK_HEIGHT` | macro |
| `NK_NUAGE` | `NK_CLOUD` | macro |
| `NK_PIERRES` | `NK_STONES` | macro |
| `NK_SEULE` | `NK_SINGLE` | macro |
| `NK_TACHES` | `NK_SPOTS` | macro |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKGraph/src/NKTexture/NkTexAtelier.h` | `Kernel/Runtime/NKGraph/src/NKTexture/NkTexWorkshop.h` |
| `Kernel/Runtime/NKGraph/src/NKTexture/NkTexEcart.h` | `Kernel/Runtime/NKGraph/src/NKTexture/NkTexDiff.h` |
| `Kernel/Runtime/NKGraph/src/NKTexture/NkTexGraphe.h` | `Kernel/Runtime/NKGraph/src/NKTexture/NkTexGraph.h` |
| `Kernel/Runtime/NKGraph/src/NKTexture/NkTexIA.h` | `Kernel/Runtime/NKGraph/src/NKTexture/NkTexAI.h` |
| `Kernel/Runtime/NKGraph/src/NKTexture/NkTexInterne.h` | `Kernel/Runtime/NKGraph/src/NKTexture/NkTexInternal.h` |
| `Kernel/Runtime/NKGraph/src/NKTexture/NkTexModelesNeufs.inl` | `Kernel/Runtime/NKGraph/src/NKTexture/NkTexNewPresets.inl` |
| `Kernel/Runtime/NKGraph/src/NKTexture/NkTexOutils.h` | `Kernel/Runtime/NKGraph/src/NKTexture/NkTexTools.h` |
| `Kernel/Runtime/NKGraph/src/NKTexture/NkTexPile.h` | `Kernel/Runtime/NKGraph/src/NKTexture/NkTexStack.h` |
| `Kernel/Runtime/NKGraph/src/NKTexture/NkTexRegard.h` | `Kernel/Runtime/NKGraph/src/NKTexture/NkTexLook.h` |
| `Kernel/Runtime/NKGraph/src/NKTexture/NkTexReglages.h` | `Kernel/Runtime/NKGraph/src/NKTexture/NkTexSettings.h` |
