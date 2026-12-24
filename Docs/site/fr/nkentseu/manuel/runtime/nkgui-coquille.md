---
titre: NKGui : monter un document dans une application, et ses dispositions
resume: La coquille est la partie que toutes les applications partagent pour monter un document .nkgui (bandes, actions nommées, zones de l'hôte). La section layout écrit les dispositions d'amarrage dans le document ; NKGui la lit et l'expose, l'hôte l'applique.
ordre: 68
versions: dev
cles: nkgui coquille shell hote host actions zones bande layout disposition dock amarrage espace travail nkeditorkit en-tete seul
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## La coquille

`NkGuiCoquille.h` monte un document `.nkgui` dans une application : une bande, ses actions nommées, ses zones nommées.
C'est la partie que toutes les applications partagent.

Elle est née dans NkAnimaEditor le 25/09/2026, où elle a prouvé le fil complet : un document sur le disque devient une
interface à l'écran, sans recompiler. Le 26/09, le même câblage a été accordé à Nogee. Le recopier aurait été une
faute : deux exemplaires de la même sémantique finissent par diverger. On partage, on ne duplique pas.

### Pourquoi elle vit dans NKGui, et pas dans NKEditorKit

Ce fichier ne sait **rien** de la coquille d'éditeur, et c'est une condition : NKGui est **sous** NKEditorKit dans le
graphe des dépendances. Un en-tête de NKGui qui inclurait NKEditorKit inverserait les couches. Ce qui connaît
`NkEditorFrameContext` et `NkEditorPanel` reste dans chaque application, en quelques lignes : les crochets de bande et la
sous-classe de panneau. Cette frontière est vérifiée : le script de scission refuse de s'exécuter si un seul nom de
NKEditorKit la traverse.

### Un en-tête seul

Comme le monteur, la coquille est un **en-tête seul**, non compilé : `NKGui.jenga` compile `src/**.cpp`, un `.h` n'y
ajoute rien, et NKGui ne gagne aucune dépendance. C'est l'application qui l'inclut qui déclare NKSerialization et
NKFileSystem.

## Les dispositions : la section `layout`

La spécification demande, mot pour mot :

```text
layout "animation" {
  dock "vue"         center
  dock "scene"       left   0.16
  dock "details"     right  0.22
  dock "sequenceur"  bottom 0.30
}
```

« Un espace de travail **est** une disposition. Aujourd'hui elle vivrait dans le C++ ; elle doit vivre dans le
document, comme le reste. »

### Qui lit, qui applique

`NkGuiDispositions.h` **lit** la section, l'expose et compte ses refus. Il ne place aucun panneau : amarrer, c'est
décider de la place d'un panneau, et un panneau de l'application est un objet que le document ne connaît pas. C'est
l'hôte qui tient ses panneaux, comme il tient les actions, les zones, le thème et les icônes. Le partage est le même que
pour `Host` : le document dit **où**, l'application garde **quand** et **comment**.

Pour les zones que le document déclare lui-même, le monteur applique la disposition : il lit les dispositions une fois
par document (`Preparer`), les garde dans son état, et un `DockSpace` du document découpe sa zone selon la disposition
active (`Amarrage` : d'abord les côtés, puis les centres et les zones qu'elle ne nomme pas).

Attention à l'histoire : du 27/09 au matin jusqu'à ce branchement, `NkGuiLireDispositions` n'avait qu'un seul appelant,
un banc. Un document qui écrivait `dock "outils" left 0.16` était analysé, validé, compté, et ignoré. Un banc qui prouve
son propre lecteur ne prouve pas que le produit s'en sert.
