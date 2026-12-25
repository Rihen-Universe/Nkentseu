---
titre: Migrating NKSerialization: former and new names
resume: The former names of NKSerialization and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkserialization
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `NkTexCuisson` | `NkTexBakeSettings` | struct |
| `NkTexNiveauSource` | `NkTexSourceLevel` | struct |
| `NkTexNiveauVue` | `NkTexLevelView` | struct |
| `NkTexVue` | `NkTexView` | struct |
| `NkTexFlag::NKTEXFLAG_AUCUN` | `NkTexFlag::NKTEXFLAG_NONE` | enum value |
| `NkTexFlag::NKTEXFLAG_MIPS_PRECALCULES` | `NkTexFlag::NKTEXFLAG_PRECOMPUTED_MIPS` | enum value |
| `NkTexFormatCode::NKTEXFMT_INCONNU` | `NkTexFormatCode::NKTEXFMT_UNKNOWN` | enum value |
| `NkEcrireActifTexture` | `NkWriteTextureAsset` | function |
| `nktexdetail::EcrireU16` | `nktexdetail::WriteU16` | function |
| `nktexdetail::EcrireU32` | `nktexdetail::WriteU32` | function |
| `nktexdetail::LireU16` | `nktexdetail::ReadU16` | function |
| `nktexdetail::LireU32` | `nktexdetail::ReadU32` | function |
| `NkTexFormatEstCompresse` | `NkTexFormatIsCompressed` | function |
| `NkTexFormatEstSrgb` | `NkTexFormatIsSrgb` | function |
| `NkTexFormatNom` | `NkTexFormatName` | function |
| `NkTexFormatOctetsParPixel` | `NkTexFormatBytesPerPixel` | function |
| `NkGuiArchive::KeyVide` | `NkGuiArchive::KeyEmpty` | method |
| `NkTexturePayload::CompteMipsComplet` | `NkTexturePayload::CountFullMips` | method |
| `NkTexturePayload::OctetsPixels` | `NkTexturePayload::PixelBytes` | method |
| `NkTexturePayload::Refus` | `NkTexturePayload::Refuse` | method |
| `NkTexVue::EstCubemap` | `NkTexView::IsCubemap` | method |
| `NkTexVue::EstSrgb` | `NkTexView::IsSrgb` | method |
| `NkTexCuisson::enTeteInconnu` | `NkTexBakeSettings::unknownHeader` | field |
| `NkTexVue::enTeteInconnu` | `NkTexView::unknownHeader` | field |
