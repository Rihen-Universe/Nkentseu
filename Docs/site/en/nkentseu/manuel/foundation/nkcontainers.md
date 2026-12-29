---
titre: NKContainers: containers, strings and printing
resume: Arrays that grow, lists, tables, sets, stacks and queues, a string type and text formatting. Everything you need to store data and write it out.
ordre: 40
versions: dev
cles: container vector array list deque table hash map set stack queue priority ring pair tuple string format print nkvector nkstring
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is for

A program stores data: marks, names, game objects. NKContainers gives you the boxes to store them, and the tools to write text.

You find five families.

- **Sequences.** [[NkVector]] is an array that grows. [[NkArray]] is an array of fixed size. [[NkList]], [[NkDoubleList]] and [[NkDeque]] are lists.
- **Tables and sets.** [[NkHashMap]] and [[NkMap]] link a key to a value. [[NkSet]] keeps values without duplicates.
- **Stacks and queues.** [[NkStack]], [[NkQueue]], [[NkPriorityQueue]] and [[NkRingBuffer]].
- **Groups of values.** [[NkPair]] groups two values, `NkTuple` groups as many as you want.
- **Text.** [[NkString]] is the string type, [[NkStringView]] looks at it without copying, [[NkStringBuilder]] builds it piece by piece. `NkFormat` and `NkPrintln` put values into a text and write it.

These containers replace the ones of the standard library. In Nkentseu code, you use only these.

## When to use it

- You have a list of things and you do not know the number in advance: [[NkVector]]. It is the good default.
- The number is known and never changes: [[NkArray]].
- You look for a value by its name or by an identifier: [[NkHashMap]] (the fastest) or [[NkMap]] (keeps the keys sorted).
- You want to know if a value is already known: [[NkSet]].
- You handle things in the order they arrive: [[NkQueue]]. In the opposite order: [[NkStack]]. The most important first: [[NkPriorityQueue]].
- You keep the last N values (the last measures, a history): [[NkRingBuffer]].

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKContainers"])
```

In a C++ file, include what you need:

```cpp fragment
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/CacheFriendly/NkArray.h"
#include "NKContainers/CacheFriendly/NkRingBuffer.h"
#include "NKContainers/Sequential/NkList.h"
#include "NKContainers/Sequential/NkDoubleList.h"
#include "NKContainers/Sequential/NkDeque.h"
#include "NKContainers/Associative/NkHashMap.h"
#include "NKContainers/Associative/NkMap.h"
#include "NKContainers/Associative/NkSet.h"
#include "NKContainers/Associative/NkPriorityQueue.h"
#include "NKContainers/Adapters/NkStack.h"
#include "NKContainers/Adapters/NkQueue.h"
#include "NKContainers/Heterogeneous/NkPair.h"
#include "NKContainers/Heterogeneous/NkTuple.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"       // NkPrint, NkPrintln and NkFormat

