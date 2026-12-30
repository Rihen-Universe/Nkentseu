/**
 * @file bouton_pose.cpp
 * @brief Exemple de la documentation (NKGui) : un bouton immédiat posé sur un rectangle exact, sans fenêtre ni GPU.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à bouton_pose.attendu.
 *        NKGui produit la géométrie dans une liste de dessin ; un dorsal (NKCanvas, NKRHI) la rendrait à l'écran.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKGui/NKGui.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::nkgui;

int main() {
	// [extrait:poser]
	// Un contexte par instance d'interface ; ici, une vue de 800 x 600 sans fenêtre.
	NkGuiContext ctx;
	ctx.viewW = 800;
	ctx.viewH = 600;

	// La région de contenu, puis un rectangle posé : le prochain widget le prend tel quel.
	ctx.BeginLayout(NkRect{0.f, 0.f, 400.f, 400.f});
	ctx.DL().Reset();
	ctx.SetNextItemRect(NkRect{50.f, 60.f, 120.f, 30.f});

	// Le bouton se dessine et répond dans le même appel : sans souris, il n'est pas cliqué.
	const bool clique = Button(ctx, "Valider");
	const NkRect r = ctx.lastItemRect;
	NkPrintln("rectangle du bouton : {} {} {} {}", static_cast<int32>(r.x), static_cast<int32>(r.y),
			  static_cast<int32>(r.w), static_cast<int32>(r.h));
	NkPrintln("geometrie produite : {}", ctx.DL().idx.Size() > 0u);
	NkPrintln("clique sans souris : {}", clique);
	// [/extrait]

	// Le rectangle posé ne vaut qu'une fois : le widget suivant reprend le placement automatique.
	Button(ctx, "Suivant");
	const NkRect s = ctx.lastItemRect;
	NkPrintln("le suivant reprend le flux : {}", !(static_cast<int32>(s.x) == 50 && static_cast<int32>(s.y) == 60));
	return 0;
}
