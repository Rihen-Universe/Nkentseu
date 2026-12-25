---
titre: Migrating NKVFXCore: former and new names
resume: The former names of NKVFXCore and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkvfxcore
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `vfx::NkVfxProducteur` | `vfx::NkVfxProducer` | class |
| `vfx::NkVfxBilanGroupes` | `vfx::NkVfxGroupingStats` | struct |
| `vfx::NkVfxBilanProducteur` | `vfx::NkVfxProducerStats` | struct |
| `vfx::NkVfxBoiteApercu` | `vfx::NkVfxPreviewBox` | struct |
| `vfx::NkVfxCle` | `vfx::NkVfxKey` | struct |
| `vfx::NkVfxCleCouleur` | `vfx::NkVfxColorKey` | struct |
| `vfx::NkVfxCourbe` | `vfx::NkVfxCurve` | struct |
| `vfx::NkVfxDegrade` | `vfx::NkVfxGradient` | struct |
| `vfx::NkVfxEmetteur` | `vfx::NkVfxEmitter` | struct |
| `vfx::NkVfxErreurFormat` | `vfx::NkVfxFormatError` | struct |
| `vfx::NkVfxGroupeLumiere` | `vfx::NkVfxLightGroup` | struct |
| `vfx::NkVfxModuleDistorsion` | `vfx::NkVfxModuleDistortion` | struct |
| `vfx::NkVfxModuleEclairage` | `vfx::NkVfxModuleLighting` | struct |
| `vfx::NkVfxModuleImages` | `vfx::NkVfxModuleFlipbook` | struct |
| `vfx::NkVfxModuleLumiere` | `vfx::NkVfxModuleLight` | struct |
| `vfx::NkVfxModuleSous` | `vfx::NkVfxModuleSubEmitter` | struct |
| `vfx::NkVfxModuleTrainee` | `vfx::NkVfxModuleTrail` | struct |
| `vfx::NkVfxModuleVent` | `vfx::NkVfxModuleWind` | struct |
| `vfx::NkVfxParticule` | `vfx::NkVfxParticle` | struct |
| `vfx::NkVfxPointApercu` | `vfx::NkVfxPreviewPoint` | struct |
| `vfx::NkVfxProducteur::EtatEmetteur` | `vfx::NkVfxProducer::EmitterState` | struct |
| `vfx::NkVfxProducteur::Evenement` | `vfx::NkVfxProducer::Event` | struct |
| `vfx::NkVfxRectImage` | `vfx::NkVfxFrameRect` | struct |
| `vfx::NkVfxResume` | `vfx::NkVfxSummary` | struct |
| `vfx::NkVfxSysteme` | `vfx::NkVfxSystem` | struct |
| `vfx::NkVfxZoneDistorsion` | `vfx::NkVfxDistortionZone` | struct |
| `vfx::NkVfxEspace` | `vfx::NkVfxSpace` | enum |
| `vfx::NkVfxForme` | `vfx::NkVfxShape` | enum |
| `vfx::NkVfxDimension::NK_25D` | `vfx::NkVfxDimension::NK_VfxDimension_25D` | enum value |
| `vfx::NkVfxDimension::NK_2D` | `vfx::NkVfxDimension::NK_VfxDimension_2D` | enum value |
| `vfx::NkVfxDimension::NK_3D` | `vfx::NkVfxDimension::NK_VfxDimension_3D` | enum value |
| `vfx::NkVfxEspace::NK_LOCAL` | `vfx::NkVfxSpace::NK_VfxSpace_Local` | enum value |
| `vfx::NkVfxEspace::NK_MONDE` | `vfx::NkVfxSpace::NK_VfxSpace_World` | enum value |
| `vfx::NkVfxForme::NK_DOUCE` | `vfx::NkVfxShape::NK_VfxShape_Soft` | enum value |
| `vfx::NkVfxForme::NK_PLEINE` | `vfx::NkVfxShape::NK_VfxShape_Solid` | enum value |
| `vfx::NkVfxForme::NK_RUBAN` | `vfx::NkVfxShape::NK_VfxShape_Ribbon` | enum value |
| `vfx::NkVfxForme::NK_TRAIT` | `vfx::NkVfxShape::NK_VfxShape_Streak` | enum value |
| `vfx::NkVfxInterpolation::NK_LINEAIRE` | `vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear` | enum value |
| `vfx::NkVfxInterpolation::NK_LISSE` | `vfx::NkVfxInterpolation::NK_VfxInterpolation_Smooth` | enum value |
| `vfx::NkVfxInterpolation::NK_PALIER` | `vfx::NkVfxInterpolation::NK_VfxInterpolation_Step` | enum value |
| `vfx::NkVfxZone::NK_BOITE` | `vfx::NkVfxZone::NK_VfxZone_Box` | enum value |
| `vfx::NkVfxZone::NK_DISQUE` | `vfx::NkVfxZone::NK_VfxZone_Disc` | enum value |
| `vfx::NkVfxZone::NK_LIGNE` | `vfx::NkVfxZone::NK_VfxZone_Line` | enum value |
| `vfx::NkVfxZone::NK_POINT` | `vfx::NkVfxZone::NK_VfxZone_Point` | enum value |
| `vfx::NkVfxConstruireRuban` | `vfx::NkVfxBuildRibbon` | function |
| `vfx::NkVfxCourbeValide` | `vfx::NkVfxCurveValid` | function |
| `vfx::NkVfxDansZone` | `vfx::NkVfxInZone` | function |
| `vfx::NkVfxDecalageDistorsion` | `vfx::NkVfxDistortionOffset` | function |
| `vfx::NkVfxDecrire` | `vfx::NkVfxDescribe` | function |
| `vfx::NkVfxDegradeValide` | `vfx::NkVfxGradientValid` | function |
| `vfx::NkVfxEcrireTexte` | `vfx::NkVfxWriteText` | function |
| `vfx::NkVfxEffetNeuf` | `vfx::NkVfxNewEffect` | function |
| `vfx::NkVfxEvaluer` | `vfx::NkVfxEvaluate` | function |
| `vfx::NkVfxImageAuTemps` | `vfx::NkVfxFrameAtTime` | function |
| `vfx::NkVfxImagesTotal` | `vfx::NkVfxFrameCount` | function |
| `vfx::NkVfxImagesValide` | `vfx::NkVfxFlipbookValid` | function |
| `vfx::NkVfxInstantane` | `vfx::NkVfxSnapshot` | function |
| `vfx::NkVfxLireTexte` | `vfx::NkVfxReadText` | function |
| `vfx::NkVfxPhaseDeGraine` | `vfx::NkVfxSeedPhase` | function |
| `vfx::NkVfxRectDeImage` | `vfx::NkVfxFrameRectOf` | function |
| `vfx::NkVfxRegrouperEmissions` | `vfx::NkVfxGroupEmissions` | function |
| `vfx::NkVfxResumer` | `vfx::NkVfxSummarize` | function |
| `vfx::NkVfxProducteur::Annoncer` | `vfx::NkVfxProducer::QueueEvent` | method |
| `vfx::NkVfxProducteur::Avancer` | `vfx::NkVfxProducer::Advance` | method |
| `vfx::NkVfxProducteur::Bilan` | `vfx::NkVfxProducer::Stats` | method |
| `vfx::NkVfxProducteur::Commencer` | `vfx::NkVfxProducer::Start` | method |
| `vfx::NkVfxProducteur::Habiller` | `vfx::NkVfxProducer::UpdateAppearance` | method |
| `vfx::NkVfxProducteur::Naitre` | `vfx::NkVfxProducer::Spawn` | method |
| `vfx::NkVfxProducteur::Nb` | `vfx::NkVfxProducer::Count` | method |
| `vfx::NkVfxProducteur::Particules` | `vfx::NkVfxProducer::Particles` | method |
| `vfx::NkVfxProducteur::Pas` | `vfx::NkVfxProducer::Step` | method |
| `vfx::NkVfxBilanGroupes::debordes` | `vfx::NkVfxGroupingStats::overflowed` | field |
| `vfx::NkVfxBilanGroupes::fusionnes` | `vfx::NkVfxGroupingStats::merged` | field |
| `vfx::NkVfxBilanGroupes::groupes` | `vfx::NkVfxGroupingStats::groups` | field |
| `vfx::NkVfxBilanProducteur::evenementsPerdus` | `vfx::NkVfxProducerStats::lostEvents` | field |
| `vfx::NkVfxBilanProducteur::morts` | `vfx::NkVfxProducerStats::deaths` | field |
| `vfx::NkVfxBilanProducteur::naissances` | `vfx::NkVfxProducerStats::births` | field |
| `vfx::NkVfxBilanProducteur::pas` | `vfx::NkVfxProducerStats::steps` | field |
| `vfx::NkVfxBilanProducteur::pasJetes` | `vfx::NkVfxProducerStats::droppedSteps` | field |
| `vfx::NkVfxBilanProducteur::refuseesEmetteur` | `vfx::NkVfxProducerStats::rejectedByEmitter` | field |
| `vfx::NkVfxBilanProducteur::refuseesPlafond` | `vfx::NkVfxProducerStats::rejectedByCap` | field |
| `vfx::NkVfxBilanProducteur::sousNees` | `vfx::NkVfxProducerStats::subBirths` | field |
| `vfx::NkVfxCleCouleur::couleur` | `vfx::NkVfxColorKey::color` | field |
| `vfx::NkVfxCourbe::cles` | `vfx::NkVfxCurve::keys` | field |
| `vfx::NkVfxCourbe::nb` | `vfx::NkVfxCurve::count` | field |
| `vfx::NkVfxDegrade::cles` | `vfx::NkVfxGradient::keys` | field |
| `vfx::NkVfxDegrade::nb` | `vfx::NkVfxGradient::count` | field |
| `vfx::NkVfxEmetteur::additif` | `vfx::NkVfxEmitter::additive` | field |
| `vfx::NkVfxEmetteur::boucle` | `vfx::NkVfxEmitter::loop` | field |
| `vfx::NkVfxEmetteur::couleurDebut` | `vfx::NkVfxEmitter::startColor` | field |
| `vfx::NkVfxEmetteur::couleurFin` | `vfx::NkVfxEmitter::endColor` | field |
| `vfx::NkVfxEmetteur::couleurMilieu` | `vfx::NkVfxEmitter::midColor` | field |
| `vfx::NkVfxEmetteur::courbeRotation` | `vfx::NkVfxEmitter::rotationCurve` | field |
| `vfx::NkVfxEmetteur::courbeTaille` | `vfx::NkVfxEmitter::sizeCurve` | field |
| `vfx::NkVfxEmetteur::courbeVitesse` | `vfx::NkVfxEmitter::speedCurve` | field |
| `vfx::NkVfxEmetteur::debit` | `vfx::NkVfxEmitter::spawnRate` | field |
| `vfx::NkVfxEmetteur::decalageX` | `vfx::NkVfxEmitter::offsetX` | field |
| `vfx::NkVfxEmetteur::decalageY` | `vfx::NkVfxEmitter::offsetY` | field |
| `vfx::NkVfxEmetteur::degrade` | `vfx::NkVfxEmitter::gradient` | field |
| `vfx::NkVfxEmetteur::dispersion` | `vfx::NkVfxEmitter::spread` | field |
| `vfx::NkVfxEmetteur::distorsion` | `vfx::NkVfxEmitter::distortion` | field |
| `vfx::NkVfxEmetteur::duree` | `vfx::NkVfxEmitter::duration` | field |
| `vfx::NkVfxEmetteur::eclairage` | `vfx::NkVfxEmitter::lighting` | field |
| `vfx::NkVfxEmetteur::forme` | `vfx::NkVfxEmitter::shape` | field |
| `vfx::NkVfxEmetteur::frein` | `vfx::NkVfxEmitter::drag` | field |
| `vfx::NkVfxEmetteur::graine` | `vfx::NkVfxEmitter::seed` | field |
| `vfx::NkVfxEmetteur::gravite` | `vfx::NkVfxEmitter::gravity` | field |
| `vfx::NkVfxEmetteur::graviteX` | `vfx::NkVfxEmitter::gravityX` | field |
| `vfx::NkVfxEmetteur::images` | `vfx::NkVfxEmitter::flipbook` | field |
| `vfx::NkVfxEmetteur::largeurZone` | `vfx::NkVfxEmitter::zoneWidth` | field |
| `vfx::NkVfxEmetteur::lumiere` | `vfx::NkVfxEmitter::light` | field |
| `vfx::NkVfxEmetteur::maxParticules` | `vfx::NkVfxEmitter::maxParticles` | field |
| `vfx::NkVfxEmetteur::nom` | `vfx::NkVfxEmitter::name` | field |
| `vfx::NkVfxEmetteur::rafale` | `vfx::NkVfxEmitter::burst` | field |
| `vfx::NkVfxEmetteur::rayonZone` | `vfx::NkVfxEmitter::zoneRadius` | field |
| `vfx::NkVfxEmetteur::sousMort` | `vfx::NkVfxEmitter::subOnDeath` | field |
| `vfx::NkVfxEmetteur::sousNaissance` | `vfx::NkVfxEmitter::subOnBirth` | field |
| `vfx::NkVfxEmetteur::tailleDebut` | `vfx::NkVfxEmitter::startSize` | field |
| `vfx::NkVfxEmetteur::tailleFin` | `vfx::NkVfxEmitter::endSize` | field |
| `vfx::NkVfxEmetteur::trainee` | `vfx::NkVfxEmitter::trail` | field |
| `vfx::NkVfxEmetteur::vent` | `vfx::NkVfxEmitter::wind` | field |
| `vfx::NkVfxEmetteur::vieMax` | `vfx::NkVfxEmitter::maxLife` | field |
| `vfx::NkVfxEmetteur::vieMin` | `vfx::NkVfxEmitter::minLife` | field |
| `vfx::NkVfxEmetteur::vitesseMax` | `vfx::NkVfxEmitter::maxSpeed` | field |
| `vfx::NkVfxEmetteur::vitesseMin` | `vfx::NkVfxEmitter::minSpeed` | field |
| `vfx::NkVfxErreurFormat::ligne` | `vfx::NkVfxFormatError::line` | field |
| `vfx::NkVfxErreurFormat::raison` | `vfx::NkVfxFormatError::reason` | field |
| `vfx::NkVfxGroupeLumiere::nb` | `vfx::NkVfxLightGroup::count` | field |
| `vfx::NkVfxGroupeLumiere::poids` | `vfx::NkVfxLightGroup::weight` | field |
| `vfx::NkVfxModuleDistorsion::bord` | `vfx::NkVfxModuleDistortion::edge` | field |
| `vfx::NkVfxModuleDistorsion::force` | `vfx::NkVfxModuleDistortion::strength` | field |
| `vfx::NkVfxModuleDistorsion::graine` | `vfx::NkVfxModuleDistortion::seed` | field |
| `vfx::NkVfxModuleDistorsion::longueur` | `vfx::NkVfxModuleDistortion::length` | field |
| `vfx::NkVfxModuleDistorsion::pas` | `vfx::NkVfxModuleDistortion::step` | field |
| `vfx::NkVfxModuleDistorsion::suitEmetteur` | `vfx::NkVfxModuleDistortion::followsEmitter` | field |
| `vfx::NkVfxModuleDistorsion::vitesse` | `vfx::NkVfxModuleDistortion::speed` | field |
| `vfx::NkVfxModuleEclairage::couleur` | `vfx::NkVfxModuleLighting::color` | field |
| `vfx::NkVfxModuleEclairage::intensite` | `vfx::NkVfxModuleLighting::intensity` | field |
| `vfx::NkVfxModuleEclairage::ombres` | `vfx::NkVfxModuleLighting::shadows` | field |
| `vfx::NkVfxModuleEclairage::portee` | `vfx::NkVfxModuleLighting::range` | field |
| `vfx::NkVfxModuleEclairage::scintillement` | `vfx::NkVfxModuleLighting::flicker` | field |
| `vfx::NkVfxModuleImages::boucle` | `vfx::NkVfxModuleFlipbook::loop` | field |
| `vfx::NkVfxModuleImages::cadence` | `vfx::NkVfxModuleFlipbook::frameRate` | field |
| `vfx::NkVfxModuleImages::colonnes` | `vfx::NkVfxModuleFlipbook::columns` | field |
| `vfx::NkVfxModuleImages::hasard` | `vfx::NkVfxModuleFlipbook::randomStart` | field |
| `vfx::NkVfxModuleImages::lignes` | `vfx::NkVfxModuleFlipbook::rows` | field |
| `vfx::NkVfxModuleImages::nombre` | `vfx::NkVfxModuleFlipbook::count` | field |
| `vfx::NkVfxModuleLumiere::cellule` | `vfx::NkVfxModuleLight::cell` | field |
| `vfx::NkVfxModuleLumiere::chaleur` | `vfx::NkVfxModuleLight::heat` | field |
| `vfx::NkVfxModuleLumiere::couleur` | `vfx::NkVfxModuleLight::color` | field |
| `vfx::NkVfxModuleLumiere::groupesMax` | `vfx::NkVfxModuleLight::maxGroups` | field |
| `vfx::NkVfxModuleLumiere::intensite` | `vfx::NkVfxModuleLight::intensity` | field |
| `vfx::NkVfxModuleLumiere::portee` | `vfx::NkVfxModuleLight::range` | field |
| `vfx::NkVfxModuleSous::cible` | `vfx::NkVfxModuleSubEmitter::target` | field |
| `vfx::NkVfxModuleSous::heritage` | `vfx::NkVfxModuleSubEmitter::inheritVelocity` | field |
| `vfx::NkVfxModuleSous::nombre` | `vfx::NkVfxModuleSubEmitter::count` | field |
| `vfx::NkVfxModuleTrainee::intervalle` | `vfx::NkVfxModuleTrail::interval` | field |
| `vfx::NkVfxModuleTrainee::largeur` | `vfx::NkVfxModuleTrail::width` | field |
| `vfx::NkVfxModuleTrainee::opacite` | `vfx::NkVfxModuleTrail::opacity` | field |
| `vfx::NkVfxModuleVent::prise` | `vfx::NkVfxModuleWind::influence` | field |
| `vfx::NkVfxModuleVent::souffle` | `vfx::NkVfxModuleWind::gust` | field |
| `vfx::NkVfxParticule::couleur` | `vfx::NkVfxParticle::color` | field |
| `vfx::NkVfxParticule::emetteur` | `vfx::NkVfxParticle::emitter` | field |
| `vfx::NkVfxParticule::image` | `vfx::NkVfxParticle::frame` | field |
| `vfx::NkVfxParticule::indice` | `vfx::NkVfxParticle::index` | field |
| `vfx::NkVfxParticule::taille` | `vfx::NkVfxParticle::size` | field |
| `vfx::NkVfxParticule::tirage` | `vfx::NkVfxParticle::draw` | field |
| `vfx::NkVfxParticule::vie` | `vfx::NkVfxParticle::life` | field |
| `vfx::NkVfxPointApercu::additif` | `vfx::NkVfxPreviewPoint::additive` | field |
| `vfx::NkVfxPointApercu::couleur` | `vfx::NkVfxPreviewPoint::color` | field |
| `vfx::NkVfxPointApercu::emetteur` | `vfx::NkVfxPreviewPoint::emitter` | field |
| `vfx::NkVfxPointApercu::forme` | `vfx::NkVfxPreviewPoint::shape` | field |
| `vfx::NkVfxPointApercu::rayon` | `vfx::NkVfxPreviewPoint::radius` | field |
| `vfx::NkVfxProducteur::EtatEmetteur::accumulateur` | `vfx::NkVfxProducer::EmitterState::accumulator` | field |
| `vfx::NkVfxProducteur::EtatEmetteur::cle` | `vfx::NkVfxProducer::EmitterState::key` | field |
| `vfx::NkVfxProducteur::EtatEmetteur::naissances` | `vfx::NkVfxProducer::EmitterState::births` | field |
| `vfx::NkVfxProducteur::EtatEmetteur::rafaleFaite` | `vfx::NkVfxProducer::EmitterState::burstDone` | field |
| `vfx::NkVfxProducteur::EtatEmetteur::vivantes` | `vfx::NkVfxProducer::EmitterState::alive` | field |
| `vfx::NkVfxProducteur::Evenement::cible` | `vfx::NkVfxProducer::Event::target` | field |
| `vfx::NkVfxProducteur::Evenement::cle` | `vfx::NkVfxProducer::Event::key` | field |
| `vfx::NkVfxProducteur::Evenement::indice` | `vfx::NkVfxProducer::Event::index` | field |
| `vfx::NkVfxProducteur::Evenement::mort` | `vfx::NkVfxProducer::Event::onDeath` | field |
| `vfx::NkVfxProducteur::mBilan` | `vfx::NkVfxProducer::mStats` | field |
| `vfx::NkVfxProducteur::mCapacite` | `vfx::NkVfxProducer::mCapacity` | field |
| `vfx::NkVfxProducteur::mCibleMort` | `vfx::NkVfxProducer::mDeathTarget` | field |
| `vfx::NkVfxProducteur::mCibleNaissance` | `vfx::NkVfxProducer::mBirthTarget` | field |
| `vfx::NkVfxProducteur::mEtats` | `vfx::NkVfxProducer::mStates` | field |
| `vfx::NkVfxProducteur::mEvenements` | `vfx::NkVfxProducer::mEvents` | field |
| `vfx::NkVfxProducteur::mNb` | `vfx::NkVfxProducer::mCount` | field |
| `vfx::NkVfxProducteur::mNbEvenements` | `vfx::NkVfxProducer::mEventCount` | field |
| `vfx::NkVfxProducteur::mPlafond` | `vfx::NkVfxProducer::mCap` | field |
| `vfx::NkVfxProducteur::mReservoir` | `vfx::NkVfxProducer::mPool` | field |
| `vfx::NkVfxProducteur::mReste` | `vfx::NkVfxProducer::mRemainder` | field |
| `vfx::NkVfxProducteur::mSysteme` | `vfx::NkVfxProducer::mSystem` | field |
| `vfx::NkVfxResume::distorsions` | `vfx::NkVfxSummary::distortions` | field |
| `vfx::NkVfxResume::emetteurs` | `vfx::NkVfxSummary::emitters` | field |
| `vfx::NkVfxResume::lumieres` | `vfx::NkVfxSummary::lights` | field |
| `vfx::NkVfxResume::plafond` | `vfx::NkVfxSummary::cap` | field |
| `vfx::NkVfxResume::trainees` | `vfx::NkVfxSummary::trails` | field |
| `vfx::NkVfxSysteme::emetteurs` | `vfx::NkVfxSystem::emitters` | field |
| `vfx::NkVfxSysteme::espace` | `vfx::NkVfxSystem::space` | field |
| `vfx::NkVfxSysteme::graine` | `vfx::NkVfxSystem::seed` | field |
| `vfx::NkVfxSysteme::nbEmetteurs` | `vfx::NkVfxSystem::emitterCount` | field |
| `vfx::NkVfxSysteme::plafond` | `vfx::NkVfxSystem::cap` | field |
| `vfx::NkVfxZoneDistorsion::bord` | `vfx::NkVfxDistortionZone::edge` | field |
| `vfx::NkVfxZoneDistorsion::force` | `vfx::NkVfxDistortionZone::strength` | field |
| `vfx::NkVfxZoneDistorsion::longueur` | `vfx::NkVfxDistortionZone::length` | field |
| `vfx::NkVfxZoneDistorsion::temps` | `vfx::NkVfxDistortionZone::time` | field |
| `vfx::NkVfxZoneDistorsion::vitesse` | `vfx::NkVfxDistortionZone::speed` | field |
| `vfx::NK_VFX_APERCU_POINTS` | `vfx::NK_VFX_PREVIEW_POINTS` | variable |
| `vfx::NK_VFX_CLES_MAX` | `vfx::NK_VFX_KEYS_MAX` | variable |
| `vfx::NK_VFX_EMETTEURS_MAX` | `vfx::NK_VFX_EMITTERS_MAX` | variable |
| `vfx::NK_VFX_EVENEMENTS_MAX` | `vfx::NK_VFX_EVENTS_MAX` | variable |
| `vfx::NK_VFX_GROUPES_TRAVAIL` | `vfx::NK_VFX_WORKING_GROUPS` | variable |
| `vfx::NK_VFX_NOM_MAX` | `vfx::NK_VFX_NAME_MAX` | variable |
| `vfx::NK_VFX_PAS` | `vfx::NK_VFX_STEP` | variable |
| `vfx::NK_VFX_PAS_PAR_APPEL_MAX` | `vfx::NK_VFX_STEPS_PER_CALL_MAX` | variable |
| `vfx::NK_VFX_PLANCHE_COTE_MAX` | `vfx::NK_VFX_FLIPBOOK_SIDE_MAX` | variable |
| `vfx::NK_VFX_RUBAN_POINTS_MAX` | `vfx::NK_VFX_RIBBON_POINTS_MAX` | variable |
| `vfx::NK_VFX_SOUS_NOMBRE_MAX` | `vfx::NK_VFX_SUB_COUNT_MAX` | variable |
| `__NKENTSEU_NKVFXCORE_NKVFXAPERCU_H__` | `__NKENTSEU_NKVFXCORE_NKVFXPREVIEW_H__` | macro |
| `__NKENTSEU_NKVFXCORE_NKVFXCOURBE_H__` | `__NKENTSEU_NKVFXCORE_NKVFXCURVE_H__` | macro |
| `__NKENTSEU_NKVFXCORE_NKVFXNOYAU2D_H__` | `__NKENTSEU_NKVFXCORE_NKVFXKERNEL2D_H__` | macro |
| `__NKENTSEU_NKVFXCORE_NKVFXPLANCHE_H__` | `__NKENTSEU_NKVFXCORE_NKVFXFLIPBOOK_H__` | macro |
| `__NKENTSEU_NKVFXCORE_NKVFXPRODUCTEUR_H__` | `__NKENTSEU_NKVFXCORE_NKVFXPRODUCER_H__` | macro |
| `NK_DIFF_COURBE` | `NK_DIFF_CURVE` | macro |
| `NK_DIFF_SOUS` | `NK_DIFF_SUB` | macro |
| `NK_VFX_CHAMP_E` | `NK_VFX_FIELD_E` | macro |
| `NK_VFX_CHAMP_E2` | `NK_VFX_FIELD_E2` | macro |
| `NK_VFX_CHAMP_S` | `NK_VFX_FIELD_S` | macro |
| `NK_VFX_DRAPEAU` | `NK_VFX_FLAG` | macro |
| `NK_VFX_NB` | `NK_VFX_COUNT` | macro |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxApercu.h` | `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxPreview.h` |
| `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxCourbe.h` | `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxCurve.h` |
| `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxNoyau2D.h` | `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxKernel2D.h` |
| `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxPlanche.h` | `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxFlipbook.h` |
| `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxProducteur.h` | `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxProducer.h` |
