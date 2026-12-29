---
titre: Migrating NKWindow: former and new names
resume: The former names of NKWindow and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkwindow
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `NkPlantage` | `NkCrash` | class |
| `nk_imm_dyn::NkImmFonctions` | `nk_imm_dyn::NkImmFunctions` | struct |
| `nk_winrt_dyn::NkWinRTFonctions` | `nk_winrt_dyn::NkWinRTFunctions` | struct |
| `NkPlaceEcran` | `NkPlaceScreen` | struct |
| `NkPlaceFenetre` | `NkPlaceWindow` | struct |
| `NkPlantagePartage` | `NkCrashShared` | struct |
| `NkSurfaceReduite` | `NkReducedSurface` | struct |
| `NkWin32AvantPleinEcran` | `NkWin32BeforeFullscreen` | struct |
| `NkWin32ListeEcrans` | `NkWin32ScreenList` | struct |
| `xlibpp::NkPpAtomes` | `xlibpp::NkPpAtoms` | struct |
| `NkSessionRouvrir` | `NkSessionReopen` | enum |
| `NkWebView::Etat` | `NkWebView::State` | enum |
| `NkWindow::NkSourisBanc` | `NkWindow::NkBenchMouse` | enum |
| `NkRappelImageChargement` | `NkLoadingFrameCallback` | type alias |
| `NkRegleSurface` | `NkSurfaceRule` | type alias |
| `NkSession::Rappel` | `NkSession::Callback` | type alias |
| `NkContextHint::NK_CONTEXT_HINT_ALPHA_BITS` | `NkContextHint::NK_ContextHint_Alpha_Bits` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_API` | `NkContextHint::NK_ContextHint_API` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_BLUE_BITS` | `NkContextHint::NK_ContextHint_Blue_Bits` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_DEBUG` | `NkContextHint::NK_ContextHint_Debug` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_DEPTH_BITS` | `NkContextHint::NK_ContextHint_Depth_Bits` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_DOUBLEBUFFER` | `NkContextHint::NK_ContextHint_Doublebuffer` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_GREEN_BITS` | `NkContextHint::NK_ContextHint_Green_Bits` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_MSAA_SAMPLES` | `NkContextHint::NK_ContextHint_MSAA_Samples` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_PROFILE` | `NkContextHint::NK_ContextHint_Profile` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_RED_BITS` | `NkContextHint::NK_ContextHint_Red_Bits` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_STENCIL_BITS` | `NkContextHint::NK_ContextHint_Stencil_Bits` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_STEREO` | `NkContextHint::NK_ContextHint_Stereo` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_VERSION_MAJOR` | `NkContextHint::NK_ContextHint_Version_Major` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_VERSION_MINOR` | `NkContextHint::NK_ContextHint_Version_Minor` | enum value |
| `NkContextHint::NK_CONTEXT_HINT_VSYNC` | `NkContextHint::NK_ContextHint_VSync` | enum value |
| `NkContextMode::NK_CONTEXT_MODE_GRAPHICS_CONTEXT` | `NkContextMode::NK_ContextMode_Graphics_Context` | enum value |
| `NkContextMode::NK_CONTEXT_MODE_SURFACE_ONLY` | `NkContextMode::NK_ContextMode_Surface_Only` | enum value |
| `NkContextProfile::NK_CONTEXT_PROFILE_ANY` | `NkContextProfile::NK_ContextProfile_Any` | enum value |
| `NkContextProfile::NK_CONTEXT_PROFILE_COMPATIBILITY` | `NkContextProfile::NK_ContextProfile_Compatibility` | enum value |
| `NkContextProfile::NK_CONTEXT_PROFILE_CORE` | `NkContextProfile::NK_ContextProfile_Core` | enum value |
| `NkContextProfile::NK_CONTEXT_PROFILE_ES` | `NkContextProfile::NK_ContextProfile_ES` | enum value |
| `NkPixelFormat::NK_PIXEL_B8G8R8A8_SRGB` | `NkPixelFormat::NK_PixelFormat_B8G8R8A8_SRGB` | enum value |
| `NkPixelFormat::NK_PIXEL_B8G8R8A8_UNORM` | `NkPixelFormat::NK_PixelFormat_B8G8R8A8_Unorm` | enum value |
| `NkPixelFormat::NK_PIXEL_BGRA8` | `NkPixelFormat::NK_PixelFormat_BGRA8` | enum value |
| `NkPixelFormat::NK_PIXEL_D24_UNORM_S8_UINT` | `NkPixelFormat::NK_PixelFormat_D24_Unorm_S8_Uint` | enum value |
| `NkPixelFormat::NK_PIXEL_D32_FLOAT` | `NkPixelFormat::NK_PixelFormat_D32_Float` | enum value |
| `NkPixelFormat::NK_PIXEL_FORMAT_MAX` | `NkPixelFormat::NK_PixelFormat_Max` | enum value |
| `NkPixelFormat::NK_PIXEL_MJPEG` | `NkPixelFormat::NK_PixelFormat_MJPEG` | enum value |
| `NkPixelFormat::NK_PIXEL_NV12` | `NkPixelFormat::NK_PixelFormat_NV12` | enum value |
| `NkPixelFormat::NK_PIXEL_R16G16B16A16_FLOAT` | `NkPixelFormat::NK_PixelFormat_R16G16B16A16_Float` | enum value |
| `NkPixelFormat::NK_PIXEL_R8G8B8A8_SRGB` | `NkPixelFormat::NK_PixelFormat_R8G8B8A8_SRGB` | enum value |
| `NkPixelFormat::NK_PIXEL_R8G8B8A8_UNORM` | `NkPixelFormat::NK_PixelFormat_R8G8B8A8_Unorm` | enum value |
| `NkPixelFormat::NK_PIXEL_RGB8` | `NkPixelFormat::NK_PixelFormat_RGB8` | enum value |
| `NkPixelFormat::NK_PIXEL_RGBA8` | `NkPixelFormat::NK_PixelFormat_RGBA8` | enum value |
| `NkPixelFormat::NK_PIXEL_UNKNOWN` | `NkPixelFormat::NK_PixelFormat_Unknown` | enum value |
| `NkPixelFormat::NK_PIXEL_YUV420` | `NkPixelFormat::NK_PixelFormat_YUV420` | enum value |
| `NkPixelFormat::NK_PIXEL_YUYV` | `NkPixelFormat::NK_PixelFormat_Yuyv` | enum value |
| `NkPlaceVerdict::NK_PLACE_AUCUNE` | `NkPlaceVerdict::NK_PlaceVerdict_None` | enum value |
| `NkPlaceVerdict::NK_PLACE_ECRAN_DISPARU` | `NkPlaceVerdict::NK_PlaceVerdict_Screen_Gone` | enum value |
| `NkPlaceVerdict::NK_PLACE_INTACTE` | `NkPlaceVerdict::NK_PlaceVerdict_Intact` | enum value |
| `NkPlaceVerdict::NK_PLACE_RAMENEE` | `NkPlaceVerdict::NK_PlaceVerdict_Restored` | enum value |
| `NkSessionRouvrir::Aucun` | `NkSessionReopen::NK_SessionReopen_None` | enum value |
| `NkSessionRouvrir::AuDoubleClic` | `NkSessionReopen::NK_SessionReopen_Double_Click` | enum value |
| `NkSessionRouvrir::AuRedemarrage` | `NkSessionReopen::NK_SessionReopen_Restart` | enum value |
| `NkSurfaceHintKey::NK_EGL_CONFIG` | `NkSurfaceHintKey::NK_SurfaceHintKey_EGL_Config` | enum value |
| `NkSurfaceHintKey::NK_EGL_DISPLAY` | `NkSurfaceHintKey::NK_SurfaceHintKey_EGL_Display` | enum value |
| `NkSurfaceHintKey::NK_GLX_FB_CONFIG_PTR` | `NkSurfaceHintKey::NK_SurfaceHintKey_GLX_Fb_Config_Ptr` | enum value |
| `NkSurfaceHintKey::NK_GLX_VISUAL_ID` | `NkSurfaceHintKey::NK_SurfaceHintKey_GLX_Visual_ID` | enum value |
| `NkSurfaceHintKey::NK_MAX_HINTS` | `NkSurfaceHintKey::NK_SurfaceHintKey_Max_Hints` | enum value |
| `NkSurfaceHintKey::NK_NONE` | `NkSurfaceHintKey::NK_SurfaceHintKey_None` | enum value |
| `NkSurfaceHintKey::NK_WGL_SHARE_PIXEL_FORMAT_HWND` | `NkSurfaceHintKey::NK_SurfaceHintKey_WGL_Share_Pixel_Format_Hwnd` | enum value |
| `NkWebView::Etat::Creation` | `NkWebView::State::NK_State_Creating` | enum value |
| `NkWebView::Etat::Echec` | `NkWebView::State::NK_State_Failed` | enum value |
| `NkWebView::Etat::Pret` | `NkWebView::State::NK_State_Ready` | enum value |
| `NkWindow::NkCursorType::Arrow` | `NkWindow::NkCursorType::NK_CursorType_Arrow` | enum value |
| `NkWindow::NkCursorType::Hand` | `NkWindow::NkCursorType::NK_CursorType_Hand` | enum value |
| `NkWindow::NkCursorType::ResizeNESW` | `NkWindow::NkCursorType::NK_CursorType_Resize_Nesw` | enum value |
| `NkWindow::NkCursorType::ResizeNS` | `NkWindow::NkCursorType::NK_CursorType_Resize_Ns` | enum value |
| `NkWindow::NkCursorType::ResizeNWSE` | `NkWindow::NkCursorType::NK_CursorType_Resize_Nwse` | enum value |
| `NkWindow::NkCursorType::ResizeWE` | `NkWindow::NkCursorType::NK_CursorType_Resize_We` | enum value |
| `NkWindow::NkCursorType::TextInput` | `NkWindow::NkCursorType::NK_CursorType_Text_Input` | enum value |
| `NkWindow::NkResizeEdge::Bottom` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom` | enum value |
| `NkWindow::NkResizeEdge::BottomLeft` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom_Left` | enum value |
| `NkWindow::NkResizeEdge::BottomRight` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom_Right` | enum value |
| `NkWindow::NkResizeEdge::Left` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Left` | enum value |
| `NkWindow::NkResizeEdge::Right` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Right` | enum value |
| `NkWindow::NkResizeEdge::Top` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Top` | enum value |
| `NkWindow::NkResizeEdge::TopLeft` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Top_Left` | enum value |
| `NkWindow::NkResizeEdge::TopRight` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Top_Right` | enum value |
| `NkWindow::NkSoftKeyboardReturnKey::Default` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Default` | enum value |
| `NkWindow::NkSoftKeyboardReturnKey::Done` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Done` | enum value |
| `NkWindow::NkSoftKeyboardReturnKey::Go` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Go` | enum value |
| `NkWindow::NkSoftKeyboardReturnKey::Next` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Next` | enum value |
| `NkWindow::NkSoftKeyboardReturnKey::Search` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Search` | enum value |
| `NkWindow::NkSoftKeyboardReturnKey::Send` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Send` | enum value |
| `NkWindow::NkSoftKeyboardType::Ascii` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_ASCII` | enum value |
| `NkWindow::NkSoftKeyboardType::Decimal` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Decimal` | enum value |
| `NkWindow::NkSoftKeyboardType::Default` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Default` | enum value |
| `NkWindow::NkSoftKeyboardType::Email` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Email` | enum value |
| `NkWindow::NkSoftKeyboardType::Number` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Number` | enum value |
| `NkWindow::NkSoftKeyboardType::Phone` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Phone` | enum value |
| `NkWindow::NkSoftKeyboardType::Url` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_URL` | enum value |
| `NkWindow::NkSourisBanc::Appui` | `NkWindow::NkBenchMouse::NK_BenchMouse_Press` | enum value |
| `NkWindow::NkSourisBanc::AppuiAgrandir` | `NkWindow::NkBenchMouse::NK_BenchMouse_Maximize_Press` | enum value |
| `NkWindow::NkSourisBanc::Mouvement` | `NkWindow::NkBenchMouse::NK_BenchMouse_Move` | enum value |
| `NkWindow::NkSourisBanc::Relache` | `NkWindow::NkBenchMouse::NK_BenchMouse_Release` | enum value |
| `NkWindow::NkSourisBanc::RelacheAgrandir` | `NkWindow::NkBenchMouse::NK_BenchMouse_Maximize_Release` | enum value |
| `NkWindow::NkSourisBanc::SortieAgrandir` | `NkWindow::NkBenchMouse::NK_BenchMouse_Maximize_Leave` | enum value |
| `NkWindow::NkSourisBanc::SurvolAgrandir` | `NkWindow::NkBenchMouse::NK_BenchMouse_Maximize_Hover` | enum value |
| `NkWindowProp::AlwaysOnTop` | `NkWindowProp::NK_WindowProp_Always_On_Top` | enum value |
| `NkWindowProp::BgColor` | `NkWindowProp::NK_WindowProp_Bg_Color` | enum value |
| `NkWindowProp::CanFullscreen` | `NkWindowProp::NK_WindowProp_Can_Fullscreen` | enum value |
| `NkWindowProp::Centered` | `NkWindowProp::NK_WindowProp_Centered` | enum value |
| `NkWindowProp::ClickThrough` | `NkWindowProp::NK_WindowProp_Click_Through` | enum value |
| `NkWindowProp::Closable` | `NkWindowProp::NK_WindowProp_Closable` | enum value |
| `NkWindowProp::Count` | `NkWindowProp::NK_WindowProp_Count` | enum value |
| `NkWindowProp::DropEnabled` | `NkWindowProp::NK_WindowProp_Drop_Enabled` | enum value |
| `NkWindowProp::Frame` | `NkWindowProp::NK_WindowProp_Frame` | enum value |
| `NkWindowProp::Fullscreen` | `NkWindowProp::NK_WindowProp_Fullscreen` | enum value |
| `NkWindowProp::HasShadow` | `NkWindowProp::NK_WindowProp_Has_Shadow` | enum value |
| `NkWindowProp::HideSystemUI` | `NkWindowProp::NK_WindowProp_Hide_System_UI` | enum value |
| `NkWindowProp::LockOrientation` | `NkWindowProp::NK_WindowProp_Lock_Orientation` | enum value |
| `NkWindowProp::Maximizable` | `NkWindowProp::NK_WindowProp_Maximizable` | enum value |
| `NkWindowProp::MaxSize` | `NkWindowProp::NK_WindowProp_Max_Size` | enum value |
| `NkWindowProp::Minimizable` | `NkWindowProp::NK_WindowProp_Minimizable` | enum value |
| `NkWindowProp::MinSize` | `NkWindowProp::NK_WindowProp_Min_Size` | enum value |
| `NkWindowProp::Modal` | `NkWindowProp::NK_WindowProp_Modal` | enum value |
| `NkWindowProp::Movable` | `NkWindowProp::NK_WindowProp_Movable` | enum value |
| `NkWindowProp::NoActivate` | `NkWindowProp::NK_WindowProp_No_Activate` | enum value |
| `NkWindowProp::Opacity` | `NkWindowProp::NK_WindowProp_Opacity` | enum value |
| `NkWindowProp::Resizable` | `NkWindowProp::NK_WindowProp_Resizable` | enum value |
| `NkWindowProp::RespectSafeArea` | `NkWindowProp::NK_WindowProp_Respect_Safe_Area` | enum value |
| `NkWindowProp::ScreenOrientation` | `NkWindowProp::NK_WindowProp_Screen_Orientation` | enum value |
| `NkWindowProp::Transparent` | `NkWindowProp::NK_WindowProp_Transparent` | enum value |
| `NkWindowProp::Visible` | `NkWindowProp::NK_WindowProp_Visible` | enum value |
| `emscripten_canvas::AccorderTampon` | `emscripten_canvas::MatchBuffer` | function |
| `nk_imm_dyn::Disponible` | `nk_imm_dyn::Available` | function |
| `nk_imm_dyn::Fonctions` | `nk_imm_dyn::Functions` | function |
| `nk_winrt_dyn::Fonctions` | `nk_winrt_dyn::Functions` | function |
| `NkAndroidEcranAllume` | `NkAndroidScreenOn` | function |
| `NkAndroidEpinglerEcran` | `NkAndroidPinScreen` | function |
| `NkAndroidGarderEcranAllume` | `NkAndroidKeepScreenOn` | function |
| `NkAndroidMutationImeMuet` | `NkAndroidMutationImeMuted` | function |
| `NkAndroidNoterClavierReel` | `NkAndroidRecordRealKeyboard` | function |
| `NkAndroidPoserTampons` | `NkAndroidSetBuffers` | function |
| `NkAndroidSondeSaisie` | `NkAndroidProbeInput` | function |
| `NkAndroidTailleFenetre` | `NkAndroidWindowSize` | function |
| `NkAndroidTailleReelle` | `NkAndroidRealSize` | function |
| `NkCocoaAppuisDuSysteme` | `NkCocoaSystemPresses` | function |
| `NkCocoaAppuisVusParLaPompe` | `NkCocoaPressesSeenByPump` | function |
| `NkCocoaBarreTitreDoubleClic` | `NkCocoaTitleBarDoubleClick` | function |
| `NkCocoaBarreTitreIntegrer` | `NkCocoaTitleBarIntegrate` | function |
| `NkCocoaBarreTitreLire` | `NkCocoaTitleBarRead` | function |
| `NkCocoaBarreTitreMenuAgrandir` | `NkCocoaTitleBarMaximizeMenu` | function |
| `NkCocoaBarreTitrePlacer` | `NkCocoaTitleBarPlace` | function |
| `NkCocoaCommandeEnfoncee` | `NkCocoaCommandPressed` | function |
| `NkCocoaDansLaPompe` | `NkCocoaInPump` | function |
| `NkCocoaPompeEntrer` | `NkCocoaPumpEnter` | function |
| `NkCocoaPompeSortir` | `NkCocoaPumpExit` | function |
| `NkCocoaRedimDirectNoter` | `NkCocoaResizeDirectRecord` | function |
| `NkEchelleSurface` | `NkSurfaceScale` | function |
| `NkPlaceAutorisee` | `NkPlaceAllowed` | function |
| `NkPlaceCharger` | `NkPlaceLoad` | function |
| `NkPlaceChemin` | `NkPlacePath` | function |
| `NkPlaceDernierVerdict` | `NkPlaceLastVerdict` | function |
| `NkPlaceEcrire` | `NkPlaceWrite` | function |
| `NkPlaceEnregistrer` | `NkPlaceSave` | function |
| `NkPlaceFenetrePrincipale` | `NkPlaceMainWindow` | function |
| `NkPlaceLire` | `NkPlaceRead` | function |
| `NkPlaceNomVerdict` | `NkPlaceVerdictName` | function |
| `NkPlaceNoterVerdict` | `NkPlaceRecordVerdict` | function |
| `NkPlaceRamener` | `NkPlaceRestore` | function |
| `NkPlaceRendreGenerique` | `NkPlaceReturnGeneric` | function |
| `NkPlaceRetenirGenerique` | `NkPlaceRetainGeneric` | function |
| `NkPlantageVigie` | `NkCrashSentinel` | function |
| `NkPomperSysteme` | `NkPumpSystemEvents` | function |
| `NkPoserRappelImageChargement` | `NkSetLoadingFrameCallback` | function |
| `NkPoserRegleSurface` | `NkSetSurfaceRule` | function |
| `NkSurfaceReduiteEtat` | `NkReducedSurfaceState` | function |
| `NkUIKitPoserArrierePlan` | `NkUIKitSetBackground` | function |
| `NkUIKitPoserFocus` | `NkUIKitSetFocus` | function |
| `NkUIKitPoserScene` | `NkUIKitSetScene` | function |
| `NkUIKitSceneCourante` | `NkUIKitSceneCurrent` | function |
| `NkWin32_BoutonGaucheTenu` | `NkWin32_LeftButtonHeld` | function |
| `NkWin32AppliquerMenuSysteme` | `NkWin32ApplySystemMenu` | function |
| `NkWin32BordsMasques` | `NkWin32HiddenBorders` | function |
| `NkWin32ComposerStyle` | `NkWin32ComposeStyle` | function |
| `NkWin32CouleurDeFond` | `NkWin32BackgroundColor` | function |
| `NkWin32DirePlace` | `NkWin32ReportPlace` | function |
| `NkWin32ImeAppliquerZone` | `NkWin32ImeApplyZone` | function |
| `NkWin32ImeConvertir` | `NkWin32ImeConvert` | function |
| `NkWin32ImeEstInline` | `NkWin32ImeIsInline` | function |
| `NkWin32ImeLireComposition` | `NkWin32ImeReadComposition` | function |
| `NkWin32ImeOublier` | `NkWin32ImeForget` | function |
| `NkWin32LibererFondFenetre` | `NkWin32ReleaseWindowBackground` | function |
| `NkWin32ListerEcrans` | `NkWin32ListScreens` | function |
| `NkWin32OublierAvantPleinEcran` | `NkWin32ForgetBeforeFullscreen` | function |
| `NkWin32PlaceEcranProc` | `NkWin32PlaceScreenProc` | function |
| `NkWin32RectAgrandi` | `NkWin32MaximizedRect` | function |
| `NkWin32RemplirEcran` | `NkWin32FillScreen` | function |
| `NkWin32RendrePlace` | `NkWin32ReturnPlace` | function |
| `NkWin32RetenirPlace` | `NkWin32RetainPlace` | function |
| `NkWin32TailleFenetreDepuisClient` | `NkWin32WindowSizeFromClient` | function |
| `NkWindowAppliquerIdentite` | `NkWindowApplyIdentity` | function |
| `NkWindowAuditerConfig` | `NkWindowAuditConfig` | function |
| `NkWindowAuditerDorsalCourant` | `NkWindowAuditCurrentBackend` | function |
| `NkWindowAuditReinitialiser` | `NkWindowAuditReset` | function |
| `NkWindowDeclarerIdentite` | `NkWindowDeclareIdentity` | function |
| `NkWindowIdentiteCalculee` | `NkWindowComputedIdentity` | function |
| `NkWindowIdentitePosee` | `NkWindowSetIdentity` | function |
| `NkWindowIdentitePourExecutable` | `NkWindowIdentityForExecutable` | function |
| `NkWindowNomExecutable` | `NkWindowExecutableName` | function |
| `NkWindowPropNom` | `NkWindowPropName` | function |
| `NkWindowRefuserMethode` | `NkWindowRefuseMethod` | function |
| `NkWindowRefuserUneFois` | `NkWindowRefuseOnce` | function |
| `NkWindowSegmentIdentite` | `NkWindowIdentitySegment` | function |
| `NkWinRTRemplir` | `NkWinRTFill` | function |
| `NkX11EmballerIcones` | `NkX11WrapIcons` | function |
| `NkX11RefuserIcone` | `NkX11RefuseIcon` | function |
| `NkXLibAtomesPp` | `NkXLibPpAtoms` | function |
| `NkXLibTextePossede` | `NkXLibTextOwned` | function |
| `xlibpp::NkPpAttendre` | `xlibpp::NkPpWait` | function |
| `xlibpp::NkPpLire` | `xlibpp::NkPpRead` | function |
| `xlibpp::NkPpPrendre` | `xlibpp::NkPpTake` | function |
| `xlibpp::NkPpRepondre` | `xlibpp::NkPpReply` | function |
| `xlibsaisie::NkXsContexte` | `xlibsaisie::NkXsContext` | function |
| `xlibsaisie::NkXsEmettreUtf8` | `xlibsaisie::NkXsEmitUtf8` | function |
| `xlibsaisie::NkXsOuvrir` | `xlibsaisie::NkXsOpen` | function |
| `xlibsaisie::NkXsTexte` | `xlibsaisie::NkXsText` | function |
| `NkPlantage::Activer` | `NkCrash::Enable` | method |
| `NkPlantage::EstCompagnon` | `NkCrash::IsCompanion` | method |
| `NkPlantage::FermetureEnCours` | `NkCrash::ClosingInProgress` | method |
| `NkPlantage::FinDeSession` | `NkCrash::SessionEnd` | method |
| `NkPlantage::Noter` | `NkCrash::Record` | method |
| `NkPlantage::PoserRelance` | `NkCrash::SetRelaunch` | method |
| `NkSession::Activer` | `NkSession::Enable` | method |
| `NkSession::ArgumentRelance` | `NkSession::ArgumentRelaunch` | method |
| `NkSession::FinDeSessionAnnoncee` | `NkSession::SessionEndAnnounced` | method |
| `NkSession::LanceParLeSysteme` | `NkSession::LaunchedBySystem` | method |
| `NkSession::NotifierDemande` | `NkSession::NotifyRequest` | method |
| `NkSession::NotifierFin` | `NkSession::NotifyEnd` | method |
| `NkSession::SurFinDeSession` | `NkSession::OnSessionEnd` | method |
| `NkSession::SystemeRelanceActive` | `NkSession::SystemRelaunchActive` | method |
| `NkWebView::Adresse` | `NkWebView::Address` | method |
| `NkWebView::CaptureFaite` | `NkWebView::CaptureDone` | method |
| `NkWebView::CapturerPng` | `NkWebView::CapturePng` | method |
| `NkWebView::Chargee` | `NkWebView::Loaded` | method |
| `NkWebView::Creer` | `NkWebView::Create` | method |
| `NkWebView::DemanderTitre` | `NkWebView::RequestTitle` | method |
| `NkWebView::Disponible` | `NkWebView::Available` | method |
| `NkWebView::EnErreur` | `NkWebView::OnError` | method |
| `NkWebView::EstVisible` | `NkWebView::IsVisible` | method |
| `NkWebView::Fermer` | `NkWebView::Close` | method |
| `NkWebView::GetEtat` | `NkWebView::GetState` | method |
| `NkWebView::Impl::Appliquer` | `NkWebView::Impl::Apply` | method |
| `NkWebView::Impl::Majuscule` | `NkWebView::Impl::Uppercase` | method |
| `NkWebView::Montrer` | `NkWebView::Show` | method |
| `NkWebView::Motif` | `NkWebView::Reason` | method |
| `NkWebView::Navigations` | `NkWebView::NavigationCount` | method |
| `NkWebView::Naviguer` | `NkWebView::Navigate` | method |
| `NkWebView::PeutAvancer` | `NkWebView::CanGoForward` | method |
| `NkWebView::PeutReculer` | `NkWebView::CanGoBack` | method |
| `NkWebView::Positionner` | `NkWebView::Position` | method |
| `NkWebView::Precedent` | `NkWebView::Previous` | method |
| `NkWebView::Recharger` | `NkWebView::Reload` | method |
| `NkWebView::Suivant` | `NkWebView::Next` | method |
| `NkWebView::Titre` | `NkWebView::Title` | method |
| `NkWin32DropTarget::EffetFichiers` | `NkWin32DropTarget::FileEffect` | method |
| `NkWindow::NativeCadreHauteur` | `NkWindow::NativeFrameHeight` | method |
| `NkWindow::NativeSouris` | `NkWindow::NativeMouse` | method |
| `NkWinRTGamepad::Disponible` | `NkWinRTGamepad::Available` | method |
| `NkWinRTGamepad::Emplacement` | `NkWinRTGamepad::Slot` | method |
| `NkWinRTGamepad::Identite` | `NkWinRTGamepad::Identity` | method |
| `NkWinRTGamepad::Liberer` | `NkWinRTGamepad::Release` | method |
| `NkPlaceEcran::hauteur` | `NkPlaceScreen::height` | field |
| `NkPlaceEcran::largeur` | `NkPlaceScreen::width` | field |
| `NkPlaceEcran::nom` | `NkPlaceScreen::name` | field |
| `NkPlaceEcran::principal` | `NkPlaceScreen::main` | field |
| `NkPlaceFenetre::agrandie` | `NkPlaceWindow::maximized` | field |
| `NkPlaceFenetre::ecran` | `NkPlaceWindow::screen` | field |
| `NkPlaceFenetre::hauteur` | `NkPlaceWindow::height` | field |
| `NkPlaceFenetre::largeur` | `NkPlaceWindow::width` | field |
| `NkPlaceFenetre::valide` | `NkPlaceWindow::valid` | field |
| `NkPlantagePartage::commande` | `NkCrashShared::command` | field |
| `NkPlantagePartage::contexte` | `NkCrashShared::context` | field |
| `NkPlantagePartage::demande` | `NkCrashShared::request` | field |
| `NkPlantagePartage::dureeActiverUs` | `NkCrashShared::durationActivateUs` | field |
| `NkPlantagePartage::essai` | `NkCrashShared::trial` | field |
| `NkPlantagePartage::fermeture` | `NkCrashShared::closing` | field |
| `NkPlantagePartage::fil` | `NkCrashShared::thread` | field |
| `NkPlantagePartage::finSession` | `NkCrashShared::sessionEnd` | field |
| `NkPlantagePartage::magie` | `NkCrashShared::magic` | field |
| `NkPlantagePartage::nom` | `NkCrashShared::name` | field |
| `NkPlantagePartage::relance` | `NkCrashShared::relaunch` | field |
| `NkSurfaceReduite::echelle` | `NkReducedSurface::scale` | field |
| `NkSurfaceReduite::regle` | `NkReducedSurface::rule` | field |
| `NkWebView::Impl::adresse` | `NkWebView::Impl::address` | field |
| `NkWebView::Impl::avancer` | `NkWebView::Impl::forward` | field |
| `NkWebView::Impl::bornes` | `NkWebView::Impl::bounds` | field |
| `NkWebView::Impl::captureChemin` | `NkWebView::Impl::capturePath` | field |
| `NkWebView::Impl::captureFaite` | `NkWebView::Impl::captureDone` | field |
| `NkWebView::Impl::controleur` | `NkWebView::Impl::controller` | field |
| `NkWebView::Impl::erreur` | `NkWebView::Impl::error` | field |
| `NkWebView::Impl::etat` | `NkWebView::Impl::state` | field |
| `NkWebView::Impl::flux` | `NkWebView::Impl::stream` | field |
| `NkWebView::Impl::jetonNav` | `NkWebView::Impl::tokenNav` | field |
| `NkWebView::Impl::jetonSource` | `NkWebView::Impl::tokenSource` | field |
| `NkWebView::Impl::jetonTitre` | `NkWebView::Impl::tokenTitle` | field |
| `NkWebView::Impl::motif` | `NkWebView::Impl::reason` | field |
| `NkWebView::Impl::reculer` | `NkWebView::Impl::back` | field |
| `NkWebView::Impl::titre` | `NkWebView::Impl::title` | field |
| `NkWebView::Impl::urlEnAttente` | `NkWebView::Impl::pendingUrl` | field |
| `NkWebView::Impl::vivant` | `NkWebView::Impl::alive` | field |
| `NkWebView::Impl::vue` | `NkWebView::Impl::view` | field |
| `NkWin32DropTarget::mDonnees` | `NkWin32DropTarget::mData` | field |
| `NkWin32ListeEcrans::ecrans` | `NkWin32ScreenList::screens` | field |
| `NkWindowData::mMaxBtnSurvol` | `NkWindowData::mMaxBtnHover` | field |
| `NkWinRTGamepad::mFinVibration` | `NkWinRTGamepad::mEndVibration` | field |
| `NkWinRTGamepad::mIdentites` | `NkWinRTGamepad::mIdentities` | field |
| `xlibpp::NkPpAtomes::chaine` | `xlibpp::NkPpAtoms::string` | field |
| `xlibpp::NkPpAtomes::propriete` | `xlibpp::NkPpAtoms::property` | field |
| `kNkProprieteAvantPleinEcran` | `kNkPropertyBeforeFullscreen` | variable |
| `kNkProprietePlaceAgrandie` | `kNkPropertyPlaceMaximized` | variable |
| `kNkWin32MargeBarreMasquee` | `kNkWin32HiddenBarMargin` | variable |
| `kNkWin32PropFond` | `kNkWin32PropBackground` | variable |
| `xlibpp::NkPpAucun` | `xlibpp::NkPpNone` | variable |
| `NK_IDENTITE_WIN32` | `NK_IDENTITY_WIN32` | macro |
| `NK_OBJC_NON_RETENU` | `NK_OBJC_NOT_RETAINED` | macro |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKWindow/src/NKWindow/Core/NkPlantage.h` | `Kernel/Runtime/NKWindow/src/NKWindow/Core/NkCrash.h` |
| `Kernel/Runtime/NKWindow/src/NKWindow/Core/NkPompeSysteme.h` | `Kernel/Runtime/NKWindow/src/NKWindow/Core/NkSystemPump.h` |
| `Kernel/Runtime/NKWindow/src/NKWindow/Core/NkSurfaceReduite.h` | `Kernel/Runtime/NKWindow/src/NKWindow/Core/NkReducedSurface.h` |
| `Kernel/Runtime/NKWindow/src/NKWindow/Core/NkWindowIdentite.h` | `Kernel/Runtime/NKWindow/src/NKWindow/Core/NkWindowIdentity.h` |
| `Kernel/Runtime/NKWindow/src/NKWindow/Platform/Cocoa/NkCocoaBarreTitre.h` | `Kernel/Runtime/NKWindow/src/NKWindow/Platform/Cocoa/NkCocoaTitleBar.h` |
| `Kernel/Runtime/NKWindow/src/NKWindow/Platform/Cocoa/NkCocoaClavier.h` | `Kernel/Runtime/NKWindow/src/NKWindow/Platform/Cocoa/NkCocoaKeyboard.h` |
| `Kernel/Runtime/NKWindow/src/NKWindow/Platform/Win32/NkWin32Agrandi.h` | `Kernel/Runtime/NKWindow/src/NKWindow/Platform/Win32/NkWin32Maximized.h` |
| `Kernel/Runtime/NKWindow/src/NKWindow/Platform/XLib/NkXLibPressePapiers.h` | `Kernel/Runtime/NKWindow/src/NKWindow/Platform/XLib/NkXLibClipboard.h` |
| `Kernel/Runtime/NKWindow/src/NKWindow/Platform/XLib/NkXLibSaisie.h` | `Kernel/Runtime/NKWindow/src/NKWindow/Platform/XLib/NkXLibInput.h` |
