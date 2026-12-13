---
titre: Les exemples de NKLogger
resume: Des programmes complets, compilés et exécutés à chaque construction de la documentation, avec ce qu'ils affichent.
ordre: 60
versions: dev
cles: exemples programmes journal log logger sink fichier motif asynchrone
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Chaque exemple est un fichier de `Docs/exemples/System/NKLogger/`. Jenga le construit comme un programme console, puis `jenga docs exemples` le lance et compare sa sortie à ce qui est attendu. Un exemple qui ne compile plus, ou qui n'affiche plus la même chose, bloque la construction du site.

## Un premier journal

{{exemple:System/NKLogger/premier_journal}}

## Les motifs et les niveaux

{{exemple:System/NKLogger/motifs}}

## Les fichiers

{{exemple:System/NKLogger/fichiers}}

## Le logger global et le registre

{{exemple:System/NKLogger/global_et_registre}}

## Écrire sans ralentir

{{exemple:System/NKLogger/asynchrone}}
