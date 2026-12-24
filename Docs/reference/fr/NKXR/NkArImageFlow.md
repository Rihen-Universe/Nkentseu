---
classe: NkArImageFlow
---
# NkArImageFlow

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

La rotation de la caméra estimée par l'image, quand aucun marqueur n'est visible et que l'appareil n'a pas de capteurs.

## Description

Mesurer le MOUVEMENT DE LA CAMÉRA à partir de l'image seule, quand plus aucun marqueur n'est visible.

### Pourquoi ce fichier existe

Sans marqueur en vue, la carte du monde garde la dernière pose connue de la caméra. Tant que la caméra ne bouge pas, c'est juste. Dès qu'elle tourne, c'est faux, et cela se voit immédiatement : l'objet virtuel reste collé à l'écran au lieu de sortir du champ. Défaut constaté à l'essai, et il ruine l'illusion plus sûrement qu'une erreur de quelques centimètres. Or l'image, elle, sait que la caméra a bougé : tout son contenu glisse. Il suffit de mesurer ce glissement.

### Le principe, et ses limites, dites franchement

On suit quelques dizaines de points saillants d'une image à l'autre, puis on ajuste le seul modèle honnête à notre portée : une ROTATION pure de la caméra (lacet, tangage, roulis). C'est exact quand la caméra pivote, ce qui est le geste le plus courant et celui qui trahit le plus le défaut. Une TRANSLATION, elle, n'est pas mesurable ainsi : deux points à des profondeurs différentes ne glissent pas de la même quantité (parallaxe), et démêler cela exige de connaître la profondeur, c'est le métier du SLAM, que nous n'avons pas. Traduction pratique : tourner sur soi est suivi, marcher ne l'est pas. Le résultat porte donc son propre indice de confiance, à afficher plutôt qu'à masquer.

Ce que ce module n'est PAS : un suivi visuel complet. Il ne construit pas de carte, ne se ferme pas en boucle, et dérive lentement, chaque estimation s'ajoute à la précédente. Il COMBLE le trou entre deux marqueurs ; il ne le remplace pas.
