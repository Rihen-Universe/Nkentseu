---
titre: Les exemples de NKCore
resume: Des programmes complets, compilés et exécutés à chaque construction de la documentation, avec ce qu'ils affichent.
ordre: 20
versions: dev
cles: exemples programmes types limites optional variant bits atomique macros snprintf
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Chaque exemple est un fichier de `Docs/exemples/Foundation/NKCore/`. Jenga le construit comme un programme console, puis `jenga docs exemples` le lance et compare sa sortie à ce qui est attendu. Un exemple qui ne compile plus, ou qui n'affiche plus la même chose, bloque la construction du site.

## Les types de taille fixe, leurs limites, les suffixes

{{exemple:Foundation/NKCore/types_et_limites}}

## Une valeur qui peut manquer

{{exemple:Foundation/NKCore/optionnel}}

## Un type parmi plusieurs

{{exemple:Foundation/NKCore/variant}}

## Les opérations sur les bits

{{exemple:Foundation/NKCore/bits}}

## Les variables atomiques et le verrou

{{exemple:Foundation/NKCore/atomiques}}

## Les petites macros, et le piège de l'évaluation double

{{exemple:Foundation/NKCore/macros_utiles}}

## Écrire du texte formaté dans un tampon

{{exemple:Foundation/NKCore/texte_formate}}
