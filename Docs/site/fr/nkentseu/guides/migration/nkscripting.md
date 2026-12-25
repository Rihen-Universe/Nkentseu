---
titre: Migration de NKScripting : anciens et nouveaux noms
resume: Les anciens noms de NKScripting et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkscripting
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `scripting::NkMachineScript` | `scripting::NkScriptMachine` | classe |
| `scripting::NkValeur` | `scripting::NkValue` | structure |
| `scripting::NkAppel` | `scripting::NkCallResult` | énumération |
| `scripting::NkGenreValeur` | `scripting::NkValueKind` | énumération |
| `scripting::NkFonctionNative` | `scripting::NkNativeFunction` | alias de type |
| `scripting::NkAppel::NK_ABSENTE` | `scripting::NkCallResult::NK_CallResult_Missing` | valeur d'énumération |
| `scripting::NkAppel::NK_ERREUR` | `scripting::NkCallResult::NK_CallResult_Error` | valeur d'énumération |
| `scripting::NkAppel::NK_FAITE` | `scripting::NkCallResult::NK_CallResult_Done` | valeur d'énumération |
| `scripting::NkGenreValeur::NK_BOOLEEN` | `scripting::NkValueKind::NK_ValueKind_Boolean` | valeur d'énumération |
| `scripting::NkGenreValeur::NK_ENTIER` | `scripting::NkValueKind::NK_ValueKind_Integer` | valeur d'énumération |
| `scripting::NkGenreValeur::NK_ENTITE` | `scripting::NkValueKind::NK_ValueKind_Entity` | valeur d'énumération |
| `scripting::NkGenreValeur::NK_REEL` | `scripting::NkValueKind::NK_ValueKind_Real` | valeur d'énumération |
| `scripting::NkGenreValeur::NK_RIEN` | `scripting::NkValueKind::NK_ValueKind_None` | valeur d'énumération |
| `scripting::NkGenreValeur::NK_TEXTE` | `scripting::NkValueKind::NK_ValueKind_Text` | valeur d'énumération |
| `scripting::NkGenreValeur::NK_VEC2` | `scripting::NkValueKind::NK_ValueKind_Vec_2` | valeur d'énumération |
| `scripting::NkMachineScript::Appeler` | `scripting::NkScriptMachine::Call` | méthode |
| `scripting::NkMachineScript::AppelerAvecValeur` | `scripting::NkScriptMachine::CallWithValue` | méthode |
| `scripting::NkMachineScript::Charger` | `scripting::NkScriptMachine::Load` | méthode |
| `scripting::NkMachineScript::ConnaitClasse` | `scripting::NkScriptMachine::HasClass` | méthode |
| `scripting::NkMachineScript::Creer` | `scripting::NkScriptMachine::Create` | méthode |
| `scripting::NkMachineScript::DerniereErreur` | `scripting::NkScriptMachine::LastError` | méthode |
| `scripting::NkMachineScript::Langage` | `scripting::NkScriptMachine::Language` | méthode |
| `scripting::NkMachineScript::Liberer` | `scripting::NkScriptMachine::Release` | méthode |
| `scripting::NkMachineScript::LigneCourante` | `scripting::NkScriptMachine::CurrentLine` | méthode |
| `scripting::NkMachineScript::PoserNatives` | `scripting::NkScriptMachine::SetNatives` | méthode |
| `scripting::NkMachineScript::Prete` | `scripting::NkScriptMachine::IsReady` | méthode |
| `scripting::NkValeur::EstVrai` | `scripting::NkValue::IsTrue` | méthode |
| `scripting::NkMachineScript::mErreur` | `scripting::NkScriptMachine::mError` | champ |
| `scripting::NkMachineScript::mTexteRendu` | `scripting::NkScriptMachine::mReturnedText` | champ |
| `scripting::NkNative::donnees` | `scripting::NkNative::data` | champ |
| `scripting::NkNative::fonction` | `scripting::NkNative::function` | champ |
| `scripting::NkNative::nom` | `scripting::NkNative::name` | champ |
| `scripting::NkValeur::entite` | `scripting::NkValue::entity` | champ |
| `scripting::NkValeur::genre` | `scripting::NkValue::kind` | champ |
| `scripting::NkValeur::texte` | `scripting::NkValue::text` | champ |
| `scripting::kPyGenreMachine` | `scripting::kPyMachineKind` | variable |
| `scripting::kPyGenreNoge` | `scripting::kPyNogeKind` | variable |
| `scripting::kPyPlaces` | `scripting::kPySlots` | variable |
| `scripting::NkMachineScript::kTailleErreur` | `scripting::NkScriptMachine::kErrorSize` | variable |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKScripting/src/NKScripting/AngelScript/NkAsConteneurs.h` | `Kernel/Runtime/NKScripting/src/NKScripting/AngelScript/NkAsContainers.h` |
| `Kernel/Runtime/NKScripting/src/NKScripting/AngelScript/NkMachineAngelScript.h` | `Kernel/Runtime/NKScripting/src/NKScripting/AngelScript/NkAngelScriptMachine.h` |
| `Kernel/Runtime/NKScripting/src/NKScripting/CSharp/NkMachineMono.h` | `Kernel/Runtime/NKScripting/src/NKScripting/CSharp/NkMonoMachine.h` |
| `Kernel/Runtime/NKScripting/src/NKScripting/Lua/NkMachineLua.h` | `Kernel/Runtime/NKScripting/src/NKScripting/Lua/NkLuaMachine.h` |
| `Kernel/Runtime/NKScripting/src/NKScripting/NkMachineScript.h` | `Kernel/Runtime/NKScripting/src/NKScripting/NkScriptMachine.h` |
| `Kernel/Runtime/NKScripting/src/NKScripting/Python/NkMachinePocketPy.h` | `Kernel/Runtime/NKScripting/src/NKScripting/Python/NkPocketPyMachine.h` |
