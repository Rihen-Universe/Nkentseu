# NkBuiltin.h

`#include "NKCore/NkBuiltin.h"`

## Functions

### Error

```cpp
inline void Error(const char *msg, const char *file, int line, const char *func)
```

Log of level ERROR with full context

### Warning

```cpp
inline void Warning(const char *msg, const char *file, int line, const char *func)
```

Log of level WARNING with full context

### Info

```cpp
inline void Info(const char *msg, const char *file, int line, const char *func)
```

Log of level INFO with full context

## Macros

### NKENTSEU_BUILTIN_FILE

```cpp
#define NKENTSEU_BUILTIN_FILE
```

Name of the current source file (full or relative path)

### NK_BUILTIN_FILE

```cpp
#define NK_BUILTIN_FILE
```

Compatibility alias for NKENTSEU_BUILTIN_FILE

### NKENTSEU_BUILTIN_LINE

```cpp
#define NKENTSEU_BUILTIN_LINE
```

Current line number in the source file

### NK_BUILTIN_LINE

```cpp
#define NK_BUILTIN_LINE
```

Compatibility alias for NKENTSEU_BUILTIN_LINE

### NKENTSEU_BUILTIN_FUNCTION

```cpp
#define NKENTSEU_BUILTIN_FUNCTION
```

Name of the current function (the format depends on the compiler)

### NK_BUILTIN_FUNCTION

```cpp
#define NK_BUILTIN_FUNCTION
```



### NKENTSEU_BUILTIN_DATE

```cpp
#define NKENTSEU_BUILTIN_DATE
```

Compilation date in the format "Mmm dd yyyy"

### NK_BUILTIN_DATE

```cpp
#define NK_BUILTIN_DATE
```

Compatibility alias for NKENTSEU_BUILTIN_DATE

### NKENTSEU_BUILTIN_TIME

```cpp
#define NKENTSEU_BUILTIN_TIME
```

Compilation time in the format "hh:mm:ss"

### NK_BUILTIN_TIME

```cpp
#define NK_BUILTIN_TIME
```

Compatibility alias for NKENTSEU_BUILTIN_TIME

### NKENTSEU_BUILTIN_TIMESTAMP

```cpp
#define NKENTSEU_BUILTIN_TIMESTAMP
```

Full compilation timestamp (date and time)

### NK_BUILTIN_TIMESTAMP

```cpp
#define NK_BUILTIN_TIMESTAMP
```

Compatibility alias for NKENTSEU_BUILTIN_TIMESTAMP

### NKENTSEU_UNIQUE_ID

```cpp
#define NKENTSEU_UNIQUE_ID
```

Unique identifier based on the line number

### NK_UNIQUE_ID

```cpp
#define NK_UNIQUE_ID
```

Compatibility alias for NKENTSEU_UNIQUE_ID

### NKENTSEU_CONCAT_IMPL

```cpp
#define NKENTSEU_CONCAT_IMPL(a, b)
```



### NKENTSEU_CONCAT

```cpp
#define NKENTSEU_CONCAT(a, b)
```



### NKENTSEU_STRINGIFY_IMPL

```cpp
#define NKENTSEU_STRINGIFY_IMPL(x)
```



### NKENTSEU_STRINGIFY

```cpp
#define NKENTSEU_STRINGIFY(x)
```



### NKENTSEU_UNIQUE_NAME

```cpp
#define NKENTSEU_UNIQUE_NAME(prefix)
```

Joins a prefix and a unique identifier

### NK_UNIQUE_NAME

```cpp
#define NK_UNIQUE_NAME(prefix)
```

Compatibility alias for NKENTSEU_UNIQUE_NAME

### NKENTSEU_COMPILE_MESSAGE

```cpp
#define NKENTSEU_COMPILE_MESSAGE(msg)
```

Prints a custom message at compile time

### NKENTSEU_NOTE

```cpp
#define NKENTSEU_NOTE(msg)
```

Adds an information note for developers

### NKENTSEU_SIMPLE_ASSERT

```cpp
#define NKENTSEU_SIMPLE_ASSERT(condition)
```

Basic assertion inside a do-while block, for syntax safety

### NKENTSEU_PROFILE_SCOPE

```cpp
#define NKENTSEU_PROFILE_SCOPE(name)
```

Declares a named profiling scope

### NKENTSEU_INSTRUMENT_FUNCTION

```cpp
#define NKENTSEU_INSTRUMENT_FUNCTION
```

Instruments the entry and the exit of a function

### NKENTSEU_LOG_ERROR

```cpp
#define NKENTSEU_LOG_ERROR(msg)
```

Log of level ERROR with automatic context

### NKENTSEU_LOG_WARNING

```cpp
#define NKENTSEU_LOG_WARNING(msg)
```

Log of level WARNING with automatic context

### NKENTSEU_LOG_INFO

```cpp
#define NKENTSEU_LOG_INFO(msg)
```

Log of level INFO with automatic context

### NKENTSEU_LOG_ERROR_CONTEXT

```cpp
#define NKENTSEU_LOG_ERROR_CONTEXT(msg, file, line, func)
```

Real implementation of the ERROR log, with explicit context

### NKENTSEU_LOG_WARNING_CONTEXT

```cpp
#define NKENTSEU_LOG_WARNING_CONTEXT(msg, file, line, func)
```

Real implementation of the WARNING log, with explicit context

### NKENTSEU_LOG_INFO_CONTEXT

```cpp
#define NKENTSEU_LOG_INFO_CONTEXT(msg, file, line, func)
```

Real implementation of the INFO log, with explicit context

### NKENTSEU_DECLARE_WITH_CONTEXT

```cpp
#define NKENTSEU_DECLARE_WITH_CONTEXT(type, name, value)
```

Declares a variable and hides the "unused" warning

### NKENTSEU_CHECK_RETURN

```cpp
#define NKENTSEU_CHECK_RETURN(condition, retval)
```

Checks a condition and returns a value if it fails

### NKENTSEU_CHECK_CONTINUE

```cpp
#define NKENTSEU_CHECK_CONTINUE(condition)
```

Checks a condition and continues the loop if it fails

### NKENTSEU_TEST_ASSERT

```cpp
#define NKENTSEU_TEST_ASSERT(condition, msg)
```

Test assertion with a custom error message

### NKENTSEU_TEST_EQUAL

```cpp
#define NKENTSEU_TEST_EQUAL(actual, expected, msg)
```

Equality assertion that shows the compared values

### NKENTSEU_CURRENT_FUNCTION

```cpp
#define NKENTSEU_CURRENT_FUNCTION
```

Alias of NKENTSEU_BUILTIN_FUNCTION (compatibility)

### NKENTSEU_CURRENT_FILE

```cpp
#define NKENTSEU_CURRENT_FILE
```

Alias of NKENTSEU_BUILTIN_FILE (compatibility)

### NKENTSEU_CURRENT_LINE

```cpp
#define NKENTSEU_CURRENT_LINE
```

Alias of NKENTSEU_BUILTIN_LINE (compatibility)

