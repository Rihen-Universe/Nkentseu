---
titre: NKVFX : le producteur d'eau, d'une caméra à des sommets
resume: NkWaterBuildVertices assemble la surface d'eau d'une image (grille projetée, houle, perturbation par les corps, couleur par sommet) dans la mémoire que tu lui donnes. Il ne connaît aucun hôte, ne possède aucun tampon, et refuse une grille à trous plutôt que de la livrer à moitié.
ordre: 83
versions: dev
cles: nkvfx eau water grille projetee houle gerstner perturbation carene trace ecume beer-lambert fond sommets indices producteur hote ecs
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Ce qu'il ne sait pas, et c'est la condition du partage

`NkWaterMeshBuilder.h` ne connaît **aucun** de ses hôtes : ni ECS, ni Noge, ni application, ni scène. Il ne possède
aucun tampon, ne crée aucun maillage, n'émet aucun appel de dessin, ne touche aucun périphérique. Tu lui donnes une
caméra, des paramètres et de la mémoire ; il rend des **sommets** et des **indices**.

C'est ce qui permet à plusieurs hôtes de partager les mêmes fichiers d'effet en les représentant différemment : Noge
par son ECS, NkAnimaEditor en direct, NKScena le jour où elle existera. Un producteur qui connaîtrait son consommateur
en aurait bientôt deux, et servirait mal les deux. Et comme il ne prend **rien**, il se mesure sans fenêtre, comme la
géométrie qu'il assemble.

### L'idiome que l'adaptateur ECS suivra

Noge porte deux idiomes d'adaptateur, et la divergence est voulue :

- `NkParticleSystem` prend un `renderer::NkRenderer*` : aucun banc ne peut donc l'exercer sans périphérique ;
- `NkFluidVolumeSystem`, plus récent, prend le **registre** et non le renderer : avec la dépendance la plus étroite,
  le pont s'éprouve sans fenêtre.

Le tenant de l'eau suivra le second : il prendra un `NkMeshSystem*`, la chose la plus étroite dont il ait besoin, et
non le renderer entier. C'est écrit ici pour qu'une fusion ne fabrique pas un troisième idiome faute d'avoir su lequel
suivre.

## Le déroulé d'un appel

1. Tu dimensionnes tes tampons **avant** l'appel, sans périphérique ni caméra : `NkWaterVertexCount` et
   `NkWaterIndexCount` ne lisent que la grille. `NkWaterBuildIndices` délègue le pavage à NKMath (une seconde copie
   divergerait un jour).
