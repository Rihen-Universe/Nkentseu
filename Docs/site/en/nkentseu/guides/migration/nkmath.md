---
titre: Migrating NKMath: former and new names
resume: The former names of NKMath and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkmath
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `math::libm::detail::Mot` | `math::libm::detail::Word` | union |
| `math::NkPrimitiveType::NK_BOOL` | `math::NkPrimitiveType::NK_PrimitiveType_Bool` | enum value |
| `math::NkPrimitiveType::NK_CHAR` | `math::NkPrimitiveType::NK_PrimitiveType_Char` | enum value |
| `math::NkPrimitiveType::NK_DOUBLE` | `math::NkPrimitiveType::NK_PrimitiveType_Double` | enum value |
| `math::NkPrimitiveType::NK_FLOAT` | `math::NkPrimitiveType::NK_PrimitiveType_Float` | enum value |
| `math::NkPrimitiveType::NK_INT` | `math::NkPrimitiveType::NK_PrimitiveType_Int` | enum value |
| `math::NkPrimitiveType::NK_LONG` | `math::NkPrimitiveType::NK_PrimitiveType_Long` | enum value |
| `math::NkPrimitiveType::NK_LONG_DOUBLE` | `math::NkPrimitiveType::NK_PrimitiveType_Long_Double` | enum value |
| `math::NkPrimitiveType::NK_LONG_LONG` | `math::NkPrimitiveType::NK_PrimitiveType_Long_Long` | enum value |
| `math::NkPrimitiveType::NK_SHORT` | `math::NkPrimitiveType::NK_PrimitiveType_Short` | enum value |
| `math::NkPrimitiveType::NK_SIGNED_CHAR` | `math::NkPrimitiveType::NK_PrimitiveType_Signed_Char` | enum value |
| `math::NkPrimitiveType::NK_UNSIGNED_CHAR` | `math::NkPrimitiveType::NK_PrimitiveType_Unsigned_Char` | enum value |
| `math::NkPrimitiveType::NK_UNSIGNED_INT` | `math::NkPrimitiveType::NK_PrimitiveType_Unsigned_Int` | enum value |
| `math::NkPrimitiveType::NK_UNSIGNED_LONG` | `math::NkPrimitiveType::NK_PrimitiveType_Unsigned_Long` | enum value |
| `math::NkPrimitiveType::NK_UNSIGNED_LONG_LONG` | `math::NkPrimitiveType::NK_PrimitiveType_Unsigned_Long_Long` | enum value |
| `math::NkPrimitiveType::NK_UNSIGNED_SHORT` | `math::NkPrimitiveType::NK_PrimitiveType_Unsigned_Short` | enum value |
| `math::NkSplashLawKind::Energie` | `math::NkSplashLawKind::NK_SplashLawKind_Energy` | enum value |
| `math::NkSplashLawKind::Lineaire` | `math::NkSplashLawKind::NK_SplashLawKind_Linear` | enum value |
| `math::NkSplashLawKind::Puissance` | `math::NkSplashLawKind::NK_SplashLawKind_Power` | enum value |
| `math::NkCentrerDans` | `math::NkCenterWithin` | function |
| `math::NkEauVueAuSol` | `math::NkIsWaterVisibleOnGround` | function |
| `math::NkEnglobe` | `math::NkBoundingRect` | function |
| `math::NkMargeEauVue` | `math::NkWaterViewMargin` | function |
| `math::NkMatSinguliere` | `math::NkMatIsSingular` | function |
| `math::NkSegmentPlanY` | `math::NkSegmentPlaneY` | function |
| `math::NkSommetDansPortee` | `math::NkVertexInRange` | function |
| `math::NkVecRacine` | `math::NkVecSqrt` | function |
| `math::NkVecTropCourt` | `math::NkVecIsTooShort` | function |
| `NkEarcutVers` | `NkEarcutInto` | function |
| `math::NkBuoyancyResult::submersion` | `math::NkBuoyancyResult::submergedDepth` | field |
| `math::NkLcg32::mEtat` | `math::NkLcg32::mState` | field |
| `math::NkProjectedGrid::etendueDegeneree` | `math::NkProjectedGrid::degenerateExtent` | field |
| `math::NkProjectedGrid::horsDomaine` | `math::NkProjectedGrid::outOfDomain` | field |
| `math::NkProjectedGrid::ndcEgare` | `math::NkProjectedGrid::strayNdc` | field |
| `math::NkProjectedGrid::pointsRetenus` | `math::NkProjectedGrid::keptPoints` | field |
| `math::NkProjectedGrid::porteePosee` | `math::NkProjectedGrid::rangeApplied` | field |
| `math::NkProjectedGrid::porteeRemontee` | `math::NkProjectedGrid::rangeRaised` | field |
| `math::NkProjectedGrid::porteeY` | `math::NkProjectedGrid::rangeY` | field |
| `math::NkProjectedGrid::repliPleinEcran` | `math::NkProjectedGrid::fullScreenFallback` | field |
| `math::NkProjectedGrid::retraitAbandonne` | `math::NkProjectedGrid::pullbackDropped` | field |
| `math::NkProjectedGrid::retraitApplique` | `math::NkProjectedGrid::pullbackApplied` | field |
| `math::NkProjectedGrid::retraitT` | `math::NkProjectedGrid::pullbackT` | field |
| `math::NkProjectedGrid::rogneHorizon` | `math::NkProjectedGrid::clipHorizon` | field |
| `math::NkProjectedGridParams::retraitEgares` | `math::NkProjectedGridParams::pullbackStray` | field |
| `math::NkProjectedGridParams::retraitMarge` | `math::NkProjectedGridParams::pullbackMargin` | field |
| `math::NkSplashParams::exponentLibre` | `math::NkSplashParams::freeExponent` | field |
| `math::NK_GRAVITE_NORMALE` | `math::NK_NORMAL_GRAVITY` | variable |
| `math::NkPuissanceApprox` | `math::NkPowerApprox` | variable |
| `NK_LIBM_MOT9` | `NK_LIBM_WORD9` | macro |
