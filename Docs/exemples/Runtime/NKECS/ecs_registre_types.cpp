/**
 * @file ecs_registre_types.cpp
 * @brief Exemples compilés de la page a_compiler/NkTypeRegistry.md : enregistrement manuel (Register, SetName, Get),
 *        la macro NK_COMPONENT, et NkComponentMask (Set, Has, ForEach, ContainsAll, HasAny, Hash).
 *        Sortie comparée à ecs_registre_types.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKECS/Core/NkTypeRegistry.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using nkentseu::NkPrintln;
using namespace nkentseu::ecs;

struct Position {
	float32 x, y, z;
};
struct Velocity {
	float32 vx, vy, vz;
};

// ── Exemple 2 : la macro enregistre sous le nom du type, avant main ──
struct Health {
	float32 current;
	float32 max;
};
NK_COMPONENT(Health)

struct Armor {
	float32 value;
};
NK_COMPONENT(Armor)

int main() {
	// ── Exemple 1 : enregistrement manuel ──
	NkTypeRegistry &reg = NkTypeRegistry::Global();
	const NkComponentId posId = reg.Register<Position>();
	const NkComponentId velId = reg.Register<Velocity>();
	reg.SetName(posId, "Position");
	reg.SetName(velId, "Velocity");
	const ComponentMeta *metaPos = reg.Get(posId);
	if (metaPos != nullptr) {
		NkPrintln("Composant '{}' : taille {}, alignement {}", metaPos->name, metaPos->size, metaPos->align);
	}
	// Register est idempotent, et NkIdOf rend le même numéro.
	NkPrintln("Register deux fois = même numéro : {}", reg.Register<Position>() == posId ? "oui" : "non");
	NkPrintln("NkIdOf = numéro du registre : {}", NkIdOf<Velocity>() == velId ? "oui" : "non");
	const ComponentMeta *metaVel = NkMetaOf<Velocity>();
	NkPrintln("NkMetaOf<Velocity> : '{}', {} octets", metaVel->name, metaVel->size);
	NkPrintln("recherche par nom 'Velocity' : {}", reg.FindByName("Velocity") == velId ? "retrouvé" : "perdu");
	NkPrintln("recherche par nom 'Inconnu' : {}", reg.FindByName("Inconnu") == kInvalidComponentId ? "absent" : "présent");

	// ── Exemple 2 : la macro NK_COMPONENT ──
	const NkComponentId healthId = NkIdOf<Health>();
	const ComponentMeta *meta = NkMetaOf<Health>();
	NkPrintln("NK_COMPONENT : nom '{}', taille {}", meta->name, meta->size);
	NkPrintln("Armor aussi : '{}'", NkMetaOf<Armor>()->name);
	NkPrintln("Health et Armor ont deux numéros : {}", healthId != NkIdOf<Armor>() ? "oui" : "non");

	// ── Exemple 3 : le masque de composants ──
	NkComponentMask masque;
	masque.Set(posId);
	masque.Set(velId);
	NkPrintln("masque a Position : {}, Velocity : {}, Health : {}", masque.Has(posId) ? "oui" : "non",
			  masque.Has(velId) ? "oui" : "non", masque.Has(healthId) ? "oui" : "non");
	NkPrintln("bits actifs : {}", masque.Count());
	masque.ForEach([](NkComponentId cid) {
		NkPrintln("le masque contient : {}", NkTypeRegistry::Global().Get(cid)->name);
	});
	NkComponentMask masque2;
	masque2.Set(posId);
	NkPrintln("masque contient tout masque2 : {}", masque.ContainsAll(masque2) ? "oui" : "non");
	NkPrintln("masque2 contient tout masque : {}", masque2.ContainsAll(masque) ? "oui" : "non");
	NkPrintln("ils partagent un bit : {}", masque.HasAny(masque2) ? "oui" : "non");
	NkComponentMask masque3;
	masque3.Set(healthId);
	NkPrintln("masque et masque3 partagent un bit : {}", masque.HasAny(masque3) ? "oui" : "non");
	masque.Clear(velId);
	NkPrintln("après Clear, masque == masque2 : {}", masque.Hash() == masque2.Hash() ? "oui" : "non");
	return 0;
}
