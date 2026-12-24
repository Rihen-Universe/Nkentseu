---
titre: NKCore : les types et les outils de base
resume: Des types dont la taille ne change jamais, des limites, une valeur optionnelle, un variant, des opérations sur les bits, des variables atomiques, des assertions et quelques macros. Tout ce qu'il faut avant d'écrire du code qui tourne partout.
ordre: 20
versions: dev
cles: types entiers limites optional variant bits atomique spinlock assertion macro snprintf version
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## À quoi il sert

NKCore est la boîte à outils de base de Nkentseu. Presque tous les autres modules l'utilisent. Il ne dépend que de NKPlatform et n'emploie pas la bibliothèque standard de C++.

Tu y trouves six familles d'outils.

- **Des types de taille fixe.** [[nk_int32]], [[nk_uint8]], [[nk_float64]]... Un `nk_int32` fait 4 octets partout. Un `int` de C++ peut changer de taille d'un système à l'autre.
- **Les limites d'un type.** [[NkNumericLimits]] donne le plus petit et le plus grand nombre d'un type.
- **Des valeurs spéciales.** [[NkOptional]] est une valeur qui peut être absente. [[NkVariant]] est une valeur qui a un type parmi plusieurs.
- **Les bits.** [[NkBits]] compte, tourne et cherche des bits. Des macros comme [[NK_SET_BIT]] et [[NK_TEST_BIT]] lèvent et testent un drapeau.
- **Plusieurs fils d'exécution.** [[NkAtomic]] est une valeur que plusieurs fils changent sans conflit. [[NkSpinLock]] protège un petit morceau de code.
- **Des garde-fous.** Les assertions ([[NKENTSEU_ASSERT]], [[NKENTSEU_VERIFY]]) arrêtent le programme quand une condition qui devait être vraie est fausse.

## Quand l'utiliser

