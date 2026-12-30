# NKCanvas

La couche graphique 2D de Nkentseu, à la manière de SFML : une fenêtre (`NkRenderWindow`) ou une texture
(`NkRenderTexture`) sert de cible, on y dessine des formes, des sprites, des textes et des tableaux de sommets, avec
une vue (caméra 2D) et un état de rendu (transformation, mode de mélange, texture, nuanceur). Le même code tourne sur
OpenGL (et OpenGL ES, WebGL), Vulkan, Direct3D 11, Direct3D 12, Metal et un rendu logiciel sur le processeur.

- Guide d'utilisation, avec des exemples : `USAGE.md`.
- Feuille de route et historique : `ROADMAP.md`.
- Documentation de l'API : les blocs `/** @brief ... */` des en-têtes, groupe `CanvasModule` (défini dans
  `src/NKCanvas/Core/NkGraphicsApi.h`).

## Ce que contient le module

| Dossier | Rôle |
|---|---|
| `src/NKCanvas/Core/` | Les contextes graphiques : description (`NkContextDesc`, `NkOpenGLDesc`), interface (`NkIGraphicsContext`), informations, choix de la carte (`NkGpuPolicy`), accès typé aux objets natifs. |
| `src/NKCanvas/Factory/` | `NkContextFactory` : crée le contexte graphique ou de calcul de l'API demandée. |
| `src/NKCanvas/Compute/` | `NkIComputeContext` : l'interface du calcul (compute shaders). |
| `src/NKCanvas/Backend/` | Une implémentation par API : contexte, contexte de calcul et moteur de rendu 2D (OpenGL, Vulkan, DirectX, Metal, logiciel). |
| `src/NKCanvas/Renderer/Core/` | Les types du rendu 2D, la transformation, la vue, l'interface des moteurs (`NkIRenderer2D`) et sa façade (`NkRenderer2D`), l'état de rendu, les objets dessinables. |
| `src/NKCanvas/Renderer/Batch/` | `NkBatchRenderer2D` : le regroupement des dessins en lots, commun aux moteurs. |
| `src/NKCanvas/Renderer/Shapes/` | Les formes : rectangle, cercle, polygone convexe, segment épais. |
| `src/NKCanvas/Renderer/Resources/` | Textures, polices, sprites et textes, planches de sprites, nuanceurs, matériaux, niveaux réduits. |
| `src/NKCanvas/Renderer/Targets/` | Les cibles de rendu : fenêtre, texture hors écran. |
| `src/NKCanvas/App/` | Les coquilles d'application (`NkCanvasApp`, `NkCanvasGuiApp`), l'écran d'ouverture, le logo de Rihen. |
| `src/NKCanvas/UI/` | Le pont qui dessine NKGui par NKCanvas (`NkGuiCanvasBackend`) ; `NkUICanvasBackend` (NKUI) est déprécié. |
| `tests/` | Les bancs du module (construits par `jenga`, sur ordinateur seulement). |

Les en-têtes sont entièrement documentés en français (30/12/2026).

## Limites connues (relevées pendant la documentation, non corrigées)

Lues dans le code, pas encore mesurées par un banc ; chacune sera corrigée avec son banc.

- `NkBatchRenderer2D::MapPixelToCoords` et `MapCoordsToPixel` : l'axe vertical est l'inverse de celui de
  `NkView2D::ToProjectionMatrix`, et la rotation de la vue comme le coin de la zone de dessin sont ignorés.
- `NkText` : `SetFillColor` ne marque pas la géométrie à refaire ; le contour (`SetOutlineColor`,
  `SetOutlineThickness`) n'est pas dessiné ; italique, souligné et barré sont ignorés ; `FindCharacterPos` rend 0.
- `NkTexture` : `SetFilter` et `SetWrap` réglés avant un chargement ne sont pas appliqués ; `CopyToImage` et
  `GetWhiteTexture` ne sont pas écrits.
- Rendu logiciel (`NkSoftwareFramebuffer`) : `FillRect` ignore la profondeur ; une composante de couleur qui vaut 1
  est prise pour une valeur normalisée et devient 255 dans `FillTriangleInterpolated`.
- iOS : le contexte OpenGL (`InitEAGL`) n'est pas écrit.