2. `NkWaterBuildVertices` construit la grille projetée de **cette** image (la garder d'une image à l'autre ferait
   suivre l'eau avec un retard qu'on ne verrait qu'en mouvement).
3. Pour chaque sommet, `NkWaterEval` déplace le point du plan de repos et rend sa normale et sa tangente analytiques.
   Il rend une hauteur **autour de zéro** : c'est au producteur d'ajouter `baseY`. L'oublier dessinerait l'eau à
   l'altitude zéro quel que soit le plan, un défaut invisible tant qu'on ne teste qu'avec `baseY = 0`.
4. Les UV viennent des paramètres de la grille, pas d'une projection : uniformes par construction, et gratuits.
5. La couleur vient en dernier, et c'est la seule chose que `shade` touche : position, normale, tangente et UV ne
   dépendent d'aucun réglage de couleur.

## Le refus, plutôt qu'un maillage à trous

`NkProjectedGridVertex` refuse les sommets dont le rayon rate le plan : un cas réel au bord supérieur de l'écran. Or le
pavage suppose une grille **pleine** de (cols+1)(rows+1) sommets ; s'il en manque un, la topologie vérifiée par le
témoin (chaque arête intérieure partagée par exactement deux triangles) devient fausse. Poser un sommet de
remplacement fabriquerait des triangles d'aire nulle, en silence.

`NkWaterBuildVertices` refuse donc **en bloc** et rend zéro : tampon absent ou trop petit, grille vide, eau hors du
champ, ou au moins un sommet manquant. Le paramètre `missing` dit combien manquent : c'est lui qui distingue « rien à
dessiner » de « la grille a des trous », deux causes qu'un zéro seul confondrait.

`jacobianOut` reçoit le jacobien horizontal de chaque sommet. La hauteur se relit sur le sommet, le jacobien non : sans
lui, une sonde qui veut juger l'écume devrait reconstruire la houle, c'est-à-dire mesurer une deuxième implémentation
au lieu de celle-ci.

## Les paramètres (`NkWaterMeshParams`)

### La perturbation par les corps

`disturbance` est **empruntée**, jamais possédée : l'hôte la tient, le producteur la lit. C'est par elle que le creux
d'une carène et la trace d'un corps en mouvement arrivent jusqu'aux sommets. Elle est passée à `NkWaterEval`, donc la
position, la normale **et** la tangente la portent ; la recomposer après coup ne corrigerait que la hauteur.

Son défaut est `nullptr`, et le contrat est « au bit » : `NkWaterEval` ne touche à rien quand le pointeur est nul
(chaque contribution est testée `!= 0.f` avant d'être ajoutée, parce que `y + 0.0f` vaut `+0.0f` quand `y` vaut
`-0.0f`). C'est aussi la **même** perturbation que la physique interroge : avec deux perturbations, un corps flotterait
à côté de sa propre trace.

### La couleur par sommet

`NkWaterShade` et `NkWaterFoam` vivaient dans NKMath depuis le 06/09/2026 sans un seul appelant. Les appeler ici, par
sommet, est le seul endroit où la chaîne existe déjà : le producteur tient la hauteur, le jacobien et le plan de repos,
et le format de sommet porte déjà une couleur. Aucun nuanceur neuf, aucune texture.

Quand `shade` est faux (le défaut), chaque sommet reçoit `color`, un RGBA8 constant : le format `Default3D` en réclame
une. Ce défaut est le sens d'erreur choisi : un appelant écrit avant la couleur par sommet (les témoins, la sonde ECS,
`NkWaterSystem`) reçoit exactement le même résultat, au bit. Un paramètre ajouté sans défaut neutre changerait en
silence ce que mesurent des témoins écrits pour autre chose.

Quand `shade` est vrai, `NkWaterSurfaceColor` compose la couleur d'un point : Beer-Lambert sur le fond
(`NkWaterShade`, réglé par `optics`), **puis** l'écume qui blanchit vers `foamColor` (`NkWaterFoam` rend une valeur de
0 à 1, en faire une couleur est le travail du consommateur). La fonction est exposée pour qu'un instrument refasse le
calcul et le compare à ce qui est peint. `NkWaterPackColor` empaquette pour `NkVertexLayout::Default3D` : l'octet de
poids faible est le **rouge** (la forme de `PackRGBA` dans `NkMeshSystem.cpp`), pas `0xRRGGBBAA`.

### Ce que le producteur n'a pas : le fond

`NkWaterShade` veut une profondeur, donc un terrain, et il n'y en a aucun ici. Le producteur pose un **fond plat** à
`bottomDepth` sous le plan de repos (3 m par défaut, la profondeur que `NkWaterSurface.h` chiffre déjà : « à 3 m il
reste 36 % du rouge et 98,7 % du bleu »), d'albédo `bottomColor` (sable clair : un fond sombre rendrait Beer-Lambert
indistinguable de la couleur profonde). Ce que cela rend faux :

- la profondeur ne varie qu'avec la houle, jamais avec le relief ;
- il n'y a ni haut-fond ni plage : l'écume de rivage, la première source de `NkWaterFoam`, ne se lèvera pas tant qu'un
  vrai fond n'est pas branché ;
- le cambrement des vagues à l'approche du rivage reste hors d'atteinte, et `depthOverride` de `NkWaterEval` reste
  inutilisé.
