/**
 * @file ecs_point_entree.cpp
 * @brief Exemples compilés de la page a_compiler/NKECS.md : le point d'entrée unique NKECS.h, un monde, une entité,
 *        un système lancé par l'ordonnanceur, les alias du namespace nkentseu et NkIdOf.
 *        Sortie comparée à ecs_point_entree.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKECS/NKECS.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

struct Health {
	float32 value = 0.f;
};
struct Mana {
	float32 value = 0.f;
};
struct Vie {
	float32 value = 0.f;
};

int main() {
	// ── Exemple 1 : un monde, une entité, un système lancé par l'ordonnanceur ──
	// NkWorld est gros : sur le tas.
	NkWorld *monde = new NkWorld();
	const NkEntityId joueur = monde->Create().With<Health>({100.f}).With<Mana>({50.f}).Build();

	NkScheduler *planificateur = new NkScheduler(1);
	float32 vuParLeSysteme = 0.f;
	planificateur->AddLambda(NkSystemDesc{}.Reads<Health>().Named("Lecture"),
							 [&vuParLeSysteme](NkWorld &w, float32) {
								 w.Query<const Health>().ForEach(
									 [&vuParLeSysteme](NkEntityId, const Health &h) { vuParLeSysteme += h.value; });
							 });
	planificateur->Init(*monde);
	planificateur->Run(*monde, 1.f / 60.f);
	NkPrintln("le système a lu {} de vie", vuParLeSysteme);
	planificateur->Shutdown(*monde);

	// ── Exemple 2 : les alias de nkentseu:: et NkIdOf ──
	NkComponentId idVie = NkIdOf<Health>();
	NkComponentId idMana = NkIdOf<Mana>();
	NkPrintln("deux composants, deux numéros différents : {}", idVie != idMana ? "oui" : "non");
	NkPrintln("même type, même numéro : {}", idVie == NkIdOf<Health>() ? "oui" : "non");
	NkPrintln("un type pas encore enregistré reçoit un autre numéro : {}", NkIdOf<Vie>() != idVie ? "oui" : "non");
	const NkEntityId decor = monde->Create().With<Mana>({1.f}).Build(); // contre-épreuve : sans Health
	NkPrintln("le décor porte Health : {}", monde->Has<Health>(decor) ? "oui" : "non");
	NkPrintln("le joueur porte les deux : {}", (monde->Has<Health>(joueur) && monde->Has<Mana>(joueur)) ? "oui" : "non");

	delete planificateur;
	delete monde;
	return 0;
}
