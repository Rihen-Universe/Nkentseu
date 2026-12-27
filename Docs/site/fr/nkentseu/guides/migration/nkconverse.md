---
titre: Migration de NKConverse : anciens et nouveaux noms
resume: Les anciens noms de NKConverse et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkconverse
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `converse::locauxdetail` | `converse::localdetail` | espace de noms |
| `converse::magasindetail` | `converse::storedetail` | espace de noms |
| `converse::modelesdetail` | `converse::modelsdetail` | espace de noms |
| `converse::outilsdetail` | `converse::toolsdetail` | espace de noms |
| `converse::protocoles` | `converse::protocols` | espace de noms |
| `converse::retourdetail` | `converse::callbackdetail` | espace de noms |
| `converse::NkConverseBackendConserve` | `converse::NkConverseBackendCanned` | classe |
| `converse::NkConverseBackendFichier` | `converse::NkConverseBackendFile` | classe |
| `converse::NkConverseBackendOutilCli` | `converse::NkConverseBackendCliTool` | classe |
| `converse::NkConverseBackendProcessus` | `converse::NkConverseBackendProcess` | classe |
| `converse::NkDorsalLent` | `converse::NkSlowBackend` | classe |
| `converse::NkEnvoiAsync` | `converse::NkAsyncSend` | classe |
| `converse::NkEnvoiChatIA` | `converse::NkAIChatSend` | classe |
| `converse::NkFauxServeurIA` | `converse::NkFakeAIServer` | classe |
| `converse::NkIaMoteur` | `converse::NkAIEngine` | classe |
| `converse::NkIaMoteurCommande` | `converse::NkAICommandEngine` | classe |
| `converse::NkIaMoteurEssai` | `converse::NkAITestEngine` | classe |
| `converse::NkIaMoteurOllama` | `converse::NkAIOllamaEngine` | classe |
| `converse::NkIaProcessusResident` | `converse::NkAIResidentProcess` | classe |
| `converse::NkIaService` | `converse::NkAIService` | classe |
| `converse::NkOAuthRetourLocal` | `converse::NkOAuthLocalCallback` | classe |
| `converse::NkSondeIA` | `converse::NkAIProbe` | classe |
| `converse::antdetail::Connexion` | `converse::antdetail::Connection` | structure |
| `converse::NkAppelOutil` | `converse::NkToolCall` | structure |
| `converse::NkConverseModeleInfo` | `converse::NkConverseModelInfo` | structure |
| `converse::NkConverseTour` | `converse::NkConverseTurn` | structure |
| `converse::NkEnteteIA` | `converse::NkAIHeader` | structure |
| `converse::NkFauxServeurIA::Modele` | `converse::NkFakeAIServer::Model` | structure |
| `converse::NkFauxServeurIA::Tour` | `converse::NkFakeAIServer::Turn` | structure |
| `converse::NkIaBilanMigration` | `converse::NkAIMigrationReport` | structure |
| `converse::NkIaCandidatLocal` | `converse::NkAILocalCandidate` | structure |
| `converse::NkIaCoffre` | `converse::NkAIVault` | structure |
| `converse::NkIaDemandeService` | `converse::NkAIServiceRequest` | structure |
| `converse::NkIaDossierMagasin` | `converse::NkAIStoreFolder` | structure |
| `converse::NkIaFichierModele` | `converse::NkAIModelFile` | structure |
| `converse::NkIaMessageService` | `converse::NkAIServiceMessage` | structure |
| `converse::NkIaModele` | `converse::NkAIModel` | structure |
| `converse::NkIaService::Connexion` | `converse::NkAIService::Connection` | structure |
| `converse::NkJsonDoc::Noeud` | `converse::NkJsonDoc::Node` | structure |
| `converse::NkMcpClient::EnteteOutil` | `converse::NkMcpClient::ToolHeader` | structure |
| `converse::NkMcpOutil` | `converse::NkMcpTool` | structure |
| `converse::NkMcpRessource` | `converse::NkMcpResource` | structure |
| `converse::NkMessageIA` | `converse::NkAIMessage` | structure |
| `converse::NkOutilCli` | `converse::NkCliTool` | structure |
| `converse::NkOutilIA` | `converse::NkAITool` | structure |
| `converse::NkReglagesFournisseur` | `converse::NkProviderSettings` | structure |
| `converse::NkReponseIA` | `converse::NkAIResponse` | structure |
| `converse::NkRequeteHttpIA` | `converse::NkAIHttpRequest` | structure |
| `converse::NkRequeteIA` | `converse::NkAIRequest` | structure |
| `converse::NkResultatHttpIA` | `converse::NkAIHttpResult` | structure |
| `converse::NkSha256Flux` | `converse::NkSha256Stream` | structure |
| `converse::NkTacheChatIA` | `converse::NkAIChatTask` | structure |
| `converse::NkTacheIA` | `converse::NkAITask` | structure |
| `converse::NkTacheSondeIA` | `converse::NkAIProbeTask` | structure |
| `converse::outilsdetail::Etat` | `converse::toolsdetail::State` | structure |
| `converse::protocoles::Decodeur` | `converse::protocols::Decoder` | structure |
| `converse::NkClaudeEtat` | `converse::NkClaudeState` | énumération |
| `converse::NkDiagIA` | `converse::NkAIDiagnosis` | énumération |
| `converse::NkEtatChatIA` | `converse::NkAIChatState` | énumération |
| `converse::NkEtatTache` | `converse::NkTaskState` | énumération |
| `converse::NkGenreFournisseur` | `converse::NkProviderKind` | énumération |
| `converse::NkIaSourceMagasin` | `converse::NkAIStoreSource` | énumération |
| `converse::NkJsonDoc::Genre` | `converse::NkJsonDoc::Kind` | énumération |
| `converse::NkModeOutils` | `converse::NkToolMode` | énumération |
| `converse::NkOAuthEtatAppareil` | `converse::NkOAuthDeviceState` | énumération |
| `converse::NkQui` | `converse::NkSpeaker` | énumération |
| `converse::NkRoleIA` | `converse::NkAIRole` | énumération |
| `converse::NkFluxHttpIA` | `converse::NkAIHttpStream` | alias de type |
| `converse::NkIaSurMorceau` | `converse::NkAIOnChunk` | alias de type |
| `converse::NkLanceurEntree` | `converse::NkLauncherEntry` | alias de type |
| `converse::NkClaudeEtat::CliAbsent` | `converse::NkClaudeState::NK_ClaudeState_No_Cli` | valeur d'énumération |
| `converse::NkClaudeEtat::NonConnecte` | `converse::NkClaudeState::NK_ClaudeState_Not_Connected` | valeur d'énumération |
| `converse::NkClaudeEtat::Pret` | `converse::NkClaudeState::NK_ClaudeState_Ready` | valeur d'énumération |
| `converse::NkDiagIA::NK_ANNULE` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Cancelled` | valeur d'énumération |
| `converse::NkDiagIA::NK_CLE_ABSENTE` | `converse::NkAIDiagnosis::NK_AIDiagnosis_No_Key` | valeur d'énumération |
| `converse::NkDiagIA::NK_CLE_REFUSEE` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Key_Refused` | valeur d'énumération |
| `converse::NkDiagIA::NK_DELAI` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Timeout` | valeur d'énumération |
| `converse::NkDiagIA::NK_ERREUR` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Error` | valeur d'énumération |
| `converse::NkDiagIA::NK_ILLISIBLE` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Unreadable` | valeur d'énumération |
| `converse::NkDiagIA::NK_MODELE_ABSENT` | `converse::NkAIDiagnosis::NK_AIDiagnosis_No_Model` | valeur d'énumération |
| `converse::NkDiagIA::NK_OK` | `converse::NkAIDiagnosis::NK_AIDiagnosis_OK` | valeur d'énumération |
| `converse::NkDiagIA::NK_OUTILS_REFUSES` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Tools_Refused` | valeur d'énumération |
| `converse::NkDiagIA::NK_SERVEUR_ABSENT` | `converse::NkAIDiagnosis::NK_AIDiagnosis_No_Server` | valeur d'énumération |
| `converse::NkDiagIA::NK_TRANSPORT_ABSENT` | `converse::NkAIDiagnosis::NK_AIDiagnosis_No_Transport` | valeur d'énumération |
| `converse::NkEtatChatIA::NK_ANNULE` | `converse::NkAIChatState::NK_AIChatState_Cancelled` | valeur d'énumération |
| `converse::NkEtatChatIA::NK_EN_COURS` | `converse::NkAIChatState::NK_AIChatState_In_Progress` | valeur d'énumération |
| `converse::NkEtatChatIA::NK_FINI` | `converse::NkAIChatState::NK_AIChatState_Finished` | valeur d'énumération |
| `converse::NkEtatTache::Annulee` | `converse::NkTaskState::NK_TaskState_Cancelled` | valeur d'énumération |
| `converse::NkEtatTache::Echouee` | `converse::NkTaskState::NK_TaskState_Failed` | valeur d'énumération |
| `converse::NkEtatTache::EnCours` | `converse::NkTaskState::NK_TaskState_In_Progress` | valeur d'énumération |
| `converse::NkEtatTache::Finie` | `converse::NkTaskState::NK_TaskState_Finished` | valeur d'énumération |
| `converse::NkGenreFournisseur::NK_ANTHROPIC` | `converse::NkProviderKind::NK_ProviderKind_Anthropic` | valeur d'énumération |
| `converse::NkGenreFournisseur::NK_CLAUDE_CLI` | `converse::NkProviderKind::NK_ProviderKind_Claude_Cli` | valeur d'énumération |
| `converse::NkGenreFournisseur::NK_COUNT` | `converse::NkProviderKind::NK_ProviderKind_Count` | valeur d'énumération |
| `converse::NkGenreFournisseur::NK_OLLAMA` | `converse::NkProviderKind::NK_ProviderKind_Ollama` | valeur d'énumération |
| `converse::NkGenreFournisseur::NK_OPENAI` | `converse::NkProviderKind::NK_ProviderKind_OpenAI` | valeur d'énumération |
| `converse::NkGenreFournisseur::NK_PROCESSUS` | `converse::NkProviderKind::NK_ProviderKind_Process` | valeur d'énumération |
| `converse::NkIaSourceMagasin::NK_OLLAMA` | `converse::NkAIStoreSource::NK_AIStoreSource_Ollama` | valeur d'énumération |
| `converse::NkIaSourceMagasin::NK_PLUS` | `converse::NkAIStoreSource::NK_AIStoreSource_Extra` | valeur d'énumération |
| `converse::NkIaSourceMagasin::NK_PORTABLE` | `converse::NkAIStoreSource::NK_AIStoreSource_Portable` | valeur d'énumération |
| `converse::NkIaSourceMagasin::NK_UTILISATEUR` | `converse::NkAIStoreSource::NK_AIStoreSource_User` | valeur d'énumération |
| `converse::NkJsonDoc::Genre::BOOLEEN` | `converse::NkJsonDoc::Kind::NK_JsonDoc_Boolean` | valeur d'énumération |
| `converse::NkJsonDoc::Genre::NOMBRE` | `converse::NkJsonDoc::Kind::NK_JsonDoc_Number` | valeur d'énumération |
| `converse::NkJsonDoc::Genre::NUL` | `converse::NkJsonDoc::Kind::NK_JsonDoc_Null` | valeur d'énumération |
| `converse::NkJsonDoc::Genre::OBJET` | `converse::NkJsonDoc::Kind::NK_JsonDoc_Object` | valeur d'énumération |
| `converse::NkJsonDoc::Genre::TABLEAU` | `converse::NkJsonDoc::Kind::NK_JsonDoc_Array` | valeur d'énumération |
| `converse::NkJsonDoc::Genre::TEXTE` | `converse::NkJsonDoc::Kind::NK_JsonDoc_String` | valeur d'énumération |
| `converse::NkModeOutils::NK_AUTO` | `converse::NkToolMode::NK_ToolMode_Auto` | valeur d'énumération |
| `converse::NkModeOutils::NK_NATIFS` | `converse::NkToolMode::NK_ToolMode_Native` | valeur d'énumération |
| `converse::NkModeOutils::NK_TEXTE` | `converse::NkToolMode::NK_ToolMode_Text` | valeur d'énumération |
| `converse::NkOAuthEtatAppareil::NK_ATTENTE` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Pending` | valeur d'énumération |
| `converse::NkOAuthEtatAppareil::NK_ERREUR` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Error` | valeur d'énumération |
| `converse::NkOAuthEtatAppareil::NK_EXPIRE` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Expired` | valeur d'énumération |
| `converse::NkOAuthEtatAppareil::NK_PRET` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Ready` | valeur d'énumération |
| `converse::NkOAuthEtatAppareil::NK_RALENTIR` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Slow_Down` | valeur d'énumération |
| `converse::NkOAuthEtatAppareil::NK_REFUSE` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Refused` | valeur d'énumération |
| `converse::NkQui::Count` | `converse::NkSpeaker::NK_Speaker_Count` | valeur d'énumération |
| `converse::NkQui::IA` | `converse::NkSpeaker::NK_Speaker_AI` | valeur d'énumération |
| `converse::NkQui::Moi` | `converse::NkSpeaker::NK_Speaker_Me` | valeur d'énumération |
| `converse::NkRoleIA::NK_ASSISTANT` | `converse::NkAIRole::NK_AIRole_Assistant` | valeur d'énumération |
| `converse::NkRoleIA::NK_OUTIL` | `converse::NkAIRole::NK_AIRole_Tool` | valeur d'énumération |
| `converse::NkRoleIA::NK_SYSTEME` | `converse::NkAIRole::NK_AIRole_System` | valeur d'énumération |
| `converse::NkRoleIA::NK_UTILISATEUR` | `converse::NkAIRole::NK_AIRole_User` | valeur d'énumération |
| `converse::antdetail::Blanc` | `converse::antdetail::IsBlank` | fonction |
| `converse::antdetail::CommeUnJeton` | `converse::antdetail::LooksLikeToken` | fonction |
| `converse::antdetail::Effacer` | `converse::antdetail::Clear` | fonction |
| `converse::antdetail::Montrable` | `converse::antdetail::Showable` | fonction |
| `converse::antdetail::PremiereLigne` | `converse::antdetail::FirstLine` | fonction |
| `converse::antdetail::Resoudre` | `converse::antdetail::Resolve` | fonction |
| `converse::locauxdetail::EstLocale` | `converse::localdetail::IsLocal` | fonction |
| `converse::locauxdetail::Nombre` | `converse::localdetail::Number` | fonction |
| `converse::magasindetail::Ajouter` | `converse::storedetail::Add` | fonction |
| `converse::magasindetail::Blanc` | `converse::storedetail::IsBlank` | fonction |
| `converse::magasindetail::Cle` | `converse::storedetail::Key` | fonction |
| `converse::magasindetail::Deja` | `converse::storedetail::AlreadyListed` | fonction |
| `converse::magasindetail::DernierMorceau` | `converse::storedetail::LastChunk` | fonction |
| `converse::magasindetail::Entier` | `converse::storedetail::FormatInteger` | fonction |
| `converse::magasindetail::Joindre` | `converse::storedetail::Join` | fonction |
| `converse::magasindetail::Lignes` | `converse::storedetail::Lines` | fonction |
| `converse::magasindetail::LireEntier` | `converse::storedetail::ParseInteger` | fonction |
| `converse::magasindetail::LireNosManifestes` | `converse::storedetail::ReadOurManifests` | fonction |
| `converse::magasindetail::LireOllama` | `converse::storedetail::ReadOllama` | fonction |
| `converse::magasindetail::NomSur` | `converse::storedetail::IsSafeName` | fonction |
| `converse::magasindetail::Ranger` | `converse::storedetail::Store` | fonction |
| `converse::magasindetail::Resoudre` | `converse::storedetail::Resolve` | fonction |
| `converse::magasindetail::Rogner` | `converse::storedetail::Trim` | fonction |
| `converse::mcpdetail::EntetesParametres` | `converse::mcpdetail::ParameterHeaders` | fonction |
| `converse::mcpdetail::ErreurModerne` | `converse::mcpdetail::ModernError` | fonction |
| `converse::mcpdetail::JetonHttp` | `converse::mcpdetail::HttpToken` | fonction |
| `converse::mcpdetail::LireReponse` | `converse::mcpdetail::ReadResponse` | fonction |
| `converse::mcpdetail::Nombre` | `converse::mcpdetail::Number` | fonction |
| `converse::mcpdetail::ValeurEntete` | `converse::mcpdetail::HeaderValue` | fonction |
| `converse::modelesdetail::Capturer` | `converse::modelsdetail::Capture` | fonction |
| `converse::modelesdetail::Champ` | `converse::modelsdetail::Field` | fonction |
| `converse::modelesdetail::Compacter` | `converse::modelsdetail::Compact` | fonction |
| `converse::modelesdetail::Nombre` | `converse::modelsdetail::Number` | fonction |
| `converse::NkAdresseParDefaut` | `converse::NkDefaultAddress` | fonction |
| `converse::NkAntConnexion` | `converse::NkAntConnection` | fonction |
| `converse::NkAntConnexionSonder` | `converse::NkAntProbeConnection` | fonction |
| `converse::NkAntJeton` | `converse::NkAntToken` | fonction |
| `converse::NkClaudeAvertissement` | `converse::NkClaudeWarning` | fonction |
| `converse::NkClaudeCompteConnecte` | `converse::NkClaudeConnectedAccount` | fonction |
| `converse::NkClaudeCompteDir` | `converse::NkClaudeAccountDir` | fonction |
| `converse::NkClaudeComptes` | `converse::NkClaudeAccounts` | fonction |
| `converse::NkClaudeComptesRacine` | `converse::NkClaudeAccountsRoot` | fonction |
| `converse::NkClaudeExeNatif` | `converse::NkClaudeNativeExe` | fonction |
| `converse::NkConverseBase64Fichier` | `converse::NkConverseBase64File` | fonction |
| `converse::NkConverseClaudeModeles` | `converse::NkConverseClaudeModels` | fonction |
| `converse::NkConverseDecrireModele` | `converse::NkConverseDescribeModel` | fonction |
| `converse::NkConverseLanceurApp` | `converse::NkConverseAppLauncher` | fonction |
| `converse::NkConverseOllamaCharge` | `converse::NkConverseOllamaLoaded` | fonction |
| `converse::NkConverseOllamaModeles` | `converse::NkConverseOllamaModels` | fonction |
| `converse::NkConversePoserLanceur` | `converse::NkConverseSetLauncher` | fonction |
| `converse::NkDesechapper` | `converse::NkUnescape` | fonction |
| `converse::NkDiagIANom` | `converse::NkAIDiagnosisName` | fonction |
| `converse::NkEchapper` | `converse::NkEscape` | fonction |
| `converse::NkEtatTacheNom` | `converse::NkTaskStateName` | fonction |
| `converse::NkGenreFournisseurAide` | `converse::NkProviderKindHelp` | fonction |
| `converse::NkGenreFournisseurCle` | `converse::NkProviderKindKey` | fonction |
| `converse::NkGenreFournisseurDeCle` | `converse::NkProviderKindFromKey` | fonction |
| `converse::NkGenreFournisseurNom` | `converse::NkProviderKindName` | fonction |
| `converse::NkHttpIA` | `converse::NkAIHttp` | fonction |
| `converse::NkIaAppliquerMagasin` | `converse::NkAIApplyStore` | fonction |
| `converse::NkIaCandidatsLocaux` | `converse::NkAILocalCandidates` | fonction |
| `converse::NkIaCheminCle` | `converse::NkAIKeyPath` | fonction |
| `converse::NkIaChercherModeles` | `converse::NkAISearchModels` | fonction |
| `converse::NkIaCoffreActif` | `converse::NkAIActiveVault` | fonction |
| `converse::NkIaCoffreApp` | `converse::NkAIAppVault` | fonction |
| `converse::NkIaCoffreEcrireVerifie` | `converse::NkAIVaultWriteVerified` | fonction |
| `converse::NkIaCommandeNKIa` | `converse::NkAINKIaCommand` | fonction |
| `converse::NkIaConsigneOutilsTexte` | `converse::NkAITextToolsInstruction` | fonction |
| `converse::NkIaDeclarerModele` | `converse::NkAIDeclareModel` | fonction |
| `converse::NkIaDefautLocal` | `converse::NkAILocalDefault` | fonction |
| `converse::NkIaDefautReglage` | `converse::NkAIDefaultSetting` | fonction |
| `converse::NkIaDetecterLocaux` | `converse::NkAIDetectLocal` | fonction |
| `converse::NkIaDetecterParmi` | `converse::NkAIDetectAmong` | fonction |
| `converse::NkIaDiagnostiquer` | `converse::NkAIDiagnose` | fonction |
| `converse::NkIaDiscuter` | `converse::NkAIChat` | fonction |
| `converse::NkIaDossier` | `converse::NkAIFolder` | fonction |
| `converse::NkIaDossierUtilisateur` | `converse::NkAIUserFolder` | fonction |
| `converse::NkIaEcrireCle` | `converse::NkAIWriteKey` | fonction |
| `converse::NkIaEcrireDefaut` | `converse::NkAIWriteDefault` | fonction |
| `converse::NkIaEcrireManifeste` | `converse::NkAIWriteManifest` | fonction |
| `converse::NkIaEcrireReglages` | `converse::NkAIWriteSettings` | fonction |
| `converse::NkIaFichierService` | `converse::NkAIServiceFile` | fonction |
| `converse::NkIaFournisseursParDefaut` | `converse::NkAIDefaultProviders` | fonction |
| `converse::NkIaGabaritDuMagasin` | `converse::NkAIStoreTemplate` | fonction |
| `converse::NkIaIdSur` | `converse::NkAISafeId` | fonction |
| `converse::NkIaIsolerMagasin` | `converse::NkAIIsolateStore` | fonction |
| `converse::NkIaLancerService` | `converse::NkAILaunchService` | fonction |
| `converse::NkIaLireCle` | `converse::NkAIReadKey` | fonction |
| `converse::NkIaLireFichierService` | `converse::NkAIReadServiceFile` | fonction |
| `converse::NkIaLireManifeste` | `converse::NkAIReadManifest` | fonction |
| `converse::NkIaLireReglages` | `converse::NkAIReadSettings` | fonction |
| `converse::NkIaLireValeur` | `converse::NkAIReadValue` | fonction |
| `converse::NkIaListerModeles` | `converse::NkAIListModels` | fonction |
| `converse::NkIaMagasinDossiers` | `converse::NkAIStoreFolders` | fonction |
| `converse::NkIaMagasinOllama` | `converse::NkAIOllamaStore` | fonction |
| `converse::NkIaMagasinUtilisateur` | `converse::NkAIUserStore` | fonction |
| `converse::NkIaMasquerCle` | `converse::NkAIMaskKey` | fonction |
| `converse::NkIaMigrerClesAuCoffre` | `converse::NkAIMigrateKeysToVault` | fonction |
| `converse::NkIaModeleLocalParDefaut` | `converse::NkAIDefaultLocalModel` | fonction |
| `converse::NkIaModeleParDefaut` | `converse::NkAIDefaultModel` | fonction |
| `converse::NkIaModeleParDefautDuMagasin` | `converse::NkAIStoreDefaultModel` | fonction |
| `converse::NkIaNomCoffre` | `converse::NkAIVaultName` | fonction |
| `converse::NkIaNomEtiquette` | `converse::NkAILabelName` | fonction |
| `converse::NkIaOutilsDuTexte` | `converse::NkAIToolsFromText` | fonction |
| `converse::NkIaOutilsNatifs` | `converse::NkAINativeTools` | fonction |
| `converse::NkIaPidCourant` | `converse::NkAICurrentPid` | fonction |
| `converse::NkIaPoserCoffre` | `converse::NkAISetVault` | fonction |
| `converse::NkIaProcessusVivant` | `converse::NkAIProcessAlive` | fonction |
| `converse::NkIaReglageMagasin` | `converse::NkAIStoreSetting` | fonction |
| `converse::NkIaResoudreModeles` | `converse::NkAIResolveModels` | fonction |
| `converse::NkIaServiceAdresse` | `converse::NkAIServiceAddress` | fonction |
| `converse::NkIaSourceMagasinNom` | `converse::NkAIStoreSourceName` | fonction |
| `converse::NkIaTesterConnexion` | `converse::NkAITestConnection` | fonction |
| `converse::NkIaTexteSansOutils` | `converse::NkAITextWithoutTools` | fonction |
| `converse::NkIaTranscription` | `converse::NkAITranscription` | fonction |
| `converse::NkIaTrouverModele` | `converse::NkAIFindModel` | fonction |
| `converse::NkIaVariablePosee` | `converse::NkAIIsVariableSet` | fonction |
| `converse::NkJsonChaine` | `converse::NkJsonString` | fonction |
| `converse::NkJsonEchapper` | `converse::NkJsonEscape` | fonction |
| `converse::NkMcpEssayer` | `converse::NkMcpTry` | fonction |
| `converse::NkModeOutilsCle` | `converse::NkToolModeKey` | fonction |
| `converse::NkOAuthAppareilDemander` | `converse::NkOAuthDeviceRequest` | fonction |
| `converse::NkOAuthAppareilSonder` | `converse::NkOAuthDeviceProbe` | fonction |
| `converse::NkOAuthAppareilSonderKit` | `converse::NkOAuthDeviceProbeKit` | fonction |
| `converse::NkOAuthEchangerCodePkce` | `converse::NkOAuthExchangeCodePkce` | fonction |
| `converse::NkOAuthEchangerCodeStandard` | `converse::NkOAuthExchangeCodeStandard` | fonction |
| `converse::NkOAuthRetourApp` | `converse::NkOAuthAppCallback` | fonction |
| `converse::NkOAuthRetourArreter` | `converse::NkOAuthStopCallback` | fonction |
| `converse::NkOAuthRetourDemarrer` | `converse::NkOAuthStartCallback` | fonction |
| `converse::NkOAuthRetourSonder` | `converse::NkOAuthProbeCallback` | fonction |
| `converse::NkOutilCliAccorde` | `converse::NkCliToolGranted` | fonction |
| `converse::NkOutilCliAccorder` | `converse::NkCliToolGrant` | fonction |
| `converse::NkOutilCliLancements` | `converse::NkCliToolLaunches` | fonction |
| `converse::NkOutilCliRemplacer` | `converse::NkCliToolReplace` | fonction |
| `converse::NkOutilCliRetirer` | `converse::NkCliToolRemove` | fonction |
| `converse::NkOutilCliTrouver` | `converse::NkCliToolFind` | fonction |
| `converse::NkOutilCliVerifier` | `converse::NkCliToolVerify` | fonction |
| `converse::NkOutilsCli` | `converse::NkCliTools` | fonction |
| `converse::NkQuiNom` | `converse::NkSpeakerName` | fonction |
| `converse::NkQuiParse` | `converse::NkSpeakerParse` | fonction |
| `converse::NkSha256Fichier` | `converse::NkSha256File` | fonction |
| `converse::NkSha256Texte` | `converse::NkSha256Text` | fonction |
| `converse::NkTravailChatIA` | `converse::NkAIChatWork` | fonction |
| `converse::NkTravailIA` | `converse::NkAIWork` | fonction |
| `converse::oauthdetail::Champ` | `converse::oauthdetail::Field` | fonction |
| `converse::oauthdetail::Echapper` | `converse::oauthdetail::Escape` | fonction |
| `converse::oauthdetail::Effacer` | `converse::oauthdetail::Clear` | fonction |
| `converse::oauthstd::Champ` | `converse::oauthstd::Field` | fonction |
| `converse::oauthstd::Poster` | `converse::oauthstd::Post` | fonction |
| `converse::oauthstd::Statut` | `converse::oauthstd::Status` | fonction |
| `converse::outilsdetail::ArgumentSur` | `converse::toolsdetail::SafeArgument` | fonction |
| `converse::outilsdetail::Lancer` | `converse::toolsdetail::Launch` | fonction |
| `converse::protocoles::ArgumentsObjet` | `converse::protocols::ArgumentsObject` | fonction |
| `converse::protocoles::CorpsAnthropic` | `converse::protocols::AnthropicBody` | fonction |
| `converse::protocoles::CorpsOllama` | `converse::protocols::OllamaBody` | fonction |
| `converse::protocoles::CorpsOpenAI` | `converse::protocols::OpenAIBody` | fonction |
| `converse::protocoles::EntetesCle` | `converse::protocols::KeyHeaders` | fonction |
| `converse::protocoles::MessageDeRefus` | `converse::protocols::RefusalMessage` | fonction |
| `converse::protocoles::OutilsOpenAI` | `converse::protocols::OpenAITools` | fonction |
| `converse::protocoles::ResultatEnTexte` | `converse::protocols::ResultAsText` | fonction |
| `converse::retourdetail::Decoder` | `converse::callbackdetail::Decode` | fonction |
| `converse::retourdetail::Nombre` | `converse::callbackdetail::Number` | fonction |
| `converse::retourdetail::Parametre` | `converse::callbackdetail::Parameter` | fonction |
| `converse::servicedetail::Dernier` | `converse::servicedetail::Last` | fonction |
| `converse::servicedetail::Entier` | `converse::servicedetail::FormatInteger` | fonction |
| `converse::servicedetail::Maintenant` | `converse::servicedetail::Now` | fonction |
| `converse::servicedetail::Muter` | `converse::servicedetail::IsMutated` | fonction |
| `converse::servicedetail::Remplir` | `converse::servicedetail::Fill` | fonction |
| `converse::servicedetail::SurUneLigne` | `converse::servicedetail::SingleLine` | fonction |
| `converse::transportdetail::AUnType` | `converse::transportdetail::HasContentType` | fonction |
| `converse::transportdetail::CommencePar` | `converse::transportdetail::StartsWith` | fonction |
| `converse::transportdetail::FichierTemporaire` | `converse::transportdetail::TemporaryFile` | fonction |
| `converse::transportdetail::LancerEnFlux` | `converse::transportdetail::LaunchStreaming` | fonction |
| `converse::transportdetail::ParCurl` | `converse::transportdetail::ViaCurl` | fonction |
| `converse::transportdetail::ParNKNetwork` | `converse::transportdetail::ViaNKNetwork` | fonction |
| `converse::NkConverseBackendClaude::EcrireScript` | `converse::NkConverseBackendClaude::WriteScript` | méthode |
| `converse::NkConverseBackendClaude::Gabarit` | `converse::NkConverseBackendClaude::Template` | méthode |
| `converse::NkConverseBackendOllama::AppendBorne` | `converse::NkConverseBackendOllama::AppendBounded` | méthode |
| `converse::NkConverseBackendOllama::BatirCorps` | `converse::NkConverseBackendOllama::BuildBody` | méthode |
| `converse::NkConverseBackendOllama::CorpsPour` | `converse::NkConverseBackendOllama::BodyFor` | méthode |
| `converse::NkConverseBackendOllama::Echapper` | `converse::NkConverseBackendOllama::Escape` | méthode |
| `converse::NkConverseBackendOllama::ExtraireChamp` | `converse::NkConverseBackendOllama::ExtractField` | méthode |
| `converse::NkConverseBackendOllama::LireDelaiReglage` | `converse::NkConverseBackendOllama::ReadTimeoutSetting` | méthode |
| `converse::NkConverseBackendOllama::NombreJson` | `converse::NkConverseBackendOllama::JsonNumber` | méthode |
| `converse::NkConverseBackendProcessus::EcrireRequete` | `converse::NkConverseBackendProcess::WriteRequest` | méthode |
| `converse::NkConverseBackendProcessus::Lancer` | `converse::NkConverseBackendProcess::Launch` | méthode |
| `converse::NkConverseBackendProcessus::ParDefaut` | `converse::NkConverseBackendProcess::Default` | méthode |
| `converse::NkConverseBackendProcessus::Remplir` | `converse::NkConverseBackendProcess::Fill` | méthode |
| `converse::NkConverseConversation::Ajouter` | `converse::NkConverseConversation::Add` | méthode |
| `converse::NkConverseConversation::BatirInvite` | `converse::NkConverseConversation::BuildPrompt` | méthode |
| `converse::NkConverseConversation::Effacer` | `converse::NkConverseConversation::Clear` | méthode |
| `converse::NkConverseConversation::Envoyer` | `converse::NkConverseConversation::Send` | méthode |
| `converse::NkConverseConversation::Tours` | `converse::NkConverseConversation::Turns` | méthode |
| `converse::NkConverseConversation::Transcrire` | `converse::NkConverseConversation::Transcribe` | méthode |
| `converse::NkConverseConversation::Vide` | `converse::NkConverseConversation::IsEmpty` | méthode |
| `converse::NkEnvoiAsync::Annuler` | `converse::NkAsyncSend::Cancel` | méthode |
| `converse::NkEnvoiAsync::EnCours` | `converse::NkAsyncSend::InProgress` | méthode |
| `converse::NkEnvoiAsync::Lancer` | `converse::NkAsyncSend::Launch` | méthode |
| `converse::NkEnvoiAsync::Recolter` | `converse::NkAsyncSend::Harvest` | méthode |
| `converse::NkEnvoiAsync::Secondes` | `converse::NkAsyncSend::Seconds` | méthode |
| `converse::NkEnvoiChatIA::Annuler` | `converse::NkAIChatSend::Cancel` | méthode |
| `converse::NkEnvoiChatIA::EnCours` | `converse::NkAIChatSend::InProgress` | méthode |
| `converse::NkEnvoiChatIA::Lancer` | `converse::NkAIChatSend::Launch` | méthode |
| `converse::NkEnvoiChatIA::Recolter` | `converse::NkAIChatSend::Harvest` | méthode |
| `converse::NkEnvoiChatIA::Secondes` | `converse::NkAIChatSend::Seconds` | méthode |
| `converse::NkEnvoiChatIA::TexteEnCours` | `converse::NkAIChatSend::TextInProgress` | méthode |
| `converse::NkFauxServeurIA::Adresse` | `converse::NkFakeAIServer::Address` | méthode |
| `converse::NkFauxServeurIA::Aerer` | `converse::NkFakeAIServer::Prettify` | méthode |
| `converse::NkFauxServeurIA::Appels` | `converse::NkFakeAIServer::Calls` | méthode |
| `converse::NkFauxServeurIA::Arreter` | `converse::NkFakeAIServer::Stop` | méthode |
| `converse::NkFauxServeurIA::Boucle` | `converse::NkFakeAIServer::Loop` | méthode |
| `converse::NkFauxServeurIA::Chemins` | `converse::NkFakeAIServer::Paths` | méthode |
| `converse::NkFauxServeurIA::DebutFlux` | `converse::NkFakeAIServer::StreamStart` | méthode |
| `converse::NkFauxServeurIA::Demarrer` | `converse::NkFakeAIServer::Start` | méthode |
| `converse::NkFauxServeurIA::DerniereRequete` | `converse::NkFakeAIServer::LastRequest` | méthode |
| `converse::NkFauxServeurIA::Entete` | `converse::NkFakeAIServer::Header` | méthode |
| `converse::NkFauxServeurIA::Entetes` | `converse::NkFakeAIServer::Headers` | méthode |
| `converse::NkFauxServeurIA::Envoyer` | `converse::NkFakeAIServer::Send` | méthode |
| `converse::NkFauxServeurIA::FinFlux` | `converse::NkFakeAIServer::StreamEnd` | méthode |
| `converse::NkFauxServeurIA::IdAppel` | `converse::NkFakeAIServer::CallId` | méthode |
| `converse::NkFauxServeurIA::LimiteAtteinte` | `converse::NkFakeAIServer::LimitReached` | méthode |
| `converse::NkFauxServeurIA::ModeleConnu` | `converse::NkFakeAIServer::IsKnownModel` | méthode |
| `converse::NkFauxServeurIA::Morceau` | `converse::NkFakeAIServer::Chunk` | méthode |
| `converse::NkFauxServeurIA::NomsModeles` | `converse::NkFakeAIServer::ModelNames` | méthode |
| `converse::NkFauxServeurIA::Pousser` | `converse::NkFakeAIServer::Push` | méthode |
| `converse::NkFauxServeurIA::PousserOutil` | `converse::NkFakeAIServer::PushTool` | méthode |
| `converse::NkFauxServeurIA::PousserTexte` | `converse::NkFakeAIServer::PushText` | méthode |
| `converse::NkFauxServeurIA::Repondre` | `converse::NkFakeAIServer::Reply` | méthode |
| `converse::NkFauxServeurIA::Requete` | `converse::NkFakeAIServer::Request` | méthode |
| `converse::NkFauxServeurIA::Requetes` | `converse::NkFakeAIServer::Requests` | méthode |
| `converse::NkFauxServeurIA::Servir` | `converse::NkFakeAIServer::Serve` | méthode |
| `converse::NkFauxServeurIA::Suivant` | `converse::NkFakeAIServer::Next` | méthode |
| `converse::NkFauxServeurIA::ToursRestants` | `converse::NkFakeAIServer::RemainingTurns` | méthode |
| `converse::NkIaModele::Fichier` | `converse::NkAIModel::File` | méthode |
| `converse::NkIaModele::NomComplet` | `converse::NkAIModel::FullName` | méthode |
| `converse::NkIaMoteur::Generer` | `converse::NkAIEngine::Generate` | méthode |
| `converse::NkIaMoteur::Nom` | `converse::NkAIEngine::Name` | méthode |
| `converse::NkIaMoteur::Sait` | `converse::NkAIEngine::Knows` | méthode |
| `converse::NkIaMoteurCommande::Gabarit` | `converse::NkAICommandEngine::Template` | méthode |
| `converse::NkIaMoteurCommande::Generer` | `converse::NkAICommandEngine::Generate` | méthode |
| `converse::NkIaMoteurCommande::GenererResident` | `converse::NkAICommandEngine::GenerateResident` | méthode |
| `converse::NkIaMoteurCommande::LireQuestions` | `converse::NkAICommandEngine::ReadQuestions` | méthode |
| `converse::NkIaMoteurCommande::Nom` | `converse::NkAICommandEngine::Name` | méthode |
| `converse::NkIaMoteurCommande::Processus` | `converse::NkAICommandEngine::Process` | méthode |
| `converse::NkIaMoteurCommande::Reglage` | `converse::NkAICommandEngine::Setting` | méthode |
| `converse::NkIaMoteurCommande::Sait` | `converse::NkAICommandEngine::Knows` | méthode |
| `converse::NkIaMoteurEssai::Generer` | `converse::NkAITestEngine::Generate` | méthode |
| `converse::NkIaMoteurEssai::Nom` | `converse::NkAITestEngine::Name` | méthode |
| `converse::NkIaMoteurEssai::Sait` | `converse::NkAITestEngine::Knows` | méthode |
| `converse::NkIaMoteurEssai::Texte` | `converse::NkAITestEngine::Text` | méthode |
| `converse::NkIaMoteurOllama::Adresse` | `converse::NkAIOllamaEngine::Address` | méthode |
| `converse::NkIaMoteurOllama::Generer` | `converse::NkAIOllamaEngine::Generate` | méthode |
| `converse::NkIaMoteurOllama::Nom` | `converse::NkAIOllamaEngine::Name` | méthode |
| `converse::NkIaMoteurOllama::Sait` | `converse::NkAIOllamaEngine::Knows` | méthode |
| `converse::NkIaProcessusResident::Arreter` | `converse::NkAIResidentProcess::Stop` | méthode |
| `converse::NkIaProcessusResident::Demarrer` | `converse::NkAIResidentProcess::Start` | méthode |
| `converse::NkIaProcessusResident::Ecrire` | `converse::NkAIResidentProcess::Write` | méthode |
| `converse::NkIaProcessusResident::Fermer` | `converse::NkAIResidentProcess::Close` | méthode |
| `converse::NkIaProcessusResident::Ligne` | `converse::NkAIResidentProcess::Line` | méthode |
| `converse::NkIaProcessusResident::LireLigne` | `converse::NkAIResidentProcess::ReadLine` | méthode |
| `converse::NkIaProcessusResident::Vivant` | `converse::NkAIResidentProcess::IsAlive` | méthode |
| `converse::NkIaService::Adresse` | `converse::NkAIService::Address` | méthode |
| `converse::NkIaService::ArretDemande` | `converse::NkAIService::StopRequested` | méthode |
| `converse::NkIaService::Arreter` | `converse::NkAIService::Stop` | méthode |
| `converse::NkIaService::Boucle` | `converse::NkAIService::Loop` | méthode |
| `converse::NkIaService::Calculer` | `converse::NkAIService::Compute` | méthode |
| `converse::NkIaService::DebutFlux` | `converse::NkAIService::StreamStart` | méthode |
| `converse::NkIaService::Demarrer` | `converse::NkAIService::Start` | méthode |
| `converse::NkIaService::Entete` | `converse::NkAIService::Header` | méthode |
| `converse::NkIaService::Envoyer` | `converse::NkAIService::Send` | méthode |
| `converse::NkIaService::Erreur` | `converse::NkAIService::Error` | méthode |
| `converse::NkIaService::FinFlux` | `converse::NkAIService::StreamEnd` | méthode |
| `converse::NkIaService::Ligne` | `converse::NkAIService::Line` | méthode |
| `converse::NkIaService::Modeles` | `converse::NkAIService::Models` | méthode |
| `converse::NkIaService::Morceau` | `converse::NkAIService::Chunk` | méthode |
| `converse::NkIaService::Moteur` | `converse::NkAIService::Engine` | méthode |
| `converse::NkIaService::Ramasser` | `converse::NkAIService::Collect` | méthode |
| `converse::NkIaService::Repondre` | `converse::NkAIService::Reply` | méthode |
| `converse::NkIaService::Servir` | `converse::NkAIService::Serve` | méthode |
| `converse::NkIaService::Taille` | `converse::NkAIService::Size` | méthode |
| `converse::NkIaService::Tourne` | `converse::NkAIService::IsRunning` | méthode |
| `converse::NkIaService::Trouver` | `converse::NkAIService::Find` | méthode |
| `converse::NkIConverseBackend::DerniereInvite` | `converse::NkIConverseBackend::LastPrompt` | méthode |
| `converse::NkJsonDoc::Ajouter` | `converse::NkJsonDoc::Add` | méthode |
| `converse::NkJsonDoc::Blancs` | `converse::NkJsonDoc::SkipBlanks` | méthode |
| `converse::NkJsonDoc::Booleen` | `converse::NkJsonDoc::Boolean` | méthode |
| `converse::NkJsonDoc::Chaine` | `converse::NkJsonDoc::String` | méthode |
| `converse::NkJsonDoc::Chemin` | `converse::NkJsonDoc::Path` | méthode |
| `converse::NkJsonDoc::Cle` | `converse::NkJsonDoc::Key` | méthode |
| `converse::NkJsonDoc::Copier` | `converse::NkJsonDoc::Copy` | méthode |
| `converse::NkJsonDoc::Echouer` | `converse::NkJsonDoc::Fail` | méthode |
| `converse::NkJsonDoc::Ecrire` | `converse::NkJsonDoc::Write` | méthode |
| `converse::NkJsonDoc::EstObjet` | `converse::NkJsonDoc::IsObject` | méthode |
| `converse::NkJsonDoc::EstTableau` | `converse::NkJsonDoc::IsArray` | méthode |
| `converse::NkJsonDoc::EstTexte` | `converse::NkJsonDoc::IsString` | méthode |
| `converse::NkJsonDoc::Fusionner` | `converse::NkJsonDoc::Merge` | méthode |
| `converse::NkJsonDoc::GenreDe` | `converse::NkJsonDoc::KindOf` | méthode |
| `converse::NkJsonDoc::Lire` | `converse::NkJsonDoc::Read` | méthode |
| `converse::NkJsonDoc::Membre` | `converse::NkJsonDoc::Member` | méthode |
| `converse::NkJsonDoc::Mot` | `converse::NkJsonDoc::Word` | méthode |
| `converse::NkJsonDoc::Nombre` | `converse::NkJsonDoc::Number` | méthode |
| `converse::NkJsonDoc::Nouveau` | `converse::NkJsonDoc::New` | méthode |
| `converse::NkJsonDoc::NouveauBooleen` | `converse::NkJsonDoc::NewBoolean` | méthode |
| `converse::NkJsonDoc::NouveauNombre` | `converse::NkJsonDoc::NewNumber` | méthode |
| `converse::NkJsonDoc::NouveauTableau` | `converse::NkJsonDoc::NewArray` | méthode |
| `converse::NkJsonDoc::NouveauTexte` | `converse::NkJsonDoc::NewString` | méthode |
| `converse::NkJsonDoc::NouvelObjet` | `converse::NkJsonDoc::NewObject` | méthode |
| `converse::NkJsonDoc::Poser` | `converse::NkJsonDoc::Set` | méthode |
| `converse::NkJsonDoc::Racine` | `converse::NkJsonDoc::Root` | méthode |
| `converse::NkJsonDoc::Taille` | `converse::NkJsonDoc::Size` | méthode |
| `converse::NkJsonDoc::Texte` | `converse::NkJsonDoc::Text` | méthode |
| `converse::NkJsonDoc::TexteDe` | `converse::NkJsonDoc::TextOf` | méthode |
| `converse::NkJsonDoc::Valeur` | `converse::NkJsonDoc::Value` | méthode |
| `converse::NkJsonDoc::Valide` | `converse::NkJsonDoc::IsValid` | méthode |
| `converse::NkMcpClient::Appeler` | `converse::NkMcpClient::Call` | méthode |
| `converse::NkMcpClient::Conclure` | `converse::NkMcpClient::Conclude` | méthode |
| `converse::NkMcpClient::EstHttp` | `converse::NkMcpClient::IsHttp` | méthode |
| `converse::NkMcpClient::InitialiserHttp` | `converse::NkMcpClient::InitializeHttp` | méthode |
| `converse::NkMcpClient::Lancer` | `converse::NkMcpClient::Launch` | méthode |
| `converse::NkMcpClient::Ligne` | `converse::NkMcpClient::Line` | méthode |
| `converse::NkMcpClient::Lire` | `converse::NkMcpClient::Read` | méthode |
| `converse::NkMcpClient::Outils` | `converse::NkMcpClient::Tools` | méthode |
| `converse::NkMcpClient::Poster` | `converse::NkMcpClient::Post` | méthode |
| `converse::NkMcpClient::Requete` | `converse::NkMcpClient::Request` | méthode |
| `converse::NkMcpClient::RequeteHttp` | `converse::NkMcpClient::HttpRequest` | méthode |
| `converse::NkMcpClient::RequeteStdio` | `converse::NkMcpClient::StdioRequest` | méthode |
| `converse::NkMcpClient::Ressources` | `converse::NkMcpClient::Resources` | méthode |
| `converse::NkOAuthRetourLocal::Actif` | `converse::NkOAuthLocalCallback::Active` | méthode |
| `converse::NkOAuthRetourLocal::Adresse` | `converse::NkOAuthLocalCallback::Address` | méthode |
| `converse::NkOAuthRetourLocal::Arreter` | `converse::NkOAuthLocalCallback::Stop` | méthode |
| `converse::NkOAuthRetourLocal::Demarrer` | `converse::NkOAuthLocalCallback::Start` | méthode |
| `converse::NkOAuthRetourLocal::Repondre` | `converse::NkOAuthLocalCallback::Reply` | méthode |
| `converse::NkOAuthRetourLocal::Sonder` | `converse::NkOAuthLocalCallback::Probe` | méthode |
| `converse::NkOAuthRetourLocal::Traiter` | `converse::NkOAuthLocalCallback::Handle` | méthode |
| `converse::NkReglagesFournisseur::Distant` | `converse::NkProviderSettings::Remote` | méthode |
| `converse::NkSha256Flux::Ajouter` | `converse::NkSha256Stream::Add` | méthode |
| `converse::NkSha256Flux::Commencer` | `converse::NkSha256Stream::Start` | méthode |
| `converse::NkSha256Flux::Compresser` | `converse::NkSha256Stream::Compress` | méthode |
| `converse::NkSha256Flux::Finir` | `converse::NkSha256Stream::Finish` | méthode |
| `converse::NkSha256Flux::Tourner` | `converse::NkSha256Stream::Run` | méthode |
| `converse::NkSondeIA::EnCours` | `converse::NkAIProbe::InProgress` | méthode |
| `converse::NkSondeIA::Lancer` | `converse::NkAIProbe::Launch` | méthode |
| `converse::NkSondeIA::Oublier` | `converse::NkAIProbe::Forget` | méthode |
| `converse::NkSondeIA::Recolter` | `converse::NkAIProbe::Harvest` | méthode |
| `converse::NkSpecification::Affiner` | `converse::NkSpecification::Refine` | méthode |
| `converse::NkSpecification::Commence` | `converse::NkSpecification::StartsWith` | méthode |
| `converse::NkSpecification::CountExigences` | `converse::NkSpecification::CountRequirements` | méthode |
| `converse::NkSpecification::DepuisConversation` | `converse::NkSpecification::FromConversation` | méthode |
| `converse::NkSpecification::Ecrire` | `converse::NkSpecification::Write` | méthode |
| `converse::NkSpecification::Lire` | `converse::NkSpecification::Read` | méthode |
| `converse::NkSpecification::LireExigences` | `converse::NkSpecification::ReadRequirements` | méthode |
| `converse::NkSpecification::PourLeGenerateur` | `converse::NkSpecification::ForGenerator` | méthode |
| `converse::NkSpecification::Vide` | `converse::NkSpecification::IsEmpty` | méthode |
| `converse::NkTacheChatIA::Etat` | `converse::NkAIChatTask::State` | méthode |
| `converse::NkTacheChatIA::Lacher` | `converse::NkAIChatTask::Release` | méthode |
| `converse::NkTacheIA::Etat` | `converse::NkAITask::State` | méthode |
| `converse::NkTacheIA::Lacher` | `converse::NkAITask::Release` | méthode |
| `converse::NkTacheSondeIA::Lacher` | `converse::NkAIProbeTask::Release` | méthode |
| `converse::protocoles::Decodeur::Achever` | `converse::protocols::Decoder::Finalize` | méthode |
| `converse::protocoles::Decodeur::AjouterTexte` | `converse::protocols::Decoder::AddText` | méthode |
| `converse::protocoles::Decodeur::AppelPourIndice` | `converse::protocols::Decoder::CallForIndex` | méthode |
| `converse::protocoles::Decodeur::Ligne` | `converse::protocols::Decoder::Line` | méthode |
| `converse::protocoles::Decodeur::Pousser` | `converse::protocols::Decoder::Push` | méthode |
| `converse::protocoles::Decodeur::Terminer` | `converse::protocols::Decoder::Terminate` | méthode |
| `converse::antdetail::Connexion::commande` | `converse::antdetail::Connection::command` | champ |
| `converse::antdetail::Connexion::etat` | `converse::antdetail::Connection::state` | champ |
| `converse::antdetail::Connexion::fil` | `converse::antdetail::Connection::thread` | champ |
| `converse::antdetail::Connexion::verrou` | `converse::antdetail::Connection::lock` | champ |
| `converse::NkAppelOutil::nom` | `converse::NkToolCall::name` | champ |
| `converse::NkConverseBackendClaude::compte` | `converse::NkConverseBackendClaude::account` | champ |
| `converse::NkConverseBackendClaude::dernierCode` | `converse::NkConverseBackendClaude::lastCode` | champ |
| `converse::NkConverseBackendClaude::invitePath` | `converse::NkConverseBackendClaude::promptPath` | champ |
| `converse::NkConverseBackendClaude::modele` | `converse::NkConverseBackendClaude::model` | champ |
| `converse::NkConverseBackendClaude::nom` | `converse::NkConverseBackendClaude::name` | champ |
| `converse::NkConverseBackendClaude::sortiePath` | `converse::NkConverseBackendClaude::outputPath` | champ |
| `converse::NkConverseBackendOllama::delaiMs` | `converse::NkConverseBackendOllama::timeoutMs` | champ |
| `converse::NkConverseBackendOllama::dernierChargeNs` | `converse::NkConverseBackendOllama::lastLoadNs` | champ |
| `converse::NkConverseBackendOllama::dernierCode` | `converse::NkConverseBackendOllama::lastCode` | champ |
| `converse::NkConverseBackendOllama::dernierCorps` | `converse::NkConverseBackendOllama::lastBody` | champ |
| `converse::NkConverseBackendOllama::derniereGenNs` | `converse::NkConverseBackendOllama::lastGenNs` | champ |
| `converse::NkConverseBackendOllama::dernierMs` | `converse::NkConverseBackendOllama::lastMs` | champ |
| `converse::NkConverseBackendOllama::dernierRaisonnement` | `converse::NkConverseBackendOllama::lastReasoning` | champ |
| `converse::NkConverseBackendOllama::derniersJetons` | `converse::NkConverseBackendOllama::lastTokens` | champ |
| `converse::NkConverseBackendOllama::hote` | `converse::NkConverseBackendOllama::host` | champ |
| `converse::NkConverseBackendOllama::modele` | `converse::NkConverseBackendOllama::model` | champ |
| `converse::NkConverseBackendOllama::penser` | `converse::NkConverseBackendOllama::think` | champ |
| `converse::NkConverseBackendOutilCli::dernierCode` | `converse::NkConverseBackendCliTool::lastCode` | champ |
| `converse::NkConverseBackendProcessus::dernierCode` | `converse::NkConverseBackendProcess::lastCode` | champ |
| `converse::NkConverseBackendProcessus::gabarit` | `converse::NkConverseBackendProcess::commandTemplate` | champ |
| `converse::NkConverseBackendProcessus::invitePath` | `converse::NkConverseBackendProcess::promptPath` | champ |
| `converse::NkConverseBackendProcessus::nom` | `converse::NkConverseBackendProcess::name` | champ |
| `converse::NkConverseBackendProcessus::sortiePath` | `converse::NkConverseBackendProcess::outputPath` | champ |
| `converse::NkConverseConversation::mTours` | `converse::NkConverseConversation::mTurns` | champ |
| `converse::NkConverseConversation::sujet` | `converse::NkConverseConversation::subject` | champ |
| `converse::NkConverseModeleInfo::famille` | `converse::NkConverseModelInfo::family` | champ |
| `converse::NkConverseModeleInfo::nom` | `converse::NkConverseModelInfo::name` | champ |
| `converse::NkConverseModeleInfo::octets` | `converse::NkConverseModelInfo::bytes` | champ |
| `converse::NkConverseModeleInfo::outils` | `converse::NkConverseModelInfo::tools` | champ |
| `converse::NkConverseModeleInfo::parametres` | `converse::NkConverseModelInfo::parameters` | champ |
| `converse::NkConverseModeleInfo::pensee` | `converse::NkConverseModelInfo::thought` | champ |
| `converse::NkConverseModeleInfo::quantif` | `converse::NkConverseModelInfo::quant` | champ |
| `converse::NkConverseRequest::demande` | `converse::NkConverseRequest::request` | champ |
| `converse::NkConverseTour::qui` | `converse::NkConverseTurn::speaker` | champ |
| `converse::NkConverseTour::texte` | `converse::NkConverseTurn::text` | champ |
| `converse::NkDorsalLent::millisecondes` | `converse::NkSlowBackend::milliseconds` | champ |
| `converse::NkDorsalLent::reponse` | `converse::NkSlowBackend::response` | champ |
| `converse::NkEnteteIA::cle` | `converse::NkAIHeader::key` | champ |
| `converse::NkEnteteIA::valeur` | `converse::NkAIHeader::value` | champ |
| `converse::NkEnvoiAsync::mHorloge` | `converse::NkAsyncSend::mClock` | champ |
| `converse::NkEnvoiAsync::mSecondes` | `converse::NkAsyncSend::mSeconds` | champ |
| `converse::NkEnvoiAsync::mTache` | `converse::NkAsyncSend::mTask` | champ |
| `converse::NkEnvoiChatIA::mHorloge` | `converse::NkAIChatSend::mClock` | champ |
| `converse::NkEnvoiChatIA::mSecondes` | `converse::NkAIChatSend::mSeconds` | champ |
| `converse::NkEnvoiChatIA::mTache` | `converse::NkAIChatSend::mTask` | champ |
| `converse::NkFauxServeurIA::aere` | `converse::NkFakeAIServer::pretty` | champ |
| `converse::NkFauxServeurIA::cleAttendue` | `converse::NkFakeAIServer::expectedKey` | champ |
| `converse::NkFauxServeurIA::exigerVersion` | `converse::NkFakeAIServer::requireVersion` | champ |
| `converse::NkFauxServeurIA::mChemins` | `converse::NkFakeAIServer::mPaths` | champ |
| `converse::NkFauxServeurIA::mCorps` | `converse::NkFakeAIServer::mBody` | champ |
| `converse::NkFauxServeurIA::mEcoute` | `converse::NkFakeAIServer::mListener` | champ |
| `converse::NkFauxServeurIA::mEntetes` | `converse::NkFakeAIServer::mHeaders` | champ |
| `converse::NkFauxServeurIA::mFil` | `converse::NkFakeAIServer::mThread` | champ |
| `converse::NkFauxServeurIA::mNumeroAppel` | `converse::NkFakeAIServer::mCallNumber` | champ |
| `converse::NkFauxServeurIA::Modele::limite` | `converse::NkFakeAIServer::Model::limit` | champ |
| `converse::NkFauxServeurIA::Modele::nom` | `converse::NkFakeAIServer::Model::name` | champ |
| `converse::NkFauxServeurIA::Modele::outils` | `converse::NkFakeAIServer::Model::tools` | champ |
| `converse::NkFauxServeurIA::Modele::parametres` | `converse::NkFakeAIServer::Model::parameters` | champ |
| `converse::NkFauxServeurIA::Modele::quantif` | `converse::NkFakeAIServer::Model::quant` | champ |
| `converse::NkFauxServeurIA::modeles` | `converse::NkFakeAIServer::models` | champ |
| `converse::NkFauxServeurIA::mTours` | `converse::NkFakeAIServer::mTurns` | champ |
| `converse::NkFauxServeurIA::mVerrou` | `converse::NkFakeAIServer::mLock` | champ |
| `converse::NkFauxServeurIA::Tour::appels` | `converse::NkFakeAIServer::Turn::calls` | champ |
| `converse::NkFauxServeurIA::Tour::morceaux` | `converse::NkFakeAIServer::Turn::chunks` | champ |
| `converse::NkFauxServeurIA::Tour::refus` | `converse::NkFakeAIServer::Turn::refusal` | champ |
| `converse::NkIaBilanMigration::gardees` | `converse::NkAIMigrationReport::kept` | champ |
| `converse::NkIaBilanMigration::migrees` | `converse::NkAIMigrationReport::migrated` | champ |
| `converse::NkIaBilanMigration::refusee` | `converse::NkAIMigrationReport::refused` | champ |
| `converse::NkIaBilanMigration::trouvees` | `converse::NkAIMigrationReport::found` | champ |
| `converse::NkIaCandidatLocal::adresse` | `converse::NkAILocalCandidate::address` | champ |
| `converse::NkIaCandidatLocal::chemin` | `converse::NkAILocalCandidate::path` | champ |
| `converse::NkIaCandidatLocal::nom` | `converse::NkAILocalCandidate::name` | champ |
| `converse::NkIaCandidatLocal::protocole` | `converse::NkAILocalCandidate::protocol` | champ |
| `converse::NkIaCoffre::ecrire` | `converse::NkAIVault::write` | champ |
| `converse::NkIaCoffre::effacer` | `converse::NkAIVault::clear` | champ |
| `converse::NkIaCoffre::lire` | `converse::NkAIVault::read` | champ |
| `converse::NkIaDemandeService::contexte` | `converse::NkAIServiceRequest::context` | champ |
| `converse::NkIaDemandeService::modele` | `converse::NkAIServiceRequest::model` | champ |
| `converse::NkIaDossierMagasin::chemin` | `converse::NkAIStoreFolder::path` | champ |
| `converse::NkIaDossierMagasin::existe` | `converse::NkAIStoreFolder::exists` | champ |
| `converse::NkIaFichierModele::chemin` | `converse::NkAIModelFile::path` | champ |
| `converse::NkIaFichierModele::empreinte` | `converse::NkAIModelFile::hash` | champ |
| `converse::NkIaFichierModele::resolu` | `converse::NkAIModelFile::resolved` | champ |
| `converse::NkIaFichierModele::taille` | `converse::NkAIModelFile::size` | champ |
| `converse::NkIaMessageService::contenu` | `converse::NkAIServiceMessage::content` | champ |
| `converse::NkIaModele::capacites` | `converse::NkAIModel::capabilities` | champ |
| `converse::NkIaModele::complet` | `converse::NkAIModel::full` | champ |
| `converse::NkIaModele::contexte` | `converse::NkAIModel::context` | champ |
| `converse::NkIaModele::etiquette` | `converse::NkAIModel::label` | champ |
| `converse::NkIaModele::fichiers` | `converse::NkAIModel::files` | champ |
| `converse::NkIaModele::magasin` | `converse::NkAIModel::store` | champ |
| `converse::NkIaModele::manifeste` | `converse::NkAIModel::manifest` | champ |
| `converse::NkIaModele::moteur` | `converse::NkAIModel::engine` | champ |
| `converse::NkIaModele::motif` | `converse::NkAIModel::pattern` | champ |
| `converse::NkIaModele::nom` | `converse::NkAIModel::name` | champ |
| `converse::NkIaModele::priorite` | `converse::NkAIModel::priority` | champ |
| `converse::NkIaMoteurCommande::gabarit` | `converse::NkAICommandEngine::commandTemplate` | champ |
| `converse::NkIaMoteurCommande::moteur` | `converse::NkAICommandEngine::engine` | champ |
| `converse::NkIaMoteurEssai::appels` | `converse::NkAITestEngine::calls` | champ |
| `converse::NkIaMoteurOllama::adresse` | `converse::NkAIOllamaEngine::address` | champ |
| `converse::NkIaProcessusResident::mDebut` | `converse::NkAIResidentProcess::mStart` | champ |
| `converse::NkIaProcessusResident::mEntree` | `converse::NkAIResidentProcess::mInput` | champ |
| `converse::NkIaProcessusResident::mFin` | `converse::NkAIResidentProcess::mEnd` | champ |
| `converse::NkIaProcessusResident::mLigne` | `converse::NkAIResidentProcess::mLine` | champ |
| `converse::NkIaProcessusResident::mProcessus` | `converse::NkAIResidentProcess::mProcess` | champ |
| `converse::NkIaProcessusResident::mSortie` | `converse::NkAIResidentProcess::mOutput` | champ |
| `converse::NkIaProcessusResident::mTampon` | `converse::NkAIResidentProcess::mBuffer` | champ |
| `converse::NkIaService::Connexion::fil` | `converse::NkAIService::Connection::thread` | champ |
| `converse::NkIaService::Connexion::fini` | `converse::NkAIService::Connection::finished` | champ |
| `converse::NkIaService::ecrireFichier` | `converse::NkAIService::writeFile` | champ |
| `converse::NkIaService::mArretDemande` | `converse::NkAIService::mStopRequested` | champ |
| `converse::NkIaService::mCalcul` | `converse::NkAIService::mComputeLock` | champ |
| `converse::NkIaService::mConnexions` | `converse::NkAIService::mConnections` | champ |
| `converse::NkIaService::mEcoute` | `converse::NkAIService::mListener` | champ |
| `converse::NkIaService::mFil` | `converse::NkAIService::mThread` | champ |
| `converse::NkIaService::moteurs` | `converse::NkAIService::engines` | champ |
| `converse::NkIConverseBackend::mDerniereInvite` | `converse::NkIConverseBackend::mLastPrompt` | champ |
| `converse::NkJsonDoc::mErreur` | `converse::NkJsonDoc::mError` | champ |
| `converse::NkJsonDoc::mRacine` | `converse::NkJsonDoc::mRoot` | champ |
| `converse::NkJsonDoc::Noeud::cles` | `converse::NkJsonDoc::Node::keys` | champ |
| `converse::NkJsonDoc::Noeud::enfants` | `converse::NkJsonDoc::Node::children` | champ |
| `converse::NkJsonDoc::Noeud::genre` | `converse::NkJsonDoc::Node::kind` | champ |
| `converse::NkJsonDoc::Noeud::texte` | `converse::NkJsonDoc::Node::text` | champ |
| `converse::NkMcpClient::cible` | `converse::NkMcpClient::target` | champ |
| `converse::NkMcpClient::delaiMs` | `converse::NkMcpClient::timeoutMs` | champ |
| `converse::NkMcpClient::EnteteOutil::chemin` | `converse::NkMcpClient::ToolHeader::path` | champ |
| `converse::NkMcpClient::EnteteOutil::entete` | `converse::NkMcpClient::ToolHeader::header` | champ |
| `converse::NkMcpClient::EnteteOutil::outil` | `converse::NkMcpClient::ToolHeader::tool` | champ |
| `converse::NkMcpClient::ereConnue` | `converse::NkMcpClient::eraKnown` | champ |
| `converse::NkMcpClient::erreur` | `converse::NkMcpClient::error` | champ |
| `converse::NkMcpClient::jeton` | `converse::NkMcpClient::token` | champ |
| `converse::NkMcpClient::mEntetesOutils` | `converse::NkMcpClient::mToolHeaders` | champ |
| `converse::NkMcpClient::moderne` | `converse::NkMcpClient::modern` | champ |
| `converse::NkMcpOutil::nom` | `converse::NkMcpTool::name` | champ |
| `converse::NkMcpRessource::nom` | `converse::NkMcpResource::name` | champ |
| `converse::NkMessageIA::appels` | `converse::NkAIMessage::calls` | champ |
| `converse::NkMessageIA::idAppel` | `converse::NkAIMessage::callId` | champ |
| `converse::NkMessageIA::nomOutil` | `converse::NkAIMessage::toolName` | champ |
| `converse::NkMessageIA::texte` | `converse::NkAIMessage::text` | champ |
| `converse::NkOAuthRetourLocal::Client::brut` | `converse::NkOAuthLocalCallback::Client::raw` | champ |
| `converse::NkOAuthRetourLocal::Client::horloge` | `converse::NkOAuthLocalCallback::Client::clock` | champ |
| `converse::NkOAuthRetourLocal::mChemin` | `converse::NkOAuthLocalCallback::mPath` | champ |
| `converse::NkOAuthRetourLocal::mEcoute` | `converse::NkOAuthLocalCallback::mListener` | champ |
| `converse::NkOAuthRetourLocal::mEtat` | `converse::NkOAuthLocalCallback::mState` | champ |
| `converse::NkOutilCli::connexion` | `converse::NkCliTool::connection` | champ |
| `converse::NkOutilCli::nom` | `converse::NkCliTool::name` | champ |
| `converse::NkOutilIA::nom` | `converse::NkAITool::name` | champ |
| `converse::NkReglagesFournisseur::adresse` | `converse::NkProviderSettings::address` | champ |
| `converse::NkReglagesFournisseur::compte` | `converse::NkProviderSettings::account` | champ |
| `converse::NkReglagesFournisseur::contexte` | `converse::NkProviderSettings::context` | champ |
| `converse::NkReglagesFournisseur::couchesCarte` | `converse::NkProviderSettings::gpuLayers` | champ |
| `converse::NkReglagesFournisseur::genre` | `converse::NkProviderSettings::kind` | champ |
| `converse::NkReglagesFournisseur::jetonBearer` | `converse::NkProviderSettings::bearerToken` | champ |
| `converse::NkReglagesFournisseur::modele` | `converse::NkProviderSettings::model` | champ |
| `converse::NkReglagesFournisseur::nom` | `converse::NkProviderSettings::name` | champ |
| `converse::NkReglagesFournisseur::outils` | `converse::NkProviderSettings::tools` | champ |
| `converse::NkReglagesFournisseur::sortieMax` | `converse::NkProviderSettings::maxOutput` | champ |
| `converse::NkReponseIA::appels` | `converse::NkAIResponse::calls` | champ |
| `converse::NkReponseIA::corpsEnvoye` | `converse::NkAIResponse::sentBody` | champ |
| `converse::NkReponseIA::erreur` | `converse::NkAIResponse::error` | champ |
| `converse::NkReponseIA::finRaison` | `converse::NkAIResponse::finishReason` | champ |
| `converse::NkReponseIA::jetonsEntree` | `converse::NkAIResponse::inputTokens` | champ |
| `converse::NkReponseIA::jetonsSortie` | `converse::NkAIResponse::outputTokens` | champ |
| `converse::NkReponseIA::statut` | `converse::NkAIResponse::status` | champ |
| `converse::NkReponseIA::texte` | `converse::NkAIResponse::text` | champ |
| `converse::NkRequeteHttpIA::corps` | `converse::NkAIHttpRequest::body` | champ |
| `converse::NkRequeteHttpIA::delaiMs` | `converse::NkAIHttpRequest::timeoutMs` | champ |
| `converse::NkRequeteHttpIA::entetes` | `converse::NkAIHttpRequest::headers` | champ |
| `converse::NkRequeteIA::outils` | `converse::NkAIRequest::tools` | champ |
| `converse::NkRequeteIA::outilsNatifs` | `converse::NkAIRequest::nativeTools` | champ |
| `converse::NkResultatHttpIA::annule` | `converse::NkAIHttpResult::cancelled` | champ |
| `converse::NkResultatHttpIA::corps` | `converse::NkAIHttpResult::body` | champ |
| `converse::NkResultatHttpIA::entetesReponse` | `converse::NkAIHttpResult::responseHeaders` | champ |
| `converse::NkResultatHttpIA::erreur` | `converse::NkAIHttpResult::error` | champ |
| `converse::NkResultatHttpIA::statut` | `converse::NkAIHttpResult::status` | champ |
| `converse::NkSha256Flux::bloc` | `converse::NkSha256Stream::block` | champ |
| `converse::NkSha256Flux::rempli` | `converse::NkSha256Stream::filled` | champ |
| `converse::NkSha256Flux::rondes` | `converse::NkSha256Stream::rounds` | champ |
| `converse::NkSondeIA::mTache` | `converse::NkAIProbe::mTask` | champ |
| `converse::NkSpecification::exigences` | `converse::NkSpecification::requirements` | champ |
| `converse::NkSpecification::nom` | `converse::NkSpecification::name` | champ |
| `converse::NkSpecification::titre` | `converse::NkSpecification::title` | champ |
| `converse::NkSpecification::tours` | `converse::NkSpecification::turns` | champ |
| `converse::NkTacheChatIA::annule` | `converse::NkAIChatTask::cancelled` | champ |
| `converse::NkTacheChatIA::cle` | `converse::NkAIChatTask::key` | champ |
| `converse::NkTacheChatIA::etat` | `converse::NkAIChatTask::state` | champ |
| `converse::NkTacheChatIA::morceaux` | `converse::NkAIChatTask::chunks` | champ |
| `converse::NkTacheChatIA::reglages` | `converse::NkAIChatTask::settings` | champ |
| `converse::NkTacheChatIA::reponse` | `converse::NkAIChatTask::response` | champ |
| `converse::NkTacheChatIA::requete` | `converse::NkAIChatTask::request` | champ |
| `converse::NkTacheChatIA::texte` | `converse::NkAIChatTask::text` | champ |
| `converse::NkTacheChatIA::verrou` | `converse::NkAIChatTask::lock` | champ |
| `converse::NkTacheIA::annule` | `converse::NkAITask::cancelled` | champ |
| `converse::NkTacheIA::dorsal` | `converse::NkAITask::backend` | champ |
| `converse::NkTacheIA::erreur` | `converse::NkAITask::error` | champ |
| `converse::NkTacheIA::etat` | `converse::NkAITask::state` | champ |
| `converse::NkTacheIA::invite` | `converse::NkAITask::prompt` | champ |
| `converse::NkTacheIA::sortie` | `converse::NkAITask::output` | champ |
| `converse::NkTacheSondeIA::cle` | `converse::NkAIProbeTask::key` | champ |
| `converse::NkTacheSondeIA::fini` | `converse::NkAIProbeTask::finished` | champ |
| `converse::NkTacheSondeIA::modeles` | `converse::NkAIProbeTask::models` | champ |
| `converse::NkTacheSondeIA::reglages` | `converse::NkAIProbeTask::settings` | champ |
| `converse::NkTacheSondeIA::tester` | `converse::NkAIProbeTask::test` | champ |
| `converse::outilsdetail::Etat::accordes` | `converse::toolsdetail::State::granted` | champ |
| `converse::outilsdetail::Etat::lancements` | `converse::toolsdetail::State::launches` | champ |
| `converse::outilsdetail::Etat::nAccordes` | `converse::toolsdetail::State::nGranted` | champ |
| `converse::outilsdetail::Etat::nRemplaces` | `converse::toolsdetail::State::nReplaced` | champ |
| `converse::outilsdetail::Etat::remplacesId` | `converse::toolsdetail::State::replacedId` | champ |
| `converse::outilsdetail::Etat::remplacesPar` | `converse::toolsdetail::State::replacedBy` | champ |
| `converse::protocoles::Decodeur::appels` | `converse::protocols::Decoder::calls` | champ |
| `converse::protocoles::Decodeur::erreur` | `converse::protocols::Decoder::error` | champ |
| `converse::protocoles::Decodeur::fini` | `converse::protocols::Decoder::finished` | champ |
| `converse::protocoles::Decodeur::finRaison` | `converse::protocols::Decoder::finishReason` | champ |
| `converse::protocoles::Decodeur::genre` | `converse::protocols::Decoder::kind` | champ |
| `converse::protocoles::Decodeur::jetonsEntree` | `converse::protocols::Decoder::inputTokens` | champ |
| `converse::protocoles::Decodeur::jetonsSortie` | `converse::protocols::Decoder::outputTokens` | champ |
| `converse::protocoles::Decodeur::lignes` | `converse::protocols::Decoder::lines` | champ |
| `converse::protocoles::Decodeur::reste` | `converse::protocols::Decoder::remaining` | champ |
| `converse::protocoles::Decodeur::surTexte` | `converse::protocols::Decoder::onText` | champ |
| `converse::protocoles::Decodeur::texte` | `converse::protocols::Decoder::text` | champ |
| `converse::mcpdetail::kAncienne` | `converse::mcpdetail::kOld` | variable |
| `converse::mcpdetail::kModerne` | `converse::mcpdetail::kModern` | variable |
| `converse::NK_IA_SERVICE_PORT` | `converse::NK_AI_SERVICE_PORT` | variable |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/System/NKConverse/src/NKConverse/NkConverseChatFlux.h` | `Kernel/System/NKConverse/src/NKConverse/NkConverseChatStream.h` |
| `Kernel/System/NKConverse/src/NKConverse/NkConverseEmpreinte.h` | `Kernel/System/NKConverse/src/NKConverse/NkConverseFingerprint.h` |
| `Kernel/System/NKConverse/src/NKConverse/NkConverseFauxServeur.h` | `Kernel/System/NKConverse/src/NKConverse/NkConverseFakeServer.h` |
| `Kernel/System/NKConverse/src/NKConverse/NkConverseFournisseurs.h` | `Kernel/System/NKConverse/src/NKConverse/NkConverseProviders.h` |
| `Kernel/System/NKConverse/src/NKConverse/NkConverseLocaux.h` | `Kernel/System/NKConverse/src/NKConverse/NkConverseLocalServers.h` |
| `Kernel/System/NKConverse/src/NKConverse/NkConverseMagasin.h` | `Kernel/System/NKConverse/src/NKConverse/NkConverseStore.h` |
| `Kernel/System/NKConverse/src/NKConverse/NkConverseModeles.h` | `Kernel/System/NKConverse/src/NKConverse/NkConverseModels.h` |
| `Kernel/System/NKConverse/src/NKConverse/NkConverseOutilsCli.h` | `Kernel/System/NKConverse/src/NKConverse/NkConverseCliTools.h` |
| `Kernel/System/NKConverse/src/NKConverse/NkConverseRetourLocal.h` | `Kernel/System/NKConverse/src/NKConverse/NkConverseLocalCallback.h` |
