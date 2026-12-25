# NkSL — Shader Language Cross-Compiler v4.0

> **Vérifié le 11/12/2026.** Générateurs présents dans `CodeGen/` : GLSL, GLSL Vulkan, HLSL (DX11, DX12), MSL (dont une voie par SPIRV-Cross), C++ et bytecode ; SPIR-V vient de glslang. `NkSLIntegration` (cité plus bas) n'est pas dans NKSL : il vit dans `Kernel/Runtime/NKRHI/src/NKRHI/SL/`.

## En bref (24/12/2026)

**Rôle.** NKSL compile un seul texte de nuanceur, le NkSL (la syntaxe de GLSL, avec des annotations `@` pour les
liaisons et l'étage), vers chaque dorsal : GLSL OpenGL, GLSL Vulkan, SPIR-V, HLSL DirectX 11 et 12, MSL, C++ et
bytecode. Les pièces :
- `NkSLCompiler` (Compiler/NkSLCompiler.h) : prétraitement, analyse, génération, cache ; `Compile`,
  `CompileWithReflection`, `CompileAllTargets`, `Validate` ; `NkSLShaderLibrary` y garde des nuanceurs nommés et
  les recharge à chaud ;
- `NkShaderConverter` (ShaderConvert/NkShaderConvert.h) : GLSL Vulkan vers SPIR-V (glslang), SPIR-V vers GLSL, HLSL,
  MSL (SPIRV-Cross) ; `NkShaderCache` y garde les conversions sur disque, la clé hachant `kNkSLGeneratorVersion` ;
- `NkSLVM` (VM/) : exécute le bytecode NkSL pour le rendu logiciel.

**Dépendances.** `NKMath`, `NKLogger`, `NKContainers`, `NKMemory`, `NKCore`, `NKPlatform`, `NKThreading`,
`NKFileSystem`, plus `NKGLSlang` et `NKSPIRVCross` quand ils sont activés (déclarés dans `NKSL.jenga`). NKSL ne
connaît pas NKRHI : la conversion en `NkShaderDesc` vit dans `Kernel/Runtime/NKRHI/src/NKRHI/SL/`. Construction
par Jenga depuis la racine.

**Exemple** : `Docs/exemples/Runtime/NKSL/compiler_un_nuanceur.cpp` (sortie attendue à côté,
`compiler_un_nuanceur.attendu`). Construit le 25/12 par Jenga comme le projet `NkDocEx_NKSL_compiler_un_nuanceur` de
`NkDocExemples.jenga` (0 avertissement), lié à NKSL et exécuté depuis la racine : code 0, sortie identique à
l'attendu. Contre-épreuve : la seconde compilation visant GLSL au lieu de HLSL DX11, la ligne « contient
SV_Position » passe à false et la comparaison échoue.

```cpp fragment
NkSLCompiler compilateur;
NkSLCompileResult gl = compilateur.Compile(NkString(kSommets), NkSLStage::NK_SLStage_Vertex, NkSLTarget::NK_SLTarget_GLSL);
if (!gl.success) { /* gl.errors : ligne, colonne, message */ }
NkVector<NkSLCompileError> diagnostics = compilateur.Validate(source);   // sans rien générer
```

**Pièges.** Toute erreur du prétraitement (un `#include` introuvable) fait échouer `Compile`. `CompileWithSemantic`
rend l'analyse sémantique bloquante, `Compile` non. `NkShaderCache::Load` rend un texte enregistré dans `binary`,
jamais dans `source`. Tout changement de `CodeGen/` incrémente `kNkSLGeneratorVersion` dans le même commit, sinon
le cache ressert l'ancien texte.

**Défauts connus**, écrits en `@note « DÉFAUT CONNU »` dans les en-têtes et non corrigés (la documentation ne change
pas le code) : `NkSLResolvedType::IsScalar` et `IsVector` (l'énumération entrelace scalaires et vecteurs),
`NkSLSymbolTable::BinaryResultType` (`op >= "<="` compare des chaînes : `^`, `|`, `>>` typés bool), `NkSLSymbolTable`
sans destructeur, `NkSLShaderLibrary::HotReload` (compte toutes les entrées), `GetSpirvWordsCopy` (déborde si la
taille n'est pas un multiple de 4).

**Noms en anglais.** Les tables sont `Tools/EnglishNaming/tables/rename_NKSL.tsv` (les noms),
`rename_NKSL_enum.tsv` puis `rename_NKSL_enum2.tsv` (les valeurs d'énumération, `NK_<Type>_<Mots>`). Les sections
plus bas datent d'avant cette refonte ; leurs valeurs d'énumération qualifiées sont remises aux noms actuels (par
exemple `NkSLStage::NK_SLStage_Vertex`), le reste se lit dans les en-têtes.

---

Système de langage de shader cross-platform pour NKEngine.  
**Un source → sept cibles** : GLSL (OpenGL), GLSL (Vulkan), SPIR-V, HLSL DX11 (SM5), HLSL DX12 (SM6+), MSL, C++ (software rasterizer).

---

## Nouveautés v4.0

### Nouveaux backends

| Cible | Enum | Compilateur | Cas d'usage |
|---|---|---|---|
| GLSL Vulkan 4.50+ | `NK_SLTarget_GLSL_Vulkan` | glslang | `layout(set=N, binding=M)`, subpassInput, push_constant |
| HLSL SM5 (DX11) | `NK_SLTarget_HLSL_DX11` | fxc.exe | Renommage de l'ancien `NK_HLSL` |
| HLSL SM6+ (DX12) | `NK_SLTarget_HLSL_DX12` | dxc.exe | register spaceN, wave ops, bindless SM6.6 |

### Bugs corrigés

| Bug | Fichier | Correction |
|---|---|---|
| Cache O(n) — `NkVector` + recherche linéaire | `NkSLCompiler.cpp` | `NkUnorderedMap<uint64, NkSLCacheEntry>` → O(1) |
| Singleton non thread-safe (`if (!gCompiler)`) | `NkSLIntegration.cpp` | `std::call_once` + `std::once_flag` |
| `glslang::InitializeProcess()` non protégé | `NkSLCompiler.cpp` | `std::call_once` |
| `NkSLShaderLibrary::Get()` sans mutex | `NkSLCompiler.cpp` | `NkSLMutexLock` sur toutes les lectures |
| `Preprocess()` sans garde d'inclusion | `NkSLCompiler.cpp` | `NkVector<NkString>* includedFiles` + `#pragma once` |
| `HashSource()` incomplet | `NkSLCompiler.cpp` | Inclut `glslVulkanVersion`, `hlslShaderModelDX12`, `dx12DefaultSpace` |
| SPIR-V généré depuis GLSL OpenGL | `NkSLCompiler.cpp` | SPIR-V généré depuis `NK_GLSL_VULKAN` (set/binding corrects) |

---

## Architecture

```
NkSL source (.nksl)
        │
        ▼
  NkSLLexer          — tokenisation
        │
        ▼
  NkSLParser         — AST récursif descendant
        │
        ▼
  NkSLCodeGen_*      — génération de code par cible
   ├── NkSLCodeGenGLSL          → OpenGL 4.30+  (layout(binding=))
   ├── NkSLCodeGenGLSLVulkan    → Vulkan GLSL 4.50+ (layout(set=N, binding=M))  ← NOUVEAU
   ├── SPIR-V                   → via glslang (depuis GLSL Vulkan)
   ├── NkSLCodeGenHLSL_DX11     → HLSL SM5, fxc  (register(bN))
   ├── NkSLCodeGenHLSL_DX12     → HLSL SM6, dxc  (register(bN, spaceM))          ← NOUVEAU
   ├── NkSLCodeGen_MSL          → Metal 2+ (natif)
   ├── NkSLCodeGenMSLSpirvCross → Metal 2+ (via SPIRV-Cross)
   └── NkSLCodeGenCPP           → Software rasterizer
        │
        ▼
  NkSLCompiler       — pipeline complet + cache O(1) disque
        │
        ▼
  NkSLIntegration    — helpers NkIDevice::CreateShader()
```

---

## Syntaxe NkSL

La syntaxe est **GLSL-like** avec des annotations `@` pour les bindings.

```glsl
@binding(set=0, binding=0)
uniform MainUBO {
    mat4 model;
    mat4 view;
    mat4 proj;
    vec4 lightDirW;
    vec4 eyePosW;
} ubo;

@binding(set=0, binding=1)
uniform sampler2DShadow uShadowMap;

@location(0) in  vec3 aPos;
@location(1) in  vec3 aNormal;
@location(2) in  vec3 aColor;

@location(0) out vec3 vWorldPos;
@location(1) out vec3 vNormal;
@location(2) out vec3 vColor;

@stage(vertex)
@entry
void vertMain() {
    vec4 wp   = ubo.model * vec4(aPos, 1.0);
    vWorldPos = wp.xyz;
    vNormal   = normalize(mat3(transpose(inverse(ubo.model))) * aNormal);
    vColor    = aColor;
    gl_Position = ubo.proj * ubo.view * wp;
}

@location(0) out vec4 fragColor;

@stage(fragment)
@entry
void fragMain() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(-ubo.lightDirW.xyz);
    float diff = max(dot(N, L), 0.0);
    fragColor  = vec4(diff * vColor, 1.0);
}
```

---

## Correspondances par cible

### Bindings uniforms

| NkSL source | GLSL OpenGL | GLSL Vulkan | HLSL DX11 | HLSL DX12 |
|---|---|---|---|---|
| `@binding(set=0, binding=1)` | `layout(binding=1)` | `layout(set=0, binding=1)` | `register(b1)` | `register(b1, space0)` |
| `@push_constant` | *(non supporté)* | `layout(push_constant)` | *(cbuffer b0)* | `ConstantBuffer<T> cb : register(b0, space0)` |
| `uniform sampler2D tex;` | `layout(binding=N) uniform sampler2D tex;` | `layout(set=S, binding=N) uniform sampler2D tex;` | `Texture2D tex_tex : register(tN); SamplerState tex_smp : register(sN);` | `Texture2D tex_tex : register(tN, space0); SamplerState tex_smp : register(sN, space0);` |

### Builtins vertex

| NkSL/GLSL | GLSL Vulkan | HLSL DX11/12 | MSL |
|---|---|---|---|
| `gl_VertexID` | `gl_VertexIndex` | `input._VertexID (SV_VertexID)` | `vertex_id [[vertex_id]]` |
| `gl_InstanceID` | `gl_InstanceIndex` | `input._InstanceID (SV_InstanceID)` | `instance_id [[instance_id]]` |
| `gl_Position` | `gl_Position` | `output._Position (SV_Position)` | `out.position [[position]]` |

### Wave intrinsics (DX12 SM6.0+ / SPIR-V)

| NkSL / GLSL subgroup | HLSL DX12 (SM6) |
|---|---|
| `subgroupSize()` | `WaveGetLaneCount()` |
| `subgroupElect()` | `WaveIsFirstLane()` |
| `subgroupAdd(x)` | `WaveActiveSum(x)` |
| `subgroupAll(x)` | `WaveActiveAllTrue(x)` |
| `subgroupAny(x)` | `WaveActiveAnyTrue(x)` |
| `subgroupBroadcast(x, i)` | `WaveReadLaneAt(x, i)` |
| `subgroupBallot(b)` | `WaveActiveBallot(b)` |

---

## Utilisation

### Cas simple — le bon target selon l'API

```cpp
// Initialiser le compilateur une seule fois au démarrage
NkSL::InitCompiler("./shader_cache");

// CreateShaderFromSource choisit automatiquement le bon target via ApiToTarget()
// OpenGL    → NK_SLTarget_GLSL
// Vulkan    → NK_SLTarget_SPIRV
// DX11      → NK_SLTarget_HLSL_DX11
// DX12      → NK_SLTarget_HLSL_DX12
// Metal     → NK_SLTarget_MSL
NkShaderHandle hShader = NkSL::CreateShaderFromSource(
    device,
    kPhongShader,
    { NkSLStage::VERTEX, NkSLStage::FRAGMENT },
    "PhongShadow"
);
```

### Choisir un target explicitement

```cpp
// GLSL pour Vulkan (texte lisible, pas de SPIR-V binaire)
auto res = compiler.Compile(source, NkSLStage::NK_SLStage_Vertex,
                             NkSLTarget::NK_SLTarget_GLSL_Vulkan);
printf("GLSL Vulkan:\n%s\n", res.source.CStr());

// HLSL SM5 pour DirectX 11
auto dx11 = compiler.Compile(source, NkSLStage::NK_SLStage_Vertex,
                              NkSLTarget::NK_SLTarget_HLSL_DX11);

// HLSL SM6 pour DirectX 12 — wave ops + spaces
NkSLCompileOptions dx12Opts;
dx12Opts.hlslShaderModelDX12  = 60; // SM6.0
dx12Opts.dx12DefaultSpace      = 0;
dx12Opts.dx12InlineRootSignature = false;
auto dx12 = compiler.Compile(source, NkSLStage::NK_SLStage_Vertex,
                              NkSLTarget::NK_SLTarget_HLSL_DX12, dx12Opts);
```

### DX12 avec bindless heap (SM6.6)

```cpp
NkSLCompileOptions opts;
opts.hlslShaderModelDX12 = 66;   // SM6.6
opts.dx12BindlessHeap    = true; // émet NKSL_TEX2D / NKSL_SAMPLER macros
opts.dx12DefaultSpace    = 0;

auto res = compiler.Compile(source, NkSLStage::NK_SLStage_Fragment,
                             NkSLTarget::NK_SLTarget_HLSL_DX12, opts);
// Le code généré contient :
// #define NKSL_TEX2D(idx)      ((Texture2D)ResourceDescriptorHeap[idx])
// #define NKSL_SAMPLER(idx)    ((SamplerState)SamplerDescriptorHeap[idx])
```

### GLSL Vulkan avec subpassInput

```cpp
// shader.nksl
// @binding(set=0, binding=0, input_attachment_index=0)
// uniform subpassInput uGBuffer;
// ...
// vec4 color = subpassLoad(uGBuffer);

auto res = compiler.Compile(source, NkSLStage::NK_SLStage_Fragment,
                             NkSLTarget::NK_SLTarget_GLSL_Vulkan);
// Émet : layout(input_attachment_index=0, set=0, binding=0) uniform subpassInput uGBuffer;
```

### DX12 avec root signature inline

```cpp
NkSLCompileOptions opts;
opts.hlslShaderModelDX12    = 60;
opts.dx12InlineRootSignature = true; // émet [RootSignature(...)] avant l'entry point
auto res = compiler.Compile(source, NkSLStage::NK_SLStage_Vertex,
                             NkSLTarget::NK_SLTarget_HLSL_DX12, opts);
```

### Compiler pour toutes les cibles en une passe

```cpp
auto multi = compiler.CompileAllTargets(source, NkSLStage::NK_SLStage_Vertex, {
    NkSLTarget::NK_SLTarget_GLSL,
    NkSLTarget::NK_SLTarget_GLSL_Vulkan,
    NkSLTarget::NK_SLTarget_SPIRV,
    NkSLTarget::NK_SLTarget_HLSL_DX11,
    NkSLTarget::NK_SLTarget_HLSL_DX12,
    NkSLTarget::NK_SLTarget_MSL,
}, opts, "phong");

if (multi.allSucceeded()) {
    // multi.results[0] = GLSL OpenGL
    // multi.results[1] = GLSL Vulkan
    // multi.results[2] = SPIR-V
    // multi.results[3] = HLSL DX11
    // multi.results[4] = HLSL DX12
    // multi.results[5] = MSL
    // multi.reflection = reflection partagée (AST parsé une seule fois)
}
```

### Vérifier les capacités disponibles

```cpp
auto caps = NkSLFeatureCaps::ForTarget(NkSLTarget::NK_SLTarget_HLSL_DX12, 66);
if (caps.waveIntrinsics)  printf("Wave ops disponibles\n");
if (caps.bindlessHeapSM66) printf("ResourceDescriptorHeap disponible (SM6.6)\n");
if (caps.meshShaders)     printf("Mesh shaders disponibles (SM6.5+)\n");

auto vkCaps = NkSLFeatureCaps::ForTarget(NkSLTarget::NK_SLTarget_GLSL_Vulkan);
if (vkCaps.pushConstants) printf("Push constants Vulkan disponibles\n");
if (vkCaps.subpassInput)  printf("subpassInput disponible\n");
```

---

## Configuration CMake

```cmake
add_subdirectory(Modules/Runtime/NKRHI/src/NKRHI/SL)
target_link_libraries(MyApp PRIVATE NkSL)
```

### Options

| Option | Défaut | Description |
|---|---|---|
| `NKSL_USE_GLSLANG` | ON | SPIR-V via glslang embarqué (standalone) |
| `NKSL_USE_SPIRV_CROSS` | ON | MSL via SPIRV-Cross embarqué |
| `NKSL_USE_SHADERC` | OFF | SPIR-V via shaderc (Vulkan SDK optionnel) |

---

## Limitations connues

1. **Tessellation MSL** : parsé, génération limitée (Metal 3 requis pour mesh shading).
2. **Atomic counters MSL** : non supportés.
3. **Subroutines GLSL** : non supportées.
4. **double en MSL** : automatiquement downgradé en `float`.
5. **Analyse sémantique incomplète** : les déclarations de variables non déclarées peuvent passer sans erreur.
6. **#define avec paramètres** : le préprocesseur ne supporte pas les macros paramétriques.
7. **`half` (FP16 natif, ajouté 2026-07-25)** : scalaire uniquement (pas de `hvec2/3/4`) ;
   conversions **toujours explicites** (`half(x)` / `float(x)`, pas d'implicite float↔half,
   à l'image du vrai GLSL `float16_t`). GLSL/GLSL-Vulkan → `float16_t` (+ `#extension
   GL_EXT_shader_explicit_arithmetic_types_float16` injectée si utilisé) ; SPIR-V → capacité
   `Float16` (émise par glslang) ; HLSL-DX11/DX12 et MSL → `half` natif. Backend C++ software
   rasterizer et bytecode NkSLVM : retombent sur `float32` (comme `double` sur MSL), non
   couverts par la validation actuelle (hors des 5 cibles GPU visées par cette passe).

---

## Roadmap

- [x] Type `half` (FP16) natif — GLSL/GLSL-Vulkan/SPIR-V/HLSL/MSL (2026-07-25, cf limitation 7 ci-dessus)
- [ ] Optimiseur IR (élimination du code mort, constant folding)
- [ ] Support WGSL (WebGPU)
- [ ] Analyse sémantique complète (type checking exhaustif)
- [ ] #define avec paramètres (préprocesseur complet)
- [ ] Specialization constants Vulkan (`layout(constant_id=N)`)
- [ ] Geometry shaders DX12 SM6
- [ ] Tests unitaires (corpus de shaders de référence)
- [ ] Vecteurs `hvec2/hvec3/hvec4` (FP16 vectoriel) — non fait dans cette passe (scalaire only)
- [ ] Validation `half` sur device GPU réel (Vulkan/GL) — bloquée tant qu'un palier NKAI tourne
      sur le GPU (cf `Kernel/AI/ROADMAP.md`, section FP16)

Mis à jour le 11/12/2026 d'après le code.
