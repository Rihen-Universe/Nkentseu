---
titre: Migration de NKImage : anciens et nouveaux noms
resume: Les anciens noms de NKImage et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkimage
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `NkTexCacheNommage` | `NkTexCacheNaming` | classe |
| `ChannelMap` | `NkChannelMap` | structure |
| `Encre` | `NkInk` | structure |
| `EXRChannel` | `NkEXRChannel` | structure |
| `GIFFrame` | `NkGIFDecodeFrame` | structure |
| `LZWDecoder` | `NkLZWDecoder` | structure |
| `LZWEncoder` | `NkLZWEncoder` | structure |
| `MCBox` | `NkMCBox` | structure |
| `NkTexOvenReglages` | `NkTexOvenSettings` | structure |
| `PizBitReader` | `NkPizBitReader` | structure |
| `EXRCompression` | `NkEXRCompression` | énumération |
| `EXRCompression::B44` | `NkEXRCompression::NK_EXRCompression_B44` | valeur d'énumération |
| `EXRCompression::B44A` | `NkEXRCompression::NK_EXRCompression_B44A` | valeur d'énumération |
| `EXRCompression::DWAA` | `NkEXRCompression::NK_EXRCompression_DWAA` | valeur d'énumération |
| `EXRCompression::DWAB` | `NkEXRCompression::NK_EXRCompression_DWAB` | valeur d'énumération |
| `EXRCompression::NONE` | `NkEXRCompression::NK_EXRCompression_None` | valeur d'énumération |
| `EXRCompression::PIZ` | `NkEXRCompression::NK_EXRCompression_PIZ` | valeur d'énumération |
| `EXRCompression::PXR24` | `NkEXRCompression::NK_EXRCompression_PXR24` | valeur d'énumération |
| `EXRCompression::RLE` | `NkEXRCompression::NK_EXRCompression_RLE` | valeur d'énumération |
| `EXRCompression::ZIP` | `NkEXRCompression::NK_EXRCompression_ZIP` | valeur d'énumération |
| `EXRCompression::ZIPS` | `NkEXRCompression::NK_EXRCompression_ZIPS` | valeur d'énumération |
| `NkImageAxis::NK_COLUMNS` | `NkImageAxis::NK_ImageAxis_Columns` | valeur d'énumération |
| `NkImageAxis::NK_ROWS` | `NkImageAxis::NK_ImageAxis_Rows` | valeur d'énumération |
| `NkImageFormat::NK_BMP` | `NkImageFormat::NK_ImageFormat_BMP` | valeur d'énumération |
| `NkImageFormat::NK_EXR` | `NkImageFormat::NK_ImageFormat_EXR` | valeur d'énumération |
| `NkImageFormat::NK_GIF` | `NkImageFormat::NK_ImageFormat_GIF` | valeur d'énumération |
| `NkImageFormat::NK_HDR` | `NkImageFormat::NK_ImageFormat_HDR` | valeur d'énumération |
| `NkImageFormat::NK_ICO` | `NkImageFormat::NK_ImageFormat_ICO` | valeur d'énumération |
| `NkImageFormat::NK_JPEG` | `NkImageFormat::NK_ImageFormat_JPEG` | valeur d'énumération |
| `NkImageFormat::NK_PBM` | `NkImageFormat::NK_ImageFormat_PBM` | valeur d'énumération |
| `NkImageFormat::NK_PGM` | `NkImageFormat::NK_ImageFormat_PGM` | valeur d'énumération |
| `NkImageFormat::NK_PNG` | `NkImageFormat::NK_ImageFormat_PNG` | valeur d'énumération |
| `NkImageFormat::NK_PPM` | `NkImageFormat::NK_ImageFormat_PPM` | valeur d'énumération |
| `NkImageFormat::NK_QOI` | `NkImageFormat::NK_ImageFormat_QOI` | valeur d'énumération |
| `NkImageFormat::NK_SVG` | `NkImageFormat::NK_ImageFormat_SVG` | valeur d'énumération |
| `NkImageFormat::NK_TGA` | `NkImageFormat::NK_ImageFormat_TGA` | valeur d'énumération |
| `NkImageFormat::NK_UNKNOWN` | `NkImageFormat::NK_ImageFormat_Unknown` | valeur d'énumération |
| `NkImageFormat::NK_WEBP` | `NkImageFormat::NK_ImageFormat_WebP` | valeur d'énumération |
| `NkImagePixelFormat::NK_GRAY8` | `NkImagePixelFormat::NK_ImagePixelFormat_Gray8` | valeur d'énumération |
| `NkImagePixelFormat::NK_GRAY_A16` | `NkImagePixelFormat::NK_ImagePixelFormat_Gray_A16` | valeur d'énumération |
| `NkImagePixelFormat::NK_RGB24` | `NkImagePixelFormat::NK_ImagePixelFormat_RGB24` | valeur d'énumération |
| `NkImagePixelFormat::NK_RGB96F` | `NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F` | valeur d'énumération |
| `NkImagePixelFormat::NK_RGBA128F` | `NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F` | valeur d'énumération |
| `NkImagePixelFormat::NK_RGBA32` | `NkImagePixelFormat::NK_ImagePixelFormat_RGBA32` | valeur d'énumération |
| `NkImagePixelFormat::NK_UNKNOWN` | `NkImagePixelFormat::NK_ImagePixelFormat_Unknown` | valeur d'énumération |
| `NkResizeFilter::NK_AREA` | `NkResizeFilter::NK_ResizeFilter_Area` | valeur d'énumération |
| `NkResizeFilter::NK_BICUBIC` | `NkResizeFilter::NK_ResizeFilter_Bicubic` | valeur d'énumération |
| `NkResizeFilter::NK_BILINEAR` | `NkResizeFilter::NK_ResizeFilter_Bilinear` | valeur d'énumération |
| `NkResizeFilter::NK_LANCZOS3` | `NkResizeFilter::NK_ResizeFilter_Lanczos_3` | valeur d'énumération |
| `NkResizeFilter::NK_NEAREST` | `NkResizeFilter::NK_ResizeFilter_Nearest` | valeur d'énumération |
| `NkSVGBlend::Multiply` | `NkSVGBlend::NK_SVGBlend_Multiply` | valeur d'énumération |
| `NkSVGBlend::Normal` | `NkSVGBlend::NK_SVGBlend_Normal` | valeur d'énumération |
| `NkSVGBlend::Screen` | `NkSVGBlend::NK_SVGBlend_Screen` | valeur d'énumération |
| `NkSVGLineCap::Butt` | `NkSVGLineCap::NK_SVGLineCap_Butt` | valeur d'énumération |
| `NkSVGLineCap::Round` | `NkSVGLineCap::NK_SVGLineCap_Round` | valeur d'énumération |
| `NkSVGLineCap::Square` | `NkSVGLineCap::NK_SVGLineCap_Square` | valeur d'énumération |
| `NkSVGLineJoin::Bevel` | `NkSVGLineJoin::NK_SVGLineJoin_Bevel` | valeur d'énumération |
| `NkSVGLineJoin::Miter` | `NkSVGLineJoin::NK_SVGLineJoin_Miter` | valeur d'énumération |
| `NkSVGLineJoin::Round` | `NkSVGLineJoin::NK_SVGLineJoin_Round` | valeur d'énumération |
| `NkXMLNodeType::NK_CDATA` | `NkXMLNodeType::NK_XMLNodeType_CDATA` | valeur d'énumération |
| `NkXMLNodeType::NK_COMMENT` | `NkXMLNodeType::NK_XMLNodeType_Comment` | valeur d'énumération |
| `NkXMLNodeType::NK_DOCUMENT` | `NkXMLNodeType::NK_XMLNodeType_Document` | valeur d'énumération |
| `NkXMLNodeType::NK_ELEMENT` | `NkXMLNodeType::NK_XMLNodeType_Element` | valeur d'énumération |
| `NkXMLNodeType::NK_PI` | `NkXMLNodeType::NK_XMLNodeType_PI` | valeur d'énumération |
| `NkXMLNodeType::NK_TEXT` | `NkXMLNodeType::NK_XMLNodeType_Text` | valeur d'énumération |
| `Damier2x2` | `Checker2x2` | fonction |
| `EncreDe` | `InkOf` | fonction |
| `jAjouterDC` | `jAddDC` | fonction |
| `jLireBalayage` | `jReadScan` | fonction |
| `jMarqueDeFin` | `jEndMarker` | fonction |
| `jRedresser` | `jApplyOrientation` | fonction |
| `jVerifierCadre` | `jCheckFrame` | fonction |
| `nkCalloc` | `NkImageAllocZero` | fonction |
| `nkEq` | `NkImageEqualsNoCase` | fonction |
| `nkExt` | `NkImageFileExtension` | fonction |
| `nkFree` | `NkImageFree` | fonction |
| `nkMalloc` | `NkImageAlloc` | fonction |
| `nkMemcpy` | `NkImageCopyBytes` | fonction |
| `nkMemset` | `NkImageSetBytes` | fonction |
| `nkRealloc` | `NkImageRealloc` | fonction |
| `nkWF` | `NkImageWriteFile` | fonction |
| `nkY` | `NkImageLuma` | fonction |
| `PageDegrade` | `GradientPage` | fonction |
| `PageTexte` | `PageText` | fonction |
| `PixelsDifferents` | `DifferentPixels` | fonction |
| `qCp` | `QoiCopyBytes` | fonction |
| `qF` | `QoiFree` | fonction |
| `qHash` | `QoiHash` | fonction |
| `qM` | `QoiAlloc` | fonction |
| `qSt` | `QoiSetBytes` | fonction |
| `TestAlignements` | `TestAlignments` | fonction |
| `TestCerclesCardinaux` | `TestCardinalCircles` | fonction |
| `TestDegrades` | `TestGradients` | fonction |
| `TestEXR_Run` | `TestEXRRun` | fonction |
| `TestGraisse` | `TestWeight` | fonction |
| `TestGrapheFiltres` | `TestFilterGraph` | fonction |
| `TestLanczos_Run` | `TestLanczosRun` | fonction |
| `TestNonGere` | `TestUnsupported` | fonction |
| `TestOmbre` | `TestShadow` | fonction |
| `TestOpacites` | `TestOpacities` | fonction |
| `TestSVG_Run` | `TestSVGRun` | fonction |
| `TestTemoinCroise` | `TestCrossCheck` | fonction |
| `TestTexte` | `TestText` | fonction |
| `TestTexteAvance` | `TestTextAdvance` | fonction |
| `webp::NkWebPLire` | `webp::NkWebPRead` | fonction |
| `JBits::Depasse` | `JBits::Exceeds` | méthode |
| `JBits::Repartir` | `JBits::Distribute` | méthode |
| `JBits::ResteDesDonnees` | `JBits::RemainingData` | méthode |
| `NkBlockCompress::Borne` | `NkBlockCompress::Clamp` | méthode |
| `NkBlockCompress::ConstruirePalette` | `NkBlockCompress::BuildPalette` | méthode |
| `NkBlockCompress::DecoderBC1` | `NkBlockCompress::DecodeBC1` | méthode |
| `NkBlockCompress::EcartMax` | `NkBlockCompress::MaxDifference` | méthode |
| `NkBlockCompress::EncoderBC1` | `NkBlockCompress::EncodeBC1` | méthode |
| `NkBlockCompress::EncoderUnBloc` | `NkBlockCompress::EncodeBlock` | méthode |
| `NkBlockCompress::TailleBC1` | `NkBlockCompress::BC1Size` | méthode |
| `NkBlockCompress::Vers565` | `NkBlockCompress::To565` | méthode |
| `NkTexCacheNommage::Chemin` | `NkTexCacheNaming::Path` | méthode |
| `NkTexCacheNommage::Empreinte` | `NkTexCacheNaming::Fingerprint` | méthode |
| `NkTexCacheNommage::Racine` | `NkTexCacheNaming::RootDir` | méthode |
| `NkTextureOven::AAlphaUtile` | `NkTextureOven::HasUsefulAlpha` | méthode |
| `NkTextureOven::ChoisirCompression` | `NkTextureOven::ChooseCompression` | méthode |
| `NkTextureOven::Cuire` | `NkTextureOven::Bake` | méthode |
| `NkTextureOven::CuireDepuisPixels` | `NkTextureOven::BakeFromPixels` | méthode |
| `NkTextureOven::CuireFichier` | `NkTextureOven::BakeFile` | méthode |
| `NkTextureOven::DerniereDecision` | `NkTextureOven::LastDecision` | méthode |
| `NkTextureOven::FormatTeleversable` | `NkTextureOven::UploadableFormat` | méthode |
| `NkTextureOven::RaisonRefusCompression` | `NkTextureOven::CompressionRejectReason` | méthode |
| `NkTextureOven::Refus` | `NkTextureOven::Reject` | méthode |
| `NkTextureOven::RessembleAUneNormale` | `NkTextureOven::LooksLikeNormalMap` | méthode |
| `NkTextureOven::SerrerLignes` | `NkTextureOven::PackRows` | méthode |
| `Encre::sombres` | `Ink::dark` | champ |
| `HuffDec::valide` | `HuffDec::valid` | champ |
| `JBits::epuise` | `JBits::exhausted` | champ |
| `JBits::faux` | `JBits::paddingBits` | champ |
| `JProgScan::abime` | `JProgScan::damaged` | champ |
| `JProgScan::rangees` | `JProgScan::rows` | champ |
| `NkImageSpan::debut` | `NkImageSpan::start` | champ |
| `NkImageSpan::fin` | `NkImageSpan::end` | champ |
| `NkTexOvenReglages::genererMips` | `NkTexOvenSettings::generateMips` | champ |
| `NkBlockCompress::kOctetsParBlocBC1` | `NkBlockCompress::kBytesPerBlockBC1` | variable |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKImage/src/NKImage/Codecs/WEBP/NkWebPDecodeur.h` | `Kernel/Runtime/NKImage/src/NKImage/Codecs/WEBP/NkWebPDecoder.h` |
