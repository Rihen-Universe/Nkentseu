<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NKPlan.exe, la fenêtre de NKPlan

Une application NKEditorKit posée sur le cœur `Kernel/Runtime/NKPlan` (format `.nkplan`, surfaces, règles, maquette
3D). Elle ne recopie aucun calcul : tout vient du cœur.

## Ce qu'elle fait
- **Ouvrir et enregistrer** un `.nkplan` : menu Fichier, boutons du panneau « Réglages », Ctrl+O, Ctrl+S.
- **Voir** le plan 2D d'un niveau (pièces, murs coupés à 1,20 m, ouvertures, cotes, surfaces) ou le plan de masse,
  et le volume 3D (glisser pour tourner, molette pour rapprocher).
- **Modifier à la souris** (outil Sélection) : sur le plan 2D, glisser un mur le déplace ; les pièces qui le bordent,
  les portes, fenêtres et cotes posées dessus suivent, la maquette 3D est refaite. Un mur qui laisserait une pièce de
  moins de 0,50 m ou ferait chevaucher deux pièces est refusé (le panneau dit pourquoi). Glisser l'intérieur d'une
  pièce la déplace tout entière (ses fenêtres et ses portes vers le dehors la suivent ; refus si elle en recouvre une
  autre). Le pas suit le zoom : 5 cm de près, 10 cm, 25 cm, 50 cm ou 1 m de plus loin (2 px au moins). Glisser
  ailleurs déplace la vue.
- **Poser, retirer** (outils Porte, Fenêtre, Gomme du panneau) : un clic sur un mur y pose une porte de 0,90 m (entre
  les deux pièces, ou vers le dehors) ou une fenêtre de 1,20 m (sur un mur extérieur seulement) ; un clic de la gomme
  sur une porte ou une fenêtre la retire. Avant le clic, l'ouverture visée est dessinée à sa place exacte : en vert si
  le clic la poserait, en rouge avec le refus écrit sinon ; juste après une pose, il se tait jusqu'à ce que la souris
  bouge.
- **Ajouter, retirer une pièce** (outils Pièce et Gomme) : un rectangle tracé hors des pièces devient une pièce
  (« Pièce 1 », au pas de la souris, 0,50 m de côté au moins, refus si elle en recouvre une autre) ; un clic de la gomme
  dans une pièce, loin de ses ouvertures, la retire avec ses fenêtres et les portes qui la touchent (refus si une
  salle d'eau en dépend).
- **Régler** : hauteur du niveau, acrotère des toits plats, côté de la rue.
- **Copier un niveau** (panneau, sous la liste des niveaux) : « Au-dessus » pose la copie juste au-dessus (les niveaux
  du dessus montent d'une hauteur d'étage) ; « Bâtiment neuf » en fait le niveau d'un bâtiment neuf, décalé (3 m à
  l'est de tout ce qui est bâti tant qu'aucun décalage n'est tapé) ; « Sur « … » » la pose au-dessus du niveau le plus
  haut d'un autre bâtiment, son coin calé sur le sien. Tout le niveau est copié (pièces, ouvertures, formes, cotes,
  hauteurs des murs), avec un identifiant libre (« rdc_2 ») ; la copie devient le niveau montré, et les deux se
  modifient ensuite à part. Le format ne change pas : la copie s'écrit avec les lignes de toujours.
- **Tracer une ouverture sur la face d'un mur** (outils Porte et Fenêtre, sur le volume 3D) : sous la souris, une croix
  suit la face d'un mur du niveau montré et dit où elle est (depuis le bout du mur, au-dessus du sol) ; appuyer, glisser,
  relâcher trace le rectangle dans le plan du mur, au pas de 5 cm, avec ses cotes en direct : jusqu'aux deux bouts du
  mur, la largeur, l'allège et la hauteur. Une fenêtre prend la largeur, l'allège et la hauteur tracées ; une porte, la
  largeur (sa hauteur est celle des portes, 2,10 m, que le format ne dit pas). Mêmes refus que la pose au clic (une
  fenêtre sur un mur extérieur, rien qui sorte du mur ou morde sur une autre ouverture), plus les mesures : 0,40 m à 4 m
  de large, une fenêtre dans le niveau (allège positive, 0,30 m de haut au moins, 0,10 m sous le plafond). Un tracé de
  moins de 0,20 m ne pose rien ; Échap abandonne ; une annulation par ouverture. Le format ne change pas (les lignes
  `porte` et `fenetre` de toujours). Le même tracé se fait à plat sur la vue de face du mur (ci-dessous).
  <!-- avant le 27/12 (lot 10) : « L'élévation 2D d'un mur n'existe pas encore : le tracé se fait sur le volume. » -->
