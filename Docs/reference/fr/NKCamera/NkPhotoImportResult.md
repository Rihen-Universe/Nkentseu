---
classe: NkPhotoImportResult
---
# NkPhotoImportResult

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Le résultat d'un import de photo : la cause du refus, le format, l'image gardée, la taille d'origine, l'état du
fichier et l'EXIF gardé.

## Description

Une photo choisie par le joueur n'est pas une ressource du jeu. `NkPhotoImportMemory()` la juge dans cet ordre, et
s'arrête au premier refus, toujours nommé ([[NkPhotoError]]) :

1. le poids du fichier (`maxSourceBytes`) ; `NkPhotoImportFile()` le juge même AVANT de lire le fichier ;
2. la signature (`NkPhotoProbe()`) : un contenu inconnu est refusé quelle que soit son extension ; HEIC, AVIF et TIFF
   sont reconnus mais non décodés ;
3. les dimensions ANNONCÉES (`maxSourcePixels`), avant tout décodage : quelques octets peuvent réclamer des gigaoctets ;
4. la fin du fichier : un fichier coupé est refusé, sauf un JPEG dont la taille se lit, qui va au décodeur ;
5. le décodage : un JPEG dit combien de lignes il a lues ; abîmé, il est refusé, ou gardé si
   `NkPhotoImportOptions::damaged` le demande ;
6. la conversion en RGBA8, puis la réduction au grand côté `maxSide`.

Le redressement EXIF (`applyOrientation`, vrai par défaut) est fait par le décodeur JPEG (les huit orientations).
Par défaut, aucune donnée EXIF n'est rendue (lieu, date, appareil) ; si `stripMetadata` est faux, le bloc est gardé
dans `exif`, son orientation remise à 1, et `NkPhotoSave()` le réécrit.

`NkPhotoSave()` écrit une image NEUVE : encodage PNG (ou JPEG), puis, si `maxBytes` l'exige, qualité JPEG abaissée de
10 en 10 jusqu'à 60, puis réduction de 20 % par essai ; l'écriture passe par un fichier provisoire renommé, pour que
l'ancienne image reste entière si l'écriture échoue.

[[NkPhotoPicker]] s'appuie sur cet import : la réponse du sélecteur passe par un fichier `<nom>.choix` du dossier
privé, et la demande par `<nom>.demande`, pour survivre à la mort de l'application pendant le choix (Android peut la
tuer) ; `Recover()` retrouve la réponse au démarrage suivant.

## Membres

### `error`

La cause du refus ; `NK_PHOTO_ERROR_NONE` si l'image est acceptée. Vaut « illisible » tant que rien n'a été lu.

### `damaged`

Toujours rempli, acceptée ou refusée : vrai si le fichier est coupé ou corrompu.

### `exif`

Le bloc EXIF gardé si `stripMetadata` est faux, orientation remise à 1, à donner à `NkPhotoSave()`.
