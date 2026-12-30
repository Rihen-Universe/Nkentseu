/**
 * @file invoquer.cpp
 * @brief Exemple de la documentation (NKCore) : NkInvoke, d'après les cinq fragments de NkInvoke.h (a_compiler/NkInvoke.md)
 *        rendus compilables : fonctions libres et lambdas, pointeurs de membres, invocation générique, fabrique de plugins,
 *        adaptateur de rappels.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à invoquer.attendu.
 *          Les fragments utilisaient std::string, std::unique_ptr, std::function, std::unordered_map, std::enable_if_t,
 *          std::decay_t, std::cout et printf (bibliothèque standard, interdite) : NkString, NkUniquePtr, NkVector, NkEnableIf_t
 *          et NkPrintln les remplacent, et le stockage de rappels se fait par un type qui garde le callable tel quel.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkInvoke.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKMemory/NkUniquePtr.h"

using namespace nkentseu;

// [extrait:libres]
// Exemple 1 : fonctions libres, pointeurs de fonction, lambdas et foncteurs : un seul appel, NkInvoke.
nk_int32 Additionner(nk_int32 a, nk_int32 b) {
	return a + b;
}
struct Multiplicateur {
	nk_int32 facteur;
	nk_int32 operator()(nk_int32 x) const { return x * facteur; }
};
// [/extrait]

// [extrait:membres]
// Exemple 2 : méthodes et données membres. Le membre de données doit être PUBLIC pour qu'on puisse écrire
// &Personne::age depuis l'extérieur (le fragment visait un membre privé, ce qui ne compile pas).
class Personne {
	public:
		Personne(const NkString &nom, nk_int32 age) : age(age), mNom(nom) {}
		NkString Salutation() const {
			NkString texte = "Bonjour, je suis ";
			texte += mNom;
			return texte;
		}
		void ChangerAge(nk_int32 nouvelAge) {
			if (nouvelAge >= 0) {
				age = nouvelAge;
			}
		}
		nk_int32 LireAge() const { return age; }
		nk_int32 age;

	private:
		NkString mNom;
};
// [/extrait]

// [extrait:generique]
// Exemple 3 : code générique avec NkInvokeResult_t et NkIsInvocable_v. std::enable_if_t devient NkEnableIf_t.
template <typename F, typename... Args>
auto InvoquerSurement(F &&f, Args &&...args) -> traits::NkEnableIf_t<NkIsInvocable_v<F, Args...>, NkInvokeResult_t<F, Args...>> {
	return NkInvoke(traits::NkForward<F>(f), traits::NkForward<Args>(args)...);
}
// ATTENTION : la surcharge de repli du fragment (appel impossible -> nullptr) ne peut pas s'écrire : NkIsInvocable_v
// est une ERREUR de compilation, et non « faux », quand l'appel est impossible (défaut du code, voir la note de la
// page). On ne teste donc que les cas qui marchent.
template <typename Callable, typename... Args>
void Inspecter(const char *nom) {
	NkPrintln("{} appelable avec ces arguments : {}", nom, NkIsInvocable_v<Callable, Args...> ? "oui" : "non");
}
// [/extrait]

// [extrait:fabrique]
// Exemple 4 : une fabrique de plugins. Les fabriques sont des fonctions sans capture, rangées comme pointeurs de
// fonction dans un NkVector (std::function et std::unordered_map ne sont pas disponibles).
class IPlugin {
	public:
		virtual ~IPlugin() {}
		virtual void Initialiser() = 0;
		virtual NkString Nom() const = 0;
};
class PluginJournal : public IPlugin {
	public:
		PluginJournal(const NkString &nom, nk_int32 niveau) : mNom(nom), mNiveau(niveau) {}
		void Initialiser() override { mInitialise = true; }
		NkString Nom() const override { return mNom; }
		nk_int32 Niveau() const { return mNiveau; }
		bool EstInitialise() const { return mInitialise; }

	private:
		NkString mNom;
		nk_int32 mNiveau;
		bool mInitialise = false;
};
using PtrPlugin = memory::NkUniquePtr<IPlugin>;
using FabriquePlugin = PtrPlugin (*)();
class RegistrePlugins {
	public:
		struct Entree {
			NkString identifiant;
			FabriquePlugin fabrique;
		};
		void Enregistrer(const NkString &identifiant, FabriquePlugin fabrique) {
			mEntrees.PushBack(Entree{identifiant, fabrique});
		}
		PtrPlugin Creer(const NkString &identifiant) const {
			for (usize i = 0; i < mEntrees.Size(); ++i) {
				if (mEntrees[i].identifiant == identifiant) {
					return NkInvoke(mEntrees[i].fabrique); // appelle la fabrique enregistrée
				}
			}
			return PtrPlugin();
		}

	private:
		NkVector<Entree> mEntrees;
};
// [/extrait]

// [extrait:rappels]
// Exemple 5 : un adaptateur de rappel qui garde le callable tel quel (un type par callable, donc pas de type-erasure)
// et l'appelle avec NkInvoke : il accepte lambda, fonction, foncteur et méthode membre avec son objet.
template <typename F>
class Rappel {
	public:
		explicit Rappel(F f) : mRappel(traits::NkMove(f)) {}
		template <typename... Args>
		auto operator()(Args &&...args) -> NkInvokeResult_t<F &, Args...> {
			return NkInvoke(mRappel, traits::NkForward<Args>(args)...);
		}

	private:
		F mRappel;
};
template <typename F>
Rappel<F> FaireRappel(F f) {
	return Rappel<F>(traits::NkMove(f));
}
class Gestionnaire {
	public:
		void SurEvenement(nk_int32 code, const NkString &message) {
			dernierCode = code;
			dernierMessage = message;
		}
		nk_int32 dernierCode = 0;
		NkString dernierMessage;
};
// [/extrait]

int main() {
	// [extrait:libres_usage]
	{
		NkPrintln("Additionner(10, 20) = {}", NkInvoke(Additionner, 10, 20));
		nk_int32 (*pointeur)(nk_int32, nk_int32) = &Additionner;
		NkPrintln("par pointeur de fonction : {}", NkInvoke(pointeur, 5, 7));
		auto lambda = [decalage = 100](nk_int32 x) { return x + decalage; };
		NkPrintln("lambda avec capture : {}", NkInvoke(lambda, 42));
		Multiplicateur fois3{3};
		NkPrintln("foncteur : {}", NkInvoke(fois3, 15));
	}
	// [/extrait]

	// [extrait:membres_usage]
	{
		Personne alice("Alice", 30);
		NkPrintln("{}", NkInvoke(&Personne::Salutation, &alice).CStr()); // par pointeur d'objet
		NkInvoke(&Personne::ChangerAge, alice, 31);                       // par référence
		NkPrintln("âge par méthode : {}", NkInvoke(&Personne::LireAge, alice));
		const nk_int32 &ageLu = NkInvoke(&Personne::age, alice); // membre de données, lecture
		NkPrintln("âge par membre : {}", ageLu);
		nk_int32 &ageModifiable = NkInvoke(&Personne::age, alice);
		ageModifiable = 32;
		NkPrintln("après modification directe : {}", alice.LireAge());
	}
	// [/extrait]

	// [extrait:generique_usage]
	{
		auto lambda = [](nk_int32 x, const NkString &s) -> nk_float64 { return x * static_cast<nk_float64>(s.Length()); };
		const nk_float64 resultat = InvoquerSurement(lambda, 5, NkString("hello"));
		NkPrintln("InvoquerSurement(lambda, 5, \"hello\") = {}", resultat);
		Inspecter<decltype(lambda), nk_int32, NkString>("lambda (entier, texte)");
		Inspecter<Multiplicateur, nk_int32>("Multiplicateur (entier)");
	}
	// [/extrait]

	// [extrait:fabrique_usage]
	{
		RegistrePlugins registre;
		registre.Enregistrer("journal", []() -> PtrPlugin { return memory::NkMakeUnique<PluginJournal>(NkString("JournalAppli"), 3); });
		registre.Enregistrer("audio", []() -> PtrPlugin { return PtrPlugin(); }); // emplacement réservé
		PtrPlugin journal = registre.Creer("journal");
		if (journal) {
			journal->Initialiser();
			NkPrintln("Chargé : {}", journal->Nom().CStr());
		}
		NkPrintln("audio (fabrique qui rend rien) : {}", registre.Creer("audio") ? "créé" : "rien");
		NkPrintln("inconnu : {}", registre.Creer("inconnu") ? "créé" : "rien");
	}
	// [/extrait]

	// [extrait:rappels_usage]
	{
		nk_int32 compteur = 0;
		auto surEvenement = FaireRappel([&compteur](nk_int32 code, const NkString &) { compteur += code; });
		surEvenement(2, NkString("a"));
		surEvenement(3, NkString("b"));
		NkPrintln("après deux déclenchements : {}", compteur);
		Gestionnaire h;
		auto surMembre = FaireRappel(&Gestionnaire::SurEvenement);
		surMembre(&h, 404, NkString("introuvable")); // l'objet est le premier argument
		NkPrintln("membre appelé : code {}, message {}", h.dernierCode, h.dernierMessage.CStr());
		auto surFonction = FaireRappel(&Additionner);
		NkPrintln("fonction par rappel : {}", surFonction(20, 22));
	}
	// [/extrait]
	return 0;
}
