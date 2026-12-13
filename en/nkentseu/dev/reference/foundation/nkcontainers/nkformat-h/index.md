# NkFormat.h

`#include "NKContainers/String/NkFormat.h"`

## Types

- [nkentseu::NkFormatProps](../nkentseu-nkformatprops/index.md)

## Functions

### NkFormat

```cpp
template <typename... Args> NkString NkFormat(NkStringView fmt, const Args &...args)
```

Formatting with braces {i:props}

### NkPrintf

```cpp
template <typename... Args> NkString NkPrintf(NkStringView fmt, const Args &...args)
```

printf-style formatting (%...)

### NkFormatTo

```cpp
template <typename... Args> void NkFormatTo(NkString &out, NkStringView fmt, const Args &...args)
```

Appends the result of a NkFormat to an existing string

### NkPrintfTo

```cpp
template <typename... Args> void NkPrintfTo(NkString &out, NkStringView fmt, const Args &...args)
```

Appends the result of a NkPrintf to an existing string

### NkSPrintf

```cpp
template <usize N, typename... Args> const char *NkSPrintf(char (&buf)[N], NkStringView fmt, const Args &...args)
```

Formats into an ARRAY and returns this array. The capacity is DEDUCED from the type: you cannot get the size wrong, and the termination is guaranteed. Replaces `snprintf(buf, sizeof(buf), fmt, ...)`.

### NkSPrintfN

```cpp
template <typename... Args> const char *NkSPrintfN(char *buf, usize cap, NkStringView fmt, const Args &...args)
```

Same thing when the buffer is not an array (explicit capacity). Use it only there: the version above is safer.

### NkPrintf

```cpp
template <typename... Args> NkString NkPrintf(NkStringView fmt, const Args &...args)
```



### NkToString

```cpp
template <typename Container> traits::NkEnableIf_t<traits::NkIsSequentialContainer_v<Container>, NkString> NkToString(const Container &c, const NkFormatProps &props = {})
```



### NkToString

```cpp
template <typename Container> traits::NkEnableIf_t<traits::NkIsAssociativeContainer_v<Container>, NkString> NkToString(const Container &c, const NkFormatProps &props = {})
```



## Macros

### NK_FORMATTER_SIGNED

```cpp
#define NK_FORMATTER_SIGNED(Type)
```



### NK_FORMATTER_UNSIGNED

```cpp
#define NK_FORMATTER_UNSIGNED(Type)
```



### NK_FORMATTER

```cpp
#define NK_FORMATTER(Type)
```

Defines a specialization of NkFormatter<Type>. Inside the block, the variables 'val' (const Type&) and 'props' (const NkFormatProps&) are available.

### NK_FORMATTER_END

```cpp
#define NK_FORMATTER_END
```