- **Vue de face d'un mur (élévation 2D)** : un double-clic sur un mur du plan (outil Sélection), sur la face d'un mur du
  volume, ou le bouton « Vue de face » du mur choisi, ouvre sa vue de face au-dessus du volume : à plat et à l'échelle, la
  longueur du mur, la hauteur du niveau, le sol, les portes et fenêtres déjà posées, les noms des pièces derrière, et les
  axes des fenêtres des étages voisins en pointillé. Le mur est regardé du dehors (du côté choisi pour un mur intérieur),
  sa droite est celle du volume qui le regarderait de ce côté ; le plan le montre en violet avec une flèche. Avec les
  outils Porte ou Fenêtre on y trace à plat comme sur le volume (appuyer, glisser, relâcher, pas de 5 cm, rectangle vert
  ou rouge avec le refus écrit, les cinq cotes en direct, mêmes refus, une annulation par ouverture, Échap abandonne) ;
  une fenêtre se cale en colonne sur l'axe d'une fenêtre voisine. Ce qui est posé là est dans le plan et le volume, et
  l'inverse. Changer de niveau garde la même ligne de mur ; « Fermer » rend au volume toute sa zone. Le format ne change pas.
- **Fenêtres en colonne d'un étage à l'autre** : une fenêtre tracée sur le volume, ou posée au clic sur le plan, se cale
  sur l'axe d'une fenêtre de l'étage voisin (le plus proche au-dessous et au-dessus par le sol, dans le même bâtiment) si
  son centre en est à moins de 0,20 m et sa ligne de mur à 0,30 m au plus (même sens) ; le plus petit écart l'emporte, la
  largeur tracée est gardée. Seules les fenêtres droites comptent (ni les portes, ni les ouvertures des formes). Le repère :
  un pointillé violet vertical sur le mur, de l'axe de la fenêtre voisine au rectangle tracé ; sur le plan, l'axe en
  pointillé perpendiculaire au mur, avec le nom court de l'étage voisin. Les règles de pose ne changent pas, le format non plus.
- **Annuler** le dernier changement : Ctrl+Z, menu Édition ou bouton « Annuler ».

## Construire et lancer (depuis la racine du dépôt)
- Construire : `jenga build --target NKPlanApp --config Release` (pour les agents : `construire.sh <nom> NKPlanApp Release`).
- L'exécutable : `Build/Bin/Release-Windows/NKPlan/NKPlan.exe`, à côté de `NKPlanBanc.exe` (le banc du cœur).
- Lancer : `Build/Bin/Release-Windows/NKPlan/NKPlan.exe [plan.nkplan]` ; sans fichier, il ouvre l'exemple INVENTÉ
  `Applications/NKPlan/exemples/maison_exemple.nkplan`.

