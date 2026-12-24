---
classe: NkBlockCompress
---
# NkBlockCompress

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

La compression par blocs BC1, écrite dans la maison : un bloc de 4 × 4 pixels tient dans 8 octets. Avec elle, l'actif
texture devient plus rapide à charger qu'un PNG.

## Description

**Pourquoi ce fichier existe, et ce qu'il vaut.** Mesure du 05/09/2026 sur `renderdemo --demo=20`, vraie carte
graphique : un actif texture BRUT (pixels et mipmaps) supprime bien les 1 965 ms de décodage PNG... et les remplace par
1 929 ms de LECTURE DISQUE, parce qu'il lit 538 Mo là où les PNG en font 58. Gain net : zéro. La compression par blocs
n'est donc pas un palier optionnel du format d'actif : c'est ce qui le rend payant.

BC1 code 16 pixels dans 8 octets, un demi-octet par pixel, soit 8 fois moins qu'un RGBA8. Les 538 Mo tombent à 67 Mo,
sous les 58 Mo de PNG : la lecture devient plus courte ET le décodage reste supprimé. La mémoire de la carte suit.

**Ce que cet encodeur est, et ce qu'il n'est pas.** C'est un encodeur BC1 par boîte englobante avec retrait, la
méthode classique et courte. Il n'est PAS de qualité de production : un encodeur sérieux (ISPC Texture Compressor,
NVTT) essaie plusieurs axes et plusieurs partitions, et gagne 1 à 3 dB de PSNR. Il est ici pour prouver la chaîne de
bout en bout avec du code de la maison, et il est mesuré comme tel (le banc cite le PSNR, il ne le suppose pas). BC7
est nommé, pas fait : il a huit modes de partitionnement et c'est un lot à lui seul.

**BC1 est avec perte et n'a pas d'alpha.** Il ne convient pas à une carte de normales (les artefacts de bloc s'y
voient comme des facettes) ni à une texture dont l'alpha est utile. `NkTextureOven` le sait : en mode AUTO, il laisse
ces images brutes.

**La disposition d'un bloc.** Deux couleurs RGB565 (2 octets chacune, octet faible d'abord), puis 16 indices de 2 bits
qui choisissent, pour chaque pixel, l'une des quatre couleurs de la palette du bloc : les deux extrémités et deux
couleurs intermédiaires. Références : Microsoft, « BC1 Format » (Direct3D 11 Block Compression), et la spécification
`EXT_texture_compression_s3tc` d'OpenGL, qui décrivent la même disposition.

**Une déquantification exacte.** Le décodeur recopie les bits de poids fort dans les bits de poids faible (5 vers 8
bits, 6 vers 8 bits), comme le matériel. Une simple multiplication par 8 donnerait 248 au lieu de 255 pour le blanc,
et tout le banc mesurerait cette erreur-là au lieu de la compression.

**Les fils.** Fonctions statiques sans état : plusieurs fils peuvent compresser en même temps, chacun avec ses
tampons.

## Membres

### `PSNR`

À lire avec `MaxDifference` : le PSNR est une moyenne, il peut rester bon alors qu'un pixel est très faux. Mesures de
référence du dépôt (`NkTexBake --perte`) : de 26,8 à 46,7 dB pour les cartes de couleur, 28,99 dB et un écart de 155
niveaux pour une carte de normales.
