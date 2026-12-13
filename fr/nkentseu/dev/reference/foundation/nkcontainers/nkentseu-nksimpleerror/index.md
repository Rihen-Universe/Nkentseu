# nkentseu::NkSimpleError

Type d'erreur simple avec message et code

`#include "NKContainers/Utilities/NkResult.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### message

```cpp
const nk_char *message
```



### code

```cpp
nk_int32 code
```



### NkSimpleError

```cpp
NkSimpleError()
```



### NkSimpleError

```cpp
explicit NkSimpleError(const nk_char *msg, nk_int32 c = -1)
```



### operator==

```cpp
bool operator==(const NkSimpleError &other) const
```


