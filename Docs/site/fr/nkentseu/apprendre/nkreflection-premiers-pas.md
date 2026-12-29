---
titre: Ton premier programme avec NKReflection
resume: En cinq étapes, tu rends une classe visible, tu listes ses membres, tu les modifies par leur nom, tu appelles une méthode et tu crées un objet à partir d'un nom.
ordre: 80
versions: dev
cles: tutoriel premiers pas réflexion classe propriété méthode variant énumération
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKReflection à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKReflection", "NKThreading", "NKLogger", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : une valeur sans type fixe

Un [[NkReflectVariant]] garde une valeur et sait la convertir.

{{extrait:System/NKReflection/types_et_valeurs#variant}}

## Étape 2 : rendre une classe visible

Trois macros : `NKENTSEU_REFLECT_CLASS`, `NKENTSEU_REFLECT_PROPERTY` et `NKENTSEU_REGISTER_CLASS`.

{{extrait:System/NKReflection/classes_et_proprietes#classe}}

## Étape 3 : lister les membres

On trouve la [[NkClass]] par son nom, puis on parcourt ses [[NkProperty]].

{{extrait:System/NKReflection/classes_et_proprietes#liste}}

## Étape 4 : lire et écrire par le nom

{{extrait:System/NKReflection/classes_et_proprietes#valeurs}}

## Étape 5 : appeler une méthode et créer un objet

{{extrait:System/NKReflection/methodes_et_usine#variant}}

{{extrait:System/NKReflection/methodes_et_usine#usine}}

## Et maintenant

- Lis [NKReflection : lire et modifier tes classes sans les connaître](@/manuel/system/nkreflection) pour l'héritage, l'inspecteur et les énumérations.
- Tous les exemples complets sont dans [Les exemples de NKReflection](@/guides/exemples-nkreflection).
