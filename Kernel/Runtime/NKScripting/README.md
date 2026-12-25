# NKScripting

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref (24/12/2026)

**Rôle.** Les MACHINES des langages de script, communes à Noge et Unkeny, sans rien d'un moteur. Quatre langages
derrière une seule interface, `NkScriptMachine` (`NkScriptMachine.h`) :

- **Lua** 5.5 (`Lua/NkLuaMachine.h`), avec le bas niveau dont les hôtes de Noge se servent (ouvrir un état, appel
  protégé) ;
- **Python** par PocketPy 2.2.0 (`Python/NkPocketPyMachine.h`) ;
- **AngelScript** 2.39.0 (`AngelScript/NkAngelScriptMachine.h`), avec ses conteneurs (`NkAsContainers.h`) ;
- **C#** par Mono, CHARGÉ À L'EXÉCUTION, jamais lié (`CSharp/NkMonoMachine.h`).

Une machine sait cinq choses, les mêmes dans les quatre langages : recevoir des fonctions NATIVES écrites une fois en
`NkValue` (`SetNatives`), CHARGER un texte qui déclare des classes (`Load`), CRÉER et LIBÉRER une instance par le nom
de sa classe (`Create`, `Release`), APPELER une méthode par son nom (`Call`, `CallWithValue` pour lire la valeur
rendue), et dire sa dernière ERREUR (`LastError`). Le moteur garde le reste : quand appeler quoi, et ce que font ses
natives.

`NkCreateMachine("lua")` (ou « py », « as », « cs », un point devant accepté) crée une machine, `NkDestroyMachine`
la détruit. `NkLanguageFromName` lit le langage dans un nom de script (« lua:Porte », « Contenu/Scripts/Porte.lua »),
`NkSectionClassName` en tire le nom de la classe, `NkClassParent` la classe parente écrite par le script.

**À savoir.**

- Une machine n'est pas multi-fils : un seul fil l'appelle.
- Une méthode que la classe n'a pas rend `NK_CallResult_Missing` : ce n'est pas une erreur (le moteur appelle sans
  savoir ce que la classe déclare). Une native qui rend faux lève une erreur DANS le script.
- Un texte reçu dans une `NkValue` n'est valide que pendant l'appel. Le texte rendu par `CallWithValue` est copié par
  la machine : il reste valide jusqu'à son prochain `CallWithValue`.
- `SetNatives` accepte au plus `kMaxNatives` (192) natives : au-delà, il n'en pose AUCUNE et `LastError` nomme la
  première de trop.
- PocketPy : 15 machines Python au plus dans un processus.
- C# : Mono est ouvert à l'exécution sous Windows et Android. Sans Mono, ou sur une autre plateforme, la machine « cs »
  n'est pas née (`IsReady()` faux) et `LastError` dit pourquoi ; les autres langages marchent.
- Les anciens en-têtes (`NkMachineScript.h`, `Lua/NkMachineLua.h`, `Python/NkMachinePocketPy.h`,
  `CSharp/NkMachineMono.h`, `AngelScript/NkMachineAngelScript.h`, `AngelScript/NkAsConteneurs.h`) restent : ils
  incluent les nouveaux.

**Dépendances.** `NKPlatform`, `NKCore`, `NKMemory`, `NKContainers`, `NKThreading`, `NKLogger`, `NKFileSystem`, et
les machines tierces, isolées dans `Externals/Libs` : `NKLua`, `NKPocketPy`, `NKAngelScript`. Mono n'est pas lié.
Aucune bibliothèque standard dans notre code.

**Pour aller plus loin.** Les en-têtes, documentés déclaration par déclaration. L'exemple compilé, dont la sortie est
comparée à un fichier `.attendu` : `Docs/exemples/Runtime/NKScripting/deux_langages.cpp` (le même code C++ pilote une
classe écrite en Lua puis en Python : natives, appel par nom, méthode absente, refus d'une native, texte faux). Les
clients : Unkeny (`Script/NkUnkenyScriptsTexte`) et Noge (`ECS/Scripting`), où vivent aussi les bancs des langages.

**Exemple** (compilé avec les drapeaux du module, lié aux bibliothèques et exécuté : code 0 ; la contre-épreuve qui
attend 43 rend 1) :

```cpp
#include "NKScripting/NkScriptMachine.h"

using namespace nkentseu;
using namespace nkentseu::scripting;

// Une native : rend le double de son argument.
static bool Double(void *, const NkValue *args, uint32 argCount, NkValue &result) {
	result = NkValue::Integer(argCount > 0u ? static_cast<int64>(args[0].x) * 2 : 0);
	return true;
}

int main() {
	NkScriptMachine *machine = NkCreateMachine("lua"); // ou "py", "as", "cs"
	if (machine == nullptr || !machine->IsReady()) {
		NkDestroyMachine(machine);
		return 1;
	}
	const NkNative natives[1] = {{"Double", &Double, nullptr}};
	machine->SetNatives("jeu", "Script", natives, 1u);
	machine->Load("Porte.lua", "local Porte = jeu.Script(\"Porte\")\n"
							   "function Porte:Ouvrir(force) return jeu.Double(force) end\n");

	void *porte = machine->Create("Porte");
	const NkValue force = NkValue::Integer(21);
	NkValue rendu;
	const bool ok = machine->CallWithValue(porte, "Ouvrir", &force, 1u, rendu) == NkCallResult::NK_CallResult_Done &&
					rendu.x == 42.0;
	machine->Release(porte);
	NkDestroyMachine(machine);
	return ok ? 0 : 1;
}
```
