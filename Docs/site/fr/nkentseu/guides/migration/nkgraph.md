---
titre: Migration de NKGraph : anciens et nouveaux noms
resume: Les anciens noms de NKGraph et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkgraph
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `textures::texcalcul` | `textures::texcompute` | espace de noms |
| `textures::NkTexAgentFil` | `textures::NkTexAgentThread` | classe |
| `textures::NkTexAtelier` | `textures::NkTexWorkshop` | classe |
| `textures::NkTexCalcul` | `textures::NkTexEvaluator` | classe |
| `textures::NkTexFabrique` | `textures::NkTexRenderWorker` | classe |
| `textures::NkTexIASession` | `textures::NkTexAISession` | classe |
| `textures::NkTexOutillage` | `textures::NkTexTooling` | classe |
| `graph::detail::GroupCorresp` | `graph::detail::GroupMatch` | structure |
| `graph::detail::GroupCroisement` | `graph::detail::GroupCrossing` | structure |
| `graph::detail::GroupPrise` | `graph::detail::GroupSocket` | structure |
| `graph::detail::GroupRang` | `graph::detail::GroupRank` | structure |
| `textures::NkTexAgent::Fait` | `textures::NkTexAgent::Done` | structure |
| `textures::NkTexAgent::Tour` | `textures::NkTexAgent::Turn` | structure |
| `textures::NkTexAppel` | `textures::NkTexCall` | structure |
| `textures::NkTexArret` | `textures::NkTexRampStop` | structure |
| `textures::NkTexCalcul::Case` | `textures::NkTexEvaluator::Cell` | structure |
| `textures::NkTexCalque` | `textures::NkTexLayer` | structure |
| `textures::NkTexCalqueCanal` | `textures::NkTexLayerChannel` | structure |
| `textures::NkTexCartes` | `textures::NkTexMaps` | structure |
| `textures::NkTexCouche` | `textures::NkTexOverlay` | structure |
| `textures::NkTexDocument::Etat` | `textures::NkTexDocument::State` | structure |
| `textures::NkTexDocument::Mots` | `textures::NkTexDocument::Words` | structure |
| `textures::NkTexDominante` | `textures::NkTexDominant` | structure |
| `textures::NkTexEffet` | `textures::NkTexEffect` | structure |
| `textures::NkTexEtape` | `textures::NkTexStep` | structure |
| `textures::NkTexHote` | `textures::NkTexHost` | structure |
| `textures::NkTexIAMessage` | `textures::NkTexAIMessage` | structure |
| `textures::NkTexMesures` | `textures::NkTexMeasures` | structure |
| `textures::NkTexModele` | `textures::NkTexPreset` | structure |
| `textures::NkTexNature` | `textures::NkTexKind` | structure |
| `textures::NkTexOutil` | `textures::NkTexTool` | structure |
| `textures::NkTexOutillage::Vue` | `textures::NkTexTooling::View` | structure |
| `textures::NkTexOutilsHote` | `textures::NkTexToolsHost` | structure |
| `textures::NkTexPileMain` | `textures::NkTexStackEditor` | structure |
| `textures::NkTexPrise` | `textures::NkTexSocket` | structure |
| `textures::NkTexPriseImage` | `textures::NkTexSocketImage` | structure |
| `textures::NkTexProposition` | `textures::NkTexProposal` | structure |
| `textures::NkTexReglage` | `textures::NkTexSetting` | structure |
| `textures::NkTexRendu` | `textures::NkTexRenderResult` | structure |
| `textures::NkTexVignette` | `textures::NkTexThumbnail` | structure |
| `textures::NkTexVoir` | `textures::NkTexView` | structure |
| `textures::texcalcul::SansMasque` | `textures::texcompute::WithoutMask` | structure |
| `textures::texcalcul::Vue` | `textures::texcompute::View` | structure |
| `textures::NkTexAgentEtat` | `textures::NkTexAgentState` | énumération |
| `textures::NkTexCalqueGenre` | `textures::NkTexLayerCategory` | énumération |
| `textures::NkTexFamille` | `textures::NkTexFamily` | énumération |
| `textures::NkTexGenre` | `textures::NkTexCategory` | énumération |
| `textures::NkTexIAEtat` | `textures::NkTexAIState` | énumération |
| `textures::NkTexIAMode` | `textures::NkTexAIMode` | énumération |
| `textures::NkTexIARole` | `textures::NkTexAIRole` | énumération |
| `textures::NkTexOutillage::Genre` | `textures::NkTexTooling::Category` | énumération |
| `textures::NkTexCalculNoeud` | `textures::NkTexNodeComputeFn` | alias de type |
| `graph::NkGraphIssue::Cycle` | `graph::NkGraphIssue::NK_GraphIssue_Cycle` | valeur d'énumération |
| `graph::NkGraphIssue::DefaultTypeMismatch` | `graph::NkGraphIssue::NK_GraphIssue_Default_Type_Mismatch` | valeur d'énumération |
| `graph::NkGraphIssue::ExecOutputDuplicate` | `graph::NkGraphIssue::NK_GraphIssue_Exec_Output_Duplicate` | valeur d'énumération |
| `graph::NkGraphIssue::LinkDirection` | `graph::NkGraphIssue::NK_GraphIssue_Link_Direction` | valeur d'énumération |
| `graph::NkGraphIssue::LinkDuplicateTarget` | `graph::NkGraphIssue::NK_GraphIssue_Link_Duplicate_Target` | valeur d'énumération |
| `graph::NkGraphIssue::LinkFamilyMismatch` | `graph::NkGraphIssue::NK_GraphIssue_Link_Family_Mismatch` | valeur d'énumération |
| `graph::NkGraphIssue::LinkSocketOutOfRange` | `graph::NkGraphIssue::NK_GraphIssue_Link_Socket_Out_Of_Range` | valeur d'énumération |
| `graph::NkGraphIssue::LinkTypeMismatch` | `graph::NkGraphIssue::NK_GraphIssue_Link_Type_Mismatch` | valeur d'énumération |
| `graph::NkGraphIssue::LinkUnknownNode` | `graph::NkGraphIssue::NK_GraphIssue_Link_Unknown_Node` | valeur d'énumération |
| `graph::NkGraphIssue::Ok` | `graph::NkGraphIssue::NK_GraphIssue_OK` | valeur d'énumération |
| `graph::NkGraphIssue::PropUnknownType` | `graph::NkGraphIssue::NK_GraphIssue_Prop_Unknown_Type` | valeur d'énumération |
| `graph::NkGraphIssue::SocketUnknownType` | `graph::NkGraphIssue::NK_GraphIssue_Socket_Unknown_Type` | valeur d'énumération |
| `graph::NkGroupError::EmptySelection` | `graph::NkGroupError::NK_GroupError_Empty_Selection` | valeur d'énumération |
| `graph::NkGroupError::NameTaken` | `graph::NkGroupError::NK_GroupError_Name_Taken` | valeur d'énumération |
| `graph::NkGroupError::NotAnInstance` | `graph::NkGroupError::NK_GroupError_Not_An_Instance` | valeur d'énumération |
| `graph::NkGroupError::Ok` | `graph::NkGroupError::NK_GroupError_OK` | valeur d'énumération |
| `graph::NkGroupError::Recursive` | `graph::NkGroupError::NK_GroupError_Recursive` | valeur d'énumération |
| `graph::NkGroupError::UnknownGraph` | `graph::NkGroupError::NK_GroupError_Unknown_Graph` | valeur d'énumération |
| `graph::NkGroupError::UnknownNode` | `graph::NkGroupError::NK_GroupError_Unknown_Node` | valeur d'énumération |
| `graph::NkGroupError::UnknownSubgraph` | `graph::NkGroupError::NK_GroupError_Unknown_Subgraph` | valeur d'énumération |
| `graph::NkLinkError::DirectionMismatch` | `graph::NkLinkError::NK_LinkError_Direction_Mismatch` | valeur d'énumération |
| `graph::NkLinkError::ExecOutputAlreadyBound` | `graph::NkLinkError::NK_LinkError_Exec_Output_Already_Bound` | valeur d'énumération |
| `graph::NkLinkError::FamilyMismatch` | `graph::NkLinkError::NK_LinkError_Family_Mismatch` | valeur d'énumération |
| `graph::NkLinkError::Ok` | `graph::NkLinkError::NK_LinkError_OK` | valeur d'énumération |
| `graph::NkLinkError::SameNode` | `graph::NkLinkError::NK_LinkError_Same_Node` | valeur d'énumération |
| `graph::NkLinkError::TypeMismatch` | `graph::NkLinkError::NK_LinkError_Type_Mismatch` | valeur d'énumération |
| `graph::NkLinkError::UnknownNode` | `graph::NkLinkError::NK_LinkError_Unknown_Node` | valeur d'énumération |
| `graph::NkLinkError::UnknownSocket` | `graph::NkLinkError::NK_LinkError_Unknown_Socket` | valeur d'énumération |
| `graph::NkLinkError::WouldCycle` | `graph::NkLinkError::NK_LinkError_Would_Cycle` | valeur d'énumération |
| `graph::NkPlanError::Cycle` | `graph::NkPlanError::NK_PlanError_Cycle` | valeur d'énumération |
| `graph::NkPlanError::EmptyDocument` | `graph::NkPlanError::NK_PlanError_Empty_Document` | valeur d'énumération |
| `graph::NkPlanError::InterfaceMismatch` | `graph::NkPlanError::NK_PlanError_Interface_Mismatch` | valeur d'énumération |
| `graph::NkPlanError::Ok` | `graph::NkPlanError::NK_PlanError_OK` | valeur d'énumération |
| `graph::NkPlanError::RecursiveSubgraph` | `graph::NkPlanError::NK_PlanError_Recursive_Subgraph` | valeur d'énumération |
| `graph::NkPlanError::TooDeep` | `graph::NkPlanError::NK_PlanError_Too_Deep` | valeur d'énumération |
| `graph::NkPlanError::UnknownSubgraph` | `graph::NkPlanError::NK_PlanError_Unknown_Subgraph` | valeur d'énumération |
| `graph::NkSocketDir::Input` | `graph::NkSocketDir::NK_SocketDir_Input` | valeur d'énumération |
| `graph::NkSocketDir::Output` | `graph::NkSocketDir::NK_SocketDir_Output` | valeur d'énumération |
| `graph::NkSocketFamily::Data` | `graph::NkSocketFamily::NK_SocketFamily_Data` | valeur d'énumération |
| `graph::NkSocketFamily::Exec` | `graph::NkSocketFamily::NK_SocketFamily_Exec` | valeur d'énumération |
| `graph::NkTypeKind::Enum` | `graph::NkTypeKind::NK_TypeKind_Enum` | valeur d'énumération |
| `graph::NkTypeKind::Leaf` | `graph::NkTypeKind::NK_TypeKind_Leaf` | valeur d'énumération |
| `graph::NkTypeKind::Struct` | `graph::NkTypeKind::NK_TypeKind_Struct` | valeur d'énumération |
| `graph::NkTypeKind::Union` | `graph::NkTypeKind::NK_TypeKind_Union` | valeur d'énumération |
| `textures::NkTexAgentEtat::NK_MODELE` | `textures::NkTexAgentState::NK_TexAgentState_Model` | valeur d'énumération |
| `textures::NkTexAgentEtat::NK_OUTILS` | `textures::NkTexAgentState::NK_TexAgentState_Tools` | valeur d'énumération |
| `textures::NkTexAgentEtat::NK_REPOS` | `textures::NkTexAgentState::NK_TexAgentState_Rest` | valeur d'énumération |
| `textures::NkTexAgentIssue::NK_ARRETE` | `textures::NkTexAgentIssue::NK_TexAgentIssue_Stop` | valeur d'énumération |
| `textures::NkTexAgentIssue::NK_ECHEC` | `textures::NkTexAgentIssue::NK_TexAgentIssue_Failure` | valeur d'énumération |
| `textures::NkTexAgentIssue::NK_FINI` | `textures::NkTexAgentIssue::NK_TexAgentIssue_Finished` | valeur d'énumération |
| `textures::NkTexAgentIssue::NK_PLAFOND` | `textures::NkTexAgentIssue::NK_TexAgentIssue_Cap` | valeur d'énumération |
| `textures::NkTexAgentIssue::NK_RIEN` | `textures::NkTexAgentIssue::NK_TexAgentIssue_Nothing` | valeur d'énumération |
| `textures::NkTexAgentRole::NK_ASSISTANT` | `textures::NkTexAgentRole::NK_TexAgentRole_Assistant` | valeur d'énumération |
| `textures::NkTexAgentRole::NK_OUTIL` | `textures::NkTexAgentRole::NK_TexAgentRole_Tool` | valeur d'énumération |
| `textures::NkTexAgentRole::NK_SYSTEME` | `textures::NkTexAgentRole::NK_TexAgentRole_System` | valeur d'énumération |
| `textures::NkTexAgentRole::NK_UTILISATEUR` | `textures::NkTexAgentRole::NK_TexAgentRole_User` | valeur d'énumération |
| `textures::NkTexCalqueGenre::NK_COULEUR` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Color` | valeur d'énumération |
| `textures::NkTexCalqueGenre::NK_IMAGE` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Image` | valeur d'énumération |
| `textures::NkTexCalqueGenre::NK_MATIERE` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Material` | valeur d'énumération |
| `textures::NkTexCalqueGenre::NK_MOTIF` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Pattern` | valeur d'énumération |
| `textures::NkTexCalqueGenre::NK_PEINTURE` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Paint` | valeur d'énumération |
| `textures::NkTexCalqueGenre::NK_REGLAGE` | `textures::NkTexLayerCategory::NK_TexLayerCategory_Setting` | valeur d'énumération |
| `textures::NkTexFamille::NK_COULEUR` | `textures::NkTexFamily::NK_TexFamily_Color` | valeur d'énumération |
| `textures::NkTexFamille::NK_FORME` | `textures::NkTexFamily::NK_TexFamily_Shape` | valeur d'énumération |
| `textures::NkTexFamille::NK_HASARD` | `textures::NkTexFamily::NK_TexFamily_Random` | valeur d'énumération |
| `textures::NkTexFamille::NK_NOMBRE` | `textures::NkTexFamily::NK_TexFamily_Number` | valeur d'énumération |
| `textures::NkTexGenre::NK_CHOIX` | `textures::NkTexCategory::NK_TexCategory_Choice` | valeur d'énumération |
| `textures::NkTexGenre::NK_COULEUR` | `textures::NkTexCategory::NK_TexCategory_Color` | valeur d'énumération |
| `textures::NkTexGenre::NK_ENTIER` | `textures::NkTexCategory::NK_TexCategory_Integer` | valeur d'énumération |
| `textures::NkTexGenre::NK_RAMPE` | `textures::NkTexCategory::NK_TexCategory_Ramp` | valeur d'énumération |
| `textures::NkTexGenre::NK_REEL` | `textures::NkTexCategory::NK_TexCategory_Real` | valeur d'énumération |
| `textures::NkTexGenre::NK_TEXTE` | `textures::NkTexCategory::NK_TexCategory_Text` | valeur d'énumération |
| `textures::NkTexIAEtat::NK_ECHEC` | `textures::NkTexAIState::NK_TexAIState_Failure` | valeur d'énumération |
| `textures::NkTexIAEtat::NK_ENCORE` | `textures::NkTexAIState::NK_TexAIState_Still` | valeur d'énumération |
| `textures::NkTexIAEtat::NK_FINI` | `textures::NkTexAIState::NK_TexAIState_Finished` | valeur d'énumération |
| `textures::NkTexIAMode::NK_AUTO` | `textures::NkTexAIMode::NK_TexAIMode_Auto` | valeur d'énumération |
| `textures::NkTexIAMode::NK_CREER` | `textures::NkTexAIMode::NK_TexAIMode_Create` | valeur d'énumération |
| `textures::NkTexIAMode::NK_MODIFIER` | `textures::NkTexAIMode::NK_TexAIMode_Modify` | valeur d'énumération |
| `textures::NkTexIARole::NK_ASSISTANT` | `textures::NkTexAIRole::NK_TexAIRole_Assistant` | valeur d'énumération |
| `textures::NkTexIARole::NK_SYSTEME` | `textures::NkTexAIRole::NK_TexAIRole_System` | valeur d'énumération |
| `textures::NkTexIARole::NK_UTILISATEUR` | `textures::NkTexAIRole::NK_TexAIRole_User` | valeur d'énumération |
| `textures::NkTexOutillage::Genre::NK_COMPARER` | `textures::NkTexTooling::Category::NK_Category_Compare` | valeur d'énumération |
| `textures::NkTexOutillage::Genre::NK_REGARDER` | `textures::NkTexTooling::Category::NK_Category_Look` | valeur d'énumération |
| `textures::NkTexOutillage::Genre::NK_VARIANTES` | `textures::NkTexTooling::Category::NK_Category_Variants` | valeur d'énumération |
| `graph::detail::DecrisDivergence` | `graph::detail::DescribeDivergence` | fonction |
| `graph::detail::EmpreinteAvale` | `graph::detail::FingerprintSwallowed` | fonction |
| `graph::detail::EmpreinteDeStructure` | `graph::detail::FingerprintOfStructure` | fonction |
| `graph::detail::GroupAtteint` | `graph::detail::GroupReached` | fonction |
| `graph::detail::GroupCopieNoeud` | `graph::detail::GroupCopyNode` | fonction |
| `graph::detail::GroupCopieRegistre` | `graph::detail::GroupCopyRegistry` | fonction |
| `graph::detail::GroupDansSelection` | `graph::detail::GroupInSelection` | fonction |
| `graph::detail::GroupNomPrise` | `graph::detail::GroupSocketName` | fonction |
| `graph::detail::GroupNomUnique` | `graph::detail::GroupUniqueName` | fonction |
| `graph::detail::GroupRangAvant` | `graph::detail::GroupRankBefore` | fonction |
| `graph::detail::GroupRangDe` | `graph::detail::GroupRankOf` | fonction |
| `graph::detail::GroupSuit` | `graph::detail::GroupFollows` | fonction |
| `graph::detail::GroupTraduitType` | `graph::detail::GroupTranslateType` | fonction |
| `graph::detail::GroupTraduitValeur` | `graph::detail::GroupTranslateValue` | fonction |
| `graph::detail::GroupTriPrises` | `graph::detail::GroupSortSockets` | fonction |
| `graph::detail::GroupTrouvePrise` | `graph::detail::GroupFindSocket` | fonction |
| `graph::detail::NombreDansTexte` | `graph::detail::NumberInText` | fonction |
| `graph::NkDegrouper` | `graph::NkUngroup` | fonction |
| `graph::NkGrouper` | `graph::NkGroup` | fonction |
| `graph::NkPoseInstance` | `graph::NkPlaceInstance` | fonction |
| `textures::HauteurDe` | `textures::HeightOf` | fonction |
| `textures::NkTexAffiche` | `textures::NkTexDisplay` | fonction |
| `textures::NkTexAgentConsigne` | `textures::NkTexAgentInstruction` | fonction |
| `textures::NkTexAppelsDuTexte` | `textures::NkTexCallsOfText` | fonction |
| `textures::NkTexBorner` | `textures::NkTexClamp` | fonction |
| `textures::NkTexBoule` | `textures::NkTexSphere` | fonction |
| `textures::NkTexCalqueGenreNom` | `textures::NkTexLayerCategoryName` | fonction |
| `textures::NkTexCanal` | `textures::NkTexChannel` | fonction |
| `textures::NkTexCanalDe` | `textures::NkTexChannelOf` | fonction |
| `textures::NkTexCatalogueTexte` | `textures::NkTexCatalogText` | fonction |
| `textures::NkTexCommentCestFait` | `textures::NkTexHowItIsMade` | fonction |
| `textures::NkTexCoucheMesures` | `textures::NkTexOverlayMeasures` | fonction |
| `textures::NkTexCoucheMotif` | `textures::NkTexOverlayPattern` | fonction |
| `textures::NkTexCoucheMotifs` | `textures::NkTexOverlayPatterns` | fonction |
| `textures::NkTexCoucheTexte` | `textures::NkTexOverlayText` | fonction |
| `textures::NkTexDepuisSRGB` | `textures::NkTexFromSRGB` | fonction |
| `textures::NkTexDireChangement` | `textures::NkTexTellChange` | fonction |
| `textures::NkTexDireMesures` | `textures::NkTexTellMeasures` | fonction |
| `textures::NkTexEcart` | `textures::NkTexDiff` | fonction |
| `textures::NkTexEcrireCouleur` | `textures::NkTexWriteColor` | fonction |
| `textures::NkTexEcrireNombre` | `textures::NkTexWriteNumber` | fonction |
| `textures::NkTexEcrirePNG` | `textures::NkTexWritePNG` | fonction |
| `textures::NkTexEcrirePrises` | `textures::NkTexWriteSockets` | fonction |
| `textures::NkTexEstNombre` | `textures::NkTexIsNumber` | fonction |
| `textures::NkTexFamilleDe` | `textures::NkTexFamilyOf` | fonction |
| `textures::NkTexFamilleNom` | `textures::NkTexFamilyName` | fonction |
| `textures::NkTexFiche` | `textures::NkTexKindSheet` | fonction |
| `textures::NkTexHauteurBloc` | `textures::NkTexBlockHeight` | fonction |
| `textures::NkTexHauteurNoeud` | `textures::NkTexNodeHeight` | fonction |
| `textures::NkTexIACompose` | `textures::NkTexAICompose` | fonction |
| `textures::NkTexIAConseils` | `textures::NkTexAISuggestions` | fonction |
| `textures::NkTexIAConsigne` | `textures::NkTexAIInstruction` | fonction |
| `textures::NkTexIADecrire` | `textures::NkTexAIDescribe` | fonction |
| `textures::NkTexIAImpossible` | `textures::NkTexAIImpossible` | fonction |
| `textures::NkTexIAInconnus` | `textures::NkTexAIUnknownWords` | fonction |
| `textures::NkTexIALire` | `textures::NkTexAIParseAnswer` | fonction |
| `textures::NkTexIALirePhrase` | `textures::NkTexAIReadSentence` | fonction |
| `textures::NkTexIAMotConnu` | `textures::NkTexAIKnownWord` | fonction |
| `textures::NkTexIAMotVide` | `textures::NkTexAIEmptyWord` | fonction |
| `textures::NkTexIARaconter` | `textures::NkTexAINarrate` | fonction |
| `textures::NkTexImageNoeud` | `textures::NkTexImageNode` | fonction |
| `textures::NkTexJouerEcart` | `textures::NkTexApplyDiff` | fonction |
| `textures::NkTexLireCouleur` | `textures::NkTexReadColor` | fonction |
| `textures::NkTexLireExposes` | `textures::NkTexReadExposed` | fonction |
| `textures::NkTexLireNombre` | `textures::NkTexReadNumber` | fonction |
| `textures::NkTexLirePile` | `textures::NkTexReadStack` | fonction |
| `textures::NkTexLirePrises` | `textures::NkTexReadSockets` | fonction |
| `textures::NkTexLireRampe` | `textures::NkTexReadRamp` | fonction |
| `textures::NkTexMasqueTexte` | `textures::NkTexMaskText` | fonction |
| `textures::NkTexMesurer` | `textures::NkTexMeasure` | fonction |
| `textures::NkTexModeleAt` | `textures::NkTexPresetAt` | fonction |
| `textures::NkTexModeleCount` | `textures::NkTexPresetCount` | fonction |
| `textures::NkTexModeleProche` | `textures::NkTexNearestPreset` | fonction |
| `textures::NkTexMutationAtelier` | `textures::NkTexMutationWorkshop` | fonction |
| `textures::NkTexMutationChantier` | `textures::NkTexMutationJob` | fonction |
| `textures::NkTexMutationEcart` | `textures::NkTexMutationDiff` | fonction |
| `textures::NkTexMutationIA` | `textures::NkTexMutationAI` | fonction |
| `textures::NkTexMutationIASansRetour` | `textures::NkTexMutationAINoFeedback` | fonction |
| `textures::NkTexMutationNonPeriodique` | `textures::NkTexMutationNonPeriodic` | fonction |
| `textures::NkTexMutationPile` | `textures::NkTexMutationStack` | fonction |
| `textures::NkTexMutationPrises` | `textures::NkTexMutationSockets` | fonction |
| `textures::NkTexMutationRefusAvale` | `textures::NkTexMutationSwallowedRefusal` | fonction |
| `textures::NkTexMutationSansPlafond` | `textures::NkTexMutationNoCap` | fonction |
| `textures::NkTexNatureAt` | `textures::NkTexKindAt` | fonction |
| `textures::NkTexNatureCount` | `textures::NkTexKindCount` | fonction |
| `textures::NkTexNatureExemple` | `textures::NkTexKindExample` | fonction |
| `textures::NkTexNoeudsBase` | `textures::NkTexBaseNodes` | fonction |
| `textures::NkTexNoeudsBruits` | `textures::NkTexNoiseNodes` | fonction |
| `textures::NkTexNoeudsCouleur` | `textures::NkTexColorNodes` | fonction |
| `textures::NkTexNoeudsDeformer` | `textures::NkTexDeformNodes` | fonction |
| `textures::NkTexNoeudsFormes` | `textures::NkTexShapeNodes` | fonction |
| `textures::NkTexNoeudsMelange` | `textures::NkTexBlendNodes` | fonction |
| `textures::NkTexNoeudsRelief` | `textures::NkTexReliefNodes` | fonction |
| `textures::NkTexNomCouleur` | `textures::NkTexColorName` | fonction |
| `textures::NkTexNormalise` | `textures::NkTexNormalize` | fonction |
| `textures::NkTexOutilAt` | `textures::NkTexToolAt` | fonction |
| `textures::NkTexOutilCount` | `textures::NkTexToolCount` | fonction |
| `textures::NkTexPas` | `textures::NkTexStepSize` | fonction |
| `textures::NkTexPetitModele` | `textures::NkTexSmallModel` | fonction |
| `textures::NkTexPileFiltres` | `textures::NkTexStackFilters` | fonction |
| `textures::NkTexPileMain::Copier` | `textures::NkTexStackEditor::CopyNodes` | fonction |
| `textures::NkTexPileMain::Fils` | `textures::NkTexStackEditor::Child` | fonction |
| `textures::NkTexPileMain::Melanges` | `textures::NkTexStackEditor::Blends` | fonction |
| `textures::NkTexPileTexte` | `textures::NkTexStackText` | fonction |
| `textures::NkTexPlageImage` | `textures::NkTexImageRange` | fonction |
| `textures::NkTexPlanche` | `textures::NkTexSheet` | fonction |
| `textures::NkTexPlat` | `textures::NkTexFlat` | fonction |
| `textures::NkTexPoserImageNoeud` | `textures::NkTexPlaceImageNode` | fonction |
| `textures::NkTexPrincipaux` | `textures::NkTexMainOnes` | fonction |
| `textures::NkTexPrisesSourdes` | `textures::NkTexDeafSockets` | fonction |
| `textures::NkTexRaccord` | `textures::NkTexSeam` | fonction |
| `textures::NkTexRefaireTexte` | `textures::NkTexRemakeText` | fonction |
| `textures::NkTexReglagesVus` | `textures::NkTexSeenSettings` | fonction |
| `textures::NkTexReparerJson` | `textures::NkTexRepairJson` | fonction |
| `textures::NkTexRepete` | `textures::NkTexRepeat` | fonction |
| `textures::NkTexTeinter` | `textures::NkTexTint` | fonction |
| `textures::NkTexTrouveCalque` | `textures::NkTexFindLayer` | fonction |
| `textures::NkTexTrouveModele` | `textures::NkTexFindPreset` | fonction |
| `textures::NkTexTrouveNature` | `textures::NkTexFindKind` | fonction |
| `textures::NkTexTrouveOutil` | `textures::NkTexFindTool` | fonction |
| `textures::NkTexUnite` | `textures::NkTexUnit` | fonction |
| `textures::NkTexVerbe` | `textures::NkTexVerb` | fonction |
| `textures::NkTexVersSRGB` | `textures::NkTexToSRGB` | fonction |
| `textures::texcalcul::Absolu` | `textures::texcompute::Absolute` | fonction |
| `textures::texcalcul::Alea` | `textures::texcompute::Random` | fonction |
| `textures::texcalcul::Borne` | `textures::texcompute::Clamp` | fonction |
| `textures::texcalcul::Est` | `textures::texcompute::Equals` | fonction |
| `textures::texcalcul::FlouGris` | `textures::texcompute::BlurGray` | fonction |
| `textures::texcalcul::Hache` | `textures::texcompute::Hash` | fonction |
| `textures::texcalcul::Lignes` | `textures::texcompute::ParallelRows` | fonction |
| `textures::texcalcul::Lisse` | `textures::texcompute::Smooth` | fonction |
| `textures::texcalcul::Marche` | `textures::texcompute::SmoothStep` | fonction |
| `textures::texcalcul::Melange` | `textures::texcompute::Blend` | fonction |
| `textures::texcalcul::ModVrai` | `textures::texcompute::PositiveMod` | fonction |
| `textures::texcalcul::ParPixel` | `textures::texcompute::ForEachPixel` | fonction |
| `textures::texcalcul::ParPixelComme` | `textures::texcompute::ForEachPixelLike` | fonction |
| `textures::texcalcul::ParPixelGris` | `textures::texcompute::ForEachPixelGray` | fonction |
| `textures::texcalcul::Pentes` | `textures::texcompute::GradientNoise` | fonction |
| `textures::texcalcul::Plancher` | `textures::texcompute::Floor` | fonction |
| `textures::texcalcul::PoidsCourants` | `textures::texcompute::CurrentWeights` | fonction |
| `textures::texcalcul::PoserPoids` | `textures::texcompute::SetWeights` | fonction |
| `textures::texcalcul::Valeur` | `textures::texcompute::ValueNoise` | fonction |
| `graph::NkNodeGraph::NomQualifieValide` | `graph::NkNodeGraph::IsValidQualifiedName` | méthode |
| `graph::NkNodeGraph::SepareNomQualifie` | `graph::NkNodeGraph::SplitQualifiedName` | méthode |
| `graph::NkNodeGraph::TrouveLien` | `graph::NkNodeGraph::FindLink` | méthode |
| `textures::NkTexAgent::Arreter` | `textures::NkTexAgent::Stop` | méthode |
| `textures::NkTexAgent::Attendre` | `textures::NkTexAgent::Wait` | méthode |
| `textures::NkTexAgent::Avancer` | `textures::NkTexAgent::Advance` | méthode |
| `textures::NkTexAgent::Changements` | `textures::NkTexAgent::Changes` | méthode |
| `textures::NkTexAgent::DecrireEtat` | `textures::NkTexAgent::DescribeState` | méthode |
| `textures::NkTexAgent::Demander` | `textures::NkTexAgent::Ask` | méthode |
| `textures::NkTexAgent::Demandes` | `textures::NkTexAgent::Requests` | méthode |
| `textures::NkTexAgent::Dire` | `textures::NkTexAgent::Say` | méthode |
| `textures::NkTexAgent::Echouer` | `textures::NkTexAgent::Fail` | méthode |
| `textures::NkTexAgent::Etapes` | `textures::NkTexAgent::Steps` | méthode |
| `textures::NkTexAgent::Etat` | `textures::NkTexAgent::State` | méthode |
| `textures::NkTexAgent::Executer` | `textures::NkTexAgent::Execute` | méthode |
| `textures::NkTexAgent::Finir` | `textures::NkTexAgent::Finish` | méthode |
| `textures::NkTexAgent::Oublier` | `textures::NkTexAgent::Forget` | méthode |
| `textures::NkTexAgent::Phrase` | `textures::NkTexAgent::Sentence` | méthode |
| `textures::NkTexAgent::Ranger` | `textures::NkTexAgent::Arrange` | méthode |
| `textures::NkTexAgent::Recevoir` | `textures::NkTexAgent::Receive` | méthode |
| `textures::NkTexAgent::Refus` | `textures::NkTexAgent::Refusal` | méthode |
| `textures::NkTexAgent::Reponse` | `textures::NkTexAgent::Answer` | méthode |
| `textures::NkTexAgent::Reprendre` | `textures::NkTexAgent::Resume` | méthode |
| `textures::NkTexAgent::Terminer` | `textures::NkTexAgent::Terminate` | méthode |
| `textures::NkTexAgent::Tours` | `textures::NkTexAgent::Turns` | méthode |
| `textures::NkTexAgentFil::Arreter` | `textures::NkTexAgentThread::Stop` | méthode |
| `textures::NkTexAgentFil::Avancer` | `textures::NkTexAgentThread::Advance` | méthode |
| `textures::NkTexAgentFil::Demander` | `textures::NkTexAgentThread::Ask` | méthode |
| `textures::NkTexAgentFil::Lancer` | `textures::NkTexAgentThread::Run` | méthode |
| `textures::NkTexAgentFil::Natifs` | `textures::NkTexAgentThread::Native` | méthode |
| `textures::NkTexAgentFil::Occupe` | `textures::NkTexAgentThread::Busy` | méthode |
| `textures::NkTexAgentFil::Requete` | `textures::NkTexAgentThread::Query` | méthode |
| `textures::NkTexAgentFil::TexteEnCours` | `textures::NkTexAgentThread::TextInProgress` | méthode |
| `textures::NkTexArguments::Lire` | `textures::NkTexArguments::Read` | méthode |
| `textures::NkTexArguments::Texte` | `textures::NkTexArguments::Text` | méthode |
| `textures::NkTexArguments::Trouve` | `textures::NkTexArguments::Find` | méthode |
| `textures::NkTexArguments::Valeur` | `textures::NkTexArguments::Value` | méthode |
| `textures::NkTexAtelier::AEnregistrer` | `textures::NkTexWorkshop::NeedsSave` | méthode |
| `textures::NkTexAtelier::Annuler` | `textures::NkTexWorkshop::Undo` | méthode |
| `textures::NkTexAtelier::Choisir` | `textures::NkTexWorkshop::ChoosePreset` | méthode |
| `textures::NkTexAtelier::Couleurs` | `textures::NkTexWorkshop::Colors` | méthode |
| `textures::NkTexAtelier::Demander` | `textures::NkTexWorkshop::Ask` | méthode |
| `textures::NkTexAtelier::Dire` | `textures::NkTexWorkshop::Say` | méthode |
| `textures::NkTexAtelier::EnAttente` | `textures::NkTexWorkshop::IsWaiting` | méthode |
| `textures::NkTexAtelier::EnGeste` | `textures::NkTexWorkshop::IsInGesture` | méthode |
| `textures::NkTexAtelier::Enregistrer` | `textures::NkTexWorkshop::Save` | méthode |
| `textures::NkTexAtelier::Exporter` | `textures::NkTexWorkshop::ExportToFolder` | méthode |
| `textures::NkTexAtelier::Fermer` | `textures::NkTexWorkshop::Close` | méthode |
| `textures::NkTexAtelier::Jouer` | `textures::NkTexWorkshop::Apply` | méthode |
| `textures::NkTexAtelier::JouerToile` | `textures::NkTexWorkshop::ApplyCanvas` | méthode |
| `textures::NkTexAtelier::Lacher` | `textures::NkTexWorkshop::Release` | méthode |
| `textures::NkTexAtelier::Ouvrir` | `textures::NkTexWorkshop::Open` | méthode |
| `textures::NkTexAtelier::PoserCouleur` | `textures::NkTexWorkshop::SetColor` | méthode |
| `textures::NkTexAtelier::Prendre` | `textures::NkTexWorkshop::TakeProposal` | méthode |
| `textures::NkTexAtelier::Regler` | `textures::NkTexWorkshop::Adjust` | méthode |
| `textures::NkTexAtelier::Renoncer` | `textures::NkTexWorkshop::Abandon` | méthode |
| `textures::NkTexAtelier::Repondre` | `textures::NkTexWorkshop::ReceiveAnswer` | méthode |
| `textures::NkTexAtelier::Retablir` | `textures::NkTexWorkshop::Redo` | méthode |
| `textures::NkTexAtelier::Saisir` | `textures::NkTexWorkshop::Grab` | méthode |
| `textures::NkTexAtelier::SansModele` | `textures::NkTexWorkshop::SolveWithoutModel` | méthode |
| `textures::NkTexAtelier::Suivre` | `textures::NkTexWorkshop::SyncCanvas` | méthode |
| `textures::NkTexAtelier::Vierge` | `textures::NkTexWorkshop::NewBlank` | méthode |
| `textures::NkTexCalcul::Calculer` | `textures::NkTexEvaluator::Compute` | méthode |
| `textures::NkTexCalcul::DerniersCalcules` | `textures::NkTexEvaluator::LastComputed` | méthode |
| `textures::NkTexCalcul::DerniersRepris` | `textures::NkTexEvaluator::LastReused` | méthode |
| `textures::NkTexCalcul::ImageDe` | `textures::NkTexEvaluator::ImageOf` | méthode |
| `textures::NkTexCalcul::Oublier` | `textures::NkTexEvaluator::Forget` | méthode |
| `textures::NkTexDocument::AjouterNoeud` | `textures::NkTexDocument::AddNode` | méthode |
| `textures::NkTexDocument::Annuler` | `textures::NkTexDocument::Undo` | méthode |
| `textures::NkTexDocument::Calculer` | `textures::NkTexDocument::Compute` | méthode |
| `textures::NkTexDocument::ChantierAgit` | `textures::NkTexDocument::SetJobActing` | méthode |
| `textures::NkTexDocument::Couche` | `textures::NkTexDocument::Overlay` | méthode |
| `textures::NkTexDocument::Desserrer` | `textures::NkTexDocument::SpreadOut` | méthode |
| `textures::NkTexDocument::Ecrire` | `textures::NkTexDocument::Write` | méthode |
| `textures::NkTexDocument::Empiler` | `textures::NkTexDocument::Push` | méthode |
| `textures::NkTexDocument::EnChantier` | `textures::NkTexDocument::InJob` | méthode |
| `textures::NkTexDocument::Executer` | `textures::NkTexDocument::Execute` | méthode |
| `textures::NkTexDocument::ExecuterTexte` | `textures::NkTexDocument::ExecuteText` | méthode |
| `textures::NkTexDocument::Exiger` | `textures::NkTexDocument::Require` | méthode |
| `textures::NkTexDocument::Exporter` | `textures::NkTexDocument::ExportToFolder` | méthode |
| `textures::NkTexDocument::FermerChantier` | `textures::NkTexDocument::CloseJob` | méthode |
| `textures::NkTexDocument::FermerLot` | `textures::NkTexDocument::CloseBatch` | méthode |
| `textures::NkTexDocument::Graphe` | `textures::NkTexDocument::Graph` | méthode |
| `textures::NkTexDocument::Lire` | `textures::NkTexDocument::Read` | méthode |
| `textures::NkTexDocument::Mesurer` | `textures::NkTexDocument::Measure` | méthode |
| `textures::NkTexDocument::Mots::Lire` | `textures::NkTexDocument::Words::Read` | méthode |
| `textures::NkTexDocument::Mots::Nu` | `textures::NkTexDocument::Words::Bare` | méthode |
| `textures::NkTexDocument::NbAnnuler` | `textures::NkTexDocument::UndoCount` | méthode |
| `textures::NkTexDocument::NbRetablir` | `textures::NkTexDocument::RedoCount` | méthode |
| `textures::NkTexDocument::NoeudCouleur` | `textures::NkTexDocument::ColorNode` | méthode |
| `textures::NkTexDocument::Nouveau` | `textures::NkTexDocument::New` | méthode |
| `textures::NkTexDocument::Numeroter` | `textures::NkTexDocument::Number` | méthode |
| `textures::NkTexDocument::OuvrirChantier` | `textures::NkTexDocument::OpenJob` | méthode |
| `textures::NkTexDocument::OuvrirLot` | `textures::NkTexDocument::OpenBatch` | méthode |
| `textures::NkTexDocument::OuvrirPrise` | `textures::NkTexDocument::OpenSocket` | méthode |
| `textures::NkTexDocument::PoserPrises` | `textures::NkTexDocument::SetSockets` | méthode |
| `textures::NkTexDocument::PoserReglage` | `textures::NkTexDocument::SetSetting` | méthode |
| `textures::NkTexDocument::Ranger` | `textures::NkTexDocument::Arrange` | méthode |
| `textures::NkTexDocument::RangerNeufs` | `textures::NkTexDocument::ArrangeNew` | méthode |
| `textures::NkTexDocument::Recoudre` | `textures::NkTexDocument::Restitch` | méthode |
| `textures::NkTexDocument::Relier` | `textures::NkTexDocument::Link` | méthode |
| `textures::NkTexDocument::Reprendre` | `textures::NkTexDocument::TakeState` | méthode |
| `textures::NkTexDocument::Retablir` | `textures::NkTexDocument::Redo` | méthode |
| `textures::NkTexDocument::Taille` | `textures::NkTexDocument::Size` | méthode |
| `textures::NkTexDocument::Titre` | `textures::NkTexDocument::Title` | méthode |
| `textures::NkTexDocument::Trouve` | `textures::NkTexDocument::FindNode` | méthode |
| `textures::NkTexDocument::Tuile` | `textures::NkTexDocument::Tile` | méthode |
| `textures::NkTexDocument::Variante` | `textures::NkTexDocument::Variant` | méthode |
| `textures::NkTexDocument::Verbe` | `textures::NkTexDocument::Verb` | méthode |
| `textures::NkTexFabrique::Arreter` | `textures::NkTexRenderWorker::Stop` | méthode |
| `textures::NkTexFabrique::Bibliotheque` | `textures::NkTexRenderWorker::LibraryThumbnails` | méthode |
| `textures::NkTexFabrique::Catalogue` | `textures::NkTexRenderWorker::CatalogThumbnails` | méthode |
| `textures::NkTexFabrique::Demander` | `textures::NkTexRenderWorker::Request` | méthode |
| `textures::NkTexFabrique::Demarrer` | `textures::NkTexRenderWorker::Start` | méthode |
| `textures::NkTexFabrique::Occupee` | `textures::NkTexRenderWorker::Busy` | méthode |
| `textures::NkTexFabrique::Recevoir` | `textures::NkTexRenderWorker::Receive` | méthode |
| `textures::NkTexFabrique::RecevoirModele` | `textures::NkTexRenderWorker::ReceivePreset` | méthode |
| `textures::NkTexFabrique::RecevoirNature` | `textures::NkTexRenderWorker::ReceiveKind` | méthode |
| `textures::NkTexFabrique::Tourner` | `textures::NkTexRenderWorker::RunLoop` | méthode |
| `textures::NkTexFabrique::Vignettes` | `textures::NkTexRenderWorker::SetThumbnailSize` | méthode |
| `textures::NkTexIASession::Commandes` | `textures::NkTexAISession::Commands` | méthode |
| `textures::NkTexIASession::Commencer` | `textures::NkTexAISession::Begin` | méthode |
| `textures::NkTexIASession::Completer` | `textures::NkTexAISession::Complete` | méthode |
| `textures::NkTexIASession::Conclure` | `textures::NkTexAISession::Conclude` | méthode |
| `textures::NkTexIASession::Defauts` | `textures::NkTexAISession::Issues` | méthode |
| `textures::NkTexIASession::Dire` | `textures::NkTexAISession::Say` | méthode |
| `textures::NkTexIASession::Interroge` | `textures::NkTexAISession::AsksQuestion` | méthode |
| `textures::NkTexIASession::Paroles` | `textures::NkTexAISession::Speech` | méthode |
| `textures::NkTexIASession::Poser` | `textures::NkTexAISession::Apply` | méthode |
| `textures::NkTexIASession::Propositions` | `textures::NkTexAISession::Proposals` | méthode |
| `textures::NkTexIASession::Recevoir` | `textures::NkTexAISession::Receive` | méthode |
| `textures::NkTexIASession::Rejouer` | `textures::NkTexAISession::Replay` | méthode |
| `textures::NkTexIASession::Reponses` | `textures::NkTexAISession::AnswerCount` | méthode |
| `textures::NkTexIASession::Verifier` | `textures::NkTexAISession::Check` | méthode |
| `textures::NkTexImage::Canal` | `textures::NkTexImage::Channel` | méthode |
| `textures::NkTexImage::Creer` | `textures::NkTexImage::Create` | méthode |
| `textures::NkTexImage::Gris` | `textures::NkTexImage::Gray` | méthode |
| `textures::NkTexImage::Valide` | `textures::NkTexImage::Valid` | méthode |
| `textures::NkTexNature::TrouveEntree` | `textures::NkTexKind::FindInput` | méthode |
| `textures::NkTexNature::TrouveReglage` | `textures::NkTexKind::FindSetting` | méthode |
| `textures::NkTexNature::TrouveSortie` | `textures::NkTexKind::FindOutput` | méthode |
| `textures::NkTexOutillage::Ajouter` | `textures::NkTexTooling::Add` | méthode |
| `textures::NkTexOutillage::Appeler` | `textures::NkTexTooling::Call` | méthode |
| `textures::NkTexOutillage::Calculer` | `textures::NkTexTooling::Compute` | méthode |
| `textures::NkTexOutillage::Commencer` | `textures::NkTexTooling::Begin` | méthode |
| `textures::NkTexOutillage::Comparer` | `textures::NkTexTooling::Compare` | méthode |
| `textures::NkTexOutillage::Conclure` | `textures::NkTexTooling::Conclude` | méthode |
| `textures::NkTexOutillage::Geste` | `textures::NkTexTooling::Gesture` | méthode |
| `textures::NkTexOutillage::Interdit` | `textures::NkTexTooling::Forbidden` | méthode |
| `textures::NkTexOutillage::Jouer` | `textures::NkTexTooling::Apply` | méthode |
| `textures::NkTexOutillage::Problemes` | `textures::NkTexTooling::Problems` | méthode |
| `textures::NkTexOutillage::Refuser` | `textures::NkTexTooling::Reject` | méthode |
| `textures::NkTexOutillage::Regarder` | `textures::NkTexTooling::Look` | méthode |
| `textures::NkTexOutillage::Tout` | `textures::NkTexTooling::All` | méthode |
| `textures::NkTexOutillage::Variantes` | `textures::NkTexTooling::Variants` | méthode |
| `textures::NkTexOutillage::VoirGraphe` | `textures::NkTexTooling::ViewGraph` | méthode |
| `textures::NkTexPileMain::Adopter` | `textures::NkTexStackEditor::Adopt` | méthode |
| `textures::NkTexPileMain::Ajouter` | `textures::NkTexStackEditor::Add` | méthode |
| `textures::NkTexPileMain::Bout` | `textures::NkTexStackEditor::Tip` | méthode |
| `textures::NkTexPileMain::Canal` | `textures::NkTexStackEditor::Channel` | méthode |
| `textures::NkTexPileMain::Cartes` | `textures::NkTexStackEditor::Maps` | méthode |
| `textures::NkTexPileMain::Classer` | `textures::NkTexStackEditor::Classify` | méthode |
| `textures::NkTexPileMain::Copie` | `textures::NkTexStackEditor::Copy` | méthode |
| `textures::NkTexPileMain::Couper` | `textures::NkTexStackEditor::Cut` | méthode |
| `textures::NkTexPileMain::Deplacer` | `textures::NkTexStackEditor::Move` | méthode |
| `textures::NkTexPileMain::Dessous` | `textures::NkTexStackEditor::Below` | méthode |
| `textures::NkTexPileMain::Dupliquer` | `textures::NkTexStackEditor::Duplicate` | méthode |
| `textures::NkTexPileMain::Ecrire` | `textures::NkTexStackEditor::Write` | méthode |
| `textures::NkTexPileMain::Grouper` | `textures::NkTexStackEditor::Group` | méthode |
| `textures::NkTexPileMain::GrouperNes` | `textures::NkTexStackEditor::GroupNes` | méthode |
| `textures::NkTexPileMain::Jouer` | `textures::NkTexStackEditor::Apply` | méthode |
| `textures::NkTexPileMain::Libre` | `textures::NkTexStackEditor::Free` | méthode |
| `textures::NkTexPileMain::Masquer` | `textures::NkTexStackEditor::Hide` | méthode |
| `textures::NkTexPileMain::Menage` | `textures::NkTexStackEditor::Cleanup` | méthode |
| `textures::NkTexPileMain::Neuf` | `textures::NkTexStackEditor::New` | méthode |
| `textures::NkTexPileMain::Nombre` | `textures::NkTexStackEditor::Number` | méthode |
| `textures::NkTexPileMain::Non` | `textures::NkTexStackEditor::Not` | méthode |
| `textures::NkTexPileMain::Oui` | `textures::NkTexStackEditor::Yes` | méthode |
| `textures::NkTexPileMain::PoserMatiere` | `textures::NkTexStackEditor::PlaceMaterial` | méthode |
| `textures::NkTexPileMain::Pris` | `textures::NkTexStackEditor::Taken` | méthode |
| `textures::NkTexPileMain::Racine` | `textures::NkTexStackEditor::Root` | méthode |
| `textures::NkTexPileMain::Ranger` | `textures::NkTexStackEditor::Reorder` | méthode |
| `textures::NkTexPileMain::Regler` | `textures::NkTexStackEditor::Adjust` | méthode |
| `textures::NkTexPileMain::ReglerDossier` | `textures::NkTexStackEditor::AdjustFolder` | méthode |
| `textures::NkTexPileMain::Relire` | `textures::NkTexStackEditor::Reload` | méthode |
| `textures::NkTexPileMain::Renommer` | `textures::NkTexStackEditor::Rename` | méthode |
| `textures::NkTexPileMain::Retirer` | `textures::NkTexStackEditor::Remove` | méthode |
| `textures::NkTexPileMain::TitreLibre` | `textures::NkTexStackEditor::TitleFree` | méthode |
| `textures::NkTexPileMain::Viser` | `textures::NkTexStackEditor::Aim` | méthode |
| `textures::NkTexPixels::De` | `textures::NkTexPixels::From` | méthode |
| `textures::texcalcul::Vue::Au` | `textures::texcompute::View::At` | méthode |
| `textures::texcalcul::Vue::AuPlus` | `textures::texcompute::View::MaxAt` | méthode |
| `textures::texcalcul::Vue::Canal` | `textures::texcompute::View::Channel` | méthode |
| `textures::texcalcul::Vue::Canaux` | `textures::texcompute::View::Channels` | méthode |
| `textures::texcalcul::Vue::Entier` | `textures::texcompute::View::Integer` | méthode |
| `textures::texcalcul::Vue::Graine` | `textures::texcompute::View::Seed` | méthode |
| `textures::texcalcul::Vue::Gris` | `textures::texcompute::View::Gray` | méthode |
| `textures::texcalcul::Vue::Lire` | `textures::texcompute::View::Read` | méthode |
| `textures::texcalcul::Vue::LireGris` | `textures::texcompute::View::ReadGray` | méthode |
| `graph::detail::GroupCorresp::apres` | `graph::detail::GroupMatch::after` | champ |
| `graph::detail::GroupCorresp::avant` | `graph::detail::GroupMatch::before` | champ |
| `graph::detail::GroupCroisement::prise` | `graph::detail::GroupCrossing::socket` | champ |
| `graph::detail::GroupPrise::rang` | `graph::detail::GroupSocket::rank` | champ |
| `graph::NkNodeGraph::TypeDef::aEmpreinte` | `graph::NkNodeGraph::TypeDef::aFingerprint` | champ |
| `graph::NkNodeGraph::TypeDef::empreinte` | `graph::NkNodeGraph::TypeDef::fingerprint` | champ |
| `textures::NkTexAgent::contexte` | `textures::NkTexAgent::context` | champ |
| `textures::NkTexAgent::Fait::cle` | `textures::NkTexAgent::Done::key` | champ |
| `textures::NkTexAgent::Fait::fois` | `textures::NkTexAgent::Done::times` | champ |
| `textures::NkTexAgent::mBilan` | `textures::NkTexAgent::mReport` | champ |
| `textures::NkTexAgent::mCourant` | `textures::NkTexAgent::mCurrent` | champ |
| `textures::NkTexAgent::mDeRien` | `textures::NkTexAgent::mOfNothing` | champ |
| `textures::NkTexAgent::mEffet` | `textures::NkTexAgent::mEffect` | champ |
| `textures::NkTexAgent::mEnCalcul` | `textures::NkTexAgent::mInCalc` | champ |
| `textures::NkTexAgent::mEtapes` | `textures::NkTexAgent::mSteps` | champ |
| `textures::NkTexAgent::mEtat` | `textures::NkTexAgent::mState` | champ |
| `textures::NkTexAgent::mFaits` | `textures::NkTexAgent::mDone` | champ |
| `textures::NkTexAgent::mFil` | `textures::NkTexAgent::mThread` | champ |
| `textures::NkTexAgent::mFini` | `textures::NkTexAgent::mFinished` | champ |
| `textures::NkTexAgent::mNatifs` | `textures::NkTexAgent::mNative` | champ |
| `textures::NkTexAgent::mPerime` | `textures::NkTexAgent::mStale` | champ |
| `textures::NkTexAgent::mPhrase` | `textures::NkTexAgent::mSentence` | champ |
| `textures::NkTexAgent::mRang` | `textures::NkTexAgent::mRank` | champ |
| `textures::NkTexAgent::mRelance` | `textures::NkTexAgent::mRelaunch` | champ |
| `textures::NkTexAgent::mReponse` | `textures::NkTexAgent::mAnswer` | champ |
| `textures::NkTexAgent::mTourneEnRond` | `textures::NkTexAgent::mRotateInRound` | champ |
| `textures::NkTexAgent::mTours` | `textures::NkTexAgent::mTurns` | champ |
| `textures::NkTexAgent::mVersionSienne` | `textures::NkTexAgent::mVersionOwn` | champ |
| `textures::NkTexAgent::outils` | `textures::NkTexAgent::tools` | champ |
| `textures::NkTexAgent::reduit` | `textures::NkTexAgent::reduced` | champ |
| `textures::NkTexAgent::surPlace` | `textures::NkTexAgent::inPlace` | champ |
| `textures::NkTexAgent::Tour::phrase` | `textures::NkTexAgent::Turn::sentence` | champ |
| `textures::NkTexAgent::Tour::reponse` | `textures::NkTexAgent::Turn::answer` | champ |
| `textures::NkTexAgent::toursMax` | `textures::NkTexAgent::turnsMax` | champ |
| `textures::NkTexAgentFil::cle` | `textures::NkTexAgentThread::key` | champ |
| `textures::NkTexAgentFil::fenetreMax` | `textures::NkTexAgentThread::windowMax` | champ |
| `textures::NkTexAgentFil::jetonsEntree` | `textures::NkTexAgentThread::tokensInput` | champ |
| `textures::NkTexAgentFil::jetonsSortie` | `textures::NkTexAgentThread::tokensOutput` | champ |
| `textures::NkTexAgentFil::mEnvoi` | `textures::NkTexAgentThread::mSend` | champ |
| `textures::NkTexAgentFil::mModeleTexte` | `textures::NkTexAgentThread::mModelText` | champ |
| `textures::NkTexAgentFil::mNatifs` | `textures::NkTexAgentThread::mNative` | champ |
| `textures::NkTexAgentFil::mTexte` | `textures::NkTexAgentThread::mText` | champ |
| `textures::NkTexAgentFil::outilsModele` | `textures::NkTexAgentThread::toolsModel` | champ |
| `textures::NkTexAgentFil::reglages` | `textures::NkTexAgentThread::settings` | champ |
| `textures::NkTexAgentFil::secondes` | `textures::NkTexAgentThread::seconds` | champ |
| `textures::NkTexAgentMessage::appels` | `textures::NkTexAgentMessage::calls` | champ |
| `textures::NkTexAgentMessage::idAppel` | `textures::NkTexAgentMessage::idCall` | champ |
| `textures::NkTexAgentMessage::nomOutil` | `textures::NkTexAgentMessage::nameTool` | champ |
| `textures::NkTexAgentMessage::texte` | `textures::NkTexAgentMessage::text` | champ |
| `textures::NkTexAppel::nom` | `textures::NkTexCall::name` | champ |
| `textures::NkTexAtelier::chemin` | `textures::NkTexWorkshop::path` | champ |
| `textures::NkTexAtelier::mAttend` | `textures::NkTexWorkshop::mWait` | champ |
| `textures::NkTexAtelier::mGeste` | `textures::NkTexWorkshop::mGesture` | champ |
| `textures::NkTexAtelier::mIA` | `textures::NkTexWorkshop::mAI` | champ |
| `textures::NkTexAtelier::mPhrase` | `textures::NkTexWorkshop::mSentence` | champ |
| `textures::NkTexAtelier::mVersionFichier` | `textures::NkTexWorkshop::mVersionFile` | champ |
| `textures::NkTexAtelier::ouvert` | `textures::NkTexWorkshop::open` | champ |
| `textures::NkTexAtelier::propositions` | `textures::NkTexWorkshop::proposals` | champ |
| `textures::NkTexAtelier::refus` | `textures::NkTexWorkshop::refusal` | champ |
| `textures::NkTexAtelier::toile` | `textures::NkTexWorkshop::canvas` | champ |
| `textures::NkTexCalcul::Case::cle` | `textures::NkTexEvaluator::Cell::key` | champ |
| `textures::NkTexCalcul::Case::vu` | `textures::NkTexEvaluator::Cell::seen` | champ |
| `textures::NkTexCalcul::mCalcules` | `textures::NkTexEvaluator::mComputed` | champ |
| `textures::NkTexCalcul::mCases` | `textures::NkTexEvaluator::mCells` | champ |
| `textures::NkTexCalcul::mRepris` | `textures::NkTexEvaluator::mReused` | champ |
| `textures::NkTexCalcul::tuileM` | `textures::NkTexEvaluator::tileM` | champ |
| `textures::NkTexCalque::canaux` | `textures::NkTexLayer::channels` | champ |
| `textures::NkTexCalque::contenu` | `textures::NkTexLayer::content` | champ |
| `textures::NkTexCalque::dossier` | `textures::NkTexLayer::folder` | champ |
| `textures::NkTexCalque::dossierOpacite` | `textures::NkTexLayer::folderOpacity` | champ |
| `textures::NkTexCalque::dossierVisible` | `textures::NkTexLayer::folderVisible` | champ |
| `textures::NkTexCalque::echelle` | `textures::NkTexLayer::scale` | champ |
| `textures::NkTexCalque::genre` | `textures::NkTexLayer::category` | champ |
| `textures::NkTexCalque::graine` | `textures::NkTexLayer::seed` | champ |
| `textures::NkTexCalque::masque` | `textures::NkTexLayer::mask` | champ |
| `textures::NkTexCalque::motif` | `textures::NkTexLayer::pattern` | champ |
| `textures::NkTexCalque::noeuds` | `textures::NkTexLayer::nodes` | champ |
| `textures::NkTexCalque::nom` | `textures::NkTexLayer::name` | champ |
| `textures::NkTexCalque::opacite` | `textures::NkTexLayer::opacity` | champ |
| `textures::NkTexCalque::quantite` | `textures::NkTexLayer::quantity` | champ |
| `textures::NkTexCalque::rang` | `textures::NkTexLayer::rank` | champ |
| `textures::NkTexCalque::uni` | `textures::NkTexLayer::plain` | champ |
| `textures::NkTexCalqueCanal::actif` | `textures::NkTexLayerChannel::active` | champ |
| `textures::NkTexCalqueCanal::noeud` | `textures::NkTexLayerChannel::node` | champ |
| `textures::NkTexCalqueCanal::opacite` | `textures::NkTexLayerChannel::opacity` | champ |
| `textures::NkTexCartes::couleur` | `textures::NkTexMaps::color` | champ |
| `textures::NkTexCartes::hauteur` | `textures::NkTexMaps::height` | champ |
| `textures::NkTexCartes::normale` | `textures::NkTexMaps::normal` | champ |
| `textures::NkTexCartes::opacite` | `textures::NkTexMaps::opacity` | champ |
| `textures::NkTexCouche::aCouleur` | `textures::NkTexOverlay::aColor` | champ |
| `textures::NkTexCouche::couleur` | `textures::NkTexOverlay::color` | champ |
| `textures::NkTexCouche::echelle` | `textures::NkTexOverlay::scale` | champ |
| `textures::NkTexCouche::graine` | `textures::NkTexOverlay::seed` | champ |
| `textures::NkTexCouche::matiere` | `textures::NkTexOverlay::material` | champ |
| `textures::NkTexCouche::motif` | `textures::NkTexOverlay::pattern` | champ |
| `textures::NkTexCouche::nom` | `textures::NkTexOverlay::name` | champ |
| `textures::NkTexCouche::opacite` | `textures::NkTexOverlay::opacity` | champ |
| `textures::NkTexCouche::quantite` | `textures::NkTexOverlay::quantity` | champ |
| `textures::NkTexCouche::rugosite` | `textures::NkTexOverlay::roughness` | champ |
| `textures::NkTexDocument::calcul` | `textures::NkTexDocument::evaluator` | champ |
| `textures::NkTexDocument::Etat::chantier` | `textures::NkTexDocument::State::job` | champ |
| `textures::NkTexDocument::Etat::numero` | `textures::NkTexDocument::State::number` | champ |
| `textures::NkTexDocument::Etat::taille` | `textures::NkTexDocument::State::size` | champ |
| `textures::NkTexDocument::Etat::titre` | `textures::NkTexDocument::State::title` | champ |
| `textures::NkTexDocument::Etat::tuile` | `textures::NkTexDocument::State::tile` | champ |
| `textures::NkTexDocument::Export::cuit` | `textures::NkTexDocument::Export::baked` | champ |
| `textures::NkTexDocument::Export::reponse` | `textures::NkTexDocument::Export::answer` | champ |
| `textures::NkTexDocument::Export::taille` | `textures::NkTexDocument::Export::size` | champ |
| `textures::NkTexDocument::exporte` | `textures::NkTexDocument::exported` | champ |
| `textures::NkTexDocument::hote` | `textures::NkTexDocument::host` | champ |
| `textures::NkTexDocument::mAgit` | `textures::NkTexDocument::mActs` | champ |
| `textures::NkTexDocument::mAvantLot` | `textures::NkTexDocument::mBeforeBatch` | champ |
| `textures::NkTexDocument::mChantier` | `textures::NkTexDocument::mJob` | champ |
| `textures::NkTexDocument::mChantiers` | `textures::NkTexDocument::mJobs` | champ |
| `textures::NkTexDocument::mDebut` | `textures::NkTexDocument::mStart` | champ |
| `textures::NkTexDocument::mFutur` | `textures::NkTexDocument::mFuture` | champ |
| `textures::NkTexDocument::mLot` | `textures::NkTexDocument::mBatch` | champ |
| `textures::NkTexDocument::mLotChange` | `textures::NkTexDocument::mBatchChange` | champ |
| `textures::NkTexDocument::mNumero` | `textures::NkTexDocument::mNumber` | champ |
| `textures::NkTexDocument::Mots::cle` | `textures::NkTexDocument::Words::key` | champ |
| `textures::NkTexDocument::Mots::nu` | `textures::NkTexDocument::Words::bare` | champ |
| `textures::NkTexDocument::Mots::valeur` | `textures::NkTexDocument::Words::value` | champ |
| `textures::NkTexDocument::mPasse` | `textures::NkTexDocument::mPass` | champ |
| `textures::NkTexDocument::mRelit` | `textures::NkTexDocument::mReload` | champ |
| `textures::NkTexEffet::ligne` | `textures::NkTexEffect::line` | champ |
| `textures::NkTexEffet::motif` | `textures::NkTexEffect::pattern` | champ |
| `textures::NkTexEffet::texte` | `textures::NkTexEffect::text` | champ |
| `textures::NkTexEtape::ligne` | `textures::NkTexStep::line` | champ |
| `textures::NkTexEtape::outil` | `textures::NkTexStep::tool` | champ |
| `textures::NkTexEtape::refus` | `textures::NkTexStep::refusal` | champ |
| `textures::NkTexEtape::resultat` | `textures::NkTexStep::result` | champ |
| `textures::NkTexExpose::noeud` | `textures::NkTexExpose::node` | champ |
| `textures::NkTexExpose::nom` | `textures::NkTexExpose::name` | champ |
| `textures::NkTexExpose::reglage` | `textures::NkTexExpose::setting` | champ |
| `textures::NkTexFabrique::mCoteModeles` | `textures::NkTexRenderWorker::mSideModels` | champ |
| `textures::NkTexFabrique::mCoteNatures` | `textures::NkTexRenderWorker::mSideKinds` | champ |
| `textures::NkTexFabrique::mFil` | `textures::NkTexRenderWorker::mThread` | champ |
| `textures::NkTexFabrique::mFin` | `textures::NkTexRenderWorker::mEnd` | champ |
| `textures::NkTexFabrique::mGrand` | `textures::NkTexRenderWorker::mBig` | champ |
| `textures::NkTexFabrique::mGraphe` | `textures::NkTexRenderWorker::mGraph` | champ |
| `textures::NkTexFabrique::mLance` | `textures::NkTexRenderWorker::mRun` | champ |
| `textures::NkTexFabrique::mModele` | `textures::NkTexRenderWorker::mModel` | champ |
| `textures::NkTexFabrique::mModeles` | `textures::NkTexRenderWorker::mModels` | champ |
| `textures::NkTexFabrique::mModelesRendus` | `textures::NkTexRenderWorker::mModelsRendered` | champ |
| `textures::NkTexFabrique::mNature` | `textures::NkTexRenderWorker::mKind` | champ |
| `textures::NkTexFabrique::mNatures` | `textures::NkTexRenderWorker::mKinds` | champ |
| `textures::NkTexFabrique::mNaturesRendues` | `textures::NkTexRenderWorker::mKindsRendered` | champ |
| `textures::NkTexFabrique::mOccupe` | `textures::NkTexRenderWorker::mBusy` | champ |
| `textures::NkTexFabrique::mPetit` | `textures::NkTexRenderWorker::mSmall` | champ |
| `textures::NkTexFabrique::mPrets` | `textures::NkTexRenderWorker::mReady` | champ |
| `textures::NkTexFabrique::mPris` | `textures::NkTexRenderWorker::mTaken` | champ |
| `textures::NkTexFabrique::mReveil` | `textures::NkTexRenderWorker::mWake` | champ |
| `textures::NkTexFabrique::mTour` | `textures::NkTexRenderWorker::mTurn` | champ |
| `textures::NkTexFabrique::mTuile` | `textures::NkTexRenderWorker::mTile` | champ |
| `textures::NkTexFabrique::mVerrou` | `textures::NkTexRenderWorker::mLock` | champ |
| `textures::NkTexFabrique::mVoir` | `textures::NkTexRenderWorker::mView` | champ |
| `textures::NkTexFabrique::mVoulue` | `textures::NkTexRenderWorker::mWanted` | champ |
| `textures::NkTexFabrique::tailleFine` | `textures::NkTexRenderWorker::sizeFine` | champ |
| `textures::NkTexFabrique::tailleVignette` | `textures::NkTexRenderWorker::sizeThumbnail` | champ |
| `textures::NkTexHote::Appliquer` | `textures::NkTexHost::Apply` | champ |
| `textures::NkTexHote::donnees` | `textures::NkTexHost::data` | champ |
| `textures::NkTexIAMessage::texte` | `textures::NkTexAIMessage::text` | champ |
| `textures::NkTexIASession::autoriseFichiers` | `textures::NkTexAISession::allowedFiles` | champ |
| `textures::NkTexIASession::mAjoutees` | `textures::NkTexAISession::mAdded` | champ |
| `textures::NkTexIASession::mApproche` | `textures::NkTexAISession::mApproach` | champ |
| `textures::NkTexIASession::mAvant` | `textures::NkTexAISession::mBefore` | champ |
| `textures::NkTexIASession::mDefauts` | `textures::NkTexAISession::mIssues` | champ |
| `textures::NkTexIASession::mDemande` | `textures::NkTexAISession::mRequest` | champ |
| `textures::NkTexIASession::mDepart` | `textures::NkTexAISession::mStart` | champ |
| `textures::NkTexIASession::mDit` | `textures::NkTexAISession::mSaid` | champ |
| `textures::NkTexIASession::mEfface` | `textures::NkTexAISession::mErase` | champ |
| `textures::NkTexIASession::mEssai` | `textures::NkTexAISession::mTrial` | champ |
| `textures::NkTexIASession::mFaites` | `textures::NkTexAISession::mDone` | champ |
| `textures::NkTexIASession::mInterroge` | `textures::NkTexAISession::mQuery` | champ |
| `textures::NkTexIASession::mPhrase` | `textures::NkTexAISession::mSentence` | champ |
| `textures::NkTexIASession::mPropositions` | `textures::NkTexAISession::mProposals` | champ |
| `textures::NkTexIASession::mRecours` | `textures::NkTexAISession::mFallback` | champ |
| `textures::NkTexIASession::mReponses` | `textures::NkTexAISession::mAnswers` | champ |
| `textures::NkTexIASession::mTenus` | `textures::NkTexAISession::mHeld` | champ |
| `textures::NkTexIASession::prudent` | `textures::NkTexAISession::careful` | champ |
| `textures::NkTexIASession::reponsesMax` | `textures::NkTexAISession::answersMax` | champ |
| `textures::NkTexImage::canaux` | `textures::NkTexImage::channels` | champ |
| `textures::NkTexMesures::clarte` | `textures::NkTexMeasures::brightness` | champ |
| `textures::NkTexMesures::contraste` | `textures::NkTexMeasures::contrast` | champ |
| `textures::NkTexMesures::couleurs` | `textures::NkTexMeasures::colors` | champ |
| `textures::NkTexMesures::motifsX` | `textures::NkTexMeasures::patternsX` | champ |
| `textures::NkTexMesures::motifsY` | `textures::NkTexMeasures::patternsY` | champ |
| `textures::NkTexMesures::moyen` | `textures::NkTexMeasures::average` | champ |
| `textures::NkTexMesures::pente` | `textures::NkTexMeasures::slope` | champ |
| `textures::NkTexMesures::raccord` | `textures::NkTexMeasures::seam` | champ |
| `textures::NkTexMesures::rugosite` | `textures::NkTexMeasures::roughness` | champ |
| `textures::NkTexMesures::rugositeEcart` | `textures::NkTexMeasures::roughnessDiff` | champ |
| `textures::NkTexModele::cle` | `textures::NkTexPreset::key` | champ |
| `textures::NkTexModele::motsCles` | `textures::NkTexPreset::wordsKeys` | champ |
| `textures::NkTexModele::texte` | `textures::NkTexPreset::text` | champ |
| `textures::NkTexModele::titre` | `textures::NkTexPreset::title` | champ |
| `textures::NkTexNature::aide` | `textures::NkTexKind::help` | champ |
| `textures::NkTexNature::calcul` | `textures::NkTexKind::calc` | champ |
| `textures::NkTexNature::categorie` | `textures::NkTexKind::category` | champ |
| `textures::NkTexNature::cle` | `textures::NkTexKind::key` | champ |
| `textures::NkTexNature::entrees` | `textures::NkTexKind::inputs` | champ |
| `textures::NkTexNature::nEntrees` | `textures::NkTexKind::nInputs` | champ |
| `textures::NkTexNature::nReglages` | `textures::NkTexKind::nSettings` | champ |
| `textures::NkTexNature::nSorties` | `textures::NkTexKind::nOutputs` | champ |
| `textures::NkTexNature::parElement` | `textures::NkTexKind::byElement` | champ |
| `textures::NkTexNature::reglages` | `textures::NkTexKind::settings` | champ |
| `textures::NkTexNature::sorties` | `textures::NkTexKind::outputs` | champ |
| `textures::NkTexNature::synonymes` | `textures::NkTexKind::synonyms` | champ |
| `textures::NkTexNature::temps` | `textures::NkTexKind::time` | champ |
| `textures::NkTexNature::titre` | `textures::NkTexKind::title` | champ |
| `textures::NkTexOutil::essentiel` | `textures::NkTexTool::essential` | champ |
| `textures::NkTexOutil::exemple` | `textures::NkTexTool::example` | champ |
| `textures::NkTexOutil::nom` | `textures::NkTexTool::name` | champ |
| `textures::NkTexOutillage::hote` | `textures::NkTexTooling::host` | champ |
| `textures::NkTexOutillage::mDebut` | `textures::NkTexTooling::mStart` | champ |
| `textures::NkTexOutillage::mDossier` | `textures::NkTexTooling::mFolder` | champ |
| `textures::NkTexOutillage::mEcrit` | `textures::NkTexTooling::mWritten` | champ |
| `textures::NkTexOutillage::mErreur` | `textures::NkTexTooling::mError` | champ |
| `textures::NkTexOutillage::mExporte` | `textures::NkTexTooling::mExport` | champ |
| `textures::NkTexOutillage::mGenre` | `textures::NkTexTooling::mCategory` | champ |
| `textures::NkTexOutillage::mGeste` | `textures::NkTexTooling::mGesture` | champ |
| `textures::NkTexOutillage::mMemoire` | `textures::NkTexTooling::mMemory` | champ |
| `textures::NkTexOutillage::mMesuresNoeud` | `textures::NkTexTooling::mMeasuresNode` | champ |
| `textures::NkTexOutillage::mMesuresVues` | `textures::NkTexTooling::mMeasuresViews` | champ |
| `textures::NkTexOutillage::mNoeud` | `textures::NkTexTooling::mNode` | champ |
| `textures::NkTexOutillage::mNoeudVu` | `textures::NkTexTooling::mNodeSeen` | champ |
| `textures::NkTexOutillage::mObjet` | `textures::NkTexTooling::mObject` | champ |
| `textures::NkTexOutillage::mTaille` | `textures::NkTexTooling::mSize` | champ |
| `textures::NkTexOutillage::mTexteCopie` | `textures::NkTexTooling::mTextCopy` | champ |
| `textures::NkTexOutillage::mTuileDebut` | `textures::NkTexTooling::mTileStart` | champ |
| `textures::NkTexOutillage::mVersionCopie` | `textures::NkTexTooling::mVersionCopy` | champ |
| `textures::NkTexOutillage::mVersionDebut` | `textures::NkTexTooling::mVersionStart` | champ |
| `textures::NkTexOutillage::mVersionEnCours` | `textures::NkTexTooling::mVersionInProgress` | champ |
| `textures::NkTexOutillage::mVersionVue` | `textures::NkTexTooling::mVersionView` | champ |
| `textures::NkTexOutillage::mVu` | `textures::NkTexTooling::mSeen` | champ |
| `textures::NkTexOutillage::mVues` | `textures::NkTexTooling::mViews` | champ |
| `textures::NkTexOutillage::parole` | `textures::NkTexTooling::speech` | champ |
| `textures::NkTexOutillage::Vue::cartes` | `textures::NkTexTooling::View::maps` | champ |
| `textures::NkTexOutillage::Vue::erreur` | `textures::NkTexTooling::View::error` | champ |
| `textures::NkTexOutillage::Vue::graphe` | `textures::NkTexTooling::View::graph` | champ |
| `textures::NkTexOutillage::Vue::mesures` | `textures::NkTexTooling::View::measures` | champ |
| `textures::NkTexOutillage::Vue::titre` | `textures::NkTexTooling::View::title` | champ |
| `textures::NkTexOutillage::Vue::tuile` | `textures::NkTexTooling::View::tile` | champ |
| `textures::NkTexOutilsHote::Cuire` | `textures::NkTexToolsHost::Bake` | champ |
| `textures::NkTexOutilsHote::donnees` | `textures::NkTexToolsHost::data` | champ |
| `textures::NkTexOutilsHote::Dossier` | `textures::NkTexToolsHost::Folder` | champ |
| `textures::NkTexOutilsHote::Enregistrer` | `textures::NkTexToolsHost::Save` | champ |
| `textures::NkTexOutilsHote::Exporter` | `textures::NkTexToolsHost::ExportToFolder` | champ |
| `textures::NkTexPileMain::mDe` | `textures::NkTexStackEditor::mOf` | champ |
| `textures::NkTexPileMain::mVers` | `textures::NkTexStackEditor::mTo` | champ |
| `textures::NkTexPrise::couleur` | `textures::NkTexSocket::color` | champ |
| `textures::NkTexPrise::defaut` | `textures::NkTexSocket::fallback` | champ |
| `textures::NkTexPrise::facultative` | `textures::NkTexSocket::optional` | champ |
| `textures::NkTexPrise::nom` | `textures::NkTexSocket::name` | champ |
| `textures::NkTexPriseImage::blanc` | `textures::NkTexSocketImage::white` | champ |
| `textures::NkTexPriseImage::noir` | `textures::NkTexSocketImage::black` | champ |
| `textures::NkTexPriseImage::reglage` | `textures::NkTexSocketImage::setting` | champ |
| `textures::NkTexProposition::commandes` | `textures::NkTexProposal::commands` | champ |
| `textures::NkTexProposition::titre` | `textures::NkTexProposal::title` | champ |
| `textures::NkTexReglage::aide` | `textures::NkTexSetting::help` | champ |
| `textures::NkTexReglage::calque` | `textures::NkTexSetting::layer` | champ |
| `textures::NkTexReglage::defaut` | `textures::NkTexSetting::fallback` | champ |
| `textures::NkTexReglage::genre` | `textures::NkTexSetting::category` | champ |
| `textures::NkTexReglage::maxi` | `textures::NkTexSetting::maximum` | champ |
| `textures::NkTexReglage::mini` | `textures::NkTexSetting::minimum` | champ |
| `textures::NkTexReglage::nom` | `textures::NkTexSetting::name` | champ |
| `textures::NkTexReglage::texte` | `textures::NkTexSetting::text` | champ |
| `textures::NkTexRendu::cartes` | `textures::NkTexRenderResult::maps` | champ |
| `textures::NkTexRendu::erreur` | `textures::NkTexRenderResult::error` | champ |
| `textures::NkTexRendu::esquisse` | `textures::NkTexRenderResult::sketch` | champ |
| `textures::NkTexRendu::objet` | `textures::NkTexRenderResult::object` | champ |
| `textures::NkTexRendu::plat` | `textures::NkTexRenderResult::flat` | champ |
| `textures::NkTexRendu::repete` | `textures::NkTexRenderResult::repeat` | champ |
| `textures::NkTexRendu::vignettes` | `textures::NkTexRenderResult::thumbnails` | champ |
| `textures::NkTexRendu::voir` | `textures::NkTexRenderResult::view` | champ |
| `textures::NkTexVignette::noeud` | `textures::NkTexThumbnail::node` | champ |
| `textures::NkTexVoir::carte` | `textures::NkTexView::map` | champ |
| `textures::NkTexVoir::noeud` | `textures::NkTexView::node` | champ |
| `textures::texcalcul::SansMasque::avant` | `textures::texcompute::WithoutMask::before` | champ |
| `textures::texcalcul::Vue::defCouleur` | `textures::texcompute::View::defColor` | champ |
| `textures::texcalcul::Vue::pblanc` | `textures::texcompute::View::pwhite` | champ |
| `textures::texcalcul::Vue::pnoir` | `textures::texcompute::View::pblack` | champ |
| `textures::texcalcul::Vue::taille` | `textures::texcompute::View::size` | champ |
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

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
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
