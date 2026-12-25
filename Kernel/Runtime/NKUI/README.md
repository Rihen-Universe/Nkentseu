<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NKUI - Guide Complet de Maintenance et Integration

> **Dépréciée le 16/08/2026** : NKUI est remplacée par [NKGui](../NKGui/README.md) (noms 100 % Nkentseu, voir son README). Ce guide reste utile pour maintenir ce qui dépend encore de NKUI ; le code neuf utilise NKGui.

## En bref (24/12/2026)

**Rôle.** Une interface graphique en mode immédiat : le code de l'interface s'exécute à chaque image, et l'état qui
doit durer (identifiants, focus, défilements, fenêtres) vit dans des magasins internes.
- `NkUIContext` : l'état de l'image (entrées, identifiants, thème, piles de style, quatre couches de dessin) ;
- `NkUIDrawList` : les sommets, indices et commandes qu'un dorsal de rendu dessine (`NkUICPURenderer` en fournit un
  sans carte graphique) ;
- `NkUILayoutStack` et `NkUILayout` : la mise en page (rangées, colonnes, grilles, zones défilantes, partages) ;
- `NkUIFont`, `NkUIFontManager`, `NkUIFontBridge` : les polices, chargées par NKFont ;
- `NkUI` (`NkUIWidgets.h`) : les widgets (boutons, cases, curseurs, saisies, listes, arbres, tables, infobulles) ;
- `NkUIWindowManager`, `NkUIDockManager`, `NkUIMenu`, `NkUIAnimator` : fenêtres, ancrage, menus, animations ;
- `Tools/` : navigateur de fichiers, gizmo de transformation, viewport 3D.

L'en-tête unique est `NKUI/NKUI.h`. Chaque symbole public porte son bloc `@brief`, `@param`, `@return` ; les textes
longs sont dans le manuel du site (`Docs/site/fr/nkentseu/manuel/runtime/nkui-polices.md`, `nkui-viewport-3d.md`),
et les exemples non compilés des anciens commentaires d'en-tête, gardés tels quels, dans
`Docs/exemples/Runtime/NKUI/a_compiler/`.

**Dépendances.** `NKPlatform`, `NKCore`, `NKMemory`, `NKMath`, `NKThreading`, `NKLogger`, `NKContainers`, `NKEvent`,
`NKFont` (déclarées dans `NKUI.jenga`, en C++17). Le module ne compile que `src/**.cpp` : `NkUIMultiViewport.h` et
`.cpp`, à la racine du module, ne sont pas construits (ils incluent un `NkUINKRHIBackend.h` absent).

**Exemple compilé.** `Docs/exemples/Runtime/NKUI/liste_de_dessin.cpp` remplit une liste de dessin sans fenêtre et lit
ses commandes ; sa sortie attendue est `liste_de_dessin.attendu`.

**Défauts corrigés** le 25/12/2026, chacun avec son banc dans `tests/` (cible `NKUI_Tests`, un banc par défaut) :
- `NkUIContext::AnimateToward` était déclarée mais jamais définie ; elle fait maintenant comme `Animate`, sans
  rendre la valeur (`tests/TestAnimateToward.cpp`) ;
- `NkUIDrawList::AddEllipse` débordait son tableau local à partir de 256 segments ; borné à 255
  (`tests/TestEllipseSegments.cpp`) ;
