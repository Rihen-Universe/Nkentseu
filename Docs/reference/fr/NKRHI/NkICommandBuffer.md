---
classe: NkICommandBuffer
---
# NkICommandBuffer

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une liste de commandes GPU qu'on enregistre d'abord, puis qu'on confie au périphérique : passes de rendu, tracés,
calculs, copies.

## Description

Tu obtiens un `NkICommandBuffer` par `CreateCommandBuffer` sur un [[NkIDevice]], et tu le rends par
`DestroyCommandBuffer`. Enregistrer ne fait encore rien sur le GPU : les commandes partent à `Submit` (ou
`SubmitAndPresent`).

Un enregistrement va de `Begin` à `End`. Entre les deux, une passe de rendu s'ouvre par `BeginRenderPass` sur un
framebuffer et se ferme par `EndRenderPass` ; les tracés se font dedans, les copies et les calculs dehors. La couleur
d'effacement de la passe se règle AVANT de l'ouvrir, par `SetClearColor`. `Reset` vide le tampon pour le réutiliser
à l'image suivante.

Aucun verrou ne protège un tampon de commandes : enregistre-le sur un seul fil à la fois. Plusieurs fils peuvent
enregistrer chacun le leur.

## Membres

### `Begin`

Ouvre l'enregistrement. Rend faux si le tampon n'est pas prêt à recevoir des commandes : n'enregistre rien dans ce
cas.

### `BeginRenderPass`

Ouvre une passe de rendu sur un framebuffer, dans le rectangle donné, et efface ses cibles selon la passe. Rend faux
si la passe ne s'ouvre pas (une ressource liée a été détruite, par exemple) : ne trace rien dans ce cas.

### `SetClearColor`

Règle la couleur d'effacement de la passe SUIVANTE, en composantes de 0 à 1. Appelée après `BeginRenderPass`, elle
ne change que la passe d'après.
