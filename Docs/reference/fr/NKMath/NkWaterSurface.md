<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkWaterSurface.h

Explications détaillées sorties des commentaires de `NkWaterSurface.h` (les commentaires gardent le court).

## `NkWaterInverseXZ`

« partout » fait payer sur toute la surface une correction due sur une
bande, et c'est mesuré : +20 % d'étendue ne rendait que 0,741 de couverture
tout en faisant passer le gâchis de 0,20 à 0,52 — au-delà de son seuil.
La préimage, elle, ne rajoute aucun sommet : elle les REFORME.

Gerstner ne s'inverse pas analytiquement, mais son jacobien est exact et
déjà dérivé, donc Newton converge en quelques pas :
       W(n+1) = W(n) − J⁻¹ ( D(W(n)) − T )
Le point de départ est la cible elle-même : le déplacement est une petite
perturbation de l'identité, pas une transformation quelconque.

🔴 SON DOMAINE, ÉCRIT AVANT LE CODE — comme la limite du champ de hauteur.
`J > 0` EST la condition d'inversibilité locale, et J vaut 1 − raideur pour
un train (mesuré par (y2)). Au-delà de raideur 1, la préimage n'est plus
UNIQUE : ce n'est pas qu'on ne sait pas la calculer, c'est qu'il y en a
plusieurs. La fonction REFUSE alors, au lieu d'en rendre une au hasard.

⚠️ ET ELLE REFUSE AUSSI QUAND ELLE N'A PAS CONVERGÉ. Un solveur qui rend
silencieusement un résultat non convergé est pire que pas de solveur : il
déplace l'erreur au lieu de la signaler. `iterations` est rendu dans tous
les cas, pour que l'appelant puisse mesurer la convergence au lieu de la
croire.
🔴 LA TOLÉRANCE EST RELATIVE À LA MAGNITUDE, ET C'EST UNE MESURE QUI L'IMPOSE.
Première version : un seuil ABSOLU de 1e-4 m. Il ne pouvait pas être atteint.
Mesuré sur les trois poses, le résidu plafonnait à 1,22e-04 et 2,44e-04 m,
avec les 24 itérations systématiquement consommées — or l'étendue s'étale
jusqu'à ~2·10³ m, et 1 ULP de float32 y vaut EXACTEMENT 2,44e-04 m. Les
résidus étaient donc à 1 et 2 ULP : Newton avait convergé aussi loin que
l'arithmétique le permet, et le critère exigeait mieux que ce que le type
peut représenter. C'est la faute déjà payée ailleurs dans ce dépôt — un
critère écrit d'avance sur un instrument trop grossier est faux d'avance.
On demande donc quelques ULP RELATIFS, ce qui est l'énoncé sensé, au lieu de
desserrer le seuil absolu au jugé.

## `NkWaterFoam`

  * les CRÊTES : la hauteur dépasse `crestHeight` ;
  * le DÉFERLEMENT : le jacobien passe sous `breakJacobian`.

⚠️ LE JACOBIEN EST UN PARAMÈTRE PAR DÉFAUT, ET CE N'EST PAS UN DÉTAIL DE
CONFORT. Les appelants existants passent trois arguments ; avec `1.f` — la
valeur au repos — la troisième source ne contribue jamais, et leur résultat
est INCHANGÉ AU BIT. Un paramètre ajouté sans défaut neutre aurait changé
en silence ce que mesurent des témoins écrits pour autre chose.

