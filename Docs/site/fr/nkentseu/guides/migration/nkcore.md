---
titre: Migration de NKCore : anciens et nouveaux noms
resume: Les anciens noms de NKCore et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkcore
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `signalinterface::NkEtatSignalInterface` | `signalinterface::NkInterfaceSignalState` | structure |
| `NkFlux` | `NkStdStream` | énumération |
| `NkRappelSignalInterface` | `NkInterfaceWakeCallback` | alias de type |
| `NkSortieJournal` | `NkOutputLogCallback` | alias de type |
| `Byte::Value::_0` | `Byte::Value::NK_Byte_0` | valeur d'énumération |
| `Byte::Value::_1` | `Byte::Value::NK_Byte_1` | valeur d'énumération |
| `Byte::Value::_2` | `Byte::Value::NK_Byte_2` | valeur d'énumération |
| `Byte::Value::_3` | `Byte::Value::NK_Byte_3` | valeur d'énumération |
| `Byte::Value::_4` | `Byte::Value::NK_Byte_4` | valeur d'énumération |
| `Byte::Value::_5` | `Byte::Value::NK_Byte_5` | valeur d'énumération |
| `Byte::Value::_6` | `Byte::Value::NK_Byte_6` | valeur d'énumération |
| `Byte::Value::_7` | `Byte::Value::NK_Byte_7` | valeur d'énumération |
| `Byte::Value::_8` | `Byte::Value::NK_Byte_8` | valeur d'énumération |
| `Byte::Value::_9` | `Byte::Value::NK_Byte_9` | valeur d'énumération |
| `Byte::Value::_a` | `Byte::Value::NK_Byte_A` | valeur d'énumération |
| `Byte::Value::_b` | `Byte::Value::NK_Byte_B` | valeur d'énumération |
| `Byte::Value::_c` | `Byte::Value::NK_Byte_C` | valeur d'énumération |
| `Byte::Value::_d` | `Byte::Value::NK_Byte_D` | valeur d'énumération |
| `Byte::Value::_e` | `Byte::Value::NK_Byte_E` | valeur d'énumération |
| `Byte::Value::_f` | `Byte::Value::NK_Byte_F` | valeur d'énumération |
| `NkAssertAction::NK_ABORT` | `NkAssertAction::NK_AssertAction_Abort` | valeur d'énumération |
| `NkAssertAction::NK_BREAK` | `NkAssertAction::NK_AssertAction_Break` | valeur d'énumération |
| `NkAssertAction::NK_CONTINUE` | `NkAssertAction::NK_AssertAction_Continue` | valeur d'énumération |
| `NkAssertAction::NK_IGNORE` | `NkAssertAction::NK_AssertAction_Ignore` | valeur d'énumération |
| `NkAssertAction::NK_IGNORE_ALL` | `NkAssertAction::NK_AssertAction_Ignore_All` | valeur d'énumération |
| `NkFlux::Erreur` | `NkStdStream::NK_StdStream_Error` | valeur d'énumération |
| `NkFlux::Sortie` | `NkStdStream::NK_StdStream_Output` | valeur d'énumération |
| `NkMemoryOrder::NK_ACQREL` | `NkMemoryOrder::NK_MemoryOrder_Acqrel` | valeur d'énumération |
| `NkMemoryOrder::NK_ACQUIRE` | `NkMemoryOrder::NK_MemoryOrder_Acquire` | valeur d'énumération |
| `NkMemoryOrder::NK_CONSUME` | `NkMemoryOrder::NK_MemoryOrder_Consume` | valeur d'énumération |
| `NkMemoryOrder::NK_RELAXED` | `NkMemoryOrder::NK_MemoryOrder_Relaxed` | valeur d'énumération |
| `NkMemoryOrder::NK_RELEASE` | `NkMemoryOrder::NK_MemoryOrder_Release` | valeur d'énumération |
| `NkMemoryOrder::NK_SEQCST` | `NkMemoryOrder::NK_MemoryOrder_Seqcst` | valeur d'énumération |
| `NkSourceInterface::NkSourceCollab` | `NkSourceInterface::NK_SourceInterface_Collab` | valeur d'énumération |
| `NkSourceInterface::NkSourceGit` | `NkSourceInterface::NK_SourceInterface_Git` | valeur d'énumération |
| `NkSourceInterface::NkSourceIA` | `NkSourceInterface::NK_SourceInterface_AI` | valeur d'énumération |
| `NkSourceInterface::NkSourceJenga` | `NkSourceInterface::NK_SourceInterface_Jenga` | valeur d'énumération |
| `NkSourceInterface::NkSourceNombre` | `NkSourceInterface::NK_SourceInterface_Count` | valeur d'énumération |
| `NkSourceInterface::NkSourceProcessus` | `NkSourceInterface::NK_SourceInterface_Process` | valeur d'énumération |
| `NkSourceInterface::NkSourcePty` | `NkSourceInterface::NK_SourceInterface_Pty` | valeur d'énumération |
| `platform::NkArchitectureType::NK_ARM32` | `platform::NkArchitectureType::NK_ArchitectureType_ARM32` | valeur d'énumération |
| `platform::NkArchitectureType::NK_ARM64` | `platform::NkArchitectureType::NK_ArchitectureType_ARM64` | valeur d'énumération |
| `platform::NkArchitectureType::NK_ARM9` | `platform::NkArchitectureType::NK_ArchitectureType_ARM9` | valeur d'énumération |
| `platform::NkArchitectureType::NK_MIPS` | `platform::NkArchitectureType::NK_ArchitectureType_Mips` | valeur d'énumération |
| `platform::NkArchitectureType::NK_PPC32` | `platform::NkArchitectureType::NK_ArchitectureType_Ppc_32` | valeur d'énumération |
| `platform::NkArchitectureType::NK_PPC64` | `platform::NkArchitectureType::NK_ArchitectureType_Ppc_64` | valeur d'énumération |
| `platform::NkArchitectureType::NK_RISCV32` | `platform::NkArchitectureType::NK_ArchitectureType_Riscv_32` | valeur d'énumération |
| `platform::NkArchitectureType::NK_RISCV64` | `platform::NkArchitectureType::NK_ArchitectureType_Riscv_64` | valeur d'énumération |
| `platform::NkArchitectureType::NK_UNKNOWN` | `platform::NkArchitectureType::NK_ArchitectureType_Unknown` | valeur d'énumération |
| `platform::NkArchitectureType::NK_WASM` | `platform::NkArchitectureType::NK_ArchitectureType_WASM` | valeur d'énumération |
| `platform::NkArchitectureType::NK_X64` | `platform::NkArchitectureType::NK_ArchitectureType_X64` | valeur d'énumération |
| `platform::NkArchitectureType::NK_X86` | `platform::NkArchitectureType::NK_ArchitectureType_X86` | valeur d'énumération |
| `platform::NkDisplayType::NK_ANDROID` | `platform::NkDisplayType::NK_DisplayType_Android` | valeur d'énumération |
| `platform::NkDisplayType::NK_COCOA` | `platform::NkDisplayType::NK_DisplayType_Cocoa` | valeur d'énumération |
| `platform::NkDisplayType::NK_HARMONY_OS` | `platform::NkDisplayType::NK_DisplayType_Harmony_OS` | valeur d'énumération |
| `platform::NkDisplayType::NK_NONE` | `platform::NkDisplayType::NK_DisplayType_None` | valeur d'énumération |
| `platform::NkDisplayType::NK_WAYLAND` | `platform::NkDisplayType::NK_DisplayType_Wayland` | valeur d'énumération |
| `platform::NkDisplayType::NK_WIN32` | `platform::NkDisplayType::NK_DisplayType_Win_32` | valeur d'énumération |
| `platform::NkDisplayType::NK_XCB` | `platform::NkDisplayType::NK_DisplayType_XCB` | valeur d'énumération |
| `platform::NkDisplayType::NK_XLIB` | `platform::NkDisplayType::NK_DisplayType_Xlib` | valeur d'énumération |
| `platform::NkGraphicsAPI::NK_DIRECTX` | `platform::NkGraphicsAPI::NK_GraphicsAPI_Directx` | valeur d'énumération |
| `platform::NkGraphicsAPI::NK_METAL` | `platform::NkGraphicsAPI::NK_GraphicsAPI_Metal` | valeur d'énumération |
| `platform::NkGraphicsAPI::NK_NONE` | `platform::NkGraphicsAPI::NK_GraphicsAPI_None` | valeur d'énumération |
| `platform::NkGraphicsAPI::NK_OPENGL` | `platform::NkGraphicsAPI::NK_GraphicsAPI_OpenGL` | valeur d'énumération |
| `platform::NkGraphicsAPI::NK_SOFTWARE` | `platform::NkGraphicsAPI::NK_GraphicsAPI_Software` | valeur d'énumération |
| `platform::NkGraphicsAPI::NK_VULKAN` | `platform::NkGraphicsAPI::NK_GraphicsAPI_Vulkan` | valeur d'énumération |
| `platform::NkPlatformType::NK_ANDROID` | `platform::NkPlatformType::NK_PlatformType_Android` | valeur d'énumération |
| `platform::NkPlatformType::NK_BSD` | `platform::NkPlatformType::NK_PlatformType_Bsd` | valeur d'énumération |
| `platform::NkPlatformType::NK_DRAGONFLYBSD` | `platform::NkPlatformType::NK_PlatformType_Dragonflybsd` | valeur d'énumération |
| `platform::NkPlatformType::NK_EMSCRIPTEN` | `platform::NkPlatformType::NK_PlatformType_Emscripten` | valeur d'énumération |
| `platform::NkPlatformType::NK_FREEBSD` | `platform::NkPlatformType::NK_PlatformType_Freebsd` | valeur d'énumération |
| `platform::NkPlatformType::NK_HARMONYOS` | `platform::NkPlatformType::NK_PlatformType_Harmonyos` | valeur d'énumération |
| `platform::NkPlatformType::NK_IOS` | `platform::NkPlatformType::NK_PlatformType_iOS` | valeur d'énumération |
| `platform::NkPlatformType::NK_LINUX` | `platform::NkPlatformType::NK_PlatformType_Linux` | valeur d'énumération |
| `platform::NkPlatformType::NK_MACOS` | `platform::NkPlatformType::NK_PlatformType_macOS` | valeur d'énumération |
| `platform::NkPlatformType::NK_NETBSD` | `platform::NkPlatformType::NK_PlatformType_Netbsd` | valeur d'énumération |
| `platform::NkPlatformType::NK_NINTENDO_DS` | `platform::NkPlatformType::NK_PlatformType_Nintendo_Ds` | valeur d'énumération |
| `platform::NkPlatformType::NK_NINTENDO_SWITCH` | `platform::NkPlatformType::NK_PlatformType_Nintendo_Switch` | valeur d'énumération |
| `platform::NkPlatformType::NK_OPENBSD` | `platform::NkPlatformType::NK_PlatformType_Openbsd` | valeur d'énumération |
| `platform::NkPlatformType::NK_PSP` | `platform::NkPlatformType::NK_PlatformType_Psp` | valeur d'énumération |
| `platform::NkPlatformType::NK_TVOS` | `platform::NkPlatformType::NK_PlatformType_tvOS` | valeur d'énumération |
| `platform::NkPlatformType::NK_UNKNOWN` | `platform::NkPlatformType::NK_PlatformType_Unknown` | valeur d'énumération |
| `platform::NkPlatformType::NK_WATCHOS` | `platform::NkPlatformType::NK_PlatformType_watchOS` | valeur d'énumération |
| `platform::NkPlatformType::NK_WINDOWS` | `platform::NkPlatformType::NK_PlatformType_Windows` | valeur d'énumération |
| `platform::NkPlatformType::NK_WSL` | `platform::NkPlatformType::NK_PlatformType_Wsl` | valeur d'énumération |
| `NkDerniereSourceInterface` | `NkLastInterfaceSourceInstant` | fonction |
| `NkFflushTout` | `NkFflushAll` | fonction |
| `NkNoterSourceInterface` | `NkRecordInterfaceSource` | fonction |
| `NkPoserRappelSignalInterface` | `NkSetInterfaceWakeCallback` | fonction |
| `NkPrintfSortie` | `NkPrintfOutput` | fonction |
| `NkSignalerInterface` | `NkNotifyInterface` | fonction |
| `NkSignalMuette` | `NkIsSignalMuted` | fonction |
| `NkSignauxInterface` | `NkInterfaceSignalCount` | fonction |
| `NkSortieAppelsSysteme` | `NkOutputSystemCallCount` | fonction |
| `NkSortieBrancherJournal` | `NkOutputSetLogCallback` | fonction |
| `NkSortieFixerTampon` | `NkOutputSetBufferSize` | fonction |
| `signalinterface::NkEtat` | `signalinterface::NkSignalState` | fonction |
| `signalinterface::NkInstantsSources` | `signalinterface::NkSourceInstants` | fonction |
| `NkEnumText::Contient` | `NkEnumText::Contains` | méthode |
| `NkEnumText::Egal` | `NkEnumText::Equals` | méthode |
| `NkEnumText::mLongueur` | `NkEnumText::mLength` | champ |
| `NkEnumText::mTexte` | `NkEnumText::mText` | champ |
| `signalinterface::NkEtatSignalInterface::compte` | `signalinterface::NkInterfaceSignalState::count` | champ |
| `signalinterface::NkEtatSignalInterface::donnee` | `signalinterface::NkInterfaceSignalState::userData` | champ |
| `signalinterface::NkEtatSignalInterface::rappel` | `signalinterface::NkInterfaceSignalState::callback` | champ |
| `NkEnumText::CAPACITE` | `NkEnumText::CAPACITY` | variable |
| `NK_A_INTRINSEQUE` | `NK_HAS_INTRINSIC` | macro |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Foundation/NKCore/src/NKCore/Text/NkSortie.h` | `Kernel/Foundation/NKCore/src/NKCore/Text/NkOutput.h` |
