/**
 * @file monde.cpp
 * @brief Exemple de la documentation (NKECS) : un monde, des entités, leurs composants, une requête, la destruction
 *        différée et les événements. Compilé et exécuté à chaque construction de la documentation ; sa sortie est
 *        comparée à monde.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKECS/World/NkWorld.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::ecs;

// Les composants sont de simples structures. Le registre leur donne un numéro au premier usage.
struct Position {
	nk_int32 x = 0;
	nk_int32 y = 0;
};
struct Velocity {
	nk_int32 x = 0;
	nk_int32 y = 0;
};
struct Frozen {}; // un marqueur : vide, il ne prend aucune place dans le stockage

// Un événement est aussi une simple structure.
struct Hit {
	nk_int32 damage = 0;
};

int main() {
	// NkWorld est gros (tables de taille fixe) : on le crée sur le tas, jamais sur la pile.
	NkWorld *monde = new NkWorld();

	// [extrait:creer]
	// Create() renvoie un constructeur : chaque With pose un composant tout de suite, Build rend l'entité.
	const NkEntityId balle = monde->Create().With<Position>({0, 0}).With<Velocity>({1, 2}).Build();
	const NkEntityId mur = monde->Create().With<Position>({10, 0}).Build();
	const NkEntityId statue = monde->Create().With<Position>({5, 5}).With<Velocity>({3, 3}).With<Frozen>().Build();
	NkPrintln("entités vivantes : {}", monde->EntityCount());
	// [/extrait]

	// [extrait:requete]
	// La requête parcourt les entités qui ont Position ET Velocity, sans Frozen. Velocity est lue seulement.
	nk_int32 deplacees = 0;
	for (nk_int32 image = 0; image < 3; ++image) {
		monde->Query<Position, const Velocity>().Without<Frozen>().ForEach(
			[&deplacees](NkEntityId, Position &position, const Velocity &vitesse) {
				position.x += vitesse.x;
				position.y += vitesse.y;
				++deplacees;
			});
	}
	NkPrintln("déplacements faits : {}", deplacees);
	NkPrintln("balle en ({}, {})", monde->Get<Position>(balle)->x, monde->Get<Position>(balle)->y);
	NkPrintln("statue en ({}, {})", monde->Get<Position>(statue)->x, monde->Get<Position>(statue)->y);
	// [/extrait]

	// [extrait:composants]
	// Get rend nullptr quand l'entité ne porte pas le composant ; Has le dit sans rien rendre.
	NkPrintln("le mur a une vitesse : {}", monde->Has<Velocity>(mur) ? "oui" : "non");
	monde->Add<Velocity>(mur, Velocity{0, 1}); // l'entité change d'archétype
	NkPrintln("après Add, le mur a une vitesse : {}", monde->Get<Velocity>(mur) != nullptr ? "oui" : "non");
	monde->Remove<Frozen>(statue);
	NkPrintln("après Remove, la statue est gelée : {}", monde->Has<Frozen>(statue) ? "oui" : "non");
	// [/extrait]

	// [extrait:differe]
	// Pendant un parcours, on ne détruit pas : on diffère, puis FlushDeferred joue les opérations dans l'ordre.
	monde->Query<Position>().ForEach([monde](NkEntityId entite, Position &position) {
		if (position.x >= 10) {
			monde->DestroyDeferred(entite);
		}
	});
	NkPrintln("opérations en attente : {}", static_cast<nk_int32>(monde->DeferredCount()));
	monde->FlushDeferred();
	NkPrintln("entités vivantes après FlushDeferred : {}", monde->EntityCount());
	NkPrintln("le mur est vivant : {}", monde->IsAlive(mur) ? "oui" : "non");
	// [/extrait]

	// [extrait:evenements]
	// Emit appelle les abonnés tout de suite ; QueueEvent attend DrainEvents.
	nk_int32 total = 0;
	const auto abonnement = monde->Subscribe<Hit>([&total](const Hit &coup) { total += coup.damage; });
	monde->Emit<Hit>(Hit{4});
	monde->QueueEvent<Hit>(Hit{6});
	NkPrintln("dégâts reçus avant DrainEvents : {}", total);
	monde->DrainEvents();
	NkPrintln("dégâts reçus après DrainEvents : {}", total);
	monde->Unsubscribe<Hit>(abonnement);
	monde->Emit<Hit>(Hit{100});
	NkPrintln("après Unsubscribe : {}", total);
	// [/extrait]

	// [extrait:lot]
	// CreateBatch crée plusieurs entités qui reçoivent les mêmes composants ; With note, Build crée.
	NkEntityId lot[4];
	monde->CreateBatch(4, lot).With<Position>({1, 1}).With<Frozen>().Build();
	NkPrintln("entités après CreateBatch : {}", monde->EntityCount());
	NkPrintln("entités gelées : {}", monde->Query<Position>().With<Frozen>().Count());
	// [/extrait]

	delete monde;
	return 0;
}
