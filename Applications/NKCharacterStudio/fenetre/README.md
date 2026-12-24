# La fenêtre de NKCharacter Studio

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen. Créée le 24/12/2026 (nkavatar-createur-1).

`NKCharacterStudio.exe` est l'outil en ligne de commande du studio (visages, aller-retour des `.nkchar`, source B,
validateur du rig) avec ses bancs. Cette fenêtre est une application à part, `NKCharacterStudioFenetre.exe`, pour
créer un personnage à la souris. L'outil en ligne de commande et ses bancs ne changent pas.

## Ce qu'elle fait

- **Vue 3D** (au centre) : le personnage entier, éclairé, qu'on tourne au bouton gauche, qu'on rapproche à la molette
  et qu'on décale au bouton du milieu. Trois cadrages : Corps, Visage, Profil.
- **Réglages** (à droite) : un curseur par paramètre de `donnees/studio.nkparams`, rangés par catégorie (identité,
  crâne, front, yeux, nez, bouche, mâchoire, menton, oreilles, graisses, corps). Chaque curseur reconstruit le maillage
  à l'image suivante. « Tout remettre au neutre » rend les défauts.
- **Fichier** : Nouveau personnage, Ouvrir, Enregistrer, Enregistrer sous (`.nkchar`, le même format que
  `NKCharacterStudio --visage`), Exporter le maillage (`.obj`, en mètres, les pieds à y = 0). Le personnage livré
  (`donnees/personnage_defaut.nkchar`) ne s'écrase pas : la première sauvegarde demande un nom.

## Comment elle est faite (un fichier, un rôle)

| Fichier | Rôle |
| --- | --- |
| `main.cpp` | la coquille du kit (NKEditorKit), les menus, la boîte de fichiers, les sondes de banc |
| `NKCsFenetre/NkCsfPersonnage.h/.cpp` | le personnage : lire et écrire le `.nkchar`, reconstruire le maillage |
| `NKCsFenetre/NkCsfPanneaux.h/.cpp` | les deux panneaux : la vue 3D et les réglages |
| `Dette/*.cpp` | la source B et les sources NKAvatar qu'elle utilise, compilées par leur chemin, sans être déplacées |

La reconstruction passe par la même traduction que `--visage` : les valeurs donnent des commandes
(`NkGeoEvaluer`), les macros (âge, genre, poids, ascendance, taille, muscle...) partent de leur neutre, le reste est une
cible dosée, puis la source B construit le corps (`NkAvMhConstruire`). Les données de la base ne se chargent qu'une
fois. Les passes fines de `--source-mh` (paupières, lèvres) ne sont pas rejouées à chaque curseur.

La vue 3D est peinte par la liste de dessin du kit (projection, éclairage par sommet, tri du fond vers l'avant, un seul
maillage coloré) : elle marche sur tous les dorsaux du kit, sans hôte de rendu à part.

## Les données et leurs licences

La base vient des données de MakeHuman, publiées sous CC0 1.0 (LICENSE.md du dépôt makehumancommunity, § C). Le code
de MakeHuman (AGPL v3) n'est pas utilisé : notre lecteur est `NKAvatar/NkMakeHuman`. Le chemin de la base est écrit
dans le `.nkchar` ; `NK_CS_DONNEES_MH` le remplace sur une autre machine.

## Construire et lancer

Depuis la racine `Nkentseu\` : `jenga build --project NKCharacterStudioFenetre --config Release`, puis lancer
`Build/Bin/Release-Windows/NKCharacterStudioFenetre/NKCharacterStudioFenetre.exe` depuis cette même racine (les
chemins des données y sont relatifs). Un double-clic dans l'explorateur marche aussi : si le personnage livré n'est pas
vu depuis le dossier courant, la fenêtre remonte depuis le dossier de l'exe jusqu'à la racine et s'y place (journal :
« racine trouvee depuis l'exe » ; banc : `Tests/agents_14-10/nkavatar_createur/banc_fenetre_racine.py`).

## Les sondes des bancs

Aucune entrée du système : tout passe par les rappels de la coquille ou par les verbes des menus.

| Variable | Effet |
| --- | --- |
| `NK_CS_OUVRIR=<f.nkchar>` | le personnage ouvert au démarrage |
| `NK_EVENEMENTS=...` | le script d'événements du kit ; points nommés `@vue`, `@vue_d`, `@c_<id>`, `@c_<id>_g`, `@c_<id>_d` |
| `NK_CAPTURE_FENETRE=<n>:<f.png>` | la fenêtre entière à l'image n |
| `NK_CS_MAILLAGE=<n>:<f.obj>` | le maillage courant écrit à l'image n |
| `NK_CS_ENREGISTRER=<n>:<f.nkchar>` | Enregistrer sous, à l'image n |
| `NK_CS_RECHARGER=<n>:<f.nkchar>` | Ouvrir, à l'image n |
| `NK_CS_QUITTER=<n>` | ferme à l'image n |
| `NK_CS_FENETRE_COUPER=<id>` | contre-épreuve : ce curseur est débranché du maillage |

Le banc : `Tests/agents_14-10/nkavatar_createur/banc_fenetre.py`.
