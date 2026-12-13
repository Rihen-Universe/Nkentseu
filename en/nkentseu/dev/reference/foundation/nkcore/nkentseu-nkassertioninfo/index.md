# nkentseu::NkAssertionInfo

Context information captured when an assertion fails

`#include "NKCore/Assert/NkAssertion.h"`


## Tutorials

- NKCore: the basic types and tools

## Property descriptions

### expression

```cpp
const nk_char *expression
```

Expression of the assertion that failed

### message

```cpp
const nk_char *message
```

Optional custom message given by the developer

### file

```cpp
const nk_char *file
```

Path of the source file that holds the failed assertion

### line

```cpp
nk_int32 line
```

Line number in the source file

### function

```cpp
const nk_char *function
```

Name of the function that holds the assertion
