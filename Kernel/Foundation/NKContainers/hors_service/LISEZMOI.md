# NKContainers : en-têtes hors service

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Rangés ici le 24/12/2026 pendant la refonte de la documentation, sans être modifiés, sur le modèle de
`Kernel/Foundation/NKMemory/hors_service/` : aucune unité de compilation ne les inclut, ils ne
compilent pas seuls, et les outils de la documentation ne peuvent donc pas les analyser. Le ROADMAP.md du module les
signalait déjà parmi les 3 en-têtes qui ne compilent pas seuls (le troisième, `NkBind.h`, compile dans le module et
reste dans `src/`).

## NkFuntionV2.h (ancien chemin : src/NKContainers/Functional/)

Une deuxième version de `NkFunction.h` (son propre en-tête dit encore « FICHIER: NKMemory\NkFunction.h »), à côté de
`NkFunction.h` et de `NkFuntionV1.h`. Le ROADMAP.md la classait parmi les « versions de transition (à nettoyer ?) ».

Défaut relevé : `use of undeclared identifier 'mem'` (ligne 76) ; l'espace de noms `mem` qu'elle utilise partout
(`mem::NkAllocator`, `mem::NkGetDefaultAllocator()`) n'est déclaré nulle part pour elle.

## NkBasicStringView.h (ancien chemin : src/NKContainers/String/)

Un modèle `BasicStringView<CharT>` (vue sur une chaîne, pour plusieurs encodages). Le module utilise `NkStringView.h`.

Défaut relevé : `member initializer 'mData' does not name a non-static data member or base class` (ligne 82) ; les
constructeurs initialisent `mData` et `mLength`, que le compilateur ne trouve pas comme membres de la classe à cet
endroit (ils sont déclarés après un `private:` de la ligne 609).

## NkFuntionV1.h (ancien chemin : src/NKContainers/Functional/)

Rangé ici le 29/12/2026 pendant la refonte des noms, sans être modifié : une première version de `NkFunction.h`,
qu'aucun fichier n'incluait, et dont le nom portait l'origine (« V1 ») et une faute (« Funtion ») contraires au § 5.6
de `CONVENTIONS_CODE.md`. `NkFunction.h` est la version en service.

## Remise en service

Elle attend une décision de Rodolf : réparer et rebrancher l'un de ces en-têtes, ou les garder à l'écart.
