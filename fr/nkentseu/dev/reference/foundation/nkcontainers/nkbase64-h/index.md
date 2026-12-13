# NkBase64.h

`#include "NKContainers/String/Encoding/NkBase64.h"`

## Fonctions

### NkEncode

```cpp
NkString NkEncode(const uint8 *data, usize length)
```

Encode data to Base64

### NkDecode

```cpp
bool NkDecode(NkStringView base64, uint8 *out, usize *outLength)
```

Decode Base64 to data

### NkDecodeToString

```cpp
NkString NkDecodeToString(NkStringView base64)
```

Decode Base64 to string

### NkEncodeString

```cpp
NkString NkEncodeString(NkStringView str)
```

Encode string to Base64

### NkEncodeURLSafe

```cpp
NkString NkEncodeURLSafe(const uint8 *data, usize length)
```

URL-safe Base64 encode

### NkDecodeURLSafe

```cpp
bool NkDecodeURLSafe(NkStringView base64, uint8 *out, usize *outLength)
```

URL-safe Base64 decode

### NkIsValid

```cpp
bool NkIsValid(NkStringView base64)
```

Check if string is valid Base64

