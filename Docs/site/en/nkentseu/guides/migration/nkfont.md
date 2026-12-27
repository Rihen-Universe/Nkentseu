---
titre: Migrating NKFont: former and new names
resume: The former names of NKFont and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkfont
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `nkfont::NkCalageHampes` | `nkfont::NkStemSnapping` | struct |
| `nkfont::NkCalageVertical` | `nkfont::NkVerticalSnapping` | struct |
| `nkfont::NkFut` | `nkfont::NkStem` | struct |
| `NkEmbeddedFontId::Count` | `NkEmbeddedFontId::NK_EmbeddedFontId_Count` | enum value |
| `NkEmbeddedFontId::Cousine` | `NkEmbeddedFontId::NK_EmbeddedFontId_Cousine` | enum value |
| `NkEmbeddedFontId::Default` | `NkEmbeddedFontId::NK_EmbeddedFontId_Default` | enum value |
| `NkEmbeddedFontId::DejaVuSansMono` | `NkEmbeddedFontId::NK_EmbeddedFontId_DejaVu_Sans_Mono` | enum value |
| `NkEmbeddedFontId::DroidSans` | `NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Sans` | enum value |
| `NkEmbeddedFontId::DroidSerif` | `NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Serif` | enum value |
| `NkEmbeddedFontId::Inter` | `NkEmbeddedFontId::NK_EmbeddedFontId_Inter` | enum value |
| `NkEmbeddedFontId::Karla` | `NkEmbeddedFontId::NK_EmbeddedFontId_Karla` | enum value |
| `NkEmbeddedFontId::NK_EmbeddedFontId_Deja_Vu_Sans_Mono` | `NkEmbeddedFontId::NK_EmbeddedFontId_DejaVu_Sans_Mono` | enum value |
| `NkEmbeddedFontId::ProggyClean` | `NkEmbeddedFontId::NK_EmbeddedFontId_Proggy_Clean` | enum value |
| `NkEmbeddedFontId::ProggyTiny` | `NkEmbeddedFontId::NK_EmbeddedFontId_Proggy_Tiny` | enum value |
| `NkEmbeddedFontId::Roboto` | `NkEmbeddedFontId::NK_EmbeddedFontId_Roboto` | enum value |
| `NkEmbeddedFontId::SourceCodePro` | `NkEmbeddedFontId::NK_EmbeddedFontId_Source_Code_Pro` | enum value |
| `NkFontKind::Bitmap` | `NkFontKind::NK_FontKind_Bitmap` | enum value |
| `NkFontKind::NK_FontKind_Vector_Cff` | `NkFontKind::NK_FontKind_Vector_CFF` | enum value |
| `NkFontKind::Unknown` | `NkFontKind::NK_FontKind_Unknown` | enum value |
| `NkFontKind::Vector` | `NkFontKind::NK_FontKind_Vector` | enum value |
| `NkFontKind::VectorCFF` | `NkFontKind::NK_FontKind_Vector_CFF` | enum value |
| `nkfont::ChercherSousTable` | `nkfont::FindSubtable` | function |
| `nkfont::NkBoiteCalee` | `nkfont::NkSnappedBox` | function |
| `nkfont::NkCalerX` | `nkfont::NkSnapX` | function |
| `nkfont::NkCalerY` | `nkfont::NkSnapY` | function |
| `nkfont::NkDilaterGlyphe` | `nkfont::NkDilateGlyph` | function |
| `nkfont::NkFiltrerSousPixel` | `nkfont::NkFilterSubpixel` | function |
| `nkfont::NkFindGlyphIndexSymbolique` | `nkfont::NkFindGlyphIndexSymbol` | function |
| `nkfont::NkFontVerrou` | `nkfont::NkFontLock` | function |
| `nkfont::NkGetGlyphBitmapBoxCale` | `nkfont::NkGetGlyphBitmapBoxSnapped` | function |
| `nkfont::NkInterpNoeuds` | `nkfont::NkInterpolateNodes` | function |
| `nkfont::NkLireFuts` | `nkfont::NkReadStems` | function |
| `nkfont::NkMakeGlyphBitmapCale` | `nkfont::NkMakeGlyphBitmapSnapped` | function |
| `nkfont::NkPreparerBarres` | `nkfont::NkPrepareBars` | function |
| `nkfont::NkPreparerCalageVertical` | `nkfont::NkPrepareVerticalSnapping` | function |
| `nkfont::NkPreparerHampes` | `nkfont::NkPrepareStems` | function |
| `nkfont::NkRangerNoeuds` | `nkfont::NkSortNodes` | function |
| `nkfont::NkYCale` | `nkfont::NkSnappedY` | function |
| `NkTestsDecodageUtf8` | `NkTestsUtf8Decoding` | function |
| `NkTestsGlyphesComposes` | `NkTestsCompositeGlyphs` | function |
| `NkTestsLectureFichier` | `NkTestsFileReading` | function |
| `NkFontGlyphSource::AjouterFonteFichier` | `NkFontGlyphSource::AddFontFile` | method |
| `NkFontGlyphSource::Ouvrir` | `NkFontGlyphSource::Open` | method |
| `nkfont::NkCalageVertical::hampes` | `nkfont::NkVerticalSnapping::stems` | field |
| `nkfont::NkCalageVertical::hauteurX` | `nkfont::NkVerticalSnapping::xHeight` | field |
| `nkfont::NkFontFaceInfo::cffNu` | `nkfont::NkFontFaceInfo::bareCff` | field |
| `NkFontAtlas::texHauteurAjustee` | `NkFontAtlas::texAdjustedHeight` | field |
| `NkFontConfig::calageHampes` | `NkFontConfig::stemSnapping` | field |
| `NkFontConfig::calageVertical` | `NkFontConfig::verticalSnapping` | field |
| `NkFontConfig::contrasteCouverture` | `NkFontConfig::coverageContrast` | field |
| `NkFontConfig::gammaCouverture` | `NkFontConfig::coverageGamma` | field |
| `NkFontConfig::nette` | `NkFontConfig::sharp` | field |
| `NkFontConfig::sousPixelH` | `NkFontConfig::subpixelH` | field |
| `NkFontGlyphSource::Face::famille` | `NkFontGlyphSource::Face::family` | field |
| `NkFontGlyphSource::Face::poids` | `NkFontGlyphSource::Face::weight` | field |
| `NkFontGlyphSource::Face::ttfPropre` | `NkFontGlyphSource::Face::ownsTtf` | field |
| `NkFontGlyphSource::mNbFaces` | `NkFontGlyphSource::mFaceCount` | field |
| `nkfont::NkCalageHampes::NK_HAMPES_MAX` | `nkfont::NkStemSnapping::NK_STEMS_MAX` | variable |
| `nkfont::NkCalageVertical::NK_CALAGE_MAX` | `nkfont::NkVerticalSnapping::NK_SNAPPING_MAX` | variable |
| `nkfont::sRBarres` | `nkfont::sRBars` | variable |
| `nkfont::sRCalage` | `nkfont::sRSnapping` | variable |
| `nkfont::sRHampes` | `nkfont::sRStems` | variable |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKFont/src/NKFont/Core/NkFontVerrou.h` | `Kernel/Runtime/NKFont/src/NKFont/Core/NkFontLock.h` |
