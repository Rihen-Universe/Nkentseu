# NkStringHash.h

`#include "NKContainers/String/NkStringHash.h"`

## Types

- [nkentseu::string::NkStringHash](../nkentseu-string-nkstringhash/index.md)
- [nkentseu::string::NkStringHashIgnoreCase](../nkentseu-string-nkstringhashignorecase/index.md)
- [nkentseu::string::NkSeededStringHash](../nkentseu-string-nkseededstringhash/index.md)
- [nkentseu::string::NkStringHashEqual](../nkentseu-string-nkstringhashequal/index.md)
- [nkentseu::string::NkStringHashEqualIgnoreCase](../nkentseu-string-nkstringhashequalignorecase/index.md)

## Functions

### NkHashFNV1a32

```cpp
uint32 NkHashFNV1a32(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes the 32-bit FNV-1a hash of a string view.

### NkHashFNV1a32

```cpp
uint32 NkHashFNV1a32(const char *str) NKENTSEU_NOEXCEPT
```

Computes the 32-bit FNV-1a hash of a C-string pointer.

### NkHashFNV1a32

```cpp
uint32 NkHashFNV1a32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes the 32-bit FNV-1a hash with an explicit length.

### NkHashFNV1a64

```cpp
uint64 NkHashFNV1a64(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes the 64-bit FNV-1a hash of a string view.

### NkHashFNV1a64

```cpp
uint64 NkHashFNV1a64(const char *str) NKENTSEU_NOEXCEPT
```

Computes the 64-bit FNV-1a hash of a C-string pointer.

### NkHashFNV1a64

```cpp
uint64 NkHashFNV1a64(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes the 64-bit FNV-1a hash with an explicit length.

### NkHashMurmur3_32

```cpp
uint32 NkHashMurmur3_32(NkStringView str, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Computes the 32-bit MurmurHash3 hash with an optional seed.

### NkHashMurmur3_32

```cpp
uint32 NkHashMurmur3_32(const char *str, usize length, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Computes the 32-bit MurmurHash3 hash with a length and a seed.

### NkHashMurmur3_128

```cpp
void NkHashMurmur3_128(NkStringView str, uint64 out[2], uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Computes the 128-bit MurmurHash3 hash.

### NkHashMurmur3_128

```cpp
void NkHashMurmur3_128(const char *str, usize length, uint64 out[2], uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Computes the 128-bit MurmurHash3 hash with an explicit length.

### NkHashCity64

```cpp
uint64 NkHashCity64(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes the 64-bit CityHash hash of a string view.

### NkHashCity64

```cpp
uint64 NkHashCity64(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes the 64-bit CityHash hash with an explicit length.

### NkHashCity128

```cpp
void NkHashCity128(NkStringView str, uint64 out[2]) NKENTSEU_NOEXCEPT
```

Computes the 128-bit CityHash hash.

### NkHashCity128

```cpp
void NkHashCity128(const char *str, usize length, uint64 out[2]) NKENTSEU_NOEXCEPT
```

Computes the 128-bit CityHash hash with an explicit length.

### NkHashSDBM32

```cpp
uint32 NkHashSDBM32(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes the 32-bit SDBM hash of a string view.

### NkHashSDBM32

```cpp
uint32 NkHashSDBM32(const char *str) NKENTSEU_NOEXCEPT
```

Computes the 32-bit SDBM hash of a C-string pointer.

### NkHashSDBM32

```cpp
uint32 NkHashSDBM32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes the 32-bit SDBM hash with an explicit length.

### NkHashDJB2_32

```cpp
uint32 NkHashDJB2_32(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes the 32-bit DJB2 hash of a string view.

### NkHashDJB2_32

```cpp
uint32 NkHashDJB2_32(const char *str) NKENTSEU_NOEXCEPT
```

Computes the 32-bit DJB2 hash of a C-string pointer.

### NkHashDJB2_32

```cpp
uint32 NkHashDJB2_32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes the 32-bit DJB2 hash with an explicit length.

### NkHashDJB2_64

```cpp
uint64 NkHashDJB2_64(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes the 64-bit DJB2 hash of a string view.

### NkHashDJB2_64

```cpp
uint64 NkHashDJB2_64(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes the 64-bit DJB2 hash with an explicit length.

### NkHashCRC32

```cpp
uint32 NkHashCRC32(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes the CRC32 hash of a string view.

### NkHashCRC32

```cpp
uint32 NkHashCRC32(const char *str) NKENTSEU_NOEXCEPT
```

Computes the CRC32 hash of a C-string pointer.

### NkHashCRC32

```cpp
uint32 NkHashCRC32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes the CRC32 hash with an explicit length.

### NkHashAdler32

```cpp
uint32 NkHashAdler32(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes the Adler-32 checksum of a string view.

### NkHashAdler32

```cpp
uint32 NkHashAdler32(const char *str) NKENTSEU_NOEXCEPT
```

Computes the Adler-32 checksum of a C-string pointer.

### NkHashAdler32

```cpp
uint32 NkHashAdler32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes the Adler-32 checksum with an explicit length.

### NkHashXX32

```cpp
uint32 NkHashXX32(NkStringView str, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Computes the 32-bit XXHash hash with an optional seed.

### NkHashXX32

```cpp
uint32 NkHashXX32(const char *str, usize length, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Computes the 32-bit XXHash hash with a length and a seed.

### NkHashXX64

```cpp
uint64 NkHashXX64(NkStringView str, uint64 seed = 0) NKENTSEU_NOEXCEPT
```

Computes the 64-bit XXHash hash with an optional seed.

### NkHashXX64

```cpp
uint64 NkHashXX64(const char *str, usize length, uint64 seed = 0) NKENTSEU_NOEXCEPT
```

Computes the 64-bit XXHash hash with a length and a seed.

### NkHashJenkins32

```cpp
uint32 NkHashJenkins32(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes the 32-bit Jenkins one-at-a-time hash.

### NkHashJenkins32

```cpp
uint32 NkHashJenkins32(const char *str) NKENTSEU_NOEXCEPT
```

Computes the Jenkins one-at-a-time hash of a C-string pointer.

### NkHashJenkins32

```cpp
uint32 NkHashJenkins32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes the Jenkins one-at-a-time hash with an explicit length.

### NkHashLookup3

```cpp
uint32 NkHashLookup3(NkStringView str, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Computes the Lookup3 hash with an optional seed.

### NkHashLookup3

```cpp
uint32 NkHashLookup3(const char *str, usize length, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Computes the Lookup3 hash with a length and a seed.

### NkHashSpooky128

```cpp
void NkHashSpooky128(NkStringView str, uint64 out[2], uint64 seed1 = 0, uint64 seed2 = 0) NKENTSEU_NOEXCEPT
```

Computes the 128-bit SpookyHash hash with two seeds.

### NkHashSpooky128

```cpp
void NkHashSpooky128(const char *str, usize length, uint64 out[2], uint64 seed1 = 0, uint64 seed2 = 0) NKENTSEU_NOEXCEPT
```

Computes the 128-bit SpookyHash hash with a length and seeds.

### NkHash

```cpp
inline uint64 NkHash(NkStringView str) NKENTSEU_NOEXCEPT
```

Default hash function that uses 64-bit FNV-1a.

### NkHash32

```cpp
inline uint32 NkHash32(NkStringView str) NKENTSEU_NOEXCEPT
```

Default 32-bit hash function that uses FNV-1a.

### NkHash64

```cpp
inline uint64 NkHash64(NkStringView str) NKENTSEU_NOEXCEPT
```

Default 64-bit hash function that uses FNV-1a.

### NkHashCombine

```cpp
template <typename T> inline T NkHashCombine(T seed, const T &hash) NKENTSEU_NOEXCEPT
```

Combines two hash values into one.

### NkHashCombine

```cpp
template <typename T, typename... Args> inline T NkHashCombine(T seed, const T &hash, Args... args) NKENTSEU_NOEXCEPT
```

Recursively combines several hash values.

### NkHashIgnoreCase32

```cpp
uint32 NkHashIgnoreCase32(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes a case-insensitive 32-bit hash.

### NkHashIgnoreCase64

```cpp
uint64 NkHashIgnoreCase64(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes a case-insensitive 64-bit hash.

### NkHashFNV1aIgnoreCase32

```cpp
uint32 NkHashFNV1aIgnoreCase32(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes a case-insensitive 32-bit FNV-1a hash.

### NkHashFNV1aIgnoreCase64

```cpp
uint64 NkHashFNV1aIgnoreCase64(NkStringView str) NKENTSEU_NOEXCEPT
```

Computes a case-insensitive 64-bit FNV-1a hash.

### NkHash32IgnoreCase

```cpp
inline uint32 NkHash32IgnoreCase(NkStringView str) NKENTSEU_NOEXCEPT
```

32-bit wrapper for the case-insensitive hash.

### NkHash64IgnoreCase

```cpp
inline uint64 NkHash64IgnoreCase(NkStringView str) NKENTSEU_NOEXCEPT
```

64-bit wrapper for the case-insensitive hash.

### NkHashCompileTime32

```cpp
constexpr uint32 NkHashCompileTime32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes a 32-bit FNV-1a hash at compile time.

### NkHashCompileTime64

```cpp
constexpr uint64 NkHashCompileTime64(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Computes a 64-bit FNV-1a hash at compile time.

### operator""_hash32

```cpp
constexpr uint32 operator""_hash32(const char *str, size_t length) NKENTSEU_NOEXCEPT
```

Literal "_hash32" for a 32-bit compile-time hash.

### operator""_hash64

```cpp
constexpr uint64 operator""_hash64(const char *str, size_t length) NKENTSEU_NOEXCEPT
```

Literal "_hash64" for a 64-bit compile-time hash.

### operator""_hash

```cpp
constexpr uint32 operator""_hash(const char *str, size_t length) NKENTSEU_NOEXCEPT
```

Literal "_hash", an alias of _hash32 for a compile-time hash.

### operator""_murmur

```cpp
constexpr uint32 operator""_murmur(const char *str, size_t length) NKENTSEU_NOEXCEPT
```

Literal "_murmur" (falls back to FNV because MurmurHash is not constexpr).

### NkHashFast32

```cpp
uint32 NkHashFast32(NkStringView str) NKENTSEU_NOEXCEPT
```

Hash function optimized for short strings (32 bits).

### NkHashFast64

```cpp
uint64 NkHashFast64(NkStringView str) NKENTSEU_NOEXCEPT
```

Hash function optimized for short strings (64 bits).

### NkHashSHA1

```cpp
void NkHashSHA1(NkStringView str, uint8 out[20]) NKENTSEU_NOEXCEPT
```

Computes a simplified SHA-1 hash (not secure).

### NkHashSHA1

```cpp
void NkHashSHA1(const char *str, usize length, uint8 out[20]) NKENTSEU_NOEXCEPT
```

Computes a simplified SHA-1 hash with an explicit length.

### NkHashToHex32

```cpp
NkString NkHashToHex32(uint32 hash) NKENTSEU_NOEXCEPT
```

Converts a 32-bit hash to a hexadecimal string.

### NkHashToHex64

```cpp
NkString NkHashToHex64(uint64 hash) NKENTSEU_NOEXCEPT
```

Converts a 64-bit hash to a hexadecimal string.

### NkHashToHex128

```cpp
NkString NkHashToHex128(const uint64 hash[2]) NKENTSEU_NOEXCEPT
```

Converts a 128-bit hash to a hexadecimal string.

### NkHashToBase64_32

```cpp
NkString NkHashToBase64_32(uint32 hash) NKENTSEU_NOEXCEPT
```

Encodes a 32-bit hash as a Base64 string.

### NkHashToBase64_64

```cpp
NkString NkHashToBase64_64(uint64 hash) NKENTSEU_NOEXCEPT
```

Encodes a 64-bit hash as a Base64 string.

### NkHashMulti

```cpp
uint64 NkHashMulti(NkStringView str1, NkStringView str2) NKENTSEU_NOEXCEPT
```

Combines the hash of two strings into a 64-bit value.

### NkHashMulti

```cpp
uint64 NkHashMulti(NkStringView str1, NkStringView str2, NkStringView str3) NKENTSEU_NOEXCEPT
```

Combines the hash of three strings into a 64-bit value.

### NkHashMulti

```cpp
template <typename... Args> inline uint64 NkHashMulti(NkStringView first, Args... args) NKENTSEU_NOEXCEPT
```

Combines the hash of N strings through variadic templates.

### NkHashBenchmark

```cpp
void NkHashBenchmark(NkStringView testString, usize iterations = 1000000) NKENTSEU_NOEXCEPT
```

Runs a performance benchmark on the hash algorithms.

### NkHashCollisionProbability

```cpp
double NkHashCollisionProbability(usize numItems, usize hashSpace) NKENTSEU_NOEXCEPT
```

Estimates the collision probability for a given hash space.

