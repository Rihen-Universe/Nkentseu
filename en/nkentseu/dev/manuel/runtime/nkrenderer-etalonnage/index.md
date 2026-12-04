# NKRenderer: colour grading, after the render

Exposure, white balance, contrast, saturation and vibrance, lift, gamma and gain, curves and .cube tables, gathered into one law baked into a 3D table, read by the GPU (pp_tonemap) and by the final path tracer. Neutral by default, bit for bit. In NKCraft: the « Etalonnage » group of the Properties, saved with the scene.


## What it is

Grading acts **after the render**, on the finished image: it changes the look without recomputing any light. It holds
what archviz studio tools hold: exposure, white balance (temperature, tint, and per channel gains), contrast,
saturation and vibrance, lift, gamma and gain, a tone curve and one curve per channel, then a `.cube` colour table (the
Adobe and Resolve format).

Everything lives in `NKRenderer/Tools/PostProcess/NkEtalonnage.h`: the settings (`NkEtalonnage`), the law
(`NkEtalonnerCouleur`), `.cube` reading (`NkTableCubeLire`), three named presets (`neutre`, `archviz_chaude`,
`crepuscule`) and baking into a table (`NkEtalonnageCuire`).

## One law, two paths

The law applies in this order, to a linear colour taken after tone mapping:

1. exposure (the colour times 2 to the power EV);
2. white balance: temperature (red against blue), tint (green against magenta) and linear gains;
3. contrast, in logarithm around middle grey 0.18;
4. saturation around luminance (Rec. 709), and vibrance, which saturates dull colours more;
5. conversion to displayed values (sRGB), where the next settings act, as in studio tools;
6. lift, gain, then gamma, per channel;
7. the master curve, then each channel curve (monotone Hermite: a rising curve never goes down);
8. the `.cube` table, blended by its strength;
9. back to linear.

This law is **baked** into a 33 x 33 x 33 3D table. Real time reads it on the GPU, in the tone mapping pass
(`pp_tonemap`), where a table was already planned; the final path tracer reads it on the CPU, with the same
interpolation, between tone mapping and image encoding. Both paths therefore apply the same thing.

## Neutral by default, bit for bit

The default values change nothing (`EstNeutre()`), and then **nothing is applied**: no table, no pass setting. A scene
without grading renders the same image as before, bit for bit; the bench checks it on Vulkan, DX11 and OpenGL against
the reference images.

## The table on the GPU

The table is set by `NkPostProcessStack::SetColorGradingLUTReels`, in half floats (RGBA16F): an 8 bit table indexed by a
linear colour lost the shadows. The colour the table reads is linear when the display chain is sRGB, and encoded by the
configured gamma otherwise: `GammaCouleurLUT()` says which. When linear, the table is **indexed by its square root**,
close to the displayed space: nodes spread evenly between shadows and highlights, and the pass knows it from the sign of
its constant (negative `p1.w`). When already encoded, the colour is the index as it is. Baking follows the same rule
(`NkEtalonnageCuire(..., gammaCouleur, indexRacine)`).

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKRenderer) : l'étalonnage des couleurs (NkEtalonnage.h). Neutre par défaut, un
// préréglage appliqué à un gris moyen, une table .cube lue depuis un texte, puis la table cuite que lisent la carte
// (pp_tonemap) et le traceur final. Compilé et exécuté à chaque construction de la documentation ; sa sortie est
// comparée à etalonnage.attendu. Les couleurs s'écrivent en millièmes (des entiers : la même sortie partout).
#include "NKRenderer/Tools/PostProcess/NkEtalonnage.h"
#include "NKContainers/String/NkPrint.h"

namespace {
	nkentseu::int32 Milliemes(nkentseu::float32 v) {
		return (nkentseu::int32)(v * 1000.f + 0.5f);
	}
} // namespace

