# nkentseu::traits::NkIsSequentialContainer

Checks whether a type T is a Nkentseu sequential container (Begin/End but no KeyType).

`#include "NKContainers/NkContainersApi.h"`

- Inherits : NkBoolConstant<NkHasBeginEnd_v<T> && !NkIsAssociativeContainer_v<T>>
