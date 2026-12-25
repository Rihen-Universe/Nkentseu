---
titre: Migrating NKGui: former and new names
resume: The former names of NKGui and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkgui
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `nkgui::detail::NkGGLecteur` | `nkgui::detail::NkGGReader` | class |
| `nkgui::NkBandeDocument` | `nkgui::NkDocumentBand` | class |
| `nkgui::NkGuiCatalogueRegistre` | `nkgui::NkGuiCatalogRegistry` | class |
| `nkgui::NkGuiEcouteurs` | `nkgui::NkGuiListeners` | class |
| `nkgui::NkGuiEvaluateur` | `nkgui::NkGuiEvaluator` | class |
| `nkgui::NkGuiJournalEvenements` | `nkgui::NkGuiEventLog` | class |
| `nkgui::NkGuiMemoireValeurs` | `nkgui::NkGuiValueMemory` | class |
| `nkgui::NkGuiModele` | `nkgui::NkGuiTemplate` | class |
| `nkgui::NkGuiMonteEtat` | `nkgui::NkGuiMountState` | class |
| `nkgui::NkGuiMonteur` | `nkgui::NkGuiBuilder` | class |
| `nkgui::NkGuiRappels` | `nkgui::NkGuiCallbacks` | class |
| `nkgui::NkGuiTableJetons` | `nkgui::NkGuiTokenTable` | class |
| `nkgui::detail::NkGCRenommage` | `nkgui::detail::NkGCRename` | struct |
| `nkgui::detail::NkGGBroche` | `nkgui::detail::NkGGPin` | struct |
| `nkgui::detail::NkGGFil` | `nkgui::detail::NkGGWire` | struct |
| `nkgui::detail::NkGGGraphe` | `nkgui::detail::NkGGGraph` | struct |
| `nkgui::detail::NkGGNoeud` | `nkgui::detail::NkGGNode` | struct |
| `nkgui::NkActionNommee` | `nkgui::NkNamedAction` | struct |
| `nkgui::NkGuiAmarrage` | `nkgui::NkGuiDocking` | struct |
| `nkgui::NkGuiApparenceRepos` | `nkgui::NkGuiRestAppearance` | struct |
| `nkgui::NkGuiAppelCallback` | `nkgui::NkGuiCallCallback` | struct |
| `nkgui::NkGuiCatalogueRapport` | `nkgui::NkGuiCatalogReport` | struct |
| `nkgui::NkGuiCommandeDite` | `nkgui::NkGuiNamedCommand` | struct |
| `nkgui::NkGuiCommandesRapport` | `nkgui::NkGuiCommandsReport` | struct |
| `nkgui::NkGuiContext::NkPanneauScope` | `nkgui::NkGuiContext::NkPanelScope` | struct |
| `nkgui::NkGuiDemande` | `nkgui::NkGuiRequest` | struct |
| `nkgui::NkGuiDisposition` | `nkgui::NkGuiLayoutRule` | struct |
| `nkgui::NkGuiEcouteurs::Entree` | `nkgui::NkGuiListeners::Entry` | struct |
| `nkgui::NkGuiEvaluateur::Jeton` | `nkgui::NkGuiEvaluator::Token` | struct |
| `nkgui::NkGuiExecution::ServicesHote` | `nkgui::NkGuiExecution::HostServices` | struct |
| `nkgui::NkGuiImagesRapport` | `nkgui::NkGuiImagesReport` | struct |
| `nkgui::NkGuiInput::NkGuiBoutonEv` | `nkgui::NkGuiInput::NkGuiButtonEv` | struct |
| `nkgui::NkGuiJeton` | `nkgui::NkGuiToken` | struct |
| `nkgui::NkGuiJournalEvenements::Fait` | `nkgui::NkGuiEventLog::Done` | struct |
| `nkgui::NkGuiLanguesRapport` | `nkgui::NkGuiLanguagesReport` | struct |
| `nkgui::NkGuiMemoireValeurs::Valeur` | `nkgui::NkGuiValueMemory::Value` | struct |
| `nkgui::NkGuiModele::Entree` | `nkgui::NkGuiTemplate::Entry` | struct |
| `nkgui::NkGuiMonteEtat::Entree` | `nkgui::NkGuiMountState::Entry` | struct |
| `nkgui::NkGuiMonteHooks` | `nkgui::NkGuiMountHooks` | struct |
| `nkgui::NkGuiMonteItem` | `nkgui::NkGuiMountItem` | struct |
| `nkgui::NkGuiMonteRapport` | `nkgui::NkGuiMountReport` | struct |
| `nkgui::NkGuiMonteur::Garde` | `nkgui::NkGuiBuilder::Guard` | struct |
| `nkgui::NkGuiPeinture` | `nkgui::NkGuiPaint` | struct |
| `nkgui::NkGuiRapportComposants` | `nkgui::NkGuiComponentsReport` | struct |
| `nkgui::NkGuiRapportDispositions` | `nkgui::NkGuiLayoutsReport` | struct |
| `nkgui::NkGuiRapportEval` | `nkgui::NkGuiEvalReport` | struct |
| `nkgui::NkGuiRapportEvenements` | `nkgui::NkGuiEventsReport` | struct |
| `nkgui::NkGuiRapportGraphe` | `nkgui::NkGuiGraphReport` | struct |
| `nkgui::NkGuiRapportInclusions` | `nkgui::NkGuiIncludesReport` | struct |
| `nkgui::NkGuiRapportTheme` | `nkgui::NkGuiThemeReport` | struct |
| `nkgui::NkGuiTailleRel` | `nkgui::NkGuiRelSize` | struct |
| `nkgui::NkGuiTextUndo::Etat` | `nkgui::NkGuiTextUndo::State` | struct |
| `nkgui::NkGuiTraduction` | `nkgui::NkGuiTranslation` | struct |
| `nkgui::NkGuiValeur` | `nkgui::NkGuiValue` | struct |
| `nkgui::NkGuiValeurPatron` | `nkgui::NkGuiPatternValue` | struct |
| `nkgui::NkGuiVue` | `nkgui::NkGuiView` | struct |
| `nkgui::NkZoneNommee` | `nkgui::NkNamedZone` | struct |
| `nkgui::NkGuiCible` | `nkgui::NkGuiTarget` | enum |
| `nkgui::NkGuiCote` | `nkgui::NkGuiSide` | enum |
| `nkgui::NkGuiEtatApp` | `nkgui::NkGuiAppState` | enum |
| `nkgui::NkGuiEvenement` | `nkgui::NkGuiEvent` | enum |
| `nkgui::NkGuiEvtDetail::Appareil` | `nkgui::NkGuiEvtDetail::Device` | enum |
| `nkgui::NkGuiFamille` | `nkgui::NkGuiFamily` | enum |
| `nkgui::NkGuiVarianteTheme` | `nkgui::NkGuiThemeVariant` | enum |
| `nkgui::NkGuiAgirFn` | `nkgui::NkGuiActFn` | type alias |
| `nkgui::NkGuiChargeurImage` | `nkgui::NkGuiImageLoader` | type alias |
| `nkgui::NkGuiEcouteurFn` | `nkgui::NkGuiListenerFn` | type alias |
| `nkgui::NkGuiRappels::Rappel` | `nkgui::NkGuiCallbacks::Callback` | type alias |
| `nkgui::NkGuiResolveurFn` | `nkgui::NkGuiResolverFn` | type alias |
| `nkgui::NkGuiTeleverserPolice` | `nkgui::NkGuiUploadFont` | type alias |
| `nkgui::NkGuiBlend::Alpha` | `nkgui::NkGuiBlend::NK_GuiBlend_Alpha` | enum value |
| `nkgui::NkGuiBlend::Darken` | `nkgui::NkGuiBlend::NK_GuiBlend_Darken` | enum value |
| `nkgui::NkGuiBlend::Lighten` | `nkgui::NkGuiBlend::NK_GuiBlend_Lighten` | enum value |
| `nkgui::NkGuiBlend::Multiply` | `nkgui::NkGuiBlend::NK_GuiBlend_Multiply` | enum value |
| `nkgui::NkGuiBlend::PlusLighter` | `nkgui::NkGuiBlend::NK_GuiBlend_Plus_Lighter` | enum value |
| `nkgui::NkGuiBlend::Screen` | `nkgui::NkGuiBlend::NK_GuiBlend_Screen` | enum value |
| `nkgui::NkGuiButtonFlags::None` | `nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_None` | enum value |
| `nkgui::NkGuiButtonFlags::Repeat` | `nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_Repeat` | enum value |
| `nkgui::NkGuiCheck::Mixed` | `nkgui::NkGuiCheck::NK_GuiCheck_Mixed` | enum value |
| `nkgui::NkGuiCheck::Off` | `nkgui::NkGuiCheck::NK_GuiCheck_Off` | enum value |
| `nkgui::NkGuiCheck::On` | `nkgui::NkGuiCheck::NK_GuiCheck_On` | enum value |
| `nkgui::NkGuiCible::Bureau` | `nkgui::NkGuiTarget::NK_GuiTarget_Desktop` | enum value |
| `nkgui::NkGuiCible::Console` | `nkgui::NkGuiTarget::NK_GuiTarget_Console` | enum value |
| `nkgui::NkGuiCible::Embarque` | `nkgui::NkGuiTarget::NK_GuiTarget_Embedded` | enum value |
| `nkgui::NkGuiCible::Mobile` | `nkgui::NkGuiTarget::NK_GuiTarget_Mobile` | enum value |
| `nkgui::NkGuiCible::Toutes` | `nkgui::NkGuiTarget::NK_GuiTarget_All` | enum value |
| `nkgui::NkGuiCible::Web` | `nkgui::NkGuiTarget::NK_GuiTarget_Web` | enum value |
| `nkgui::NkGuiColorFlags::Disc` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_Disc` | enum value |
| `nkgui::NkGuiColorFlags::Hexagon` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_Hexagon` | enum value |
| `nkgui::NkGuiColorFlags::Honeycomb` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_Honeycomb` | enum value |
| `nkgui::NkGuiColorFlags::NoAlpha` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_No_Alpha` | enum value |
| `nkgui::NkGuiColorFlags::NoInputs` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_No_Inputs` | enum value |
| `nkgui::NkGuiColorFlags::None` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_None` | enum value |
| `nkgui::NkGuiColorFlags::Wheel` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_Wheel` | enum value |
| `nkgui::NkGuiCote::Bas` | `nkgui::NkGuiSide::NK_GuiSide_Bottom` | enum value |
| `nkgui::NkGuiCote::Centre` | `nkgui::NkGuiSide::NK_GuiSide_Center` | enum value |
| `nkgui::NkGuiCote::Droite` | `nkgui::NkGuiSide::NK_GuiSide_Right` | enum value |
| `nkgui::NkGuiCote::Gauche` | `nkgui::NkGuiSide::NK_GuiSide_Left` | enum value |
| `nkgui::NkGuiCote::Haut` | `nkgui::NkGuiSide::NK_GuiSide_Top` | enum value |
| `nkgui::NkGuiCursor::Arrow` | `nkgui::NkGuiCursor::NK_GuiCursor_Arrow` | enum value |
| `nkgui::NkGuiCursor::Hand` | `nkgui::NkGuiCursor::NK_GuiCursor_Hand` | enum value |
| `nkgui::NkGuiCursor::ResizeEW` | `nkgui::NkGuiCursor::NK_GuiCursor_Resize_Ew` | enum value |
| `nkgui::NkGuiCursor::ResizeNESW` | `nkgui::NkGuiCursor::NK_GuiCursor_Resize_Nesw` | enum value |
| `nkgui::NkGuiCursor::ResizeNS` | `nkgui::NkGuiCursor::NK_GuiCursor_Resize_Ns` | enum value |
| `nkgui::NkGuiCursor::ResizeNWSE` | `nkgui::NkGuiCursor::NK_GuiCursor_Resize_Nwse` | enum value |
| `nkgui::NkGuiCursor::Text` | `nkgui::NkGuiCursor::NK_GuiCursor_Text` | enum value |
| `nkgui::NkGuiDragDir::Both` | `nkgui::NkGuiDragDir::NK_GuiDragDir_Both` | enum value |
| `nkgui::NkGuiDragDir::Horizontal` | `nkgui::NkGuiDragDir::NK_GuiDragDir_Horizontal` | enum value |
| `nkgui::NkGuiDragDir::Vertical` | `nkgui::NkGuiDragDir::NK_GuiDragDir_Vertical` | enum value |
| `nkgui::NkGuiDrawCmdType::TexturedTriangles` | `nkgui::NkGuiDrawCmdType::NK_GuiDrawCmdType_Textured_Triangles` | enum value |
| `nkgui::NkGuiDrawCmdType::Triangles` | `nkgui::NkGuiDrawCmdType::NK_GuiDrawCmdType_Triangles` | enum value |
| `nkgui::NkGuiEdge::Bottom` | `nkgui::NkGuiEdge::NK_GuiEdge_Bottom` | enum value |
| `nkgui::NkGuiEdge::Left` | `nkgui::NkGuiEdge::NK_GuiEdge_Left` | enum value |
| `nkgui::NkGuiEdge::None` | `nkgui::NkGuiEdge::NK_GuiEdge_None` | enum value |
| `nkgui::NkGuiEdge::Right` | `nkgui::NkGuiEdge::NK_GuiEdge_Right` | enum value |
| `nkgui::NkGuiEdge::Top` | `nkgui::NkGuiEdge::NK_GuiEdge_Top` | enum value |
| `nkgui::NkGuiEtatApp::Compte` | `nkgui::NkGuiAppState::NK_GuiAppState_Count` | enum value |
| `nkgui::NkGuiEtatApp::Disabled` | `nkgui::NkGuiAppState::NK_GuiAppState_Disabled` | enum value |
| `nkgui::NkGuiEtatApp::Focus` | `nkgui::NkGuiAppState::NK_GuiAppState_Focus` | enum value |
| `nkgui::NkGuiEtatApp::FocusVisible` | `nkgui::NkGuiAppState::NK_GuiAppState_Focus_Visible` | enum value |
| `nkgui::NkGuiEtatApp::Hover` | `nkgui::NkGuiAppState::NK_GuiAppState_Hover` | enum value |
| `nkgui::NkGuiEtatApp::Normal` | `nkgui::NkGuiAppState::NK_GuiAppState_Normal` | enum value |
| `nkgui::NkGuiEtatApp::Pressed` | `nkgui::NkGuiAppState::NK_GuiAppState_Pressed` | enum value |
| `nkgui::NkGuiEvaluateur::Tk::Chaine` | `nkgui::NkGuiEvaluator::Tk::NK_Tk_String` | enum value |
| `nkgui::NkGuiEvaluateur::Tk::Fin` | `nkgui::NkGuiEvaluator::Tk::NK_Tk_End` | enum value |
| `nkgui::NkGuiEvaluateur::Tk::Ident` | `nkgui::NkGuiEvaluator::Tk::NK_Tk_Ident` | enum value |
| `nkgui::NkGuiEvaluateur::Tk::Nombre` | `nkgui::NkGuiEvaluator::Tk::NK_Tk_Number` | enum value |
| `nkgui::NkGuiEvaluateur::Tk::Sym` | `nkgui::NkGuiEvaluator::Tk::NK_Tk_Sym` | enum value |
| `nkgui::NkGuiEvenement::Aucun` | `nkgui::NkGuiEvent::NK_GuiEvent_None` | enum value |
| `nkgui::NkGuiEvenement::Blur` | `nkgui::NkGuiEvent::NK_GuiEvent_Blur` | enum value |
| `nkgui::NkGuiEvenement::Changed` | `nkgui::NkGuiEvent::NK_GuiEvent_Changed` | enum value |
| `nkgui::NkGuiEvenement::Char` | `nkgui::NkGuiEvent::NK_GuiEvent_Char` | enum value |
| `nkgui::NkGuiEvenement::Click` | `nkgui::NkGuiEvent::NK_GuiEvent_Click` | enum value |
| `nkgui::NkGuiEvenement::CloseRequest` | `nkgui::NkGuiEvent::NK_GuiEvent_Close_Request` | enum value |
| `nkgui::NkGuiEvenement::ContextMenu` | `nkgui::NkGuiEvent::NK_GuiEvent_Context_Menu` | enum value |
| `nkgui::NkGuiEvenement::Copy` | `nkgui::NkGuiEvent::NK_GuiEvent_Copy` | enum value |
| `nkgui::NkGuiEvenement::Custom` | `nkgui::NkGuiEvent::NK_GuiEvent_Custom` | enum value |
| `nkgui::NkGuiEvenement::Cut` | `nkgui::NkGuiEvent::NK_GuiEvent_Cut` | enum value |
| `nkgui::NkGuiEvenement::DoubleClick` | `nkgui::NkGuiEvent::NK_GuiEvent_Double_Click` | enum value |
| `nkgui::NkGuiEvenement::DpiChanged` | `nkgui::NkGuiEvent::NK_GuiEvent_DPI_Changed` | enum value |
| `nkgui::NkGuiEvenement::DragEnd` | `nkgui::NkGuiEvent::NK_GuiEvent_Drag_End` | enum value |
| `nkgui::NkGuiEvenement::DragOver` | `nkgui::NkGuiEvent::NK_GuiEvent_Drag_Over` | enum value |
| `nkgui::NkGuiEvenement::DragStart` | `nkgui::NkGuiEvent::NK_GuiEvent_Drag_Start` | enum value |
| `nkgui::NkGuiEvenement::Drop` | `nkgui::NkGuiEvent::NK_GuiEvent_Drop` | enum value |
| `nkgui::NkGuiEvenement::Focus` | `nkgui::NkGuiEvent::NK_GuiEvent_Focus` | enum value |
| `nkgui::NkGuiEvenement::Fullscreen` | `nkgui::NkGuiEvent::NK_GuiEvent_Fullscreen` | enum value |
| `nkgui::NkGuiEvenement::GamepadAxis` | `nkgui::NkGuiEvent::NK_GuiEvent_Gamepad_Axis` | enum value |
| `nkgui::NkGuiEvenement::GamepadButtonDown` | `nkgui::NkGuiEvent::NK_GuiEvent_Gamepad_Button_Down` | enum value |
| `nkgui::NkGuiEvenement::GamepadButtonUp` | `nkgui::NkGuiEvent::NK_GuiEvent_Gamepad_Button_Up` | enum value |
| `nkgui::NkGuiEvenement::GamepadConnected` | `nkgui::NkGuiEvent::NK_GuiEvent_Gamepad_Connected` | enum value |
| `nkgui::NkGuiEvenement::GamepadDisconnected` | `nkgui::NkGuiEvent::NK_GuiEvent_Gamepad_Disconnected` | enum value |
| `nkgui::NkGuiEvenement::Hidden` | `nkgui::NkGuiEvent::NK_GuiEvent_Hidden` | enum value |
| `nkgui::NkGuiEvenement::HidInput` | `nkgui::NkGuiEvent::NK_GuiEvent_HID_Input` | enum value |
| `nkgui::NkGuiEvenement::Hover` | `nkgui::NkGuiEvent::NK_GuiEvent_Hover` | enum value |
| `nkgui::NkGuiEvenement::Inconnu` | `nkgui::NkGuiEvent::NK_GuiEvent_Unknown` | enum value |
| `nkgui::NkGuiEvenement::KeyDown` | `nkgui::NkGuiEvent::NK_GuiEvent_Key_Down` | enum value |
| `nkgui::NkGuiEvenement::KeyUp` | `nkgui::NkGuiEvent::NK_GuiEvent_Key_Up` | enum value |
| `nkgui::NkGuiEvenement::Maximized` | `nkgui::NkGuiEvent::NK_GuiEvent_Maximized` | enum value |
| `nkgui::NkGuiEvenement::Minimized` | `nkgui::NkGuiEvent::NK_GuiEvent_Minimized` | enum value |
| `nkgui::NkGuiEvenement::MoveBegin` | `nkgui::NkGuiEvent::NK_GuiEvent_Move_Begin` | enum value |
| `nkgui::NkGuiEvenement::Moved` | `nkgui::NkGuiEvent::NK_GuiEvent_Moved` | enum value |
| `nkgui::NkGuiEvenement::MoveEnd` | `nkgui::NkGuiEvent::NK_GuiEvent_Move_End` | enum value |
| `nkgui::NkGuiEvenement::Paste` | `nkgui::NkGuiEvent::NK_GuiEvent_Paste` | enum value |
| `nkgui::NkGuiEvenement::PointerCancel` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Cancel` | enum value |
| `nkgui::NkGuiEvenement::PointerDown` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Down` | enum value |
| `nkgui::NkGuiEvenement::PointerEnter` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Enter` | enum value |
| `nkgui::NkGuiEvenement::PointerLeave` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Leave` | enum value |
| `nkgui::NkGuiEvenement::PointerMove` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Move` | enum value |
| `nkgui::NkGuiEvenement::PointerUp` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Up` | enum value |
| `nkgui::NkGuiEvenement::Resize` | `nkgui::NkGuiEvent::NK_GuiEvent_Resize` | enum value |
| `nkgui::NkGuiEvenement::ResizeBegin` | `nkgui::NkGuiEvent::NK_GuiEvent_Resize_Begin` | enum value |
| `nkgui::NkGuiEvenement::ResizeEnd` | `nkgui::NkGuiEvent::NK_GuiEvent_Resize_End` | enum value |
| `nkgui::NkGuiEvenement::Restored` | `nkgui::NkGuiEvent::NK_GuiEvent_Restored` | enum value |
| `nkgui::NkGuiEvenement::Shown` | `nkgui::NkGuiEvent::NK_GuiEvent_Shown` | enum value |
| `nkgui::NkGuiEvenement::Submit` | `nkgui::NkGuiEvent::NK_GuiEvent_Submit` | enum value |
| `nkgui::NkGuiEvenement::ThemeChanged` | `nkgui::NkGuiEvent::NK_GuiEvent_Theme_Changed` | enum value |
| `nkgui::NkGuiEvenement::Wheel` | `nkgui::NkGuiEvent::NK_GuiEvent_Wheel` | enum value |
| `nkgui::NkGuiEvenement::WindowCreated` | `nkgui::NkGuiEvent::NK_GuiEvent_Window_Created` | enum value |
| `nkgui::NkGuiEvenement::WindowDestroyed` | `nkgui::NkGuiEvent::NK_GuiEvent_Window_Destroyed` | enum value |
| `nkgui::NkGuiEvenement::Windowed` | `nkgui::NkGuiEvent::NK_GuiEvent_Windowed` | enum value |
| `nkgui::NkGuiEvenement::WindowFocusGained` | `nkgui::NkGuiEvent::NK_GuiEvent_Window_Focus_Gained` | enum value |
| `nkgui::NkGuiEvenement::WindowFocusLost` | `nkgui::NkGuiEvent::NK_GuiEvent_Window_Focus_Lost` | enum value |
| `nkgui::NkGuiEvtDetail::Appareil::Inconnu` | `nkgui::NkGuiEvtDetail::Device::NK_Device_Unknown` | enum value |
| `nkgui::NkGuiEvtDetail::Appareil::Souris` | `nkgui::NkGuiEvtDetail::Device::NK_Device_Mouse` | enum value |
| `nkgui::NkGuiEvtDetail::Appareil::Stylet` | `nkgui::NkGuiEvtDetail::Device::NK_Device_Pen` | enum value |
| `nkgui::NkGuiEvtDetail::Appareil::Tactile` | `nkgui::NkGuiEvtDetail::Device::NK_Device_Touch` | enum value |
| `nkgui::NkGuiFamille::Conteneur` | `nkgui::NkGuiFamily::NK_GuiFamily_Container` | enum value |
| `nkgui::NkGuiFamille::Count` | `nkgui::NkGuiFamily::NK_GuiFamily_Count` | enum value |
| `nkgui::NkGuiFamille::Fenetre` | `nkgui::NkGuiFamily::NK_GuiFamily_Window` | enum value |
| `nkgui::NkGuiFamille::Greffon` | `nkgui::NkGuiFamily::NK_GuiFamily_Plugin` | enum value |
| `nkgui::NkGuiFamille::Menu` | `nkgui::NkGuiFamily::NK_GuiFamily_Menu` | enum value |
| `nkgui::NkGuiFamille::Special` | `nkgui::NkGuiFamily::NK_GuiFamily_Special` | enum value |
| `nkgui::NkGuiFamille::Widget` | `nkgui::NkGuiFamily::NK_GuiFamily_Widget` | enum value |
| `nkgui::NkGuiIconDraw::Fallback` | `nkgui::NkGuiIconDraw::NK_GuiIconDraw_Fallback` | enum value |
| `nkgui::NkGuiIconDraw::Glyph` | `nkgui::NkGuiIconDraw::NK_GuiIconDraw_Glyph` | enum value |
| `nkgui::NkGuiIconDraw::None` | `nkgui::NkGuiIconDraw::NK_GuiIconDraw_None` | enum value |
| `nkgui::NkGuiIconKind::Bitmap` | `nkgui::NkGuiIconKind::NK_GuiIconKind_Bitmap` | enum value |
| `nkgui::NkGuiIconKind::Path` | `nkgui::NkGuiIconKind::NK_GuiIconKind_Path` | enum value |
| `nkgui::NkGuiInputFlags::CharsDecimal` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_Chars_Decimal` | enum value |
| `nkgui::NkGuiInputFlags::CharsHex` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_Chars_Hex` | enum value |
| `nkgui::NkGuiInputFlags::NoBlank` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_No_Blank` | enum value |
| `nkgui::NkGuiInputFlags::None` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_None` | enum value |
| `nkgui::NkGuiInputFlags::Password` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_Password` | enum value |
| `nkgui::NkGuiInputFlags::ReadOnly` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_Read_Only` | enum value |
| `nkgui::NkGuiInputFlags::Uppercase` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_Uppercase` | enum value |
| `nkgui::NkGuiInstruction::Activer` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Enable` | enum value |
| `nkgui::NkGuiInstruction::Basculer` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Toggle` | enum value |
| `nkgui::NkGuiInstruction::Cacher` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Hide` | enum value |
| `nkgui::NkGuiInstruction::Desactiver` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Disable` | enum value |
| `nkgui::NkGuiInstruction::Differer` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Defer` | enum value |
| `nkgui::NkGuiInstruction::Emettre` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Emit` | enum value |
| `nkgui::NkGuiInstruction::Fermer` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Close` | enum value |
| `nkgui::NkGuiInstruction::Focaliser` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Focus` | enum value |
| `nkgui::NkGuiInstruction::Message` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Message` | enum value |
| `nkgui::NkGuiInstruction::Montrer` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Show` | enum value |
| `nkgui::NkGuiInstruction::Notifier` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Notify` | enum value |
| `nkgui::NkGuiInstruction::Ouvrir` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Open` | enum value |
| `nkgui::NkGuiInstruction::PoserPropriete` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Set_Property` | enum value |
| `nkgui::NkGuiInstruction::Retour` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Return` | enum value |
| `nkgui::NkGuiInstruction::Service` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Service` | enum value |
| `nkgui::NkGuiInstruction::Theme` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Theme` | enum value |
| `nkgui::NkGuiInteract::DockTarget` | `nkgui::NkGuiInteract::NK_GuiInteract_Dock_Target` | enum value |
| `nkgui::NkGuiInteract::DragSplitter` | `nkgui::NkGuiInteract::NK_GuiInteract_Drag_Splitter` | enum value |
| `nkgui::NkGuiInteract::DragTab` | `nkgui::NkGuiInteract::NK_GuiInteract_Drag_Tab` | enum value |
| `nkgui::NkGuiInteract::EditWidget` | `nkgui::NkGuiInteract::NK_GuiInteract_Edit_Widget` | enum value |
| `nkgui::NkGuiInteract::HoverWidget` | `nkgui::NkGuiInteract::NK_GuiInteract_Hover_Widget` | enum value |
| `nkgui::NkGuiInteract::MoveWindow` | `nkgui::NkGuiInteract::NK_GuiInteract_Move_Window` | enum value |
| `nkgui::NkGuiInteract::None` | `nkgui::NkGuiInteract::NK_GuiInteract_None` | enum value |
| `nkgui::NkGuiInteract::ResizeWindow` | `nkgui::NkGuiInteract::NK_GuiInteract_Resize_Window` | enum value |
| `nkgui::NkGuiKey::A` | `nkgui::NkGuiKey::NK_GuiKey_A` | enum value |
| `nkgui::NkGuiKey::B` | `nkgui::NkGuiKey::NK_GuiKey_B` | enum value |
| `nkgui::NkGuiKey::Backslash` | `nkgui::NkGuiKey::NK_GuiKey_Backslash` | enum value |
| `nkgui::NkGuiKey::Backspace` | `nkgui::NkGuiKey::NK_GuiKey_Backspace` | enum value |
| `nkgui::NkGuiKey::C` | `nkgui::NkGuiKey::NK_GuiKey_C` | enum value |
| `nkgui::NkGuiKey::Comma` | `nkgui::NkGuiKey::NK_GuiKey_Comma` | enum value |
| `nkgui::NkGuiKey::Count` | `nkgui::NkGuiKey::NK_GuiKey_Count` | enum value |
| `nkgui::NkGuiKey::D` | `nkgui::NkGuiKey::NK_GuiKey_D` | enum value |
| `nkgui::NkGuiKey::Delete` | `nkgui::NkGuiKey::NK_GuiKey_Delete` | enum value |
| `nkgui::NkGuiKey::Down` | `nkgui::NkGuiKey::NK_GuiKey_Down` | enum value |
| `nkgui::NkGuiKey::E` | `nkgui::NkGuiKey::NK_GuiKey_E` | enum value |
| `nkgui::NkGuiKey::End` | `nkgui::NkGuiKey::NK_GuiKey_End` | enum value |
| `nkgui::NkGuiKey::Enter` | `nkgui::NkGuiKey::NK_GuiKey_Enter` | enum value |
| `nkgui::NkGuiKey::Equal` | `nkgui::NkGuiKey::NK_GuiKey_Equal` | enum value |
| `nkgui::NkGuiKey::Escape` | `nkgui::NkGuiKey::NK_GuiKey_Escape` | enum value |
| `nkgui::NkGuiKey::F` | `nkgui::NkGuiKey::NK_GuiKey_F` | enum value |
| `nkgui::NkGuiKey::F12` | `nkgui::NkGuiKey::NK_GuiKey_F12` | enum value |
| `nkgui::NkGuiKey::F2` | `nkgui::NkGuiKey::NK_GuiKey_F2` | enum value |
| `nkgui::NkGuiKey::F5` | `nkgui::NkGuiKey::NK_GuiKey_F5` | enum value |
| `nkgui::NkGuiKey::F8` | `nkgui::NkGuiKey::NK_GuiKey_F8` | enum value |
| `nkgui::NkGuiKey::G` | `nkgui::NkGuiKey::NK_GuiKey_G` | enum value |
| `nkgui::NkGuiKey::H` | `nkgui::NkGuiKey::NK_GuiKey_H` | enum value |
| `nkgui::NkGuiKey::Home` | `nkgui::NkGuiKey::NK_GuiKey_Home` | enum value |
| `nkgui::NkGuiKey::I` | `nkgui::NkGuiKey::NK_GuiKey_I` | enum value |
| `nkgui::NkGuiKey::J` | `nkgui::NkGuiKey::NK_GuiKey_J` | enum value |
| `nkgui::NkGuiKey::K` | `nkgui::NkGuiKey::NK_GuiKey_K` | enum value |
| `nkgui::NkGuiKey::Kp0` | `nkgui::NkGuiKey::NK_GuiKey_Kp_0` | enum value |
| `nkgui::NkGuiKey::Kp1` | `nkgui::NkGuiKey::NK_GuiKey_Kp_1` | enum value |
| `nkgui::NkGuiKey::Kp2` | `nkgui::NkGuiKey::NK_GuiKey_Kp_2` | enum value |
| `nkgui::NkGuiKey::Kp3` | `nkgui::NkGuiKey::NK_GuiKey_Kp_3` | enum value |
| `nkgui::NkGuiKey::Kp4` | `nkgui::NkGuiKey::NK_GuiKey_Kp_4` | enum value |
| `nkgui::NkGuiKey::Kp5` | `nkgui::NkGuiKey::NK_GuiKey_Kp_5` | enum value |
| `nkgui::NkGuiKey::Kp6` | `nkgui::NkGuiKey::NK_GuiKey_Kp_6` | enum value |
| `nkgui::NkGuiKey::Kp7` | `nkgui::NkGuiKey::NK_GuiKey_Kp_7` | enum value |
| `nkgui::NkGuiKey::Kp8` | `nkgui::NkGuiKey::NK_GuiKey_Kp_8` | enum value |
| `nkgui::NkGuiKey::Kp9` | `nkgui::NkGuiKey::NK_GuiKey_Kp_9` | enum value |
| `nkgui::NkGuiKey::KpPoint` | `nkgui::NkGuiKey::NK_GuiKey_Kp_Point` | enum value |
| `nkgui::NkGuiKey::L` | `nkgui::NkGuiKey::NK_GuiKey_L` | enum value |
| `nkgui::NkGuiKey::LBracket` | `nkgui::NkGuiKey::NK_GuiKey_L_Bracket` | enum value |
| `nkgui::NkGuiKey::Left` | `nkgui::NkGuiKey::NK_GuiKey_Left` | enum value |
| `nkgui::NkGuiKey::M` | `nkgui::NkGuiKey::NK_GuiKey_M` | enum value |
| `nkgui::NkGuiKey::Minus` | `nkgui::NkGuiKey::NK_GuiKey_Minus` | enum value |
| `nkgui::NkGuiKey::N` | `nkgui::NkGuiKey::NK_GuiKey_N` | enum value |
| `nkgui::NkGuiKey::Num0` | `nkgui::NkGuiKey::NK_GuiKey_Num_0` | enum value |
| `nkgui::NkGuiKey::Num1` | `nkgui::NkGuiKey::NK_GuiKey_Num_1` | enum value |
| `nkgui::NkGuiKey::Num2` | `nkgui::NkGuiKey::NK_GuiKey_Num_2` | enum value |
| `nkgui::NkGuiKey::Num3` | `nkgui::NkGuiKey::NK_GuiKey_Num_3` | enum value |
| `nkgui::NkGuiKey::Num4` | `nkgui::NkGuiKey::NK_GuiKey_Num_4` | enum value |
| `nkgui::NkGuiKey::Num5` | `nkgui::NkGuiKey::NK_GuiKey_Num_5` | enum value |
| `nkgui::NkGuiKey::Num6` | `nkgui::NkGuiKey::NK_GuiKey_Num_6` | enum value |
| `nkgui::NkGuiKey::O` | `nkgui::NkGuiKey::NK_GuiKey_O` | enum value |
| `nkgui::NkGuiKey::P` | `nkgui::NkGuiKey::NK_GuiKey_P` | enum value |
| `nkgui::NkGuiKey::PageDown` | `nkgui::NkGuiKey::NK_GuiKey_Page_Down` | enum value |
| `nkgui::NkGuiKey::PageUp` | `nkgui::NkGuiKey::NK_GuiKey_Page_Up` | enum value |
| `nkgui::NkGuiKey::Period` | `nkgui::NkGuiKey::NK_GuiKey_Period` | enum value |
| `nkgui::NkGuiKey::Q` | `nkgui::NkGuiKey::NK_GuiKey_Q` | enum value |
| `nkgui::NkGuiKey::R` | `nkgui::NkGuiKey::NK_GuiKey_R` | enum value |
| `nkgui::NkGuiKey::RBracket` | `nkgui::NkGuiKey::NK_GuiKey_R_Bracket` | enum value |
| `nkgui::NkGuiKey::Right` | `nkgui::NkGuiKey::NK_GuiKey_Right` | enum value |
| `nkgui::NkGuiKey::S` | `nkgui::NkGuiKey::NK_GuiKey_S` | enum value |
| `nkgui::NkGuiKey::Slash` | `nkgui::NkGuiKey::NK_GuiKey_Slash` | enum value |
| `nkgui::NkGuiKey::Space` | `nkgui::NkGuiKey::NK_GuiKey_Space` | enum value |
| `nkgui::NkGuiKey::T` | `nkgui::NkGuiKey::NK_GuiKey_T` | enum value |
| `nkgui::NkGuiKey::Tab` | `nkgui::NkGuiKey::NK_GuiKey_Tab` | enum value |
| `nkgui::NkGuiKey::U` | `nkgui::NkGuiKey::NK_GuiKey_U` | enum value |
| `nkgui::NkGuiKey::Up` | `nkgui::NkGuiKey::NK_GuiKey_Up` | enum value |
| `nkgui::NkGuiKey::V` | `nkgui::NkGuiKey::NK_GuiKey_V` | enum value |
| `nkgui::NkGuiKey::W` | `nkgui::NkGuiKey::NK_GuiKey_W` | enum value |
| `nkgui::NkGuiKey::X` | `nkgui::NkGuiKey::NK_GuiKey_X` | enum value |
| `nkgui::NkGuiKey::Y` | `nkgui::NkGuiKey::NK_GuiKey_Y` | enum value |
| `nkgui::NkGuiKey::Z` | `nkgui::NkGuiKey::NK_GuiKey_Z` | enum value |
| `nkgui::NkGuiKeyMod::Alt` | `nkgui::NkGuiKeyMod::NK_GuiKeyMod_Alt` | enum value |
| `nkgui::NkGuiKeyMod::Ctrl` | `nkgui::NkGuiKeyMod::NK_GuiKeyMod_Ctrl` | enum value |
| `nkgui::NkGuiKeyMod::None` | `nkgui::NkGuiKeyMod::NK_GuiKeyMod_None` | enum value |
| `nkgui::NkGuiKeyMod::Shift` | `nkgui::NkGuiKeyMod::NK_GuiKeyMod_Shift` | enum value |
| `nkgui::NkGuiNature::BarreMenus` | `nkgui::NkGuiNature::NK_GuiNature_Menu_Bar` | enum value |
| `nkgui::NkGuiNature::Bouton` | `nkgui::NkGuiNature::NK_GuiNature_Button` | enum value |
| `nkgui::NkGuiNature::Case` | `nkgui::NkGuiNature::NK_GuiNature_Checkbox` | enum value |
| `nkgui::NkGuiNature::Champ` | `nkgui::NkGuiNature::NK_GuiNature_Field` | enum value |
| `nkgui::NkGuiNature::Count` | `nkgui::NkGuiNature::NK_GuiNature_Count` | enum value |
| `nkgui::NkGuiNature::Element` | `nkgui::NkGuiNature::NK_GuiNature_Element` | enum value |
| `nkgui::NkGuiNature::EntreeMenu` | `nkgui::NkGuiNature::NK_GuiNature_Menu_Entry` | enum value |
| `nkgui::NkGuiNature::Fenetre` | `nkgui::NkGuiNature::NK_GuiNature_Window` | enum value |
| `nkgui::NkGuiNature::Inconnu` | `nkgui::NkGuiNature::NK_GuiNature_Unknown` | enum value |
| `nkgui::NkGuiNature::Menu` | `nkgui::NkGuiNature::NK_GuiNature_Menu` | enum value |
| `nkgui::NkGuiNature::Mesure` | `nkgui::NkGuiNature::NK_GuiNature_Measure` | enum value |
| `nkgui::NkGuiNature::Onglet` | `nkgui::NkGuiNature::NK_GuiNature_Tab` | enum value |
| `nkgui::NkGuiNature::Panneau` | `nkgui::NkGuiNature::NK_GuiNature_Panel` | enum value |
| `nkgui::NkGuiNature::Region` | `nkgui::NkGuiNature::NK_GuiNature_Region` | enum value |
| `nkgui::NkGuiNature::Reglage` | `nkgui::NkGuiNature::NK_GuiNature_Setting` | enum value |
| `nkgui::NkGuiNature::Section` | `nkgui::NkGuiNature::NK_GuiNature_Section` | enum value |
| `nkgui::NkGuiNature::Separateur` | `nkgui::NkGuiNature::NK_GuiNature_Separator` | enum value |
| `nkgui::NkGuiNature::Texte` | `nkgui::NkGuiNature::NK_GuiNature_Text` | enum value |
| `nkgui::NkGuiNavDirection::Aucune` | `nkgui::NkGuiNavDirection::NK_GuiNavDirection_None` | enum value |
| `nkgui::NkGuiNavDirection::Bas` | `nkgui::NkGuiNavDirection::NK_GuiNavDirection_Down` | enum value |
| `nkgui::NkGuiNavDirection::Droite` | `nkgui::NkGuiNavDirection::NK_GuiNavDirection_Right` | enum value |
| `nkgui::NkGuiNavDirection::Gauche` | `nkgui::NkGuiNavDirection::NK_GuiNavDirection_Left` | enum value |
| `nkgui::NkGuiNavDirection::Haut` | `nkgui::NkGuiNavDirection::NK_GuiNavDirection_Up` | enum value |
| `nkgui::NkGuiRole::Aspect` | `nkgui::NkGuiRole::NK_GuiRole_Aspect` | enum value |
| `nkgui::NkGuiRole::Badge` | `nkgui::NkGuiRole::NK_GuiRole_Badge` | enum value |
| `nkgui::NkGuiRole::Button` | `nkgui::NkGuiRole::NK_GuiRole_Button` | enum value |
| `nkgui::NkGuiRole::Canvas` | `nkgui::NkGuiRole::NK_GuiRole_Canvas` | enum value |
| `nkgui::NkGuiRole::Center` | `nkgui::NkGuiRole::NK_GuiRole_Center` | enum value |
| `nkgui::NkGuiRole::Chart` | `nkgui::NkGuiRole::NK_GuiRole_Chart` | enum value |
| `nkgui::NkGuiRole::Checkbox` | `nkgui::NkGuiRole::NK_GuiRole_Checkbox` | enum value |
| `nkgui::NkGuiRole::ColorField` | `nkgui::NkGuiRole::NK_GuiRole_Color_Field` | enum value |
| `nkgui::NkGuiRole::ContextMenu` | `nkgui::NkGuiRole::NK_GuiRole_Context_Menu` | enum value |
| `nkgui::NkGuiRole::CurveField` | `nkgui::NkGuiRole::NK_GuiRole_Curve_Field` | enum value |
| `nkgui::NkGuiRole::DockSpace` | `nkgui::NkGuiRole::NK_GuiRole_Dock_Space` | enum value |
| `nkgui::NkGuiRole::Drag` | `nkgui::NkGuiRole::NK_GuiRole_Drag` | enum value |
| `nkgui::NkGuiRole::Dropdown` | `nkgui::NkGuiRole::NK_GuiRole_Dropdown` | enum value |
| `nkgui::NkGuiRole::Expander` | `nkgui::NkGuiRole::NK_GuiRole_Expander` | enum value |
| `nkgui::NkGuiRole::Flow` | `nkgui::NkGuiRole::NK_GuiRole_Flow` | enum value |
| `nkgui::NkGuiRole::Grid` | `nkgui::NkGuiRole::NK_GuiRole_Grid` | enum value |
| `nkgui::NkGuiRole::Group` | `nkgui::NkGuiRole::NK_GuiRole_Group` | enum value |
| `nkgui::NkGuiRole::HBox` | `nkgui::NkGuiRole::NK_GuiRole_H_Box` | enum value |
| `nkgui::NkGuiRole::Host` | `nkgui::NkGuiRole::NK_GuiRole_Host` | enum value |
| `nkgui::NkGuiRole::Image` | `nkgui::NkGuiRole::NK_GuiRole_Image` | enum value |
| `nkgui::NkGuiRole::ImageButton` | `nkgui::NkGuiRole::NK_GuiRole_Image_Button` | enum value |
| `nkgui::NkGuiRole::Inconnu` | `nkgui::NkGuiRole::NK_GuiRole_Unknown` | enum value |
| `nkgui::NkGuiRole::Item` | `nkgui::NkGuiRole::NK_GuiRole_Item` | enum value |
| `nkgui::NkGuiRole::KeyDiamond` | `nkgui::NkGuiRole::NK_GuiRole_Key_Diamond` | enum value |
| `nkgui::NkGuiRole::ListBox` | `nkgui::NkGuiRole::NK_GuiRole_List_Box` | enum value |
| `nkgui::NkGuiRole::Menu` | `nkgui::NkGuiRole::NK_GuiRole_Menu` | enum value |
| `nkgui::NkGuiRole::MenuBar` | `nkgui::NkGuiRole::NK_GuiRole_Menu_Bar` | enum value |
| `nkgui::NkGuiRole::MenuItem` | `nkgui::NkGuiRole::NK_GuiRole_Menu_Item` | enum value |
| `nkgui::NkGuiRole::NumberField` | `nkgui::NkGuiRole::NK_GuiRole_Number_Field` | enum value |
| `nkgui::NkGuiRole::Overlay` | `nkgui::NkGuiRole::NK_GuiRole_Overlay` | enum value |
| `nkgui::NkGuiRole::Padding` | `nkgui::NkGuiRole::NK_GuiRole_Padding` | enum value |
| `nkgui::NkGuiRole::Panel` | `nkgui::NkGuiRole::NK_GuiRole_Panel` | enum value |
| `nkgui::NkGuiRole::Progress` | `nkgui::NkGuiRole::NK_GuiRole_Progress` | enum value |
| `nkgui::NkGuiRole::RadioGroup` | `nkgui::NkGuiRole::NK_GuiRole_Radio_Group` | enum value |
| `nkgui::NkGuiRole::RepeatButton` | `nkgui::NkGuiRole::NK_GuiRole_Repeat_Button` | enum value |
| `nkgui::NkGuiRole::Scroll` | `nkgui::NkGuiRole::NK_GuiRole_Scroll` | enum value |
| `nkgui::NkGuiRole::Separator` | `nkgui::NkGuiRole::NK_GuiRole_Separator` | enum value |
| `nkgui::NkGuiRole::Slider` | `nkgui::NkGuiRole::NK_GuiRole_Slider` | enum value |
| `nkgui::NkGuiRole::Spacer` | `nkgui::NkGuiRole::NK_GuiRole_Spacer` | enum value |
| `nkgui::NkGuiRole::SplitButton` | `nkgui::NkGuiRole::NK_GuiRole_Split_Button` | enum value |
| `nkgui::NkGuiRole::Splitter` | `nkgui::NkGuiRole::NK_GuiRole_Splitter` | enum value |
| `nkgui::NkGuiRole::Stack` | `nkgui::NkGuiRole::NK_GuiRole_Stack` | enum value |
| `nkgui::NkGuiRole::Switch` | `nkgui::NkGuiRole::NK_GuiRole_Switch` | enum value |
| `nkgui::NkGuiRole::TabBar` | `nkgui::NkGuiRole::NK_GuiRole_Tab_Bar` | enum value |
| `nkgui::NkGuiRole::Table` | `nkgui::NkGuiRole::NK_GuiRole_Table` | enum value |
| `nkgui::NkGuiRole::Text` | `nkgui::NkGuiRole::NK_GuiRole_Text` | enum value |
| `nkgui::NkGuiRole::TextField` | `nkgui::NkGuiRole::NK_GuiRole_Text_Field` | enum value |
| `nkgui::NkGuiRole::Tile` | `nkgui::NkGuiRole::NK_GuiRole_Tile` | enum value |
| `nkgui::NkGuiRole::TimecodeField` | `nkgui::NkGuiRole::NK_GuiRole_Timecode_Field` | enum value |
| `nkgui::NkGuiRole::ToggleButton` | `nkgui::NkGuiRole::NK_GuiRole_Toggle_Button` | enum value |
| `nkgui::NkGuiRole::TokenField` | `nkgui::NkGuiRole::NK_GuiRole_Token_Field` | enum value |
| `nkgui::NkGuiRole::TreeItem` | `nkgui::NkGuiRole::NK_GuiRole_Tree_Item` | enum value |
| `nkgui::NkGuiRole::VBox` | `nkgui::NkGuiRole::NK_GuiRole_V_Box` | enum value |
| `nkgui::NkGuiRole::VectorField` | `nkgui::NkGuiRole::NK_GuiRole_Vector_Field` | enum value |
| `nkgui::NkGuiRole::Window` | `nkgui::NkGuiRole::NK_GuiRole_Window` | enum value |
| `nkgui::NkGuiSelectFlags::MultiSelect` | `nkgui::NkGuiSelectFlags::NK_GuiSelectFlags_Multi_Select` | enum value |
| `nkgui::NkGuiSelectFlags::None` | `nkgui::NkGuiSelectFlags::NK_GuiSelectFlags_None` | enum value |
| `nkgui::NkGuiStyleKind::Button` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Button` | enum value |
| `nkgui::NkGuiStyleKind::CheckMark` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Check_Mark` | enum value |
| `nkgui::NkGuiStyleKind::Count` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Count` | enum value |
| `nkgui::NkGuiStyleKind::DockTarget` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Dock_Target` | enum value |
| `nkgui::NkGuiStyleKind::FrameBg` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Frame_Bg` | enum value |
| `nkgui::NkGuiStyleKind::Header` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Header` | enum value |
| `nkgui::NkGuiStyleKind::Selectable` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Selectable` | enum value |
| `nkgui::NkGuiTableFlags::Borders` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Borders` | enum value |
| `nkgui::NkGuiTableFlags::Header` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Header` | enum value |
| `nkgui::NkGuiTableFlags::None` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_None` | enum value |
| `nkgui::NkGuiTableFlags::Resizable` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Resizable` | enum value |
| `nkgui::NkGuiTableFlags::ResizableOuter` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Resizable_Outer` | enum value |
| `nkgui::NkGuiTableFlags::RowBg` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Row_Bg` | enum value |
| `nkgui::NkGuiTableFlags::Sortable` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Sortable` | enum value |
| `nkgui::NkGuiTokenType::Color` | `nkgui::NkGuiTokenType::NK_GuiTokenType_Color` | enum value |
| `nkgui::NkGuiTokenType::Scalar` | `nkgui::NkGuiTokenType::NK_GuiTokenType_Scalar` | enum value |
| `nkgui::NkGuiValeur::Type::Booleen` | `nkgui::NkGuiValue::Type::NK_GuiValue_Boolean` | enum value |
| `nkgui::NkGuiValeur::Type::Jeton` | `nkgui::NkGuiValue::Type::NK_GuiValue_Token` | enum value |
| `nkgui::NkGuiValeur::Type::Nombre` | `nkgui::NkGuiValue::Type::NK_GuiValue_Number` | enum value |
| `nkgui::NkGuiVarianteTheme::Clair` | `nkgui::NkGuiThemeVariant::NK_GuiThemeVariant_Light` | enum value |
| `nkgui::NkGuiVarianteTheme::Sombre` | `nkgui::NkGuiThemeVariant::NK_GuiThemeVariant_Dark` | enum value |
| `nkgui::NkGuiWindowFlags::NoClose` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Close` | enum value |
| `nkgui::NkGuiWindowFlags::NoCollapse` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Collapse` | enum value |
| `nkgui::NkGuiWindowFlags::NoMove` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Move` | enum value |
| `nkgui::NkGuiWindowFlags::None` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_None` | enum value |
| `nkgui::NkGuiWindowFlags::NoResize` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Resize` | enum value |
| `nkgui::NkGuiWindowFlags::NoScrollbar` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Scrollbar` | enum value |
| `nkgui::NkGuiWindowFlags::NoTitleBar` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Title_Bar` | enum value |
| `nkgui::detail::NkGCatEntree` | `nkgui::detail::NkGCatEntry` | function |
| `nkgui::detail::NkGCatRemplirIntegres` | `nkgui::detail::NkGCatFillBuiltins` | function |
| `nkgui::detail::NkGCComportementsDe` | `nkgui::detail::NkGCBehaviorsOf` | function |
| `nkgui::detail::NkGCCorps` | `nkgui::detail::NkGCBody` | function |
| `nkgui::detail::NkGCCorpsMut` | `nkgui::detail::NkGCBodyMut` | function |
| `nkgui::detail::NkGCDansLaPile` | `nkgui::detail::NkGCInStack` | function |
| `nkgui::detail::NkGCDevelopperCorps` | `nkgui::detail::NkGCExpandBody` | function |
| `nkgui::detail::NkGCMotEgal` | `nkgui::detail::NkGCWordEqual` | function |
| `nkgui::detail::NkGCPoserId` | `nkgui::detail::NkGCSetId` | function |
| `nkgui::detail::NkGCPrefixerIds` | `nkgui::detail::NkGCPrefixIds` | function |
| `nkgui::detail::NkGCReecrireCorps` | `nkgui::detail::NkGCRewriteBody` | function |
| `nkgui::detail::NkGCReecrireReferences` | `nkgui::detail::NkGCRewriteReferences` | function |
| `nkgui::detail::NkGCRemplirSlots` | `nkgui::detail::NkGCFillSlots` | function |
| `nkgui::detail::NkGCSurcharger` | `nkgui::detail::NkGCOverride` | function |
| `nkgui::detail::NkGCTrouver` | `nkgui::detail::NkGCFind` | function |
| `nkgui::detail::NkGDCorps` | `nkgui::detail::NkGDBody` | function |
| `nkgui::detail::NkGDEspace` | `nkgui::detail::NkGDSpace` | function |
| `nkgui::detail::NkGDLireDock` | `nkgui::detail::NkGDReadDock` | function |
| `nkgui::detail::NkGDLirePlatform` | `nkgui::detail::NkGDReadPlatform` | function |
| `nkgui::detail::NkGDMotEgal` | `nkgui::detail::NkGDWordEqual` | function |
| `nkgui::detail::NkGDNombre` | `nkgui::detail::NkGDCount` | function |
| `nkgui::detail::NkGEMotEgal` | `nkgui::detail::NkGEWordEqual` | function |
| `nkgui::detail::NkGGChaine` | `nkgui::detail::NkGGString` | function |
| `nkgui::detail::NkGGCouper` | `nkgui::detail::NkGGCut` | function |
| `nkgui::detail::NkGGEntree` | `nkgui::detail::NkGGInput` | function |
| `nkgui::detail::NkGGEspace` | `nkgui::detail::NkGGSpace` | function |
| `nkgui::detail::NkGGEstPur` | `nkgui::detail::NkGGIsPure` | function |
| `nkgui::detail::NkGGMotEgal` | `nkgui::detail::NkGGWordEqual` | function |
| `nkgui::detail::NkGIconesRegistre` | `nkgui::detail::NkGIconRegistry` | function |
| `nkgui::detail::NkGICorpsMut` | `nkgui::detail::NkGIBodyMut` | function |
| `nkgui::detail::NkGIDansLaPile` | `nkgui::detail::NkGIInStack` | function |
| `nkgui::detail::NkGIDossierDe` | `nkgui::detail::NkGIFolderOf` | function |
| `nkgui::detail::NkGIJoindre` | `nkgui::detail::NkGIJoin` | function |
| `nkgui::detail::NkGIMotEgal` | `nkgui::detail::NkGIWordEqual` | function |
| `nkgui::detail::NkGIResoudre` | `nkgui::detail::NkGIResolve` | function |
| `nkgui::detail::NkGJCorps` | `nkgui::detail::NkGJBody` | function |
| `nkgui::detail::NkGJetonsRegistre` | `nkgui::detail::NkGTokenRegistry` | function |
| `nkgui::detail::NkGJMotEgal` | `nkgui::detail::NkGJWordEqual` | function |
| `nkgui::detail::NkGJTexteNu` | `nkgui::detail::NkGJBareText` | function |
| `nkgui::detail::NkGuiParcourirCommandes` | `nkgui::detail::NkGuiWalkCommands` | function |
| `nkgui::MenuBarOuvrirPuits` | `nkgui::MenuBarOpenSink` | function |
| `nkgui::NkCjkALaDemande` | `nkgui::NkCjkOnDemand` | function |
| `nkgui::NkEstIdeogramme` | `nkgui::NkIsIdeogram` | function |
| `nkgui::NkGBooleen` | `nkgui::NkGBoolean` | function |
| `nkgui::NkGCibleMutable` | `nkgui::NkGMutableTarget` | function |
| `nkgui::NkGCouper` | `nkgui::NkGCut` | function |
| `nkgui::NkGEstApparence` | `nkgui::NkGIsAppearance` | function |
| `nkgui::NkGLibelle` | `nkgui::NkGLabel` | function |
| `nkgui::NkGListeChaines` | `nkgui::NkGStringList` | function |
| `nkgui::NkGListeCompte` | `nkgui::NkGListCount` | function |
| `nkgui::NkGListeNombres` | `nkgui::NkGNumberList` | function |
| `nkgui::NkGMonteCorps` | `nkgui::NkGMountBody` | function |
| `nkgui::NkGMotEgal` | `nkgui::NkGWordEqual` | function |
| `nkgui::NkGNombre` | `nkgui::NkGCount` | function |
| `nkgui::NkGNombresDansLexeme` | `nkgui::NkGNumbersInLexeme` | function |
| `nkgui::NkGTexte` | `nkgui::NkGText` | function |
| `nkgui::NkGTexteStable` | `nkgui::NkGStableText` | function |
| `nkgui::NkGuiBandeFixeDebut` | `nkgui::NkGuiFixedBandStart` | function |
| `nkgui::NkGuiBandeFixeFin` | `nkgui::NkGuiFixedBandEnd` | function |
| `nkgui::NkGuiBasVisible` | `nkgui::NkGuiBottomVisible` | function |
| `nkgui::NkGuiBulleDecouper` | `nkgui::NkGuiBubbleSplit` | function |
| `nkgui::NkGuiBulleLargeurMax` | `nkgui::NkGuiBubbleMaxWidth` | function |
| `nkgui::NkGuiCatalogueAjouterGreffon` | `nkgui::NkGuiCatalogAddPlugin` | function |
| `nkgui::NkGuiCatalogueGlobal` | `nkgui::NkGuiGlobalCatalog` | function |
| `nkgui::NkGuiCatalogueVerifier` | `nkgui::NkGuiCatalogCheck` | function |
| `nkgui::NkGuiCercleSegs` | `nkgui::NkGuiCircleSegs` | function |
| `nkgui::NkGuiChargerSurcharges` | `nkgui::NkGuiLoadOverrides` | function |
| `nkgui::NkGuiChargeurImagePose` | `nkgui::NkGuiImageLoaderSet` | function |
| `nkgui::NkGuiCibleCompilee` | `nkgui::NkGuiCompiledTarget` | function |
| `nkgui::NkGuiCibleCourante` | `nkgui::NkGuiCurrentTarget` | function |
| `nkgui::NkGuiCibleDepuisNom` | `nkgui::NkGuiTargetFromName` | function |
| `nkgui::NkGuiCodeLangue` | `nkgui::NkGuiLanguageCode` | function |
| `nkgui::NkGuiCompilerGraphe` | `nkgui::NkGuiCompileGraph` | function |
| `nkgui::NkGuiCouleur` | `nkgui::NkGuiColor` | function |
| `nkgui::NkGuiCouleurDepuisLexeme` | `nkgui::NkGuiColorFromLexeme` | function |
| `nkgui::NkGuiDevelopperComposants` | `nkgui::NkGuiExpandComponents` | function |
| `nkgui::NkGuiDrapeau` | `nkgui::NkGuiFlag` | function |
| `nkgui::NkGuiEcouteursPoses` | `nkgui::NkGuiListenersSet` | function |
| `nkgui::NkGuiEnumererCommandes` | `nkgui::NkGuiEnumerateCommands` | function |
| `nkgui::NkGuiEstAbsolu` | `nkgui::NkGuiIsAbsolute` | function |
| `nkgui::NkGuiEtatDepuisLexeme` | `nkgui::NkGuiStateFromLexeme` | function |
| `nkgui::NkGuiEtatEstRepos` | `nkgui::NkGuiStateIsRest` | function |
| `nkgui::NkGuiEtatsTexte` | `nkgui::NkGuiStatesText` | function |
| `nkgui::NkGuiEvenementADesSources` | `nkgui::NkGuiEventHasSources` | function |
| `nkgui::NkGuiEvenementDepuisNom` | `nkgui::NkGuiEventFromName` | function |
| `nkgui::NkGuiFormaterCleCourbe` | `nkgui::NkGuiFormatCurveKey` | function |
| `nkgui::NkGuiFormeStable` | `nkgui::NkGuiStableShape` | function |
| `nkgui::NkGuiHachurer` | `nkgui::NkGuiHatch` | function |
| `nkgui::NkGuiIconesPosees` | `nkgui::NkGuiIconsSet` | function |
| `nkgui::NkGuiImagesOublier` | `nkgui::NkGuiImagesForget` | function |
| `nkgui::NkGuiImagesReleve` | `nkgui::NkGuiImagesSnapshot` | function |
| `nkgui::NkGuiImagesRemiseAZero` | `nkgui::NkGuiImagesResetToZero` | function |
| `nkgui::NkGuiIntrospectActif` | `nkgui::NkGuiIntrospectActive` | function |
| `nkgui::NkGuiIntrospectActiver` | `nkgui::NkGuiIntrospectEnable` | function |
| `nkgui::NkGuiIntrospectEcrire` | `nkgui::NkGuiIntrospectWrite` | function |
| `nkgui::NkGuiIntrospectTrouver` | `nkgui::NkGuiIntrospectFind` | function |
| `nkgui::NkGuiIntrospectTrouverCle` | `nkgui::NkGuiIntrospectFindKey` | function |
| `nkgui::NkGuiJetonsPoses` | `nkgui::NkGuiTokensSet` | function |
| `nkgui::NkGuiLangue` | `nkgui::NkGuiLanguage` | function |
| `nkgui::NkGuiLanguesReleve` | `nkgui::NkGuiLanguagesSnapshot` | function |
| `nkgui::NkGuiLanguesRemiseAZero` | `nkgui::NkGuiLanguagesResetToZero` | function |
| `nkgui::NkGuiLireApparenceRepos` | `nkgui::NkGuiReadRestAppearance` | function |
| `nkgui::NkGuiLireDispositions` | `nkgui::NkGuiReadLayouts` | function |
| `nkgui::NkGuiLirePlacement` | `nkgui::NkGuiReadPlacement` | function |
| `nkgui::NkGuiLireTailleRelative` | `nkgui::NkGuiReadRelativeSize` | function |
| `nkgui::NkGuiLireTheme` | `nkgui::NkGuiReadTheme` | function |
| `nkgui::NkGuiMenuBarPolitique` | `nkgui::NkGuiMenuBarPolicy` | function |
| `nkgui::NkGuiMonterPatron` | `nkgui::NkGuiMountPattern` | function |
| `nkgui::NkGuiMonteur::MonterDansTaille` | `nkgui::NkGuiBuilder::MountInSize` | function |
| `nkgui::NkGuiNatureNom` | `nkgui::NkGuiNatureName` | function |
| `nkgui::NkGuiNavAvancer` | `nkgui::NkGuiNavAdvance` | function |
| `nkgui::NkGuiNavDessiner` | `nkgui::NkGuiNavDraw` | function |
| `nkgui::NkGuiNavSourisBougee` | `nkgui::NkGuiNavMouseMoved` | function |
| `nkgui::NkGuiNomCible` | `nkgui::NkGuiTargetName` | function |
| `nkgui::NkGuiNomCote` | `nkgui::NkGuiSideName` | function |
| `nkgui::NkGuiNomDeFamille` | `nkgui::NkGuiFamilyName` | function |
| `nkgui::NkGuiNomEtat` | `nkgui::NkGuiStateName` | function |
| `nkgui::NkGuiNomEvenement` | `nkgui::NkGuiEventName` | function |
| `nkgui::NkGuiNomsLangues` | `nkgui::NkGuiLanguageNames` | function |
| `nkgui::NkGuiNoter` | `nkgui::NkGuiRecord` | function |
| `nkgui::NkGuiNoterMesure` | `nkgui::NkGuiRecordMeasure` | function |
| `nkgui::NkGuiOublierSurcharges` | `nkgui::NkGuiForgetOverrides` | function |
| `nkgui::NkGuiOublierTablesLangues` | `nkgui::NkGuiForgetLanguageTables` | function |
| `nkgui::NkGuiPeintureEffective` | `nkgui::NkGuiEffectivePaint` | function |
| `nkgui::NkGuiPolicesAppliquerDemandes` | `nkgui::NkGuiFontsApplyRequests` | function |
| `nkgui::NkGuiPolicesSignalerTexte` | `nkgui::NkGuiFontsReportText` | function |
| `nkgui::NkGuiPoserChargeurImage` | `nkgui::NkGuiSetImageLoader` | function |
| `nkgui::NkGuiPoserCible` | `nkgui::NkGuiSetTarget` | function |
| `nkgui::NkGuiPoserEcouteurs` | `nkgui::NkGuiSetListeners` | function |
| `nkgui::NkGuiPoserIcones` | `nkgui::NkGuiSetIcons` | function |
| `nkgui::NkGuiPoserJetons` | `nkgui::NkGuiSetTokens` | function |
| `nkgui::NkGuiPoserLangue` | `nkgui::NkGuiSetLanguage` | function |
| `nkgui::NkGuiPoserTableLangues` | `nkgui::NkGuiSetLanguageTable` | function |
| `nkgui::NkGuiRaccourciNormalise` | `nkgui::NkGuiNormalizedShortcut` | function |
| `nkgui::NkGuiRaccourciPeutPartir` | `nkgui::NkGuiShortcutCanFire` | function |
| `nkgui::NkGuiResoudreEtat` | `nkgui::NkGuiResolveState` | function |
| `nkgui::NkGuiResoudreImage` | `nkgui::NkGuiResolveImage` | function |
| `nkgui::NkGuiResoudreInclusions` | `nkgui::NkGuiResolveIncludes` | function |
| `nkgui::NkGuiRoleDepuisNom` | `nkgui::NkGuiRoleFromName` | function |
| `nkgui::NkGuiSondeBullesApresFin` | `nkgui::NkGuiBubbleProbeAfterEnd` | function |
| `nkgui::NkGuiSondeBullesAvantFin` | `nkgui::NkGuiBubbleProbeBeforeEnd` | function |
| `nkgui::NkGuiSondeBullesDebutImage` | `nkgui::NkGuiBubbleProbeFrameStart` | function |
| `nkgui::NkGuiSondeBullesEtat` | `nkgui::NkGuiBubbleProbeState` | function |
| `nkgui::NkGuiSondeBullesSouris` | `nkgui::NkGuiBubbleProbeMouse` | function |
| `nkgui::NkGuiSurcharger` | `nkgui::NkGuiOverride` | function |
| `nkgui::NkGuiTailleFluxIgnoree` | `nkgui::NkGuiFlowSizeIgnored` | function |
| `nkgui::NkGuiTexteLangue` | `nkgui::NkGuiLanguageText` | function |
| `nkgui::NkGuiTextUndoDe` | `nkgui::NkGuiTextUndoOf` | function |
| `nkgui::NkInscrireDifferee` | `nkgui::NkRegisterDeferred` | function |
| `nkgui::NkReglagesDeFace` | `nkgui::NkFaceSettings` | function |
| `nkgui::NkSetCjkALaDemande` | `nkgui::NkSetCjkOnDemand` | function |
| `nkgui::PoserDeuxChiffres` | `nkgui::PutTwoDigits` | function |
| `nkgui::TabBarOriente` | `nkgui::TabBarOriented` | function |
| `nkgui::detail::NkGCRenommage::Ajouter` | `nkgui::detail::NkGCRename::Add` | method |
| `nkgui::detail::NkGGGraphe::Broche` | `nkgui::detail::NkGGGraph::Pin` | method |
| `nkgui::detail::NkGGGraphe::FilDe` | `nkgui::detail::NkGGGraph::WireFrom` | method |
| `nkgui::detail::NkGGGraphe::FilVers` | `nkgui::detail::NkGGGraph::WireTo` | method |
| `nkgui::detail::NkGGGraphe::Trouver` | `nkgui::detail::NkGGGraph::Find` | method |
| `nkgui::detail::NkGGLecteur::Chaine` | `nkgui::detail::NkGGReader::String` | method |
| `nkgui::detail::NkGGLecteur::Fini` | `nkgui::detail::NkGGReader::Finished` | method |
| `nkgui::detail::NkGGLecteur::Identifiant` | `nkgui::detail::NkGGReader::Identifier` | method |
| `nkgui::detail::NkGGLecteur::Mot` | `nkgui::detail::NkGGReader::Word` | method |
| `nkgui::detail::NkGGLecteur::Regarder` | `nkgui::detail::NkGGReader::Look` | method |
| `nkgui::detail::NkGGLecteur::SauterEspaces` | `nkgui::detail::NkGGReader::SkipSpaces` | method |
| `nkgui::detail::NkGGLecteur::Valeur` | `nkgui::detail::NkGGReader::Value` | method |
| `nkgui::NkBandeDocument::Adopter` | `nkgui::NkDocumentBand::Adopt` | method |
| `nkgui::NkBandeDocument::Apres` | `nkgui::NkDocumentBand::After` | method |
| `nkgui::NkBandeDocument::ChargerDepuisFichier` | `nkgui::NkDocumentBand::LoadFromFile` | method |
| `nkgui::NkBandeDocument::Declencher` | `nkgui::NkDocumentBand::Trigger` | method |
| `nkgui::NkBandeDocument::ExecuterComportementsFiltres` | `nkgui::NkDocumentBand::RunFilteredBehaviors` | method |
| `nkgui::NkBandeDocument::Monter` | `nkgui::NkDocumentBand::Mount` | method |
| `nkgui::NkBandeDocument::MonterInterne` | `nkgui::NkDocumentBand::MountInternal` | method |
| `nkgui::NkBandeDocument::NkPrefixeRefus` | `nkgui::NkDocumentBand::NkRefusalPrefix` | method |
| `nkgui::NkBandeDocument::NoterLesChangements` | `nkgui::NkDocumentBand::NoteChanges` | method |
| `nkgui::NkBandeDocument::PeindreRefus` | `nkgui::NkDocumentBand::PaintRefusal` | method |
| `nkgui::NkBandeDocument::RemplirHote` | `nkgui::NkDocumentBand::FillHost` | method |
| `nkgui::NkBandeDocument::SurCallback` | `nkgui::NkDocumentBand::OnCallback` | method |
| `nkgui::NkGuiCatalogueRegistre::Ajouter` | `nkgui::NkGuiCatalogRegistry::Add` | method |
| `nkgui::NkGuiCatalogueRegistre::RetirerProvenance` | `nkgui::NkGuiCatalogRegistry::RemoveOrigin` | method |
| `nkgui::NkGuiCatalogueRegistre::Taille` | `nkgui::NkGuiCatalogRegistry::Size` | method |
| `nkgui::NkGuiCatalogueRegistre::Trouver` | `nkgui::NkGuiCatalogRegistry::Find` | method |
| `nkgui::NkGuiCatalogueRegistre::Vider` | `nkgui::NkGuiCatalogRegistry::Clear` | method |
| `nkgui::NkGuiContext::InputModale` | `nkgui::NkGuiContext::InputModal` | method |
| `nkgui::NkGuiContext::NoterFrappe` | `nkgui::NkGuiContext::NoteTyped` | method |
| `nkgui::NkGuiContext::PanneauAFocus` | `nkgui::NkGuiContext::FocusedPanel` | method |
| `nkgui::NkGuiContext::PanneauAuClavier` | `nkgui::NkGuiContext::KeyboardPanel` | method |
| `nkgui::NkGuiContext::PanneauCourant` | `nkgui::NkGuiContext::CurrentPanel` | method |
| `nkgui::NkGuiContext::PanneauDebut` | `nkgui::NkGuiContext::PanelStart` | method |
| `nkgui::NkGuiContext::PanneauFin` | `nkgui::NkGuiContext::PanelEnd` | method |
| `nkgui::NkGuiContext::PositionGeste` | `nkgui::NkGuiContext::PositionGesture` | method |
| `nkgui::NkGuiContext::SentinelleSouris` | `nkgui::NkGuiContext::MouseSentinel` | method |
| `nkgui::NkGuiContext::TexteEnFrappeHors` | `nkgui::NkGuiContext::TypedTextOutside` | method |
| `nkgui::NkGuiDrawList::AddConvexPolyLisse` | `nkgui::NkGuiDrawList::AddConvexPolySmooth` | method |
| `nkgui::NkGuiDrawList::AddPolylineLisse` | `nkgui::NkGuiDrawList::AddPolylineSmooth` | method |
| `nkgui::NkGuiDrawList::AddTextTourne` | `nkgui::NkGuiDrawList::AddTextRotated` | method |
| `nkgui::NkGuiDrawList::AddTextTransforme` | `nkgui::NkGuiDrawList::AddTextTransformed` | method |
| `nkgui::NkGuiDrawList::Tri` | `nkgui::NkGuiDrawList::Sort` | method |
| `nkgui::NkGuiDrawListRaster::Depaqueter` | `nkgui::NkGuiDrawListRaster::Unpack` | method |
| `nkgui::NkGuiDrawListRaster::Echantillon` | `nkgui::NkGuiDrawListRaster::Sample` | method |
| `nkgui::NkGuiDrawListRaster::Effacer` | `nkgui::NkGuiDrawListRaster::Erase` | method |
| `nkgui::NkGuiDrawListRaster::Hauteur` | `nkgui::NkGuiDrawListRaster::Height` | method |
| `nkgui::NkGuiDrawListRaster::HautGauche` | `nkgui::NkGuiDrawListRaster::TopLeft` | method |
| `nkgui::NkGuiDrawListRaster::Largeur` | `nkgui::NkGuiDrawListRaster::Width` | method |
| `nkgui::NkGuiDrawListRaster::Melanger` | `nkgui::NkGuiDrawListRaster::Blend` | method |
| `nkgui::NkGuiDrawListRaster::PoserTexture` | `nkgui::NkGuiDrawListRaster::SetTexture` | method |
| `nkgui::NkGuiDrawListRaster::Rasteriser` | `nkgui::NkGuiDrawListRaster::Rasterize` | method |
| `nkgui::NkGuiEcouteurs::ADesEcouteurs` | `nkgui::NkGuiListeners::HasListeners` | method |
| `nkgui::NkGuiEcouteurs::Brancher` | `nkgui::NkGuiListeners::Connect` | method |
| `nkgui::NkGuiEcouteurs::EtaitSurvole` | `nkgui::NkGuiListeners::WasHovered` | method |
| `nkgui::NkGuiEcouteurs::PoserSurvol` | `nkgui::NkGuiListeners::SetHover` | method |
| `nkgui::NkGuiEcouteurs::ReinitialiserCompteurs` | `nkgui::NkGuiListeners::ResetCounters` | method |
| `nkgui::NkGuiEcouteurs::Servir` | `nkgui::NkGuiListeners::Serve` | method |
| `nkgui::NkGuiEcouteurs::Vider` | `nkgui::NkGuiListeners::Clear` | method |
| `nkgui::NkGuiEvaluateur::Affectation` | `nkgui::NkGuiEvaluator::Assignment` | method |
| `nkgui::NkGuiEvaluateur::Appel` | `nkgui::NkGuiEvaluator::Call` | method |
| `nkgui::NkGuiEvaluateur::AppelerFonction` | `nkgui::NkGuiEvaluator::CallFunction` | method |
| `nkgui::NkGuiEvaluateur::Comparaison` | `nkgui::NkGuiEvaluator::Comparison` | method |
| `nkgui::NkGuiEvaluateur::ComparerEgalite` | `nkgui::NkGuiEvaluator::CompareEquality` | method |
| `nkgui::NkGuiEvaluateur::Contient` | `nkgui::NkGuiEvaluator::Contains` | method |
| `nkgui::NkGuiEvaluateur::Egalite` | `nkgui::NkGuiEvaluator::Equality` | method |
| `nkgui::NkGuiEvaluateur::EnFlottant` | `nkgui::NkGuiEvaluator::AsFloat` | method |
| `nkgui::NkGuiEvaluateur::EstChiffre` | `nkgui::NkGuiEvaluator::IsDigit` | method |
| `nkgui::NkGuiEvaluateur::EstFonction` | `nkgui::NkGuiEvaluator::IsFunction` | method |
| `nkgui::NkGuiEvaluateur::EstLettre` | `nkgui::NkGuiEvaluator::IsLetter` | method |
| `nkgui::NkGuiEvaluateur::EtLogique` | `nkgui::NkGuiEvaluator::LogicalAnd` | method |
| `nkgui::NkGuiEvaluateur::ExecuterBloc` | `nkgui::NkGuiEvaluator::RunBlock` | method |
| `nkgui::NkGuiEvaluateur::ExecuterDocument` | `nkgui::NkGuiEvaluator::RunDocument` | method |
| `nkgui::NkGuiEvaluateur::ExecuterSection` | `nkgui::NkGuiEvaluator::RunSection` | method |
| `nkgui::NkGuiEvaluateur::ExecuterTranche` | `nkgui::NkGuiEvaluator::RunSlice` | method |
| `nkgui::NkGuiEvaluateur::LireCorpsVerbatim` | `nkgui::NkGuiEvaluator::ReadBodyVerbatim` | method |
| `nkgui::NkGuiEvaluateur::LireListeTextuelle` | `nkgui::NkGuiEvaluator::ReadTextList` | method |
| `nkgui::NkGuiEvaluateur::LireReferenceWidget` | `nkgui::NkGuiEvaluator::ReadWidgetReference` | method |
| `nkgui::NkGuiEvaluateur::LireSuiteEtCorps` | `nkgui::NkGuiEvaluator::ReadNextAndBody` | method |
| `nkgui::NkGuiEvaluateur::Mot` | `nkgui::NkGuiEvaluator::Word` | method |
| `nkgui::NkGuiEvaluateur::NonLogique` | `nkgui::NkGuiEvaluator::LogicalNot` | method |
| `nkgui::NkGuiEvaluateur::OuLogique` | `nkgui::NkGuiEvaluator::LogicalOr` | method |
| `nkgui::NkGuiEvaluateur::PoserVar` | `nkgui::NkGuiEvaluator::SetVar` | method |
| `nkgui::NkGuiEvaluateur::PrecedentEstOperateur` | `nkgui::NkGuiEvaluator::PreviousIsOperator` | method |
| `nkgui::NkGuiEvaluateur::Primaire` | `nkgui::NkGuiEvaluator::Primary` | method |
| `nkgui::NkGuiEvaluateur::Produit` | `nkgui::NkGuiEvaluator::Produced` | method |
| `nkgui::NkGuiEvaluateur::Reinitialiser` | `nkgui::NkGuiEvaluator::Reset` | method |
| `nkgui::NkGuiEvaluateur::SauterBloc` | `nkgui::NkGuiEvaluator::SkipBlock` | method |
| `nkgui::NkGuiEvaluateur::SauterJusquAuBoutDeLInstruction` | `nkgui::NkGuiEvaluator::SkipToEndOfStatement` | method |
| `nkgui::NkGuiEvaluateur::Servir` | `nkgui::NkGuiEvaluator::Serve` | method |
| `nkgui::NkGuiEvaluateur::Somme` | `nkgui::NkGuiEvaluator::Sum` | method |
| `nkgui::NkGuiEvaluateur::TexteDe` | `nkgui::NkGuiEvaluator::TextOf` | method |
| `nkgui::NkGuiEvaluateur::VraiApresRefus` | `nkgui::NkGuiEvaluator::TrueAfterRefusal` | method |
| `nkgui::NkGuiExecution::Agir` | `nkgui::NkGuiExecution::Act` | method |
| `nkgui::NkGuiExecution::Apres` | `nkgui::NkGuiExecution::After` | method |
| `nkgui::NkGuiExecution::Avant` | `nkgui::NkGuiExecution::Before` | method |
| `nkgui::NkGuiExecution::Brancher` | `nkgui::NkGuiExecution::Connect` | method |
| `nkgui::NkGuiExecution::CopierTexte` | `nkgui::NkGuiExecution::CopyText` | method |
| `nkgui::NkGuiExecution::Debrancher` | `nkgui::NkGuiExecution::Disconnect` | method |
| `nkgui::NkGuiExecution::EstFocalise` | `nkgui::NkGuiExecution::IsFocused` | method |
| `nkgui::NkGuiExecution::ExecuterComportements` | `nkgui::NkGuiExecution::RunBehaviors` | method |
| `nkgui::NkGuiExecution::PeindreContourChamp` | `nkgui::NkGuiExecution::PaintFieldContour` | method |
| `nkgui::NkGuiExecution::PoserBouton` | `nkgui::NkGuiExecution::SetButton` | method |
| `nkgui::NkGuiExecution::PoserPointeur` | `nkgui::NkGuiExecution::SetPointer` | method |
| `nkgui::NkGuiExecution::PoserProprieteWidget` | `nkgui::NkGuiExecution::SetWidgetProperty` | method |
| `nkgui::NkGuiExecution::ReinitialiserCompteurs` | `nkgui::NkGuiExecution::ResetCounters` | method |
| `nkgui::NkGuiExecution::Resoudre` | `nkgui::NkGuiExecution::Resolve` | method |
| `nkgui::NkGuiExecution::RetirerFocus` | `nkgui::NkGuiExecution::RemoveFocus` | method |
| `nkgui::NkGuiExecution::ServicesHote::Servir` | `nkgui::NkGuiExecution::HostServices::Serve` | method |
| `nkgui::NkGuiInfosDoc::EtatsHorsRepos` | `nkgui::NkGuiInfosDoc::NonRestStates` | method |
| `nkgui::NkGuiInfosDoc::Lire` | `nkgui::NkGuiInfosDoc::Read` | method |
| `nkgui::NkGuiInfosDoc::LireApparences` | `nkgui::NkGuiInfosDoc::ReadAppearances` | method |
| `nkgui::NkGuiInfosDoc::LireCorps` | `nkgui::NkGuiInfosDoc::ReadBody` | method |
| `nkgui::NkGuiInfosDoc::LireEffets` | `nkgui::NkGuiInfosDoc::ReadEffects` | method |
| `nkgui::NkGuiInfosDoc::Taille` | `nkgui::NkGuiInfosDoc::Size` | method |
| `nkgui::NkGuiInfosDoc::Trouver` | `nkgui::NkGuiInfosDoc::Find` | method |
| `nkgui::NkGuiInfosDoc::TrouverMod` | `nkgui::NkGuiInfosDoc::FindMod` | method |
| `nkgui::NkGuiInput::RelacherBoutons` | `nkgui::NkGuiInput::ReleaseButtons` | method |
| `nkgui::NkGuiInput::ReserverMolette` | `nkgui::NkGuiInput::ReserveWheel` | method |
| `nkgui::NkGuiInput::ReserverSaisie` | `nkgui::NkGuiInput::ReserveInput` | method |
| `nkgui::NkGuiJournalEvenements::ADeclenche` | `nkgui::NkGuiEventLog::HasTriggered` | method |
| `nkgui::NkGuiJournalEvenements::Nombre` | `nkgui::NkGuiEventLog::Count` | method |
| `nkgui::NkGuiJournalEvenements::Noter` | `nkgui::NkGuiEventLog::Note` | method |
| `nkgui::NkGuiJournalEvenements::Vider` | `nkgui::NkGuiEventLog::Clear` | method |
| `nkgui::NkGuiMemoireValeurs::Confronter` | `nkgui::NkGuiValueMemory::Compare` | method |
| `nkgui::NkGuiMemoireValeurs::Copier` | `nkgui::NkGuiValueMemory::Copy` | method |
| `nkgui::NkGuiMemoireValeurs::MemeTexte` | `nkgui::NkGuiValueMemory::SameText` | method |
| `nkgui::NkGuiMemoireValeurs::Oublier` | `nkgui::NkGuiValueMemory::Forget` | method |
| `nkgui::NkGuiMemoireValeurs::Trouver` | `nkgui::NkGuiValueMemory::Find` | method |
| `nkgui::NkGuiModele::Ecritures` | `nkgui::NkGuiTemplate::Writes` | method |
| `nkgui::NkGuiModele::Existe` | `nkgui::NkGuiTemplate::Exists` | method |
| `nkgui::NkGuiModele::Lire` | `nkgui::NkGuiTemplate::Read` | method |
| `nkgui::NkGuiModele::Poser` | `nkgui::NkGuiTemplate::Set` | method |
| `nkgui::NkGuiModele::Taille` | `nkgui::NkGuiTemplate::Size` | method |
| `nkgui::NkGuiMonteEtat::Amarrage` | `nkgui::NkGuiMountState::Docking` | method |
| `nkgui::NkGuiMonteEtat::Declarer` | `nkgui::NkGuiMountState::Declare` | method |
| `nkgui::NkGuiMonteEtat::DispositionActive` | `nkgui::NkGuiMountState::ActiveLayout` | method |
| `nkgui::NkGuiMonteEtat::Taille` | `nkgui::NkGuiMountState::Size` | method |
| `nkgui::NkGuiMonteEtat::Trouver` | `nkgui::NkGuiMountState::Find` | method |
| `nkgui::NkGuiMonteHooks::Apres` | `nkgui::NkGuiMountHooks::After` | method |
| `nkgui::NkGuiMonteHooks::Avant` | `nkgui::NkGuiMountHooks::Before` | method |
| `nkgui::NkGuiMonteHooks::CourbeLiee` | `nkgui::NkGuiMountHooks::BoundCurve` | method |
| `nkgui::NkGuiMonteHooks::CourbeModifiee` | `nkgui::NkGuiMountHooks::ModifiedCurve` | method |
| `nkgui::NkGuiMonteHooks::MenuContextuelOuvre` | `nkgui::NkGuiMountHooks::ContextMenuOpen` | method |
| `nkgui::NkGuiMonteHooks::RemplirHote` | `nkgui::NkGuiMountHooks::FillHost` | method |
| `nkgui::NkGuiMonteHooks::RemplirToile` | `nkgui::NkGuiMountHooks::FillCanvas` | method |
| `nkgui::NkGuiMonteHooks::ZoneAncree` | `nkgui::NkGuiMountHooks::AnchoredZone` | method |
| `nkgui::NkGuiMonteRapport::NoterCouleurDemandee` | `nkgui::NkGuiMountReport::NoteRequestedColor` | method |
| `nkgui::NkGuiMonteur::BlocConsomme` | `nkgui::NkGuiBuilder::BlockConsumed` | method |
| `nkgui::NkGuiMonteur::CleEtat` | `nkgui::NkGuiBuilder::StateKey` | method |
| `nkgui::NkGuiMonteur::CompterApparences` | `nkgui::NkGuiBuilder::CountAppearances` | method |
| `nkgui::NkGuiMonteur::Copier` | `nkgui::NkGuiBuilder::Copy` | method |
| `nkgui::NkGuiMonteur::EtatEstRepos` | `nkgui::NkGuiBuilder::StateIsRest` | method |
| `nkgui::NkGuiMonteur::Exposer` | `nkgui::NkGuiBuilder::Expose` | method |
| `nkgui::NkGuiMonteur::LireVec2` | `nkgui::NkGuiBuilder::ReadVec2` | method |
| `nkgui::NkGuiMonteur::MarquerZoneVide` | `nkgui::NkGuiBuilder::MarkEmptyZone` | method |
| `nkgui::NkGuiMonteur::Monter` | `nkgui::NkGuiBuilder::Mount` | method |
| `nkgui::NkGuiMonteur::MonterBloc` | `nkgui::NkGuiBuilder::MountBlock` | method |
| `nkgui::NkGuiMonteur::MonterCorps` | `nkgui::NkGuiBuilder::MountBody` | method |
| `nkgui::NkGuiMonteur::MonterCorpsBorne` | `nkgui::NkGuiBuilder::MountClampedBody` | method |
| `nkgui::NkGuiMonteur::MonterGeometrie` | `nkgui::NkGuiBuilder::MountGeometry` | method |
| `nkgui::NkGuiMonteur::Noter` | `nkgui::NkGuiBuilder::Note` | method |
| `nkgui::NkGuiMonteur::PeindreGrille` | `nkgui::NkGuiBuilder::PaintGrid` | method |
| `nkgui::NkGuiMonteur::PeindreImage` | `nkgui::NkGuiBuilder::PaintImage` | method |
| `nkgui::NkGuiMonteur::PlacerParAmarrage` | `nkgui::NkGuiBuilder::PlaceByDocking` | method |
| `nkgui::NkGuiMonteur::Preparer` | `nkgui::NkGuiBuilder::Prepare` | method |
| `nkgui::NkGuiMonteur::PreparerCorps` | `nkgui::NkGuiBuilder::PrepareBody` | method |
| `nkgui::NkGuiMonteur::RegionCourante` | `nkgui::NkGuiBuilder::CurrentRegion` | method |
| `nkgui::NkGuiMonteur::TailleEnFlux` | `nkgui::NkGuiBuilder::FlowSize` | method |
| `nkgui::NkGuiPatrons::Taille` | `nkgui::NkGuiPatrons::Size` | method |
| `nkgui::NkGuiPatrons::Trouver` | `nkgui::NkGuiPatrons::Find` | method |
| `nkgui::NkGuiRappels::Brancher` | `nkgui::NkGuiCallbacks::Connect` | method |
| `nkgui::NkGuiRappels::BrancherSur` | `nkgui::NkGuiCallbacks::ConnectTo` | method |
| `nkgui::NkGuiRappels::Debrancher` | `nkgui::NkGuiCallbacks::Disconnect` | method |
| `nkgui::NkGuiRappels::EstBranche` | `nkgui::NkGuiCallbacks::IsConnected` | method |
| `nkgui::NkGuiRappels::MemeNom` | `nkgui::NkGuiCallbacks::SameName` | method |
| `nkgui::NkGuiRappels::NomA` | `nkgui::NkGuiCallbacks::NameA` | method |
| `nkgui::NkGuiRappels::Nombre` | `nkgui::NkGuiCallbacks::Count` | method |
| `nkgui::NkGuiRappels::Pont` | `nkgui::NkGuiCallbacks::Bridge` | method |
| `nkgui::NkGuiRappels::ReinitialiserCompteursAppel` | `nkgui::NkGuiCallbacks::ResetCallCounters` | method |
| `nkgui::NkGuiRappels::Servir` | `nkgui::NkGuiCallbacks::Serve` | method |
| `nkgui::NkGuiRappels::Vider` | `nkgui::NkGuiCallbacks::Clear` | method |
| `nkgui::NkGuiRapportComposants::Propre` | `nkgui::NkGuiComponentsReport::Own` | method |
| `nkgui::NkGuiRapportDispositions::Propre` | `nkgui::NkGuiLayoutsReport::Own` | method |
| `nkgui::NkGuiRapportGraphe::Propre` | `nkgui::NkGuiGraphReport::Own` | method |
| `nkgui::NkGuiRapportInclusions::Propre` | `nkgui::NkGuiIncludesReport::Own` | method |
| `nkgui::NkGuiRapportTheme::Propre` | `nkgui::NkGuiThemeReport::Own` | method |
| `nkgui::NkGuiRoleInfo::Famille` | `nkgui::NkGuiRoleInfo::Family` | method |
| `nkgui::NkGuiTableJetons::Ajouter` | `nkgui::NkGuiTokenTable::Add` | method |
| `nkgui::NkGuiTableJetons::MemeNom` | `nkgui::NkGuiTokenTable::SameName` | method |
| `nkgui::NkGuiTableJetons::Nombre` | `nkgui::NkGuiTokenTable::Count` | method |
| `nkgui::NkGuiTableJetons::PoserVariante` | `nkgui::NkGuiTokenTable::SetVariant` | method |
| `nkgui::NkGuiTableJetons::Resoudre` | `nkgui::NkGuiTokenTable::Resolve` | method |
| `nkgui::NkGuiTableJetons::Variante` | `nkgui::NkGuiTokenTable::Variant` | method |
| `nkgui::NkGuiTableJetons::Vider` | `nkgui::NkGuiTokenTable::Clear` | method |
| `nkgui::NkGuiTextUndo::Annuler` | `nkgui::NkGuiTextUndo::Cancel` | method |
| `nkgui::NkGuiTextUndo::Debut` | `nkgui::NkGuiTextUndo::Start` | method |
| `nkgui::NkGuiTextUndo::Fin` | `nkgui::NkGuiTextUndo::End` | method |
| `nkgui::NkGuiTextUndo::Muet` | `nkgui::NkGuiTextUndo::Muted` | method |
| `nkgui::NkGuiTextUndo::Refaire` | `nkgui::NkGuiTextUndo::Redo` | method |
| `nkgui::NkGuiValeur::DeBooleen` | `nkgui::NkGuiValue::FromBool` | method |
| `nkgui::NkGuiValeur::DeJeton` | `nkgui::NkGuiValue::FromToken` | method |
| `nkgui::NkGuiValeur::DeNombre` | `nkgui::NkGuiValue::FromNumber` | method |
| `nkgui::NkGuiValeur::EnBooleen` | `nkgui::NkGuiValue::AsBool` | method |
| `nkgui::NkGuiValeur::EnNombre` | `nkgui::NkGuiValue::AsNumber` | method |
| `nkgui::NkGuiValeurPatron::Booleen` | `nkgui::NkGuiPatternValue::Boolean` | method |
| `nkgui::NkGuiValeurPatron::Brut` | `nkgui::NkGuiPatternValue::Raw` | method |
| `nkgui::NkGuiValeurPatron::Texte` | `nkgui::NkGuiPatternValue::Text` | method |
| `nkgui::NkGuiVue::VersEcran` | `nkgui::NkGuiView::ToScreen` | method |
| `nkgui::NkGuiVue::VersMonde` | `nkgui::NkGuiView::ToWorld` | method |
| `nkgui::detail::NkGCDefinition::corps` | `nkgui::detail::NkGCDefinition::body` | field |
| `nkgui::detail::NkGCDefinition::nom` | `nkgui::detail::NkGCDefinition::name` | field |
| `nkgui::detail::NkGCRenommage::apres` | `nkgui::detail::NkGCRename::after` | field |
| `nkgui::detail::NkGCRenommage::avant` | `nkgui::detail::NkGCRename::before` | field |
| `nkgui::detail::NkGGBroche::nom` | `nkgui::detail::NkGGPin::name` | field |
| `nkgui::detail::NkGGBroche::valeur` | `nkgui::detail::NkGGPin::value` | field |
| `nkgui::detail::NkGGFil::deBroche` | `nkgui::detail::NkGGWire::ofPin` | field |
| `nkgui::detail::NkGGFil::deNoeud` | `nkgui::detail::NkGGWire::ofNode` | field |
| `nkgui::detail::NkGGFil::versBroche` | `nkgui::detail::NkGGWire::toPin` | field |
| `nkgui::detail::NkGGFil::versNoeud` | `nkgui::detail::NkGGWire::toNode` | field |
| `nkgui::detail::NkGGGraphe::fils` | `nkgui::detail::NkGGGraph::children` | field |
| `nkgui::detail::NkGGGraphe::noeuds` | `nkgui::detail::NkGGGraph::nodes` | field |
| `nkgui::detail::NkGGNoeud::broches` | `nkgui::detail::NkGGNode::pins` | field |
| `nkgui::detail::NkGGNoeud::enCours` | `nkgui::detail::NkGGNode::inProgress` | field |
| `nkgui::detail::NkGGNoeud::nom` | `nkgui::detail::NkGGNode::name` | field |
| `nkgui::NkActionNommee::nom` | `nkgui::NkNamedAction::name` | field |
| `nkgui::NkBandeDocument::actionsInconnues` | `nkgui::NkDocumentBand::unknownActions` | field |
| `nkgui::NkBandeDocument::actionsTirees` | `nkgui::NkDocumentBand::dashedActions` | field |
| `nkgui::NkBandeDocument::boutons` | `nkgui::NkDocumentBand::buttons` | field |
| `nkgui::NkBandeDocument::chemin` | `nkgui::NkDocumentBand::path` | field |
| `nkgui::NkBandeDocument::composants` | `nkgui::NkDocumentBand::components` | field |
| `nkgui::NkBandeDocument::etat` | `nkgui::NkDocumentBand::state` | field |
| `nkgui::NkBandeDocument::evenements` | `nkgui::NkDocumentBand::events` | field |
| `nkgui::NkBandeDocument::inclusions` | `nkgui::NkDocumentBand::includes` | field |
| `nkgui::NkBandeDocument::memoire` | `nkgui::NkDocumentBand::memory` | field |
| `nkgui::NkBandeDocument::refus` | `nkgui::NkDocumentBand::refusal` | field |
| `nkgui::NkBandeDocument::zonesRemplies` | `nkgui::NkDocumentBand::filledZones` | field |
| `nkgui::NkGuiAmarrage::cote` | `nkgui::NkGuiDocking::side` | field |
| `nkgui::NkGuiAmarrage::panneau` | `nkgui::NkGuiDocking::panel` | field |
| `nkgui::NkGuiApparenceRepos::aFond` | `nkgui::NkGuiRestAppearance::aBackground` | field |
| `nkgui::NkGuiApparenceRepos::aHachures` | `nkgui::NkGuiRestAppearance::aHatches` | field |
| `nkgui::NkGuiApparenceRepos::fond` | `nkgui::NkGuiRestAppearance::background` | field |
| `nkgui::NkGuiApparenceRepos::rayon` | `nkgui::NkGuiRestAppearance::radius` | field |
| `nkgui::NkGuiAppelCallback::comportement` | `nkgui::NkGuiCallCallback::behavior` | field |
| `nkgui::NkGuiAppelCallback::nom` | `nkgui::NkGuiCallCallback::name` | field |
| `nkgui::NkGuiCatalogueRapport::apportees` | `nkgui::NkGuiCatalogReport::brought` | field |
| `nkgui::NkGuiCatalogueRapport::entrees` | `nkgui::NkGuiCatalogReport::entries` | field |
| `nkgui::NkGuiCatalogueRapport::heritagesOrphelins` | `nkgui::NkGuiCatalogReport::orphanInheritances` | field |
| `nkgui::NkGuiCatalogueRapport::integrees` | `nkgui::NkGuiCatalogReport::builtin` | field |
| `nkgui::NkGuiCatalogueRapport::nomsInconnus` | `nkgui::NkGuiCatalogReport::unknownNames` | field |
| `nkgui::NkGuiCatalogueRapport::premierNomInconnu` | `nkgui::NkGuiCatalogReport::firstUnknownName` | field |
| `nkgui::NkGuiCatalogueRapport::premierRoleSansEntree` | `nkgui::NkGuiCatalogReport::firstRoleWithoutEntry` | field |
| `nkgui::NkGuiCatalogueRapport::rolesSansEntree` | `nkgui::NkGuiCatalogReport::rolesWithoutEntry` | field |
| `nkgui::NkGuiCatalogueRegistre::mEntrees` | `nkgui::NkGuiCatalogRegistry::mEntries` | field |
| `nkgui::NkGuiChildFrame::bandeHaute` | `nkgui::NkGuiChildFrame::highBand` | field |
| `nkgui::NkGuiChildFrame::bandeMarge` | `nkgui::NkGuiChildFrame::bandMargin` | field |
| `nkgui::NkGuiChildFrame::sansBarre` | `nkgui::NkGuiChildFrame::noBar` | field |
| `nkgui::NkGuiCommandeDite::libelle` | `nkgui::NkGuiNamedCommand::label` | field |
| `nkgui::NkGuiCommandeDite::raccourci` | `nkgui::NkGuiNamedCommand::shortcut` | field |
| `nkgui::NkGuiCommandesRapport::grisees` | `nkgui::NkGuiCommandsReport::greyed` | field |
| `nkgui::NkGuiCommandesRapport::nonServies` | `nkgui::NkGuiCommandsReport::unserved` | field |
| `nkgui::NkGuiCommandesRapport::premierRejete` | `nkgui::NkGuiCommandsReport::firstRejected` | field |
| `nkgui::NkGuiCommandesRapport::raccourcisLies` | `nkgui::NkGuiCommandsReport::boundShortcuts` | field |
| `nkgui::NkGuiCommandesRapport::raccourcisNonLies` | `nkgui::NkGuiCommandsReport::unboundShortcuts` | field |
| `nkgui::NkGuiCommandesRapport::raccourcisRejetes` | `nkgui::NkGuiCommandsReport::rejectedShortcuts` | field |
| `nkgui::NkGuiCommandesRapport::retenues` | `nkgui::NkGuiCommandsReport::kept` | field |
| `nkgui::NkGuiCommandesRapport::vues` | `nkgui::NkGuiCommandsReport::views` | field |
| `nkgui::NkGuiCondition::desactive` | `nkgui::NkGuiCondition::disabled` | field |
| `nkgui::NkGuiCondition::enfonce` | `nkgui::NkGuiCondition::pressed` | field |
| `nkgui::NkGuiCondition::focusClavier` | `nkgui::NkGuiCondition::keyboardFocus` | field |
| `nkgui::NkGuiCondition::survole` | `nkgui::NkGuiCondition::hovered` | field |
| `nkgui::NkGuiContext::champPanneau` | `nkgui::NkGuiContext::fieldPanel` | field |
| `nkgui::NkGuiContext::champPanneauId` | `nkgui::NkGuiContext::fieldPanelId` | field |
| `nkgui::NkGuiContext::dlDessusPanneaux` | `nkgui::NkGuiContext::dlOverPanels` | field |
| `nkgui::NkGuiContext::dockFond` | `nkgui::NkGuiContext::dockBackground` | field |
| `nkgui::NkGuiContext::dockIlotRayon` | `nkgui::NkGuiContext::dockIslandRadius` | field |
| `nkgui::NkGuiContext::dockSeparateurVisible` | `nkgui::NkGuiContext::dockSeparatorVisible` | field |
| `nkgui::NkGuiContext::frappeCount` | `nkgui::NkGuiContext::typedCount` | field |
| `nkgui::NkGuiContext::frappeCountNew` | `nkgui::NkGuiContext::typedCountNew` | field |
| `nkgui::NkGuiContext::frappePanneaux` | `nkgui::NkGuiContext::typedPanels` | field |
| `nkgui::NkGuiContext::frappePanneauxNew` | `nkgui::NkGuiContext::typedPanelsNew` | field |
| `nkgui::NkGuiContext::inputModale` | `nkgui::NkGuiContext::inputModal` | field |
| `nkgui::NkGuiContext::inputModaleValide` | `nkgui::NkGuiContext::inputModalValid` | field |
| `nkgui::NkGuiContext::menuBarDebordCompte` | `nkgui::NkGuiContext::menuBarOverflowCount` | field |
| `nkgui::NkGuiContext::menuBarDeborde` | `nkgui::NkGuiContext::menuBarOverflows` | field |
| `nkgui::NkGuiContext::menuBarDebordId` | `nkgui::NkGuiContext::menuBarOverflowId` | field |
| `nkgui::NkGuiContext::menuBarDebordOuvert` | `nkgui::NkGuiContext::menuBarOverflowOpen` | field |
| `nkgui::NkGuiContext::menuBarLargeurs` | `nkgui::NkGuiContext::menuBarWidths` | field |
| `nkgui::NkGuiContext::menuBarLimite` | `nkgui::NkGuiContext::menuBarLimit` | field |
| `nkgui::NkGuiContext::menuBarMaxTitres` | `nkgui::NkGuiContext::menuBarMaxTitles` | field |
| `nkgui::NkGuiContext::menuBarNbTitres` | `nkgui::NkGuiContext::menuBarTitleCount` | field |
| `nkgui::NkGuiContext::menuBarOuverte` | `nkgui::NkGuiContext::menuBarOpen` | field |
| `nkgui::NkGuiContext::menuBarTitresPoses` | `nkgui::NkGuiContext::menuBarPlacedTitles` | field |
| `nkgui::NkGuiContext::menuBarTraitBas` | `nkgui::NkGuiContext::menuBarBottomLine` | field |
| `nkgui::NkGuiContext::menuDernierItem` | `nkgui::NkGuiContext::menuLastItem` | field |
| `nkgui::NkGuiContext::mouseValide` | `nkgui::NkGuiContext::mouseValid` | field |
| `nkgui::NkGuiContext::panneauChampDebut` | `nkgui::NkGuiContext::panelFieldStart` | field |
| `nkgui::NkGuiContext::panneauClic` | `nkgui::NkGuiContext::panelClick` | field |
| `nkgui::NkGuiContext::panneauClicNeutre` | `nkgui::NkGuiContext::panelNeutralClick` | field |
| `nkgui::NkGuiContext::panneauFocus` | `nkgui::NkGuiContext::panelFocus` | field |
| `nkgui::NkGuiContext::panneauPile` | `nkgui::NkGuiContext::panelStack` | field |
| `nkgui::NkGuiContext::panneauProfondeur` | `nkgui::NkGuiContext::panelDepth` | field |
| `nkgui::NkGuiContext::panneauReclame` | `nkgui::NkGuiContext::panelClaimed` | field |
| `nkgui::NkGuiContext::popupPlanDebut` | `nkgui::NkGuiContext::popupPlanStart` | field |
| `nkgui::NkGuiContext::popupPlanFin` | `nkgui::NkGuiContext::popupPlanEnd` | field |
| `nkgui::NkGuiContext::popupPlanOuvert` | `nkgui::NkGuiContext::popupPlanOpen` | field |
| `nkgui::NkGuiContext::popupsAuPremierPlan` | `nkgui::NkGuiContext::popupsInForeground` | field |
| `nkgui::NkGuiContext::tooltipTexte` | `nkgui::NkGuiContext::tooltipText` | field |
| `nkgui::NkGuiDemande::cible` | `nkgui::NkGuiRequest::target` | field |
| `nkgui::NkGuiDemande::corps` | `nkgui::NkGuiRequest::body` | field |
| `nkgui::NkGuiDemande::delai` | `nkgui::NkGuiRequest::delay` | field |
| `nkgui::NkGuiDemande::propriete` | `nkgui::NkGuiRequest::property` | field |
| `nkgui::NkGuiDemande::quoi` | `nkgui::NkGuiRequest::what` | field |
| `nkgui::NkGuiDemande::raison` | `nkgui::NkGuiRequest::reason` | field |
| `nkgui::NkGuiDemande::valeur` | `nkgui::NkGuiRequest::value` | field |
| `nkgui::NkGuiDisposition::amarrages` | `nkgui::NkGuiLayoutRule::dockings` | field |
| `nkgui::NkGuiDisposition::cible` | `nkgui::NkGuiLayoutRule::target` | field |
| `nkgui::NkGuiDisposition::nom` | `nkgui::NkGuiLayoutRule::name` | field |
| `nkgui::NkGuiDrawList::traitsLisses` | `nkgui::NkGuiDrawList::smoothLines` | field |
| `nkgui::NkGuiEcouteurs::dernierRefuse` | `nkgui::NkGuiListeners::lastRejected` | field |
| `nkgui::NkGuiEcouteurs::dernierSansDestinataire` | `nkgui::NkGuiListeners::lastWithoutRecipient` | field |
| `nkgui::NkGuiEcouteurs::Entree::nom` | `nkgui::NkGuiListeners::Input::name` | field |
| `nkgui::NkGuiEcouteurs::Entree::survolePrec` | `nkgui::NkGuiListeners::Input::prevHovered` | field |
| `nkgui::NkGuiEcouteurs::refuses` | `nkgui::NkGuiListeners::rejected` | field |
| `nkgui::NkGuiEcouteurs::remplaces` | `nkgui::NkGuiListeners::replaced` | field |
| `nkgui::NkGuiEcouteurs::sansDestinataire` | `nkgui::NkGuiListeners::noRecipient` | field |
| `nkgui::NkGuiEcouteurs::servis` | `nkgui::NkGuiListeners::served` | field |
| `nkgui::NkGuiEcouteurs::traites` | `nkgui::NkGuiListeners::handled` | field |
| `nkgui::NkGuiEvaluateur::agir` | `nkgui::NkGuiEvaluator::act` | field |
| `nkgui::NkGuiEvaluateur::agirUser` | `nkgui::NkGuiEvaluator::actUser` | field |
| `nkgui::NkGuiEvaluateur::appels` | `nkgui::NkGuiEvaluator::calls` | field |
| `nkgui::NkGuiEvaluateur::mComportement` | `nkgui::NkGuiEvaluator::mBehavior` | field |
| `nkgui::NkGuiEvaluateur::rappel` | `nkgui::NkGuiEvaluator::callback` | field |
| `nkgui::NkGuiEvaluateur::rappelUser` | `nkgui::NkGuiEvaluator::callbackUser` | field |
| `nkgui::NkGuiEvaluateur::rapport` | `nkgui::NkGuiEvaluator::report` | field |
| `nkgui::NkGuiEvaluateur::resolveur` | `nkgui::NkGuiEvaluator::resolver` | field |
| `nkgui::NkGuiEvaluateur::resolveurUser` | `nkgui::NkGuiEvaluator::resolverUser` | field |
| `nkgui::NkGuiEvaluateur::Var::nom` | `nkgui::NkGuiEvaluator::Var::name` | field |
| `nkgui::NkGuiEvtDetail::axeManette` | `nkgui::NkGuiEvtDetail::gamepadAxis` | field |
| `nkgui::NkGuiEvtDetail::bouton` | `nkgui::NkGuiEvtDetail::button` | field |
| `nkgui::NkGuiEvtDetail::boutonManette` | `nkgui::NkGuiEvtDetail::gamepadButton` | field |
| `nkgui::NkGuiEvtDetail::customNom` | `nkgui::NkGuiEvtDetail::customName` | field |
| `nkgui::NkGuiEvtDetail::ecran` | `nkgui::NkGuiEvtDetail::screen` | field |
| `nkgui::NkGuiEvtDetail::maj` | `nkgui::NkGuiEvtDetail::shift` | field |
| `nkgui::NkGuiEvtDetail::manette` | `nkgui::NkGuiEvtDetail::gamepad` | field |
| `nkgui::NkGuiEvtDetail::pointeur` | `nkgui::NkGuiEvtDetail::pointer` | field |
| `nkgui::NkGuiEvtDetail::pointeurId` | `nkgui::NkGuiEvtDetail::pointerId` | field |
| `nkgui::NkGuiEvtDetail::pression` | `nkgui::NkGuiEvtDetail::pressure` | field |
| `nkgui::NkGuiEvtDetail::survole` | `nkgui::NkGuiEvtDetail::hovered` | field |
| `nkgui::NkGuiEvtDetail::taille` | `nkgui::NkGuiEvtDetail::size` | field |
| `nkgui::NkGuiEvtDetail::touche` | `nkgui::NkGuiEvtDetail::key` | field |
| `nkgui::NkGuiEvtDetail::valeurAxe` | `nkgui::NkGuiEvtDetail::axisValue` | field |
| `nkgui::NkGuiExecution::etat` | `nkgui::NkGuiExecution::state` | field |
| `nkgui::NkGuiExecution::laissesAuTheme` | `nkgui::NkGuiExecution::leftToTheme` | field |
| `nkgui::NkGuiExecution::mCourant` | `nkgui::NkGuiExecution::mCurrent` | field |
| `nkgui::NkGuiExecution::mDesactivePousse` | `nkgui::NkGuiExecution::mDisabledPushed` | field |
| `nkgui::NkGuiExecution::mFocusClavier` | `nkgui::NkGuiExecution::mKeyboardFocus` | field |
| `nkgui::NkGuiExecution::modele` | `nkgui::NkGuiExecution::templateDoc` | field |
| `nkgui::NkGuiExecution::peints` | `nkgui::NkGuiExecution::painted` | field |
| `nkgui::NkGuiExecution::peintsParEtat` | `nkgui::NkGuiExecution::paintedByState` | field |
| `nkgui::NkGuiFont::calageHampes` | `nkgui::NkGuiFont::stemAlignment` | field |
| `nkgui::NkGuiFont::calageVertical` | `nkgui::NkGuiFont::verticalAlignment` | field |
| `nkgui::NkGuiFont::cheminCharge` | `nkgui::NkGuiFont::pathLoaded` | field |
| `nkgui::NkGuiFont::cjkCharge` | `nkgui::NkGuiFont::cjkLoaded` | field |
| `nkgui::NkGuiFont::cjkDemande` | `nkgui::NkGuiFont::cjkRequest` | field |
| `nkgui::NkGuiFont::contrasteCouverture` | `nkgui::NkGuiFont::coverageContrast` | field |
| `nkgui::NkGuiFont::depuisFichier` | `nkgui::NkGuiFont::fromFile` | field |
| `nkgui::NkGuiFont::gammaCouverture` | `nkgui::NkGuiFont::coverageGamma` | field |
| `nkgui::NkGuiFont::idCharge` | `nkgui::NkGuiFont::idLoaded` | field |
| `nkgui::NkGuiFont::nette` | `nkgui::NkGuiFont::sharp` | field |
| `nkgui::NkGuiFont::plages` | `nkgui::NkGuiFont::ranges` | field |
| `nkgui::NkGuiFont::replisExternes` | `nkgui::NkGuiFont::externalFallbacks` | field |
| `nkgui::NkGuiFont::sousPixel` | `nkgui::NkGuiFont::subPixel` | field |
| `nkgui::NkGuiFont::tailleChargee` | `nkgui::NkGuiFont::sizeLoaded` | field |
| `nkgui::NkGuiIconSet::mContours` | `nkgui::NkGuiIconSet::mOutlines` | field |
| `nkgui::NkGuiImagesRapport::demandees` | `nkgui::NkGuiImagesReport::requested` | field |
| `nkgui::NkGuiImagesRapport::duCache` | `nkgui::NkGuiImagesReport::fromCache` | field |
| `nkgui::NkGuiImagesRapport::introuvables` | `nkgui::NkGuiImagesReport::missing` | field |
| `nkgui::NkGuiImagesRapport::premiereIntrouvable` | `nkgui::NkGuiImagesReport::firstMissing` | field |
| `nkgui::NkGuiImagesRapport::sansChargeur` | `nkgui::NkGuiImagesReport::noLoader` | field |
| `nkgui::NkGuiImagesRapport::servies` | `nkgui::NkGuiImagesReport::served` | field |
| `nkgui::NkGuiInfoWidget::actif` | `nkgui::NkGuiInfoWidget::active` | field |
| `nkgui::NkGuiInfoWidget::cle` | `nkgui::NkGuiInfoWidget::key` | field |
| `nkgui::NkGuiInfoWidget::etats` | `nkgui::NkGuiInfoWidget::states` | field |
| `nkgui::NkGuiInput::clicsComprimes` | `nkgui::NkGuiInput::compressedClicks` | field |
| `nkgui::NkGuiInput::fileBoutons` | `nkgui::NkGuiInput::fileButtons` | field |
| `nkgui::NkGuiInput::fileBoutonsN` | `nkgui::NkGuiInput::fileButtonsN` | field |
| `nkgui::NkGuiInput::moletteReservee` | `nkgui::NkGuiInput::wheelIsReserved` | field |
| `nkgui::NkGuiInput::mousePosPrec` | `nkgui::NkGuiInput::mousePosPrev` | field |
| `nkgui::NkGuiInput::NkGuiBoutonEv::attendu` | `nkgui::NkGuiInput::NkGuiButtonEv::expected` | field |
| `nkgui::NkGuiInput::NkGuiBoutonEv::bas` | `nkgui::NkGuiInput::NkGuiButtonEv::bottom` | field |
| `nkgui::NkGuiInput::NkGuiBoutonEv::bouton` | `nkgui::NkGuiInput::NkGuiButtonEv::button` | field |
| `nkgui::NkGuiInput::posBrute` | `nkgui::NkGuiInput::posRaw` | field |
| `nkgui::NkGuiInput::posForcee` | `nkgui::NkGuiInput::posForced` | field |
| `nkgui::NkGuiInput::posForceeA` | `nkgui::NkGuiInput::posForcedA` | field |
| `nkgui::NkGuiInput::posPrecValide` | `nkgui::NkGuiInput::prevPosValid` | field |
| `nkgui::NkGuiInput::saisieReservee` | `nkgui::NkGuiInput::inputReserved` | field |
| `nkgui::NkGuiInput::saisieReserveePrec` | `nkgui::NkGuiInput::inputReservedPrev` | field |
| `nkgui::NkGuiIntrospect::actif` | `nkgui::NkGuiIntrospect::active` | field |
| `nkgui::NkGuiIntrospect::perdues` | `nkgui::NkGuiIntrospect::lost` | field |
| `nkgui::NkGuiJeton::aClair` | `nkgui::NkGuiToken::aLight` | field |
| `nkgui::NkGuiJeton::aSombre` | `nkgui::NkGuiToken::aDark` | field |
| `nkgui::NkGuiJeton::clair` | `nkgui::NkGuiToken::light` | field |
| `nkgui::NkGuiJeton::nom` | `nkgui::NkGuiToken::name` | field |
| `nkgui::NkGuiJeton::sens` | `nkgui::NkGuiToken::direction` | field |
| `nkgui::NkGuiJeton::sombre` | `nkgui::NkGuiToken::dark` | field |
| `nkgui::NkGuiJournalEvenements::Fait::qui` | `nkgui::NkGuiEventLog::Done::who` | field |
| `nkgui::NkGuiJournalEvenements::Fait::quoi` | `nkgui::NkGuiEventLog::Done::what` | field |
| `nkgui::NkGuiJournalEvenements::mFaits` | `nkgui::NkGuiEventLog::mDone` | field |
| `nkgui::NkGuiLanguesRapport::demandes` | `nkgui::NkGuiLanguagesReport::requests` | field |
| `nkgui::NkGuiLanguesRapport::derniereSansTraduction` | `nkgui::NkGuiLanguagesReport::lastWithoutTranslation` | field |
| `nkgui::NkGuiLanguesRapport::entrees` | `nkgui::NkGuiLanguagesReport::entries` | field |
| `nkgui::NkGuiLanguesRapport::repliAnglais` | `nkgui::NkGuiLanguagesReport::englishFallback` | field |
| `nkgui::NkGuiLanguesRapport::repliCle` | `nkgui::NkGuiLanguagesReport::keyFallback` | field |
| `nkgui::NkGuiLanguesRapport::serviesParSurcharge` | `nkgui::NkGuiLanguagesReport::servedByOverride` | field |
| `nkgui::NkGuiLanguesRapport::serviesParTable` | `nkgui::NkGuiLanguagesReport::servedByTable` | field |
| `nkgui::NkGuiMemoireValeurs::Valeur::cle` | `nkgui::NkGuiValueMemory::Value::key` | field |
| `nkgui::NkGuiMemoireValeurs::Valeur::texte` | `nkgui::NkGuiValueMemory::Value::text` | field |
| `nkgui::NkGuiMemoireValeurs::Valeur::vue` | `nkgui::NkGuiValueMemory::Value::view` | field |
| `nkgui::NkGuiMenuStyle::actif` | `nkgui::NkGuiMenuStyle::active` | field |
| `nkgui::NkGuiMenuStyle::colonne` | `nkgui::NkGuiMenuStyle::column` | field |
| `nkgui::NkGuiMenuStyle::colonneEnCours` | `nkgui::NkGuiMenuStyle::currentColumn` | field |
| `nkgui::NkGuiMenuStyle::ecart` | `nkgui::NkGuiMenuStyle::gap` | field |
| `nkgui::NkGuiMenuStyle::fond` | `nkgui::NkGuiMenuStyle::background` | field |
| `nkgui::NkGuiMenuStyle::grise` | `nkgui::NkGuiMenuStyle::greyed` | field |
| `nkgui::NkGuiMenuStyle::hauteur` | `nkgui::NkGuiMenuStyle::height` | field |
| `nkgui::NkGuiMenuStyle::icone` | `nkgui::NkGuiMenuStyle::icon` | field |
| `nkgui::NkGuiMenuStyle::iconeDe` | `nkgui::NkGuiMenuStyle::iconOf` | field |
| `nkgui::NkGuiMenuStyle::iconeUser` | `nkgui::NkGuiMenuStyle::iconUser` | field |
| `nkgui::NkGuiMenuStyle::niveau` | `nkgui::NkGuiMenuStyle::level` | field |
| `nkgui::NkGuiMenuStyle::ombre` | `nkgui::NkGuiMenuStyle::shadow` | field |
| `nkgui::NkGuiMenuStyle::rayon` | `nkgui::NkGuiMenuStyle::radius` | field |
| `nkgui::NkGuiMenuStyle::rayonCadre` | `nkgui::NkGuiMenuStyle::frameRadius` | field |
| `nkgui::NkGuiMenuStyle::retrait` | `nkgui::NkGuiMenuStyle::indent` | field |
| `nkgui::NkGuiMenuStyle::separateur` | `nkgui::NkGuiMenuStyle::separator` | field |
| `nkgui::NkGuiMenuStyle::survol` | `nkgui::NkGuiMenuStyle::hover` | field |
| `nkgui::NkGuiMenuStyle::teinte` | `nkgui::NkGuiMenuStyle::tint` | field |
| `nkgui::NkGuiMenuStyle::texte` | `nkgui::NkGuiMenuStyle::text` | field |
| `nkgui::NkGuiMenuStyle::titreColonne` | `nkgui::NkGuiMenuStyle::columnTitle` | field |
| `nkgui::NkGuiMenuStyle::trait` | `nkgui::NkGuiMenuStyle::line` | field |
| `nkgui::NkGuiModele::Entree::chemin` | `nkgui::NkGuiTemplate::Input::path` | field |
| `nkgui::NkGuiModele::Entree::ecritures` | `nkgui::NkGuiTemplate::Input::writes` | field |
| `nkgui::NkGuiModele::Entree::valeur` | `nkgui::NkGuiTemplate::Input::value` | field |
| `nkgui::NkGuiMonteEtat::dispositions` | `nkgui::NkGuiMountState::layouts` | field |
| `nkgui::NkGuiMonteEtat::Entree::actif` | `nkgui::NkGuiMountState::Input::active` | field |
| `nkgui::NkGuiMonteEtat::Entree::activiteDite` | `nkgui::NkGuiMountState::Input::namedActivity` | field |
| `nkgui::NkGuiMonteEtat::Entree::cle` | `nkgui::NkGuiMountState::Input::key` | field |
| `nkgui::NkGuiMonteEtat::Entree::deplacement` | `nkgui::NkGuiMountState::Input::move` | field |
| `nkgui::NkGuiMonteEtat::Entree::icone` | `nkgui::NkGuiMountState::Input::icon` | field |
| `nkgui::NkGuiMonteEtat::Entree::iconeDite` | `nkgui::NkGuiMountState::Input::namedIcon` | field |
| `nkgui::NkGuiMonteEtat::Entree::imageDite` | `nkgui::NkGuiMountState::Input::namedImage` | field |
| `nkgui::NkGuiMonteEtat::Entree::initialise` | `nkgui::NkGuiMountState::Input::initialized` | field |
| `nkgui::NkGuiMonteEtat::Entree::raison` | `nkgui::NkGuiMountState::Input::reason` | field |
| `nkgui::NkGuiMonteEtat::Entree::texte` | `nkgui::NkGuiMountState::Input::text` | field |
| `nkgui::NkGuiMonteEtat::Entree::visibiliteDite` | `nkgui::NkGuiMountState::Input::namedVisibility` | field |
| `nkgui::NkGuiMonteEtat::rapportDispositions` | `nkgui::NkGuiMountState::layoutReport` | field |
| `nkgui::NkGuiMonteItem::aValeur` | `nkgui::NkGuiMountItem::aValue` | field |
| `nkgui::NkGuiMonteItem::axeHorizontal` | `nkgui::NkGuiMountItem::horizontalAxis` | field |
| `nkgui::NkGuiMonteItem::champVide` | `nkgui::NkGuiMountItem::emptyField` | field |
| `nkgui::NkGuiMonteItem::conteneur` | `nkgui::NkGuiMountItem::container` | field |
| `nkgui::NkGuiMonteItem::deborde` | `nkgui::NkGuiMountItem::overflows` | field |
| `nkgui::NkGuiMonteItem::profondeur` | `nkgui::NkGuiMountItem::depth` | field |
| `nkgui::NkGuiMonteItem::valeur` | `nkgui::NkGuiMountItem::value` | field |
| `nkgui::NkGuiMonteRapport::aDesaccordPose` | `nkgui::NkGuiMountReport::hasMismatchSet` | field |
| `nkgui::NkGuiMonteRapport::apparencesLues` | `nkgui::NkGuiMountReport::readAppearances` | field |
| `nkgui::NkGuiMonteRapport::apparencesNonPeintes` | `nkgui::NkGuiMountReport::unpaintedAppearances` | field |
| `nkgui::NkGuiMonteRapport::apparencesPeintes` | `nkgui::NkGuiMountReport::paintedAppearances` | field |
| `nkgui::NkGuiMonteRapport::attributsNonHonores` | `nkgui::NkGuiMountReport::unhonoredAttributes` | field |
| `nkgui::NkGuiMonteRapport::barresMenu` | `nkgui::NkGuiMountReport::menuBars` | field |
| `nkgui::NkGuiMonteRapport::centrages` | `nkgui::NkGuiMountReport::centerings` | field |
| `nkgui::NkGuiMonteRapport::centragesImpossibles` | `nkgui::NkGuiMountReport::impossibleCenterings` | field |
| `nkgui::NkGuiMonteRapport::ciblesInconnues` | `nkgui::NkGuiMountReport::unknownTargets` | field |
| `nkgui::NkGuiMonteRapport::conteneursSansTaille` | `nkgui::NkGuiMountReport::containersWithoutSize` | field |
| `nkgui::NkGuiMonteRapport::conteneursTailleFlux` | `nkgui::NkGuiMountReport::containersFlowSize` | field |
| `nkgui::NkGuiMonteRapport::couleurDemandee` | `nkgui::NkGuiMountReport::requestedColor` | field |
| `nkgui::NkGuiMonteRapport::couleurOccurrences` | `nkgui::NkGuiMountReport::colorOccurrences` | field |
| `nkgui::NkGuiMonteRapport::couleursDebordees` | `nkgui::NkGuiMountReport::overflowedColors` | field |
| `nkgui::NkGuiMonteRapport::couleursDistinctes` | `nkgui::NkGuiMountReport::distinctColors` | field |
| `nkgui::NkGuiMonteRapport::couleursTranslucides` | `nkgui::NkGuiMountReport::translucentColors` | field |
| `nkgui::NkGuiMonteRapport::courbes` | `nkgui::NkGuiMountReport::curves` | field |
| `nkgui::NkGuiMonteRapport::courbesSansHote` | `nkgui::NkGuiMountReport::curvesWithoutHost` | field |
| `nkgui::NkGuiMonteRapport::debordements` | `nkgui::NkGuiMountReport::overflows` | field |
| `nkgui::NkGuiMonteRapport::derniereRacineIntrouvable` | `nkgui::NkGuiMountReport::lastMissingRoot` | field |
| `nkgui::NkGuiMonteRapport::desaccordDemande` | `nkgui::NkGuiMountReport::mismatchRequested` | field |
| `nkgui::NkGuiMonteRapport::desaccordId` | `nkgui::NkGuiMountReport::mismatchId` | field |
| `nkgui::NkGuiMonteRapport::desaccordMonte` | `nkgui::NkGuiMountReport::mismatchMounted` | field |
| `nkgui::NkGuiMonteRapport::ecartesParPlateforme` | `nkgui::NkGuiMountReport::discardedByPlatform` | field |
| `nkgui::NkGuiMonteRapport::elementsMenuHorsMenu` | `nkgui::NkGuiMountReport::menuElementsOutsideMenu` | field |
| `nkgui::NkGuiMonteRapport::espacesFlexibles` | `nkgui::NkGuiMountReport::flexibleSpaces` | field |
| `nkgui::NkGuiMonteRapport::etatsNonAppliques` | `nkgui::NkGuiMountReport::unappliedStates` | field |
| `nkgui::NkGuiMonteRapport::evenementsExposes` | `nkgui::NkGuiMountReport::exposedEvents` | field |
| `nkgui::NkGuiMonteRapport::fenetresDeplacees` | `nkgui::NkGuiMountReport::movedWindows` | field |
| `nkgui::NkGuiMonteRapport::flagsNonAppliques` | `nkgui::NkGuiMountReport::unappliedFlags` | field |
| `nkgui::NkGuiMonteRapport::formes` | `nkgui::NkGuiMountReport::shapes` | field |
| `nkgui::NkGuiMonteRapport::formesNonPeintes` | `nkgui::NkGuiMountReport::unpaintedShapes` | field |
| `nkgui::NkGuiMonteRapport::formesPeintes` | `nkgui::NkGuiMountReport::paintedShapes` | field |
| `nkgui::NkGuiMonteRapport::hotes` | `nkgui::NkGuiMountReport::hosts` | field |
| `nkgui::NkGuiMonteRapport::hotesNonRemplis` | `nkgui::NkGuiMountReport::unfilledHosts` | field |
| `nkgui::NkGuiMonteRapport::iconesDemandees` | `nkgui::NkGuiMountReport::requestedIcons` | field |
| `nkgui::NkGuiMonteRapport::iconesManquantes` | `nkgui::NkGuiMountReport::missingIcons` | field |
| `nkgui::NkGuiMonteRapport::imagesNonResolues` | `nkgui::NkGuiMountReport::unresolvedImages` | field |
| `nkgui::NkGuiMonteRapport::imagesPeintes` | `nkgui::NkGuiMountReport::paintedImages` | field |
| `nkgui::NkGuiMonteRapport::infobullesPosees` | `nkgui::NkGuiMountReport::tooltipsSet` | field |
| `nkgui::NkGuiMonteRapport::invisibles` | `nkgui::NkGuiMountReport::invisible` | field |
| `nkgui::NkGuiMonteRapport::listesNonRemplies` | `nkgui::NkGuiMountReport::unfilledLists` | field |
| `nkgui::NkGuiMonteRapport::menusContextuelsOuverts` | `nkgui::NkGuiMountReport::openContextMenus` | field |
| `nkgui::NkGuiMonteRapport::menusContextuelsSansHote` | `nkgui::NkGuiMountReport::contextMenusWithoutHost` | field |
| `nkgui::NkGuiMonteRapport::menusOuverts` | `nkgui::NkGuiMountReport::openMenus` | field |
| `nkgui::NkGuiMonteRapport::modales` | `nkgui::NkGuiMountReport::modals` | field |
| `nkgui::NkGuiMonteRapport::montes` | `nkgui::NkGuiMountReport::mounted` | field |
| `nkgui::NkGuiMonteRapport::nomsSections` | `nkgui::NkGuiMountReport::sectionNames` | field |
| `nkgui::NkGuiMonteRapport::pointsCourbeDeplaces` | `nkgui::NkGuiMountReport::movedCurvePoints` | field |
| `nkgui::NkGuiMonteRapport::posesFeuilles` | `nkgui::NkGuiMountReport::leafSets` | field |
| `nkgui::NkGuiMonteRapport::posesNonConsommes` | `nkgui::NkGuiMountReport::unconsumedSets` | field |
| `nkgui::NkGuiMonteRapport::raccourcisAffiches` | `nkgui::NkGuiMountReport::shownShortcuts` | field |
| `nkgui::NkGuiMonteRapport::racinesIntrouvables` | `nkgui::NkGuiMountReport::missingRoots` | field |
| `nkgui::NkGuiMonteRapport::racinesMontees` | `nkgui::NkGuiMountReport::mountedRoots` | field |
| `nkgui::NkGuiMonteRapport::rolesInconnus` | `nkgui::NkGuiMountReport::unknownRoles` | field |
| `nkgui::NkGuiMonteRapport::surimpressions` | `nkgui::NkGuiMountReport::overlays` | field |
| `nkgui::NkGuiMonteRapport::taillesNonHonorees` | `nkgui::NkGuiMountReport::unhonoredSizes` | field |
| `nkgui::NkGuiMonteRapport::toiles` | `nkgui::NkGuiMountReport::canvases` | field |
| `nkgui::NkGuiMonteRapport::toilesDeplacees` | `nkgui::NkGuiMountReport::movedCanvases` | field |
| `nkgui::NkGuiMonteRapport::toilesNonRemplies` | `nkgui::NkGuiMountReport::unfilledCanvases` | field |
| `nkgui::NkGuiMonteRapport::toilesZoomees` | `nkgui::NkGuiMountReport::zoomedCanvases` | field |
| `nkgui::NkGuiMonteRapport::zonesAmarrees` | `nkgui::NkGuiMountReport::dockedZones` | field |
| `nkgui::NkGuiMonteRapport::zonesSansPanneau` | `nkgui::NkGuiMountReport::zonesWithoutPanel` | field |
| `nkgui::NkGuiNavigation::actif` | `nkgui::NkGuiNavigation::active` | field |
| `nkgui::NkGuiNavigation::echapPose` | `nkgui::NkGuiNavigation::escapeSet` | field |
| `nkgui::NkGuiNote::annexe` | `nkgui::NkGuiNote::annex` | field |
| `nkgui::NkGuiNote::cle` | `nkgui::NkGuiNote::key` | field |
| `nkgui::NkGuiNote::etats` | `nkgui::NkGuiNote::states` | field |
| `nkgui::NkGuiNote::libelle` | `nkgui::NkGuiNote::label` | field |
| `nkgui::NkGuiNote::niveau` | `nkgui::NkGuiNote::level` | field |
| `nkgui::NkGuiPatrons::corps` | `nkgui::NkGuiPatrons::body` | field |
| `nkgui::NkGuiPatrons::noms` | `nkgui::NkGuiPatrons::names` | field |
| `nkgui::NkGuiPeinture::aFond` | `nkgui::NkGuiPaint::aBackground` | field |
| `nkgui::NkGuiPeinture::aRayon` | `nkgui::NkGuiPaint::aRadius` | field |
| `nkgui::NkGuiPeinture::contourLargeur` | `nkgui::NkGuiPaint::contourWidth` | field |
| `nkgui::NkGuiPeinture::declare` | `nkgui::NkGuiPaint::declared` | field |
| `nkgui::NkGuiPeinture::fond` | `nkgui::NkGuiPaint::background` | field |
| `nkgui::NkGuiPeinture::nonLues` | `nkgui::NkGuiPaint::unread` | field |
| `nkgui::NkGuiPeinture::rayon` | `nkgui::NkGuiPaint::radius` | field |
| `nkgui::NkGuiPlacement::aTaille` | `nkgui::NkGuiPlacement::aSize` | field |
| `nkgui::NkGuiRappels::dernierSansDestinataire` | `nkgui::NkGuiCallbacks::lastWithoutRecipient` | field |
| `nkgui::NkGuiRappels::mNoms` | `nkgui::NkGuiCallbacks::mNames` | field |
| `nkgui::NkGuiRappels::mRappels` | `nkgui::NkGuiCallbacks::mCallbacks` | field |
| `nkgui::NkGuiRappels::refuses` | `nkgui::NkGuiCallbacks::rejected` | field |
| `nkgui::NkGuiRappels::remplaces` | `nkgui::NkGuiCallbacks::replaced` | field |
| `nkgui::NkGuiRappels::sansDestinataire` | `nkgui::NkGuiCallbacks::noRecipient` | field |
| `nkgui::NkGuiRappels::servis` | `nkgui::NkGuiCallbacks::served` | field |
| `nkgui::NkGuiRapportComposants::attributsSurcharges` | `nkgui::NkGuiComponentsReport::overriddenAttributes` | field |
| `nkgui::NkGuiRapportComposants::comportementsCopies` | `nkgui::NkGuiComponentsReport::copiedBehaviors` | field |
| `nkgui::NkGuiRapportComposants::enfantsSansSlot` | `nkgui::NkGuiComponentsReport::childrenWithoutSlot` | field |
| `nkgui::NkGuiRapportComposants::noms` | `nkgui::NkGuiComponentsReport::names` | field |
| `nkgui::NkGuiRapportComposants::racinesMultiples` | `nkgui::NkGuiComponentsReport::multipleRoots` | field |
| `nkgui::NkGuiRapportComposants::referencesReecrites` | `nkgui::NkGuiComponentsReport::rewrittenReferences` | field |
| `nkgui::NkGuiRapportComposants::refuses` | `nkgui::NkGuiComponentsReport::rejected` | field |
| `nkgui::NkGuiRapportComposants::slotsRemplis` | `nkgui::NkGuiComponentsReport::filledSlots` | field |
| `nkgui::NkGuiRapportComposants::slotsVides` | `nkgui::NkGuiComponentsReport::emptySlots` | field |
| `nkgui::NkGuiRapportDispositions::amarrages` | `nkgui::NkGuiLayoutsReport::dockings` | field |
| `nkgui::NkGuiRapportDispositions::centresMultiples` | `nkgui::NkGuiLayoutsReport::multipleCenters` | field |
| `nkgui::NkGuiRapportDispositions::cotesInconnus` | `nkgui::NkGuiLayoutsReport::unknownSides` | field |
| `nkgui::NkGuiRapportDispositions::dispositions` | `nkgui::NkGuiLayoutsReport::layouts` | field |
| `nkgui::NkGuiRapportDispositions::fractionsHorsBornes` | `nkgui::NkGuiLayoutsReport::fractionsOutOfBounds` | field |
| `nkgui::NkGuiRapportDispositions::refuses` | `nkgui::NkGuiLayoutsReport::rejected` | field |
| `nkgui::NkGuiRapportEval::affectations` | `nkgui::NkGuiEvalReport::assignments` | field |
| `nkgui::NkGuiRapportEval::appels` | `nkgui::NkGuiEvalReport::calls` | field |
| `nkgui::NkGuiRapportEval::branchesPrises` | `nkgui::NkGuiEvalReport::takenBranches` | field |
| `nkgui::NkGuiRapportEval::graphe` | `nkgui::NkGuiEvalReport::graph` | field |
| `nkgui::NkGuiRapportEval::grapheIgnore` | `nkgui::NkGuiEvalReport::ignoredGraph` | field |
| `nkgui::NkGuiRapportEval::refusees` | `nkgui::NkGuiEvalReport::rejected` | field |
| `nkgui::NkGuiRapportEval::uiReconnues` | `nkgui::NkGuiEvalReport::recognizedUi` | field |
| `nkgui::NkGuiRapportEval::uiSansHote` | `nkgui::NkGuiEvalReport::uiWithoutHost` | field |
| `nkgui::NkGuiRapportEval::uiServies` | `nkgui::NkGuiEvalReport::servedUi` | field |
| `nkgui::NkGuiRapportEvenements::comportementsDeclenches` | `nkgui::NkGuiEventsReport::triggeredBehaviors` | field |
| `nkgui::NkGuiRapportEvenements::comportementsIgnores` | `nkgui::NkGuiEventsReport::ignoredBehaviors` | field |
| `nkgui::NkGuiRapportEvenements::evenementsInconnus` | `nkgui::NkGuiEventsReport::unknownEvents` | field |
| `nkgui::NkGuiRapportEvenements::evenementsSansSource` | `nkgui::NkGuiEventsReport::eventsWithoutSource` | field |
| `nkgui::NkGuiRapportEvenements::faits` | `nkgui::NkGuiEventsReport::done` | field |
| `nkgui::NkGuiRapportGraphe::compiles` | `nkgui::NkGuiGraphReport::compiled` | field |
| `nkgui::NkGuiRapportGraphe::fils` | `nkgui::NkGuiGraphReport::children` | field |
| `nkgui::NkGuiRapportGraphe::graphes` | `nkgui::NkGuiGraphReport::graphs` | field |
| `nkgui::NkGuiRapportGraphe::noeuds` | `nkgui::NkGuiGraphReport::nodes` | field |
| `nkgui::NkGuiRapportGraphe::refuses` | `nkgui::NkGuiGraphReport::rejected` | field |
| `nkgui::NkGuiRapportInclusions::illisibles` | `nkgui::NkGuiIncludesReport::unreadable` | field |
| `nkgui::NkGuiRapportInclusions::introuvables` | `nkgui::NkGuiIncludesReport::missing` | field |
| `nkgui::NkGuiRapportInclusions::nonResolues` | `nkgui::NkGuiIncludesReport::unresolved` | field |
| `nkgui::NkGuiRapportInclusions::refuses` | `nkgui::NkGuiIncludesReport::rejected` | field |
| `nkgui::NkGuiRapportInclusions::resolues` | `nkgui::NkGuiIncludesReport::resolved` | field |
| `nkgui::NkGuiRapportInclusions::sectionsApportees` | `nkgui::NkGuiIncludesReport::broughtSections` | field |
| `nkgui::NkGuiRapportTheme::debordees` | `nkgui::NkGuiThemeReport::overflowed` | field |
| `nkgui::NkGuiRapportTheme::jetons` | `nkgui::NkGuiThemeReport::tokens` | field |
| `nkgui::NkGuiRapportTheme::nomTheme` | `nkgui::NkGuiThemeReport::themeName` | field |
| `nkgui::NkGuiRapportTheme::refuses` | `nkgui::NkGuiThemeReport::rejected` | field |
| `nkgui::NkGuiRapportTheme::sansSens` | `nkgui::NkGuiThemeReport::noDirection` | field |
| `nkgui::NkGuiRapportTheme::sansValeur` | `nkgui::NkGuiThemeReport::noValue` | field |
| `nkgui::NkGuiRasterTexture::canaux` | `nkgui::NkGuiRasterTexture::channels` | field |
| `nkgui::NkGuiRoleInfo::categorie` | `nkgui::NkGuiRoleInfo::category` | field |
| `nkgui::NkGuiRoleInfo::extrait` | `nkgui::NkGuiRoleInfo::extract` | field |
| `nkgui::NkGuiRoleInfo::famille` | `nkgui::NkGuiRoleInfo::family` | field |
| `nkgui::NkGuiRoleInfo::familleNom` | `nkgui::NkGuiRoleInfo::familyName` | field |
| `nkgui::NkGuiRoleInfo::herite` | `nkgui::NkGuiRoleInfo::inherited` | field |
| `nkgui::NkGuiRoleInfo::integre` | `nkgui::NkGuiRoleInfo::builtin` | field |
| `nkgui::NkGuiRoleInfo::nom` | `nkgui::NkGuiRoleInfo::name` | field |
| `nkgui::NkGuiRoleInfo::provenance` | `nkgui::NkGuiRoleInfo::origin` | field |
| `nkgui::NkGuiTabBarOptions::cote` | `nkgui::NkGuiTabBarOptions::side` | field |
| `nkgui::NkGuiTabBarOptions::ecart` | `nkgui::NkGuiTabBarOptions::gap` | field |
| `nkgui::NkGuiTabBarOptions::icone` | `nkgui::NkGuiTabBarOptions::icon` | field |
| `nkgui::NkGuiTabBarOptions::iconeUser` | `nkgui::NkGuiTabBarOptions::iconUser` | field |
| `nkgui::NkGuiTabBarOptions::infobulles` | `nkgui::NkGuiTabBarOptions::tooltips` | field |
| `nkgui::NkGuiTabBarOptions::refermable` | `nkgui::NkGuiTabBarOptions::closable` | field |
| `nkgui::NkGuiTabBarOptions::selectionImposee` | `nkgui::NkGuiTabBarOptions::forcedSelection` | field |
| `nkgui::NkGuiTableJetons::mJetons` | `nkgui::NkGuiTokenTable::mTokens` | field |
| `nkgui::NkGuiTableJetons::mVariante` | `nkgui::NkGuiTokenTable::mVariant` | field |
| `nkgui::NkGuiTextUndo::avant` | `nkgui::NkGuiTextUndo::before` | field |
| `nkgui::NkGuiTextUndo::caretFinPas` | `nkgui::NkGuiTextUndo::caretEndStep` | field |
| `nkgui::NkGuiTextUndo::Etat::texte` | `nkgui::NkGuiTextUndo::State::text` | field |
| `nkgui::NkGuiTextUndo::frappePrecedente` | `nkgui::NkGuiTextUndo::typedPrevious` | field |
| `nkgui::NkGuiTextUndo::pile` | `nkgui::NkGuiTextUndo::stack` | field |
| `nkgui::NkGuiTextUndo::proprio` | `nkgui::NkGuiTextUndo::owner` | field |
| `nkgui::NkGuiTextUndo::refaire` | `nkgui::NkGuiTextUndo::redo` | field |
| `nkgui::NkGuiTextUndo::tempsActuel` | `nkgui::NkGuiTextUndo::currentTime` | field |
| `nkgui::NkGuiTextUndo::tempsDernierPas` | `nkgui::NkGuiTextUndo::lastStepTime` | field |
| `nkgui::NkGuiTraduction::cle` | `nkgui::NkGuiTranslation::key` | field |
| `nkgui::NkGuiValeur::booleen` | `nkgui::NkGuiValue::boolean` | field |
| `nkgui::NkGuiValeur::jeton` | `nkgui::NkGuiValue::token` | field |
| `nkgui::NkGuiValeur::nombre` | `nkgui::NkGuiValue::number` | field |
| `nkgui::NkGuiValeurPatron::cle` | `nkgui::NkGuiPatternValue::key` | field |
| `nkgui::NkGuiValeurPatron::texte` | `nkgui::NkGuiPatternValue::text` | field |
| `nkgui::NkGuiVue::centre` | `nkgui::NkGuiView::center` | field |
| `nkgui::NkGuiWindowMeta::tabCloseVue` | `nkgui::NkGuiWindowMeta::tabCloseSeen` | field |
| `nkgui::NkZoneNommee::nom` | `nkgui::NkNamedZone::name` | field |
| `nkgui::gCjkALaDemande` | `nkgui::gCjkOnDemand` | variable |
| `nkgui::gPolicesDifferees` | `nkgui::gDeferredFonts` | variable |
| `nkgui::kMenuBarDebordW` | `nkgui::kMenuBarOverflowW` | variable |
| `nkgui::kNkGuiEtatCompte` | `nkgui::kNkGuiStateCount` | variable |
| `nkgui::kNkGuiLangues` | `nkgui::kNkGuiLanguages` | variable |
| `nkgui::NkGuiContext::FrappeMax` | `nkgui::NkGuiContext::TypedMax` | variable |
| `nkgui::NkGuiContext::kMenuBarLargeursMax` | `nkgui::NkGuiContext::kMenuBarMaxWidths` | variable |
| `nkgui::NkGuiContext::PanneauPileMax` | `nkgui::NkGuiContext::PanelStackMax` | variable |
| `nkgui::NkGuiDrawList::sTexteLargeurMinimale` | `nkgui::NkGuiDrawList::sTextMinWidth` | variable |
| `nkgui::NkGuiInput::kFileBoutons` | `nkgui::NkGuiInput::kFileButtons` | variable |
| `nkgui::NkGuiMonteHooks::kPointsCourbeMax` | `nkgui::NkGuiMountHooks::kCurvePointsMax` | variable |
| `nkgui::NkGuiMonteRapport::kCouleursMax` | `nkgui::NkGuiMountReport::kColorsMax` | variable |
| `nkgui::NkGuiNote::AnnexeMax` | `nkgui::NkGuiNote::AnnexMax` | variable |
| `nkgui::NkGuiNote::CleMax` | `nkgui::NkGuiNote::KeyMax` | variable |
| `nkgui::NkGuiNote::LibelleMax` | `nkgui::NkGuiNote::LabelMax` | variable |
