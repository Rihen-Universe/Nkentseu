# NKGraph

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref (24/12/2026)

**Rôle.** Le graphe de nœuds de Nkentseu, sans aucun type métier : des nœuds à sockets typées, des liens qui
refusent en disant pourquoi (cycle, type incompatible, sens invalide), l'ordre d'évaluation, la validation, le
fichier texte `.nkgraph` relu à l'identique, et l'annulation (`NkGraphHistory`). `NkGraphDocument` ajoute les graphes
imbriqués (un nœud composite qui en ouvre un autre) et le plan d'évaluation en profondeur ; `NkGraphGroup.h`
regroupe une sélection en un composite et la dégroupe. Ce cœur (`src/NKGraph/`) n'a que des en-têtes.

`src/NKTexture/` est la première application du graphe : les textures nodales (le document et son langage de
commandes, le catalogue des nœuds et leurs calculs, la pile de calques, l'atelier sans écran et l'assistant IA). Ses
sources `.cpp` sont construites aujourd'hui par `Applications/NkTexGrapheBanc`.

**Dépendances.** Cœur : `NKContainers` et `NKCore` (et, par eux, `NKMemory`, `NKPlatform`) ; `NkNodeGraphIO.inl`
appelle `snprintf` et `strtod` de la bibliothèque C (aucun `std::`). NKTexture ajoute `NKMath`, `NKThreading`,
`NKFileSystem`, `NKImage`, `NKTime` et `NKConverse`. NKGraph n'a pas encore de projet Jenga à lui : un programme
ajoute `Kernel/Runtime/NKGraph/src` à ses chemins d'inclusion.

**Documentation.** Les blocs `@brief` sont dans les en-têtes ; le long est dans `Docs/reference/fr/NKGraph/`
(`NkNodeGraph.md`, `NkGraphDocument.md`, `NkGraphHistory.md`).

**Exemple.** `Docs/exemples/Runtime/NKGraph/graphe_de_noeuds.cpp` (et `document_et_plan.cpp`) : compilé sans
avertissement, lié aux bibliothèques de la fondation, exécuté depuis la racine, et sa sortie comparée à
`graphe_de_noeuds.attendu` (la contre-épreuve qui attend « ok » au lieu de « cycle » échoue). Un extrait :

```cpp
#include "NKGraph/NkNodeGraph.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::graph;

int main() {
	NkNodeGraph g;
	const NkTypeId reel = g.RegisterType("math::reel");
	const NkTypeId couleur = g.RegisterType("rendu::couleur");
	g.AllowConversion(reel, couleur);  // un réel peut alimenter une couleur, pas l'inverse

	const NkNodeId valeur = g.AddNode("math.constante", "Valeur");
	g.AddSocket(valeur, "sortie", reel, NkSocketDir::NK_SocketDir_Output);
	g.AddSocket(valeur, "retour", couleur, NkSocketDir::NK_SocketDir_Input);
	const NkNodeId teinte = g.AddNode("rendu.teinte", "Teinte");
	g.AddSocket(teinte, "entree", couleur, NkSocketDir::NK_SocketDir_Input);
	g.AddSocket(teinte, "sortie", couleur, NkSocketDir::NK_SocketDir_Output);

	// Connect rend une RAISON : l'interface peut dire pourquoi elle refuse.
	NkPrintln("Valeur -> Teinte : {}", NkLinkErrorName(g.Connect(valeur, "sortie", teinte, "entree")));  // ok
	NkPrintln("Teinte -> Valeur : {}", NkLinkErrorName(g.Connect(teinte, "sortie", valeur, "retour")));  // cycle
	return 0;
}
```

**À savoir (relevé le 24/12/2026, non corrigé : la documentation ne change pas le code).**
`NkNodeGraph::Clear()` ne vide pas les définitions des types composites ; `NkGraphDocument::Deserialize` ne regarde
pas le résultat de la relecture de chaque graphe intérieur. Les deux sont décrits dans `Docs/reference/fr/NKGraph/`.
