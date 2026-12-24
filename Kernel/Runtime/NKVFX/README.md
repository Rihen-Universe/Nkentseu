<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NKVFX

**La maison des effets de Nkentseu** : ceux qui doivent dessiner et, tôt ou tard, rencontrer une géométrie (eau,
braises ; plus tard éclaboussures, particules, fluides).

## En bref

- `NkVfxLiveness.h` : le contrôle de vie. Un système tourne-t-il vraiment ? Le rapport des temps à deux résolutions le
  dit (près de 4 quand on double les deux côtés d'une grille, près de 1 s'il n'enregistre que le paramètre).
- `NkVfxLumieresEmises.h` : des centaines de braises 3D deviennent quelques lumières ponctuelles, regroupées par le
  noyau sans hôte de NKVFXCore ; l'énergie est conservée, et rien ne disparaît sans être compté.
- `NkWaterMeshBuilder.h` : le producteur d'eau, d'une caméra à des sommets et des indices, sans connaître aucun hôte ;
  il refuse une grille à trous plutôt que de la livrer à moitié.
- Le manuel : `Docs/site/fr/nkentseu/manuel/runtime/nkvfx.md` et ses pages `nkvfx-*.md`.

## Dépendances

`NKVFX.jenga` : NKPlatform, NKCore, NKMemory, NKContainers, NKLogger, NKMath, NKTime (le chronomètre du contrôle de
vie), NKRenderer (`NkVertex3D` du producteur d'eau) et NKVFXCore (le regroupement des braises, appelé par le `.cpp`
seulement). NKCollision et NKPhysics ne sont pas déclarées : elles viendront avec le premier effet qui les exige.

## Un exemple

`Docs/exemples/Runtime/NKVFX/braises_en_lumiere.cpp` (sortie attendue : `braises_en_lumiere.attendu`) : deux braises
d'une même cellule deviennent une lumière, au barycentre de leur énergie, à la hauteur moyenne pondérée par l'énergie.

```cpp
vfx::NkVfxLumiere3D lumieres[4];
vfx::NkVfxBilanLumieres3D bilan;
const uint32 n = vfx::NkVfxLumieresDesBraises(braises, 2u, 1.f, lumieres, 4u, &bilan);
// n == 1 ; lumieres[0] : x = 0,4, z = 0,7, y = 2,5 (et non 2, la moyenne simple), nb = 2
```

```text
NK_DOC_EXEMPLES=1 jenga build --target NkDocEx_NKVFX_braises_en_lumiere --config Debug
```

## Les bancs

`tests/test_entete_liveness.cpp` (l'en-tête du contrôle de vie compile seul) et `tests/test_lumieres_emises.cpp`
(critères L1 à L4, contre-épreuves par `NK_WS_MUTATION`).
