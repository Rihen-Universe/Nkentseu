/**
 * @file traits.cpp
 * @brief Exemple de la documentation (NKCore) : NkTraits, d'après les fragments de NkTraits.h (a_compiler/NkTraits.md)
 *        rendus compilables : classification des types, choix à la compilation, caractères, types 128 bits, traits étendus,
 *        alias de namespace.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à traits.attendu.
 *          Les vérifications faites à la compilation sont des static_assert : si l'une est fausse, l'exemple ne compile plus.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:classification]
// Exemple 1 : classification, comparaison et retrait de qualifications, tout à la compilation.
void TraitsDeBase() {
	using namespace nkentseu::traits;
	static_assert(NkIsIntegral_v<int> == true);
	static_assert(NkIsFloatingPoint_v<double> == true);
	static_assert(NkIsPointer_v<int *> == true);
	static_assert(NkIsArray_v<int[10]> == true);
	static_assert(NkIsSame_v<int, int> == true);
	static_assert(NkIsSame_v<int, const int> == false);
	static_assert(NkIsSame_v<NkRemoveConst_t<const int>, int>);
	static_assert(NkIsSame_v<NkRemoveCV_t<const volatile double>, double>);
	NkPrintln("traits de base : toutes les vérifications de compilation passent");
}
// [/extrait]

// [extrait:selection]
// Exemple 2 : choisir une fonction selon le type. Le fragment utilisait std::unique_ptr pour le choix du pointeur :
// la bibliothèque standard est interdite, on choisit ici entre un pointeur brut et le type lui-même.
template <typename T>
traits::NkEnableIf_t<traits::NkIsIntegral_v<T>, T> AjouterUn(T valeur) {
	return valeur + 1;
}
template <typename T>
traits::NkEnableIf_t<traits::NkIsFloatingPoint_v<T>, T> AjouterUn(T valeur) {
	return valeur + static_cast<T>(1.0);
}
// Un type simple se manipule par pointeur brut ; sinon on garde la valeur.
template <typename T>
using Pointage = traits::NkConditional_t<traits::NkIsTriviallyDestructible<T>, T *, T>;
// [/extrait]

// [extrait:caracteres]
// Exemple 3 : une fonction réservée aux types caractère. ProcessCharacter n'existe pas : on compte les caractères.
template <typename CharType>
traits::NkEnableIf_t<traits::NkIsCharacterType_v<CharType>, nk_uint32> Longueur(const CharType *texte) {
	nk_uint32 n = 0;
	while (*texte++) {
		++n;
	}
	return n;
}
// [/extrait]

// [extrait:cent_vingt_huit]
// Exemple 4 : le support 128 bits. NkIsPlatformSupported_v dit ici « natif » pour nk_uint128 (mesuré avec ce compilateur).
template <typename T>
const char *TraiterCentVingtHuit(const T &) {
	if constexpr (traits::NkIsPlatformSupported_v<T>) {
		return "chemin natif";
	} else {
		return "chemin émulé";
	}
}
// [/extrait]

// [extrait:etendus]
// Exemple 5 : les traits étendus. NkIsTriviallyCopyable s'appuie sur l'intrinsèque du compilateur (corrigé le
// 26/12/2026) : une structure simple est « triviale » et « POD ». Les valeurs ci-dessous sont celles que le code rend.
struct StructureSimple {
	int x;
	float y;
};
struct VideStruct {};
void TraitsEtendus() {
	using namespace nkentseu::traits;
	static_assert(NkIsTrivial_v<int> == true);
	static_assert(NkIsPOD_v<int> == true);
	static_assert(NkBitSize_v<nk_uint32> == 32);
	static_assert(NkBitSize_v<nk_uint64> == 64);
	static_assert(NkIsEmpty_v<VideStruct> == true);
	static_assert(NkIsStandardLayout_v<StructureSimple> == true);
	NkPrintln("StructureSimple : triviale {}, POD {}, disposition standard {}", NkIsTrivial_v<StructureSimple> ? "oui" : "non",
		NkIsPOD_v<StructureSimple> ? "oui" : "non", NkIsStandardLayout_v<StructureSimple> ? "oui" : "non");
}
// [/extrait]

// [extrait:combinaison]
// Exemple 6 : un template réservé aux arithmétiques d'au moins 32 bits. _mul128 du fragment ne convient pas (il
// n'a pas cette signature) : la multiplication suffit.
template <typename T>
traits::NkEnableIf_t<traits::NkIsArithmetic_v<T> && traits::NkIsPlatformSupported_v<T> && (traits::NkBitSize_v<T> >= 32), T> MultiplierSur(T a, T b) {
	return a * b;
}
// [/extrait]

// [extrait:alias]
// Exemple 7 : l'alias de namespace. Il reprend les MÊMES noms, avec leur préfixe Nk (IsIntegral_v n'existe pas,
// c'est NkIsIntegral_v). Les concepts du C++20 s'écrivent avec les traits.
namespace alias_demo {
	using namespace nkentseu::traits_alias;
	template <typename T>
	concept TypeEntier = NkIsIntegral_v<T>;
	template <TypeEntier T>
	T Carre(T x) {
		return x * x;
	}
	template <typename T>
	NkEnableIf_t<NkIsIntegral_v<T>, T> Cube(T x) {
		return x * x * x;
	}
} // namespace alias_demo
// [/extrait]

int main() {
	// [extrait:classification_usage]
	TraitsDeBase();
	// [/extrait]

	// [extrait:selection_usage]
	NkPrintln("AjouterUn(41) = {}, AjouterUn(1.5) = {}", AjouterUn(41), AjouterUn(1.5));
	static_assert(traits::NkIsSame_v<Pointage<int>, int *>);
	NkPrintln("Pointage<int> est un pointeur brut");
	// [/extrait]

	// [extrait:caracteres_usage]
	NkPrintln("Longueur : char {}, wchar_t {}, char8_t {}, char16_t {}, char32_t {}", Longueur("Hello"), Longueur(L"World"), Longueur(u8"UTF-8"),
		Longueur(u"UTF-16"), Longueur(U"UTF-32"));
	// Longueur(123) ne compile pas : int n'est pas un type caractère.
	// [/extrait]

	// [extrait:cent_vingt_huit_usage]
	NkPrintln("nk_uint64 : {}", TraiterCentVingtHuit(static_cast<nk_uint64>(7)));
	NkPrintln("nk_uint128 : {}", TraiterCentVingtHuit(nk_uint128{}));
	// [/extrait]

	// [extrait:etendus_usage]
	TraitsEtendus();
	// [/extrait]

	// [extrait:combinaison_usage]
	NkPrintln("{} {}", MultiplierSur(nk_uint32(1000), nk_uint32(2000)), MultiplierSur(nk_uint64(1000000), nk_uint64(2000000)));
	// MultiplierSur(nk_uint8(10), nk_uint8(20)) ne compile pas : moins de 32 bits.
	// [/extrait]

	// [extrait:alias_usage]
	NkPrintln("Carre(5) = {}, Cube(3) = {}", alias_demo::Carre(5), alias_demo::Cube(3));
	// [/extrait]
	return 0;
}
