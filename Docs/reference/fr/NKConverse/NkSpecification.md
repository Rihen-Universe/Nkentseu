---
classe: NkSpecification
---
# NkSpecification

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Membres

### `Affiner`

Demande au dorsal de reformuler l'echange en exigences numerotees.
Rend vrai seulement si AU MOINS UNE exigence a ete lue dans sa
reponse ; sinon `pourquoi` nomme le refus et `spec` N'EST PAS
TOUCHEE.

⚠️ POURQUOI « au moins une » ET PAS « la reponse est non vide » :
un modele qui repond « Bien sur ! Voici : » sans liste rendrait
une reponse non vide et une specification VIDE. Le critere porte
donc sur ce qu'on a su LIRE, pas sur ce qu'on a recu.
