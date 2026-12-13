---
titre: Ton premier programme avec NKCore
resume: En cinq étapes, tu choisis des types de taille fixe, tu lis leurs limites, tu rends une valeur qui peut manquer, tu stockes un type parmi plusieurs, puis tu manipules des bits.
ordre: 20
versions: dev
cles: tutoriel premiers pas types limites optional variant bits
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKPlatform](@/apprendre/nkplatform-premiers-pas). Il ajoute NKCore à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKCore", "NKPlatform", "NKContainers", "NKMemory"])
```

## Étape 1 : des types dont la taille est connue

Choisis un type `nk_*` quand la taille compte : un champ de fichier, un message réseau, un tableau lu par une autre machine.

{{extrait:Foundation/NKCore/types_et_limites#tailles}}

`nk_size` a la taille d'un pointeur : c'est le type des tailles et des index.

## Étape 2 : connaître les limites d'un type

Avant d'additionner deux grands nombres, demande jusqu'où ton type peut aller. Au-delà, le résultat est faux.

{{extrait:Foundation/NKCore/types_et_limites#limites}}

Un nombre écrit dans le code peut porter son type grâce à un suffixe :

{{extrait:Foundation/NKCore/types_et_limites#suffixes}}

## Étape 3 : une valeur qui peut manquer

Une fonction qui cherche quelque chose doit pouvoir répondre « je n'ai rien trouvé ». Avec [[NkOptional]], elle le dit sans code spécial :

{{extrait:Foundation/NKCore/optionnel#fonction}}

Et tu lis la réponse ainsi :

{{extrait:Foundation/NKCore/optionnel#lecture}}

Le programme complet :

{{exemple:Foundation/NKCore/optionnel}}

> [!attention] Teste avant de lire
> Lire une boîte vide avec `*boite` est un comportement indéfini. Utilise `HasValue()` ou `ValueOr()`.

## Étape 4 : un type parmi plusieurs

Un [[NkVariant]] contient UN type de sa liste. On le lit avec `GetIf`, qui rend `nullptr` si le type est autre, ou avec `Visit`, qui choisit la bonne fonction.

{{extrait:Foundation/NKCore/variant#visiteur}}

{{extrait:Foundation/NKCore/variant#visiter}}

Voici ce que le programme complet affiche :

{{exemple:Foundation/NKCore/variant}}

## Étape 5 : les bits

Un entier peut porter plusieurs drapeaux, un par bit. [[NkBits]] et les macros de masque les manipulent :

{{extrait:Foundation/NKCore/bits#masques}}

{{extrait:Foundation/NKCore/bits#puissance}}

## Et maintenant

- Lis [NKCore : les types et les outils de base](@/manuel/foundation/nkcore) pour les atomiques, les assertions et les pièges.
- Cherche un nom dans la [référence de NKCore](@/reference/foundation/nkcore) (raccourci : `Ctrl` `K`).
