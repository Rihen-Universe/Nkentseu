# NKRHI, hors service (rangé le 25/12/2026)

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

`NkISwapchain.h` vivait dans `src/NKRHI/Core/`. Il est rangé ici, sans aucune modification, parce qu'il ne compile
pas et que PERSONNE ne l'inclut :

- Il inclut `NkDescs.h` et définit une seconde fois `NkSwapchainDesc`, que `NkDescs.h` définit déjà : tout fichier qui
  l'inclurait s'arrêterait sur « redefinition of 'NkSwapchainDesc' ». L'analyse de NKRHI par le compilateur
  (contrôles de la documentation et des valeurs d'énumération) le comptait comme une erreur.
- Recherche du 25/12/2026 (git grep sur le superprojet et ses sous-modules, dont PV3DE et NkAnimaEditor) : aucune
  inclusion. Seule `src/NKRHI/NkRHI.h` le citait, dans une inclusion déjà en commentaire. Le reste ne cite que le
  nom de la classe : `NkIDevice.h` et `NKRenderer/Core/NkRendererImpl.h` la déclarent en avant et n'en gardent qu'un
  pointeur (`CreateSwapchain` rend `nullptr` par défaut), ce qui n'a pas besoin de cet en-tête.
- Hors de `src/`, il n'est ni compilé (les `files()` de NKRHI.jenga ne prennent que `src/`), ni dans le chemin
  d'inclusion, ni copié dans les kits.

Il n'est pas supprimé (règle de Rodolf : on déplace). Pour le faire revivre : retirer sa `NkSwapchainDesc` (garder
celle de `NkDescs.h`, et y reporter ce qui manque), corriger ses inclusions relatives (`NKRHI/Core/NkDescs.h`), le
remettre sous `src/NKRHI/Core/`, puis l'implémenter dans un backend avec un banc multi-fenêtre (ROADMAP.md,
« NkISwapchain multi-fenêtre »).
