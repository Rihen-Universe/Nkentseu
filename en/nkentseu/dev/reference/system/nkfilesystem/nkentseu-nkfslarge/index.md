# nkentseu::NkFsLarge

A UTF-8 path to UTF-16 (fallback: the local code page, like the "A" API). `ok` is false only for a null or too long path: the caller then returns the failure it would have returned.

`#include "NKFileSystem/NkFsLarge.h"`


## Property descriptions

### w

```cpp
wchar_t w[kMax]
```



### ok

```cpp
bool ok = false
```



## Method descriptions

### NkFsLarge

```cpp
explicit NkFsLarge(const char *chemin) noexcept
```



## Constant descriptions

### kMax

```cpp
static const int kMax = 4096
```


