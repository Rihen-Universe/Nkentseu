---
titre: Migration de NKCanvas : anciens et nouveaux noms
resume: Les anciens noms de NKCanvas et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkcanvas
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `renderer::NkGlypheEchelle` | `renderer::NkGlyphScale` | structure |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit` | `renderer::NkGuiCanvasBackend::NkSubmitRecord` | structure |
| `renderer::NkSWSommet` | `renderer::NkSWVertex` | structure |
| `renderer::NkTableEchelle` | `renderer::NkScaleTable` | structure |
| `renderer::NkCanvasApp::Raison` | `renderer::NkCanvasApp::Reason` | énumération |
| `NkGLContextFlags::Debug` | `NkGLContextFlags::NK_GLContextFlags_Debug` | valeur d'énumération |
| `NkGLContextFlags::ForwardCompat` | `NkGLContextFlags::NK_GLContextFlags_Forward_Compat` | valeur d'énumération |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_DEBUG` | `NkGLContextFlags::NK_GLContextFlags_Debug` | valeur d'énumération |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_FORWARD_COMPAT` | `NkGLContextFlags::NK_GLContextFlags_Forward_Compat` | valeur d'énumération |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_NO_ERROR` | `NkGLContextFlags::NK_GLContextFlags_No_Error` | valeur d'énumération |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_NONE` | `NkGLContextFlags::NK_GLContextFlags_None` | valeur d'énumération |
| `NkGLContextFlags::NK_GL_CONTEXT_FLAG_ROBUST_ACCESS` | `NkGLContextFlags::NK_GLContextFlags_Robust_Access` | valeur d'énumération |
| `NkGLContextFlags::NoError` | `NkGLContextFlags::NK_GLContextFlags_No_Error` | valeur d'énumération |
| `NkGLContextFlags::NoneFlag` | `NkGLContextFlags::NK_GLContextFlags_None` | valeur d'énumération |
| `NkGLContextFlags::RobustAccess` | `NkGLContextFlags::NK_GLContextFlags_Robust_Access` | valeur d'énumération |
| `NkGLProfile::Compatibility` | `NkGLProfile::NK_GLProfile_Compatibility` | valeur d'énumération |
| `NkGLProfile::Core` | `NkGLProfile::NK_GLProfile_Core` | valeur d'énumération |
| `NkGLProfile::ES` | `NkGLProfile::NK_GLProfile_ES` | valeur d'énumération |
| `NkGLProfile::NK_GL_PROFILE_COMPATIBILITY` | `NkGLProfile::NK_GLProfile_Compatibility` | valeur d'énumération |
| `NkGLProfile::NK_GL_PROFILE_CORE` | `NkGLProfile::NK_GLProfile_Core` | valeur d'énumération |
| `NkGLProfile::NK_GL_PROFILE_ES` | `NkGLProfile::NK_GLProfile_ES` | valeur d'énumération |
| `NkGLSwapInterval::AdaptiveVSync` | `NkGLSwapInterval::NK_GLSwapInterval_Adaptive_VSync` | valeur d'énumération |
| `NkGLSwapInterval::Immediate` | `NkGLSwapInterval::NK_GLSwapInterval_Immediate` | valeur d'énumération |
| `NkGLSwapInterval::NK_GL_SWAP_ADAPTIVE_VSYNC` | `NkGLSwapInterval::NK_GLSwapInterval_Adaptive_VSync` | valeur d'énumération |
| `NkGLSwapInterval::NK_GL_SWAP_IMMEDIATE` | `NkGLSwapInterval::NK_GLSwapInterval_Immediate` | valeur d'énumération |
| `NkGLSwapInterval::NK_GL_SWAP_VSYNC` | `NkGLSwapInterval::NK_GLSwapInterval_VSync` | valeur d'énumération |
| `NkGLSwapInterval::VSync` | `NkGLSwapInterval::NK_GLSwapInterval_VSync` | valeur d'énumération |
| `NkGpuPreference::NK_DEFAULT` | `NkGpuPreference::NK_GpuPreference_Default` | valeur d'énumération |
| `NkGpuPreference::NK_HIGH_PERFORMANCE` | `NkGpuPreference::NK_GpuPreference_High_Performance` | valeur d'énumération |
| `NkGpuPreference::NK_LOW_POWER` | `NkGpuPreference::NK_GpuPreference_Low_Power` | valeur d'énumération |
| `NkGpuVendor::NK_AMD` | `NkGpuVendor::NK_GpuVendor_Amd` | valeur d'énumération |
| `NkGpuVendor::NK_ANY` | `NkGpuVendor::NK_GpuVendor_Any` | valeur d'énumération |
| `NkGpuVendor::NK_APPLE` | `NkGpuVendor::NK_GpuVendor_Apple` | valeur d'énumération |
| `NkGpuVendor::NK_ARM` | `NkGpuVendor::NK_GpuVendor_ARM` | valeur d'énumération |
| `NkGpuVendor::NK_INTEL` | `NkGpuVendor::NK_GpuVendor_Intel` | valeur d'énumération |
| `NkGpuVendor::NK_MICROSOFT` | `NkGpuVendor::NK_GpuVendor_Microsoft` | valeur d'énumération |
| `NkGpuVendor::NK_NVIDIA` | `NkGpuVendor::NK_GpuVendor_Nvidia` | valeur d'énumération |
| `NkGpuVendor::NK_QUALCOMM` | `NkGpuVendor::NK_GpuVendor_Qualcomm` | valeur d'énumération |
| `NkPFDFlags::Default` | `NkPFDFlags::NK_PFDFlags_Default` | valeur d'énumération |
| `NkPFDFlags::DefaultSingle` | `NkPFDFlags::NK_PFDFlags_Default_Single` | valeur d'énumération |
| `NkPFDFlags::DoubleBuffer` | `NkPFDFlags::NK_PFDFlags_Double_Buffer` | valeur d'énumération |
| `NkPFDFlags::DrawToBitmap` | `NkPFDFlags::NK_PFDFlags_Draw_To_Bitmap` | valeur d'énumération |
| `NkPFDFlags::DrawToWindow` | `NkPFDFlags::NK_PFDFlags_Draw_To_Window` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_DEFAULT` | `NkPFDFlags::NK_PFDFlags_Default` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_DEFAULT_SINGLE` | `NkPFDFlags::NK_PFDFlags_Default_Single` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_DOUBLE_BUFFER` | `NkPFDFlags::NK_PFDFlags_Double_Buffer` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_DRAW_TO_BITMAP` | `NkPFDFlags::NK_PFDFlags_Draw_To_Bitmap` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_DRAW_TO_WINDOW` | `NkPFDFlags::NK_PFDFlags_Draw_To_Window` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_STEREO` | `NkPFDFlags::NK_PFDFlags_Stereo` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_SUPPORT_OPENGL` | `NkPFDFlags::NK_PFDFlags_Support_OpenGL` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_SWAP_COPY` | `NkPFDFlags::NK_PFDFlags_Swap_Copy` | valeur d'énumération |
| `NkPFDFlags::NK_PFD_SWAP_EXCHANGE` | `NkPFDFlags::NK_PFDFlags_Swap_Exchange` | valeur d'énumération |
| `NkPFDFlags::Stereo` | `NkPFDFlags::NK_PFDFlags_Stereo` | valeur d'énumération |
| `NkPFDFlags::SupportOpenGL` | `NkPFDFlags::NK_PFDFlags_Support_OpenGL` | valeur d'énumération |
| `NkPFDFlags::SwapCopy` | `NkPFDFlags::NK_PFDFlags_Swap_Copy` | valeur d'énumération |
| `NkPFDFlags::SwapExchange` | `NkPFDFlags::NK_PFDFlags_Swap_Exchange` | valeur d'énumération |
| `NkPFDPixelType::ColorIndex` | `NkPFDPixelType::NK_PFDPixelType_Color_Index` | valeur d'énumération |
| `NkPFDPixelType::NK_PFD_PIXEL_COLOR_INDEX` | `NkPFDPixelType::NK_PFDPixelType_Color_Index` | valeur d'énumération |
| `NkPFDPixelType::NK_PFD_PIXEL_RGBA` | `NkPFDPixelType::NK_PFDPixelType_RGBA` | valeur d'énumération |
| `NkPFDPixelType::RGBA` | `NkPFDPixelType::NK_PFDPixelType_RGBA` | valeur d'énumération |
| `renderer::NkBlendMode::NK_ADD` | `renderer::NkBlendMode::NK_BlendMode_Add` | valeur d'énumération |
| `renderer::NkBlendMode::NK_ALPHA` | `renderer::NkBlendMode::NK_BlendMode_Alpha` | valeur d'énumération |
| `renderer::NkBlendMode::NK_DARKEN` | `renderer::NkBlendMode::NK_BlendMode_Darken` | valeur d'énumération |
| `renderer::NkBlendMode::NK_LIGHTEN` | `renderer::NkBlendMode::NK_BlendMode_Lighten` | valeur d'énumération |
| `renderer::NkBlendMode::NK_MULTIPLY` | `renderer::NkBlendMode::NK_BlendMode_Multiply` | valeur d'énumération |
| `renderer::NkBlendMode::NK_NONE` | `renderer::NkBlendMode::NK_BlendMode_None` | valeur d'énumération |
| `renderer::NkBlendMode::NK_PLUS_LIGHTER` | `renderer::NkBlendMode::NK_BlendMode_Plus_Lighter` | valeur d'énumération |
| `renderer::NkBlendMode::NK_SCREEN` | `renderer::NkBlendMode::NK_BlendMode_Screen` | valeur d'énumération |
| `renderer::NkCanvasApp::Raison::ECRAN_ETEINT` | `renderer::NkCanvasApp::Reason::NK_Reason_Screen_Off` | valeur d'énumération |
| `renderer::NkCanvasApp::Raison::INCONNUE` | `renderer::NkCanvasApp::Reason::NK_Reason_Unknown` | valeur d'énumération |
| `renderer::NkCanvasApp::Raison::PREMIER_PLAN_PERDU` | `renderer::NkCanvasApp::Reason::NK_Reason_Foreground_Lost` | valeur d'énumération |
| `renderer::NkMaterial::Uniform::Kind::Float` | `renderer::NkMaterial::Uniform::Kind::NK_Uniform_Float` | valeur d'énumération |
| `renderer::NkMaterial::Uniform::Kind::Mat4` | `renderer::NkMaterial::Uniform::Kind::NK_Uniform_Mat4` | valeur d'énumération |
| `renderer::NkMaterial::Uniform::Kind::Vec2` | `renderer::NkMaterial::Uniform::Kind::NK_Uniform_Vec2` | valeur d'énumération |
| `renderer::NkMaterial::Uniform::Kind::Vec3` | `renderer::NkMaterial::Uniform::Kind::NK_Uniform_Vec3` | valeur d'énumération |
| `renderer::NkMaterial::Uniform::Kind::Vec4` | `renderer::NkMaterial::Uniform::Kind::NK_Uniform_Vec4` | valeur d'énumération |
| `renderer::NkPrimitiveType::NK_LINE_STRIP` | `renderer::NkPrimitiveType::NK_PrimitiveType_Line_Strip` | valeur d'énumération |
| `renderer::NkPrimitiveType::NK_LINES` | `renderer::NkPrimitiveType::NK_PrimitiveType_Lines` | valeur d'énumération |
| `renderer::NkPrimitiveType::NK_POINTS` | `renderer::NkPrimitiveType::NK_PrimitiveType_Points` | valeur d'énumération |
| `renderer::NkPrimitiveType::NK_TRIANGLE_FAN` | `renderer::NkPrimitiveType::NK_PrimitiveType_Triangle_Fan` | valeur d'énumération |
| `renderer::NkPrimitiveType::NK_TRIANGLE_STRIP` | `renderer::NkPrimitiveType::NK_PrimitiveType_Triangle_Strip` | valeur d'énumération |
| `renderer::NkPrimitiveType::NK_TRIANGLES` | `renderer::NkPrimitiveType::NK_PrimitiveType_Triangles` | valeur d'énumération |
| `renderer::NkResizePolicy::NK_FIT_CROP` | `renderer::NkResizePolicy::NK_ResizePolicy_Fit_Crop` | valeur d'énumération |
| `renderer::NkResizePolicy::NK_FIT_LETTERBOX` | `renderer::NkResizePolicy::NK_ResizePolicy_Fit_Letterbox` | valeur d'énumération |
| `renderer::NkResizePolicy::NK_FOLLOW_WINDOW` | `renderer::NkResizePolicy::NK_ResizePolicy_Follow_Window` | valeur d'énumération |
| `renderer::NkResizePolicy::NK_INTEGER_SCALE` | `renderer::NkResizePolicy::NK_ResizePolicy_Integer_Scale` | valeur d'énumération |
| `renderer::NkResizePolicy::NK_MANUAL` | `renderer::NkResizePolicy::NK_ResizePolicy_Manual` | valeur d'énumération |
| `renderer::NkResizePolicy::NK_STRETCH` | `renderer::NkResizePolicy::NK_ResizePolicy_Stretch` | valeur d'énumération |
| `renderer::NkShaderStage::NK_FRAGMENT` | `renderer::NkShaderStage::NK_ShaderStage_Fragment` | valeur d'énumération |
| `renderer::NkShaderStage::NK_VERTEX` | `renderer::NkShaderStage::NK_ShaderStage_Vertex` | valeur d'énumération |
| `renderer::NkTextStyle::NK_BOLD` | `renderer::NkTextStyle::NK_TextStyle_Bold` | valeur d'énumération |
| `renderer::NkTextStyle::NK_ITALIC` | `renderer::NkTextStyle::NK_TextStyle_Italic` | valeur d'énumération |
| `renderer::NkTextStyle::NK_REGULAR` | `renderer::NkTextStyle::NK_TextStyle_Regular` | valeur d'énumération |
| `renderer::NkTextStyle::NK_STRIKE_THROUGH` | `renderer::NkTextStyle::NK_TextStyle_Strike_Through` | valeur d'énumération |
| `renderer::NkTextStyle::NK_UNDERLINED` | `renderer::NkTextStyle::NK_TextStyle_Underlined` | valeur d'énumération |
| `renderer::NkTextureFilter::NK_LINEAR` | `renderer::NkTextureFilter::NK_TextureFilter_Linear` | valeur d'énumération |
| `renderer::NkTextureFilter::NK_NEAREST` | `renderer::NkTextureFilter::NK_TextureFilter_Nearest` | valeur d'énumération |
| `renderer::NkTextureWrap::NK_CLAMP` | `renderer::NkTextureWrap::NK_TextureWrap_Clamp` | valeur d'énumération |
| `renderer::NkTextureWrap::NK_MIRROR_REPEAT` | `renderer::NkTextureWrap::NK_TextureWrap_Mirror_Repeat` | valeur d'énumération |
| `renderer::NkTextureWrap::NK_REPEAT` | `renderer::NkTextureWrap::NK_TextureWrap_Repeat` | valeur d'énumération |
| `renderer::NkEchelleAppliquerListe` | `renderer::NkScaleApplyList` | fonction |
| `renderer::NkEchelleArrondi` | `renderer::NkScaleRounded` | fonction |
| `renderer::NkEchelleBits` | `renderer::NkScaleBits` | fonction |
| `renderer::NkEchelleCalerGlyphe` | `renderer::NkScaleAlignGlyph` | fonction |
| `renderer::NkEchelleConvertirFace` | `renderer::NkScaleConvertFace` | fonction |
| `renderer::NkEchelleConvertirPolice` | `renderer::NkScaleConvertFont` | fonction |
| `renderer::NkEchelleTable` | `renderer::NkFindScaleTable` | fonction |
| `renderer::NkMipmapsImageDemandee` | `renderer::NkMipmapsRequestedImage` | fonction |
| `renderer::NkMipmapsMutationBanc` | `renderer::NkMipmapsBenchMutation` | fonction |
| `renderer::NkMipmapsPoserImage` | `renderer::NkMipmapsSetImage` | fonction |
| `renderer::NkRihenLogoHauteur` | `renderer::NkRihenLogoHeight` | fonction |
| `renderer::NkRihenLogoLargeur` | `renderer::NkRihenLogoWidth` | fonction |
| `renderer::NkRihenMarqueSVG` | `renderer::NkRihenBrandSVG` | fonction |
| `renderer::NkRihenMarqueTaille` | `renderer::NkRihenBrandSize` | fonction |
| `renderer::NkRihenMarqueTexId` | `renderer::NkRihenBrandTexId` | fonction |
| `renderer::NkSWBalayerTriangle` | `renderer::NkSWScanTriangle` | fonction |
| `renderer::NkSWCanalUni` | `renderer::NkSWUniformChannel` | fonction |
| `renderer::NkSWLignesCouvertes` | `renderer::NkSWCoveredLines` | fonction |
| `renderer::NkSWPixelsCouverts` | `renderer::NkSWCoveredPixels` | fonction |
| `renderer::NkSWSurArete` | `renderer::NkSWOnEdge` | fonction |
| `renderer::NkTexte` | `renderer::NkDrawText` | fonction |
| `renderer::NkTexteADroite` | `renderer::NkTextRightAligned` | fonction |
| `renderer::NkTexteCentre` | `renderer::NkTextCentered` | fonction |
| `renderer::NkTexteCentreTaille` | `renderer::NkTextCenteredSize` | fonction |
| `renderer::NkTexteDansBoite` | `renderer::NkTextInBox` | fonction |
| `renderer::NkTexteHauteurLigne` | `renderer::NkTextLineHeight` | fonction |
| `renderer::NkTexteLargeur` | `renderer::NkTextWidth` | fonction |
| `NkDX11Context::ChangerEchantillons` | `NkDX11Context::ChangeSamples` | méthode |
| `NkDX12Context::CopierPourCapture` | `NkDX12Context::CopyForCapture` | méthode |
| `NkDX12Context::LireDerniereImage` | `NkDX12Context::ReadLastImage` | méthode |
| `NkIGraphicsContext::ChangerEchantillons` | `NkIGraphicsContext::ChangeSamples` | méthode |
| `NkOpenGLContext::ChangerEchantillons` | `NkOpenGLContext::ChangeSamples` | méthode |
| `NkOpenGLContext::EchantillonsObtenus` | `NkOpenGLContext::ObtainedSamples` | méthode |
| `NkOpenGLContext::GarderImageAvantPresentation` | `NkOpenGLContext::KeepImageBeforePresent` | méthode |
| `NkVulkanContext::CopierPourCapture` | `NkVulkanContext::CopyForCapture` | méthode |
| `NkVulkanContext::LibererRelecture` | `NkVulkanContext::ReleaseReadback` | méthode |
| `NkVulkanContext::LireDerniereImage` | `NkVulkanContext::ReadLastImage` | méthode |
| `renderer::NkBatchRenderer2D::CentreDeReference` | `renderer::NkBatchRenderer2D::ReferenceCenter` | méthode |
| `renderer::NkCanvasApp::CadencerTrame` | `renderer::NkCanvasApp::PaceFrame` | méthode |
| `renderer::NkCanvasApp::ChangerLissage` | `renderer::NkCanvasApp::ChangeSmoothing` | méthode |
| `renderer::NkCanvasApp::ChangerTexteCoupe` | `renderer::NkCanvasApp::ChangeTextSmoothingOff` | méthode |
| `renderer::NkCanvasApp::DorsalDemande` | `renderer::NkCanvasApp::RequestedBackend` | méthode |
| `renderer::NkCanvasApp::DorsalRetenu` | `renderer::NkCanvasApp::ChosenBackend` | méthode |
| `renderer::NkCanvasApp::EchantillonsObtenus` | `renderer::NkCanvasApp::ObtainedSamples` | méthode |
| `renderer::NkCanvasApp::EpinglerEcran` | `renderer::NkCanvasApp::PinScreen` | méthode |
| `renderer::NkCanvasApp::GarderEcranAllume` | `renderer::NkCanvasApp::KeepScreenOn` | méthode |
| `renderer::NkCanvasApp::Lissage` | `renderer::NkCanvasApp::Smoothing` | méthode |
| `renderer::NkCanvasApp::LissageParDefaut` | `renderer::NkCanvasApp::DefaultSmoothing` | méthode |
| `renderer::NkCanvasApp::MesurerRaisonDeLaPause` | `renderer::NkCanvasApp::MeasurePauseReason` | méthode |
| `renderer::NkCanvasApp::OnPeripheriqueIrrecuperable` | `renderer::NkCanvasApp::OnDeviceUnrecoverable` | méthode |
| `renderer::NkCanvasApp::OnPeripheriquePerdu` | `renderer::NkCanvasApp::OnDeviceLost` | méthode |
| `renderer::NkCanvasApp::OnPeripheriqueRecree` | `renderer::NkCanvasApp::OnDeviceRecreated` | méthode |
| `renderer::NkCanvasApp::OnTexteCoupeChange` | `renderer::NkCanvasApp::OnTextSmoothingOffChange` | méthode |
| `renderer::NkCanvasApp::PertesDuPeripherique` | `renderer::NkCanvasApp::DeviceLosses` | méthode |
| `renderer::NkCanvasApp::PoserLissage` | `renderer::NkCanvasApp::SetSmoothing` | méthode |
| `renderer::NkCanvasApp::RaisonDeLaPause` | `renderer::NkCanvasApp::PauseReason` | méthode |
| `renderer::NkCanvasApp::ReprendreApresPerte` | `renderer::NkCanvasApp::ResumeAfterLoss` | méthode |
| `renderer::NkCanvasApp::ResoudreBackend` | `renderer::NkCanvasApp::ResolveBackend` | méthode |
| `renderer::NkCanvasApp::TexteCoupe` | `renderer::NkCanvasApp::TextSmoothingOff` | méthode |
| `renderer::NkCanvasApp::TexteCoupePourLeDorsal` | `renderer::NkCanvasApp::TextSmoothingOffForBackend` | méthode |
| `renderer::NkCanvasApp::UneImageHorsBoucle` | `renderer::NkCanvasApp::OneFrameOutsideLoop` | méthode |
| `renderer::NkCanvasGuiApp::AppliquerEchelle` | `renderer::NkCanvasGuiApp::ApplyScale` | méthode |
| `renderer::NkCanvasGuiApp::ChargerLogoCompletRihen` | `renderer::NkCanvasGuiApp::LoadFullRihenLogo` | méthode |
| `renderer::NkCanvasGuiApp::ChargerLogoRihen` | `renderer::NkCanvasGuiApp::LoadRihenLogo` | méthode |
| `renderer::NkCanvasGuiApp::ConvertirEtTeleverserPolice` | `renderer::NkCanvasGuiApp::ConvertAndUploadFont` | méthode |
| `renderer::NkCanvasGuiApp::EchelleRendu` | `renderer::NkCanvasGuiApp::RenderScale` | méthode |
| `renderer::NkCanvasGuiApp::EchelleVoulue` | `renderer::NkCanvasGuiApp::DesiredScale` | méthode |
| `renderer::NkCanvasGuiApp::HauteurLogique` | `renderer::NkCanvasGuiApp::LogicalHeight` | méthode |
| `renderer::NkCanvasGuiApp::LargeurLogique` | `renderer::NkCanvasGuiApp::LogicalWidth` | méthode |
| `renderer::NkCanvasGuiApp::LogoCompletRihenTexId` | `renderer::NkCanvasGuiApp::FullRihenLogoTexId` | méthode |
| `renderer::NkCanvasGuiApp::MutationPolice` | `renderer::NkCanvasGuiApp::FontMutation` | méthode |
| `renderer::NkCanvasGuiApp::OnGuiPeripheriquePerdu` | `renderer::NkCanvasGuiApp::OnGuiDeviceLost` | méthode |
| `renderer::NkCanvasGuiApp::OnGuiPeripheriqueRecree` | `renderer::NkCanvasGuiApp::OnGuiDeviceRecreated` | méthode |
| `renderer::NkCanvasGuiApp::OnPeripheriquePerdu` | `renderer::NkCanvasGuiApp::OnDeviceLost` | méthode |
| `renderer::NkCanvasGuiApp::OnPeripheriqueRecree` | `renderer::NkCanvasGuiApp::OnDeviceRecreated` | méthode |
| `renderer::NkCanvasGuiApp::OnTexteCoupeChange` | `renderer::NkCanvasGuiApp::OnTextSmoothingOffChange` | méthode |
| `renderer::NkCanvasGuiApp::PoserTexteCoupeAuDorsal` | `renderer::NkCanvasGuiApp::PushTextSmoothingOffToBackend` | méthode |
| `renderer::NkCanvasGuiApp::RelaisTeleversement` | `renderer::NkCanvasGuiApp::UploadRelay` | méthode |
| `renderer::NkCanvasGuiApp::TableEchelle` | `renderer::NkCanvasGuiApp::ScaleTable` | méthode |
| `renderer::NkCanvasGuiApp::TaillePoliceCorps` | `renderer::NkCanvasGuiApp::BodyFontSize` | méthode |
| `renderer::NkCanvasGuiApp::TeleverserImage` | `renderer::NkCanvasGuiApp::UploadImage` | méthode |
| `renderer::NkCanvasGuiApp::TeleverserPolice` | `renderer::NkCanvasGuiApp::UploadFont` | méthode |
| `renderer::NkCanvasGuiApp::TexturesDeLInterface` | `renderer::NkCanvasGuiApp::InterfaceTextures` | méthode |
| `renderer::NkCanvasSplash::Avancer` | `renderer::NkCanvasSplash::Advance` | méthode |
| `renderer::NkCanvasSplash::Dessiner` | `renderer::NkCanvasSplash::Draw` | méthode |
| `renderer::NkCanvasSplash::DessinerMoteur` | `renderer::NkCanvasSplash::DrawEngine` | méthode |
| `renderer::NkCanvasSplash::DessinerRihen` | `renderer::NkCanvasSplash::DrawRihen` | méthode |
| `renderer::NkCanvasSplash::Echelle` | `renderer::NkCanvasSplash::Scale` | méthode |
| `renderer::NkCanvasSplash::Opacite` | `renderer::NkCanvasSplash::Opacity` | méthode |
| `renderer::NkCanvasSplash::Petrole` | `renderer::NkCanvasSplash::Teal` | méthode |
| `renderer::NkCanvasSplash::PetroleFonce` | `renderer::NkCanvasSplash::DarkTeal` | méthode |
| `renderer::NkCanvasSplash::PoserJeu` | `renderer::NkCanvasSplash::SetGame` | méthode |
| `renderer::NkCanvasSplash::Reprendre` | `renderer::NkCanvasSplash::Resume` | méthode |
| `renderer::NkCanvasSplash::Sauter` | `renderer::NkCanvasSplash::Skip` | méthode |
| `renderer::NkCanvasSplash::Termine` | `renderer::NkCanvasSplash::Finished` | méthode |
| `renderer::NkGuiCanvasBackend::ConvertirPolice` | `renderer::NkGuiCanvasBackend::ConvertFont` | méthode |
| `renderer::NkGuiCanvasBackend::Echelle` | `renderer::NkGuiCanvasBackend::Scale` | méthode |
| `renderer::NkGuiCanvasBackend::EnvoiAvant` | `renderer::NkGuiCanvasBackend::SubmitBefore` | méthode |
| `renderer::NkGuiCanvasBackend::LibererAtlas` | `renderer::NkGuiCanvasBackend::ReleaseAtlas` | méthode |
| `renderer::NkGuiCanvasBackend::OublierGPU` | `renderer::NkGuiCanvasBackend::ForgetGPU` | méthode |
| `renderer::NkGuiCanvasBackend::PoserAtlas` | `renderer::NkGuiCanvasBackend::SetAtlas` | méthode |
| `renderer::NkGuiCanvasBackend::PoserEchelle` | `renderer::NkGuiCanvasBackend::SetScale` | méthode |
| `renderer::NkGuiCanvasBackend::PoserTexteCoupe` | `renderer::NkGuiCanvasBackend::SetTextSmoothingOff` | méthode |
| `renderer::NkGuiCanvasBackend::PreparerAtlas` | `renderer::NkGuiCanvasBackend::PrepareAtlas` | méthode |
| `renderer::NkGuiCanvasBackend::RecalerGlyphes` | `renderer::NkGuiCanvasBackend::RealignGlyphs` | méthode |
| `renderer::NkGuiCanvasBackend::RecreerGPU` | `renderer::NkGuiCanvasBackend::RecreateGPU` | méthode |
| `renderer::NkGuiCanvasBackend::RecreerUne` | `renderer::NkGuiCanvasBackend::RecreateOne` | méthode |
| `renderer::NkGuiCanvasBackend::Releve` | `renderer::NkGuiCanvasBackend::Record` | méthode |
| `renderer::NkGuiCanvasBackend::TableEchelle` | `renderer::NkGuiCanvasBackend::ScaleTable` | méthode |
| `renderer::NkGuiCanvasBackend::TexteCoupe` | `renderer::NkGuiCanvasBackend::TextSmoothingOff` | méthode |
| `renderer::NkGuiCanvasBackend::TexturesTenues` | `renderer::NkGuiCanvasBackend::HeldTextures` | méthode |
| `renderer::NkRenderTexture::RestaurerCamera` | `renderer::NkRenderTexture::RestoreCamera` | méthode |
| `renderer::NkRenderTexture::SetVueSansMarquer` | `renderer::NkRenderTexture::SetViewWithoutMarking` | méthode |
| `renderer::NkSoftwareRenderer2D::EnEspaceEcran` | `renderer::NkSoftwareRenderer2D::InScreenSpace` | méthode |
| `renderer::NkSpriteSheet::NommerParDefaut` | `renderer::NkSpriteSheet::NameByDefault` | méthode |
| `renderer::NkTableEchelle::Trouver` | `renderer::NkScaleTable::Find` | méthode |
| `renderer::NkTexture::CreerSurDorsal` | `renderer::NkTexture::CreateOnBackend` | méthode |
| `renderer::NkTexture::Reserver` | `renderer::NkTexture::Reserve` | méthode |
| `renderer::NkTexture::VivantesGPU` | `renderer::NkTexture::LiveOnGPU` | méthode |
| `NkDX12Context::mEmpreinte` | `NkDX12Context::mFootprint` | champ |
| `NkDX12Context::mGarderImage` | `NkDX12Context::mKeepImage` | champ |
| `NkDX12Context::mImageGardee` | `NkDX12Context::mKeptImage` | champ |
| `NkDX12Context::mRelecture` | `NkDX12Context::mReadback` | champ |
| `NkDX12Context::mRelectureFormat` | `NkDX12Context::mReadbackFormat` | champ |
| `NkDX12Context::mRelectureTaille` | `NkDX12Context::mReadbackSize` | champ |
| `NkOpenGLContext::mDerniereHauteur` | `NkOpenGLContext::mLastHeight` | champ |
| `NkOpenGLContext::mDerniereImage` | `NkOpenGLContext::mLastImage` | champ |
| `NkOpenGLContext::mDerniereLargeur` | `NkOpenGLContext::mLastWidth` | champ |
| `NkOpenGLContext::mEchantillonsObtenus` | `NkOpenGLContext::mObtainedSamples` | champ |
| `NkOpenGLContext::mGarderImage` | `NkOpenGLContext::mKeepImage` | champ |
| `NkVulkanContext::mChaineEtendue` | `NkVulkanContext::mChainExtent` | champ |
| `NkVulkanContext::mChaineLisible` | `NkVulkanContext::mReadableChain` | champ |
| `NkVulkanContext::mGarderImage` | `NkVulkanContext::mKeepImage` | champ |
| `NkVulkanContext::mImageGardee` | `NkVulkanContext::mKeptImage` | champ |
| `NkVulkanContext::mRelecture` | `NkVulkanContext::mReadback` | champ |
| `NkVulkanContext::mRelectureEtendue` | `NkVulkanContext::mReadbackExtent` | champ |
| `NkVulkanContext::mRelectureMemoire` | `NkVulkanContext::mReadbackMemory` | champ |
| `NkVulkanContext::mRelectureTaille` | `NkVulkanContext::mReadbackSize` | champ |
| `renderer::NkCanvasApp::mBackendDuDefaut` | `renderer::NkCanvasApp::mDefaultBackend` | champ |
| `renderer::NkCanvasApp::mBackendResolu` | `renderer::NkCanvasApp::mResolvedBackend` | champ |
| `renderer::NkCanvasApp::mDensiteImposee` | `renderer::NkCanvasApp::mForcedDensity` | champ |
| `renderer::NkCanvasApp::mDorsalDemande` | `renderer::NkCanvasApp::mRequestedBackend` | champ |
| `renderer::NkCanvasApp::mEchantillons` | `renderer::NkCanvasApp::mSamples` | champ |
| `renderer::NkCanvasApp::mLissage` | `renderer::NkCanvasApp::mSmoothing` | champ |
| `renderer::NkCanvasApp::mLissageLigne` | `renderer::NkCanvasApp::mSmoothingLine` | champ |
| `renderer::NkCanvasApp::mPertesDuPeripherique` | `renderer::NkCanvasApp::mDeviceLosses` | champ |
| `renderer::NkCanvasApp::mRaisonPause` | `renderer::NkCanvasApp::mPauseReason` | champ |
| `renderer::NkCanvasApp::mTexteCoupe` | `renderer::NkCanvasApp::mTextSmoothingOff` | champ |
| `renderer::NkCanvasApp::mTexteCoupeLigne` | `renderer::NkCanvasApp::mTextSmoothingOffLine` | champ |
| `renderer::NkCanvasApp::mZoneSureImposee` | `renderer::NkCanvasApp::mForcedSafeZone` | champ |
| `renderer::NkCanvasAppConfig::fenetre` | `renderer::NkCanvasAppConfig::window` | champ |
| `renderer::NkCanvasAppConfig::imagesParSeconde` | `renderer::NkCanvasAppConfig::framesPerSecond` | champ |
| `renderer::NkCanvasAppConfig::lissage` | `renderer::NkCanvasAppConfig::smoothing` | champ |
| `renderer::NkCanvasAppConfig::repliDeDorsal` | `renderer::NkCanvasAppConfig::backendFallback` | champ |
| `renderer::NkCanvasAppConfig::texteCoupe` | `renderer::NkCanvasAppConfig::textSmoothingOff` | champ |
| `renderer::NkCanvasGuiApp::mCalagePolices` | `renderer::NkCanvasGuiApp::mFontHinting` | champ |
| `renderer::NkCanvasGuiApp::mContrastePolices` | `renderer::NkCanvasGuiApp::mFontContrast` | champ |
| `renderer::NkCanvasGuiApp::mEchelleRendu` | `renderer::NkCanvasGuiApp::mRenderScale` | champ |
| `renderer::NkCanvasGuiApp::mGammaPolices` | `renderer::NkCanvasGuiApp::mFontGamma` | champ |
| `renderer::NkCanvasGuiApp::mLogoCompletPret` | `renderer::NkCanvasGuiApp::mFullLogoReady` | champ |
| `renderer::NkCanvasGuiApp::mLogoPret` | `renderer::NkCanvasGuiApp::mLogoReady` | champ |
| `renderer::NkCanvasGuiApp::mPolicesNettes` | `renderer::NkCanvasGuiApp::mSharpFonts` | champ |
| `renderer::NkCanvasSplash::mNom` | `renderer::NkCanvasSplash::mName` | champ |
| `renderer::NkCanvasSplash::mTemps` | `renderer::NkCanvasSplash::mTime` | champ |
| `renderer::NkCanvasSplash::mTermine` | `renderer::NkCanvasSplash::mFinished` | champ |
| `renderer::NkCanvasSplash::mVolet` | `renderer::NkCanvasSplash::mPane` | champ |
| `renderer::NkGlypheEchelle::cleU` | `renderer::NkGlyphScale::keyU` | champ |
| `renderer::NkGlypheEchelle::cleV` | `renderer::NkGlyphScale::keyV` | champ |
| `renderer::NkGuiCanvasBackend::AtlasPrepare::coupe` | `renderer::NkGuiCanvasBackend::AtlasPrepare::cut` | champ |
| `renderer::NkGuiCanvasBackend::AtlasPrepare::ligne` | `renderer::NkGuiCanvasBackend::AtlasPrepare::line` | champ |
| `renderer::NkGuiCanvasBackend::mEchelle` | `renderer::NkGuiCanvasBackend::mScale` | champ |
| `renderer::NkGuiCanvasBackend::mTexteCoupe` | `renderer::NkGuiCanvasBackend::mTextSmoothingOff` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::actif` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::active` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::appels` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::calls` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::balayage` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::scan` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::boucle` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::loop` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::cmdsSansTexture` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::cmdsWithoutTexture` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::commandes` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::commands` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::derniereRealloc` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::lastRealloc` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::drawCallsDepart` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::drawCallsStart` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::fin` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::end` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::indicesTraites` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::handledIndices` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::neufsDepart` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::newAtStart` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::pilote` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::driver` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::prevValide` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::prevValid` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::rebasage` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::rebasing` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::recopie` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::copy` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::ressources` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::resources` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::transTNul` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::transTZero` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::transTNulRognageIdentique` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::transTZeroCropIdentical` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::vidagesDepart` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::flushesAtStart` | champ |
| `renderer::NkGuiCanvasBackend::NkReleveSubmit::zerosPerdus` | `renderer::NkGuiCanvasBackend::NkSubmitRecord::lostZeros` | champ |
| `renderer::NkOpenGLRenderer2D::mUniProj` | `renderer::NkOpenGLRenderer2D::mUniformProj` | champ |
| `renderer::NkOpenGLRenderer2D::mUniTex` | `renderer::NkOpenGLRenderer2D::mUniformTex` | champ |
| `renderer::NkRenderStats2D::tamponsNeufs` | `renderer::NkRenderStats2D::newBuffers` | champ |
| `renderer::NkRenderStats2D::vidages` | `renderer::NkRenderStats2D::flushes` | champ |
| `renderer::NkRenderTexture::mCameraSauvee` | `renderer::NkRenderTexture::mSavedCamera` | champ |
| `renderer::NkRenderTexture::mViewportPrecedent` | `renderer::NkRenderTexture::mPreviousViewport` | champ |
| `renderer::NkRenderTexture::mVuePrecedente` | `renderer::NkRenderTexture::mPreviousView` | champ |
| `renderer::NkRenderTexture::mVuePrecedenteCustom` | `renderer::NkRenderTexture::mPreviousViewCustom` | champ |
| `renderer::NkSheetCell::nom` | `renderer::NkSheetCell::name` | champ |
| `renderer::NkSheetGrid::colonnes` | `renderer::NkSheetGrid::columns` | champ |
| `renderer::NkSheetGrid::ecartX` | `renderer::NkSheetGrid::gapX` | champ |
| `renderer::NkSheetGrid::ecartY` | `renderer::NkSheetGrid::gapY` | champ |
| `renderer::NkSheetGrid::lignes` | `renderer::NkSheetGrid::lines` | champ |
| `renderer::NkSheetGrid::margeBas` | `renderer::NkSheetGrid::marginBottom` | champ |
| `renderer::NkSheetGrid::margeDroite` | `renderer::NkSheetGrid::marginRight` | champ |
| `renderer::NkSheetGrid::margeGauche` | `renderer::NkSheetGrid::marginLeft` | champ |
| `renderer::NkSheetGrid::margeHaut` | `renderer::NkSheetGrid::marginTop` | champ |
| `renderer::NkSheetGrid::utileH` | `renderer::NkSheetGrid::usefulH` | champ |
| `renderer::NkSheetGrid::utileL` | `renderer::NkSheetGrid::usefulL` | champ |
| `renderer::NkSheetGrid::utileX` | `renderer::NkSheetGrid::usefulX` | champ |
| `renderer::NkSheetGrid::utileY` | `renderer::NkSheetGrid::usefulY` | champ |
| `renderer::NkSoftwareRenderer2D::mProjetes` | `renderer::NkSoftwareRenderer2D::mProjected` | champ |
| `renderer::NkTableEchelle::masque` | `renderer::NkScaleTable::mask` | champ |
| `renderer::NkTableEchelle::tailleLogique` | `renderer::NkScaleTable::logicalSize` | champ |
| `renderer::NkCanvasSplash::kDureeVolet` | `renderer::NkCanvasSplash::kPaneDuration` | variable |
| `renderer::NkCanvasSplash::kEntree` | `renderer::NkCanvasSplash::kInput` | variable |
| `renderer::NkCanvasSplash::kMaintien` | `renderer::NkCanvasSplash::kHold` | variable |
| `renderer::NkCanvasSplash::kNbVolets` | `renderer::NkCanvasSplash::kPaneCount` | variable |
| `renderer::NkCanvasSplash::kSortie` | `renderer::NkCanvasSplash::kOutput` | variable |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKCanvas/src/NKCanvas/App/NkCanvasTexte.h` | `Kernel/Runtime/NKCanvas/src/NKCanvas/App/NkCanvasText.h` |
| `Kernel/Runtime/NKCanvas/src/NKCanvas/App/NkRihenMarque.h` | `Kernel/Runtime/NKCanvas/src/NKCanvas/App/NkRihenBrand.h` |
| `Kernel/Runtime/NKCanvas/src/NKCanvas/Backend/Software/NkSWBalayage.h` | `Kernel/Runtime/NKCanvas/src/NKCanvas/Backend/Software/NkSWScan.h` |
