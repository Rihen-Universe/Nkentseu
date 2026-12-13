# nkentseu::NkSimpleError

Simple error type with a message and a code

`#include "NKContainers/Utilities/NkResult.h"`


## Property descriptions

### message

```cpp
const nk_char *message
```



### code

```cpp
nk_int32 code
```



## Method descriptions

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


