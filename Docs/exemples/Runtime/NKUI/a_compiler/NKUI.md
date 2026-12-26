<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NKUI.h

Déplacés le 24/12/2026 depuis le commentaire d'en-tête de `Kernel/Runtime/NKUI/src/NKUI/NKUI.h` (la présentation des sessions et l'« usage complet »). Rien ici n'est compilé, et le
texte est en partie PÉRIMÉ (noms de fonctions et signatures qui n'existent plus, dépendances oubliées) : chaque
fragment est à vérifier contre l'en-tête avant usage. Les compiler et les ranger avec les exemples compilés du
module reste à faire ; `liste_de_dessin.cpp`, à côté, l'est déjà.

**Compilé le 26/12/2026** : `Docs/exemples/Runtime/NKUI/ui_point_entree.cpp` (sortie dans `ui_point_entree.attendu`, zéro
avertissement en `-Wall -Wextra`, trois courses identiques, avec contre-épreuve : aucune forme redessinée avant
`SetShapeOverride`) joue l'« usage complet » sur une vue de 320 x 200, sans fenêtre ni carte graphique. NKUI est déprécié
(remplacé par NKEditorKit et NKGui) : son code n'a pas été touché. Corrections de la page d'après le vrai code :
l'en-tête s'inclut par `NKUI/NKUI.h` (pas `NKUI/NkUI.h`) ; `fonts.Default()` demande d'abord `polices.Init()` ;
`NkUIWindow::Begin` prend `(ctx, wm, dl, font, ls, nom, &ouverte, drapeaux)` (la liste de dessin AVANT la police) et
`End(ctx, wm, dl, ls)` ; `dock.Update(ctx, wm)` n'existe pas : l'arrimage se suit par `dock.BeginFrame(ctx, wm, dl, font)`
avant les fenêtres et se dessine par `dock.Render(ctx, dl, font, wm, ls)` ; les drapeaux d'une fenêtre sont
`NkUIWindowFlags::NK_UIWindowFlags_...` (il n'y a pas de `Dockable`) ; `NkUIMenu::EndMenu(ctx)` ne prend pas la liste de
dessin ; le type d'un widget s'écrit `NkUIWidgetType::NK_UIWidgetType_Button` ; `SetShapeOverride` prend une fonction
SANS capture (`void(*)(NkUIShapeOverrideCtx &)`) ; les gros objets (contexte, polices, gestionnaires, rendu) vivent sur
le tas ; le journal global écrit des messages d'information (le programme le coupe par `logger.SetEnabled(false)`).
Le point d'entrée ne compile que si le journal global est celui du dépôt à jour (une ancienne bibliothèque de journal
faisait planter `logger`).

## L'ancien commentaire, tel quel

```cpp
/**
 * @File    NkUI.h
 * @Brief   Include unique NkUI — bibliothèque UI complète v1.0.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 *
 * ═══════════════════════════════════════════════════════════════════════════
 *  NkUI — système UI immédiat-mode, sans dépendances, offline + realtime
 * ═══════════════════════════════════════════════════════════════════════════
 *
 * @Session 1 — Core
 *   NkUIExport    — types, couleurs RGBA, géométrie 2D
 *   NkUIInput     — abstraction input platform-agnostic (clavier, souris, touch)
 *   NkUITheme     — thèmes complets (couleurs, métriques, fonts, animations)
 *                   4 thèmes prédéfinis : Default, Dark, Minimal, HighContrast
 *   NkUIDrawList  — toutes les primitives : rect, cercle, ellipse, arc, bézier,
 *                   path SVG-like, image, texte, clip rect, widget helpers
 *   NkUIContext   — état global : IDs (FNV-1a), animations smooth, style stack,
 *                   shape overrides, layout cursor, 4 layers de DrawLists
 *   NkUIRenderer  — interface abstraite + NkUICPURenderer (offline, sans GPU)
 *
 * @Session 2 — Layout + Font + Widgets
 *   NkUILayout    — Row/Column/Grid/Group/Scroll/Split + contraintes flex
 *   NkUIFont      — police bitmap 6×10 embarquée (0 dépendance), atlas, mesure
 *   NkUIWidgets   — 27 widgets : Button, Checkbox, Toggle, Radio, SliderFloat/Int,
 *                   DragFloat/Int, InputText/Int/Float/Multiline, Combo, ListBox,
 *                   ProgressBar, ColorButton, TreeNode, Table, Text, Tooltip...
 *
 * @Session 3 — Fenêtres + Docking
 *   NkUIWindow    — fenêtres flottantes : titre, fermeture, minimisation,
 *                   maximisation, drag, resize 6 axes, scroll, collapse,
 *                   z-order, animation, BeginChild, SetNextPos/Size
 *   NkUIDock      — docking complet : arbre binaire split/leaf, drag & drop,
 *                   dropzones visuelles, tabs multiples, detach, splitters
 *
 * @Session 4 — MenuBar, Animations, ColorPicker, SaveLayout, OpenGL
 *   NkUIMenu      — MenuBar, Menu déroulant, MenuItem (raccourcis, checkmarks),
 *                   ContextMenu (clic droit), BeginPopup, BeginModal
 *   NkUIAnimation — 22 fonctions d'easing (Linear, Quad, Cubic, Elastic,
 *                   Bounce, Back...), NkUITween pool, effets : Shake, Pulse,
 *                   FadeIn/Out, SlideIn, Bounce
 *   NkUILayout2   — ColorPicker complet (carré SV, barre hue, barre alpha,
 *                   sliders RGBA, input hex), SaveLayout/LoadLayout JSON,
 *                   NkUIFontNKFont (intégration NKFont TTF/OTF/WOFF),
 *                   NkUIOpenGLRenderer (GPU OpenGL 3.3+ Core Profile)
 *
 * ═══════════════════════════════════════════════════════════════════════════
 *  Usage complet
 * ═══════════════════════════════════════════════════════════════════════════
 *
 * @code
 *   #include "NKUI/NkUI.h"
 *   using namespace nkentseu;
 *
 *   // Initialisation
 *   NkUIContext ctx;        ctx.Init(1280, 720);
 *   ctx.SetTheme(NkUITheme::Dark());
 *   NkUIFontManager fonts;  fonts.Init();
 *   NkUIFont* font = fonts.Default();
 *   NkUIWindowManager wm;   wm.Init();
 *   NkUIDockManager dock;   dock.Init({0,25,1280,695});
 *   NkUIAnimator anim;
 *   NkUILayoutStack ls;
 *
 *   // Renderer (CPU offline ou OpenGL GPU)
 *   NkUICPURenderer renderer;   renderer.Init(1280, 720);
 *   // OU : NkUIOpenGLRenderer glr; glr.Init(1280, 720); // avec -DNKUI_WITH_OPENGL
 *
 *   float val=0.5f; char name[64]=""; bool open=true;
 *   NkColor color={80,160,255,255};
 *
 *   while(running) {
 *       // --- Input ---
 *       NkUIInputState input; // ... remplir depuis SDL/GLFW/Win32/etc. ...
 *       anim.Update(input.dt);
 *
 *       // --- Frame ---
 *       ctx.BeginFrame(input, 0.016f);
 *       wm.BeginFrame(ctx);
 *
 *       // Fond
 *       ctx.layers[0].AddRectFilled({0,0,1280,720}, ctx.theme.colors.bgPrimary);
 *
 *       // ── MenuBar ─────────────────────────────────────────────────────────
 *       if(NkUIMenu::BeginMenuBar(ctx, *ctx.dl, *font, {0,0,1280,25})) {
 *           if(NkUIMenu::BeginMenu(ctx, *ctx.dl, *font, "Fichier")) {
 *               if(NkUIMenu::MenuItem(ctx, *ctx.dl, *font, "Nouveau", "Ctrl+N")) {}
 *               NkUIMenu::Separator(ctx, *ctx.dl);
 *               if(NkUIMenu::MenuItem(ctx, *ctx.dl, *font, "Quitter")) running=false;
 *               NkUIMenu::EndMenu(ctx);
 *           }
 *           NkUIMenu::EndMenuBar(ctx);
 *       }
 *
 *       // ── Fenêtres ─────────────────────────────────────────────────────────
 *       if(NkUIWindow::Begin(ctx, wm, ls, *font, "Propriétés", &open,
 *                             NkUIWindowFlags::Dockable)) {
 *           NkUI::Text(ctx, ls, *ctx.dl, *font, "Couleur :");
 *           NkUIColorPickerFull::Draw(ctx, *ctx.dl, *font, ls, "##col", color);
 *           NkUI::Separator(ctx, ls, *ctx.dl);
 *           NkUI::SliderFloat(ctx, ls, *ctx.dl, *font, "Valeur", val, 0, 1);
 *           NkUI::InputText(ctx, ls, *ctx.dl, *font, "Nom", name, sizeof(name));
 *       }
 *       NkUIWindow::End(ctx, wm, ls);
 *
 *       // ── Dock ─────────────────────────────────────────────────────────────
 *       dock.Update(ctx, wm);
 *
 *       ctx.EndFrame();
 *       wm.EndFrame(ctx);
 *
 *       // ── Rendu ────────────────────────────────────────────────────────────
 *       renderer.BeginFrame(1280, 720);
 *       renderer.Submit(ctx);
 *       renderer.EndFrame();
 *       // renderer.GetPixels() → RGBA32 1280×720
 *
 *       // ── Sauvegarde layout ─────────────────────────────────────────────────
 *       // NkUILayoutSerializer::Save(wm, dock, "layout.json");
 *   }
 * @endcode
 *
 * ═══════════════════════════════════════════════════════════════════════════
 *  ShapeOverride — formes entièrement personnalisées
 * ═══════════════════════════════════════════════════════════════════════════
 *
 * @code
 *   // Bouton hexagonal — remplace le fond par défaut, garde l'interaction
 *   ctx.SetShapeOverride(NkUIWidgetType::Button,
 *     [](NkUIShapeOverrideCtx& s) {
 *       const NkVec2 c = {s.rect.x + s.rect.w*0.5f, s.rect.y + s.rect.h*0.5f};
 *       const float32 r = s.rect.h * 0.5f;
 *       NkVec2 pts[6];
 *       for(int i=0;i<6;++i) {
 *           pts[i] = {c.x + r*cosf(i*3.14159f/3),
 *                     c.y + r*sinf(i*3.14159f/3)};
 *       }
 *       const bool hov = HasState(s.state, NkUIWidgetState::Hovered);
 *       s.dl->AddConvexPolyFilled(pts, 6,
 *           hov ? s.theme->colors.accentHover : s.theme->colors.accent);
 *   });
 * @endcode
 *
 * ═══════════════════════════════════════════════════════════════════════════
 *  Compilation
 * ═══════════════════════════════════════════════════════════════════════════
 *
 *  Sources à compiler :
 *    NkUIContext.cpp  NkUIDrawList.cpp  NkUIFont.cpp     NkUILayout.cpp
 *    NkUIRenderer.cpp NkUIWidgets.cpp  NkUIWindow.cpp   NkUIDock.cpp
 *    NkUIMenu.cpp     NkUIAnimation.cpp NkUILayout2.cpp NkUIMath.cpp
 *
 *  Options :
 *    -DNKUI_WITH_OPENGL   Active NkUIOpenGLRenderer (nécessite OpenGL 3.3+)
 *    -DNKUI_WITH_NKFONT   Active NkUIFontNKFont (nécessite NKFont)
 *    -DNKUI_BUILD_DLL     Export DLL (Windows)
 *    -DNKUI_USE_DLL       Import DLL (Windows)
 */
```
