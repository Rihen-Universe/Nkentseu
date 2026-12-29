---
titre: Migration de NKWindow : anciens et nouveaux noms
resume: Les anciens noms de NKWindow et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkwindow
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `NkPlantage` | `NkCrash` | classe |
| `nk_imm_dyn::NkImmFonctions` | `nk_imm_dyn::NkImmFunctions` | structure |
| `nk_winrt_dyn::NkWinRTFonctions` | `nk_winrt_dyn::NkWinRTFunctions` | structure |
| `NkPlaceEcran` | `NkPlaceScreen` | structure |
| `NkPlaceFenetre` | `NkPlaceWindow` | structure |
| `NkPlantagePartage` | `NkCrashShared` | structure |
| `NkSurfaceReduite` | `NkReducedSurface` | structure |
| `NkWin32AvantPleinEcran` | `NkWin32BeforeFullscreen` | structure |
| `NkWin32ListeEcrans` | `NkWin32ScreenList` | structure |
| `xlibpp::NkPpAtomes` | `xlibpp::NkPpAtoms` | structure |
| `NkSessionRouvrir` | `NkSessionReopen` | énumération |
| `NkWebView::Etat` | `NkWebView::State` | énumération |
| `NkWindow::NkSourisBanc` | `NkWindow::NkBenchMouse` | énumération |
| `NkRappelImageChargement` | `NkLoadingFrameCallback` | alias de type |
| `NkRegleSurface` | `NkSurfaceRule` | alias de type |
| `NkSession::Rappel` | `NkSession::Callback` | alias de type |
| `NkContextHint::NK_CONTEXT_HINT_ALPHA_BITS` | `NkContextHint::NK_ContextHint_Alpha_Bits` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_API` | `NkContextHint::NK_ContextHint_API` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_BLUE_BITS` | `NkContextHint::NK_ContextHint_Blue_Bits` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_DEBUG` | `NkContextHint::NK_ContextHint_Debug` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_DEPTH_BITS` | `NkContextHint::NK_ContextHint_Depth_Bits` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_DOUBLEBUFFER` | `NkContextHint::NK_ContextHint_Doublebuffer` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_GREEN_BITS` | `NkContextHint::NK_ContextHint_Green_Bits` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_MSAA_SAMPLES` | `NkContextHint::NK_ContextHint_MSAA_Samples` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_PROFILE` | `NkContextHint::NK_ContextHint_Profile` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_RED_BITS` | `NkContextHint::NK_ContextHint_Red_Bits` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_STENCIL_BITS` | `NkContextHint::NK_ContextHint_Stencil_Bits` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_STEREO` | `NkContextHint::NK_ContextHint_Stereo` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_VERSION_MAJOR` | `NkContextHint::NK_ContextHint_Version_Major` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_VERSION_MINOR` | `NkContextHint::NK_ContextHint_Version_Minor` | valeur d'énumération |
| `NkContextHint::NK_CONTEXT_HINT_VSYNC` | `NkContextHint::NK_ContextHint_VSync` | valeur d'énumération |
| `NkContextMode::NK_CONTEXT_MODE_GRAPHICS_CONTEXT` | `NkContextMode::NK_ContextMode_Graphics_Context` | valeur d'énumération |
| `NkContextMode::NK_CONTEXT_MODE_SURFACE_ONLY` | `NkContextMode::NK_ContextMode_Surface_Only` | valeur d'énumération |
| `NkContextProfile::NK_CONTEXT_PROFILE_ANY` | `NkContextProfile::NK_ContextProfile_Any` | valeur d'énumération |
| `NkContextProfile::NK_CONTEXT_PROFILE_COMPATIBILITY` | `NkContextProfile::NK_ContextProfile_Compatibility` | valeur d'énumération |
| `NkContextProfile::NK_CONTEXT_PROFILE_CORE` | `NkContextProfile::NK_ContextProfile_Core` | valeur d'énumération |
| `NkContextProfile::NK_CONTEXT_PROFILE_ES` | `NkContextProfile::NK_ContextProfile_ES` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_B8G8R8A8_SRGB` | `NkPixelFormat::NK_PixelFormat_B8G8R8A8_SRGB` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_B8G8R8A8_UNORM` | `NkPixelFormat::NK_PixelFormat_B8G8R8A8_Unorm` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_BGRA8` | `NkPixelFormat::NK_PixelFormat_BGRA8` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_D24_UNORM_S8_UINT` | `NkPixelFormat::NK_PixelFormat_D24_Unorm_S8_Uint` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_D32_FLOAT` | `NkPixelFormat::NK_PixelFormat_D32_Float` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_FORMAT_MAX` | `NkPixelFormat::NK_PixelFormat_Max` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_MJPEG` | `NkPixelFormat::NK_PixelFormat_MJPEG` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_NV12` | `NkPixelFormat::NK_PixelFormat_NV12` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_R16G16B16A16_FLOAT` | `NkPixelFormat::NK_PixelFormat_R16G16B16A16_Float` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_R8G8B8A8_SRGB` | `NkPixelFormat::NK_PixelFormat_R8G8B8A8_SRGB` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_R8G8B8A8_UNORM` | `NkPixelFormat::NK_PixelFormat_R8G8B8A8_Unorm` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_RGB8` | `NkPixelFormat::NK_PixelFormat_RGB8` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_RGBA8` | `NkPixelFormat::NK_PixelFormat_RGBA8` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_UNKNOWN` | `NkPixelFormat::NK_PixelFormat_Unknown` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_YUV420` | `NkPixelFormat::NK_PixelFormat_YUV420` | valeur d'énumération |
| `NkPixelFormat::NK_PIXEL_YUYV` | `NkPixelFormat::NK_PixelFormat_Yuyv` | valeur d'énumération |
| `NkPlaceVerdict::NK_PLACE_AUCUNE` | `NkPlaceVerdict::NK_PlaceVerdict_None` | valeur d'énumération |
| `NkPlaceVerdict::NK_PLACE_ECRAN_DISPARU` | `NkPlaceVerdict::NK_PlaceVerdict_Screen_Gone` | valeur d'énumération |
| `NkPlaceVerdict::NK_PLACE_INTACTE` | `NkPlaceVerdict::NK_PlaceVerdict_Intact` | valeur d'énumération |
| `NkPlaceVerdict::NK_PLACE_RAMENEE` | `NkPlaceVerdict::NK_PlaceVerdict_Restored` | valeur d'énumération |
| `NkSessionRouvrir::Aucun` | `NkSessionReopen::NK_SessionReopen_None` | valeur d'énumération |
| `NkSessionRouvrir::AuDoubleClic` | `NkSessionReopen::NK_SessionReopen_Double_Click` | valeur d'énumération |
| `NkSessionRouvrir::AuRedemarrage` | `NkSessionReopen::NK_SessionReopen_Restart` | valeur d'énumération |
| `NkSurfaceHintKey::NK_EGL_CONFIG` | `NkSurfaceHintKey::NK_SurfaceHintKey_EGL_Config` | valeur d'énumération |
| `NkSurfaceHintKey::NK_EGL_DISPLAY` | `NkSurfaceHintKey::NK_SurfaceHintKey_EGL_Display` | valeur d'énumération |
| `NkSurfaceHintKey::NK_GLX_FB_CONFIG_PTR` | `NkSurfaceHintKey::NK_SurfaceHintKey_GLX_Fb_Config_Ptr` | valeur d'énumération |
| `NkSurfaceHintKey::NK_GLX_VISUAL_ID` | `NkSurfaceHintKey::NK_SurfaceHintKey_GLX_Visual_ID` | valeur d'énumération |
| `NkSurfaceHintKey::NK_MAX_HINTS` | `NkSurfaceHintKey::NK_SurfaceHintKey_Max_Hints` | valeur d'énumération |
| `NkSurfaceHintKey::NK_NONE` | `NkSurfaceHintKey::NK_SurfaceHintKey_None` | valeur d'énumération |
| `NkSurfaceHintKey::NK_WGL_SHARE_PIXEL_FORMAT_HWND` | `NkSurfaceHintKey::NK_SurfaceHintKey_WGL_Share_Pixel_Format_Hwnd` | valeur d'énumération |
| `NkWebView::Etat::Creation` | `NkWebView::State::NK_State_Creating` | valeur d'énumération |
| `NkWebView::Etat::Echec` | `NkWebView::State::NK_State_Failed` | valeur d'énumération |
| `NkWebView::Etat::Pret` | `NkWebView::State::NK_State_Ready` | valeur d'énumération |
| `NkWindow::NkCursorType::Arrow` | `NkWindow::NkCursorType::NK_CursorType_Arrow` | valeur d'énumération |
| `NkWindow::NkCursorType::Hand` | `NkWindow::NkCursorType::NK_CursorType_Hand` | valeur d'énumération |
| `NkWindow::NkCursorType::ResizeNESW` | `NkWindow::NkCursorType::NK_CursorType_Resize_Nesw` | valeur d'énumération |
| `NkWindow::NkCursorType::ResizeNS` | `NkWindow::NkCursorType::NK_CursorType_Resize_Ns` | valeur d'énumération |
| `NkWindow::NkCursorType::ResizeNWSE` | `NkWindow::NkCursorType::NK_CursorType_Resize_Nwse` | valeur d'énumération |
| `NkWindow::NkCursorType::ResizeWE` | `NkWindow::NkCursorType::NK_CursorType_Resize_We` | valeur d'énumération |
| `NkWindow::NkCursorType::TextInput` | `NkWindow::NkCursorType::NK_CursorType_Text_Input` | valeur d'énumération |
| `NkWindow::NkResizeEdge::Bottom` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom` | valeur d'énumération |
| `NkWindow::NkResizeEdge::BottomLeft` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom_Left` | valeur d'énumération |
| `NkWindow::NkResizeEdge::BottomRight` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom_Right` | valeur d'énumération |
| `NkWindow::NkResizeEdge::Left` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Left` | valeur d'énumération |
| `NkWindow::NkResizeEdge::Right` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Right` | valeur d'énumération |
| `NkWindow::NkResizeEdge::Top` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Top` | valeur d'énumération |
| `NkWindow::NkResizeEdge::TopLeft` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Top_Left` | valeur d'énumération |
| `NkWindow::NkResizeEdge::TopRight` | `NkWindow::NkResizeEdge::NK_ResizeEdge_Top_Right` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardReturnKey::Default` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Default` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardReturnKey::Done` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Done` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardReturnKey::Go` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Go` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardReturnKey::Next` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Next` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardReturnKey::Search` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Search` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardReturnKey::Send` | `NkWindow::NkSoftKeyboardReturnKey::NK_SoftKeyboardReturnKey_Send` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardType::Ascii` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_ASCII` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardType::Decimal` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Decimal` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardType::Default` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Default` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardType::Email` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Email` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardType::Number` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Number` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardType::Phone` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_Phone` | valeur d'énumération |
| `NkWindow::NkSoftKeyboardType::Url` | `NkWindow::NkSoftKeyboardType::NK_SoftKeyboardType_URL` | valeur d'énumération |
| `NkWindow::NkSourisBanc::Appui` | `NkWindow::NkBenchMouse::NK_BenchMouse_Press` | valeur d'énumération |
| `NkWindow::NkSourisBanc::AppuiAgrandir` | `NkWindow::NkBenchMouse::NK_BenchMouse_Maximize_Press` | valeur d'énumération |
| `NkWindow::NkSourisBanc::Mouvement` | `NkWindow::NkBenchMouse::NK_BenchMouse_Move` | valeur d'énumération |
| `NkWindow::NkSourisBanc::Relache` | `NkWindow::NkBenchMouse::NK_BenchMouse_Release` | valeur d'énumération |
| `NkWindow::NkSourisBanc::RelacheAgrandir` | `NkWindow::NkBenchMouse::NK_BenchMouse_Maximize_Release` | valeur d'énumération |
| `NkWindow::NkSourisBanc::SortieAgrandir` | `NkWindow::NkBenchMouse::NK_BenchMouse_Maximize_Leave` | valeur d'énumération |
| `NkWindow::NkSourisBanc::SurvolAgrandir` | `NkWindow::NkBenchMouse::NK_BenchMouse_Maximize_Hover` | valeur d'énumération |
| `NkWindowProp::AlwaysOnTop` | `NkWindowProp::NK_WindowProp_Always_On_Top` | valeur d'énumération |
| `NkWindowProp::BgColor` | `NkWindowProp::NK_WindowProp_Bg_Color` | valeur d'énumération |
| `NkWindowProp::CanFullscreen` | `NkWindowProp::NK_WindowProp_Can_Fullscreen` | valeur d'énumération |
| `NkWindowProp::Centered` | `NkWindowProp::NK_WindowProp_Centered` | valeur d'énumération |
| `NkWindowProp::ClickThrough` | `NkWindowProp::NK_WindowProp_Click_Through` | valeur d'énumération |
| `NkWindowProp::Closable` | `NkWindowProp::NK_WindowProp_Closable` | valeur d'énumération |
| `NkWindowProp::Count` | `NkWindowProp::NK_WindowProp_Count` | valeur d'énumération |
| `NkWindowProp::DropEnabled` | `NkWindowProp::NK_WindowProp_Drop_Enabled` | valeur d'énumération |
| `NkWindowProp::Frame` | `NkWindowProp::NK_WindowProp_Frame` | valeur d'énumération |
| `NkWindowProp::Fullscreen` | `NkWindowProp::NK_WindowProp_Fullscreen` | valeur d'énumération |
| `NkWindowProp::HasShadow` | `NkWindowProp::NK_WindowProp_Has_Shadow` | valeur d'énumération |
| `NkWindowProp::HideSystemUI` | `NkWindowProp::NK_WindowProp_Hide_System_UI` | valeur d'énumération |
| `NkWindowProp::LockOrientation` | `NkWindowProp::NK_WindowProp_Lock_Orientation` | valeur d'énumération |
| `NkWindowProp::Maximizable` | `NkWindowProp::NK_WindowProp_Maximizable` | valeur d'énumération |
| `NkWindowProp::MaxSize` | `NkWindowProp::NK_WindowProp_Max_Size` | valeur d'énumération |
| `NkWindowProp::Minimizable` | `NkWindowProp::NK_WindowProp_Minimizable` | valeur d'énumération |
| `NkWindowProp::MinSize` | `NkWindowProp::NK_WindowProp_Min_Size` | valeur d'énumération |
| `NkWindowProp::Modal` | `NkWindowProp::NK_WindowProp_Modal` | valeur d'énumération |
| `NkWindowProp::Movable` | `NkWindowProp::NK_WindowProp_Movable` | valeur d'énumération |
| `NkWindowProp::NoActivate` | `NkWindowProp::NK_WindowProp_No_Activate` | valeur d'énumération |
| `NkWindowProp::Opacity` | `NkWindowProp::NK_WindowProp_Opacity` | valeur d'énumération |
| `NkWindowProp::Resizable` | `NkWindowProp::NK_WindowProp_Resizable` | valeur d'énumération |
| `NkWindowProp::RespectSafeArea` | `NkWindowProp::NK_WindowProp_Respect_Safe_Area` | valeur d'énumération |
| `NkWindowProp::ScreenOrientation` | `NkWindowProp::NK_WindowProp_Screen_Orientation` | valeur d'énumération |
| `NkWindowProp::Transparent` | `NkWindowProp::NK_WindowProp_Transparent` | valeur d'énumération |
| `NkWindowProp::Visible` | `NkWindowProp::NK_WindowProp_Visible` | valeur d'énumération |
| `emscripten_canvas::AccorderTampon` | `emscripten_canvas::MatchBuffer` | fonction |
| `nk_imm_dyn::Disponible` | `nk_imm_dyn::Available` | fonction |
| `nk_imm_dyn::Fonctions` | `nk_imm_dyn::Functions` | fonction |
| `nk_winrt_dyn::Fonctions` | `nk_winrt_dyn::Functions` | fonction |
| `NkAndroidEcranAllume` | `NkAndroidScreenOn` | fonction |
| `NkAndroidEpinglerEcran` | `NkAndroidPinScreen` | fonction |
| `NkAndroidGarderEcranAllume` | `NkAndroidKeepScreenOn` | fonction |
| `NkAndroidMutationImeMuet` | `NkAndroidMutationImeMuted` | fonction |
| `NkAndroidNoterClavierReel` | `NkAndroidRecordRealKeyboard` | fonction |
| `NkAndroidPoserTampons` | `NkAndroidSetBuffers` | fonction |
| `NkAndroidSondeSaisie` | `NkAndroidProbeInput` | fonction |
| `NkAndroidTailleFenetre` | `NkAndroidWindowSize` | fonction |
| `NkAndroidTailleReelle` | `NkAndroidRealSize` | fonction |
| `NkCocoaAppuisDuSysteme` | `NkCocoaSystemPresses` | fonction |
| `NkCocoaAppuisVusParLaPompe` | `NkCocoaPressesSeenByPump` | fonction |
| `NkCocoaBarreTitreDoubleClic` | `NkCocoaTitleBarDoubleClick` | fonction |
| `NkCocoaBarreTitreIntegrer` | `NkCocoaTitleBarIntegrate` | fonction |
| `NkCocoaBarreTitreLire` | `NkCocoaTitleBarRead` | fonction |
| `NkCocoaBarreTitreMenuAgrandir` | `NkCocoaTitleBarMaximizeMenu` | fonction |
| `NkCocoaBarreTitrePlacer` | `NkCocoaTitleBarPlace` | fonction |
| `NkCocoaCommandeEnfoncee` | `NkCocoaCommandPressed` | fonction |
| `NkCocoaDansLaPompe` | `NkCocoaInPump` | fonction |
| `NkCocoaPompeEntrer` | `NkCocoaPumpEnter` | fonction |
| `NkCocoaPompeSortir` | `NkCocoaPumpExit` | fonction |
| `NkCocoaRedimDirectNoter` | `NkCocoaResizeDirectRecord` | fonction |
| `NkEchelleSurface` | `NkSurfaceScale` | fonction |
| `NkPlaceAutorisee` | `NkPlaceAllowed` | fonction |
| `NkPlaceCharger` | `NkPlaceLoad` | fonction |
| `NkPlaceChemin` | `NkPlacePath` | fonction |
| `NkPlaceDernierVerdict` | `NkPlaceLastVerdict` | fonction |
| `NkPlaceEcrire` | `NkPlaceWrite` | fonction |
| `NkPlaceEnregistrer` | `NkPlaceSave` | fonction |
| `NkPlaceFenetrePrincipale` | `NkPlaceMainWindow` | fonction |
| `NkPlaceLire` | `NkPlaceRead` | fonction |
| `NkPlaceNomVerdict` | `NkPlaceVerdictName` | fonction |
| `NkPlaceNoterVerdict` | `NkPlaceRecordVerdict` | fonction |
| `NkPlaceRamener` | `NkPlaceRestore` | fonction |
| `NkPlaceRendreGenerique` | `NkPlaceReturnGeneric` | fonction |
| `NkPlaceRetenirGenerique` | `NkPlaceRetainGeneric` | fonction |
| `NkPlantageVigie` | `NkCrashSentinel` | fonction |
| `NkPomperSysteme` | `NkPumpSystemEvents` | fonction |
| `NkPoserRappelImageChargement` | `NkSetLoadingFrameCallback` | fonction |
| `NkPoserRegleSurface` | `NkSetSurfaceRule` | fonction |
| `NkSurfaceReduiteEtat` | `NkReducedSurfaceState` | fonction |
| `NkUIKitPoserArrierePlan` | `NkUIKitSetBackground` | fonction |
| `NkUIKitPoserFocus` | `NkUIKitSetFocus` | fonction |
| `NkUIKitPoserScene` | `NkUIKitSetScene` | fonction |
| `NkUIKitSceneCourante` | `NkUIKitSceneCurrent` | fonction |
| `NkWin32_BoutonGaucheTenu` | `NkWin32_LeftButtonHeld` | fonction |
| `NkWin32AppliquerMenuSysteme` | `NkWin32ApplySystemMenu` | fonction |
| `NkWin32BordsMasques` | `NkWin32HiddenBorders` | fonction |
| `NkWin32ComposerStyle` | `NkWin32ComposeStyle` | fonction |
| `NkWin32CouleurDeFond` | `NkWin32BackgroundColor` | fonction |
| `NkWin32DirePlace` | `NkWin32ReportPlace` | fonction |
| `NkWin32ImeAppliquerZone` | `NkWin32ImeApplyZone` | fonction |
| `NkWin32ImeConvertir` | `NkWin32ImeConvert` | fonction |
| `NkWin32ImeEstInline` | `NkWin32ImeIsInline` | fonction |
| `NkWin32ImeLireComposition` | `NkWin32ImeReadComposition` | fonction |
| `NkWin32ImeOublier` | `NkWin32ImeForget` | fonction |
| `NkWin32LibererFondFenetre` | `NkWin32ReleaseWindowBackground` | fonction |
| `NkWin32ListerEcrans` | `NkWin32ListScreens` | fonction |
| `NkWin32OublierAvantPleinEcran` | `NkWin32ForgetBeforeFullscreen` | fonction |
| `NkWin32PlaceEcranProc` | `NkWin32PlaceScreenProc` | fonction |
| `NkWin32RectAgrandi` | `NkWin32MaximizedRect` | fonction |
| `NkWin32RemplirEcran` | `NkWin32FillScreen` | fonction |
| `NkWin32RendrePlace` | `NkWin32ReturnPlace` | fonction |
| `NkWin32RetenirPlace` | `NkWin32RetainPlace` | fonction |
| `NkWin32TailleFenetreDepuisClient` | `NkWin32WindowSizeFromClient` | fonction |
| `NkWindowAppliquerIdentite` | `NkWindowApplyIdentity` | fonction |
| `NkWindowAuditerConfig` | `NkWindowAuditConfig` | fonction |
| `NkWindowAuditerDorsalCourant` | `NkWindowAuditCurrentBackend` | fonction |
| `NkWindowAuditReinitialiser` | `NkWindowAuditReset` | fonction |
| `NkWindowDeclarerIdentite` | `NkWindowDeclareIdentity` | fonction |
| `NkWindowIdentiteCalculee` | `NkWindowComputedIdentity` | fonction |
| `NkWindowIdentitePosee` | `NkWindowSetIdentity` | fonction |
| `NkWindowIdentitePourExecutable` | `NkWindowIdentityForExecutable` | fonction |
| `NkWindowNomExecutable` | `NkWindowExecutableName` | fonction |
| `NkWindowPropNom` | `NkWindowPropName` | fonction |
| `NkWindowRefuserMethode` | `NkWindowRefuseMethod` | fonction |
| `NkWindowRefuserUneFois` | `NkWindowRefuseOnce` | fonction |
| `NkWindowSegmentIdentite` | `NkWindowIdentitySegment` | fonction |
| `NkWinRTRemplir` | `NkWinRTFill` | fonction |
| `NkX11EmballerIcones` | `NkX11WrapIcons` | fonction |
| `NkX11RefuserIcone` | `NkX11RefuseIcon` | fonction |
| `NkXLibAtomesPp` | `NkXLibPpAtoms` | fonction |
| `NkXLibTextePossede` | `NkXLibTextOwned` | fonction |
| `xlibpp::NkPpAttendre` | `xlibpp::NkPpWait` | fonction |
| `xlibpp::NkPpLire` | `xlibpp::NkPpRead` | fonction |
| `xlibpp::NkPpPrendre` | `xlibpp::NkPpTake` | fonction |
| `xlibpp::NkPpRepondre` | `xlibpp::NkPpReply` | fonction |
| `xlibsaisie::NkXsContexte` | `xlibsaisie::NkXsContext` | fonction |
| `xlibsaisie::NkXsEmettreUtf8` | `xlibsaisie::NkXsEmitUtf8` | fonction |
| `xlibsaisie::NkXsOuvrir` | `xlibsaisie::NkXsOpen` | fonction |
| `xlibsaisie::NkXsTexte` | `xlibsaisie::NkXsText` | fonction |
| `NkPlantage::Activer` | `NkCrash::Enable` | méthode |
| `NkPlantage::EstCompagnon` | `NkCrash::IsCompanion` | méthode |
| `NkPlantage::FermetureEnCours` | `NkCrash::ClosingInProgress` | méthode |
| `NkPlantage::FinDeSession` | `NkCrash::SessionEnd` | méthode |
| `NkPlantage::Noter` | `NkCrash::Record` | méthode |
| `NkPlantage::PoserRelance` | `NkCrash::SetRelaunch` | méthode |
| `NkSession::Activer` | `NkSession::Enable` | méthode |
| `NkSession::ArgumentRelance` | `NkSession::ArgumentRelaunch` | méthode |
| `NkSession::FinDeSessionAnnoncee` | `NkSession::SessionEndAnnounced` | méthode |
| `NkSession::LanceParLeSysteme` | `NkSession::LaunchedBySystem` | méthode |
| `NkSession::NotifierDemande` | `NkSession::NotifyRequest` | méthode |
| `NkSession::NotifierFin` | `NkSession::NotifyEnd` | méthode |
| `NkSession::SurFinDeSession` | `NkSession::OnSessionEnd` | méthode |
| `NkSession::SystemeRelanceActive` | `NkSession::SystemRelaunchActive` | méthode |
| `NkWebView::Adresse` | `NkWebView::Address` | méthode |
| `NkWebView::CaptureFaite` | `NkWebView::CaptureDone` | méthode |
| `NkWebView::CapturerPng` | `NkWebView::CapturePng` | méthode |
| `NkWebView::Chargee` | `NkWebView::Loaded` | méthode |
| `NkWebView::Creer` | `NkWebView::Create` | méthode |
| `NkWebView::DemanderTitre` | `NkWebView::RequestTitle` | méthode |
| `NkWebView::Disponible` | `NkWebView::Available` | méthode |
| `NkWebView::EnErreur` | `NkWebView::OnError` | méthode |
| `NkWebView::EstVisible` | `NkWebView::IsVisible` | méthode |
| `NkWebView::Fermer` | `NkWebView::Close` | méthode |
| `NkWebView::GetEtat` | `NkWebView::GetState` | méthode |
| `NkWebView::Impl::Appliquer` | `NkWebView::Impl::Apply` | méthode |
| `NkWebView::Impl::Majuscule` | `NkWebView::Impl::Uppercase` | méthode |
| `NkWebView::Montrer` | `NkWebView::Show` | méthode |
| `NkWebView::Motif` | `NkWebView::Reason` | méthode |
| `NkWebView::Navigations` | `NkWebView::NavigationCount` | méthode |
| `NkWebView::Naviguer` | `NkWebView::Navigate` | méthode |
| `NkWebView::PeutAvancer` | `NkWebView::CanGoForward` | méthode |
| `NkWebView::PeutReculer` | `NkWebView::CanGoBack` | méthode |
| `NkWebView::Positionner` | `NkWebView::Position` | méthode |
| `NkWebView::Precedent` | `NkWebView::Previous` | méthode |
| `NkWebView::Recharger` | `NkWebView::Reload` | méthode |
| `NkWebView::Suivant` | `NkWebView::Next` | méthode |
| `NkWebView::Titre` | `NkWebView::Title` | méthode |
| `NkWin32DropTarget::EffetFichiers` | `NkWin32DropTarget::FileEffect` | méthode |
| `NkWindow::NativeCadreHauteur` | `NkWindow::NativeFrameHeight` | méthode |
| `NkWindow::NativeSouris` | `NkWindow::NativeMouse` | méthode |
| `NkWinRTGamepad::Disponible` | `NkWinRTGamepad::Available` | méthode |
| `NkWinRTGamepad::Emplacement` | `NkWinRTGamepad::Slot` | méthode |
| `NkWinRTGamepad::Identite` | `NkWinRTGamepad::Identity` | méthode |
| `NkWinRTGamepad::Liberer` | `NkWinRTGamepad::Release` | méthode |
| `NkPlaceEcran::hauteur` | `NkPlaceScreen::height` | champ |
| `NkPlaceEcran::largeur` | `NkPlaceScreen::width` | champ |
| `NkPlaceEcran::nom` | `NkPlaceScreen::name` | champ |
| `NkPlaceEcran::principal` | `NkPlaceScreen::main` | champ |
| `NkPlaceFenetre::agrandie` | `NkPlaceWindow::maximized` | champ |
| `NkPlaceFenetre::ecran` | `NkPlaceWindow::screen` | champ |
| `NkPlaceFenetre::hauteur` | `NkPlaceWindow::height` | champ |
| `NkPlaceFenetre::largeur` | `NkPlaceWindow::width` | champ |
| `NkPlaceFenetre::valide` | `NkPlaceWindow::valid` | champ |
| `NkPlantagePartage::commande` | `NkCrashShared::command` | champ |
| `NkPlantagePartage::contexte` | `NkCrashShared::context` | champ |
| `NkPlantagePartage::demande` | `NkCrashShared::request` | champ |
| `NkPlantagePartage::dureeActiverUs` | `NkCrashShared::durationActivateUs` | champ |
| `NkPlantagePartage::essai` | `NkCrashShared::trial` | champ |
| `NkPlantagePartage::fermeture` | `NkCrashShared::closing` | champ |
| `NkPlantagePartage::fil` | `NkCrashShared::thread` | champ |
| `NkPlantagePartage::finSession` | `NkCrashShared::sessionEnd` | champ |
| `NkPlantagePartage::magie` | `NkCrashShared::magic` | champ |
| `NkPlantagePartage::nom` | `NkCrashShared::name` | champ |
| `NkPlantagePartage::relance` | `NkCrashShared::relaunch` | champ |
| `NkSurfaceReduite::echelle` | `NkReducedSurface::scale` | champ |
| `NkSurfaceReduite::regle` | `NkReducedSurface::rule` | champ |
| `NkWebView::Impl::adresse` | `NkWebView::Impl::address` | champ |
| `NkWebView::Impl::avancer` | `NkWebView::Impl::forward` | champ |
| `NkWebView::Impl::bornes` | `NkWebView::Impl::bounds` | champ |
| `NkWebView::Impl::captureChemin` | `NkWebView::Impl::capturePath` | champ |
| `NkWebView::Impl::captureFaite` | `NkWebView::Impl::captureDone` | champ |
| `NkWebView::Impl::controleur` | `NkWebView::Impl::controller` | champ |
| `NkWebView::Impl::erreur` | `NkWebView::Impl::error` | champ |
| `NkWebView::Impl::etat` | `NkWebView::Impl::state` | champ |
| `NkWebView::Impl::flux` | `NkWebView::Impl::stream` | champ |
| `NkWebView::Impl::jetonNav` | `NkWebView::Impl::tokenNav` | champ |
| `NkWebView::Impl::jetonSource` | `NkWebView::Impl::tokenSource` | champ |
| `NkWebView::Impl::jetonTitre` | `NkWebView::Impl::tokenTitle` | champ |
| `NkWebView::Impl::motif` | `NkWebView::Impl::reason` | champ |
| `NkWebView::Impl::reculer` | `NkWebView::Impl::back` | champ |
| `NkWebView::Impl::titre` | `NkWebView::Impl::title` | champ |
| `NkWebView::Impl::urlEnAttente` | `NkWebView::Impl::pendingUrl` | champ |
| `NkWebView::Impl::vivant` | `NkWebView::Impl::alive` | champ |
| `NkWebView::Impl::vue` | `NkWebView::Impl::view` | champ |
| `NkWin32DropTarget::mDonnees` | `NkWin32DropTarget::mData` | champ |
| `NkWin32ListeEcrans::ecrans` | `NkWin32ScreenList::screens` | champ |
| `NkWindowData::mMaxBtnSurvol` | `NkWindowData::mMaxBtnHover` | champ |
| `NkWinRTGamepad::mFinVibration` | `NkWinRTGamepad::mEndVibration` | champ |
| `NkWinRTGamepad::mIdentites` | `NkWinRTGamepad::mIdentities` | champ |
| `xlibpp::NkPpAtomes::chaine` | `xlibpp::NkPpAtoms::string` | champ |
| `xlibpp::NkPpAtomes::propriete` | `xlibpp::NkPpAtoms::property` | champ |
| `kNkProprieteAvantPleinEcran` | `kNkPropertyBeforeFullscreen` | variable |
| `kNkProprietePlaceAgrandie` | `kNkPropertyPlaceMaximized` | variable |
| `kNkWin32MargeBarreMasquee` | `kNkWin32HiddenBarMargin` | variable |
| `kNkWin32PropFond` | `kNkWin32PropBackground` | variable |
| `xlibpp::NkPpAucun` | `xlibpp::NkPpNone` | variable |
| `NK_IDENTITE_WIN32` | `NK_IDENTITY_WIN32` | macro |
| `NK_OBJC_NON_RETENU` | `NK_OBJC_NOT_RETAINED` | macro |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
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
