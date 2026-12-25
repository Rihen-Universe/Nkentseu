---
titre: Migrating NKCanvas: former and new names
resume: The former names of NKCanvas and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkcanvas
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `renderer::NkGlypheEchelle` | `renderer::NkGlyphScale` | struct |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit` | `renderer::NkGuiCanvasBackend::NkSubmitRecord` | struct |
| `renderer::NkSWSommet` | `renderer::NkSWVertex` | struct |
| `renderer::NkTableEchelle` | `renderer::NkScaleTable` | struct |
| `renderer::NkCanvasApp::Raison` | `renderer::NkCanvasApp::Reason` | enum |
| `NkGLContextFlags::Debug` | `NkGLContextFlags::NK_GLContextFlags_Debug` | enum value |
| `NkGLContextFlags::ForwardCompat` | `NkGLContextFlags::NK_GLContextFlags_Forward_Compat` | enum value |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_DEBUG` | `NkGLContextFlags::NK_GLContextFlags_Debug` | enum value |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_FORWARD_COMPAT` | `NkGLContextFlags::NK_GLContextFlags_Forward_Compat` | enum value |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_NO_ERROR` | `NkGLContextFlags::NK_GLContextFlags_No_Error` | enum value |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_NONE` | `NkGLContextFlags::NK_GLContextFlags_None` | enum value |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_ROBUST_ACCESS` | `NkGLContextFlags::NK_GLContextFlags_Robust_Access` | enum value |
| `NkGLContextFlags::NoError` | `NkGLContextFlags::NK_GLContextFlags_No_Error` | enum value |
| `NkGLContextFlags::NoneFlag` | `NkGLContextFlags::NK_GLContextFlags_None` | enum value |
| `NkGLContextFlags::RobustAccess` | `NkGLContextFlags::NK_GLContextFlags_Robust_Access` | enum value |
| `NkGLProfile::Compatibility` | `NkGLProfile::NK_GLProfile_Compatibility` | enum value |
| `NkGLProfile::Core` | `NkGLProfile::NK_GLProfile_Core` | enum value |
| `NkGLProfile::ES` | `NkGLProfile::NK_GLProfile_ES` | enum value |
| `NkGLProfile::NK_GL_PROFILE_COMPATIBILITY` | `NkGLProfile::NK_GLProfile_Compatibility` | enum value |
| `NkGLProfile::NK_GL_PROFILE_CORE` | `NkGLProfile::NK_GLProfile_Core` | enum value |
| `NkGLProfile::NK_GL_PROFILE_ES` | `NkGLProfile::NK_GLProfile_ES` | enum value |
| `NkGLSwapInterval::AdaptiveVSync` | `NkGLSwapInterval::NK_GLSwapInterval_Adaptive_VSync` | enum value |
| `NkGLSwapInterval::Immediate` | `NkGLSwapInterval::NK_GLSwapInterval_Immediate` | enum value |
| `NkGLSwapInterval::NK_GL_SWAP_ADAPTIVE_VSYNC` | `NkGLSwapInterval::NK_GLSwapInterval_Adaptive_VSync` | enum value |
| `NkGLSwapInterval::NK_GL_SWAP_IMMEDIATE` | `NkGLSwapInterval::NK_GLSwapInterval_Immediate` | enum value |
| `NkGLSwapInterval::NK_GL_SWAP_VSYNC` | `NkGLSwapInterval::NK_GLSwapInterval_VSync` | enum value |
| `NkGLSwapInterval::VSync` | `NkGLSwapInterval::NK_GLSwapInterval_VSync` | enum value |
| `NkGpuPreference::NK_DEFAULT` | `NkGpuPreference::NK_GpuPreference_Default` | enum value |
| `NkGpuPreference::NK_HIGH_PERFORMANCE` | `NkGpuPreference::NK_GpuPreference_High_Performance` | enum value |
| `NkGpuPreference::NK_LOW_POWER` | `NkGpuPreference::NK_GpuPreference_Low_Power` | enum value |
| `NkGpuVendor::NK_AMD` | `NkGpuVendor::NK_GpuVendor_Amd` | enum value |
| `NkGpuVendor::NK_ANY` | `NkGpuVendor::NK_GpuVendor_Any` | enum value |
| `NkGpuVendor::NK_APPLE` | `NkGpuVendor::NK_GpuVendor_Apple` | enum value |
| `NkGpuVendor::NK_ARM` | `NkGpuVendor::NK_GpuVendor_ARM` | enum value |
| `NkGpuVendor::NK_INTEL` | `NkGpuVendor::NK_GpuVendor_Intel` | enum value |
| `NkGpuVendor::NK_MICROSOFT` | `NkGpuVendor::NK_GpuVendor_Microsoft` | enum value |
| `NkGpuVendor::NK_NVIDIA` | `NkGpuVendor::NK_GpuVendor_Nvidia` | enum value |
| `NkGpuVendor::NK_QUALCOMM` | `NkGpuVendor::NK_GpuVendor_Qualcomm` | enum value |
| `NkPFDFlags::Default` | `NkPFDFlags::NK_PFDFlags_Default` | enum value |
| `NkPFDFlags::DefaultSingle` | `NkPFDFlags::NK_PFDFlags_Default_Single` | enum value |
| `NkPFDFlags::DoubleBuffer` | `NkPFDFlags::NK_PFDFlags_Double_Buffer` | enum value |
| `NkPFDFlags::DrawToBitmap` | `NkPFDFlags::NK_PFDFlags_Draw_To_Bitmap` | enum value |
| `NkPFDFlags::DrawToWindow` | `NkPFDFlags::NK_PFDFlags_Draw_To_Window` | enum value |
| `NkPFDFlags::NK_PFD_DEFAULT` | `NkPFDFlags::NK_PFDFlags_Default` | enum value |
| `NkPFDFlags::NK_PFD_DEFAULT_SINGLE` | `NkPFDFlags::NK_PFDFlags_Default_Single` | enum value |
| `NkPFDFlags::NK_PFD_DOUBLE_BUFFER` | `NkPFDFlags::NK_PFDFlags_Double_Buffer` | enum value |
| `NkPFDFlags::NK_PFD_DRAW_TO_BITMAP` | `NkPFDFlags::NK_PFDFlags_Draw_To_Bitmap` | enum value |
| `NkPFDFlags::NK_PFD_DRAW_TO_WINDOW` | `NkPFDFlags::NK_PFDFlags_Draw_To_Window` | enum value |
| `NkPFDFlags::NK_PFD_STEREO` | `NkPFDFlags::NK_PFDFlags_Stereo` | enum value |
| `NkPFDFlags::NK_PFD_SUPPORT_OPENGL` | `NkPFDFlags::NK_PFDFlags_Support_OpenGL` | enum value |
| `NkPFDFlags::NK_PFD_SWAP_COPY` | `NkPFDFlags::NK_PFDFlags_Swap_Copy` | enum value |
| `NkPFDFlags::NK_PFD_SWAP_EXCHANGE` | `NkPFDFlags::NK_PFDFlags_Swap_Exchange` | enum value |
| `NkPFDFlags::Stereo` | `NkPFDFlags::NK_PFDFlags_Stereo` | enum value |
| `NkPFDFlags::SupportOpenGL` | `NkPFDFlags::NK_PFDFlags_Support_OpenGL` | enum value |
| `NkPFDFlags::SwapCopy` | `NkPFDFlags::NK_PFDFlags_Swap_Copy` | enum value |
| `NkPFDFlags::SwapExchange` | `NkPFDFlags::NK_PFDFlags_Swap_Exchange` | enum value |
| `NkPFDPixelType::ColorIndex` | `NkPFDPixelType::NK_PFDPixelType_Color_Index` | enum value |
| `NkPFDPixelType::NK_PFD_PIXEL_COLOR_INDEX` | `NkPFDPixelType::NK_PFDPixelType_Color_Index` | enum value |
| `NkPFDPixelType::NK_PFD_PIXEL_RGBA` | `NkPFDPixelType::NK_PFDPixelType_RGBA` | enum value |
| `NkPFDPixelType::RGBA` | `NkPFDPixelType::NK_PFDPixelType_RGBA` | enum value |
| `renderer::NkBlendMode::NK_ADD` | `renderer::NkBlendMode::NK_BlendMode_Add` | enum value |
| `renderer::NkBlendMode::NK_ALPHA` | `renderer::NkBlendMode::NK_BlendMode_Alpha` | enum value |
| `renderer::NkBlendMode::NK_DARKEN` | `renderer::NkBlendMode::NK_BlendMode_Darken` | enum value |
| `renderer::NkBlendMode::NK_LIGHTEN` | `renderer::NkBlendMode::NK_BlendMode_Lighten` | enum value |
| `renderer::NkBlendMode::NK_MULTIPLY` | `renderer::NkBlendMode::NK_BlendMode_Multiply` | enum value |
| `renderer::NkBlendMode::NK_NONE` | `renderer::NkBlendMode::NK_BlendMode_None` | enum value |
| `renderer::NkBlendMode::NK_PLUS_LIGHTER` | `renderer::NkBlendMode::NK_BlendMode_Plus_Lighter` | enum value |
| `renderer::NkBlendMode::NK_SCREEN` | `renderer::NkBlendMode::NK_BlendMode_Screen` | enum value |
| `renderer::NkCanvasApp::Raison::ECRAN_ETEINT` | `renderer::NkCanvasApp::Reason::NK_Reason_Screen_Off` | enum value |
| `renderer::NkCanvasApp::Raison::INCONNUE` | `renderer::NkCanvasApp::Reason::NK_Reason_Unknown` | enum value |
| `renderer::NkCanvasApp::Raison::PREMIER_PLAN_PERDU` | `renderer::NkCanvasApp::Reason::NK_Reason_Foreground_Lost` | enum value |
| `renderer::NkMaterial::Uniform::Kind::Float` | `renderer::NkMaterial::Uniform::Kind::NK_Uniform_Float` | enum value |
| `renderer::NkMaterial::Uniform::Kind::Mat4` | `renderer::NkMaterial::Uniform::Kind::NK_Uniform_Mat4` | enum value |
| `renderer::NkMaterial::Uniform::Kind::Vec2` | `renderer::NkMaterial::Uniform::Kind::NK_Uniform_Vec2` | enum value |
| `renderer::NkMaterial::Uniform::Kind::Vec3` | `renderer::NkMaterial::Uniform::Kind::NK_Uniform_Vec3` | enum value |
| `renderer::NkMaterial::Uniform::Kind::Vec4` | `renderer::NkMaterial::Uniform::Kind::NK_Uniform_Vec4` | enum value |
| `renderer::NkPrimitiveType::NK_LINE_STRIP` | `renderer::NkPrimitiveType::NK_PrimitiveType_Line_Strip` | enum value |
| `renderer::NkPrimitiveType::NK_LINES` | `renderer::NkPrimitiveType::NK_PrimitiveType_Lines` | enum value |
| `renderer::NkPrimitiveType::NK_POINTS` | `renderer::NkPrimitiveType::NK_PrimitiveType_Points` | enum value |
| `renderer::NkPrimitiveType::NK_TRIANGLE_FAN` | `renderer::NkPrimitiveType::NK_PrimitiveType_Triangle_Fan` | enum value |
| `renderer::NkPrimitiveType::NK_TRIANGLE_STRIP` | `renderer::NkPrimitiveType::NK_PrimitiveType_Triangle_Strip` | enum value |
| `renderer::NkPrimitiveType::NK_TRIANGLES` | `renderer::NkPrimitiveType::NK_PrimitiveType_Triangles` | enum value |
| `renderer::NkResizePolicy::NK_FIT_CROP` | `renderer::NkResizePolicy::NK_ResizePolicy_Fit_Crop` | enum value |
| `renderer::NkResizePolicy::NK_FIT_LETTERBOX` | `renderer::NkResizePolicy::NK_ResizePolicy_Fit_Letterbox` | enum value |
| `renderer::NkResizePolicy::NK_FOLLOW_WINDOW` | `renderer::NkResizePolicy::NK_ResizePolicy_Follow_Window` | enum value |
| `renderer::NkResizePolicy::NK_INTEGER_SCALE` | `renderer::NkResizePolicy::NK_ResizePolicy_Integer_Scale` | enum value |
| `renderer::NkResizePolicy::NK_MANUAL` | `renderer::NkResizePolicy::NK_ResizePolicy_Manual` | enum value |
| `renderer::NkResizePolicy::NK_STRETCH` | `renderer::NkResizePolicy::NK_ResizePolicy_Stretch` | enum value |
| `renderer::NkShaderStage::NK_FRAGMENT` | `renderer::NkShaderStage::NK_ShaderStage_Fragment` | enum value |
| `renderer::NkShaderStage::NK_VERTEX` | `renderer::NkShaderStage::NK_ShaderStage_Vertex` | enum value |
| `renderer::NkTextStyle::NK_BOLD` | `renderer::NkTextStyle::NK_TextStyle_Bold` | enum value |
| `renderer::NkTextStyle::NK_ITALIC` | `renderer::NkTextStyle::NK_TextStyle_Italic` | enum value |
| `renderer::NkTextStyle::NK_REGULAR` | `renderer::NkTextStyle::NK_TextStyle_Regular` | enum value |
| `renderer::NkTextStyle::NK_STRIKE_THROUGH` | `renderer::NkTextStyle::NK_TextStyle_Strike_Through` | enum value |
| `renderer::NkTextStyle::NK_UNDERLINED` | `renderer::NkTextStyle::NK_TextStyle_Underlined` | enum value |
| `renderer::NkTextureFilter::NK_LINEAR` | `renderer::NkTextureFilter::NK_TextureFilter_Linear` | enum value |
| `renderer::NkTextureFilter::NK_NEAREST` | `renderer::NkTextureFilter::NK_TextureFilter_Nearest` | enum value |
| `renderer::NkTextureWrap::NK_CLAMP` | `renderer::NkTextureWrap::NK_TextureWrap_Clamp` | enum value |
| `renderer::NkTextureWrap::NK_MIRROR_REPEAT` | `renderer::NkTextureWrap::NK_TextureWrap_Mirror_Repeat` | enum value |
| `renderer::NkTextureWrap::NK_REPEAT` | `renderer::NkTextureWrap::NK_TextureWrap_Repeat` | enum value |
| `renderer::NkEchelleAppliquerListe` | `renderer::NkScaleApplyList` | function |
| `renderer::NkEchelleArrondi` | `renderer::NkScaleRounded` | function |
| `renderer::NkEchelleBits` | `renderer::NkScaleBits` | function |
| `renderer::NkEchelleCalerGlyphe` | `renderer::NkScaleAlignGlyph` | function |
| `renderer::NkEchelleConvertirFace` | `renderer::NkScaleConvertFace` | function |
| `renderer::NkEchelleConvertirPolice` | `renderer::NkScaleConvertFont` | function |
| `renderer::NkEchelleTable` | `renderer::NkFindScaleTable` | function |
| `renderer::NkMipmapsImageDemandee` | `renderer::NkMipmapsRequestedImage` | function |
| `renderer::NkMipmapsMutationBanc` | `renderer::NkMipmapsBenchMutation` | function |
| `renderer::NkMipmapsPoserImage` | `renderer::NkMipmapsSetImage` | function |
| `renderer::NkRihenLogoHauteur` | `renderer::NkRihenLogoHeight` | function |
| `renderer::NkRihenLogoLargeur` | `renderer::NkRihenLogoWidth` | function |
| `renderer::NkRihenMarqueSVG` | `renderer::NkRihenBrandSVG` | function |
| `renderer::NkRihenMarqueTaille` | `renderer::NkRihenBrandSize` | function |
| `renderer::NkRihenMarqueTexId` | `renderer::NkRihenBrandTexId` | function |
| `renderer::NkSWBalayerTriangle` | `renderer::NkSWScanTriangle` | function |
| `renderer::NkSWCanalUni` | `renderer::NkSWUniformChannel` | function |
| `renderer::NkSWLignesCouvertes` | `renderer::NkSWCoveredLines` | function |
| `renderer::NkSWPixelsCouverts` | `renderer::NkSWCoveredPixels` | function |
| `renderer::NkSWSurArete` | `renderer::NkSWOnEdge` | function |
| `renderer::NkTexte` | `renderer::NkDrawText` | function |
| `renderer::NkTexteADroite` | `renderer::NkTextRightAligned` | function |
| `renderer::NkTexteCentre` | `renderer::NkTextCentered` | function |
| `renderer::NkTexteCentreTaille` | `renderer::NkTextCenteredSize` | function |
| `renderer::NkTexteDansBoite` | `renderer::NkTextInBox` | function |
| `renderer::NkTexteHauteurLigne` | `renderer::NkTextLineHeight` | function |
| `renderer::NkTexteLargeur` | `renderer::NkTextWidth` | function |
| `NkDX11Context::ChangerEchantillons` | `NkDX11Context::ChangeSamples` | method |
| `NkDX12Context::CopierPourCapture` | `NkDX12Context::CopyForCapture` | method |
| `NkDX12Context::LireDerniereImage` | `NkDX12Context::ReadLastImage` | method |
| `NkIGraphicsContext::ChangerEchantillons` | `NkIGraphicsContext::ChangeSamples` | method |
| `NkOpenGLContext::ChangerEchantillons` | `NkOpenGLContext::ChangeSamples` | method |
| `NkOpenGLContext::EchantillonsObtenus` | `NkOpenGLContext::ObtainedSamples` | method |
| `NkOpenGLContext::GarderImageAvantPresentation` | `NkOpenGLContext::KeepImageBeforePresent` | method |
| `NkVulkanContext::CopierPourCapture` | `NkVulkanContext::CopyForCapture` | method |
| `NkVulkanContext::LibererRelecture` | `NkVulkanContext::ReleaseReadback` | method |
| `NkVulkanContext::LireDerniereImage` | `NkVulkanContext::ReadLastImage` | method |
| `renderer::NkBatchRenderer2D::CentreDeReference` | `renderer::NkBatchRenderer2D::ReferenceCenter` | method |
| `renderer::NkCanvasApp::CadencerTrame` | `renderer::NkCanvasApp::PaceFrame` | method |
| `renderer::NkCanvasApp::ChangerLissage` | `renderer::NkCanvasApp::ChangeSmoothing` | method |
| `renderer::NkCanvasApp::ChangerTexteCoupe` | `renderer::NkCanvasApp::ChangeTextSmoothingOff` | method |
| `renderer::NkCanvasApp::DorsalDemande` | `renderer::NkCanvasApp::RequestedBackend` | method |
| `renderer::NkCanvasApp::DorsalRetenu` | `renderer::NkCanvasApp::ChosenBackend` | method |
| `renderer::NkCanvasApp::EchantillonsObtenus` | `renderer::NkCanvasApp::ObtainedSamples` | method |
| `renderer::NkCanvasApp::EpinglerEcran` | `renderer::NkCanvasApp::PinScreen` | method |
| `renderer::NkCanvasApp::GarderEcranAllume` | `renderer::NkCanvasApp::KeepScreenOn` | method |
| `renderer::NkCanvasApp::Lissage` | `renderer::NkCanvasApp::Smoothing` | method |
| `renderer::NkCanvasApp::LissageParDefaut` | `renderer::NkCanvasApp::DefaultSmoothing` | method |
| `renderer::NkCanvasApp::MesurerRaisonDeLaPause` | `renderer::NkCanvasApp::MeasurePauseReason` | method |
| `renderer::NkCanvasApp::OnPeripheriqueIrrecuperable` | `renderer::NkCanvasApp::OnDeviceUnrecoverable` | method |
| `renderer::NkCanvasApp::OnPeripheriquePerdu` | `renderer::NkCanvasApp::OnDeviceLost` | method |
| `renderer::NkCanvasApp::OnPeripheriqueRecree` | `renderer::NkCanvasApp::OnDeviceRecreated` | method |
| `renderer::NkCanvasApp::OnTexteCoupeChange` | `renderer::NkCanvasApp::OnTextSmoothingOffChange` | method |
| `renderer::NkCanvasApp::PertesDuPeripherique` | `renderer::NkCanvasApp::DeviceLosses` | method |
| `renderer::NkCanvasApp::PoserLissage` | `renderer::NkCanvasApp::SetSmoothing` | method |
| `renderer::NkCanvasApp::RaisonDeLaPause` | `renderer::NkCanvasApp::PauseReason` | method |
| `renderer::NkCanvasApp::ReprendreApresPerte` | `renderer::NkCanvasApp::ResumeAfterLoss` | method |
| `renderer::NkCanvasApp::ResoudreBackend` | `renderer::NkCanvasApp::ResolveBackend` | method |
| `renderer::NkCanvasApp::TexteCoupe` | `renderer::NkCanvasApp::TextSmoothingOff` | method |
| `renderer::NkCanvasApp::TexteCoupePourLeDorsal` | `renderer::NkCanvasApp::TextSmoothingOffForBackend` | method |
| `renderer::NkCanvasApp::UneImageHorsBoucle` | `renderer::NkCanvasApp::OneFrameOutsideLoop` | method |
| `renderer::NkCanvasGuiApp::AppliquerEchelle` | `renderer::NkCanvasGuiApp::ApplyScale` | method |
| `renderer::NkCanvasGuiApp::ChargerLogoCompletRihen` | `renderer::NkCanvasGuiApp::LoadFullRihenLogo` | method |
| `renderer::NkCanvasGuiApp::ChargerLogoRihen` | `renderer::NkCanvasGuiApp::LoadRihenLogo` | method |
| `renderer::NkCanvasGuiApp::ConvertirEtTeleverserPolice` | `renderer::NkCanvasGuiApp::ConvertAndUploadFont` | method |
| `renderer::NkCanvasGuiApp::EchelleRendu` | `renderer::NkCanvasGuiApp::RenderScale` | method |
| `renderer::NkCanvasGuiApp::EchelleVoulue` | `renderer::NkCanvasGuiApp::DesiredScale` | method |
| `renderer::NkCanvasGuiApp::HauteurLogique` | `renderer::NkCanvasGuiApp::LogicalHeight` | method |
| `renderer::NkCanvasGuiApp::LargeurLogique` | `renderer::NkCanvasGuiApp::LogicalWidth` | method |
| `renderer::NkCanvasGuiApp::LogoCompletRihenTexId` | `renderer::NkCanvasGuiApp::FullRihenLogoTexId` | method |
| `renderer::NkCanvasGuiApp::MutationPolice` | `renderer::NkCanvasGuiApp::FontMutation` | method |
| `renderer::NkCanvasGuiApp::OnGuiPeripheriquePerdu` | `renderer::NkCanvasGuiApp::OnGuiDeviceLost` | method |
| `renderer::NkCanvasGuiApp::OnGuiPeripheriqueRecree` | `renderer::NkCanvasGuiApp::OnGuiDeviceRecreated` | method |
| `renderer::NkCanvasGuiApp::OnPeripheriquePerdu` | `renderer::NkCanvasGuiApp::OnDeviceLost` | method |
| `renderer::NkCanvasGuiApp::OnPeripheriqueRecree` | `renderer::NkCanvasGuiApp::OnDeviceRecreated` | method |
| `renderer::NkCanvasGuiApp::OnTexteCoupeChange` | `renderer::NkCanvasGuiApp::OnTextSmoothingOffChange` | method |
| `renderer::NkCanvasGuiApp::PoserTexteCoupeAuDorsal` | `renderer::NkCanvasGuiApp::PushTextSmoothingOffToBackend` | method |
| `renderer::NkCanvasGuiApp::RelaisTeleversement` | `renderer::NkCanvasGuiApp::UploadRelay` | method |
| `renderer::NkCanvasGuiApp::TableEchelle` | `renderer::NkCanvasGuiApp::ScaleTable` | method |
| `renderer::NkCanvasGuiApp::TaillePoliceCorps` | `renderer::NkCanvasGuiApp::BodyFontSize` | method |
| `renderer::NkCanvasGuiApp::TeleverserImage` | `renderer::NkCanvasGuiApp::UploadImage` | method |
| `renderer::NkCanvasGuiApp::TeleverserPolice` | `renderer::NkCanvasGuiApp::UploadFont` | method |
| `renderer::NkCanvasGuiApp::TexturesDeLInterface` | `renderer::NkCanvasGuiApp::InterfaceTextures` | method |
| `renderer::NkCanvasSplash::Avancer` | `renderer::NkCanvasSplash::Advance` | method |
| `renderer::NkCanvasSplash::Dessiner` | `renderer::NkCanvasSplash::Draw` | method |
| `renderer::NkCanvasSplash::DessinerMoteur` | `renderer::NkCanvasSplash::DrawEngine` | method |
| `renderer::NkCanvasSplash::DessinerRihen` | `renderer::NkCanvasSplash::DrawRihen` | method |
| `renderer::NkCanvasSplash::Echelle` | `renderer::NkCanvasSplash::Scale` | method |
| `renderer::NkCanvasSplash::Opacite` | `renderer::NkCanvasSplash::Opacity` | method |
| `renderer::NkCanvasSplash::Petrole` | `renderer::NkCanvasSplash::Teal` | method |
| `renderer::NkCanvasSplash::PetroleFonce` | `renderer::NkCanvasSplash::DarkTeal` | method |
| `renderer::NkCanvasSplash::PoserJeu` | `renderer::NkCanvasSplash::SetGame` | method |
| `renderer::NkCanvasSplash::Reprendre` | `renderer::NkCanvasSplash::Resume` | method |
| `renderer::NkCanvasSplash::Sauter` | `renderer::NkCanvasSplash::Skip` | method |
| `renderer::NkCanvasSplash::Termine` | `renderer::NkCanvasSplash::Finished` | method |
| `renderer::NkGuiCanvasBackend::ConvertirPolice` | `renderer::NkGuiCanvasBackend::ConvertFont` | method |
| `renderer::NkGuiCanvasBackend::Echelle` | `renderer::NkGuiCanvasBackend::Scale` | method |
| `renderer::NkGuiCanvasBackend::EnvoiAvant` | `renderer::NkGuiCanvasBackend::SubmitBefore` | method |
| `renderer::NkGuiCanvasBackend::LibererAtlas` | `renderer::NkGuiCanvasBackend::ReleaseAtlas` | method |
| `renderer::NkGuiCanvasBackend::OublierGPU` | `renderer::NkGuiCanvasBackend::ForgetGPU` | method |
| `renderer::NkGuiCanvasBackend::PoserAtlas` | `renderer::NkGuiCanvasBackend::SetAtlas` | method |
| `renderer::NkGuiCanvasBackend::PoserEchelle` | `renderer::NkGuiCanvasBackend::SetScale` | method |
| `renderer::NkGuiCanvasBackend::PoserTexteCoupe` | `renderer::NkGuiCanvasBackend::SetTextSmoothingOff` | method |
| `renderer::NkGuiCanvasBackend::PreparerAtlas` | `renderer::NkGuiCanvasBackend::PrepareAtlas` | method |
| `renderer::NkGuiCanvasBackend::RecalerGlyphes` | `renderer::NkGuiCanvasBackend::RealignGlyphs` | method |
| `renderer::NkGuiCanvasBackend::RecreerGPU` | `renderer::NkGuiCanvasBackend::RecreateGPU` | method |
| `renderer::NkGuiCanvasBackend::RecreerUne` | `renderer::NkGuiCanvasBackend::RecreateOne` | method |
| `renderer::NkGuiCanvasBackend::Releve` | `renderer::NkGuiCanvasBackend::Record` | method |
| `renderer::NkGuiCanvasBackend::TableEchelle` | `renderer::NkGuiCanvasBackend::ScaleTable` | method |
| `renderer::NkGuiCanvasBackend::TexteCoupe` | `renderer::NkGuiCanvasBackend::TextSmoothingOff` | method |
| `renderer::NkGuiCanvasBackend::TexturesTenues` | `renderer::NkGuiCanvasBackend::HeldTextures` | method |
| `renderer::NkRenderTexture::RestaurerCamera` | `renderer::NkRenderTexture::RestoreCamera` | method |
| `renderer::NkRenderTexture::SetVueSansMarquer` | `renderer::NkRenderTexture::SetViewWithoutMarking` | method |
| `renderer::NkSoftwareRenderer2D::EnEspaceEcran` | `renderer::NkSoftwareRenderer2D::InScreenSpace` | method |
| `renderer::NkSpriteSheet::NommerParDefaut` | `renderer::NkSpriteSheet::NameByDefault` | method |
| `renderer::NkTableEchelle::Trouver` | `renderer::NkScaleTable::Find` | method |
| `renderer::NkTexture::CreerSurDorsal` | `renderer::NkTexture::CreateOnBackend` | method |
| `renderer::NkTexture::Reserver` | `renderer::NkTexture::Reserve` | method |
| `renderer::NkTexture::VivantesGPU` | `renderer::NkTexture::LiveOnGPU` | method |
| `NkDX12Context::mEmpreinte` | `NkDX12Context::mFootprint` | field |
| `NkDX12Context::mGarderImage` | `NkDX12Context::mKeepImage` | field |
| `NkDX12Context::mImageGardee` | `NkDX12Context::mKeptImage` | field |
| `NkDX12Context::mRelecture` | `NkDX12Context::mReadback` | field |
| `NkDX12Context::mRelectureFormat` | `NkDX12Context::mReadbackFormat` | field |
| `NkDX12Context::mRelectureTaille` | `NkDX12Context::mReadbackSize` | field |
| `NkOpenGLContext::mDerniereHauteur` | `NkOpenGLContext::mLastHeight` | field |
| `NkOpenGLContext::mDerniereImage` | `NkOpenGLContext::mLastImage` | field |
| `NkOpenGLContext::mDerniereLargeur` | `NkOpenGLContext::mLastWidth` | field |
| `NkOpenGLContext::mEchantillonsObtenus` | `NkOpenGLContext::mObtainedSamples` | field |
| `NkOpenGLContext::mGarderImage` | `NkOpenGLContext::mKeepImage` | field |
| `NkVulkanContext::mChaineEtendue` | `NkVulkanContext::mChainExtent` | field |
| `NkVulkanContext::mChaineLisible` | `NkVulkanContext::mReadableChain` | field |
| `NkVulkanContext::mGarderImage` | `NkVulkanContext::mKeepImage` | field |
| `NkVulkanContext::mImageGardee` | `NkVulkanContext::mKeptImage` | field |
| `NkVulkanContext::mRelecture` | `NkVulkanContext::mReadback` | field |
| `NkVulkanContext::mRelectureEtendue` | `NkVulkanContext::mReadbackExtent` | field |
| `NkVulkanContext::mRelectureMemoire` | `NkVulkanContext::mReadbackMemory` | field |
| `NkVulkanContext::mRelectureTaille` | `NkVulkanContext::mReadbackSize` | field |
| `renderer::NkCanvasApp::mBackendDuDefaut` | `renderer::NkCanvasApp::mDefaultBackend` | field |
| `renderer::NkCanvasApp::mBackendResolu` | `renderer::NkCanvasApp::mResolvedBackend` | field |
| `renderer::NkCanvasApp::mDensiteImposee` | `renderer::NkCanvasApp::mForcedDensity` | field |
| `renderer::NkCanvasApp::mDorsalDemande` | `renderer::NkCanvasApp::mRequestedBackend` | field |
| `renderer::NkCanvasApp::mEchantillons` | `renderer::NkCanvasApp::mSamples` | field |
| `renderer::NkCanvasApp::mLissage` | `renderer::NkCanvasApp::mSmoothing` | field |
| `renderer::NkCanvasApp::mLissageLigne` | `renderer::NkCanvasApp::mSmoothingLine` | field |
| `renderer::NkCanvasApp::mPertesDuPeripherique` | `renderer::NkCanvasApp::mDeviceLosses` | field |
| `renderer::NkCanvasApp::mRaisonPause` | `renderer::NkCanvasApp::mPauseReason` | field |
| `renderer::NkCanvasApp::mTexteCoupe` | `renderer::NkCanvasApp::mTextSmoothingOff` | field |
| `renderer::NkCanvasApp::mTexteCoupeLigne` | `renderer::NkCanvasApp::mTextSmoothingOffLine` | field |
| `renderer::NkCanvasApp::mZoneSureImposee` | `renderer::NkCanvasApp::mForcedSafeZone` | field |
| `renderer::NkCanvasAppConfig::fenetre` | `renderer::NkCanvasAppConfig::window` | field |
| `renderer::NkCanvasAppConfig::imagesParSeconde` | `renderer::NkCanvasAppConfig::framesPerSecond` | field |
| `renderer::NkCanvasAppConfig::lissage` | `renderer::NkCanvasAppConfig::smoothing` | field |
| `renderer::NkCanvasAppConfig::repliDeDorsal` | `renderer::NkCanvasAppConfig::backendFallback` | field |
| `renderer::NkCanvasAppConfig::texteCoupe` | `renderer::NkCanvasAppConfig::textSmoothingOff` | field |
| `renderer::NkCanvasGuiApp::mCalagePolices` | `renderer::NkCanvasGuiApp::mFontHinting` | field |
| `renderer::NkCanvasGuiApp::mContrastePolices` | `renderer::NkCanvasGuiApp::mFontContrast` | field |
| `renderer::NkCanvasGuiApp::mEchelleRendu` | `renderer::NkCanvasGuiApp::mRenderScale` | field |
| `renderer::NkCanvasGuiApp::mGammaPolices` | `renderer::NkCanvasGuiApp::mFontGamma` | field |
| `renderer::NkCanvasGuiApp::mLogoCompletPret` | `renderer::NkCanvasGuiApp::mFullLogoReady` | field |
| `renderer::NkCanvasGuiApp::mLogoPret` | `renderer::NkCanvasGuiApp::mLogoReady` | field |
| `renderer::NkCanvasGuiApp::mPolicesNettes` | `renderer::NkCanvasGuiApp::mSharpFonts` | field |
| `renderer::NkCanvasSplash::mNom` | `renderer::NkCanvasSplash::mName` | field |
| `renderer::NkCanvasSplash::mTemps` | `renderer::NkCanvasSplash::mTime` | field |
| `renderer::NkCanvasSplash::mTermine` | `renderer::NkCanvasSplash::mFinished` | field |
| `renderer::NkCanvasSplash::mVolet` | `renderer::NkCanvasSplash::mPane` | field |
| `renderer::NkGlypheEchelle::cleU` | `renderer::NkGlyphScale::keyU` | field |
| `renderer::NkGlypheEchelle::cleV` | `renderer::NkGlyphScale::keyV` | field |
| `renderer::NkGuiCanvasBackend::AtlasPrepare::coupe` | `renderer::NkGuiCanvasBackend::AtlasPrepare::cut` | field |
| `renderer::NkGuiCanvasBackend::AtlasPrepare::ligne` | `renderer::NkGuiCanvasBackend::AtlasPrepare::line` | field |
| `renderer::NkGuiCanvasBackend::mEchelle` | `renderer::NkGuiCanvasBackend::mScale` | field |
| `renderer::NkGuiCanvasBackend::mTexteCoupe` | `renderer::NkGuiCanvasBackend::mTextSmoothingOff` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::actif` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::active` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::appels` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::calls` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::balayage` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::scan` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::boucle` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::loop` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::cmdsSansTexture` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::cmdsWithoutTexture` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::commandes` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::commands` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::derniereRealloc` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::lastRealloc` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::drawCallsDepart` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::drawCallsStart` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::fin` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::end` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::indicesTraites` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::handledIndices` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::neufsDepart` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::newAtStart` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::pilote` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::driver` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::prevValide` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::prevValid` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::rebasage` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::rebasing` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::recopie` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::copy` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::ressources` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::resources` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::transTNul` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::transTZero` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::transTNulRognageIdentique` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::transTZeroCropIdentical` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::vidagesDepart` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::flushesAtStart` | field |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::zerosPerdus` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::lostZeros` | field |
| `renderer::NkOpenGLRenderer2D::mUniProj` | `renderer::NkOpenGLRenderer2D::mUniformProj` | field |
| `renderer::NkOpenGLRenderer2D::mUniTex` | `renderer::NkOpenGLRenderer2D::mUniformTex` | field |
| `renderer::NkRenderStats2D::tamponsNeufs` | `renderer::NkRenderStats2D::newBuffers` | field |
| `renderer::NkRenderStats2D::vidages` | `renderer::NkRenderStats2D::flushes` | field |
| `renderer::NkRenderTexture::mCameraSauvee` | `renderer::NkRenderTexture::mSavedCamera` | field |
| `renderer::NkRenderTexture::mViewportPrecedent` | `renderer::NkRenderTexture::mPreviousViewport` | field |
| `renderer::NkRenderTexture::mVuePrecedente` | `renderer::NkRenderTexture::mPreviousView` | field |
| `renderer::NkRenderTexture::mVuePrecedenteCustom` | `renderer::NkRenderTexture::mPreviousViewCustom` | field |
| `renderer::NkSheetCell::nom` | `renderer::NkSheetCell::name` | field |
| `renderer::NkSheetGrid::colonnes` | `renderer::NkSheetGrid::columns` | field |
| `renderer::NkSheetGrid::ecartX` | `renderer::NkSheetGrid::gapX` | field |
| `renderer::NkSheetGrid::ecartY` | `renderer::NkSheetGrid::gapY` | field |
| `renderer::NkSheetGrid::lignes` | `renderer::NkSheetGrid::lines` | field |
| `renderer::NkSheetGrid::margeBas` | `renderer::NkSheetGrid::marginBottom` | field |
| `renderer::NkSheetGrid::margeDroite` | `renderer::NkSheetGrid::marginRight` | field |
| `renderer::NkSheetGrid::margeGauche` | `renderer::NkSheetGrid::marginLeft` | field |
| `renderer::NkSheetGrid::margeHaut` | `renderer::NkSheetGrid::marginTop` | field |
| `renderer::NkSheetGrid::utileH` | `renderer::NkSheetGrid::usefulH` | field |
| `renderer::NkSheetGrid::utileL` | `renderer::NkSheetGrid::usefulL` | field |
| `renderer::NkSheetGrid::utileX` | `renderer::NkSheetGrid::usefulX` | field |
| `renderer::NkSheetGrid::utileY` | `renderer::NkSheetGrid::usefulY` | field |
| `renderer::NkSoftwareRenderer2D::mProjetes` | `renderer::NkSoftwareRenderer2D::mProjected` | field |
| `renderer::NkTableEchelle::masque` | `renderer::NkScaleTable::mask` | field |
| `renderer::NkTableEchelle::tailleLogique` | `renderer::NkScaleTable::logicalSize` | field |
| `renderer::NkCanvasSplash::kDureeVolet` | `renderer::NkCanvasSplash::kPaneDuration` | variable |
| `renderer::NkCanvasSplash::kEntree` | `renderer::NkCanvasSplash::kInput` | variable |
| `renderer::NkCanvasSplash::kMaintien` | `renderer::NkCanvasSplash::kHold` | variable |
| `renderer::NkCanvasSplash::kNbVolets` | `renderer::NkCanvasSplash::kPaneCount` | variable |
| `renderer::NkCanvasSplash::kSortie` | `renderer::NkCanvasSplash::kOutput` | variable |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKCanvas/src/NKCanvas/App/NkCanvasTexte.h` | `Kernel/Runtime/NKCanvas/src/NKCanvas/App/NkCanvasText.h` |
| `Kernel/Runtime/NKCanvas/src/NKCanvas/App/NkRihenMarque.h` | `Kernel/Runtime/NKCanvas/src/NKCanvas/App/NkRihenBrand.h` |
| `Kernel/Runtime/NKCanvas/src/NKCanvas/Backend/Software/NkSWBalayage.h` | `Kernel/Runtime/NKCanvas/src/NKCanvas/Backend/Software/NkSWScan.h` |