- Tu veux qu'un nombre ait la même taille sur Windows, Linux, Android et macOS : prends un type `nk_*`.
- Tu écris une fonction qui peut ne rien trouver : rends un `NkOptional<T>`, pas un code spécial comme `-1`.
- Tu écris un format de fichier ou de réseau : les types `nk_*` fixent la taille de chaque champ.
- Tu partages un compteur entre deux fils : `NkAtomic`, pas une variable ordinaire.

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKCore"])
```

Dans un fichier C++ :

```cpp fragment
#include "NKCore/NKCore.h"    // les types, les limites, les traits, les bits, les assertions, les macros
#include "NKCore/NkOptional.h" // NkOptional : à inclure à part
#include "NKCore/NkAtomic.h"   // NkAtomic et NkSpinLock : à inclure à part
```

> [!attention] NKCore.h ne contient pas tout
> `NKCore/NKCore.h` inclut les types, [[NkNumericLimits]], les traits, [[NkVariant]], [[NkBits]], les assertions, les macros et la version. Il n'inclut pas `NkOptional.h`, `NkAtomic.h`, `NkEnumeration.h` ni les fichiers du dossier `Text/` : inclus-les toi-même.

## Les types de taille fixe

Les types `nk_*` ont un nom qui dit leur taille : `nk_int8`, `nk_int16`, `nk_int32`, `nk_int64` (avec signe), `nk_uint8`, `nk_uint16`, `nk_uint32`, `nk_uint64` (sans signe), `nk_float32`, `nk_float64`. `nk_size` a la taille d'un pointeur. `nk_bool` est un booléen, `nk_char` un caractère.

Ils existent aussi sans préfixe (`int32`, `uint8`, `float32`...) et en forme courte (`i32`, `u8`...). Dans la documentation, on écrit la forme `nk_*`.

{{extrait:Foundation/NKCore/types_et_limites#tailles}}

[[NkNumericLimits]] donne les bornes d'un type :

{{extrait:Foundation/NKCore/types_et_limites#limites}}

Un suffixe donne le type d'un nombre écrit dans le code : `200_u8`, `5000000000_i64`, `1.5_f32`. Les suffixes sont dans l'espace de noms `nkentseu` : un `using namespace nkentseu;` les rend disponibles.

{{extrait:Foundation/NKCore/types_et_limites#suffixes}}

Le programme complet :

{{exemple:Foundation/NKCore/types_et_limites}}

## Une valeur qui peut manquer : NkOptional

Une recherche peut ne rien trouver. Rendre `-1` oblige à se souvenir de ce que `-1` veut dire. [[NkOptional]] dit la chose clairement : il contient une valeur, ou rien.

- [[NkOptional]] sans argument, ou égal à `NkNullOpt`, est vide.
- `HasValue()` et `Empty()` répondent à la question « y a-t-il une valeur ? ».
- `*boite` ou `Value()` lisent la valeur.
- `ValueOr(secours)` rend la valeur, ou `secours` si la boîte est vide.
- `GetIf()` rend un pointeur vers la valeur, ou `nullptr`.
- `Reset()` vide la boîte, `Emplace(...)` construit la valeur à sa place.

{{exemple:Foundation/NKCore/optionnel}}

> [!attention] Lire une boîte vide
> `*boite` et `Value()` ne vérifient rien. Sur une boîte vide, le comportement est indéfini. Teste `HasValue()` avant, ou utilise `ValueOr()`.

## Un type parmi plusieurs : NkVariant

`NkVariant<nk_int32, nk_float32, bool>` contient un entier, ou un réel, ou un booléen. Jamais deux à la fois. C'est utile pour une valeur de réglage dont le type dépend de son nom.

- `Index()` donne le numéro du type contenu (0 pour le premier de la liste).
- `HoldsAlternative<T>()` demande si le type contenu est `T`.
- `GetIf<T>()` rend un pointeur vers la valeur, ou `nullptr` si le type est autre : c'est la lecture sûre.
- `Visit(visiteur)` appelle la bonne fonction selon le type contenu.
- `Emplace<T>(...)` et `Reset()` remplacent ou vident le contenu.

{{exemple:Foundation/NKCore/variant}}

> [!attention] Get n'est pas GetIf
> `Get<T>()` ne vérifie pas le type : si le variant contient autre chose, le comportement est indéfini. `GetChecked<T>()` vérifie en Debug seulement. Pour une lecture sûre en toutes circonstances, prends `GetIf<T>()` ou `Visit`.

## Les bits : NkBits et les macros de masque

[[NkBits]] est une classe de fonctions statiques : `NkBits::CountBits(x)` compte les bits à 1, `CountTrailingZeros`, `CountLeadingZeros`, `FindFirstSet`, `FindLastSet`, `RotateLeft`, `RotateRight`, `ByteSwap32`, `IsPowerOfTwo`, `NextPowerOfTwo`, `Log2`, `ExtractBits`, `InsertBits`, `ReverseBits`.

{{exemple:Foundation/NKCore/bits}}

## Les variables atomiques : NkAtomic et NkSpinLock

Deux fils qui font `compteur++` en même temps sur une variable ordinaire peuvent perdre un ajout. [[NkAtomic]] règle ce problème : chaque opération est indivisible. Des raccourcis existent : `NkAtomicInt32`, `NkAtomicUInt32`, `NkAtomicInt64`, `NkAtomicBool`, `NkAtomicSize`...

Les méthodes principales : `Load()`, `Store(v)`, `Exchange(v)`, `FetchAdd(v)`, `FetchSub(v)`, `CompareExchangeStrong(attendu, voulu)`. Le dernier argument facultatif est l'ordre de mémoire ([[NkMemoryOrder]]) ; sans lui, c'est le plus sûr : `NK_MemoryOrder_Seqcst`.

[[NkSpinLock]] est un verrou qui attend en boucle. Il convient à un morceau de code très court. [[NkScopedSpinLock]] le prend à sa création et le rend à sa destruction : même si tu quittes le bloc par un `return`, le verrou est rendu.

{{exemple:Foundation/NKCore/atomiques}}

> [!attention] Un verrou qui attend en boucle
> Un `NkSpinLock` fait tourner le processeur pendant qu'il attend. Garde la section protégée très courte, sans lecture de fichier ni attente. Pour un travail long, prends un verrou du module NKThreading.

## Les macros utiles

{{exemple:Foundation/NKCore/macros_utiles}}

> [!attention] Une macro évalue ses arguments deux fois
> `NK_MAX(i++, 0)` écrit `i++` deux fois : `i` augmente de deux, et le résultat est faux. Donne à ces macros des valeurs simples, jamais d'appel de fonction ni de `++`.

## Écrire du texte dans un tampon

[[NkSnprintf]] écrit un texte formaté dans un tableau de caractères de taille fixe, comme `snprintf` de C, mais sans la bibliothèque C. Elle n'écrit jamais plus que la taille donnée, et rend la longueur que le texte aurait eue en entier.

{{exemple:Foundation/NKCore/texte_formate}}

Pour afficher à l'écran, `NkPrintln` (module NKContainers) est plus simple.

## Les assertions

Une assertion dit : « à cet endroit, cette condition est vraie ». Si elle est fausse, le programme s'arrête avec un message qui nomme le fichier et la ligne.

```cpp fragment
NKENTSEU_ASSERT(index < taille);                          // arrête si faux, en Debug seulement
NKENTSEU_ASSERT_MSG(index < taille, "index hors limites"); // avec un message
NKENTSEU_VERIFY(Ouvrir(fichier));                         // l'expression est évaluée TOUJOURS
NKENTSEU_STATIC_ASSERT(taille_u32, sizeof(nk_uint32) == 4, "nk_uint32 doit faire 4 octets");
```

- [[NKENTSEU_ASSERT]] et [[NKENTSEU_ASSERT_MSG]] ne font quelque chose qu'en Debug (quand `NKENTSEU_ENABLE_ASSERTS` est défini). En Release, ils disparaissent : l'expression n'est pas évaluée.
- [[NKENTSEU_VERIFY]] évalue toujours son expression. Seul le contrôle disparaît en Release. Utilise-le quand l'expression a un effet (ouvrir un fichier, par exemple).
- [[NKENTSEU_STATIC_ASSERT]] contrôle à la compilation : le programme ne se construit pas si la condition est fausse.
- [[NkAssertHandler]] permet de choisir ce qui se passe quand une assertion échoue. `NkAssertHandler::SetCallback(f)` enregistre ta fonction. Elle reçoit une [[NkAssertionInfo]] (expression, message, fichier, ligne, fonction) et rend une [[NkAssertAction]] : `NK_AssertAction_Continue`, `NK_AssertAction_Break`, `NK_AssertAction_Abort` ou `NK_AssertAction_Ignore`.

> [!attention] Pas d'effet dans NKENTSEU_ASSERT
> `NKENTSEU_ASSERT(Ouvrir(fichier))` n'ouvre rien en Release. Si l'expression doit toujours s'exécuter, utilise `NKENTSEU_VERIFY`.

## La version

[[NKENTSEU_VERSION_CORE_STRING]] est la version de NKCore sous forme de texte. `NKENTSEU_VERSION_AT_LEAST(major, minor, patch)` est vrai si la version est au moins celle donnée : utile pour garder du code qui n'existe que dans une version récente.

## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKCore](@/apprendre/nkcore-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKCore](@/guides/exemples-nkcore).
- La [référence de NKCore](@/reference/foundation/nkcore) liste chaque type, fonction et macro, avec sa signature.
