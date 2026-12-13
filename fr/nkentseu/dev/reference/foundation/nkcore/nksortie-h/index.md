# NkSortie.h

`#include "NKCore/Text/NkSortie.h"`

## Types

- [nkentseu::NkFlux](../nkentseu-nkflux/index.md)

## Fonctions

### NkFputs

```cpp
int NkFputs(const char *texte, NkFlux flux) noexcept
```

fputs : écrit le texte (sans fin de ligne).

### NkPuts

```cpp
int NkPuts(const char *texte) noexcept
```

puts : écrit le texte puis « \n » sur la sortie standard.

### NkFputc

```cpp
int NkFputc(int c, NkFlux flux) noexcept
```

fputc / putchar : écrit un octet.

### NkFwrite

```cpp
usize NkFwrite(const void *donnees, usize taille, NkFlux flux) noexcept
```

fwrite : écrit `taille` octets. Rend le nombre d'octets écrits.

### NkFflush

```cpp
int NkFflush(NkFlux flux) noexcept
```

fflush : écrit ce que le tampon retient. 0, ou -1 en cas d'échec.

### NkFflushTout

```cpp
void NkFflushTout() noexcept
```

Vide les deux flux (appelé aussi à la fin du programme).

### NkVfprintf

```cpp
int NkVfprintf(NkFlux flux, const char *format, va_list args) noexcept NK_PRINTF_FORMAT(2, 0)
```

fprintf / vfprintf / printf : le format de NkSnprintf.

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

Pour les bancs : la taille du tampon d'un flux (0 = sans tampon), et le nombre d'appels système faits depuis le début.

### NkSortieAppelsSysteme

```cpp
uint64 NkSortieAppelsSysteme(NkFlux flux) noexcept
```



### NkSortieBrancherJournal

```cpp
void NkSortieBrancherJournal(NkSortieJournal rappel, void *donnees) noexcept
```



## Alias

### NkSortieJournal

```cpp
using NkSortieJournal = void (*)(void *donnees, NkFlux flux, const char *ligne)
```

LE JOURNAL DU SYSTÈME. Sur Android, la sortie standard d'une application va dans /dev/null : les messages des applications (le joueur d'Unkeny, ses scripts, ses bancs) n'atteignaient pas logcat. Chaque LIGNE complète écrite sur la sortie ou l'erreur y part aussi (étiquette « NkSortie », info ou avertissement), et le flux se vide alors à chaque fin de ligne. Le rappel ci-dessous REMPLACE ce journal (les bancs, sur toute plateforme) ; nul : le journal de la plateforme (logcat sur Android, aucun ailleurs). Le rappel est appelé sous le verrou du flux : il n'écrit JAMAIS sur la sortie. Contre-épreuve : NK_WS_MUTATION=sortie-sans-journal-systeme.

