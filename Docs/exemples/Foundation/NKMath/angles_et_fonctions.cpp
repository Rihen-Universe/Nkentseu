/**
 * @file angles_et_fonctions.cpp
 * @brief Exemple de la documentation (NKMath) : les angles et les fonctions mathématiques de tous les jours.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à angles_et_fonctions.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	// [extrait:angle]
	const NkAngle quart = NkAngle::FromDeg(90.0f);
	NkPrintln("90 degrés valent {:.4f} radians", quart.Rad());
	const NkAngle demi = NkAngle::FromRad(NK_PI_F);
	NkPrintln("pi radians valent {:.1f} degrés", demi.Deg());
	const NkAngle somme = quart + demi;
	NkPrintln("90 + 180 degrés : {:.1f}", somme.Deg());
	// [/extrait]

	// [extrait:tour]
	// Un NkAngle ramène toujours sa valeur dans un tour : 370 degrés et 10 degrés sont le même angle.
	const NkAngle tour(370.0f);
	NkPrintln("370 degrés devient {:.1f}", tour.Deg());
	const NkAngle negatif(-90.0f);
	NkPrintln("-90 degrés devient {:.1f}", negatif.Deg());
	// [/extrait]

	// [extrait:euler]
	// Trois angles pour orienter un objet : tangage (axe X), lacet (axe Y), roulis (axe Z).
	const NkEulerAngle orientation(NkAngle::FromDeg(10.0f), NkAngle::FromDeg(45.0f), NkAngle::FromDeg(0.0f));
	NkPrintln("tangage {:.0f}, lacet {:.0f}, roulis {:.0f}", orientation.pitch.Deg(), orientation.yaw.Deg(), orientation.roll.Deg());
	// [/extrait]

	// [extrait:bornes]
	NkPrintln("NkClamp(15, 0, 10) : {}", NkClamp(15, 0, 10)); // reste dans l'intervalle
	NkPrintln("NkClamp(-2.5, 0, 1) : {:.1f}", NkClamp(-2.5f, 0.0f, 1.0f));
	NkPrintln("NkSaturate(1.7) : {:.1f}", NkSaturate(1.7f));  // comme NkClamp entre 0 et 1
	NkPrintln("NkMin(3, 8) : {}, NkMax(3, 8) : {}", NkMin(3, 8), NkMax(3, 8));
	NkPrintln("NkAbs(-4) : {}", NkAbs(-4));
	// [/extrait]

	// [extrait:interpoler]
	NkPrintln("NkLerp(10, 20, 0.5) : {:.1f}", NkLerp(10.0f, 20.0f, 0.5f));      // à mi-chemin
	NkPrintln("NkSmoothstep(0.25) : {:.4f}", NkSmoothstep(0.25f));              // démarre et finit en douceur
	NkPrintln("NkSmoothstep(-1) : {:.1f}, NkSmoothstep(2) : {:.1f}", NkSmoothstep(-1.0f), NkSmoothstep(2.0f));
	// [/extrait]

	// [extrait:puissances]
	NkPrintln("NkSqrt(81) : {:.1f}", NkSqrt(81.0f));
	NkPrintln("NkPow(2, 10) : {:.1f}", NkPow(2.0f, 10.0f));
	NkPrintln("NkCbrt(27) : {:.1f}", NkCbrt(27.0f));
	NkPrintln("NkFloor(2.7) : {:.1f}, NkCeil(2.2) : {:.1f}, NkRound(2.5) : {:.1f}", NkFloor(2.7f), NkCeil(2.2f), NkRound(2.5f));
	NkPrintln("NkSin(pi/2) : {:.1f}, NkCos(0) : {:.1f}", NkSin(NK_PI_2_F), NkCos(0.0f));
	// [/extrait]

	// [extrait:comparer]
	// Deux nombres à virgule qui devraient être égaux ne le sont presque jamais exactement.
	const nk_float64 a = 0.1 + 0.2; // en base 2, 0.1 et 0.2 n'ont pas d'écriture exacte
	NkPrintln("0.1 + 0.2 == 0.3 : {}", a == 0.3 ? "oui" : "non");
	NkPrintln("NkNearlyEqual(0.1 + 0.2, 0.3) : {}", NkNearlyEqual(a, 0.3) ? "oui" : "non");
	NkPrintln("NkIsNearlyZero(0.0000001) : {}", NkIsNearlyZero(0.0000001f) ? "oui" : "non");
	// [/extrait]

	// [extrait:entiers]
	NkPrintln("NkGcd(12, 18) : {}", NkGcd(12u, 18u));
	NkPrintln("NkIsPowerOf2(64) : {}, NkNextPowerOf2(100) : {}", NkIsPowerOf2(64u) ? "oui" : "non", NkNextPowerOf2(100u));
	// [/extrait]

	return 0;
}
