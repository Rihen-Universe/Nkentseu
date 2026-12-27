---
titre: Migrating NKPlan: former and new names
resume: The former names of NKPlan and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkplan
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `plan::feuille` | `plan::sheet` | namespace |
| `plan::feuille::Feuille` | `plan::sheet::Sheet` | struct |
| `plan::NkPlanBatiment` | `plan::NkPlanBuilding` | struct |
| `plan::NkPlanBoite` | `plan::NkPlanBox` | struct |
| `plan::NkPlanCote` | `plan::NkPlanDimension` | struct |
| `plan::NkPlanCotePoly` | `plan::NkPlanPolySide` | struct |
| `plan::NkPlanEcart` | `plan::NkPlanDeviation` | struct |
| `plan::NkPlanEmpriseBatiment` | `plan::NkPlanBuildingFootprint` | struct |
| `plan::NkPlanErreur` | `plan::NkPlanError` | struct |
| `plan::NkPlanFenetre` | `plan::NkPlanWindow` | struct |
| `plan::NkPlanForme` | `plan::NkPlanShape` | struct |
| `plan::NkPlanHauteurMur` | `plan::NkPlanWallHeight` | struct |
| `plan::NkPlanMaquette` | `plan::NkPlanModel` | struct |
| `plan::NkPlanMeuble` | `plan::NkPlanFurnitureItem` | struct |
| `plan::NkPlanMurDeduit` | `plan::NkPlanDerivedWall` | struct |
| `plan::NkPlanNiveau` | `plan::NkPlanLevel` | struct |
| `plan::NkPlanOuvertureCourbe` | `plan::NkPlanCurvedOpening` | struct |
| `plan::NkPlanPaire` | `plan::NkPlanPair` | struct |
| `plan::NkPlanPiece` | `plan::NkPlanRoom` | struct |
| `plan::NkPlanPlein` | `plan::NkPlanSolidWall` | struct |
| `plan::NkPlanPorte` | `plan::NkPlanDoor` | struct |
| `plan::NkPlanSolide` | `plan::NkPlanSolid` | struct |
| `plan::NkPlanSommet3` | `plan::NkPlanVertex3` | struct |
| `plan::NkPlanValeur` | `plan::NkPlanValue` | struct |
| `plan::NkPlanGenreBoite` | `plan::NkPlanBoxKind` | enum |
| `plan::NkPlanGenreForme` | `plan::NkPlanShapeKind` | enum |
| `plan::NkPlanGenreMur` | `plan::NkPlanWallKind` | enum |
| `plan::NkPlanSens` | `plan::NkPlanOrientation` | enum |
| `plan::NkPlanGenreBoite::NK_AUTOUR_OUVERTURE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Around_Opening` | enum value |
| `plan::NkPlanGenreBoite::NK_COLONNE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Column` | enum value |
| `plan::NkPlanGenreBoite::NK_MARCHE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Step` | enum value |
| `plan::NkPlanGenreBoite::NK_MENUISERIE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Joinery` | enum value |
| `plan::NkPlanGenreBoite::NK_MUR` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Wall` | enum value |
| `plan::NkPlanGenreBoite::NK_MURET` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Low_Wall` | enum value |
| `plan::NkPlanGenreBoite::NK_PLAFOND` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Ceiling` | enum value |
| `plan::NkPlanGenreBoite::NK_SOL` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Floor` | enum value |
| `plan::NkPlanGenreBoite::NK_TOITURE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Roofing` | enum value |
| `plan::NkPlanGenreBoite::NK_VITRAGE` | `plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing` | enum value |
| `plan::NkPlanGenreForme::NK_COLONNE` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Column` | enum value |
| `plan::NkPlanGenreForme::NK_COUPOLE` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Dome` | enum value |
| `plan::NkPlanGenreForme::NK_ESCALIER_TOURNANT` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair` | enum value |
| `plan::NkPlanGenreForme::NK_MUR_ARC` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall` | enum value |
| `plan::NkPlanGenreForme::NK_SALLE_CERCLE` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Round_Hall` | enum value |
| `plan::NkPlanGenreForme::NK_SALLE_POLY` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall` | enum value |
| `plan::NkPlanGenreForme::NK_TOIT_DEUX_PANS` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof` | enum value |
| `plan::NkPlanGenreForme::NK_TOIT_QUATRE_PANS` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof` | enum value |
| `plan::NkPlanGenreForme::NK_TOIT_VOUTE` | `plan::NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof` | enum value |
| `plan::NkPlanGenreMur::NK_EXT` | `plan::NkPlanWallKind::NK_PlanWallKind_Exterior` | enum value |
| `plan::NkPlanGenreMur::NK_INT` | `plan::NkPlanWallKind::NK_PlanWallKind_Interior` | enum value |
| `plan::NkPlanGenreMur::NK_MURET` | `plan::NkPlanWallKind::NK_PlanWallKind_Low_Wall` | enum value |
| `plan::NkPlanMutation::NK_AUCUNE` | `plan::NkPlanMutation::NK_PlanMutation_None` | enum value |
| `plan::NkPlanMutation::NK_CLOISON_COMME_MUR` | `plan::NkPlanMutation::NK_PlanMutation_Partition_As_Wall` | enum value |
| `plan::NkPlanMutation::NK_DESSIN_COTES_SERREES` | `plan::NkPlanMutation::NK_PlanMutation_Drawing_Tight_Dimensions` | enum value |
| `plan::NkPlanMutation::NK_DESSIN_MEUBLES_SANS_GARDE` | `plan::NkPlanMutation::NK_PlanMutation_Drawing_Unguarded_Furniture` | enum value |
| `plan::NkPlanMutation::NK_DESSIN_SANS_LOGEMENT` | `plan::NkPlanMutation::NK_PlanMutation_Drawing_Without_Dwelling` | enum value |
| `plan::NkPlanMutation::NK_DESSIN_SURFACE_BRUTE` | `plan::NkPlanMutation::NK_PlanMutation_Drawing_Gross_Area` | enum value |
| `plan::NkPlanMutation::NK_ECRIVAIN_OUBLIE_SENS` | `plan::NkPlanMutation::NK_PlanMutation_Writer_Forgets_Direction` | enum value |
| `plan::NkPlanMutation::NK_ELEVATION_FACE_INVERSEE` | `plan::NkPlanMutation::NK_PlanMutation_Elevation_Inverted_Face` | enum value |
| `plan::NkPlanMutation::NK_ELEVATION_HAUTEUR_FIXE` | `plan::NkPlanMutation::NK_PlanMutation_Elevation_Fixed_Height` | enum value |
| `plan::NkPlanMutation::NK_ELEVATION_SANS_OCCULTATION` | `plan::NkPlanMutation::NK_PlanMutation_Elevation_Without_Occlusion` | enum value |
| `plan::NkPlanMutation::NK_ESCALIER_MONTE_IGNORE` | `plan::NkPlanMutation::NK_PlanMutation_Stair_Rise_Ignored` | enum value |
| `plan::NkPlanMutation::NK_FORME_ACROTERE_ABSENT` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Parapet_Missing` | enum value |
| `plan::NkPlanMutation::NK_FORME_ACROTERE_LIGNE_IGNOREE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Parapet_Line_Ignored` | enum value |
| `plan::NkPlanMutation::NK_FORME_ARC_SANS_OUVERTURE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Arc_Without_Opening` | enum value |
| `plan::NkPlanMutation::NK_FORME_CERCLE_DIAMETRE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Circle_Diameter` | enum value |
| `plan::NkPlanMutation::NK_FORME_COLONNE_CARREE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Square_Column` | enum value |
| `plan::NkPlanMutation::NK_FORME_COUPE_IGNOREE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Section_Ignored` | enum value |
| `plan::NkPlanMutation::NK_FORME_COUPOLE_APLATIE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Flattened_Dome` | enum value |
| `plan::NkPlanMutation::NK_FORME_ECRIVAIN_OUBLIE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Writer_Forgets` | enum value |
| `plan::NkPlanMutation::NK_FORME_EMPRISE_AXE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Footprint_Axis` | enum value |
| `plan::NkPlanMutation::NK_FORME_ESCALIER_SENS_IGNORE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Stair_Direction_Ignored` | enum value |
| `plan::NkPlanMutation::NK_FORME_FACADE_IGNOREE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Facade_Ignored` | enum value |
| `plan::NkPlanMutation::NK_FORME_GARDE_CORPS_ABSENT` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Railing_Missing` | enum value |
| `plan::NkPlanMutation::NK_FORME_GARDE_CORPS_SUR_AXE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Railing_On_Axis` | enum value |
| `plan::NkPlanMutation::NK_FORME_MARCHES_ABSENTES` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Steps_Missing` | enum value |
| `plan::NkPlanMutation::NK_FORME_MASSE_ABSENTE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Site_Plan_Missing` | enum value |
| `plan::NkPlanMutation::NK_FORME_PIGNON_TUILE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Tiled_Gable` | enum value |
| `plan::NkPlanMutation::NK_FORME_PLAN_IGNORE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Plan_Ignored` | enum value |
| `plan::NkPlanMutation::NK_FORME_POLY_SANS_OUVERTURE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Poly_Without_Opening` | enum value |
| `plan::NkPlanMutation::NK_FORME_POLY_SANS_RETRAIT` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Poly_Without_Inset` | enum value |
| `plan::NkPlanMutation::NK_FORME_QUATRE_PANS_EN_DEUX` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Hip_Roof_As_Gable` | enum value |
| `plan::NkPlanMutation::NK_FORME_RECUL_ENGLOBANT` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Setback_Bounding` | enum value |
| `plan::NkPlanMutation::NK_FORME_RUE_COTE_IGNORE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Street_Side_Ignored` | enum value |
| `plan::NkPlanMutation::NK_FORME_SOLIDES_RETOURNES` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Flipped_Solids` | enum value |
| `plan::NkPlanMutation::NK_FORME_SPHERE_APLATIE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Flattened_Sphere` | enum value |
| `plan::NkPlanMutation::NK_FORME_TOIT_PENTE_IGNOREE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Roof_Pitch_Ignored` | enum value |
| `plan::NkPlanMutation::NK_FORME_TOIT_PLEIN` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Roof_Solid` | enum value |
| `plan::NkPlanMutation::NK_FORME_TRAIT_COUPE_ABSENT` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Section_Line_Missing` | enum value |
| `plan::NkPlanMutation::NK_FORME_TRAIT_COUPE_DEMI` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Section_Line_Half` | enum value |
| `plan::NkPlanMutation::NK_FORME_TREMIE_ABSENTE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Stairwell_Missing` | enum value |
| `plan::NkPlanMutation::NK_FORME_VOUTE_APLATIE` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Flattened_Vault` | enum value |
| `plan::NkPlanMutation::NK_FORME_VOUTE_SANS_TYMPAN` | `plan::NkPlanMutation::NK_PlanMutation_Shape_Vault_Without_Tympanum` | enum value |
| `plan::NkPlanMutation::NK_HAUTEUR_MUR_IGNOREE` | `plan::NkPlanMutation::NK_PlanMutation_Wall_Height_Ignored` | enum value |
| `plan::NkPlanMutation::NK_LECTEUR_LAXISTE` | `plan::NkPlanMutation::NK_PlanMutation_Lax_Reader` | enum value |
| `plan::NkPlanMutation::NK_LOGEMENTS_IGNORES` | `plan::NkPlanMutation::NK_PlanMutation_Dwellings_Ignored` | enum value |
| `plan::NkPlanMutation::NK_MAQUETTE_ETAGES_SANS_OUVERTURE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Storeys_Without_Openings` | enum value |
| `plan::NkPlanMutation::NK_MAQUETTE_FACE_MANQUANTE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Missing_Face` | enum value |
| `plan::NkPlanMutation::NK_MAQUETTE_MATIERE_UNIQUE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Single_Material` | enum value |
| `plan::NkPlanMutation::NK_MAQUETTE_OUVERTURE_PLEINE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Openings_Filled` | enum value |
| `plan::NkPlanMutation::NK_MAQUETTE_RAINURE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Groove` | enum value |
| `plan::NkPlanMutation::NK_MAQUETTE_SANS_NORMALES` | `plan::NkPlanMutation::NK_PlanMutation_Model_Without_Normals` | enum value |
| `plan::NkPlanMutation::NK_MAQUETTE_SANS_VITRAGE` | `plan::NkPlanMutation::NK_PlanMutation_Model_Without_Glazing` | enum value |
| `plan::NkPlanMutation::NK_MAQUETTE_TOIT_DERNIER_SEUL` | `plan::NkPlanMutation::NK_PlanMutation_Model_Roof_Last_Only` | enum value |
| `plan::NkPlanMutation::NK_MURS_NON_DEDUITS` | `plan::NkPlanMutation::NK_PlanMutation_Walls_Not_Subtracted` | enum value |
| `plan::NkPlanMutation::NK_OUVERTS_IGNORES` | `plan::NkPlanMutation::NK_PlanMutation_Open_Types_Ignored` | enum value |
| `plan::NkPlanMutation::NK_REGLES_MUETTES` | `plan::NkPlanMutation::NK_PlanMutation_Silent_Rules` | enum value |
| `plan::NkPlanMutation::NK_SANS_MUR_IGNORE` | `plan::NkPlanMutation::NK_PlanMutation_No_Wall_Ignored` | enum value |
| `plan::NkPlanMutation::NK_TROU_BOITE_UNIQUE` | `plan::NkPlanMutation::NK_PlanMutation_Hole_Single_Box` | enum value |
| `plan::NkPlanMutation::NK_USAGES_NAIFS` | `plan::NkPlanMutation::NK_PlanMutation_Naive_Uses` | enum value |
| `plan::NkPlanSens::NK_H` | `plan::NkPlanOrientation::NK_PlanOrientation_H` | enum value |
| `plan::NkPlanSens::NK_V` | `plan::NkPlanOrientation::NK_PlanOrientation_V` | enum value |
| `plan::feuille::Boite` | `plan::sheet::Box` | function |
| `plan::feuille::CadreEtCartouche` | `plan::sheet::FrameAndTitleBlock` | function |
| `plan::feuille::Dans` | `plan::sheet::In` | function |
| `plan::feuille::DivArr` | `plan::sheet::DivRound` | function |
| `plan::feuille::Ent` | `plan::sheet::IntText` | function |
| `plan::feuille::EtendueForme` | `plan::sheet::ShapeExtent` | function |
| `plan::feuille::Lignes` | `plan::sheet::Lines` | function |
| `plan::feuille::M2Attribut` | `plan::sheet::M2Attribute` | function |
| `plan::feuille::Metres` | `plan::sheet::Meters` | function |
| `plan::feuille::SurUneLigne` | `plan::sheet::SingleLine` | function |
| `plan::feuille::Trier` | `plan::sheet::Sort` | function |
| `plan::feuille::UsageDe` | `plan::sheet::UsageOf` | function |
| `plan::NkPlanAireDemi` | `plan::NkPlanAreaHalfUnits` | function |
| `plan::NkPlanAireMoins` | `plan::NkPlanAreaMinus` | function |
| `plan::NkPlanAireUnionDemi` | `plan::NkPlanUnionAreaHalfUnits` | function |
| `plan::NkPlanArrondi` | `plan::NkPlanRound` | function |
| `plan::NkPlanCotePoint` | `plan::NkPlanSidePoint` | function |
| `plan::NkPlanEchelleNiveau` | `plan::NkPlanLevelScale` | function |
| `plan::NkPlanEcrire` | `plan::NkPlanWrite` | function |
| `plan::NkPlanEcrireFichier` | `plan::NkPlanWriteFile` | function |
| `plan::NkPlanEgaux` | `plan::NkPlanEqual` | function |
| `plan::NkPlanEmprises` | `plan::NkPlanFootprints` | function |
| `plan::NkPlanFormeContour` | `plan::NkPlanShapeOutline` | function |
| `plan::NkPlanFormeEpaisseur` | `plan::NkPlanShapeThickness` | function |
| `plan::NkPlanFormeIndex` | `plan::NkPlanShapeIndex` | function |
| `plan::NkPlanFormeRayon` | `plan::NkPlanShapeRadius` | function |
| `plan::NkPlanFormeSol` | `plan::NkPlanShapeFloor` | function |
| `plan::NkPlanHtmlDossier` | `plan::NkPlanHtmlDrawingSet` | function |
| `plan::NkPlanLire` | `plan::NkPlanRead` | function |
| `plan::NkPlanLireFichier` | `plan::NkPlanReadFile` | function |
| `plan::NkPlanMaquetteConstruire` | `plan::NkPlanBuildModel` | function |
| `plan::NkPlanMaquetteMtl` | `plan::NkPlanModelMtl` | function |
| `plan::NkPlanMaquetteObj` | `plan::NkPlanModelObj` | function |
| `plan::NkPlanMaquetteVues` | `plan::NkPlanModelViews` | function |
| `plan::NkPlanMarchesDroites` | `plan::NkPlanStraightStairSteps` | function |
| `plan::NkPlanMeublesDe` | `plan::NkPlanFurnitureOf` | function |
| `plan::NkPlanMurs` | `plan::NkPlanWalls` | function |
| `plan::NkPlanMutationActive` | `plan::NkPlanActiveMutation` | function |
| `plan::NkPlanNombreLire` | `plan::NkPlanParseNumber` | function |
| `plan::NkPlanNombreTexte` | `plan::NkPlanNumberText` | function |
| `plan::NkPlanOuvertureBornes` | `plan::NkPlanOpeningBounds` | function |
| `plan::NkPlanPieceIndex` | `plan::NkPlanRoomIndex` | function |
| `plan::NkPlanPlansDeCoupe` | `plan::NkPlanSectionPlanes` | function |
| `plan::NkPlanPolyCote` | `plan::NkPlanPolySideAt` | function |
| `plan::NkPlanQuartsFr` | `plan::NkPlanQuartersFr` | function |
| `plan::NkPlanQuartsTexte` | `plan::NkPlanQuartersText` | function |
| `plan::NkPlanRacine` | `plan::NkPlanSqrt` | function |
| `plan::NkPlanRegle` | `plan::NkPlanRule` | function |
| `plan::NkPlanSvgCoupes` | `plan::NkPlanSvgSections` | function |
| `plan::NkPlanSvgMasse` | `plan::NkPlanSvgSitePlan` | function |
| `plan::NkPlanSvgNiveau` | `plan::NkPlanSvgLevel` | function |
| `plan::NkPlanSvgNiveauCoupes` | `plan::NkPlanSvgLevelWithSections` | function |
| `plan::NkPlanTypeOuvert` | `plan::NkPlanIsOpenType` | function |
| `plan::NkPlanVerifierPieces` | `plan::NkPlanCheckRooms` | function |
| `plan::NkPlanVoleeDroite` | `plan::NkPlanStraightFlight` | function |
| `plan::feuille::Feuille::CoteF` | `plan::sheet::Sheet::DimensionF` | method |
| `plan::feuille::Feuille::LigneF` | `plan::sheet::Sheet::LineF` | method |
| `plan::feuille::Feuille::PolyDemi` | `plan::sheet::Sheet::PolyHalfUnits` | method |
| `plan::feuille::Feuille::TexteF` | `plan::sheet::Sheet::TextF` | method |
| `plan::feuille::Feuille::ech` | `plan::sheet::Sheet::scale` | field |
| `plan::feuille::Usage::fond` | `plan::sheet::Usage::background` | field |
| `plan::feuille::Usage::motif` | `plan::sheet::Usage::pattern` | field |
| `plan::feuille::Usage::nom` | `plan::sheet::Usage::name` | field |
| `plan::NkPlanBatiment::aEmprise` | `plan::NkPlanBuilding::hasFootprint` | field |
| `plan::NkPlanBatiment::emprise` | `plan::NkPlanBuilding::footprint` | field |
| `plan::NkPlanBatiment::niveaux` | `plan::NkPlanBuilding::levels` | field |
| `plan::NkPlanBatiment::nom` | `plan::NkPlanBuilding::name` | field |
| `plan::NkPlanBoite::genre` | `plan::NkPlanBox::kind` | field |
| `plan::NkPlanBoite::niveau` | `plan::NkPlanBox::level` | field |
| `plan::NkPlanBoite::objet` | `plan::NkPlanBox::object` | field |
| `plan::NkPlanCote::decalage` | `plan::NkPlanDimension::offset` | field |
| `plan::NkPlanCote::texte` | `plan::NkPlanDimension::text` | field |
| `plan::NkPlanCotePoly::coins` | `plan::NkPlanPolySide::corners` | field |
| `plan::NkPlanCotePoly::longueur` | `plan::NkPlanPolySide::length` | field |
| `plan::NkPlanDocument::aAcrotere` | `plan::NkPlanDocument::hasParapet` | field |
| `plan::NkPlanDocument::acrotere` | `plan::NkPlanDocument::parapetHeight` | field |
| `plan::NkPlanDocument::aOuverts` | `plan::NkPlanDocument::hasOpenTypes` | field |
| `plan::NkPlanDocument::aTerrain` | `plan::NkPlanDocument::hasTerrain` | field |
| `plan::NkPlanDocument::batiments` | `plan::NkPlanDocument::buildings` | field |
| `plan::NkPlanDocument::besoins` | `plan::NkPlanDocument::needs` | field |
| `plan::NkPlanDocument::etat` | `plan::NkPlanDocument::status` | field |
| `plan::NkPlanDocument::murExt` | `plan::NkPlanDocument::exteriorWall` | field |
| `plan::NkPlanDocument::murInt` | `plan::NkPlanDocument::interiorWall` | field |
| `plan::NkPlanDocument::ouverts` | `plan::NkPlanDocument::openTypes` | field |
| `plan::NkPlanDocument::regles` | `plan::NkPlanDocument::rules` | field |
| `plan::NkPlanDocument::titre` | `plan::NkPlanDocument::title` | field |
| `plan::NkPlanEcart::phrase` | `plan::NkPlanDeviation::sentence` | field |
| `plan::NkPlanEcart::regle` | `plan::NkPlanDeviation::rule` | field |
| `plan::NkPlanEmpriseBatiment::aire` | `plan::NkPlanBuildingFootprint::area` | field |
| `plan::NkPlanEmpriseBatiment::axe` | `plan::NkPlanBuildingFootprint::axis` | field |
| `plan::NkPlanEmpriseBatiment::batiment` | `plan::NkPlanBuildingFootprint::building` | field |
| `plan::NkPlanEmpriseBatiment::nu` | `plan::NkPlanBuildingFootprint::wallFace` | field |
| `plan::NkPlanErreur::ligne` | `plan::NkPlanError::line` | field |
| `plan::NkPlanFenetre::allege` | `plan::NkPlanWindow::sill` | field |
| `plan::NkPlanFenetre::centre` | `plan::NkPlanWindow::center` | field |
| `plan::NkPlanFenetre::hauteur` | `plan::NkPlanWindow::height` | field |
| `plan::NkPlanFenetre::largeur` | `plan::NkPlanWindow::width` | field |
| `plan::NkPlanFenetre::ligne` | `plan::NkPlanWindow::line` | field |
| `plan::NkPlanFenetre::nom` | `plan::NkPlanWindow::name` | field |
| `plan::NkPlanFenetre::piece` | `plan::NkPlanWindow::room` | field |
| `plan::NkPlanFenetre::sens` | `plan::NkPlanWindow::orientation` | field |
| `plan::NkPlanFenetre::vers` | `plan::NkPlanWindow::toward` | field |
| `plan::NkPlanForme::debord` | `plan::NkPlanShape::overhang` | field |
| `plan::NkPlanForme::epaisseur` | `plan::NkPlanShape::thickness` | field |
| `plan::NkPlanForme::faitage` | `plan::NkPlanShape::ridge` | field |
| `plan::NkPlanForme::genre` | `plan::NkPlanShape::kind` | field |
| `plan::NkPlanForme::hauteur` | `plan::NkPlanShape::height` | field |
| `plan::NkPlanForme::ligne` | `plan::NkPlanShape::line` | field |
| `plan::NkPlanForme::logement` | `plan::NkPlanShape::dwelling` | field |
| `plan::NkPlanForme::marches` | `plan::NkPlanShape::steps` | field |
| `plan::NkPlanForme::matiere` | `plan::NkPlanShape::material` | field |
| `plan::NkPlanForme::muet` | `plan::NkPlanShape::nameHidden` | field |
| `plan::NkPlanForme::nom` | `plan::NkPlanShape::name` | field |
| `plan::NkPlanForme::pente` | `plan::NkPlanShape::pitch` | field |
| `plan::NkPlanHauteurMur::ligne` | `plan::NkPlanWallHeight::line` | field |
| `plan::NkPlanHauteurMur::sens` | `plan::NkPlanWallHeight::orientation` | field |
| `plan::NkPlanMaquette::boites` | `plan::NkPlanModel::boxes` | field |
| `plan::NkPlanMaquette::matieres` | `plan::NkPlanModel::materials` | field |
| `plan::NkPlanMaquette::objets` | `plan::NkPlanModel::objects` | field |
| `plan::NkPlanMaquette::ouvertures` | `plan::NkPlanModel::openings` | field |
| `plan::NkPlanMaquette::ouverturesCourbes` | `plan::NkPlanModel::curvedOpenings` | field |
| `plan::NkPlanMaquette::sansMur` | `plan::NkPlanModel::unplacedOpenings` | field |
| `plan::NkPlanMaquette::solides` | `plan::NkPlanModel::solids` | field |
| `plan::NkPlanMaquette::vitrages` | `plan::NkPlanModel::glazings` | field |
| `plan::NkPlanMeuble::largeur` | `plan::NkPlanFurnitureItem::width` | field |
| `plan::NkPlanMeuble::nom` | `plan::NkPlanFurnitureItem::name` | field |
| `plan::NkPlanMeuble::profondeur` | `plan::NkPlanFurnitureItem::depth` | field |
| `plan::NkPlanMurDeduit::epaisseur` | `plan::NkPlanDerivedWall::thickness` | field |
| `plan::NkPlanMurDeduit::genre` | `plan::NkPlanDerivedWall::kind` | field |
| `plan::NkPlanMurDeduit::pieceA` | `plan::NkPlanDerivedWall::roomA` | field |
| `plan::NkPlanMurDeduit::pieceB` | `plan::NkPlanDerivedWall::roomB` | field |
| `plan::NkPlanMurDeduit::sens` | `plan::NkPlanDerivedWall::orientation` | field |
| `plan::NkPlanNiveau::cotes` | `plan::NkPlanLevel::dimensions` | field |
| `plan::NkPlanNiveau::court` | `plan::NkPlanLevel::shortName` | field |
| `plan::NkPlanNiveau::fenetres` | `plan::NkPlanLevel::windows` | field |
| `plan::NkPlanNiveau::formes` | `plan::NkPlanLevel::shapes` | field |
| `plan::NkPlanNiveau::hauteursMurs` | `plan::NkPlanLevel::wallHeights` | field |
| `plan::NkPlanNiveau::murets` | `plan::NkPlanLevel::lowWalls` | field |
| `plan::NkPlanNiveau::nom` | `plan::NkPlanLevel::name` | field |
| `plan::NkPlanNiveau::ouverturesCourbes` | `plan::NkPlanLevel::curvedOpenings` | field |
| `plan::NkPlanNiveau::pieces` | `plan::NkPlanLevel::rooms` | field |
| `plan::NkPlanNiveau::pleins` | `plan::NkPlanLevel::solidWalls` | field |
| `plan::NkPlanNiveau::portes` | `plan::NkPlanLevel::doors` | field |
| `plan::NkPlanNiveau::sansMur` | `plan::NkPlanLevel::noWallPairs` | field |
| `plan::NkPlanOuvertureCourbe::allege` | `plan::NkPlanCurvedOpening::sill` | field |
| `plan::NkPlanOuvertureCourbe::centre` | `plan::NkPlanCurvedOpening::center` | field |
| `plan::NkPlanOuvertureCourbe::cote` | `plan::NkPlanCurvedOpening::side` | field |
| `plan::NkPlanOuvertureCourbe::forme` | `plan::NkPlanCurvedOpening::shape` | field |
| `plan::NkPlanOuvertureCourbe::hauteur` | `plan::NkPlanCurvedOpening::height` | field |
| `plan::NkPlanOuvertureCourbe::largeur` | `plan::NkPlanCurvedOpening::width` | field |
| `plan::NkPlanOuvertureCourbe::ligne` | `plan::NkPlanCurvedOpening::line` | field |
| `plan::NkPlanOuvertureCourbe::nom` | `plan::NkPlanCurvedOpening::name` | field |
| `plan::NkPlanOuvertureCourbe::porte` | `plan::NkPlanCurvedOpening::door` | field |
| `plan::NkPlanOuvertureCourbe::vers` | `plan::NkPlanCurvedOpening::toward` | field |
| `plan::NkPlanPaire::ligne` | `plan::NkPlanPair::line` | field |
| `plan::NkPlanPiece::aEtiquette` | `plan::NkPlanRoom::hasLabel` | field |
| `plan::NkPlanPiece::chambre` | `plan::NkPlanRoom::bedroom` | field |
| `plan::NkPlanPiece::courbe` | `plan::NkPlanRoom::curve` | field |
| `plan::NkPlanPiece::etiquette` | `plan::NkPlanRoom::label` | field |
| `plan::NkPlanPiece::ligne` | `plan::NkPlanRoom::line` | field |
| `plan::NkPlanPiece::logement` | `plan::NkPlanRoom::dwelling` | field |
| `plan::NkPlanPiece::matiere` | `plan::NkPlanRoom::material` | field |
| `plan::NkPlanPiece::monte` | `plan::NkPlanRoom::riseDirection` | field |
| `plan::NkPlanPiece::muet` | `plan::NkPlanRoom::nameHidden` | field |
| `plan::NkPlanPiece::nom` | `plan::NkPlanRoom::name` | field |
| `plan::NkPlanPlein::ligne` | `plan::NkPlanSolidWall::line` | field |
| `plan::NkPlanPlein::piece` | `plan::NkPlanSolidWall::room` | field |
| `plan::NkPlanPlein::sens` | `plan::NkPlanSolidWall::orientation` | field |
| `plan::NkPlanPorte::centre` | `plan::NkPlanDoor::center` | field |
| `plan::NkPlanPorte::charniere` | `plan::NkPlanDoor::hinge` | field |
| `plan::NkPlanPorte::cle` | `plan::NkPlanDoor::locked` | field |
| `plan::NkPlanPorte::largeur` | `plan::NkPlanDoor::width` | field |
| `plan::NkPlanPorte::ligne` | `plan::NkPlanDoor::line` | field |
| `plan::NkPlanPorte::nom` | `plan::NkPlanDoor::name` | field |
| `plan::NkPlanPorte::publique` | `plan::NkPlanDoor::publicAccess` | field |
| `plan::NkPlanPorte::sens` | `plan::NkPlanDoor::orientation` | field |
| `plan::NkPlanPorte::vers` | `plan::NkPlanDoor::toward` | field |
| `plan::NkPlanSolide::genre` | `plan::NkPlanSolid::kind` | field |
| `plan::NkPlanSolide::niveau` | `plan::NkPlanSolid::level` | field |
| `plan::NkPlanSolide::objet` | `plan::NkPlanSolid::object` | field |
| `plan::NkPlanSolide::sommets` | `plan::NkPlanSolid::vertices` | field |
| `plan::NkPlanTerrain::aSegmentRue` | `plan::NkPlanTerrain::hasStreetSegment` | field |
| `plan::NkPlanTerrain::coteRue` | `plan::NkPlanTerrain::streetSide` | field |
| `plan::NkPlanTerrain::largeur` | `plan::NkPlanTerrain::width` | field |
| `plan::NkPlanTerrain::nord` | `plan::NkPlanTerrain::north` | field |
| `plan::NkPlanTerrain::profondeur` | `plan::NkPlanTerrain::depth` | field |
| `plan::NkPlanTerrain::rue` | `plan::NkPlanTerrain::street` | field |
| `plan::NkPlanTerrain::rueA` | `plan::NkPlanTerrain::streetTo` | field |
| `plan::NkPlanTerrain::rueDe` | `plan::NkPlanTerrain::streetFrom` | field |
| `plan::NkPlanValeur::cle` | `plan::NkPlanValue::key` | field |
| `plan::NkPlanValeur::nombres` | `plan::NkPlanValue::numbers` | field |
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

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanDessin.h` | `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanDrawing.h` |
| `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanFeuille.h` | `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanSheet.h` |
| `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanFormes.h` | `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanShapes.h` |
| `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanMaquette.h` | `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanModel.h` |
| `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanRegles.h` | `Kernel/Runtime/NKPlan/src/NKPlan/NkPlanRules.h` |
