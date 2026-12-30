---
titre: Migrating NKImage: former and new names
resume: The former names of NKImage and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkimage
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `NkTexCacheNommage` | `NkTexCacheNaming` | class |
| `ChannelMap` | `NkChannelMap` | struct |
| `Encre` | `NkInk` | struct |
| `EXRChannel` | `NkEXRChannel` | struct |
| `GIFFrame` | `NkGIFDecodeFrame` | struct |
| `LZWDecoder` | `NkLZWDecoder` | struct |
| `LZWEncoder` | `NkLZWEncoder` | struct |
| `MCBox` | `NkMCBox` | struct |
| `NkTexOvenReglages` | `NkTexOvenSettings` | struct |
| `PizBitReader` | `NkPizBitReader` | struct |
| `EXRCompression` | `NkEXRCompression` | enum |
| `EXRCompression::B44` | `NkEXRCompression::NK_EXRCompression_B44` | enum value |
| `EXRCompression::B44A` | `NkEXRCompression::NK_EXRCompression_B44A` | enum value |
| `EXRCompression::DWAA` | `NkEXRCompression::NK_EXRCompression_DWAA` | enum value |
| `EXRCompression::DWAB` | `NkEXRCompression::NK_EXRCompression_DWAB` | enum value |
| `EXRCompression::NONE` | `NkEXRCompression::NK_EXRCompression_None` | enum value |
| `EXRCompression::PIZ` | `NkEXRCompression::NK_EXRCompression_PIZ` | enum value |
| `EXRCompression::PXR24` | `NkEXRCompression::NK_EXRCompression_PXR24` | enum value |
| `EXRCompression::RLE` | `NkEXRCompression::NK_EXRCompression_RLE` | enum value |
| `EXRCompression::ZIP` | `NkEXRCompression::NK_EXRCompression_ZIP` | enum value |
| `EXRCompression::ZIPS` | `NkEXRCompression::NK_EXRCompression_ZIPS` | enum value |
| `NkImageAxis::NK_COLUMNS` | `NkImageAxis::NK_ImageAxis_Columns` | enum value |
| `NkImageAxis::NK_ROWS` | `NkImageAxis::NK_ImageAxis_Rows` | enum value |
| `NkImageFormat::NK_BMP` | `NkImageFormat::NK_ImageFormat_BMP` | enum value |
| `NkImageFormat::NK_EXR` | `NkImageFormat::NK_ImageFormat_EXR` | enum value |
| `NkImageFormat::NK_GIF` | `NkImageFormat::NK_ImageFormat_GIF` | enum value |
| `NkImageFormat::NK_HDR` | `NkImageFormat::NK_ImageFormat_HDR` | enum value |
| `NkImageFormat::NK_ICO` | `NkImageFormat::NK_ImageFormat_ICO` | enum value |
| `NkImageFormat::NK_JPEG` | `NkImageFormat::NK_ImageFormat_JPEG` | enum value |
| `NkImageFormat::NK_PBM` | `NkImageFormat::NK_ImageFormat_PBM` | enum value |
| `NkImageFormat::NK_PGM` | `NkImageFormat::NK_ImageFormat_PGM` | enum value |
| `NkImageFormat::NK_PNG` | `NkImageFormat::NK_ImageFormat_PNG` | enum value |
| `NkImageFormat::NK_PPM` | `NkImageFormat::NK_ImageFormat_PPM` | enum value |
| `NkImageFormat::NK_QOI` | `NkImageFormat::NK_ImageFormat_QOI` | enum value |
| `NkImageFormat::NK_SVG` | `NkImageFormat::NK_ImageFormat_SVG` | enum value |
| `NkImageFormat::NK_TGA` | `NkImageFormat::NK_ImageFormat_TGA` | enum value |
| `NkImageFormat::NK_UNKNOWN` | `NkImageFormat::NK_ImageFormat_Unknown` | enum value |
| `NkImageFormat::NK_WEBP` | `NkImageFormat::NK_ImageFormat_WebP` | enum value |
| `NkImagePixelFormat::NK_GRAY8` | `NkImagePixelFormat::NK_ImagePixelFormat_Gray8` | enum value |
| `NkImagePixelFormat::NK_GRAY_A16` | `NkImagePixelFormat::NK_ImagePixelFormat_Gray_A16` | enum value |
| `NkImagePixelFormat::NK_RGB24` | `NkImagePixelFormat::NK_ImagePixelFormat_RGB24` | enum value |
| `NkImagePixelFormat::NK_RGB96F` | `NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F` | enum value |
| `NkImagePixelFormat::NK_RGBA128F` | `NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F` | enum value |
| `NkImagePixelFormat::NK_RGBA32` | `NkImagePixelFormat::NK_ImagePixelFormat_RGBA32` | enum value |
| `NkImagePixelFormat::NK_UNKNOWN` | `NkImagePixelFormat::NK_ImagePixelFormat_Unknown` | enum value |
| `NkResizeFilter::NK_AREA` | `NkResizeFilter::NK_ResizeFilter_Area` | enum value |
| `NkResizeFilter::NK_BICUBIC` | `NkResizeFilter::NK_ResizeFilter_Bicubic` | enum value |
| `NkResizeFilter::NK_BILINEAR` | `NkResizeFilter::NK_ResizeFilter_Bilinear` | enum value |
| `NkResizeFilter::NK_LANCZOS3` | `NkResizeFilter::NK_ResizeFilter_Lanczos_3` | enum value |
| `NkResizeFilter::NK_NEAREST` | `NkResizeFilter::NK_ResizeFilter_Nearest` | enum value |
| `NkSVGBlend::Multiply` | `NkSVGBlend::NK_SVGBlend_Multiply` | enum value |
| `NkSVGBlend::Normal` | `NkSVGBlend::NK_SVGBlend_Normal` | enum value |
| `NkSVGBlend::Screen` | `NkSVGBlend::NK_SVGBlend_Screen` | enum value |
| `NkSVGLineCap::Butt` | `NkSVGLineCap::NK_SVGLineCap_Butt` | enum value |
| `NkSVGLineCap::Round` | `NkSVGLineCap::NK_SVGLineCap_Round` | enum value |
| `NkSVGLineCap::Square` | `NkSVGLineCap::NK_SVGLineCap_Square` | enum value |
| `NkSVGLineJoin::Bevel` | `NkSVGLineJoin::NK_SVGLineJoin_Bevel` | enum value |
| `NkSVGLineJoin::Miter` | `NkSVGLineJoin::NK_SVGLineJoin_Miter` | enum value |
| `NkSVGLineJoin::Round` | `NkSVGLineJoin::NK_SVGLineJoin_Round` | enum value |
| `NkXMLNodeType::NK_CDATA` | `NkXMLNodeType::NK_XMLNodeType_CDATA` | enum value |
| `NkXMLNodeType::NK_COMMENT` | `NkXMLNodeType::NK_XMLNodeType_Comment` | enum value |
| `NkXMLNodeType::NK_DOCUMENT` | `NkXMLNodeType::NK_XMLNodeType_Document` | enum value |
| `NkXMLNodeType::NK_ELEMENT` | `NkXMLNodeType::NK_XMLNodeType_Element` | enum value |
| `NkXMLNodeType::NK_PI` | `NkXMLNodeType::NK_XMLNodeType_PI` | enum value |
| `NkXMLNodeType::NK_TEXT` | `NkXMLNodeType::NK_XMLNodeType_Text` | enum value |
| `Damier2x2` | `Checker2x2` | function |
| `EncreDe` | `InkOf` | function |
| `jAjouterDC` | `jAddDC` | function |
| `jLireBalayage` | `jReadScan` | function |
| `jMarqueDeFin` | `jEndMarker` | function |
| `jRedresser` | `jApplyOrientation` | function |
| `jVerifierCadre` | `jCheckFrame` | function |
| `nkCalloc` | `NkImageAllocZero` | function |
| `nkEq` | `NkImageEqualsNoCase` | function |
| `nkExt` | `NkImageFileExtension` | function |
| `nkFree` | `NkImageFree` | function |
| `nkMalloc` | `NkImageAlloc` | function |
| `nkMemcpy` | `NkImageCopyBytes` | function |
| `nkMemset` | `NkImageSetBytes` | function |
| `nkRealloc` | `NkImageRealloc` | function |
| `nkWF` | `NkImageWriteFile` | function |
| `nkY` | `NkImageLuma` | function |
| `PageDegrade` | `GradientPage` | function |
| `PageTexte` | `PageText` | function |
| `PixelsDifferents` | `DifferentPixels` | function |
| `qCp` | `QoiCopyBytes` | function |
| `qF` | `QoiFree` | function |
| `qHash` | `QoiHash` | function |
| `qM` | `QoiAlloc` | function |
| `qSt` | `QoiSetBytes` | function |
| `TestAlignements` | `TestAlignments` | function |
| `TestCerclesCardinaux` | `TestCardinalCircles` | function |
| `TestDegrades` | `TestGradients` | function |
| `TestEXR_Run` | `TestEXRRun` | function |
| `TestGraisse` | `TestWeight` | function |
| `TestGrapheFiltres` | `TestFilterGraph` | function |
| `TestLanczos_Run` | `TestLanczosRun` | function |
| `TestNonGere` | `TestUnsupported` | function |
| `TestOmbre` | `TestShadow` | function |
| `TestOpacites` | `TestOpacities` | function |
| `TestSVG_Run` | `TestSVGRun` | function |
| `TestTemoinCroise` | `TestCrossCheck` | function |
| `TestTexte` | `TestText` | function |
| `TestTexteAvance` | `TestTextAdvance` | function |
| `webp::NkWebPLire` | `webp::NkWebPRead` | function |
| `JBits::Depasse` | `JBits::Exceeds` | method |
| `JBits::Repartir` | `JBits::Distribute` | method |
| `JBits::ResteDesDonnees` | `JBits::RemainingData` | method |
| `NkBlockCompress::Borne` | `NkBlockCompress::Clamp` | method |
| `NkBlockCompress::ConstruirePalette` | `NkBlockCompress::BuildPalette` | method |
| `NkBlockCompress::DecoderBC1` | `NkBlockCompress::DecodeBC1` | method |
| `NkBlockCompress::EcartMax` | `NkBlockCompress::MaxDifference` | method |
| `NkBlockCompress::EncoderBC1` | `NkBlockCompress::EncodeBC1` | method |
| `NkBlockCompress::EncoderUnBloc` | `NkBlockCompress::EncodeBlock` | method |
| `NkBlockCompress::TailleBC1` | `NkBlockCompress::BC1Size` | method |
| `NkBlockCompress::Vers565` | `NkBlockCompress::To565` | method |
| `NkTexCacheNommage::Chemin` | `NkTexCacheNaming::Path` | method |
| `NkTexCacheNommage::Empreinte` | `NkTexCacheNaming::Fingerprint` | method |
| `NkTexCacheNommage::Racine` | `NkTexCacheNaming::RootDir` | method |
| `NkTextureOven::AAlphaUtile` | `NkTextureOven::HasUsefulAlpha` | method |
| `NkTextureOven::ChoisirCompression` | `NkTextureOven::ChooseCompression` | method |
| `NkTextureOven::Cuire` | `NkTextureOven::Bake` | method |
| `NkTextureOven::CuireDepuisPixels` | `NkTextureOven::BakeFromPixels` | method |
| `NkTextureOven::CuireFichier` | `NkTextureOven::BakeFile` | method |
| `NkTextureOven::DerniereDecision` | `NkTextureOven::LastDecision` | method |
| `NkTextureOven::FormatTeleversable` | `NkTextureOven::UploadableFormat` | method |
| `NkTextureOven::RaisonRefusCompression` | `NkTextureOven::CompressionRejectReason` | method |
| `NkTextureOven::Refus` | `NkTextureOven::Reject` | method |
| `NkTextureOven::RessembleAUneNormale` | `NkTextureOven::LooksLikeNormalMap` | method |
| `NkTextureOven::SerrerLignes` | `NkTextureOven::PackRows` | method |
| `Encre::sombres` | `Ink::dark` | field |
| `HuffDec::valide` | `HuffDec::valid` | field |
| `JBits::epuise` | `JBits::exhausted` | field |
| `JBits::faux` | `JBits::paddingBits` | field |
| `JProgScan::abime` | `JProgScan::damaged` | field |
| `JProgScan::rangees` | `JProgScan::rows` | field |
| `NkImageSpan::debut` | `NkImageSpan::start` | field |
| `NkImageSpan::fin` | `NkImageSpan::end` | field |
| `NkTexOvenReglages::genererMips` | `NkTexOvenSettings::generateMips` | field |
| `NkBlockCompress::kOctetsParBlocBC1` | `NkBlockCompress::kBytesPerBlockBC1` | variable |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKImage/src/NKImage/Codecs/WEBP/NkWebPDecodeur.h` | `Kernel/Runtime/NKImage/src/NKImage/Codecs/WEBP/NkWebPDecoder.h` |
