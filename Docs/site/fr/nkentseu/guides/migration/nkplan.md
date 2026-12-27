---
titre: Migration de NKPlan : anciens et nouveaux noms
resume: Les anciens noms de NKPlan et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkplan
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `plan::feuille` | `plan::sheet` | espace de noms |
| `plan::feuille::Feuille` | `plan::sheet::Sheet` | structure |
| `plan::NkPlanBatiment` | `plan::NkPlanBuilding` | structure |
| `plan::NkPlanBoite` | `plan::NkPlanBox` | structure |
| `plan::NkPlanCote` | `plan::NkPlanDimension` | structure |
| `plan::NkPlanCotePoly` | `plan::NkPlanPolySide` | structure |
| `plan::NkPlanEcart` | `plan::NkPlanDeviation` | structure |
| `plan::NkPlanEmpriseBatiment` | `plan::NkPlanBuildingFootprint` | structure |
| `plan::NkPlanErreur` | `plan::NkPlanError` | structure |
| `plan::NkPlanFenetre` | `plan::NkPlanWindow` | structure |
| `plan::NkPlanForme` | `plan::NkPlanShape` | structure |
| `plan::NkPlanHauteurMur` | `plan::NkPlanWallHeight` | structure |
| `plan::NkPlanMaquette` | `plan::NkPlanModel` | structure |
| `plan::NkPlanMeuble` | `plan::NkPlanFurnitureItem` | structure |
| `plan::NkPlanMurDeduit` | `plan::NkPlanDerivedWall` | structure |
| `plan::NkPlanNiveau` | `plan::NkPlanLevel` | structure |
| `plan::NkPlanOuvertureCourbe` | `plan::NkPlanCurvedOpening` | structure |
| `plan::NkPlanPaire` | `plan::NkPlanPair` | structure |
| `plan::NkPlanPiece` | `plan::NkPlanRoom` | structure |
| `plan::NkPlanPlein` | `plan::NkPlanSolidWall` | structure |
| `plan::NkPlanPorte` | `plan::NkPlanDoor` | structure |
| `plan::NkPlanSolide` | `plan::NkPlanSolid` | structure |
| `plan::NkPlanSommet3` | `plan::NkPlanVertex3` | structure |
| `plan::NkPlanValeur` | `plan::NkPlanValue` | structure |
| `plan::NkPlanGenreBoite` | `plan::NkPlanBoxKind` | énumération |
| `plan::NkPlanGenreForme` | `plan::NkPlanShapeKind` | énumération |
| `plan::NkPlanGenreMur` | `plan::NkPlanWallKind` | énumération |
| `plan::NkPlanSens` | `plan::NkPlanOrientation` | énumération |
| `plan::NkPlanGenreBoite::NK_AUTOUR_OUVERTURE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Around_Opening` | valeur d'énumération |
| `plan::NkPlanGenreBoite::NK_COLONNE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Column` | valeur d'énumération |
| `plan::NkPlanGenreBoite::NK_MARCHE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Step` | valeur d'énumération |
| `plan::NkPlanGenreBoite::NK_MENUISERIE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Joinery` | valeur d'énumération |
| `plan::NkPlanGenreBoite::NK_MUR` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Wall` | valeur d'énumération |
| `plan::NkPlanGenreBoite::NK_MURET` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Low_Wall` | valeur d'énumération |
| `plan::NkPlanGenreBoite::NK_PLAFOND` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Ceiling` | valeur d'énumération |
| `plan::NkPlanGenreBoite::NK_SOL` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Floor` | valeur d'énumération |
| `plan::NkPlanGenreBoite::NK_TOITURE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Roofing` | valeur d'énumération |
| `plan::NkPlanGenreBoite::NK_VITRAGE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing` | valeur d'énumération |
| `plan::NkPlanGenreForme::NK_COLONNE` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Column` | valeur d'énumération |
| `plan::NkPlanGenreForme::NK_COUPOLE` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Dome` | valeur d'énumération |
| `plan::NkPlanGenreForme::NK_ESCALIER_TOURNANT` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair` | valeur d'énumération |
| `plan::NkPlanGenreForme::NK_MUR_ARC` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall` | valeur d'énumération |
| `plan::NkPlanGenreForme::NK_SALLE_CERCLE` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Round_Hall` | valeur d'énumération |
| `plan::NkPlanGenreForme::NK_SALLE_POLY` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall` | valeur d'énumération |
| `plan::NkPlanGenreForme::NK_TOIT_DEUX_PANS` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof` | valeur d'énumération |
| `plan::NkPlanGenreForme::NK_TOIT_QUATRE_PANS` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof` | valeur d'énumération |
| `plan::NkPlanGenreForme::NK_TOIT_VOUTE` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof` | valeur d'énumération |
| `plan::NkPlanGenreMur::NK_EXT` | `plan::NkPlanWallKind::NK_PlanWallKind_Exterior` | valeur d'énumération |
| `plan::NkPlanGenreMur::NK_INT` | `plan::NkPlanWallKind::NK_PlanWallKind_Interior` | valeur d'énumération |
| `plan::NkPlanGenreMur::NK_MURET` | `plan::NkPlanWallKind::NK_PlanWallKind_Low_Wall` | valeur d'énumération |
| `plan::NkPlanMutation::NK_AUCUNE` | `plan::NkPlanMutation::NK_PlanMutation_None` | valeur d'énumération |
| `plan::NkPlanMutation::NK_CLOISON_COMME_MUR` | `plan::NkPlanMutation::NK_PlanMutation_Partition_As_Wall` | valeur d'énumération |
| `plan::NkPlanMutation::NK_DESSIN_COTES_SERREES` | `plan::NkPlanMutation::NK_PlanMutation_Drawing_Tight_Dimensions` | valeur d'énumération |
| `plan::NkPlanMutation::NK_DESSIN_MEUBLES_SANS_GARDE` | `plan::NkPlanMutation::NK_PlanMutation_Drawing_Unguarded_Furniture` | valeur d'énumération |
| `plan::NkPlanMutation::NK_DESSIN_SANS_LOGEMENT` | `plan::NkPlanMutation::NK_PlanMutation_Drawing_Without_Dwelling` | valeur d'énumération |
| `plan::NkPlanMutation::NK_DESSIN_SURFACE_BRUTE` | `plan::NkPlanMutation::NK_PlanMutation_Drawing_Gross_Area` | valeur d'énumération |
| `plan::NkPlanMutation::NK_ECRIVAIN_OUBLIE_SENS` | `plan::NkPlanMutation::NK_PlanMutation_Writer_Forgets_Direction` | valeur d'énumération |
| `plan::NkPlanMutation::NK_ELEVATION_FACE_INVERSEE` | `plan::NkPlanMutation::NK_PlanMutation_Elevation_Inverted_Face` | valeur d'énumération |
| `plan::NkPlanMutation::NK_ELEVATION_HAUTEUR_FIXE` | `plan::NkPlanMutation::NK_PlanMutation_Elevation_Fixed_Height` | valeur d'énumération |
| `plan::NkPlanMutation::NK_ELEVATION_SANS_OCCULTATION` | `plan::NkPlanMutation::NK_PlanMutation_Elevation_Without_Occlusion` | valeur d'énumération |
| `plan::NkPlanMutation::NK_ESCALIER_MONTE_IGNORE` | `plan::NkPlanMutation::NK_PlanMutation_Stair_Rise_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_ACROTERE_ABSENT` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Parapet_Missing` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_ACROTERE_LIGNE_IGNOREE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Parapet_Line_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_ARC_SANS_OUVERTURE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Arc_Without_Opening` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_CERCLE_DIAMETRE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Circle_Diameter` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_COLONNE_CARREE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Square_Column` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_COUPE_IGNOREE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Section_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_COUPOLE_APLATIE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Flattened_Dome` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_ECRIVAIN_OUBLIE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Writer_Forgets` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_EMPRISE_AXE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Footprint_Axis` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_ESCALIER_SENS_IGNORE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Stair_Direction_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_FACADE_IGNOREE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Facade_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_GARDE_CORPS_ABSENT` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Railing_Missing` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_GARDE_CORPS_SUR_AXE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Railing_On_Axis` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_MARCHES_ABSENTES` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Steps_Missing` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_MASSE_ABSENTE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Site_Plan_Missing` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_PIGNON_TUILE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Tiled_Gable` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_PLAN_IGNORE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Plan_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_POLY_SANS_OUVERTURE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Poly_Without_Opening` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_POLY_SANS_RETRAIT` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Poly_Without_Inset` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_QUATRE_PANS_EN_DEUX` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Hip_Roof_As_Gable` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_RECUL_ENGLOBANT` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Setback_Bounding` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_RUE_COTE_IGNORE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Street_Side_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_SOLIDES_RETOURNES` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Flipped_Solids` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_SPHERE_APLATIE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Flattened_Sphere` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_TOIT_PENTE_IGNOREE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Roof_Pitch_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_TOIT_PLEIN` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Roof_Solid` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_TRAIT_COUPE_ABSENT` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Section_Line_Missing` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_TRAIT_COUPE_DEMI` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Section_Line_Half` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_TREMIE_ABSENTE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Stairwell_Missing` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_VOUTE_APLATIE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Flattened_Vault` | valeur d'énumération |
| `plan::NkPlanMutation::NK_FORME_VOUTE_SANS_TYMPAN` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Vault_Without_Tympanum` | valeur d'énumération |
| `plan::NkPlanMutation::NK_HAUTEUR_MUR_IGNOREE` | `plan::NkPlanMutation::NK_PlanMutation_Wall_Height_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_LECTEUR_LAXISTE` | `plan::NkPlanMutation::NK_PlanMutation_Lax_Reader` | valeur d'énumération |
| `plan::NkPlanMutation::NK_LOGEMENTS_IGNORES` | `plan::NkPlanMutation::NK_PlanMutation_Dwellings_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_MAQUETTE_ETAGES_SANS_OUVERTURE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Storeys_Without_Openings` | valeur d'énumération |
| `plan::NkPlanMutation::NK_MAQUETTE_FACE_MANQUANTE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Missing_Face` | valeur d'énumération |
| `plan::NkPlanMutation::NK_MAQUETTE_MATIERE_UNIQUE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Single_Material` | valeur d'énumération |
| `plan::NkPlanMutation::NK_MAQUETTE_OUVERTURE_PLEINE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Openings_Filled` | valeur d'énumération |
| `plan::NkPlanMutation::NK_MAQUETTE_RAINURE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Groove` | valeur d'énumération |
| `plan::NkPlanMutation::NK_MAQUETTE_SANS_NORMALES` | `plan::NkPlanMutation::NK_PlanMutation_Model_Without_Normals` | valeur d'énumération |
| `plan::NkPlanMutation::NK_MAQUETTE_SANS_VITRAGE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Without_Glazing` | valeur d'énumération |
| `plan::NkPlanMutation::NK_MAQUETTE_TOIT_DERNIER_SEUL` | `plan::NkPlanMutation::NK_PlanMutation_Model_Roof_Last_Only` | valeur d'énumération |
| `plan::NkPlanMutation::NK_MURS_NON_DEDUITS` | `plan::NkPlanMutation::NK_PlanMutation_Walls_Not_Subtracted` | valeur d'énumération |
| `plan::NkPlanMutation::NK_OUVERTS_IGNORES` | `plan::NkPlanMutation::NK_PlanMutation_Open_Types_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_REGLES_MUETTES` | `plan::NkPlanMutation::NK_PlanMutation_Silent_Rules` | valeur d'énumération |
| `plan::NkPlanMutation::NK_SANS_MUR_IGNORE` | `plan::NkPlanMutation::NK_PlanMutation_No_Wall_Ignored` | valeur d'énumération |
| `plan::NkPlanMutation::NK_TROU_BOITE_UNIQUE` | `plan::NkPlanMutation::NK_PlanMutation_Hole_Single_Box` | valeur d'énumération |
| `plan::NkPlanMutation::NK_USAGES_NAIFS` | `plan::NkPlanMutation::NK_PlanMutation_Naive_Uses` | valeur d'énumération |
| `plan::NkPlanSens::NK_H` | `plan::NkPlanOrientation::NK_PlanOrientation_H` | valeur d'énumération |
| `plan::NkPlanSens::NK_V` | `plan::NkPlanOrientation::NK_PlanOrientation_V` | valeur d'énumération |
| `plan::feuille::Boite` | `plan::sheet::Box` | fonction |
| `plan::feuille::CadreEtCartouche` | `plan::sheet::FrameAndTitleBlock` | fonction |
| `plan::feuille::Dans` | `plan::sheet::In` | fonction |
| `plan::feuille::DivArr` | `plan::sheet::DivRound` | fonction |
| `plan::feuille::Ent` | `plan::sheet::IntText` | fonction |
| `plan::feuille::EtendueForme` | `plan::sheet::ShapeExtent` | fonction |
| `plan::feuille::Lignes` | `plan::sheet::Lines` | fonction |
| `plan::feuille::M2Attribut` | `plan::sheet::M2Attribute` | fonction |
| `plan::feuille::Metres` | `plan::sheet::Meters` | fonction |
| `plan::feuille::SurUneLigne` | `plan::sheet::SingleLine` | fonction |
| `plan::feuille::Trier` | `plan::sheet::Sort` | fonction |
| `plan::feuille::UsageDe` | `plan::sheet::UsageOf` | fonction |
| `plan::NkPlanAireDemi` | `plan::NkPlanAreaHalfUnits` | fonction |
| `plan::NkPlanAireMoins` | `plan::NkPlanAreaMinus` | fonction |
| `plan::NkPlanAireUnionDemi` | `plan::NkPlanUnionAreaHalfUnits` | fonction |
| `plan::NkPlanArrondi` | `plan::NkPlanRound` | fonction |
| `plan::NkPlanCotePoint` | `plan::NkPlanSidePoint` | fonction |
| `plan::NkPlanEchelleNiveau` | `plan::NkPlanLevelScale` | fonction |
| `plan::NkPlanEcrire` | `plan::NkPlanWrite` | fonction |
| `plan::NkPlanEcrireFichier` | `plan::NkPlanWriteFile` | fonction |
| `plan::NkPlanEgaux` | `plan::NkPlanEqual` | fonction |
| `plan::NkPlanEmprises` | `plan::NkPlanFootprints` | fonction |
| `plan::NkPlanFormeContour` | `plan::NkPlanShapeOutline` | fonction |
| `plan::NkPlanFormeEpaisseur` | `plan::NkPlanShapeThickness` | fonction |
| `plan::NkPlanFormeIndex` | `plan::NkPlanShapeIndex` | fonction |
| `plan::NkPlanFormeRayon` | `plan::NkPlanShapeRadius` | fonction |
| `plan::NkPlanFormeSol` | `plan::NkPlanShapeFloor` | fonction |
| `plan::NkPlanHtmlDossier` | `plan::NkPlanHtmlDrawingSet` | fonction |
| `plan::NkPlanLire` | `plan::NkPlanRead` | fonction |
| `plan::NkPlanLireFichier` | `plan::NkPlanReadFile` | fonction |
| `plan::NkPlanMaquetteConstruire` | `plan::NkPlanBuildModel` | fonction |
| `plan::NkPlanMaquetteMtl` | `plan::NkPlanModelMtl` | fonction |
| `plan::NkPlanMaquetteObj` | `plan::NkPlanModelObj` | fonction |
| `plan::NkPlanMaquetteVues` | `plan::NkPlanModelViews` | fonction |
| `plan::NkPlanMarchesDroites` | `plan::NkPlanStraightStairSteps` | fonction |
| `plan::NkPlanMeublesDe` | `plan::NkPlanFurnitureOf` | fonction |
| `plan::NkPlanMurs` | `plan::NkPlanWalls` | fonction |
| `plan::NkPlanMutationActive` | `plan::NkPlanActiveMutation` | fonction |
| `plan::NkPlanNombreLire` | `plan::NkPlanParseNumber` | fonction |
| `plan::NkPlanNombreTexte` | `plan::NkPlanNumberText` | fonction |
| `plan::NkPlanOuvertureBornes` | `plan::NkPlanOpeningBounds` | fonction |
| `plan::NkPlanPieceIndex` | `plan::NkPlanRoomIndex` | fonction |
| `plan::NkPlanPlansDeCoupe` | `plan::NkPlanSectionPlanes` | fonction |
| `plan::NkPlanPolyCote` | `plan::NkPlanPolySideAt` | fonction |
| `plan::NkPlanQuartsFr` | `plan::NkPlanQuartersFr` | fonction |
| `plan::NkPlanQuartsTexte` | `plan::NkPlanQuartersText` | fonction |
| `plan::NkPlanRacine` | `plan::NkPlanSqrt` | fonction |
| `plan::NkPlanRegle` | `plan::NkPlanRule` | fonction |
| `plan::NkPlanSvgCoupes` | `plan::NkPlanSvgSections` | fonction |
| `plan::NkPlanSvgMasse` | `plan::NkPlanSvgSitePlan` | fonction |
| `plan::NkPlanSvgNiveau` | `plan::NkPlanSvgLevel` | fonction |
| `plan::NkPlanSvgNiveauCoupes` | `plan::NkPlanSvgLevelWithSections` | fonction |
| `plan::NkPlanTypeOuvert` | `plan::NkPlanIsOpenType` | fonction |
| `plan::NkPlanVerifierPieces` | `plan::NkPlanCheckRooms` | fonction |
| `plan::NkPlanVoleeDroite` | `plan::NkPlanStraightFlight` | fonction |
| `plan::feuille::Feuille::CoteF` | `plan::sheet::Sheet::DimensionF` | méthode |
| `plan::feuille::Feuille::LigneF` | `plan::sheet::Sheet::LineF` | méthode |
| `plan::feuille::Feuille::PolyDemi` | `plan::sheet::Sheet::PolyHalfUnits` | méthode |
| `plan::feuille::Feuille::TexteF` | `plan::sheet::Sheet::TextF` | méthode |
| `plan::feuille::Feuille::ech` | `plan::sheet::Sheet::scale` | champ |
| `plan::feuille::Usage::fond` | `plan::sheet::Usage::background` | champ |
| `plan::feuille::Usage::motif` | `plan::sheet::Usage::pattern` | champ |
| `plan::feuille::Usage::nom` | `plan::sheet::Usage::name` | champ |
| `plan::NkPlanBatiment::aEmprise` | `plan::NkPlanBuilding::hasFootprint` | champ |
| `plan::NkPlanBatiment::emprise` | `plan::NkPlanBuilding::footprint` | champ |
| `plan::NkPlanBatiment::niveaux` | `plan::NkPlanBuilding::levels` | champ |
| `plan::NkPlanBatiment::nom` | `plan::NkPlanBuilding::name` | champ |
| `plan::NkPlanBoite::genre` | `plan::NkPlanBox::kind` | champ |
| `plan::NkPlanBoite::niveau` | `plan::NkPlanBox::level` | champ |
| `plan::NkPlanBoite::objet` | `plan::NkPlanBox::object` | champ |
| `plan::NkPlanCote::decalage` | `plan::NkPlanDimension::offset` | champ |
| `plan::NkPlanCote::texte` | `plan::NkPlanDimension::text` | champ |
| `plan::NkPlanCotePoly::coins` | `plan::NkPlanPolySide::corners` | champ |
| `plan::NkPlanCotePoly::longueur` | `plan::NkPlanPolySide::length` | champ |
| `plan::NkPlanDocument::aAcrotere` | `plan::NkPlanDocument::hasParapet` | champ |
| `plan::NkPlanDocument::acrotere` | `plan::NkPlanDocument::parapetHeight` | champ |
| `plan::NkPlanDocument::aOuverts` | `plan::NkPlanDocument::hasOpenTypes` | champ |
| `plan::NkPlanDocument::aTerrain` | `plan::NkPlanDocument::hasTerrain` | champ |
| `plan::NkPlanDocument::batiments` | `plan::NkPlanDocument::buildings` | champ |
| `plan::NkPlanDocument::besoins` | `plan::NkPlanDocument::needs` | champ |
| `plan::NkPlanDocument::etat` | `plan::NkPlanDocument::status` | champ |
| `plan::NkPlanDocument::murExt` | `plan::NkPlanDocument::exteriorWall` | champ |
| `plan::NkPlanDocument::murInt` | `plan::NkPlanDocument::interiorWall` | champ |
| `plan::NkPlanDocument::ouverts` | `plan::NkPlanDocument::openTypes` | champ |
| `plan::NkPlanDocument::regles` | `plan::NkPlanDocument::rules` | champ |
| `plan::NkPlanDocument::titre` | `plan::NkPlanDocument::title` | champ |
| `plan::NkPlanEcart::phrase` | `plan::NkPlanDeviation::sentence` | champ |
| `plan::NkPlanEcart::regle` | `plan::NkPlanDeviation::rule` | champ |
| `plan::NkPlanEmpriseBatiment::aire` | `plan::NkPlanBuildingFootprint::area` | champ |
| `plan::NkPlanEmpriseBatiment::axe` | `plan::NkPlanBuildingFootprint::axis` | champ |
| `plan::NkPlanEmpriseBatiment::batiment` | `plan::NkPlanBuildingFootprint::building` | champ |
| `plan::NkPlanEmpriseBatiment::nu` | `plan::NkPlanBuildingFootprint::wallFace` | champ |
| `plan::NkPlanErreur::ligne` | `plan::NkPlanError::line` | champ |
| `plan::NkPlanFenetre::allege` | `plan::NkPlanWindow::sill` | champ |
| `plan::NkPlanFenetre::centre` | `plan::NkPlanWindow::center` | champ |
| `plan::NkPlanFenetre::hauteur` | `plan::NkPlanWindow::height` | champ |
| `plan::NkPlanFenetre::largeur` | `plan::NkPlanWindow::width` | champ |
| `plan::NkPlanFenetre::ligne` | `plan::NkPlanWindow::line` | champ |
| `plan::NkPlanFenetre::nom` | `plan::NkPlanWindow::name` | champ |
| `plan::NkPlanFenetre::piece` | `plan::NkPlanWindow::room` | champ |
| `plan::NkPlanFenetre::sens` | `plan::NkPlanWindow::orientation` | champ |
| `plan::NkPlanFenetre::vers` | `plan::NkPlanWindow::toward` | champ |
| `plan::NkPlanForme::debord` | `plan::NkPlanShape::overhang` | champ |
| `plan::NkPlanForme::epaisseur` | `plan::NkPlanShape::thickness` | champ |
| `plan::NkPlanForme::faitage` | `plan::NkPlanShape::ridge` | champ |
| `plan::NkPlanForme::genre` | `plan::NkPlanShape::kind` | champ |
| `plan::NkPlanForme::hauteur` | `plan::NkPlanShape::height` | champ |
| `plan::NkPlanForme::ligne` | `plan::NkPlanShape::line` | champ |
| `plan::NkPlanForme::logement` | `plan::NkPlanShape::dwelling` | champ |
| `plan::NkPlanForme::marches` | `plan::NkPlanShape::steps` | champ |
| `plan::NkPlanForme::matiere` | `plan::NkPlanShape::material` | champ |
| `plan::NkPlanForme::muet` | `plan::NkPlanShape::nameHidden` | champ |
| `plan::NkPlanForme::nom` | `plan::NkPlanShape::name` | champ |
| `plan::NkPlanForme::pente` | `plan::NkPlanShape::pitch` | champ |
| `plan::NkPlanHauteurMur::ligne` | `plan::NkPlanWallHeight::line` | champ |
| `plan::NkPlanHauteurMur::sens` | `plan::NkPlanWallHeight::orientation` | champ |
| `plan::NkPlanMaquette::boites` | `plan::NkPlanModel::boxes` | champ |
| `plan::NkPlanMaquette::matieres` | `plan::NkPlanModel::materials` | champ |
| `plan::NkPlanMaquette::objets` | `plan::NkPlanModel::objects` | champ |
| `plan::NkPlanMaquette::ouvertures` | `plan::NkPlanModel::openings` | champ |
| `plan::NkPlanMaquette::ouverturesCourbes` | `plan::NkPlanModel::curvedOpenings` | champ |
| `plan::NkPlanMaquette::sansMur` | `plan::NkPlanModel::unplacedOpenings` | champ |
| `plan::NkPlanMaquette::solides` | `plan::NkPlanModel::solids` | champ |
| `plan::NkPlanMaquette::vitrages` | `plan::NkPlanModel::glazings` | champ |
| `plan::NkPlanMeuble::largeur` | `plan::NkPlanFurnitureItem::width` | champ |
| `plan::NkPlanMeuble::nom` | `plan::NkPlanFurnitureItem::name` | champ |
| `plan::NkPlanMeuble::profondeur` | `plan::NkPlanFurnitureItem::depth` | champ |
| `plan::NkPlanMurDeduit::epaisseur` | `plan::NkPlanDerivedWall::thickness` | champ |
| `plan::NkPlanMurDeduit::genre` | `plan::NkPlanDerivedWall::kind` | champ |
| `plan::NkPlanMurDeduit::pieceA` | `plan::NkPlanDerivedWall::roomA` | champ |
| `plan::NkPlanMurDeduit::pieceB` | `plan::NkPlanDerivedWall::roomB` | champ |
| `plan::NkPlanMurDeduit::sens` | `plan::NkPlanDerivedWall::orientation` | champ |
| `plan::NkPlanNiveau::cotes` | `plan::NkPlanLevel::dimensions` | champ |
| `plan::NkPlanNiveau::court` | `plan::NkPlanLevel::shortName` | champ |
| `plan::NkPlanNiveau::fenetres` | `plan::NkPlanLevel::windows` | champ |
| `plan::NkPlanNiveau::formes` | `plan::NkPlanLevel::shapes` | champ |
| `plan::NkPlanNiveau::hauteursMurs` | `plan::NkPlanLevel::wallHeights` | champ |
| `plan::NkPlanNiveau::murets` | `plan::NkPlanLevel::lowWalls` | champ |
| `plan::NkPlanNiveau::nom` | `plan::NkPlanLevel::name` | champ |
| `plan::NkPlanNiveau::ouverturesCourbes` | `plan::NkPlanLevel::curvedOpenings` | champ |
| `plan::NkPlanNiveau::pieces` | `plan::NkPlanLevel::rooms` | champ |
| `plan::NkPlanNiveau::pleins` | `plan::NkPlanLevel::solidWalls` | champ |
| `plan::NkPlanNiveau::portes` | `plan::NkPlanLevel::doors` | champ |
| `plan::NkPlanNiveau::sansMur` | `plan::NkPlanLevel::noWallPairs` | champ |
| `plan::NkPlanOuvertureCourbe::allege` | `plan::NkPlanCurvedOpening::sill` | champ |
| `plan::NkPlanOuvertureCourbe::centre` | `plan::NkPlanCurvedOpening::center` | champ |
| `plan::NkPlanOuvertureCourbe::cote` | `plan::NkPlanCurvedOpening::side` | champ |
| `plan::NkPlanOuvertureCourbe::forme` | `plan::NkPlanCurvedOpening::shape` | champ |
| `plan::NkPlanOuvertureCourbe::hauteur` | `plan::NkPlanCurvedOpening::height` | champ |
| `plan::NkPlanOuvertureCourbe::largeur` | `plan::NkPlanCurvedOpening::width` | champ |
| `plan::NkPlanOuvertureCourbe::ligne` | `plan::NkPlanCurvedOpening::line` | champ |
| `plan::NkPlanOuvertureCourbe::nom` | `plan::NkPlanCurvedOpening::name` | champ |
| `plan::NkPlanOuvertureCourbe::porte` | `plan::NkPlanCurvedOpening::door` | champ |
| `plan::NkPlanOuvertureCourbe::vers` | `plan::NkPlanCurvedOpening::toward` | champ |
| `plan::NkPlanPaire::ligne` | `plan::NkPlanPair::line` | champ |
| `plan::NkPlanPiece::aEtiquette` | `plan::NkPlanRoom::hasLabel` | champ |
| `plan::NkPlanPiece::chambre` | `plan::NkPlanRoom::bedroom` | champ |
| `plan::NkPlanPiece::courbe` | `plan::NkPlanRoom::curve` | champ |
| `plan::NkPlanPiece::etiquette` | `plan::NkPlanRoom::label` | champ |
| `plan::NkPlanPiece::ligne` | `plan::NkPlanRoom::line` | champ |
| `plan::NkPlanPiece::logement` | `plan::NkPlanRoom::dwelling` | champ |
| `plan::NkPlanPiece::matiere` | `plan::NkPlanRoom::material` | champ |
| `plan::NkPlanPiece::monte` | `plan::NkPlanRoom::riseDirection` | champ |
| `plan::NkPlanPiece::muet` | `plan::NkPlanRoom::nameHidden` | champ |
| `plan::NkPlanPiece::nom` | `plan::NkPlanRoom::name` | champ |
| `plan::NkPlanPlein::ligne` | `plan::NkPlanSolidWall::line` | champ |
| `plan::NkPlanPlein::piece` | `plan::NkPlanSolidWall::room` | champ |
| `plan::NkPlanPlein::sens` | `plan::NkPlanSolidWall::orientation` | champ |
| `plan::NkPlanPorte::centre` | `plan::NkPlanDoor::center` | champ |
| `plan::NkPlanPorte::charniere` | `plan::NkPlanDoor::hinge` | champ |
| `plan::NkPlanPorte::cle` | `plan::NkPlanDoor::locked` | champ |
| `plan::NkPlanPorte::largeur` | `plan::NkPlanDoor::width` | champ |
| `plan::NkPlanPorte::ligne` | `plan::NkPlanDoor::line` | champ |
| `plan::NkPlanPorte::nom` | `plan::NkPlanDoor::name` | champ |
| `plan::NkPlanPorte::publique` | `plan::NkPlanDoor::publicAccess` | champ |
| `plan::NkPlanPorte::sens` | `plan::NkPlanDoor::orientation` | champ |
| `plan::NkPlanPorte::vers` | `plan::NkPlanDoor::toward` | champ |
| `plan::NkPlanSolide::genre` | `plan::NkPlanSolid::kind` | champ |
| `plan::NkPlanSolide::niveau` | `plan::NkPlanSolid::level` | champ |
| `plan::NkPlanSolide::objet` | `plan::NkPlanSolid::object` | champ |
| `plan::NkPlanSolide::sommets` | `plan::NkPlanSolid::vertices` | champ |
| `plan::NkPlanTerrain::aSegmentRue` | `plan::NkPlanTerrain::hasStreetSegment` | champ |
| `plan::NkPlanTerrain::coteRue` | `plan::NkPlanTerrain::streetSide` | champ |
| `plan::NkPlanTerrain::largeur` | `plan::NkPlanTerrain::width` | champ |
| `plan::NkPlanTerrain::nord` | `plan::NkPlanTerrain::north` | champ |
| `plan::NkPlanTerrain::profondeur` | `plan::NkPlanTerrain::depth` | champ |
| `plan::NkPlanTerrain::rue` | `plan::NkPlanTerrain::street` | champ |
| `plan::NkPlanTerrain::rueA` | `plan::NkPlanTerrain::streetTo` | champ |
| `plan::NkPlanTerrain::rueDe` | `plan::NkPlanTerrain::streetFrom` | champ |
| `plan::NkPlanValeur::cle` | `plan::NkPlanValue::key` | champ |
| `plan::NkPlanValeur::nombres` | `plan::NkPlanValue::numbers` | champ |
| `plan::feuille::kAutre` | `plan::sheet::kOther` | variable |
| `plan::feuille::kColonne` | `plan::sheet::kColumn` | variable |
| `plan::feuille::kEchelles` | `plan::sheet::kScales` | variable |
| `plan::feuille::kMotifs` | `plan::sheet::kPatterns` | variable |
| `plan::feuille::kUsages` | `plan::sheet::kUses` | variable |
| `plan::NK_PLAN_ACROTERE_HAUTEUR` | `plan::NK_PLAN_PARAPET_HEIGHT` | variable |
| `plan::NK_PLAN_CADRE` | `plan::NK_PLAN_FRAME` | variable |
| `plan::NK_PLAN_CADRE_PROFONDEUR` | `plan::NK_PLAN_FRAME_DEPTH` | variable |
| `plan::NK_PLAN_DALLE` | `plan::NK_PLAN_SLAB` | variable |
| `plan::NK_PLAN_GARDE_CORPS_CHUTE` | `plan::NK_PLAN_RAILING_DROP` | variable |
| `plan::NK_PLAN_GARDE_CORPS_EPAISSEUR` | `plan::NK_PLAN_RAILING_THICKNESS` | variable |
| `plan::NK_PLAN_GARDE_CORPS_HAUTEUR` | `plan::NK_PLAN_RAILING_HEIGHT` | variable |
| `plan::NK_PLAN_MURET_HAUTEUR` | `plan::NK_PLAN_LOW_WALL_HEIGHT` | variable |
| `plan::NK_PLAN_PAR_METRE` | `plan::NK_PLAN_UNITS_PER_METER` | variable |
| `plan::NK_PLAN_PORTE_HAUTEUR` | `plan::NK_PLAN_DOOR_HEIGHT` | variable |
| `plan::NK_PLAN_QUARTS_PAR_M2` | `plan::NK_PLAN_QUARTERS_PER_M2` | variable |
| `plan::NK_PLAN_SEGMENTS_TOUR` | `plan::NK_PLAN_SEGMENTS_PER_TURN` | variable |
| `plan::NK_PLAN_VANTAIL` | `plan::NK_PLAN_DOOR_LEAF` | variable |
| `plan::NK_PLAN_VERRE` | `plan::NK_PLAN_GLASS` | variable |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanDessin.h` | `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanDrawing.h` |
| `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanFeuille.h` | `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanSheet.h` |
| `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanFormes.h` | `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanShapes.h` |
| `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanMaquette.h` | `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanModel.h` |
| `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanRegles.h` | `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanRules.h` |
