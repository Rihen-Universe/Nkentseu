<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkRegistry.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/NkRegistry.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

```cpp fragment
NkRegistry::Initialize();
memory::NkSharedPtr<NkLogger> core = NkRegistry::CreateLogger("core");
if (core) {
    core->Info("Registry OK");
}
NkRegistry::Shutdown();
```
