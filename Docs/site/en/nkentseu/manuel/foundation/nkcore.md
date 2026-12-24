---
titre: NKCore: the basic types and tools
resume: Types whose size never changes, limits, an optional value, a variant, bit operations, atomic variables, assertions and a few macros. Everything you need before you write code that runs everywhere.
ordre: 20
versions: dev
cles: types integers limits optional variant bits atomic spinlock assertion macro snprintf version
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is for

NKCore is the basic toolbox of Nkentseu. Almost every other module uses it. It depends only on NKPlatform and does not use the C++ standard library.

You find six families of tools in it.

- **Types of fixed size.** [[nk_int32]], [[nk_uint8]], [[nk_float64]]... A `nk_int32` is 4 bytes everywhere. A C++ `int` can change size from one system to another.
- **The limits of a type.** [[NkNumericLimits]] gives the smallest and the largest number of a type.
- **Special values.** [[NkOptional]] is a value that can be missing. [[NkVariant]] is a value that has one type among several.
- **Bits.** [[NkBits]] counts, rotates and searches bits. Macros such as [[NK_SET_BIT]] and [[NK_TEST_BIT]] raise and test a flag.
- **Several threads.** [[NkAtomic]] is a value that several threads change without conflict. [[NkSpinLock]] protects a small piece of code.
- **Safety checks.** Assertions ([[NKENTSEU_ASSERT]], [[NKENTSEU_VERIFY]]) stop the program when a condition that had to be true is false.

## When to use it

