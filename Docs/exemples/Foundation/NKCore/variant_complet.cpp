/**
 * @file variant_complet.cpp
 * @brief Exemple de la documentation (NKCore) : NkVariant, d'après les cinq fragments de NkVariant.h (a_compiler/NkVariant.md)
 *        rendus compilables : configuration hétérogène, visiteur, accès conditionnel, Emplace, machine à états.
 * @details Complète variant.cpp (qui montre l'essentiel).
 *          Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à variant_complet.attendu.
 *          Les fragments utilisaient std::cout, std::optional, std::string, std::vector, std::move, std::decay_t et le suffixe
 *          "..."_nkstr (bibliothèque standard ou noms qui n'existent pas) : NkString, NkVector et NkPrintln les remplacent.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkVariant.h"
#include "NKCore/NkOptional.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:configuration]
// Exemple 1 : (GetChecked<T> ne compile pas, voir la note : on utilise Get<T>, sûr ici car on a testé HoldsAlternative.) Une valeur de configuration qui est un booléen, un entier ou un texte. nk_string n'existe pas : NkString.
using ValeurConfig = NkVariant<bool, nk_int32, NkString>;
void AfficherConfig(const ValeurConfig &config) {
	if (config.HoldsAlternative<bool>()) {
		NkPrintln("Booléen : {}", config.Get<bool>() ? "vrai" : "faux");
	} else if (config.HoldsAlternative<nk_int32>()) {
		NkPrintln("Entier : {}", config.Get<nk_int32>());
	} else if (config.HoldsAlternative<NkString>()) {
		NkPrintln("Texte : {}", config.Get<NkString>().CStr());
	}
}
// [/extrait]

// [extrait:visiteur]
// Exemple 2 : un visiteur pour évaluer et afficher une expression. NkVisit rend VOID : un visiteur ne peut pas
// « retourner » un résultat à l'appelant (la valeur est jetée). Le résultat est donc déposé dans le visiteur.
// Un variant ne peut pas contenir un type incomplet : les nœuds Somme et Produit sont donc des pointeurs.
struct Somme;
struct Produit;
using Expr = NkVariant<nk_float64, const Somme *, const Produit *>;
struct Somme {
	Expr gauche, droite;
	Somme(Expr g, Expr d) : gauche(g), droite(d) {}
};
struct Produit {
	Expr gauche, droite;
	Produit(Expr g, Expr d) : gauche(g), droite(d) {}
};
struct Evaluateur {
	nk_float64 resultat = 0.0;
	void operator()(nk_float64 valeur) { resultat = valeur; }
	void operator()(const Somme *op) { resultat = Evaluer(op->gauche) + Evaluer(op->droite); }
	void operator()(const Produit *op) { resultat = Evaluer(op->gauche) * Evaluer(op->droite); }
	static nk_float64 Evaluer(const Expr &e) {
		Evaluateur v;
		NkVisit(v, e);
		return v.resultat;
	}
};
struct Afficheur {
	void operator()(nk_float64 valeur) const { NkPrint("{}", valeur); }
	void operator()(const Somme *op) const {
		NkPrint("(");
		NkVisit(*this, op->gauche);
		NkPrint(" + ");
		NkVisit(*this, op->droite);
		NkPrint(")");
	}
	void operator()(const Produit *op) const {
		NkPrint("(");
		NkVisit(*this, op->gauche);
		NkPrint(" * ");
		NkVisit(*this, op->droite);
		NkPrint(")");
	}
};
// [/extrait]

// [extrait:acces]
// Exemple 3 : un résultat d'API qui est un succès ou une erreur. NkGetIf rend un pointeur, nullptr si ce n'est pas ça.
template <typename T>
using ResultatApi = NkVariant<T, NkString>;
template <typename T>
NkOptional<T> ExtraireSucces(const ResultatApi<T> &resultat) {
	if (const T *valeur = NkGetIf<T>(&resultat)) {
		return *valeur;
	}
	return NkNullOpt;
}
template <typename T>
NkString ExtraireErreur(const ResultatApi<T> &resultat) {
	if (const NkString *erreur = NkGetIf<NkString>(&resultat)) {
		return *erreur;
	}
	return "Aucune erreur";
}
nk_int32 Traiter(const ResultatApi<nk_int32> &res) {
	if (auto *valeur = NkGetIf<nk_int32>(&res)) {
		return *valeur * 2;
	} else if (auto *erreur = NkGetIf<NkString>(&res)) {
		NkPrintln("Erreur d'API : {}", erreur->CStr());
		return -1;
	}
	return -2;
}
// [/extrait]

// [extrait:place]
// Exemple 4 : construction sur place. La classe n'est NI copiable : un Emplace est la seule façon de la mettre dans le
// variant sans passer par un temporaire copié. Les compteurs prouvent qu'aucune copie n'a lieu.
struct ObjetCouteux {
	static inline nk_int32 constructions = 0;
	static inline nk_int32 deplacements = 0;
	NkString donnees;
	NkVector<nk_int32> tampon;
	ObjetCouteux(const NkString &s, nk_size taille) : donnees(s) {
		++constructions;
		for (nk_size i = 0; i < taille; ++i) {
			tampon.PushBack(42);
		}
	}
	ObjetCouteux(const ObjetCouteux &) = delete;
	ObjetCouteux &operator=(const ObjetCouteux &) = delete;
	ObjetCouteux(ObjetCouteux &&autre) noexcept : donnees(traits::NkMove(autre.donnees)), tampon(traits::NkMove(autre.tampon)) { ++deplacements; }
	ObjetCouteux &operator=(ObjetCouteux &&) = default;
};
using Conteneur = NkVariant<nk_int32, ObjetCouteux>;
// [/extrait]

// [extrait:etats]
// Exemple 5 : une machine à états dont l'état est un variant. NK_ASSERT et std::decay_t du fragment sont remplacés par
// des tests qui rendent un booléen, et une visite qui distingue les cas par surcharge.
struct Repos {};
struct EnMarche {};
struct EnPause {};
struct EtatErreur {
	NkString message;
	explicit EtatErreur(const NkString &m) : message(m) {}
};
using EtatMachine = NkVariant<Repos, EnMarche, EnPause, EtatErreur>;
struct JournalEtat {
	void operator()(const Repos &) const { NkPrintln("[ÉTAT] Repos"); }
	void operator()(const EnMarche &) const { NkPrintln("[ÉTAT] En marche"); }
	void operator()(const EnPause &) const { NkPrintln("[ÉTAT] En pause"); }
	void operator()(const EtatErreur &e) const { NkPrintln("[ÉTAT] Erreur : {}", e.message.CStr()); }
};
class Machine {
	public:
		bool Demarrer() { return Transition<Repos, EnMarche>(); }
		bool Pause() { return Transition<EnMarche, EnPause>(); }
		bool Reprendre() { return Transition<EnPause, EnMarche>(); }
		bool Arreter() {
			if (!mEtat.HoldsAlternative<EnMarche>() && !mEtat.HoldsAlternative<EnPause>()) {
				return false;
			}
			mEtat.Emplace<Repos>();
			return true;
		}
		void SignalerErreur(const NkString &message) { mEtat.Emplace<EtatErreur>(message); } // depuis n'importe quel état
		const EtatErreur *ErreurEventuelle() const { return mEtat.GetIf<EtatErreur>(); }
		void Journaliser() const { mEtat.Visit(JournalEtat{}); }

	private:
		template <typename De, typename Vers>
		bool Transition() {
			if (!mEtat.HoldsAlternative<De>()) {
				return false; // transition refusée : on reste dans l'état courant
			}
			mEtat.Emplace<Vers>();
			return true;
		}
		EtatMachine mEtat{Repos{}};
};
// [/extrait]

int main() {
	// [extrait:configuration_usage]
	{
		ValeurConfig c1(true);
		ValeurConfig c2(42);
		ValeurConfig c3(NkString("Bonjour"));
		AfficherConfig(c1);
		AfficherConfig(c2);
		AfficherConfig(c3);
		c1 = 100; // le type actif change
		AfficherConfig(c1);
		c1.Reset();
		NkPrintln("après Reset, a une valeur : {}", c1.HasValue() ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:visiteur_usage]
	{
		// (2 + 3) * 4
		const Somme somme(Expr(2.0), Expr(3.0));
		const Produit produit(Expr(&somme), Expr(4.0));
		const Expr expression(&produit);
		NkPrintln("Résultat : {}", Evaluateur::Evaluer(expression));
		NkPrint("Expression : ");
		NkVisit(Afficheur{}, expression);
		NkPrintln("");
	}
	// [/extrait]

	// [extrait:acces_usage]
	{
		ResultatApi<nk_int32> succes(42);
		ResultatApi<nk_int32> echec(NkString("Connexion expirée"));
		auto valeur = ExtraireSucces(succes);
		if (valeur.HasValue()) {
			NkPrintln("Valeur de succès : {}", *valeur);
		}
		NkPrintln("Valeur d'un échec : {}", ExtraireSucces(echec).HasValue() ? "présente" : "absente");
		NkPrintln("Erreur : {}", ExtraireErreur(echec).CStr());
		NkPrintln("Erreur d'un succès : {}", ExtraireErreur(succes).CStr());
		NkPrintln("Traiter(succès) = {}", Traiter(succes));
		NkPrintln("Traiter(échec) = {}", Traiter(echec));
	}
	// [/extrait]

	// [extrait:place_usage]
	{
		Conteneur h2;
		h2.Emplace<ObjetCouteux>(NkString("direct"), 2000);
		NkPrintln("après Emplace : constructions {}, déplacements {}", ObjetCouteux::constructions, ObjetCouteux::deplacements);
		if (auto *objet = h2.GetIf<ObjetCouteux>()) {
			NkPrintln("Objet : {}, tampon de {} éléments", objet->donnees.CStr(), static_cast<nk_uint64>(objet->tampon.Size()));
		}
		h2.Emplace<nk_int32>(999); // détruit l'objet, construit l'entier
		NkPrintln("Contient maintenant un entier : {}", h2.Get<nk_int32>());
		// Contre-épreuve : construire d'abord un temporaire puis le placer dans le variant coûte un déplacement de plus.
		ObjetCouteux::constructions = 0;
		ObjetCouteux::deplacements = 0;
		Conteneur h1(ObjetCouteux(NkString("temporaire"), 10));
		NkPrintln("par temporaire : constructions {}, déplacements {}", ObjetCouteux::constructions, ObjetCouteux::deplacements);
	}
	// [/extrait]

	// [extrait:etats_usage]
	{
		Machine machine;
		machine.Journaliser();
		NkPrintln("Demarrer : {}", machine.Demarrer() ? "accepté" : "refusé");
		machine.Journaliser();
		NkPrintln("Demarrer encore : {}", machine.Demarrer() ? "accepté" : "refusé"); // transition invalide
		NkPrintln("Pause : {}", machine.Pause() ? "accepté" : "refusé");
		NkPrintln("Reprendre : {}", machine.Reprendre() ? "accepté" : "refusé");
		NkPrintln("Arreter : {}", machine.Arreter() ? "accepté" : "refusé");
		machine.SignalerErreur("Disque plein");
		machine.Journaliser();
		if (const EtatErreur *erreur = machine.ErreurEventuelle()) {
			NkPrintln("Reprise après : {}", erreur->message.CStr());
		}
	}
	// [/extrait]
	return 0;
}
