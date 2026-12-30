/**
 * @file NkLegacyNamesNKCore.h
 * @brief Les anciens noms publics du module NKCore, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKCORE_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKCORE_H__

#define NK_ABORT NK_AssertAction_Abort
#define NK_ACQREL NK_MemoryOrder_Acqrel
#define NK_ACQUIRE NK_MemoryOrder_Acquire
#define NK_ARM32 NK_ArchitectureType_ARM32
#define NK_ARM64 NK_ArchitectureType_ARM64
#define NK_ARM9 NK_ArchitectureType_ARM9
#define NK_A_INTRINSEQUE NK_HAS_INTRINSIC
#define NK_BSD NK_PlatformType_Bsd
#define NK_COCOA NK_DisplayType_Cocoa
#define NK_CONSUME NK_MemoryOrder_Consume
#define NK_CONTINUE NK_AssertAction_Continue
#define NK_DIRECTX NK_GraphicsAPI_Directx
#define NK_DRAGONFLYBSD NK_PlatformType_Dragonflybsd
#define NK_EMSCRIPTEN NK_PlatformType_Emscripten
#define NK_ESSAI_EXPANSION NK_TEST_EXPANSION
#define NK_ESSAI_TEXTE NK_TEST_STRINGIZE
#define NK_FREEBSD NK_PlatformType_Freebsd
#define NK_HARMONYOS NK_PlatformType_Harmonyos
#define NK_HARMONY_OS NK_DisplayType_Harmony_OS
#define NK_IGNORE NK_AssertAction_Ignore
#define NK_IGNORE_ALL NK_AssertAction_Ignore_All
#define NK_IOS NK_PlatformType_iOS
#define NK_LINUX NK_PlatformType_Linux
#define NK_MACOS NK_PlatformType_macOS
#define NK_METAL NK_GraphicsAPI_Metal
#define NK_MIPS NK_ArchitectureType_Mips
#define NK_NETBSD NK_PlatformType_Netbsd
#define NK_NINTENDO_DS NK_PlatformType_Nintendo_Ds
#define NK_NINTENDO_SWITCH NK_PlatformType_Nintendo_Switch
#define NK_OPENBSD NK_PlatformType_Openbsd
#define NK_OPENGL NK_GraphicsAPI_OpenGL
#define NK_PPC32 NK_ArchitectureType_Ppc_32
#define NK_PPC64 NK_ArchitectureType_Ppc_64
#define NK_PSP NK_PlatformType_Psp
#define NK_RELAXED NK_MemoryOrder_Relaxed
#define NK_RELEASE NK_MemoryOrder_Release
#define NK_RISCV32 NK_ArchitectureType_Riscv_32
#define NK_RISCV64 NK_ArchitectureType_Riscv_64
#define NK_SEQCST NK_MemoryOrder_Seqcst
#define NK_TVOS NK_PlatformType_tvOS
#define NK_VULKAN NK_GraphicsAPI_Vulkan
#define NK_WASM NK_ArchitectureType_WASM
#define NK_WATCHOS NK_PlatformType_watchOS
#define NK_WAYLAND NK_DisplayType_Wayland
#define NK_WIN32 NK_DisplayType_Win_32
#define NK_WINDOWS NK_PlatformType_Windows
#define NK_WSL NK_PlatformType_Wsl
#define NK_X64 NK_ArchitectureType_X64
#define NK_X86 NK_ArchitectureType_X86
#define NK_XCB NK_DisplayType_XCB
#define NK_XLIB NK_DisplayType_Xlib
#define NkDerniereSourceInterface NkLastInterfaceSourceInstant
#define NkEtat NkSignalState
#define NkEtatSignalInterface NkInterfaceSignalState
#define NkFflushTout NkFflushAll
#define NkFlux NkStdStream
#define NkInstantsSources NkSourceInstants
#define NkNoterSourceInterface NkRecordInterfaceSource
#define NkNullOpt_t NkNullOptType
#define NkPoserRappelSignalInterface NkSetInterfaceWakeCallback
#define NkPrintfSortie NkPrintfOutput
#define NkRappelSignalInterface NkInterfaceWakeCallback
#define NkSignalMuette NkIsSignalMuted
#define NkSignalerInterface NkNotifyInterface
#define NkSignauxInterface NkInterfaceSignalCount
#define NkSortieAppelsSysteme NkOutputSystemCallCount
#define NkSortieBrancherJournal NkOutputSetLogCallback
#define NkSortieFixerTampon NkOutputSetBufferSize
#define NkSortieJournal NkOutputLogCallback
#define NkSourceCollab NK_SourceInterface_Collab
#define NkSourceGit NK_SourceInterface_Git
#define NkSourceIA NK_SourceInterface_AI
#define NkSourceJenga NK_SourceInterface_Jenga
#define NkSourceNombre NK_SourceInterface_Count
#define NkSourceProcessus NK_SourceInterface_Process
#define NkSourcePty NK_SourceInterface_Pty

#if defined(__clang__)
#pragma clang deprecated(NK_ABORT, "ancien nom, remplacé par NK_AssertAction_Abort")
#pragma clang deprecated(NK_ACQREL, "ancien nom, remplacé par NK_MemoryOrder_Acqrel")
#pragma clang deprecated(NK_ACQUIRE, "ancien nom, remplacé par NK_MemoryOrder_Acquire")
#pragma clang deprecated(NK_ARM32, "ancien nom, remplacé par NK_ArchitectureType_ARM32")
#pragma clang deprecated(NK_ARM64, "ancien nom, remplacé par NK_ArchitectureType_ARM64")
#pragma clang deprecated(NK_ARM9, "ancien nom, remplacé par NK_ArchitectureType_ARM9")
#pragma clang deprecated(NK_A_INTRINSEQUE, "ancien nom, remplacé par NK_HAS_INTRINSIC")
#pragma clang deprecated(NK_BSD, "ancien nom, remplacé par NK_PlatformType_Bsd")
#pragma clang deprecated(NK_COCOA, "ancien nom, remplacé par NK_DisplayType_Cocoa")
#pragma clang deprecated(NK_CONSUME, "ancien nom, remplacé par NK_MemoryOrder_Consume")
#pragma clang deprecated(NK_CONTINUE, "ancien nom, remplacé par NK_AssertAction_Continue")
#pragma clang deprecated(NK_DIRECTX, "ancien nom, remplacé par NK_GraphicsAPI_Directx")
#pragma clang deprecated(NK_DRAGONFLYBSD, "ancien nom, remplacé par NK_PlatformType_Dragonflybsd")
#pragma clang deprecated(NK_EMSCRIPTEN, "ancien nom, remplacé par NK_PlatformType_Emscripten")
#pragma clang deprecated(NK_ESSAI_EXPANSION, "ancien nom, remplacé par NK_TEST_EXPANSION")
#pragma clang deprecated(NK_ESSAI_TEXTE, "ancien nom, remplacé par NK_TEST_STRINGIZE")
#pragma clang deprecated(NK_FREEBSD, "ancien nom, remplacé par NK_PlatformType_Freebsd")
#pragma clang deprecated(NK_HARMONYOS, "ancien nom, remplacé par NK_PlatformType_Harmonyos")
#pragma clang deprecated(NK_HARMONY_OS, "ancien nom, remplacé par NK_DisplayType_Harmony_OS")
#pragma clang deprecated(NK_IGNORE, "ancien nom, remplacé par NK_AssertAction_Ignore")
#pragma clang deprecated(NK_IGNORE_ALL, "ancien nom, remplacé par NK_AssertAction_Ignore_All")
#pragma clang deprecated(NK_IOS, "ancien nom, remplacé par NK_PlatformType_iOS")
#pragma clang deprecated(NK_LINUX, "ancien nom, remplacé par NK_PlatformType_Linux")
#pragma clang deprecated(NK_MACOS, "ancien nom, remplacé par NK_PlatformType_macOS")
#pragma clang deprecated(NK_METAL, "ancien nom, remplacé par NK_GraphicsAPI_Metal")
#pragma clang deprecated(NK_MIPS, "ancien nom, remplacé par NK_ArchitectureType_Mips")
#pragma clang deprecated(NK_NETBSD, "ancien nom, remplacé par NK_PlatformType_Netbsd")
#pragma clang deprecated(NK_NINTENDO_DS, "ancien nom, remplacé par NK_PlatformType_Nintendo_Ds")
#pragma clang deprecated(NK_NINTENDO_SWITCH, "ancien nom, remplacé par NK_PlatformType_Nintendo_Switch")
#pragma clang deprecated(NK_OPENBSD, "ancien nom, remplacé par NK_PlatformType_Openbsd")
#pragma clang deprecated(NK_OPENGL, "ancien nom, remplacé par NK_GraphicsAPI_OpenGL")
#pragma clang deprecated(NK_PPC32, "ancien nom, remplacé par NK_ArchitectureType_Ppc_32")
#pragma clang deprecated(NK_PPC64, "ancien nom, remplacé par NK_ArchitectureType_Ppc_64")
#pragma clang deprecated(NK_PSP, "ancien nom, remplacé par NK_PlatformType_Psp")
#pragma clang deprecated(NK_RELAXED, "ancien nom, remplacé par NK_MemoryOrder_Relaxed")
#pragma clang deprecated(NK_RELEASE, "ancien nom, remplacé par NK_MemoryOrder_Release")
#pragma clang deprecated(NK_RISCV32, "ancien nom, remplacé par NK_ArchitectureType_Riscv_32")
#pragma clang deprecated(NK_RISCV64, "ancien nom, remplacé par NK_ArchitectureType_Riscv_64")
#pragma clang deprecated(NK_SEQCST, "ancien nom, remplacé par NK_MemoryOrder_Seqcst")
#pragma clang deprecated(NK_TVOS, "ancien nom, remplacé par NK_PlatformType_tvOS")
#pragma clang deprecated(NK_VULKAN, "ancien nom, remplacé par NK_GraphicsAPI_Vulkan")
#pragma clang deprecated(NK_WASM, "ancien nom, remplacé par NK_ArchitectureType_WASM")
#pragma clang deprecated(NK_WATCHOS, "ancien nom, remplacé par NK_PlatformType_watchOS")
#pragma clang deprecated(NK_WAYLAND, "ancien nom, remplacé par NK_DisplayType_Wayland")
#pragma clang deprecated(NK_WIN32, "ancien nom, remplacé par NK_DisplayType_Win_32")
#pragma clang deprecated(NK_WINDOWS, "ancien nom, remplacé par NK_PlatformType_Windows")
#pragma clang deprecated(NK_WSL, "ancien nom, remplacé par NK_PlatformType_Wsl")
#pragma clang deprecated(NK_X64, "ancien nom, remplacé par NK_ArchitectureType_X64")
#pragma clang deprecated(NK_X86, "ancien nom, remplacé par NK_ArchitectureType_X86")
#pragma clang deprecated(NK_XCB, "ancien nom, remplacé par NK_DisplayType_XCB")
#pragma clang deprecated(NK_XLIB, "ancien nom, remplacé par NK_DisplayType_Xlib")
#pragma clang deprecated(NkDerniereSourceInterface, "ancien nom, remplacé par NkLastInterfaceSourceInstant")
#pragma clang deprecated(NkEtat, "ancien nom, remplacé par NkSignalState")
#pragma clang deprecated(NkEtatSignalInterface, "ancien nom, remplacé par NkInterfaceSignalState")
#pragma clang deprecated(NkFflushTout, "ancien nom, remplacé par NkFflushAll")
#pragma clang deprecated(NkFlux, "ancien nom, remplacé par NkStdStream")
#pragma clang deprecated(NkInstantsSources, "ancien nom, remplacé par NkSourceInstants")
#pragma clang deprecated(NkNoterSourceInterface, "ancien nom, remplacé par NkRecordInterfaceSource")
#pragma clang deprecated(NkNullOpt_t, "ancien nom, remplacé par NkNullOptType")
#pragma clang deprecated(NkPoserRappelSignalInterface, "ancien nom, remplacé par NkSetInterfaceWakeCallback")
#pragma clang deprecated(NkPrintfSortie, "ancien nom, remplacé par NkPrintfOutput")
#pragma clang deprecated(NkRappelSignalInterface, "ancien nom, remplacé par NkInterfaceWakeCallback")
#pragma clang deprecated(NkSignalMuette, "ancien nom, remplacé par NkIsSignalMuted")
#pragma clang deprecated(NkSignalerInterface, "ancien nom, remplacé par NkNotifyInterface")
#pragma clang deprecated(NkSignauxInterface, "ancien nom, remplacé par NkInterfaceSignalCount")
#pragma clang deprecated(NkSortieAppelsSysteme, "ancien nom, remplacé par NkOutputSystemCallCount")
#pragma clang deprecated(NkSortieBrancherJournal, "ancien nom, remplacé par NkOutputSetLogCallback")
#pragma clang deprecated(NkSortieFixerTampon, "ancien nom, remplacé par NkOutputSetBufferSize")
#pragma clang deprecated(NkSortieJournal, "ancien nom, remplacé par NkOutputLogCallback")
#pragma clang deprecated(NkSourceCollab, "ancien nom, remplacé par NK_SourceInterface_Collab")
#pragma clang deprecated(NkSourceGit, "ancien nom, remplacé par NK_SourceInterface_Git")
#pragma clang deprecated(NkSourceIA, "ancien nom, remplacé par NK_SourceInterface_AI")
#pragma clang deprecated(NkSourceJenga, "ancien nom, remplacé par NK_SourceInterface_Jenga")
#pragma clang deprecated(NkSourceNombre, "ancien nom, remplacé par NK_SourceInterface_Count")
#pragma clang deprecated(NkSourceProcessus, "ancien nom, remplacé par NK_SourceInterface_Process")
#pragma clang deprecated(NkSourcePty, "ancien nom, remplacé par NK_SourceInterface_Pty")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKCORE_H__
