---
titre: Unkeny : le contrôleur de personnage
resume: Le composant qui fait marcher, sauter et grimper un personnage. Il se voit dans « Ajouter un composant » et dans les Détails (réglages, Ctrl+Z) ; les scripts le lisent et le règlent (C++, Lua, Python, C#, AngelScript, Blueprint).
ordre: 53
menu: Contrôleur de personnage
rubrique: scene
cles: unkeny contrôleur personnage controller charactercontroller charactermovement joueur marcher sauter grimper vitesse saut facteur ralentir hascharactercontroller addcharactercontroller removecharactercontroller getcharactercontrollervalue setcharactercontrollervalue détails composant script
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Les actions du joueur passent par le contrôleur de personnage, qui pousse le corps dynamique : il marche, saute, grimpe.](images/unkeny-controleur-personnage.svg)
  Raison : un schéma en tête de page, qui ne montre pas l'interface.
-->

## Faire marcher et sauter un personnage

Cette page t'apprend à ajouter un **contrôleur de personnage**. C'est un **composant** (une brique de réglages qu'on colle sur un objet) qui le fait marcher, sauter et grimper. Il lit les touches du joueur.

Le personnage du menu **Placer** l'a déjà. Pour un autre objet, voici les pas.

**Pas 1.** Choisis l'objet, puis clique sur **Ajouter** dans les **Détails** (le panneau de droite). Écris `personnage` dans la recherche et clique sur **Contrôleur de personnage**.

![Le menu Ajouter, cherché sur « personnage » : la ligne « Contrôleur de personnage » est encadrée.](images/unkeny-controleur-personnage-p1-ajouter.webp)

La ligne est grise si l'objet l'a déjà, ou si c'est un corps mou.

**Pas 2.** Une carte **Contrôleur de personnage** apparaît dans les Détails. Règle la vitesse, le saut, la chute.

![La carte « Contrôleur de personnage » dans les Détails, avec « Vitesse du saut » et « Tampon du saut ».](images/unkeny-controleur-personnage-p2-reglages.webp)

Deux réglages parlent d'eux-mêmes une fois expliqués :

- **Tampon du saut** : si tu appuies un peu trop tôt avant de toucher le sol, le saut part quand même ;
- **Coyote** : tu peux sauter un instant après avoir quitté le bord d'une plateforme.

La case de l'en-tête éteint le contrôleur. Le menu **⋮** de la carte contient « Retirer ». Ctrl+Z annule chaque geste.

## Des plateformes que l'on traverse par en dessous

Dans beaucoup de jeux, on saute **à travers** une dalle par en dessous, on se **pose dessus**, puis on la quitte vers le bas. Le composant **NkPlateforme2D** donne ce comportement à n'importe quel objet qui a déjà un collisionneur et un corps.

**Étape 1.** Choisis la dalle (un objet avec un collisionneur et un corps), clique sur **Ajouter** dans le panneau **Détails**, tape `plateforme` et clique sur **NkPlateforme2D**.

**Étape 2.** Place la dalle à la hauteur voulue. Ton personnage la traverse en montant et se pose dessus quand ses pieds arrivent au niveau du dessus.

**Étape 3.** Pour redescendre, reste posé sur la dalle et **appuie sur la touche Bas** (S sur un clavier AZERTY). Le personnage passe à travers et tombe. Un appui suffit : il faut relâcher la touche et la presser de nouveau pour descendre d'une deuxième dalle.

Trois réglages :

- **actif** : éteint, la dalle redevient pleine ;
- **descendre** : éteint, la touche Bas ne fait plus quitter la dalle ;
- **tolérance** (en mètres, de 0,005 à 0,5, 0,03 par défaut) : si les pieds sont un peu sous le dessus, la dalle porte encore. Augmente-la si ton personnage retombe en butant sur le bord ; diminue-la si tu veux qu'il traverse plus facilement.

La dalle porte aussi les autres objets dynamiques (caisses, ennemis), qui la traversent de la même façon. Une dalle penchée ou arrondie se juge sur son dessus, et ses côtés raides restent des murs.

**Sa limite** : les corps mous (les particules liées) et les parties de maillage ne la traversent pas encore, ils la rencontrent comme une dalle pleine.

## Une échelle, une corde, un tronc penché

Le composant **NkGrimpable2D** dit où le personnage grimpe. Il lui faut une vitesse pour grimper : règle **Vitesse pour grimper** dans la carte **Contrôleur de personnage** (1,2 m/s convient à une enfant).

**Étape 1.** Crée un objet vide au milieu de l'échelle, clique sur **Ajouter**, tape `grimpable` et clique sur **NkGrimpable2D**.

**Étape 2.** Coche **axe**. Donne les deux bouts de la ligne que suivent les **pieds**, en mètres depuis l'objet : **axeBas** au sol, **axeHaut** sur le dessus du palier. Pour une échelle penchée, donne deux `x` différents. **demiTaille.x** est la distance à laquelle on peut l'attraper, de chaque côté.

**Étape 3.** En haut, pose une dalle **NkPlateforme2D** (voir plus haut). Lance le jeu et tiens Haut : le personnage rejoint d'abord la ligne à pied, monte dessus, traverse la dalle et se tient debout, que tu gardes la touche ou non. Bas le fait redescendre par la même ligne. La marche de côté, seule, fait quitter l'échelle.

Sans dalle en haut (une corde), il se tient au bout de la ligne. Sans **axe**, la zone est un simple rectangle (**demiTaille**), et le personnage grimpe là où il se trouve. Ne déplace pas un personnage qui grimpe avec `Teleport` : il perdrait son appui sur le palier à chaque image.

## Pour aller plus loin

- **Dans un script**, en C++, Lua, Python, C#, AngelScript et Blueprint : `HasCharacterController(e)`, `AddCharacterController(e)`, `RemoveCharacterController(e)`, `GetCharacterControllerValue(e, "vitesseMax")` et `SetCharacterControllerValue(e, "facteurVitesse", 0.5)`.
- **Les noms des réglages** : `vitesseMax`, `acceleration`, `freinage`, `controleAir`, `vitesseSaut`, `coyote`, `tamponSaut`, `penteMax`, `coupureSaut`, `graviteChute`, `flottement`, `chuteMax`, `vitesseGrimper`, `correctionCoin`, `chuteLourde`, `actif`.
- **Seulement en lecture** : `auSol`, `grimpe`, `sauts`, `penteGrimpe` (la pente de l'échelle : mètres de côté par mètre de haut, pour y poser les mains et les pieds). Un nom inconnu rend faux, et le Journal dit pourquoi.
- **Les deux facteurs en jeu** (`facteurVitesse`, `facteurSaut`) ne s'enregistrent jamais : ils repartent à 1 à chaque partie.
- **Les preuves** : `UnkenyEditor --banc-controle` et le banc des scripts (`--selftest`, cas a22).
