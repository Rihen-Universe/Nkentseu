# NKRHI

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## En bref (24/12/2026)

**Rôle.** La couche d'accès au GPU de Nkentseu (« Render Hardware Interface ») : une seule interface,
`NkIDevice`, pour créer tampons, textures, échantillonneurs, nuanceurs, pipelines, passes et framebuffers, enregistrer
des commandes (`NkICommandBuffer`), les soumettre et présenter les images. Six dorsaux l'implémentent : OpenGL
(`Opengl/`, avec WebGL2 sous Emscripten et OpenGL 4.1 sous macOS), Vulkan (`Vulkan/`), DirectX 11 (`DirectX11/`),
DirectX 12 (`DirectX12/`), Metal (`Metal/`, Apple seulement) et un dorsal logiciel qui dessine au processeur
(`Software/`, sans carte graphique ni fenêtre). On obtient un périphérique par `NkDeviceFactory`. S'y ajoutent le
contexte de calcul (`NkComputeContext`), le pont NkSL (`SL/`), un traceur de rayons au processeur
(`Software/Trace/`) et des outils (`Tools/` : grille 3D, types du gizmo, bancs). `NKRenderer` se pose au-dessus.

**Dépendances.** `NKMath`, `NKTime`, `NKLogger`, `NKEvent`, `NKWindow`, `NKContainers`, `NKMemory`, `NKCore`,
`NKPlatform`, `NKThreading`, `NKFileSystem`, `NKSL` (déclarées dans `NKRHI.jenga` par `nkentseudependson`) ; selon
les options : `NKGlad`, `NKGLSlang`, `NKSPIRVCross` et le SDK Vulkan ; sous Windows, les bibliothèques système
`d3d11`, `d3d12`, `dxgi`, `dxguid`, `d3dcompiler`. Construction par Jenga depuis la racine. Utilisé par
`NKRenderer` et par 28 applications.

**Noms.** La documentation est en français : un bloc `/** @brief @param @return @note */` au-dessus de chaque
symbole public (vérifié par `Tools/EnglishNaming/nk_doc_format.py check`). Les noms du code ne sont PAS encore
passés en anglais : le renommage de NKRHI attend la fusion de ses modules requis (NKWindow d'abord), puis viendra
avec celui des valeurs d'énumération (`nk_enum_values.py`).

**Exemple** (`Docs/exemples/Runtime/NKRHI/premier_rendu_logiciel.cpp` : sans fenêtre ni carte graphique ; sa sortie
est comparée à `premier_rendu_logiciel.attendu`) :

```cpp
NkDeviceInitInfo init;
init.context = NkContextDesc::MakeSoftware(false); // un seul fil de rendu
init.api = init.context.api;
init.width = 8;
init.height = 8;
NkIDevice *device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_SOFTWARE, init);

// Une cible 8 x 8, une passe qui l'efface, un tampon de relecture.
NkTextureHandle cible = device->CreateTexture(NkTextureDesc::RenderTarget(8, 8, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm));
// ... passe, framebuffer et tampon de relecture : voir l'exemple complet.

NkICommandBuffer *cmd = device->CreateCommandBuffer();
cmd->Begin();
cmd->SetClearColor(0.5f, 0.5f, 0.5f, 1.f);       // avant BeginRenderPass
cmd->BeginRenderPass(passe, fb, NkRect2D(0, 0, 8, 8));
cmd->EndRenderPass();
cmd->CopyTextureToBuffer(cible, relecture, region);
cmd->End();
device->Submit(&cmd, 1);
device->WaitIdle();
device->ReadBuffer(relecture, pixels.Data(), 8 * 8 * 4); // 127 127 127 255 partout
```

## Défauts connus (relevés en documentant, code non touché)

Chacun est écrit dans le bloc du symbole concerné. Les plus graves :

- `SL/NkSLIntegration.cpp` garde dans `NkShaderStageDesc` un pointeur vers le texte d'un nuanceur compilé qui meurt
  à la fin de la boucle, puis appelle `CreateShader` : pointeur pendant.
- Le `CreateShader` du dorsal logiciel libère deux fois ce que donnent `AddSWVertex` et `AddSWFragment`.
- `Tools/Grid3D/NkGrid3D` prend des nuanceurs de lignes (attributs de sommets et `u_mvp`) pour un tracé sans
  sommets : la grille ne s'affiche pas ; ses constantes poussées font 240 octets pour 132 déclarés.
- `Software/NkSWFastPath.h` : un tracé de plus de 65 536 sommets déborde la réserve ; les tracés indirects ignorent la
  découpe et passent (x, y, largeur, hauteur) comme des coins.
- `Core/NkISwapchain.h` redéfinit `NkSwapchainDesc` (déjà dans `NkDescs.h`) : personne ne l'inclut.
- `Vulkan/NkVulkanDeviceData.h` est une ancienne copie que personne n'inclut ; plusieurs en-têtes incluent encore la
  bibliothèque standard ou la libc (`<string>`, `<cstring>`, `<cmath>`...) et `NkVulkanDevice.cpp` se sert de
  `std::vector` par l'en-tête précompilé.
- `Software/NkSWPixel.h` ne se compile pas seul (`NK_FORCE_INLINE` et `uint32` lui viennent de qui l'inclut) ;
  `Tools/Grid3D/NkGizmo3D.h` est vide.

## Documentation et traduction

- Chaque symbole public porte un bloc `/** @brief ... */` en français ; la traduction anglaise des résumés est dans
  `Docs/traductions/en/NKRHI.json` (clé : identifiant du symbole et empreinte du résumé français).
- L'extracteur `jenga docs api` lit chaque en-tête sans définitions : les en-têtes DirectX 11, DirectX 12 et Vulkan
  n'y donnent presque aucun symbole. Il coupe aussi l'octet final d'un « à » placé en fin de ligne d'un bloc : aucun
  bloc de ce module ne finit une ligne par « à ».

## Construction et tests

- Module décrit dans `NKRHI.jenga` ; en-tête précompilé `pch/pch.h`.
- Bancs : `Tools/NkBindingBench.h` (liaisons orphelines, erreurs du périphérique, effacement des tampons, objets
  vivants) et `Tools/NkAccelBench.h` (structures d'accélération), lancés par NKCraft (`NK_REALISTE=banc_...`).
- L'état détaillé de chaque brique est dans la [ROADMAP](ROADMAP.md).
