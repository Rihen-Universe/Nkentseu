/**
 * @file optionnel_complet.cpp
 * @brief Exemple de la documentation (NKCore) : NkOptional, d'après les huit fragments de NkOptional.h
 *        (a_compiler/NkOptional.md) rendus compilables : usage de base, accès sûr, copie et déplacement, Emplace, structures,
 *        traits, gestion d'erreur, variable d'environnement. Complète optionnel.cpp (qui montre l'essentiel).
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à optionnel_complet.attendu.
 *          Les fragments utilisaient std::string, std::unique_ptr et printf (bibliothèque standard, interdite) : NkString,
 *          NkUniquePtr et NkPrintln les remplacent.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkOptional.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKPlatform/NkEnv.h"

using namespace nkentseu;

// [extrait:base]
// Exemple 1 : création et usage de base.
void UsageDeBase() {
	NkOptional<nk_int32> peutEtre;
	if (peutEtre.Empty()) {
		NkPrintln("peutEtre est vide");
	}
	peutEtre.Emplace(42);
	if (peutEtre.HasValue()) {
		NkPrintln("Valeur : {}", peutEtre.Value());
	}
	if (peutEtre) { // conversion explicite en bool
		NkPrintln("Via operator bool : {}", *peutEtre);
	}
	peutEtre = NkNullOpt;
	NkPrintln("Après remise à zéro : {}", peutEtre.Empty() ? "vide" : "non vide");
}
// [/extrait]

// [extrait:acces]
// Exemple 2 : accès sûr avec ValueOr, ValueOrRef et GetIf.
void AccesSur() {
	NkOptional<NkString> utilisateur;
	NkString nom = utilisateur.ValueOr("Anonyme"); // repli copié
	NkPrintln("nom : {}", nom.CStr());
	const NkString parDefaut = "Invité";
	const NkString &ref = utilisateur.ValueOrRef(parDefaut); // repli par référence, sans copie
	NkPrintln("ref : {}, même objet que parDefaut : {}", ref.CStr(), &ref == &parDefaut ? "oui" : "non");
	if (NkString *p = utilisateur.GetIf()) {
		NkPrintln("Utilisateur : {}", p->CStr());
	} else {
		NkPrintln("Utilisateur non défini");
	}
	utilisateur.Emplace("Alice");
	if (auto *p = utilisateur.GetIf()) {
		NkPrintln("Maintenant : {}", p->CStr());
	}
}
// [/extrait]

// [extrait:copie]
// Exemple 3 : copie, déplacement, affectation, échange.
void CopieEtDeplacement() {
	NkOptional<nk_int32> opt1;
	opt1.Emplace(100);
	NkOptional<nk_int32> opt2 = opt1; // copie
	NkPrintln("copie : opt1 {}, opt2 {}", *opt1, *opt2);

	NkOptional<NkString> source;
	source.Emplace("DonneesLourdes...");
	NkOptional<NkString> destination = traits::NkMove(source);
	NkPrintln("déplacé : destination {}, source vide : {}", destination->CStr(), source.Empty() ? "oui" : "non");

	NkOptional<nk_int32> cible;
	cible = 200;
	NkPrintln("après = 200 : {}", *cible);
	cible = NkNullOpt;
	NkPrintln("après NkNullOpt : vide {}", cible.Empty() ? "oui" : "non");

	NkOptional<nk_int32> a, b;
	a.Emplace(1);
	b.Emplace(2);
	a.Swap(b);
	NkPrintln("après échange : a {}, b {}", *a, *b);
}
// [/extrait]

// [extrait:place]
// Exemple 4 : construction sur place avec Emplace, sans copie intermédiaire.
struct Point {
	nk_int32 x, y;
	Point(nk_int32 x_, nk_int32 y_) : x(x_), y(y_) {}
};
void ConstructionSurPlace() {
	NkOptional<NkString> opt;
	opt.Emplace("xxxxxxxxxx"); // le fragment passait (10, 'x'), qui dépend d'un constructeur de std::string
	NkPrintln("texte construit : {} caractères", static_cast<nk_uint32>(opt->Length()));
	NkOptional<Point> peutEtrePoint;
	peutEtrePoint.Emplace(10, 20); // appelle Point(10, 20) directement
	if (auto *p = peutEtrePoint.GetIf()) {
		NkPrintln("Point({}, {})", p->x, p->y);
	}
}
// [/extrait]

// [extrait:structure]
// Exemple 5 : un optionnel par champ de configuration.
struct EntreeConfig {
	NkOptional<nk_int32> maxEssais;
	NkOptional<nk_float32> delai;
	NkOptional<const char *> description;
	nk_int32 MaxEssaisOuDefaut(nk_int32 defaut) const { return maxEssais.ValueOr(defaut); }
};
void TraiterConfig(const EntreeConfig &cfg) {
	const nk_int32 essais = cfg.MaxEssaisOuDefaut(3);
	const nk_float32 delai = cfg.delai.ValueOr(30.0f);
	const char *desc = cfg.description.ValueOr("Sans description");
	NkPrintln("Essais : {}, délai : {} s, description : {}", essais, delai, desc);
}
// [/extrait]

// [extrait:traits]
// Exemple 6 : combiner avec NkTraits. NkIsCopyConstructible_v est parfois peu fiable (voir la note de NkTraits.h) :
// la contre-épreuve est de n'appeler la copie que sur un type copiable.
template <typename T>
traits::NkEnableIf_t<traits::NkIsCopyConstructible_v<T>, T> CopierOuRepli(const NkOptional<T> &opt, const T &repli) {
	return opt.ValueOr(repli);
}
// NkIsMoveConstructible_v est vrai pour un type qui ne se déplace que (NkUniquePtr) depuis la correction du 26/12/2026.
// La contrainte du fragment est laissée de côté ici : elle n'est plus nécessaire à la compilation de l'exemple.
template <typename T>
T DeplacerOuRepli(NkOptional<T> &&opt, T &&repli) {
	return opt.HasValue() ? traits::NkMove(opt.Value()) : traits::NkMove(repli);
}
// [/extrait]

// [extrait:erreur]
// Exemple 7 : un échec exprimé par un optionnel vide.
NkOptional<nk_int32> LireEntier(const char *texte) {
	if (!texte || !*texte) {
		return NkNullOpt;
	}
	nk_int32 valeur = 0;
	while (*texte >= '0' && *texte <= '9') {
		valeur = valeur * 10 + (*texte - '0');
		++texte;
	}
	if (*texte != '\0') {
		return NkNullOpt;
	}
	return valeur;
}
// [/extrait]

// [extrait:environnement]
// Exemple 8 : une variable d'environnement optionnelle. Le fragment appelait NkGet, définie dans NkEnv.cpp et non
// liable depuis une application (la note de NkEnv.h le dit) ; GetEnvVar, en ligne dans l'en-tête, la remplace.
NkOptional<NkString> VariableOptionnelle(const char *nom) {
	const char *valeur = env::GetEnvVar(nom);
	if (!valeur || !*valeur) {
		return NkNullOpt;
	}
	return NkOptional<NkString>(NkString(valeur));
}
// [/extrait]

int main() {
	// [extrait:base_usage]
	UsageDeBase();
	// [/extrait]
	// [extrait:acces_usage]
	AccesSur();
	// [/extrait]
	// [extrait:copie_usage]
	CopieEtDeplacement();
	// [/extrait]
	// [extrait:place_usage]
	ConstructionSurPlace();
	// [/extrait]
	// [extrait:structure_usage]
	EntreeConfig vide;
	TraiterConfig(vide);
	EntreeConfig remplie;
	remplie.maxEssais = 5;
	remplie.delai = 2.5f;
	remplie.description = "serveur de test";
	TraiterConfig(remplie);
	// [/extrait]
	// [extrait:traits_usage]
	NkOptional<nk_int32> nombre = 42;
	NkPrintln("CopierOuRepli : {}", CopierOuRepli(nombre, 0));
	NkOptional<memory::NkUniquePtr<nk_int32>> pointeur;
	auto repli = DeplacerOuRepli(traits::NkMove(pointeur), memory::NkUniquePtr<nk_int32>());
	NkPrintln("NkIsMoveConstructible_v<NkUniquePtr<int>> : {}", traits::NkIsMoveConstructible_v<memory::NkUniquePtr<nk_int32>> ? "vrai" : "faux");
	NkPrintln("DeplacerOuRepli sur un optionnel vide : repli nul {}", repli ? "non" : "oui");
	// [/extrait]
	// [extrait:erreur_usage]
	const char *entrees[] = {"123", "abc", "", "456xyz"};
	for (const char *entree : entrees) {
		auto resultat = LireEntier(entree);
		if (resultat.HasValue()) {
			NkPrintln("'{}' -> {} (succès)", entree, resultat.Value());
		} else {
			NkPrintln("'{}' -> échec de lecture", entree);
		}
	}
	// [/extrait]
	// [extrait:environnement_usage]
	auto absente = VariableOptionnelle("NK_VARIABLE_QUI_NEXISTE_PAS_XYZ");
	NkPrintln("variable inexistante : {}", absente.HasValue() ? "définie" : "non définie, niveau par défaut");
	// [/extrait]
	return 0;
}
