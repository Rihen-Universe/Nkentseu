# NKImage

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref (24/12/2026)

**Rôle.** Les images en mémoire de Nkentseu, et leurs formats de fichier, écrits sans bibliothèque externe.
`NkImage` porte les pixels (formats `NK_ImagePixelFormat_*`, dont deux en virgule flottante pour le HDR) et sait les
dessiner, convertir, redimensionner, réduire de moitié, découper et copier. Les codecs lisent et écrivent PNG, JPEG,
BMP, TGA, HDR, EXR, PPM, QOI, GIF et WebP (WebP lu avec et sans pertes, par le décodeur VP8 de `Codecs/VP8`, et écrit
sans perte), lisent ICO et CUR, et rastérisent le SVG (`NkSVGCodec`, `NkSVGImage`). `NkDeflate` compresse au format zlib. `NkTextureOven` prépare
des textures pour la carte graphique (compression BC1 par `NkBlockCompress`, cache sur disque) et `NkImagePalette`
réduit une image à une palette. Les explications longues sont dans `Docs/reference/fr/NKImage/`.

**Ce qu'il faut savoir.**

- Une `NkImage` est une valeur : elle libère ses pixels toute seule. Une image invalide (`IsValid()` faux) signale
  un échec, jamais une image inventée.
- Les tampons rendus par `EncodePNG`, `EncodeJPEG` et les `Encode` des codecs sont alloués par `NkAlloc` : rends-les
  par `memory::NkFree`, jamais par `free` ou `delete[]`.
- `NkSVGImage` est une ressource du tas explicite : rends-la par `Free()`. `NkSVGCodec::Encode` n'est pas encore
  écrit (il rend `false`).
- Aucune synchronisation interne : ne partage pas un même objet entre plusieurs fils sans ton propre verrou.

**Dépendances.** `NKPlatform`, `NKCore`, `NKMemory`, `NKMath`, `NKContainers`, `NKLogger`, `NKThreading`,
`NKFileSystem`, `NKStream`.

**Exemple compilé de la documentation** : `Docs/exemples/Runtime/NKImage/premiere_image.cpp` (sa sortie est comparée à
`premiere_image.attendu`).

**Exemple** (compilé avec les drapeaux du module, lié aux bibliothèques et exécuté : code 0 ; la contre-épreuve qui
attend du vert dans le coin bleu rend 1) :

```cpp
#include "NKImage/Core/NkImage.h"
#include "NKMemory/NkAllocator.h"

using namespace nkentseu;

int main() {
    // Une image RGBA de 16 x 16, fond bleu, un carre blanc au centre.
    NkImage img = NkImage::Alloc(16, 16, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
    img.Fill(math::NkColor(0, 0, 255, 255));
    img.FillRect(4, 4, 8, 8, math::NkColor(255, 255, 255, 255));

    // Reduite de moitie : 8 x 8, le centre reste blanc.
    NkImage half = img.ReduceHalf();
    bool good = half.Width() == 8 && half.Height() == 8 && half.GetPixel(4, 4).r == 255;

    // Encodee en PNG en memoire, puis relue : le tampon se rend par memory::NkFree.
    uint8 *png = nullptr;
    usize size = 0;
    bool encoded = img.EncodePNG(png, size);
    NkImage again;
    bool reread = encoded && again.LoadFromMemory(png, size);
    memory::NkFree(png);

    return (good && reread && again.GetPixel(8, 8).g == 255 && again.GetPixel(0, 0).g == 0) ? 0 : 1;
}
```

**Suite du module.** `ROADMAP.md`, à côté.
