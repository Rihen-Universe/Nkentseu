---
classe: NkAtomic
---
# NkAtomic

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Summary

A value that several threads read and change without conflict.

## Description

`NkAtomic<T>` holds a value of type `T`. Several threads can read it and change it at the same time. Each operation
happens in one step: no thread sees a half-written value. `T` must be a type that copies byte by byte (an integer, a
boolean, a pointer).

Each operation takes a memory order, [[NkMemoryOrder]]. If you say nothing, you get the safest order, `NK_MemoryOrder_Seqcst`.
Short names like [[NkAtomicInt32]] or [[NkAtomicBool]] are aliases of `NkAtomic`.

## Members

### `NkAtomic#3`

Copying is not allowed: a copy would read the value and then write it in two steps, which is no longer atomic. Pass
an `NkAtomic` by reference, or read its value with `Load` and give it to a new `NkAtomic`.

### `operator=#1`

Assigning one `NkAtomic` to another is not allowed, for the same reason as the copy. To give a value, write
`counter = 5` (a value of type `T`) or call `Store`.
