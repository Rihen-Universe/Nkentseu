# Noge : le rendu temps réel et ses réglages

Comment Noge règle le renderer de NKRenderer (lissage temporel, exposition, ombres, ciel, brume, lumière indirecte), comment tu choisis le dorsal graphique, et quelles variables d'environnement changent quoi.


![Noge règle le renderer de NKRenderer à la création, après, et à chaque image ; le dorsal se choisit par NK_GFX_BACKEND.](../images/noge-rendu-reglages.svg)

## À quoi il sert

Noge ne dessine rien lui-même : il crée le renderer de NKRenderer (le même que NKCraft) et le RÈGLE. Tous ces réglages
vivent dans un seul fichier, `Noge/Rendu/NkRenduNoge.h` : la configuration de création (`NkConfigRenduNoge`), ce qui se
règle après la création (`NkAppliquerRenduNoge`) et ce qui se règle à chaque image d'après la caméra
(`NkRenduNogeParImage`, appelé par `NkRenderSystem`).

Par défaut, une application de Noge a : le lissage temporel (TAA), l'exposition automatique, des ombres stables, le ciel
Hosek-Wilkie qui suit le soleil, l'occlusion ambiante d'écran, le halo, et la brume couleur de l'horizon. La lumière
indirecte est un essai, à demander.

## Le lissage temporel et le feuillage

Le lissage temporel (TAA) est celui de NKRenderer. Depuis le 02/12/2026, Noge lui donne par défaut la variante 7168 :
trois réglages du nuanceur du TAA à la fois, un poids qui retient le clignotement quand la caméra bouge (1024), une
confiance gardée quand l'historique est sûr (2048) et l'image courante filtrée (4096). Sur le travelling de l'île, le
clignotement baisse d'environ 28 %, et presque tout vient du feuillage. Le prix : une image un peu plus douce.

Pour revenir au TAA d'avant, pose `NK_TAA_VARIANTE=0`. Si tu poses toi-même `NK_TAA_VARIANTE`, ta valeur l'emporte.
Une application créée avec `renduRealiste = false` (comme PV3DE) ne voit jamais cette variante.

Ce qui clignote encore, mesuré le 02/12/2026 sur le travelling de l'île (`--banc=mouvement`, jugé contre une
référence suréchantillonnée deux fois et un masque du feuillage) : caméra immobile, rien ne bouge (0,06 / 255) ; en
mouvement, le feuillage, 15 % de l'image, porte la moitié du clignotement et son écart à la référence varie sept fois
plus vite que le reste ; les ombres n'en font que 5 % ; sans TAA, le clignotement double. Le TAA n'est donc pas la
cause : il l'atténue.

Ce n'est pas non plus la découpe par l'alpha, mesuré le 02/12/2026 (même travelling, seconde différence sur le
feuillage : 9,0 / 255 par défaut). Le seuil haché accroché à la feuille (Wyman et McGuire 2017,
`NK_NOGE_FEUILLAGE=hache`) monte à 12,5 : son bruit, que le décalage du TAA promène, coûte plus qu'il ne gagne. La
couverture alpha sous MSAA 4 (`NK_NOGE_MSAA=4`) descend à 8,3, mais s'éloigne de la référence suréchantillonnée. Le
feuillage peint d'une seule couleur (le masque du banc) ne clignote presque plus : c'est le CONTRASTE entre deux
feuilles voisines qui clignote, quand la feuille de devant d'un pixel change avec le mouvement. Ni la direction des
normales (`NK_ILE_FEUILLAGE_COURONNE=1`, des normales de couronne), ni les couleurs de sommet
(`NK_ILE_FEUILLAGE_COULEUR=1`) n'y changent rien ; un albédo constant ôte 20 % (les fleurs rouges dans le vert). Les
imposteurs, eux, clignotent moins que les maillages de détail. Ces réglages restent des essais, hors du défaut.

Rapprocher les imposteurs (`NK_ILE_RAYON_DETAIL=<m>`, 250 m par défaut, en distance rapportée à la taille de
l'arbre) ne gagne rien avant 60 m. Mesuré le 02/12/2026 (même travelling, seconde différence sur le feuillage, puis
écart à la référence suréchantillonnée trois fois, qui garde tout le détail) : 250 m 9,31 et 2,48 ; 150 m 9,35 et
2,58 ; 100 m 9,36 et 2,95 ; 60 m 8,40 et 4,21 ; tout en imposteur 4,82 et 5,55. La couronne qui clignote est donc
proche ; et l'imposteur, plus clair et plus mou que l'arbre de détail, perd le volume sombre et les fruits dès la
moyenne distance. Le défaut ne change pas : la décision attend une vue en mouvement.

