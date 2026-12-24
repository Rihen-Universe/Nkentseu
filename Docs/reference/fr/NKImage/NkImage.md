---
classe: NkImage
---
# NkImage

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une image en mémoire CPU : on la charge, on la transforme, on dessine dedans, on la sauvegarde. Elle possède ses
pixels et les libère toute seule à la fin de sa portée, comme n'importe quelle variable locale.

## Description

**Un type valeur.** Une image se déclare, se remplit et libère ses pixels toute seule. Il n'existe pas d'API « tas » :
aucune méthode ne rend un `NkImage *`, et `Free()` n'existe plus. Ne réintroduis pas de `NkImage *` possédé : c'est la
forme qui a produit 120 sites divergents et deux plantages `c0000374` en production, parce que `Free()` faisait
`nkFree(this)` et que rien ne distinguait une instance du tas d'une instance valeur (historique : `DETTE_LISIBILITE.md`,
chantier 12).

**Deux familles de méthodes.**

1. Les *fabriques* rendent une nouvelle image PAR VALEUR ; le déplacement transfère le tampon, aucun pixel n'est copié.
   - `NkImage::Alloc(...)` : image aux pixels à zéro, fabrique de bas niveau des codecs ;
   - `NkImage::Wrap(...)` : vue sur un tampon externe, qui ne le possède pas ;
   - `NkImage::Create(...)` (statique) : image remplie d'une couleur ;
   - `NkImage::ConvertToTexture(...)` : passage d'une image HDR à une image 8 bits (tone mapping) ;
   - `img.Convert(fmt)`, `img.Resize(...)`, `img.Crop(...)`, `img.Copy()`, `img.CopyAs(fmt)`, `img.ReduceHalf()` :
     transforment sans toucher à la source.

   En cas d'échec, l'image rendue est INVALIDE : on teste `IsValid()`, il n'y a pas de `nullptr`. La source n'est
   jamais modifiée, même en cas d'échec.

2. Les méthodes *d'instance* travaillent sur `*this` et rendent `bool` :
   - `img.Create(...)` : crée ou réinitialise l'image ;
   - `img.Load(path)` : charge un fichier ;
   - `img.LoadFromMemory(...)` : charge depuis un tampon mémoire ;
   - `img.Copy(src, x, y, area, clip)` : copie une région de `src` dans l'image ;
   - `img.CopyTo(dst)` : copie l'image dans une autre image déjà créée.

   Elles libèrent l'ancien tampon avant de remplir `*this`.

**La mémoire.** Les pixels sont libérés par le destructeur, ou par `Unload()` qui vide l'image en la laissant
réutilisable. Rien d'autre n'est à libérer à la main, SAUF les tampons encodés (`EncodePNG`, `EncodeJPEG`,
`SaveToMemory`...) : ce sont des `uint8 *` alloués par NKMemory, à rendre avec `nkentseu::memory::NkFree(ptr)`.
N'utilise jamais `free` ni `delete[]` dessus : l'allocateur de NKMemory n'est pas celui de la bibliothèque C, et le
mélange corrompt le tas (plantage `c0000374` sous Windows).

**La disposition des pixels.** Les lignes se suivent de haut en bas. Le pas entre deux lignes (`Stride()`) est aligné
sur 4 octets pour une image allouée par NKImage : `stride = (largeur × octets par pixel + 3) & ~3`. Une vue `Wrap()`
garde le pas qu'on lui donne. Accède toujours à une ligne par `RowPtr(y)`, jamais par `Pixels() + y × largeur`.

**Les fils.** Une image n'a aucune synchronisation interne : ne la partage pas entre fils sans ton propre verrou. Deux
images différentes se traitent sans risque dans deux fils différents.

L'exemple compilé `Docs/exemples/Runtime/NKImage/premiere_image.cpp` crée une image, dessine dedans, la réduit et
l'encode en PNG en mémoire.

## Membres

### `Load`

Le format est reconnu par les premiers octets du fichier (`DetectFormat`), pas par l'extension. `desiredChannels`
vaut 0 pour garder les canaux du fichier, ou 1 à 4 pour forcer la conversion.

### `Save`

Le format est choisi par l'extension du chemin : png, jpg ou jpeg, bmp, tga, ppm ou pgm, hdr, exr, qoi, gif, webp.
Une autre extension rend faux sans rien écrire. Le WebP est toujours écrit sans perte.

### `ReduceHalf`

Le niveau de mipmap suivant : chaque pixel est la moyenne d'un bloc 2 × 2, et pas l'interpolation bilinéaire de
`Resize(w / 2, h / 2)`. C'est aussi ce que calcule la carte graphique quand elle génère la chaîne elle-même.

### `BlitRegion`

Copie une région vers une autre, en l'étirant si les tailles diffèrent. Les deux images doivent avoir le même format
de pixel ; les régions sont découpées aux bornes de leurs images, et une région vide après découpe n'est pas une
erreur.