- You want a number to have the same size on Windows, Linux, Android and macOS: use a `nk_*` type.
- You write a function that may find nothing: return an `NkOptional<T>`, not a special code such as `-1`.
- You write a file or network format: the `nk_*` types fix the size of each field.
- You share a counter between two threads: use `NkAtomic`, not an ordinary variable.

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKCore"])
```

In a C++ file:

```cpp fragment
#include "NKCore/NKCore.h"    // types, limits, traits, bits, assertions, macros
#include "NKCore/NkOptional.h" // NkOptional: include it separately
#include "NKCore/NkAtomic.h"   // NkAtomic and NkSpinLock: include them separately
```

> [!attention] NKCore.h does not contain everything
> `NKCore/NKCore.h` includes the types, [[NkNumericLimits]], the traits, [[NkVariant]], [[NkBits]], the assertions, the macros and the version. It does not include `NkOptional.h`, `NkAtomic.h`, `NkEnumeration.h` or the files of the `Text/` folder: include them yourself.

## Types of fixed size

The `nk_*` types have a name that tells their size: `nk_int8`, `nk_int16`, `nk_int32`, `nk_int64` (with a sign), `nk_uint8`, `nk_uint16`, `nk_uint32`, `nk_uint64` (without a sign), `nk_float32`, `nk_float64`. `nk_size` has the size of a pointer. `nk_bool` is a boolean, `nk_char` a character.

They also exist without the prefix (`int32`, `uint8`, `float32`...) and in a short form (`i32`, `u8`...). In this documentation, we write the `nk_*` form.

{{extrait:Foundation/NKCore/types_et_limites#tailles}}

[[NkNumericLimits]] gives the bounds of a type:

{{extrait:Foundation/NKCore/types_et_limites#limites}}

A suffix gives the type of a number written in the code: `200_u8`, `5000000000_i64`, `1.5_f32`. The suffixes are in the `nkentseu` namespace: a `using namespace nkentseu;` makes them available.

{{extrait:Foundation/NKCore/types_et_limites#suffixes}}

The complete program:

{{exemple:Foundation/NKCore/types_et_limites}}

## A value that can be missing: NkOptional

A search can find nothing. Returning `-1` forces you to remember what `-1` means. [[NkOptional]] says it clearly: it holds a value, or nothing.

- An [[NkOptional]] with no argument, or equal to `NkNullOpt`, is empty.
- `HasValue()` and `Empty()` answer the question "is there a value?".
- `*box` or `Value()` read the value.
- `ValueOr(fallback)` returns the value, or `fallback` if the box is empty.
- `GetIf()` returns a pointer to the value, or `nullptr`.
- `Reset()` empties the box, `Emplace(...)` builds the value in place.

{{exemple:Foundation/NKCore/optionnel}}

> [!attention] Reading an empty box
> `*box` and `Value()` check nothing. On an empty box, the behavior is undefined. Test `HasValue()` first, or use `ValueOr()`.

## One type among several: NkVariant

`NkVariant<nk_int32, nk_float32, bool>` holds an integer, or a real number, or a boolean. Never two at once. It is useful for a setting whose type depends on its name.

- `Index()` gives the number of the held type (0 for the first of the list).
- `HoldsAlternative<T>()` asks whether the held type is `T`.
- `GetIf<T>()` returns a pointer to the value, or `nullptr` if the type is another one: this is the safe way to read.
- `Visit(visitor)` calls the right function for the held type.
- `Emplace<T>(...)` and `Reset()` replace or empty the content.

{{exemple:Foundation/NKCore/variant}}

> [!attention] Get is not GetIf
> `Get<T>()` does not check the type: if the variant holds something else, the behavior is undefined. `GetChecked<T>()` checks in Debug only. For a read that is safe in every case, use `GetIf<T>()` or `Visit`.

## Bits: NkBits and the mask macros

[[NkBits]] is a class of static functions: `NkBits::CountBits(x)` counts the bits set to 1, `CountTrailingZeros`, `CountLeadingZeros`, `FindFirstSet`, `FindLastSet`, `RotateLeft`, `RotateRight`, `ByteSwap32`, `IsPowerOfTwo`, `NextPowerOfTwo`, `Log2`, `ExtractBits`, `InsertBits`, `ReverseBits`.

{{exemple:Foundation/NKCore/bits}}

## Atomic variables: NkAtomic and NkSpinLock

If two threads do `counter++` at the same time on an ordinary variable, one addition can be lost. [[NkAtomic]] solves this problem: each operation is indivisible. Shortcuts exist: `NkAtomicInt32`, `NkAtomicUInt32`, `NkAtomicInt64`, `NkAtomicBool`, `NkAtomicSize`...

The main methods: `Load()`, `Store(v)`, `Exchange(v)`, `FetchAdd(v)`, `FetchSub(v)`, `CompareExchangeStrong(expected, wanted)`. The last optional argument is the memory order ([[NkMemoryOrder]]); without it, you get the safest one: `NK_MemoryOrder_Seqcst`.

[[NkSpinLock]] is a lock that waits in a loop. It suits a very short piece of code. [[NkScopedSpinLock]] takes it when it is created and gives it back when it is destroyed: even if you leave the block with a `return`, the lock is given back.

{{exemple:Foundation/NKCore/atomiques}}

> [!attention] A lock that waits in a loop
> An `NkSpinLock` keeps the processor busy while it waits. Keep the protected section very short, with no file reading and no waiting. For long work, use a lock from the NKThreading module.

## Useful macros

{{exemple:Foundation/NKCore/macros_utiles}}

> [!attention] A macro evaluates its arguments twice
> `NK_MAX(i++, 0)` writes `i++` twice: `i` grows by two, and the result is wrong. Give these macros simple values, never a function call or a `++`.

## Writing text into a buffer

[[NkSnprintf]] writes formatted text into a character array of fixed size, like the C function `snprintf`, but without the C library. It never writes more than the given size, and it returns the length the whole text would have had.

{{exemple:Foundation/NKCore/texte_formate}}

To print on the screen, `NkPrintln` (NKContainers module) is simpler.

## Assertions

An assertion says: "at this place, this condition is true". If it is false, the program stops with a message that names the file and the line.

```cpp fragment
NKENTSEU_ASSERT(index < size);                          // stops if false, in Debug only
NKENTSEU_ASSERT_MSG(index < size, "index out of range"); // with a message
NKENTSEU_VERIFY(Open(file));                            // the expression is ALWAYS evaluated
NKENTSEU_STATIC_ASSERT(u32_size, sizeof(nk_uint32) == 4, "nk_uint32 must be 4 bytes");
```

- [[NKENTSEU_ASSERT]] and [[NKENTSEU_ASSERT_MSG]] do something only in Debug (when `NKENTSEU_ENABLE_ASSERTS` is defined). In Release, they disappear: the expression is not evaluated.
- [[NKENTSEU_VERIFY]] always evaluates its expression. Only the check disappears in Release. Use it when the expression has an effect (opening a file, for example).
- [[NKENTSEU_STATIC_ASSERT]] checks at compile time: the program does not build if the condition is false.
- [[NkAssertHandler]] lets you choose what happens when an assertion fails. `NkAssertHandler::SetCallback(f)` registers your function. It receives an [[NkAssertionInfo]] (expression, message, file, line, function) and returns an [[NkAssertAction]]: `NK_AssertAction_Continue`, `NK_AssertAction_Break`, `NK_AssertAction_Abort` or `NK_AssertAction_Ignore`.

> [!attention] No side effect inside NKENTSEU_ASSERT
> `NKENTSEU_ASSERT(Open(file))` opens nothing in Release. If the expression must always run, use `NKENTSEU_VERIFY`.

## The version

[[NKENTSEU_VERSION_CORE_STRING]] is the version of NKCore as text. `NKENTSEU_VERSION_AT_LEAST(major, minor, patch)` is true if the version is at least the given one: useful to keep code that exists only in a recent version.

## Going further

- The tutorial [Your first program with NKCore](@/apprendre/nkcore-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKCore examples](@/guides/exemples-nkcore).
- The [NKCore reference](@/reference/foundation/nkcore) lists every type, function and macro, with its signature.
