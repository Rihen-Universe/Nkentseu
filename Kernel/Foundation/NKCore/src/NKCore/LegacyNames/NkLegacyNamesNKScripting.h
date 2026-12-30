/**
 * @file NkLegacyNamesNKScripting.h
 * @brief Les anciens noms publics du module NKScripting, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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
#define NK_ValueKind_Vec_2 NK_ValueKind_Vec2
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
#pragma clang deprecated(NK_ABSENTE, "ancien nom, remplacé par NK_CallResult_Missing")
#pragma clang deprecated(NK_BOOLEEN, "ancien nom, remplacé par NK_ValueKind_Boolean")
#pragma clang deprecated(NK_ENTITE, "ancien nom, remplacé par NK_ValueKind_Entity")
#pragma clang deprecated(NK_FAITE, "ancien nom, remplacé par NK_CallResult_Done")
#pragma clang deprecated(NK_MONO_CHAMP, "ancien nom, remplacé par NK_MONO_FIELD")
#pragma clang deprecated(NK_MONO_FONCTIONS, "ancien nom, remplacé par NK_MONO_FUNCTIONS")
#pragma clang deprecated(NK_MONO_FONCTIONS_ANDROID, "ancien nom, remplacé par NK_MONO_FUNCTIONS_ANDROID")
#pragma clang deprecated(NK_MONO_LIRE, "ancien nom, remplacé par NK_MONO_READ")
#pragma clang deprecated(NK_ValueKind_Vec_2, "ancien nom, remplacé par NK_ValueKind_Vec2")
#pragma clang deprecated(NkAppel, "ancien nom, remplacé par NkCallResult")
#pragma clang deprecated(NkAsEnregistrerConteneurs, "ancien nom, remplacé par NkAsRegisterContainers")
#pragma clang deprecated(NkAsEnregistrerSocle, "ancien nom, remplacé par NkAsRegisterCore")
#pragma clang deprecated(NkAsProfondeur, "ancien nom, remplacé par NkAsDepth")
#pragma clang deprecated(NkClasseDeSection, "ancien nom, remplacé par NkSectionClassName")
#pragma clang deprecated(NkCreerMachine, "ancien nom, remplacé par NkCreateMachine")
#pragma clang deprecated(NkCreerMachineAngelScript, "ancien nom, remplacé par NkCreateAngelScriptMachine")
#pragma clang deprecated(NkCreerMachineLua, "ancien nom, remplacé par NkCreateLuaMachine")
#pragma clang deprecated(NkCreerMachineMono, "ancien nom, remplacé par NkCreateMonoMachine")
#pragma clang deprecated(NkCreerMachinePocketPy, "ancien nom, remplacé par NkCreatePocketPyMachine")
#pragma clang deprecated(NkDetruireMachine, "ancien nom, remplacé par NkDestroyMachine")
#pragma clang deprecated(NkEmpreinteMono, "ancien nom, remplacé par NkMonoFingerprint")
#pragma clang deprecated(NkFonctionNative, "ancien nom, remplacé par NkNativeFunction")
#pragma clang deprecated(NkGenreValeur, "ancien nom, remplacé par NkValueKind")
#pragma clang deprecated(NkLangageDuNom, "ancien nom, remplacé par NkLanguageFromName")
#pragma clang deprecated(NkLuaAppelProtege, "ancien nom, remplacé par NkLuaProtectedCall")
#pragma clang deprecated(NkLuaOuvrir, "ancien nom, remplacé par NkLuaOpen")
#pragma clang deprecated(NkMachineAngelScript, "ancien nom, remplacé par NkAngelScriptMachine")
#pragma clang deprecated(NkMachineLua, "ancien nom, remplacé par NkLuaMachine")
#pragma clang deprecated(NkMachineMono, "ancien nom, remplacé par NkMonoMachine")
#pragma clang deprecated(NkMachinePocketPy, "ancien nom, remplacé par NkPocketPyMachine")
#pragma clang deprecated(NkMachineScript, "ancien nom, remplacé par NkScriptMachine")
#pragma clang deprecated(NkMonoCopierSiEmpreinteDiffere, "ancien nom, remplacé par NkMonoCopyIfFingerprintDiffers")
#pragma clang deprecated(NkMonoEmpreinteAndroid, "ancien nom, remplacé par NkMonoAndroidFingerprint")
#pragma clang deprecated(NkMonoFichierAndroid, "ancien nom, remplacé par NkMonoAndroidFile")
#pragma clang deprecated(NkMonoFichierLivre, "ancien nom, remplacé par NkMonoDeliveredFile")
#pragma clang deprecated(NkMonoLivrer, "ancien nom, remplacé par NkMonoDeliver")
#pragma clang deprecated(NkMonoLivrerAndroid, "ancien nom, remplacé par NkMonoDeliverAndroid")
#pragma clang deprecated(NkMonoNombreFichiersAndroid, "ancien nom, remplacé par NkMonoAndroidFileCount")
#pragma clang deprecated(NkMonoNombreFichiersLivres, "ancien nom, remplacé par NkMonoDeliveredFileCount")
#pragma clang deprecated(NkMonoPoserDossier, "ancien nom, remplacé par NkMonoSetFolder")
#pragma clang deprecated(NkMonoPoserDossierAndroid, "ancien nom, remplacé par NkMonoSetAndroidFolder")
#pragma clang deprecated(NkMonoPoserSortiePrecompilee, "ancien nom, remplacé par NkMonoSetPrecompiledOutput")
#pragma clang deprecated(NkMonoTrouverDossier, "ancien nom, remplacé par NkMonoFindFolder")
#pragma clang deprecated(NkMonoTrouverDossierAndroid, "ancien nom, remplacé par NkMonoFindAndroidFolder")
#pragma clang deprecated(NkParentDeClasse, "ancien nom, remplacé par NkClassParent")
#pragma clang deprecated(NkPyHauteurPile, "ancien nom, remplacé par NkPyStackHeight")
#pragma clang deprecated(NkPyPrendrePlace, "ancien nom, remplacé par NkPyTakeSlot")
#pragma clang deprecated(NkPyProprietaire, "ancien nom, remplacé par NkPyOwner")
#pragma clang deprecated(NkPyRendrePlace, "ancien nom, remplacé par NkPyReleaseSlot")
#pragma clang deprecated(NkValeur, "ancien nom, remplacé par NkValue")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKSCRIPTING_H__
