---
titre: Les exemples de NKConverse
resume: Des programmes complets, compilés et exécutés à chaque construction de la documentation, avec ce qu'ils affichent.
ordre: 90
versions: dev
cles: exemples programmes ia ai conversation dorsal spécification json sha256 empreinte
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Chaque exemple est un fichier de `Docs/exemples/System/NKConverse/`. Jenga le construit comme un programme console, puis `jenga docs exemples` le lance et compare sa sortie à ce qui est attendu. Un exemple qui ne compile plus, ou qui n'affiche plus la même chose, bloque la construction du site.

Aucun de ces exemples n'appelle le réseau ni un modèle : leurs dorsaux rendent une réponse connue d'avance.

## Écrire son dorsal, tenir une conversation, tirer une spécification

{{exemple:System/NKConverse/conversation}}

## Lire, parcourir et réécrire du JSON

{{exemple:System/NKConverse/json}}

## L'empreinte SHA-256

{{exemple:System/NKConverse/empreinte}}
