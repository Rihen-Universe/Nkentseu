# nkentseu::NkAssertionInfo

Informations contextuelles capturées lors d'un échec d'assertion

`#include "NKCore/Assert/NkAssertion.h"`


## Tutoriels

- NKCore : les types et les outils de base

## Descriptions des propriétés

### expression

```cpp
const nk_char *expression
```

Expression de l'assertion qui a échoué

### message

```cpp
const nk_char *message
```

Message personnalisé optionnel fourni par le développeur

### file

```cpp
const nk_char *file
```

Chemin du fichier source contenant l'assertion échouée

### line

```cpp
nk_int32 line
```

Numéro de ligne dans le fichier source

### function

```cpp
const nk_char *function
```

Nom de la fonction contenant l'assertion
