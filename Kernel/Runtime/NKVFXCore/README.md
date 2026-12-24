# NKVFXCore - Le cœur des effets de particules, sans hôte

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## En bref (24/12/2026)

**Rôle.** La description d'un effet de particules (le format texte `.nkvfx`) et tout ce qui se calcule sans hôte :
le producteur qui joue l'effet par pas fixes, les courbes sur la vie, les images animées, l'aperçu de la carte dans le
navigateur de contenu, et trois calculs purs (lumière émise regroupée, distorsion de chaleur, ruban). Ni scène, ni ECS,
ni GPU : Unkeny, Noge, NkAnimaEditor, NKScena, NKCraft et NKVFX lisent le même effet et le dessinent à leur façon.

**Dépendances.** `NKPlatform`, `NKCore`, `NKMath` (déclarées dans `NKVFXCore.jenga` par `nkentseudependson`). Rien de
graphique ni d'animation : le banc `tests/no_cycle_graph.py` vérifie que NKVFXCore ne dépend de rien qui dépende de
lui. Construction par Jenga depuis la racine.

**Exemple** (compilé avec les drapeaux du module : aucun diagnostic ; exécuté : code 0 ; avec la lecture rendue
laxiste par `NK_WS_MUTATION=vfx-format-laxiste`, la faute n'est plus refusée : code 1) :

```cpp
#include "NKVFXCore/NkVfxFormat.h"
#include "NKVFXCore/NkVfxPreview.h"
#include "NKVFXCore/NkVfxProducer.h"

using namespace nkentseu;
using namespace nkentseu::vfx;

int main() {
    // Un effet neuf, écrit en texte .nkvfx puis relu.
    NkVfxSystem effet;
    NkVfxNewEffect(effet);
    static char texte[8192];
    const uint32 taille = NkVfxWriteText(effet, texte, sizeof(texte));
    NkVfxSystem relu;
    const bool lu = NkVfxReadText(texte, taille, relu);

    // Une clé mal tapée (« plafon ») est refusée, avec sa ligne.
    const char faute[] = "nkvfx 2\nsysteme plafon=64\n";
    NkVfxSystem refuse;
    NkVfxFormatError erreur;
    const bool refusee = !NkVfxReadText(faute, sizeof(faute) - 1u, refuse, &erreur) && erreur.line == 2u;

    // Une seconde de jeu à 60 images par seconde.
    static NkVfxParticle memoire[256];
    NkVfxProducer producteur;
    producteur.Start(relu, memoire, 256u);
    for (uint32 image = 0u; image < 60u; ++image) {
        producteur.Advance(NK_VFX_STEP);
    }

    return (lu && refusee && producteur.Stats().steps == 60u && producteur.Count() > 0u) ? 0 : 1;
}
```

Un exemple plus complet, dont la sortie est vérifiée à chaque construction de la documentation :
`Docs/exemples/Runtime/NKVFXCore/producteur_etincelles.cpp`.

## Les fichiers

| En-tête | Ce qu'il donne |
| --- | --- |
| `NkVfxFormat.h` | `NkVfxSystem`, `NkVfxEmitter`, les modules, la lecture et l'écriture du texte `.nkvfx` |
| `NkVfxProducer.h` | `NkVfxProducer` : les particules, par pas fixes de 1/60 s, dans une mémoire fournie |
| `NkVfxCurve.h` | `NkVfxCurve`, `NkVfxGradient` : les courbes et le dégradé sur la vie d'une particule |
| `NkVfxFlipbook.h` | `NkVfxModuleFlipbook` : l'image d'une planche qu'une particule montre à son âge |
| `NkVfxPreview.h` | `NkVfxSnapshot`, `NkVfxDescribe`, `NkVfxNewEffect` : l'aperçu et le résumé d'un effet |
| `NkVfxKernel2D.h` | `NkVfxGroupEmissions`, `NkVfxDistortionOffset`, `NkVfxBuildRibbon` : les trois calculs purs |

Les préréglages (`presets/*.nkvfx` : étincelles, explosion, feu, fumée, neige, pluie, poussière) sont des textes
`.nkvfx` lus par les hôtes. Les mots du texte restent en français, quels que soient les noms du code.

## Bancs et documentation

`NKVFXCore_Tests` (`tests/`) : 38 tests, critères A (aperçu), C (courbes), F (format), I (images), N (noyau) et P
(producteur) ; des mutations (`NK_WS_MUTATION`) cassent exprès un calcul pour prouver qu'un critère le voit. La référence longue de chaque type est
dans `Docs/reference/fr/NKVFXCore/`, l'anglais des descriptions dans `Docs/traductions/en/NKVFXCore.json`.
