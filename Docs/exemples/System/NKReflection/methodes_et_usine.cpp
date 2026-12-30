/**
 * @file methodes_et_usine.cpp
 * @brief Exemple de la documentation (NKReflection) : appeler une méthode par son nom (NkMethod) et créer un objet à partir du nom de sa classe.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à methodes_et_usine.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKReflection/NkReflection.h"
#include "NKReflection/NkReflectVariant.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::reflection;

NKENTSEU_DISABLE_WARNING_PUSH
NKENTSEU_DISABLE_WARNING_CLANG("-Winvalid-offsetof")
class Vie {
		NKENTSEU_REFLECT_CLASS(Vie)
	public:
		nk_float32 points = 50.0f;
		NKENTSEU_REFLECT_PROPERTY(points)
	public:
		nk_float32 maximum = 100.0f;
		NKENTSEU_REFLECT_PROPERTY(maximum)

	public:
		void Soigner(nk_float32 quantite) {
			points = (points + quantite > maximum) ? maximum : points + quantite;
		}
		nk_float32 Manque() const {
			return maximum - points;
		}
};
NKENTSEU_DISABLE_WARNING_POP

NKENTSEU_REGISTER_CLASS(Vie)

int main() {
	// [extrait:methodes]
	// MakeFromClassMember lie une méthode à sa CLASSE : une seule NkMethod sert tous les objets.
	// Le troisième argument est la fiche du type rendu (NkTypeOf<void>() pour une méthode qui ne rend rien).
	static NkMethod soigner = NkMethod::MakeFromClassMember(&Vie::Soigner, "Soigner", NkTypeOf<void>());
	static NkMethod manque = NkMethod::MakeFromClassMember(&Vie::Manque, "Manque", NkTypeOf<nk_float32>());
	NkPrintln("{} : {} paramètre(s), constante : {}", soigner.GetName(), soigner.GetParameterCount(), soigner.IsConst());
	NkPrintln("{} : {} paramètre(s), constante : {}", manque.GetName(), manque.GetParameterCount(), manque.IsConst());

	// Invoke : on donne l'objet, puis un tableau de pointeurs vers les arguments.
	Vie heros;
	Vie rocher;
	nk_float32 quantite = 20.0f;
	void* arguments[] = {&quantite};
	soigner.Invoke(&rocher, arguments);
	NkPrintln("héros : {}, rocher : {}", heros.points, rocher.points);
	// [/extrait]

	// [extrait:variant]
	// InvokeVariant prend et rend des NkReflectVariant : pratique pour un script ou un éditeur.
	NkReflectVariant soin[1] = {NkReflectVariant::From<nk_float32>(30.0f)};
	NkReflectVariant rien = soigner.InvokeVariant(&heros, soin, 1);
	NkPrintln("la méthode ne rend rien, résultat valide : {}", rien.IsValid());
	NkPrintln("héros après le soin : {}", heros.points);

	NkReflectVariant reste = manque.InvokeVariant(&heros, nullptr, 0);
	NkPrintln("il manque : {}", reste.ToFloat64());

	// Une instance nulle ne fait rien et ne plante pas.
	NkPrintln("sur un objet nul, résultat valide : {}", manque.InvokeVariant(nullptr, nullptr, 0).IsValid());
	// [/extrait]

	// [extrait:dans_la_classe]
	// On range les méthodes dans la classe pour les retrouver par leur nom.
	NkClass& classe = const_cast<NkClass&>(Vie::GetStaticClass());
	classe.AddMethod(&soigner);
	classe.AddMethod(&manque);
	NkPrintln("méthodes de la classe : {}", classe.GetMethodCount());
	const NkMethod* trouvee = classe.GetMethod("Manque");
	NkPrintln("Manque trouvée : {}", trouvee != nullptr);
	NkPrintln("Voler trouvée : {}", classe.GetMethod("Voler") != nullptr);
	// [/extrait]

	// [extrait:usine]
	// Pour créer un objet à partir d'un nom, donne à la classe un constructeur et un destructeur.
	classe.SetConstructor(NkClass::ConstructorFn([]() -> void* { return new Vie(); }));
	classe.SetDestructor(NkClass::DestructorFn([](void* objet) { delete static_cast<Vie*>(objet); }));

	void* neuf = CreateInstanceByName("Vie");
	NkPrintln("objet créé : {}", neuf != nullptr);
	NkPrintln("points de l'objet neuf : {}", static_cast<Vie*>(neuf)->points);
	DestroyInstanceByName("Vie", neuf);

	NkPrintln("une classe inconnue ne donne rien : {}", CreateInstanceByName("Inconnue") == nullptr);
	// [/extrait]

	return 0;
}
