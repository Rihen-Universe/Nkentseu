/**
 * @file classes_et_proprietes.cpp
 * @brief Exemple de la documentation (NKReflection) : rendre une classe visible à l'exécution (classe, propriétés, héritage, registre).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à classes_et_proprietes.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKReflection/NkReflection.h"
#include "NKReflection/NkReflectVariant.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::reflection;

// [extrait:classe]
// NKENTSEU_REFLECT_CLASS rend la classe visible. NKENTSEU_REFLECT_PROPERTY rend un membre visible :
// écris-la juste après la déclaration du membre.
// Les deux lignes DISABLE_WARNING taisent un avertissement de clang sur la position des membres.
NKENTSEU_DISABLE_WARNING_PUSH
NKENTSEU_DISABLE_WARNING_CLANG("-Winvalid-offsetof")
class Monstre {
		NKENTSEU_REFLECT_CLASS(Monstre)
	public:
		nk_int32 vie = 100;
		NKENTSEU_REFLECT_PROPERTY(vie)
	public:
		nk_float32 vitesse = 3.5f;
		NKENTSEU_REFLECT_PROPERTY(vitesse)
	public:
		NkString nom;
		NKENTSEU_REFLECT_PROPERTY(nom)
};

// Une classe dérivée. Elle déclare seulement ses propres membres.
class Chef : public Monstre {
		NKENTSEU_REFLECT_CLASS(Chef)
	public:
		nk_int32 puissance = 9;
		NKENTSEU_REFLECT_PROPERTY(puissance)
};
NKENTSEU_DISABLE_WARNING_POP

// Dans un fichier .cpp (jamais dans un en-tête) : l'inscription dans le registre, avant main().
NKENTSEU_REGISTER_CLASS(Monstre)
NKENTSEU_REGISTER_CLASS(Chef)
// [/extrait]

static const char* NomDeCategorie(NkTypeCategory c) {
	switch (c) {
		case NkTypeCategory::NK_INT32:
			return "entier 32 bits";
		case NkTypeCategory::NK_FLOAT32:
			return "flottant 32 bits";
		case NkTypeCategory::NK_STRING:
			return "chaîne";
		default:
			return "autre";
	}
}

int main() {
	// [extrait:liste]
	// On trouve la classe par son nom, puis on parcourt ses propriétés.
	const NkClass* classe = NkRegistry::Get().FindClass("Monstre");
	NkPrintln("classe : {}", classe->GetName());
	NkPrintln("nombre de propriétés : {}", classe->GetPropertyCount());
	for (nk_usize i = 0; i < classe->GetPropertyCount(); ++i) {
		const NkProperty* p = classe->GetPropertyAt(i);
		NkPrintln("  {} : {}", p->GetName(), NomDeCategorie(p->GetType().GetCategory()));
	}
	NkPrintln("une classe inconnue donne un pointeur nul : {}", NkRegistry::Get().FindClass("Inconnue") == nullptr);
	// [/extrait]

	// [extrait:valeurs]
	// On lit et on écrit un membre par son nom, sans connaître le type de l'objet à la compilation.
	Monstre orque;
	orque.nom = NkString("Orque");
	const NkProperty* vie = classe->GetProperty("vie");
	NkPrintln("vie lue : {}", vie->GetValueGeneric(&orque).ToInt64());

	NkPrintln("écriture réussie : {}", vie->SetValueGeneric(&orque, NkReflectVariant::From<nk_int32>(250)));
	NkPrintln("vie de l'orque : {}", orque.vie);

	// Un entier écrit dans un flottant est converti.
	classe->GetProperty("vitesse")->SetValueGeneric(&orque, NkReflectVariant::From<nk_int32>(12));
	NkPrintln("vitesse de l'orque : {}", orque.vitesse);

	NkPrintln("nom lu : {}", classe->GetProperty("nom")->GetValueGeneric(&orque).ToString().CStr());
	NkPrintln("une propriété inconnue donne un pointeur nul : {}", classe->GetProperty("couleur") == nullptr);
	// [/extrait]

	// [extrait:heritage]
	// Une classe dérivée doit connaître sa base : SetBaseClass le dit, une seule fois.
	const_cast<NkClass&>(Chef::GetStaticClass()).SetBaseClass(&Monstre::GetStaticClass());
	const NkClass& chef = Chef::GetStaticClass();
	NkPrintln("propriétés propres : {}", chef.GetPropertyCount());
	NkPrintln("propriétés avec celles de la base : {}", chef.GetTotalPropertyCount());
	NkPrintln("la vie est trouvée par la base : {}", chef.GetProperty("vie") != nullptr);
	NkPrintln("Chef dérive de Monstre : {}", chef.IsSubclassOf(&Monstre::GetStaticClass()));
	NkPrintln("Monstre dérive de Chef : {}", Monstre::GetStaticClass().IsSubclassOf(&chef));

	// GetClass() est virtuelle : elle rend la vraie classe, même à travers une référence de base.
	Chef boss;
	const Monstre& reference = boss;
	NkPrintln("classe vue par la référence : {}", reference.GetClass().GetName());
	// [/extrait]

	return 0;
}
