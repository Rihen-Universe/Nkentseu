<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemple non compilé de NkUILayout2.h

Déplacé le 24/12/2026 depuis le commentaire de `NkUILayoutSerializer::Save` dans
`Kernel/Runtime/NKUI/src/NKUI/NkUILayout2.h`. Cet exemple est FAUX : il ne correspond pas à ce qu'écrit
`NkUILayoutSerializer::SaveToMemory`. Il est gardé pour mémoire, pas pour s'en servir.

Ce que le code écrit vraiment (relevé dans `NkUILayout2.cpp`) :

- `"windows"` : une entrée par fenêtre, avec `name`, `x`, `y`, `w`, `h`, `open`, `collapsed`, `maximized` (toujours
  `false`) et `scrollY` ;
- `"dock"` : `root`, puis `"nodes"`, une entrée par nœud, avec `idx`, `type` (un entier, la valeur de
  `NkUIDockNodeType`), `ratio`, `c0`, `c1`, `parent`, `active` et `wins` (les noms des fenêtres de l'onglet).

L'ancien exemple, inchangé (clés `id`, `children`, `windows` dans les nœuds, `type` en texte : rien de cela n'existe) :

```json
{
  "windows": [
    {"name":"Propriétés","x":100,"y":100,"w":400,"h":300,
     "open":true,"collapsed":false,"scrollY":0.0}
  ],
  "dock": {
    "nodes": [
      {"id":0,"type":"splitH","ratio":0.5,"children":[1,2]},
      {"id":1,"type":"leaf","windows":["Propriétés","Console"],"active":0},
      {"id":2,"type":"leaf","windows":["Viewport"],"active":0}
    ],
    "root":0
  }
}
```
