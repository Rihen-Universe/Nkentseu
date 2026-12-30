/**
 * @file NkLegacyNamesNKMemory.h
 * @brief Les anciens noms publics du module NKMemory, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKMEMORY_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKMEMORY_H__

#define NK_MEMORY_ALLOCATOR NK_MemoryTag_Allocator
#define NK_MEMORY_AUDIO NK_MemoryTag_Audio
#define NK_MEMORY_AUDIO_RESERVED_42 NK_MemoryTag_Audio_Reserved_42
#define NK_MEMORY_AUDIO_RESERVED_43 NK_MemoryTag_Audio_Reserved_43
#define NK_MEMORY_AUDIO_RESERVED_44 NK_MemoryTag_Audio_Reserved_44
#define NK_MEMORY_AUDIO_RESERVED_45 NK_MemoryTag_Audio_Reserved_45
#define NK_MEMORY_AUDIO_RESERVED_46 NK_MemoryTag_Audio_Reserved_46
#define NK_MEMORY_AUDIO_RESERVED_47 NK_MemoryTag_Audio_Reserved_47
#define NK_MEMORY_AUDIO_RESERVED_48 NK_MemoryTag_Audio_Reserved_48
#define NK_MEMORY_AUDIO_RESERVED_49 NK_MemoryTag_Audio_Reserved_49
#define NK_MEMORY_COLLISION NK_MemoryTag_Collision
#define NK_MEMORY_CONTAINER NK_MemoryTag_Container
#define NK_MEMORY_CORE_RESERVED_3 NK_MemoryTag_Core_Reserved_3
#define NK_MEMORY_CORE_RESERVED_4 NK_MemoryTag_Core_Reserved_4
#define NK_MEMORY_CORE_RESERVED_5 NK_MemoryTag_Core_Reserved_5
#define NK_MEMORY_CORE_RESERVED_6 NK_MemoryTag_Core_Reserved_6
#define NK_MEMORY_CORE_RESERVED_7 NK_MemoryTag_Core_Reserved_7
#define NK_MEMORY_CORE_RESERVED_8 NK_MemoryTag_Core_Reserved_8
#define NK_MEMORY_CORE_RESERVED_9 NK_MemoryTag_Core_Reserved_9
#define NK_MEMORY_DEBUG NK_MemoryTag_Debug
#define NK_MEMORY_ENGINE NK_MemoryTag_Engine
#define NK_MEMORY_ENTITY NK_MemoryTag_Entity
#define NK_MEMORY_FLAG_ANONYMOUS NK_MemoryFlag_Anonymous
#define NK_MEMORY_FLAG_COMMIT NK_MemoryFlag_Commit
#define NK_MEMORY_FLAG_EXECUTE NK_MemoryFlag_Execute
#define NK_MEMORY_FLAG_NONE NK_MemoryFlag_None
#define NK_MEMORY_FLAG_READ NK_MemoryFlag_Read
#define NK_MEMORY_FLAG_RESERVE NK_MemoryFlag_Reserve
#define NK_MEMORY_FLAG_WRITE NK_MemoryFlag_Write
#define NK_MEMORY_GAME NK_MemoryTag_Game
#define NK_MEMORY_GAME_RESERVED_13 NK_MemoryTag_Game_Reserved_13
#define NK_MEMORY_GAME_RESERVED_14 NK_MemoryTag_Game_Reserved_14
#define NK_MEMORY_GAME_RESERVED_15 NK_MemoryTag_Game_Reserved_15
#define NK_MEMORY_GAME_RESERVED_16 NK_MemoryTag_Game_Reserved_16
#define NK_MEMORY_GAME_RESERVED_17 NK_MemoryTag_Game_Reserved_17
#define NK_MEMORY_GAME_RESERVED_18 NK_MemoryTag_Game_Reserved_18
#define NK_MEMORY_GAME_RESERVED_19 NK_MemoryTag_Game_Reserved_19
#define NK_MEMORY_IO_RESERVED_52 NK_MemoryTag_IO_Reserved_52
#define NK_MEMORY_IO_RESERVED_53 NK_MemoryTag_IO_Reserved_53
#define NK_MEMORY_IO_RESERVED_54 NK_MemoryTag_IO_Reserved_54
#define NK_MEMORY_IO_RESERVED_55 NK_MemoryTag_IO_Reserved_55
#define NK_MEMORY_IO_RESERVED_56 NK_MemoryTag_IO_Reserved_56
#define NK_MEMORY_IO_RESERVED_57 NK_MemoryTag_IO_Reserved_57
#define NK_MEMORY_IO_RESERVED_58 NK_MemoryTag_IO_Reserved_58
#define NK_MEMORY_IO_RESERVED_59 NK_MemoryTag_IO_Reserved_59
#define NK_MEMORY_MESH NK_MemoryTag_Mesh
#define NK_MEMORY_NETWORK NK_MemoryTag_Network
#define NK_MEMORY_PHYSICS NK_MemoryTag_Physics
#define NK_MEMORY_PHYSICS_RESERVED_33 NK_MemoryTag_Physics_Reserved_33
#define NK_MEMORY_PHYSICS_RESERVED_34 NK_MemoryTag_Physics_Reserved_34
#define NK_MEMORY_PHYSICS_RESERVED_35 NK_MemoryTag_Physics_Reserved_35
#define NK_MEMORY_PHYSICS_RESERVED_36 NK_MemoryTag_Physics_Reserved_36
#define NK_MEMORY_PHYSICS_RESERVED_37 NK_MemoryTag_Physics_Reserved_37
#define NK_MEMORY_PHYSICS_RESERVED_38 NK_MemoryTag_Physics_Reserved_38
#define NK_MEMORY_PHYSICS_RESERVED_39 NK_MemoryTag_Physics_Reserved_39
#define NK_MEMORY_RENDER NK_MemoryTag_Render
#define NK_MEMORY_RENDER_RESERVED_24 NK_MemoryTag_Render_Reserved_24
#define NK_MEMORY_RENDER_RESERVED_25 NK_MemoryTag_Render_Reserved_25
#define NK_MEMORY_RENDER_RESERVED_26 NK_MemoryTag_Render_Reserved_26
#define NK_MEMORY_RENDER_RESERVED_27 NK_MemoryTag_Render_Reserved_27
#define NK_MEMORY_RENDER_RESERVED_28 NK_MemoryTag_Render_Reserved_28
#define NK_MEMORY_RENDER_RESERVED_29 NK_MemoryTag_Render_Reserved_29
#define NK_MEMORY_RIGID NK_MemoryTag_Rigid
#define NK_MEMORY_SCRIPT NK_MemoryTag_Script
#define NK_MEMORY_SHADER NK_MemoryTag_Shader
#define NK_MEMORY_SOUND NK_MemoryTag_Sound
#define NK_MEMORY_STREAMING NK_MemoryTag_Streaming
#define NK_MEMORY_TEXTURE NK_MemoryTag_Texture
#define NkPointeurConvertible NkIsPointerConvertible

#if defined(__clang__)
#pragma clang deprecated(NK_MEMORY_ALLOCATOR, "ancien nom, remplacé par NK_MemoryTag_Allocator")
#pragma clang deprecated(NK_MEMORY_AUDIO, "ancien nom, remplacé par NK_MemoryTag_Audio")
#pragma clang deprecated(NK_MEMORY_AUDIO_RESERVED_42, "ancien nom, remplacé par NK_MemoryTag_Audio_Reserved_42")
#pragma clang deprecated(NK_MEMORY_AUDIO_RESERVED_43, "ancien nom, remplacé par NK_MemoryTag_Audio_Reserved_43")
#pragma clang deprecated(NK_MEMORY_AUDIO_RESERVED_44, "ancien nom, remplacé par NK_MemoryTag_Audio_Reserved_44")
#pragma clang deprecated(NK_MEMORY_AUDIO_RESERVED_45, "ancien nom, remplacé par NK_MemoryTag_Audio_Reserved_45")
#pragma clang deprecated(NK_MEMORY_AUDIO_RESERVED_46, "ancien nom, remplacé par NK_MemoryTag_Audio_Reserved_46")
#pragma clang deprecated(NK_MEMORY_AUDIO_RESERVED_47, "ancien nom, remplacé par NK_MemoryTag_Audio_Reserved_47")
#pragma clang deprecated(NK_MEMORY_AUDIO_RESERVED_48, "ancien nom, remplacé par NK_MemoryTag_Audio_Reserved_48")
#pragma clang deprecated(NK_MEMORY_AUDIO_RESERVED_49, "ancien nom, remplacé par NK_MemoryTag_Audio_Reserved_49")
#pragma clang deprecated(NK_MEMORY_COLLISION, "ancien nom, remplacé par NK_MemoryTag_Collision")
#pragma clang deprecated(NK_MEMORY_CONTAINER, "ancien nom, remplacé par NK_MemoryTag_Container")
#pragma clang deprecated(NK_MEMORY_CORE_RESERVED_3, "ancien nom, remplacé par NK_MemoryTag_Core_Reserved_3")
#pragma clang deprecated(NK_MEMORY_CORE_RESERVED_4, "ancien nom, remplacé par NK_MemoryTag_Core_Reserved_4")
#pragma clang deprecated(NK_MEMORY_CORE_RESERVED_5, "ancien nom, remplacé par NK_MemoryTag_Core_Reserved_5")
#pragma clang deprecated(NK_MEMORY_CORE_RESERVED_6, "ancien nom, remplacé par NK_MemoryTag_Core_Reserved_6")
#pragma clang deprecated(NK_MEMORY_CORE_RESERVED_7, "ancien nom, remplacé par NK_MemoryTag_Core_Reserved_7")
#pragma clang deprecated(NK_MEMORY_CORE_RESERVED_8, "ancien nom, remplacé par NK_MemoryTag_Core_Reserved_8")
#pragma clang deprecated(NK_MEMORY_CORE_RESERVED_9, "ancien nom, remplacé par NK_MemoryTag_Core_Reserved_9")
#pragma clang deprecated(NK_MEMORY_DEBUG, "ancien nom, remplacé par NK_MemoryTag_Debug")
#pragma clang deprecated(NK_MEMORY_ENGINE, "ancien nom, remplacé par NK_MemoryTag_Engine")
#pragma clang deprecated(NK_MEMORY_ENTITY, "ancien nom, remplacé par NK_MemoryTag_Entity")
#pragma clang deprecated(NK_MEMORY_FLAG_ANONYMOUS, "ancien nom, remplacé par NK_MemoryFlag_Anonymous")
#pragma clang deprecated(NK_MEMORY_FLAG_COMMIT, "ancien nom, remplacé par NK_MemoryFlag_Commit")
#pragma clang deprecated(NK_MEMORY_FLAG_EXECUTE, "ancien nom, remplacé par NK_MemoryFlag_Execute")
#pragma clang deprecated(NK_MEMORY_FLAG_NONE, "ancien nom, remplacé par NK_MemoryFlag_None")
#pragma clang deprecated(NK_MEMORY_FLAG_READ, "ancien nom, remplacé par NK_MemoryFlag_Read")
#pragma clang deprecated(NK_MEMORY_FLAG_RESERVE, "ancien nom, remplacé par NK_MemoryFlag_Reserve")
#pragma clang deprecated(NK_MEMORY_FLAG_WRITE, "ancien nom, remplacé par NK_MemoryFlag_Write")
#pragma clang deprecated(NK_MEMORY_GAME, "ancien nom, remplacé par NK_MemoryTag_Game")
#pragma clang deprecated(NK_MEMORY_GAME_RESERVED_13, "ancien nom, remplacé par NK_MemoryTag_Game_Reserved_13")
#pragma clang deprecated(NK_MEMORY_GAME_RESERVED_14, "ancien nom, remplacé par NK_MemoryTag_Game_Reserved_14")
#pragma clang deprecated(NK_MEMORY_GAME_RESERVED_15, "ancien nom, remplacé par NK_MemoryTag_Game_Reserved_15")
#pragma clang deprecated(NK_MEMORY_GAME_RESERVED_16, "ancien nom, remplacé par NK_MemoryTag_Game_Reserved_16")
#pragma clang deprecated(NK_MEMORY_GAME_RESERVED_17, "ancien nom, remplacé par NK_MemoryTag_Game_Reserved_17")
#pragma clang deprecated(NK_MEMORY_GAME_RESERVED_18, "ancien nom, remplacé par NK_MemoryTag_Game_Reserved_18")
#pragma clang deprecated(NK_MEMORY_GAME_RESERVED_19, "ancien nom, remplacé par NK_MemoryTag_Game_Reserved_19")
#pragma clang deprecated(NK_MEMORY_IO_RESERVED_52, "ancien nom, remplacé par NK_MemoryTag_IO_Reserved_52")
#pragma clang deprecated(NK_MEMORY_IO_RESERVED_53, "ancien nom, remplacé par NK_MemoryTag_IO_Reserved_53")
#pragma clang deprecated(NK_MEMORY_IO_RESERVED_54, "ancien nom, remplacé par NK_MemoryTag_IO_Reserved_54")
#pragma clang deprecated(NK_MEMORY_IO_RESERVED_55, "ancien nom, remplacé par NK_MemoryTag_IO_Reserved_55")
#pragma clang deprecated(NK_MEMORY_IO_RESERVED_56, "ancien nom, remplacé par NK_MemoryTag_IO_Reserved_56")
#pragma clang deprecated(NK_MEMORY_IO_RESERVED_57, "ancien nom, remplacé par NK_MemoryTag_IO_Reserved_57")
#pragma clang deprecated(NK_MEMORY_IO_RESERVED_58, "ancien nom, remplacé par NK_MemoryTag_IO_Reserved_58")
#pragma clang deprecated(NK_MEMORY_IO_RESERVED_59, "ancien nom, remplacé par NK_MemoryTag_IO_Reserved_59")
#pragma clang deprecated(NK_MEMORY_MESH, "ancien nom, remplacé par NK_MemoryTag_Mesh")
#pragma clang deprecated(NK_MEMORY_NETWORK, "ancien nom, remplacé par NK_MemoryTag_Network")
#pragma clang deprecated(NK_MEMORY_PHYSICS, "ancien nom, remplacé par NK_MemoryTag_Physics")
#pragma clang deprecated(NK_MEMORY_PHYSICS_RESERVED_33, "ancien nom, remplacé par NK_MemoryTag_Physics_Reserved_33")
#pragma clang deprecated(NK_MEMORY_PHYSICS_RESERVED_34, "ancien nom, remplacé par NK_MemoryTag_Physics_Reserved_34")
#pragma clang deprecated(NK_MEMORY_PHYSICS_RESERVED_35, "ancien nom, remplacé par NK_MemoryTag_Physics_Reserved_35")
#pragma clang deprecated(NK_MEMORY_PHYSICS_RESERVED_36, "ancien nom, remplacé par NK_MemoryTag_Physics_Reserved_36")
#pragma clang deprecated(NK_MEMORY_PHYSICS_RESERVED_37, "ancien nom, remplacé par NK_MemoryTag_Physics_Reserved_37")
#pragma clang deprecated(NK_MEMORY_PHYSICS_RESERVED_38, "ancien nom, remplacé par NK_MemoryTag_Physics_Reserved_38")
#pragma clang deprecated(NK_MEMORY_PHYSICS_RESERVED_39, "ancien nom, remplacé par NK_MemoryTag_Physics_Reserved_39")
#pragma clang deprecated(NK_MEMORY_RENDER, "ancien nom, remplacé par NK_MemoryTag_Render")
#pragma clang deprecated(NK_MEMORY_RENDER_RESERVED_24, "ancien nom, remplacé par NK_MemoryTag_Render_Reserved_24")
#pragma clang deprecated(NK_MEMORY_RENDER_RESERVED_25, "ancien nom, remplacé par NK_MemoryTag_Render_Reserved_25")
#pragma clang deprecated(NK_MEMORY_RENDER_RESERVED_26, "ancien nom, remplacé par NK_MemoryTag_Render_Reserved_26")
#pragma clang deprecated(NK_MEMORY_RENDER_RESERVED_27, "ancien nom, remplacé par NK_MemoryTag_Render_Reserved_27")
#pragma clang deprecated(NK_MEMORY_RENDER_RESERVED_28, "ancien nom, remplacé par NK_MemoryTag_Render_Reserved_28")
#pragma clang deprecated(NK_MEMORY_RENDER_RESERVED_29, "ancien nom, remplacé par NK_MemoryTag_Render_Reserved_29")
#pragma clang deprecated(NK_MEMORY_RIGID, "ancien nom, remplacé par NK_MemoryTag_Rigid")
#pragma clang deprecated(NK_MEMORY_SCRIPT, "ancien nom, remplacé par NK_MemoryTag_Script")
#pragma clang deprecated(NK_MEMORY_SHADER, "ancien nom, remplacé par NK_MemoryTag_Shader")
#pragma clang deprecated(NK_MEMORY_SOUND, "ancien nom, remplacé par NK_MemoryTag_Sound")
#pragma clang deprecated(NK_MEMORY_STREAMING, "ancien nom, remplacé par NK_MemoryTag_Streaming")
#pragma clang deprecated(NK_MEMORY_TEXTURE, "ancien nom, remplacé par NK_MemoryTag_Texture")
#pragma clang deprecated(NkPointeurConvertible, "ancien nom, remplacé par NkIsPointerConvertible")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKMEMORY_H__
