---
titre: Migrating NKFileSystem: former and new names
resume: The former names of NKFileSystem and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkfilesystem
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `NkDirectory::NkDirProbe::Illisible` | `NkDirectory::NkDirProbe::NK_DirProbe_Unreadable` | enum value |
| `NkDirectory::NkDirProbe::Plein` | `NkDirectory::NkDirProbe::NK_DirProbe_NotEmpty` | enum value |
| `NkDirectory::NkDirProbe::Vide` | `NkDirectory::NkDirProbe::NK_DirProbe_Empty` | enum value |
| `NkFsPointOuPoints` | `NkFsIsDotOrDotDot` | function |
| `NkFsVersUtf8` | `NkFsToUtf8` | function |
