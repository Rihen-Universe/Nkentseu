---
titre: NKGui : les composants et les inclusions
resume: Un composant .nkgui donne un nom à un sous-arbre avec son design et son comportement, pour l'instancier plusieurs fois ; include fait d'un fichier de composants une bibliothèque partagée. Les deux se développent sur l'archive, avant le montage, et chaque refus est compté.
ordre: 67
versions: dev
cles: nkgui composant component instance include inclusion bibliotheque developpement racine prefixe recursion cycle refus
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Un composant

Rodolf, le 26/09/2026 : « un composant, c'est un élément graphique ou un groupe d'éléments graphiques ayant son design
ou ses designs avec leurs propres comportements, animations, événements, etc. »

Le format avait déjà les morceaux (`widgets`, `appearance`, `behavior`, `animation`, `callback`, `controller`). Il
manquait le **nom** : rien ne permettait de définir « NavigateurContenu » une fois et de l'employer trois fois. Sans
nom ni instanciation, rien ne se partage, et c'est le partage qui est le but.

### On développe avant de monter

L'instanciation se fait sur l'**archive**, avant que le monteur ne voie quoi que ce soit :

1. **le monteur ne change pas** : il monte un document où les composants ont déjà été remplacés par leur contenu ;
2. **ça se mesure sans fenêtre ni GPU** : le développement transforme une archive, on le compare au texte attendu ;
3. **l'aller-retour du format reste vrai** : on développe une **copie** destinée au montage, et le fichier de l'auteur
   garde ses composants.

### Le contrat, étroit exprès

```text
component "BoutonOutil" {
  widgets {
    Button "bouton" {            <-- UNE SEULE racine, obligatoire
      label = "?"
      appearance { radius = 4 }
    }
  }
  behavior "bouton" { ... }      <-- 0..n, ses références sont réécrites
}
widgets {
  HBox "barre" {
    BoutonOutil "anim.jouer" { label = "Jouer" }
  }
}
```

- **Une seule racine, sinon refus.** Avec plusieurs racines, on ne saurait pas à laquelle donner l'identifiant de
  l'instance et ses attributs. Deviner donnerait un document qui se monte en montrant autre chose que ce qui a été
  demandé, la pire issue parce qu'elle est verte. Un composant à plusieurs racines se déclare avec un conteneur.
- **Les identifiants sont préfixés.** La racine prend l'identifiant de l'instance ; ses descendants deviennent
  `<instance>.<original>`. Sans ça, deux `BoutonOutil` partageraient leur état, et la seconde case basculerait la
  première.
- **Les attributs de l'instance l'emportent** sur ceux de la racine. Sans surcharge, toutes les instances seraient
  identiques : on aurait seulement renommé le copier-coller.
- **La récursion est refusée, pas limitée.** Un composant qui s'instancie lui-même, directement ou en boucle, est une
  faute d'écriture. Une profondeur maximale en ferait un document à moitié développé, donc un défaut silencieux.

## Les inclusions

`include` était au vocabulaire du format depuis toujours, et **rien ne le lisait** : le validateur l'acceptait, le
monteur le sautait. Un auteur pouvait l'écrire, voir son document validé, et ne jamais comprendre pourquoi il ne se
passait rien. Rodolf, le 26/09 : « faut le lier ».

Un composant n'a de valeur que s'il se partage. `include` le transforme en **bibliothèque** : un fichier de composants,
inclus par tous ceux qui s'en servent, corrigé à un seul endroit.

```text
// composants/boutons.nkgui
component "BoutonOutil" { widgets { Button "b" { ... } } }

// panneau.nkgui
include "composants/boutons.nkgui"
widgets { HBox "barre" { BoutonOutil "outil.deplacer" { ... } } }
```

La syntaxe n'est pas neuve : `include "chemin/relatif.nkgui"` est un bloc `Type "identifiant"` comme les autres, dont
l'identifiant est le chemin.

### Ce qui est inclus

Toutes les sections du document inclus (`component`, `widgets`, `behavior`…) sont ajoutées, **sauf sa ligne de
version**, qui appartient au fichier et non à son contenu.

**L'ordre compte, et c'est celui du texte** : le contenu inclus prend la place exacte du `include`. Écrit avant
`widgets`, il fournit ses composants à temps ; écrit après, ils arrivent trop tard et comptent comme rôles inconnus. On
ne réordonne pas pour rattraper l'auteur : un outil qui devine masque la faute au lieu de la montrer.

### Les quatre refus, tous comptés

1. **Fichier introuvable** : refus nommé, avec le chemin ; jamais un document amputé en silence.
2. **Fichier illisible** (erreur de syntaxe) : refus nommé, avec la raison du lecteur.
3. **Cycle** (a inclut b qui inclut a) : refusé, pas limité.
4. **Aucun dossier de base** : `Adopter` reçoit un arbre, pas un chemin, et ne peut résoudre aucune inclusion. Les
   `include` restants sont comptés comme non résolus : un arbre sans provenance n'a pas de « à côté de moi ».
