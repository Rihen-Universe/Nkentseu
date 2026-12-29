// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNamesNKScripting.h
// =============================================================================
// Description :
//   Les anciens noms publics du module NKScripting, marqués obsolètes.
//   Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
//   ne pas modifier à la main.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKSCRIPTING_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKSCRIPTING_H__

#define NK_ABSENTE NK_CallResult_Missing
#define NK_BOOLEEN NK_ValueKind_Boolean
#define NK_ENTITE NK_ValueKind_Entity
#define NK_FAITE NK_CallResult_Done
#define NK_MONO_CHAMP NK_MONO_FIELD
#define NK_MONO_FONCTIONS NK_MONO_FUNCTIONS
#define NK_MONO_FONCTIONS_ANDROID NK_MONO_FUNCTIONS_ANDROID
#define NK_MONO_LIRE NK_MONO_READ
#define NkAppel NkCallResult
#define NkAsEnregistrerConteneurs NkAsRegisterContainers
#define NkAsEnregistrerSocle NkAsRegisterCore
#define NkAsProfondeur NkAsDepth
#define NkClasseDeSection NkSectionClassName
#define NkCreerMachine NkCreateMachine
#define NkCreerMachineAngelScript NkCreateAngelScriptMachine
#define NkCreerMachineLua NkCreateLuaMachine
#define NkCreerMachineMono NkCreateMonoMachine
#define NkCreerMachinePocketPy NkCreatePocketPyMachine
#define NkDetruireMachine NkDestroyMachine
#define NkEmpreinteMono NkMonoFingerprint
#define NkFonctionNative NkNativeFunction
#define NkGenreValeur NkValueKind
#define NkLangageDuNom NkLanguageFromName
#define NkLuaAppelProtege NkLuaProtectedCall
#define NkLuaOuvrir NkLuaOpen
#define NkMachineAngelScript NkAngelScriptMachine
#define NkMachineLua NkLuaMachine
#define NkMachineMono NkMonoMachine
#define NkMachinePocketPy NkPocketPyMachine
#define NkMachineScript NkScriptMachine
#define NkMonoCopierSiEmpreinteDiffere NkMonoCopyIfFingerprintDiffers
#define NkMonoEmpreinteAndroid NkMonoAndroidFingerprint
#define NkMonoFichierAndroid NkMonoAndroidFile
#define NkMonoFichierLivre NkMonoDeliveredFile
#define NkMonoLivrer NkMonoDeliver
#define NkMonoLivrerAndroid NkMonoDeliverAndroid
#define NkMonoNombreFichiersAndroid NkMonoAndroidFileCount
#define NkMonoNombreFichiersLivres NkMonoDeliveredFileCount
#define NkMonoPoserDossier NkMonoSetFolder
#define NkMonoPoserDossierAndroid NkMonoSetAndroidFolder
#define NkMonoPoserSortiePrecompilee NkMonoSetPrecompiledOutput
#define NkMonoTrouverDossier NkMonoFindFolder
#define NkMonoTrouverDossierAndroid NkMonoFindAndroidFolder
#define NkParentDeClasse NkClassParent
#define NkPyHauteurPile NkPyStackHeight
#define NkPyPrendrePlace NkPyTakeSlot
#define NkPyProprietaire NkPyOwner
#define NkPyRendrePlace NkPyReleaseSlot
#define NkValeur NkValue

