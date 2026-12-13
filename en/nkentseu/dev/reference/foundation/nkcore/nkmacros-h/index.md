# NkMacros.h

`#include "NKCore/NkMacros.h"`

## Macros

### NKENTSEU_STRINGIFY_IMPL

```cpp
#define NKENTSEU_STRINGIFY_IMPL(x)
```



### NKENTSEU_STRINGIFY

```cpp
#define NKENTSEU_STRINGIFY(x)
```



### NKENTSEU_CONCAT_IMPL

```cpp
#define NKENTSEU_CONCAT_IMPL(a, b)
```



### NKENTSEU_CONCAT

```cpp
#define NKENTSEU_CONCAT(a, b)
```



### NKENTSEU_CONCAT3

```cpp
#define NKENTSEU_CONCAT3(a, b, c)
```



### NKENTSEU_CONCAT4

```cpp
#define NKENTSEU_CONCAT4(a, b, c, d)
```



### NKENTSEU_ARRAY_SIZE

```cpp
#define NKENTSEU_ARRAY_SIZE(arr)
```



### NKENTSEU_VA_ARGS_COUNT_IMPL

```cpp
#define NKENTSEU_VA_ARGS_COUNT_IMPL(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, N, ...)
```



### NKENTSEU_VA_ARGS_COUNT

```cpp
#define NKENTSEU_VA_ARGS_COUNT(...)
```



### NKENTSEU_BIT

```cpp
#define NKENTSEU_BIT(x)
```



### NKENTSEU_BIT64

```cpp
#define NKENTSEU_BIT64(x)
```



### NKENTSEU_BIT_TEST

```cpp
#define NKENTSEU_BIT_TEST(v, b)
```



### NKENTSEU_BIT_SET

```cpp
#define NKENTSEU_BIT_SET(v, b)
```



### NKENTSEU_BIT_CLEAR

```cpp
#define NKENTSEU_BIT_CLEAR(v, b)
```



### NKENTSEU_BIT_TOGGLE

```cpp
#define NKENTSEU_BIT_TOGGLE(v, b)
```



### NKENTSEU_KILOBYTES

```cpp
#define NKENTSEU_KILOBYTES(x)
```



### NKENTSEU_MEGABYTES

```cpp
#define NKENTSEU_MEGABYTES(x)
```



### NKENTSEU_GIGABYTES

```cpp
#define NKENTSEU_GIGABYTES(x)
```



### NKENTSEU_TERABYTES

```cpp
#define NKENTSEU_TERABYTES(x)
```



### NKENTSEU_ALIGN_PTR

```cpp
#define NKENTSEU_ALIGN_PTR(ptr, alignment)
```



### NK_MIN

```cpp
#define NK_MIN(a, b)
```



### NK_MAX

```cpp
#define NK_MAX(a, b)
```



### NK_CLAMP

```cpp
#define NK_CLAMP(v, lo, hi)
```



### NK_ABS

```cpp
#define NK_ABS(x)
```



### NK_SWAP

```cpp
#define NK_SWAP(a, b, type)
```



### NKENTSEU_UNUSED

```cpp
#define NKENTSEU_UNUSED(x)
```



### NKENTSEU_UNUSED2

```cpp
#define NKENTSEU_UNUSED2(x, y)
```



### NKENTSEU_UNUSED3

```cpp
#define NKENTSEU_UNUSED3(x, y, z)
```



### NKENTSEU_UNUSED4

```cpp
#define NKENTSEU_UNUSED4(x, y, z, w)
```



### NKENTSEU_OFFSETOF

```cpp
#define NKENTSEU_OFFSETOF(type, member)
```



### NKENTSEU_CONTAINER_OF

```cpp
#define NKENTSEU_CONTAINER_OF(ptr, type, member)
```



### NKENTSEU_BLOCK_BEGIN

```cpp
#define NKENTSEU_BLOCK_BEGIN
```



### NKENTSEU_BLOCK_END

```cpp
#define NKENTSEU_BLOCK_END
```



