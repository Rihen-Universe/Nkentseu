---
titre: Migration de NKGeometry : anciens et nouveaux noms
resume: Les anciens noms de NKGeometry et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkgeometry
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `geometry::texte` | `geometry::text` | espace de noms |
| `geometry::NkGeoCommande` | `geometry::NkGeoCommand` | structure |
| `geometry::NkGeoParametre` | `geometry::NkGeoParameter` | structure |
| `geometry::NkGeoPersonnage` | `geometry::NkGeoCharacter` | structure |
| `geometry::NkGeoPilote` | `geometry::NkGeoDriver` | structure |
| `geometry::NkGeoValeur` | `geometry::NkGeoValue` | structure |
| `geometry::texte::Lignes` | `geometry::text::Lines` | structure |
| `geometry::NkGeoEcrireNkchar` | `geometry::NkGeoWriteNkchar` | fonction |
| `geometry::NkGeoEvaluer` | `geometry::NkGeoEvaluate` | fonction |
| `geometry::NkGeoIndiceParametre` | `geometry::NkGeoParameterIndex` | fonction |
| `geometry::NkGeoLireDefinitions` | `geometry::NkGeoReadDefinitions` | fonction |
| `geometry::NkGeoLireNkchar` | `geometry::NkGeoReadNkchar` | fonction |
| `geometry::NkGeoValeurDe` | `geometry::NkGeoValueOf` | fonction |
| `geometry::texte::Copier` | `geometry::text::Copy` | fonction |
| `geometry::texte::Egal` | `geometry::text::Equal` | fonction |
| `geometry::texte::Reel` | `geometry::text::Real` | fonction |
| `geometry::texte::Lignes::Suivante` | `geometry::text::Lines::Next` | méthode |
| `geometry::NkGeoCommande::cible` | `geometry::NkGeoCommand::target` | champ |
| `geometry::NkGeoCommande::nv` | `geometry::NkGeoCommand::valueCount` | champ |
| `geometry::NkGeoParametre::categorie` | `geometry::NkGeoParameter::category` | champ |
| `geometry::NkGeoParametre::defaut` | `geometry::NkGeoParameter::defaultValue` | champ |
| `geometry::NkGeoParametre::mn` | `geometry::NkGeoParameter::minValue` | champ |
| `geometry::NkGeoParametre::mx` | `geometry::NkGeoParameter::maxValue` | champ |
| `geometry::NkGeoParametre::pilotes` | `geometry::NkGeoParameter::drivers` | champ |
| `geometry::NkGeoParametre::symetrie` | `geometry::NkGeoParameter::symmetric` | champ |
| `geometry::NkGeoPersonnage::inconnues` | `geometry::NkGeoCharacter::unknownLines` | champ |
| `geometry::NkGeoPersonnage::valeurs` | `geometry::NkGeoCharacter::values` | champ |
| `geometry::NkGeoPilote::cible` | `geometry::NkGeoDriver::target` | champ |
| `geometry::NkGeoPilote::nk` | `geometry::NkGeoDriver::outputCount` | champ |
| `geometry::texte::Lignes::fin` | `geometry::text::Lines::end` | champ |
| `geometry::texte::Lignes::numero` | `geometry::text::Lines::number` | champ |
| `geometry::texte::kJetons` | `geometry::text::kTokens` | variable |
| `geometry::texte::kTailleJeton` | `geometry::text::kTokenSize` | variable |
