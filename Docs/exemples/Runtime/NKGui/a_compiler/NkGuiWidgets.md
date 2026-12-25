<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkGuiWidgets.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKGui/src/NKGui/Widgets/NkGuiWidgets.h`, où ils étaient en commentaire.
Rien ici n'est compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les
exemples compilés du module reste à faire.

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
if (BeginTable(ctx, "t", 3, Borders | RowBg | Resizable)) {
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
