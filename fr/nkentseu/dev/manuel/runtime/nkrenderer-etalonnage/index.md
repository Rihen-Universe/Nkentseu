# NKRenderer : l'étalonnage des couleurs, après le rendu

Exposition, balance des blancs, contraste, saturation et vibrance, relevé, gamma et gain, courbes et tables .cube, réunis en une seule loi cuite dans une table 3D, lue par la carte (pp_tonemap) et par le traceur final. Neutre par défaut, au bit près. Dans NKCraft : le groupe « Etalonnage » des Propriétés, enregistré avec la scène.


## Ce que c'est

L'étalonnage agit **après le rendu**, sur l'image finie : il change l'aspect sans rien recalculer de la lumière. On y
règle ce que règlent les outils des studios d'archviz : l'exposition, la balance des blancs (température, teinte, et des
gains par canal), le contraste, la saturation et la vibrance, le relevé, le gamma et le gain (lift, gamma, gain), une
courbe de tons et une courbe par canal, puis une table de couleurs `.cube` (le format d'Adobe et de Resolve).

Tout vit dans `NKRenderer/Tools/PostProcess/NkEtalonnage.h` : les réglages (`NkEtalonnage`), la loi
(`NkEtalonnerCouleur`), la lecture des fichiers `.cube` (`NkTableCubeLire`), trois préréglages nommés (`neutre`,
`archviz_chaude`, `crepuscule`) et la cuisson en table (`NkEtalonnageCuire`).

## Une seule loi, deux chemins

La loi s'applique dans cet ordre, à une couleur linéaire prise après le rendu des tons :

1. l'exposition (la couleur multipliée par 2 puissance EV) ;
2. la balance des blancs : la température (rouge contre bleu), la teinte (vert contre magenta) et les gains linéaires ;
3. le contraste, en logarithme autour du gris moyen 0,18 ;
4. la saturation autour de la luminance (Rec. 709), et la vibrance, qui sature davantage les couleurs ternes ;
5. le passage aux valeurs affichées (sRGB), où agissent les réglages suivants, comme dans les outils des studios ;
6. le relevé, le gain, puis le gamma, par canal ;
7. la courbe maîtresse, puis celle de chaque canal (Hermite monotone : une courbe qui monte ne redescend jamais) ;
8. la table `.cube`, mélangée par sa force ;
9. le retour au linéaire.

Cette loi est **cuite** dans une table 3D de 33 x 33 x 33. Le temps réel la lit sur la carte, dans la passe du rendu des
tons (`pp_tonemap`), là où une table était déjà prévue ; le traceur final la lit sur le processeur, avec la même
interpolation, entre le rendu des tons et l'encodage de l'image. Les deux chemins appliquent donc la même chose.

## Neutre par défaut, au bit près

Les valeurs par défaut ne changent rien (`EstNeutre()`), et dans ce cas **rien n'est appliqué** : ni table, ni réglage
de la passe. Une scène sans étalonnage rend la même image qu'avant, au bit près ; le banc le vérifie sur Vulkan, DX11 et
OpenGL contre les images de référence.

## La table sur la carte

La table est posée par `NkPostProcessStack::SetColorGradingLUTReels`, en demi-flottants (RGBA16F) : une table de 8 bits
indexée par une couleur linéaire perdait les ombres. La couleur que lit la table est linéaire quand la chaîne
d'affichage est sRGB, et encodée par le gamma configuré sinon : `GammaCouleurLUT()` le dit. Linéaire, la table est
**indexée par sa racine carrée**, presque l'espace affiché : les noeuds se répartissent également entre les ombres et
les lumières, et la passe le sait au signe de sa constante (`p1.w` négatif). Déjà encodée, la couleur sert d'index
telle quelle. La cuisson suit la même règle (`NkEtalonnageCuire(..., gammaCouleur, indexRacine)`).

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


## Dans NKCraft

Le groupe **« Etalonnage »** des Propriétés de la scène, sous « Reflets d'écran » : un préréglage, l'exposition, la
température, la teinte, le contraste, la saturation, la vibrance, le relevé, le gamma et le gain (un curseur maître qui
déplace les trois canaux ensemble, la teinte d'un préréglage reste), la courbe (ombres, tons moyens, lumières), une table
`.cube` choisie parmi celles du projet (« Actualiser » relit le dossier) avec sa force, et le vignettage. La brume de
profondeur est le groupe « Brouillard ».

L'étalonnage s'enregistre avec la scène (l'objet `etalonnage` des réglages de rendu), et seulement s'il n'est pas neutre :
une scène neutre garde le fichier d'avant. La table `.cube` s'y écrit par son chemin relatif au projet ; introuvable à
l'ouverture, le reste de l'étalonnage s'applique et la console dit pourquoi. Il se compose avec les réglages de l'argile
(leurs gains deviennent des gains linéaires de la balance).

Les gains de l'argile et la chaleur de la finition (`fin_etalonnage`) ont deux tables, et le choix n'est pas encore fait.
Par défaut, l'ancienne : une table 8 bits de 16 x 16 x 16 qui applique les gains en lumière sRGB. Avec la variable
`NK_ARGILE_CHAINE=1`, la neuve : la table de l'étalonnage (RGBA16F, 33 x 33 x 33), qui applique les gains dans la lumière
de la chaîne, celle que lit la passe du rendu des tons (une puissance 2,2). On a d'abord cru que l'ancienne décodait la
couleur deux fois ; la mesure l'a réfuté sur Vulkan, DX11, OpenGL et DX12. Les deux tables donnent la même chaleur sur
les quatre dorsaux et ne s'écartent que de 3 niveaux sur 255 au plus. L'ancienne reste le défaut pour que les rendus
existants ne changent pas ; `NK_ARGILE_MUTATION=1` la force aussi.

Pour les bancs, la variable `NK_ETALONNAGE` l'emporte sur la scène : `identite` pose une table qui ne change rien (pour
mesurer la table elle-même), un nom de préréglage le pose.

## Le grain et la netteté

Deux réglages du même groupe « Etalonnage », de 0 à 1, éteints par défaut (le rendu reste alors au bit), enregistrés
avec la scène (clés `grain` et `nettete` de l'objet « etalonnage »).

- **Le grain** (`NkPostConfig::filmGrain` et `filmGrainStr`) : après la table de couleurs, chaque pixel est multiplié
  par `1 + 0,25 × force × n × (1 - l)`, où `n` est un bruit fixe du pixel, triangulaire dans ]-1, 1[ (deux tirages du
  hachage sans trigonométrie de Dave Hoskins), et `l` la luminance. Il y a moins de grain dans les lumières, et le noir
  reste noir. La même loi tourne sur le processeur (`NkGrainFilm`) pour l'image du traceur final. Le grain est fixe :
  il ne change pas d'une image à l'autre (une capture reste reproductible).
- **La netteté** (`NkPostConfig::nettete`) : la loi de la netteté de sortie d'E1 (adaptative au contraste, comme le
  CAS d'AMD : un lobe négatif sur les quatre voisins, plus faible près du noir et du blanc, et le résultat borné par le
  minimum et le maximum du voisinage, donc ni halo ni anneau), appliquée dans le rendu des tons juste après ACES. Elle
  ne tourne pas sous l'exposition locale, et l'image du traceur final n'en a pas.

```cpp fragment
renderer::NkPostConfig pp = renderer->GetConfig().postProcess;
pp.filmGrain = true;
pp.filmGrainStr = 0.3f; // le grain
pp.nettete = 0.5f;      // la netteté
renderer->SetPostConfig(pp);
```

Pour les bancs, `NK_GRAIN` et `NK_NETTETE` (de 0 à 1) l'emportent sur la scène dans NKCraft.
