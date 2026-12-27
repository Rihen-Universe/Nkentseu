---
titre: Migrating NKConverse: former and new names
resume: The former names of NKConverse and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkconverse
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `converse::locauxdetail` | `converse::localdetail` | namespace |
| `converse::magasindetail` | `converse::storedetail` | namespace |
| `converse::modelesdetail` | `converse::modelsdetail` | namespace |
| `converse::outilsdetail` | `converse::toolsdetail` | namespace |
| `converse::protocoles` | `converse::protocols` | namespace |
| `converse::retourdetail` | `converse::callbackdetail` | namespace |
| `converse::NkConverseBackendConserve` | `converse::NkConverseBackendCanned` | class |
| `converse::NkConverseBackendFichier` | `converse::NkConverseBackendFile` | class |
| `converse::NkConverseBackendOutilCli` | `converse::NkConverseBackendCliTool` | class |
| `converse::NkConverseBackendProcessus` | `converse::NkConverseBackendProcess` | class |
| `converse::NkDorsalLent` | `converse::NkSlowBackend` | class |
| `converse::NkEnvoiAsync` | `converse::NkAsyncSend` | class |
| `converse::NkEnvoiChatIA` | `converse::NkAIChatSend` | class |
| `converse::NkFauxServeurIA` | `converse::NkFakeAIServer` | class |
| `converse::NkIaMoteur` | `converse::NkAIEngine` | class |
| `converse::NkIaMoteurCommande` | `converse::NkAICommandEngine` | class |
| `converse::NkIaMoteurEssai` | `converse::NkAITestEngine` | class |
| `converse::NkIaMoteurOllama` | `converse::NkAIOllamaEngine` | class |
| `converse::NkIaProcessusResident` | `converse::NkAIResidentProcess` | class |
| `converse::NkIaService` | `converse::NkAIService` | class |
| `converse::NkOAuthRetourLocal` | `converse::NkOAuthLocalCallback` | class |
| `converse::NkSondeIA` | `converse::NkAIProbe` | class |
| `converse::antdetail::Connexion` | `converse::antdetail::Connection` | struct |
| `converse::NkAppelOutil` | `converse::NkToolCall` | struct |
| `converse::NkConverseModeleInfo` | `converse::NkConverseModelInfo` | struct |
| `converse::NkConverseTour` | `converse::NkConverseTurn` | struct |
| `converse::NkEnteteIA` | `converse::NkAIHeader` | struct |
| `converse::NkFauxServeurIA::Modele` | `converse::NkFakeAIServer::Model` | struct |
| `converse::NkFauxServeurIA::Tour` | `converse::NkFakeAIServer::Turn` | struct |
| `converse::NkIaBilanMigration` | `converse::NkAIMigrationReport` | struct |
| `converse::NkIaCandidatLocal` | `converse::NkAILocalCandidate` | struct |
| `converse::NkIaCoffre` | `converse::NkAIVault` | struct |
| `converse::NkIaDemandeService` | `converse::NkAIServiceRequest` | struct |
| `converse::NkIaDossierMagasin` | `converse::NkAIStoreFolder` | struct |
| `converse::NkIaFichierModele` | `converse::NkAIModelFile` | struct |
| `converse::NkIaMessageService` | `converse::NkAIServiceMessage` | struct |
| `converse::NkIaModele` | `converse::NkAIModel` | struct |
| `converse::NkIaService::Connexion` | `converse::NkAIService::Connection` | struct |
| `converse::NkJsonDoc::Noeud` | `converse::NkJsonDoc::Node` | struct |
| `converse::NkMcpClient::EnteteOutil` | `converse::NkMcpClient::ToolHeader` | struct |
| `converse::NkMcpOutil` | `converse::NkMcpTool` | struct |
| `converse::NkMcpRessource` | `converse::NkMcpResource` | struct |
| `converse::NkMessageIA` | `converse::NkAIMessage` | struct |
| `converse::NkOutilCli` | `converse::NkCliTool` | struct |
| `converse::NkOutilIA` | `converse::NkAITool` | struct |
| `converse::NkReglagesFournisseur` | `converse::NkProviderSettings` | struct |
| `converse::NkReponseIA` | `converse::NkAIResponse` | struct |
| `converse::NkRequeteHttpIA` | `converse::NkAIHttpRequest` | struct |
| `converse::NkRequeteIA` | `converse::NkAIRequest` | struct |
| `converse::NkResultatHttpIA` | `converse::NkAIHttpResult` | struct |
| `converse::NkSha256Flux` | `converse::NkSha256Stream` | struct |
| `converse::NkTacheChatIA` | `converse::NkAIChatTask` | struct |
| `converse::NkTacheIA` | `converse::NkAITask` | struct |
| `converse::NkTacheSondeIA` | `converse::NkAIProbeTask` | struct |
| `converse::outilsdetail::Etat` | `converse::toolsdetail::State` | struct |
| `converse::protocoles::Decodeur` | `converse::protocols::Decoder` | struct |
| `converse::NkClaudeEtat` | `converse::NkClaudeState` | enum |
| `converse::NkDiagIA` | `converse::NkAIDiagnosis` | enum |
| `converse::NkEtatChatIA` | `converse::NkAIChatState` | enum |
| `converse::NkEtatTache` | `converse::NkTaskState` | enum |
| `converse::NkGenreFournisseur` | `converse::NkProviderKind` | enum |
| `converse::NkIaSourceMagasin` | `converse::NkAIStoreSource` | enum |
| `converse::NkJsonDoc::Genre` | `converse::NkJsonDoc::Kind` | enum |
| `converse::NkModeOutils` | `converse::NkToolMode` | enum |
| `converse::NkOAuthEtatAppareil` | `converse::NkOAuthDeviceState` | enum |
| `converse::NkQui` | `converse::NkSpeaker` | enum |
| `converse::NkRoleIA` | `converse::NkAIRole` | enum |
| `converse::NkFluxHttpIA` | `converse::NkAIHttpStream` | type alias |
| `converse::NkIaSurMorceau` | `converse::NkAIOnChunk` | type alias |
| `converse::NkLanceurEntree` | `converse::NkLauncherEntry` | type alias |
| `converse::NkClaudeEtat::CliAbsent` | `converse::NkClaudeState::NK_ClaudeState_No_Cli` | enum value |
| `converse::NkClaudeEtat::NonConnecte` | `converse::NkClaudeState::NK_ClaudeState_Not_Connected` | enum value |
| `converse::NkClaudeEtat::Pret` | `converse::NkClaudeState::NK_ClaudeState_Ready` | enum value |
| `converse::NkDiagIA::NK_ANNULE` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Cancelled` | enum value |
| `converse::NkDiagIA::NK_CLE_ABSENTE` | `converse::NkAIDiagnosis::NK_AIDiagnosis_No_Key` | enum value |
| `converse::NkDiagIA::NK_CLE_REFUSEE` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Key_Refused` | enum value |
| `converse::NkDiagIA::NK_DELAI` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Timeout` | enum value |
| `converse::NkDiagIA::NK_ERREUR` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Error` | enum value |
| `converse::NkDiagIA::NK_ILLISIBLE` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Unreadable` | enum value |
| `converse::NkDiagIA::NK_MODELE_ABSENT` | `converse::NkAIDiagnosis::NK_AIDiagnosis_No_Model` | enum value |
| `converse::NkDiagIA::NK_OK` | `converse::NkAIDiagnosis::NK_AIDiagnosis_OK` | enum value |
| `converse::NkDiagIA::NK_OUTILS_REFUSES` | `converse::NkAIDiagnosis::NK_AIDiagnosis_Tools_Refused` | enum value |
| `converse::NkDiagIA::NK_SERVEUR_ABSENT` | `converse::NkAIDiagnosis::NK_AIDiagnosis_No_Server` | enum value |
| `converse::NkDiagIA::NK_TRANSPORT_ABSENT` | `converse::NkAIDiagnosis::NK_AIDiagnosis_No_Transport` | enum value |
| `converse::NkEtatChatIA::NK_ANNULE` | `converse::NkAIChatState::NK_AIChatState_Cancelled` | enum value |
| `converse::NkEtatChatIA::NK_EN_COURS` | `converse::NkAIChatState::NK_AIChatState_In_Progress` | enum value |
| `converse::NkEtatChatIA::NK_FINI` | `converse::NkAIChatState::NK_AIChatState_Finished` | enum value |
| `converse::NkEtatTache::Annulee` | `converse::NkTaskState::NK_TaskState_Cancelled` | enum value |
| `converse::NkEtatTache::Echouee` | `converse::NkTaskState::NK_TaskState_Failed` | enum value |
| `converse::NkEtatTache::EnCours` | `converse::NkTaskState::NK_TaskState_In_Progress` | enum value |
| `converse::NkEtatTache::Finie` | `converse::NkTaskState::NK_TaskState_Finished` | enum value |
| `converse::NkGenreFournisseur::NK_ANTHROPIC` | `converse::NkProviderKind::NK_ProviderKind_Anthropic` | enum value |
| `converse::NkGenreFournisseur::NK_CLAUDE_CLI` | `converse::NkProviderKind::NK_ProviderKind_Claude_Cli` | enum value |
| `converse::NkGenreFournisseur::NK_COUNT` | `converse::NkProviderKind::NK_ProviderKind_Count` | enum value |
| `converse::NkGenreFournisseur::NK_OLLAMA` | `converse::NkProviderKind::NK_ProviderKind_Ollama` | enum value |
| `converse::NkGenreFournisseur::NK_OPENAI` | `converse::NkProviderKind::NK_ProviderKind_OpenAI` | enum value |
| `converse::NkGenreFournisseur::NK_PROCESSUS` | `converse::NkProviderKind::NK_ProviderKind_Process` | enum value |
| `converse::NkIaSourceMagasin::NK_OLLAMA` | `converse::NkAIStoreSource::NK_AIStoreSource_Ollama` | enum value |
| `converse::NkIaSourceMagasin::NK_PLUS` | `converse::NkAIStoreSource::NK_AIStoreSource_Extra` | enum value |
| `converse::NkIaSourceMagasin::NK_PORTABLE` | `converse::NkAIStoreSource::NK_AIStoreSource_Portable` | enum value |
| `converse::NkIaSourceMagasin::NK_UTILISATEUR` | `converse::NkAIStoreSource::NK_AIStoreSource_User` | enum value |
| `converse::NkJsonDoc::Genre::BOOLEEN` | `converse::NkJsonDoc::Kind::NK_JsonDoc_Boolean` | enum value |
| `converse::NkJsonDoc::Genre::NOMBRE` | `converse::NkJsonDoc::Kind::NK_JsonDoc_Number` | enum value |
| `converse::NkJsonDoc::Genre::NUL` | `converse::NkJsonDoc::Kind::NK_JsonDoc_Null` | enum value |
| `converse::NkJsonDoc::Genre::OBJET` | `converse::NkJsonDoc::Kind::NK_JsonDoc_Object` | enum value |
| `converse::NkJsonDoc::Genre::TABLEAU` | `converse::NkJsonDoc::Kind::NK_JsonDoc_Array` | enum value |
| `converse::NkJsonDoc::Genre::TEXTE` | `converse::NkJsonDoc::Kind::NK_JsonDoc_String` | enum value |
| `converse::NkModeOutils::NK_AUTO` | `converse::NkToolMode::NK_ToolMode_Auto` | enum value |
| `converse::NkModeOutils::NK_NATIFS` | `converse::NkToolMode::NK_ToolMode_Native` | enum value |
| `converse::NkModeOutils::NK_TEXTE` | `converse::NkToolMode::NK_ToolMode_Text` | enum value |
| `converse::NkOAuthEtatAppareil::NK_ATTENTE` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Pending` | enum value |
| `converse::NkOAuthEtatAppareil::NK_ERREUR` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Error` | enum value |
| `converse::NkOAuthEtatAppareil::NK_EXPIRE` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Expired` | enum value |
| `converse::NkOAuthEtatAppareil::NK_PRET` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Ready` | enum value |
| `converse::NkOAuthEtatAppareil::NK_RALENTIR` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Slow_Down` | enum value |
| `converse::NkOAuthEtatAppareil::NK_REFUSE` | `converse::NkOAuthDeviceState::NK_OAuthDeviceState_Refused` | enum value |
| `converse::NkQui::Count` | `converse::NkSpeaker::NK_Speaker_Count` | enum value |
| `converse::NkQui::IA` | `converse::NkSpeaker::NK_Speaker_AI` | enum value |
| `converse::NkQui::Moi` | `converse::NkSpeaker::NK_Speaker_Me` | enum value |
| `converse::NkRoleIA::NK_ASSISTANT` | `converse::NkAIRole::NK_AIRole_Assistant` | enum value |
| `converse::NkRoleIA::NK_OUTIL` | `converse::NkAIRole::NK_AIRole_Tool` | enum value |
| `converse::NkRoleIA::NK_SYSTEME` | `converse::NkAIRole::NK_AIRole_System` | enum value |
| `converse::NkRoleIA::NK_UTILISATEUR` | `converse::NkAIRole::NK_AIRole_User` | enum value |
| `converse::antdetail::Blanc` | `converse::antdetail::IsBlank` | function |
| `converse::antdetail::CommeUnJeton` | `converse::antdetail::LooksLikeToken` | function |
| `converse::antdetail::Effacer` | `converse::antdetail::Clear` | function |
| `converse::antdetail::Montrable` | `converse::antdetail::Showable` | function |
| `converse::antdetail::PremiereLigne` | `converse::antdetail::FirstLine` | function |
| `converse::antdetail::Resoudre` | `converse::antdetail::Resolve` | function |
| `converse::locauxdetail::EstLocale` | `converse::localdetail::IsLocal` | function |
| `converse::locauxdetail::Nombre` | `converse::localdetail::Number` | function |
| `converse::magasindetail::Ajouter` | `converse::storedetail::Add` | function |
| `converse::magasindetail::Blanc` | `converse::storedetail::IsBlank` | function |
| `converse::magasindetail::Cle` | `converse::storedetail::Key` | function |
| `converse::magasindetail::Deja` | `converse::storedetail::AlreadyListed` | function |
| `converse::magasindetail::DernierMorceau` | `converse::storedetail::LastChunk` | function |
| `converse::magasindetail::Entier` | `converse::storedetail::FormatInteger` | function |
| `converse::magasindetail::Joindre` | `converse::storedetail::Join` | function |
| `converse::magasindetail::Lignes` | `converse::storedetail::Lines` | function |
| `converse::magasindetail::LireEntier` | `converse::storedetail::ParseInteger` | function |
| `converse::magasindetail::LireNosManifestes` | `converse::storedetail::ReadOurManifests` | function |
| `converse::magasindetail::LireOllama` | `converse::storedetail::ReadOllama` | function |
| `converse::magasindetail::NomSur` | `converse::storedetail::IsSafeName` | function |
| `converse::magasindetail::Ranger` | `converse::storedetail::Store` | function |
| `converse::magasindetail::Resoudre` | `converse::storedetail::Resolve` | function |
| `converse::magasindetail::Rogner` | `converse::storedetail::Trim` | function |
| `converse::mcpdetail::EntetesParametres` | `converse::mcpdetail::ParameterHeaders` | function |
| `converse::mcpdetail::ErreurModerne` | `converse::mcpdetail::ModernError` | function |
| `converse::mcpdetail::JetonHttp` | `converse::mcpdetail::HttpToken` | function |
| `converse::mcpdetail::LireReponse` | `converse::mcpdetail::ReadResponse` | function |
| `converse::mcpdetail::Nombre` | `converse::mcpdetail::Number` | function |
| `converse::mcpdetail::ValeurEntete` | `converse::mcpdetail::HeaderValue` | function |
| `converse::modelesdetail::Capturer` | `converse::modelsdetail::Capture` | function |
| `converse::modelesdetail::Champ` | `converse::modelsdetail::Field` | function |
| `converse::modelesdetail::Compacter` | `converse::modelsdetail::Compact` | function |
| `converse::modelesdetail::Nombre` | `converse::modelsdetail::Number` | function |
| `converse::NkAdresseParDefaut` | `converse::NkDefaultAddress` | function |
| `converse::NkAntConnexion` | `converse::NkAntConnection` | function |
| `converse::NkAntConnexionSonder` | `converse::NkAntProbeConnection` | function |
| `converse::NkAntJeton` | `converse::NkAntToken` | function |
| `converse::NkClaudeAvertissement` | `converse::NkClaudeWarning` | function |
| `converse::NkClaudeCompteConnecte` | `converse::NkClaudeConnectedAccount` | function |
| `converse::NkClaudeCompteDir` | `converse::NkClaudeAccountDir` | function |
| `converse::NkClaudeComptes` | `converse::NkClaudeAccounts` | function |
| `converse::NkClaudeComptesRacine` | `converse::NkClaudeAccountsRoot` | function |
| `converse::NkClaudeExeNatif` | `converse::NkClaudeNativeExe` | function |
| `converse::NkConverseBase64Fichier` | `converse::NkConverseBase64File` | function |
| `converse::NkConverseClaudeModeles` | `converse::NkConverseClaudeModels` | function |
| `converse::NkConverseDecrireModele` | `converse::NkConverseDescribeModel` | function |
| `converse::NkConverseLanceurApp` | `converse::NkConverseAppLauncher` | function |
| `converse::NkConverseOllamaCharge` | `converse::NkConverseOllamaLoaded` | function |
| `converse::NkConverseOllamaModeles` | `converse::NkConverseOllamaModels` | function |
| `converse::NkConversePoserLanceur` | `converse::NkConverseSetLauncher` | function |
| `converse::NkDesechapper` | `converse::NkUnescape` | function |
| `converse::NkDiagIANom` | `converse::NkAIDiagnosisName` | function |
| `converse::NkEchapper` | `converse::NkEscape` | function |
| `converse::NkEtatTacheNom` | `converse::NkTaskStateName` | function |
| `converse::NkGenreFournisseurAide` | `converse::NkProviderKindHelp` | function |
| `converse::NkGenreFournisseurCle` | `converse::NkProviderKindKey` | function |
| `converse::NkGenreFournisseurDeCle` | `converse::NkProviderKindFromKey` | function |
| `converse::NkGenreFournisseurNom` | `converse::NkProviderKindName` | function |
| `converse::NkHttpIA` | `converse::NkAIHttp` | function |
| `converse::NkIaAppliquerMagasin` | `converse::NkAIApplyStore` | function |
| `converse::NkIaCandidatsLocaux` | `converse::NkAILocalCandidates` | function |
| `converse::NkIaCheminCle` | `converse::NkAIKeyPath` | function |
| `converse::NkIaChercherModeles` | `converse::NkAISearchModels` | function |
| `converse::NkIaCoffreActif` | `converse::NkAIActiveVault` | function |
| `converse::NkIaCoffreApp` | `converse::NkAIAppVault` | function |
| `converse::NkIaCoffreEcrireVerifie` | `converse::NkAIVaultWriteVerified` | function |
| `converse::NkIaCommandeNKIa` | `converse::NkAINKIaCommand` | function |
| `converse::NkIaConsigneOutilsTexte` | `converse::NkAITextToolsInstruction` | function |
| `converse::NkIaDeclarerModele` | `converse::NkAIDeclareModel` | function |
| `converse::NkIaDefautLocal` | `converse::NkAILocalDefault` | function |
| `converse::NkIaDefautReglage` | `converse::NkAIDefaultSetting` | function |
| `converse::NkIaDetecterLocaux` | `converse::NkAIDetectLocal` | function |
| `converse::NkIaDetecterParmi` | `converse::NkAIDetectAmong` | function |
| `converse::NkIaDiagnostiquer` | `converse::NkAIDiagnose` | function |
| `converse::NkIaDiscuter` | `converse::NkAIChat` | function |
| `converse::NkIaDossier` | `converse::NkAIFolder` | function |
| `converse::NkIaDossierUtilisateur` | `converse::NkAIUserFolder` | function |
| `converse::NkIaEcrireCle` | `converse::NkAIWriteKey` | function |
| `converse::NkIaEcrireDefaut` | `converse::NkAIWriteDefault` | function |
| `converse::NkIaEcrireManifeste` | `converse::NkAIWriteManifest` | function |
| `converse::NkIaEcrireReglages` | `converse::NkAIWriteSettings` | function |
| `converse::NkIaFichierService` | `converse::NkAIServiceFile` | function |
| `converse::NkIaFournisseursParDefaut` | `converse::NkAIDefaultProviders` | function |
| `converse::NkIaGabaritDuMagasin` | `converse::NkAIStoreTemplate` | function |
| `converse::NkIaIdSur` | `converse::NkAISafeId` | function |
| `converse::NkIaIsolerMagasin` | `converse::NkAIIsolateStore` | function |
| `converse::NkIaLancerService` | `converse::NkAILaunchService` | function |
| `converse::NkIaLireCle` | `converse::NkAIReadKey` | function |
| `converse::NkIaLireFichierService` | `converse::NkAIReadServiceFile` | function |
| `converse::NkIaLireManifeste` | `converse::NkAIReadManifest` | function |
| `converse::NkIaLireReglages` | `converse::NkAIReadSettings` | function |
| `converse::NkIaLireValeur` | `converse::NkAIReadValue` | function |
| `converse::NkIaListerModeles` | `converse::NkAIListModels` | function |
| `converse::NkIaMagasinDossiers` | `converse::NkAIStoreFolders` | function |
| `converse::NkIaMagasinOllama` | `converse::NkAIOllamaStore` | function |
| `converse::NkIaMagasinUtilisateur` | `converse::NkAIUserStore` | function |
| `converse::NkIaMasquerCle` | `converse::NkAIMaskKey` | function |
| `converse::NkIaMigrerClesAuCoffre` | `converse::NkAIMigrateKeysToVault` | function |
| `converse::NkIaModeleLocalParDefaut` | `converse::NkAIDefaultLocalModel` | function |
| `converse::NkIaModeleParDefaut` | `converse::NkAIDefaultModel` | function |
| `converse::NkIaModeleParDefautDuMagasin` | `converse::NkAIStoreDefaultModel` | function |
| `converse::NkIaNomCoffre` | `converse::NkAIVaultName` | function |
| `converse::NkIaNomEtiquette` | `converse::NkAILabelName` | function |
| `converse::NkIaOutilsDuTexte` | `converse::NkAIToolsFromText` | function |
| `converse::NkIaOutilsNatifs` | `converse::NkAINativeTools` | function |
| `converse::NkIaPidCourant` | `converse::NkAICurrentPid` | function |
| `converse::NkIaPoserCoffre` | `converse::NkAISetVault` | function |
| `converse::NkIaProcessusVivant` | `converse::NkAIProcessAlive` | function |
| `converse::NkIaReglageMagasin` | `converse::NkAIStoreSetting` | function |
| `converse::NkIaResoudreModeles` | `converse::NkAIResolveModels` | function |
| `converse::NkIaServiceAdresse` | `converse::NkAIServiceAddress` | function |
| `converse::NkIaSourceMagasinNom` | `converse::NkAIStoreSourceName` | function |
| `converse::NkIaTesterConnexion` | `converse::NkAITestConnection` | function |
| `converse::NkIaTexteSansOutils` | `converse::NkAITextWithoutTools` | function |
| `converse::NkIaTranscription` | `converse::NkAITranscription` | function |
| `converse::NkIaTrouverModele` | `converse::NkAIFindModel` | function |
| `converse::NkIaVariablePosee` | `converse::NkAIIsVariableSet` | function |
| `converse::NkJsonChaine` | `converse::NkJsonString` | function |
| `converse::NkJsonEchapper` | `converse::NkJsonEscape` | function |
| `converse::NkMcpEssayer` | `converse::NkMcpTry` | function |
| `converse::NkModeOutilsCle` | `converse::NkToolModeKey` | function |
| `converse::NkOAuthAppareilDemander` | `converse::NkOAuthDeviceRequest` | function |
| `converse::NkOAuthAppareilSonder` | `converse::NkOAuthDeviceProbe` | function |
| `converse::NkOAuthAppareilSonderKit` | `converse::NkOAuthDeviceProbeKit` | function |
| `converse::NkOAuthEchangerCodePkce` | `converse::NkOAuthExchangeCodePkce` | function |
| `converse::NkOAuthEchangerCodeStandard` | `converse::NkOAuthExchangeCodeStandard` | function |
| `converse::NkOAuthRetourApp` | `converse::NkOAuthAppCallback` | function |
| `converse::NkOAuthRetourArreter` | `converse::NkOAuthStopCallback` | function |
| `converse::NkOAuthRetourDemarrer` | `converse::NkOAuthStartCallback` | function |
| `converse::NkOAuthRetourSonder` | `converse::NkOAuthProbeCallback` | function |
| `converse::NkOutilCliAccorde` | `converse::NkCliToolGranted` | function |
| `converse::NkOutilCliAccorder` | `converse::NkCliToolGrant` | function |
| `converse::NkOutilCliLancements` | `converse::NkCliToolLaunches` | function |
| `converse::NkOutilCliRemplacer` | `converse::NkCliToolReplace` | function |
| `converse::NkOutilCliRetirer` | `converse::NkCliToolRemove` | function |
| `converse::NkOutilCliTrouver` | `converse::NkCliToolFind` | function |
| `converse::NkOutilCliVerifier` | `converse::NkCliToolVerify` | function |
| `converse::NkOutilsCli` | `converse::NkCliTools` | function |
| `converse::NkQuiNom` | `converse::NkSpeakerName` | function |
| `converse::NkQuiParse` | `converse::NkSpeakerParse` | function |
| `converse::NkSha256Fichier` | `converse::NkSha256File` | function |
| `converse::NkSha256Texte` | `converse::NkSha256Text` | function |
| `converse::NkTravailChatIA` | `converse::NkAIChatWork` | function |
| `converse::NkTravailIA` | `converse::NkAIWork` | function |
| `converse::oauthdetail::Champ` | `converse::oauthdetail::Field` | function |
| `converse::oauthdetail::Echapper` | `converse::oauthdetail::Escape` | function |
| `converse::oauthdetail::Effacer` | `converse::oauthdetail::Clear` | function |
| `converse::oauthstd::Champ` | `converse::oauthstd::Field` | function |
| `converse::oauthstd::Poster` | `converse::oauthstd::Post` | function |
| `converse::oauthstd::Statut` | `converse::oauthstd::Status` | function |
| `converse::outilsdetail::ArgumentSur` | `converse::toolsdetail::SafeArgument` | function |
| `converse::outilsdetail::Lancer` | `converse::toolsdetail::Launch` | function |
| `converse::protocoles::ArgumentsObjet` | `converse::protocols::ArgumentsObject` | function |
| `converse::protocoles::CorpsAnthropic` | `converse::protocols::AnthropicBody` | function |
| `converse::protocoles::CorpsOllama` | `converse::protocols::OllamaBody` | function |
| `converse::protocoles::CorpsOpenAI` | `converse::protocols::OpenAIBody` | function |
| `converse::protocoles::EntetesCle` | `converse::protocols::KeyHeaders` | function |
| `converse::protocoles::MessageDeRefus` | `converse::protocols::RefusalMessage` | function |
| `converse::protocoles::OutilsOpenAI` | `converse::protocols::OpenAITools` | function |
| `converse::protocoles::ResultatEnTexte` | `converse::protocols::ResultAsText` | function |
| `converse::retourdetail::Decoder` | `converse::callbackdetail::Decode` | function |
| `converse::retourdetail::Nombre` | `converse::callbackdetail::Number` | function |
| `converse::retourdetail::Parametre` | `converse::callbackdetail::Parameter` | function |
| `converse::servicedetail::Dernier` | `converse::servicedetail::Last` | function |
| `converse::servicedetail::Entier` | `converse::servicedetail::FormatInteger` | function |
| `converse::servicedetail::Maintenant` | `converse::servicedetail::Now` | function |
| `converse::servicedetail::Muter` | `converse::servicedetail::IsMutated` | function |
| `converse::servicedetail::Remplir` | `converse::servicedetail::Fill` | function |
| `converse::servicedetail::SurUneLigne` | `converse::servicedetail::SingleLine` | function |
| `converse::transportdetail::AUnType` | `converse::transportdetail::HasContentType` | function |
| `converse::transportdetail::CommencePar` | `converse::transportdetail::StartsWith` | function |
| `converse::transportdetail::FichierTemporaire` | `converse::transportdetail::TemporaryFile` | function |
| `converse::transportdetail::LancerEnFlux` | `converse::transportdetail::LaunchStreaming` | function |
| `converse::transportdetail::ParCurl` | `converse::transportdetail::ViaCurl` | function |
| `converse::transportdetail::ParNKNetwork` | `converse::transportdetail::ViaNKNetwork` | function |
| `converse::NkConverseBackendClaude::EcrireScript` | `converse::NkConverseBackendClaude::WriteScript` | method |
| `converse::NkConverseBackendClaude::Gabarit` | `converse::NkConverseBackendClaude::Template` | method |
| `converse::NkConverseBackendOllama::AppendBorne` | `converse::NkConverseBackendOllama::AppendBounded` | method |
| `converse::NkConverseBackendOllama::BatirCorps` | `converse::NkConverseBackendOllama::BuildBody` | method |
| `converse::NkConverseBackendOllama::CorpsPour` | `converse::NkConverseBackendOllama::BodyFor` | method |
| `converse::NkConverseBackendOllama::Echapper` | `converse::NkConverseBackendOllama::Escape` | method |
| `converse::NkConverseBackendOllama::ExtraireChamp` | `converse::NkConverseBackendOllama::ExtractField` | method |
| `converse::NkConverseBackendOllama::LireDelaiReglage` | `converse::NkConverseBackendOllama::ReadTimeoutSetting` | method |
| `converse::NkConverseBackendOllama::NombreJson` | `converse::NkConverseBackendOllama::JsonNumber` | method |
| `converse::NkConverseBackendProcessus::EcrireRequete` | `converse::NkConverseBackendProcess::WriteRequest` | method |
| `converse::NkConverseBackendProcessus::Lancer` | `converse::NkConverseBackendProcess::Launch` | method |
| `converse::NkConverseBackendProcessus::ParDefaut` | `converse::NkConverseBackendProcess::Default` | method |
| `converse::NkConverseBackendProcessus::Remplir` | `converse::NkConverseBackendProcess::Fill` | method |
| `converse::NkConverseConversation::Ajouter` | `converse::NkConverseConversation::Add` | method |
| `converse::NkConverseConversation::BatirInvite` | `converse::NkConverseConversation::BuildPrompt` | method |
| `converse::NkConverseConversation::Effacer` | `converse::NkConverseConversation::Clear` | method |
| `converse::NkConverseConversation::Envoyer` | `converse::NkConverseConversation::Send` | method |
| `converse::NkConverseConversation::Tours` | `converse::NkConverseConversation::Turns` | method |
| `converse::NkConverseConversation::Transcrire` | `converse::NkConverseConversation::Transcribe` | method |
| `converse::NkConverseConversation::Vide` | `converse::NkConverseConversation::IsEmpty` | method |
| `converse::NkEnvoiAsync::Annuler` | `converse::NkAsyncSend::Cancel` | method |
| `converse::NkEnvoiAsync::EnCours` | `converse::NkAsyncSend::InProgress` | method |
| `converse::NkEnvoiAsync::Lancer` | `converse::NkAsyncSend::Launch` | method |
| `converse::NkEnvoiAsync::Recolter` | `converse::NkAsyncSend::Harvest` | method |
| `converse::NkEnvoiAsync::Secondes` | `converse::NkAsyncSend::Seconds` | method |
| `converse::NkEnvoiChatIA::Annuler` | `converse::NkAIChatSend::Cancel` | method |
| `converse::NkEnvoiChatIA::EnCours` | `converse::NkAIChatSend::InProgress` | method |
| `converse::NkEnvoiChatIA::Lancer` | `converse::NkAIChatSend::Launch` | method |
| `converse::NkEnvoiChatIA::Recolter` | `converse::NkAIChatSend::Harvest` | method |
| `converse::NkEnvoiChatIA::Secondes` | `converse::NkAIChatSend::Seconds` | method |
| `converse::NkEnvoiChatIA::TexteEnCours` | `converse::NkAIChatSend::TextInProgress` | method |
| `converse::NkFauxServeurIA::Adresse` | `converse::NkFakeAIServer::Address` | method |
| `converse::NkFauxServeurIA::Aerer` | `converse::NkFakeAIServer::Prettify` | method |
| `converse::NkFauxServeurIA::Appels` | `converse::NkFakeAIServer::Calls` | method |
| `converse::NkFauxServeurIA::Arreter` | `converse::NkFakeAIServer::Stop` | method |
| `converse::NkFauxServeurIA::Boucle` | `converse::NkFakeAIServer::Loop` | method |
| `converse::NkFauxServeurIA::Chemins` | `converse::NkFakeAIServer::Paths` | method |
| `converse::NkFauxServeurIA::DebutFlux` | `converse::NkFakeAIServer::StreamStart` | method |
| `converse::NkFauxServeurIA::Demarrer` | `converse::NkFakeAIServer::Start` | method |
| `converse::NkFauxServeurIA::DerniereRequete` | `converse::NkFakeAIServer::LastRequest` | method |
| `converse::NkFauxServeurIA::Entete` | `converse::NkFakeAIServer::Header` | method |
| `converse::NkFauxServeurIA::Entetes` | `converse::NkFakeAIServer::Headers` | method |
| `converse::NkFauxServeurIA::Envoyer` | `converse::NkFakeAIServer::Send` | method |
| `converse::NkFauxServeurIA::FinFlux` | `converse::NkFakeAIServer::StreamEnd` | method |
| `converse::NkFauxServeurIA::IdAppel` | `converse::NkFakeAIServer::CallId` | method |
| `converse::NkFauxServeurIA::LimiteAtteinte` | `converse::NkFakeAIServer::LimitReached` | method |
| `converse::NkFauxServeurIA::ModeleConnu` | `converse::NkFakeAIServer::IsKnownModel` | method |
| `converse::NkFauxServeurIA::Morceau` | `converse::NkFakeAIServer::Chunk` | method |
| `converse::NkFauxServeurIA::NomsModeles` | `converse::NkFakeAIServer::ModelNames` | method |
| `converse::NkFauxServeurIA::Pousser` | `converse::NkFakeAIServer::Push` | method |
| `converse::NkFauxServeurIA::PousserOutil` | `converse::NkFakeAIServer::PushTool` | method |
| `converse::NkFauxServeurIA::PousserTexte` | `converse::NkFakeAIServer::PushText` | method |
| `converse::NkFauxServeurIA::Repondre` | `converse::NkFakeAIServer::Reply` | method |
| `converse::NkFauxServeurIA::Requete` | `converse::NkFakeAIServer::Request` | method |
| `converse::NkFauxServeurIA::Requetes` | `converse::NkFakeAIServer::Requests` | method |
| `converse::NkFauxServeurIA::Servir` | `converse::NkFakeAIServer::Serve` | method |
| `converse::NkFauxServeurIA::Suivant` | `converse::NkFakeAIServer::Next` | method |
| `converse::NkFauxServeurIA::ToursRestants` | `converse::NkFakeAIServer::RemainingTurns` | method |
| `converse::NkIaModele::Fichier` | `converse::NkAIModel::File` | method |
| `converse::NkIaModele::NomComplet` | `converse::NkAIModel::FullName` | method |
| `converse::NkIaMoteur::Generer` | `converse::NkAIEngine::Generate` | method |
| `converse::NkIaMoteur::Nom` | `converse::NkAIEngine::Name` | method |
| `converse::NkIaMoteur::Sait` | `converse::NkAIEngine::Knows` | method |
| `converse::NkIaMoteurCommande::Gabarit` | `converse::NkAICommandEngine::Template` | method |
| `converse::NkIaMoteurCommande::Generer` | `converse::NkAICommandEngine::Generate` | method |
| `converse::NkIaMoteurCommande::GenererResident` | `converse::NkAICommandEngine::GenerateResident` | method |
| `converse::NkIaMoteurCommande::LireQuestions` | `converse::NkAICommandEngine::ReadQuestions` | method |
| `converse::NkIaMoteurCommande::Nom` | `converse::NkAICommandEngine::Name` | method |
| `converse::NkIaMoteurCommande::Processus` | `converse::NkAICommandEngine::Process` | method |
| `converse::NkIaMoteurCommande::Reglage` | `converse::NkAICommandEngine::Setting` | method |
| `converse::NkIaMoteurCommande::Sait` | `converse::NkAICommandEngine::Knows` | method |
| `converse::NkIaMoteurEssai::Generer` | `converse::NkAITestEngine::Generate` | method |
| `converse::NkIaMoteurEssai::Nom` | `converse::NkAITestEngine::Name` | method |
| `converse::NkIaMoteurEssai::Sait` | `converse::NkAITestEngine::Knows` | method |
| `converse::NkIaMoteurEssai::Texte` | `converse::NkAITestEngine::Text` | method |
| `converse::NkIaMoteurOllama::Adresse` | `converse::NkAIOllamaEngine::Address` | method |
| `converse::NkIaMoteurOllama::Generer` | `converse::NkAIOllamaEngine::Generate` | method |
| `converse::NkIaMoteurOllama::Nom` | `converse::NkAIOllamaEngine::Name` | method |
| `converse::NkIaMoteurOllama::Sait` | `converse::NkAIOllamaEngine::Knows` | method |
| `converse::NkIaProcessusResident::Arreter` | `converse::NkAIResidentProcess::Stop` | method |
| `converse::NkIaProcessusResident::Demarrer` | `converse::NkAIResidentProcess::Start` | method |
| `converse::NkIaProcessusResident::Ecrire` | `converse::NkAIResidentProcess::Write` | method |
| `converse::NkIaProcessusResident::Fermer` | `converse::NkAIResidentProcess::Close` | method |
| `converse::NkIaProcessusResident::Ligne` | `converse::NkAIResidentProcess::Line` | method |
| `converse::NkIaProcessusResident::LireLigne` | `converse::NkAIResidentProcess::ReadLine` | method |
| `converse::NkIaProcessusResident::Vivant` | `converse::NkAIResidentProcess::IsAlive` | method |
| `converse::NkIaService::Adresse` | `converse::NkAIService::Address` | method |
| `converse::NkIaService::ArretDemande` | `converse::NkAIService::StopRequested` | method |
| `converse::NkIaService::Arreter` | `converse::NkAIService::Stop` | method |
| `converse::NkIaService::Boucle` | `converse::NkAIService::Loop` | method |
| `converse::NkIaService::Calculer` | `converse::NkAIService::Compute` | method |
| `converse::NkIaService::DebutFlux` | `converse::NkAIService::StreamStart` | method |
| `converse::NkIaService::Demarrer` | `converse::NkAIService::Start` | method |
| `converse::NkIaService::Entete` | `converse::NkAIService::Header` | method |
| `converse::NkIaService::Envoyer` | `converse::NkAIService::Send` | method |
| `converse::NkIaService::Erreur` | `converse::NkAIService::Error` | method |
| `converse::NkIaService::FinFlux` | `converse::NkAIService::StreamEnd` | method |
| `converse::NkIaService::Ligne` | `converse::NkAIService::Line` | method |
| `converse::NkIaService::Modeles` | `converse::NkAIService::Models` | method |
| `converse::NkIaService::Morceau` | `converse::NkAIService::Chunk` | method |
| `converse::NkIaService::Moteur` | `converse::NkAIService::Engine` | method |
| `converse::NkIaService::Ramasser` | `converse::NkAIService::Collect` | method |
| `converse::NkIaService::Repondre` | `converse::NkAIService::Reply` | method |
| `converse::NkIaService::Servir` | `converse::NkAIService::Serve` | method |
| `converse::NkIaService::Taille` | `converse::NkAIService::Size` | method |
| `converse::NkIaService::Tourne` | `converse::NkAIService::IsRunning` | method |
| `converse::NkIaService::Trouver` | `converse::NkAIService::Find` | method |
| `converse::NkIConverseBackend::DerniereInvite` | `converse::NkIConverseBackend::LastPrompt` | method |
| `converse::NkJsonDoc::Ajouter` | `converse::NkJsonDoc::Add` | method |
| `converse::NkJsonDoc::Blancs` | `converse::NkJsonDoc::SkipBlanks` | method |
| `converse::NkJsonDoc::Booleen` | `converse::NkJsonDoc::Boolean` | method |
| `converse::NkJsonDoc::Chaine` | `converse::NkJsonDoc::String` | method |
| `converse::NkJsonDoc::Chemin` | `converse::NkJsonDoc::Path` | method |
| `converse::NkJsonDoc::Cle` | `converse::NkJsonDoc::Key` | method |
| `converse::NkJsonDoc::Copier` | `converse::NkJsonDoc::Copy` | method |
| `converse::NkJsonDoc::Echouer` | `converse::NkJsonDoc::Fail` | method |
| `converse::NkJsonDoc::Ecrire` | `converse::NkJsonDoc::Write` | method |
| `converse::NkJsonDoc::EstObjet` | `converse::NkJsonDoc::IsObject` | method |
| `converse::NkJsonDoc::EstTableau` | `converse::NkJsonDoc::IsArray` | method |
| `converse::NkJsonDoc::EstTexte` | `converse::NkJsonDoc::IsString` | method |
| `converse::NkJsonDoc::Fusionner` | `converse::NkJsonDoc::Merge` | method |
| `converse::NkJsonDoc::GenreDe` | `converse::NkJsonDoc::KindOf` | method |
| `converse::NkJsonDoc::Lire` | `converse::NkJsonDoc::Read` | method |
| `converse::NkJsonDoc::Membre` | `converse::NkJsonDoc::Member` | method |
| `converse::NkJsonDoc::Mot` | `converse::NkJsonDoc::Word` | method |
| `converse::NkJsonDoc::Nombre` | `converse::NkJsonDoc::Number` | method |
| `converse::NkJsonDoc::Nouveau` | `converse::NkJsonDoc::New` | method |
| `converse::NkJsonDoc::NouveauBooleen` | `converse::NkJsonDoc::NewBoolean` | method |
| `converse::NkJsonDoc::NouveauNombre` | `converse::NkJsonDoc::NewNumber` | method |
| `converse::NkJsonDoc::NouveauTableau` | `converse::NkJsonDoc::NewArray` | method |
| `converse::NkJsonDoc::NouveauTexte` | `converse::NkJsonDoc::NewString` | method |
| `converse::NkJsonDoc::NouvelObjet` | `converse::NkJsonDoc::NewObject` | method |
| `converse::NkJsonDoc::Poser` | `converse::NkJsonDoc::Set` | method |
| `converse::NkJsonDoc::Racine` | `converse::NkJsonDoc::Root` | method |
| `converse::NkJsonDoc::Taille` | `converse::NkJsonDoc::Size` | method |
| `converse::NkJsonDoc::Texte` | `converse::NkJsonDoc::Text` | method |
| `converse::NkJsonDoc::TexteDe` | `converse::NkJsonDoc::TextOf` | method |
| `converse::NkJsonDoc::Valeur` | `converse::NkJsonDoc::Value` | method |
| `converse::NkJsonDoc::Valide` | `converse::NkJsonDoc::IsValid` | method |
| `converse::NkMcpClient::Appeler` | `converse::NkMcpClient::Call` | method |
| `converse::NkMcpClient::Conclure` | `converse::NkMcpClient::Conclude` | method |
| `converse::NkMcpClient::EstHttp` | `converse::NkMcpClient::IsHttp` | method |
| `converse::NkMcpClient::InitialiserHttp` | `converse::NkMcpClient::InitializeHttp` | method |
| `converse::NkMcpClient::Lancer` | `converse::NkMcpClient::Launch` | method |
| `converse::NkMcpClient::Ligne` | `converse::NkMcpClient::Line` | method |
| `converse::NkMcpClient::Lire` | `converse::NkMcpClient::Read` | method |
| `converse::NkMcpClient::Outils` | `converse::NkMcpClient::Tools` | method |
| `converse::NkMcpClient::Poster` | `converse::NkMcpClient::Post` | method |
| `converse::NkMcpClient::Requete` | `converse::NkMcpClient::Request` | method |
| `converse::NkMcpClient::RequeteHttp` | `converse::NkMcpClient::HttpRequest` | method |
| `converse::NkMcpClient::RequeteStdio` | `converse::NkMcpClient::StdioRequest` | method |
| `converse::NkMcpClient::Ressources` | `converse::NkMcpClient::Resources` | method |
| `converse::NkOAuthRetourLocal::Actif` | `converse::NkOAuthLocalCallback::Active` | method |
| `converse::NkOAuthRetourLocal::Adresse` | `converse::NkOAuthLocalCallback::Address` | method |
| `converse::NkOAuthRetourLocal::Arreter` | `converse::NkOAuthLocalCallback::Stop` | method |
| `converse::NkOAuthRetourLocal::Demarrer` | `converse::NkOAuthLocalCallback::Start` | method |
| `converse::NkOAuthRetourLocal::Repondre` | `converse::NkOAuthLocalCallback::Reply` | method |
| `converse::NkOAuthRetourLocal::Sonder` | `converse::NkOAuthLocalCallback::Probe` | method |
| `converse::NkOAuthRetourLocal::Traiter` | `converse::NkOAuthLocalCallback::Handle` | method |
| `converse::NkReglagesFournisseur::Distant` | `converse::NkProviderSettings::Remote` | method |
| `converse::NkSha256Flux::Ajouter` | `converse::NkSha256Stream::Add` | method |
| `converse::NkSha256Flux::Commencer` | `converse::NkSha256Stream::Start` | method |
| `converse::NkSha256Flux::Compresser` | `converse::NkSha256Stream::Compress` | method |
| `converse::NkSha256Flux::Finir` | `converse::NkSha256Stream::Finish` | method |
| `converse::NkSha256Flux::Tourner` | `converse::NkSha256Stream::Run` | method |
| `converse::NkSondeIA::EnCours` | `converse::NkAIProbe::InProgress` | method |
| `converse::NkSondeIA::Lancer` | `converse::NkAIProbe::Launch` | method |
| `converse::NkSondeIA::Oublier` | `converse::NkAIProbe::Forget` | method |
| `converse::NkSondeIA::Recolter` | `converse::NkAIProbe::Harvest` | method |
| `converse::NkSpecification::Affiner` | `converse::NkSpecification::Refine` | method |
| `converse::NkSpecification::Commence` | `converse::NkSpecification::StartsWith` | method |
| `converse::NkSpecification::CountExigences` | `converse::NkSpecification::CountRequirements` | method |
| `converse::NkSpecification::DepuisConversation` | `converse::NkSpecification::FromConversation` | method |
| `converse::NkSpecification::Ecrire` | `converse::NkSpecification::Write` | method |
| `converse::NkSpecification::Lire` | `converse::NkSpecification::Read` | method |
| `converse::NkSpecification::LireExigences` | `converse::NkSpecification::ReadRequirements` | method |
| `converse::NkSpecification::PourLeGenerateur` | `converse::NkSpecification::ForGenerator` | method |
| `converse::NkSpecification::Vide` | `converse::NkSpecification::IsEmpty` | method |
| `converse::NkTacheChatIA::Etat` | `converse::NkAIChatTask::State` | method |
| `converse::NkTacheChatIA::Lacher` | `converse::NkAIChatTask::Release` | method |
| `converse::NkTacheIA::Etat` | `converse::NkAITask::State` | method |
| `converse::NkTacheIA::Lacher` | `converse::NkAITask::Release` | method |
| `converse::NkTacheSondeIA::Lacher` | `converse::NkAIProbeTask::Release` | method |
| `converse::protocoles::Decodeur::Achever` | `converse::protocols::Decoder::Finalize` | method |
| `converse::protocoles::Decodeur::AjouterTexte` | `converse::protocols::Decoder::AddText` | method |
| `converse::protocoles::Decodeur::AppelPourIndice` | `converse::protocols::Decoder::CallForIndex` | method |
| `converse::protocoles::Decodeur::Ligne` | `converse::protocols::Decoder::Line` | method |
| `converse::protocoles::Decodeur::Pousser` | `converse::protocols::Decoder::Push` | method |
| `converse::protocoles::Decodeur::Terminer` | `converse::protocols::Decoder::Terminate` | method |
| `converse::antdetail::Connexion::commande` | `converse::antdetail::Connection::command` | field |
| `converse::antdetail::Connexion::etat` | `converse::antdetail::Connection::state` | field |
| `converse::antdetail::Connexion::fil` | `converse::antdetail::Connection::thread` | field |
| `converse::antdetail::Connexion::verrou` | `converse::antdetail::Connection::lock` | field |
| `converse::NkAppelOutil::nom` | `converse::NkToolCall::name` | field |
| `converse::NkConverseBackendClaude::compte` | `converse::NkConverseBackendClaude::account` | field |
| `converse::NkConverseBackendClaude::dernierCode` | `converse::NkConverseBackendClaude::lastCode` | field |
| `converse::NkConverseBackendClaude::invitePath` | `converse::NkConverseBackendClaude::promptPath` | field |
| `converse::NkConverseBackendClaude::modele` | `converse::NkConverseBackendClaude::model` | field |
| `converse::NkConverseBackendClaude::nom` | `converse::NkConverseBackendClaude::name` | field |
| `converse::NkConverseBackendClaude::sortiePath` | `converse::NkConverseBackendClaude::outputPath` | field |
| `converse::NkConverseBackendOllama::delaiMs` | `converse::NkConverseBackendOllama::timeoutMs` | field |
| `converse::NkConverseBackendOllama::dernierChargeNs` | `converse::NkConverseBackendOllama::lastLoadNs` | field |
| `converse::NkConverseBackendOllama::dernierCode` | `converse::NkConverseBackendOllama::lastCode` | field |
| `converse::NkConverseBackendOllama::dernierCorps` | `converse::NkConverseBackendOllama::lastBody` | field |
| `converse::NkConverseBackendOllama::derniereGenNs` | `converse::NkConverseBackendOllama::lastGenNs` | field |
| `converse::NkConverseBackendOllama::dernierMs` | `converse::NkConverseBackendOllama::lastMs` | field |
| `converse::NkConverseBackendOllama::dernierRaisonnement` | `converse::NkConverseBackendOllama::lastReasoning` | field |
| `converse::NkConverseBackendOllama::derniersJetons` | `converse::NkConverseBackendOllama::lastTokens` | field |
| `converse::NkConverseBackendOllama::hote` | `converse::NkConverseBackendOllama::host` | field |
| `converse::NkConverseBackendOllama::modele` | `converse::NkConverseBackendOllama::model` | field |
| `converse::NkConverseBackendOllama::penser` | `converse::NkConverseBackendOllama::think` | field |
| `converse::NkConverseBackendOutilCli::dernierCode` | `converse::NkConverseBackendCliTool::lastCode` | field |
| `converse::NkConverseBackendProcessus::dernierCode` | `converse::NkConverseBackendProcess::lastCode` | field |
| `converse::NkConverseBackendProcessus::gabarit` | `converse::NkConverseBackendProcess::commandTemplate` | field |
| `converse::NkConverseBackendProcessus::invitePath` | `converse::NkConverseBackendProcess::promptPath` | field |
| `converse::NkConverseBackendProcessus::nom` | `converse::NkConverseBackendProcess::name` | field |
| `converse::NkConverseBackendProcessus::sortiePath` | `converse::NkConverseBackendProcess::outputPath` | field |
| `converse::NkConverseConversation::mTours` | `converse::NkConverseConversation::mTurns` | field |
| `converse::NkConverseConversation::sujet` | `converse::NkConverseConversation::subject` | field |
| `converse::NkConverseModeleInfo::famille` | `converse::NkConverseModelInfo::family` | field |
| `converse::NkConverseModeleInfo::nom` | `converse::NkConverseModelInfo::name` | field |
| `converse::NkConverseModeleInfo::octets` | `converse::NkConverseModelInfo::bytes` | field |
| `converse::NkConverseModeleInfo::outils` | `converse::NkConverseModelInfo::tools` | field |
| `converse::NkConverseModeleInfo::parametres` | `converse::NkConverseModelInfo::parameters` | field |
| `converse::NkConverseModeleInfo::pensee` | `converse::NkConverseModelInfo::thought` | field |
| `converse::NkConverseModeleInfo::quantif` | `converse::NkConverseModelInfo::quant` | field |
| `converse::NkConverseRequest::demande` | `converse::NkConverseRequest::request` | field |
| `converse::NkConverseTour::qui` | `converse::NkConverseTurn::speaker` | field |
| `converse::NkConverseTour::texte` | `converse::NkConverseTurn::text` | field |
| `converse::NkDorsalLent::millisecondes` | `converse::NkSlowBackend::milliseconds` | field |
| `converse::NkDorsalLent::reponse` | `converse::NkSlowBackend::response` | field |
| `converse::NkEnteteIA::cle` | `converse::NkAIHeader::key` | field |
| `converse::NkEnteteIA::valeur` | `converse::NkAIHeader::value` | field |
| `converse::NkEnvoiAsync::mHorloge` | `converse::NkAsyncSend::mClock` | field |
| `converse::NkEnvoiAsync::mSecondes` | `converse::NkAsyncSend::mSeconds` | field |
| `converse::NkEnvoiAsync::mTache` | `converse::NkAsyncSend::mTask` | field |
| `converse::NkEnvoiChatIA::mHorloge` | `converse::NkAIChatSend::mClock` | field |
| `converse::NkEnvoiChatIA::mSecondes` | `converse::NkAIChatSend::mSeconds` | field |
| `converse::NkEnvoiChatIA::mTache` | `converse::NkAIChatSend::mTask` | field |
| `converse::NkFauxServeurIA::aere` | `converse::NkFakeAIServer::pretty` | field |
| `converse::NkFauxServeurIA::cleAttendue` | `converse::NkFakeAIServer::expectedKey` | field |
| `converse::NkFauxServeurIA::exigerVersion` | `converse::NkFakeAIServer::requireVersion` | field |
| `converse::NkFauxServeurIA::mChemins` | `converse::NkFakeAIServer::mPaths` | field |
| `converse::NkFauxServeurIA::mCorps` | `converse::NkFakeAIServer::mBody` | field |
| `converse::NkFauxServeurIA::mEcoute` | `converse::NkFakeAIServer::mListener` | field |
| `converse::NkFauxServeurIA::mEntetes` | `converse::NkFakeAIServer::mHeaders` | field |
| `converse::NkFauxServeurIA::mFil` | `converse::NkFakeAIServer::mThread` | field |
| `converse::NkFauxServeurIA::mNumeroAppel` | `converse::NkFakeAIServer::mCallNumber` | field |
| `converse::NkFauxServeurIA::Modele::limite` | `converse::NkFakeAIServer::Model::limit` | field |
| `converse::NkFauxServeurIA::Modele::nom` | `converse::NkFakeAIServer::Model::name` | field |
| `converse::NkFauxServeurIA::Modele::outils` | `converse::NkFakeAIServer::Model::tools` | field |
| `converse::NkFauxServeurIA::Modele::parametres` | `converse::NkFakeAIServer::Model::parameters` | field |
| `converse::NkFauxServeurIA::Modele::quantif` | `converse::NkFakeAIServer::Model::quant` | field |
| `converse::NkFauxServeurIA::modeles` | `converse::NkFakeAIServer::models` | field |
| `converse::NkFauxServeurIA::mTours` | `converse::NkFakeAIServer::mTurns` | field |
| `converse::NkFauxServeurIA::mVerrou` | `converse::NkFakeAIServer::mLock` | field |
| `converse::NkFauxServeurIA::Tour::appels` | `converse::NkFakeAIServer::Turn::calls` | field |
| `converse::NkFauxServeurIA::Tour::morceaux` | `converse::NkFakeAIServer::Turn::chunks` | field |
| `converse::NkFauxServeurIA::Tour::refus` | `converse::NkFakeAIServer::Turn::refusal` | field |
| `converse::NkIaBilanMigration::gardees` | `converse::NkAIMigrationReport::kept` | field |
| `converse::NkIaBilanMigration::migrees` | `converse::NkAIMigrationReport::migrated` | field |
| `converse::NkIaBilanMigration::refusee` | `converse::NkAIMigrationReport::refused` | field |
| `converse::NkIaBilanMigration::trouvees` | `converse::NkAIMigrationReport::found` | field |
| `converse::NkIaCandidatLocal::adresse` | `converse::NkAILocalCandidate::address` | field |
| `converse::NkIaCandidatLocal::chemin` | `converse::NkAILocalCandidate::path` | field |
| `converse::NkIaCandidatLocal::nom` | `converse::NkAILocalCandidate::name` | field |
| `converse::NkIaCandidatLocal::protocole` | `converse::NkAILocalCandidate::protocol` | field |
| `converse::NkIaCoffre::ecrire` | `converse::NkAIVault::write` | field |
| `converse::NkIaCoffre::effacer` | `converse::NkAIVault::clear` | field |
| `converse::NkIaCoffre::lire` | `converse::NkAIVault::read` | field |
| `converse::NkIaDemandeService::contexte` | `converse::NkAIServiceRequest::context` | field |
| `converse::NkIaDemandeService::modele` | `converse::NkAIServiceRequest::model` | field |
| `converse::NkIaDossierMagasin::chemin` | `converse::NkAIStoreFolder::path` | field |
| `converse::NkIaDossierMagasin::existe` | `converse::NkAIStoreFolder::exists` | field |
| `converse::NkIaFichierModele::chemin` | `converse::NkAIModelFile::path` | field |
| `converse::NkIaFichierModele::empreinte` | `converse::NkAIModelFile::hash` | field |
| `converse::NkIaFichierModele::resolu` | `converse::NkAIModelFile::resolved` | field |
| `converse::NkIaFichierModele::taille` | `converse::NkAIModelFile::size` | field |
| `converse::NkIaMessageService::contenu` | `converse::NkAIServiceMessage::content` | field |
| `converse::NkIaModele::capacites` | `converse::NkAIModel::capabilities` | field |
| `converse::NkIaModele::complet` | `converse::NkAIModel::full` | field |
| `converse::NkIaModele::contexte` | `converse::NkAIModel::context` | field |
| `converse::NkIaModele::etiquette` | `converse::NkAIModel::label` | field |
| `converse::NkIaModele::fichiers` | `converse::NkAIModel::files` | field |
| `converse::NkIaModele::magasin` | `converse::NkAIModel::store` | field |
| `converse::NkIaModele::manifeste` | `converse::NkAIModel::manifest` | field |
| `converse::NkIaModele::moteur` | `converse::NkAIModel::engine` | field |
| `converse::NkIaModele::motif` | `converse::NkAIModel::pattern` | field |
| `converse::NkIaModele::nom` | `converse::NkAIModel::name` | field |
| `converse::NkIaModele::priorite` | `converse::NkAIModel::priority` | field |
| `converse::NkIaMoteurCommande::gabarit` | `converse::NkAICommandEngine::commandTemplate` | field |
| `converse::NkIaMoteurCommande::moteur` | `converse::NkAICommandEngine::engine` | field |
| `converse::NkIaMoteurEssai::appels` | `converse::NkAITestEngine::calls` | field |
| `converse::NkIaMoteurOllama::adresse` | `converse::NkAIOllamaEngine::address` | field |
| `converse::NkIaProcessusResident::mDebut` | `converse::NkAIResidentProcess::mStart` | field |
| `converse::NkIaProcessusResident::mEntree` | `converse::NkAIResidentProcess::mInput` | field |
| `converse::NkIaProcessusResident::mFin` | `converse::NkAIResidentProcess::mEnd` | field |
| `converse::NkIaProcessusResident::mLigne` | `converse::NkAIResidentProcess::mLine` | field |
| `converse::NkIaProcessusResident::mProcessus` | `converse::NkAIResidentProcess::mProcess` | field |
| `converse::NkIaProcessusResident::mSortie` | `converse::NkAIResidentProcess::mOutput` | field |
| `converse::NkIaProcessusResident::mTampon` | `converse::NkAIResidentProcess::mBuffer` | field |
| `converse::NkIaService::Connexion::fil` | `converse::NkAIService::Connection::thread` | field |
| `converse::NkIaService::Connexion::fini` | `converse::NkAIService::Connection::finished` | field |
| `converse::NkIaService::ecrireFichier` | `converse::NkAIService::writeFile` | field |
| `converse::NkIaService::mArretDemande` | `converse::NkAIService::mStopRequested` | field |
| `converse::NkIaService::mCalcul` | `converse::NkAIService::mComputeLock` | field |
| `converse::NkIaService::mConnexions` | `converse::NkAIService::mConnections` | field |
| `converse::NkIaService::mEcoute` | `converse::NkAIService::mListener` | field |
| `converse::NkIaService::mFil` | `converse::NkAIService::mThread` | field |
| `converse::NkIaService::moteurs` | `converse::NkAIService::engines` | field |
| `converse::NkIConverseBackend::mDerniereInvite` | `converse::NkIConverseBackend::mLastPrompt` | field |
| `converse::NkJsonDoc::mErreur` | `converse::NkJsonDoc::mError` | field |
| `converse::NkJsonDoc::mRacine` | `converse::NkJsonDoc::mRoot` | field |
| `converse::NkJsonDoc::Noeud::cles` | `converse::NkJsonDoc::Node::keys` | field |
| `converse::NkJsonDoc::Noeud::enfants` | `converse::NkJsonDoc::Node::children` | field |
| `converse::NkJsonDoc::Noeud::genre` | `converse::NkJsonDoc::Node::kind` | field |
| `converse::NkJsonDoc::Noeud::texte` | `converse::NkJsonDoc::Node::text` | field |
| `converse::NkMcpClient::cible` | `converse::NkMcpClient::target` | field |
| `converse::NkMcpClient::delaiMs` | `converse::NkMcpClient::timeoutMs` | field |
| `converse::NkMcpClient::EnteteOutil::chemin` | `converse::NkMcpClient::ToolHeader::path` | field |
| `converse::NkMcpClient::EnteteOutil::entete` | `converse::NkMcpClient::ToolHeader::header` | field |
| `converse::NkMcpClient::EnteteOutil::outil` | `converse::NkMcpClient::ToolHeader::tool` | field |
| `converse::NkMcpClient::ereConnue` | `converse::NkMcpClient::eraKnown` | field |
| `converse::NkMcpClient::erreur` | `converse::NkMcpClient::error` | field |
| `converse::NkMcpClient::jeton` | `converse::NkMcpClient::token` | field |
| `converse::NkMcpClient::mEntetesOutils` | `converse::NkMcpClient::mToolHeaders` | field |
| `converse::NkMcpClient::moderne` | `converse::NkMcpClient::modern` | field |
| `converse::NkMcpOutil::nom` | `converse::NkMcpTool::name` | field |
| `converse::NkMcpRessource::nom` | `converse::NkMcpResource::name` | field |
| `converse::NkMessageIA::appels` | `converse::NkAIMessage::calls` | field |
| `converse::NkMessageIA::idAppel` | `converse::NkAIMessage::callId` | field |
| `converse::NkMessageIA::nomOutil` | `converse::NkAIMessage::toolName` | field |
| `converse::NkMessageIA::texte` | `converse::NkAIMessage::text` | field |
| `converse::NkOAuthRetourLocal::Client::brut` | `converse::NkOAuthLocalCallback::Client::raw` | field |
| `converse::NkOAuthRetourLocal::Client::horloge` | `converse::NkOAuthLocalCallback::Client::clock` | field |
| `converse::NkOAuthRetourLocal::mChemin` | `converse::NkOAuthLocalCallback::mPath` | field |
| `converse::NkOAuthRetourLocal::mEcoute` | `converse::NkOAuthLocalCallback::mListener` | field |
| `converse::NkOAuthRetourLocal::mEtat` | `converse::NkOAuthLocalCallback::mState` | field |
| `converse::NkOutilCli::connexion` | `converse::NkCliTool::connection` | field |
| `converse::NkOutilCli::nom` | `converse::NkCliTool::name` | field |
| `converse::NkOutilIA::nom` | `converse::NkAITool::name` | field |
| `converse::NkReglagesFournisseur::adresse` | `converse::NkProviderSettings::address` | field |
| `converse::NkReglagesFournisseur::compte` | `converse::NkProviderSettings::account` | field |
| `converse::NkReglagesFournisseur::contexte` | `converse::NkProviderSettings::context` | field |
| `converse::NkReglagesFournisseur::couchesCarte` | `converse::NkProviderSettings::gpuLayers` | field |
| `converse::NkReglagesFournisseur::genre` | `converse::NkProviderSettings::kind` | field |
| `converse::NkReglagesFournisseur::jetonBearer` | `converse::NkProviderSettings::bearerToken` | field |
| `converse::NkReglagesFournisseur::modele` | `converse::NkProviderSettings::model` | field |
| `converse::NkReglagesFournisseur::nom` | `converse::NkProviderSettings::name` | field |
| `converse::NkReglagesFournisseur::outils` | `converse::NkProviderSettings::tools` | field |
| `converse::NkReglagesFournisseur::sortieMax` | `converse::NkProviderSettings::maxOutput` | field |
| `converse::NkReponseIA::appels` | `converse::NkAIResponse::calls` | field |
| `converse::NkReponseIA::corpsEnvoye` | `converse::NkAIResponse::sentBody` | field |
| `converse::NkReponseIA::erreur` | `converse::NkAIResponse::error` | field |
| `converse::NkReponseIA::finRaison` | `converse::NkAIResponse::finishReason` | field |
| `converse::NkReponseIA::jetonsEntree` | `converse::NkAIResponse::inputTokens` | field |
| `converse::NkReponseIA::jetonsSortie` | `converse::NkAIResponse::outputTokens` | field |
| `converse::NkReponseIA::statut` | `converse::NkAIResponse::status` | field |
| `converse::NkReponseIA::texte` | `converse::NkAIResponse::text` | field |
| `converse::NkRequeteHttpIA::corps` | `converse::NkAIHttpRequest::body` | field |
| `converse::NkRequeteHttpIA::delaiMs` | `converse::NkAIHttpRequest::timeoutMs` | field |
| `converse::NkRequeteHttpIA::entetes` | `converse::NkAIHttpRequest::headers` | field |
| `converse::NkRequeteIA::outils` | `converse::NkAIRequest::tools` | field |
| `converse::NkRequeteIA::outilsNatifs` | `converse::NkAIRequest::nativeTools` | field |
| `converse::NkResultatHttpIA::annule` | `converse::NkAIHttpResult::cancelled` | field |
| `converse::NkResultatHttpIA::corps` | `converse::NkAIHttpResult::body` | field |
| `converse::NkResultatHttpIA::entetesReponse` | `converse::NkAIHttpResult::responseHeaders` | field |
| `converse::NkResultatHttpIA::erreur` | `converse::NkAIHttpResult::error` | field |
| `converse::NkResultatHttpIA::statut` | `converse::NkAIHttpResult::status` | field |
| `converse::NkSha256Flux::bloc` | `converse::NkSha256Stream::block` | field |
| `converse::NkSha256Flux::rempli` | `converse::NkSha256Stream::filled` | field |
| `converse::NkSha256Flux::rondes` | `converse::NkSha256Stream::rounds` | field |
| `converse::NkSondeIA::mTache` | `converse::NkAIProbe::mTask` | field |
| `converse::NkSpecification::exigences` | `converse::NkSpecification::requirements` | field |
| `converse::NkSpecification::nom` | `converse::NkSpecification::name` | field |
| `converse::NkSpecification::titre` | `converse::NkSpecification::title` | field |
| `converse::NkSpecification::tours` | `converse::NkSpecification::turns` | field |
| `converse::NkTacheChatIA::annule` | `converse::NkAIChatTask::cancelled` | field |
| `converse::NkTacheChatIA::cle` | `converse::NkAIChatTask::key` | field |
| `converse::NkTacheChatIA::etat` | `converse::NkAIChatTask::state` | field |
| `converse::NkTacheChatIA::morceaux` | `converse::NkAIChatTask::chunks` | field |
| `converse::NkTacheChatIA::reglages` | `converse::NkAIChatTask::settings` | field |
| `converse::NkTacheChatIA::reponse` | `converse::NkAIChatTask::response` | field |
| `converse::NkTacheChatIA::requete` | `converse::NkAIChatTask::request` | field |
| `converse::NkTacheChatIA::texte` | `converse::NkAIChatTask::text` | field |
| `converse::NkTacheChatIA::verrou` | `converse::NkAIChatTask::lock` | field |
| `converse::NkTacheIA::annule` | `converse::NkAITask::cancelled` | field |
| `converse::NkTacheIA::dorsal` | `converse::NkAITask::backend` | field |
| `converse::NkTacheIA::erreur` | `converse::NkAITask::error` | field |
| `converse::NkTacheIA::etat` | `converse::NkAITask::state` | field |
| `converse::NkTacheIA::invite` | `converse::NkAITask::prompt` | field |
| `converse::NkTacheIA::sortie` | `converse::NkAITask::output` | field |
| `converse::NkTacheSondeIA::cle` | `converse::NkAIProbeTask::key` | field |
| `converse::NkTacheSondeIA::fini` | `converse::NkAIProbeTask::finished` | field |
| `converse::NkTacheSondeIA::modeles` | `converse::NkAIProbeTask::models` | field |
| `converse::NkTacheSondeIA::reglages` | `converse::NkAIProbeTask::settings` | field |
| `converse::NkTacheSondeIA::tester` | `converse::NkAIProbeTask::test` | field |
| `converse::outilsdetail::Etat::accordes` | `converse::toolsdetail::State::granted` | field |
| `converse::outilsdetail::Etat::lancements` | `converse::toolsdetail::State::launches` | field |
| `converse::outilsdetail::Etat::nAccordes` | `converse::toolsdetail::State::nGranted` | field |
| `converse::outilsdetail::Etat::nRemplaces` | `converse::toolsdetail::State::nReplaced` | field |
| `converse::outilsdetail::Etat::remplacesId` | `converse::toolsdetail::State::replacedId` | field |
| `converse::outilsdetail::Etat::remplacesPar` | `converse::toolsdetail::State::replacedBy` | field |
| `converse::protocoles::Decodeur::appels` | `converse::protocols::Decoder::calls` | field |
| `converse::protocoles::Decodeur::erreur` | `converse::protocols::Decoder::error` | field |
| `converse::protocoles::Decodeur::fini` | `converse::protocols::Decoder::finished` | field |
| `converse::protocoles::Decodeur::finRaison` | `converse::protocols::Decoder::finishReason` | field |
| `converse::protocoles::Decodeur::genre` | `converse::protocols::Decoder::kind` | field |
| `converse::protocoles::Decodeur::jetonsEntree` | `converse::protocols::Decoder::inputTokens` | field |
| `converse::protocoles::Decodeur::jetonsSortie` | `converse::protocols::Decoder::outputTokens` | field |
| `converse::protocoles::Decodeur::lignes` | `converse::protocols::Decoder::lines` | field |
| `converse::protocoles::Decodeur::reste` | `converse::protocols::Decoder::remaining` | field |
| `converse::protocoles::Decodeur::surTexte` | `converse::protocols::Decoder::onText` | field |
| `converse::protocoles::Decodeur::texte` | `converse::protocols::Decoder::text` | field |
| `converse::mcpdetail::kAncienne` | `converse::mcpdetail::kOld` | variable |
| `converse::mcpdetail::kModerne` | `converse::mcpdetail::kModern` | variable |
| `converse::NK_IA_SERVICE_PORT` | `converse::NK_AI_SERVICE_PORT` | variable |

## The renamed headers

| Former path | New path |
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
