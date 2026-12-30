/**
 * @file NkLegacyNamesNKConverse.h
 * @brief Les anciens noms publics du module NKConverse, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKCONVERSE_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKCONVERSE_H__

#define NK_AIDiagnosis_Ok NK_AIDiagnosis_OK
#define NK_ANTHROPIC NK_ProviderKind_Anthropic
#define NK_ATTENTE NK_OAuthDeviceState_Pending
#define NK_CLAUDE_CLI NK_ProviderKind_Claude_Cli
#define NK_CLE_ABSENTE NK_AIDiagnosis_No_Key
#define NK_CLE_REFUSEE NK_AIDiagnosis_Key_Refused
#define NK_DELAI NK_AIDiagnosis_Timeout
#define NK_EXPIRE NK_OAuthDeviceState_Expired
#define NK_IA_SERVICE_PORT NK_AI_SERVICE_PORT
#define NK_ILLISIBLE NK_AIDiagnosis_Unreadable
#define NK_JsonKind_Array NK_JsonDoc_Array
#define NK_JsonKind_Boolean NK_JsonDoc_Boolean
#define NK_JsonKind_Null NK_JsonDoc_Null
#define NK_JsonKind_Number NK_JsonDoc_Number
#define NK_JsonKind_Object NK_JsonDoc_Object
#define NK_JsonKind_String NK_JsonDoc_String
#define NK_MODELE_ABSENT NK_AIDiagnosis_No_Model
#define NK_NATIFS NK_ToolMode_Native
#define NK_OPENAI NK_ProviderKind_OpenAI
#define NK_OUTILS_REFUSES NK_AIDiagnosis_Tools_Refused
#define NK_PORTABLE NK_AIStoreSource_Portable
#define NK_PRET NK_OAuthDeviceState_Ready
#define NK_PROCESSUS NK_ProviderKind_Process
#define NK_RALENTIR NK_OAuthDeviceState_Slow_Down
#define NK_REFUSE NK_OAuthDeviceState_Refused
#define NK_SERVEUR_ABSENT NK_AIDiagnosis_No_Server
#define NK_TRANSPORT_ABSENT NK_AIDiagnosis_No_Transport
#define NkAdresseParDefaut NkDefaultAddress
#define NkAntConnexion NkAntConnection
#define NkAntConnexionSonder NkAntProbeConnection
#define NkAntJeton NkAntToken
#define NkAppelOutil NkToolCall
#define NkClaudeAvertissement NkClaudeWarning
#define NkClaudeCompteConnecte NkClaudeConnectedAccount
#define NkClaudeCompteDir NkClaudeAccountDir
#define NkClaudeComptes NkClaudeAccounts
#define NkClaudeComptesRacine NkClaudeAccountsRoot
#define NkClaudeEtat NkClaudeState
#define NkClaudeExeNatif NkClaudeNativeExe
#define NkConverseBackendConserve NkConverseBackendCanned
#define NkConverseBackendFichier NkConverseBackendFile
#define NkConverseBackendOutilCli NkConverseBackendCliTool
#define NkConverseBackendProcessus NkConverseBackendProcess
#define NkConverseBase64Fichier NkConverseBase64File
#define NkConverseClaudeModeles NkConverseClaudeModels
#define NkConverseDecrireModele NkConverseDescribeModel
#define NkConverseLanceurApp NkConverseAppLauncher
#define NkConverseModeleInfo NkConverseModelInfo
#define NkConverseOllamaCharge NkConverseOllamaLoaded
#define NkConverseOllamaModeles NkConverseOllamaModels
#define NkConversePoserLanceur NkConverseSetLauncher
#define NkConverseTour NkConverseTurn
#define NkDesechapper NkUnescape
#define NkDiagIA NkAIDiagnosis
#define NkDiagIANom NkAIDiagnosisName
#define NkDorsalLent NkSlowBackend
#define NkEchapper NkEscape
#define NkEnteteIA NkAIHeader
#define NkEnvoiAsync NkAsyncSend
#define NkEnvoiChatIA NkAIChatSend
#define NkEtatChatIA NkAIChatState
#define NkEtatTache NkTaskState
#define NkEtatTacheNom NkTaskStateName
#define NkFauxServeurIA NkFakeAIServer
#define NkFluxHttpIA NkAIHttpStream
#define NkGenreFournisseur NkProviderKind
#define NkGenreFournisseurAide NkProviderKindHelp
#define NkGenreFournisseurCle NkProviderKindKey
#define NkGenreFournisseurDeCle NkProviderKindFromKey
#define NkGenreFournisseurNom NkProviderKindName
#define NkHttpIA NkAIHttp
#define NkIaAppliquerMagasin NkAIApplyStore
#define NkIaBilanMigration NkAIMigrationReport
#define NkIaCandidatLocal NkAILocalCandidate
#define NkIaCandidatsLocaux NkAILocalCandidates
#define NkIaCheminCle NkAIKeyPath
#define NkIaChercherModeles NkAISearchModels
#define NkIaCoffre NkAIVault
#define NkIaCoffreActif NkAIActiveVault
#define NkIaCoffreApp NkAIAppVault
#define NkIaCoffreEcrireVerifie NkAIVaultWriteVerified
#define NkIaCommandeNKIa NkAINKIaCommand
#define NkIaConsigneOutilsTexte NkAITextToolsInstruction
#define NkIaDeclarerModele NkAIDeclareModel
#define NkIaDefautLocal NkAILocalDefault
#define NkIaDefautReglage NkAIDefaultSetting
#define NkIaDemandeService NkAIServiceRequest
#define NkIaDetecterLocaux NkAIDetectLocal
#define NkIaDetecterParmi NkAIDetectAmong
#define NkIaDiagnostiquer NkAIDiagnose
#define NkIaDiscuter NkAIChat
#define NkIaDossier NkAIFolder
#define NkIaDossierMagasin NkAIStoreFolder
#define NkIaDossierUtilisateur NkAIUserFolder
#define NkIaEcrireCle NkAIWriteKey
#define NkIaEcrireDefaut NkAIWriteDefault
#define NkIaEcrireManifeste NkAIWriteManifest
#define NkIaEcrireReglages NkAIWriteSettings
#define NkIaFichierModele NkAIModelFile
#define NkIaFichierService NkAIServiceFile
#define NkIaFournisseursParDefaut NkAIDefaultProviders
#define NkIaGabaritDuMagasin NkAIStoreTemplate
#define NkIaIdSur NkAISafeId
#define NkIaIsolerMagasin NkAIIsolateStore
#define NkIaLancerService NkAILaunchService
#define NkIaLireCle NkAIReadKey
#define NkIaLireFichierService NkAIReadServiceFile
#define NkIaLireManifeste NkAIReadManifest
#define NkIaLireReglages NkAIReadSettings
#define NkIaLireValeur NkAIReadValue
#define NkIaListerModeles NkAIListModels
#define NkIaMagasinDossiers NkAIStoreFolders
#define NkIaMagasinOllama NkAIOllamaStore
#define NkIaMagasinUtilisateur NkAIUserStore
#define NkIaMasquerCle NkAIMaskKey
#define NkIaMessageService NkAIServiceMessage
#define NkIaMigrerClesAuCoffre NkAIMigrateKeysToVault
#define NkIaModele NkAIModel
#define NkIaModeleLocalParDefaut NkAIDefaultLocalModel
#define NkIaModeleParDefaut NkAIDefaultModel
#define NkIaModeleParDefautDuMagasin NkAIStoreDefaultModel
#define NkIaMoteur NkAIEngine
#define NkIaMoteurCommande NkAICommandEngine
#define NkIaMoteurEssai NkAITestEngine
#define NkIaMoteurOllama NkAIOllamaEngine
#define NkIaNomCoffre NkAIVaultName
#define NkIaNomEtiquette NkAILabelName
#define NkIaOutilsDuTexte NkAIToolsFromText
#define NkIaOutilsNatifs NkAINativeTools
#define NkIaPidCourant NkAICurrentPid
#define NkIaPoserCoffre NkAISetVault
#define NkIaProcessusResident NkAIResidentProcess
#define NkIaProcessusVivant NkAIProcessAlive
#define NkIaReglageMagasin NkAIStoreSetting
#define NkIaResoudreModeles NkAIResolveModels
#define NkIaService NkAIService
#define NkIaServiceAdresse NkAIServiceAddress
#define NkIaSourceMagasin NkAIStoreSource
#define NkIaSourceMagasinNom NkAIStoreSourceName
#define NkIaSurMorceau NkAIOnChunk
#define NkIaTesterConnexion NkAITestConnection
#define NkIaTexteSansOutils NkAITextWithoutTools
#define NkIaTranscription NkAITranscription
#define NkIaTrouverModele NkAIFindModel
#define NkIaVariablePosee NkAIIsVariableSet
#define NkJsonChaine NkJsonString
#define NkJsonEchapper NkJsonEscape
#define NkLanceurEntree NkLauncherEntry
#define NkMcpEssayer NkMcpTry
#define NkMcpOutil NkMcpTool
#define NkMcpRessource NkMcpResource
#define NkMessageIA NkAIMessage
#define NkModeOutils NkToolMode
#define NkModeOutilsCle NkToolModeKey
#define NkOAuthAppareilDemander NkOAuthDeviceRequest
#define NkOAuthAppareilSonder NkOAuthDeviceProbe
#define NkOAuthAppareilSonderKit NkOAuthDeviceProbeKit
#define NkOAuthEchangerCodePkce NkOAuthExchangeCodePkce
#define NkOAuthEchangerCodeStandard NkOAuthExchangeCodeStandard
#define NkOAuthEtatAppareil NkOAuthDeviceState
#define NkOAuthRetourApp NkOAuthAppCallback
#define NkOAuthRetourArreter NkOAuthStopCallback
#define NkOAuthRetourDemarrer NkOAuthStartCallback
#define NkOAuthRetourLocal NkOAuthLocalCallback
#define NkOAuthRetourSonder NkOAuthProbeCallback
#define NkOutilCli NkCliTool
#define NkOutilCliAccorde NkCliToolGranted
#define NkOutilCliAccorder NkCliToolGrant
#define NkOutilCliLancements NkCliToolLaunches
#define NkOutilCliRemplacer NkCliToolReplace
#define NkOutilCliRetirer NkCliToolRemove
#define NkOutilCliTrouver NkCliToolFind
#define NkOutilCliVerifier NkCliToolVerify
#define NkOutilIA NkAITool
#define NkOutilsCli NkCliTools
#define NkQui NkSpeaker
#define NkQuiNom NkSpeakerName
#define NkQuiParse NkSpeakerParse
#define NkReglagesFournisseur NkProviderSettings
#define NkReponseIA NkAIResponse
#define NkRequeteHttpIA NkAIHttpRequest
#define NkRequeteIA NkAIRequest
#define NkResultatHttpIA NkAIHttpResult
#define NkRoleIA NkAIRole
#define NkSha256Fichier NkSha256File
#define NkSha256Flux NkSha256Stream
#define NkSha256Texte NkSha256Text
#define NkSondeIA NkAIProbe
#define NkTacheChatIA NkAIChatTask
#define NkTacheIA NkAITask
#define NkTacheSondeIA NkAIProbeTask
#define NkTravailChatIA NkAIChatWork
#define NkTravailIA NkAIWork

#if defined(__clang__)
#pragma clang deprecated(NK_AIDiagnosis_Ok, "ancien nom, remplacé par NK_AIDiagnosis_OK")
#pragma clang deprecated(NK_ANTHROPIC, "ancien nom, remplacé par NK_ProviderKind_Anthropic")
#pragma clang deprecated(NK_ATTENTE, "ancien nom, remplacé par NK_OAuthDeviceState_Pending")
#pragma clang deprecated(NK_CLAUDE_CLI, "ancien nom, remplacé par NK_ProviderKind_Claude_Cli")
#pragma clang deprecated(NK_CLE_ABSENTE, "ancien nom, remplacé par NK_AIDiagnosis_No_Key")
#pragma clang deprecated(NK_CLE_REFUSEE, "ancien nom, remplacé par NK_AIDiagnosis_Key_Refused")
#pragma clang deprecated(NK_DELAI, "ancien nom, remplacé par NK_AIDiagnosis_Timeout")
#pragma clang deprecated(NK_EXPIRE, "ancien nom, remplacé par NK_OAuthDeviceState_Expired")
#pragma clang deprecated(NK_IA_SERVICE_PORT, "ancien nom, remplacé par NK_AI_SERVICE_PORT")
#pragma clang deprecated(NK_ILLISIBLE, "ancien nom, remplacé par NK_AIDiagnosis_Unreadable")
#pragma clang deprecated(NK_JsonKind_Array, "ancien nom, remplacé par NK_JsonDoc_Array")
#pragma clang deprecated(NK_JsonKind_Boolean, "ancien nom, remplacé par NK_JsonDoc_Boolean")
#pragma clang deprecated(NK_JsonKind_Null, "ancien nom, remplacé par NK_JsonDoc_Null")
#pragma clang deprecated(NK_JsonKind_Number, "ancien nom, remplacé par NK_JsonDoc_Number")
#pragma clang deprecated(NK_JsonKind_Object, "ancien nom, remplacé par NK_JsonDoc_Object")
#pragma clang deprecated(NK_JsonKind_String, "ancien nom, remplacé par NK_JsonDoc_String")
#pragma clang deprecated(NK_MODELE_ABSENT, "ancien nom, remplacé par NK_AIDiagnosis_No_Model")
#pragma clang deprecated(NK_NATIFS, "ancien nom, remplacé par NK_ToolMode_Native")
#pragma clang deprecated(NK_OPENAI, "ancien nom, remplacé par NK_ProviderKind_OpenAI")
#pragma clang deprecated(NK_OUTILS_REFUSES, "ancien nom, remplacé par NK_AIDiagnosis_Tools_Refused")
#pragma clang deprecated(NK_PORTABLE, "ancien nom, remplacé par NK_AIStoreSource_Portable")
#pragma clang deprecated(NK_PRET, "ancien nom, remplacé par NK_OAuthDeviceState_Ready")
#pragma clang deprecated(NK_PROCESSUS, "ancien nom, remplacé par NK_ProviderKind_Process")
#pragma clang deprecated(NK_RALENTIR, "ancien nom, remplacé par NK_OAuthDeviceState_Slow_Down")
#pragma clang deprecated(NK_REFUSE, "ancien nom, remplacé par NK_OAuthDeviceState_Refused")
#pragma clang deprecated(NK_SERVEUR_ABSENT, "ancien nom, remplacé par NK_AIDiagnosis_No_Server")
#pragma clang deprecated(NK_TRANSPORT_ABSENT, "ancien nom, remplacé par NK_AIDiagnosis_No_Transport")
#pragma clang deprecated(NkAdresseParDefaut, "ancien nom, remplacé par NkDefaultAddress")
#pragma clang deprecated(NkAntConnexion, "ancien nom, remplacé par NkAntConnection")
#pragma clang deprecated(NkAntConnexionSonder, "ancien nom, remplacé par NkAntProbeConnection")
#pragma clang deprecated(NkAntJeton, "ancien nom, remplacé par NkAntToken")
#pragma clang deprecated(NkAppelOutil, "ancien nom, remplacé par NkToolCall")
#pragma clang deprecated(NkClaudeAvertissement, "ancien nom, remplacé par NkClaudeWarning")
#pragma clang deprecated(NkClaudeCompteConnecte, "ancien nom, remplacé par NkClaudeConnectedAccount")
#pragma clang deprecated(NkClaudeCompteDir, "ancien nom, remplacé par NkClaudeAccountDir")
#pragma clang deprecated(NkClaudeComptes, "ancien nom, remplacé par NkClaudeAccounts")
#pragma clang deprecated(NkClaudeComptesRacine, "ancien nom, remplacé par NkClaudeAccountsRoot")
#pragma clang deprecated(NkClaudeEtat, "ancien nom, remplacé par NkClaudeState")
#pragma clang deprecated(NkClaudeExeNatif, "ancien nom, remplacé par NkClaudeNativeExe")
#pragma clang deprecated(NkConverseBackendConserve, "ancien nom, remplacé par NkConverseBackendCanned")
#pragma clang deprecated(NkConverseBackendFichier, "ancien nom, remplacé par NkConverseBackendFile")
#pragma clang deprecated(NkConverseBackendOutilCli, "ancien nom, remplacé par NkConverseBackendCliTool")
#pragma clang deprecated(NkConverseBackendProcessus, "ancien nom, remplacé par NkConverseBackendProcess")
#pragma clang deprecated(NkConverseBase64Fichier, "ancien nom, remplacé par NkConverseBase64File")
#pragma clang deprecated(NkConverseClaudeModeles, "ancien nom, remplacé par NkConverseClaudeModels")
#pragma clang deprecated(NkConverseDecrireModele, "ancien nom, remplacé par NkConverseDescribeModel")
#pragma clang deprecated(NkConverseLanceurApp, "ancien nom, remplacé par NkConverseAppLauncher")
#pragma clang deprecated(NkConverseModeleInfo, "ancien nom, remplacé par NkConverseModelInfo")
#pragma clang deprecated(NkConverseOllamaCharge, "ancien nom, remplacé par NkConverseOllamaLoaded")
#pragma clang deprecated(NkConverseOllamaModeles, "ancien nom, remplacé par NkConverseOllamaModels")
#pragma clang deprecated(NkConversePoserLanceur, "ancien nom, remplacé par NkConverseSetLauncher")
#pragma clang deprecated(NkConverseTour, "ancien nom, remplacé par NkConverseTurn")
#pragma clang deprecated(NkDesechapper, "ancien nom, remplacé par NkUnescape")
#pragma clang deprecated(NkDiagIA, "ancien nom, remplacé par NkAIDiagnosis")
#pragma clang deprecated(NkDiagIANom, "ancien nom, remplacé par NkAIDiagnosisName")
#pragma clang deprecated(NkDorsalLent, "ancien nom, remplacé par NkSlowBackend")
#pragma clang deprecated(NkEchapper, "ancien nom, remplacé par NkEscape")
#pragma clang deprecated(NkEnteteIA, "ancien nom, remplacé par NkAIHeader")
#pragma clang deprecated(NkEnvoiAsync, "ancien nom, remplacé par NkAsyncSend")
#pragma clang deprecated(NkEnvoiChatIA, "ancien nom, remplacé par NkAIChatSend")
#pragma clang deprecated(NkEtatChatIA, "ancien nom, remplacé par NkAIChatState")
#pragma clang deprecated(NkEtatTache, "ancien nom, remplacé par NkTaskState")
#pragma clang deprecated(NkEtatTacheNom, "ancien nom, remplacé par NkTaskStateName")
#pragma clang deprecated(NkFauxServeurIA, "ancien nom, remplacé par NkFakeAIServer")
#pragma clang deprecated(NkFluxHttpIA, "ancien nom, remplacé par NkAIHttpStream")
#pragma clang deprecated(NkGenreFournisseur, "ancien nom, remplacé par NkProviderKind")
#pragma clang deprecated(NkGenreFournisseurAide, "ancien nom, remplacé par NkProviderKindHelp")
#pragma clang deprecated(NkGenreFournisseurCle, "ancien nom, remplacé par NkProviderKindKey")
#pragma clang deprecated(NkGenreFournisseurDeCle, "ancien nom, remplacé par NkProviderKindFromKey")
#pragma clang deprecated(NkGenreFournisseurNom, "ancien nom, remplacé par NkProviderKindName")
#pragma clang deprecated(NkHttpIA, "ancien nom, remplacé par NkAIHttp")
#pragma clang deprecated(NkIaAppliquerMagasin, "ancien nom, remplacé par NkAIApplyStore")
#pragma clang deprecated(NkIaBilanMigration, "ancien nom, remplacé par NkAIMigrationReport")
#pragma clang deprecated(NkIaCandidatLocal, "ancien nom, remplacé par NkAILocalCandidate")
#pragma clang deprecated(NkIaCandidatsLocaux, "ancien nom, remplacé par NkAILocalCandidates")
#pragma clang deprecated(NkIaCheminCle, "ancien nom, remplacé par NkAIKeyPath")
#pragma clang deprecated(NkIaChercherModeles, "ancien nom, remplacé par NkAISearchModels")
#pragma clang deprecated(NkIaCoffre, "ancien nom, remplacé par NkAIVault")
#pragma clang deprecated(NkIaCoffreActif, "ancien nom, remplacé par NkAIActiveVault")
#pragma clang deprecated(NkIaCoffreApp, "ancien nom, remplacé par NkAIAppVault")
#pragma clang deprecated(NkIaCoffreEcrireVerifie, "ancien nom, remplacé par NkAIVaultWriteVerified")
#pragma clang deprecated(NkIaCommandeNKIa, "ancien nom, remplacé par NkAINKIaCommand")
#pragma clang deprecated(NkIaConsigneOutilsTexte, "ancien nom, remplacé par NkAITextToolsInstruction")
#pragma clang deprecated(NkIaDeclarerModele, "ancien nom, remplacé par NkAIDeclareModel")
#pragma clang deprecated(NkIaDefautLocal, "ancien nom, remplacé par NkAILocalDefault")
#pragma clang deprecated(NkIaDefautReglage, "ancien nom, remplacé par NkAIDefaultSetting")
#pragma clang deprecated(NkIaDemandeService, "ancien nom, remplacé par NkAIServiceRequest")
#pragma clang deprecated(NkIaDetecterLocaux, "ancien nom, remplacé par NkAIDetectLocal")
#pragma clang deprecated(NkIaDetecterParmi, "ancien nom, remplacé par NkAIDetectAmong")
#pragma clang deprecated(NkIaDiagnostiquer, "ancien nom, remplacé par NkAIDiagnose")
#pragma clang deprecated(NkIaDiscuter, "ancien nom, remplacé par NkAIChat")
#pragma clang deprecated(NkIaDossier, "ancien nom, remplacé par NkAIFolder")
#pragma clang deprecated(NkIaDossierMagasin, "ancien nom, remplacé par NkAIStoreFolder")
#pragma clang deprecated(NkIaDossierUtilisateur, "ancien nom, remplacé par NkAIUserFolder")
#pragma clang deprecated(NkIaEcrireCle, "ancien nom, remplacé par NkAIWriteKey")
#pragma clang deprecated(NkIaEcrireDefaut, "ancien nom, remplacé par NkAIWriteDefault")
#pragma clang deprecated(NkIaEcrireManifeste, "ancien nom, remplacé par NkAIWriteManifest")
#pragma clang deprecated(NkIaEcrireReglages, "ancien nom, remplacé par NkAIWriteSettings")
#pragma clang deprecated(NkIaFichierModele, "ancien nom, remplacé par NkAIModelFile")
#pragma clang deprecated(NkIaFichierService, "ancien nom, remplacé par NkAIServiceFile")
#pragma clang deprecated(NkIaFournisseursParDefaut, "ancien nom, remplacé par NkAIDefaultProviders")
#pragma clang deprecated(NkIaGabaritDuMagasin, "ancien nom, remplacé par NkAIStoreTemplate")
#pragma clang deprecated(NkIaIdSur, "ancien nom, remplacé par NkAISafeId")
#pragma clang deprecated(NkIaIsolerMagasin, "ancien nom, remplacé par NkAIIsolateStore")
#pragma clang deprecated(NkIaLancerService, "ancien nom, remplacé par NkAILaunchService")
#pragma clang deprecated(NkIaLireCle, "ancien nom, remplacé par NkAIReadKey")
#pragma clang deprecated(NkIaLireFichierService, "ancien nom, remplacé par NkAIReadServiceFile")
#pragma clang deprecated(NkIaLireManifeste, "ancien nom, remplacé par NkAIReadManifest")
#pragma clang deprecated(NkIaLireReglages, "ancien nom, remplacé par NkAIReadSettings")
#pragma clang deprecated(NkIaLireValeur, "ancien nom, remplacé par NkAIReadValue")
#pragma clang deprecated(NkIaListerModeles, "ancien nom, remplacé par NkAIListModels")
#pragma clang deprecated(NkIaMagasinDossiers, "ancien nom, remplacé par NkAIStoreFolders")
#pragma clang deprecated(NkIaMagasinOllama, "ancien nom, remplacé par NkAIOllamaStore")
#pragma clang deprecated(NkIaMagasinUtilisateur, "ancien nom, remplacé par NkAIUserStore")
#pragma clang deprecated(NkIaMasquerCle, "ancien nom, remplacé par NkAIMaskKey")
#pragma clang deprecated(NkIaMessageService, "ancien nom, remplacé par NkAIServiceMessage")
#pragma clang deprecated(NkIaMigrerClesAuCoffre, "ancien nom, remplacé par NkAIMigrateKeysToVault")
#pragma clang deprecated(NkIaModele, "ancien nom, remplacé par NkAIModel")
#pragma clang deprecated(NkIaModeleLocalParDefaut, "ancien nom, remplacé par NkAIDefaultLocalModel")
#pragma clang deprecated(NkIaModeleParDefaut, "ancien nom, remplacé par NkAIDefaultModel")
#pragma clang deprecated(NkIaModeleParDefautDuMagasin, "ancien nom, remplacé par NkAIStoreDefaultModel")
#pragma clang deprecated(NkIaMoteur, "ancien nom, remplacé par NkAIEngine")
#pragma clang deprecated(NkIaMoteurCommande, "ancien nom, remplacé par NkAICommandEngine")
#pragma clang deprecated(NkIaMoteurEssai, "ancien nom, remplacé par NkAITestEngine")
#pragma clang deprecated(NkIaMoteurOllama, "ancien nom, remplacé par NkAIOllamaEngine")
#pragma clang deprecated(NkIaNomCoffre, "ancien nom, remplacé par NkAIVaultName")
#pragma clang deprecated(NkIaNomEtiquette, "ancien nom, remplacé par NkAILabelName")
#pragma clang deprecated(NkIaOutilsDuTexte, "ancien nom, remplacé par NkAIToolsFromText")
#pragma clang deprecated(NkIaOutilsNatifs, "ancien nom, remplacé par NkAINativeTools")
#pragma clang deprecated(NkIaPidCourant, "ancien nom, remplacé par NkAICurrentPid")
#pragma clang deprecated(NkIaPoserCoffre, "ancien nom, remplacé par NkAISetVault")
#pragma clang deprecated(NkIaProcessusResident, "ancien nom, remplacé par NkAIResidentProcess")
#pragma clang deprecated(NkIaProcessusVivant, "ancien nom, remplacé par NkAIProcessAlive")
#pragma clang deprecated(NkIaReglageMagasin, "ancien nom, remplacé par NkAIStoreSetting")
#pragma clang deprecated(NkIaResoudreModeles, "ancien nom, remplacé par NkAIResolveModels")
#pragma clang deprecated(NkIaService, "ancien nom, remplacé par NkAIService")
#pragma clang deprecated(NkIaServiceAdresse, "ancien nom, remplacé par NkAIServiceAddress")
#pragma clang deprecated(NkIaSourceMagasin, "ancien nom, remplacé par NkAIStoreSource")
#pragma clang deprecated(NkIaSourceMagasinNom, "ancien nom, remplacé par NkAIStoreSourceName")
#pragma clang deprecated(NkIaSurMorceau, "ancien nom, remplacé par NkAIOnChunk")
#pragma clang deprecated(NkIaTesterConnexion, "ancien nom, remplacé par NkAITestConnection")
#pragma clang deprecated(NkIaTexteSansOutils, "ancien nom, remplacé par NkAITextWithoutTools")
#pragma clang deprecated(NkIaTranscription, "ancien nom, remplacé par NkAITranscription")
#pragma clang deprecated(NkIaTrouverModele, "ancien nom, remplacé par NkAIFindModel")
#pragma clang deprecated(NkIaVariablePosee, "ancien nom, remplacé par NkAIIsVariableSet")
#pragma clang deprecated(NkJsonChaine, "ancien nom, remplacé par NkJsonString")
#pragma clang deprecated(NkJsonEchapper, "ancien nom, remplacé par NkJsonEscape")
#pragma clang deprecated(NkLanceurEntree, "ancien nom, remplacé par NkLauncherEntry")
#pragma clang deprecated(NkMcpEssayer, "ancien nom, remplacé par NkMcpTry")
#pragma clang deprecated(NkMcpOutil, "ancien nom, remplacé par NkMcpTool")
#pragma clang deprecated(NkMcpRessource, "ancien nom, remplacé par NkMcpResource")
#pragma clang deprecated(NkMessageIA, "ancien nom, remplacé par NkAIMessage")
#pragma clang deprecated(NkModeOutils, "ancien nom, remplacé par NkToolMode")
#pragma clang deprecated(NkModeOutilsCle, "ancien nom, remplacé par NkToolModeKey")
#pragma clang deprecated(NkOAuthAppareilDemander, "ancien nom, remplacé par NkOAuthDeviceRequest")
#pragma clang deprecated(NkOAuthAppareilSonder, "ancien nom, remplacé par NkOAuthDeviceProbe")
#pragma clang deprecated(NkOAuthAppareilSonderKit, "ancien nom, remplacé par NkOAuthDeviceProbeKit")
#pragma clang deprecated(NkOAuthEchangerCodePkce, "ancien nom, remplacé par NkOAuthExchangeCodePkce")
#pragma clang deprecated(NkOAuthEchangerCodeStandard, "ancien nom, remplacé par NkOAuthExchangeCodeStandard")
#pragma clang deprecated(NkOAuthEtatAppareil, "ancien nom, remplacé par NkOAuthDeviceState")
#pragma clang deprecated(NkOAuthRetourApp, "ancien nom, remplacé par NkOAuthAppCallback")
#pragma clang deprecated(NkOAuthRetourArreter, "ancien nom, remplacé par NkOAuthStopCallback")
#pragma clang deprecated(NkOAuthRetourDemarrer, "ancien nom, remplacé par NkOAuthStartCallback")
#pragma clang deprecated(NkOAuthRetourLocal, "ancien nom, remplacé par NkOAuthLocalCallback")
#pragma clang deprecated(NkOAuthRetourSonder, "ancien nom, remplacé par NkOAuthProbeCallback")
#pragma clang deprecated(NkOutilCli, "ancien nom, remplacé par NkCliTool")
#pragma clang deprecated(NkOutilCliAccorde, "ancien nom, remplacé par NkCliToolGranted")
#pragma clang deprecated(NkOutilCliAccorder, "ancien nom, remplacé par NkCliToolGrant")
#pragma clang deprecated(NkOutilCliLancements, "ancien nom, remplacé par NkCliToolLaunches")
#pragma clang deprecated(NkOutilCliRemplacer, "ancien nom, remplacé par NkCliToolReplace")
#pragma clang deprecated(NkOutilCliRetirer, "ancien nom, remplacé par NkCliToolRemove")
#pragma clang deprecated(NkOutilCliTrouver, "ancien nom, remplacé par NkCliToolFind")
#pragma clang deprecated(NkOutilCliVerifier, "ancien nom, remplacé par NkCliToolVerify")
#pragma clang deprecated(NkOutilIA, "ancien nom, remplacé par NkAITool")
#pragma clang deprecated(NkOutilsCli, "ancien nom, remplacé par NkCliTools")
#pragma clang deprecated(NkQui, "ancien nom, remplacé par NkSpeaker")
#pragma clang deprecated(NkQuiNom, "ancien nom, remplacé par NkSpeakerName")
#pragma clang deprecated(NkQuiParse, "ancien nom, remplacé par NkSpeakerParse")
#pragma clang deprecated(NkReglagesFournisseur, "ancien nom, remplacé par NkProviderSettings")
#pragma clang deprecated(NkReponseIA, "ancien nom, remplacé par NkAIResponse")
#pragma clang deprecated(NkRequeteHttpIA, "ancien nom, remplacé par NkAIHttpRequest")
#pragma clang deprecated(NkRequeteIA, "ancien nom, remplacé par NkAIRequest")
#pragma clang deprecated(NkResultatHttpIA, "ancien nom, remplacé par NkAIHttpResult")
#pragma clang deprecated(NkRoleIA, "ancien nom, remplacé par NkAIRole")
#pragma clang deprecated(NkSha256Fichier, "ancien nom, remplacé par NkSha256File")
#pragma clang deprecated(NkSha256Flux, "ancien nom, remplacé par NkSha256Stream")
#pragma clang deprecated(NkSha256Texte, "ancien nom, remplacé par NkSha256Text")
#pragma clang deprecated(NkSondeIA, "ancien nom, remplacé par NkAIProbe")
#pragma clang deprecated(NkTacheChatIA, "ancien nom, remplacé par NkAIChatTask")
#pragma clang deprecated(NkTacheIA, "ancien nom, remplacé par NkAITask")
#pragma clang deprecated(NkTacheSondeIA, "ancien nom, remplacé par NkAIProbeTask")
#pragma clang deprecated(NkTravailChatIA, "ancien nom, remplacé par NkAIChatWork")
#pragma clang deprecated(NkTravailIA, "ancien nom, remplacé par NkAIWork")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKCONVERSE_H__
