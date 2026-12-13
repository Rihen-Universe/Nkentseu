# nkentseu::NkAssertHandler

Global assertion handler with a configurable callback

`#include "NKCore/Assert/NkAssertHandler.h"`


## Tutorials

- NKCore: the basic types and tools

## Method descriptions

### GetCallback

```cpp
static NkAssertCallback GetCallback()
```

Returns the callback currently registered

### SetCallback

```cpp
static void SetCallback(NkAssertCallback callback)
```

Sets a custom callback to handle assertions

### DefaultCallback

```cpp
static NkAssertAction DefaultCallback(const NkAssertionInfo &info)
```

Default callback, with a behavior that depends on debug or release

### HandleAssertion

```cpp
static NkAssertAction HandleAssertion(const NkAssertionInfo &info)
```

Main entry point for handling a failed assertion
