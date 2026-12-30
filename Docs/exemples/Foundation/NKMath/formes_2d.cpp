/**
 * @file formes_2d.cpp
 * @brief Exemple de la documentation (NKMath) : les rectangles (NkRect2i, NkRect2f), les segments et les plages de valeurs.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à formes_2d.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	// [extrait:rectangle]
	// Un rectangle : sa position (x, y) est son coin en haut à gauche, puis sa largeur et sa hauteur.
	const NkRect2i bouton(10, 20, 100, 50);
	NkPrintln("bouton : x {} y {} largeur {} hauteur {}", bouton.x, bouton.y, bouton.width, bouton.height);
	NkPrintln("le point (20, 40) est dedans : {}", bouton.Contains(20, 40) ? "oui" : "non");
	NkPrintln("le point (200, 40) est dedans : {}", bouton.Contains(200, 40) ? "oui" : "non");
	NkPrintln("le coin bas droit (110, 70) est dedans : {}", bouton.Contains(110, 70) ? "oui" : "non"); // le bord bas et droit est exclu
	const NkVec2i milieu = bouton.GetCenter();
	NkPrintln("centre : {} {}", milieu.x, milieu.y);
	// [/extrait]

	// [extrait:segment]
	const NkSegment ligne(0.0f, 0.0f, 3.0f, 4.0f); // du point (0, 0) au point (3, 4)
	NkPrintln("longueur du segment : {:.1f}", ligne.Length());
	NkPrintln("début : {:.1f} {:.1f}, fin : {:.1f} {:.1f}", ligne.points[0].x, ligne.points[0].y, ligne.points[1].x, ligne.points[1].y);
	// [/extrait]

	// [extrait:plage]
	// Une plage va d'un minimum à un maximum. Si tu donnes les bornes à l'envers, elle les remet dans l'ordre.
	const NkRange vie(0.0f, 100.0f);
	NkPrintln("longueur {:.0f}, centre {:.0f}", vie.Length(), vie.Center());
	NkPrintln("42 est dans la plage : {}", vie.Contains(42.0f) ? "oui" : "non");
	NkPrintln("150 ramené dans la plage : {:.0f}", vie.Clamp(150.0f));
	const NkRange renversee(10.0f, 2.0f);
	NkPrintln("plage (10, 2) : de {:.0f} à {:.0f}", renversee.GetMin(), renversee.GetMax());
	const NkRange autre(50.0f, 200.0f);
	NkPrintln("les deux plages se touchent : {}", vie.Overlaps(autre) ? "oui" : "non");
	const NkRange commun = NkRange::Intersect(vie, autre);
	NkPrintln("partie commune : de {:.0f} à {:.0f}", commun.GetMin(), commun.GetMax());
	// [/extrait]

	return 0;
}