## Le banc
`bash Applications/NKPlan/banc/banc_nkplan_app.sh <dossier>` : la sonde (`NK_PLAN_SONDE`, fenêtre cachée, la vraie
souris n'entre pas) rejoue des gestes par `NK_EVENEMENTS` (glisser un mur, Ctrl+S, Ctrl+Z, choisir un niveau et un
outil au panneau, glisser une pièce, poser une fenêtre et une porte, gommer, lâcher une pièce sur une autre, retirer
une pièce, en tracer une, viser un mur avec la fenêtre) sur une COPIE de l'exemple, vérifie le document, les règles à
l'ouverture, les empreintes du dessin et le fichier relu, et prend des captures ; il rougit aussi si un geste est
sauté (un point nommé qui ne se résout plus) ou si, en Origine, le panneau Réglages n'est pas ancré à gauche. Sur
une capture, `banc/mesure_capture.py` vérifie que rien ne déborde du panneau à droite des boutons du fichier et que
l'étiquette d'une pièce ne tombe pas sur son escalier tournant. Sur le volume, la poignée de la hauteur du niveau
montré est glissée d'un demi-mètre (pas de 5 cm, rien ne change avant le relâchement, une annulation, Ctrl+Z), et un
glisser ailleurs tourne toujours la caméra. Avec l'outil Pousser-tirer, un mur du volume est tiré d'un demi-mètre (rien
ne change avant le relâchement, une annulation, Ctrl+Z), puis de « 1,25 » tapé pendant le geste ; le bord d'une
ouverture élargit la baie ; le sol, le plafond et la hauteur fixe d'une porte passent par la même porte. Avec l'outil
Pièce, les coins du tracé accrochent aux extrémités et aux milieux des murs, à la grille de 0,50 m et à 45° (un carré),
avec un repère visible ; loin de tout, le pas de 5 cm. Les lignes de guidage en pointillé calent un coin sur le
prolongement d'un mur ou sur la perpendiculaire par son milieu (deux guides se croisent), et un mur glissé sur la ligne
d'un mur parallèle. La longueur se tape aussi : pendant le tracé, la largeur puis, après « ; », Tab ou Entrée, la
profondeur ; Maj fige la première dimension bougée ; pendant le glisser d'un mur, son déplacement. La cote en direct suit
la souris et la saisie, et les étiquettes du curseur passent au-dessus des cotes et s'en écartent. Un double-clic de
l'outil Pièce remplit une zone vide fermée par des murs ; un mur cliqué (Sélection) se double à une distance tapée ou
par « Doubler le mur » : une bande du côté libre, dont le bord est le mur parallèle.
Un mur choisi prend sa hauteur (muret, garde-corps, mur plus haut) au panneau, et le haut d'un mur ainsi réglé se tire
sur le volume ; le plan passe alors à la version 4 du format (`hauteur_mur`), et reste inchangé sans hauteur particulière.
Un niveau se copie au-dessus, dans un bâtiment neuf ou sur un autre bâtiment ; la sonde vérifie chaque coordonnée
décalée par son propre calcul.
Une copie vierge de l'exemple est ensuite rouverte (la caméra placée face au mur ouest du séjour) : une fenêtre et une
porte sont tracées sur la face du mur, leurs mesures et les cotes dessinées vérifiées au pas de 5 cm près, puis les refus.
Sur l'Étage, une fenêtre tracée sur le volume puis une posée au clic sur le plan se calent sur l'axe d'une fenêtre du
rez-de-chaussée (centres, pointillés, cotes du rectangle calé et plan relu vérifiés).
Puis la vue de face : ouverte du plan sur le mur est de l'Étage, une fenêtre y est tracée (cotes, pose, la même dans le
plan et le volume), les refus (mord, plafond, Échap, clic sans glisser) ; au rez la vue suit la ligne et une fenêtre s'y
cale en colonne, une porte, Ctrl+Z ; ouverte du volume (le sens de l'écran comparé à la caméra du volume), une fenêtre
posée au plan y apparaît ; Fermer ; le bouton du panneau ; le plan relu.
<!-- avant le 27/12 (lot 10) : « Trente-cinq contre-épreuves », sans les trois de l'élévation -->
Trente-huit contre-épreuves (`NK_PLAN_APP_MUTATION` = `reglage_debranche`, `pousser_debranche`, `saisie_ignoree`,
`trace_mur_debranche`, `cotes_trace_absentes`, `colonne_debranchee`, `elevation_debranchee`, `cotes_elevation_absentes`,
`elevation_miroir`,
`accrochage_debranche`, `guides_debranches`, `saisie_trace_ignoree`, `maj_ignoree`, `doubler_debranche`, `double_clic_debranche`, `etiquette_sur_cote`, `hauteur_mur_debranchee`,
`duplication_debranchee`, `niveaux_non_decales`, `copie_sans_hauteurs`, `translation_incomplete`,
`souris_debranchee`, `enregistrer_debranche`, `annuler_debranche`, `hauteur_brute`, `piece_debranchee`,
`outil_debranche`, `chevauchement_admis`, `pieces_debranchees`, `fantome_debranche`, `fantome_sans_pause`,
`reglages_au_depart`, `sous_coupe`, `etiquette_sur_escalier`, `poignee_debranchee`, `poignee_sans_pas` ;
`NK_PLAN_MUTATION` =
`forme_ecrivain_oublie`, `trou_boite_unique`) doivent chacune rougir.

`bash Applications/NKPlan/banc/banc_ilyana.sh <dossier>` : « Demander à Ilyana ». Une phrase que les règles ne
comprennent pas part chez le modèle des réglages partagés des fournisseurs de la famille (NKConverse) ; sa réponse,
une ligne de verbe, est relue par la même porte que les verbes, essayée, montrée, et rien ne change avant « Accepter ».
Le banc n'appelle aucun modèle : la réponse est écrite d'avance (`NK_PLAN_IA_REPONSE`), et le seul fournisseur du
banc est local, sur un port mort, sans modèle choisi (NKConverse refuse avant toute connexion). Trois passes (réponse
entourée de prose, réponse sans verbe, aucun modèle choisi) et trois
contre-épreuves (`NK_PLAN_DISPO_MUTATION` = `ilyana_reponse_ignoree`, `ilyana_lecture_stricte`,
`ilyana_applique_aussitot`).

`bash Applications/NKPlan/banc/banc_phrases.sh <dossier>` : ce que les règles de la barre IA comprennent, phrase par
phrase (`NK_PLAN_PHRASES`). Une pièce n'est créée que si un verbe le demande (« ajoute », « crée », « mets »… ou « une
nouvelle ») : les phrases pièges qui citent seulement un type de pièce (« j'aimerais aller de la chambre à
l'escalier ») ne sont pas comprises. Contre-épreuve `NK_PLAN_DISPO_MUTATION` = `ajout_sans_verbe`.

## Confidentialité
Les plans réels (terrains, maisons de clients) ne vont jamais dans ce dépôt, ni dans un banc, ni dans une capture :
les exemples sont inventés.

## Logo (01/01/2027)

Fait : le logo « le P est une pièce » est posé par fichiers dans `Resources/logo/` (icône de l'exécutable, barre de titre). Petites tailles : les versions
redessinées, jamais une réduction. Changer de logo : remplacer les fichiers sous les mêmes noms. Banc, depuis la racine :
`py -I Applications/Common/logo_bench.py nkplan <exe> <livraison> <sortie>`.
