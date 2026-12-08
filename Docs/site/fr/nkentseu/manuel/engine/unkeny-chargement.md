---
titre: Unkeny : l'écran de chargement (démarrage et ouverture d'un projet)
resume: Au lancement d'Unkeny et à l'ouverture d'un projet, une petite carte sans barre de titre dit ce que l'éditeur charge (fenêtre et rendu, polices, interface et scène, projet, première image) au lieu d'un écran noir ou d'une fenêtre figée. La même carte que NKCode, aux couleurs d'Unkeny.
ordre: 54
menu: Écran de chargement
rubrique: demarrer
cles: unkeny chargement écran de chargement loader démarrage splash ouverture projet lanceur accueil étapes polices rendu scène première image fenêtre figée écran noir nkcode thème
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle de unkeny-guide-essai (07/12/2026). L'ancienne animation est retirée de l'affichage ; son fichier reste dans images/ :
- ![Animation : l'écran de chargement, sa barre qui avance et ses étapes (lecture du projet, images, scripts, prêt).](images/unkeny-chargement-ecran.svg)
  Raison : un schéma animé, pas la vraie carte ; la vraie capture, plus bas, montre ce que tu verras.
-->

# L'écran de chargement d'Unkeny

Cette page te montre la petite carte qui s'affiche pendant qu'Unkeny se prépare, pour que tu saches que rien n'est bloqué.

## Au lancement

Quand tu lances Unkeny, une petite carte apparaît au centre de l'écran, sans barre de titre. Elle dit ce que tu as demandé et l'étape en cours, avec une barre qui avance.

Le titre dépend de ce que tu lances. Sans rien, il dit « Démarrage ». Avec un projet, il dit « Ouverture de Foret ». Pour un projet neuf, il dit « Création de Neige ».

![La vraie carte au démarrage : le titre « Démarrage », l'étape « Fenêtre et rendu… » et sa barre.](images/unkeny-chargement-capture.webp)

Les étapes défilent ensuite : la fenêtre et le rendu, les polices, l'interface, le projet, la première image.

Quand l'éditeur a dessiné ses deux premières images, il apparaît et la carte se ferme. Tu n'as jamais un écran noir.

## Quand tu ouvres un projet

Depuis l'Accueil, le lanceur ou le menu **Fichier**, la même carte s'affiche par-dessus l'éditeur : « Ouverture de » suivi du nom du projet. Elle reste animée pendant que l'éditeur charge.

Un petit projet s'ouvre si vite que la carte n'apparaît pas : elle ne vient qu'après 150 ms (millisecondes) de chargement. Une fois affichée, elle reste au moins 0,4 s, pour ne pas clignoter.

## Pour aller plus loin

### Quand elle ne s'affiche pas

Jamais dans les modes sans fenêtre (`--selftest`, `--construire=`, `--cuire=`, `--jouer-essai=`), ni avec `--fenetre-cachee` ou `NK_FENETRE_CACHEE=1`. Hors de Windows pour l'instant, la fenêtre s'affiche comme avant.

La carte est celle de NKCode, aux couleurs du thème d'Unkeny (sombre, ou clair sous `--theme=clair`). Elle vit sur son propre fil : elle s'anime même quand l'éditeur est occupé.

### Les lignes de commande

| Tu lances | Le titre |
| --- | --- |
| `UnkenyEditor.exe` | Démarrage |
| `UnkenyEditor.exe --projet=D:/Jeux/Foret` ou un double-clic sur `Foret.nkprojet` | Ouverture de Foret |
| `UnkenyEditor.exe --nouveau-projet=D:/Jeux/Neige` | Création de Neige |
| `UnkenyEditor.exe --scene=…/Niveau1.nkscene` | Ouverture de Niveau1 |

### Le banc

La console garde chaque événement avec son heure : `[chargeur]   412 ms : etape ecran=1 Polices…`. Le banc `Tests/agents_14-10/unkeny-chargeur-1/banc.sh` (avec `NK_ECRAN_CHARGEMENT_ESSAI=1`) vérifie que la carte s'ouvre avant la fenêtre, les étapes dans l'ordre, la fermeture après deux images et l'absence de carte en `--selftest` et sans fenêtre. Chaque témoin a sa contre-épreuve par `NK_CHARGEUR_MUTATION` : `jamais-ferme`, `tard`, `partout`, `etape-oubliee`, `trop-tot`.

La règle des 150 ms et des 0,4 s a son banc (`unkeny-chargeur-2/banc.sh`, avec `NK_CHARGEUR_ATTENTE_MS=250`) et ses contre-épreuves `sans-delai`, `sans-minimum` et `demarrage-sans-carte`.
