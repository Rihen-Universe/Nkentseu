# nkentseu::NkTrie

Template class implementing a prefix tree (Trie) for strings

`#include "NKContainers/Associative/NkTrie.h"`


## Tutorials

- NKContainers: containers, strings and printing

## Method descriptions

### NkTrie

```cpp
explicit NkTrie(Allocator *allocator = nullptr)
```

Main constructor with an optional allocator

### ~NkTrie

```cpp
~NkTrie()
```

Destructor that frees all the nodes and the structure of the tree

### Insert

```cpp
void Insert(const char *word)
```

Inserts a new word in the prefix tree

### Search

```cpp
bool Search(const char *word) const
```

Looks for the exact presence of a word in the Trie

### StartsWith

```cpp
bool StartsWith(const char *prefix) const
```

Checks whether a given prefix exists in the tree

### FindWordsWithPrefix

```cpp
NkVector<const char *> FindWordsWithPrefix(const char *prefix) const
```

Finds all the valid words that start with a given prefix

### Size

```cpp
usize Size() const NKENTSEU_NOEXCEPT
```

Returns the total number of valid words stored in the Trie

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Tests whether the Trie has no valid word

### Clear

```cpp
void Clear()
```

Removes all the words and resets the Trie to the empty state
