---
titre: Migrating NKScripting: former and new names
resume: The former names of NKScripting and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkscripting
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `scripting::NkMachineScript` | `scripting::NkScriptMachine` | class |
| `scripting::NkValeur` | `scripting::NkValue` | struct |
| `scripting::NkAppel` | `scripting::NkCallResult` | enum |
| `scripting::NkGenreValeur` | `scripting::NkValueKind` | enum |
| `scripting::NkFonctionNative` | `scripting::NkNativeFunction` | type alias |
| `scripting::NkAppel::NK_ABSENTE` | `scripting::NkCallResult::NK_CallResult_Missing` | enum value |
| `scripting::NkAppel::NK_ERREUR` | `scripting::NkCallResult::NK_CallResult_Error` | enum value |
| `scripting::NkAppel::NK_FAITE` | `scripting::NkCallResult::NK_CallResult_Done` | enum value |
| `scripting::NkGenreValeur::NK_BOOLEEN` | `scripting::NkValueKind::NK_ValueKind_Boolean` | enum value |
| `scripting::NkGenreValeur::NK_ENTIER` | `scripting::NkValueKind::NK_ValueKind_Integer` | enum value |
| `scripting::NkGenreValeur::NK_ENTITE` | `scripting::NkValueKind::NK_ValueKind_Entity` | enum value |
| `scripting::NkGenreValeur::NK_REEL` | `scripting::NkValueKind::NK_ValueKind_Real` | enum value |
| `scripting::NkGenreValeur::NK_RIEN` | `scripting::NkValueKind::NK_ValueKind_None` | enum value |
| `scripting::NkGenreValeur::NK_TEXTE` | `scripting::NkValueKind::NK_ValueKind_Text` | enum value |
| `scripting::NkGenreValeur::NK_VEC2` | `scripting::NkValueKind::NK_ValueKind_Vec_2` | enum value |
| `scripting::NkMachineScript::Appeler` | `scripting::NkScriptMachine::Call` | method |
| `scripting::NkMachineScript::AppelerAvecValeur` | `scripting::NkScriptMachine::CallWithValue` | method |
| `scripting::NkMachineScript::Charger` | `scripting::NkScriptMachine::Load` | method |
| `scripting::NkMachineScript::ConnaitClasse` | `scripting::NkScriptMachine::HasClass` | method |
| `scripting::NkMachineScript::Creer` | `scripting::NkScriptMachine::Create` | method |
| `scripting::NkMachineScript::DerniereErreur` | `scripting::NkScriptMachine::LastError` | method |
| `scripting::NkMachineScript::Langage` | `scripting::NkScriptMachine::Language` | method |
| `scripting::NkMachineScript::Liberer` | `scripting::NkScriptMachine::Release` | method |
| `scripting::NkMachineScript::LigneCourante` | `scripting::NkScriptMachine::CurrentLine` | method |
| `scripting::NkMachineScript::PoserNatives` | `scripting::NkScriptMachine::SetNatives` | method |
| `scripting::NkMachineScript::Prete` | `scripting::NkScriptMachine::IsReady` | method |
| `scripting::NkValeur::EstVrai` | `scripting::NkValue::IsTrue` | method |
| `scripting::NkMachineScript::mErreur` | `scripting::NkScriptMachine::mError` | field |
| `scripting::NkMachineScript::mTexteRendu` | `scripting::NkScriptMachine::mReturnedText` | field |
| `scripting::NkNative::donnees` | `scripting::NkNative::data` | field |
| `scripting::NkNative::fonction` | `scripting::NkNative::function` | field |
| `scripting::NkNative::nom` | `scripting::NkNative::name` | field |
| `scripting::NkValeur::entite` | `scripting::NkValue::entity` | field |
| `scripting::NkValeur::genre` | `scripting::NkValue::kind` | field |
| `scripting::NkValeur::texte` | `scripting::NkValue::text` | field |
| `scripting::kPyGenreMachine` | `scripting::kPyMachineKind` | variable |
| `scripting::kPyGenreNoge` | `scripting::kPyNogeKind` | variable |
| `scripting::kPyPlaces` | `scripting::kPySlots` | variable |
| `scripting::NkMachineScript::kTailleErreur` | `scripting::NkScriptMachine::kErrorSize` | variable |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKScripting/src/NKScripting/AngelScript/NkAsConteneurs.h` | `Kernel/Runtime/NKScripting/src/NKScripting/AngelScript/NkAsContainers.h` |
| `Kernel/Runtime/NKScripting/src/NKScripting/AngelScript/NkMachineAngelScript.h` | `Kernel/Runtime/NKScripting/src/NKScripting/AngelScript/NkAngelScriptMachine.h` |
| `Kernel/Runtime/NKScripting/src/NKScripting/CSharp/NkMachineMono.h` | `Kernel/Runtime/NKScripting/src/NKScripting/CSharp/NkMonoMachine.h` |
| `Kernel/Runtime/NKScripting/src/NKScripting/Lua/NkMachineLua.h` | `Kernel/Runtime/NKScripting/src/NKScripting/Lua/NkLuaMachine.h` |
| `Kernel/Runtime/NKScripting/src/NKScripting/NkMachineScript.h` | `Kernel/Runtime/NKScripting/src/NKScripting/NkScriptMachine.h` |
| `Kernel/Runtime/NKScripting/src/NKScripting/Python/NkMachinePocketPy.h` | `Kernel/Runtime/NKScripting/src/NKScripting/Python/NkPocketPyMachine.h` |
