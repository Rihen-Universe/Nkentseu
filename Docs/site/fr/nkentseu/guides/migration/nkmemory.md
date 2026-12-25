---
titre: Migration de NKMemory : anciens et nouveaux noms
resume: Les anciens noms de NKMemory et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkmemory
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `memory::NkPointeurConvertible` | `memory::NkIsPointerConvertible` | classe |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_ANONYMOUS` | `memory::NkMemoryFlag::NK_MemoryFlag_Anonymous` | valeur d'énumération |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_COMMIT` | `memory::NkMemoryFlag::NK_MemoryFlag_Commit` | valeur d'énumération |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_EXECUTE` | `memory::NkMemoryFlag::NK_MemoryFlag_Execute` | valeur d'énumération |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_NONE` | `memory::NkMemoryFlag::NK_MemoryFlag_None` | valeur d'énumération |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_READ` | `memory::NkMemoryFlag::NK_MemoryFlag_Read` | valeur d'énumération |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_RESERVE` | `memory::NkMemoryFlag::NK_MemoryFlag_Reserve` | valeur d'énumération |
| `memory::NkMemoryFlag::NK_MEMORY_FLAG_WRITE` | `memory::NkMemoryFlag::NK_MemoryFlag_Write` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_ALLOCATOR` | `memory::NkMemoryTag::NK_MemoryTag_Allocator` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO` | `memory::NkMemoryTag::NK_MemoryTag_Audio` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_42` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_42` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_43` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_43` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_44` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_44` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_45` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_45` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_46` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_46` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_47` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_47` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_48` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_48` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_AUDIO_RESERVED_49` | `memory::NkMemoryTag::NK_MemoryTag_Audio_Reserved_49` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_COLLISION` | `memory::NkMemoryTag::NK_MemoryTag_Collision` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_CONTAINER` | `memory::NkMemoryTag::NK_MemoryTag_Container` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_3` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_3` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_4` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_4` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_5` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_5` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_6` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_6` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_7` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_7` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_8` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_8` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_CORE_RESERVED_9` | `memory::NkMemoryTag::NK_MemoryTag_Core_Reserved_9` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_DEBUG` | `memory::NkMemoryTag::NK_MemoryTag_Debug` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_ENGINE` | `memory::NkMemoryTag::NK_MemoryTag_Engine` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_ENTITY` | `memory::NkMemoryTag::NK_MemoryTag_Entity` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_GAME` | `memory::NkMemoryTag::NK_MemoryTag_Game` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_13` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_13` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_14` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_14` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_15` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_15` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_16` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_16` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_17` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_17` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_18` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_18` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_GAME_RESERVED_19` | `memory::NkMemoryTag::NK_MemoryTag_Game_Reserved_19` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_52` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_52` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_53` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_53` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_54` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_54` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_55` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_55` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_56` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_56` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_57` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_57` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_58` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_58` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_IO_RESERVED_59` | `memory::NkMemoryTag::NK_MemoryTag_IO_Reserved_59` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_MESH` | `memory::NkMemoryTag::NK_MemoryTag_Mesh` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_NETWORK` | `memory::NkMemoryTag::NK_MemoryTag_Network` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS` | `memory::NkMemoryTag::NK_MemoryTag_Physics` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_33` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_33` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_34` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_34` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_35` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_35` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_36` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_36` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_37` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_37` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_38` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_38` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_PHYSICS_RESERVED_39` | `memory::NkMemoryTag::NK_MemoryTag_Physics_Reserved_39` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_RENDER` | `memory::NkMemoryTag::NK_MemoryTag_Render` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_24` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_24` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_25` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_25` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_26` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_26` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_27` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_27` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_28` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_28` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_RENDER_RESERVED_29` | `memory::NkMemoryTag::NK_MemoryTag_Render_Reserved_29` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_RIGID` | `memory::NkMemoryTag::NK_MemoryTag_Rigid` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_SCRIPT` | `memory::NkMemoryTag::NK_MemoryTag_Script` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_SHADER` | `memory::NkMemoryTag::NK_MemoryTag_Shader` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_SOUND` | `memory::NkMemoryTag::NK_MemoryTag_Sound` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_STREAMING` | `memory::NkMemoryTag::NK_MemoryTag_Streaming` | valeur d'énumération |
| `memory::NkMemoryTag::NK_MEMORY_TEXTURE` | `memory::NkMemoryTag::NK_MemoryTag_Texture` | valeur d'énumération |
| `memory::NkMultiLevelAllocator::NkAllocTier::Large` | `memory::NkMultiLevelAllocator::NkAllocTier::NK_AllocTier_Large` | valeur d'énumération |
| `memory::NkMultiLevelAllocator::NkAllocTier::Medium` | `memory::NkMultiLevelAllocator::NkAllocTier::NK_AllocTier_Medium` | valeur d'énumération |
| `memory::NkMultiLevelAllocator::NkAllocTier::Small` | `memory::NkMultiLevelAllocator::NkAllocTier::NK_AllocTier_Small` | valeur d'énumération |
| `memory::NkMultiLevelAllocator::NkAllocTier::Tiny` | `memory::NkMultiLevelAllocator::NkAllocTier::NK_AllocTier_Tiny` | valeur d'énumération |
| `memory::NkPointeurConvertible::Essai` | `memory::NkIsPointerConvertible::Probe` | méthode |
