# NKFont

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref (24/12/2026)

**Rôle.** Les polices de caractères du moteur : lire une police, rasteriser ses glyphes dans une texture, mesurer un
texte. NKFont ne connaît pas la carte graphique : il rend des octets, le moteur de rendu les envoie.

- **Lire une police** (`Core/NkFontParser.h`, espace `nkfont`) : TTF (glyphes simples et composés, collections TTC),
  OTF à contours CFF, WOFF (décompressé sur place) ; tables cmap (formats 4 et 12), hmtx, kern (format 0). Le WOFF2 et
  la table GPOS ne sont pas lus.
- **L'atlas** (`NkFont.h`) : `NkFontAtlas` réunit plusieurs polices et tailles (16 au plus) dans une texture d'un octet
  par texel, en couverture ou en champ de distance signée (`sdfMode`) ; `NkFont` est une police à une taille, avec ses
  glyphes (position du quad, UV, avance), ses mesures, `CalcTextSizeX`, ses contours et leur extrusion en 3D.
- **Des polices dans le binaire** (`Embedded/NkFontEmbedded.h`) : dix polices compressées, dont Inter et
  DejaVuSansMono, qu'`NkFontEmbedded::AddToAtlas` ajoute à un atlas avec le réglage que choisit `NkFontDetector`.
- **Autour** : le cache de tailles (`NkFontSizeCache`), le verrou des tampons statiques (`NkFontLock`), la source de
  glyphes de NKImage (`NkFontGlyphSource`), l'UTF-8 (`NkFontDecodeUTF8`, `NkFontEncodeUTF8`), deux shaders GLSL.

**À savoir.** `Build()` prend `NkFontLock()` : le rasteriseur garde ses tampons dans des statiques. Les faces lues par
`Build()` vivent dans un tableau statique commun à tous les atlas : le `Build()` d'un second atlas remplace celles que
le premier donne à `GetGlyphOutlinePoints` (au 24/12/2026). Un atlas plein (16 polices) refuse la suivante sans libérer
ses octets. `NkGetFontName` est déclarée mais jamais définie. `Core/NkUtils.h` utilise encore la bibliothèque standard
et n'est appelé par personne.

**Dépendances.** `NKPlatform`, `NKCore`, `NKMemory`, `NKMath`, `NKContainers`, `NKThreading` (le verrou), `NKLogger`,
`NKFileSystem` (`AddFontFromFile` lit par `NkFile`, y compris les assets d'Android et de HarmonyOS).

**Pour aller plus loin.** Les explications : `Docs/reference/fr/NKFont/` (`NkFontConfig.md`, `NkFontAtlas.md`,
`NkFontDetector.md`, `NkFontSizeCache.md`, `NkFontScaleRenderer.md`, `NkFontEmbedded.md`). L'exemple compilé, dont la
sortie est comparée à un fichier `.attendu` : `Docs/exemples/Runtime/NKFont/premier_atlas.cpp`. Les tests :
`tests/` (suite `NKFont_Tests`). Des notes plus anciennes, non revues : `use.md` (intégration aux API graphiques) et
`ROADMAP.md`.

**Exemple** (extrait de `premier_atlas.cpp`, compilé et exécuté à chaque construction de la documentation ; ses
valeurs attendues ont aussi été recalculées à part, en relisant Inter et ses tables hors de NKFont) :

```cpp
#include "NKFont/NkFont.h"
#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Un atlas, une police : Inter, embarquée dans le binaire, à 18 pixels de l'ascendant au descendant.
	NkFontAtlas atlas;
	NkFont *inter = NkFontEmbedded::AddToAtlas(atlas, NkEmbeddedFontId::NK_EmbeddedFontId_Inter, 18.f);
	if (inter == nullptr || !atlas.Build()) {
		return 1;
	}

	// La texture à envoyer à la carte : un octet de couverture par texel.
	nkft_uint8 *pixels = nullptr;
	nkft_int32 largeur = 0, hauteur = 0;
	atlas.GetTexDataAsAlpha8(&pixels, &largeur, &hauteur);

	// Les mesures, en pixels.
	NkPrintln("glyphes : {}", inter->glyphCount);                               // 190
	NkPrintln("'A' : avance {:.2f} px", inter->GetCharAdvance('A'));            // 10.14
	NkPrintln("ligne {:.2f} px", inter->lineAdvance);                            // 18.00
	NkPrintln("« Bonjour » : {:.2f} px", inter->CalcTextSizeX("Bonjour"));     // 53.39
	return 0;
}
```
