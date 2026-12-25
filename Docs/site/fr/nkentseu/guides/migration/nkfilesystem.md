---
titre: Migration de NKFileSystem : anciens et nouveaux noms
resume: Les anciens noms de NKFileSystem et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkfilesystem
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `NkDirectory::NkDirProbe::Illisible` | `NkDirectory::NkDirProbe::NK_DirProbe_Unreadable` | valeur d'énumération |
| `NkDirectory::NkDirProbe::Plein` | `NkDirectory::NkDirProbe::NK_DirProbe_NotEmpty` | valeur d'énumération |
| `NkDirectory::NkDirProbe::Vide` | `NkDirectory::NkDirProbe::NK_DirProbe_Empty` | valeur d'énumération |
| `NkFsPointOuPoints` | `NkFsIsDotOrDotDot` | fonction |
| `NkFsVersUtf8` | `NkFsToUtf8` | fonction |
