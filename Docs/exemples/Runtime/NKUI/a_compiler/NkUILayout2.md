<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemple non compilé de NkUILayout2.h

**Compilé le 26/12/2026** : `Docs/exemples/Runtime/NKUI/ui_disposition_json.cpp` (sortie dans `ui_disposition_json.attendu`,
zéro avertissement en `-Wall -Wextra`, trois courses identiques) écrit le JSON que produit `SaveToMemory` (les clés
décrites ci-dessous sont celles du programme) puis le recharge. NKUI est déprécié : son code n'a pas été touché, les
défauts relevés sont notés ici. **Défauts constatés (NON corrigés)** : (1) `LoadFromMemory` ne relit que les fenêtres,
jamais l'arrimage (le code dit « dock left as-is ») : après rechargement l'arbre d'arrimage est vide ; (2) il ignore sa
longueur, ne valide rien et rend TOUJOURS vrai, même pour un texte qui n'est pas du JSON ; (3) le commentaire de
`SaveToMemory` dit de libérer le tampon par `free()`, alors qu'il est alloué par `memory::NkAlloc` : le programme le
libère par `memory::NkFree` (un `free()` de la bibliothèque C fait planter).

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
