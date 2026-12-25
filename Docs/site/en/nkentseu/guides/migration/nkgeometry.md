---
titre: Migrating NKGeometry: former and new names
resume: The former names of NKGeometry and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkgeometry
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `geometry::texte` | `geometry::text` | namespace |
| `geometry::NkGeoCommande` | `geometry::NkGeoCommand` | struct |
| `geometry::NkGeoParametre` | `geometry::NkGeoParameter` | struct |
| `geometry::NkGeoPersonnage` | `geometry::NkGeoCharacter` | struct |
| `geometry::NkGeoPilote` | `geometry::NkGeoDriver` | struct |
| `geometry::NkGeoValeur` | `geometry::NkGeoValue` | struct |
| `geometry::texte::Lignes` | `geometry::text::Lines` | struct |
| `geometry::NkGeoEcrireNkchar` | `geometry::NkGeoWriteNkchar` | function |
| `geometry::NkGeoEvaluer` | `geometry::NkGeoEvaluate` | function |
| `geometry::NkGeoIndiceParametre` | `geometry::NkGeoParameterIndex` | function |
| `geometry::NkGeoLireDefinitions` | `geometry::NkGeoReadDefinitions` | function |
| `geometry::NkGeoLireNkchar` | `geometry::NkGeoReadNkchar` | function |
| `geometry::NkGeoValeurDe` | `geometry::NkGeoValueOf` | function |
| `geometry::texte::Copier` | `geometry::text::Copy` | function |
| `geometry::texte::Egal` | `geometry::text::Equal` | function |
| `geometry::texte::Reel` | `geometry::text::Real` | function |
| `geometry::texte::Lignes::Suivante` | `geometry::text::Lines::Next` | method |
| `geometry::NkGeoCommande::cible` | `geometry::NkGeoCommand::target` | field |
| `geometry::NkGeoCommande::nv` | `geometry::NkGeoCommand::valueCount` | field |
| `geometry::NkGeoParametre::categorie` | `geometry::NkGeoParameter::category` | field |
| `geometry::NkGeoParametre::defaut` | `geometry::NkGeoParameter::defaultValue` | field |
| `geometry::NkGeoParametre::mn` | `geometry::NkGeoParameter::minValue` | field |
| `geometry::NkGeoParametre::mx` | `geometry::NkGeoParameter::maxValue` | field |
| `geometry::NkGeoParametre::pilotes` | `geometry::NkGeoParameter::drivers` | field |
| `geometry::NkGeoParametre::symetrie` | `geometry::NkGeoParameter::symmetric` | field |
| `geometry::NkGeoPersonnage::inconnues` | `geometry::NkGeoCharacter::unknownLines` | field |
| `geometry::NkGeoPersonnage::valeurs` | `geometry::NkGeoCharacter::values` | field |
| `geometry::NkGeoPilote::cible` | `geometry::NkGeoDriver::target` | field |
| `geometry::NkGeoPilote::nk` | `geometry::NkGeoDriver::outputCount` | field |
| `geometry::texte::Lignes::fin` | `geometry::text::Lines::end` | field |
| `geometry::texte::Lignes::numero` | `geometry::text::Lines::number` | field |
| `geometry::texte::kJetons` | `geometry::text::kTokens` | variable |
| `geometry::texte::kTailleJeton` | `geometry::text::kTokenSize` | variable |
