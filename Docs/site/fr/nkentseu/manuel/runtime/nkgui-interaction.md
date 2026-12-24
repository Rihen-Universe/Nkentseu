---
titre: NKGui : ce qui s'exécute dans un document .nkgui
resume: L'interaction donne vie à un document monté. Les états d'apparence (Hover, Pressed, Disabled…) se peignent selon une priorité fixe, les behavior s'évaluent dans un petit langage (set, if, Callback), les Callback atteignent l'application, et bind relie un widget à une donnée que l'application possède.
ordre: 70
versions: dev
cles: nkgui interaction etat apparence hover pressed focus disabled behavior evaluateur set if else callback bind modele donnee priorite
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## La phrase qui a ouvert le chantier

« Tu peux dessiner une interface. Tu ne peux pas encore poser un bouton qui fait quelque chose. » Le 14/09/2026 au
matin, c'était exact : le [monteur](@/manuel/runtime/nkgui-monteur) lisait les états d'apparence hors repos, les
comptait, et ne les peignait jamais, parce que sans interaction aucun d'eux ne pouvait être atteint. `NkGuiInteraction.h`
ouvre cette interaction, et les états viennent avec. Il ajoute quatre choses : l'état d'apparence atteint, le
comportement évalué, le `Callback` appelé, et la liaison `bind` à une donnée vivante.

## Ce qui existait déjà

Avant d'écrire, on a ouvert les fichiers. La machine d'entrée (`NkGuiInput.h`), la machine d'état (`hotId`,
`activeId`, `ButtonBehavior`…), le crochet de re-peinture (`ctx.styleFn`) et la conversion hexadécimale existaient
déjà. Ce qui manquait vraiment : un widget changeait bien de couleur au survol, mais vers `theme.buttonHover`, **jamais
vers ce que le document déclarait**. Un document qui écrivait `appearance(Hover) { fill { color = #3A8894 } }` ne se
faisait pas entendre.

## La priorité des états

Elle n'est pas choisie ici, elle est citée de `exemples/valides/10_etats_apparence.nkgui` :

```text
Disabled > Pressed > Hover > FocusVisible > Focus > Normal
```

avec sa raison : « le cumul permettrait de produire un rendu que personne n'a dessiné ». `NkGuiResolveState` applique
cet ordre, et rien d'autre.

## Le langage de comportement

La spécification (document 2, § 4) le donne en EBNF :

```text
statement     := assign_stmt | if_stmt | call_stmt
assign_stmt   := "set" Identifier '=' expr
if_stmt       := "if" expr '{' statement* '}' ("else" '{' statement* '}')?
call_stmt     := callback_call
callback_call := "Callback" String '(' arg_list? ')'
expr          := literal | Identifier | expr op expr | '(' expr ')'
op            := '+'|'-'|'*'|'/'|'>'|'<'|'>='|'<='|'=='|'&&'|'||'
literal       := String | Number | Color | "true" | "false"
```

`NkGuiEvaluator` implémente cette grammaire entièrement, `else` compris, avec un ajout : `!=` est entré dans la liste
des opérateurs le 27/09. Son absence n'était pas bénigne : `a != b` se lisait `!` puis `=`, une négation suivie d'une
affectation au milieu d'une expression.

Ce qui reste hors du langage, et c'est dit :

- une chaîne ou une couleur dans une expression rend un **jeton** : les jetons se comparent par égalité, ils ne
  s'additionnent pas ;
- les **paramètres d'événement** (une variable non déclarée par `set` qui viendrait de l'événement) : aucun événement
  n'en transporte encore. Une variable non résolue rend un jeton de son propre nom, faux comme nombre et visible comme
  jeton, plutôt qu'un zéro silencieux.

Les graphes nodaux (`behavior "x" graph { … }`) ne sont pas évalués à part : ils sont
[compilés vers ce même langage](@/manuel/runtime/nkgui-graphe-images). Et le moment où un `behavior` s'exécute se choisit
par [un événement entre parenthèses](@/manuel/runtime/nkgui-evenements) ; sans parenthèse, l'hôte le passe à chaque
image, **après** le montage, pour que `n1.value` soit la valeur que le widget vient d'avoir et non celle de l'image
d'avant.

## `bind` et le modèle

Le monteur garde déjà la valeur éditée d'un widget, rangée sous son `bind`. Mais cette valeur naissait du fichier et y
restait. `NkGuiTemplate` est la donnée **que l'application possède** : elle l'écrit (le widget lié bouge) et la relit (le
widget l'a changée). Sans modèle, `bind` n'est qu'un nom de rangement.

## Où il vit

Comme le monteur, c'est un **en-tête seul**, non compilé : `NKGui.jenga` compile `src/**.cpp`, et NKGui ne gagne
aucune dépendance vers NKSerialization. C'est l'application qui l'inclut qui la déclare.
