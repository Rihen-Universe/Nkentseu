---
titre: NKGui : la navigation au focus et l'annulation de saisie
resume: Piloter une interface NKGui à la manette, à la télécommande ou aux flèches, sans toucher aux widgets ; et annuler ou refaire dans un champ de saisie (Ctrl+Z, Ctrl+Maj+Z, Ctrl+Y) par instantanés.
ordre: 64
versions: dev
cles: nkgui navigation focus manette telecommande fleches clavier menu jeu annuler refaire undo redo saisie champ ctrl+z
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## La navigation au focus

`NkGuiNavigation.h` te laisse passer d'un contrôle à l'autre avec la croix ou le stick d'une manette (ou les flèches),
l'activer avec un bouton et fermer avec un autre. C'est ce qui rend un menu de jeu jouable sans souris ni doigt, à la
manette ou à la télécommande d'une télévision.

- **Éteinte par défaut** : tant que tu ne l'allumes pas, aucune application ne change de conduite.
- **Elle ne demande rien aux widgets** : elle lit le relevé de l'[introspection](@/manuel/runtime/nkgui-introspection),
  où chaque contrôle dépose déjà sa nature, son identifiant et son rectangle. Un contrôle qui existe est donc
  navigable, sans une ligne de plus dans les widgets.
- **Elle agit par le seul canal public**, `ctx.input`, comme toute application : le contrôle au focus reçoit un
  pointeur virtuel en son centre (il s'affiche donc survolé, avec son rendu de survol habituel), et l'activation est
  un clic complet (position, appui, relâchement) étalé sur trois images, parce que NKGui résout le survol avec une
  image de retard (`hotIdPrev`).
- **Le déplacement est spatial** : elle choisit le contrôle le plus proche dans la direction demandée (l'écart dans
  l'axe, plus deux fois l'écart de travers), comme les menus de console.

Une fois par image, après les événements et **avant** `ctx.BeginFrame` :

```cpp fragment
nav.actif = true;                                       // une fois
NkGuiNavAvancer(ctx, nav, direction, activer, annuler);
ctx.BeginFrame(dt);
// ... tes widgets ...
NkGuiNavDessiner(ctx, nav);
ctx.EndFrame();
```

`direction` vient de la croix, du stick ou des flèches (avec la répétition que tu veux) ; `activer` du bouton Sud,
`annuler` du bouton Est. Quand la souris bouge, appelle `NkGuiNavSourisBougee(nav)` : la souris reprend la main.

## Annuler et refaire dans un champ

Le 05/11, Rodolf a demandé que copier, couper, coller, annuler et refaire marchent partout dans NKCode. Les deux champs
partagés (`NkOverlayTextField` du kit et `InputTextMultiline` de NKGui) copiaient, coupaient et collaient, mais aucun
ne savait annuler : Ctrl+Z n'y faisait rien. `NkGuiTextUndo.h` comble ce manque.

- Un seul champ s'édite à la fois : l'historique est **unique**, rattaché au tampon qui a le curseur.
- Il tient des **instantanés** (texte et curseur), pas des opérations : un instantané avant chaque groupe de
  modifications.
- Des lettres tapées à la suite font **un seul pas** tant que la frappe continue sans pause ni saut de curseur ; tout
  autre geste (coller, couper, effacer, remplacer) est un pas à lui seul.

Dans le champ, quand il a le focus et avant d'éditer :

```cpp fragment
NkGuiTextUndo &u = NkGuiTextUndoDe();
u.Debut(buf, buf_proprietaire, caret, temps); // photographie « avant »
// ... les éditions ...
u.Fin(buf, caret, frappe);                    // empile « avant » si le texte a changé
```

Sur Ctrl+Z, appelle `u.Annuler(...)` ; sur Ctrl+Maj+Z ou Ctrl+Y, `u.Refaire(...)`. Les deux te rendent le texte et le
curseur à reprendre.
