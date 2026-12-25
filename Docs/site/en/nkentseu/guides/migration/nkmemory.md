---
titre: Migrating NKMemory: former and new names
resume: The former names of NKMemory and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkmemory
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `memory::NkPointeurConvertible` | `memory::NkIsPointerConvertible` | class |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_ANONYMOUS` | `memory::NkMemoryFlag::NK_MemoryFlag_Anonymous` | enum value |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_COMMIT` | `memory::NkMemoryFlag::NK_MemoryFlag_Commit` | enum value |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_EXECUTE` | `memory::NkMemoryFlag::NK_MemoryFlag_Execute` | enum value |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_NONE` | `memory::NkMemoryFlag::NK_MemoryFlag_None` | enum value |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_READ` | `memory::NkMemoryFlag::NK_MemoryFlag_Read` | enum value |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_RESERVE` | `memory::NkMemoryFlag::NK_MemoryFlag_Reserve` | enum value |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_WRITE` | `memory::NkMemoryFlag::NK_MemoryFlag_Write` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_ALLOCATOR` | `memory::NkMemoryTag::NK_MemoryTag_Allocator` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO` | `memory::NkMemoryTag::NK_MemoryTag_Audio` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_42` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_42` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_43` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_43` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_44` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_44` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_45` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_45` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_46` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_46` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_47` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_47` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_48` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_48` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_49` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_49` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_COLLISION` | `memory::NkMemoryTag::NK_MemoryTag_Collision` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_CONTAINER` | `memory::NkMemoryTag::NK_MemoryTag_Container` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_3` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_3` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_4` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_4` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_5` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_5` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_6` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_6` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_7` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_7` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_8` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_8` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_9` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_9` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_DEBUG` | `memory::NkMemoryTag::NK_MemoryTag_Debug` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_ENGINE` | `memory::NkMemoryTag::NK_MemoryTag_Engine` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_ENTITY` | `memory::NkMemoryTag::NK_MemoryTag_Entity` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_GAME` | `memory::NkMemoryTag::NK_MemoryTag_Game` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_13` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_13` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_14` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_14` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_15` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_15` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_16` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_16` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_17` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_17` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_18` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_18` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_19` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_19` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_52` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_52` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_53` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_53` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_54` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_54` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_55` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_55` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_56` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_56` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_57` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_57` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_58` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_58` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_59` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_59` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_MESH` | `memory::NkMemoryTag::NK_MemoryTag_Mesh` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_NETWORK` | `memory::NkMemoryTag::NK_MemoryTag_Network` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS` | `memory::NkMemoryTag::NK_MemoryTag_Physics` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_33` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_33` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_34` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_34` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_35` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_35` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_36` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_36` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_37` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_37` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_38` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_38` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_39` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_39` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_RENDER` | `memory::NkMemoryTag::NK_MemoryTag_Render` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_24` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_24` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_25` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_25` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_26` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_26` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_27` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_27` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_28` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_28` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_29` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_29` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_RIGID` | `memory::NkMemoryTag::NK_MemoryTag_Rigid` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_SCRIPT` | `memory::NkMemoryTag::NK_MemoryTag_Script` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_SHADER` | `memory::NkMemoryTag::NK_MemoryTag_Shader` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_SOUND` | `memory::NkMemoryTag::NK_MemoryTag_Sound` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_STREAMING` | `memory::NkMemoryTag::NK_MemoryTag_Streaming` | enum value |
| `memory::NkMemoryTag::NK_MEMORY_TEXTURE` | `memory::NkMemoryTag::NK_MemoryTag_Texture` | enum value |
| `memory::NkMultiLevelAllocator::NkAllocTier::Large` | `memory::NkMultiLevelAllocator::NkAllocTier::NK_AllocTier_Large` | enum value |
| `memory::NkMultiLevelAllocator::NkAllocTier::Medium` | `memory::NkMultiLevelAllocator::NkAllocTier::NK_AllocTier_Medium` | enum value |
| `memory::NkMultiLevelAllocator::NkAllocTier::Small` | `memory::NkMultiLevelAllocator::NkAllocTier::NK_AllocTier_Small` | enum value |
| `memory::NkMultiLevelAllocator::NkAllocTier::Tiny` | `memory::NkMultiLevelAllocator::NkAllocTier::NK_AllocTier_Tiny` | enum value |
| `memory::NkPointeurConvertible::Essai` | `memory::NkIsPointerConvertible::Probe` | method |
