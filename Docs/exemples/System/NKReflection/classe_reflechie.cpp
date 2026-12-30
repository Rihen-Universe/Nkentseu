/**
 * @file classe_reflechie.cpp
 * @brief Exemple de la documentation (NKReflection) : une classe décrite à l'exécution. La classe Monster déclare ses
 *        propriétés par macros, s'enregistre avant main(), puis le programme la retrouve par son nom, parcourt ses
 *        propriétés (nom, catégorie de type, taille) et lit puis écrit un champ sans connaître le type Monster.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à classe_reflechie.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKReflection/NkReflectVariant.h"
#include "NKReflection/NkRegistry.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::reflection;

// [extrait:classe]
// Une classe réfléchie : NKENTSEU_REFLECT_CLASS ajoute GetStaticClass(), chaque propriété se déclare après son champ.
NKENTSEU_DISABLE_WARNING_PUSH
NKENTSEU_DISABLE_WARNING_CLANG("-Winvalid-offsetof")
class Monster {
		NKENTSEU_REFLECT_CLASS(Monster)
	public:
		nk_int32 health;
		NKENTSEU_REFLECT_PROPERTY(health)
	public:
		nk_float32 speed;
		NKENTSEU_REFLECT_PROPERTY(speed)
};
NKENTSEU_DISABLE_WARNING_POP

// Enregistrement dans le registre global, avant main().
NKENTSEU_REGISTER_CLASS(Monster)
// [/extrait]

namespace {
	const char *CategoryName(NkTypeCategory category) {
		switch (category) {
			case NkTypeCategory::NK_TypeCategory_Int_32:
				return "Int_32";
			case NkTypeCategory::NK_TypeCategory_Float_32:
				return "Float_32";
			default:
				return "autre";
		}
	}
} // namespace

int main() {
	Monster m;
	m.health = 100;
	m.speed = 3.5f;

	// [extrait:parcours]
	// La classe se retrouve par son nom ; ses propriétés se parcourent dans l'ordre de déclaration.
	const NkClass *cls = NkRegistry::Get().FindClass("Monster");
	if (!cls)
		return 1;
	NkPrintln("classe {} : {} proprietes", cls->GetName(), (int32)cls->GetPropertyCount());
	for (nk_usize i = 0; i < cls->GetPropertyCount(); ++i) {
		const NkProperty *p = cls->GetPropertyAt(i);
		NkPrintln("  {} : categorie {}, {} octets", p->GetName(), CategoryName(p->GetType().GetCategory()),
				  (int32)p->GetType().GetSize());
	}
	// [/extrait]

	// [extrait:valeur]
	// Lecture et écriture sans connaître Monster : la valeur passe par un NkReflectVariant.
	const NkProperty *health = cls->GetProperty("health");
	if (!health)
		return 1;
	const NkReflectVariant before = health->GetValueGeneric(&m);
	const nk_bool written = health->SetValueGeneric(&m, NkReflectVariant::From<nk_int32>(40));
	NkPrintln("health : {} avant, {} apres (ecriture {})", (int32)before.ToInt64(), m.health, written ? "acceptee" : "refusee");
	NkPrintln("propriete inconnue : {}", cls->GetProperty("mana") ? "trouvee" : "absente");
	// [/extrait]
	return 0;
}