#if defined(__clang__)
#pragma clang deprecated(NK_ABSENTE, "ancien nom : NK_CallResult_Missing")
#pragma clang deprecated(NK_BOOLEEN, "ancien nom : NK_ValueKind_Boolean")
#pragma clang deprecated(NK_ENTITE, "ancien nom : NK_ValueKind_Entity")
#pragma clang deprecated(NK_FAITE, "ancien nom : NK_CallResult_Done")
#pragma clang deprecated(NK_MONO_CHAMP, "ancien nom : NK_MONO_FIELD")
#pragma clang deprecated(NK_MONO_FONCTIONS, "ancien nom : NK_MONO_FUNCTIONS")
#pragma clang deprecated(NK_MONO_FONCTIONS_ANDROID, "ancien nom : NK_MONO_FUNCTIONS_ANDROID")
#pragma clang deprecated(NK_MONO_LIRE, "ancien nom : NK_MONO_READ")
#pragma clang deprecated(NkAppel, "ancien nom : NkCallResult")
#pragma clang deprecated(NkAsEnregistrerConteneurs, "ancien nom : NkAsRegisterContainers")
#pragma clang deprecated(NkAsEnregistrerSocle, "ancien nom : NkAsRegisterCore")
#pragma clang deprecated(NkAsProfondeur, "ancien nom : NkAsDepth")
#pragma clang deprecated(NkClasseDeSection, "ancien nom : NkSectionClassName")
#pragma clang deprecated(NkCreerMachine, "ancien nom : NkCreateMachine")
#pragma clang deprecated(NkCreerMachineAngelScript, "ancien nom : NkCreateAngelScriptMachine")
#pragma clang deprecated(NkCreerMachineLua, "ancien nom : NkCreateLuaMachine")
#pragma clang deprecated(NkCreerMachineMono, "ancien nom : NkCreateMonoMachine")
#pragma clang deprecated(NkCreerMachinePocketPy, "ancien nom : NkCreatePocketPyMachine")
#pragma clang deprecated(NkDetruireMachine, "ancien nom : NkDestroyMachine")
#pragma clang deprecated(NkEmpreinteMono, "ancien nom : NkMonoFingerprint")
#pragma clang deprecated(NkFonctionNative, "ancien nom : NkNativeFunction")
#pragma clang deprecated(NkGenreValeur, "ancien nom : NkValueKind")
#pragma clang deprecated(NkLangageDuNom, "ancien nom : NkLanguageFromName")
#pragma clang deprecated(NkLuaAppelProtege, "ancien nom : NkLuaProtectedCall")
#pragma clang deprecated(NkLuaOuvrir, "ancien nom : NkLuaOpen")
#pragma clang deprecated(NkMachineAngelScript, "ancien nom : NkAngelScriptMachine")
#pragma clang deprecated(NkMachineLua, "ancien nom : NkLuaMachine")
#pragma clang deprecated(NkMachineMono, "ancien nom : NkMonoMachine")
#pragma clang deprecated(NkMachinePocketPy, "ancien nom : NkPocketPyMachine")
#pragma clang deprecated(NkMachineScript, "ancien nom : NkScriptMachine")
#pragma clang deprecated(NkMonoCopierSiEmpreinteDiffere, "ancien nom : NkMonoCopyIfFingerprintDiffers")
#pragma clang deprecated(NkMonoEmpreinteAndroid, "ancien nom : NkMonoAndroidFingerprint")
#pragma clang deprecated(NkMonoFichierAndroid, "ancien nom : NkMonoAndroidFile")
#pragma clang deprecated(NkMonoFichierLivre, "ancien nom : NkMonoDeliveredFile")
#pragma clang deprecated(NkMonoLivrer, "ancien nom : NkMonoDeliver")
#pragma clang deprecated(NkMonoLivrerAndroid, "ancien nom : NkMonoDeliverAndroid")
#pragma clang deprecated(NkMonoNombreFichiersAndroid, "ancien nom : NkMonoAndroidFileCount")
#pragma clang deprecated(NkMonoNombreFichiersLivres, "ancien nom : NkMonoDeliveredFileCount")
#pragma clang deprecated(NkMonoPoserDossier, "ancien nom : NkMonoSetFolder")
#pragma clang deprecated(NkMonoPoserDossierAndroid, "ancien nom : NkMonoSetAndroidFolder")
#pragma clang deprecated(NkMonoPoserSortiePrecompilee, "ancien nom : NkMonoSetPrecompiledOutput")
#pragma clang deprecated(NkMonoTrouverDossier, "ancien nom : NkMonoFindFolder")
#pragma clang deprecated(NkMonoTrouverDossierAndroid, "ancien nom : NkMonoFindAndroidFolder")
#pragma clang deprecated(NkParentDeClasse, "ancien nom : NkClassParent")
#pragma clang deprecated(NkPyHauteurPile, "ancien nom : NkPyStackHeight")
#pragma clang deprecated(NkPyPrendrePlace, "ancien nom : NkPyTakeSlot")
#pragma clang deprecated(NkPyProprietaire, "ancien nom : NkPyOwner")
#pragma clang deprecated(NkPyRendrePlace, "ancien nom : NkPyReleaseSlot")
#pragma clang deprecated(NkValeur, "ancien nom : NkValue")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKSCRIPTING_H__
