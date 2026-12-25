---
titre: Migration de NKVFXCore : anciens et nouveaux noms
resume: Les anciens noms de NKVFXCore et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkvfxcore
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `vfx::NkVfxProducteur` | `vfx::NkVfxProducer` | classe |
| `vfx::NkVfxBilanGroupes` | `vfx::NkVfxGroupingStats` | structure |
| `vfx::NkVfxBilanProducteur` | `vfx::NkVfxProducerStats` | structure |
| `vfx::NkVfxBoiteApercu` | `vfx::NkVfxPreviewBox` | structure |
| `vfx::NkVfxCle` | `vfx::NkVfxKey` | structure |
| `vfx::NkVfxCleCouleur` | `vfx::NkVfxColorKey` | structure |
| `vfx::NkVfxCourbe` | `vfx::NkVfxCurve` | structure |
| `vfx::NkVfxDegrade` | `vfx::NkVfxGradient` | structure |
| `vfx::NkVfxEmetteur` | `vfx::NkVfxEmitter` | structure |
| `vfx::NkVfxErreurFormat` | `vfx::NkVfxFormatError` | structure |
| `vfx::NkVfxGroupeLumiere` | `vfx::NkVfxLightGroup` | structure |
| `vfx::NkVfxModuleDistorsion` | `vfx::NkVfxModuleDistortion` | structure |
| `vfx::NkVfxModuleEclairage` | `vfx::NkVfxModuleLighting` | structure |
| `vfx::NkVfxModuleImages` | `vfx::NkVfxModuleFlipbook` | structure |
| `vfx::NkVfxModuleLumiere` | `vfx::NkVfxModuleLight` | structure |
| `vfx::NkVfxModuleSous` | `vfx::NkVfxModuleSubEmitter` | structure |
| `vfx::NkVfxModuleTrainee` | `vfx::NkVfxModuleTrail` | structure |
| `vfx::NkVfxModuleVent` | `vfx::NkVfxModuleWind` | structure |
| `vfx::NkVfxParticule` | `vfx::NkVfxParticle` | structure |
| `vfx::NkVfxPointApercu` | `vfx::NkVfxPreviewPoint` | structure |
| `vfx::NkVfxProducteur::EtatEmetteur` | `vfx::NkVfxProducer::EmitterState` | structure |
| `vfx::NkVfxProducteur::Evenement` | `vfx::NkVfxProducer::Event` | structure |
| `vfx::NkVfxRectImage` | `vfx::NkVfxFrameRect` | structure |
| `vfx::NkVfxResume` | `vfx::NkVfxSummary` | structure |
| `vfx::NkVfxSysteme` | `vfx::NkVfxSystem` | structure |
| `vfx::NkVfxZoneDistorsion` | `vfx::NkVfxDistortionZone` | structure |
| `vfx::NkVfxEspace` | `vfx::NkVfxSpace` | énumération |
| `vfx::NkVfxForme` | `vfx::NkVfxShape` | énumération |
| `vfx::NkVfxDimension::NK_25D` | `vfx::NkVfxDimension::NK_VfxDimension_25D` | valeur d'énumération |
| `vfx::NkVfxDimension::NK_2D` | `vfx::NkVfxDimension::NK_VfxDimension_2D` | valeur d'énumération |
| `vfx::NkVfxDimension::NK_3D` | `vfx::NkVfxDimension::NK_VfxDimension_3D` | valeur d'énumération |
| `vfx::NkVfxEspace::NK_LOCAL` | `vfx::NkVfxSpace::NK_VfxSpace_Local` | valeur d'énumération |
| `vfx::NkVfxEspace::NK_MONDE` | `vfx::NkVfxSpace::NK_VfxSpace_World` | valeur d'énumération |
| `vfx::NkVfxForme::NK_DOUCE` | `vfx::NkVfxShape::NK_VfxShape_Soft` | valeur d'énumération |
| `vfx::NkVfxForme::NK_PLEINE` | `vfx::NkVfxShape::NK_VfxShape_Solid` | valeur d'énumération |
| `vfx::NkVfxForme::NK_RUBAN` | `vfx::NkVfxShape::NK_VfxShape_Ribbon` | valeur d'énumération |
| `vfx::NkVfxForme::NK_TRAIT` | `vfx::NkVfxShape::NK_VfxShape_Streak` | valeur d'énumération |
| `vfx::NkVfxInterpolation::NK_LINEAIRE` | `vfx::NkVfxInterpolation::NK_VfxInterpolation_Linear` | valeur d'énumération |
| `vfx::NkVfxInterpolation::NK_LISSE` | `vfx::NkVfxInterpolation::NK_VfxInterpolation_Smooth` | valeur d'énumération |
| `vfx::NkVfxInterpolation::NK_PALIER` | `vfx::NkVfxInterpolation::NK_VfxInterpolation_Step` | valeur d'énumération |
| `vfx::NkVfxZone::NK_BOITE` | `vfx::NkVfxZone::NK_VfxZone_Box` | valeur d'énumération |
| `vfx::NkVfxZone::NK_DISQUE` | `vfx::NkVfxZone::NK_VfxZone_Disc` | valeur d'énumération |
| `vfx::NkVfxZone::NK_LIGNE` | `vfx::NkVfxZone::NK_VfxZone_Line` | valeur d'énumération |
| `vfx::NkVfxZone::NK_POINT` | `vfx::NkVfxZone::NK_VfxZone_Point` | valeur d'énumération |
| `vfx::NkVfxConstruireRuban` | `vfx::NkVfxBuildRibbon` | fonction |
| `vfx::NkVfxCourbeValide` | `vfx::NkVfxCurveValid` | fonction |
| `vfx::NkVfxDansZone` | `vfx::NkVfxInZone` | fonction |
| `vfx::NkVfxDecalageDistorsion` | `vfx::NkVfxDistortionOffset` | fonction |
| `vfx::NkVfxDecrire` | `vfx::NkVfxDescribe` | fonction |
| `vfx::NkVfxDegradeValide` | `vfx::NkVfxGradientValid` | fonction |
| `vfx::NkVfxEcrireTexte` | `vfx::NkVfxWriteText` | fonction |
| `vfx::NkVfxEffetNeuf` | `vfx::NkVfxNewEffect` | fonction |
| `vfx::NkVfxEvaluer` | `vfx::NkVfxEvaluate` | fonction |
| `vfx::NkVfxImageAuTemps` | `vfx::NkVfxFrameAtTime` | fonction |
| `vfx::NkVfxImagesTotal` | `vfx::NkVfxFrameCount` | fonction |
| `vfx::NkVfxImagesValide` | `vfx::NkVfxFlipbookValid` | fonction |
| `vfx::NkVfxInstantane` | `vfx::NkVfxSnapshot` | fonction |
| `vfx::NkVfxLireTexte` | `vfx::NkVfxReadText` | fonction |
| `vfx::NkVfxPhaseDeGraine` | `vfx::NkVfxSeedPhase` | fonction |
| `vfx::NkVfxRectDeImage` | `vfx::NkVfxFrameRectOf` | fonction |
| `vfx::NkVfxRegrouperEmissions` | `vfx::NkVfxGroupEmissions` | fonction |
| `vfx::NkVfxResumer` | `vfx::NkVfxSummarize` | fonction |
| `vfx::NkVfxProducteur::Annoncer` | `vfx::NkVfxProducer::QueueEvent` | méthode |
| `vfx::NkVfxProducteur::Avancer` | `vfx::NkVfxProducer::Advance` | méthode |
| `vfx::NkVfxProducteur::Bilan` | `vfx::NkVfxProducer::Stats` | méthode |
| `vfx::NkVfxProducteur::Commencer` | `vfx::NkVfxProducer::Start` | méthode |
| `vfx::NkVfxProducteur::Habiller` | `vfx::NkVfxProducer::UpdateAppearance` | méthode |
| `vfx::NkVfxProducteur::Naitre` | `vfx::NkVfxProducer::Spawn` | méthode |
| `vfx::NkVfxProducteur::Nb` | `vfx::NkVfxProducer::Count` | méthode |
| `vfx::NkVfxProducteur::Particules` | `vfx::NkVfxProducer::Particles` | méthode |
| `vfx::NkVfxProducteur::Pas` | `vfx::NkVfxProducer::Step` | méthode |
| `vfx::NkVfxBilanGroupes::debordes` | `vfx::NkVfxGroupingStats::overflowed` | champ |
| `vfx::NkVfxBilanGroupes::fusionnes` | `vfx::NkVfxGroupingStats::merged` | champ |
| `vfx::NkVfxBilanGroupes::groupes` | `vfx::NkVfxGroupingStats::groups` | champ |
| `vfx::NkVfxBilanProducteur::evenementsPerdus` | `vfx::NkVfxProducerStats::lostEvents` | champ |
| `vfx::NkVfxBilanProducteur::morts` | `vfx::NkVfxProducerStats::deaths` | champ |
| `vfx::NkVfxBilanProducteur::naissances` | `vfx::NkVfxProducerStats::births` | champ |
| `vfx::NkVfxBilanProducteur::pas` | `vfx::NkVfxProducerStats::steps` | champ |
| `vfx::NkVfxBilanProducteur::pasJetes` | `vfx::NkVfxProducerStats::droppedSteps` | champ |
| `vfx::NkVfxBilanProducteur::refuseesEmetteur` | `vfx::NkVfxProducerStats::rejectedByEmitter` | champ |
| `vfx::NkVfxBilanProducteur::refuseesPlafond` | `vfx::NkVfxProducerStats::rejectedByCap` | champ |
| `vfx::NkVfxBilanProducteur::sousNees` | `vfx::NkVfxProducerStats::subBirths` | champ |
| `vfx::NkVfxCleCouleur::couleur` | `vfx::NkVfxColorKey::color` | champ |
| `vfx::NkVfxCourbe::cles` | `vfx::NkVfxCurve::keys` | champ |
| `vfx::NkVfxCourbe::nb` | `vfx::NkVfxCurve::count` | champ |
| `vfx::NkVfxDegrade::cles` | `vfx::NkVfxGradient::keys` | champ |
| `vfx::NkVfxDegrade::nb` | `vfx::NkVfxGradient::count` | champ |
| `vfx::NkVfxEmetteur::additif` | `vfx::NkVfxEmitter::additive` | champ |
| `vfx::NkVfxEmetteur::boucle` | `vfx::NkVfxEmitter::loop` | champ |
| `vfx::NkVfxEmetteur::couleurDebut` | `vfx::NkVfxEmitter::startColor` | champ |
| `vfx::NkVfxEmetteur::couleurFin` | `vfx::NkVfxEmitter::endColor` | champ |
| `vfx::NkVfxEmetteur::couleurMilieu` | `vfx::NkVfxEmitter::midColor` | champ |
| `vfx::NkVfxEmetteur::courbeRotation` | `vfx::NkVfxEmitter::rotationCurve` | champ |
| `vfx::NkVfxEmetteur::courbeTaille` | `vfx::NkVfxEmitter::sizeCurve` | champ |
| `vfx::NkVfxEmetteur::courbeVitesse` | `vfx::NkVfxEmitter::speedCurve` | champ |
| `vfx::NkVfxEmetteur::debit` | `vfx::NkVfxEmitter::spawnRate` | champ |
| `vfx::NkVfxEmetteur::decalageX` | `vfx::NkVfxEmitter::offsetX` | champ |
| `vfx::NkVfxEmetteur::decalageY` | `vfx::NkVfxEmitter::offsetY` | champ |
| `vfx::NkVfxEmetteur::degrade` | `vfx::NkVfxEmitter::gradient` | champ |
| `vfx::NkVfxEmetteur::dispersion` | `vfx::NkVfxEmitter::spread` | champ |
| `vfx::NkVfxEmetteur::distorsion` | `vfx::NkVfxEmitter::distortion` | champ |
| `vfx::NkVfxEmetteur::duree` | `vfx::NkVfxEmitter::duration` | champ |
| `vfx::NkVfxEmetteur::eclairage` | `vfx::NkVfxEmitter::lighting` | champ |
| `vfx::NkVfxEmetteur::forme` | `vfx::NkVfxEmitter::shape` | champ |
| `vfx::NkVfxEmetteur::frein` | `vfx::NkVfxEmitter::drag` | champ |
| `vfx::NkVfxEmetteur::graine` | `vfx::NkVfxEmitter::seed` | champ |
| `vfx::NkVfxEmetteur::gravite` | `vfx::NkVfxEmitter::gravity` | champ |
| `vfx::NkVfxEmetteur::graviteX` | `vfx::NkVfxEmitter::gravityX` | champ |
| `vfx::NkVfxEmetteur::images` | `vfx::NkVfxEmitter::flipbook` | champ |
| `vfx::NkVfxEmetteur::largeurZone` | `vfx::NkVfxEmitter::zoneWidth` | champ |
| `vfx::NkVfxEmetteur::lumiere` | `vfx::NkVfxEmitter::light` | champ |
| `vfx::NkVfxEmetteur::maxParticules` | `vfx::NkVfxEmitter::maxParticles` | champ |
| `vfx::NkVfxEmetteur::nom` | `vfx::NkVfxEmitter::name` | champ |
| `vfx::NkVfxEmetteur::rafale` | `vfx::NkVfxEmitter::burst` | champ |
| `vfx::NkVfxEmetteur::rayonZone` | `vfx::NkVfxEmitter::zoneRadius` | champ |
| `vfx::NkVfxEmetteur::sousMort` | `vfx::NkVfxEmitter::subOnDeath` | champ |
| `vfx::NkVfxEmetteur::sousNaissance` | `vfx::NkVfxEmitter::subOnBirth` | champ |
| `vfx::NkVfxEmetteur::tailleDebut` | `vfx::NkVfxEmitter::startSize` | champ |
| `vfx::NkVfxEmetteur::tailleFin` | `vfx::NkVfxEmitter::endSize` | champ |
| `vfx::NkVfxEmetteur::trainee` | `vfx::NkVfxEmitter::trail` | champ |
| `vfx::NkVfxEmetteur::vent` | `vfx::NkVfxEmitter::wind` | champ |
| `vfx::NkVfxEmetteur::vieMax` | `vfx::NkVfxEmitter::maxLife` | champ |
| `vfx::NkVfxEmetteur::vieMin` | `vfx::NkVfxEmitter::minLife` | champ |
| `vfx::NkVfxEmetteur::vitesseMax` | `vfx::NkVfxEmitter::maxSpeed` | champ |
| `vfx::NkVfxEmetteur::vitesseMin` | `vfx::NkVfxEmitter::minSpeed` | champ |
| `vfx::NkVfxErreurFormat::ligne` | `vfx::NkVfxFormatError::line` | champ |
| `vfx::NkVfxErreurFormat::raison` | `vfx::NkVfxFormatError::reason` | champ |
| `vfx::NkVfxGroupeLumiere::nb` | `vfx::NkVfxLightGroup::count` | champ |
| `vfx::NkVfxGroupeLumiere::poids` | `vfx::NkVfxLightGroup::weight` | champ |
| `vfx::NkVfxModuleDistorsion::bord` | `vfx::NkVfxModuleDistortion::edge` | champ |
| `vfx::NkVfxModuleDistorsion::force` | `vfx::NkVfxModuleDistortion::strength` | champ |
| `vfx::NkVfxModuleDistorsion::graine` | `vfx::NkVfxModuleDistortion::seed` | champ |
| `vfx::NkVfxModuleDistorsion::longueur` | `vfx::NkVfxModuleDistortion::length` | champ |
| `vfx::NkVfxModuleDistorsion::pas` | `vfx::NkVfxModuleDistortion::step` | champ |
| `vfx::NkVfxModuleDistorsion::suitEmetteur` | `vfx::NkVfxModuleDistortion::followsEmitter` | champ |
| `vfx::NkVfxModuleDistorsion::vitesse` | `vfx::NkVfxModuleDistortion::speed` | champ |
| `vfx::NkVfxModuleEclairage::couleur` | `vfx::NkVfxModuleLighting::color` | champ |
| `vfx::NkVfxModuleEclairage::intensite` | `vfx::NkVfxModuleLighting::intensity` | champ |
| `vfx::NkVfxModuleEclairage::ombres` | `vfx::NkVfxModuleLighting::shadows` | champ |
| `vfx::NkVfxModuleEclairage::portee` | `vfx::NkVfxModuleLighting::range` | champ |
| `vfx::NkVfxModuleEclairage::scintillement` | `vfx::NkVfxModuleLighting::flicker` | champ |
| `vfx::NkVfxModuleImages::boucle` | `vfx::NkVfxModuleFlipbook::loop` | champ |
| `vfx::NkVfxModuleImages::cadence` | `vfx::NkVfxModuleFlipbook::frameRate` | champ |
| `vfx::NkVfxModuleImages::colonnes` | `vfx::NkVfxModuleFlipbook::columns` | champ |
| `vfx::NkVfxModuleImages::hasard` | `vfx::NkVfxModuleFlipbook::randomStart` | champ |
| `vfx::NkVfxModuleImages::lignes` | `vfx::NkVfxModuleFlipbook::rows` | champ |
| `vfx::NkVfxModuleImages::nombre` | `vfx::NkVfxModuleFlipbook::count` | champ |
| `vfx::NkVfxModuleLumiere::cellule` | `vfx::NkVfxModuleLight::cell` | champ |
| `vfx::NkVfxModuleLumiere::chaleur` | `vfx::NkVfxModuleLight::heat` | champ |
| `vfx::NkVfxModuleLumiere::couleur` | `vfx::NkVfxModuleLight::color` | champ |
| `vfx::NkVfxModuleLumiere::groupesMax` | `vfx::NkVfxModuleLight::maxGroups` | champ |
| `vfx::NkVfxModuleLumiere::intensite` | `vfx::NkVfxModuleLight::intensity` | champ |
| `vfx::NkVfxModuleLumiere::portee` | `vfx::NkVfxModuleLight::range` | champ |
| `vfx::NkVfxModuleSous::cible` | `vfx::NkVfxModuleSubEmitter::target` | champ |
| `vfx::NkVfxModuleSous::heritage` | `vfx::NkVfxModuleSubEmitter::inheritVelocity` | champ |
| `vfx::NkVfxModuleSous::nombre` | `vfx::NkVfxModuleSubEmitter::count` | champ |
| `vfx::NkVfxModuleTrainee::intervalle` | `vfx::NkVfxModuleTrail::interval` | champ |
| `vfx::NkVfxModuleTrainee::largeur` | `vfx::NkVfxModuleTrail::width` | champ |
| `vfx::NkVfxModuleTrainee::opacite` | `vfx::NkVfxModuleTrail::opacity` | champ |
| `vfx::NkVfxModuleVent::prise` | `vfx::NkVfxModuleWind::influence` | champ |
| `vfx::NkVfxModuleVent::souffle` | `vfx::NkVfxModuleWind::gust` | champ |
| `vfx::NkVfxParticule::couleur` | `vfx::NkVfxParticle::color` | champ |
| `vfx::NkVfxParticule::emetteur` | `vfx::NkVfxParticle::emitter` | champ |
| `vfx::NkVfxParticule::image` | `vfx::NkVfxParticle::frame` | champ |
| `vfx::NkVfxParticule::indice` | `vfx::NkVfxParticle::index` | champ |
| `vfx::NkVfxParticule::taille` | `vfx::NkVfxParticle::size` | champ |
| `vfx::NkVfxParticule::tirage` | `vfx::NkVfxParticle::draw` | champ |
| `vfx::NkVfxParticule::vie` | `vfx::NkVfxParticle::life` | champ |
| `vfx::NkVfxPointApercu::additif` | `vfx::NkVfxPreviewPoint::additive` | champ |
| `vfx::NkVfxPointApercu::couleur` | `vfx::NkVfxPreviewPoint::color` | champ |
| `vfx::NkVfxPointApercu::emetteur` | `vfx::NkVfxPreviewPoint::emitter` | champ |
| `vfx::NkVfxPointApercu::forme` | `vfx::NkVfxPreviewPoint::shape` | champ |
| `vfx::NkVfxPointApercu::rayon` | `vfx::NkVfxPreviewPoint::radius` | champ |
| `vfx::NkVfxProducteur::EtatEmetteur::accumulateur` | `vfx::NkVfxProducer::EmitterState::accumulator` | champ |
| `vfx::NkVfxProducteur::EtatEmetteur::cle` | `vfx::NkVfxProducer::EmitterState::key` | champ |
| `vfx::NkVfxProducteur::EtatEmetteur::naissances` | `vfx::NkVfxProducer::EmitterState::births` | champ |
| `vfx::NkVfxProducteur::EtatEmetteur::rafaleFaite` | `vfx::NkVfxProducer::EmitterState::burstDone` | champ |
| `vfx::NkVfxProducteur::EtatEmetteur::vivantes` | `vfx::NkVfxProducer::EmitterState::alive` | champ |
| `vfx::NkVfxProducteur::Evenement::cible` | `vfx::NkVfxProducer::Event::target` | champ |
| `vfx::NkVfxProducteur::Evenement::cle` | `vfx::NkVfxProducer::Event::key` | champ |
| `vfx::NkVfxProducteur::Evenement::indice` | `vfx::NkVfxProducer::Event::index` | champ |
| `vfx::NkVfxProducteur::Evenement::mort` | `vfx::NkVfxProducer::Event::onDeath` | champ |
| `vfx::NkVfxProducteur::mBilan` | `vfx::NkVfxProducer::mStats` | champ |
| `vfx::NkVfxProducteur::mCapacite` | `vfx::NkVfxProducer::mCapacity` | champ |
| `vfx::NkVfxProducteur::mCibleMort` | `vfx::NkVfxProducer::mDeathTarget` | champ |
| `vfx::NkVfxProducteur::mCibleNaissance` | `vfx::NkVfxProducer::mBirthTarget` | champ |
| `vfx::NkVfxProducteur::mEtats` | `vfx::NkVfxProducer::mStates` | champ |
| `vfx::NkVfxProducteur::mEvenements` | `vfx::NkVfxProducer::mEvents` | champ |
| `vfx::NkVfxProducteur::mNb` | `vfx::NkVfxProducer::mCount` | champ |
| `vfx::NkVfxProducteur::mNbEvenements` | `vfx::NkVfxProducer::mEventCount` | champ |
| `vfx::NkVfxProducteur::mPlafond` | `vfx::NkVfxProducer::mCap` | champ |
| `vfx::NkVfxProducteur::mReservoir` | `vfx::NkVfxProducer::mPool` | champ |
| `vfx::NkVfxProducteur::mReste` | `vfx::NkVfxProducer::mRemainder` | champ |
| `vfx::NkVfxProducteur::mSysteme` | `vfx::NkVfxProducer::mSystem` | champ |
| `vfx::NkVfxResume::distorsions` | `vfx::NkVfxSummary::distortions` | champ |
| `vfx::NkVfxResume::emetteurs` | `vfx::NkVfxSummary::emitters` | champ |
| `vfx::NkVfxResume::lumieres` | `vfx::NkVfxSummary::lights` | champ |
| `vfx::NkVfxResume::plafond` | `vfx::NkVfxSummary::cap` | champ |
| `vfx::NkVfxResume::trainees` | `vfx::NkVfxSummary::trails` | champ |
| `vfx::NkVfxSysteme::emetteurs` | `vfx::NkVfxSystem::emitters` | champ |
| `vfx::NkVfxSysteme::espace` | `vfx::NkVfxSystem::space` | champ |
| `vfx::NkVfxSysteme::graine` | `vfx::NkVfxSystem::seed` | champ |
| `vfx::NkVfxSysteme::nbEmetteurs` | `vfx::NkVfxSystem::emitterCount` | champ |
| `vfx::NkVfxSysteme::plafond` | `vfx::NkVfxSystem::cap` | champ |
| `vfx::NkVfxZoneDistorsion::bord` | `vfx::NkVfxDistortionZone::edge` | champ |
| `vfx::NkVfxZoneDistorsion::force` | `vfx::NkVfxDistortionZone::strength` | champ |
| `vfx::NkVfxZoneDistorsion::longueur` | `vfx::NkVfxDistortionZone::length` | champ |
| `vfx::NkVfxZoneDistorsion::temps` | `vfx::NkVfxDistortionZone::time` | champ |
| `vfx::NkVfxZoneDistorsion::vitesse` | `vfx::NkVfxDistortionZone::speed` | champ |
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

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxApercu.h` | `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxPreview.h` |
| `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxCourbe.h` | `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxCurve.h` |
| `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxNoyau2D.h` | `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxKernel2D.h` |
| `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxPlanche.h` | `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxFlipbook.h` |
| `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxProducteur.h` | `Kernel/Runtime/NKVFXCore/src/NKVFXCore/NkVfxProducer.h` |
