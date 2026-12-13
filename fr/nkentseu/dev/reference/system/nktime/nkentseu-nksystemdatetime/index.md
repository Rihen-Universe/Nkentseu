# nkentseu::NkSystemDateTime

Instant du calendrier, décomposé. Champs déjà séparés parce que c'est sous cette forme qu'on s'en sert : horodater, nommer, afficher.

`#include "NKTime/NkSystemClock.h"`


## Tutoriels

- Ton premier programme avec NKTime
- NKTime : mesurer le temps, dire une durée, lire la date
- Les exemples de NKTime

## Descriptions des propriétés

### year

```cpp
int32 year = 0
```



### month

```cpp
int32 month = 0
```



### day

```cpp
int32 day = 0
```



### hour

```cpp
int32 hour = 0
```



### minute

```cpp
int32 minute = 0
```



### second

```cpp
int32 second = 0
```



### millisecond

```cpp
int32 millisecond = 0
```



### valid

```cpp
bool valid = false
```

Vrai si la lecture a abouti. Un `false` doit se voir : dater un fichier avec une date nulle produit des noms qui se collisionnent en silence.
