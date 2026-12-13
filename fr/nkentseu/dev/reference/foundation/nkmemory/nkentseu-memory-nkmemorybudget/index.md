# nkentseu::memory::NkMemoryBudget

Gestionnaire de budgets mémoire par catégorie

`#include "NKMemory/NkTag.h"`

## Hiérarchie

- Classes de base : aucune
- Classes dérivées : aucune

## Membres

### SetBudget

```cpp
static void SetBudget(NkMemoryTag tag, nk_uint64 bytes) noexcept
```

Définit le budget maximal pour une catégorie mémoire

### GetBudget

```cpp
[[nodiscard]] static nk_uint64 GetBudget(NkMemoryTag tag) noexcept
```

Obtient le budget configuré pour une catégorie

### OnAllocate

```cpp
static void OnAllocate(NkMemoryTag tag, nk_uint64 bytes) noexcept
```

Notifie une allocation au système de tagging

### OnDeallocate

```cpp
static void OnDeallocate(NkMemoryTag tag, nk_uint64 bytes) noexcept
```

Notifie une deallocation au système de tagging

### GetBudgetRemaining

```cpp
[[nodiscard]] static nk_int64 GetBudgetRemaining(NkMemoryTag tag) noexcept
```

Calcule le budget restant pour une catégorie

### IsOverBudget

```cpp
[[nodiscard]] static nk_bool IsOverBudget(NkMemoryTag tag) noexcept
```

Teste si une catégorie a dépassé son budget

### GetStats

```cpp
[[nodiscard]] static NkMemoryTagStats GetStats(NkMemoryTag tag) noexcept
```

Obtient les statistiques complètes pour une catégorie

### DumpStats

```cpp
static void DumpStats() noexcept
```

Dump formaté de toutes les statistiques mémoire

### ResetStats

```cpp
static void ResetStats() noexcept
```

Reset toutes les statistiques (pour benchmarks isolés)

### SetBudgetAlertsEnabled

```cpp
static void SetBudgetAlertsEnabled(nk_bool enabled) noexcept
```

Active/désactive les alertes de dépassement de budget

### SetBudgetWarningThreshold

```cpp
static void SetBudgetWarningThreshold(float32 threshold) noexcept
```

Définit le seuil d'alerte préventive (% du budget)
