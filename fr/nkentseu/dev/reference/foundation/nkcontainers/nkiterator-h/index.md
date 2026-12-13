# NkIterator.h

`#include "NKContainers/Iterators/NkIterator.h"`

## Types

- [nkentseu::NkInputIteratorTag](../nkentseu-nkinputiteratortag/index.md)
- [nkentseu::NkOutputIteratorTag](../nkentseu-nkoutputiteratortag/index.md)
- [nkentseu::NkForwardIteratorTag](../nkentseu-nkforwarditeratortag/index.md)
- [nkentseu::NkBidirectionalIteratorTag](../nkentseu-nkbidirectionaliteratortag/index.md)
- [nkentseu::NkRandomAccessIteratorTag](../nkentseu-nkrandomaccessiteratortag/index.md)
- [nkentseu::NkIteratorTraits](../nkentseu-nkiteratortraits/index.md)
- [nkentseu::NkIterator](../nkentseu-nkiterator/index.md)
- [nkentseu::NkConstIterator](../nkentseu-nkconstiterator/index.md)
- [nkentseu::NkReverseIterator](../nkentseu-nkreverseiterator/index.md)
- [nkentseu::NkIsIterator](../nkentseu-nkisiterator/index.md)

## Fonctions

### GetBegin

```cpp
template <typename T, nk_size N> NkIterator<T> GetBegin(T (&array)[N]) NKENTSEU_NOEXCEPT
```

Obtient l'itérateur de début d'un tableau

### GetEnd

```cpp
template <typename T, nk_size N> NkIterator<T> GetEnd(T (&array)[N]) NKENTSEU_NOEXCEPT
```

Obtient l'itérateur de fin d'un tableau

### GetBegin

```cpp
template <typename Container> auto GetBegin(Container &container) NKENTSEU_NOEXCEPT -> decltype(container.Begin())
```

Obtient l'itérateur de début d'un conteneur

### GetEnd

```cpp
template <typename Container> auto GetEnd(Container &container) NKENTSEU_NOEXCEPT -> decltype(container.End())
```

Obtient l'itérateur de fin d'un conteneur

### GetBegin

```cpp
template <typename Container> auto GetBegin(const Container &container) NKENTSEU_NOEXCEPT -> decltype(container.Begin())
```

Version const de GetBegin

### GetEnd

```cpp
template <typename Container> auto GetEnd(const Container &container) NKENTSEU_NOEXCEPT -> decltype(container.End())
```

Version const de GetEnd

### NkAdvance

```cpp
template <typename Iterator> void NkAdvance(Iterator &it, typename NkIteratorTraits<Iterator>::DifferenceType n) NKENTSEU_NOEXCEPT
```

Avance un itérateur de n positions

### NkDistance

```cpp
template <typename Iterator> typename NkIteratorTraits<Iterator>::DifferenceType NkDistance(Iterator first, Iterator last) NKENTSEU_NOEXCEPT
```

Calcule la distance entre deux itérateurs

### NkNext

```cpp
template <typename Iterator> Iterator NkNext(Iterator it, typename NkIteratorTraits<Iterator>::DifferenceType n = 1) NKENTSEU_NOEXCEPT
```

Retourne un itérateur avancé de n positions (sans modifier l'original)

### NkPrev

```cpp
template <typename Iterator> Iterator NkPrev(Iterator it, typename NkIteratorTraits<Iterator>::DifferenceType n = 1) NKENTSEU_NOEXCEPT
```

Retourne un itérateur reculé de n positions

### NkForeach

```cpp
template <typename Iterator, typename Operation> void NkForeach(Iterator begin, Iterator end, Operation op) NKENTSEU_NOEXCEPT
```

Applique une opération à chaque élément d'une plage

### NkForeach

```cpp
template <typename Container, typename Operation> void NkForeach(const Container &container, Operation op) NKENTSEU_NOEXCEPT
```

Applique une opération à chaque élément d'un conteneur

### NkForeachIndexed

```cpp
template <typename Iterator, typename Operation> void NkForeachIndexed(Iterator begin, Iterator end, Operation op)
```

Applique une opération avec index à chaque élément

### NkForeachWithBreak

```cpp
template <typename Iterator, typename Operation, typename BreakCondition> void NkForeachWithBreak(Iterator begin, Iterator end, Operation op, BreakCondition breakCond)
```

Parcours avec condition d'arrêt personnalisée

### NkWhileach

```cpp
template <typename Iterator, typename Condition, typename Operation> void NkWhileach(Iterator begin, Iterator end, Condition cond, Operation op) NKENTSEU_NOEXCEPT
```

Parcours tant qu'une condition est vraie

### NkWhileach

```cpp
template <typename Container, typename Condition, typename Operation> void NkWhileach(const Container &container, Condition cond, Operation op) NKENTSEU_NOEXCEPT
```

Version conteneur de NkWhileach

## Variables

### NkIsIterator_v

```cpp
template <typename T> inline constexpr nk_bool NkIsIterator_v = NkIsIterator<T>::value
```

Variable template constexpr pour NkIsIterator

## Macros

### NKENTSEU_CONTAINERS_NARG

```cpp
#define NKENTSEU_CONTAINERS_NARG(...)
```



### NKENTSEU_CONTAINERS_NARG_

```cpp
#define NKENTSEU_CONTAINERS_NARG_(_1, _2, _3, _4, _5, _6, _7, _8, N, ...)
```



### NKENTSEU_CONTAINERS_SELECT

```cpp
#define NKENTSEU_CONTAINERS_SELECT(_1, _2, _3, NAME, ...)
```



### NK_FOREACH

```cpp
#define NK_FOREACH(...)
```

Macro NK_FOREACH pour boucle intuitive sur conteneurs

### NKENTSEU_CONTAINERS_FOREACH_2

```cpp
#define NKENTSEU_CONTAINERS_FOREACH_2(container, value)
```



### NKENTSEU_CONTAINERS_FOREACH_3

```cpp
#define NKENTSEU_CONTAINERS_FOREACH_3(container, qualifier, value)
```



### NK_WHILEACH

```cpp
#define NK_WHILEACH(...)
```

Macro NK_WHILEACH pour boucle conditionnelle

### NKENTSEU_CONTAINERS_WHILEACH_3

```cpp
#define NKENTSEU_CONTAINERS_WHILEACH_3(container, value, condition)
```



### NKENTSEU_CONTAINERS_WHILEACH_4

```cpp
#define NKENTSEU_CONTAINERS_WHILEACH_4(container, qualifier, value, condition)
```



