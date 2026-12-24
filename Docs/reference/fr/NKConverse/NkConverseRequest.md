---
classe: NkConverseRequest
---
# NkConverseRequest

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Membres

### `request`

⚠️ LA DEMANDE, RAPPELEE EN DERNIER -- mesure du 20/09.

Elle vivait en tete de `prompt`. Sur un document de 42 noeuds, le
bloc `--- document courant ---` occupait 84 % de l'invite, et le
modele repondait au DOCUMENT au lieu de la demande : il en
publiait une analyse (« vous avez un noeud principal (28) qui est
un Graphique... »). La phrase de Rodolf, 3 courses sur 3 :
acceptee a document vide, REFUSEE sur son document.

Le pari, et il se mesure : *le modele repond a ce qui est le plus
pres du point de generation.* Elle est donc DEPLACEE, pas
dupliquee -- la repeter ferait deux endroits a tenir d'accord.

Vide -> rien n'est ajoute, et l'invite est exactement celle
d'avant : les appelants qui mettent tout dans `prompt` (la
conversation) ne changent pas de comportement.
