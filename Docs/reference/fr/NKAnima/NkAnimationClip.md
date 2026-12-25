---
classe: NkAnimationClip
---
# NkAnimationClip

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un clip : toutes les pistes d'une animation complète. Il porte des courbes ; NkAnimationPlayer, les arbres de mélange
et la machine à états les échantillonnent, et le consommateur applique le résultat.

## Description

**Les pistes.** Une piste (`NkAnimationTrack<T>`) garde des clés triées par temps ; chaque clé porte la courbe qui la
relie à la suivante (`NkInterpMode`). Hors de l'étendue des clés, la piste rend la première ou la dernière valeur. Le
clip réunit des pistes fixes, pour le rendu 3D (os, formes, UV et sprites, matériau, transformation, caméra, lumière,
post-traitement), et des pistes nommées.

**Les os.** `boneTracks` a une piste de matrices par os. Par défaut, ce sont des matrices de peau, prêtes à être
envoyées au rendu. En mode local (`skeletalLocal`), ce sont des matrices relatives au parent : le lecteur fait alors la
FK puis applique l'inverseBind (`ApplyFKSkinning`). Le mode local interpole juste les rotations et permet d'éditer et
de recibler une pose ; il demande le squelette du clip (`jointParent`, `jointTopo`, `jointInverseBind`).

**Les pistes de propriétés.** Une piste de propriété anime une propriété nommée d'un objet : `target` est le chemin de
l'objet (vide : l'objet animé lui-même ; « Bras/Main » : un descendant), `property` son nom « Composant.champ ». La
valeur tient dans un `NkVec4f` ; le genre (`NkPropertyKind`) dit comment la lire. Les genres « par paliers »
(booléen, entier, énumération, référence) posent leurs clés en `Step` : la valeur saute d'une image à l'autre. Ajouter
une propriété ne touche pas ce code : c'est une piste de plus, nommée. NKAnima ne sait pas ce qu'est un composant ; le
consommateur lit `NkPropertyTrack::Evaluate` et écrit sa propriété. Sur un segment `Cubic`, cette fonction trace une
vraie courbe (Hermite sur les pentes des deux clés, réglées par `NkTangentMode`) ; `curve.Evaluate` la trace en
droite, comme toute autre piste.

**Les pistes de clips.** `clipTracks` fait du clip une séquence : d'autres clips y sont posés (`NkClipStrip`), se
chevauchent et se fondent. Elles sont évaluées par `NkEvaluateStrips` (Blend/NkAnimMix.h), qui les mélange à la pose
des pistes du clip. Le calcul du poids et du temps local est celui de la frise de l'éditeur.

## Le fichier .nkanim

Un format binaire compact et versionné (en-tête `NKAN` puis les pistes), sans analyse de texte au chargement. Un clip
sans pistes de propriétés ni de clips s'écrit en v2, octet pour octet comme avant ; sinon en v4, le corps v2 suivi de
sections (`PROP`, `CLPS`). `LoadBinary` refuse en le nommant un fichier d'une autre nature : un contrôleur
`.nkanimctl`, ou un `.nkanim` v3 qui est une machine à états. L'import glTF n'est pas ici : il vit du côté qui connaît
le format (`NKRenderer/Mesh/NkGLTFAnimBake.h`).

## Les fabriques

`MakeSpinClip`, `MakeLightPulse`, `MakeColorFade`, `MakeCameraShake` et `MakeProceduralWalk` rendent un clip neuf,
alloué par `memory::NkGetDefaultAllocator()` : l'appelant le libère par `Delete` du même allocateur. Exemple compilé :
`Docs/exemples/Runtime/NKAnima/marche.cpp`.

## Fil d'exécution et mémoire

Le clip est en lecture seule pendant la lecture. Il n'est pas synchronisé : il se modifie depuis un seul fil, quand
aucun lecteur ne l'échantillonne. Les pointeurs et références rendus par `FindPropertyTrack` et `AddPropertyTrack`
restent valables jusqu'au prochain ajout de piste.
