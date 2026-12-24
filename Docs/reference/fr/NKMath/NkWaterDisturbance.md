<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkWaterDisturbance.h

Explications détaillées sorties des commentaires de `NkWaterDisturbance.h` (les commentaires gardent le court).

## `SetHull`

et l'accepter ferait fusionner toutes les carènes sans propriétaire en
une seule, en silence.

## `Shed`

perturbation (cf. `Sample`) ; 0 = personne, la ride agit sur tout le
monde.

## `Sample`

── 🔴 `excludeOwner`, ET POURQUOI IL EXISTE ────────────────────────
UN CORPS NE S'ENFONCE PAS DANS SON PROPRE CREUX. Sans cette porte, la
flottabilité interroge la surface à l'aplomb du corps, y trouve le
bassin que le corps lui-même y a creusé, en déduit moins d'eau, donc
moins de poussée — et le corps descend, ce qui creuse davantage. Une
boucle de réaction positive, et rien ne l'aurait dite : le corps
aurait simplement « coulé un peu », ce qu'on aurait mis sur le compte
de la masse. Le rendu, lui, n'exclut RIEN (`excludeOwner = 0`) : le
creux doit se VOIR, c'est tout l'objet du lot.
⚠️ Conséquence assumée : un corps ne sent pas non plus SA PROPRE
trace. Pour ce modèle c'est le comportement voulu ; le jour où deux
corps devront s'influencer, ils le feront — leurs propriétaires
diffèrent.

## `NkWaterWakeParams`

la carène elle-même ne creuse que **-0,0905 m** au centre — le sillage était
plus profond que le bateau. La cause n'est pas le noyau : c'est que deux
rides consécutives sont lâchées tous les `stepDistance` = 0,5 m alors que
leur rayon vaut R = 1,49 m, donc **six rides se recouvrent** en tout point et
leurs volumes s'additionnent. Le nombre de recouvrantes vaut 2R/stepDistance,
et diviser par lui rend au sillage un volume déplacé de l'ordre de V au lieu
de N fois V :

       volume de la ride = V * gain * stepDistance / (2 R)

Ce n'est donc PAS un facteur ajusté à l'oeil après coup : c'est le facteur
qui annule le double comptage, et il disparaît si l'on lâche les rides à
`stepDistance = 2R` (aucun recouvrement). Le témoin (p2d) mesure la borne
qui aurait dû crier dès le premier jour : le sillage ne creuse pas plus que
la carène.

