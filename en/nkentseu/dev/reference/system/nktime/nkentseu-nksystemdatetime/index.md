# nkentseu::NkSystemDateTime

A calendar instant, split into parts. The fields are already separate because this is how they are used: to stamp, to name, to display.

`#include "NKTime/NkSystemClock.h"`


## Tutorials

- Your first program with NKTime
- NKTime: measure time, say a duration, read the date
- The NKTime examples

## Property descriptions

### year

```cpp
int32 year = 0
```



### month

```cpp
int32 month = 0
```



### day

```cpp
int32 day = 0
```



### hour

```cpp
int32 hour = 0
```



### minute

```cpp
int32 minute = 0
```



### second

```cpp
int32 second = 0
```



### millisecond

```cpp
int32 millisecond = 0
```



### valid

```cpp
bool valid = false
```

True if the reading worked. A `false` must be seen: stamping a file with an empty date makes names that silently collide.
