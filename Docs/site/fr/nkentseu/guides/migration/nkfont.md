---
titre: Migration de NKFont : anciens et nouveaux noms
resume: Les anciens noms de NKFont et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkfont
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `nkfont::NkCalageHampes` | `nkfont::NkStemSnapping` | structure |
| `nkfont::NkCalageVertical` | `nkfont::NkVerticalSnapping` | structure |
| `nkfont::NkFut` | `nkfont::NkStem` | structure |
| `NkEmbeddedFontId::Count` | `NkEmbeddedFontId::NK_EmbeddedFontId_Count` | valeur d'énumération |
| `NkEmbeddedFontId::Cousine` | `NkEmbeddedFontId::NK_EmbeddedFontId_Cousine` | valeur d'énumération |
| `NkEmbeddedFontId::Default` | `NkEmbeddedFontId::NK_EmbeddedFontId_Default` | valeur d'énumération |
| `NkEmbeddedFontId::DejaVuSansMono` | `NkEmbeddedFontId::NK_EmbeddedFontId_DejaVu_Sans_Mono` | valeur d'énumération |
| `NkEmbeddedFontId::DroidSans` | `NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Sans` | valeur d'énumération |
| `NkEmbeddedFontId::DroidSerif` | `NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Serif` | valeur d'énumération |
| `NkEmbeddedFontId::Inter` | `NkEmbeddedFontId::NK_EmbeddedFontId_Inter` | valeur d'énumération |
| `NkEmbeddedFontId::Karla` | `NkEmbeddedFontId::NK_EmbeddedFontId_Karla` | valeur d'énumération |
| `NkEmbeddedFontId::NK_EmbeddedFontId_Deja_Vu_Sans_Mono` | `NkEmbeddedFontId::NK_EmbeddedFontId_DejaVu_Sans_Mono` | valeur d'énumération |
| `NkEmbeddedFontId::ProggyClean` | `NkEmbeddedFontId::NK_EmbeddedFontId_Proggy_Clean` | valeur d'énumération |
| `NkEmbeddedFontId::ProggyTiny` | `NkEmbeddedFontId::NK_EmbeddedFontId_Proggy_Tiny` | valeur d'énumération |
| `NkEmbeddedFontId::Roboto` | `NkEmbeddedFontId::NK_EmbeddedFontId_Roboto` | valeur d'énumération |
| `NkEmbeddedFontId::SourceCodePro` | `NkEmbeddedFontId::NK_EmbeddedFontId_Source_Code_Pro` | valeur d'énumération |
| `NkFontKind::Bitmap` | `NkFontKind::NK_FontKind_Bitmap` | valeur d'énumération |
| `NkFontKind::NK_FontKind_Vector_Cff` | `NkFontKind::NK_FontKind_Vector_CFF` | valeur d'énumération |
| `NkFontKind::Unknown` | `NkFontKind::NK_FontKind_Unknown` | valeur d'énumération |
| `NkFontKind::Vector` | `NkFontKind::NK_FontKind_Vector` | valeur d'énumération |
| `NkFontKind::VectorCFF` | `NkFontKind::NK_FontKind_Vector_CFF` | valeur d'énumération |
| `nkfont::ChercherSousTable` | `nkfont::FindSubtable` | fonction |
| `nkfont::NkBoiteCalee` | `nkfont::NkSnappedBox` | fonction |
| `nkfont::NkCalerX` | `nkfont::NkSnapX` | fonction |
| `nkfont::NkCalerY` | `nkfont::NkSnapY` | fonction |
| `nkfont::NkDilaterGlyphe` | `nkfont::NkDilateGlyph` | fonction |
| `nkfont::NkFiltrerSousPixel` | `nkfont::NkFilterSubpixel` | fonction |
| `nkfont::NkFindGlyphIndexSymbolique` | `nkfont::NkFindGlyphIndexSymbol` | fonction |
| `nkfont::NkFontVerrou` | `nkfont::NkFontLock` | fonction |
| `nkfont::NkGetGlyphBitmapBoxCale` | `nkfont::NkGetGlyphBitmapBoxSnapped` | fonction |
| `nkfont::NkInterpNoeuds` | `nkfont::NkInterpolateNodes` | fonction |
| `nkfont::NkLireFuts` | `nkfont::NkReadStems` | fonction |
| `nkfont::NkMakeGlyphBitmapCale` | `nkfont::NkMakeGlyphBitmapSnapped` | fonction |
| `nkfont::NkPreparerBarres` | `nkfont::NkPrepareBars` | fonction |
| `nkfont::NkPreparerCalageVertical` | `nkfont::NkPrepareVerticalSnapping` | fonction |
| `nkfont::NkPreparerHampes` | `nkfont::NkPrepareStems` | fonction |
| `nkfont::NkRangerNoeuds` | `nkfont::NkSortNodes` | fonction |
| `nkfont::NkYCale` | `nkfont::NkSnappedY` | fonction |
| `NkTestsDecodageUtf8` | `NkTestsUtf8Decoding` | fonction |
| `NkTestsGlyphesComposes` | `NkTestsCompositeGlyphs` | fonction |
| `NkTestsLectureFichier` | `NkTestsFileReading` | fonction |
| `NkFontGlyphSource::AjouterFonteFichier` | `NkFontGlyphSource::AddFontFile` | méthode |
| `NkFontGlyphSource::Ouvrir` | `NkFontGlyphSource::Open` | méthode |
| `nkfont::NkCalageVertical::hampes` | `nkfont::NkVerticalSnapping::stems` | champ |
| `nkfont::NkCalageVertical::hauteurX` | `nkfont::NkVerticalSnapping::xHeight` | champ |
| `nkfont::NkFontFaceInfo::cffNu` | `nkfont::NkFontFaceInfo::bareCff` | champ |
| `NkFontAtlas::texHauteurAjustee` | `NkFontAtlas::texAdjustedHeight` | champ |
| `NkFontConfig::calageHampes` | `NkFontConfig::stemSnapping` | champ |
| `NkFontConfig::calageVertical` | `NkFontConfig::verticalSnapping` | champ |
| `NkFontConfig::contrasteCouverture` | `NkFontConfig::coverageContrast` | champ |
| `NkFontConfig::gammaCouverture` | `NkFontConfig::coverageGamma` | champ |
| `NkFontConfig::nette` | `NkFontConfig::sharp` | champ |
| `NkFontConfig::sousPixelH` | `NkFontConfig::subpixelH` | champ |
| `NkFontGlyphSource::Face::famille` | `NkFontGlyphSource::Face::family` | champ |
| `NkFontGlyphSource::Face::poids` | `NkFontGlyphSource::Face::weight` | champ |
| `NkFontGlyphSource::Face::ttfPropre` | `NkFontGlyphSource::Face::ownsTtf` | champ |
| `NkFontGlyphSource::mNbFaces` | `NkFontGlyphSource::mFaceCount` | champ |
| `nkfont::NkCalageHampes::NK_HAMPES_MAX` | `nkfont::NkStemSnapping::NK_STEMS_MAX` | variable |
| `nkfont::NkCalageVertical::NK_CALAGE_MAX` | `nkfont::NkVerticalSnapping::NK_SNAPPING_MAX` | variable |
| `nkfont::sRBarres` | `nkfont::sRBars` | variable |
| `nkfont::sRCalage` | `nkfont::sRSnapping` | variable |
| `nkfont::sRHampes` | `nkfont::sRStems` | variable |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKFont/src/NKFont/Core/NkFontVerrou.h` | `Kernel/Runtime/NKFont/src/NKFont/Core/NkFontLock.h` |
