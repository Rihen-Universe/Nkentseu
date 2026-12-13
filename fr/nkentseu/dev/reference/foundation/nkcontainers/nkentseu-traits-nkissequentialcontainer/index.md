# nkentseu::traits::NkIsSequentialContainer

Vérifie si un type T est un conteneur séquentiel Nkentseu (Begin/End mais sans KeyType).

`#include "NKContainers/NkContainersApi.h"`

- Hérite de : NkBoolConstant<NkHasBeginEnd_v<T> && !NkIsAssociativeContainer_v<T>>
