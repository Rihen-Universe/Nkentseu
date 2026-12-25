---
titre: Migration de NKECS : anciens et nouveaux noms
resume: Les anciens noms de NKECS et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkecs
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `ecs::NkParallelCommandBuffer::Commande` | `ecs::NkParallelCommandBuffer::Command` | structure |
| `ecs::NkParallelCommandBuffer::Fil` | `ecs::NkParallelCommandBuffer::ThreadBuffer` | structure |
| `ecs::NkScheduler::NkSupprimerSysteme` | `ecs::NkScheduler::NkSystemDeleter` | structure |
| `ecs::NkParallelCommandBuffer::Genre` | `ecs::NkParallelCommandBuffer::CommandKind` | énumération |
| `ecs::NkParallelCommandBuffer::Genre::Ajouter` | `ecs::NkParallelCommandBuffer::CommandKind::NK_CommandKind_Add` | valeur d'énumération |
| `ecs::NkParallelCommandBuffer::Genre::Appeler` | `ecs::NkParallelCommandBuffer::CommandKind::NK_CommandKind_Call` | valeur d'énumération |
| `ecs::NkParallelCommandBuffer::Genre::Creer` | `ecs::NkParallelCommandBuffer::CommandKind::NK_CommandKind_Create` | valeur d'énumération |
| `ecs::NkParallelCommandBuffer::Genre::Detruire` | `ecs::NkParallelCommandBuffer::CommandKind::NK_CommandKind_Destroy` | valeur d'énumération |
| `ecs::NkParallelCommandBuffer::Genre::Retirer` | `ecs::NkParallelCommandBuffer::CommandKind::NK_CommandKind_Remove` | valeur d'énumération |
| `ecs::NkSystemGroup::COUNT` | `ecs::NkSystemGroup::NK_SystemGroup_Count` | valeur d'énumération |
| `ecs::NkSystemGroup::FixedUpdate` | `ecs::NkSystemGroup::NK_SystemGroup_Fixed_Update` | valeur d'énumération |
| `ecs::NkSystemGroup::PostUpdate` | `ecs::NkSystemGroup::NK_SystemGroup_Post_Update` | valeur d'énumération |
| `ecs::NkSystemGroup::PreUpdate` | `ecs::NkSystemGroup::NK_SystemGroup_Pre_Update` | valeur d'énumération |
| `ecs::NkSystemGroup::Render` | `ecs::NkSystemGroup::NK_SystemGroup_Render` | valeur d'énumération |
| `ecs::NkSystemGroup::Update` | `ecs::NkSystemGroup::NK_SystemGroup_Update` | valeur d'énumération |
| `ecs::NkWorld::DeferredOp::Kind::Add` | `ecs::NkWorld::DeferredOp::Kind::NK_DeferredOp_Add` | valeur d'énumération |
| `ecs::NkWorld::DeferredOp::Kind::Call` | `ecs::NkWorld::DeferredOp::Kind::NK_DeferredOp_Call` | valeur d'énumération |
| `ecs::NkWorld::DeferredOp::Kind::Destroy` | `ecs::NkWorld::DeferredOp::Kind::NK_DeferredOp_Destroy` | valeur d'énumération |
| `ecs::NkWorld::DeferredOp::Kind::Remove` | `ecs::NkWorld::DeferredOp::Kind::NK_DeferredOp_Remove` | valeur d'énumération |
| `ecs::reflect::NkFieldType::ArchetypeId` | `ecs::reflect::NkFieldType::NK_FieldType_Archetype_ID` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Array` | `ecs::reflect::NkFieldType::NK_FieldType_Array` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Bool` | `ecs::reflect::NkFieldType::NK_FieldType_Bool` | valeur d'énumération |
| `ecs::reflect::NkFieldType::ComponentId` | `ecs::reflect::NkFieldType::NK_FieldType_Component_ID` | valeur d'énumération |
| `ecs::reflect::NkFieldType::EntityId` | `ecs::reflect::NkFieldType::NK_FieldType_Entity_ID` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Enum` | `ecs::reflect::NkFieldType::NK_FieldType_Enum` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Flags` | `ecs::reflect::NkFieldType::NK_FieldType_Flags` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Float32` | `ecs::reflect::NkFieldType::NK_FieldType_Float_32` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Float64` | `ecs::reflect::NkFieldType::NK_FieldType_Float_64` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Int16` | `ecs::reflect::NkFieldType::NK_FieldType_Int_16` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Int32` | `ecs::reflect::NkFieldType::NK_FieldType_Int_32` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Int64` | `ecs::reflect::NkFieldType::NK_FieldType_Int_64` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Int8` | `ecs::reflect::NkFieldType::NK_FieldType_Int_8` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Mat4` | `ecs::reflect::NkFieldType::NK_FieldType_Mat4` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Object` | `ecs::reflect::NkFieldType::NK_FieldType_Object` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Quat` | `ecs::reflect::NkFieldType::NK_FieldType_Quat` | valeur d'énumération |
| `ecs::reflect::NkFieldType::String` | `ecs::reflect::NkFieldType::NK_FieldType_String` | valeur d'énumération |
| `ecs::reflect::NkFieldType::UInt16` | `ecs::reflect::NkFieldType::NK_FieldType_U_Int_16` | valeur d'énumération |
| `ecs::reflect::NkFieldType::UInt32` | `ecs::reflect::NkFieldType::NK_FieldType_U_Int_32` | valeur d'énumération |
| `ecs::reflect::NkFieldType::UInt64` | `ecs::reflect::NkFieldType::NK_FieldType_U_Int_64` | valeur d'énumération |
| `ecs::reflect::NkFieldType::UInt8` | `ecs::reflect::NkFieldType::NK_FieldType_U_Int_8` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Unknown` | `ecs::reflect::NkFieldType::NK_FieldType_Unknown` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Vec2` | `ecs::reflect::NkFieldType::NK_FieldType_Vec2` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Vec3` | `ecs::reflect::NkFieldType::NK_FieldType_Vec3` | valeur d'énumération |
| `ecs::reflect::NkFieldType::Vec4` | `ecs::reflect::NkFieldType::NK_FieldType_Vec4` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_Advanced` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Advanced` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_BlueprintCallable` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Blueprint_Callable` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_BlueprintPure` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Blueprint_Pure` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_BlueprintReadOnly` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Blueprint_Read_Only` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_BlueprintReadWrite` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Blueprint_Read_Write` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_ColorPicker` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Color_Picker` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_Duplicate` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Duplicate` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_EditAnywhere` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Edit_Anywhere` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_EditDefaultsOnly` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Edit_Defaults_Only` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_EditFixedSize` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Edit_Fixed_Size` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_HideInEditor` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Hide_In_Editor` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_Instanced` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Instanced` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_Multiline` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Multiline` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_NeverDuplicate` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Never_Duplicate` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_NoEdit` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_No_Edit` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_NoSerialize` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_No_Serialize` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_Password` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Password` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_Range` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Range` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_ReadOnly` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Read_Only` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_Replicated` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Replicated` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_RepNotify` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Rep_Notify` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_RepSkipOwner` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Rep_Skip_Owner` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_Serialize` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Serialize` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_SerializeDefault` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Serialize_Default` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_Transient` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Transient` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_User0` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_0` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_User1` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_1` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_User2` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_2` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_User3` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_3` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_User4` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_4` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_User5` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_5` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_User6` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_6` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_User7` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_User_7` | valeur d'énumération |
| `ecs::reflect::NkMetaFlag::NkMeta_Visible` | `ecs::reflect::NkMetaFlag::NK_MetaFlag_Visible` | valeur d'énumération |
| `ecs::detail::NkSystemTypeKeyBrut` | `ecs::detail::NkSystemTypeKeyRaw` | fonction |
| `ecs::NkWorld::MarqueurVide` | `ecs::NkWorld::EmptyMarker` | fonction |
| `ecs::reflect::NkMemesNoms` | `ecs::reflect::NkSameNames` | fonction |
| `ecs::serialization::detail::ContientRefs` | `ecs::serialization::detail::ContainsRefs` | fonction |
| `ecs::serialization::detail::EcrireRefs` | `ecs::serialization::detail::WriteRefs` | fonction |
| `ecs::serialization::detail::EntierDe` | `ecs::serialization::detail::IntegerOf` | fonction |
| `ecs::serialization::detail::LireRefs` | `ecs::serialization::detail::ReadRefs` | fonction |
| `ecs::serialization::detail::RefLocale` | `ecs::serialization::detail::LocalRef` | fonction |
| `ecs::serialization::detail::RefNeuve` | `ecs::serialization::detail::NewRef` | fonction |
| `ecs::serialization::detail::SousClasse` | `ecs::serialization::detail::NestedType` | fonction |
| `ecs::serialization::detail::TableauEntites` | `ecs::serialization::detail::EntityArrayLength` | fonction |
| `ecs::serialization::detail::TypeEntite` | `ecs::serialization::detail::EntityIdType` | fonction |
| `ecs::NkParallelCommandBuffer::CreerDans` | `ecs::NkParallelCommandBuffer::CreateIn` | méthode |
| `ecs::NkParallelCommandBuffer::DerniersFils` | `ecs::NkParallelCommandBuffer::LastThreadBuffers` | méthode |
| `ecs::NkParallelCommandBuffer::EstProvisoire` | `ecs::NkParallelCommandBuffer::IsProvisional` | méthode |
| `ecs::NkParallelCommandBuffer::MonFil` | `ecs::NkParallelCommandBuffer::CurrentThreadBuffer` | méthode |
| `ecs::NkParallelCommandBuffer::Pousser` | `ecs::NkParallelCommandBuffer::Push` | méthode |
| `ecs::NkParallelCommandBuffer::ProchaineEpoque` | `ecs::NkParallelCommandBuffer::NextEpoch` | méthode |
| `ecs::NkParallelCommandBuffer::Resoudre` | `ecs::NkParallelCommandBuffer::Resolve` | méthode |
| `ecs::NkParallelCommandBuffer::Sautees` | `ecs::NkParallelCommandBuffer::Skipped` | méthode |
| `ecs::NkScheduler::Contient` | `ecs::NkScheduler::Contains` | méthode |
| `ecs::NkScheduler::TrierParPriorite` | `ecs::NkScheduler::SortByPriority` | méthode |
| `ecs::serialization::NkEntityRefReader::Neuve` | `ecs::serialization::NkEntityRefReader::Lookup` | méthode |
| `ecs::serialization::NkEntityRefReader::Poser` | `ecs::serialization::NkEntityRefReader::Assign` | méthode |
| `ecs::serialization::NkEntityRefReader::Reserver` | `ecs::serialization::NkEntityRefReader::Reserve` | méthode |
| `ecs::serialization::NkEntityRefWriter::Ajouter` | `ecs::serialization::NkEntityRefWriter::Add` | méthode |
| `ecs::serialization::NkEntityRefWriter::Nombre` | `ecs::serialization::NkEntityRefWriter::Count` | méthode |
| `ecs::NkGameplayEventBus::RawCall::utilisateur` | `ecs::NkGameplayEventBus::RawCall::userData` | champ |
| `ecs::NkGameplayEventBus::RawEntry::utilisateur` | `ecs::NkGameplayEventBus::RawEntry::userData` | champ |
| `ecs::NkParallelCommandBuffer::Cache::epoque` | `ecs::NkParallelCommandBuffer::Cache::epoch` | champ |
| `ecs::NkParallelCommandBuffer::Cache::fil` | `ecs::NkParallelCommandBuffer::Cache::threadBuffer` | champ |
| `ecs::NkParallelCommandBuffer::Cache::tampon` | `ecs::NkParallelCommandBuffer::Cache::commandBuffer` | champ |
| `ecs::NkParallelCommandBuffer::Commande::cle` | `ecs::NkParallelCommandBuffer::Command::key` | champ |
| `ecs::NkParallelCommandBuffer::Commande::entite` | `ecs::NkParallelCommandBuffer::Command::entity` | champ |
| `ecs::NkParallelCommandBuffer::Commande::genre` | `ecs::NkParallelCommandBuffer::Command::kind` | champ |
| `ecs::NkParallelCommandBuffer::Commande::rang` | `ecs::NkParallelCommandBuffer::Command::index` | champ |
| `ecs::NkParallelCommandBuffer::Fil::commandes` | `ecs::NkParallelCommandBuffer::ThreadBuffer::commands` | champ |
| `ecs::NkParallelCommandBuffer::Fil::crees` | `ecs::NkParallelCommandBuffer::ThreadBuffer::created` | champ |
| `ecs::NkParallelCommandBuffer::Fil::rang` | `ecs::NkParallelCommandBuffer::ThreadBuffer::index` | champ |
| `ecs::NkParallelCommandBuffer::mDerniersFils` | `ecs::NkParallelCommandBuffer::mLastThreadBuffers` | champ |
| `ecs::NkParallelCommandBuffer::mEpoque` | `ecs::NkParallelCommandBuffer::mEpoch` | champ |
| `ecs::NkParallelCommandBuffer::mFils` | `ecs::NkParallelCommandBuffer::mThreadBuffers` | champ |
| `ecs::NkParallelCommandBuffer::mNbFils` | `ecs::NkParallelCommandBuffer::mThreadBufferCount` | champ |
| `ecs::NkParallelCommandBuffer::mReelles` | `ecs::NkParallelCommandBuffer::mRealEntities` | champ |
| `ecs::NkParallelCommandBuffer::mSautees` | `ecs::NkParallelCommandBuffer::mSkipped` | champ |
| `ecs::NkParallelCommandBuffer::Ref::cle` | `ecs::NkParallelCommandBuffer::Ref::key` | champ |
| `ecs::NkParallelCommandBuffer::Ref::fil` | `ecs::NkParallelCommandBuffer::Ref::threadBuffer` | champ |
| `ecs::NkParallelCommandBuffer::Ref::rang` | `ecs::NkParallelCommandBuffer::Ref::index` | champ |
| `ecs::NkScheduler::mMonde` | `ecs::NkScheduler::mWorld` | champ |
| `ecs::NkScheduler::SystemEntry::cree` | `ecs::NkScheduler::SystemEntry::created` | champ |
| `ecs::serialization::NkEntityRefReader::mNeuves` | `ecs::serialization::NkEntityRefReader::mNewIds` | champ |
| `ecs::serialization::NkEntityRefStats::horsFichier` | `ecs::serialization::NkEntityRefStats::outsideFile` | champ |
| `ecs::serialization::NkEntityRefStats::liees` | `ecs::serialization::NkEntityRefStats::linked` | champ |
| `ecs::serialization::NkEntityRefStats::nulles` | `ecs::serialization::NkEntityRefStats::nulls` | champ |
| `ecs::serialization::NkEntityRefWriter::mNombre` | `ecs::serialization::NkEntityRefWriter::mCount` | champ |
| `ecs::NkParallelCommandBuffer::kGenProvisoire` | `ecs::NkParallelCommandBuffer::kProvisionalGen` | variable |
| `ecs::NkParallelCommandBuffer::kMaxCreesParFil` | `ecs::NkParallelCommandBuffer::kMaxCreatedPerThread` | variable |
| `ecs::NkParallelCommandBuffer::kMaxFils` | `ecs::NkParallelCommandBuffer::kMaxThreadBuffers` | variable |
| `ecs::serialization::detail::kProfondeurRefs` | `ecs::serialization::detail::kRefsMaxDepth` | variable |
