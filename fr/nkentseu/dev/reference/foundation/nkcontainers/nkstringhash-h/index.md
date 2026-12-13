# NkStringHash.h

`#include "NKContainers/String/NkStringHash.h"`

## Types

- [nkentseu::string::NkStringHash](../nkentseu-string-nkstringhash/index.md)
- [nkentseu::string::NkStringHashIgnoreCase](../nkentseu-string-nkstringhashignorecase/index.md)
- [nkentseu::string::NkSeededStringHash](../nkentseu-string-nkseededstringhash/index.md)
- [nkentseu::string::NkStringHashEqual](../nkentseu-string-nkstringhashequal/index.md)
- [nkentseu::string::NkStringHashEqualIgnoreCase](../nkentseu-string-nkstringhashequalignorecase/index.md)

## Fonctions

### NkHashFNV1a32

```cpp
uint32 NkHashFNV1a32(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte FNV-1a sur 32 bits pour une vue de chaîne.

### NkHashFNV1a32

```cpp
uint32 NkHashFNV1a32(const char *str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte FNV-1a sur 32 bits pour un pointeur C-string.

### NkHashFNV1a32

```cpp
uint32 NkHashFNV1a32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte FNV-1a sur 32 bits avec longueur explicite.

### NkHashFNV1a64

```cpp
uint64 NkHashFNV1a64(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte FNV-1a sur 64 bits pour une vue de chaîne.

### NkHashFNV1a64

```cpp
uint64 NkHashFNV1a64(const char *str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte FNV-1a sur 64 bits pour un pointeur C-string.

### NkHashFNV1a64

```cpp
uint64 NkHashFNV1a64(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte FNV-1a sur 64 bits avec longueur explicite.

### NkHashMurmur3_32

```cpp
uint32 NkHashMurmur3_32(NkStringView str, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte MurmurHash3 sur 32 bits avec graine optionnelle.

### NkHashMurmur3_32

```cpp
uint32 NkHashMurmur3_32(const char *str, usize length, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte MurmurHash3 sur 32 bits avec longueur et graine.

### NkHashMurmur3_128

```cpp
void NkHashMurmur3_128(NkStringView str, uint64 out[2], uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte MurmurHash3 sur 128 bits.

### NkHashMurmur3_128

```cpp
void NkHashMurmur3_128(const char *str, usize length, uint64 out[2], uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte MurmurHash3 sur 128 bits avec longueur explicite.

### NkHashCity64

```cpp
uint64 NkHashCity64(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte CityHash sur 64 bits pour une vue de chaîne.

### NkHashCity64

```cpp
uint64 NkHashCity64(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte CityHash sur 64 bits avec longueur explicite.

### NkHashCity128

```cpp
void NkHashCity128(NkStringView str, uint64 out[2]) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte CityHash sur 128 bits.

### NkHashCity128

```cpp
void NkHashCity128(const char *str, usize length, uint64 out[2]) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte CityHash sur 128 bits avec longueur explicite.

### NkHashSDBM32

```cpp
uint32 NkHashSDBM32(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte SDBM sur 32 bits pour une vue de chaîne.

### NkHashSDBM32

```cpp
uint32 NkHashSDBM32(const char *str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte SDBM sur 32 bits pour un pointeur C-string.

### NkHashSDBM32

```cpp
uint32 NkHashSDBM32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte SDBM sur 32 bits avec longueur explicite.

### NkHashDJB2_32

```cpp
uint32 NkHashDJB2_32(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte DJB2 sur 32 bits pour une vue de chaîne.

### NkHashDJB2_32

```cpp
uint32 NkHashDJB2_32(const char *str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte DJB2 sur 32 bits pour un pointeur C-string.

### NkHashDJB2_32

```cpp
uint32 NkHashDJB2_32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte DJB2 sur 32 bits avec longueur explicite.

### NkHashDJB2_64

```cpp
uint64 NkHashDJB2_64(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte DJB2 sur 64 bits pour une vue de chaîne.

### NkHashDJB2_64

```cpp
uint64 NkHashDJB2_64(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte DJB2 sur 64 bits avec longueur explicite.

### NkHashCRC32

```cpp
uint32 NkHashCRC32(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte CRC32 pour une vue de chaîne.

### NkHashCRC32

```cpp
uint32 NkHashCRC32(const char *str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte CRC32 pour un pointeur C-string.

### NkHashCRC32

```cpp
uint32 NkHashCRC32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte CRC32 avec longueur explicite.

### NkHashAdler32

```cpp
uint32 NkHashAdler32(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule la somme de contrôle Adler-32 pour une vue de chaîne.

### NkHashAdler32

```cpp
uint32 NkHashAdler32(const char *str) NKENTSEU_NOEXCEPT
```

Calcule la somme de contrôle Adler-32 pour un pointeur C-string.

### NkHashAdler32

```cpp
uint32 NkHashAdler32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule la somme de contrôle Adler-32 avec longueur explicite.

### NkHashXX32

```cpp
uint32 NkHashXX32(NkStringView str, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte XXHash sur 32 bits avec graine optionnelle.

### NkHashXX32

```cpp
uint32 NkHashXX32(const char *str, usize length, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte XXHash sur 32 bits avec longueur et graine.

### NkHashXX64

```cpp
uint64 NkHashXX64(NkStringView str, uint64 seed = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte XXHash sur 64 bits avec graine optionnelle.

### NkHashXX64

```cpp
uint64 NkHashXX64(const char *str, usize length, uint64 seed = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte XXHash sur 64 bits avec longueur et graine.

### NkHashJenkins32

```cpp
uint32 NkHashJenkins32(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte Jenkins one-at-a-time sur 32 bits.

### NkHashJenkins32

```cpp
uint32 NkHashJenkins32(const char *str) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte Jenkins one-at-a-time pour un pointeur C-string.

### NkHashJenkins32

```cpp
uint32 NkHashJenkins32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte Jenkins one-at-a-time avec longueur explicite.

### NkHashLookup3

```cpp
uint32 NkHashLookup3(NkStringView str, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte Lookup3 avec graine optionnelle.

### NkHashLookup3

```cpp
uint32 NkHashLookup3(const char *str, usize length, uint32 seed = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte Lookup3 avec longueur et graine.

### NkHashSpooky128

```cpp
void NkHashSpooky128(NkStringView str, uint64 out[2], uint64 seed1 = 0, uint64 seed2 = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte SpookyHash sur 128 bits avec deux graines.

### NkHashSpooky128

```cpp
void NkHashSpooky128(const char *str, usize length, uint64 out[2], uint64 seed1 = 0, uint64 seed2 = 0) NKENTSEU_NOEXCEPT
```

Calcule l'empreinte SpookyHash sur 128 bits avec longueur et graines.

### NkHash

```cpp
inline uint64 NkHash(NkStringView str) NKENTSEU_NOEXCEPT
```

Fonction de hachage par défaut utilisant FNV-1a 64 bits.

### NkHash32

```cpp
inline uint32 NkHash32(NkStringView str) NKENTSEU_NOEXCEPT
```

Fonction de hachage 32 bits par défaut utilisant FNV-1a.

### NkHash64

```cpp
inline uint64 NkHash64(NkStringView str) NKENTSEU_NOEXCEPT
```

Fonction de hachage 64 bits par défaut utilisant FNV-1a.

### NkHashCombine

```cpp
template <typename T> inline T NkHashCombine(T seed, const T &hash) NKENTSEU_NOEXCEPT
```

Combine deux valeurs de hachage en une seule.

### NkHashCombine

```cpp
template <typename T, typename... Args> inline T NkHashCombine(T seed, const T &hash, Args... args) NKENTSEU_NOEXCEPT
```

Combine récursivement plusieurs valeurs de hachage.

### NkHashIgnoreCase32

```cpp
uint32 NkHashIgnoreCase32(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule un hachage 32 bits insensible à la casse.

### NkHashIgnoreCase64

```cpp
uint64 NkHashIgnoreCase64(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule un hachage 64 bits insensible à la casse.

### NkHashFNV1aIgnoreCase32

```cpp
uint32 NkHashFNV1aIgnoreCase32(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule un hachage FNV-1a 32 bits insensible à la casse.

### NkHashFNV1aIgnoreCase64

```cpp
uint64 NkHashFNV1aIgnoreCase64(NkStringView str) NKENTSEU_NOEXCEPT
```

Calcule un hachage FNV-1a 64 bits insensible à la casse.

### NkHash32IgnoreCase

```cpp
inline uint32 NkHash32IgnoreCase(NkStringView str) NKENTSEU_NOEXCEPT
```

Wrapper 32 bits pour le hachage insensible à la casse.

### NkHash64IgnoreCase

```cpp
inline uint64 NkHash64IgnoreCase(NkStringView str) NKENTSEU_NOEXCEPT
```

Wrapper 64 bits pour le hachage insensible à la casse.

### NkHashCompileTime32

```cpp
constexpr uint32 NkHashCompileTime32(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule un hachage FNV-1a 32 bits à la compilation.

### NkHashCompileTime64

```cpp
constexpr uint64 NkHashCompileTime64(const char *str, usize length) NKENTSEU_NOEXCEPT
```

Calcule un hachage FNV-1a 64 bits à la compilation.

### operator""_hash32

```cpp
constexpr uint32 operator""_hash32(const char *str, size_t length) NKENTSEU_NOEXCEPT
```

Littéral "_hash32" pour hachage 32 bits compile-time.

### operator""_hash64

```cpp
constexpr uint64 operator""_hash64(const char *str, size_t length) NKENTSEU_NOEXCEPT
```

Littéral "_hash64" pour hachage 64 bits compile-time.

### operator""_hash

```cpp
constexpr uint32 operator""_hash(const char *str, size_t length) NKENTSEU_NOEXCEPT
```

Littéral "_hash" alias vers _hash32 pour hachage compile-time.

### operator""_murmur

```cpp
constexpr uint32 operator""_murmur(const char *str, size_t length) NKENTSEU_NOEXCEPT
```

Littéral "_murmur" (fallback vers FNV car MurmurHash non constexpr).

### NkHashFast32

```cpp
uint32 NkHashFast32(NkStringView str) NKENTSEU_NOEXCEPT
```

Fonction de hachage optimisée pour les courtes chaînes (32 bits).

### NkHashFast64

```cpp
uint64 NkHashFast64(NkStringView str) NKENTSEU_NOEXCEPT
```

Fonction de hachage optimisée pour les courtes chaînes (64 bits).

### NkHashSHA1

```cpp
void NkHashSHA1(NkStringView str, uint8 out[20]) NKENTSEU_NOEXCEPT
```

Calcule une empreinte SHA-1 simplifiée (non sécurisée).

### NkHashSHA1

```cpp
void NkHashSHA1(const char *str, usize length, uint8 out[20]) NKENTSEU_NOEXCEPT
```

Calcule une empreinte SHA-1 simplifiée avec longueur explicite.

### NkHashToHex32

```cpp
NkString NkHashToHex32(uint32 hash) NKENTSEU_NOEXCEPT
```

Convertit un hachage 32 bits en chaîne hexadécimale.

### NkHashToHex64

```cpp
NkString NkHashToHex64(uint64 hash) NKENTSEU_NOEXCEPT
```

Convertit un hachage 64 bits en chaîne hexadécimale.

### NkHashToHex128

```cpp
NkString NkHashToHex128(const uint64 hash[2]) NKENTSEU_NOEXCEPT
```

Convertit un hachage 128 bits en chaîne hexadécimale.

### NkHashToBase64_32

```cpp
NkString NkHashToBase64_32(uint32 hash) NKENTSEU_NOEXCEPT
```

Encode un hachage 32 bits en chaîne Base64.

### NkHashToBase64_64

```cpp
NkString NkHashToBase64_64(uint64 hash) NKENTSEU_NOEXCEPT
```

Encode un hachage 64 bits en chaîne Base64.

### NkHashMulti

```cpp
uint64 NkHashMulti(NkStringView str1, NkStringView str2) NKENTSEU_NOEXCEPT
```

Combine le hachage de deux chaînes en une valeur 64 bits.

### NkHashMulti

```cpp
uint64 NkHashMulti(NkStringView str1, NkStringView str2, NkStringView str3) NKENTSEU_NOEXCEPT
```

Combine le hachage de trois chaînes en une valeur 64 bits.

### NkHashMulti

```cpp
template <typename... Args> inline uint64 NkHashMulti(NkStringView first, Args... args) NKENTSEU_NOEXCEPT
```

Combine le hachage de N chaînes via variadic templates.

### NkHashBenchmark

```cpp
void NkHashBenchmark(NkStringView testString, usize iterations = 1000000) NKENTSEU_NOEXCEPT
```

Exécute un benchmark de performance sur les algorithmes de hachage.

### NkHashCollisionProbability

```cpp
double NkHashCollisionProbability(usize numItems, usize hashSpace) NKENTSEU_NOEXCEPT
```

Estime la probabilité de collision pour un espace de hachage donné.

