# nkentseu::NkFsLarge

Un chemin UTF-8 en UTF-16 (repli : la page de code locale, comme l'API « A »). `ok` faux seulement pour un chemin nul ou trop long : l'appelant rend alors l'echec qu'il aurait rendu.

`#include "NKFileSystem/NkFsLarge.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### kMax

```cpp
static const int kMax = 4096
```



### w

```cpp
wchar_t w[kMax]
```



### ok

```cpp
bool ok = false
```



### NkFsLarge

```cpp
explicit NkFsLarge(const char *chemin) noexcept
```


