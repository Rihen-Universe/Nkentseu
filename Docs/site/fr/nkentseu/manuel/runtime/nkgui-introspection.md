---
titre: NKGui : demander ce qui est à l'écran
resume: L'introspection relève chaque widget dessiné (nature, identifiant, rectangle, état), même invisible, sans rien coûter quand elle est éteinte. La sonde des bulles promène une souris virtuelle et compte les éléments qui réagissent au survol et ceux qui n'ont pas d'infobulle.
ordre: 63
versions: dev
cles: nkgui introspection releve banc sonde bulles infobulle survol tooltip widget rectangle invisible hors vue
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## L'introspection : lire, pas agir

`NkGuiIntrospect.h` sert à **lire** ce que l'interface a dessiné. Elle ne modifie rien et n'agit pas : ces deux
chantiers viennent après. Le critère d'acceptation complet, écrit avant le code, est dans
`Kernel/Runtime/NKGui/INTROSPECTION.md`.

Elle est née de trois pertes mesurées la même semaine : trois étapes livrées sans que personne ne voie la fenêtre, un
menu contextuel câblé et invisible pendant un tour entier, un sous-menu jamais photographié ouvert. Son premier client
est le banc.

### Un enregistrement, pas une requête

`NkGuiContext::BeginFrame` remet à zéro `hotId`, la pile d'identifiants, les popups, les fenêtres, les conteneurs et
les listes de dessin : **aucun arbre de contrôles n'est retenu**. Le contexte garde bien de l'état par identifiant
(nœuds ouverts, onglets, défilements, fenêtres), mais ce sont des valeurs par clé, pas une hiérarchie, et elles ne
disent rien d'un bouton ou d'un libellé. Donc chaque widget **dépose sa note** en se soumettant, et tu lis le relevé
après `EndFrame`.

### Ce qui la sépare de l'ancien relevé de NKUIDesign

L'ancien relevé publiait des rectangles seuls, avec trois défauts :

1. l'inscription était manuelle à chaque appel : un contrôle oublié était absent, comme s'il n'existait pas. Ici, c'est
   le widget qui note, une fois pour tous ses appelants ;
2. ce qui n'était pas visible n'était pas publié. Ici, un rectangle dégénéré ou hors de la vue est relevé **et marqué**
   (`NK_GUI_STATE_EMPTY`, `NK_GUI_STATE_OUT_OF_VIEW`) : absent et invisible ne se confondent plus ;
3. il vivait dans une seule application. Ici, c'est le socle : NKEditorKit et toutes les applications en héritent.

### Silencieuse par défaut

Éteinte, elle n'écrit aucun fichier, aucun journal, et n'alloue rien par image : un instrument qui parle tout le temps
finit désactivé. Deux façons de l'allumer, aucune par défaut :

- `NkGuiIntrospectEnable(ctx, true)` depuis le code ;
- la variable d'environnement `NK_GUI_INTROSPECT=1`, lue une seule fois par `NkGuiContext::Init`.

Aucune fonction d'injection d'entrée n'est ajoutée : un banc qui pilote la souris écrit dans `ctx.input`, le même
champ public que toute application remplit depuis ses événements.

## La sonde des bulles

`NkGuiSondeBulles.h` compte les éléments qui réagissent au survol, et ceux qui n'ont **pas** d'infobulle. Elle vit dans
le contexte, donc toutes les applications l'ont, quelle que soit leur boucle.

### Pourquoi dans le contexte

Le kit et les applications testent leurs clics à la main (`in.mouseClicked` et un rectangle) : plus de 900 sites au
03/12. Aucun widget commun ne sait qu'un rectangle est cliquable. Ce que tous partagent, c'est le contexte, qui ouvre et
ferme l'image et tient la liste de dessin finale. La sonde y promène une souris **virtuelle** (jamais la vraie : elle
écrit `input.mousePos`, comme un banc) sur une grille, et juge chaque point par ce qu'il change à l'image.

### Le critère, écrit avant la mesure

- Un point est **réactif** si la liste de dessin, souris posée dessus, diffère de la référence (souris hors de la
  fenêtre) dans une zone qui contient le point. Cette zone (la boîte des sommets qui diffèrent) est l'identité de
  l'élément : tous les points d'un même bouton changent la même boîte.
- Un élément **a une bulle** si une infobulle (`SetTooltip`) est posée sur au moins la moitié de ses points.
- La bulle n'est pas peinte pendant la sonde, sinon elle changerait l'image comparée : elle est lue, puis retirée.

Elle ne voit pas un élément cliquable qui ne change rien au survol et n'a pas de bulle : celui-là se compte à l'œil,
sur la photo. Une réaction qui ne contient pas le point (un texte d'état qui suit la souris) se compte « à distance » ;
une boîte d'un seul point centrée sur lui (une brosse dessinée) « suit la souris ». Ni l'une ni l'autre n'est un
élément.

### Les variables

Aucune n'est posée par défaut ; sans elles, chaque appel n'est qu'un test de booléen.

| Variable | Effet |
| --- | --- |
| `NK_SONDE_BULLES=<releve.txt>` | lance la sonde et écrit le relevé ; à la fin, les boîtes restent dessinées (rouge numéroté = sans bulle, vert = avec) |
| `NK_SONDE_BULLES_ATTENTE=<images>` | images avant la sonde (120 par défaut) |
| `NK_SONDE_BULLES_PAS=<px>` | pas de la grille (8 par défaut) |
| `NK_SONDE_BULLES_ZONE=x,y,w,h` | ne promène la souris que là |
| `NK_SONDE_BULLES_DESSINER=<releve>` | pas de sonde : dessine les boîtes d'un relevé (pour la photo d'une application qui n'a que `--capture=`) |
