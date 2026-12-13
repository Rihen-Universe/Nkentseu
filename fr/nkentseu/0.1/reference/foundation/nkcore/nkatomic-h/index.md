# NkAtomic.h

`#include "NKCore/NkAtomic.h"`

## Types

- [nkentseu::NkMemoryOrder](../nkentseu-nkmemoryorder/index.md)
- [nkentseu::NkAtomic](../nkentseu-nkatomic/index.md)
- [nkentseu::NkAtomicFlag](../nkentseu-nkatomicflag/index.md)
- [nkentseu::NkSpinLock](../nkentseu-nkspinlock/index.md)
- [nkentseu::NkScopedSpinLock](../nkentseu-nkscopedspinlock/index.md)

## Fonctions

### NkAtomicThreadFence

```cpp
void NkAtomicThreadFence(NkMemoryOrder order = NkMemoryOrder::NK_SEQCST)
```

Barrière mémoire pour thread courant

### NkAtomicAcquireFence

```cpp
void NkAtomicAcquireFence()
```

Barrière acquire (empêche le réordonnancement après)

### NkAtomicReleaseFence

```cpp
void NkAtomicReleaseFence()
```

Barrière release (empêche le réordonnancement avant)

### NkAtomicCompileBarrier

```cpp
void NkAtomicCompileBarrier()
```

Barrière compile-time uniquement (pas d'instruction CPU)

### NkAtomicIncrement

```cpp
template <typename T> T NkAtomicIncrement(NkAtomic<T> &atomic, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST)
```

Incrémente atomiquement et retourne l'ancienne valeur

### NkAtomicDecrement

```cpp
template <typename T> T NkAtomicDecrement(NkAtomic<T> &atomic, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST)
```

Décrémente atomiquement et retourne l'ancienne valeur

### NkAtomicAdd

```cpp
template <typename T> T NkAtomicAdd(NkAtomic<T> &atomic, T value, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST)
```

Ajoute atomiquement et retourne la nouvelle valeur

### NkAtomicSubtract

```cpp
template <typename T> T NkAtomicSubtract(NkAtomic<T> &atomic, T value, NkMemoryOrder order = NkMemoryOrder::NK_SEQCST)
```

Soustrait atomiquement et retourne la nouvelle valeur

## Alias

### NkAtomicBool

```cpp
using NkAtomicBool = NkAtomic<nk_bool>
```

Atomic bool

### NkAtomicInt8

```cpp
using NkAtomicInt8 = NkAtomic<nk_int8>
```

Atomic int8

### NkAtomicInt16

```cpp
using NkAtomicInt16 = NkAtomic<nk_int16>
```

Atomic int16

### NkAtomicInt32

```cpp
using NkAtomicInt32 = NkAtomic<nk_int32>
```

Atomic int32

### NkAtomicInt64

```cpp
using NkAtomicInt64 = NkAtomic<nk_int64>
```

Atomic int64

### NkAtomicInt

```cpp
using NkAtomicInt = NkAtomic<nk_int32>
```

Atomic int (alias vers int32)

### NkAtomicUInt8

```cpp
using NkAtomicUInt8 = NkAtomic<nk_uint8>
```

Atomic uint8

### NkAtomicUInt16

```cpp
using NkAtomicUInt16 = NkAtomic<nk_uint16>
```

Atomic uint16

### NkAtomicUInt32

```cpp
using NkAtomicUInt32 = NkAtomic<nk_uint32>
```

Atomic uint32

### NkAtomicUInt64

```cpp
using NkAtomicUInt64 = NkAtomic<nk_uint64>
```

Atomic uint64

### NkAtomicUint

```cpp
using NkAtomicUint = NkAtomic<nk_uint32>
```

Atomic uint (alias vers uint32)

### NkAtomicSize

```cpp
using NkAtomicSize = NkAtomic<nk_size>
```

Atomic size_t

### NkAtomicPtr

```cpp
using NkAtomicPtr = NkAtomic<void *>
```

Atomic void*

### NkSpinLockGuard

```cpp
using NkSpinLockGuard = NkScopedSpinLock
```