## L'occlusion ambiante d'écran

Noge règle l'occlusion ambiante d'écran (SSAO) de NKRenderer avec un biais de 0,15 m et un rayon de 1 m, au lieu de
0,025 m et 0,5 m. Avec les réglages de NKRenderer, un sol plat vu en rasant se couvrait de fines bandes sous OpenGL :
le sol s'occultait lui-même. Le biais plus grand ôte ces bandes ; le rayon plus grand garde l'ombre de contact au pied
des objets. Les deux se règlent par `NK_NOGE_SSAO_BIAIS` et `NK_NOGE_SSAO_RAYON`.

## La brume, couleur de l'horizon

Sans brume, le sol lointain se découpe en une ligne sombre sur le ciel. La brume de Noge est la perspective aérienne :
plus un point est loin, plus il prend la couleur de l'horizon du ciel affiché, et le lointain se fond dans le ciel qui
le borde.

- La loi : exponentielle au carré, `f = 1 - exp(-(d k)²)`, celle du nuanceur PBR. `NK_NOGE_BRUME_DISTANCE` est la
  distance où la brume couvre la moitié de la vue (1000 m par défaut), d'où `k = sqrt(ln 2) / D`.
- La couleur : `NkBrumeCouleurHorizon` (NKRenderer, `Tools/Environment/NkBrumeHorizon.h`), la radiance moyenne du ciel
  à 3 degrés au-dessus de l'horizon, sur 16 directions, avec la même cuisson que le ciel dessiné. Elle se recalcule
  quand le ciel se recuit (le soleil tourne d'un degré).
- Le feuillage la reçoit aussi (la variante FoliageNoge de son nuanceur).

C'est le même brouillard que celui de NKCraft : un seul chemin dans NKRenderer (`NkSceneContext`, les champs `fog*`).
NKCraft propose trois lois dans son panneau Brouillard : linéaire (début, fin), exponentielle (densité), et
« Exponentiel, couleur de l'horizon du ciel », qui est celle de Noge. La loi par défaut de NKCraft reste la linéaire.

PV3DE ne prend pas la brume : il crée Noge avec l'ancien rendu (`renduRealiste = false`), qui n'écrit aucun réglage.

## La lumière indirecte (essai)

`NK_NOGE_GI=1` remplit la grille voxel de NKRenderer (`NkVoxelAOSystem`, celle de NKCraft) avec les objets opaques
autour de la caméra : un rebond de la lumière du soleil et des lampes, et l'occlusion de l'ambiance à longue portée. Un
objet dont le maillage garde sa copie CPU (`NkMeshDesc::keepCPU = true`) y entre par ses triangles : seuls les voxels
qu'ils traversent s'opacifient. Les autres y entrent par leur boîte, pleine : un lampadaire décrit par sa boîte devient
un bloc de 8 m qui assombrit le sol autour de lui. Garde donc la copie CPU des objets minces ou creux (mobilier,
clôtures, abris). La grille fait 128 x 32 x 128 voxels sur deux fois `NK_NOGE_GI_RAYON` (48 m par défaut) et se recentre quand la
caméra a parcouru un quart du rayon.

Un volume diffus (la couronne d'un arbre, un buisson, un nuage de fumée) n'a pas de triangles pleins à donner. Donne-le
par sa boîte, mais en ellipsoïde : `NkVoxelOccluder::forme = NK_VOXEL_FORME_ELLIPSOIDE`. La grille y met `opacity` au
cœur, puis une pente qui s'éteint sur la part `bordDoux` du rayon (0,35 par défaut) ; au sol, l'ombre douce est ronde,
là où la boîte faisait une tache à angles droits. Un ellipsoïde plus petit qu'un voxel marque quand même le voxel de son
centre, au prorata de son volume. La forme par défaut reste la boîte, au bit près.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKRenderer) : la couronne d'un arbre dans la grille de la lumière indirecte, en boîte
// puis en ellipsoïde au bord doux (NkVoxelOccluder::forme). La voxelisation est celle de NkVoxelAOSystem::Build
// (VoxeliserOccludeur, statique) : l'exemple tourne sans GPU. Compilé et exécuté à chaque construction de la
// documentation ; sa sortie est comparée à couronne_voxel.attendu.

#include "NKRenderer/Tools/VoxelAO/NkVoxelAOSystem.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using renderer::NkVoxelAOConfig;
	using renderer::NkVoxelAOSystem;
	using renderer::NkVoxelOccluder;

	// une petite grille : 48 m x 12 m x 48 m en 64 x 16 x 64 voxels de 0,75 m
	NkVoxelAOConfig grille;
	grille.minBounds = {-24.f, -2.f, -24.f};
	grille.maxBounds = {24.f, 10.f, 24.f};
	grille.resX = 64u;
	grille.resY = 16u;
	grille.resZ = 64u;
	const uint32 n = grille.resX * grille.resY * grille.resZ;

	// la couronne d'un arbre de 9 m, de rayon 3 m : la boîte du tiers de la hauteur au sommet
	NkVoxelOccluder couronne;
	couronne.minWorld = {-3.f, 3.f, -3.f};
	couronne.maxWorld = {3.f, 9.f, 3.f};
	couronne.opacity = 0.3f; // au cœur, par voxel
	couronne.albedo = {0.12f, 0.20f, 0.07f};

	NkVector<uint8> opacite, albedo;
	for (int32 forme = 0; forme < 2; ++forme) {
		opacite.Resize(n);
		albedo.Resize(n * 3u);
		for (uint32 i = 0; i < n; ++i)
			opacite[i] = 0u;
		for (uint32 i = 0; i < n * 3u; ++i)
			albedo[i] = 0u;
		couronne.forme = forme == 0 ? renderer::NK_VOXEL_FORME_BOITE : renderer::NK_VOXEL_FORME_ELLIPSOIDE;
		const uint32 marques = NkVoxelAOSystem::VoxeliserOccludeur(couronne, grille, opacite.Data(), albedo.Data());
		NkPrintln("{} : {} voxels marques ; opacite au centre {:.2f}, au coin de la boite {:.2f}",
				  forme == 0 ? "boite" : "ellipsoide", marques,
				  (float64)NkVoxelAOSystem::OpaciteAuPoint(couronne, {0.f, 6.f, 0.f}),
				  (float64)NkVoxelAOSystem::OpaciteAuPoint(couronne, {2.8f, 8.8f, 2.8f}));
	}
	return 0;
}
```

Sortie :

```text
boite : 729 voxels marques ; opacite au centre 0.30, au coin de la boite 0.30
ellipsoide : 256 voxels marques ; opacite au centre 0.30, au coin de la boite 0.00
```


L'île le fait pour ses arbres (`CouronneGI`, `NK_ILE_GI_COURONNE_FORME=boite` rend la boîte d'avant) ; le banc
`NkIleDemo --banc=couronnes` juge la forme, la voxelisation (`NkVoxelAOSystem::VoxeliserOccludeur`, le chemin même de
`Build`) et les entrées abîmées, sans GPU.

`NK_NOGE_VUE_AO=1` peint l'occlusion seule, en gris (le mode 4 du PBR) : c'est la vue qui montre où la grille assombrit
le sol. Elle sert au diagnostic, jamais en production.

### L'enroulement des faces que tu bâtis toi-même

Une face qu'une application construit elle-même (un terrain, le ruban d'une route) s'écrit dans l'enroulement de
NKRenderer, qui est l'inverse de celui des manuels. Vue d'en haut, ses trois sommets `p0, p1, p2` donnent un produit
vectoriel `(p1 - p0) x (p2 - p0)` dirigé vers le BAS (-Y), comme le dessus du plan primitif
(`NkMeshSystem::CreatePlaneMesh`, l'ordre `a, a + 1, b`). Ne décide pas du sens d'après la « règle de la main
droite » : calibre-le sur une primitive du dépôt.

Pourquoi c'est grave : le PBR dessine les deux faces d'un triangle et retourne la normale d'une face vue de dessous
(`if (!gl_FrontFacing) N = -N;`). Une face écrite à l'envers s'affiche donc, mais sa normale pointe dans le sol : le
soleil ne l'éclaire plus, ses ombres disparaissent, et les cônes de la lumière indirecte partent dans le sol, qui
s'assombrit lui-même par bandes. Le terrain de l'île et ses routes étaient dans ce cas jusqu'au 02/12/2026. Le banc
`NkIleDemo --banc=enroulement` le garde (le terrain sur ses 7 niveaux, une route en huit), et
`NK_ENROULEMENT_MUTATION=1` remet l'ancien ordre pour la contre-épreuve.

La règle qui vaut pour tout ce que le PBR dessine, et pas seulement vu d'en haut : le produit
`(p1 - p0) x (p2 - p0)` d'un triangle est OPPOSÉ à la normale de ses sommets. Trois autres géométries de l'île la
violaient et sont remises à l'endroit par Noge au moment où il les reçoit :

- la mer (`NkWaterSystem::Paver`) : la grille projetée de NKVFX écrit l'ordre des manuels ;
- les fruits des arbres cuits (`NkArbreCuitFichier::OrienterPbr`, appelée au chargement) : chaque triangle de bois ou
  de fruit est orienté selon ses normales.

Le mobilier (des `.glb`) était le troisième cas. Depuis le 02/12/2026, c'est le chargeur glTF lui-même
(`renderer::LoadGLTF`) qui rend l'enroulement de NKRenderer : il échange les deux derniers indices de chaque triangle
au chargement, sans toucher aux sommets ni aux normales. `NkMobilier::Charger` ne retourne donc plus rien, et
l'import de NKCraft non plus pour `.gltf` et `.glb`. Tout `.glb` que tu charges par `LoadGLTF` arrive à l'endroit :
ne le retourne pas une seconde fois, il reviendrait sombre.

Le feuillage n'est pas concerné : son nuanceur tourne la normale vers l'œil. Le banc le vérifie aussi (la mer, les 18
éléments du mobilier, les six arbres, et le chargeur glTF seul sur trois modèles de référence Khronos et trois
`.glb` du mobilier). La mutation accepte des lettres pour isoler un cas au rendu :
`NK_ENROULEMENT_MUTATION=e` (la mer seule), `m` (le mobilier seul), `a` (les arbres seuls) ; `1` les rend tous.
La mutation du chargeur lui-même est `NK_IMPORT_GLTF_SANS_ENROULEMENT=1` : il garde l'ordre du fichier, comme avant.

Si tu lis un autre format, ou si tu bâtis des triangles toi-même, vérifie l'enroulement avec la règle des normales.

## Choisir le dorsal graphique

`NkDorsalNoge` lit `--backend=<nom>` (passé par l'application), sinon `NK_GFX_BACKEND=<nom>`, sinon prend OpenGL. Les
noms : `opengl`, `vulkan`, `dx11`, `dx12`, `metal`. Un nom inconnu, `software` (écarté pour le moment) ou un dorsal que
la plateforme n'a pas (Metal hors Apple, Direct3D hors Windows) est refusé : l'application le dit et s'arrête. Elle ne
retombe jamais en silence sur un autre dorsal : tu croirais tester Vulkan et tu testerais OpenGL.

```
NogeDemo.exe --backend=vulkan
NkIleDemo.exe --backend=dx12 --banc=mouvement
```

## La matière du sol (essai)

`NK_ILE_SOL_MATIERE=1` habille le sol de NkIleDemo des cartes de l'herbe des matières procédurales (la couleur, posée
comme une modulation grise pour garder les teintes du sol, la normale et l'ORM). C'est un essai : sans la variable, le
sol reste celui d'avant. Des lettres choisissent les cartes, pour le diagnostic : `c` la couleur, `n` la normale, `o`
l'ORM ; `C` la couleur lue depuis un fichier PNG (le chemin `Load`) ; `u` la couleur sans mips.

Ce qu'on a mesuré le 02/12/2026, sur le travelling de l'île : avec la couleur, l'image bouge deux fois plus hors du
feuillage (seconde différence 3,1 contre 1,5). La même scène suréchantillonnée 9 fois, sans lissage temporel, bouge
encore plus (5,7 contre 2,0) : une part est le détail de l'herbe qui glisse sous la caméra. Mais l'écart à cette
référence, d'une image à la suivante, triple lui aussi : la part d'un vrai scintillement n'est pas encore départagée
(l'étude continue). La normale seule ne change rien ; sans mips, l'image bouge davantage (4,2) : les mips servent.

## Des captures reproductibles au bit

Une capture prise après 3 s de temps réel tombe sur un nombre d'images qui change d'une course à l'autre. Or le lissage
temporel décale l'image d'une fraction de pixel à chaque image (la gigue) : deux courses ne s'arrêtent pas sur la même
phase, et leurs images diffèrent, même si rien n'a changé dans le code. Pour comparer deux versions au bit près, capture
à un NUMÉRO d'image fixe :

```
NogeDemo.exe --capture=image.png --images=180
```

`--images=N` prend la capture à la N-ième image, et fait avancer chaque image d'un pas fixe (`NK_NOGE_PAS_IMAGE`,
1/60 s si tu ne l'as pas posée) : la physique et la logique voient alors le même temps d'une course à l'autre. Mesuré le
02/12/2026 : deux courses donnent la même image au bit sur OpenGL, Vulkan, DX11 et DX12 ; sans `--images`, deux courses
du même programme donnent deux images différentes.

`NK_NOGE_PAS_IMAGE=<secondes>` vaut pour toute application de Noge (une capture `NK_NOGE_CAPTURE_FINALE`, un banc).
C'est un outil de mesure : une application plus lente que ce pas avance au ralenti. Sans la variable, rien ne change.

## Les variables d'environnement

| Variable | Valeurs | Défaut | Effet |
|---|---|---|---|
| `NK_NOGE_RENDU` | `ancien` | (absent) | la configuration d'avant le 28/11/2026, rien d'autre |
| `NK_NOGE_TAA` | `0`, `1` | `1` | le lissage temporel |
| `NK_TAA_VARIANTE` | entier (bits) | `7168` | les variantes du TAA ; `0` rend le TAA d'avant le 02/12/2026 |
| `NK_NOGE_EXPO` | `0`, `1` | `1` | l'exposition automatique |
| `NK_NOGE_OMBRES` | `fixes`, `couvrantes`, `ajustees`, `stables` | `stables` | la façon de couvrir la vue par les cascades d'ombre |
| `NK_NOGE_CIEL` | `0`, `1` | `1` | le ciel dessiné, qui suit le soleil |
| `NK_NOGE_SSAO`, `NK_NOGE_BLOOM` | `0`, `1` | `1` | l'occlusion ambiante d'écran, le halo |
| `NK_NOGE_SSAO_BIAIS` | mètres | `0.15` | le biais de l'occlusion ; `0.025` : celui de NKRenderer |
| `NK_NOGE_SSAO_RAYON` | mètres | `1` | le rayon de l'occlusion ; `0.5` : celui de NKRenderer |
| `NK_NOGE_SSAO_INTENSITE` | nombre | `1` | le poids de l'occlusion |
| `NK_NOGE_BRUME` | `0`, `1` | `1` | la brume couleur de l'horizon |
| `NK_NOGE_BRUME_DISTANCE` | mètres | `1000` | la distance où la brume couvre la moitié de la vue |
| `NK_NOGE_BRUME_NAPPE` | mètres | `0` | une nappe au sol (0 : la distance seule compte) |
| `NK_NOGE_GI` | `0`, `1` | `0` | la lumière indirecte (essai) |
| `NK_NOGE_GI_RAYON` | mètres | `48` | la demi-largeur de la grille |
| `NK_NOGE_GI_INTENSITE` | nombre | `1` | la force du rebond (0 : l'occlusion seule) |
| `NK_NOGE_VUE_AO` | `0`, `1` | `0` | diagnostic : l'occlusion seule, en gris |
| `NK_ENROULEMENT_MUTATION` | `0`, `1`, lettres `e`, `m`, `a` | `0` | contre-épreuve : l'ancien enroulement (`1` : terrain, routes, mer, mobilier, arbres ; une lettre : la mer, le mobilier ou les arbres seuls) |
| `NK_NOGE_GI_BOITES` | `0`, `1` | `0` | contre-épreuve : chaque objet entre dans la grille par sa boîte pleine, même s'il garde ses triangles |
| `NK_GFX_BACKEND` | `opengl`, `vulkan`, `dx11`, `dx12`, `metal` | `opengl` | le dorsal, si `--backend=` n'est pas donné |
| `NK_NOGE_PAS_IMAGE` | secondes | (absent) | mesure : chaque image avance de ce pas, quel que soit le temps réel (posée à 1/60 par `--images=N`) |
