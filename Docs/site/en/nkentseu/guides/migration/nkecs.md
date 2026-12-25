---
titre: Migrating NKECS: former and new names
resume: The former names of NKECS and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkecs
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `ecs::NkParallelCommandBuffer::Commande` | `ecs::NkParallelCommandBuffer::Command` | struct |
| `ecs::NkParallelCommandBuffer::Fil` | `ecs::NkParallelCommandBuffer::ThreadBuffer` | struct |
| `ecs::NkScheduler::NkSupprimerSysteme` | `ecs::NkScheduler::NkSystemDeleter` | struct |
| `ecs::NkParallelCommandBuffer::Genre` | `ecs::NkParallelCommandBuffer::CommandKind` | enum |
| `ecs::NkParallelCommandBuffer::Genre::Ajouter` | `ecs::NkParallelCommandBuffer::CommandKind::NK_CommandKind_Add` | enum value |
| `ecs::NkParallelCommandBuffer::Genre::Appeler` | `ecs::NkParallelCommandBuffer::CommandKind::NK_CommandKind_Call` | enum value |
| `ecs::NkParallelCommandBuffer::Genre::Creer` | `ecs::NkParallelCommandBuffer::CommandKind::NK_CommandKind_Create` | enum value |
| `ecs::NkParallelCommandBuffer::Genre::Detruire` | `ecs::NkParallelCommandBuffer::CommandKind::NK_CommandKind_Destroy` | enum value |
| `ecs::NkParallelCommandBuffer::Genre::Retirer` | `ecs::NkParallelCommandBuffer::CommandKind::NK_CommandKind_Remove` | enum value |
| `ecs::NkSystemGroup::COUNT` | `ecs::NkSystemGroup::NK_SystemGroup_Count` | enum value |
| `ecs::NkSystemGroup::FixedUpdate` | `ecs::NkSystemGroup::NK_SystemGroup_Fixed_Update` | enum value |
| `ecs::NkSystemGroup::PostUpdate` | `ecs::NkSystemGroup::NK_SystemGroup_Post_Update` | enum value |
| `ecs::NkSystemGroup::PreUpdate` | `ecs::NkSystemGroup::NK_SystemGroup_Pre_Update` | enum value |
| `ecs::NkSystemGroup::Render` | `ecs::NkSystemGroup::NK_SystemGroup_Render` | enum value |
| `ecs::NkSystemGroup::Update` | `ecs::NkSystemGroup::NK_SystemGroup_Update` | enum value |
| `ecs::NkWorld::DeferredOp::Kind::Add` | `ecs::NkWorld::DeferredOp::Kind::NK_DeferredOp_Add` | enum value |
| `ecs::NkWorld::DeferredOp::Kind::Call` | `ecs::NkWorld::DeferredOp::Kind::NK_DeferredOp_Call` | enum value |
| `ecs::NkWorld::DeferredOp::Kind::Destroy` | `ecs::NkWorld::DeferredOp::Kind::NK_DeferredOp_Destroy` | enum value |
| `ecs::NkWorld::DeferredOp::Kind::Remove` | `ecs::NkWorld::DeferredOp::Kind::NK_DeferredOp_Remove` | enum value |
| `ecs::reflect::NkFieldType::ArchetypeId` | `ecs::reflect::NkFieldType::NK_FieldType_Archetype_ID` | enum value |
| `ecs::reflect::NkFieldType::Array` | `ecs::reflect::NkFieldType::NK_FieldType_Array` | enum value |
| `ecs::reflect::NkFieldType::Bool` | `ecs::reflect::NkFieldType::NK_FieldType_Bool` | enum value |
| `ecs::reflect::NkFieldType::ComponentId` | `ecs::reflect::NkFieldType::NK_FieldType_Component_ID` | enum value |
| `ecs::reflect::NkFieldType::EntityId` | `ecs::reflect::NkFieldType::NK_FieldType_Entity_ID` | enum value |
| `ecs::reflect::NkFieldType::Enum` | `ecs::reflect::NkFieldType::NK_FieldType_Enum` | enum value |
| `ecs::reflect::NkFieldType::Flags` | `ecs::reflect::NkFieldType::NK_FieldType_Flags` | enum value |
| `ecs::reflect::NkFieldType::Float32` | `ecs::reflect::NkFieldType::NK_FieldType_Float_32` | enum value |
| `ecs::reflect::NkFieldType::Float64` | `ecs::reflect::NkFieldType::NK_FieldType_Float_64` | enum value |
| `ecs::reflect::NkFieldType::Int16` | `ecs::reflect::NkFieldType::NK_FieldType_Int_16` | enum value |
| `ecs::reflect::NkFieldType::Int32` | `ecs::reflect::NkFieldType::NK_FieldType_Int_32` | enum value |
| `ecs::reflect::NkFieldType::Int64` | `ecs::reflect::NkFieldType::NK_FieldType_Int_64` | enum value |
| `ecs::reflect::NkFieldType::Int8` | `ecs::reflect::NkFieldType::NK_FieldType_Int_8` | enum value |
| `ecs::reflect::NkFieldType::Mat4` | `ecs::reflect::NkFieldType::NK_FieldType_Mat4` | enum value |
| `ecs::reflect::NkFieldType::Object` | `ecs::reflect::NkFieldType::NK_FieldType_Object` | enum value |
| `ecs::reflect::NkFieldType::Quat` | `ecs::reflect::NkFieldType::NK_FieldType_Quat` | enum value |
| `ecs::reflect::NkFieldType::String` | `ecs::reflect::NkFieldType::NK_FieldType_String` | enum value |
| `ecs::reflect::NkFieldType::UInt16` | `ecs::reflect::NkFieldType::NK_FieldType_U_Int_16` | enum value |
| `ecs::reflect::NkFieldType::UInt32` | `ecs::reflect::NkFieldType::NK_FieldType_U_Int_32` | enum value |
| `ecs::reflect::NkFieldType::UInt64` | `ecs::reflect::NkFieldType::NK_FieldType_U_Int_64` | enum value |
| `ecs::reflect::NkFieldType::UInt8` | `ecs::reflect::NkFieldType::NK_FieldType_U_Int_8` | enum value |
| `ecs::reflect::NkFieldType::Unknown` | `ecs::reflect::NkFieldType::NK_FieldType_Unknown` | enum value |
| `ecs::reflect::NkFieldType::Vec2` | `ecs::reflect::NkFieldType::NK_FieldType_Vec2` | enum value |
| `ecs::reflect::NkFieldType::Vec3` | `ecs::reflect::NkFieldType::NK_FieldType_Vec3` | enum value |
| `ecs::reflect::NkFieldType::Vec4` | `ecs::reflect::NkFieldType::NK_FieldType_Vec4` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_Advanced` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Advanced` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_BlueprintCallable` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Blueprint_Callable` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_BlueprintPure` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Blueprint_Pure` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_BlueprintReadOnly` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Blueprint_Read_Only` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_BlueprintReadWrite` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Blueprint_Read_Write` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_ColorPicker` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Color_Picker` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_Duplicate` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Duplicate` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_EditAnywhere` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Edit_Anywhere` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_EditDefaultsOnly` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Edit_Defaults_Only` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_EditFixedSize` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Edit_Fixed_Size` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_HideInEditor` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Hide_In_Editor` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_Instanced` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Instanced` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_Multiline` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Multiline` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_NeverDuplicate` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Never_Duplicate` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_NoEdit` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_No_Edit` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_NoSerialize` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_No_Serialize` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_Password` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Password` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_Range` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Range` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_ReadOnly` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Read_Only` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_Replicated` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Replicated` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_RepNotify` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Rep_Notify` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_RepSkipOwner` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Rep_Skip_Owner` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_Serialize` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Serialize` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_SerializeDefault` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Serialize_Default` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_Transient` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Transient` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_User0` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_0` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_User1` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_1` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_User2` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_2` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_User3` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_3` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_User4` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_4` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_User5` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_5` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_User6` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_6` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_User7` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_7` | enum value |
| `ecs::reflect::NkMetaFlag::NkMeta_Visible` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Visible` | enum value |
| `ecs::detail::NkSystemTypeKeyBrut` | `ecs::detail::NkSystemTypeKeyRaw` | function |
| `ecs::NkWorld::MarqueurVide` | `ecs::NkWorld::EmptyMarker` | function |
| `ecs::reflect::NkMemesNoms` | `ecs::reflect::NkSameNames` | function |
| `ecs::serialization::detail::ContientRefs` | `ecs::serialization::detail::ContainsRefs` | function |
| `ecs::serialization::detail::EcrireRefs` | `ecs::serialization::detail::WriteRefs` | function |
| `ecs::serialization::detail::EntierDe` | `ecs::serialization::detail::IntegerOf` | function |
| `ecs::serialization::detail::LireRefs` | `ecs::serialization::detail::ReadRefs` | function |
| `ecs::serialization::detail::RefLocale` | `ecs::serialization::detail::LocalRef` | function |
| `ecs::serialization::detail::RefNeuve` | `ecs::serialization::detail::NewRef` | function |
| `ecs::serialization::detail::SousClasse` | `ecs::serialization::detail::NestedType` | function |
| `ecs::serialization::detail::TableauEntites` | `ecs::serialization::detail::EntityArrayLength` | function |
| `ecs::serialization::detail::TypeEntite` | `ecs::serialization::detail::EntityIdType` | function |
| `ecs::NkParallelCommandBuffer::CreerDans` | `ecs::NkParallelCommandBuffer::CreateIn` | method |
| `ecs::NkParallelCommandBuffer::DerniersFils` | `ecs::NkParallelCommandBuffer::LastThreadBuffers` | method |
| `ecs::NkParallelCommandBuffer::EstProvisoire` | `ecs::NkParallelCommandBuffer::IsProvisional` | method |
| `ecs::NkParallelCommandBuffer::MonFil` | `ecs::NkParallelCommandBuffer::CurrentThreadBuffer` | method |
| `ecs::NkParallelCommandBuffer::Pousser` | `ecs::NkParallelCommandBuffer::Push` | method |
| `ecs::NkParallelCommandBuffer::ProchaineEpoque` | `ecs::NkParallelCommandBuffer::NextEpoch` | method |
| `ecs::NkParallelCommandBuffer::Resoudre` | `ecs::NkParallelCommandBuffer::Resolve` | method |
| `ecs::NkParallelCommandBuffer::Sautees` | `ecs::NkParallelCommandBuffer::Skipped` | method |
| `ecs::NkScheduler::Contient` | `ecs::NkScheduler::Contains` | method |
| `ecs::NkScheduler::TrierParPriorite` | `ecs::NkScheduler::SortByPriority` | method |
| `ecs::serialization::NkEntityRefReader::Neuve` | `ecs::serialization::NkEntityRefReader::Lookup` | method |
| `ecs::serialization::NkEntityRefReader::Poser` | `ecs::serialization::NkEntityRefReader::Assign` | method |
| `ecs::serialization::NkEntityRefReader::Reserver` | `ecs::serialization::NkEntityRefReader::Reserve` | method |
| `ecs::serialization::NkEntityRefWriter::Ajouter` | `ecs::serialization::NkEntityRefWriter::Add` | method |
| `ecs::serialization::NkEntityRefWriter::Nombre` | `ecs::serialization::NkEntityRefWriter::Count` | method |
| `ecs::NkGameplayEventBus::RawCall::utilisateur` | `ecs::NkGameplayEventBus::RawCall::userData` | field |
| `ecs::NkGameplayEventBus::RawEntry::utilisateur` | `ecs::NkGameplayEventBus::RawEntry::userData` | field |
| `ecs::NkParallelCommandBuffer::Cache::epoque` | `ecs::NkParallelCommandBuffer::Cache::epoch` | field |
| `ecs::NkParallelCommandBuffer::Cache::fil` | `ecs::NkParallelCommandBuffer::Cache::threadBuffer` | field |
| `ecs::NkParallelCommandBuffer::Cache::tampon` | `ecs::NkParallelCommandBuffer::Cache::commandBuffer` | field |
| `ecs::NkParallelCommandBuffer::Commande::cle` | `ecs::NkParallelCommandBuffer::Command::key` | field |
| `ecs::NkParallelCommandBuffer::Commande::entite` | `ecs::NkParallelCommandBuffer::Command::entity` | field |
| `ecs::NkParallelCommandBuffer::Commande::genre` | `ecs::NkParallelCommandBuffer::Command::kind` | field |
| `ecs::NkParallelCommandBuffer::Commande::rang` | `ecs::NkParallelCommandBuffer::Command::index` | field |
| `ecs::NkParallelCommandBuffer::Fil::commandes` | `ecs::NkParallelCommandBuffer::ThreadBuffer::commands` | field |
| `ecs::NkParallelCommandBuffer::Fil::crees` | `ecs::NkParallelCommandBuffer::ThreadBuffer::created` | field |
| `ecs::NkParallelCommandBuffer::Fil::rang` | `ecs::NkParallelCommandBuffer::ThreadBuffer::index` | field |
| `ecs::NkParallelCommandBuffer::mDerniersFils` | `ecs::NkParallelCommandBuffer::mLastThreadBuffers` | field |
| `ecs::NkParallelCommandBuffer::mEpoque` | `ecs::NkParallelCommandBuffer::mEpoch` | field |
| `ecs::NkParallelCommandBuffer::mFils` | `ecs::NkParallelCommandBuffer::mThreadBuffers` | field |
| `ecs::NkParallelCommandBuffer::mNbFils` | `ecs::NkParallelCommandBuffer::mThreadBufferCount` | field |
| `ecs::NkParallelCommandBuffer::mReelles` | `ecs::NkParallelCommandBuffer::mRealEntities` | field |
| `ecs::NkParallelCommandBuffer::mSautees` | `ecs::NkParallelCommandBuffer::mSkipped` | field |
| `ecs::NkParallelCommandBuffer::Ref::cle` | `ecs::NkParallelCommandBuffer::Ref::key` | field |
| `ecs::NkParallelCommandBuffer::Ref::fil` | `ecs::NkParallelCommandBuffer::Ref::threadBuffer` | field |
| `ecs::NkParallelCommandBuffer::Ref::rang` | `ecs::NkParallelCommandBuffer::Ref::index` | field |
| `ecs::NkScheduler::mMonde` | `ecs::NkScheduler::mWorld` | field |
| `ecs::NkScheduler::SystemEntry::cree` | `ecs::NkScheduler::SystemEntry::created` | field |
| `ecs::serialization::NkEntityRefReader::mNeuves` | `ecs::serialization::NkEntityRefReader::mNewIds` | field |
| `ecs::serialization::NkEntityRefStats::horsFichier` | `ecs::serialization::NkEntityRefStats::outsideFile` | field |
| `ecs::serialization::NkEntityRefStats::liees` | `ecs::serialization::NkEntityRefStats::linked` | field |
| `ecs::serialization::NkEntityRefStats::nulles` | `ecs::serialization::NkEntityRefStats::nulls` | field |
| `ecs::serialization::NkEntityRefWriter::mNombre` | `ecs::serialization::NkEntityRefWriter::mCount` | field |
| `ecs::NkParallelCommandBuffer::kGenProvisoire` | `ecs::NkParallelCommandBuffer::kProvisionalGen` | variable |
| `ecs::NkParallelCommandBuffer::kMaxCreesParFil` | `ecs::NkParallelCommandBuffer::kMaxCreatedPerThread` | variable |
| `ecs::NkParallelCommandBuffer::kMaxFils` | `ecs::NkParallelCommandBuffer::kMaxThreadBuffers` | variable |
| `ecs::serialization::detail::kProfondeurRefs` | `ecs::serialization::detail::kRefsMaxDepth` | variable |