### NKENTSEU_DEFER_CONCAT

```cpp
#define NKENTSEU_DEFER_CONCAT(a, b)
```



### NKENTSEU_DEFER_VARNAME

```cpp
#define NKENTSEU_DEFER_VARNAME(a, b)
```



### NKENTSEU_DEFER

```cpp
#define NKENTSEU_DEFER(code)
```



### NKENTSEU_STATIC_ASSERT

```cpp
#define NKENTSEU_STATIC_ASSERT(cond, msg)
```



### NKENTSEU_SAME_TYPE

```cpp
#define NKENTSEU_SAME_TYPE(a, b)
```



### NKENTSEU_SIZEOF_TYPE

```cpp
#define NKENTSEU_SIZEOF_TYPE(type)
```



### NKENTSEU_SIZEOF_MEMBER

```cpp
#define NKENTSEU_SIZEOF_MEMBER(type, member)
```



### NKENTSEU_WILL_ADD_OVERFLOW

```cpp
#define NKENTSEU_WILL_ADD_OVERFLOW(a, b, max)
```



### NKENTSEU_WILL_MUL_OVERFLOW

```cpp
#define NKENTSEU_WILL_MUL_OVERFLOW(a, b, max)
```



### NKENTSEU_COMPILE_MESSAGE

```cpp
#define NKENTSEU_COMPILE_MESSAGE(msg)
```



### NKENTSEU_TODO

```cpp
#define NKENTSEU_TODO(msg)
```



### NKENTSEU_FIXME

```cpp
#define NKENTSEU_FIXME(msg)
```



### NKENTSEU_STATIC_ARRAY

```cpp
#define NKENTSEU_STATIC_ARRAY(size)
```



### NKENTSEU_VERSION_ENCODE

```cpp
#define NKENTSEU_VERSION_ENCODE(major, minor, patch)
```



### NKENTSEU_VERSION_MAJOR

```cpp
#define NKENTSEU_VERSION_MAJOR(v)
```



### NKENTSEU_VERSION_MINOR

```cpp
#define NKENTSEU_VERSION_MINOR(v)
```



### NKENTSEU_VERSION_PATCH

```cpp
#define NKENTSEU_VERSION_PATCH(v)
```



### NKENTSEU_FOR_EACH_IMPL1

```cpp
#define NKENTSEU_FOR_EACH_IMPL1(f, a)
```



### NKENTSEU_FOR_EACH_IMPL2

```cpp
#define NKENTSEU_FOR_EACH_IMPL2(f, a, b)
```



### NKENTSEU_FOR_EACH_IMPL3

```cpp
#define NKENTSEU_FOR_EACH_IMPL3(f, a, b, c)
```



### NKENTSEU_FOR_EACH_IMPL4

```cpp
#define NKENTSEU_FOR_EACH_IMPL4(f, a, b, c, d)
```



### NKENTSEU_FOR_EACH_IMPL

```cpp
#define NKENTSEU_FOR_EACH_IMPL(f, count, ...)
```



### NKENTSEU_FOR_EACH

```cpp
#define NKENTSEU_FOR_EACH(f, ...)
```



### NKENTSEU_MASK_ADDRESS

```cpp
#define NKENTSEU_MASK_ADDRESS(ptr)
```



### NKENTSEU_POINTER_DISTANCE

```cpp
#define NKENTSEU_POINTER_DISTANCE(ptr1, ptr2)
```



### NKENTSEU_DEGREES_TO_RADIANS

```cpp
#define NKENTSEU_DEGREES_TO_RADIANS(d)
```



### NKENTSEU_RADIANS_TO_DEGREES

```cpp
#define NKENTSEU_RADIANS_TO_DEGREES(r)
```



### NKENTSEU_LIKELY

```cpp
#define NKENTSEU_LIKELY(x)
```



### NKENTSEU_UNLIKELY

```cpp
#define NKENTSEU_UNLIKELY(x)
```



### NKENTSEU_UNREACHABLE

```cpp
#define NKENTSEU_UNREACHABLE()
```



