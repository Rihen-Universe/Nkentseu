# nkentseu::numtext::NkCharSink



`#include "NKCore/Text/NkNumberToText.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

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

Always ends with '\0' when there is a buffer (even if truncated).
