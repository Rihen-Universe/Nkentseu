# nkentseu::NkSimpleError

Simple error type with a message and a code

`#include "NKContainers/Utilities/NkResult.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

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


