---
titre: Les exemples de NKMemory
resume: Des programmes complets, compilés et exécutés à chaque construction de la documentation, avec ce qu'ils affichent.
ordre: 30
versions: dev
cles: exemples programmes pointeur unique partage allocateur octets suivi
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Chaque exemple est un fichier de `Docs/exemples/Foundation/NKMemory/`. Jenga le construit comme un programme console, puis `jenga docs exemples` le lance et compare sa sortie à ce qui est attendu. Un exemple qui ne compile plus, ou qui n'affiche plus la même chose, bloque la construction du site.

## Le propriétaire unique

{{exemple:Foundation/NKMemory/pointeurs_uniques}}

## Les propriétaires multiples et l'observateur

{{exemple:Foundation/NKMemory/pointeurs_partages}}

## Les allocateurs

{{exemple:Foundation/NKMemory/allocateurs}}

## Copier, remplir et comparer des octets

{{exemple:Foundation/NKMemory/outils_memoire}}

## Compter la mémoire

{{exemple:Foundation/NKMemory/suivi_memoire}}