using namespace nkentseu;   // all the names of NKContainers live in nkentseu
```

> [!attention] Names start with a capital letter
> Methods are written `PushBack`, `Size`, `Empty`, not `push_back`, `size`. Lowercase names exist only for `begin()` and `end()`, which the loop `for (x : container)` uses.

## NkVector: the array that grows

A [[NkVector]] keeps its elements one after the other in memory. It grows by itself when you add. You write `NkVector<type>`.

{{extrait:Foundation/NKContainers/vecteur#creer}}

To read an element, you have two ways. `v[i]` is the fastest, but it does not check the number. `v.At(i)` checks. `Front()` gives the first one, `Back()` the last one.

{{extrait:Foundation/NKContainers/vecteur#lire}}

To change the content:

- `PushBack(value)` adds at the end, `PopBack()` removes the last one.
- `Insert(position, value)` inserts before the position. The position is an iterator: `v.Begin() + 1`.
- `Erase(position)` removes one element. `RemoveAt(number)` does the same with a number.
- `Clear()` removes everything.

{{extrait:Foundation/NKContainers/vecteur#modifier}}

To search, `Contains(value)` says yes or no, `IndexOf(value)` gives the number (or a huge value if it is missing) and `Find(value)` gives an iterator (or `End()` if it is missing).

{{extrait:Foundation/NKContainers/vecteur#chercher}}

> [!attention] IndexOf and a missing value
> When the value is missing, `IndexOf` returns the biggest possible number (the type is unsigned). You see it as `-1` if you convert it to a signed number. Test with `Contains` first, or compare with `static_cast<NkVector<T>::SizeType>(-1)`.

To visit all the elements, the `for` loop is enough:

{{extrait:Foundation/NKContainers/vecteur#parcourir}}

A vector has a size (`Size()`, the number of elements) and a capacity (`Capacity()`, the room already reserved). When the capacity is full, it reserves more room and copies everything: this costs time. If you know how many elements will come, call `Reserve(number)` first.

{{extrait:Foundation/NKContainers/vecteur#capacite}}

Copying a vector copies all its elements. The two vectors are then independent.

{{extrait:Foundation/NKContainers/vecteur#copie}}

{{exemple:Foundation/NKContainers/vecteur}}

> [!attention] Iterators go stale
> After a `PushBack`, an `Insert` or a `Reserve` that makes the vector bigger, the iterators and pointers you took on its elements are no longer valid. Take them again afterwards.

> [!attention] A number out of range
> `v[i]` with a number that is too big is a programming fault (an assertion in Debug, nothing checked in Release). `v.At(i)` reports the error: with an exception if your project enables them, with an assertion otherwise. In both cases, do not count on it for a normal case.

## NkArray: the fixed size

A [[NkArray]] has a size known at compile time, written in its type: `NkArray<nk_int32, 4>`. It never grows and allocates nothing. You fill it with braces.

{{extrait:Foundation/NKContainers/tableau_et_anneau#tableau}}

Its methods: `Size()`, `Empty()`, `At(i)`, `[i]`, `Front()`, `Back()`, `Data()`, `Fill(value)`, `Swap(other)`.

## NkRingBuffer: the ring

A [[NkRingBuffer]] has a fixed capacity, given at creation. When it is full, `Push` overwrites the oldest element. It is ideal to keep the last N values.

- `Push(value)` adds. `Pop()` removes and returns the oldest one. `PopDiscard()` removes it without returning it.
- `Front()` is the oldest, `Back()` the newest, `[i]` counts from the oldest.
- `IsFull()`, `Empty()`, `Size()`, `Capacity()`, `Clear()`.

{{extrait:Foundation/NKContainers/tableau_et_anneau#anneau}}

{{exemple:Foundation/NKContainers/tableau_et_anneau}}

## The lists: NkList, NkDoubleList, NkDeque

A linked list keeps each element in its own box, linked to the next one. Adding or removing at the ends is fast, and nothing moves in memory. In return, you cannot go directly to number 5. When in doubt, take a [[NkVector]].

- [[NkList]]: singly linked list. `PushFront`, `PushBack`, `PopFront`, `Front`, `Back`, `Size`, `Empty`, `Clear`, `Reverse`.
- [[NkDoubleList]]: doubly linked list. The same additions, plus `PopBack`, `Insert(position, value)` and `Erase(position)` in the middle.
- [[NkDeque]]: additions at both ends and access by number with `[i]`. `PushFront`, `PushBack`, `PopFront`, `PopBack`.

{{extrait:Foundation/NKContainers/listes#liste}}

{{extrait:Foundation/NKContainers/listes#doubleliste}}

{{extrait:Foundation/NKContainers/listes#deque}}

{{exemple:Foundation/NKContainers/listes}}

> [!attention] NkList has no PopBack
> [[NkList]] has no `PopBack`, no `Insert` and no `Erase`. To remove the last one or to insert in the middle, use [[NkDoubleList]].

## The tables: NkHashMap and NkMap

A table links a **key** to a **value**. You give the key, it gives you the value.

- [[NkHashMap]] stores by hashing: the search is very fast. The visit order is **not defined**.
- [[NkMap]] keeps the keys **sorted**. The search is a little slower, but the visit follows the increasing order of the keys.

Both have the same methods:

- `Insert(key, value)` adds; if the key already exists, the value is replaced.
- `table[key]` returns the value, and creates the entry if it is missing.
- `At(key)` returns the value; the key must exist.
- `Find(key)` returns a **pointer** to the value, or `nullptr` if the key is missing.
- `TryGet(key, variable)` copies the value into the variable and returns true if the key exists.
- `Contains(key)`, `Erase(key)` (true if the key was removed), `Size()`, `Empty()`, `Clear()`.
- `InsertOrAssign(key, value)` returns true if the key is new, false if the value was replaced.

{{extrait:Foundation/NKContainers/tables#hachage}}

{{extrait:Foundation/NKContainers/tables#chercher}}

When you visit a table, each element is a pair ([[NkPair]]): `First` is the key and `Second` is the value.

{{extrait:Foundation/NKContainers/tables#parcours}}

{{extrait:Foundation/NKContainers/tables#triee}}

{{exemple:Foundation/NKContainers/tables}}

> [!attention] The key of a visit cannot be changed
> `First` is constant: you read the key, you do not change it. To change a key, remove the entry and add it again under its new key.

> [!attention] At on a missing key
> `At(key)` with a missing key is a programming fault. Use `Find`, `TryGet` or `Contains` when you are not sure.

## NkSet: the set

A [[NkSet]] keeps values **without duplicates**, **sorted**. `Insert(value)` returns true if the value is new, false if it was already there. `Contains(value)` tests. `Erase(value)` removes.

{{extrait:Foundation/NKContainers/ensembles#ensemble}}

{{extrait:Foundation/NKContainers/ensembles#parcours}}

{{extrait:Foundation/NKContainers/ensembles#tester}}

{{exemple:Foundation/NKContainers/ensembles}}

## Stacks and queues

These three tools have no visit: you see only the end that comes out.

- [[NkStack]] is a stack: the last one in is the first one out. `Push`, `Top` (the top), `Pop`.
- [[NkQueue]] is a queue: the first one in is the first one out. `Push`, `Front` (the next one out), `Back`, `Pop`.
- [[NkPriorityQueue]] always gives the biggest element first. `Push`, `Top`, `Pop`.

All three also have `Empty()` and `Size()`. `Pop` removes the element and returns nothing: read it first with `Top` or `Front`.

{{extrait:Foundation/NKContainers/adaptateurs#pile}}

{{extrait:Foundation/NKContainers/adaptateurs#file}}

{{extrait:Foundation/NKContainers/adaptateurs#priorite}}

{{exemple:Foundation/NKContainers/adaptateurs}}

> [!attention] Top and Front on an empty container
> Calling `Top()`, `Front()` or `Pop()` when the container is empty is a programming fault. Test `Empty()` first.

## NkPair and NkTuple

A [[NkPair]] groups two values, which can have two different types. You read `First` and `Second`. It is handy when a function must return two results.

{{extrait:Foundation/NKContainers/paires#fonction}}

{{extrait:Foundation/NKContainers/paires#paire}}

A `NkTuple` groups as many values as you want. `NkMakeTuple(...)` creates it and `NkGet<number>(tuple)` reads or changes a value. Two tuples compare with `==` and `<`.

{{extrait:Foundation/NKContainers/paires#tuple}}

{{exemple:Foundation/NKContainers/paires}}

## NkString: the string

A [[NkString]] keeps text. It grows by itself, and it always ends with the null character, so you can give it to a C function with `CStr()`. Small texts are stored inside the object itself, without allocation.

To create and join:

- `NkString s = "text";` creates. `a + b` joins two strings. `s += "more"` and `s.Append(...)` add at the end.
- `Length()` or `Size()` give the number of characters, `Empty()` says if it is empty.

{{extrait:Foundation/NKContainers/chaines#creer}}

To search, `Contains`, `StartsWith`, `EndsWith` answer yes or no. `Find(text)` and `RFind(text)` return a position, or `NkString::npos` when the text is missing. `SubStr(start, count)` extracts a piece.

{{extrait:Foundation/NKContainers/chaines#chercher}}

To change: `Trim()` removes the spaces at both ends, `ToUpper()` and `ToLower()` change the case, `Replace(position, count, text)` replaces a piece, `Insert(position, text)` adds one, `Erase(position, count)` removes one. These methods change the string itself.

{{extrait:Foundation/NKContainers/chaines#modifier}}

To read a number from a text, `ToInt(variable)` returns true if the text is really a number. `ToInt32(default)` returns the number, or the default value. There are also `ToFloat`, `ToDouble`, `ToBool` and others.

{{extrait:Foundation/NKContainers/chaines#nombres}}

## NkStringView: look without copying

A [[NkStringView]] is a window on a text that already exists. It copies nothing and owns nothing. It is perfect to read a piece of a big text. It has `Left(n)`, `Right(n)`, `Mid(start, count)`, `Trimmed()`, `Find`, `StartsWith`, and others.

{{extrait:Foundation/NKContainers/chaines#vue}}

> [!attention] The view keeps nothing alive
> If the original text is destroyed or moves, the view points to nothing. Do not keep a view longer than its text.

> [!attention] NkString to NkStringView
> Writing `NkStringView view = text;` is refused by the compiler (the conversion is ambiguous). Write `text.View()`.

## Split and join

The functions of `NKContainers/String/NkStringAlgorithms.h` live in the space `nkentseu::string`. `NkSplitEach(text, separator, function)` calls your function for each piece, and allocates nothing. `NkJoin(pieces, separator)` joins pieces with a separator.

{{extrait:Foundation/NKContainers/chaines#decouper}}

{{exemple:Foundation/NKContainers/chaines}}

> [!attention] Known problem: NkSplit with NkVector
> The functions `NkSplit`, `NkSplitAny`, `NkSplitNoEmpty`, `NkSplitN` and `NkSplitLines` add their pieces with `push_back`, a name that [[NkVector]] does not have (it has `PushBack`). So they do not work with [[NkVector]] today. Use `NkSplitEach`.

## NkFormat and NkPrintln: write text

`NkFormat("... {} ...", values)` replaces each `{}` by a value, in order, and returns a [[NkString]]. `NkPrintln` does the same and writes the result to the console, with a line break. `NkPrint` writes without a line break. `NkEPrint` and `NkEPrintln` write to the error output.

{{extrait:Foundation/NKContainers/formatage#simple}}

Inside the braces, you can add a format after a colon: `{:5}` (width 5), `{:<5}` (left), `{:>5}` (right), `{:^5}` (centered), `{:05}` (zeros in front), `{:+}` (with the sign), `{:.2f}` (two digits after the point), `{:x}` (hexadecimal), `{:#x}` (with `0x`), `{:b}` (binary), `{:,}` (thousands separator).

{{extrait:Foundation/NKContainers/formatage#nombres}}

To build a long text piece by piece, a [[NkStringBuilder]] avoids copying at each addition. `Append(value)` accepts text, numbers and booleans. `operator<<` does the same. `ToString()` returns the final string.

{{extrait:Foundation/NKContainers/formatage#constructeur}}

{{exemple:Foundation/NKContainers/formatage}}

> [!attention] Known problem: printing a container
> `NkPrintln("{}", vector)` does not compile today with a [[NkVector]], although the file `NkFormat.h` plans to write containers. Meanwhile, write the elements one by one, as in the vector example.

> [!attention] One {} per value
> The number of braces must match the number of values.

## Going further

NKContainers also contains [[NkUnorderedMap]] (another hash table), [[NkPool]] (objects of the same size), [[NkBTree]], [[NkBinaryTree]], [[NkTrie]], [[NkGraph]], [[NkQuadTree]] and [[NkOctree]], the iterators, `NkFunction` to pass functions around, and text conversions (UTF-8, UTF-16, UTF-32, Base64). They are in the reference.

- The tutorial [Your first program with NKContainers](@/apprendre/nkcontainers-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKContainers examples](@/guides/exemples-nkcontainers).
- The [NKContainers reference](@/reference/foundation/nkcontainers) lists each type and each function, with its signature.
