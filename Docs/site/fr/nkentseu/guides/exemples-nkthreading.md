---
titre: Les exemples de NKThreading
resume: Des programmes complets, compilés et exécutés à chaque construction de la documentation, avec ce qu'ils affichent.
ordre: 50
versions: dev
cles: exemples programmes fil thread mutex verrou semaphore pool futur
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Chaque exemple est un fichier de `Docs/exemples/System/NKThreading/`. Jenga le construit comme un programme console, puis `jenga docs exemples` le lance et compare sa sortie à ce qui est attendu. Un exemple qui ne compile plus, ou qui n'affiche plus la même chose, bloque la construction du site.

## Lancer des fils et les attendre

{{exemple:System/NKThreading/fils}}

## Protéger une donnée partagée

{{exemple:System/NKThreading/verrous}}

## Faire attendre un fil

{{exemple:System/NKThreading/attendre}}

## Beaucoup de lecteurs, un écrivain

{{exemple:System/NKThreading/lecture_ecriture}}

## Un pool de fils

{{exemple:System/NKThreading/pool}}

## Résultats entre fils et valeur par fil

{{exemple:System/NKThreading/futurs}}
