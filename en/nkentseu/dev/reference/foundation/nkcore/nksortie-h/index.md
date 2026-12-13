# NkSortie.h

`#include "NKCore/Text/NkSortie.h"`

## Types

- [nkentseu::NkFlux](../nkentseu-nkflux/index.md)

## Functions

### NkFputs

```cpp
int NkFputs(const char *texte, NkFlux flux) noexcept
```

fputs: writes the text (no end of line).

### NkPuts

```cpp
int NkPuts(const char *texte) noexcept
```

puts: writes the text then "\n" on the standard output.

### NkFputc

```cpp
int NkFputc(int c, NkFlux flux) noexcept
```

fputc / putchar: writes one byte.

### NkFwrite

```cpp
usize NkFwrite(const void *donnees, usize taille, NkFlux flux) noexcept
```

fwrite: writes `size` bytes. Returns the number of bytes written.

### NkFflush

```cpp
int NkFflush(NkFlux flux) noexcept
```

fflush: writes what the buffer holds. 0, or -1 on failure.

### NkFflushTout

```cpp
void NkFflushTout() noexcept
```

Flushes both streams (also called at the end of the program).

### NkVfprintf

```cpp
int NkVfprintf(NkFlux flux, const char *format, va_list args) noexcept NK_PRINTF_FORMAT(2, 0)
```

fprintf / vfprintf / printf: the NkSnprintf format.

### NkFprintf

```cpp
int NkFprintf(NkFlux flux, const char *format, ...) noexcept NK_PRINTF_FORMAT(2, 3)
```



### NkPrintfSortie

```cpp
int NkPrintfSortie(const char *format, ...) noexcept NK_PRINTF_FORMAT(1, 2)
```



### NkSortieFixerTampon

```cpp
void NkSortieFixerTampon(NkFlux flux, usize taille) noexcept
```

For benches: the buffer size of a stream (0 = unbuffered), and the number of system calls made since the start.

### NkSortieAppelsSysteme

```cpp
uint64 NkSortieAppelsSysteme(NkFlux flux) noexcept
```



### NkSortieBrancherJournal

```cpp
void NkSortieBrancherJournal(NkSortieJournal rappel, void *donnees) noexcept
```



## Aliases

### NkSortieJournal

```cpp
using NkSortieJournal = void (*)(void *donnees, NkFlux flux, const char *ligne)
```

THE SYSTEM LOG. On Android, the standard output of an application goes to /dev/null: the messages of applications did not reach logcat. Each complete LINE written on the output or the error also goes there (tag "NkSortie", info or warning level), and the stream is then flushed at each end of line. The callback below REPLACES this log (for benches, on any platform); null: the platform log (logcat on Android, none elsewhere). The callback is called under the stream lock: it NEVER writes on the output.

