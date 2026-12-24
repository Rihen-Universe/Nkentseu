---
classe: NkDbvh
---
# NkDbvh

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un arbre binaire de boîtes englobantes qui trouve vite quelles feuilles une boîte ou un rayon touche, et qui suit des
objets qui bougent sans tout reconstruire.

## Description

`NkDbvh` sert de phase large PERSISTANTE à [[NkWorld]] : chaque corps y a une feuille, insérée une fois, mise à jour
quand il bouge, retirée quand il disparaît. Les requêtes (`Query` pour une boîte, `RayCast` pour un rayon) descendent
l'arbre et ne visitent que les branches dont la boîte est touchée : de l'ordre de log n nœuds au lieu de n.

Chaque feuille garde sa boîte GROSSIE d'une marge (0,1 par défaut, donnée au constructeur). `Update` ne réinsère la
feuille que si la nouvelle boîte serrée sort de la boîte grossie : un objet qui tremble ou glisse un peu ne coûte
presque rien. Les requêtes rendent donc un sur-ensemble : le test exact reste à faire sur chaque candidat.

L'arbre est fait d'indices dans un `NkVector` de nœuds, avec une liste de nœuds libres : aucun pointeur brut, et le
mandataire (« proxy ») rendu par `Insert` reste valable jusqu'à `Remove` ou `Clear`. Il se rééquilibre par rotations,
à la façon de `b2DynamicTree` de Box2D. Aucune méthode n'est protégée contre l'accès de plusieurs fils d'exécution.

## Membres

### `Update`

Rend `true` quand la feuille a été réinsérée. Un appelant qui tient des paires en cache peut s'en servir pour savoir
quels corps ont vraiment changé de place dans l'arbre.
