// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file main.cpp
 * @brief NKCsCreateur : les outils du createur de personnages en ligne de commande (24/12/2026).
 *        Un executable a part : NKCharacterStudio (le visage, le rig, la source B) ne change pas. Lot 1 : les cheveux.
 * @details NKCsCreateur --meches <corps.obj> <coiffure.nkcoiffure> <sortie.nkmeches> [lignes.obj]
 *            NKCsCreateur --couleur-cheveux <eumelanine> <pheomelanine>
 *            NKCsCreateur --apercu-meches <corps.obj> <meches.nkmeches|cartes.obj|-> <sortie.ppm>
 * <face|profil|dos|trois> [taille] NKCsCreateur --cartes <corps.obj> <meches.nkmeches> <sortie.obj> [nombre de cartes]
 * [coiffure.nkcoiffure]   (lot 2, 25/12) Voir createur/README.md.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/Text/NkOutput.h"
#include "NKCsCreateur/NkCsApercu.h"
#include "NKCsCreateur/NkCsCartes.h"
#include "NKCsCreateur/NkCsModele.h"
#include "NKCsCreateur/NkCsMeches.h"

namespace {

	bool Egal(const char *a, const char *b) {
		while (*a && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}

	void Aide() {
		nkentseu::NkPrintfOutput(
			"NKCsCreateur, les outils du createur de personnages\n"
			"  --meches <corps.obj> <coiffure.nkcoiffure> <sortie.nkmeches> [lignes.obj]\n"
			"  --couleur-cheveux <eumelanine> <pheomelanine>\n"
			"  --apercu-meches <corps.obj> <meches.nkmeches|cartes.obj|-> <sortie.ppm> <face|profil|dos|trois> "
			"[taille]\n"
			"  --cartes <corps.obj> <meches.nkmeches> <sortie.obj> [nombre de cartes] [coiffure.nkcoiffure]\n"
			"  --modeler <corps.obj> <meches.nkmeches> <sortie.obj> [coiffure.nkcoiffure]\n"
			"  --apercu-modele <corps.obj> <forme.obj> <particules.nkmeches|-> <sortie.ppm> <face|profil|dos|trois> "
			"[taille]\n");
	}

} // namespace

int main(int argc, char **argv) {
	using namespace nkentseu;
	if (argc >= 5 && Egal(argv[1], "--meches"))
		return studio::NkCsMechesCommande(argv[2], argv[3], argv[4], argc >= 6 ? argv[5] : nullptr);
	if (argc >= 4 && Egal(argv[1], "--couleur-cheveux"))
		return studio::NkCsCouleurCommande(argv[2], argv[3]);
	if (argc >= 6 && Egal(argv[1], "--apercu-meches"))
		return studio::NkCsApercuCommande(argv[2], argv[3], argv[4], argv[5], argc >= 7 ? argv[6] : nullptr);
	if (argc >= 5 && Egal(argv[1], "--cartes"))
		return studio::NkCsCartesCommande(argv[2], argv[3], argv[4], argc >= 6 ? argv[5] : nullptr,
										  argc >= 7 ? argv[6] : nullptr);
	if (argc >= 5 && Egal(argv[1], "--modeler"))
		return studio::NkCsModelerCommande(argv[2], argv[3], argv[4], argc >= 6 ? argv[5] : nullptr);
	if (argc >= 7 && Egal(argv[1], "--apercu-modele"))
		return studio::NkCsApercuModeleCommande(argv[2], argv[3], argv[4], argv[5], argv[6],
												argc >= 8 ? argv[7] : nullptr);
	Aide();
	return 1;
}
