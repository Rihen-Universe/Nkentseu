/**
 * @file document_et_plan.cpp
 * @brief Exemple de la documentation (NKGraph) : un document de plusieurs graphes. Un groupe défini une fois, une instance
 *        posée dans le graphe principal, le plan aplati où instances et frontières ont disparu, et le refus d'une boucle de
 *        groupes. Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à
 *        document_et_plan.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKGraph/NkGraphDocument.h"
#include "NKGraph/NkGraphGroup.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::graph;

int main() {
	// [extrait:groupe]
	// Le groupe « eclaircir » : sa frontière intérieure est faite d'un noeud d'ENTRÉE et d'un noeud de SORTIE.
	// Chaque graphe tient son propre registre de types.
	NkGraphDocument doc;
	const uint32 principal = doc.AddGraph("principal");
	const uint32 groupe = doc.AddGraph("eclaircir");
	{
		NkNodeGraph &g = doc.GraphAt(groupe);
		const NkTypeId couleur = g.RegisterType("rendu::couleur");
		const NkNodeId entree = g.AddNode(NK_NODE_GROUP_IN, "Entree");
		g.AddSocket(entree, "c", couleur, NkSocketDir::NK_SocketDir_Output);
		const NkNodeId eclaircir = g.AddNode("rendu.eclaircir", "Eclaircir");
		g.AddSocket(eclaircir, "c", couleur, NkSocketDir::NK_SocketDir_Input);
		g.AddSocket(eclaircir, "c", couleur, NkSocketDir::NK_SocketDir_Output);
		const NkNodeId sortie = g.AddNode(NK_NODE_GROUP_OUT, "Sortie");
		g.AddSocket(sortie, "c", couleur, NkSocketDir::NK_SocketDir_Input);
		g.Connect(entree, "c", eclaircir, "c");
		g.Connect(eclaircir, "c", sortie, "c");
	}
	// [/extrait]

	// [extrait:instance]
	// L'instance reçoit ses sockets de la frontière du groupe : l'entrée « c » et la sortie « c ».
	NkNodeId instance = NK_NODE_INVALID;
	const NkGroupError pose = NkPlaceInstance(doc, principal, "eclaircir", &instance);
	NkPrintln("pose de l'instance : {}", NkGroupErrorName(pose));
	{
		NkNodeGraph &g = doc.GraphAt(principal);
		const NkTypeId couleur = g.FindType("rendu::couleur");
		const NkNodeId source = g.AddNode("rendu.image", "Image");
		g.AddSocket(source, "c", couleur, NkSocketDir::NK_SocketDir_Output);
		const NkNodeId ecran = g.AddNode("rendu.sortie", "Ecran");
		g.AddSocket(ecran, "c", couleur, NkSocketDir::NK_SocketDir_Input);
		NkPrintln("Image -> instance : {}", NkLinkErrorName(g.Connect(source, "c", instance, "c")));
		NkPrintln("instance -> Ecran : {}", NkLinkErrorName(g.Connect(instance, "c", ecran, "c")));
	}
	doc.SetRoot(principal);
	// [/extrait]

	// [extrait:plan]
	// Le plan aplati : l'instance et la frontière ont disparu, chaque entrée pointe sur l'étape qui la produit.
	NkEvalPlan plan;
	NkPrintln("plan : {}, {} etapes", NkPlanErrorName(doc.BuildPlan(plan)), plan.Size());
	for (uint32 i = 0; i < plan.Size(); ++i) {
		const NkEvalStep &e = plan.steps[i];
		const NkNode *n = doc.GraphAt(e.graph).Find(e.node);
		NkPrintln("  {} : {} (graphe {}, profondeur {}, chemin {})", i, n->label, doc.GraphName(e.graph), e.depth,
				  e.path);
		for (uint32 k = 0; k < (uint32)e.inputs.Size(); ++k)
			NkPrintln("      entree {} <- etape {}", e.inputs[k].dstSocket, e.inputs[k].srcStep);
	}
	// [/extrait]

	// [extrait:boucle]
	// Poser « principal » à l'intérieur de « eclaircir » ferait une boucle : refusée tout de suite, sans rien poser.
	const uint32 avant = doc.GraphAt(groupe).NodeCount();
	NkPrintln("boucle : {}, noeuds du groupe avant {} apres {}", NkGroupErrorName(NkPlaceInstance(doc, groupe, "principal")),
			  avant, doc.GraphAt(groupe).NodeCount());
	// [/extrait]

	// [extrait:fichier]
	// Le document s'écrit en texte : chaque graphe garde le format .nkgraph d'un graphe seul.
	NkString texte;
	doc.Serialize(texte);
	NkGraphDocument relu;
	NkPrintln("relu : {}, graphes : {}, racine : {}", relu.Deserialize(texte.CStr()) ? "oui" : "non", relu.GraphCount(),
			  relu.GraphName(relu.Root()));
	// [/extrait]
	return 0;
}
