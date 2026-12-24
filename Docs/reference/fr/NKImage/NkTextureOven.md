---
classe: NkTextureOven
---
# NkTextureOven

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Le four : une image décodée (PNG, JPEG, TGA, HDR...) devient la charge utile d'un actif `.nktex`, avec des pixels
DÉJÀ dans la disposition que le GPU accepte et des mipmaps précalculées.

## Description

**Pourquoi un en-tête seul, et où il vit.** Le four est un pont entre deux modules : `NKImage` sait décoder et
réduire, `NKSerialization` sait écrire un actif. Aucun des deux ne doit dépendre de l'autre pour ça : NKSerialization
tirerait douze codecs d'image, NKImage tirerait la réflexion. Le pont est donc un en-tête seul, rangé du côté des
pixels, et c'est SON UTILISATEUR (l'outil de cuisson, le banc, l'éditeur) qui met les deux modules sur son chemin
d'inclusion. Rien n'est compilé dans `NKImage.lib` : la dépendance n'existe que chez celui qui inclut le fichier.

Une seule copie de cette logique : le banc et l'outil de production doivent éprouver le MÊME chemin. Un four écrit
deux fois diverge au premier correctif.

**Ce que le four change.** Une image à 3 canaux (RGB24) n'est pas téléversable : `NkGPUFormat` n'a aucun format RGB8,
et `NkFormatBytesPerPixel` rendrait 0. `NkTextureLibrary::LoadWithNKImage` fait d'ailleurs déjà cette conversion en
RGBA8 dense à chaque chargement. Le four la fait UNE FOIS, à la cuisson, au lieu de la refaire à chaque lancement :
c'est la raison d'être d'un format d'actif, le travail se paie au four, pas au démarrage.

**Les réglages par défaut sont ceux du moteur.** L'empreinte du cache porte quatre champs de `NkTexOvenSettings`. Si
le four pré-cuisait avec `filterMode = LINEAR` pendant que le moteur cherche sous `ANISO`, la pré-cuisson ne serait
jamais trouvée, et rien ne le signalerait : chacun chercherait un fichier que l'autre n'écrit pas. Un banc garde cet
accord (`NKRenderer_TextureAsset_Tests`, témoin « accord four/moteur ») : toucher à l'un sans l'autre le fait rougir.

**La compression AUTO (05/09/2026).** Le défaut était « aucune compression » ; Rodolf a testé et n'a rien vu, ce qui
était normal : c'est la condition où le gain mesuré était nul (1 682 ms contre 1 691). Le défaut doit être le mode qui
gagne. AUTO regarde l'image et décide, selon la mesure `NkTexBake --perte` sur les onze cartes du dépôt :

- alpha UTILE : brut (BC1 n'a pas d'alpha, il la mangerait en silence ; `awesomeface.png` est dans ce cas) ;
- carte de NORMALES : brut (écart maximal de 155 et 79 niveaux mesurés ; BC5 est fait pour elles, il n'est pas
  livré) ;
- tout le reste : BC1 (écart de 8 à 93 niveaux, PSNR de 26,8 à 46,7 dB).

`NKTEXFMT_UNKNOWN` veut dire « brut, je l'ai choisi » : c'est ce que pose `NK_TEX_FORMAT=raw`. Chaque niveau de
mipmap est compressé séparément : un niveau n'est pas un morceau du précédent, c'est une image à lui.

**Reconnaître une carte de normales par son contenu.** Pas par son NOM : « nrm », « _n », « Normal », « bump » sont
des conventions d'artiste, et rien n'oblige personne à les suivre. Le contenu ne ment pas : une normale tangentielle
encode (x, y, z) avec z > 0, donc B proche de 255 partout et R, G autour de 128. Une texture de couleur n'a aucune
raison d'avoir cette forme. Les deux conditions comptent ENSEMBLE : un ciel bleu a du bleu haut mais pas de R, G
centrés ; une photo grise a des R, G centrés mais pas de bleu haut.

Pourquoi ça compte (mesure du 05/09/2026, `NkTexBake --perte`) : `backpack/normal.png` donne un PSNR de 28,99 dB et un
écart maximal de 155 sur 255, `rusted_iron/normal` 31,10 dB et 79, contre 37,9 dB et 93 pour un albedo, 40,3 dB et 41
pour une occlusion. BC1 interpole sur UN axe de couleur ; les normales varient sur trois axes indépendants, et un écart
de 155 niveaux est une direction franchement fausse : ça se voit sur l'éclairage, pas sur les pixels.

L'image est échantillonnée sur une grille (environ 4 096 pixels pour une grande image) : lire une 4K entière pour une
statistique ne changerait pas la réponse et coûterait 67 Mo de parcours.

**Les fils.** Toutes les fonctions sont statiques. `LastDecision()` est une chaîne statique partagée, réécrite par
chaque `Bake` : deux cuissons simultanées dans deux fils se marchent dessus sur ce texte.

## Membres

### `Bake`

1. Convertit l'image vers un format téléversable (`UploadableFormat`), puis trouve son code GPU (`CodeFormat`).
2. Construit la chaîne de mipmaps par `NkImage::ReduceHalf` si `generateMips` est vrai.
3. Résout AUTO, vérifie que la compression demandée est livrée (`CompressionRejectReason`), compresse chaque niveau.
4. Assemble les niveaux et encode la charge utile par `NkTexturePayload::Encode`.

### `LastDecision`

La phrase que le dernier `Bake` a retenue : la raison du choix en mode AUTO, sinon « brut demande » ou
« compression demandee ». Une décision automatique qu'on ne voit pas est une décision qu'on ne peut pas contredire.
