# nkentseu::NkSimpleError

Type d'erreur simple avec message et code

`#include "NKContainers/Utilities/NkResult.h"`


## Descriptions des propriétés

### message

```cpp
const nk_char *message
```



### code

```cpp
nk_int32 code
```



## Descriptions des méthodes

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


