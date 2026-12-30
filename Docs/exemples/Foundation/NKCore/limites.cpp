/**
 * @file limites.cpp
 * @brief Exemple de la documentation (NKCore) : NkLimits, d'après les fragments de NkLimits.h (a_compiler/NkLimits.md) rendus
 *        compilables : bornes des entiers, comparaison flottante, valeurs spéciales, addition saturée, valeurs aléatoires.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à limites.attendu.
 *          Le fragment 5 utilisait std::mt19937 (interdit) : un petit générateur congruentiel maison le remplace.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkLimits.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:bornes]
// Exemple 1 : les bornes des types entiers. NkPrintln remplace printf (qui demandait <cstdio>).
void AfficherBornes() {
	NkPrintln("nk_int8   : [{}, {}]", static_cast<nk_int32>(NkNumericLimits<nk_int8>::min()), static_cast<nk_int32>(NkNumericLimits<nk_int8>::max()));
	NkPrintln("nk_uint32 : [{}, {}]", NkNumericLimits<nk_uint32>::min(), NkNumericLimits<nk_uint32>::max());
	NkPrintln("nk_int64  : [{}, {}]", NkNumericLimits<nk_int64>::min(), NkNumericLimits<nk_int64>::max());
}
// [/extrait]

// [extrait:epsilon]
// Exemple 2 : comparaison flottante avec epsilon.
template <typename FloatT>
bool FlottantsProches(FloatT a, FloatT b, FloatT ratioTolerance = 1) {
	using Limites = NkNumericLimits<FloatT>;
	if (a == b) {
		return true;
	}
	const FloatT epsilon = Limites::epsilon() * ratioTolerance;
	const FloatT difference = (a > b) ? (a - b) : (b - a);
	const FloatT maximum = (a > b) ? a : b;
	return difference < epsilon * maximum;
}
// [/extrait]

// [extrait:speciales]
// Exemple 3 : valeurs spéciales (NaN, infini).
template <typename FloatT>
bool FlottantValide(FloatT valeur) {
	using Limites = NkNumericLimits<FloatT>;
	if (valeur != valeur) { // NaN n'est jamais égal à lui-même
		return false;
	}
	const FloatT infini = Limites::infinity();
	if (valeur == infini || valeur == -infini) {
		return false;
	}
	return true;
}
nk_float32 Borner(nk_float32 valeur, nk_float32 minimum, nk_float32 maximum) {
	if (!FlottantValide(valeur) || !FlottantValide(minimum) || !FlottantValide(maximum)) {
		return 0.0f; // repli sûr
	}
	if (valeur < minimum) {
		return minimum;
	}
	if (valeur > maximum) {
		return maximum;
	}
	return valeur;
}
// [/extrait]

// [extrait:saturation]
// Exemple 4 : une addition saturée, avec vérification des types à la compilation.
template <typename IntT>
IntT AdditionSaturee(IntT a, IntT b) {
	using Limites = NkNumericLimits<IntT>;
	static_assert(Limites::is_specialized, "type non pris en charge par NkNumericLimits");
	static_assert(Limites::is_integer, "AdditionSaturee demande des entiers");
	if constexpr (Limites::is_signed) {
		if ((b > 0) && (a > Limites::max() - b)) {
			return Limites::max();
		}
		if ((b < 0) && (a < Limites::min() - b)) {
			return Limites::min();
		}
	} else {
		if (b > Limites::max() - a) {
			return Limites::max();
		}
	}
	return static_cast<IntT>(a + b);
}
// [/extrait]

// [extrait:hasard]
// Exemple 5 : des valeurs « aléatoires » dans la plage d'un type, avec un générateur congruentiel maison à graine fixe
// (le résultat est donc toujours le même).
class Generateur {
	public:
		explicit Generateur(nk_uint64 graine) : mEtat(graine) {}
		nk_uint64 Suivant() {
			mEtat = mEtat * 6364136223846793005ULL + 1442695040888963407ULL;
			return mEtat >> 11;
		}

	private:
		nk_uint64 mEtat;
};
template <typename IntT>
IntT EntierDansLaPlage(Generateur &generateur) {
	using Limites = NkNumericLimits<IntT>;
	static_assert(Limites::is_specialized && Limites::is_integer, "entiers seulement");
	// Pour un petit type, on prend le reste modulo l'étendue ; pour les 64 bits on garde les bits tels quels.
	const nk_uint64 etendue = static_cast<nk_uint64>(Limites::max()) - static_cast<nk_uint64>(Limites::min()) + 1;
	const nk_uint64 tirage = generateur.Suivant();
	if (etendue == 0) {
		return static_cast<IntT>(tirage);
	}
	return static_cast<IntT>(static_cast<nk_uint64>(Limites::min()) + tirage % etendue);
}
template <typename FloatT>
FloatT FlottantDansLaPlage(Generateur &generateur, FloatT minimum, FloatT maximum) {
	using Limites = NkNumericLimits<FloatT>;
	static_assert(Limites::is_specialized && !Limites::is_integer, "flottants seulement");
	if (minimum >= maximum || !FlottantValide(minimum) || !FlottantValide(maximum)) {
		return static_cast<FloatT>(0);
	}
	const FloatT unite = static_cast<FloatT>(generateur.Suivant() % 1000000) / static_cast<FloatT>(1000000);
	return minimum + unite * (maximum - minimum);
}
// [/extrait]

int main() {
	// [extrait:bornes_usage]
	AfficherBornes();
	// [/extrait]

	// [extrait:epsilon_usage]
	const nk_float32 attendu = 0.1f + 0.2f;
	const nk_float32 obtenu = 0.3f;
	NkPrintln("0.1f + 0.2f proche de 0.3f : {}", FlottantsProches(attendu, obtenu) ? "oui" : "non");
	nk_float32 somme = 0.0f;
	for (int i = 0; i < 1000; ++i) {
		somme += 0.001f;
	}
	NkPrintln("somme de 1000 fois 0.001f : exactement 1 : {}, proche avec tolérance 1 : {}, avec tolérance 10 : {}", somme == 1.0f ? "oui" : "non",
		FlottantsProches(somme, 1.0f) ? "oui" : "non", FlottantsProches(somme, 1.0f, 10.0f) ? "oui" : "non");
	// [/extrait]

	// [extrait:speciales_usage]
	const nk_float32 nan = NkNumericLimits<nk_float32>::quiet_NaN();
	const nk_float32 infini = NkNumericLimits<nk_float32>::infinity();
	NkPrintln("valide : 1.5 {}, NaN {}, infini {}", FlottantValide(1.5f) ? "oui" : "non", FlottantValide(nan) ? "oui" : "non", FlottantValide(infini) ? "oui" : "non");
	nk_float32 mesures[4] = {10.0f, 250.0f, -300.0f, nan};
	for (nk_float32 &m : mesures) {
		m = Borner(m, -100.0f, 100.0f);
	}
	NkPrintln("mesures bornées : {} {} {} {}", mesures[0], mesures[1], mesures[2], mesures[3]);
	// [/extrait]

	// [extrait:saturation_usage]
	const nk_int8 a = 100, b = 50;
	const nk_uint16 x = 65000, y = 1000;
	NkPrintln("100 + 50 en int8 : {}, 65000 + 1000 en uint16 : {}, -100 + -50 en int8 : {}", static_cast<nk_int32>(AdditionSaturee(a, b)),
		static_cast<nk_uint32>(AdditionSaturee(x, y)), static_cast<nk_int32>(AdditionSaturee(static_cast<nk_int8>(-100), static_cast<nk_int8>(-50))));
	// AdditionSaturee(1.5f, 1.5f) ne compile pas : static_assert (type non entier).
	// [/extrait]

	// [extrait:hasard_usage]
	Generateur generateur(42);
	const nk_int32 entier = EntierDansLaPlage<nk_int32>(generateur);
	const nk_uint8 octet = EntierDansLaPlage<nk_uint8>(generateur);
	const nk_float32 reel = FlottantDansLaPlage<nk_float32>(generateur, -1.0f, 1.0f);
	const nk_float64 double_ = FlottantDansLaPlage<nk_float64>(generateur, 0.0, 100.0);
	NkPrintln("int32 dans la plage : {}, uint8 dans [0, 255] : {}", NkNumericLimits<nk_int32>::min() <= entier ? "oui" : "non",
		static_cast<nk_uint32>(octet) <= 255 ? "oui" : "non");
	NkPrintln("float32 dans [-1, 1] : {}, float64 dans [0, 100] : {}", (reel >= -1.0f && reel <= 1.0f) ? "oui" : "non",
		(double_ >= 0.0 && double_ <= 100.0) ? "oui" : "non");
	Generateur autre(42);
	NkPrintln("le même tirage avec la même graine : {}", EntierDansLaPlage<nk_int32>(autre) == entier ? "oui" : "non");
	// [/extrait]
	return 0;
}
