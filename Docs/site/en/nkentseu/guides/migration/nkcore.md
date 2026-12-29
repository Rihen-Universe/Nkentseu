---
titre: Migrating NKCore: former and new names
resume: The former names of NKCore and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkcore
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `signalinterface::NkEtatSignalInterface` | `signalinterface::NkInterfaceSignalState` | struct |
| `NkFlux` | `NkStdStream` | enum |
| `NkRappelSignalInterface` | `NkInterfaceWakeCallback` | type alias |
| `NkSortieJournal` | `NkOutputLogCallback` | type alias |
| `Byte::Value::_0` | `Byte::Value::NK_Byte_0` | enum value |
| `Byte::Value::_1` | `Byte::Value::NK_Byte_1` | enum value |
| `Byte::Value::_2` | `Byte::Value::NK_Byte_2` | enum value |
| `Byte::Value::_3` | `Byte::Value::NK_Byte_3` | enum value |
| `Byte::Value::_4` | `Byte::Value::NK_Byte_4` | enum value |
| `Byte::Value::_5` | `Byte::Value::NK_Byte_5` | enum value |
| `Byte::Value::_6` | `Byte::Value::NK_Byte_6` | enum value |
| `Byte::Value::_7` | `Byte::Value::NK_Byte_7` | enum value |
| `Byte::Value::_8` | `Byte::Value::NK_Byte_8` | enum value |
| `Byte::Value::_9` | `Byte::Value::NK_Byte_9` | enum value |
| `Byte::Value::_a` | `Byte::Value::NK_Byte_A` | enum value |
| `Byte::Value::_b` | `Byte::Value::NK_Byte_B` | enum value |
| `Byte::Value::_c` | `Byte::Value::NK_Byte_C` | enum value |
| `Byte::Value::_d` | `Byte::Value::NK_Byte_D` | enum value |
| `Byte::Value::_e` | `Byte::Value::NK_Byte_E` | enum value |
| `Byte::Value::_f` | `Byte::Value::NK_Byte_F` | enum value |
| `NkAssertAction::NK_ABORT` | `NkAssertAction::NK_AssertAction_Abort` | enum value |
| `NkAssertAction::NK_BREAK` | `NkAssertAction::NK_AssertAction_Break` | enum value |
| `NkAssertAction::NK_CONTINUE` | `NkAssertAction::NK_AssertAction_Continue` | enum value |
| `NkAssertAction::NK_IGNORE` | `NkAssertAction::NK_AssertAction_Ignore` | enum value |
| `NkAssertAction::NK_IGNORE_ALL` | `NkAssertAction::NK_AssertAction_Ignore_All` | enum value |
| `NkFlux::Erreur` | `NkStdStream::NK_StdStream_Error` | enum value |
| `NkFlux::Sortie` | `NkStdStream::NK_StdStream_Output` | enum value |
| `NkMemoryOrder::NK_ACQREL` | `NkMemoryOrder::NK_MemoryOrder_Acqrel` | enum value |
| `NkMemoryOrder::NK_ACQUIRE` | `NkMemoryOrder::NK_MemoryOrder_Acquire` | enum value |
| `NkMemoryOrder::NK_CONSUME` | `NkMemoryOrder::NK_MemoryOrder_Consume` | enum value |
| `NkMemoryOrder::NK_RELAXED` | `NkMemoryOrder::NK_MemoryOrder_Relaxed` | enum value |
| `NkMemoryOrder::NK_RELEASE` | `NkMemoryOrder::NK_MemoryOrder_Release` | enum value |
| `NkMemoryOrder::NK_SEQCST` | `NkMemoryOrder::NK_MemoryOrder_Seqcst` | enum value |
| `NkSourceInterface::NkSourceCollab` | `NkSourceInterface::NK_SourceInterface_Collab` | enum value |
| `NkSourceInterface::NkSourceGit` | `NkSourceInterface::NK_SourceInterface_Git` | enum value |
| `NkSourceInterface::NkSourceIA` | `NkSourceInterface::NK_SourceInterface_AI` | enum value |
| `NkSourceInterface::NkSourceJenga` | `NkSourceInterface::NK_SourceInterface_Jenga` | enum value |
| `NkSourceInterface::NkSourceNombre` | `NkSourceInterface::NK_SourceInterface_Count` | enum value |
| `NkSourceInterface::NkSourceProcessus` | `NkSourceInterface::NK_SourceInterface_Process` | enum value |
| `NkSourceInterface::NkSourcePty` | `NkSourceInterface::NK_SourceInterface_Pty` | enum value |
| `platform::NkArchitectureType::NK_ARM32` | `platform::NkArchitectureType::NK_ArchitectureType_ARM32` | enum value |
| `platform::NkArchitectureType::NK_ARM64` | `platform::NkArchitectureType::NK_ArchitectureType_ARM64` | enum value |
| `platform::NkArchitectureType::NK_ARM9` | `platform::NkArchitectureType::NK_ArchitectureType_ARM9` | enum value |
| `platform::NkArchitectureType::NK_MIPS` | `platform::NkArchitectureType::NK_ArchitectureType_Mips` | enum value |
| `platform::NkArchitectureType::NK_PPC32` | `platform::NkArchitectureType::NK_ArchitectureType_Ppc_32` | enum value |
| `platform::NkArchitectureType::NK_PPC64` | `platform::NkArchitectureType::NK_ArchitectureType_Ppc_64` | enum value |
| `platform::NkArchitectureType::NK_RISCV32` | `platform::NkArchitectureType::NK_ArchitectureType_Riscv_32` | enum value |
| `platform::NkArchitectureType::NK_RISCV64` | `platform::NkArchitectureType::NK_ArchitectureType_Riscv_64` | enum value |
| `platform::NkArchitectureType::NK_UNKNOWN` | `platform::NkArchitectureType::NK_ArchitectureType_Unknown` | enum value |
| `platform::NkArchitectureType::NK_WASM` | `platform::NkArchitectureType::NK_ArchitectureType_WASM` | enum value |
| `platform::NkArchitectureType::NK_X64` | `platform::NkArchitectureType::NK_ArchitectureType_X64` | enum value |
| `platform::NkArchitectureType::NK_X86` | `platform::NkArchitectureType::NK_ArchitectureType_X86` | enum value |
| `platform::NkDisplayType::NK_ANDROID` | `platform::NkDisplayType::NK_DisplayType_Android` | enum value |
| `platform::NkDisplayType::NK_COCOA` | `platform::NkDisplayType::NK_DisplayType_Cocoa` | enum value |
| `platform::NkDisplayType::NK_HARMONY_OS` | `platform::NkDisplayType::NK_DisplayType_Harmony_OS` | enum value |
| `platform::NkDisplayType::NK_NONE` | `platform::NkDisplayType::NK_DisplayType_None` | enum value |
| `platform::NkDisplayType::NK_WAYLAND` | `platform::NkDisplayType::NK_DisplayType_Wayland` | enum value |
| `platform::NkDisplayType::NK_WIN32` | `platform::NkDisplayType::NK_DisplayType_Win_32` | enum value |
| `platform::NkDisplayType::NK_XCB` | `platform::NkDisplayType::NK_DisplayType_XCB` | enum value |
| `platform::NkDisplayType::NK_XLIB` | `platform::NkDisplayType::NK_DisplayType_Xlib` | enum value |
| `platform::NkGraphicsAPI::NK_DIRECTX` | `platform::NkGraphicsAPI::NK_GraphicsAPI_Directx` | enum value |
| `platform::NkGraphicsAPI::NK_METAL` | `platform::NkGraphicsAPI::NK_GraphicsAPI_Metal` | enum value |
| `platform::NkGraphicsAPI::NK_NONE` | `platform::NkGraphicsAPI::NK_GraphicsAPI_None` | enum value |
| `platform::NkGraphicsAPI::NK_OPENGL` | `platform::NkGraphicsAPI::NK_GraphicsAPI_OpenGL` | enum value |
| `platform::NkGraphicsAPI::NK_SOFTWARE` | `platform::NkGraphicsAPI::NK_GraphicsAPI_Software` | enum value |
| `platform::NkGraphicsAPI::NK_VULKAN` | `platform::NkGraphicsAPI::NK_GraphicsAPI_Vulkan` | enum value |
| `platform::NkPlatformType::NK_ANDROID` | `platform::NkPlatformType::NK_PlatformType_Android` | enum value |
| `platform::NkPlatformType::NK_BSD` | `platform::NkPlatformType::NK_PlatformType_Bsd` | enum value |
| `platform::NkPlatformType::NK_DRAGONFLYBSD` | `platform::NkPlatformType::NK_PlatformType_Dragonflybsd` | enum value |
| `platform::NkPlatformType::NK_EMSCRIPTEN` | `platform::NkPlatformType::NK_PlatformType_Emscripten` | enum value |
| `platform::NkPlatformType::NK_FREEBSD` | `platform::NkPlatformType::NK_PlatformType_Freebsd` | enum value |
| `platform::NkPlatformType::NK_HARMONYOS` | `platform::NkPlatformType::NK_PlatformType_Harmonyos` | enum value |
| `platform::NkPlatformType::NK_IOS` | `platform::NkPlatformType::NK_PlatformType_iOS` | enum value |
| `platform::NkPlatformType::NK_LINUX` | `platform::NkPlatformType::NK_PlatformType_Linux` | enum value |
| `platform::NkPlatformType::NK_MACOS` | `platform::NkPlatformType::NK_PlatformType_macOS` | enum value |
| `platform::NkPlatformType::NK_NETBSD` | `platform::NkPlatformType::NK_PlatformType_Netbsd` | enum value |
| `platform::NkPlatformType::NK_NINTENDO_DS` | `platform::NkPlatformType::NK_PlatformType_Nintendo_Ds` | enum value |
| `platform::NkPlatformType::NK_NINTENDO_SWITCH` | `platform::NkPlatformType::NK_PlatformType_Nintendo_Switch` | enum value |
| `platform::NkPlatformType::NK_OPENBSD` | `platform::NkPlatformType::NK_PlatformType_Openbsd` | enum value |
| `platform::NkPlatformType::NK_PSP` | `platform::NkPlatformType::NK_PlatformType_Psp` | enum value |
| `platform::NkPlatformType::NK_TVOS` | `platform::NkPlatformType::NK_PlatformType_tvOS` | enum value |
| `platform::NkPlatformType::NK_UNKNOWN` | `platform::NkPlatformType::NK_PlatformType_Unknown` | enum value |
| `platform::NkPlatformType::NK_WATCHOS` | `platform::NkPlatformType::NK_PlatformType_watchOS` | enum value |
| `platform::NkPlatformType::NK_WINDOWS` | `platform::NkPlatformType::NK_PlatformType_Windows` | enum value |
| `platform::NkPlatformType::NK_WSL` | `platform::NkPlatformType::NK_PlatformType_Wsl` | enum value |
| `NkDerniereSourceInterface` | `NkLastInterfaceSourceInstant` | function |
| `NkFflushTout` | `NkFflushAll` | function |
| `NkNoterSourceInterface` | `NkRecordInterfaceSource` | function |
| `NkPoserRappelSignalInterface` | `NkSetInterfaceWakeCallback` | function |
| `NkPrintfSortie` | `NkPrintfOutput` | function |
| `NkSignalerInterface` | `NkNotifyInterface` | function |
| `NkSignalMuette` | `NkIsSignalMuted` | function |
| `NkSignauxInterface` | `NkInterfaceSignalCount` | function |
| `NkSortieAppelsSysteme` | `NkOutputSystemCallCount` | function |
| `NkSortieBrancherJournal` | `NkOutputSetLogCallback` | function |
| `NkSortieFixerTampon` | `NkOutputSetBufferSize` | function |
| `signalinterface::NkEtat` | `signalinterface::NkSignalState` | function |
| `signalinterface::NkInstantsSources` | `signalinterface::NkSourceInstants` | function |
| `NkEnumText::Contient` | `NkEnumText::Contains` | method |
| `NkEnumText::Egal` | `NkEnumText::Equals` | method |
| `NkEnumText::mLongueur` | `NkEnumText::mLength` | field |
| `NkEnumText::mTexte` | `NkEnumText::mText` | field |
| `signalinterface::NkEtatSignalInterface::compte` | `signalinterface::NkInterfaceSignalState::count` | field |
| `signalinterface::NkEtatSignalInterface::donnee` | `signalinterface::NkInterfaceSignalState::userData` | field |
| `signalinterface::NkEtatSignalInterface::rappel` | `signalinterface::NkInterfaceSignalState::callback` | field |
| `NkEnumText::CAPACITE` | `NkEnumText::CAPACITY` | variable |
| `NK_A_INTRINSEQUE` | `NK_HAS_INTRINSIC` | macro |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Foundation/NKCore/src/NKCore/Text/NkSortie.h` | `Kernel/Foundation/NKCore/src/NKCore/Text/NkOutput.h` |
