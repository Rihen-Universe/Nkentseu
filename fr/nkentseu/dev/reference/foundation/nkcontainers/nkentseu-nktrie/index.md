# nkentseu::NkTrie

Classe template implémentant un arbre de préfixes (Trie) pour chaînes de caractères

`#include "NKContainers/Associative/NkTrie.h"`


## Tutoriels

- NKContainers : les conteneurs, les chaînes et l'affichage

## Descriptions des méthodes

### NkTrie

```cpp
explicit NkTrie(Allocator *allocator = nullptr)
```

Constructeur principal avec allocateur optionnel

### ~NkTrie

```cpp
~NkTrie()
```

Destructeur libérant tous les nœuds et la structure de l'arbre

### Insert

```cpp
void Insert(const char *word)
```

Insère un nouveau mot dans l'arbre de préfixes

### Search

```cpp
bool Search(const char *word) const
```

Recherche la présence exacte d'un mot dans le Trie

### StartsWith

```cpp
bool StartsWith(const char *prefix) const
```

Vérifie si un préfixe donné existe dans l'arbre

### FindWordsWithPrefix

```cpp
NkVector<const char *> FindWordsWithPrefix(const char *prefix) const
```

Trouve tous les mots valides commençant par un préfixe donné

### Size

```cpp
usize Size() const NKENTSEU_NOEXCEPT
```

Retourne le nombre total de mots valides stockés dans le Trie

### Empty

```cpp
bool Empty() const NKENTSEU_NOEXCEPT
```

Teste si le Trie ne contient aucun mot valide

### Clear

```cpp
void Clear()
```

Supprime tous les mots et réinitialise le Trie à l'état vide
