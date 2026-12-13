# Noge: real-time rendering and its settings

How Noge sets up the NKRenderer renderer (temporal anti-aliasing, exposure, shadows, sky, haze, indirect light), how you choose the graphics backend, and which environment variables change what.


![Noge sets up NKRenderer's renderer at creation, afterwards, and every frame; the backend is chosen with NK_GFX_BACKEND.](../images/noge-rendu-reglages.svg)

## What it is for

Noge draws nothing by itself: it creates the NKRenderer renderer (the same one NKCraft uses) and SETS IT UP. All these
settings live in one file, `Noge/Rendu/NkRenduNoge.h`: the creation configuration (`NkConfigRenduNoge`), what is set
after creation (`NkAppliquerRenduNoge`) and what is set every frame from the camera (`NkRenduNogeParImage`, called by
`NkRenderSystem`).

By default, a Noge application has: temporal anti-aliasing (TAA), automatic exposure, stable shadows, the Hosek-Wilkie
sky that follows the sun, screen-space ambient occlusion, bloom, and the horizon-coloured haze. Indirect light is a
trial, to be asked for.

## Temporal anti-aliasing and foliage

The temporal anti-aliasing (TAA) is NKRenderer's. Since 02/12/2026, Noge gives it variant 7168 by default: three
settings of the TAA shader at once, a weight that holds back flicker while the camera moves (1024), confidence kept when
the history is safe (2048) and a filtered current frame (4096). On the island travelling, flicker drops by about 28 %,
almost all of it on foliage. The cost: a slightly softer image.

To get the previous TAA back, set `NK_TAA_VARIANTE=0`. If you set `NK_TAA_VARIANTE` yourself, your value wins. An
application created with `renduRealiste = false` (such as PV3DE) never sees this variant.

What still flickers, measured on 02/12/2026 on the island travelling shot (`--banc=mouvement`, judged against a
reference supersampled twice and a foliage mask): with the camera still, nothing moves (0.06 / 255); in motion, the
foliage, 15 % of the image, carries half of the flicker and its gap to the reference varies seven times faster than
the rest; shadows account for only 5 %; without TAA, the flicker doubles. TAA is therefore not the cause: it softens it.

Nor is it the alpha cutout, measured on 02/12/2026 (same travelling, second difference on the foliage: 9.0 / 255 by
default). The hashed threshold attached to the leaf (Wyman and McGuire 2017, `NK_NOGE_FEUILLAGE=hache`) rises to 12.5:
its noise, moved around by the TAA jitter, costs more than it gains. Alpha to coverage under MSAA 4 (`NK_NOGE_MSAA=4`)
goes down to 8.3, but drifts away from the supersampled reference. Foliage painted in a single colour (the bench mask)
almost stops flickering: what flickers is the CONTRAST between two neighbouring leaves, when the front leaf of a pixel
changes with the motion. Neither the direction of the normals (`NK_ILE_FEUILLAGE_COURONNE=1`, crown normals) nor the
vertex colours (`NK_ILE_FEUILLAGE_COULEUR=1`) change anything; a constant albedo removes 20 % (the red flowers in the
green). The impostors flicker less than the detail meshes. These settings stay trials, outside the default.

Bringing the impostors closer (`NK_ILE_RAYON_DETAIL=<m>`, 250 m by default, a distance relative to the tree size)
gains nothing before 60 m. Measured on 02/12/2026 (same dolly shot, second difference on the foliage, then the gap to
the three-times supersampled reference, which keeps all the detail): 250 m 9.31 and 2.48; 150 m 9.35 and 2.58;
100 m 9.36 and 2.95; 60 m 8.40 and 4.21; all impostors 4.82 and 5.55. The flickering crown is therefore near; and the
impostor, lighter and softer than the detail tree, loses the dark volume and the fruits from the middle distance on.
The default does not change: the decision waits for a view in motion.

## Screen-space ambient occlusion

Noge sets NKRenderer's screen-space ambient occlusion (SSAO) with a 0.15 m bias and a 1 m radius, instead of 0.025 m
and 0.5 m. With NKRenderer's settings, a flat ground seen at a grazing angle was covered with thin bands under OpenGL:
the ground occluded itself. The larger bias removes those bands; the larger radius keeps the contact shadow at the foot
of objects. Both are set with `NK_NOGE_SSAO_BIAIS` and `NK_NOGE_SSAO_RAYON`.

## The haze, coloured by the horizon

Without haze, distant ground cuts a dark line against the sky. Noge's haze is aerial perspective: the farther a point
is, the more it takes the colour of the horizon of the displayed sky, and the distance melts into the sky around it.

- The law: squared exponential, `f = 1 - exp(-(d k)²)`, the one of the PBR shader. `NK_NOGE_BRUME_DISTANCE` is the
  distance where the haze covers half of the view (1000 m by default), hence `k = sqrt(ln 2) / D`.
- The colour: `NkBrumeCouleurHorizon` (NKRenderer, `Tools/Environment/NkBrumeHorizon.h`), the mean radiance of the sky
  3 degrees above the horizon, over 16 directions, with the same baking as the drawn sky. It is recomputed when the sky
  is rebaked (the sun turns by one degree).
- Foliage receives it too (the FoliageNoge variant of its shader).

It is the same fog as NKCraft's: a single path in NKRenderer (`NkSceneContext`, the `fog*` fields). NKCraft offers three
laws in its Fog panel: linear (start, end), exponential (density), and "Exponential, horizon sky colour", which is
Noge's. NKCraft's default law stays linear.

PV3DE does not take the haze: it creates Noge with the old renderer (`renduRealiste = false`), which writes no setting.

## Indirect light (trial)

`NK_NOGE_GI=1` fills the NKRenderer voxel grid (`NkVoxelAOSystem`, NKCraft's) with the opaque objects around the
camera: one bounce of sun and lamp light, and long-range occlusion of the ambient light. An object whose mesh keeps its
CPU copy (`NkMeshDesc::keepCPU = true`) enters it by its triangles: only the voxels they cross become opaque. The others
enter by their box, full: a street lamp described by its box becomes an 8 m block that darkens the ground around it. So
keep the CPU copy of thin or hollow objects (furniture, fences, shelters). The grid is
128 x 32 x 128 voxels over twice `NK_NOGE_GI_RAYON` (48 m by default) and recentres when the camera has travelled a
quarter of the radius.

A diffuse volume (a tree crown, a bush, a smoke cloud) has no solid triangles to give. Give it by its box, but as an
ellipsoid: `NkVoxelOccluder::forme = NK_VOXEL_FORME_ELLIPSOIDE`. The grid puts `opacity` in the core, then a slope that
fades out over the `bordDoux` part of the radius (0.35 by default); on the ground the soft shadow is round, where the box
made a right-angled stain. An ellipsoid smaller than a voxel still marks the voxel of its centre, in proportion to its
volume. The default shape stays the box, bit for bit.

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


The island does it for its trees (`CouronneGI`; `NK_ILE_GI_COURONNE_FORME=boite` gives back the old box); the bench
`NkIleDemo --banc=couronnes` judges the shape, the voxelisation (`NkVoxelAOSystem::VoxeliserOccludeur`, the very path of
`Build`) and damaged inputs, without a GPU.

`NK_NOGE_VUE_AO=1` paints the occlusion alone, in grey (PBR view mode 4): the view that shows where the grid darkens the
ground. It is a diagnostic, never for production.

### The winding of the faces you build yourself

A face that an application builds itself (a terrain, a road ribbon) must follow NKRenderer's winding, which is the
opposite of the textbooks'. Seen from above, its three vertices `p0, p1, p2` give a cross product `(p1 - p0) x (p2 - p0)`
pointing DOWN (-Y), like the top of the primitive plane (`NkMeshSystem::CreatePlaneMesh`, the order `a, a + 1, b`). Do
not pick the order from the "right-hand rule": calibrate it on a primitive of the repository.

Why it matters: the PBR draws both faces of a triangle and flips the normal of a face seen from below
(`if (!gl_FrontFacing) N = -N;`). A face written the wrong way still shows, but its normal points into the ground: the
sun no longer lights it, its shadows vanish, and the indirect light cones go into the ground, which darkens itself in
bands. The island terrain and its roads were in that case until 02/12/2026. The `NkIleDemo --banc=enroulement` bench
guards it (the terrain on its 7 levels, a figure-eight road), and `NK_ENROULEMENT_MUTATION=1` restores the old order for
the counter-test.

The rule holds for everything the PBR draws, not only seen from above: a triangle's product `(p1 - p0) x (p2 - p0)` is
OPPOSITE to the normal of its vertices. Three other island geometries broke it, and Noge now puts them right when it
receives them:

- the sea (`NkWaterSystem::Paver`): the NKVFX projected grid writes the textbook order;
- the fruits of the baked trees (`NkArbreCuitFichier::OrienterPbr`, called on loading): every wood or fruit triangle is
  oriented by its normals.

The street furniture (`.glb` files) was the third case. Since 02/12/2026 the glTF loader itself (`renderer::LoadGLTF`)
returns the NKRenderer winding: it swaps the last two indices of every triangle on loading, without touching vertices
or normals. `NkMobilier::Charger` no longer flips anything, and neither does the NKCraft import for `.gltf` and `.glb`.
Every `.glb` you load through `LoadGLTF` arrives the right way: do not flip it a second time, it would come back dark.

Foliage is not affected: its shader turns the normal toward the eye. The bench checks these too (the sea, the 18
furniture elements, the six trees, and the glTF loader alone on three Khronos reference models and three furniture
`.glb` files). The mutation accepts letters to isolate one case in a render:
`NK_ENROULEMENT_MUTATION=e` (the sea alone), `m` (the furniture alone), `a` (the trees alone); `1` restores them all.
The mutation of the loader itself is `NK_IMPORT_GLTF_SANS_ENROULEMENT=1`: it keeps the file order, as before.

If you read another format, or build triangles yourself, check the winding with the normal rule.

## Choosing the graphics backend

`NkDorsalNoge` reads `--backend=<name>` (passed by the application), otherwise `NK_GFX_BACKEND=<name>`, otherwise takes
OpenGL. Names: `opengl`, `vulkan`, `dx11`, `dx12`, `metal`. An unknown name, `software` (set aside for now) or a backend
the platform lacks (Metal outside Apple, Direct3D outside Windows) is refused: the application says so and stops. It
never falls back silently to another backend: you would believe you test Vulkan while testing OpenGL.

```
NogeDemo.exe --backend=vulkan
NkIleDemo.exe --backend=dx12 --banc=mouvement
```

## The ground material (trial)

`NK_ILE_SOL_MATIERE=1` dresses the NkIleDemo ground with the grass maps of the procedural materials (the colour, applied
as a grey modulation to keep the ground's own tints, the normal and the ORM). It is a trial: without the variable, the
ground stays as before. Letters pick the maps, for diagnosis: `c` the colour, `n` the normal, `o` the ORM; `C` the colour
read back from a PNG file (the `Load` path); `u` the colour without mips.

Measured on 02/12/2026, on the island fly-through: with the colour, the image moves twice as much outside the foliage
(second difference 3.1 against 1.5). The same scene supersampled 9 times, without temporal anti-aliasing, moves even
more (5.7 against 2.0): part of it is the grass detail sliding under the camera. But the frame-to-frame deviation from
that reference triples too: how much is real shimmering is not settled yet (the study goes on). The normal alone changes
nothing; without mips, the image moves more (4.2): the mips do their job.

## Captures reproducible to the bit

A capture taken after 3 s of real time lands on a number of frames that changes from one run to the next. Temporal
anti-aliasing shifts the image by a fraction of a pixel every frame (the jitter): two runs do not stop on the same phase,
and their images differ even when nothing changed in the code. To compare two versions to the bit, capture at a FIXED
frame number:

```
NogeDemo.exe --capture=image.png --images=180
```

`--images=N` takes the capture at the N-th frame, and advances every frame by a fixed step (`NK_NOGE_PAS_IMAGE`, 1/60 s
if you did not set it): physics and logic then see the same time from one run to the next. Measured on 02/12/2026: two
runs give the same image to the bit on OpenGL, Vulkan, DX11 and DX12; without `--images`, two runs of the same program
give two different images.

`NK_NOGE_PAS_IMAGE=<seconds>` works for every Noge application (an `NK_NOGE_CAPTURE_FINALE` capture, a bench). It is a
measuring tool: an application slower than this step runs in slow motion. Without the variable, nothing changes.

## Environment variables

| Variable | Values | Default | Effect |
|---|---|---|---|
| `NK_NOGE_RENDU` | `ancien` | (absent) | the configuration from before 28/11/2026, nothing else |
| `NK_NOGE_TAA` | `0`, `1` | `1` | temporal anti-aliasing |
| `NK_TAA_VARIANTE` | integer (bits) | `7168` | the TAA variants; `0` gives the TAA from before 02/12/2026 |
| `NK_NOGE_EXPO` | `0`, `1` | `1` | automatic exposure |
| `NK_NOGE_OMBRES` | `fixes`, `couvrantes`, `ajustees`, `stables` | `stables` | how shadow cascades cover the view |
| `NK_NOGE_CIEL` | `0`, `1` | `1` | the drawn sky, following the sun |
| `NK_NOGE_SSAO`, `NK_NOGE_BLOOM` | `0`, `1` | `1` | screen-space ambient occlusion, bloom |
| `NK_NOGE_SSAO_BIAIS` | metres | `0.15` | the occlusion bias; `0.025`: NKRenderer's |
| `NK_NOGE_SSAO_RAYON` | metres | `1` | the occlusion radius; `0.5`: NKRenderer's |
| `NK_NOGE_SSAO_INTENSITE` | number | `1` | the occlusion weight |
| `NK_NOGE_BRUME` | `0`, `1` | `1` | the horizon-coloured haze |
| `NK_NOGE_BRUME_DISTANCE` | metres | `1000` | the distance where haze covers half of the view |
| `NK_NOGE_BRUME_NAPPE` | metres | `0` | a ground layer (0: distance alone counts) |
| `NK_NOGE_GI` | `0`, `1` | `0` | indirect light (trial) |
| `NK_NOGE_GI_RAYON` | metres | `48` | the half-width of the grid |
| `NK_NOGE_GI_INTENSITE` | number | `1` | bounce strength (0: occlusion only) |
| `NK_NOGE_VUE_AO` | `0`, `1` | `0` | diagnostic: the occlusion alone, in grey |
| `NK_ENROULEMENT_MUTATION` | `0`, `1`, letters `e`, `m`, `a` | `0` | counter-test: the old winding (`1`: terrain, roads, sea, furniture, trees; one letter: the sea, the furniture or the trees alone) |
| `NK_NOGE_GI_BOITES` | `0`, `1` | `0` | counter-test: every object enters the grid as its full box, even when it keeps its triangles |
| `NK_GFX_BACKEND` | `opengl`, `vulkan`, `dx11`, `dx12`, `metal` | `opengl` | the backend, when `--backend=` is not given |
| `NK_NOGE_PAS_IMAGE` | seconds | (absent) | measuring: every frame advances by this step, whatever the real time (set to 1/60 by `--images=N`) |
