/**
 * @file couleurs.cpp
 * @brief Exemple de la documentation (NKMath) : les couleurs NkColor (huit bits par canal), NkColorF et NkHSV.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à couleurs.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	// [extrait:creer]
	const NkColor orange(255, 128, 0);          // rouge, vert, bleu ; l'opacité vaut 255 par défaut
	const NkColor fantome(255, 255, 255, 64);   // blanc, presque transparent
	NkPrintln("orange : {} {} {} opacité {}", static_cast<nk_uint32>(orange.r), static_cast<nk_uint32>(orange.g),
	          static_cast<nk_uint32>(orange.b), static_cast<nk_uint32>(orange.a));
	NkPrintln("fantôme : opacité {}", static_cast<nk_uint32>(fantome.a));
	const NkColor rouge = NkColor::Red; // des couleurs toutes faites
	NkPrintln("rouge : {} {} {}", static_cast<nk_uint32>(rouge.r), static_cast<nk_uint32>(rouge.g), static_cast<nk_uint32>(rouge.b));
	// [/extrait]

	// [extrait:flottant]
	// Avec des nombres entre 0 et 1, comme dans un shader.
	const NkColor moitie = NkColor::RGBf(0.5f, 0.5f, 0.5f);
	NkPrintln("gris moitié : {}", static_cast<nk_uint32>(moitie.r));
	const NkColorF enReel = moitie.ToColorF();
	NkPrintln("en réel : {:.2f}", enReel.r);
	// [/extrait]

	// [extrait:ajuster]
	const NkColor clair = rouge.Lighten(0.5f);
	const NkColor sombre = rouge.Darken(0.5f);
	NkPrintln("rouge éclairci : {} {} {}", static_cast<nk_uint32>(clair.r), static_cast<nk_uint32>(clair.g), static_cast<nk_uint32>(clair.b));
	NkPrintln("rouge assombri : {} {} {}", static_cast<nk_uint32>(sombre.r), static_cast<nk_uint32>(sombre.g), static_cast<nk_uint32>(sombre.b));
	const NkColor transparent = rouge.WithAlpha(100);
	NkPrintln("rouge à moitié transparent : opacité {}", static_cast<nk_uint32>(transparent.a));
	const NkColor gris = orange.ToGrayscale();
	NkPrintln("orange en gris : r = g = b : {}", (gris.r == gris.g && gris.g == gris.b) ? "oui" : "non");
	// [/extrait]

	// [extrait:melanger]
	const NkColor bleu = NkColor::Blue;
	const NkColor milieu = rouge.Lerp(bleu, 0.5f); // à mi-chemin entre rouge et bleu
	NkPrintln("rouge et bleu à parts égales : {} {} {}", static_cast<nk_uint32>(milieu.r), static_cast<nk_uint32>(milieu.g),
	          static_cast<nk_uint32>(milieu.b));
	// [/extrait]

	// [extrait:teinte]
	// Teinte, saturation, valeur : pratique pour faire tourner les couleurs d'un arc-en-ciel.
	const NkHSV vert = NkColor::Green.ToHSV();
	NkPrintln("le vert a la teinte {:.0f} degrés", vert.hue);
	const NkColor tourne = NkColor::FromHSV(NkHSV(240.0f, 100.0f, 100.0f));
	NkPrintln("teinte 240, saturation 100, valeur 100 : {} {} {}", static_cast<nk_uint32>(tourne.r), static_cast<nk_uint32>(tourne.g),
	          static_cast<nk_uint32>(tourne.b));
	// [/extrait]

	return 0;
}
