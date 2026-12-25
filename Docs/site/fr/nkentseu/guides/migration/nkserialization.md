---
titre: Migration de NKSerialization : anciens et nouveaux noms
resume: Les anciens noms de NKSerialization et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkserialization
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `NkTexCuisson` | `NkTexBakeSettings` | structure |
| `NkTexNiveauSource` | `NkTexSourceLevel` | structure |
| `NkTexNiveauVue` | `NkTexLevelView` | structure |
| `NkTexVue` | `NkTexView` | structure |
| `NkTexFlag::NKTEXFLAG_AUCUN` | `NkTexFlag::NKTEXFLAG_NONE` | valeur d'énumération |
| `NkTexFlag::NKTEXFLAG_MIPS_PRECALCULES` | `NkTexFlag::NKTEXFLAG_PRECOMPUTED_MIPS` | valeur d'énumération |
| `NkTexFormatCode::NKTEXFMT_INCONNU` | `NkTexFormatCode::NKTEXFMT_UNKNOWN` | valeur d'énumération |
| `NkEcrireActifTexture` | `NkWriteTextureAsset` | fonction |
| `nktexdetail::EcrireU16` | `nktexdetail::WriteU16` | fonction |
| `nktexdetail::EcrireU32` | `nktexdetail::WriteU32` | fonction |
| `nktexdetail::LireU16` | `nktexdetail::ReadU16` | fonction |
| `nktexdetail::LireU32` | `nktexdetail::ReadU32` | fonction |
| `NkTexFormatEstCompresse` | `NkTexFormatIsCompressed` | fonction |
| `NkTexFormatEstSrgb` | `NkTexFormatIsSrgb` | fonction |
| `NkTexFormatNom` | `NkTexFormatName` | fonction |
| `NkTexFormatOctetsParPixel` | `NkTexFormatBytesPerPixel` | fonction |
| `NkGuiArchive::KeyVide` | `NkGuiArchive::KeyEmpty` | méthode |
| `NkTexturePayload::CompteMipsComplet` | `NkTexturePayload::CountFullMips` | méthode |
| `NkTexturePayload::OctetsPixels` | `NkTexturePayload::PixelBytes` | méthode |
| `NkTexturePayload::Refus` | `NkTexturePayload::Refuse` | méthode |
| `NkTexVue::EstCubemap` | `NkTexView::IsCubemap` | méthode |
| `NkTexVue::EstSrgb` | `NkTexView::IsSrgb` | méthode |
| `NkTexCuisson::enTeteInconnu` | `NkTexBakeSettings::unknownHeader` | champ |
| `NkTexVue::enTeteInconnu` | `NkTexView::unknownHeader` | champ |
