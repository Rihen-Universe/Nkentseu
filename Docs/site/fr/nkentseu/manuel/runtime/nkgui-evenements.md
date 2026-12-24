---
titre: NKGui : les événements d'un document et leurs écouteurs
resume: Un behavior .nkgui peut se déclencher sur un événement (Click, Changed, Hover…) au lieu de passer à chaque image. La table des écouteurs expose au C++ les événements qu'un widget reçoit, routés par identifiant, avec une charge structurée et nommée.
ordre: 69
versions: dev
cles: nkgui evenement behavior click changed hover doubleclick focus keydown wheel submit drag drop ecouteur listener routage identifiant viewport
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Quand un `behavior` se déclenche

Au départ, le langage ne disait pas **quand** un `behavior` s'exécute : l'hôte les passait tous, une fois par image.
Conséquence coûteuse : tout appel devait être idempotent. Un `Callback` qui bascule un état devenait un clignotant à
60 Hz, et un composant ne pouvait pas **répondre**, seulement **être dans un état**. Rodolf, le 26/09/2026 : « penser à
les brancher », et « si tu juges que d'autres événements doivent être ajoutés, même pas encore utilisés mais pouvant
avoir une utilité définie, alors ajoute-les ».

### La syntaxe n'invente rien

```text
behavior "boucle"           { ... }   <- chaque image, comme avant
behavior "boucle"(Changed)  { ... }   <- seulement quand la valeur change
behavior "sauver"(Click)    { ... }   <- seulement au clic
```

La parenthèse occupe la même place que dans `appearance(Hover)`, que l'archive lit déjà. Aucune grammaire à ajouter,
aucun lecteur à retoucher. Et c'est **strictement additif** : un `behavior` sans parenthèse se comporte exactement comme
avant, passé à chaque image, donc les documents existants tournent sans changement.

Une autre écriture est prévue, `on Changed(value) -> Behavior "..."`, qui porterait en plus les paramètres de
l'événement. Elle n'est pas implémentée, et ce n'est pas un oubli : aucun des douze événements ne transporte encore de
paramètre. La parenthèse dit **quand** ; le jour où il faudra dire **avec quoi**, `on` s'ajoutera à côté.

### Les douze événements

Les trois premiers sont **déclenchés** aujourd'hui (`NkGuiEvenementADesSources`) :

| Événement | À quoi il sert |
| --- | --- |
| `Click` | le geste de base, détecté là où l'hôte tire déjà l'action |
| `Changed` | une valeur liée a changé depuis l'image d'avant ; c'est lui qui lève l'obligation d'idempotence |
| `Hover` | le pointeur est sur le widget (un aperçu qui se lance au survol) |

Les neuf autres sont **reconnus**, écrits, validés et comptés (`evenementsSansSource`), mais pas encore déclenchés pour
un `behavior`. Un document qui les emploie dit son intention, et le compteur dit qu'elle n'est pas encore servie :

| Événement | À quoi il servira |
| --- | --- |
| `DoubleClick` | renommer dans une liste, ouvrir un élément |
| `ContextMenu` | le clic droit (le rôle `ContextMenu` n'est pas encore monté : les deux manques se lèveront ensemble) |
| `Focus`, `Blur` | savoir quel champ l'utilisateur édite, et valider en le quittant |
| `KeyDown` | les raccourcis propres à un composant, actifs seulement quand il a le focus |
| `Wheel` | le zoom d'une vue, le défilement d'une piste |
| `Submit` | Entrée dans un champ : l'un demande d'**agir**, `Changed` de **suivre** |
| `DragStart`, `Drop` | prendre un élément dans une bibliothèque, le déposer ailleurs |

## Les écouteurs : les événements vers le C++

Rodolf, le 27/09, sur la toile infinie : « ce panneau doit recevoir les événements clavier et souris […] et s'il les
reçoit le code C++ doit les écouter ». Puis : « chaque widget panel et autre expose ses événements lorsqu'il les reçoit
[…] vu qu'on pourrait avoir plusieurs viewports dans une application ».

`NkGuiEcouteurs.h` est cette table : un widget qui reçoit un événement l'expose au C++, **routé par identifiant**. Pas
de crochet de « picking » (où ai-je cliqué ?) : l'application connaît déjà sa géométrie, il lui faut seulement les
événements. Trois viewports dans une fenêtre, ce sont trois identifiants, sans rien de particulier à prévoir.

### Pas un second vocabulaire

La table n'invente aucun nom : elle reprend l'énumération `NkGuiEvenement`. Elle est la **source qui manquait** aux
neuf événements reconnus, côté C++. Chaque fois qu'une source s'ajoute pour les `behavior`,
`NkGuiEvenementADesSources()` doit l'admettre : déclarer n'est pas livrer, et le laisser mentir ferait croire livré ce
qui n'est que reconnu.

### Pourquoi pas la table des rappels

1. **Le sens est inverse** : un `Callback` part du document vers l'application ; un événement arrive de l'entrée et
   doit trouver le widget sous le pointeur, ou celui qui a le focus.
2. **La charge est structurée** : un événement porte une position en deux repères, trois boutons, trois
   modificateurs, une touche, deux molettes, pas quatre valeurs anonymes.
3. **Et c'est ce qui tranche** : une application qui lirait la coordonnée Y dans `args[2]` deviendrait fausse, sans que
   rien ne crie, le jour où un champ s'ajoute au milieu. Une structure nommée (`NkGuiEvtDetail`) ne se décale pas.

La **forme**, elle, est celle des [rappels](@/manuel/runtime/nkgui-rappels) : une table `nom -> fonction`, un plafond,
et les compteurs (branchés, remplacés, refusés, servis, sans destinataire).

`NkGuiEvtDetail` ne grandit **qu'à la fin** : elle finira initialisée par position quelque part, et un champ glissé au
milieu décalerait tout ce qui suit sans erreur de compilation quand les types s'accordent.
