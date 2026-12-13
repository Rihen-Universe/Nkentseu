# nkentseu::memory::NkMemoryBudget

Manager of memory budgets by category

`#include "NKMemory/NkTag.h"`

## Hierarchy

- Base classes : none
- Derived classes : none

## Members

### SetBudget

```cpp
static void SetBudget(NkMemoryTag tag, nk_uint64 bytes) noexcept
```

Sets the maximum budget for a memory category

### GetBudget

```cpp
[[nodiscard]] static nk_uint64 GetBudget(NkMemoryTag tag) noexcept
```

Gets the budget configured for a category

### OnAllocate

```cpp
static void OnAllocate(NkMemoryTag tag, nk_uint64 bytes) noexcept
```

Tells the tagging system about an allocation

### OnDeallocate

```cpp
static void OnDeallocate(NkMemoryTag tag, nk_uint64 bytes) noexcept
```

Tells the tagging system about a deallocation

### GetBudgetRemaining

```cpp
[[nodiscard]] static nk_int64 GetBudgetRemaining(NkMemoryTag tag) noexcept
```

Computes the remaining budget for a category

### IsOverBudget

```cpp
[[nodiscard]] static nk_bool IsOverBudget(NkMemoryTag tag) noexcept
```

Tests whether a category went over its budget

### GetStats

```cpp
[[nodiscard]] static NkMemoryTagStats GetStats(NkMemoryTag tag) noexcept
```

Gets the complete statistics for a category

### DumpStats

```cpp
static void DumpStats() noexcept
```

Formatted dump of all the memory statistics

### ResetStats

```cpp
static void ResetStats() noexcept
```

Resets all the statistics (for isolated benchmarks)

### SetBudgetAlertsEnabled

```cpp
static void SetBudgetAlertsEnabled(nk_bool enabled) noexcept
```

Enables or disables the budget overrun alerts

### SetBudgetWarningThreshold

```cpp
static void SetBudgetWarningThreshold(float32 threshold) noexcept
```

Sets the threshold of the preventive alert (% of the budget)