int main() {
	using namespace nkentseu;
	using namespace nkentseu::renderer;

	// Les valeurs par défaut ne changent rien : l'étalonnage n'est alors PAS appliqué (le rendu reste au bit).
	NkEtalonnage e;
	NkPrintln("par defaut : {}", e.EstNeutre() ? "neutre" : "actif");

	// Un préréglage nommé, appliqué à une couleur LINÉAIRE (après le rendu des tons) : un gris moyen.
	NkEtalonnagePreregle("archviz_chaude", e);
	float32 gris[3] = {0.18f, 0.18f, 0.18f};
	NkEtalonnerCouleur(e, nullptr, gris);
	NkPrintln("archviz_chaude : {} ; gris moyen 180 180 180 -> {} {} {} (milliemes, lineaire)",
			  e.EstNeutre() ? "neutre" : "actif", Milliemes(gris[0]), Milliemes(gris[1]), Milliemes(gris[2]));

	// Une table .cube (le format d'Adobe et de Resolve) : ici l'inverse des couleurs, en 2 x 2 x 2. Un texte mal formé
	// est refusé, et le message dit pourquoi.
	const char *texte = "TITLE \"inverse\"\nLUT_3D_SIZE 2\n"
						"1 1 1\n0 1 1\n1 0 1\n0 0 1\n1 1 0\n0 1 0\n1 0 0\n0 0 0\n";
	usize n = 0;
	while (texte[n])
		++n;
	NkTableCube cube;
	char erreur[96] = {0};
	const bool lue = NkTableCubeLire(texte, n, cube, erreur, sizeof(erreur));
	NkPrintln("table .cube : {} (taille {})", lue ? "lue" : erreur, (int32)cube.taille);
	NkEtalonnage avecTable;
	avecTable.lutForce = 1.f; // la table entière
	float32 blanc[3] = {1.f, 1.f, 1.f};
	NkEtalonnerCouleur(avecTable, &cube, blanc);
	NkPrintln("blanc par la table inverse -> {} {} {}", Milliemes(blanc[0]), Milliemes(blanc[1]), Milliemes(blanc[2]));
	const bool refusee = !NkTableCubeLire("LUT_3D_SIZE 2\n0 0 0\n", 20, cube, erreur, sizeof(erreur));
	NkPrintln("table tronquee : {}", refusee ? "refusee" : "acceptee");

	// La table cuite (33 x 33 x 33) : celle que NKCraft pose dans pp_tonemap et dans le traceur final. Indexée par la
	// racine carrée de la couleur (plus de noeuds dans les ombres), elle rend la même couleur que le calcul direct, à
	// l'interpolation près.
	NkVector<float32> table;
	const uint32 t = kNkEtalonnageTaille;
	table.Resize((usize)t * t * t * 4u);
	NkEtalonnageCuire(e, nullptr, t, table.Data(), 1.f, true);
	float32 parTable[3] = {0.18f, 0.18f, 0.18f};
	NkEtalonnageLireTable(table.Data(), t, parTable, true);
	NkPrintln("par la table : {} {} {} (milliemes)", Milliemes(parTable[0]), Milliemes(parTable[1]),
			  Milliemes(parTable[2]));
	return 0;
}
```

Sortie :

```text
par defaut : neutre
archviz_chaude : actif ; gris moyen 180 180 180 -> 203 180 158 (milliemes, lineaire)
table .cube : lue (taille 2)
blanc par la table inverse -> 0 0 0
table tronquee : refusee
par la table : 204 180 159 (milliemes)
```


## In NKCraft

The **« Etalonnage »** group of the scene Properties, below « Reflets d'écran »: a preset, exposure, temperature, tint,
contrast, saturation, vibrance, lift, gamma and gain (a master slider that moves the three channels together, so a
preset's tint stays), the curve (shadows, midtones, highlights), a `.cube` table chosen among the project's (« Actualiser »
rereads the folder) with its strength, and the vignette. Depth haze is the « Brouillard » group.

Grading is saved with the scene (the `etalonnage` object of the render settings), and only when it is not neutral: a
neutral scene keeps the file it had. The `.cube` table is written as a path relative to the project; missing on opening,
the rest of the grading applies and the console says why. It composes with the clay settings (their gains become linear
balance gains).

The clay gains and the finishing warmth (`fin_etalonnage`) have two tables, and the choice is not made yet. By default,
the old one: an 8-bit 16 x 16 x 16 table that applies the gains in sRGB light. With the variable `NK_ARGILE_CHAINE=1`,
the new one: the grading table (RGBA16F, 33 x 33 x 33), which applies the gains in the light of the chain, the one the
tone mapping pass reads (a 2.2 power). We first believed the old table decoded the colour twice; measurement refuted it
on Vulkan, DX11, OpenGL and DX12. Both tables give the same warmth on the four backends and differ by 3 levels out of
255 at most. The old one stays the default so that existing renders do not change; `NK_ARGILE_MUTATION=1` forces it too.

For benches, the `NK_ETALONNAGE` variable wins over the scene: `identite` sets a table that changes nothing (to measure
the table itself), a preset name sets that preset.

## Grain and sharpening

Two settings of the same "Etalonnage" group, from 0 to 1, off by default (the render then stays bit-exact), saved with
the scene (keys `grain` and `nettete` of the "etalonnage" object).

- **Grain** (`NkPostConfig::filmGrain` and `filmGrainStr`): after the colour table, each pixel is multiplied by
  `1 + 0.25 × strength × n × (1 - l)`, where `n` is a fixed per-pixel noise, triangular in ]-1, 1[ (two draws of Dave
  Hoskins' sine-free hash), and `l` the luminance. There is less grain in the highlights, and black stays black. The
  same law runs on the CPU (`NkGrainFilm`) for the final path tracer image. The grain is fixed: it does not change from
  one frame to the next (a capture stays reproducible).
- **Sharpening** (`NkPostConfig::nettete`): the law of E1's output sharpening (contrast-adaptive, like AMD's CAS: a
  negative lobe on the four neighbours, weaker near black and white, and the result clamped to the neighbourhood's
  minimum and maximum, so no halo and no ringing), applied in the tone mapping pass right after ACES. It does not run
  under local exposure, and the final path tracer image does not get it.

```cpp fragment
renderer::NkPostConfig pp = renderer->GetConfig().postProcess;
pp.filmGrain = true;
pp.filmGrainStr = 0.3f; // grain
pp.nettete = 0.5f;      // sharpening
renderer->SetPostConfig(pp);
```

For benches, `NK_GRAIN` and `NK_NETTETE` (0 to 1) win over the scene in NKCraft.
