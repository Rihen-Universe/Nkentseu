---
classe: NkVfxProducer
---
# NkVfxProducer

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Joue un effet `.nkvfx` sans hôte : des pas fixes de 1/60 s, une mémoire fournie par l'appelant, des particules en sortie.

## Description

`NkVfxProducer` reçoit un [[NkVfxSystem]] et une mémoire de [[NkVfxParticle]], puis avance par pas fixes de
`NK_VFX_STEP` (1/60 s). Ni ECS, ni scène, ni GPU : l'hôte lit `Particles()` et les dessine comme il veut.

À chaque pas, il fait naître les particules (la rafale au premier pas, puis le débit), les fait bouger sous la gravité
et le frein, applique les courbes sur la vie ([[NkVfxCurve]], [[NkVfxGradient]]), choisit l'image de la planche
([[NkVfxModuleFlipbook]]), puis retire les mortes. Les sous-émetteurs ([[NkVfxModuleSubEmitter]]) font naître, à la
naissance ou à la mort d'une particule, `count` particules d'un autre émetteur à sa position (à sa mort : sa dernière
position), avec `inheritVelocity` fois sa vitesse en plus de la leur, si le tirage de `chance` le veut. Les chaînes
(une étincelle qui meurt en éclats qui meurent en fumée) se déroulent dans le même pas ; le format refuse les cycles.

**Déterministe au bit.** Même description, mêmes octets ; avancer par 1, 2 ou 3 pas à la fois rend les mêmes octets au
même nombre de pas. Chaque particule tire tout (vie, zone, angle, vitesse, image) d'un hachage de la graine du système,
de celle de son émetteur et de son indice de naissance. Un plafond qui mord COMPTE la naissance refusée et ne décale
pas les particules suivantes ; un enfant tire de l'indice de son parent.

**Plafonné et compté.** Trois plafonds : `maxParticles` de l'émetteur, `min(cap, capacité)` du système, et
`NK_VFX_EVENTS_MAX` sous-naissances en attente par pas. Chaque refus a son compteur dans [[NkVfxProducerStats]].

**Le temps.** `Advance(dt)` fait au plus `NK_VFX_STEPS_PER_CALL_MAX` pas par appel ; au-delà, le retard est jeté et
compté (`droppedSteps`), comme celui de la physique. Le reste d'un pas attend l'appel suivant.

Repère : y vers le haut ; `gravity` > 0 tire vers le bas, `drag` en 1/s. Banc : `tests/test_producer.cpp` (critères
P1 à P6).

## Membres

### `Start`

L'effet est gardé par adresse : il doit vivre tant que le producteur avance. Un nouvel appel repart de zéro (aucune
particule, bilan remis à zéro).

### `Advance`

Pour une image à 60 Hz, `Advance(NK_VFX_STEP)` fait exactement un pas : une tolérance d'un millionième de pas évite
qu'un arrondi en perde un.