- `NkUIDrawList::PopClipRect` dépilait un vrai niveau pour un `PushClipRect` au-delà du 32e (qui n'empile rien) ;
  ces Push sont maintenant comptés et leurs Pop ne dépilent rien (`tests/TestPileDecoupe.cpp`) ;
- `NkUIDrawList::AddImageRounded` ignorait son rayon ; elle arrondit maintenant les coins
  (`tests/TestImageArrondie.cpp`) ;
- `NkUIContentBrowser::LoadFolder` posait environ 1,6 Mo sur la pile ; le tableau est pris sur le tas
  (`tests/TestLoadFolderPile.cpp`) ;
- `NkUI::BeginSplitPane2` calculait mal la largeur du second panneau et ne le plaçait pas en partage horizontal ;
  il part maintenant du rectangle total gardé par `BeginSplit` (`tests/TestPartageDeux.cpp`) ;
- `NkUI::SliderFloat2` donnait au premier curseur l'identifiant « 0 », partagé par tous les SliderFloat2 d'une
  fenêtre ; il devient `<label>0` (`tests/TestSliderFloat2Ids.cpp`) ;
- `NkUICPURenderer::SavePNG` écrivait un fichier PPM ; elle écrit un vrai PNG au chemin donné, l'ancien écrivain
  est gardé sous `SavePPM` (`tests/TestSavePng.cpp`) ;
- `NkUI::SliderFloat2` posait son second curseur avec `SameLine`, qui dans un nœud ne fait que décaler de
  4 pixels depuis le début de la ligne : il recouvrait le premier (l'ancienne note parlait à tort d'une largeur
  nulle) ; les deux curseurs vont dans une rangée et se partagent la largeur (`tests/TestSliderFloat2Rangee.cpp`) ;
- `NkUI::Combo` ne défilait pas au-delà de 8 éléments, et les éléments masqués se cliquaient sous la liste ; elle
  défile à la molette, avec une barre, et seul ce qui est dans le cadre se survole (`tests/TestComboDefile.cpp`) ;
- `NkUIDrawList::AddText` et `AddTextWrapped` ne dessinaient rien (les étiquettes de `NkUIGizmo` et de
  `NkUIViewport3D` manquaient) ; ils dessinent avec une police du gestionnaire `fonts`, que `NkUIContext::Init`
  pose sur ses calques (`tests/TestAddText.cpp`) ;
- `NkUI::ColorPicker` ne réagissait à rien et lisait r, g et b comme teinte, saturation et valeur ; c'est un vrai
  sélecteur (roue : teinte par l'angle, saturation par la distance ; barre de valeur dessous)
  (`tests/TestColorPicker.cpp`) ;
- `NkUIFont::RenderTextWrapped` posait la ligne de base de la première ligne sur le haut du rectangle : le texte
  de `NkUI::TextWrapped` et d'`AddTextWrapped` sortait au-dessus, d'un ascendant (`tests/TestTexteRenvoye.cpp`).

**Défauts connus**, décrits dans les en-têtes et pas encore corrigés :
- `NkUIFontNKFont` est un bouchon (ses trois fonctions rendent faux) : charger par `NkUIFontManager`.

Ce document explique l architecture de `NKUI`, les responsabilites de chaque fichier, le cycle frame par frame, les points sensibles (focus, input, clipping, scroll, rendu), et une methode de debug pour corriger les bugs sans casser ce qui fonctionne.

## 1. Objectif de NKUI

`NKUI` est une UI immediate-mode:
- Le code UI est execute a chaque frame.
- L etat persistant est conserve dans des stores (ids, focus, animation, scroll, window states).
- Le rendu est sorti en `NkUIDrawList` (vertices + indices + draw commands) puis consomme par un renderer/backend.

Principes de separation:
- `NKUI` ne doit pas connaitre `NKFont` interne.
- `NKUI` ne doit pas connaitre `NKRHI` interne.
- Les adapters (comme `NkUINKRHIBackend`) font la traduction vers le GPU.

## 2. Architecture globale

Flux principal:
1. Remplir `NkUIInputState` depuis les events plateforme.
2. `ctx.BeginFrame(input, dt)`
3. Construire UI (`NkUIWidgets`, `NkUIWindow`, `NkUIMenu`, `NkUIDock`, etc.)
4. `ctx.EndFrame()`
5. Renderer/backend lit `ctx.layers[]` et emet les draw calls.

### Layers de draw

Ordre de rendu attendu:
- `LAYER_BG`
- `LAYER_WINDOWS`
- `LAYER_POPUPS`
- `LAYER_OVERLAY`

Regle critique:
- Un element interactif qui doit rester au dessus d un autre doit etre dans un layer plus haut.
- Ne pas dessiner des widgets normaux dans `OVERLAY` si cela masque popups/menus.

## 3. Etats UI importants

`NkUIContext` porte les etats critiques:
- `hotId`: widget survole.
- `activeId`: widget en interaction (drag/click maintenu).
- `focusId`: focus clavier.
- `currentWindowId`: fenetre en cours.
- `layers[]`: draw lists par couche.

Regles:
- `activeId` est prioritaire pendant un drag.
- Un clic ne doit pas activer plusieurs widgets.
- Les ids doivent etre stables frame a frame.

## 4. IDs et stabilite

Bonnes pratiques:
- Utiliser `"Label##id_unique"` si labels repetes.
- Les layouts doivent etre reinitialises correctement a chaque `Push`.
- Eviter toute dependance a un compteur stale d une frame precedente.

Symptomes d ids instables:
- un click agit sur un autre widget.
- combo/menu qui clignote ou se ferme instant.
- focus qui saute.

## 5. Input capture

Pipeline recommande:
- Widget actif d abord (capture stricte).
- Puis widget hovered.
- Puis fenetre ou background.

Fenetre top-most:
- Les inputs souris doivent aller a la fenetre au front (sauf capture active).
- Eviter propagation sur fenetres derriere.

## 6. Clipping et scissor

Deux niveaux:
1. Clip rect logique dans `NkUIDrawList` (`PushClipRect` / `PopClipRect`).
2. Scissor GPU applique par draw command `NK_UIDrawCmdType_Clip_Rect`.

Regles:
- Toujours equilibrer Push/Pop.
- Les popups doivent avoir leur clip propre.
- Le clip d une fenetre ne doit pas fuir vers la suivante.

## 7. Scroll

Sources de scroll:
- molette (meme sans scrollbar visible si autorise).
- drag du thumb.

Regles:
- clamp sur `[0, maxScroll]`.
- nested scroll: le scope interne consomme d abord la molette.
- espace horizontal avec scrollbar:
  - sans scrollbar: marge gauche == marge droite
  - avec scrollbar verticale: marge droite = marge gauche + largeur scrollbar

## 8. Rendu backend (adapter)

Le backend demo `NkUINKRHIBackend`:
- prend `NkUIContext` en entree,
- convertit en buffers GPU,
- applique viewport + scissor + texture binding,
- emet draw indexed.

Regle anti artefact importante:
- Eviter d ecraser un meme VBO/IBO plusieurs fois par layer dans une frame.
- Preferer upload unique par frame (geometrie concatenee), puis draw avec offsets.

## 9. Fonts, unicode, emoji

Chemin standard:
- UI demande rendu texte via `NkUIFont` abstrait.
- atlas glyphes upload via callback adapter.

Pour unicode/emoji:
- prevoir fallback fonts.
- definir ordre de fallback.
- gerer atlas dynamique et invalidation propre.

## 10. Textures UI

Deux usages:
- primitives UI (solid/gradient).
- images utilisateur (`texId` par draw command texturee).

Bonnes pratiques:
- garder `texId=0` pour la texture blanche fallback.
- binder texture seulement si `texId` change.
- sur Vulkan/DX12, ne pas detruire descriptor set tant que GPU peut encore l utiliser (retire queue/deferred free).

## 11. Debug checklist rapide

Quand un bug UI apparait:
1. Verifier IDs (`label##id`, collisions).
2. Verifier input capture (`activeId`, `focusId`, `hotId`).
3. Verifier draw command count par layer.
4. Verifier clip/scissor effectif.
5. Verifier ordre layers.
6. Verifier upload geometrie backend (pas d ecrasement inter-layer).
7. Verifier texture binding (`texId`, descriptor sets).

## 12. Checklist de validation multi backend

A executer sur OpenGL, Vulkan, DX11, DX12, Software:
- menus ouvrent/ferment correctement.
- combo selection unique.
- scroll vertical/horizontal.
- drag/resize windows.
- clipping contenu fenetre.
- texte lisible et aligne.
- aucun triangle parasite.

## 13. Carte des fichiers NKUI

### Noyau
- `NkUI.h`: include central public.
- `NkUIExport.h`: macros export/import.
- `NkUIMath.h/.cpp`: types et helpers math UI.
- `NkUITheme.h`: palettes, metrics, animation params.

### Etat et input
- `NkUIInput.h`: capture input frame.
- `NkUIContext.h/.cpp`: etat global frame + ids + styles + layers.
- `NkUIAnimation.h/.cpp`: helpers animation.

### Draw et rendu
- `NkUIDrawList.h/.cpp`: primitives, vertices, indices, draw commands.
- `NkUIRenderer.h/.cpp`: renderer CPU/reference.
- `NkUILayout2.h/.cpp`: renderer OpenGL de reference.

### Layout et widgets
- `NkUILayout.h/.cpp`: row/column/grid/scroll/split logic.
- `NkUIWidgets.h/.cpp`: widgets (button, slider, combo, table, etc.).

### Fenetres, menu, docking
- `NkUIWindow.h/.cpp`: window manager, z-order, move/resize, client clipping.
- `NkUIMenu.h/.cpp`: menubar, menu, menu items, popup/modal.
- `NkUIDock.h/.cpp`: docking nodes and dock operations.

### Adapter demo (hors module NKUI)
- `Applications/Sandbox/src/DemoNkentseu/Base04/NkUINKRHIBackend.h/.cpp`
  - backend RHI de demo,
  - interface de texture upload,
  - pipeline/scissor/descriptor/bind.

## 14. Strategie de modification sans regression

Toujours suivre:
1. Changer un seul axe a la fois.
2. Compiler `NKUI` puis `NkUIDemoNKEngine`.
3. Verifier menu + combo + scroll + drag window.
4. Verifier au moins 2 backends avant de continuer.

Commande build utilisee:
```powershell
jenga build --target NkUIDemoNKEngine
```

## 15. Notes pratiques pour futur debug

- Si un element disparait apres clic: verifier layer + clip + scissor.
- Si plusieurs items cliquent en meme temps: verifier id collision et capture.
- Si triangles parasites: verifier backend geometry upload/index offsets.
- Si texte carre blanc: verifier atlas/texture/font fallback.

---

Ce README est volontairement operationnel: il sert de reference de maintenance, pas seulement de presentation.

Mis à jour le 11/12/2026 d'après le code (avis de dépréciation seulement ; le corps du guide date de mai 2026 et n'a pas été revérifié).
