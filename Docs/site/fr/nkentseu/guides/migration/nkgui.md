---
titre: Migration de NKGui : anciens et nouveaux noms
resume: Les anciens noms de NKGui et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkgui
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `nkgui::detail::NkGGLecteur` | `nkgui::detail::NkGGReader` | classe |
| `nkgui::NkBandeDocument` | `nkgui::NkDocumentBand` | classe |
| `nkgui::NkGuiCatalogueRegistre` | `nkgui::NkGuiCatalogRegistry` | classe |
| `nkgui::NkGuiEcouteurs` | `nkgui::NkGuiListeners` | classe |
| `nkgui::NkGuiEvaluateur` | `nkgui::NkGuiEvaluator` | classe |
| `nkgui::NkGuiJournalEvenements` | `nkgui::NkGuiEventLog` | classe |
| `nkgui::NkGuiMemoireValeurs` | `nkgui::NkGuiValueMemory` | classe |
| `nkgui::NkGuiModele` | `nkgui::NkGuiTemplate` | classe |
| `nkgui::NkGuiMonteEtat` | `nkgui::NkGuiMountState` | classe |
| `nkgui::NkGuiMonteur` | `nkgui::NkGuiBuilder` | classe |
| `nkgui::NkGuiRappels` | `nkgui::NkGuiCallbacks` | classe |
| `nkgui::NkGuiTableJetons` | `nkgui::NkGuiTokenTable` | classe |
| `nkgui::detail::NkGCRenommage` | `nkgui::detail::NkGCRename` | structure |
| `nkgui::detail::NkGGBroche` | `nkgui::detail::NkGGPin` | structure |
| `nkgui::detail::NkGGFil` | `nkgui::detail::NkGGWire` | structure |
| `nkgui::detail::NkGGGraphe` | `nkgui::detail::NkGGGraph` | structure |
| `nkgui::detail::NkGGNoeud` | `nkgui::detail::NkGGNode` | structure |
| `nkgui::NkActionNommee` | `nkgui::NkNamedAction` | structure |
| `nkgui::NkGuiAmarrage` | `nkgui::NkGuiDocking` | structure |
| `nkgui::NkGuiApparenceRepos` | `nkgui::NkGuiRestAppearance` | structure |
| `nkgui::NkGuiAppelCallback` | `nkgui::NkGuiCallCallback` | structure |
| `nkgui::NkGuiCatalogueRapport` | `nkgui::NkGuiCatalogReport` | structure |
| `nkgui::NkGuiCommandeDite` | `nkgui::NkGuiNamedCommand` | structure |
| `nkgui::NkGuiCommandesRapport` | `nkgui::NkGuiCommandsReport` | structure |
| `nkgui::NkGuiContext::NkPanneauScope` | `nkgui::NkGuiContext::NkPanelScope` | structure |
| `nkgui::NkGuiDemande` | `nkgui::NkGuiRequest` | structure |
| `nkgui::NkGuiDisposition` | `nkgui::NkGuiLayoutRule` | structure |
| `nkgui::NkGuiEcouteurs::Entree` | `nkgui::NkGuiListeners::Entry` | structure |
| `nkgui::NkGuiEvaluateur::Jeton` | `nkgui::NkGuiEvaluator::Token` | structure |
| `nkgui::NkGuiExecution::ServicesHote` | `nkgui::NkGuiExecution::HostServices` | structure |
| `nkgui::NkGuiImagesRapport` | `nkgui::NkGuiImagesReport` | structure |
| `nkgui::NkGuiInput::NkGuiBoutonEv` | `nkgui::NkGuiInput::NkGuiButtonEv` | structure |
| `nkgui::NkGuiJeton` | `nkgui::NkGuiToken` | structure |
| `nkgui::NkGuiJournalEvenements::Fait` | `nkgui::NkGuiEventLog::Done` | structure |
| `nkgui::NkGuiLanguesRapport` | `nkgui::NkGuiLanguagesReport` | structure |
| `nkgui::NkGuiMemoireValeurs::Valeur` | `nkgui::NkGuiValueMemory::Value` | structure |
| `nkgui::NkGuiModele::Entree` | `nkgui::NkGuiTemplate::Entry` | structure |
| `nkgui::NkGuiMonteEtat::Entree` | `nkgui::NkGuiMountState::Entry` | structure |
| `nkgui::NkGuiMonteHooks` | `nkgui::NkGuiMountHooks` | structure |
| `nkgui::NkGuiMonteItem` | `nkgui::NkGuiMountItem` | structure |
| `nkgui::NkGuiMonteRapport` | `nkgui::NkGuiMountReport` | structure |
| `nkgui::NkGuiMonteur::Garde` | `nkgui::NkGuiBuilder::Guard` | structure |
| `nkgui::NkGuiPeinture` | `nkgui::NkGuiPaint` | structure |
| `nkgui::NkGuiRapportComposants` | `nkgui::NkGuiComponentsReport` | structure |
| `nkgui::NkGuiRapportDispositions` | `nkgui::NkGuiLayoutsReport` | structure |
| `nkgui::NkGuiRapportEval` | `nkgui::NkGuiEvalReport` | structure |
| `nkgui::NkGuiRapportEvenements` | `nkgui::NkGuiEventsReport` | structure |
| `nkgui::NkGuiRapportGraphe` | `nkgui::NkGuiGraphReport` | structure |
| `nkgui::NkGuiRapportInclusions` | `nkgui::NkGuiIncludesReport` | structure |
| `nkgui::NkGuiRapportTheme` | `nkgui::NkGuiThemeReport` | structure |
| `nkgui::NkGuiTailleRel` | `nkgui::NkGuiRelSize` | structure |
| `nkgui::NkGuiTextUndo::Etat` | `nkgui::NkGuiTextUndo::State` | structure |
| `nkgui::NkGuiTraduction` | `nkgui::NkGuiTranslation` | structure |
| `nkgui::NkGuiValeur` | `nkgui::NkGuiValue` | structure |
| `nkgui::NkGuiValeurPatron` | `nkgui::NkGuiPatternValue` | structure |
| `nkgui::NkGuiVue` | `nkgui::NkGuiView` | structure |
| `nkgui::NkZoneNommee` | `nkgui::NkNamedZone` | structure |
| `nkgui::NkGuiCible` | `nkgui::NkGuiTarget` | énumération |
| `nkgui::NkGuiCote` | `nkgui::NkGuiSide` | énumération |
| `nkgui::NkGuiEtatApp` | `nkgui::NkGuiAppState` | énumération |
| `nkgui::NkGuiEvenement` | `nkgui::NkGuiEvent` | énumération |
| `nkgui::NkGuiEvtDetail::Appareil` | `nkgui::NkGuiEvtDetail::Device` | énumération |
| `nkgui::NkGuiFamille` | `nkgui::NkGuiFamily` | énumération |
| `nkgui::NkGuiVarianteTheme` | `nkgui::NkGuiThemeVariant` | énumération |
| `nkgui::NkGuiAgirFn` | `nkgui::NkGuiActFn` | alias de type |
| `nkgui::NkGuiChargeurImage` | `nkgui::NkGuiImageLoader` | alias de type |
| `nkgui::NkGuiEcouteurFn` | `nkgui::NkGuiListenerFn` | alias de type |
| `nkgui::NkGuiRappels::Rappel` | `nkgui::NkGuiCallbacks::Callback` | alias de type |
| `nkgui::NkGuiResolveurFn` | `nkgui::NkGuiResolverFn` | alias de type |
| `nkgui::NkGuiTeleverserPolice` | `nkgui::NkGuiUploadFont` | alias de type |
| `nkgui::NkGuiBlend::Alpha` | `nkgui::NkGuiBlend::NK_GuiBlend_Alpha` | valeur d'énumération |
| `nkgui::NkGuiBlend::Darken` | `nkgui::NkGuiBlend::NK_GuiBlend_Darken` | valeur d'énumération |
| `nkgui::NkGuiBlend::Lighten` | `nkgui::NkGuiBlend::NK_GuiBlend_Lighten` | valeur d'énumération |
| `nkgui::NkGuiBlend::Multiply` | `nkgui::NkGuiBlend::NK_GuiBlend_Multiply` | valeur d'énumération |
| `nkgui::NkGuiBlend::PlusLighter` | `nkgui::NkGuiBlend::NK_GuiBlend_Plus_Lighter` | valeur d'énumération |
| `nkgui::NkGuiBlend::Screen` | `nkgui::NkGuiBlend::NK_GuiBlend_Screen` | valeur d'énumération |
| `nkgui::NkGuiButtonFlags::None` | `nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_None` | valeur d'énumération |
| `nkgui::NkGuiButtonFlags::Repeat` | `nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_Repeat` | valeur d'énumération |
| `nkgui::NkGuiCheck::Mixed` | `nkgui::NkGuiCheck::NK_GuiCheck_Mixed` | valeur d'énumération |
| `nkgui::NkGuiCheck::Off` | `nkgui::NkGuiCheck::NK_GuiCheck_Off` | valeur d'énumération |
| `nkgui::NkGuiCheck::On` | `nkgui::NkGuiCheck::NK_GuiCheck_On` | valeur d'énumération |
| `nkgui::NkGuiCible::Bureau` | `nkgui::NkGuiTarget::NK_GuiTarget_Desktop` | valeur d'énumération |
| `nkgui::NkGuiCible::Console` | `nkgui::NkGuiTarget::NK_GuiTarget_Console` | valeur d'énumération |
| `nkgui::NkGuiCible::Embarque` | `nkgui::NkGuiTarget::NK_GuiTarget_Embedded` | valeur d'énumération |
| `nkgui::NkGuiCible::Mobile` | `nkgui::NkGuiTarget::NK_GuiTarget_Mobile` | valeur d'énumération |
| `nkgui::NkGuiCible::Toutes` | `nkgui::NkGuiTarget::NK_GuiTarget_All` | valeur d'énumération |
| `nkgui::NkGuiCible::Web` | `nkgui::NkGuiTarget::NK_GuiTarget_Web` | valeur d'énumération |
| `nkgui::NkGuiColorFlags::Disc` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_Disc` | valeur d'énumération |
| `nkgui::NkGuiColorFlags::Hexagon` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_Hexagon` | valeur d'énumération |
| `nkgui::NkGuiColorFlags::Honeycomb` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_Honeycomb` | valeur d'énumération |
| `nkgui::NkGuiColorFlags::NoAlpha` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_No_Alpha` | valeur d'énumération |
| `nkgui::NkGuiColorFlags::NoInputs` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_No_Inputs` | valeur d'énumération |
| `nkgui::NkGuiColorFlags::None` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_None` | valeur d'énumération |
| `nkgui::NkGuiColorFlags::Wheel` | `nkgui::NkGuiColorFlags::NK_GuiColorFlags_Wheel` | valeur d'énumération |
| `nkgui::NkGuiCote::Bas` | `nkgui::NkGuiSide::NK_GuiSide_Bottom` | valeur d'énumération |
| `nkgui::NkGuiCote::Centre` | `nkgui::NkGuiSide::NK_GuiSide_Center` | valeur d'énumération |
| `nkgui::NkGuiCote::Droite` | `nkgui::NkGuiSide::NK_GuiSide_Right` | valeur d'énumération |
| `nkgui::NkGuiCote::Gauche` | `nkgui::NkGuiSide::NK_GuiSide_Left` | valeur d'énumération |
| `nkgui::NkGuiCote::Haut` | `nkgui::NkGuiSide::NK_GuiSide_Top` | valeur d'énumération |
| `nkgui::NkGuiCursor::Arrow` | `nkgui::NkGuiCursor::NK_GuiCursor_Arrow` | valeur d'énumération |
| `nkgui::NkGuiCursor::Hand` | `nkgui::NkGuiCursor::NK_GuiCursor_Hand` | valeur d'énumération |
| `nkgui::NkGuiCursor::ResizeEW` | `nkgui::NkGuiCursor::NK_GuiCursor_Resize_Ew` | valeur d'énumération |
| `nkgui::NkGuiCursor::ResizeNESW` | `nkgui::NkGuiCursor::NK_GuiCursor_Resize_Nesw` | valeur d'énumération |
| `nkgui::NkGuiCursor::ResizeNS` | `nkgui::NkGuiCursor::NK_GuiCursor_Resize_Ns` | valeur d'énumération |
| `nkgui::NkGuiCursor::ResizeNWSE` | `nkgui::NkGuiCursor::NK_GuiCursor_Resize_Nwse` | valeur d'énumération |
| `nkgui::NkGuiCursor::Text` | `nkgui::NkGuiCursor::NK_GuiCursor_Text` | valeur d'énumération |
| `nkgui::NkGuiDragDir::Both` | `nkgui::NkGuiDragDir::NK_GuiDragDir_Both` | valeur d'énumération |
| `nkgui::NkGuiDragDir::Horizontal` | `nkgui::NkGuiDragDir::NK_GuiDragDir_Horizontal` | valeur d'énumération |
| `nkgui::NkGuiDragDir::Vertical` | `nkgui::NkGuiDragDir::NK_GuiDragDir_Vertical` | valeur d'énumération |
| `nkgui::NkGuiDrawCmdType::TexturedTriangles` | `nkgui::NkGuiDrawCmdType::NK_GuiDrawCmdType_Textured_Triangles` | valeur d'énumération |
| `nkgui::NkGuiDrawCmdType::Triangles` | `nkgui::NkGuiDrawCmdType::NK_GuiDrawCmdType_Triangles` | valeur d'énumération |
| `nkgui::NkGuiEdge::Bottom` | `nkgui::NkGuiEdge::NK_GuiEdge_Bottom` | valeur d'énumération |
| `nkgui::NkGuiEdge::Left` | `nkgui::NkGuiEdge::NK_GuiEdge_Left` | valeur d'énumération |
| `nkgui::NkGuiEdge::None` | `nkgui::NkGuiEdge::NK_GuiEdge_None` | valeur d'énumération |
| `nkgui::NkGuiEdge::Right` | `nkgui::NkGuiEdge::NK_GuiEdge_Right` | valeur d'énumération |
| `nkgui::NkGuiEdge::Top` | `nkgui::NkGuiEdge::NK_GuiEdge_Top` | valeur d'énumération |
| `nkgui::NkGuiEtatApp::Compte` | `nkgui::NkGuiAppState::NK_GuiAppState_Count` | valeur d'énumération |
| `nkgui::NkGuiEtatApp::Disabled` | `nkgui::NkGuiAppState::NK_GuiAppState_Disabled` | valeur d'énumération |
| `nkgui::NkGuiEtatApp::Focus` | `nkgui::NkGuiAppState::NK_GuiAppState_Focus` | valeur d'énumération |
| `nkgui::NkGuiEtatApp::FocusVisible` | `nkgui::NkGuiAppState::NK_GuiAppState_Focus_Visible` | valeur d'énumération |
| `nkgui::NkGuiEtatApp::Hover` | `nkgui::NkGuiAppState::NK_GuiAppState_Hover` | valeur d'énumération |
| `nkgui::NkGuiEtatApp::Normal` | `nkgui::NkGuiAppState::NK_GuiAppState_Normal` | valeur d'énumération |
| `nkgui::NkGuiEtatApp::Pressed` | `nkgui::NkGuiAppState::NK_GuiAppState_Pressed` | valeur d'énumération |
| `nkgui::NkGuiEvaluateur::Tk::Chaine` | `nkgui::NkGuiEvaluator::Tk::NK_Tk_String` | valeur d'énumération |
| `nkgui::NkGuiEvaluateur::Tk::Fin` | `nkgui::NkGuiEvaluator::Tk::NK_Tk_End` | valeur d'énumération |
| `nkgui::NkGuiEvaluateur::Tk::Ident` | `nkgui::NkGuiEvaluator::Tk::NK_Tk_Ident` | valeur d'énumération |
| `nkgui::NkGuiEvaluateur::Tk::Nombre` | `nkgui::NkGuiEvaluator::Tk::NK_Tk_Number` | valeur d'énumération |
| `nkgui::NkGuiEvaluateur::Tk::Sym` | `nkgui::NkGuiEvaluator::Tk::NK_Tk_Sym` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Aucun` | `nkgui::NkGuiEvent::NK_GuiEvent_None` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Blur` | `nkgui::NkGuiEvent::NK_GuiEvent_Blur` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Changed` | `nkgui::NkGuiEvent::NK_GuiEvent_Changed` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Char` | `nkgui::NkGuiEvent::NK_GuiEvent_Char` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Click` | `nkgui::NkGuiEvent::NK_GuiEvent_Click` | valeur d'énumération |
| `nkgui::NkGuiEvenement::CloseRequest` | `nkgui::NkGuiEvent::NK_GuiEvent_Close_Request` | valeur d'énumération |
| `nkgui::NkGuiEvenement::ContextMenu` | `nkgui::NkGuiEvent::NK_GuiEvent_Context_Menu` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Copy` | `nkgui::NkGuiEvent::NK_GuiEvent_Copy` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Custom` | `nkgui::NkGuiEvent::NK_GuiEvent_Custom` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Cut` | `nkgui::NkGuiEvent::NK_GuiEvent_Cut` | valeur d'énumération |
| `nkgui::NkGuiEvenement::DoubleClick` | `nkgui::NkGuiEvent::NK_GuiEvent_Double_Click` | valeur d'énumération |
| `nkgui::NkGuiEvenement::DpiChanged` | `nkgui::NkGuiEvent::NK_GuiEvent_DPI_Changed` | valeur d'énumération |
| `nkgui::NkGuiEvenement::DragEnd` | `nkgui::NkGuiEvent::NK_GuiEvent_Drag_End` | valeur d'énumération |
| `nkgui::NkGuiEvenement::DragOver` | `nkgui::NkGuiEvent::NK_GuiEvent_Drag_Over` | valeur d'énumération |
| `nkgui::NkGuiEvenement::DragStart` | `nkgui::NkGuiEvent::NK_GuiEvent_Drag_Start` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Drop` | `nkgui::NkGuiEvent::NK_GuiEvent_Drop` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Focus` | `nkgui::NkGuiEvent::NK_GuiEvent_Focus` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Fullscreen` | `nkgui::NkGuiEvent::NK_GuiEvent_Fullscreen` | valeur d'énumération |
| `nkgui::NkGuiEvenement::GamepadAxis` | `nkgui::NkGuiEvent::NK_GuiEvent_Gamepad_Axis` | valeur d'énumération |
| `nkgui::NkGuiEvenement::GamepadButtonDown` | `nkgui::NkGuiEvent::NK_GuiEvent_Gamepad_Button_Down` | valeur d'énumération |
| `nkgui::NkGuiEvenement::GamepadButtonUp` | `nkgui::NkGuiEvent::NK_GuiEvent_Gamepad_Button_Up` | valeur d'énumération |
| `nkgui::NkGuiEvenement::GamepadConnected` | `nkgui::NkGuiEvent::NK_GuiEvent_Gamepad_Connected` | valeur d'énumération |
| `nkgui::NkGuiEvenement::GamepadDisconnected` | `nkgui::NkGuiEvent::NK_GuiEvent_Gamepad_Disconnected` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Hidden` | `nkgui::NkGuiEvent::NK_GuiEvent_Hidden` | valeur d'énumération |
| `nkgui::NkGuiEvenement::HidInput` | `nkgui::NkGuiEvent::NK_GuiEvent_HID_Input` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Hover` | `nkgui::NkGuiEvent::NK_GuiEvent_Hover` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Inconnu` | `nkgui::NkGuiEvent::NK_GuiEvent_Unknown` | valeur d'énumération |
| `nkgui::NkGuiEvenement::KeyDown` | `nkgui::NkGuiEvent::NK_GuiEvent_Key_Down` | valeur d'énumération |
| `nkgui::NkGuiEvenement::KeyUp` | `nkgui::NkGuiEvent::NK_GuiEvent_Key_Up` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Maximized` | `nkgui::NkGuiEvent::NK_GuiEvent_Maximized` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Minimized` | `nkgui::NkGuiEvent::NK_GuiEvent_Minimized` | valeur d'énumération |
| `nkgui::NkGuiEvenement::MoveBegin` | `nkgui::NkGuiEvent::NK_GuiEvent_Move_Begin` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Moved` | `nkgui::NkGuiEvent::NK_GuiEvent_Moved` | valeur d'énumération |
| `nkgui::NkGuiEvenement::MoveEnd` | `nkgui::NkGuiEvent::NK_GuiEvent_Move_End` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Paste` | `nkgui::NkGuiEvent::NK_GuiEvent_Paste` | valeur d'énumération |
| `nkgui::NkGuiEvenement::PointerCancel` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Cancel` | valeur d'énumération |
| `nkgui::NkGuiEvenement::PointerDown` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Down` | valeur d'énumération |
| `nkgui::NkGuiEvenement::PointerEnter` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Enter` | valeur d'énumération |
| `nkgui::NkGuiEvenement::PointerLeave` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Leave` | valeur d'énumération |
| `nkgui::NkGuiEvenement::PointerMove` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Move` | valeur d'énumération |
| `nkgui::NkGuiEvenement::PointerUp` | `nkgui::NkGuiEvent::NK_GuiEvent_Pointer_Up` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Resize` | `nkgui::NkGuiEvent::NK_GuiEvent_Resize` | valeur d'énumération |
| `nkgui::NkGuiEvenement::ResizeBegin` | `nkgui::NkGuiEvent::NK_GuiEvent_Resize_Begin` | valeur d'énumération |
| `nkgui::NkGuiEvenement::ResizeEnd` | `nkgui::NkGuiEvent::NK_GuiEvent_Resize_End` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Restored` | `nkgui::NkGuiEvent::NK_GuiEvent_Restored` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Shown` | `nkgui::NkGuiEvent::NK_GuiEvent_Shown` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Submit` | `nkgui::NkGuiEvent::NK_GuiEvent_Submit` | valeur d'énumération |
| `nkgui::NkGuiEvenement::ThemeChanged` | `nkgui::NkGuiEvent::NK_GuiEvent_Theme_Changed` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Wheel` | `nkgui::NkGuiEvent::NK_GuiEvent_Wheel` | valeur d'énumération |
| `nkgui::NkGuiEvenement::WindowCreated` | `nkgui::NkGuiEvent::NK_GuiEvent_Window_Created` | valeur d'énumération |
| `nkgui::NkGuiEvenement::WindowDestroyed` | `nkgui::NkGuiEvent::NK_GuiEvent_Window_Destroyed` | valeur d'énumération |
| `nkgui::NkGuiEvenement::Windowed` | `nkgui::NkGuiEvent::NK_GuiEvent_Windowed` | valeur d'énumération |
| `nkgui::NkGuiEvenement::WindowFocusGained` | `nkgui::NkGuiEvent::NK_GuiEvent_Window_Focus_Gained` | valeur d'énumération |
| `nkgui::NkGuiEvenement::WindowFocusLost` | `nkgui::NkGuiEvent::NK_GuiEvent_Window_Focus_Lost` | valeur d'énumération |
| `nkgui::NkGuiEvtDetail::Appareil::Inconnu` | `nkgui::NkGuiEvtDetail::Device::NK_Device_Unknown` | valeur d'énumération |
| `nkgui::NkGuiEvtDetail::Appareil::Souris` | `nkgui::NkGuiEvtDetail::Device::NK_Device_Mouse` | valeur d'énumération |
| `nkgui::NkGuiEvtDetail::Appareil::Stylet` | `nkgui::NkGuiEvtDetail::Device::NK_Device_Pen` | valeur d'énumération |
| `nkgui::NkGuiEvtDetail::Appareil::Tactile` | `nkgui::NkGuiEvtDetail::Device::NK_Device_Touch` | valeur d'énumération |
| `nkgui::NkGuiFamille::Conteneur` | `nkgui::NkGuiFamily::NK_GuiFamily_Container` | valeur d'énumération |
| `nkgui::NkGuiFamille::Count` | `nkgui::NkGuiFamily::NK_GuiFamily_Count` | valeur d'énumération |
| `nkgui::NkGuiFamille::Fenetre` | `nkgui::NkGuiFamily::NK_GuiFamily_Window` | valeur d'énumération |
| `nkgui::NkGuiFamille::Greffon` | `nkgui::NkGuiFamily::NK_GuiFamily_Plugin` | valeur d'énumération |
| `nkgui::NkGuiFamille::Menu` | `nkgui::NkGuiFamily::NK_GuiFamily_Menu` | valeur d'énumération |
| `nkgui::NkGuiFamille::Special` | `nkgui::NkGuiFamily::NK_GuiFamily_Special` | valeur d'énumération |
| `nkgui::NkGuiFamille::Widget` | `nkgui::NkGuiFamily::NK_GuiFamily_Widget` | valeur d'énumération |
| `nkgui::NkGuiIconDraw::Fallback` | `nkgui::NkGuiIconDraw::NK_GuiIconDraw_Fallback` | valeur d'énumération |
| `nkgui::NkGuiIconDraw::Glyph` | `nkgui::NkGuiIconDraw::NK_GuiIconDraw_Glyph` | valeur d'énumération |
| `nkgui::NkGuiIconDraw::None` | `nkgui::NkGuiIconDraw::NK_GuiIconDraw_None` | valeur d'énumération |
| `nkgui::NkGuiIconKind::Bitmap` | `nkgui::NkGuiIconKind::NK_GuiIconKind_Bitmap` | valeur d'énumération |
| `nkgui::NkGuiIconKind::Path` | `nkgui::NkGuiIconKind::NK_GuiIconKind_Path` | valeur d'énumération |
| `nkgui::NkGuiInputFlags::CharsDecimal` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_Chars_Decimal` | valeur d'énumération |
| `nkgui::NkGuiInputFlags::CharsHex` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_Chars_Hex` | valeur d'énumération |
| `nkgui::NkGuiInputFlags::NoBlank` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_No_Blank` | valeur d'énumération |
| `nkgui::NkGuiInputFlags::None` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_None` | valeur d'énumération |
| `nkgui::NkGuiInputFlags::Password` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_Password` | valeur d'énumération |
| `nkgui::NkGuiInputFlags::ReadOnly` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_Read_Only` | valeur d'énumération |
| `nkgui::NkGuiInputFlags::Uppercase` | `nkgui::NkGuiInputFlags::NK_GuiInputFlags_Uppercase` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Activer` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Enable` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Basculer` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Toggle` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Cacher` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Hide` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Desactiver` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Disable` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Differer` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Defer` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Emettre` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Emit` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Fermer` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Close` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Focaliser` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Focus` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Message` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Message` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Montrer` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Show` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Notifier` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Notify` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Ouvrir` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Open` | valeur d'énumération |
| `nkgui::NkGuiInstruction::PoserPropriete` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Set_Property` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Retour` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Return` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Service` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Service` | valeur d'énumération |
| `nkgui::NkGuiInstruction::Theme` | `nkgui::NkGuiInstruction::NK_GuiInstruction_Theme` | valeur d'énumération |
| `nkgui::NkGuiInteract::DockTarget` | `nkgui::NkGuiInteract::NK_GuiInteract_Dock_Target` | valeur d'énumération |
| `nkgui::NkGuiInteract::DragSplitter` | `nkgui::NkGuiInteract::NK_GuiInteract_Drag_Splitter` | valeur d'énumération |
| `nkgui::NkGuiInteract::DragTab` | `nkgui::NkGuiInteract::NK_GuiInteract_Drag_Tab` | valeur d'énumération |
| `nkgui::NkGuiInteract::EditWidget` | `nkgui::NkGuiInteract::NK_GuiInteract_Edit_Widget` | valeur d'énumération |
| `nkgui::NkGuiInteract::HoverWidget` | `nkgui::NkGuiInteract::NK_GuiInteract_Hover_Widget` | valeur d'énumération |
| `nkgui::NkGuiInteract::MoveWindow` | `nkgui::NkGuiInteract::NK_GuiInteract_Move_Window` | valeur d'énumération |
| `nkgui::NkGuiInteract::None` | `nkgui::NkGuiInteract::NK_GuiInteract_None` | valeur d'énumération |
| `nkgui::NkGuiInteract::ResizeWindow` | `nkgui::NkGuiInteract::NK_GuiInteract_Resize_Window` | valeur d'énumération |
| `nkgui::NkGuiKey::A` | `nkgui::NkGuiKey::NK_GuiKey_A` | valeur d'énumération |
| `nkgui::NkGuiKey::B` | `nkgui::NkGuiKey::NK_GuiKey_B` | valeur d'énumération |
| `nkgui::NkGuiKey::Backslash` | `nkgui::NkGuiKey::NK_GuiKey_Backslash` | valeur d'énumération |
| `nkgui::NkGuiKey::Backspace` | `nkgui::NkGuiKey::NK_GuiKey_Backspace` | valeur d'énumération |
| `nkgui::NkGuiKey::C` | `nkgui::NkGuiKey::NK_GuiKey_C` | valeur d'énumération |
| `nkgui::NkGuiKey::Comma` | `nkgui::NkGuiKey::NK_GuiKey_Comma` | valeur d'énumération |
| `nkgui::NkGuiKey::Count` | `nkgui::NkGuiKey::NK_GuiKey_Count` | valeur d'énumération |
| `nkgui::NkGuiKey::D` | `nkgui::NkGuiKey::NK_GuiKey_D` | valeur d'énumération |
| `nkgui::NkGuiKey::Delete` | `nkgui::NkGuiKey::NK_GuiKey_Delete` | valeur d'énumération |
| `nkgui::NkGuiKey::Down` | `nkgui::NkGuiKey::NK_GuiKey_Down` | valeur d'énumération |
| `nkgui::NkGuiKey::E` | `nkgui::NkGuiKey::NK_GuiKey_E` | valeur d'énumération |
| `nkgui::NkGuiKey::End` | `nkgui::NkGuiKey::NK_GuiKey_End` | valeur d'énumération |
| `nkgui::NkGuiKey::Enter` | `nkgui::NkGuiKey::NK_GuiKey_Enter` | valeur d'énumération |
| `nkgui::NkGuiKey::Equal` | `nkgui::NkGuiKey::NK_GuiKey_Equal` | valeur d'énumération |
| `nkgui::NkGuiKey::Escape` | `nkgui::NkGuiKey::NK_GuiKey_Escape` | valeur d'énumération |
| `nkgui::NkGuiKey::F` | `nkgui::NkGuiKey::NK_GuiKey_F` | valeur d'énumération |
| `nkgui::NkGuiKey::F12` | `nkgui::NkGuiKey::NK_GuiKey_F12` | valeur d'énumération |
| `nkgui::NkGuiKey::F2` | `nkgui::NkGuiKey::NK_GuiKey_F2` | valeur d'énumération |
| `nkgui::NkGuiKey::F5` | `nkgui::NkGuiKey::NK_GuiKey_F5` | valeur d'énumération |
| `nkgui::NkGuiKey::F8` | `nkgui::NkGuiKey::NK_GuiKey_F8` | valeur d'énumération |
| `nkgui::NkGuiKey::G` | `nkgui::NkGuiKey::NK_GuiKey_G` | valeur d'énumération |
| `nkgui::NkGuiKey::H` | `nkgui::NkGuiKey::NK_GuiKey_H` | valeur d'énumération |
| `nkgui::NkGuiKey::Home` | `nkgui::NkGuiKey::NK_GuiKey_Home` | valeur d'énumération |
| `nkgui::NkGuiKey::I` | `nkgui::NkGuiKey::NK_GuiKey_I` | valeur d'énumération |
| `nkgui::NkGuiKey::J` | `nkgui::NkGuiKey::NK_GuiKey_J` | valeur d'énumération |
| `nkgui::NkGuiKey::K` | `nkgui::NkGuiKey::NK_GuiKey_K` | valeur d'énumération |
| `nkgui::NkGuiKey::Kp0` | `nkgui::NkGuiKey::NK_GuiKey_Kp_0` | valeur d'énumération |
| `nkgui::NkGuiKey::Kp1` | `nkgui::NkGuiKey::NK_GuiKey_Kp_1` | valeur d'énumération |
| `nkgui::NkGuiKey::Kp2` | `nkgui::NkGuiKey::NK_GuiKey_Kp_2` | valeur d'énumération |
| `nkgui::NkGuiKey::Kp3` | `nkgui::NkGuiKey::NK_GuiKey_Kp_3` | valeur d'énumération |
| `nkgui::NkGuiKey::Kp4` | `nkgui::NkGuiKey::NK_GuiKey_Kp_4` | valeur d'énumération |
| `nkgui::NkGuiKey::Kp5` | `nkgui::NkGuiKey::NK_GuiKey_Kp_5` | valeur d'énumération |
| `nkgui::NkGuiKey::Kp6` | `nkgui::NkGuiKey::NK_GuiKey_Kp_6` | valeur d'énumération |
| `nkgui::NkGuiKey::Kp7` | `nkgui::NkGuiKey::NK_GuiKey_Kp_7` | valeur d'énumération |
| `nkgui::NkGuiKey::Kp8` | `nkgui::NkGuiKey::NK_GuiKey_Kp_8` | valeur d'énumération |
| `nkgui::NkGuiKey::Kp9` | `nkgui::NkGuiKey::NK_GuiKey_Kp_9` | valeur d'énumération |
| `nkgui::NkGuiKey::KpPoint` | `nkgui::NkGuiKey::NK_GuiKey_Kp_Point` | valeur d'énumération |
| `nkgui::NkGuiKey::L` | `nkgui::NkGuiKey::NK_GuiKey_L` | valeur d'énumération |
| `nkgui::NkGuiKey::LBracket` | `nkgui::NkGuiKey::NK_GuiKey_L_Bracket` | valeur d'énumération |
| `nkgui::NkGuiKey::Left` | `nkgui::NkGuiKey::NK_GuiKey_Left` | valeur d'énumération |
| `nkgui::NkGuiKey::M` | `nkgui::NkGuiKey::NK_GuiKey_M` | valeur d'énumération |
| `nkgui::NkGuiKey::Minus` | `nkgui::NkGuiKey::NK_GuiKey_Minus` | valeur d'énumération |
| `nkgui::NkGuiKey::N` | `nkgui::NkGuiKey::NK_GuiKey_N` | valeur d'énumération |
| `nkgui::NkGuiKey::Num0` | `nkgui::NkGuiKey::NK_GuiKey_Num_0` | valeur d'énumération |
| `nkgui::NkGuiKey::Num1` | `nkgui::NkGuiKey::NK_GuiKey_Num_1` | valeur d'énumération |
| `nkgui::NkGuiKey::Num2` | `nkgui::NkGuiKey::NK_GuiKey_Num_2` | valeur d'énumération |
| `nkgui::NkGuiKey::Num3` | `nkgui::NkGuiKey::NK_GuiKey_Num_3` | valeur d'énumération |
| `nkgui::NkGuiKey::Num4` | `nkgui::NkGuiKey::NK_GuiKey_Num_4` | valeur d'énumération |
| `nkgui::NkGuiKey::Num5` | `nkgui::NkGuiKey::NK_GuiKey_Num_5` | valeur d'énumération |
| `nkgui::NkGuiKey::Num6` | `nkgui::NkGuiKey::NK_GuiKey_Num_6` | valeur d'énumération |
| `nkgui::NkGuiKey::O` | `nkgui::NkGuiKey::NK_GuiKey_O` | valeur d'énumération |
| `nkgui::NkGuiKey::P` | `nkgui::NkGuiKey::NK_GuiKey_P` | valeur d'énumération |
| `nkgui::NkGuiKey::PageDown` | `nkgui::NkGuiKey::NK_GuiKey_Page_Down` | valeur d'énumération |
| `nkgui::NkGuiKey::PageUp` | `nkgui::NkGuiKey::NK_GuiKey_Page_Up` | valeur d'énumération |
| `nkgui::NkGuiKey::Period` | `nkgui::NkGuiKey::NK_GuiKey_Period` | valeur d'énumération |
| `nkgui::NkGuiKey::Q` | `nkgui::NkGuiKey::NK_GuiKey_Q` | valeur d'énumération |
| `nkgui::NkGuiKey::R` | `nkgui::NkGuiKey::NK_GuiKey_R` | valeur d'énumération |
| `nkgui::NkGuiKey::RBracket` | `nkgui::NkGuiKey::NK_GuiKey_R_Bracket` | valeur d'énumération |
| `nkgui::NkGuiKey::Right` | `nkgui::NkGuiKey::NK_GuiKey_Right` | valeur d'énumération |
| `nkgui::NkGuiKey::S` | `nkgui::NkGuiKey::NK_GuiKey_S` | valeur d'énumération |
| `nkgui::NkGuiKey::Slash` | `nkgui::NkGuiKey::NK_GuiKey_Slash` | valeur d'énumération |
| `nkgui::NkGuiKey::Space` | `nkgui::NkGuiKey::NK_GuiKey_Space` | valeur d'énumération |
| `nkgui::NkGuiKey::T` | `nkgui::NkGuiKey::NK_GuiKey_T` | valeur d'énumération |
| `nkgui::NkGuiKey::Tab` | `nkgui::NkGuiKey::NK_GuiKey_Tab` | valeur d'énumération |
| `nkgui::NkGuiKey::U` | `nkgui::NkGuiKey::NK_GuiKey_U` | valeur d'énumération |
| `nkgui::NkGuiKey::Up` | `nkgui::NkGuiKey::NK_GuiKey_Up` | valeur d'énumération |
| `nkgui::NkGuiKey::V` | `nkgui::NkGuiKey::NK_GuiKey_V` | valeur d'énumération |
| `nkgui::NkGuiKey::W` | `nkgui::NkGuiKey::NK_GuiKey_W` | valeur d'énumération |
| `nkgui::NkGuiKey::X` | `nkgui::NkGuiKey::NK_GuiKey_X` | valeur d'énumération |
| `nkgui::NkGuiKey::Y` | `nkgui::NkGuiKey::NK_GuiKey_Y` | valeur d'énumération |
| `nkgui::NkGuiKey::Z` | `nkgui::NkGuiKey::NK_GuiKey_Z` | valeur d'énumération |
| `nkgui::NkGuiKeyMod::Alt` | `nkgui::NkGuiKeyMod::NK_GuiKeyMod_Alt` | valeur d'énumération |
| `nkgui::NkGuiKeyMod::Ctrl` | `nkgui::NkGuiKeyMod::NK_GuiKeyMod_Ctrl` | valeur d'énumération |
| `nkgui::NkGuiKeyMod::None` | `nkgui::NkGuiKeyMod::NK_GuiKeyMod_None` | valeur d'énumération |
| `nkgui::NkGuiKeyMod::Shift` | `nkgui::NkGuiKeyMod::NK_GuiKeyMod_Shift` | valeur d'énumération |
| `nkgui::NkGuiNature::BarreMenus` | `nkgui::NkGuiNature::NK_GuiNature_Menu_Bar` | valeur d'énumération |
| `nkgui::NkGuiNature::Bouton` | `nkgui::NkGuiNature::NK_GuiNature_Button` | valeur d'énumération |
| `nkgui::NkGuiNature::Case` | `nkgui::NkGuiNature::NK_GuiNature_Checkbox` | valeur d'énumération |
| `nkgui::NkGuiNature::Champ` | `nkgui::NkGuiNature::NK_GuiNature_Field` | valeur d'énumération |
| `nkgui::NkGuiNature::Count` | `nkgui::NkGuiNature::NK_GuiNature_Count` | valeur d'énumération |
| `nkgui::NkGuiNature::Element` | `nkgui::NkGuiNature::NK_GuiNature_Element` | valeur d'énumération |
| `nkgui::NkGuiNature::EntreeMenu` | `nkgui::NkGuiNature::NK_GuiNature_Menu_Entry` | valeur d'énumération |
| `nkgui::NkGuiNature::Fenetre` | `nkgui::NkGuiNature::NK_GuiNature_Window` | valeur d'énumération |
| `nkgui::NkGuiNature::Inconnu` | `nkgui::NkGuiNature::NK_GuiNature_Unknown` | valeur d'énumération |
| `nkgui::NkGuiNature::Menu` | `nkgui::NkGuiNature::NK_GuiNature_Menu` | valeur d'énumération |
| `nkgui::NkGuiNature::Mesure` | `nkgui::NkGuiNature::NK_GuiNature_Measure` | valeur d'énumération |
| `nkgui::NkGuiNature::Onglet` | `nkgui::NkGuiNature::NK_GuiNature_Tab` | valeur d'énumération |
| `nkgui::NkGuiNature::Panneau` | `nkgui::NkGuiNature::NK_GuiNature_Panel` | valeur d'énumération |
| `nkgui::NkGuiNature::Region` | `nkgui::NkGuiNature::NK_GuiNature_Region` | valeur d'énumération |
| `nkgui::NkGuiNature::Reglage` | `nkgui::NkGuiNature::NK_GuiNature_Setting` | valeur d'énumération |
| `nkgui::NkGuiNature::Section` | `nkgui::NkGuiNature::NK_GuiNature_Section` | valeur d'énumération |
| `nkgui::NkGuiNature::Separateur` | `nkgui::NkGuiNature::NK_GuiNature_Separator` | valeur d'énumération |
| `nkgui::NkGuiNature::Texte` | `nkgui::NkGuiNature::NK_GuiNature_Text` | valeur d'énumération |
| `nkgui::NkGuiNavDirection::Aucune` | `nkgui::NkGuiNavDirection::NK_GuiNavDirection_None` | valeur d'énumération |
| `nkgui::NkGuiNavDirection::Bas` | `nkgui::NkGuiNavDirection::NK_GuiNavDirection_Down` | valeur d'énumération |
| `nkgui::NkGuiNavDirection::Droite` | `nkgui::NkGuiNavDirection::NK_GuiNavDirection_Right` | valeur d'énumération |
| `nkgui::NkGuiNavDirection::Gauche` | `nkgui::NkGuiNavDirection::NK_GuiNavDirection_Left` | valeur d'énumération |
| `nkgui::NkGuiNavDirection::Haut` | `nkgui::NkGuiNavDirection::NK_GuiNavDirection_Up` | valeur d'énumération |
| `nkgui::NkGuiRole::Aspect` | `nkgui::NkGuiRole::NK_GuiRole_Aspect` | valeur d'énumération |
| `nkgui::NkGuiRole::Badge` | `nkgui::NkGuiRole::NK_GuiRole_Badge` | valeur d'énumération |
| `nkgui::NkGuiRole::Button` | `nkgui::NkGuiRole::NK_GuiRole_Button` | valeur d'énumération |
| `nkgui::NkGuiRole::Canvas` | `nkgui::NkGuiRole::NK_GuiRole_Canvas` | valeur d'énumération |
| `nkgui::NkGuiRole::Center` | `nkgui::NkGuiRole::NK_GuiRole_Center` | valeur d'énumération |
| `nkgui::NkGuiRole::Chart` | `nkgui::NkGuiRole::NK_GuiRole_Chart` | valeur d'énumération |
| `nkgui::NkGuiRole::Checkbox` | `nkgui::NkGuiRole::NK_GuiRole_Checkbox` | valeur d'énumération |
| `nkgui::NkGuiRole::ColorField` | `nkgui::NkGuiRole::NK_GuiRole_Color_Field` | valeur d'énumération |
| `nkgui::NkGuiRole::ContextMenu` | `nkgui::NkGuiRole::NK_GuiRole_Context_Menu` | valeur d'énumération |
| `nkgui::NkGuiRole::CurveField` | `nkgui::NkGuiRole::NK_GuiRole_Curve_Field` | valeur d'énumération |
| `nkgui::NkGuiRole::DockSpace` | `nkgui::NkGuiRole::NK_GuiRole_Dock_Space` | valeur d'énumération |
| `nkgui::NkGuiRole::Drag` | `nkgui::NkGuiRole::NK_GuiRole_Drag` | valeur d'énumération |
| `nkgui::NkGuiRole::Dropdown` | `nkgui::NkGuiRole::NK_GuiRole_Dropdown` | valeur d'énumération |
| `nkgui::NkGuiRole::Expander` | `nkgui::NkGuiRole::NK_GuiRole_Expander` | valeur d'énumération |
| `nkgui::NkGuiRole::Flow` | `nkgui::NkGuiRole::NK_GuiRole_Flow` | valeur d'énumération |
| `nkgui::NkGuiRole::Grid` | `nkgui::NkGuiRole::NK_GuiRole_Grid` | valeur d'énumération |
| `nkgui::NkGuiRole::Group` | `nkgui::NkGuiRole::NK_GuiRole_Group` | valeur d'énumération |
| `nkgui::NkGuiRole::HBox` | `nkgui::NkGuiRole::NK_GuiRole_H_Box` | valeur d'énumération |
| `nkgui::NkGuiRole::Host` | `nkgui::NkGuiRole::NK_GuiRole_Host` | valeur d'énumération |
| `nkgui::NkGuiRole::Image` | `nkgui::NkGuiRole::NK_GuiRole_Image` | valeur d'énumération |
| `nkgui::NkGuiRole::ImageButton` | `nkgui::NkGuiRole::NK_GuiRole_Image_Button` | valeur d'énumération |
| `nkgui::NkGuiRole::Inconnu` | `nkgui::NkGuiRole::NK_GuiRole_Unknown` | valeur d'énumération |
| `nkgui::NkGuiRole::Item` | `nkgui::NkGuiRole::NK_GuiRole_Item` | valeur d'énumération |
| `nkgui::NkGuiRole::KeyDiamond` | `nkgui::NkGuiRole::NK_GuiRole_Key_Diamond` | valeur d'énumération |
| `nkgui::NkGuiRole::ListBox` | `nkgui::NkGuiRole::NK_GuiRole_List_Box` | valeur d'énumération |
| `nkgui::NkGuiRole::Menu` | `nkgui::NkGuiRole::NK_GuiRole_Menu` | valeur d'énumération |
| `nkgui::NkGuiRole::MenuBar` | `nkgui::NkGuiRole::NK_GuiRole_Menu_Bar` | valeur d'énumération |
| `nkgui::NkGuiRole::MenuItem` | `nkgui::NkGuiRole::NK_GuiRole_Menu_Item` | valeur d'énumération |
| `nkgui::NkGuiRole::NumberField` | `nkgui::NkGuiRole::NK_GuiRole_Number_Field` | valeur d'énumération |
| `nkgui::NkGuiRole::Overlay` | `nkgui::NkGuiRole::NK_GuiRole_Overlay` | valeur d'énumération |
| `nkgui::NkGuiRole::Padding` | `nkgui::NkGuiRole::NK_GuiRole_Padding` | valeur d'énumération |
| `nkgui::NkGuiRole::Panel` | `nkgui::NkGuiRole::NK_GuiRole_Panel` | valeur d'énumération |
| `nkgui::NkGuiRole::Progress` | `nkgui::NkGuiRole::NK_GuiRole_Progress` | valeur d'énumération |
| `nkgui::NkGuiRole::RadioGroup` | `nkgui::NkGuiRole::NK_GuiRole_Radio_Group` | valeur d'énumération |
| `nkgui::NkGuiRole::RepeatButton` | `nkgui::NkGuiRole::NK_GuiRole_Repeat_Button` | valeur d'énumération |
| `nkgui::NkGuiRole::Scroll` | `nkgui::NkGuiRole::NK_GuiRole_Scroll` | valeur d'énumération |
| `nkgui::NkGuiRole::Separator` | `nkgui::NkGuiRole::NK_GuiRole_Separator` | valeur d'énumération |
| `nkgui::NkGuiRole::Slider` | `nkgui::NkGuiRole::NK_GuiRole_Slider` | valeur d'énumération |
| `nkgui::NkGuiRole::Spacer` | `nkgui::NkGuiRole::NK_GuiRole_Spacer` | valeur d'énumération |
| `nkgui::NkGuiRole::SplitButton` | `nkgui::NkGuiRole::NK_GuiRole_Split_Button` | valeur d'énumération |
| `nkgui::NkGuiRole::Splitter` | `nkgui::NkGuiRole::NK_GuiRole_Splitter` | valeur d'énumération |
| `nkgui::NkGuiRole::Stack` | `nkgui::NkGuiRole::NK_GuiRole_Stack` | valeur d'énumération |
| `nkgui::NkGuiRole::Switch` | `nkgui::NkGuiRole::NK_GuiRole_Switch` | valeur d'énumération |
| `nkgui::NkGuiRole::TabBar` | `nkgui::NkGuiRole::NK_GuiRole_Tab_Bar` | valeur d'énumération |
| `nkgui::NkGuiRole::Table` | `nkgui::NkGuiRole::NK_GuiRole_Table` | valeur d'énumération |
| `nkgui::NkGuiRole::Text` | `nkgui::NkGuiRole::NK_GuiRole_Text` | valeur d'énumération |
| `nkgui::NkGuiRole::TextField` | `nkgui::NkGuiRole::NK_GuiRole_Text_Field` | valeur d'énumération |
| `nkgui::NkGuiRole::Tile` | `nkgui::NkGuiRole::NK_GuiRole_Tile` | valeur d'énumération |
| `nkgui::NkGuiRole::TimecodeField` | `nkgui::NkGuiRole::NK_GuiRole_Timecode_Field` | valeur d'énumération |
| `nkgui::NkGuiRole::ToggleButton` | `nkgui::NkGuiRole::NK_GuiRole_Toggle_Button` | valeur d'énumération |
| `nkgui::NkGuiRole::TokenField` | `nkgui::NkGuiRole::NK_GuiRole_Token_Field` | valeur d'énumération |
| `nkgui::NkGuiRole::TreeItem` | `nkgui::NkGuiRole::NK_GuiRole_Tree_Item` | valeur d'énumération |
| `nkgui::NkGuiRole::VBox` | `nkgui::NkGuiRole::NK_GuiRole_V_Box` | valeur d'énumération |
| `nkgui::NkGuiRole::VectorField` | `nkgui::NkGuiRole::NK_GuiRole_Vector_Field` | valeur d'énumération |
| `nkgui::NkGuiRole::Window` | `nkgui::NkGuiRole::NK_GuiRole_Window` | valeur d'énumération |
| `nkgui::NkGuiSelectFlags::MultiSelect` | `nkgui::NkGuiSelectFlags::NK_GuiSelectFlags_Multi_Select` | valeur d'énumération |
| `nkgui::NkGuiSelectFlags::None` | `nkgui::NkGuiSelectFlags::NK_GuiSelectFlags_None` | valeur d'énumération |
| `nkgui::NkGuiStyleKind::Button` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Button` | valeur d'énumération |
| `nkgui::NkGuiStyleKind::CheckMark` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Check_Mark` | valeur d'énumération |
| `nkgui::NkGuiStyleKind::Count` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Count` | valeur d'énumération |
| `nkgui::NkGuiStyleKind::DockTarget` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Dock_Target` | valeur d'énumération |
| `nkgui::NkGuiStyleKind::FrameBg` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Frame_Bg` | valeur d'énumération |
| `nkgui::NkGuiStyleKind::Header` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Header` | valeur d'énumération |
| `nkgui::NkGuiStyleKind::Selectable` | `nkgui::NkGuiStyleKind::NK_GuiStyleKind_Selectable` | valeur d'énumération |
| `nkgui::NkGuiTableFlags::Borders` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Borders` | valeur d'énumération |
| `nkgui::NkGuiTableFlags::Header` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Header` | valeur d'énumération |
| `nkgui::NkGuiTableFlags::None` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_None` | valeur d'énumération |
| `nkgui::NkGuiTableFlags::Resizable` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Resizable` | valeur d'énumération |
| `nkgui::NkGuiTableFlags::ResizableOuter` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Resizable_Outer` | valeur d'énumération |
| `nkgui::NkGuiTableFlags::RowBg` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Row_Bg` | valeur d'énumération |
| `nkgui::NkGuiTableFlags::Sortable` | `nkgui::NkGuiTableFlags::NK_GuiTableFlags_Sortable` | valeur d'énumération |
| `nkgui::NkGuiTokenType::Color` | `nkgui::NkGuiTokenType::NK_GuiTokenType_Color` | valeur d'énumération |
| `nkgui::NkGuiTokenType::Scalar` | `nkgui::NkGuiTokenType::NK_GuiTokenType_Scalar` | valeur d'énumération |
| `nkgui::NkGuiValeur::Type::Booleen` | `nkgui::NkGuiValue::Type::NK_GuiValue_Boolean` | valeur d'énumération |
| `nkgui::NkGuiValeur::Type::Jeton` | `nkgui::NkGuiValue::Type::NK_GuiValue_Token` | valeur d'énumération |
| `nkgui::NkGuiValeur::Type::Nombre` | `nkgui::NkGuiValue::Type::NK_GuiValue_Number` | valeur d'énumération |
| `nkgui::NkGuiVarianteTheme::Clair` | `nkgui::NkGuiThemeVariant::NK_GuiThemeVariant_Light` | valeur d'énumération |
| `nkgui::NkGuiVarianteTheme::Sombre` | `nkgui::NkGuiThemeVariant::NK_GuiThemeVariant_Dark` | valeur d'énumération |
| `nkgui::NkGuiWindowFlags::NoClose` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Close` | valeur d'énumération |
| `nkgui::NkGuiWindowFlags::NoCollapse` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Collapse` | valeur d'énumération |
| `nkgui::NkGuiWindowFlags::NoMove` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Move` | valeur d'énumération |
| `nkgui::NkGuiWindowFlags::None` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_None` | valeur d'énumération |
| `nkgui::NkGuiWindowFlags::NoResize` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Resize` | valeur d'énumération |
| `nkgui::NkGuiWindowFlags::NoScrollbar` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Scrollbar` | valeur d'énumération |
| `nkgui::NkGuiWindowFlags::NoTitleBar` | `nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Title_Bar` | valeur d'énumération |
| `nkgui::detail::NkGCatEntree` | `nkgui::detail::NkGCatEntry` | fonction |
| `nkgui::detail::NkGCatRemplirIntegres` | `nkgui::detail::NkGCatFillBuiltins` | fonction |
| `nkgui::detail::NkGCComportementsDe` | `nkgui::detail::NkGCBehaviorsOf` | fonction |
| `nkgui::detail::NkGCCorps` | `nkgui::detail::NkGCBody` | fonction |
| `nkgui::detail::NkGCCorpsMut` | `nkgui::detail::NkGCBodyMut` | fonction |
| `nkgui::detail::NkGCDansLaPile` | `nkgui::detail::NkGCInStack` | fonction |
| `nkgui::detail::NkGCDevelopperCorps` | `nkgui::detail::NkGCExpandBody` | fonction |
| `nkgui::detail::NkGCMotEgal` | `nkgui::detail::NkGCWordEqual` | fonction |
| `nkgui::detail::NkGCPoserId` | `nkgui::detail::NkGCSetId` | fonction |
| `nkgui::detail::NkGCPrefixerIds` | `nkgui::detail::NkGCPrefixIds` | fonction |
| `nkgui::detail::NkGCReecrireCorps` | `nkgui::detail::NkGCRewriteBody` | fonction |
| `nkgui::detail::NkGCReecrireReferences` | `nkgui::detail::NkGCRewriteReferences` | fonction |
| `nkgui::detail::NkGCRemplirSlots` | `nkgui::detail::NkGCFillSlots` | fonction |
| `nkgui::detail::NkGCSurcharger` | `nkgui::detail::NkGCOverride` | fonction |
| `nkgui::detail::NkGCTrouver` | `nkgui::detail::NkGCFind` | fonction |
| `nkgui::detail::NkGDCorps` | `nkgui::detail::NkGDBody` | fonction |
| `nkgui::detail::NkGDEspace` | `nkgui::detail::NkGDSpace` | fonction |
| `nkgui::detail::NkGDLireDock` | `nkgui::detail::NkGDReadDock` | fonction |
| `nkgui::detail::NkGDLirePlatform` | `nkgui::detail::NkGDReadPlatform` | fonction |
| `nkgui::detail::NkGDMotEgal` | `nkgui::detail::NkGDWordEqual` | fonction |
| `nkgui::detail::NkGDNombre` | `nkgui::detail::NkGDCount` | fonction |
| `nkgui::detail::NkGEMotEgal` | `nkgui::detail::NkGEWordEqual` | fonction |
| `nkgui::detail::NkGGChaine` | `nkgui::detail::NkGGString` | fonction |
| `nkgui::detail::NkGGCouper` | `nkgui::detail::NkGGCut` | fonction |
| `nkgui::detail::NkGGEntree` | `nkgui::detail::NkGGInput` | fonction |
| `nkgui::detail::NkGGEspace` | `nkgui::detail::NkGGSpace` | fonction |
| `nkgui::detail::NkGGEstPur` | `nkgui::detail::NkGGIsPure` | fonction |
| `nkgui::detail::NkGGMotEgal` | `nkgui::detail::NkGGWordEqual` | fonction |
| `nkgui::detail::NkGIconesRegistre` | `nkgui::detail::NkGIconRegistry` | fonction |
| `nkgui::detail::NkGICorpsMut` | `nkgui::detail::NkGIBodyMut` | fonction |
| `nkgui::detail::NkGIDansLaPile` | `nkgui::detail::NkGIInStack` | fonction |
| `nkgui::detail::NkGIDossierDe` | `nkgui::detail::NkGIFolderOf` | fonction |
| `nkgui::detail::NkGIJoindre` | `nkgui::detail::NkGIJoin` | fonction |
| `nkgui::detail::NkGIMotEgal` | `nkgui::detail::NkGIWordEqual` | fonction |
| `nkgui::detail::NkGIResoudre` | `nkgui::detail::NkGIResolve` | fonction |
| `nkgui::detail::NkGJCorps` | `nkgui::detail::NkGJBody` | fonction |
| `nkgui::detail::NkGJetonsRegistre` | `nkgui::detail::NkGTokenRegistry` | fonction |
| `nkgui::detail::NkGJMotEgal` | `nkgui::detail::NkGJWordEqual` | fonction |
| `nkgui::detail::NkGJTexteNu` | `nkgui::detail::NkGJBareText` | fonction |
| `nkgui::detail::NkGuiParcourirCommandes` | `nkgui::detail::NkGuiWalkCommands` | fonction |
| `nkgui::MenuBarOuvrirPuits` | `nkgui::MenuBarOpenSink` | fonction |
| `nkgui::NkCjkALaDemande` | `nkgui::NkCjkOnDemand` | fonction |
| `nkgui::NkEstIdeogramme` | `nkgui::NkIsIdeogram` | fonction |
| `nkgui::NkGBooleen` | `nkgui::NkGBoolean` | fonction |
| `nkgui::NkGCibleMutable` | `nkgui::NkGMutableTarget` | fonction |
| `nkgui::NkGCouper` | `nkgui::NkGCut` | fonction |
| `nkgui::NkGEstApparence` | `nkgui::NkGIsAppearance` | fonction |
| `nkgui::NkGLibelle` | `nkgui::NkGLabel` | fonction |
| `nkgui::NkGListeChaines` | `nkgui::NkGStringList` | fonction |
| `nkgui::NkGListeCompte` | `nkgui::NkGListCount` | fonction |
| `nkgui::NkGListeNombres` | `nkgui::NkGNumberList` | fonction |
| `nkgui::NkGMonteCorps` | `nkgui::NkGMountBody` | fonction |
| `nkgui::NkGMotEgal` | `nkgui::NkGWordEqual` | fonction |
| `nkgui::NkGNombre` | `nkgui::NkGCount` | fonction |
| `nkgui::NkGNombresDansLexeme` | `nkgui::NkGNumbersInLexeme` | fonction |
| `nkgui::NkGTexte` | `nkgui::NkGText` | fonction |
| `nkgui::NkGTexteStable` | `nkgui::NkGStableText` | fonction |
| `nkgui::NkGuiBandeFixeDebut` | `nkgui::NkGuiFixedBandStart` | fonction |
| `nkgui::NkGuiBandeFixeFin` | `nkgui::NkGuiFixedBandEnd` | fonction |
| `nkgui::NkGuiBasVisible` | `nkgui::NkGuiBottomVisible` | fonction |
| `nkgui::NkGuiBulleDecouper` | `nkgui::NkGuiBubbleSplit` | fonction |
| `nkgui::NkGuiBulleLargeurMax` | `nkgui::NkGuiBubbleMaxWidth` | fonction |
| `nkgui::NkGuiCatalogueAjouterGreffon` | `nkgui::NkGuiCatalogAddPlugin` | fonction |
| `nkgui::NkGuiCatalogueGlobal` | `nkgui::NkGuiGlobalCatalog` | fonction |
| `nkgui::NkGuiCatalogueVerifier` | `nkgui::NkGuiCatalogCheck` | fonction |
| `nkgui::NkGuiCercleSegs` | `nkgui::NkGuiCircleSegs` | fonction |
| `nkgui::NkGuiChargerSurcharges` | `nkgui::NkGuiLoadOverrides` | fonction |
| `nkgui::NkGuiChargeurImagePose` | `nkgui::NkGuiImageLoaderSet` | fonction |
| `nkgui::NkGuiCibleCompilee` | `nkgui::NkGuiCompiledTarget` | fonction |
| `nkgui::NkGuiCibleCourante` | `nkgui::NkGuiCurrentTarget` | fonction |
| `nkgui::NkGuiCibleDepuisNom` | `nkgui::NkGuiTargetFromName` | fonction |
| `nkgui::NkGuiCodeLangue` | `nkgui::NkGuiLanguageCode` | fonction |
| `nkgui::NkGuiCompilerGraphe` | `nkgui::NkGuiCompileGraph` | fonction |
| `nkgui::NkGuiCouleur` | `nkgui::NkGuiColor` | fonction |
| `nkgui::NkGuiCouleurDepuisLexeme` | `nkgui::NkGuiColorFromLexeme` | fonction |
| `nkgui::NkGuiDevelopperComposants` | `nkgui::NkGuiExpandComponents` | fonction |
| `nkgui::NkGuiDrapeau` | `nkgui::NkGuiFlag` | fonction |
| `nkgui::NkGuiEcouteursPoses` | `nkgui::NkGuiListenersSet` | fonction |
| `nkgui::NkGuiEnumererCommandes` | `nkgui::NkGuiEnumerateCommands` | fonction |
| `nkgui::NkGuiEstAbsolu` | `nkgui::NkGuiIsAbsolute` | fonction |
| `nkgui::NkGuiEtatDepuisLexeme` | `nkgui::NkGuiStateFromLexeme` | fonction |
| `nkgui::NkGuiEtatEstRepos` | `nkgui::NkGuiStateIsRest` | fonction |
| `nkgui::NkGuiEtatsTexte` | `nkgui::NkGuiStatesText` | fonction |
| `nkgui::NkGuiEvenementADesSources` | `nkgui::NkGuiEventHasSources` | fonction |
| `nkgui::NkGuiEvenementDepuisNom` | `nkgui::NkGuiEventFromName` | fonction |
| `nkgui::NkGuiFormaterCleCourbe` | `nkgui::NkGuiFormatCurveKey` | fonction |
| `nkgui::NkGuiFormeStable` | `nkgui::NkGuiStableShape` | fonction |
| `nkgui::NkGuiHachurer` | `nkgui::NkGuiHatch` | fonction |
| `nkgui::NkGuiIconesPosees` | `nkgui::NkGuiIconsSet` | fonction |
| `nkgui::NkGuiImagesOublier` | `nkgui::NkGuiImagesForget` | fonction |
| `nkgui::NkGuiImagesReleve` | `nkgui::NkGuiImagesSnapshot` | fonction |
| `nkgui::NkGuiImagesRemiseAZero` | `nkgui::NkGuiImagesResetToZero` | fonction |
| `nkgui::NkGuiIntrospectActif` | `nkgui::NkGuiIntrospectActive` | fonction |
| `nkgui::NkGuiIntrospectActiver` | `nkgui::NkGuiIntrospectEnable` | fonction |
| `nkgui::NkGuiIntrospectEcrire` | `nkgui::NkGuiIntrospectWrite` | fonction |
| `nkgui::NkGuiIntrospectTrouver` | `nkgui::NkGuiIntrospectFind` | fonction |
| `nkgui::NkGuiIntrospectTrouverCle` | `nkgui::NkGuiIntrospectFindKey` | fonction |
| `nkgui::NkGuiJetonsPoses` | `nkgui::NkGuiTokensSet` | fonction |
| `nkgui::NkGuiLangue` | `nkgui::NkGuiLanguage` | fonction |
| `nkgui::NkGuiLanguesReleve` | `nkgui::NkGuiLanguagesSnapshot` | fonction |
| `nkgui::NkGuiLanguesRemiseAZero` | `nkgui::NkGuiLanguagesResetToZero` | fonction |
| `nkgui::NkGuiLireApparenceRepos` | `nkgui::NkGuiReadRestAppearance` | fonction |
| `nkgui::NkGuiLireDispositions` | `nkgui::NkGuiReadLayouts` | fonction |
| `nkgui::NkGuiLirePlacement` | `nkgui::NkGuiReadPlacement` | fonction |
| `nkgui::NkGuiLireTailleRelative` | `nkgui::NkGuiReadRelativeSize` | fonction |
| `nkgui::NkGuiLireTheme` | `nkgui::NkGuiReadTheme` | fonction |
| `nkgui::NkGuiMenuBarPolitique` | `nkgui::NkGuiMenuBarPolicy` | fonction |
| `nkgui::NkGuiMonterPatron` | `nkgui::NkGuiMountPattern` | fonction |
| `nkgui::NkGuiMonteur::MonterDansTaille` | `nkgui::NkGuiBuilder::MountInSize` | fonction |
| `nkgui::NkGuiNatureNom` | `nkgui::NkGuiNatureName` | fonction |
| `nkgui::NkGuiNavAvancer` | `nkgui::NkGuiNavAdvance` | fonction |
| `nkgui::NkGuiNavDessiner` | `nkgui::NkGuiNavDraw` | fonction |
| `nkgui::NkGuiNavSourisBougee` | `nkgui::NkGuiNavMouseMoved` | fonction |
| `nkgui::NkGuiNomCible` | `nkgui::NkGuiTargetName` | fonction |
| `nkgui::NkGuiNomCote` | `nkgui::NkGuiSideName` | fonction |
| `nkgui::NkGuiNomDeFamille` | `nkgui::NkGuiFamilyName` | fonction |
| `nkgui::NkGuiNomEtat` | `nkgui::NkGuiStateName` | fonction |
| `nkgui::NkGuiNomEvenement` | `nkgui::NkGuiEventName` | fonction |
| `nkgui::NkGuiNomsLangues` | `nkgui::NkGuiLanguageNames` | fonction |
| `nkgui::NkGuiNoter` | `nkgui::NkGuiRecord` | fonction |
| `nkgui::NkGuiNoterMesure` | `nkgui::NkGuiRecordMeasure` | fonction |
| `nkgui::NkGuiOublierSurcharges` | `nkgui::NkGuiForgetOverrides` | fonction |
| `nkgui::NkGuiOublierTablesLangues` | `nkgui::NkGuiForgetLanguageTables` | fonction |
| `nkgui::NkGuiPeintureEffective` | `nkgui::NkGuiEffectivePaint` | fonction |
| `nkgui::NkGuiPolicesAppliquerDemandes` | `nkgui::NkGuiFontsApplyRequests` | fonction |
| `nkgui::NkGuiPolicesSignalerTexte` | `nkgui::NkGuiFontsReportText` | fonction |
| `nkgui::NkGuiPoserChargeurImage` | `nkgui::NkGuiSetImageLoader` | fonction |
| `nkgui::NkGuiPoserCible` | `nkgui::NkGuiSetTarget` | fonction |
| `nkgui::NkGuiPoserEcouteurs` | `nkgui::NkGuiSetListeners` | fonction |
| `nkgui::NkGuiPoserIcones` | `nkgui::NkGuiSetIcons` | fonction |
| `nkgui::NkGuiPoserJetons` | `nkgui::NkGuiSetTokens` | fonction |
| `nkgui::NkGuiPoserLangue` | `nkgui::NkGuiSetLanguage` | fonction |
| `nkgui::NkGuiPoserTableLangues` | `nkgui::NkGuiSetLanguageTable` | fonction |
| `nkgui::NkGuiRaccourciNormalise` | `nkgui::NkGuiNormalizedShortcut` | fonction |
| `nkgui::NkGuiRaccourciPeutPartir` | `nkgui::NkGuiShortcutCanFire` | fonction |
| `nkgui::NkGuiResoudreEtat` | `nkgui::NkGuiResolveState` | fonction |
| `nkgui::NkGuiResoudreImage` | `nkgui::NkGuiResolveImage` | fonction |
| `nkgui::NkGuiResoudreInclusions` | `nkgui::NkGuiResolveIncludes` | fonction |
| `nkgui::NkGuiRoleDepuisNom` | `nkgui::NkGuiRoleFromName` | fonction |
| `nkgui::NkGuiSondeBullesApresFin` | `nkgui::NkGuiBubbleProbeAfterEnd` | fonction |
| `nkgui::NkGuiSondeBullesAvantFin` | `nkgui::NkGuiBubbleProbeBeforeEnd` | fonction |
| `nkgui::NkGuiSondeBullesDebutImage` | `nkgui::NkGuiBubbleProbeFrameStart` | fonction |
| `nkgui::NkGuiSondeBullesEtat` | `nkgui::NkGuiBubbleProbeState` | fonction |
| `nkgui::NkGuiSondeBullesSouris` | `nkgui::NkGuiBubbleProbeMouse` | fonction |
| `nkgui::NkGuiSurcharger` | `nkgui::NkGuiOverride` | fonction |
| `nkgui::NkGuiTailleFluxIgnoree` | `nkgui::NkGuiFlowSizeIgnored` | fonction |
| `nkgui::NkGuiTexteLangue` | `nkgui::NkGuiLanguageText` | fonction |
| `nkgui::NkGuiTextUndoDe` | `nkgui::NkGuiTextUndoOf` | fonction |
| `nkgui::NkInscrireDifferee` | `nkgui::NkRegisterDeferred` | fonction |
| `nkgui::NkReglagesDeFace` | `nkgui::NkFaceSettings` | fonction |
| `nkgui::NkSetCjkALaDemande` | `nkgui::NkSetCjkOnDemand` | fonction |
| `nkgui::PoserDeuxChiffres` | `nkgui::PutTwoDigits` | fonction |
| `nkgui::TabBarOriente` | `nkgui::TabBarOriented` | fonction |
| `nkgui::detail::NkGCRenommage::Ajouter` | `nkgui::detail::NkGCRename::Add` | méthode |
| `nkgui::detail::NkGGGraphe::Broche` | `nkgui::detail::NkGGGraph::Pin` | méthode |
| `nkgui::detail::NkGGGraphe::FilDe` | `nkgui::detail::NkGGGraph::WireFrom` | méthode |
| `nkgui::detail::NkGGGraphe::FilVers` | `nkgui::detail::NkGGGraph::WireTo` | méthode |
| `nkgui::detail::NkGGGraphe::Trouver` | `nkgui::detail::NkGGGraph::Find` | méthode |
| `nkgui::detail::NkGGLecteur::Chaine` | `nkgui::detail::NkGGReader::String` | méthode |
| `nkgui::detail::NkGGLecteur::Fini` | `nkgui::detail::NkGGReader::Finished` | méthode |
| `nkgui::detail::NkGGLecteur::Identifiant` | `nkgui::detail::NkGGReader::Identifier` | méthode |
| `nkgui::detail::NkGGLecteur::Mot` | `nkgui::detail::NkGGReader::Word` | méthode |
| `nkgui::detail::NkGGLecteur::Regarder` | `nkgui::detail::NkGGReader::Look` | méthode |
| `nkgui::detail::NkGGLecteur::SauterEspaces` | `nkgui::detail::NkGGReader::SkipSpaces` | méthode |
| `nkgui::detail::NkGGLecteur::Valeur` | `nkgui::detail::NkGGReader::Value` | méthode |
| `nkgui::NkBandeDocument::Adopter` | `nkgui::NkDocumentBand::Adopt` | méthode |
| `nkgui::NkBandeDocument::Apres` | `nkgui::NkDocumentBand::After` | méthode |
| `nkgui::NkBandeDocument::ChargerDepuisFichier` | `nkgui::NkDocumentBand::LoadFromFile` | méthode |
| `nkgui::NkBandeDocument::Declencher` | `nkgui::NkDocumentBand::Trigger` | méthode |
| `nkgui::NkBandeDocument::ExecuterComportementsFiltres` | `nkgui::NkDocumentBand::RunFilteredBehaviors` | méthode |
| `nkgui::NkBandeDocument::Monter` | `nkgui::NkDocumentBand::Mount` | méthode |
| `nkgui::NkBandeDocument::MonterInterne` | `nkgui::NkDocumentBand::MountInternal` | méthode |
| `nkgui::NkBandeDocument::NkPrefixeRefus` | `nkgui::NkDocumentBand::NkRefusalPrefix` | méthode |
| `nkgui::NkBandeDocument::NoterLesChangements` | `nkgui::NkDocumentBand::NoteChanges` | méthode |
| `nkgui::NkBandeDocument::PeindreRefus` | `nkgui::NkDocumentBand::PaintRefusal` | méthode |
| `nkgui::NkBandeDocument::RemplirHote` | `nkgui::NkDocumentBand::FillHost` | méthode |
| `nkgui::NkBandeDocument::SurCallback` | `nkgui::NkDocumentBand::OnCallback` | méthode |
| `nkgui::NkGuiCatalogueRegistre::Ajouter` | `nkgui::NkGuiCatalogRegistry::Add` | méthode |
| `nkgui::NkGuiCatalogueRegistre::RetirerProvenance` | `nkgui::NkGuiCatalogRegistry::RemoveOrigin` | méthode |
| `nkgui::NkGuiCatalogueRegistre::Taille` | `nkgui::NkGuiCatalogRegistry::Size` | méthode |
| `nkgui::NkGuiCatalogueRegistre::Trouver` | `nkgui::NkGuiCatalogRegistry::Find` | méthode |
| `nkgui::NkGuiCatalogueRegistre::Vider` | `nkgui::NkGuiCatalogRegistry::Clear` | méthode |
| `nkgui::NkGuiContext::InputModale` | `nkgui::NkGuiContext::InputModal` | méthode |
| `nkgui::NkGuiContext::NoterFrappe` | `nkgui::NkGuiContext::NoteTyped` | méthode |
| `nkgui::NkGuiContext::PanneauAFocus` | `nkgui::NkGuiContext::FocusedPanel` | méthode |
| `nkgui::NkGuiContext::PanneauAuClavier` | `nkgui::NkGuiContext::KeyboardPanel` | méthode |
| `nkgui::NkGuiContext::PanneauCourant` | `nkgui::NkGuiContext::CurrentPanel` | méthode |
| `nkgui::NkGuiContext::PanneauDebut` | `nkgui::NkGuiContext::PanelStart` | méthode |
| `nkgui::NkGuiContext::PanneauFin` | `nkgui::NkGuiContext::PanelEnd` | méthode |
| `nkgui::NkGuiContext::PositionGeste` | `nkgui::NkGuiContext::PositionGesture` | méthode |
| `nkgui::NkGuiContext::SentinelleSouris` | `nkgui::NkGuiContext::MouseSentinel` | méthode |
| `nkgui::NkGuiContext::TexteEnFrappeHors` | `nkgui::NkGuiContext::TypedTextOutside` | méthode |
| `nkgui::NkGuiDrawList::AddConvexPolyLisse` | `nkgui::NkGuiDrawList::AddConvexPolySmooth` | méthode |
| `nkgui::NkGuiDrawList::AddPolylineLisse` | `nkgui::NkGuiDrawList::AddPolylineSmooth` | méthode |
| `nkgui::NkGuiDrawList::AddTextTourne` | `nkgui::NkGuiDrawList::AddTextRotated` | méthode |
| `nkgui::NkGuiDrawList::AddTextTransforme` | `nkgui::NkGuiDrawList::AddTextTransformed` | méthode |
| `nkgui::NkGuiDrawList::Tri` | `nkgui::NkGuiDrawList::Sort` | méthode |
| `nkgui::NkGuiDrawListRaster::Depaqueter` | `nkgui::NkGuiDrawListRaster::Unpack` | méthode |
| `nkgui::NkGuiDrawListRaster::Echantillon` | `nkgui::NkGuiDrawListRaster::Sample` | méthode |
| `nkgui::NkGuiDrawListRaster::Effacer` | `nkgui::NkGuiDrawListRaster::Erase` | méthode |
| `nkgui::NkGuiDrawListRaster::Hauteur` | `nkgui::NkGuiDrawListRaster::Height` | méthode |
| `nkgui::NkGuiDrawListRaster::HautGauche` | `nkgui::NkGuiDrawListRaster::TopLeft` | méthode |
| `nkgui::NkGuiDrawListRaster::Largeur` | `nkgui::NkGuiDrawListRaster::Width` | méthode |
| `nkgui::NkGuiDrawListRaster::Melanger` | `nkgui::NkGuiDrawListRaster::Blend` | méthode |
| `nkgui::NkGuiDrawListRaster::PoserTexture` | `nkgui::NkGuiDrawListRaster::SetTexture` | méthode |
| `nkgui::NkGuiDrawListRaster::Rasteriser` | `nkgui::NkGuiDrawListRaster::Rasterize` | méthode |
| `nkgui::NkGuiEcouteurs::ADesEcouteurs` | `nkgui::NkGuiListeners::HasListeners` | méthode |
| `nkgui::NkGuiEcouteurs::Brancher` | `nkgui::NkGuiListeners::Connect` | méthode |
| `nkgui::NkGuiEcouteurs::EtaitSurvole` | `nkgui::NkGuiListeners::WasHovered` | méthode |
| `nkgui::NkGuiEcouteurs::PoserSurvol` | `nkgui::NkGuiListeners::SetHover` | méthode |
| `nkgui::NkGuiEcouteurs::ReinitialiserCompteurs` | `nkgui::NkGuiListeners::ResetCounters` | méthode |
| `nkgui::NkGuiEcouteurs::Servir` | `nkgui::NkGuiListeners::Serve` | méthode |
| `nkgui::NkGuiEcouteurs::Vider` | `nkgui::NkGuiListeners::Clear` | méthode |
| `nkgui::NkGuiEvaluateur::Affectation` | `nkgui::NkGuiEvaluator::Assignment` | méthode |
| `nkgui::NkGuiEvaluateur::Appel` | `nkgui::NkGuiEvaluator::Call` | méthode |
| `nkgui::NkGuiEvaluateur::AppelerFonction` | `nkgui::NkGuiEvaluator::CallFunction` | méthode |
| `nkgui::NkGuiEvaluateur::Comparaison` | `nkgui::NkGuiEvaluator::Comparison` | méthode |
| `nkgui::NkGuiEvaluateur::ComparerEgalite` | `nkgui::NkGuiEvaluator::CompareEquality` | méthode |
| `nkgui::NkGuiEvaluateur::Contient` | `nkgui::NkGuiEvaluator::Contains` | méthode |
| `nkgui::NkGuiEvaluateur::Egalite` | `nkgui::NkGuiEvaluator::Equality` | méthode |
| `nkgui::NkGuiEvaluateur::EnFlottant` | `nkgui::NkGuiEvaluator::AsFloat` | méthode |
| `nkgui::NkGuiEvaluateur::EstChiffre` | `nkgui::NkGuiEvaluator::IsDigit` | méthode |
| `nkgui::NkGuiEvaluateur::EstFonction` | `nkgui::NkGuiEvaluator::IsFunction` | méthode |
| `nkgui::NkGuiEvaluateur::EstLettre` | `nkgui::NkGuiEvaluator::IsLetter` | méthode |
| `nkgui::NkGuiEvaluateur::EtLogique` | `nkgui::NkGuiEvaluator::LogicalAnd` | méthode |
| `nkgui::NkGuiEvaluateur::ExecuterBloc` | `nkgui::NkGuiEvaluator::RunBlock` | méthode |
| `nkgui::NkGuiEvaluateur::ExecuterDocument` | `nkgui::NkGuiEvaluator::RunDocument` | méthode |
| `nkgui::NkGuiEvaluateur::ExecuterSection` | `nkgui::NkGuiEvaluator::RunSection` | méthode |
| `nkgui::NkGuiEvaluateur::ExecuterTranche` | `nkgui::NkGuiEvaluator::RunSlice` | méthode |
| `nkgui::NkGuiEvaluateur::LireCorpsVerbatim` | `nkgui::NkGuiEvaluator::ReadBodyVerbatim` | méthode |
| `nkgui::NkGuiEvaluateur::LireListeTextuelle` | `nkgui::NkGuiEvaluator::ReadTextList` | méthode |
| `nkgui::NkGuiEvaluateur::LireReferenceWidget` | `nkgui::NkGuiEvaluator::ReadWidgetReference` | méthode |
| `nkgui::NkGuiEvaluateur::LireSuiteEtCorps` | `nkgui::NkGuiEvaluator::ReadNextAndBody` | méthode |
| `nkgui::NkGuiEvaluateur::Mot` | `nkgui::NkGuiEvaluator::Word` | méthode |
| `nkgui::NkGuiEvaluateur::NonLogique` | `nkgui::NkGuiEvaluator::LogicalNot` | méthode |
| `nkgui::NkGuiEvaluateur::OuLogique` | `nkgui::NkGuiEvaluator::LogicalOr` | méthode |
| `nkgui::NkGuiEvaluateur::PoserVar` | `nkgui::NkGuiEvaluator::SetVar` | méthode |
| `nkgui::NkGuiEvaluateur::PrecedentEstOperateur` | `nkgui::NkGuiEvaluator::PreviousIsOperator` | méthode |
| `nkgui::NkGuiEvaluateur::Primaire` | `nkgui::NkGuiEvaluator::Primary` | méthode |
| `nkgui::NkGuiEvaluateur::Produit` | `nkgui::NkGuiEvaluator::Produced` | méthode |
| `nkgui::NkGuiEvaluateur::Reinitialiser` | `nkgui::NkGuiEvaluator::Reset` | méthode |
| `nkgui::NkGuiEvaluateur::SauterBloc` | `nkgui::NkGuiEvaluator::SkipBlock` | méthode |
| `nkgui::NkGuiEvaluateur::SauterJusquAuBoutDeLInstruction` | `nkgui::NkGuiEvaluator::SkipToEndOfStatement` | méthode |
| `nkgui::NkGuiEvaluateur::Servir` | `nkgui::NkGuiEvaluator::Serve` | méthode |
| `nkgui::NkGuiEvaluateur::Somme` | `nkgui::NkGuiEvaluator::Sum` | méthode |
| `nkgui::NkGuiEvaluateur::TexteDe` | `nkgui::NkGuiEvaluator::TextOf` | méthode |
| `nkgui::NkGuiEvaluateur::VraiApresRefus` | `nkgui::NkGuiEvaluator::TrueAfterRefusal` | méthode |
| `nkgui::NkGuiExecution::Agir` | `nkgui::NkGuiExecution::Act` | méthode |
| `nkgui::NkGuiExecution::Apres` | `nkgui::NkGuiExecution::After` | méthode |
| `nkgui::NkGuiExecution::Avant` | `nkgui::NkGuiExecution::Before` | méthode |
| `nkgui::NkGuiExecution::Brancher` | `nkgui::NkGuiExecution::Connect` | méthode |
| `nkgui::NkGuiExecution::CopierTexte` | `nkgui::NkGuiExecution::CopyText` | méthode |
| `nkgui::NkGuiExecution::Debrancher` | `nkgui::NkGuiExecution::Disconnect` | méthode |
| `nkgui::NkGuiExecution::EstFocalise` | `nkgui::NkGuiExecution::IsFocused` | méthode |
| `nkgui::NkGuiExecution::ExecuterComportements` | `nkgui::NkGuiExecution::RunBehaviors` | méthode |
| `nkgui::NkGuiExecution::PeindreContourChamp` | `nkgui::NkGuiExecution::PaintFieldContour` | méthode |
| `nkgui::NkGuiExecution::PoserBouton` | `nkgui::NkGuiExecution::SetButton` | méthode |
| `nkgui::NkGuiExecution::PoserPointeur` | `nkgui::NkGuiExecution::SetPointer` | méthode |
| `nkgui::NkGuiExecution::PoserProprieteWidget` | `nkgui::NkGuiExecution::SetWidgetProperty` | méthode |
| `nkgui::NkGuiExecution::ReinitialiserCompteurs` | `nkgui::NkGuiExecution::ResetCounters` | méthode |
| `nkgui::NkGuiExecution::Resoudre` | `nkgui::NkGuiExecution::Resolve` | méthode |
| `nkgui::NkGuiExecution::RetirerFocus` | `nkgui::NkGuiExecution::RemoveFocus` | méthode |
| `nkgui::NkGuiExecution::ServicesHote::Servir` | `nkgui::NkGuiExecution::HostServices::Serve` | méthode |
| `nkgui::NkGuiInfosDoc::EtatsHorsRepos` | `nkgui::NkGuiInfosDoc::NonRestStates` | méthode |
| `nkgui::NkGuiInfosDoc::Lire` | `nkgui::NkGuiInfosDoc::Read` | méthode |
| `nkgui::NkGuiInfosDoc::LireApparences` | `nkgui::NkGuiInfosDoc::ReadAppearances` | méthode |
| `nkgui::NkGuiInfosDoc::LireCorps` | `nkgui::NkGuiInfosDoc::ReadBody` | méthode |
| `nkgui::NkGuiInfosDoc::LireEffets` | `nkgui::NkGuiInfosDoc::ReadEffects` | méthode |
| `nkgui::NkGuiInfosDoc::Taille` | `nkgui::NkGuiInfosDoc::Size` | méthode |
| `nkgui::NkGuiInfosDoc::Trouver` | `nkgui::NkGuiInfosDoc::Find` | méthode |
| `nkgui::NkGuiInfosDoc::TrouverMod` | `nkgui::NkGuiInfosDoc::FindMod` | méthode |
| `nkgui::NkGuiInput::RelacherBoutons` | `nkgui::NkGuiInput::ReleaseButtons` | méthode |
| `nkgui::NkGuiInput::ReserverMolette` | `nkgui::NkGuiInput::ReserveWheel` | méthode |
| `nkgui::NkGuiInput::ReserverSaisie` | `nkgui::NkGuiInput::ReserveInput` | méthode |
| `nkgui::NkGuiJournalEvenements::ADeclenche` | `nkgui::NkGuiEventLog::HasTriggered` | méthode |
| `nkgui::NkGuiJournalEvenements::Nombre` | `nkgui::NkGuiEventLog::Count` | méthode |
| `nkgui::NkGuiJournalEvenements::Noter` | `nkgui::NkGuiEventLog::Note` | méthode |
| `nkgui::NkGuiJournalEvenements::Vider` | `nkgui::NkGuiEventLog::Clear` | méthode |
| `nkgui::NkGuiMemoireValeurs::Confronter` | `nkgui::NkGuiValueMemory::Compare` | méthode |
| `nkgui::NkGuiMemoireValeurs::Copier` | `nkgui::NkGuiValueMemory::Copy` | méthode |
| `nkgui::NkGuiMemoireValeurs::MemeTexte` | `nkgui::NkGuiValueMemory::SameText` | méthode |
| `nkgui::NkGuiMemoireValeurs::Oublier` | `nkgui::NkGuiValueMemory::Forget` | méthode |
| `nkgui::NkGuiMemoireValeurs::Trouver` | `nkgui::NkGuiValueMemory::Find` | méthode |
| `nkgui::NkGuiModele::Ecritures` | `nkgui::NkGuiTemplate::Writes` | méthode |
| `nkgui::NkGuiModele::Existe` | `nkgui::NkGuiTemplate::Exists` | méthode |
| `nkgui::NkGuiModele::Lire` | `nkgui::NkGuiTemplate::Read` | méthode |
| `nkgui::NkGuiModele::Poser` | `nkgui::NkGuiTemplate::Set` | méthode |
| `nkgui::NkGuiModele::Taille` | `nkgui::NkGuiTemplate::Size` | méthode |
| `nkgui::NkGuiMonteEtat::Amarrage` | `nkgui::NkGuiMountState::Docking` | méthode |
| `nkgui::NkGuiMonteEtat::Declarer` | `nkgui::NkGuiMountState::Declare` | méthode |
| `nkgui::NkGuiMonteEtat::DispositionActive` | `nkgui::NkGuiMountState::ActiveLayout` | méthode |
| `nkgui::NkGuiMonteEtat::Taille` | `nkgui::NkGuiMountState::Size` | méthode |
| `nkgui::NkGuiMonteEtat::Trouver` | `nkgui::NkGuiMountState::Find` | méthode |
| `nkgui::NkGuiMonteHooks::Apres` | `nkgui::NkGuiMountHooks::After` | méthode |
| `nkgui::NkGuiMonteHooks::Avant` | `nkgui::NkGuiMountHooks::Before` | méthode |
| `nkgui::NkGuiMonteHooks::CourbeLiee` | `nkgui::NkGuiMountHooks::BoundCurve` | méthode |
| `nkgui::NkGuiMonteHooks::CourbeModifiee` | `nkgui::NkGuiMountHooks::ModifiedCurve` | méthode |
| `nkgui::NkGuiMonteHooks::MenuContextuelOuvre` | `nkgui::NkGuiMountHooks::ContextMenuOpen` | méthode |
| `nkgui::NkGuiMonteHooks::RemplirHote` | `nkgui::NkGuiMountHooks::FillHost` | méthode |
| `nkgui::NkGuiMonteHooks::RemplirToile` | `nkgui::NkGuiMountHooks::FillCanvas` | méthode |
| `nkgui::NkGuiMonteHooks::ZoneAncree` | `nkgui::NkGuiMountHooks::AnchoredZone` | méthode |
| `nkgui::NkGuiMonteRapport::NoterCouleurDemandee` | `nkgui::NkGuiMountReport::NoteRequestedColor` | méthode |
| `nkgui::NkGuiMonteur::BlocConsomme` | `nkgui::NkGuiBuilder::BlockConsumed` | méthode |
| `nkgui::NkGuiMonteur::CleEtat` | `nkgui::NkGuiBuilder::StateKey` | méthode |
| `nkgui::NkGuiMonteur::CompterApparences` | `nkgui::NkGuiBuilder::CountAppearances` | méthode |
| `nkgui::NkGuiMonteur::Copier` | `nkgui::NkGuiBuilder::Copy` | méthode |
| `nkgui::NkGuiMonteur::EtatEstRepos` | `nkgui::NkGuiBuilder::StateIsRest` | méthode |
| `nkgui::NkGuiMonteur::Exposer` | `nkgui::NkGuiBuilder::Expose` | méthode |
| `nkgui::NkGuiMonteur::LireVec2` | `nkgui::NkGuiBuilder::ReadVec2` | méthode |
| `nkgui::NkGuiMonteur::MarquerZoneVide` | `nkgui::NkGuiBuilder::MarkEmptyZone` | méthode |
| `nkgui::NkGuiMonteur::Monter` | `nkgui::NkGuiBuilder::Mount` | méthode |
| `nkgui::NkGuiMonteur::MonterBloc` | `nkgui::NkGuiBuilder::MountBlock` | méthode |
| `nkgui::NkGuiMonteur::MonterCorps` | `nkgui::NkGuiBuilder::MountBody` | méthode |
| `nkgui::NkGuiMonteur::MonterCorpsBorne` | `nkgui::NkGuiBuilder::MountClampedBody` | méthode |
| `nkgui::NkGuiMonteur::MonterGeometrie` | `nkgui::NkGuiBuilder::MountGeometry` | méthode |
| `nkgui::NkGuiMonteur::Noter` | `nkgui::NkGuiBuilder::Note` | méthode |
| `nkgui::NkGuiMonteur::PeindreGrille` | `nkgui::NkGuiBuilder::PaintGrid` | méthode |
| `nkgui::NkGuiMonteur::PeindreImage` | `nkgui::NkGuiBuilder::PaintImage` | méthode |
| `nkgui::NkGuiMonteur::PlacerParAmarrage` | `nkgui::NkGuiBuilder::PlaceByDocking` | méthode |
| `nkgui::NkGuiMonteur::Preparer` | `nkgui::NkGuiBuilder::Prepare` | méthode |
| `nkgui::NkGuiMonteur::PreparerCorps` | `nkgui::NkGuiBuilder::PrepareBody` | méthode |
| `nkgui::NkGuiMonteur::RegionCourante` | `nkgui::NkGuiBuilder::CurrentRegion` | méthode |
| `nkgui::NkGuiMonteur::TailleEnFlux` | `nkgui::NkGuiBuilder::FlowSize` | méthode |
| `nkgui::NkGuiPatrons::Taille` | `nkgui::NkGuiPatrons::Size` | méthode |
| `nkgui::NkGuiPatrons::Trouver` | `nkgui::NkGuiPatrons::Find` | méthode |
| `nkgui::NkGuiRappels::Brancher` | `nkgui::NkGuiCallbacks::Connect` | méthode |
| `nkgui::NkGuiRappels::BrancherSur` | `nkgui::NkGuiCallbacks::ConnectTo` | méthode |
| `nkgui::NkGuiRappels::Debrancher` | `nkgui::NkGuiCallbacks::Disconnect` | méthode |
| `nkgui::NkGuiRappels::EstBranche` | `nkgui::NkGuiCallbacks::IsConnected` | méthode |
| `nkgui::NkGuiRappels::MemeNom` | `nkgui::NkGuiCallbacks::SameName` | méthode |
| `nkgui::NkGuiRappels::NomA` | `nkgui::NkGuiCallbacks::NameA` | méthode |
| `nkgui::NkGuiRappels::Nombre` | `nkgui::NkGuiCallbacks::Count` | méthode |
| `nkgui::NkGuiRappels::Pont` | `nkgui::NkGuiCallbacks::Bridge` | méthode |
| `nkgui::NkGuiRappels::ReinitialiserCompteursAppel` | `nkgui::NkGuiCallbacks::ResetCallCounters` | méthode |
| `nkgui::NkGuiRappels::Servir` | `nkgui::NkGuiCallbacks::Serve` | méthode |
| `nkgui::NkGuiRappels::Vider` | `nkgui::NkGuiCallbacks::Clear` | méthode |
| `nkgui::NkGuiRapportComposants::Propre` | `nkgui::NkGuiComponentsReport::Own` | méthode |
| `nkgui::NkGuiRapportDispositions::Propre` | `nkgui::NkGuiLayoutsReport::Own` | méthode |
| `nkgui::NkGuiRapportGraphe::Propre` | `nkgui::NkGuiGraphReport::Own` | méthode |
| `nkgui::NkGuiRapportInclusions::Propre` | `nkgui::NkGuiIncludesReport::Own` | méthode |
| `nkgui::NkGuiRapportTheme::Propre` | `nkgui::NkGuiThemeReport::Own` | méthode |
| `nkgui::NkGuiRoleInfo::Famille` | `nkgui::NkGuiRoleInfo::Family` | méthode |
| `nkgui::NkGuiTableJetons::Ajouter` | `nkgui::NkGuiTokenTable::Add` | méthode |
| `nkgui::NkGuiTableJetons::MemeNom` | `nkgui::NkGuiTokenTable::SameName` | méthode |
| `nkgui::NkGuiTableJetons::Nombre` | `nkgui::NkGuiTokenTable::Count` | méthode |
| `nkgui::NkGuiTableJetons::PoserVariante` | `nkgui::NkGuiTokenTable::SetVariant` | méthode |
| `nkgui::NkGuiTableJetons::Resoudre` | `nkgui::NkGuiTokenTable::Resolve` | méthode |
| `nkgui::NkGuiTableJetons::Variante` | `nkgui::NkGuiTokenTable::Variant` | méthode |
| `nkgui::NkGuiTableJetons::Vider` | `nkgui::NkGuiTokenTable::Clear` | méthode |
| `nkgui::NkGuiTextUndo::Annuler` | `nkgui::NkGuiTextUndo::Cancel` | méthode |
| `nkgui::NkGuiTextUndo::Debut` | `nkgui::NkGuiTextUndo::Start` | méthode |
| `nkgui::NkGuiTextUndo::Fin` | `nkgui::NkGuiTextUndo::End` | méthode |
| `nkgui::NkGuiTextUndo::Muet` | `nkgui::NkGuiTextUndo::Muted` | méthode |
| `nkgui::NkGuiTextUndo::Refaire` | `nkgui::NkGuiTextUndo::Redo` | méthode |
| `nkgui::NkGuiValeur::DeBooleen` | `nkgui::NkGuiValue::FromBool` | méthode |
| `nkgui::NkGuiValeur::DeJeton` | `nkgui::NkGuiValue::FromToken` | méthode |
| `nkgui::NkGuiValeur::DeNombre` | `nkgui::NkGuiValue::FromNumber` | méthode |
| `nkgui::NkGuiValeur::EnBooleen` | `nkgui::NkGuiValue::AsBool` | méthode |
| `nkgui::NkGuiValeur::EnNombre` | `nkgui::NkGuiValue::AsNumber` | méthode |
| `nkgui::NkGuiValeurPatron::Booleen` | `nkgui::NkGuiPatternValue::Boolean` | méthode |
| `nkgui::NkGuiValeurPatron::Brut` | `nkgui::NkGuiPatternValue::Raw` | méthode |
| `nkgui::NkGuiValeurPatron::Texte` | `nkgui::NkGuiPatternValue::Text` | méthode |
| `nkgui::NkGuiVue::VersEcran` | `nkgui::NkGuiView::ToScreen` | méthode |
| `nkgui::NkGuiVue::VersMonde` | `nkgui::NkGuiView::ToWorld` | méthode |
| `nkgui::detail::NkGCDefinition::corps` | `nkgui::detail::NkGCDefinition::body` | champ |
| `nkgui::detail::NkGCDefinition::nom` | `nkgui::detail::NkGCDefinition::name` | champ |
| `nkgui::detail::NkGCRenommage::apres` | `nkgui::detail::NkGCRename::after` | champ |
| `nkgui::detail::NkGCRenommage::avant` | `nkgui::detail::NkGCRename::before` | champ |
| `nkgui::detail::NkGGBroche::nom` | `nkgui::detail::NkGGPin::name` | champ |
| `nkgui::detail::NkGGBroche::valeur` | `nkgui::detail::NkGGPin::value` | champ |
| `nkgui::detail::NkGGFil::deBroche` | `nkgui::detail::NkGGWire::ofPin` | champ |
| `nkgui::detail::NkGGFil::deNoeud` | `nkgui::detail::NkGGWire::ofNode` | champ |
| `nkgui::detail::NkGGFil::versBroche` | `nkgui::detail::NkGGWire::toPin` | champ |
| `nkgui::detail::NkGGFil::versNoeud` | `nkgui::detail::NkGGWire::toNode` | champ |
| `nkgui::detail::NkGGGraphe::fils` | `nkgui::detail::NkGGGraph::children` | champ |
| `nkgui::detail::NkGGGraphe::noeuds` | `nkgui::detail::NkGGGraph::nodes` | champ |
| `nkgui::detail::NkGGNoeud::broches` | `nkgui::detail::NkGGNode::pins` | champ |
| `nkgui::detail::NkGGNoeud::enCours` | `nkgui::detail::NkGGNode::inProgress` | champ |
| `nkgui::detail::NkGGNoeud::nom` | `nkgui::detail::NkGGNode::name` | champ |
| `nkgui::NkActionNommee::nom` | `nkgui::NkNamedAction::name` | champ |
| `nkgui::NkBandeDocument::actionsInconnues` | `nkgui::NkDocumentBand::unknownActions` | champ |
| `nkgui::NkBandeDocument::actionsTirees` | `nkgui::NkDocumentBand::dashedActions` | champ |
| `nkgui::NkBandeDocument::boutons` | `nkgui::NkDocumentBand::buttons` | champ |
| `nkgui::NkBandeDocument::chemin` | `nkgui::NkDocumentBand::path` | champ |
| `nkgui::NkBandeDocument::composants` | `nkgui::NkDocumentBand::components` | champ |
| `nkgui::NkBandeDocument::etat` | `nkgui::NkDocumentBand::state` | champ |
| `nkgui::NkBandeDocument::evenements` | `nkgui::NkDocumentBand::events` | champ |
| `nkgui::NkBandeDocument::inclusions` | `nkgui::NkDocumentBand::includes` | champ |
| `nkgui::NkBandeDocument::memoire` | `nkgui::NkDocumentBand::memory` | champ |
| `nkgui::NkBandeDocument::refus` | `nkgui::NkDocumentBand::refusal` | champ |
| `nkgui::NkBandeDocument::zonesRemplies` | `nkgui::NkDocumentBand::filledZones` | champ |
| `nkgui::NkGuiAmarrage::cote` | `nkgui::NkGuiDocking::side` | champ |
| `nkgui::NkGuiAmarrage::panneau` | `nkgui::NkGuiDocking::panel` | champ |
| `nkgui::NkGuiApparenceRepos::aFond` | `nkgui::NkGuiRestAppearance::aBackground` | champ |
| `nkgui::NkGuiApparenceRepos::aHachures` | `nkgui::NkGuiRestAppearance::aHatches` | champ |
| `nkgui::NkGuiApparenceRepos::fond` | `nkgui::NkGuiRestAppearance::background` | champ |
| `nkgui::NkGuiApparenceRepos::rayon` | `nkgui::NkGuiRestAppearance::radius` | champ |
| `nkgui::NkGuiAppelCallback::comportement` | `nkgui::NkGuiCallCallback::behavior` | champ |
| `nkgui::NkGuiAppelCallback::nom` | `nkgui::NkGuiCallCallback::name` | champ |
| `nkgui::NkGuiCatalogueRapport::apportees` | `nkgui::NkGuiCatalogReport::brought` | champ |
| `nkgui::NkGuiCatalogueRapport::entrees` | `nkgui::NkGuiCatalogReport::entries` | champ |
| `nkgui::NkGuiCatalogueRapport::heritagesOrphelins` | `nkgui::NkGuiCatalogReport::orphanInheritances` | champ |
| `nkgui::NkGuiCatalogueRapport::integrees` | `nkgui::NkGuiCatalogReport::builtin` | champ |
| `nkgui::NkGuiCatalogueRapport::nomsInconnus` | `nkgui::NkGuiCatalogReport::unknownNames` | champ |
| `nkgui::NkGuiCatalogueRapport::premierNomInconnu` | `nkgui::NkGuiCatalogReport::firstUnknownName` | champ |
| `nkgui::NkGuiCatalogueRapport::premierRoleSansEntree` | `nkgui::NkGuiCatalogReport::firstRoleWithoutEntry` | champ |
| `nkgui::NkGuiCatalogueRapport::rolesSansEntree` | `nkgui::NkGuiCatalogReport::rolesWithoutEntry` | champ |
| `nkgui::NkGuiCatalogueRegistre::mEntrees` | `nkgui::NkGuiCatalogRegistry::mEntries` | champ |
| `nkgui::NkGuiChildFrame::bandeHaute` | `nkgui::NkGuiChildFrame::highBand` | champ |
| `nkgui::NkGuiChildFrame::bandeMarge` | `nkgui::NkGuiChildFrame::bandMargin` | champ |
| `nkgui::NkGuiChildFrame::sansBarre` | `nkgui::NkGuiChildFrame::noBar` | champ |
| `nkgui::NkGuiCommandeDite::libelle` | `nkgui::NkGuiNamedCommand::label` | champ |
| `nkgui::NkGuiCommandeDite::raccourci` | `nkgui::NkGuiNamedCommand::shortcut` | champ |
| `nkgui::NkGuiCommandesRapport::grisees` | `nkgui::NkGuiCommandsReport::greyed` | champ |
| `nkgui::NkGuiCommandesRapport::nonServies` | `nkgui::NkGuiCommandsReport::unserved` | champ |
| `nkgui::NkGuiCommandesRapport::premierRejete` | `nkgui::NkGuiCommandsReport::firstRejected` | champ |
| `nkgui::NkGuiCommandesRapport::raccourcisLies` | `nkgui::NkGuiCommandsReport::boundShortcuts` | champ |
| `nkgui::NkGuiCommandesRapport::raccourcisNonLies` | `nkgui::NkGuiCommandsReport::unboundShortcuts` | champ |
| `nkgui::NkGuiCommandesRapport::raccourcisRejetes` | `nkgui::NkGuiCommandsReport::rejectedShortcuts` | champ |
| `nkgui::NkGuiCommandesRapport::retenues` | `nkgui::NkGuiCommandsReport::kept` | champ |
| `nkgui::NkGuiCommandesRapport::vues` | `nkgui::NkGuiCommandsReport::views` | champ |
| `nkgui::NkGuiCondition::desactive` | `nkgui::NkGuiCondition::disabled` | champ |
| `nkgui::NkGuiCondition::enfonce` | `nkgui::NkGuiCondition::pressed` | champ |
| `nkgui::NkGuiCondition::focusClavier` | `nkgui::NkGuiCondition::keyboardFocus` | champ |
| `nkgui::NkGuiCondition::survole` | `nkgui::NkGuiCondition::hovered` | champ |
| `nkgui::NkGuiContext::champPanneau` | `nkgui::NkGuiContext::fieldPanel` | champ |
| `nkgui::NkGuiContext::champPanneauId` | `nkgui::NkGuiContext::fieldPanelId` | champ |
| `nkgui::NkGuiContext::dlDessusPanneaux` | `nkgui::NkGuiContext::dlOverPanels` | champ |
| `nkgui::NkGuiContext::dockFond` | `nkgui::NkGuiContext::dockBackground` | champ |
| `nkgui::NkGuiContext::dockIlotRayon` | `nkgui::NkGuiContext::dockIslandRadius` | champ |
| `nkgui::NkGuiContext::dockSeparateurVisible` | `nkgui::NkGuiContext::dockSeparatorVisible` | champ |
| `nkgui::NkGuiContext::frappeCount` | `nkgui::NkGuiContext::typedCount` | champ |
| `nkgui::NkGuiContext::frappeCountNew` | `nkgui::NkGuiContext::typedCountNew` | champ |
| `nkgui::NkGuiContext::frappePanneaux` | `nkgui::NkGuiContext::typedPanels` | champ |
| `nkgui::NkGuiContext::frappePanneauxNew` | `nkgui::NkGuiContext::typedPanelsNew` | champ |
| `nkgui::NkGuiContext::inputModale` | `nkgui::NkGuiContext::inputModal` | champ |
| `nkgui::NkGuiContext::inputModaleValide` | `nkgui::NkGuiContext::inputModalValid` | champ |
| `nkgui::NkGuiContext::menuBarDebordCompte` | `nkgui::NkGuiContext::menuBarOverflowCount` | champ |
| `nkgui::NkGuiContext::menuBarDeborde` | `nkgui::NkGuiContext::menuBarOverflows` | champ |
| `nkgui::NkGuiContext::menuBarDebordId` | `nkgui::NkGuiContext::menuBarOverflowId` | champ |
| `nkgui::NkGuiContext::menuBarDebordOuvert` | `nkgui::NkGuiContext::menuBarOverflowOpen` | champ |
| `nkgui::NkGuiContext::menuBarLargeurs` | `nkgui::NkGuiContext::menuBarWidths` | champ |
| `nkgui::NkGuiContext::menuBarLimite` | `nkgui::NkGuiContext::menuBarLimit` | champ |
| `nkgui::NkGuiContext::menuBarMaxTitres` | `nkgui::NkGuiContext::menuBarMaxTitles` | champ |
| `nkgui::NkGuiContext::menuBarNbTitres` | `nkgui::NkGuiContext::menuBarTitleCount` | champ |
| `nkgui::NkGuiContext::menuBarOuverte` | `nkgui::NkGuiContext::menuBarOpen` | champ |
| `nkgui::NkGuiContext::menuBarTitresPoses` | `nkgui::NkGuiContext::menuBarPlacedTitles` | champ |
| `nkgui::NkGuiContext::menuBarTraitBas` | `nkgui::NkGuiContext::menuBarBottomLine` | champ |
| `nkgui::NkGuiContext::menuDernierItem` | `nkgui::NkGuiContext::menuLastItem` | champ |
| `nkgui::NkGuiContext::mouseValide` | `nkgui::NkGuiContext::mouseValid` | champ |
| `nkgui::NkGuiContext::panneauChampDebut` | `nkgui::NkGuiContext::panelFieldStart` | champ |
| `nkgui::NkGuiContext::panneauClic` | `nkgui::NkGuiContext::panelClick` | champ |
| `nkgui::NkGuiContext::panneauClicNeutre` | `nkgui::NkGuiContext::panelNeutralClick` | champ |
| `nkgui::NkGuiContext::panneauFocus` | `nkgui::NkGuiContext::panelFocus` | champ |
| `nkgui::NkGuiContext::panneauPile` | `nkgui::NkGuiContext::panelStack` | champ |
| `nkgui::NkGuiContext::panneauProfondeur` | `nkgui::NkGuiContext::panelDepth` | champ |
| `nkgui::NkGuiContext::panneauReclame` | `nkgui::NkGuiContext::panelClaimed` | champ |
| `nkgui::NkGuiContext::popupPlanDebut` | `nkgui::NkGuiContext::popupPlanStart` | champ |
| `nkgui::NkGuiContext::popupPlanFin` | `nkgui::NkGuiContext::popupPlanEnd` | champ |
| `nkgui::NkGuiContext::popupPlanOuvert` | `nkgui::NkGuiContext::popupPlanOpen` | champ |
| `nkgui::NkGuiContext::popupsAuPremierPlan` | `nkgui::NkGuiContext::popupsInForeground` | champ |
| `nkgui::NkGuiContext::tooltipTexte` | `nkgui::NkGuiContext::tooltipText` | champ |
| `nkgui::NkGuiDemande::cible` | `nkgui::NkGuiRequest::target` | champ |
| `nkgui::NkGuiDemande::corps` | `nkgui::NkGuiRequest::body` | champ |
| `nkgui::NkGuiDemande::delai` | `nkgui::NkGuiRequest::delay` | champ |
| `nkgui::NkGuiDemande::propriete` | `nkgui::NkGuiRequest::property` | champ |
| `nkgui::NkGuiDemande::quoi` | `nkgui::NkGuiRequest::what` | champ |
| `nkgui::NkGuiDemande::raison` | `nkgui::NkGuiRequest::reason` | champ |
| `nkgui::NkGuiDemande::valeur` | `nkgui::NkGuiRequest::value` | champ |
| `nkgui::NkGuiDisposition::amarrages` | `nkgui::NkGuiLayoutRule::dockings` | champ |
| `nkgui::NkGuiDisposition::cible` | `nkgui::NkGuiLayoutRule::target` | champ |
| `nkgui::NkGuiDisposition::nom` | `nkgui::NkGuiLayoutRule::name` | champ |
| `nkgui::NkGuiDrawList::traitsLisses` | `nkgui::NkGuiDrawList::smoothLines` | champ |
| `nkgui::NkGuiEcouteurs::dernierRefuse` | `nkgui::NkGuiListeners::lastRejected` | champ |
| `nkgui::NkGuiEcouteurs::dernierSansDestinataire` | `nkgui::NkGuiListeners::lastWithoutRecipient` | champ |
| `nkgui::NkGuiEcouteurs::Entree::nom` | `nkgui::NkGuiListeners::Input::name` | champ |
| `nkgui::NkGuiEcouteurs::Entree::survolePrec` | `nkgui::NkGuiListeners::Input::prevHovered` | champ |
| `nkgui::NkGuiEcouteurs::refuses` | `nkgui::NkGuiListeners::rejected` | champ |
| `nkgui::NkGuiEcouteurs::remplaces` | `nkgui::NkGuiListeners::replaced` | champ |
| `nkgui::NkGuiEcouteurs::sansDestinataire` | `nkgui::NkGuiListeners::noRecipient` | champ |
| `nkgui::NkGuiEcouteurs::servis` | `nkgui::NkGuiListeners::served` | champ |
| `nkgui::NkGuiEcouteurs::traites` | `nkgui::NkGuiListeners::handled` | champ |
| `nkgui::NkGuiEvaluateur::agir` | `nkgui::NkGuiEvaluator::act` | champ |
| `nkgui::NkGuiEvaluateur::agirUser` | `nkgui::NkGuiEvaluator::actUser` | champ |
| `nkgui::NkGuiEvaluateur::appels` | `nkgui::NkGuiEvaluator::calls` | champ |
| `nkgui::NkGuiEvaluateur::mComportement` | `nkgui::NkGuiEvaluator::mBehavior` | champ |
| `nkgui::NkGuiEvaluateur::rappel` | `nkgui::NkGuiEvaluator::callback` | champ |
| `nkgui::NkGuiEvaluateur::rappelUser` | `nkgui::NkGuiEvaluator::callbackUser` | champ |
| `nkgui::NkGuiEvaluateur::rapport` | `nkgui::NkGuiEvaluator::report` | champ |
| `nkgui::NkGuiEvaluateur::resolveur` | `nkgui::NkGuiEvaluator::resolver` | champ |
| `nkgui::NkGuiEvaluateur::resolveurUser` | `nkgui::NkGuiEvaluator::resolverUser` | champ |
| `nkgui::NkGuiEvaluateur::Var::nom` | `nkgui::NkGuiEvaluator::Var::name` | champ |
| `nkgui::NkGuiEvtDetail::axeManette` | `nkgui::NkGuiEvtDetail::gamepadAxis` | champ |
| `nkgui::NkGuiEvtDetail::bouton` | `nkgui::NkGuiEvtDetail::button` | champ |
| `nkgui::NkGuiEvtDetail::boutonManette` | `nkgui::NkGuiEvtDetail::gamepadButton` | champ |
| `nkgui::NkGuiEvtDetail::customNom` | `nkgui::NkGuiEvtDetail::customName` | champ |
| `nkgui::NkGuiEvtDetail::ecran` | `nkgui::NkGuiEvtDetail::screen` | champ |
| `nkgui::NkGuiEvtDetail::maj` | `nkgui::NkGuiEvtDetail::shift` | champ |
| `nkgui::NkGuiEvtDetail::manette` | `nkgui::NkGuiEvtDetail::gamepad` | champ |
| `nkgui::NkGuiEvtDetail::pointeur` | `nkgui::NkGuiEvtDetail::pointer` | champ |
| `nkgui::NkGuiEvtDetail::pointeurId` | `nkgui::NkGuiEvtDetail::pointerId` | champ |
| `nkgui::NkGuiEvtDetail::pression` | `nkgui::NkGuiEvtDetail::pressure` | champ |
| `nkgui::NkGuiEvtDetail::survole` | `nkgui::NkGuiEvtDetail::hovered` | champ |
| `nkgui::NkGuiEvtDetail::taille` | `nkgui::NkGuiEvtDetail::size` | champ |
| `nkgui::NkGuiEvtDetail::touche` | `nkgui::NkGuiEvtDetail::key` | champ |
| `nkgui::NkGuiEvtDetail::valeurAxe` | `nkgui::NkGuiEvtDetail::axisValue` | champ |
| `nkgui::NkGuiExecution::etat` | `nkgui::NkGuiExecution::state` | champ |
| `nkgui::NkGuiExecution::laissesAuTheme` | `nkgui::NkGuiExecution::leftToTheme` | champ |
| `nkgui::NkGuiExecution::mCourant` | `nkgui::NkGuiExecution::mCurrent` | champ |
| `nkgui::NkGuiExecution::mDesactivePousse` | `nkgui::NkGuiExecution::mDisabledPushed` | champ |
| `nkgui::NkGuiExecution::mFocusClavier` | `nkgui::NkGuiExecution::mKeyboardFocus` | champ |
| `nkgui::NkGuiExecution::modele` | `nkgui::NkGuiExecution::templateDoc` | champ |
| `nkgui::NkGuiExecution::peints` | `nkgui::NkGuiExecution::painted` | champ |
| `nkgui::NkGuiExecution::peintsParEtat` | `nkgui::NkGuiExecution::paintedByState` | champ |
| `nkgui::NkGuiFont::calageHampes` | `nkgui::NkGuiFont::stemAlignment` | champ |
| `nkgui::NkGuiFont::calageVertical` | `nkgui::NkGuiFont::verticalAlignment` | champ |
| `nkgui::NkGuiFont::cheminCharge` | `nkgui::NkGuiFont::pathLoaded` | champ |
| `nkgui::NkGuiFont::cjkCharge` | `nkgui::NkGuiFont::cjkLoaded` | champ |
| `nkgui::NkGuiFont::cjkDemande` | `nkgui::NkGuiFont::cjkRequest` | champ |
| `nkgui::NkGuiFont::contrasteCouverture` | `nkgui::NkGuiFont::coverageContrast` | champ |
| `nkgui::NkGuiFont::depuisFichier` | `nkgui::NkGuiFont::fromFile` | champ |
| `nkgui::NkGuiFont::gammaCouverture` | `nkgui::NkGuiFont::coverageGamma` | champ |
| `nkgui::NkGuiFont::idCharge` | `nkgui::NkGuiFont::idLoaded` | champ |
| `nkgui::NkGuiFont::nette` | `nkgui::NkGuiFont::sharp` | champ |
| `nkgui::NkGuiFont::plages` | `nkgui::NkGuiFont::ranges` | champ |
| `nkgui::NkGuiFont::replisExternes` | `nkgui::NkGuiFont::externalFallbacks` | champ |
| `nkgui::NkGuiFont::sousPixel` | `nkgui::NkGuiFont::subPixel` | champ |
| `nkgui::NkGuiFont::tailleChargee` | `nkgui::NkGuiFont::sizeLoaded` | champ |
| `nkgui::NkGuiIconSet::mContours` | `nkgui::NkGuiIconSet::mOutlines` | champ |
| `nkgui::NkGuiImagesRapport::demandees` | `nkgui::NkGuiImagesReport::requested` | champ |
| `nkgui::NkGuiImagesRapport::duCache` | `nkgui::NkGuiImagesReport::fromCache` | champ |
| `nkgui::NkGuiImagesRapport::introuvables` | `nkgui::NkGuiImagesReport::missing` | champ |
| `nkgui::NkGuiImagesRapport::premiereIntrouvable` | `nkgui::NkGuiImagesReport::firstMissing` | champ |
| `nkgui::NkGuiImagesRapport::sansChargeur` | `nkgui::NkGuiImagesReport::noLoader` | champ |
| `nkgui::NkGuiImagesRapport::servies` | `nkgui::NkGuiImagesReport::served` | champ |
| `nkgui::NkGuiInfoWidget::actif` | `nkgui::NkGuiInfoWidget::active` | champ |
| `nkgui::NkGuiInfoWidget::cle` | `nkgui::NkGuiInfoWidget::key` | champ |
| `nkgui::NkGuiInfoWidget::etats` | `nkgui::NkGuiInfoWidget::states` | champ |
| `nkgui::NkGuiInput::clicsComprimes` | `nkgui::NkGuiInput::compressedClicks` | champ |
| `nkgui::NkGuiInput::fileBoutons` | `nkgui::NkGuiInput::fileButtons` | champ |
| `nkgui::NkGuiInput::fileBoutonsN` | `nkgui::NkGuiInput::fileButtonsN` | champ |
| `nkgui::NkGuiInput::moletteReservee` | `nkgui::NkGuiInput::wheelIsReserved` | champ |
| `nkgui::NkGuiInput::mousePosPrec` | `nkgui::NkGuiInput::mousePosPrev` | champ |
| `nkgui::NkGuiInput::NkGuiBoutonEv::attendu` | `nkgui::NkGuiInput::NkGuiButtonEv::expected` | champ |
| `nkgui::NkGuiInput::NkGuiBoutonEv::bas` | `nkgui::NkGuiInput::NkGuiButtonEv::bottom` | champ |
| `nkgui::NkGuiInput::NkGuiBoutonEv::bouton` | `nkgui::NkGuiInput::NkGuiButtonEv::button` | champ |
| `nkgui::NkGuiInput::posBrute` | `nkgui::NkGuiInput::posRaw` | champ |
| `nkgui::NkGuiInput::posForcee` | `nkgui::NkGuiInput::posForced` | champ |
| `nkgui::NkGuiInput::posForceeA` | `nkgui::NkGuiInput::posForcedA` | champ |
| `nkgui::NkGuiInput::posPrecValide` | `nkgui::NkGuiInput::prevPosValid` | champ |
| `nkgui::NkGuiInput::saisieReservee` | `nkgui::NkGuiInput::inputReserved` | champ |
| `nkgui::NkGuiInput::saisieReserveePrec` | `nkgui::NkGuiInput::inputReservedPrev` | champ |
| `nkgui::NkGuiIntrospect::actif` | `nkgui::NkGuiIntrospect::active` | champ |
| `nkgui::NkGuiIntrospect::perdues` | `nkgui::NkGuiIntrospect::lost` | champ |
| `nkgui::NkGuiJeton::aClair` | `nkgui::NkGuiToken::aLight` | champ |
| `nkgui::NkGuiJeton::aSombre` | `nkgui::NkGuiToken::aDark` | champ |
| `nkgui::NkGuiJeton::clair` | `nkgui::NkGuiToken::light` | champ |
| `nkgui::NkGuiJeton::nom` | `nkgui::NkGuiToken::name` | champ |
| `nkgui::NkGuiJeton::sens` | `nkgui::NkGuiToken::direction` | champ |
| `nkgui::NkGuiJeton::sombre` | `nkgui::NkGuiToken::dark` | champ |
| `nkgui::NkGuiJournalEvenements::Fait::qui` | `nkgui::NkGuiEventLog::Done::who` | champ |
| `nkgui::NkGuiJournalEvenements::Fait::quoi` | `nkgui::NkGuiEventLog::Done::what` | champ |
| `nkgui::NkGuiJournalEvenements::mFaits` | `nkgui::NkGuiEventLog::mDone` | champ |
| `nkgui::NkGuiLanguesRapport::demandes` | `nkgui::NkGuiLanguagesReport::requests` | champ |
| `nkgui::NkGuiLanguesRapport::derniereSansTraduction` | `nkgui::NkGuiLanguagesReport::lastWithoutTranslation` | champ |
| `nkgui::NkGuiLanguesRapport::entrees` | `nkgui::NkGuiLanguagesReport::entries` | champ |
| `nkgui::NkGuiLanguesRapport::repliAnglais` | `nkgui::NkGuiLanguagesReport::englishFallback` | champ |
| `nkgui::NkGuiLanguesRapport::repliCle` | `nkgui::NkGuiLanguagesReport::keyFallback` | champ |
| `nkgui::NkGuiLanguesRapport::serviesParSurcharge` | `nkgui::NkGuiLanguagesReport::servedByOverride` | champ |
| `nkgui::NkGuiLanguesRapport::serviesParTable` | `nkgui::NkGuiLanguagesReport::servedByTable` | champ |
| `nkgui::NkGuiMemoireValeurs::Valeur::cle` | `nkgui::NkGuiValueMemory::Value::key` | champ |
| `nkgui::NkGuiMemoireValeurs::Valeur::texte` | `nkgui::NkGuiValueMemory::Value::text` | champ |
| `nkgui::NkGuiMemoireValeurs::Valeur::vue` | `nkgui::NkGuiValueMemory::Value::view` | champ |
| `nkgui::NkGuiMenuStyle::actif` | `nkgui::NkGuiMenuStyle::active` | champ |
| `nkgui::NkGuiMenuStyle::colonne` | `nkgui::NkGuiMenuStyle::column` | champ |
| `nkgui::NkGuiMenuStyle::colonneEnCours` | `nkgui::NkGuiMenuStyle::currentColumn` | champ |
| `nkgui::NkGuiMenuStyle::ecart` | `nkgui::NkGuiMenuStyle::gap` | champ |
| `nkgui::NkGuiMenuStyle::fond` | `nkgui::NkGuiMenuStyle::background` | champ |
| `nkgui::NkGuiMenuStyle::grise` | `nkgui::NkGuiMenuStyle::greyed` | champ |
| `nkgui::NkGuiMenuStyle::hauteur` | `nkgui::NkGuiMenuStyle::height` | champ |
| `nkgui::NkGuiMenuStyle::icone` | `nkgui::NkGuiMenuStyle::icon` | champ |
| `nkgui::NkGuiMenuStyle::iconeDe` | `nkgui::NkGuiMenuStyle::iconOf` | champ |
| `nkgui::NkGuiMenuStyle::iconeUser` | `nkgui::NkGuiMenuStyle::iconUser` | champ |
| `nkgui::NkGuiMenuStyle::niveau` | `nkgui::NkGuiMenuStyle::level` | champ |
| `nkgui::NkGuiMenuStyle::ombre` | `nkgui::NkGuiMenuStyle::shadow` | champ |
| `nkgui::NkGuiMenuStyle::rayon` | `nkgui::NkGuiMenuStyle::radius` | champ |
| `nkgui::NkGuiMenuStyle::rayonCadre` | `nkgui::NkGuiMenuStyle::frameRadius` | champ |
| `nkgui::NkGuiMenuStyle::retrait` | `nkgui::NkGuiMenuStyle::indent` | champ |
| `nkgui::NkGuiMenuStyle::separateur` | `nkgui::NkGuiMenuStyle::separator` | champ |
| `nkgui::NkGuiMenuStyle::survol` | `nkgui::NkGuiMenuStyle::hover` | champ |
| `nkgui::NkGuiMenuStyle::teinte` | `nkgui::NkGuiMenuStyle::tint` | champ |
| `nkgui::NkGuiMenuStyle::texte` | `nkgui::NkGuiMenuStyle::text` | champ |
| `nkgui::NkGuiMenuStyle::titreColonne` | `nkgui::NkGuiMenuStyle::columnTitle` | champ |
| `nkgui::NkGuiMenuStyle::trait` | `nkgui::NkGuiMenuStyle::line` | champ |
| `nkgui::NkGuiModele::Entree::chemin` | `nkgui::NkGuiTemplate::Input::path` | champ |
| `nkgui::NkGuiModele::Entree::ecritures` | `nkgui::NkGuiTemplate::Input::writes` | champ |
| `nkgui::NkGuiModele::Entree::valeur` | `nkgui::NkGuiTemplate::Input::value` | champ |
| `nkgui::NkGuiMonteEtat::dispositions` | `nkgui::NkGuiMountState::layouts` | champ |
| `nkgui::NkGuiMonteEtat::Entree::actif` | `nkgui::NkGuiMountState::Input::active` | champ |
| `nkgui::NkGuiMonteEtat::Entree::activiteDite` | `nkgui::NkGuiMountState::Input::namedActivity` | champ |
| `nkgui::NkGuiMonteEtat::Entree::cle` | `nkgui::NkGuiMountState::Input::key` | champ |
| `nkgui::NkGuiMonteEtat::Entree::deplacement` | `nkgui::NkGuiMountState::Input::move` | champ |
| `nkgui::NkGuiMonteEtat::Entree::icone` | `nkgui::NkGuiMountState::Input::icon` | champ |
| `nkgui::NkGuiMonteEtat::Entree::iconeDite` | `nkgui::NkGuiMountState::Input::namedIcon` | champ |
| `nkgui::NkGuiMonteEtat::Entree::imageDite` | `nkgui::NkGuiMountState::Input::namedImage` | champ |
| `nkgui::NkGuiMonteEtat::Entree::initialise` | `nkgui::NkGuiMountState::Input::initialized` | champ |
| `nkgui::NkGuiMonteEtat::Entree::raison` | `nkgui::NkGuiMountState::Input::reason` | champ |
| `nkgui::NkGuiMonteEtat::Entree::texte` | `nkgui::NkGuiMountState::Input::text` | champ |
| `nkgui::NkGuiMonteEtat::Entree::visibiliteDite` | `nkgui::NkGuiMountState::Input::namedVisibility` | champ |
| `nkgui::NkGuiMonteEtat::rapportDispositions` | `nkgui::NkGuiMountState::layoutReport` | champ |
| `nkgui::NkGuiMonteItem::aValeur` | `nkgui::NkGuiMountItem::aValue` | champ |
| `nkgui::NkGuiMonteItem::axeHorizontal` | `nkgui::NkGuiMountItem::horizontalAxis` | champ |
| `nkgui::NkGuiMonteItem::champVide` | `nkgui::NkGuiMountItem::emptyField` | champ |
| `nkgui::NkGuiMonteItem::conteneur` | `nkgui::NkGuiMountItem::container` | champ |
| `nkgui::NkGuiMonteItem::deborde` | `nkgui::NkGuiMountItem::overflows` | champ |
| `nkgui::NkGuiMonteItem::profondeur` | `nkgui::NkGuiMountItem::depth` | champ |
| `nkgui::NkGuiMonteItem::valeur` | `nkgui::NkGuiMountItem::value` | champ |
| `nkgui::NkGuiMonteRapport::aDesaccordPose` | `nkgui::NkGuiMountReport::hasMismatchSet` | champ |
| `nkgui::NkGuiMonteRapport::apparencesLues` | `nkgui::NkGuiMountReport::readAppearances` | champ |
| `nkgui::NkGuiMonteRapport::apparencesNonPeintes` | `nkgui::NkGuiMountReport::unpaintedAppearances` | champ |
| `nkgui::NkGuiMonteRapport::apparencesPeintes` | `nkgui::NkGuiMountReport::paintedAppearances` | champ |
| `nkgui::NkGuiMonteRapport::attributsNonHonores` | `nkgui::NkGuiMountReport::unhonoredAttributes` | champ |
| `nkgui::NkGuiMonteRapport::barresMenu` | `nkgui::NkGuiMountReport::menuBars` | champ |
| `nkgui::NkGuiMonteRapport::centrages` | `nkgui::NkGuiMountReport::centerings` | champ |
| `nkgui::NkGuiMonteRapport::centragesImpossibles` | `nkgui::NkGuiMountReport::impossibleCenterings` | champ |
| `nkgui::NkGuiMonteRapport::ciblesInconnues` | `nkgui::NkGuiMountReport::unknownTargets` | champ |
| `nkgui::NkGuiMonteRapport::conteneursSansTaille` | `nkgui::NkGuiMountReport::containersWithoutSize` | champ |
| `nkgui::NkGuiMonteRapport::conteneursTailleFlux` | `nkgui::NkGuiMountReport::containersFlowSize` | champ |
| `nkgui::NkGuiMonteRapport::couleurDemandee` | `nkgui::NkGuiMountReport::requestedColor` | champ |
| `nkgui::NkGuiMonteRapport::couleurOccurrences` | `nkgui::NkGuiMountReport::colorOccurrences` | champ |
| `nkgui::NkGuiMonteRapport::couleursDebordees` | `nkgui::NkGuiMountReport::overflowedColors` | champ |
| `nkgui::NkGuiMonteRapport::couleursDistinctes` | `nkgui::NkGuiMountReport::distinctColors` | champ |
| `nkgui::NkGuiMonteRapport::couleursTranslucides` | `nkgui::NkGuiMountReport::translucentColors` | champ |
| `nkgui::NkGuiMonteRapport::courbes` | `nkgui::NkGuiMountReport::curves` | champ |
| `nkgui::NkGuiMonteRapport::courbesSansHote` | `nkgui::NkGuiMountReport::curvesWithoutHost` | champ |
| `nkgui::NkGuiMonteRapport::debordements` | `nkgui::NkGuiMountReport::overflows` | champ |
| `nkgui::NkGuiMonteRapport::derniereRacineIntrouvable` | `nkgui::NkGuiMountReport::lastMissingRoot` | champ |
| `nkgui::NkGuiMonteRapport::desaccordDemande` | `nkgui::NkGuiMountReport::mismatchRequested` | champ |
| `nkgui::NkGuiMonteRapport::desaccordId` | `nkgui::NkGuiMountReport::mismatchId` | champ |
| `nkgui::NkGuiMonteRapport::desaccordMonte` | `nkgui::NkGuiMountReport::mismatchMounted` | champ |
| `nkgui::NkGuiMonteRapport::ecartesParPlateforme` | `nkgui::NkGuiMountReport::discardedByPlatform` | champ |
| `nkgui::NkGuiMonteRapport::elementsMenuHorsMenu` | `nkgui::NkGuiMountReport::menuElementsOutsideMenu` | champ |
| `nkgui::NkGuiMonteRapport::espacesFlexibles` | `nkgui::NkGuiMountReport::flexibleSpaces` | champ |
| `nkgui::NkGuiMonteRapport::etatsNonAppliques` | `nkgui::NkGuiMountReport::unappliedStates` | champ |
| `nkgui::NkGuiMonteRapport::evenementsExposes` | `nkgui::NkGuiMountReport::exposedEvents` | champ |
| `nkgui::NkGuiMonteRapport::fenetresDeplacees` | `nkgui::NkGuiMountReport::movedWindows` | champ |
| `nkgui::NkGuiMonteRapport::flagsNonAppliques` | `nkgui::NkGuiMountReport::unappliedFlags` | champ |
| `nkgui::NkGuiMonteRapport::formes` | `nkgui::NkGuiMountReport::shapes` | champ |
| `nkgui::NkGuiMonteRapport::formesNonPeintes` | `nkgui::NkGuiMountReport::unpaintedShapes` | champ |
| `nkgui::NkGuiMonteRapport::formesPeintes` | `nkgui::NkGuiMountReport::paintedShapes` | champ |
| `nkgui::NkGuiMonteRapport::hotes` | `nkgui::NkGuiMountReport::hosts` | champ |
| `nkgui::NkGuiMonteRapport::hotesNonRemplis` | `nkgui::NkGuiMountReport::unfilledHosts` | champ |
| `nkgui::NkGuiMonteRapport::iconesDemandees` | `nkgui::NkGuiMountReport::requestedIcons` | champ |
| `nkgui::NkGuiMonteRapport::iconesManquantes` | `nkgui::NkGuiMountReport::missingIcons` | champ |
| `nkgui::NkGuiMonteRapport::imagesNonResolues` | `nkgui::NkGuiMountReport::unresolvedImages` | champ |
| `nkgui::NkGuiMonteRapport::imagesPeintes` | `nkgui::NkGuiMountReport::paintedImages` | champ |
| `nkgui::NkGuiMonteRapport::infobullesPosees` | `nkgui::NkGuiMountReport::tooltipsSet` | champ |
| `nkgui::NkGuiMonteRapport::invisibles` | `nkgui::NkGuiMountReport::invisible` | champ |
| `nkgui::NkGuiMonteRapport::listesNonRemplies` | `nkgui::NkGuiMountReport::unfilledLists` | champ |
| `nkgui::NkGuiMonteRapport::menusContextuelsOuverts` | `nkgui::NkGuiMountReport::openContextMenus` | champ |
| `nkgui::NkGuiMonteRapport::menusContextuelsSansHote` | `nkgui::NkGuiMountReport::contextMenusWithoutHost` | champ |
| `nkgui::NkGuiMonteRapport::menusOuverts` | `nkgui::NkGuiMountReport::openMenus` | champ |
| `nkgui::NkGuiMonteRapport::modales` | `nkgui::NkGuiMountReport::modals` | champ |
| `nkgui::NkGuiMonteRapport::montes` | `nkgui::NkGuiMountReport::mounted` | champ |
| `nkgui::NkGuiMonteRapport::nomsSections` | `nkgui::NkGuiMountReport::sectionNames` | champ |
| `nkgui::NkGuiMonteRapport::pointsCourbeDeplaces` | `nkgui::NkGuiMountReport::movedCurvePoints` | champ |
| `nkgui::NkGuiMonteRapport::posesFeuilles` | `nkgui::NkGuiMountReport::leafSets` | champ |
| `nkgui::NkGuiMonteRapport::posesNonConsommes` | `nkgui::NkGuiMountReport::unconsumedSets` | champ |
| `nkgui::NkGuiMonteRapport::raccourcisAffiches` | `nkgui::NkGuiMountReport::shownShortcuts` | champ |
| `nkgui::NkGuiMonteRapport::racinesIntrouvables` | `nkgui::NkGuiMountReport::missingRoots` | champ |
| `nkgui::NkGuiMonteRapport::racinesMontees` | `nkgui::NkGuiMountReport::mountedRoots` | champ |
| `nkgui::NkGuiMonteRapport::rolesInconnus` | `nkgui::NkGuiMountReport::unknownRoles` | champ |
| `nkgui::NkGuiMonteRapport::surimpressions` | `nkgui::NkGuiMountReport::overlays` | champ |
| `nkgui::NkGuiMonteRapport::taillesNonHonorees` | `nkgui::NkGuiMountReport::unhonoredSizes` | champ |
| `nkgui::NkGuiMonteRapport::toiles` | `nkgui::NkGuiMountReport::canvases` | champ |
| `nkgui::NkGuiMonteRapport::toilesDeplacees` | `nkgui::NkGuiMountReport::movedCanvases` | champ |
| `nkgui::NkGuiMonteRapport::toilesNonRemplies` | `nkgui::NkGuiMountReport::unfilledCanvases` | champ |
| `nkgui::NkGuiMonteRapport::toilesZoomees` | `nkgui::NkGuiMountReport::zoomedCanvases` | champ |
| `nkgui::NkGuiMonteRapport::zonesAmarrees` | `nkgui::NkGuiMountReport::dockedZones` | champ |
| `nkgui::NkGuiMonteRapport::zonesSansPanneau` | `nkgui::NkGuiMountReport::zonesWithoutPanel` | champ |
| `nkgui::NkGuiNavigation::actif` | `nkgui::NkGuiNavigation::active` | champ |
| `nkgui::NkGuiNavigation::echapPose` | `nkgui::NkGuiNavigation::escapeSet` | champ |
| `nkgui::NkGuiNote::annexe` | `nkgui::NkGuiNote::annex` | champ |
| `nkgui::NkGuiNote::cle` | `nkgui::NkGuiNote::key` | champ |
| `nkgui::NkGuiNote::etats` | `nkgui::NkGuiNote::states` | champ |
| `nkgui::NkGuiNote::libelle` | `nkgui::NkGuiNote::label` | champ |
| `nkgui::NkGuiNote::niveau` | `nkgui::NkGuiNote::level` | champ |
| `nkgui::NkGuiPatrons::corps` | `nkgui::NkGuiPatrons::body` | champ |
| `nkgui::NkGuiPatrons::noms` | `nkgui::NkGuiPatrons::names` | champ |
| `nkgui::NkGuiPeinture::aFond` | `nkgui::NkGuiPaint::aBackground` | champ |
| `nkgui::NkGuiPeinture::aRayon` | `nkgui::NkGuiPaint::aRadius` | champ |
| `nkgui::NkGuiPeinture::contourLargeur` | `nkgui::NkGuiPaint::contourWidth` | champ |
| `nkgui::NkGuiPeinture::declare` | `nkgui::NkGuiPaint::declared` | champ |
| `nkgui::NkGuiPeinture::fond` | `nkgui::NkGuiPaint::background` | champ |
| `nkgui::NkGuiPeinture::nonLues` | `nkgui::NkGuiPaint::unread` | champ |
| `nkgui::NkGuiPeinture::rayon` | `nkgui::NkGuiPaint::radius` | champ |
| `nkgui::NkGuiPlacement::aTaille` | `nkgui::NkGuiPlacement::aSize` | champ |
| `nkgui::NkGuiRappels::dernierSansDestinataire` | `nkgui::NkGuiCallbacks::lastWithoutRecipient` | champ |
| `nkgui::NkGuiRappels::mNoms` | `nkgui::NkGuiCallbacks::mNames` | champ |
| `nkgui::NkGuiRappels::mRappels` | `nkgui::NkGuiCallbacks::mCallbacks` | champ |
| `nkgui::NkGuiRappels::refuses` | `nkgui::NkGuiCallbacks::rejected` | champ |
| `nkgui::NkGuiRappels::remplaces` | `nkgui::NkGuiCallbacks::replaced` | champ |
| `nkgui::NkGuiRappels::sansDestinataire` | `nkgui::NkGuiCallbacks::noRecipient` | champ |
| `nkgui::NkGuiRappels::servis` | `nkgui::NkGuiCallbacks::served` | champ |
| `nkgui::NkGuiRapportComposants::attributsSurcharges` | `nkgui::NkGuiComponentsReport::overriddenAttributes` | champ |
| `nkgui::NkGuiRapportComposants::comportementsCopies` | `nkgui::NkGuiComponentsReport::copiedBehaviors` | champ |
| `nkgui::NkGuiRapportComposants::enfantsSansSlot` | `nkgui::NkGuiComponentsReport::childrenWithoutSlot` | champ |
| `nkgui::NkGuiRapportComposants::noms` | `nkgui::NkGuiComponentsReport::names` | champ |
| `nkgui::NkGuiRapportComposants::racinesMultiples` | `nkgui::NkGuiComponentsReport::multipleRoots` | champ |
| `nkgui::NkGuiRapportComposants::referencesReecrites` | `nkgui::NkGuiComponentsReport::rewrittenReferences` | champ |
| `nkgui::NkGuiRapportComposants::refuses` | `nkgui::NkGuiComponentsReport::rejected` | champ |
| `nkgui::NkGuiRapportComposants::slotsRemplis` | `nkgui::NkGuiComponentsReport::filledSlots` | champ |
| `nkgui::NkGuiRapportComposants::slotsVides` | `nkgui::NkGuiComponentsReport::emptySlots` | champ |
| `nkgui::NkGuiRapportDispositions::amarrages` | `nkgui::NkGuiLayoutsReport::dockings` | champ |
| `nkgui::NkGuiRapportDispositions::centresMultiples` | `nkgui::NkGuiLayoutsReport::multipleCenters` | champ |
| `nkgui::NkGuiRapportDispositions::cotesInconnus` | `nkgui::NkGuiLayoutsReport::unknownSides` | champ |
| `nkgui::NkGuiRapportDispositions::dispositions` | `nkgui::NkGuiLayoutsReport::layouts` | champ |
| `nkgui::NkGuiRapportDispositions::fractionsHorsBornes` | `nkgui::NkGuiLayoutsReport::fractionsOutOfBounds` | champ |
| `nkgui::NkGuiRapportDispositions::refuses` | `nkgui::NkGuiLayoutsReport::rejected` | champ |
| `nkgui::NkGuiRapportEval::affectations` | `nkgui::NkGuiEvalReport::assignments` | champ |
| `nkgui::NkGuiRapportEval::appels` | `nkgui::NkGuiEvalReport::calls` | champ |
| `nkgui::NkGuiRapportEval::branchesPrises` | `nkgui::NkGuiEvalReport::takenBranches` | champ |
| `nkgui::NkGuiRapportEval::graphe` | `nkgui::NkGuiEvalReport::graph` | champ |
| `nkgui::NkGuiRapportEval::grapheIgnore` | `nkgui::NkGuiEvalReport::ignoredGraph` | champ |
| `nkgui::NkGuiRapportEval::refusees` | `nkgui::NkGuiEvalReport::rejected` | champ |
| `nkgui::NkGuiRapportEval::uiReconnues` | `nkgui::NkGuiEvalReport::recognizedUi` | champ |
| `nkgui::NkGuiRapportEval::uiSansHote` | `nkgui::NkGuiEvalReport::uiWithoutHost` | champ |
| `nkgui::NkGuiRapportEval::uiServies` | `nkgui::NkGuiEvalReport::servedUi` | champ |
| `nkgui::NkGuiRapportEvenements::comportementsDeclenches` | `nkgui::NkGuiEventsReport::triggeredBehaviors` | champ |
| `nkgui::NkGuiRapportEvenements::comportementsIgnores` | `nkgui::NkGuiEventsReport::ignoredBehaviors` | champ |
| `nkgui::NkGuiRapportEvenements::evenementsInconnus` | `nkgui::NkGuiEventsReport::unknownEvents` | champ |
| `nkgui::NkGuiRapportEvenements::evenementsSansSource` | `nkgui::NkGuiEventsReport::eventsWithoutSource` | champ |
| `nkgui::NkGuiRapportEvenements::faits` | `nkgui::NkGuiEventsReport::done` | champ |
| `nkgui::NkGuiRapportGraphe::compiles` | `nkgui::NkGuiGraphReport::compiled` | champ |
| `nkgui::NkGuiRapportGraphe::fils` | `nkgui::NkGuiGraphReport::children` | champ |
| `nkgui::NkGuiRapportGraphe::graphes` | `nkgui::NkGuiGraphReport::graphs` | champ |
| `nkgui::NkGuiRapportGraphe::noeuds` | `nkgui::NkGuiGraphReport::nodes` | champ |
| `nkgui::NkGuiRapportGraphe::refuses` | `nkgui::NkGuiGraphReport::rejected` | champ |
| `nkgui::NkGuiRapportInclusions::illisibles` | `nkgui::NkGuiIncludesReport::unreadable` | champ |
| `nkgui::NkGuiRapportInclusions::introuvables` | `nkgui::NkGuiIncludesReport::missing` | champ |
| `nkgui::NkGuiRapportInclusions::nonResolues` | `nkgui::NkGuiIncludesReport::unresolved` | champ |
| `nkgui::NkGuiRapportInclusions::refuses` | `nkgui::NkGuiIncludesReport::rejected` | champ |
| `nkgui::NkGuiRapportInclusions::resolues` | `nkgui::NkGuiIncludesReport::resolved` | champ |
| `nkgui::NkGuiRapportInclusions::sectionsApportees` | `nkgui::NkGuiIncludesReport::broughtSections` | champ |
| `nkgui::NkGuiRapportTheme::debordees` | `nkgui::NkGuiThemeReport::overflowed` | champ |
| `nkgui::NkGuiRapportTheme::jetons` | `nkgui::NkGuiThemeReport::tokens` | champ |
| `nkgui::NkGuiRapportTheme::nomTheme` | `nkgui::NkGuiThemeReport::themeName` | champ |
| `nkgui::NkGuiRapportTheme::refuses` | `nkgui::NkGuiThemeReport::rejected` | champ |
| `nkgui::NkGuiRapportTheme::sansSens` | `nkgui::NkGuiThemeReport::noDirection` | champ |
| `nkgui::NkGuiRapportTheme::sansValeur` | `nkgui::NkGuiThemeReport::noValue` | champ |
| `nkgui::NkGuiRasterTexture::canaux` | `nkgui::NkGuiRasterTexture::channels` | champ |
| `nkgui::NkGuiRoleInfo::categorie` | `nkgui::NkGuiRoleInfo::category` | champ |
| `nkgui::NkGuiRoleInfo::extrait` | `nkgui::NkGuiRoleInfo::extract` | champ |
| `nkgui::NkGuiRoleInfo::famille` | `nkgui::NkGuiRoleInfo::family` | champ |
| `nkgui::NkGuiRoleInfo::familleNom` | `nkgui::NkGuiRoleInfo::familyName` | champ |
| `nkgui::NkGuiRoleInfo::herite` | `nkgui::NkGuiRoleInfo::inherited` | champ |
| `nkgui::NkGuiRoleInfo::integre` | `nkgui::NkGuiRoleInfo::builtin` | champ |
| `nkgui::NkGuiRoleInfo::nom` | `nkgui::NkGuiRoleInfo::name` | champ |
| `nkgui::NkGuiRoleInfo::provenance` | `nkgui::NkGuiRoleInfo::origin` | champ |
| `nkgui::NkGuiTabBarOptions::cote` | `nkgui::NkGuiTabBarOptions::side` | champ |
| `nkgui::NkGuiTabBarOptions::ecart` | `nkgui::NkGuiTabBarOptions::gap` | champ |
| `nkgui::NkGuiTabBarOptions::icone` | `nkgui::NkGuiTabBarOptions::icon` | champ |
| `nkgui::NkGuiTabBarOptions::iconeUser` | `nkgui::NkGuiTabBarOptions::iconUser` | champ |
| `nkgui::NkGuiTabBarOptions::infobulles` | `nkgui::NkGuiTabBarOptions::tooltips` | champ |
| `nkgui::NkGuiTabBarOptions::refermable` | `nkgui::NkGuiTabBarOptions::closable` | champ |
| `nkgui::NkGuiTabBarOptions::selectionImposee` | `nkgui::NkGuiTabBarOptions::forcedSelection` | champ |
| `nkgui::NkGuiTableJetons::mJetons` | `nkgui::NkGuiTokenTable::mTokens` | champ |
| `nkgui::NkGuiTableJetons::mVariante` | `nkgui::NkGuiTokenTable::mVariant` | champ |
| `nkgui::NkGuiTextUndo::avant` | `nkgui::NkGuiTextUndo::before` | champ |
| `nkgui::NkGuiTextUndo::caretFinPas` | `nkgui::NkGuiTextUndo::caretEndStep` | champ |
| `nkgui::NkGuiTextUndo::Etat::texte` | `nkgui::NkGuiTextUndo::State::text` | champ |
| `nkgui::NkGuiTextUndo::frappePrecedente` | `nkgui::NkGuiTextUndo::typedPrevious` | champ |
| `nkgui::NkGuiTextUndo::pile` | `nkgui::NkGuiTextUndo::stack` | champ |
| `nkgui::NkGuiTextUndo::proprio` | `nkgui::NkGuiTextUndo::owner` | champ |
| `nkgui::NkGuiTextUndo::refaire` | `nkgui::NkGuiTextUndo::redo` | champ |
| `nkgui::NkGuiTextUndo::tempsActuel` | `nkgui::NkGuiTextUndo::currentTime` | champ |
| `nkgui::NkGuiTextUndo::tempsDernierPas` | `nkgui::NkGuiTextUndo::lastStepTime` | champ |
| `nkgui::NkGuiTraduction::cle` | `nkgui::NkGuiTranslation::key` | champ |
| `nkgui::NkGuiValeur::booleen` | `nkgui::NkGuiValue::boolean` | champ |
| `nkgui::NkGuiValeur::jeton` | `nkgui::NkGuiValue::token` | champ |
| `nkgui::NkGuiValeur::nombre` | `nkgui::NkGuiValue::number` | champ |
| `nkgui::NkGuiValeurPatron::cle` | `nkgui::NkGuiPatternValue::key` | champ |
| `nkgui::NkGuiValeurPatron::texte` | `nkgui::NkGuiPatternValue::text` | champ |
| `nkgui::NkGuiVue::centre` | `nkgui::NkGuiView::center` | champ |
| `nkgui::NkGuiWindowMeta::tabCloseVue` | `nkgui::NkGuiWindowMeta::tabCloseSeen` | champ |
| `nkgui::NkZoneNommee::nom` | `nkgui::NkNamedZone::name` | champ |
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
