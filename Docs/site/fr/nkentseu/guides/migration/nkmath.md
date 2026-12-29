---
titre: Migration de NKMath : anciens et nouveaux noms
resume: Les anciens noms de NKMath et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkmath
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `math::libm::detail::Mot` | `math::libm::detail::Word` | union |
| `math::NkPrimitiveType::NK_BOOL` | `math::NkPrimitiveType::NK_PrimitiveType_Bool` | valeur d'énumération |
| `math::NkPrimitiveType::NK_CHAR` | `math::NkPrimitiveType::NK_PrimitiveType_Char` | valeur d'énumération |
| `math::NkPrimitiveType::NK_DOUBLE` | `math::NkPrimitiveType::NK_PrimitiveType_Double` | valeur d'énumération |
| `math::NkPrimitiveType::NK_FLOAT` | `math::NkPrimitiveType::NK_PrimitiveType_Float` | valeur d'énumération |
| `math::NkPrimitiveType::NK_INT` | `math::NkPrimitiveType::NK_PrimitiveType_Int` | valeur d'énumération |
| `math::NkPrimitiveType::NK_LONG` | `math::NkPrimitiveType::NK_PrimitiveType_Long` | valeur d'énumération |
| `math::NkPrimitiveType::NK_LONG_DOUBLE` | `math::NkPrimitiveType::NK_PrimitiveType_Long_Double` | valeur d'énumération |
| `math::NkPrimitiveType::NK_LONG_LONG` | `math::NkPrimitiveType::NK_PrimitiveType_Long_Long` | valeur d'énumération |
| `math::NkPrimitiveType::NK_SHORT` | `math::NkPrimitiveType::NK_PrimitiveType_Short` | valeur d'énumération |
| `math::NkPrimitiveType::NK_SIGNED_CHAR` | `math::NkPrimitiveType::NK_PrimitiveType_Signed_Char` | valeur d'énumération |
| `math::NkPrimitiveType::NK_UNSIGNED_CHAR` | `math::NkPrimitiveType::NK_PrimitiveType_Unsigned_Char` | valeur d'énumération |
| `math::NkPrimitiveType::NK_UNSIGNED_INT` | `math::NkPrimitiveType::NK_PrimitiveType_Unsigned_Int` | valeur d'énumération |
| `math::NkPrimitiveType::NK_UNSIGNED_LONG` | `math::NkPrimitiveType::NK_PrimitiveType_Unsigned_Long` | valeur d'énumération |
| `math::NkPrimitiveType::NK_UNSIGNED_LONG_LONG` | `math::NkPrimitiveType::NK_PrimitiveType_Unsigned_Long_Long` | valeur d'énumération |
| `math::NkPrimitiveType::NK_UNSIGNED_SHORT` | `math::NkPrimitiveType::NK_PrimitiveType_Unsigned_Short` | valeur d'énumération |
| `math::NkSplashLawKind::Energie` | `math::NkSplashLawKind::NK_SplashLawKind_Energy` | valeur d'énumération |
| `math::NkSplashLawKind::Lineaire` | `math::NkSplashLawKind::NK_SplashLawKind_Linear` | valeur d'énumération |
| `math::NkSplashLawKind::Puissance` | `math::NkSplashLawKind::NK_SplashLawKind_Power` | valeur d'énumération |
| `math::NkCentrerDans` | `math::NkCenterWithin` | fonction |
| `math::NkEauVueAuSol` | `math::NkIsWaterVisibleOnGround` | fonction |
| `math::NkEnglobe` | `math::NkBoundingRect` | fonction |
| `math::NkMargeEauVue` | `math::NkWaterViewMargin` | fonction |
| `math::NkMatSinguliere` | `math::NkMatIsSingular` | fonction |
| `math::NkSegmentPlanY` | `math::NkSegmentPlaneY` | fonction |
| `math::NkSommetDansPortee` | `math::NkVertexInRange` | fonction |
| `math::NkVecRacine` | `math::NkVecSqrt` | fonction |
| `math::NkVecTropCourt` | `math::NkVecIsTooShort` | fonction |
| `NkEarcutVers` | `NkEarcutInto` | fonction |
| `math::NkBuoyancyResult::submersion` | `math::NkBuoyancyResult::submergedDepth` | champ |
| `math::NkLcg32::mEtat` | `math::NkLcg32::mState` | champ |
| `math::NkProjectedGrid::etendueDegeneree` | `math::NkProjectedGrid::degenerateExtent` | champ |
| `math::NkProjectedGrid::horsDomaine` | `math::NkProjectedGrid::outOfDomain` | champ |
| `math::NkProjectedGrid::ndcEgare` | `math::NkProjectedGrid::strayNdc` | champ |
| `math::NkProjectedGrid::pointsRetenus` | `math::NkProjectedGrid::keptPoints` | champ |
| `math::NkProjectedGrid::porteePosee` | `math::NkProjectedGrid::rangeApplied` | champ |
| `math::NkProjectedGrid::porteeRemontee` | `math::NkProjectedGrid::rangeRaised` | champ |
| `math::NkProjectedGrid::porteeY` | `math::NkProjectedGrid::rangeY` | champ |
| `math::NkProjectedGrid::repliPleinEcran` | `math::NkProjectedGrid::fullScreenFallback` | champ |
| `math::NkProjectedGrid::retraitAbandonne` | `math::NkProjectedGrid::pullbackDropped` | champ |
| `math::NkProjectedGrid::retraitApplique` | `math::NkProjectedGrid::pullbackApplied` | champ |
| `math::NkProjectedGrid::retraitT` | `math::NkProjectedGrid::pullbackT` | champ |
| `math::NkProjectedGrid::rogneHorizon` | `math::NkProjectedGrid::clipHorizon` | champ |
| `math::NkProjectedGridParams::retraitEgares` | `math::NkProjectedGridParams::pullbackStray` | champ |
| `math::NkProjectedGridParams::retraitMarge` | `math::NkProjectedGridParams::pullbackMargin` | champ |
| `math::NkSplashParams::exponentLibre` | `math::NkSplashParams::freeExponent` | champ |
| `math::NK_GRAVITE_NORMALE` | `math::NK_NORMAL_GRAVITY` | variable |
| `math::NkPuissanceApprox` | `math::NkPowerApprox` | variable |
| `NK_LIBM_MOT9` | `NK_LIBM_WORD9` | macro |
