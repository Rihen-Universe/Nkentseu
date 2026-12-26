<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkGuiWidgets.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKGui/src/NKGui/Widgets/NkGuiWidgets.h`, où ils étaient en commentaire.
**Compilés le 26/12/2026** : le programme `Docs/exemples/Runtime/NKGui/widgets_glisser_table.cpp` (sortie dans
`widgets_glisser_table.attendu`, sans fenêtre : le contexte est piloté image par image, la souris simulée par
`ctx.input`) joue les deux exemples avec leur contre-épreuve (lâcher hors cible : rien livré ; table sans colonne :
pas ouverte). Zéro avertissement en `-Wall -Wextra`, trois courses identiques.

Corrections de la page d'après le vrai code : les drapeaux de table s'écrivent `NkGuiTableFlags::NK_GuiTableFlags_Borders`,
`NK_GuiTableFlags_Row_Bg` (et non `RowBg`) et `NK_GuiTableFlags_Resizable` ; les fonctions sont dans
`nkentseu::nkgui` ; `NkEntityId` et `Reparent` sont ceux de l'application (le programme les remplace par un entier) ;
`BeginDragSource(ctx)` et `BeginDropTarget(ctx)` s'appellent juste après un widget (forme widget), il existe aussi
la forme à zone explicite `(ctx, id, rect)`.

## Exemple 1 : glisser-déposer (17/08/2026)

La bibliothèque porte l'état, gère le survol, le fantôme et la livraison ; l'application déclare. Source et cible se
posent juste **après** leur widget.

```cpp fragment
// source : juste APRES le widget source
if (BeginDragSource(ctx)) {
    SetDragPayload(ctx, "entity", &id, sizeof(id), node->name);
    EndDragSource(ctx);
}
// cible : juste APRES le widget cible
if (BeginDropTarget(ctx)) {
    if (const void *p = AcceptDragPayload(ctx, "entity"))
        Reparent(*(const NkEntityId *)p, myId);
    EndDropTarget(ctx);
}
```

## Exemple 2 : une table à trois colonnes

```cpp fragment
if (BeginTable(ctx, "t", 3, NkGuiTableFlags::NK_GuiTableFlags_Borders | NkGuiTableFlags::NK_GuiTableFlags_Row_Bg | NkGuiTableFlags::NK_GuiTableFlags_Resizable)) {
    TableSetupColumn(ctx, "Nom", 0);     // 0 = colonne étirable
    TableSetupColumn(ctx, "Type", 90);   // largeur fixe en px
    TableSetupColumn(ctx, "Taille", 70);
    TableHeadersRow(ctx);
    for (…) {
        TableNextRow(ctx);
        TableNextColumn(ctx); Text(ctx, nom);
        TableNextColumn(ctx); Text(ctx, type);
        TableNextColumn(ctx); Text(ctx, taille);
    }
    EndTable(ctx);
}
```
