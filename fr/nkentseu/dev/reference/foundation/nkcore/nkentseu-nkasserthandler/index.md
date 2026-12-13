# nkentseu::NkAssertHandler

Gestionnaire global d'assertions avec callback configurable

`#include "NKCore/Assert/NkAssertHandler.h"`


## Tutoriels

- NKCore : les types et les outils de base

## Descriptions des méthodes

### GetCallback

```cpp
static NkAssertCallback GetCallback()
```

Récupère le callback actuellement enregistré

### SetCallback

```cpp
static void SetCallback(NkAssertCallback callback)
```

Définit un callback personnalisé pour gestion d'assertions

### DefaultCallback

```cpp
static NkAssertAction DefaultCallback(const NkAssertionInfo &info)
```

Callback par défaut avec comportement adaptatif debug/release

### HandleAssertion

```cpp
static NkAssertAction HandleAssertion(const NkAssertionInfo &info)
```

Point d'entrée principal pour gestion d'une assertion échouée
