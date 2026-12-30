/**
 * @file graphe_de_noeuds.cpp
 * @brief Exemple de la documentation (NKGraph) : un graphe de noeuds à sockets typées. Tu enregistres tes types, tu poses
 *        des noeuds et des liens, tu lis la raison d'un refus, l'ordre d'évaluation, la validation, le fichier .nkgraph et
 *        l'annulation. Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à
 *        graphe_de_noeuds.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKGraph/NkNodeGraph.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::graph;

int main() {
	// [extrait:types]
	// Le coeur ne connaît aucun type métier : c'est toi qui les enregistres. Enregistrer deux fois le même nom
	// rend le même identifiant.
	NkNodeGraph g;
	const NkTypeId reel = g.RegisterType("math::reel");
	const NkTypeId couleur = g.RegisterType("rendu::couleur");
	const NkTypeId texte = g.RegisterType("texte");
	g.AllowConversion(reel, couleur);  // un réel peut alimenter une couleur, pas l'inverse
	NkPrintln("types : reel={}, couleur={}, encore reel={}", reel, couleur, g.RegisterType("math::reel"));
	NkPrintln("une couleur accepte un reel : {}, un reel accepte une couleur : {}",
			  g.Accepts(couleur, reel) ? "oui" : "non", g.Accepts(reel, couleur) ? "oui" : "non");
	// [/extrait]

	// [extrait:noeuds]
	// Un noeud a un type (une clé), un libellé, et des sockets nommées.
	const NkNodeId valeur = g.AddNode("math.constante", "Valeur");
	g.AddSocket(valeur, "sortie", reel, NkSocketDir::NK_SocketDir_Output);
	g.AddSocket(valeur, "retour", couleur, NkSocketDir::NK_SocketDir_Input);
	const NkNodeId teinte = g.AddNode("rendu.teinte", "Teinte");
	g.AddSocket(teinte, "entree", couleur, NkSocketDir::NK_SocketDir_Input);
	g.AddSocket(teinte, "sortie", couleur, NkSocketDir::NK_SocketDir_Output);
	const NkNodeId ecran = g.AddNode("rendu.sortie", "Ecran");
	g.AddSocket(ecran, "couleur", couleur, NkSocketDir::NK_SocketDir_Input);
	const NkNodeId titre = g.AddNode("texte.constant", "Titre");
	g.AddSocket(titre, "sortie", texte, NkSocketDir::NK_SocketDir_Output);
	g.SetProp(valeur, "valeur", NkValueReal(reel, 0.5f));
	NkPrintln("noeuds : {}, proprietes de Valeur : {}", g.NodeCount(), g.PropCount(valeur));
	// [/extrait]

	// [extrait:liens]
	// Connect rend une RAISON : l'interface peut dire pourquoi elle refuse.
	NkPrintln("Valeur -> Teinte : {}", NkLinkErrorName(g.Connect(valeur, "sortie", teinte, "entree")));
	NkPrintln("Teinte -> Ecran : {}", NkLinkErrorName(g.Connect(teinte, "sortie", ecran, "couleur")));
	NkPrintln("Teinte -> Valeur : {}", NkLinkErrorName(g.Connect(teinte, "sortie", valeur, "retour")));
	NkPrintln("Titre -> Ecran : {}", NkLinkErrorName(g.Connect(titre, "sortie", ecran, "couleur")));
	NkPrintln("Ecran -> Teinte : {}", NkLinkErrorName(g.Connect(ecran, "couleur", teinte, "entree")));
	NkPrintln("liens : {}", g.LinkCount());
	// [/extrait]

	// [extrait:ordre]
	// L'ordre d'évaluation : chaque producteur avant ceux qui le lisent.
	NkVector<NkNodeId> ordre;
	if (g.TopoSort(ordre))
		for (uint32 i = 0; i < (uint32)ordre.Size(); ++i)
			NkPrintln("  {} : {}", i, g.Find(ordre[i])->label);
	// [/extrait]

	// [extrait:validation]
	// Une valeur par défaut du mauvais type est ACCEPTÉE à la pose, puis signalée par la validation.
	g.SetSocketDefault(ecran, "couleur", NkSocketDir::NK_SocketDir_Input, NkValueText(texte, "rouge"));
	NkVector<NkGraphDiag> diags;
	const uint32 problemes = g.Validate(diags);
	NkPrintln("problemes : {}", problemes);
	for (uint32 i = 0; i < (uint32)diags.Size(); ++i)
		NkPrintln("  {} (noeud {})", NkGraphIssueName(diags[i].issue), diags[i].node);
	g.SetSocketDefault(ecran, "couleur", NkSocketDir::NK_SocketDir_Input, NkValueReal(couleur, 1.f));
	NkPrintln("apres correction : {}", g.Validate(diags));
	// [/extrait]

	// [extrait:fichier]
	// Le fichier .nkgraph est du texte ; le relire redonne le même graphe.
	NkString fichier;
	g.Serialize(fichier);
	NkNodeGraph relu;
	NkString erreur;
	const bool ok = relu.Deserialize(fichier.CStr(), &erreur);
	NkString encore;
	relu.Serialize(encore);
	NkPrintln("relu : {}, noeuds : {}, liens : {}, texte identique : {}", ok ? "oui" : "non", relu.NodeCount(),
			  relu.LinkCount(), encore == fichier ? "oui" : "non");
	NkPrintln("texte invalide : {} ({})", relu.Deserialize("bonjour", &erreur) ? "oui" : "non", erreur);
	NkPrintln("graphe vide apres le refus : {}", relu.NodeCount() == 0 ? "oui" : "non");
	// [/extrait]

	// [extrait:annuler]
	// Annuler et refaire : Reset une fois, puis Commit APRÈS chaque modification.
	NkGraphHistory histoire;
	histoire.Reset(g);
	g.RemoveNode(teinte);  // le noeud ET ses liens partent
	histoire.Commit(g);
	NkPrintln("apres suppression : {} noeuds, {} liens", g.NodeCount(), g.LinkCount());
	histoire.Undo(g);
	NkPrintln("apres annulation : {} noeuds, {} liens, a refaire : {}", g.NodeCount(), g.LinkCount(),
			  histoire.RedoDepth());
	// [/extrait]
	return 0;
}
