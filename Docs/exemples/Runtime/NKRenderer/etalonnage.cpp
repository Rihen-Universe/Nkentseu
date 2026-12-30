/**
 * @file etalonnage.cpp
 * @brief Exemple de la documentation (NKRenderer) : l'étalonnage des couleurs (NkColorGrading.h). Neutre par défaut, un
 *        préréglage appliqué à un gris moyen, une table .cube lue depuis un texte, puis la table cuite que lisent la carte
 *        (pp_tonemap) et le traceur final. Compilé et exécuté à chaque construction de la documentation ; sa sortie est
 *        comparée à etalonnage.attendu. Les couleurs s'écrivent en millièmes (des entiers : la même sortie partout).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/PostProcess/NkColorGrading.h"
#include "NKContainers/String/NkPrint.h"

namespace {
	nkentseu::int32 Milliemes(nkentseu::float32 v) {
		return (nkentseu::int32)(v * 1000.f + 0.5f);
	}
} // namespace

int main() {
	using namespace nkentseu;
	using namespace nkentseu::renderer;

	// [extrait:neutre]
	// Les valeurs par défaut ne changent rien : l'étalonnage n'est alors PAS appliqué (le rendu reste au bit).
	NkColorGrading e;
	NkPrintln("par defaut : {}", e.IsNeutral() ? "neutre" : "actif");
	// [/extrait]

	// [extrait:preregle]
	// Un préréglage nommé, appliqué à une couleur LINÉAIRE (après le rendu des tons) : un gris moyen.
	NkColorGradingPreset("archviz_chaude", e);
	float32 gris[3] = {0.18f, 0.18f, 0.18f};
	NkGradeColor(e, nullptr, gris);
	NkPrintln("archviz_chaude : {} ; gris moyen 180 180 180 -> {} {} {} (milliemes, lineaire)",
			  e.IsNeutral() ? "neutre" : "actif", Milliemes(gris[0]), Milliemes(gris[1]), Milliemes(gris[2]));
	// [/extrait]

	// [extrait:cube]
	// Une table .cube (le format d'Adobe et de Resolve) : ici l'inverse des couleurs, en 2 x 2 x 2. Un texte mal formé
	// est refusé, et le message dit pourquoi.
	const char *texte = "TITLE \"inverse\"\nLUT_3D_SIZE 2\n"
						"1 1 1\n0 1 1\n1 0 1\n0 0 1\n1 1 0\n0 1 0\n1 0 0\n0 0 0\n";
	usize n = 0;
	while (texte[n])
		++n;
	NkTableCube cube;
	char erreur[96] = {0};
	const bool lue = NkCubeTableRead(texte, n, cube, erreur, sizeof(erreur));
	NkPrintln("table .cube : {} (taille {})", lue ? "lue" : erreur, (int32)cube.size);
	NkColorGrading avecTable;
	avecTable.lutForce = 1.f; // la table entière
	float32 blanc[3] = {1.f, 1.f, 1.f};
	NkGradeColor(avecTable, &cube, blanc);
	NkPrintln("blanc par la table inverse -> {} {} {}", Milliemes(blanc[0]), Milliemes(blanc[1]), Milliemes(blanc[2]));
	const bool refusee = !NkCubeTableRead("LUT_3D_SIZE 2\n0 0 0\n", 20, cube, erreur, sizeof(erreur));
	NkPrintln("table tronquee : {}", refusee ? "refusee" : "acceptee");
	// [/extrait]

	// [extrait:table]
	// La table cuite (33 x 33 x 33) : celle que NKCraft pose dans pp_tonemap et dans le traceur final. Indexée par la
	// racine carrée de la couleur (plus de noeuds dans les ombres), elle rend la même couleur que le calcul direct, à
	// l'interpolation près.
	NkVector<float32> table;
	const uint32 t = kNkGradingSize;
	table.Resize((usize)t * t * t * 4u);
	NkGradingBake(e, nullptr, t, table.Data(), 1.f, true);
	float32 parTable[3] = {0.18f, 0.18f, 0.18f};
	NkGradingReadTable(table.Data(), t, parTable, true);
	NkPrintln("par la table : {} {} {} (milliemes)", Milliemes(parTable[0]), Milliemes(parTable[1]),
			  Milliemes(parTable[2]));
	// [/extrait]
	return 0;
}
