---
titre: Migrating NKGuiMonteTest: former and new names
resume: The former names of NKGuiMonteTest and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkguimontetest
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `Attendu` | `Expected` | struct |
| `Fichier` | `File` | struct |
| `Montage` | `Edit` | struct |
| `RemplisseurHote` | `HostFiller` | struct |
| `TemoinHote` | `HostWitness` | struct |
| `CentreXBande` | `BandCenterX` | function |
| `CentreXCouleur` | `ColorCenterX` | function |
| `ComptePixelsContenu` | `CountContentPixels` | function |
| `ComptePixelsCouleur` | `CountColorPixels` | function |
| `ComptePixelsDansRect` | `CountPixelsInRect` | function |
| `ComptePixelsPeints` | `CountPaintedPixels` | function |
| `CouleurDominante` | `DominantColor` | function |
| `EcrirePng` | `WritePng` | function |
| `Empreinte` | `Fingerprint` | function |
| `Joindre` | `Join` | function |
| `Liberer` | `Release` | function |
| `Lire` | `Read` | function |
| `LuminanceMaxContenu` | `MaxContentLuminance` | function |
| `MonterFichier` | `MountFile` | function |
| `MonterTexte` | `MountText` | function |
| `MonterUnFichier` | `MountOneFile` | function |
| `NomEgal` | `NameEquals` | function |
| `PixelsQuiDifferent` | `DifferingPixels` | function |
| `PixelsTexteBande` | `BandTextPixels` | function |
| `TrouverBornesSlider` | `FindSliderBounds` | function |
| `Attendu::apparences` | `Expected::appearances` | field |
| `Attendu::etatsHorsRepos` | `Expected::nonRestStates` | field |
| `Attendu::nom` | `Expected::name` | field |
| `Fichier::taille` | `File::size` | field |
| `Montage::bandeCentreX` | `Edit::bandCenterX` | field |
| `Montage::contenu` | `Edit::content` | field |
| `Montage::empreinte` | `Edit::fingerprint` | field |
| `Montage::lumMaxContenu` | `Edit::maxContentLum` | field |
| `Montage::pixelsTexteBande` | `Edit::bandTextPixels` | field |
| `Montage::poigneeN` | `Edit::handleN` | field |
| `Montage::poigneeX` | `Edit::handleX` | field |
| `Montage::texInconnues` | `Edit::unknownTextures` | field |
| `RemplisseurHote::cible` | `HostFiller::target` | field |
| `RemplisseurHote::derniere` | `HostFiller::last` | field |
| `TemoinHote::cible` | `HostWitness::target` | field |
| `g_bandeX0` | `g_bandX0` | variable |
| `g_bandeX1` | `g_bandX1` | variable |
| `g_bandeY0` | `g_bandY0` | variable |
| `g_bandeY1` | `g_bandY1` | variable |
| `g_couleurCible` | `g_targetColor` | variable |
| `g_garderPixels` | `g_keepPixels` | variable |
| `g_mesureBande` | `g_bandMeasure` | variable |
| `kFond` | `kBackground` | variable |
| `kNbRefusesLecture` | `kReadRefusedCount` | variable |
| `kNbSignalesValidation` | `kValidationFlaggedCount` | variable |
| `kNbValides` | `kValidCount` | variable |
| `kRefusesLecture` | `kReadRefused` | variable |
| `kSignalesValidation` | `kValidationFlagged` | variable |
| `kSignatureHote` | `kHostSignature` | variable |
| `kValides` | `kValid` | variable |
