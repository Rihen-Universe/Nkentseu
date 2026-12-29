// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKConverse.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKConverse, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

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
#pragma clang deprecated(NK_AIDiagnosis_Ok, "ancien nom : NK_AIDiagnosis_OK")
#pragma clang deprecated(NK_ANTHROPIC, "ancien nom : NK_ProviderKind_Anthropic")
#pragma clang deprecated(NK_ATTENTE, "ancien nom : NK_OAuthDeviceState_Pending")
#pragma clang deprecated(NK_CLAUDE_CLI, "ancien nom : NK_ProviderKind_Claude_Cli")
#pragma clang deprecated(NK_CLE_ABSENTE, "ancien nom : NK_AIDiagnosis_No_Key")
#pragma clang deprecated(NK_CLE_REFUSEE, "ancien nom : NK_AIDiagnosis_Key_Refused")
#pragma clang deprecated(NK_DELAI, "ancien nom : NK_AIDiagnosis_Timeout")
#pragma clang deprecated(NK_EXPIRE, "ancien nom : NK_OAuthDeviceState_Expired")
#pragma clang deprecated(NK_IA_SERVICE_PORT, "ancien nom : NK_AI_SERVICE_PORT")
#pragma clang deprecated(NK_ILLISIBLE, "ancien nom : NK_AIDiagnosis_Unreadable")
#pragma clang deprecated(NK_JsonKind_Array, "ancien nom : NK_JsonDoc_Array")
#pragma clang deprecated(NK_JsonKind_Boolean, "ancien nom : NK_JsonDoc_Boolean")
#pragma clang deprecated(NK_JsonKind_Null, "ancien nom : NK_JsonDoc_Null")
#pragma clang deprecated(NK_JsonKind_Number, "ancien nom : NK_JsonDoc_Number")
#pragma clang deprecated(NK_JsonKind_Object, "ancien nom : NK_JsonDoc_Object")
#pragma clang deprecated(NK_JsonKind_String, "ancien nom : NK_JsonDoc_String")
#pragma clang deprecated(NK_MODELE_ABSENT, "ancien nom : NK_AIDiagnosis_No_Model")
#pragma clang deprecated(NK_NATIFS, "ancien nom : NK_ToolMode_Native")
#pragma clang deprecated(NK_OPENAI, "ancien nom : NK_ProviderKind_OpenAI")
#pragma clang deprecated(NK_OUTILS_REFUSES, "ancien nom : NK_AIDiagnosis_Tools_Refused")
#pragma clang deprecated(NK_PORTABLE, "ancien nom : NK_AIStoreSource_Portable")
#pragma clang deprecated(NK_PRET, "ancien nom : NK_OAuthDeviceState_Ready")
#pragma clang deprecated(NK_PROCESSUS, "ancien nom : NK_ProviderKind_Process")
#pragma clang deprecated(NK_RALENTIR, "ancien nom : NK_OAuthDeviceState_Slow_Down")
#pragma clang deprecated(NK_REFUSE, "ancien nom : NK_OAuthDeviceState_Refused")
#pragma clang deprecated(NK_SERVEUR_ABSENT, "ancien nom : NK_AIDiagnosis_No_Server")
#pragma clang deprecated(NK_TRANSPORT_ABSENT, "ancien nom : NK_AIDiagnosis_No_Transport")
#pragma clang deprecated(NkAdresseParDefaut, "ancien nom : NkDefaultAddress")
#pragma clang deprecated(NkAntConnexion, "ancien nom : NkAntConnection")
#pragma clang deprecated(NkAntConnexionSonder, "ancien nom : NkAntProbeConnection")
#pragma clang deprecated(NkAntJeton, "ancien nom : NkAntToken")
#pragma clang deprecated(NkAppelOutil, "ancien nom : NkToolCall")
#pragma clang deprecated(NkClaudeAvertissement, "ancien nom : NkClaudeWarning")
#pragma clang deprecated(NkClaudeCompteConnecte, "ancien nom : NkClaudeConnectedAccount")
#pragma clang deprecated(NkClaudeCompteDir, "ancien nom : NkClaudeAccountDir")
#pragma clang deprecated(NkClaudeComptes, "ancien nom : NkClaudeAccounts")
#pragma clang deprecated(NkClaudeComptesRacine, "ancien nom : NkClaudeAccountsRoot")
#pragma clang deprecated(NkClaudeEtat, "ancien nom : NkClaudeState")
#pragma clang deprecated(NkClaudeExeNatif, "ancien nom : NkClaudeNativeExe")
#pragma clang deprecated(NkConverseBackendConserve, "ancien nom : NkConverseBackendCanned")
#pragma clang deprecated(NkConverseBackendFichier, "ancien nom : NkConverseBackendFile")
#pragma clang deprecated(NkConverseBackendOutilCli, "ancien nom : NkConverseBackendCliTool")
#pragma clang deprecated(NkConverseBackendProcessus, "ancien nom : NkConverseBackendProcess")
#pragma clang deprecated(NkConverseBase64Fichier, "ancien nom : NkConverseBase64File")
#pragma clang deprecated(NkConverseClaudeModeles, "ancien nom : NkConverseClaudeModels")
#pragma clang deprecated(NkConverseDecrireModele, "ancien nom : NkConverseDescribeModel")
#pragma clang deprecated(NkConverseLanceurApp, "ancien nom : NkConverseAppLauncher")
#pragma clang deprecated(NkConverseModeleInfo, "ancien nom : NkConverseModelInfo")
#pragma clang deprecated(NkConverseOllamaCharge, "ancien nom : NkConverseOllamaLoaded")
#pragma clang deprecated(NkConverseOllamaModeles, "ancien nom : NkConverseOllamaModels")
#pragma clang deprecated(NkConversePoserLanceur, "ancien nom : NkConverseSetLauncher")
#pragma clang deprecated(NkConverseTour, "ancien nom : NkConverseTurn")
#pragma clang deprecated(NkDesechapper, "ancien nom : NkUnescape")
#pragma clang deprecated(NkDiagIA, "ancien nom : NkAIDiagnosis")
#pragma clang deprecated(NkDiagIANom, "ancien nom : NkAIDiagnosisName")
#pragma clang deprecated(NkDorsalLent, "ancien nom : NkSlowBackend")
#pragma clang deprecated(NkEchapper, "ancien nom : NkEscape")
#pragma clang deprecated(NkEnteteIA, "ancien nom : NkAIHeader")
#pragma clang deprecated(NkEnvoiAsync, "ancien nom : NkAsyncSend")
#pragma clang deprecated(NkEnvoiChatIA, "ancien nom : NkAIChatSend")
#pragma clang deprecated(NkEtatChatIA, "ancien nom : NkAIChatState")
#pragma clang deprecated(NkEtatTache, "ancien nom : NkTaskState")
#pragma clang deprecated(NkEtatTacheNom, "ancien nom : NkTaskStateName")
#pragma clang deprecated(NkFauxServeurIA, "ancien nom : NkFakeAIServer")
#pragma clang deprecated(NkFluxHttpIA, "ancien nom : NkAIHttpStream")
#pragma clang deprecated(NkGenreFournisseur, "ancien nom : NkProviderKind")
#pragma clang deprecated(NkGenreFournisseurAide, "ancien nom : NkProviderKindHelp")
#pragma clang deprecated(NkGenreFournisseurCle, "ancien nom : NkProviderKindKey")
#pragma clang deprecated(NkGenreFournisseurDeCle, "ancien nom : NkProviderKindFromKey")
#pragma clang deprecated(NkGenreFournisseurNom, "ancien nom : NkProviderKindName")
#pragma clang deprecated(NkHttpIA, "ancien nom : NkAIHttp")
#pragma clang deprecated(NkIaAppliquerMagasin, "ancien nom : NkAIApplyStore")
#pragma clang deprecated(NkIaBilanMigration, "ancien nom : NkAIMigrationReport")
#pragma clang deprecated(NkIaCandidatLocal, "ancien nom : NkAILocalCandidate")
#pragma clang deprecated(NkIaCandidatsLocaux, "ancien nom : NkAILocalCandidates")
#pragma clang deprecated(NkIaCheminCle, "ancien nom : NkAIKeyPath")
#pragma clang deprecated(NkIaChercherModeles, "ancien nom : NkAISearchModels")
#pragma clang deprecated(NkIaCoffre, "ancien nom : NkAIVault")
#pragma clang deprecated(NkIaCoffreActif, "ancien nom : NkAIActiveVault")
#pragma clang deprecated(NkIaCoffreApp, "ancien nom : NkAIAppVault")
#pragma clang deprecated(NkIaCoffreEcrireVerifie, "ancien nom : NkAIVaultWriteVerified")
#pragma clang deprecated(NkIaCommandeNKIa, "ancien nom : NkAINKIaCommand")
#pragma clang deprecated(NkIaConsigneOutilsTexte, "ancien nom : NkAITextToolsInstruction")
#pragma clang deprecated(NkIaDeclarerModele, "ancien nom : NkAIDeclareModel")
#pragma clang deprecated(NkIaDefautLocal, "ancien nom : NkAILocalDefault")
#pragma clang deprecated(NkIaDefautReglage, "ancien nom : NkAIDefaultSetting")
#pragma clang deprecated(NkIaDemandeService, "ancien nom : NkAIServiceRequest")
#pragma clang deprecated(NkIaDetecterLocaux, "ancien nom : NkAIDetectLocal")
#pragma clang deprecated(NkIaDetecterParmi, "ancien nom : NkAIDetectAmong")
#pragma clang deprecated(NkIaDiagnostiquer, "ancien nom : NkAIDiagnose")
#pragma clang deprecated(NkIaDiscuter, "ancien nom : NkAIChat")
#pragma clang deprecated(NkIaDossier, "ancien nom : NkAIFolder")
#pragma clang deprecated(NkIaDossierMagasin, "ancien nom : NkAIStoreFolder")
#pragma clang deprecated(NkIaDossierUtilisateur, "ancien nom : NkAIUserFolder")
#pragma clang deprecated(NkIaEcrireCle, "ancien nom : NkAIWriteKey")
#pragma clang deprecated(NkIaEcrireDefaut, "ancien nom : NkAIWriteDefault")
#pragma clang deprecated(NkIaEcrireManifeste, "ancien nom : NkAIWriteManifest")
#pragma clang deprecated(NkIaEcrireReglages, "ancien nom : NkAIWriteSettings")
#pragma clang deprecated(NkIaFichierModele, "ancien nom : NkAIModelFile")
#pragma clang deprecated(NkIaFichierService, "ancien nom : NkAIServiceFile")
#pragma clang deprecated(NkIaFournisseursParDefaut, "ancien nom : NkAIDefaultProviders")
#pragma clang deprecated(NkIaGabaritDuMagasin, "ancien nom : NkAIStoreTemplate")
#pragma clang deprecated(NkIaIdSur, "ancien nom : NkAISafeId")
#pragma clang deprecated(NkIaIsolerMagasin, "ancien nom : NkAIIsolateStore")
#pragma clang deprecated(NkIaLancerService, "ancien nom : NkAILaunchService")
#pragma clang deprecated(NkIaLireCle, "ancien nom : NkAIReadKey")
#pragma clang deprecated(NkIaLireFichierService, "ancien nom : NkAIReadServiceFile")
#pragma clang deprecated(NkIaLireManifeste, "ancien nom : NkAIReadManifest")
#pragma clang deprecated(NkIaLireReglages, "ancien nom : NkAIReadSettings")
#pragma clang deprecated(NkIaLireValeur, "ancien nom : NkAIReadValue")
#pragma clang deprecated(NkIaListerModeles, "ancien nom : NkAIListModels")
#pragma clang deprecated(NkIaMagasinDossiers, "ancien nom : NkAIStoreFolders")
#pragma clang deprecated(NkIaMagasinOllama, "ancien nom : NkAIOllamaStore")
#pragma clang deprecated(NkIaMagasinUtilisateur, "ancien nom : NkAIUserStore")
#pragma clang deprecated(NkIaMasquerCle, "ancien nom : NkAIMaskKey")
#pragma clang deprecated(NkIaMessageService, "ancien nom : NkAIServiceMessage")
#pragma clang deprecated(NkIaMigrerClesAuCoffre, "ancien nom : NkAIMigrateKeysToVault")
#pragma clang deprecated(NkIaModele, "ancien nom : NkAIModel")
#pragma clang deprecated(NkIaModeleLocalParDefaut, "ancien nom : NkAIDefaultLocalModel")
#pragma clang deprecated(NkIaModeleParDefaut, "ancien nom : NkAIDefaultModel")
#pragma clang deprecated(NkIaModeleParDefautDuMagasin, "ancien nom : NkAIStoreDefaultModel")
#pragma clang deprecated(NkIaMoteur, "ancien nom : NkAIEngine")
#pragma clang deprecated(NkIaMoteurCommande, "ancien nom : NkAICommandEngine")
#pragma clang deprecated(NkIaMoteurEssai, "ancien nom : NkAITestEngine")
#pragma clang deprecated(NkIaMoteurOllama, "ancien nom : NkAIOllamaEngine")
#pragma clang deprecated(NkIaNomCoffre, "ancien nom : NkAIVaultName")
#pragma clang deprecated(NkIaNomEtiquette, "ancien nom : NkAILabelName")
#pragma clang deprecated(NkIaOutilsDuTexte, "ancien nom : NkAIToolsFromText")
#pragma clang deprecated(NkIaOutilsNatifs, "ancien nom : NkAINativeTools")
#pragma clang deprecated(NkIaPidCourant, "ancien nom : NkAICurrentPid")
#pragma clang deprecated(NkIaPoserCoffre, "ancien nom : NkAISetVault")
#pragma clang deprecated(NkIaProcessusResident, "ancien nom : NkAIResidentProcess")
#pragma clang deprecated(NkIaProcessusVivant, "ancien nom : NkAIProcessAlive")
#pragma clang deprecated(NkIaReglageMagasin, "ancien nom : NkAIStoreSetting")
#pragma clang deprecated(NkIaResoudreModeles, "ancien nom : NkAIResolveModels")
#pragma clang deprecated(NkIaService, "ancien nom : NkAIService")
#pragma clang deprecated(NkIaServiceAdresse, "ancien nom : NkAIServiceAddress")
#pragma clang deprecated(NkIaSourceMagasin, "ancien nom : NkAIStoreSource")
#pragma clang deprecated(NkIaSourceMagasinNom, "ancien nom : NkAIStoreSourceName")
#pragma clang deprecated(NkIaSurMorceau, "ancien nom : NkAIOnChunk")
#pragma clang deprecated(NkIaTesterConnexion, "ancien nom : NkAITestConnection")
#pragma clang deprecated(NkIaTexteSansOutils, "ancien nom : NkAITextWithoutTools")
#pragma clang deprecated(NkIaTranscription, "ancien nom : NkAITranscription")
#pragma clang deprecated(NkIaTrouverModele, "ancien nom : NkAIFindModel")
#pragma clang deprecated(NkIaVariablePosee, "ancien nom : NkAIIsVariableSet")
#pragma clang deprecated(NkJsonChaine, "ancien nom : NkJsonString")
#pragma clang deprecated(NkJsonEchapper, "ancien nom : NkJsonEscape")
#pragma clang deprecated(NkLanceurEntree, "ancien nom : NkLauncherEntry")
#pragma clang deprecated(NkMcpEssayer, "ancien nom : NkMcpTry")
#pragma clang deprecated(NkMcpOutil, "ancien nom : NkMcpTool")
#pragma clang deprecated(NkMcpRessource, "ancien nom : NkMcpResource")
#pragma clang deprecated(NkMessageIA, "ancien nom : NkAIMessage")
#pragma clang deprecated(NkModeOutils, "ancien nom : NkToolMode")
#pragma clang deprecated(NkModeOutilsCle, "ancien nom : NkToolModeKey")
#pragma clang deprecated(NkOAuthAppareilDemander, "ancien nom : NkOAuthDeviceRequest")
#pragma clang deprecated(NkOAuthAppareilSonder, "ancien nom : NkOAuthDeviceProbe")
#pragma clang deprecated(NkOAuthAppareilSonderKit, "ancien nom : NkOAuthDeviceProbeKit")
#pragma clang deprecated(NkOAuthEchangerCodePkce, "ancien nom : NkOAuthExchangeCodePkce")
#pragma clang deprecated(NkOAuthEchangerCodeStandard, "ancien nom : NkOAuthExchangeCodeStandard")
#pragma clang deprecated(NkOAuthEtatAppareil, "ancien nom : NkOAuthDeviceState")
#pragma clang deprecated(NkOAuthRetourApp, "ancien nom : NkOAuthAppCallback")
#pragma clang deprecated(NkOAuthRetourArreter, "ancien nom : NkOAuthStopCallback")
#pragma clang deprecated(NkOAuthRetourDemarrer, "ancien nom : NkOAuthStartCallback")
#pragma clang deprecated(NkOAuthRetourLocal, "ancien nom : NkOAuthLocalCallback")
#pragma clang deprecated(NkOAuthRetourSonder, "ancien nom : NkOAuthProbeCallback")
#pragma clang deprecated(NkOutilCli, "ancien nom : NkCliTool")
#pragma clang deprecated(NkOutilCliAccorde, "ancien nom : NkCliToolGranted")
#pragma clang deprecated(NkOutilCliAccorder, "ancien nom : NkCliToolGrant")
#pragma clang deprecated(NkOutilCliLancements, "ancien nom : NkCliToolLaunches")
#pragma clang deprecated(NkOutilCliRemplacer, "ancien nom : NkCliToolReplace")
#pragma clang deprecated(NkOutilCliRetirer, "ancien nom : NkCliToolRemove")
#pragma clang deprecated(NkOutilCliTrouver, "ancien nom : NkCliToolFind")
#pragma clang deprecated(NkOutilCliVerifier, "ancien nom : NkCliToolVerify")
#pragma clang deprecated(NkOutilIA, "ancien nom : NkAITool")
#pragma clang deprecated(NkOutilsCli, "ancien nom : NkCliTools")
#pragma clang deprecated(NkQui, "ancien nom : NkSpeaker")
#pragma clang deprecated(NkQuiNom, "ancien nom : NkSpeakerName")
#pragma clang deprecated(NkQuiParse, "ancien nom : NkSpeakerParse")
#pragma clang deprecated(NkReglagesFournisseur, "ancien nom : NkProviderSettings")
#pragma clang deprecated(NkReponseIA, "ancien nom : NkAIResponse")
#pragma clang deprecated(NkRequeteHttpIA, "ancien nom : NkAIHttpRequest")
#pragma clang deprecated(NkRequeteIA, "ancien nom : NkAIRequest")
#pragma clang deprecated(NkResultatHttpIA, "ancien nom : NkAIHttpResult")
#pragma clang deprecated(NkRoleIA, "ancien nom : NkAIRole")
#pragma clang deprecated(NkSha256Fichier, "ancien nom : NkSha256File")
#pragma clang deprecated(NkSha256Flux, "ancien nom : NkSha256Stream")
#pragma clang deprecated(NkSha256Texte, "ancien nom : NkSha256Text")
#pragma clang deprecated(NkSondeIA, "ancien nom : NkAIProbe")
#pragma clang deprecated(NkTacheChatIA, "ancien nom : NkAIChatTask")
#pragma clang deprecated(NkTacheIA, "ancien nom : NkAITask")
#pragma clang deprecated(NkTacheSondeIA, "ancien nom : NkAIProbeTask")
#pragma clang deprecated(NkTravailChatIA, "ancien nom : NkAIChatWork")
#pragma clang deprecated(NkTravailIA, "ancien nom : NkAIWork")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKCONVERSE_H__
