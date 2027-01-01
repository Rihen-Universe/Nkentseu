---
titre: Unkeny : les événements du jeu et de la fenêtre dans tes scripts
resume: Dégâts, minuteries, visibilité, possession, pointeur sur l'objet, gestes, dépôt de fichiers, focus, pause et taille de la fenêtre. Ce que reçoit un script d'Unkeny (C++, Blueprint, Lua, Python, C#, AngelScript), quand il le reçoit, et ce qui reste solide quand une entité meurt pendant l'appel.
ordre: 51
menu: Événements du jeu
rubrique: scripts
cles: unkeny événement event dégâts damage applydamage minuterie timer settimer possession possess pawn controller pointeur souris clic onclicked onmouseenter visible onbecamevisible geste pinch dépôt drop focus pause quit fenêtre dpi zone sûre champ composant component field getfield setfield python pocketpy csharp c# mono
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle de unkeny-guide-essai (07/12/2026) : le texte complet (587 lignes) est gardé dans unkeny-evenements-du-jeu-reference. L'ancienne figure est retirée de l'affichage ; son fichier reste dans images/ :
- ![Animation : les événements du jeu et de la fenêtre (dégâts, minuteries, gestes, focus…) arrivent au script, dans six langages.](images/unkeny-evenements-du-jeu.svg)
  Raison : une animation en tête de page, loin de la phrase qu'elle illustre, qui ne montre pas l'écran ; remplacée par la capture réelle du Journal du guide d'essai, juste après la phrase qu'elle montre.
-->

# Les événements du jeu

Cette page t'apprend à faire réagir un script quand quelque chose arrive dans ton jeu : une minuterie qui sonne, un coup reçu, un personnage que le joueur prend en main.

Un **événement** est un signal que le jeu envoie à ton script. Un script est un petit programme attaché à un objet, écrit en C++, en Blueprint, en Lua, en Python, en C# ou en AngelScript. Dans les six cas, l'événement a le même nom : `WhenTimerFires` veut dire « quand la minuterie sonne ». En Blueprint, c'est un nœud, par exemple **When Timer Fires**.

## Écouter un événement

Écris une fonction qui porte le nom de l'événement. Le jeu l'appelle quand l'événement arrive. Voici un script Lua : au début du jeu il lance une **minuterie** (un compte à rebours) nommée `bip` et envoie des **dégâts** (un coup) à la `Cible`. Il **prend aussi le contrôle** de `Pion` (la possession). Chaque événement écrit une ligne avec `Print`.

```lua
local G01_Evenements = Unkeny.Script("G01_Evenements")
function G01_Evenements:BeforeFirstFrame()
  Unkeny.SetTimer("bip", 0.1, false)
  if Unkeny.ApplyDamage(Unkeny.FindByName("Cible"), 5, "feu") then
    Unkeny.Print("G01 degats envoyes")
  end
  Unkeny.Possess(Unkeny.FindByName("Pion"))
end
function G01_Evenements:WhenTimerFires(name)
  Unkeny.Print("G01 minuterie " .. name)
end
function G01_Evenements:WhenPossessing(pawn)
  if Unkeny.NameIs(pawn, "Pion") then
    Unkeny.Print("G01 possede Pion")
  end
end
```

## Voir les événements arriver

Pose ce script sur l'objet `Joueur` et clique sur **Jouer**. Les lignes écrites par `Print` arrivent dans l'onglet **Journal** (la liste des messages de l'éditeur et du jeu), en bas de l'éditeur.

![Le Journal pendant Jouer : « G01 degats envoyes », « G01 possede Pion » et « G01 minuterie bip », chacune après le nom de l'objet Joueur.](images/unkeny-guide-essai-f3-journal-court.webp)

La minuterie sonne après 0,1 seconde : `G01 minuterie bip` est donc la dernière ligne écrite. Le Journal met la plus récente en haut.

## Les événements du jeu

| Événement | Ce que tu reçois | Ce qui le provoque |
| --- | --- | --- |
| `WhenDamaged(source, amount, type)` | qui frappe, le montant, le type (« feu ») | `ApplyDamage(cible, montant, type)` |
| `WhenTimerFires(name)` | le nom de la minuterie | `SetTimer(nom, délai, répéter)` |
| `WhenBecameVisible()`, `WhenBecameInvisible()` | rien | l'objet entre dans la vue de la caméra, ou en sort |
| `WhenPossessing(pawn)`, `WhenPossessed(controller)` | le pion, ou le contrôleur | `Possess(pion)` |

Les événements de la fenêtre (focus, pause, fermeture, taille), du pointeur sur l'objet (survol, clic, glisser) et des entrées (gestes, dépôt de fichier) s'écoutent de la même façon.

## Pour aller plus loin

- Les événements arrivent en fin de pas ou de trame, jamais pendant l'appel qui les provoque. Une minuterie sonne une fois par trame au plus.
- Frapper un objet mort rend faux, sans erreur ; un montant ou un délai qui n'est pas un nombre est refusé et nommé au Journal.
- Les minuteries et la possession survivent au rechargement à chaud du script ; un changement de scène les vide.
- Le détail de chaque langage (Lua, Python, C#, AngelScript), le jeu exporté, le hasard, les scènes, l'interface, l'orientation, le lissage, l'héritage de scripts, le pointeur et les champs de composant : [les événements du jeu en détail](@/manuel/engine/unkeny-evenements-du-jeu-reference).
- Pour essayer chaque événement dans les six langages : [le guide d'essai](@/manuel/engine/unkeny-guide-essai).
- Le banc qui prouve tout cela : `Engine/Unkeny/src/Unkeny/Bench/NkUnkenyBenchGameScripts.cpp`, lancé par `UnkenyEditor --selftest`.
