# nkentseu::numtext::NkCharSink



`#include "NKCore/Text/NkNumberToText.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### buf

```cpp
char *buf
```



### cap

```cpp
usize cap
```



### len

```cpp
usize len
```



### NkCharSink

```cpp
NkCharSink(char *b, usize c)
```



### Put

```cpp
void Put(char c)
```



### Put

```cpp
void Put(const char *s, usize n)
```



### Fill

```cpp
void Fill(char c, usize n)
```



### Terminate

```cpp
void Terminate()
```

Termine toujours par '\0' quand il y a un tampon (meme tronque).
