---
titre: NKGui: wiring a function, a lambda or a method to a Callback
resume: The callback table maps a Callback name of the document to a callable (free function, capturing lambda, method), on top of the single entry point NkGuiCallbackFn. A single signature, and every Callback without a recipient is counted and named.
ordre: 74
versions: dev
cles: nkgui callback rappel wire lambda method nkfunction table name bridge trampoline sansdestinataire branches remplaces
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The request

Rodolf, on September 27th, 2026: "is the system to wire a function or method or lambda to the callback events and
others of `.nkgui` already in place?" The measured answer: the **thread** existed, the **wiring** did not.

```cpp fragment
using NkGuiCallbackFn = void (*)(const NkGuiAppelCallback &, void *);
```

It is a bare function pointer, and there is **only one** for the whole document. Hence three annoyances:

1. no table by name: the application receives all calls and writes the chain of `if (appel.nom == "sauver")` itself;
2. a **capturing** lambda does not plug in: it does not convert to a function pointer;
3. a **method** neither: `this` must be passed in the `void *` and a static trampoline written, by hand, in each
   application. The interaction bench repeated that gesture six times.

## What `NkGuiRappels.h` does

You wire a name to a callable:

```cpp fragment
rappels.Brancher("sauver", [&](const NkGuiAppelCallback &) { Sauver(); });
```

- **The table does not replace `NkGuiCallbackFn`, it consumes it**: it **is** a `NkGuiCallbackFn` (`Pont`) that
  receives the table in its `void *`. There is only one path by which a `Callback` reaches the application, hence a
  single truth. An application that prefers the bare pointer keeps working.
- **The callable is not rewritten**: it is `NkFunction` (NKContainers), without the standard library, which already
  takes the four forms named by Rodolf (free function, capturing lambda, method, const method).

## A single signature

An overload `Brancher(name, NkFunction<void()>)` for callbacks that ignore their arguments was tempting. It would have
been an ambiguity, not a comfort: a lambda only converts to one of the two signatures, the compiler must try both,
and the day it fails, the message talks about overload resolution and not about the callback. The parameter is
ignored in three characters; the ambiguity is not.

## Silence is counted

A `Callback "sauver"` without a recipient does not vanish: it is counted (`sansDestinataire`) and the last one is
**named** (`dernierSansDestinataire`). Without the name, the counter says something is missing without saying what.
September 27th had uncovered seven silent drops of that kind.

Wiring the same name twice is legitimate (a panel taking over again), but a total that merges both does not see a
replacement. Hence two numbers: `branches` (new names) and `remplaces` (re-wired names).
