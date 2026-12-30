/**
 * @file ecs_requetes.cpp
 * @brief Exemples compilés de la page a_compiler/NkQuery.md : une requête à deux composants, With et Without, l'accès en
 *        lecture seule (const), ForEachBatch (un appel par archétype, tableaux contigus), First et Any.
 *        Sortie comparée à ecs_requetes.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKECS/NKECS.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

struct Position {
	float32 x, y, z;
};
struct Velocity {
	float32 vx, vy, vz;
};
struct Health {
	float32 value;
};
struct Armor {
	float32 value;
};
struct Dead {}; // une étiquette
struct Player {};

int main() {
	// ── Exemple 1 : Position ET Velocity ──
	NkWorld *monde = new NkWorld();
	for (int32 i = 0; i < 100; ++i) {
		const NkEntityId e = monde->Create().With<Position>({static_cast<float32>(i), 0.f, 0.f}).Build();
		if (i % 2 == 0) {
			monde->Add<Velocity>(e, Velocity{1.f, 0.f, 0.f});
		}
	}
	monde->Query<Position, Velocity>().ForEach([](NkEntityId, Position &pos, Velocity &vel) {
		pos.x += vel.vx;
		pos.y += vel.vy;
		pos.z += vel.vz;
	});
	NkPrintln("entités avec Position et Velocity : {}", monde->Query<Position, Velocity>().Count());
	NkPrintln("entités avec Position : {}", monde->Query<Position>().Count());
	delete monde;

	// ── Exemple 2 : With et Without ──
	monde = new NkWorld();
	const NkEntityId e1 = monde->Create().With<Health>({100.f}).With<Armor>({50.f}).Build();
	const NkEntityId e2 = monde->Create().With<Health>({20.f}).With<Dead>().Build();
	const NkEntityId e3 = monde->Create().With<Health>({80.f}).With<Armor>({30.f}).With<Dead>().Build();
	NkPrintln("e1 = {}, e2 = {}, e3 = {}", e1.index, e2.index, e3.index);
	// Health, avec Armor en plus, sans Dead : seule e1.
	monde->Query<Health>().With<Armor>().Without<Dead>().ForEach([](NkEntityId id, Health &vie) {
		NkPrintln("l'entité {} a {} de vie (avec Armor, sans Dead)", id.index, vie.value);
	});
	// Health sans Dead et sans Armor : personne (contre-épreuve).
	NkPrintln("Health sans Dead et sans Armor : {}", monde->Query<Health>().Without<Dead>().Without<Armor>().Count());
	NkPrintln("Health sans Dead : {}", monde->Query<Health>().Without<Dead>().Count());

	// ── Exemple 3 : lecture seule ──
	float32 somme = 0.f;
	monde->Query<const Health>().ForEach([&somme](NkEntityId, const Health &vie) {
		somme += vie.value; // vie.value = 10.f ne compilerait pas
	});
	NkPrintln("somme des vies lues : {}", somme);

	// ── Exemple 4 : un appel par archétype ──
	uint32 appels = 0;
	float32 total = 0.f;
	monde->Query<Health>().ForEachBatch([&appels, &total](uint32 nombre, const NkEntityId *ids, Health *vies) {
		++appels;
		for (uint32 i = 0; i < nombre; ++i) {
			vies[i].value += 1.f;
			total += vies[i].value;
			(void)ids;
		}
	});
	NkPrintln("ForEachBatch : {} appels (un par archétype non vide), total {}", appels, total);
	delete monde;

	// ── Exemple 5 : Any et First ──
	monde = new NkWorld();
	NkPrintln("un joueur existe : {}", monde->Query<Player>().Any() ? "oui" : "non");
	const NkEntityId joueur = monde->Create().With<Player>().Build();
	NkPrintln("un joueur existe : {}", monde->Query<Player>().Any() ? "oui" : "non");
	const NkEntityId premier = monde->Query<Player>().First();
	NkPrintln("First est valide : {}, c'est le joueur : {}", premier.IsValid() ? "oui" : "non", premier == joueur ? "oui" : "non");
	NkPrintln("First d'une requête vide est valide : {}", monde->Query<Health>().First().IsValid() ? "oui" : "non");
	delete monde;
	return 0;
}
