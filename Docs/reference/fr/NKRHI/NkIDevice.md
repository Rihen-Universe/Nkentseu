---
classe: NkIDevice
---
# NkIDevice

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Le périphérique GPU vu par le moteur : il crée les ressources (tampons, textures, nuanceurs, pipelines, passes),
les tampons de commandes, soumet le travail et rythme les images.

## Description

`NkIDevice` est une interface : chaque dorsal l'implémente (OpenGL, Vulkan, DirectX 11, DirectX 12, Metal et le
dorsal logiciel, qui dessine au processeur). Tu ne crées jamais un dorsal à la main : tu demandes un périphérique à
[[NkDeviceFactory]], tu t'en sers, puis tu le rends par `NkDeviceFactory::Destroy`.

Chaque ressource est désignée par une poignée (`NkBufferHandle`, `NkTextureHandle`, `NkPipelineHandle`...) : un
identifiant de 64 bits, pas un pointeur. Une poignée nulle veut dire « échec » ou « rien ». Chaque `Create...` a son
`Destroy...`, qui remet la poignée reçue à zéro : une poignée détruite ne se réutilise pas.

Le travail suit toujours le même chemin. Un [[NkICommandBuffer]] enregistre les commandes (`Begin`, passes, tracés,
copies, `End`), puis `Submit` le confie au GPU. `WaitIdle` attend la fin de tout le travail soumis ; il coûte cher et
sert aux fermetures et aux relectures, pas à chaque image.

Pour une fenêtre, la boucle tient en trois appels : `BeginFrame` attend que l'emplacement de l'image dans l'anneau
soit libre et acquiert l'image de la chaîne d'échange ; `SubmitAndPresent` soumet et présente ; `EndFrame` passe à
l'emplacement suivant. Si `BeginFrame` rend faux (fenêtre réduite, chaîne à recréer), ne dessine rien cette image.
`OnResize` suit la taille de la fenêtre.

Pour relire une image, crée une texture cible de rendu et un tampon de relecture, copie l'une dans l'autre par
`CopyTextureToBuffer`, soumets, attends, puis lis le tampon par `ReadBuffer` : c'est ce que fait l'exemple
« premier rendu logiciel » de ce module, sans fenêtre.

Le fil d'exécution dépend du dorsal. L'en-tête annonce des créations et destructions protégées par un verrou ; le
dorsal OpenGL, lui, exige que tout se passe sur le fil qui porte le contexte GL.

## Membres

### `BeginFrame`

Commence une image : attend que son emplacement dans l'anneau soit libre et acquiert l'image de la chaîne d'échange.
Rend faux quand l'image ne peut pas être rendue ; dans ce cas, n'enregistre rien et réessaie à l'image suivante.

### `WaitIdle`

Attend que le GPU ait fini tout le travail soumis. À réserver aux fermetures, aux rechargements et aux relectures
de test : appelé à chaque image, il supprime le recouvrement entre le processeur et le GPU.

### `ReadBuffer`

Copie le contenu d'un tampon vers la mémoire du processeur. Le tampon doit être un tampon de relecture et le travail
qui l'écrit doit être fini (après `WaitIdle` ou l'attente d'une barrière) ; sinon tu lis une valeur ancienne.
