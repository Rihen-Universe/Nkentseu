# Resources/NKRenderer

Assets externes consommés par NKRenderer à runtime — shaders, textures par
défaut, fonts, environnements IBL.

Cette arborescence existe pour deux raisons :

1. **User overrides** — l'utilisateur peut déposer ici ses propres versions
   des shaders/textures/fonts pour surcharger les défauts du moteur sans
   recompiler. Le loader file-system de NKRenderer regarde ce dossier en
   priorité, puis tombe en fallback sur les shaders embarqués (`raw string`
   compilés dans le binaire).
2. **Bibliothèque de matériaux Unity / Unreal-style** — chaque material
   (PBR, CarPaint, Anime, Toon, Hair, Skin, Glass, etc.) a son propre
   sous-dossier. Les utilisateurs peuvent ajouter de nouveaux materials en
   suivant la même convention de nommage.

## Convention de nommage

Pour un shader nommé `<MaterialName>` à l'étage `<Stage>` (vert/frag/comp),
on a une variante par backend RHI :

```
Resources/NKRenderer/Shaders/<MaterialName>/<Backend>/<material>.<stage>.<ext>
```

| Backend | Sous-dossier | Extension              | Notes                                |
|---------|--------------|------------------------|--------------------------------------|
| OpenGL  | `GL/`        | `.<stage>.gl.glsl`     | GLSL 460 core, layout(binding=N)     |
| Vulkan  | `VK/`        | `.<stage>.vk.glsl`     | GLSL Vulkan : layout(set=N,binding=M)|
| DX11    | `DX11/`      | `.<stage>.dx11.hlsl`   | HLSL Shader Model 5.0                |
| DX12    | `DX12/`      | `.<stage>.dx12.hlsl`   | HLSL SM 6.0+ (root signatures)       |
| Metal   | `MSL/`       | `.<stage>.msl`         | Metal Shading Language               |
| NkSL    | `NkSL/`      | `.<stage>.nksl`        | NkSL custom (transpilable vers tous) |

Exemple complet pour PBR vertex stage :

```
Resources/NKRenderer/Shaders/PBR/GL/pbr.vert.gl.glsl
Resources/NKRenderer/Shaders/PBR/VK/pbr.vert.vk.glsl
Resources/NKRenderer/Shaders/PBR/DX11/pbr.vert.dx11.hlsl
Resources/NKRenderer/Shaders/PBR/DX12/pbr.vert.dx12.hlsl
Resources/NKRenderer/Shaders/PBR/MSL/pbr.vert.msl
Resources/NKRenderer/Shaders/PBR/NkSL/pbr.vert.nksl
```

## Sous-dossiers

```
Resources/NKRenderer/
├── Shaders/
│   ├── PBR/         — Material PBR metallic-roughness standard
│   ├── Anime/       — Toon-shading anime style avec rim lighting
│   ├── CarPaint/    — Multi-layer carpaint avec flake + clearcoat
│   ├── Cloth/       — Cloth ASM avec sheen + subsurface
│   ├── Glass/       — Transparent avec IOR + roughness
│   ├── Hair/        — Marschner anisotropic hair
│   ├── Skin/        — Subsurface scattering preintégré
│   ├── Toon/        — Cel-shading classique 3 bandes
│   ├── Unlit/       — Pas de lighting, just texture * tint
│   ├── Water/       — Surface eau avec foam + caustics
│   ├── Foliage/     — Vegetation avec subsurface + wind
│   ├── Volume/      — Raymarching pour fog / clouds
│   ├── Particles/   — Sprites animés blend additive
│   ├── Render2D/    — Sprites 2D + shapes (overlay UI)
│   ├── Shadow/      — Depth-only pour les shadow maps
│   └── PostProcess/ — Tonemap, Bloom, FXAA, SSAO, ...
├── Textures/        : Defaults/ (textures par défaut), Vracs/
├── LUT/             : tables LTC précalculées (ltc1.bin, ltc2.bin)
├── Materials/       : matériaux .nkasset
└── Models/          : modèles de test (morphs, skin)
```

## Status courant

Mis à jour le 11/12/2026 d'après le code. Le dossier contient aujourd'hui **83 sous-dossiers
de shaders** (PBR, Toon, Water, Foliage, PostProcess en passes `PP_*`, ombres, SSR, TAA,
PathTracer, Skybox, Terrain, etc.), plus `LUT/` (ltc1.bin, ltc2.bin), `Materials/`
(`.nkasset`), `Models/` (MorphTest, SkinMorphTest) et `Textures/` (`Defaults/`, `Vracs/`).
Les dossiers `Fonts/` et `Env/` cités dans l'ancienne version de ce fichier n'existent pas.

Les fichiers sont **réellement lus** : `NkShaderLibrary` (`ReadFile`, chemins `vertPath` et
`fragPath`) et `NkShaderIncludeResolver` passent par `NkRendererResolvePath`, qui retrouve
`Resources/NKRenderer` par `NkPath::LocateResource` (dossier courant, puis l'exécutable et ses
parents). Tous les matériaux ne sont pas encore couverts par fichier : certains restent
**embarqués en raw string** dans les sous-systèmes, et sont utilisés si aucun fichier n'est trouvé.

Pour ajouter un matériau :
1. Créer le sous-dossier `Resources/NKRenderer/Shaders/MonMat/<Backend>/`
2. Y placer les fichiers shader selon la convention ci-dessus
3. Le référencer dans le programme de shader (chemins `vertPath` / `fragPath`)

> Historique : la version de mai 2026 de ce fichier annonçait le chargement depuis le disque
> comme « sur la roadmap (Phase D.2c) » ; il est livré.

## Override d'un shader stock

Pour surcharger un shader fourni par le moteur (ex : utiliser ton propre
PBR), dépose simplement un fichier au bon emplacement :

```
Resources/NKRenderer/Shaders/PBR/GL/pbr.frag.gl.glsl
```

Le moteur le détectera et l'utilisera à la place de l'embarqué.

Mis à jour le 11/12/2026 d'après le code.
