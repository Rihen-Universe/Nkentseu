<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkRegistry.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/NkRegistry.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../registre.cpp`** (sortie vérifiée par `../registre.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `NkRegistry::CreateLogger` n'existe pas : `CreateLogger` est une fonction libre (elle appelle `GetOrCreate`). Un logger créé par le registre n'a aucune destination : l'exemple lui ajoute une console.
- DÉFAUT DU CODE (CORRIGÉ le 26/12/2026 : le verrou est relâché avant la création du logger par défaut) : `NkRegistry::Initialize()` se bloquait à jamais. Il prend le mutex du registre puis appelle `CreateDefaultLogger()`, qui appelle `Register()`, qui reprend le même mutex (non récursif). La première ligne du fragment de la page ne finit donc jamais ; l'exemple compilé s'en passe (le registre se crée au premier usage). Banc : `doc_exemples/banc_defaut_registre_initialize.cpp` (arrêté par timeout, code 124).
- Le sink console enlève les accents des messages (« par defaut » pour « par défaut »), mesuré dans la sortie.

```cpp fragment
NkRegistry::Initialize();
memory::NkSharedPtr<NkLogger> core = NkRegistry::CreateLogger("core");
if (core) {
    core->Info("Registry OK");
}
NkRegistry::Shutdown();
```
