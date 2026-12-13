# NkLogLevel.h

`#include "NKLogger/NkLogLevel.h"`

## Types

- [nkentseu::NkLogLevel](../nkentseu-nkloglevel/index.md)

## Fonctions

### NkLogLevelToString

```cpp
const char *NkLogLevelToString(NkLogLevel level)
```

Convertit un NkLogLevel en chaîne de caractères lisible

### NkLogLevelToShortString

```cpp
const char *NkLogLevelToShortString(NkLogLevel level)
```

Convertit un NkLogLevel en chaîne courte (3 caractères majuscules)

### NkStringToLogLevel

```cpp
NkLogLevel NkStringToLogLevel(const char *str)
```

Convertit une chaîne de caractères en NkLogLevel (case-insensitive)

### NkShortStringToLogLevel

```cpp
NkLogLevel NkShortStringToLogLevel(const char *str)
```

Convertit une chaîne courte (3 lettres) en NkLogLevel

### NkLogLevelToANSIColor

```cpp
const char *NkLogLevelToANSIColor(NkLogLevel level)
```

Obtient le code couleur ANSI pour l'affichage console Unix/Linux

### NkLogLevelToWindowsColor

```cpp
uint16 NkLogLevelToWindowsColor(NkLogLevel level)
```

Obtient le code couleur Windows Console pour l'affichage natif

### NkLogLevelIsEnabled

```cpp
bool NkLogLevelIsEnabled(NkLogLevel level, NkLogLevel threshold)
```

Vérifie si un niveau de log est activé pour un seuil donné

